#include "../include/mouse.h"
#include "../include/ports.h"
#include "../include/isr.h"
#include "../include/screen.h"
#include "../include/window.h"

volatile int mouse_x = 40;
volatile int mouse_y = 12;
volatile int mouse_left_click = 0;
volatile int mouse_right_click = 0;
volatile int mouse_event_received = 0;
uint8_t mouse_cycle = 0;
uint8_t mouse_byte[3];

// Wait for the mouse to be ready for read/write
void mouse_wait(uint8_t a_type) {
    uint32_t _time_out = 100000; // prevent absolute hang
    if (a_type == 0) {
        // Read: Wait until bit 0 of status register is 1
        while (_time_out--) {
            if ((port_byte_in(0x64) & 1) == 1) return;
        }
    } else {
        // Write: Wait until bit 1 of status register is 0
        while (_time_out--) {
            if ((port_byte_in(0x64) & 2) == 0) return;
        }
    }
}

void mouse_write(uint8_t a_write) {
    // Tell keyboard controller we want to send to mouse
    mouse_wait(1);
    port_byte_out(0x64, 0xD4);
    
    // Write payload
    mouse_wait(1);
    port_byte_out(0x60, a_write);
}

uint8_t mouse_read() {
    mouse_wait(0);
    return port_byte_in(0x60);
}

static uint32_t mouse_callback(registers_t *regs) {
    uint8_t status = port_byte_in(0x64);
    while (status & 0x01) {
        uint8_t mouse_in = port_byte_in(0x60);
        switch(mouse_cycle) {
            case 0:
                mouse_byte[0] = mouse_in;
                if (!(mouse_in & 0x08)) return (uint32_t)regs;
                mouse_cycle++;
                break;
            case 1:     // Bit 3 MUST be 1. If it's not, we are somehow out of sync. Drop payload.
        if ((mouse_byte[0] & 0x08) == 0) return (uint32_t)regs;

        // Discard packet if overflow is checked
        if (mouse_byte[0] & 0x40 || mouse_byte[0] & 0x80) return (uint32_t)regs;

        int d_x = mouse_byte[1];
        int d_y = mouse_byte[2];

        // Ensure proper sign extension if delta is negative
        if (mouse_byte[0] & 0x10) d_x |= 0xFFFFFF00;
        if (mouse_byte[0] & 0x20) d_y |= 0xFFFFFF00;
                mouse_byte[1] = mouse_in;
                mouse_cycle++;
                break;
            case 2:
                mouse_byte[2] = mouse_in;
                mouse_cycle = 0;
                
                int dx = mouse_byte[1] - ((mouse_byte[0] << 4) & 0x100);
                int dy = mouse_byte[2] - ((mouse_byte[0] << 3) & 0x100);
                
                mouse_x += dx;
                mouse_y -= dy; // Y is inverted

                // Clamp to screen
                if (mouse_x < 0) mouse_x = 0;
                if (mouse_y < 0) mouse_y = 0;
                if (mouse_x > SCREEN_WIDTH - 10) mouse_x = SCREEN_WIDTH - 10;
                if (mouse_y > SCREEN_HEIGHT - 15) mouse_y = SCREEN_HEIGHT - 15;
                
                mouse_left_click = mouse_byte[0] & 0x01;
                mouse_right_click = (mouse_byte[0] & 0x02) >> 1;
                mouse_event_received = 1;
                
                break;
        }
        status = port_byte_in(0x64);
    }
    
    return (uint32_t)regs;
}

void init_mouse() {
    uint8_t _status;

    // Enable the auxiliary mouse device pass-through
    mouse_wait(1);
    port_byte_out(0x64, 0xA8);

    // Fetch Compaq Status Byte
    mouse_wait(1);
    port_byte_out(0x64, 0x20);
    mouse_wait(0);
    
    // Set bit 1 to enable IRQ12 interrupt
    _status = (port_byte_in(0x60) | 2); 
    
    // Write new Status Byte
    mouse_wait(1);
    port_byte_out(0x64, 0x60);
    mouse_wait(1);
    port_byte_out(0x60, _status);

    // Tell the mouse to use default settings
    mouse_write(0xF6);
    mouse_read();  // Read Acknowledge

    // Enable Data Reporting
    mouse_write(0xF4);
    mouse_read();  // Read Acknowledge

    // Register our callback function to IRQ 12
    register_interrupt_handler(44, mouse_callback); 
}
