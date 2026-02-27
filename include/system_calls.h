#ifndef SYSTEM_CALLS_H
#define SYSTEM_CALLS_H

#include <stdint.h>

/* 
 * ==============================================================
 * EduOS System API 
 * ==============================================================
 * This is the high-level API provided to app developers.
 * Students can use these functions to build learning apps without
 * knowing the underlying bare-metal hardware details.
 */

// --- Display API ---
// Clears the screen
void os_clear_screen(void);

// Prints a string to the screen
void os_print(const char* text);

// Prints a string with a specific color
void os_print_color(const char* text, uint8_t color_code);

// Draws a solid filled rectangle on the screen
void sys_draw_rect(int x, int y, int width, int height, uint8_t color);


// --- Input API ---
// Reads a single character from the keyboard
char os_read_char(void);

// Reads a full line of text until the user presses Enter
// Returns the number of characters read
int os_read_line(char* buffer, int max_length);


// --- Education & AI API (Via Serial Bridge) ---
/* 
 * These APIs allow student apps to query external smart systems.
 * The underlying OS implementation will send these via the COM1
 * serial port to the Windows Host Bridge.
 */

// Queries the connected AI tutor. The response is copied into the buffer.
// Example: os_ask_tutor("Explain calculus in simple terms", response_buffer, 512);
void os_ask_tutor(const char* question, char* response_buffer, int max_buffer_size);

// Requests a summary of a topic.
void os_summarize_topic(const char* topic, char* response_buffer, int max_buffer_size);

// Requests generic data (e.g. "What is the capital of France?")
void os_query_knowledge_base(const char* query, char* response_buffer, int max_buffer_size);

#endif
