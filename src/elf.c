#include "../include/elf.h"
#include "../include/process.h"
#include "../include/pmm.h"
#include "../include/screen.h"
#include "../include/string.h"
#include "../include/serial.h"

// Define a safe, isolated memory space where user programs will be loaded (e.g. at 16MB)
// In a real OS, we'd map physical pages into virtual memory. For now, since VMM paging
// uses identity mapping up to the whole RAM, we can just load them at a high physical address.
#define USER_SPACE_BASE 0x1000000 // 16 MB boundary

extern ProcessControlBlock process_table[];

// Loads an ELF binary from memory into the 'User Space' region and spawns a process for it.
int elf_load_and_run(uint8_t* elf_data) {
    if (!elf_data) return -1;
    
    elf32_header_t* header = (elf32_header_t*)elf_data;
    
    // 1. Verify Magic Number
    if (header->magic != ELF_MAGIC) {
        klog("ELF: Invalid Magic Number!");
        return -1;
    }
    
    // 2. Verify 32-bit (x86) Executable
    if (header->bitness != 1 || header->machine != 3 || header->type != 2) {
        klog("ELF: Not an x86 32-bit executable!");
        return -1;
    }
    
    uint32_t entry_point = header->entry;
    // We will track the highest address loaded so we can place the stack after it.
    uint32_t highest_mem_addr = USER_SPACE_BASE;
    
    // 3. Parse Program Headers (Segments)
    elf32_phdr_t* phdr = (elf32_phdr_t*)(elf_data + header->ph_offset);
    
    for (int i = 0; i < header->ph_count; i++) {
        // We only care about PT_LOAD (Type 1) segments.
        if (phdr[i].type == 1) {
            uint32_t load_address = phdr[i].vaddr;
            uint32_t file_offset = phdr[i].offset;
            uint32_t file_size = phdr[i].file_size;
            uint32_t mem_size = phdr[i].mem_size;
            
            // To prevent apps from linking exactly to 0x1000000 and colliding,
            // we will shift them physically, BUT the ELF binary was compiled to expect
            // execution at `load_address`. 
            // In a real OS with custom VMM mapping per process, we map virtual `load_address`
            // to whatever physical frame we allocate.
            // Since our OS has an identity mapped VMM right now, we *must* trust where
            // the ELF linker wants to be loaded (we'll enforce > 1MB safely via `validate_user_ptr`).
            // We'll trust `load_address`.
            
            if (load_address < 0x100000) {
                klog("ELF: FATAL - Executable wants to load < 1MB! (Kernel Overwrite Attempt)");
                return -1;
            }
            
            // 4. Copy data from file buffer to RAM
            uint8_t* dest = (uint8_t*)load_address;
            uint8_t* src = elf_data + file_offset;
            for (uint32_t j = 0; j < file_size; j++) {
                dest[j] = src[j];
            }
            
            // 5. Zero out BSS (mem_size > file_size usually means zero-initialized data)
            for (uint32_t j = file_size; j < mem_size; j++) {
                dest[j] = 0;
            }
            
            if (load_address + mem_size > highest_mem_addr) {
                highest_mem_addr = load_address + mem_size;
            }
        }
    }
    
    // 6. Align highest_mem_addr up to next 4KB boundary for heap tracking
    highest_mem_addr = (highest_mem_addr + 0xFFF) & ~0xFFF;
    
    klog("ELF: Successfully loaded! Spawning Ring 3 process...");
    
    // 7. Allocate a User Stack (64KB = 16 pages for Doom's deep call stacks)
    uint32_t stack_size = 16 * PAGE_SIZE; // 64KB
    uint32_t user_stack_base = (uint32_t)pmm_alloc_page();
    // Allocate the remaining 15 pages contiguously
    for (int i = 1; i < 16; i++) {
        pmm_alloc_page();
    }
    uint32_t user_stack_top = user_stack_base + stack_size;
    
    // 8. Inject into Scheduler Queue
    int pid = create_user_process(entry_point, user_stack_top);
    
    // 9. Set up the user heap break (starts right after the highest loaded segment, page-aligned)
    if (pid >= 0) {
        process_table[pid].brk_base = highest_mem_addr;
        process_table[pid].brk = highest_mem_addr;
        
        // Initialize file descriptor table to empty
        for (int i = 0; i < MAX_FDS; i++) {
            process_table[pid].fd_table[i].data = 0;
            process_table[pid].fd_table[i].size = 0;
            process_table[pid].fd_table[i].position = 0;
            process_table[pid].fd_table[i].in_use = 0;
        }
    }
    
    return pid;
}
