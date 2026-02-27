#include "../include/idt.h"
#include "../include/isr.h"

idt_gate_t idt[IDT_ENTRIES];
idt_register_t idt_reg;

void set_idt_gate(int n, uint32_t handler) {
    idt[n].low_offset = low_16(handler);
    idt[n].sel = KERNEL_CS;
    idt[n].always0 = 0;
    idt[n].flags = 0x8E; 
    idt[n].high_offset = high_16(handler);
}

void set_idt_gate_user(int n, uint32_t handler) {
    idt[n].low_offset = low_16(handler);
    idt[n].sel = KERNEL_CS;
    idt[n].always0 = 0;
    // 0xEE = 1110 1110 (Present, Ring 3 DPL, 32-bit Interrupt Gate)
    // This allows user-space programs to invoke this interrupt via `int`
    idt[n].flags = 0xEE; 
    idt[n].high_offset = high_16(handler);
}

void set_idt() {
    idt_reg.base = (uint32_t) &idt;
    idt_reg.limit = IDT_ENTRIES * sizeof(idt_gate_t) - 1;
    // Load the IDT using assembly wrapper
    __asm__ __volatile__("lidtl (%0)" : : "r" (&idt_reg));
}
