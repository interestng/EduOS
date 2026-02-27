#include "../include/isr.h"
#include "../include/idt.h"
#include "../include/ports.h"
#include "../include/serial.h"
#include "../include/panic.h"

isr_t interrupt_handlers[256];

void register_interrupt_handler(uint8_t n, isr_t handler) {
    interrupt_handlers[n] = handler;
}

// Map the PIC (Programmable Interrupt Controller) so IRQs don't conflict with CPU exceptions
void port_wait() { port_byte_out(0x80, 0); }

void pic_remap() {
    uint8_t a1, a2;

    a1 = port_byte_in(0x21); // Save PIC1 data
    a2 = port_byte_in(0xA1); // Save PIC2 data

    port_byte_out(0x20, 0x11);  // Init PIC1 in cascade mode
    port_wait();
    port_byte_out(0xA0, 0x11);  // Init PIC2 in cascade mode
    port_wait();

    port_byte_out(0x21, 0x20);  // PIC1 vector offset 32 (IRQs 0-7 -> Ints 32-39)
    port_wait();
    port_byte_out(0xA1, 0x28);  // PIC2 vector offset 40 (IRQs 8-15 -> Ints 40-47)
    port_wait();

    port_byte_out(0x21, 0x04);  // Tell PIC1 that there is a slave PIC at IRQ2 (0000 0100)
    port_wait();
    port_byte_out(0xA1, 0x02);  // Tell PIC2 its cascade identity (0000 0010)
    port_wait();

    port_byte_out(0x21, 0x01);  // 8086/88 (MCS-80/85) mode
    port_wait();
    port_byte_out(0xA1, 0x01);
    port_wait();

    // Set explicit PIC masks: ONLY enable IRQs that have IDT gates registered.
    // PIC1 (IRQs 0-7): unmask IRQ0 (timer), IRQ1 (keyboard), IRQ2 (cascade to PIC2)
    // PIC2 (IRQs 8-15): unmask IRQ12 (mouse = bit 4 on PIC2)
    port_byte_out(0x21, 0xF8);  // 11111000 = mask 3-7, unmask 0,1,2
    port_byte_out(0xA1, 0xEF);  // 11101111 = mask all except IRQ12
}

void isr_install() {
    // Reprogram the PIC
    pic_remap();

    // Map ALL CPU Exceptions (0-31)
    set_idt_gate(0, (uint32_t)isr0);
    set_idt_gate(1, (uint32_t)isr1);
    set_idt_gate(2, (uint32_t)isr2);
    set_idt_gate(3, (uint32_t)isr3);
    set_idt_gate(4, (uint32_t)isr4);
    set_idt_gate(5, (uint32_t)isr5);
    set_idt_gate(6, (uint32_t)isr6);
    set_idt_gate(7, (uint32_t)isr7);
    set_idt_gate(8, (uint32_t)isr8);
    set_idt_gate(9, (uint32_t)isr9);
    set_idt_gate(10, (uint32_t)isr10);
    set_idt_gate(11, (uint32_t)isr11);
    set_idt_gate(12, (uint32_t)isr12);
    set_idt_gate(13, (uint32_t)isr13);
    set_idt_gate(14, (uint32_t)isr14);
    set_idt_gate(15, (uint32_t)isr15);
    set_idt_gate(16, (uint32_t)isr16);
    set_idt_gate(17, (uint32_t)isr17);
    set_idt_gate(18, (uint32_t)isr18);
    set_idt_gate(19, (uint32_t)isr19);
    set_idt_gate(20, (uint32_t)isr20);
    set_idt_gate(21, (uint32_t)isr21);
    set_idt_gate(22, (uint32_t)isr22);
    set_idt_gate(23, (uint32_t)isr23);
    set_idt_gate(24, (uint32_t)isr24);
    set_idt_gate(25, (uint32_t)isr25);
    set_idt_gate(26, (uint32_t)isr26);
    set_idt_gate(27, (uint32_t)isr27);
    set_idt_gate(28, (uint32_t)isr28);
    set_idt_gate(29, (uint32_t)isr29);
    set_idt_gate(30, (uint32_t)isr30);
    set_idt_gate(31, (uint32_t)isr31);

    // Map Hardware IRQs (32, 33, 44)
    set_idt_gate(32, (uint32_t)irq0);
    set_idt_gate(33, (uint32_t)irq1);
    set_idt_gate(44, (uint32_t)irq12);
    
    // Map Software Interrupt (int 0x80)
    set_idt_gate_user(128, (uint32_t)isr128);

    // Load with ASM
    set_idt();
    klog("IDT installed with all 32 exception gates + IRQs");
}

uint32_t irq_handler(registers_t *r) {
    if (r->int_no >= 40) {
        port_byte_out(0xA0, 0x20); // Reset slave PIC
    }
    port_byte_out(0x20, 0x20);     // Reset master PIC

    // Execute the bound callback
    if (interrupt_handlers[r->int_no] != 0) {
        isr_t handler = interrupt_handlers[r->int_no];
        // If it's the timer (int 32), it returns the new ESP. Otherwise, it just runs.
        if (r->int_no == 32) {
            uint32_t new_esp = handler(r);
            return new_esp;
        } else {
            handler(r);
        }
    }
    
    // Default: return the original ESP
    return (uint32_t)r;
}

static const char *exception_names[] = {
    "Division By Zero", "Debug", "Non Maskable Interrupt", "Breakpoint",
    "Into Detected Overflow", "Out of Bounds", "Invalid Opcode", "No Coprocessor",
    "Double Fault", "Coprocessor Segment Overrun", "Bad TSS", "Segment Not Present",
    "Stack Fault", "General Protection Fault", "Page Fault", "Unknown Interrupt",
    "Coprocessor Fault", "Alignment Check", "Machine Check", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved", "Reserved", "Reserved"
};

void isr_handler(registers_t *r) {
    if (r->int_no < 32) {
        klog("!!! CPU EXCEPTION !!!");
        klog(exception_names[r->int_no]);
        PANIC("CPU Exception Detected! (Fault)");
    } else if (r->int_no == 128) {
        // Syscall interrupt!
        extern void syscall_handler(registers_t *r);
        syscall_handler(r);
    }
}
