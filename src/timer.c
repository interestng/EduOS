#include "../include/timer.h"
#include "../include/ports.h"
#include "../include/isr.h"
#include "../include/screen.h"

volatile uint32_t tick_count = 0;

// The external scheduler function we will implement later
extern uint32_t schedule(uint32_t esp);

static uint32_t timer_callback(registers_t *regs) {
    tick_count++;
    
    // Call the multitask scheduler to swap processes
    // Because the C compiler passes the pointer to the pushed registers,
    // the scheduler can modify regs->eip, regs->esp, etc to swap threads.
    return schedule((uint32_t)regs);
}

void init_timer(uint32_t freq) {
    // Register the timer callback for IRQ0
    register_interrupt_handler(32, timer_callback);

    // Get the PIT value: hardware clock at 1193180 Hz
    uint32_t divisor = PIT_BASE_FREQUENCY / freq;
    
    // Send the command byte (0x36 = Channel 0, Lobyte/Hibyte, Square Wave Mode, 16-bit binary)
    port_byte_out(0x43, 0x36);

    // Divisor has to be sent byte-wise, so split here into upper/lower bytes.
    uint8_t l = (uint8_t)(divisor & 0xFF);
    uint8_t h = (uint8_t)((divisor >> 8) & 0xFF);

    // Send the frequency divisor
    port_byte_out(0x40, l);
    port_byte_out(0x40, h);
}

uint32_t get_tick_count() {
    return tick_count;
}
