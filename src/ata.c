#include "../include/ata.h"
#include "../include/ports.h"
#include "../include/panic.h"

// ATA uses 512 byte sectors
#define SECTOR_SIZE 512

void init_ata() {
    // We could do drive identification here (IDENTIFY command), 
    // but we'll assume a standard QEMU primary master IDE drive exists for now.
    klog("ATA Initialized: Primary Master IDE selected.");
}

// Wait until the BSY (Busy) bit is clear and the DRQ (Data Request) bit is set
static void ata_wait_bsy() {
    while (port_byte_in(ATA_PRIMARY_IO + 7) & 0x80);
}

static void ata_wait_drq() {
    while (!(port_byte_in(ATA_PRIMARY_IO + 7) & 0x08));
}

void ata_read_sector(uint32_t lba, uint8_t *buffer) {
    ata_wait_bsy();
    
    // Select master drive (0xE0) and highest 4 bits of the 28-bit LBA
    port_byte_out(ATA_PRIMARY_IO + 6, 0xE0 | ((lba >> 24) & 0x0F));
    
    // Sectorcount (1 sector)
    port_byte_out(ATA_PRIMARY_IO + 2, 1);
    
    // LBA low, mid, high bytes
    port_byte_out(ATA_PRIMARY_IO + 3, (uint8_t) lba);
    port_byte_out(ATA_PRIMARY_IO + 4, (uint8_t)(lba >> 8));
    port_byte_out(ATA_PRIMARY_IO + 5, (uint8_t)(lba >> 16));
    
    // Send READ SECTORS command (0x20)
    port_byte_out(ATA_PRIMARY_IO + 7, 0x20);

    // 400ns delay to let the controller figure out what it's doing
    for(int i = 0; i < 4; i++) {
        port_byte_in(ATA_PRIMARY_IO + 7);
    }

    // Wait for the drive to explicitly say it has data ready
    ata_wait_bsy();

    // Read 256 words (512 bytes) from the data port (0x1F0)
    for (int i = 0; i < 256; i++) {
        uint16_t word = port_word_in(ATA_PRIMARY_IO);
        buffer[i * 2] = (uint8_t)(word & 0xFF);
        buffer[i * 2 + 1] = (uint8_t)(word >> 8);
    }
}

void ata_write_sector(uint32_t lba, uint8_t *buffer) {
    ata_wait_bsy();
    
    // Select master drive and LBA bits 24-27
    port_byte_out(ATA_PRIMARY_IO + 6, 0xE0 | ((lba >> 24) & 0x0F));
    
    // Sector count
    port_byte_out(ATA_PRIMARY_IO + 2, 1);
    
    // LBA 0-23
    port_byte_out(ATA_PRIMARY_IO + 3, (uint8_t) lba);
    port_byte_out(ATA_PRIMARY_IO + 4, (uint8_t)(lba >> 8));
    port_byte_out(ATA_PRIMARY_IO + 5, (uint8_t)(lba >> 16));
    
    // Send WRITE SECTORS command (0x30)
    port_byte_out(ATA_PRIMARY_IO + 7, 0x30);
    
    // 400ns delay
    for(int i = 0; i < 4; i++) {
        port_byte_in(ATA_PRIMARY_IO + 7);
    }

    // Wait for drive to signal readiness to accept data
    ata_wait_bsy();
    
    // Write 256 words (512 bytes) out to the data port
    for (int i = 0; i < 256; i++) {
        uint16_t word = buffer[i * 2] | (buffer[i * 2 + 1] << 8);
        port_word_out(ATA_PRIMARY_IO, word);
    }

    // Flush cache (0xE7) to ensure bits are written immediately
    port_byte_out(ATA_PRIMARY_IO + 7, 0xE7);
    ata_wait_bsy();
}
