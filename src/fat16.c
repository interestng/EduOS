#include "../include/fat16.h"
#include "../include/ata.h"
#include "../include/screen.h"
#include "../include/string.h"
#include "../include/pmm.h"
#include "../include/panic.h"

static fat16_bpb_t bpb;
static uint32_t fat_start_sector;
static uint32_t root_dir_start_sector;
static uint32_t root_dir_sectors;
static uint32_t data_start_sector;

// We need a persistent buffer to read sectors into
static uint8_t sector_buffer[512];

void fat_init() {
    // Read the boot sector (LBA 0 represents the first sector of the partition or disk)
    // We assume the floppy/disk format starts the FAT volume exactly at LBA 0
    ata_read_sector(0, sector_buffer);

    // Copy the BPB
    for (int i = 0; i < sizeof(fat16_bpb_t); i++) {
        ((uint8_t*)&bpb)[i] = sector_buffer[i];
    }

    // Basic validity check: Are there 512 bytes per sector and 2 FATs?
    if (bpb.bytes_per_sector != 512 || bpb.fat_count == 0) {
        klog("FAT16: Invalid BPB detected. Disk not formatted?");
        return;
    }

    // Calculate important disk regions
    fat_start_sector = bpb.reserved_sectors;
    root_dir_start_sector = fat_start_sector + (bpb.fat_count * bpb.sectors_per_fat);
    
    // Size of root directory in sectors = (entries * 32) / 512
    root_dir_sectors = (bpb.root_dir_entries * 32) / 512;
    data_start_sector = root_dir_start_sector + root_dir_sectors;

    klog("FAT16: Initialized successfully.");
}

// Helper to compare an 11-character FAT filename (8 name + 3 ext, space padded)
static int fat_filename_match(const char* fat_name, const char* query) {
    char q_name[8];
    char q_ext[3];
    int i = 0, j = 0;
    
    // Parse query into name and ext
    while (i < 8 && query[i] != '.' && query[i] != '\0') {
        q_name[i] = query[i];
        i++;
    }
    int q_name_len = i;
    
    if (query[i] == '.') {
        i++;
        while (j < 3 && query[i] != '\0') {
            q_ext[j] = query[i];
            i++; j++;
        }
    }
    int q_ext_len = j;

    // Compare Name
    for (int k = 0; k < 8; k++) {
        char fc = fat_name[k];
        char qc = (k < q_name_len) ? q_name[k] : ' ';
        
        // case insensitive
        if (fc >= 'a' && fc <= 'z') fc -= 32;
        if (qc >= 'a' && qc <= 'z') qc -= 32;
        
        if (fc != qc) return 0;
    }

    // Compare Extension
    for (int k = 0; k < 3; k++) {
        char fc = fat_name[8+k];
        char qc = (k < q_ext_len) ? q_ext[k] : ' ';
        
        if (fc >= 'a' && fc <= 'z') fc -= 32;
        if (qc >= 'a' && qc <= 'z') qc -= 32;
        
        if (fc != qc) return 0;
    }

    return 1;
}

void fat_list_dir() {
    if (bpb.bytes_per_sector != 512) return;

    int files_found = 0;
    for (uint32_t sec = 0; sec < root_dir_sectors; sec++) {
        ata_read_sector(root_dir_start_sector + sec, sector_buffer);
        
        fat16_dir_t* entries = (fat16_dir_t*) sector_buffer;
        int entries_per_sector = 512 / 32; // 16
        
        for (int i = 0; i < entries_per_sector; i++) {
            if (entries[i].filename[0] == 0x00) {
                // End of directory
                goto finished;
            }
            if ((uint8_t)entries[i].filename[0] == 0xE5) {
                // Deleted file
                continue;
            }
            if (entries[i].attributes == FAT_ATTR_LFN || entries[i].attributes & FAT_ATTR_VOLUME_ID) {
                // Long File Name or Volume Label, skip
                continue;
            }

            // Valid file found, print it
            char name_buf[13];
            int n = 0;
            for (int j=0; j<8; j++) {
                if (entries[i].filename[j] != ' ') name_buf[n++] = entries[i].filename[j];
            }
            name_buf[n++] = '.';
            for (int j=0; j<3; j++) {
                if (entries[i].ext[j] != ' ') name_buf[n++] = entries[i].ext[j];
            }
            if (name_buf[n-1] == '.') name_buf[n-1] = '\0'; // Remove dot if no extension
            else name_buf[n] = '\0';

            kprint(name_buf);
            kprint("  ");
            files_found++;
        }
    }

finished:
    if (files_found == 0) {
        kprint("Directory is empty.");
    }
    kprint("\n");
}

