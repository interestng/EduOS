#ifndef KEYBOARD_QUEUE_H
#define KEYBOARD_QUEUE_H

#include <stdint.h>

// Key event structure for the input queue.
// Stores raw PS/2 scancodes with press/release state.
typedef struct {
    uint8_t scancode;  // Raw PS/2 Set 1 scancode (without the 0x80 break bit)
    int pressed;       // 1 = key down, 0 = key up
} KeyEvent;

#define KB_QUEUE_SIZE 64

// Pop the next key event from the queue.
// Returns 1 if an event was available, 0 if queue is empty.
int kb_queue_pop(uint8_t* scancode, int* pressed);

// Push a key event into the queue. Called from the IRQ1 handler.
void kb_queue_push(uint8_t scancode, int pressed);

#endif
