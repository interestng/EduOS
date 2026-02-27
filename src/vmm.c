#include "../include/vmm.h"
#include "../include/pmm.h"
#include "../include/panic.h"
#include "../include/isr.h"

// The Page Directory requires 4KB alignment. We allocate it from PMM!
uint32_t* page_directory;

// Page Fault Handler
static uint32_t page_fault_handler(registers_t *regs) {
    uint32_t faulting_address;
    __asm__ __volatile__("mov %%cr2, %0" : "=r" (faulting_address));

    int present   = !(regs->err_code & 0x1); // Page not present
    int rw        = regs->err_code & 0x2;    // Write operation?
    int us        = regs->err_code & 0x4;    // Processor was in user-mode?
    int reserved  = regs->err_code & 0x8;    // Overwritten CPU-reserved bits of page entry?
    int id        = regs->err_code & 0x10;   // Caused by an instruction fetch?

    klog("PAGE FAULT DETECTED!");
    // We cannot print dynamic addresses with klog easily here, so we just log the bits
    
    if (present) klog("  Present: NO"); else klog("  Present: YES");
    if (rw) klog("  Access: Write"); else klog("  Access: Read");
    if (us) klog("  Mode: User"); else klog("  Mode: Supervisor");
    if (reserved) klog("  Reserved bits overwritten");
    if (id) klog("  Instruction fetch");

    // Print faulting address in hex
    char hex_addr[11] = "0x00000000";
    uint32_t temp = faulting_address;
    for (int i = 9; i >= 2; i--) {
        int nibble = temp & 0xF;
        if (nibble < 10) hex_addr[i] = '0' + nibble;
        else hex_addr[i] = 'A' + (nibble - 10);
        temp >>= 4;
    }
    klog("  Faulting Address:");
    klog(hex_addr);

    PANIC("PAGE FAULT! Illegal Memory Access.");
    while(1); // Should not be reached due to PANIC, but good practice for non-returning functions
    
    return (uint32_t)regs; // This return is technically unreachable after PANIC
}

void init_vmm() {
    // 1. Allocate a 4KB page for the Page Directory
    page_directory = (uint32_t*)pmm_alloc_page();
    
    // 2. Clear the Page Directory (mark everything not present)
    for (int i = 0; i < 1024; i++) {
        // attribute: supervisor level, read/write, not present.
        page_directory[i] = 0x00000002;
    }
    
    // 3. Identity Map the first 32MB of memory
    // 32MB / 4MB per Page Table = 8 Page Tables
    for (int i = 0; i < 8; i++) {
        uint32_t* page_table = (uint32_t*)pmm_alloc_page();
        
        for (int j = 0; j < 1024; j++) {
            // Calculate physical address
            uint32_t mem_addr = (i * 1024 + j) * PAGE_SIZE;
            
            // attribute: user, read/write, present.
            page_table[j] = mem_addr | 7; 
        }
        
        // Add the page table to the page directory
        // attribute: user, read/write, present.
        page_directory[i] = ((uint32_t)page_table) | 7;
    }
    
    // 4. Register Page Fault Handler (Interrupt 14)
    register_interrupt_handler(14, page_fault_handler);

    // 5. Load Page Directory Base Register (CR3) and Enable Paging (CR0)
    __asm__ __volatile__("mov %0, %%cr3" :: "r"(page_directory));
    
    uint32_t cr0;
    __asm__ __volatile__("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000; // Set the Paging Bit (Bit 31)
    __asm__ __volatile__("mov %0, %%cr0" :: "r"(cr0));

    klog("VMM Initialized: Paging is ENABLED.");
}