int fat_get_file_size(const char* name) {
    if (bpb.bytes_per_sector != 512) return -1;
    
    uint8_t sector_buffer[512];
    uint32_t root_dir_start_sector = bpb.reserved_sectors + (bpb.fat_count * bpb.sectors_per_fat);
    uint32_t root_dir_entries_per_sector = 512 / 32;
    uint32_t root_dir_sectors = (bpb.root_dir_entries * 32 + 511) / 512;
    
    for (uint32_t sec = 0; sec < root_dir_sectors; sec++) {
        ata_read_sector(root_dir_start_sector + sec, sector_buffer);
        fat16_dir_t* entries = (fat16_dir_t*) sector_buffer;
        
        for (int i = 0; i < 16; i++) {
            if (entries[i].filename[0] == 0x00) return -1;
            if ((uint8_t)entries[i].filename[0] == 0xE5 || entries[i].attributes == FAT_ATTR_LFN) continue;

            if (fat_filename_match(entries[i].filename, name)) {
                return (int)entries[i].file_size;
            }
        }
    }
    return -1;
}

int fat_read_file(const char* name, uint8_t* buffer, uint32_t max_len) {
    if (bpb.bytes_per_sector != 512) return -1;

    // 1. Find the file in the Root Directory
    uint16_t cluster = 0;
    uint32_t file_size = 0;
    
    for (uint32_t sec = 0; sec < root_dir_sectors; sec++) {
        ata_read_sector(root_dir_start_sector + sec, sector_buffer);
        fat16_dir_t* entries = (fat16_dir_t*) sector_buffer;
        
        for (int i = 0; i < 16; i++) {
            if (entries[i].filename[0] == 0x00) goto not_found;
            if ((uint8_t)entries[i].filename[0] == 0xE5 || entries[i].attributes == FAT_ATTR_LFN) continue;

            if (fat_filename_match(entries[i].filename, name)) {
                cluster = entries[i].first_cluster_low;
                file_size = entries[i].file_size;
                goto found;
            }
        }
    }

not_found:
    return -1; // File not found

found:
    // 2. Read the file clusters
    if (file_size == 0) return 0; // Empty file
    
    uint32_t bytes_read = 0;
    uint8_t fat_table_sector[512];
    
    while (cluster >= 2 && cluster <= 0xFFEF && bytes_read < file_size && bytes_read < max_len) {
        // Calculate LBAs for this cluster
        uint32_t lba = data_start_sector + ((cluster - 2) * bpb.sectors_per_cluster);
        
        // Read all sectors in the cluster
        for (int s = 0; s < bpb.sectors_per_cluster; s++) {
            ata_read_sector(lba + s, sector_buffer);
            
            int to_copy = 512;
            if (file_size - bytes_read < 512) to_copy = file_size - bytes_read;
            if (max_len - bytes_read < to_copy) to_copy = max_len - bytes_read;
            
            for (int i = 0; i < to_copy; i++) {
                buffer[bytes_read++] = sector_buffer[i];
            }
            if (bytes_read >= file_size || bytes_read >= max_len) break;
        }

        // Look up the next cluster in the FAT
        uint32_t fat_offset = cluster * 2; // FAT16 = 2 bytes per entry
        uint32_t fat_sector = fat_start_sector + (fat_offset / 512);
        uint32_t ent_offset = fat_offset % 512;
        
        ata_read_sector(fat_sector, fat_table_sector);
        cluster = *(uint16_t*)&fat_table_sector[ent_offset];
    }

    return bytes_read;
}
