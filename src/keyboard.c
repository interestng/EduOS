#include "../include/keyboard.h"
#include "../include/keyboard_queue.h"
#include "../include/ports.h"
#include "../include/isr.h"
#include "../include/screen.h"
#include "../include/string.h"
#include "../include/kernel.h"

#define BACKSPACE 0x0E
#define ENTER 0x1C

char key_buffer[256];

#define SC_MAX 57

static int shift_pressed = 0;
static int capslock_pressed = 0;
static int ctrl_pressed = 0;

volatile char last_key_pressed = 0;
volatile int user_input_requested = 0;
volatile int user_input_ready = 0;

// --- Keyboard Event Queue (Ring Buffer) --- //
static KeyEvent kb_queue[KB_QUEUE_SIZE];
static int kb_queue_head = 0;  // Next write position
static int kb_queue_tail = 0;  // Next read position

void kb_queue_push(uint8_t scancode, int pressed) {
    int next_head = (kb_queue_head + 1) % KB_QUEUE_SIZE;
    if (next_head == kb_queue_tail) {
        // Queue full — drop oldest event
        kb_queue_tail = (kb_queue_tail + 1) % KB_QUEUE_SIZE;
    }
    kb_queue[kb_queue_head].scancode = scancode;
    kb_queue[kb_queue_head].pressed = pressed;
    kb_queue_head = next_head;
}

int kb_queue_pop(uint8_t* scancode, int* pressed) {
    if (kb_queue_head == kb_queue_tail) return 0; // Empty
    *scancode = kb_queue[kb_queue_tail].scancode;
    *pressed = kb_queue[kb_queue_tail].pressed;
    kb_queue_tail = (kb_queue_tail + 1) % KB_QUEUE_SIZE;
    return 1;
}

// --- IRQ1 Handler --- //

static uint32_t keyboard_callback(registers_t *regs) {
    uint8_t scancode = port_byte_in(0x60);
    
    // Always push raw events into the queue (for Doom and other apps)
    if (scancode & 0x80) {
        // Break code (key released)
        uint8_t make_code = scancode & 0x7F;
        kb_queue_push(make_code, 0);
        
        // Update modifier state
        if (make_code == 0x2A || make_code == 0x36) shift_pressed = 0;
        else if (make_code == 0x1D) ctrl_pressed = 0;
        return (uint32_t)regs;
    }
    
    // Make code (key pressed)
    kb_queue_push(scancode, 1);

    // If an application is running, it handles its own input. Let it consume the queue,
    // and skip our built-in OS terminal handling.
    extern volatile int doom_running;
    if (doom_running) return (uint32_t)regs;

    // --- Modifier keys (don't produce characters) --- //
    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = 1;
        return (uint32_t)regs;
    } else if (scancode == 0x1D) {
        ctrl_pressed = 1;
        return (uint32_t)regs;
    } else if (scancode == 0x3A) {
        capslock_pressed = !capslock_pressed;
        return (uint32_t)regs;
    }

    if (scancode > SC_MAX) return (uint32_t)regs;

    // --- Character mapping for shell input --- //
    char const sc_ascii_lower[] = {
        '\0', '\0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\0',
        '\0', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
        '\0', 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', '\0',
        '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', '\0', '\0', '\0', ' '
    };
    char const sc_ascii_upper[] = {
        '\0', '\0', '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\0',
        '\0', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
        '\0', 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', '\0',
        '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', '\0', '\0', '\0', ' '
    };

    if (scancode == BACKSPACE) {
        if (ctrl_pressed) {
            while (strlen(key_buffer) > 0) {
                backspace(key_buffer);
                kprint_backspace();
            }
        } else {
            if (strlen(key_buffer) > 0) {
                backspace(key_buffer);
                kprint_backspace();
            }
        }
    } else if (scancode == ENTER) {
        kprint("\n");
        if (user_input_requested) {
            user_input_ready = 1;
        } else {
            execute_command(key_buffer);
            key_buffer[0] = '\0';
        }
    } else {
        char letter_lower = sc_ascii_lower[(int)scancode];
        char letter = '\0';
        
        if (letter_lower >= 'a' && letter_lower <= 'z') {
            if (shift_pressed ^ capslock_pressed) {
                letter = sc_ascii_upper[(int)scancode];
            } else {
                letter = letter_lower;
            }
        } else {
            if (shift_pressed) {
                letter = sc_ascii_upper[(int)scancode];
            } else {
                letter = letter_lower;
            }
        }

        if (ctrl_pressed && letter != '\0') {
            if (letter_lower == 'c') {
                kprint("^C\n> ");
                key_buffer[0] = '\0';
            } else if (letter_lower == 'v') {
                kprint("^V\n> ");
            } else if (letter_lower == 'a') {
                kprint("^A\n> ");
            }
            return (uint32_t)regs;
        }

        if (letter != '\0') {
            last_key_pressed = letter;
            char str[2] = {letter, '\0'};
            append(key_buffer, letter);
            kprint(str);
        }
    }
    
    return (uint32_t)regs;
}

void init_keyboard() {
    register_interrupt_handler(33, keyboard_callback);
}

