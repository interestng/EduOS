#include "../include/pmm.h"
#include "../include/panic.h"

// Bitmap to track pages. 1 bit per page.
// Size = TOTAL_PAGES / 8 bytes.
// For 32MB (8192 pages), we need 1024 bytes.
static uint8_t memory_bitmap[TOTAL_PAGES / 8];

// Define where our kernel ends in memory so we don't overwrite it.
// In a real OS, we get this from the linker script. For now, we assume 
// the kernel and back_buffer fit within the first 1MB, so we start allocating at 1MB.
#define PMM_START_ADDRESS 0x100000 

void init_pmm() {
    // Mark all memory as free (0)
    for (int i = 0; i < TOTAL_PAGES / 8; i++) {
        memory_bitmap[i] = 0;
    }

    // Mark the first 1MB as used (256 pages) to protect kernel, 
    // real mode IDT, BIOS data, bootloader, video memory, and our back_buffer (0x50000).
    for (int i = 0; i < (PMM_START_ADDRESS / PAGE_SIZE) / 8; i++) {
        memory_bitmap[i] = 0xFF; // All 8 pages in this byte are used
    }
    
    klog("PMM Initialized: Tracking 32MB of Physical RAM.");
}

void* pmm_alloc_page() {
    for (int i = 0; i < TOTAL_PAGES / 8; i++) {
        if (memory_bitmap[i] != 0xFF) { // There is a free page in this byte
            for (int j = 0; j < 8; j++) {
                if (!(memory_bitmap[i] & (1 << j))) {
                    // Page is free. Allocate it.
                    memory_bitmap[i] |= (1 << j);
                    uint32_t address = (i * 8 + j) * PAGE_SIZE;
                    return (void*)address;
                }
            }
        }
    }
    
    PANIC("PMM: Out of Physical Memory!");
    return 0;
}

void pmm_free_page(void* ptr) {
    uint32_t address = (uint32_t)ptr;
    if (address % PAGE_SIZE != 0) {
        PANIC("PMM: Tried to free an unaligned address!");
    }
    
    int page_index = address / PAGE_SIZE;
    int byte_index = page_index / 8;
    int bit_index = page_index % 8;
    
    memory_bitmap[byte_index] &= ~(1 << bit_index);
}
