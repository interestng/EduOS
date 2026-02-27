// doomgeneric_eduos.c — EduOS Platform Binding for Doom
// Implements the 6 functions doomgeneric requires to run on our custom OS.

#include "doomgeneric.h"
#include "doomkeys.h"
#include "../libc/syscall.h"
#include "../libc/string.h"
#include "../libc/stdio.h"

// Our VGA back buffer (shared with kernel via syscall)
static unsigned char* framebuffer = 0;

// --- PS/2 Scancode to Doom Key Translation --- //

static unsigned char scancode_to_doomkey(unsigned char scancode) {
    switch (scancode) {
        // Arrow keys
        case 0x48: return KEY_UPARROW;
        case 0x50: return KEY_DOWNARROW;
        case 0x4B: return KEY_LEFTARROW;
        case 0x4D: return KEY_RIGHTARROW;
        
        // Control keys
        case 0x1D: return KEY_FIRE;       // Ctrl = Fire
        case 0x38: return KEY_RALT;       // Alt = Strafe modifier
        case 0x2A: return KEY_RSHIFT;     // Left Shift = Run
        case 0x36: return KEY_RSHIFT;     // Right Shift = Run
        case 0x39: return KEY_USE;        // Space = Use/Open
        case 0x01: return KEY_ESCAPE;     // Escape
        case 0x1C: return KEY_ENTER;      // Enter
        case 0x0F: return KEY_TAB;        // Tab = Automap
        
        // F-keys
        case 0x3B: return KEY_F1;
        case 0x3C: return KEY_F2;
        case 0x3D: return KEY_F3;
        case 0x3E: return KEY_F4;
        case 0x3F: return KEY_F5;
        case 0x40: return KEY_F6;
        case 0x41: return KEY_F7;
        case 0x42: return KEY_F8;
        case 0x43: return KEY_F9;
        case 0x44: return KEY_F10;
        case 0x57: return KEY_F11;
        case 0x58: return KEY_F12;
        
        // Number keys (for weapon selection)
        case 0x02: return '1';
        case 0x03: return '2';
        case 0x04: return '3';
        case 0x05: return '4';
        case 0x06: return '5';
        case 0x07: return '6';
        case 0x08: return '7';
        case 0x09: return '8';
        
        // Letter keys (for Doom cheats and menu)
        case 0x1E: return 'a';
        case 0x30: return 'b';
        case 0x2E: return 'c';
        case 0x20: return 'd';
        case 0x12: return 'e';
        case 0x21: return 'f';
        case 0x22: return 'g';
        case 0x23: return 'h';
        case 0x17: return 'i';
        case 0x24: return 'j';
        case 0x25: return 'k';
        case 0x26: return 'l';
        case 0x32: return 'm';
        case 0x31: return 'n';
        case 0x18: return 'o';
        case 0x19: return 'p';
        case 0x10: return 'q';
        case 0x13: return 'r';
        case 0x1F: return 's';
        case 0x14: return 't';
        case 0x16: return 'u';
        case 0x2F: return 'v';
        case 0x11: return 'w';
        case 0x2D: return 'x';
        case 0x15: return 'y';
        case 0x2C: return 'z';
        
        // Special keys
        case 0x0C: return KEY_MINUS;  // - key
        case 0x0D: return KEY_EQUALS; // = key
        case 0x0E: return KEY_BACKSPACE;
        
        default: return 0; // Unknown key
    }
}

// --- Platform Functions --- //

void DG_Init() {
    // Get the shared VGA framebuffer from the kernel
    framebuffer = (unsigned char*)_sys_mmap_fb();
    
    // Note: VGA palette will be set by Doom when it loads the PLAYPAL lump.
    // Doom calls I_SetPalette which we hook to program the VGA DAC.
    printf("DG_Init: EduOS Doom port initialized\n");
}

void DG_DrawFrame() {
    // doomgeneric renders to DG_ScreenBuffer.
    // In CMAP256 mode, this is already 320x200 uint8_t indexed pixels.
    // We just copy them directly to our VGA back buffer!
    if (framebuffer && DG_ScreenBuffer) {
        memcpy(framebuffer, DG_ScreenBuffer, DOOMGENERIC_RESX * DOOMGENERIC_RESY);
    }
    
    // Flip the back buffer to VGA
    _sys_swap_buffers();
}

uint32_t DG_GetTicksMs() {
    // Our PIT timer runs at 100Hz = 10ms per tick
    return (uint32_t)_sys_getticks() * 10;
}

void DG_SleepMs(uint32_t ms) {
    uint32_t target = DG_GetTicksMs() + ms;
    while (DG_GetTicksMs() < target) {
        // Busy wait - Maybe add CPU Yielding later idk
    }
}

int DG_GetKey(int* pressed, unsigned char* doomKey) {
    int is_pressed;
    unsigned char scancode;
    
    int result = _sys_getkey(&is_pressed, &scancode);
    if (!result) return 0; // No key event available
    
    unsigned char key = scancode_to_doomkey(scancode);
    if (key == 0) return 0; // Unknown scancode
    
    *pressed = is_pressed;
    *doomKey = key;
    return 1;
}

void DG_SetWindowTitle(const char* title) {
    // We don't have a window title bar for Doom — it runs fullscreen
    // Just log it for debugging
    printf("Doom: %s\n", title);
}

int main(int argc, char** argv) {
    // Doom expects at least argv[0] to be the program name
    char* fake_argv[] = { "doom", NULL };
    doomgeneric_Create(1, fake_argv);
    
    while (1) {
        doomgeneric_Tick();
    }
    
    return 0;
}
