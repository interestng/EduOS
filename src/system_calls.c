#include "../include/system_calls.h"
#include "../include/serial.h"
#include "../include/string.h"
#include "../include/screen.h"

// Required for keyboard input globals
extern volatile char last_key_pressed;
extern volatile int user_input_requested;
extern volatile int user_input_ready;
extern char key_buffer[256];

// Helper to format and send the serialized request over the COM1 port
void send_ai_request(const char* action, const char* data) {
    serial_write_string("AI_REQ|");
    serial_write_string(action);
    serial_write_string("|");
    serial_write_string(data);
    serial_write_string("\n");
}

// Blocks and waits for the Host Bridge to send the response back
void wait_for_response(char* buffer, int max_len) {
    int i = 0;
    while (i < max_len - 1) {
        char c = serial_read_char();
        if (c == '\n' || c == '\0') {
            break;
        }
        buffer[i++] = c;
    }
    buffer[i] = '\0';
}

void os_ask_tutor(const char* question, char* response_buffer, int max_buffer_size) {
    send_ai_request("TUTOR", question);
    wait_for_response(response_buffer, max_buffer_size);
}

void os_summarize_topic(const char* topic, char* response_buffer, int max_buffer_size) {
    send_ai_request("SUMMARIZE", topic);
    wait_for_response(response_buffer, max_buffer_size);
}

void os_query_knowledge_base(const char* query, char* response_buffer, int max_buffer_size) {
    send_ai_request("QUERY", query);
    wait_for_response(response_buffer, max_buffer_size);
}

// --- NEW SYSTEM CALLS API --- //

void os_clear_screen(void) {
    clear_screen();
}

void os_print(const char* text) {
    kprint(text);
}

void os_print_color(const char* text, uint8_t color_code) {
    // Basic kprint does not support coloring easily without modifying screen.c a lot.
    // For now, we will draw character by character in the active window.
    extern int cursor_col;
    extern int cursor_row;
    #include "../include/window.h"

    int i = 0;
    while(text[i] != '\0') {
        int px = windows[0].x + 2 + (cursor_col * 9);
        int py = windows[0].y + 16 + (cursor_row * 10);
        draw_char_px(text[i], px, py, color_code, COLOR_WINDOW_BG);
        
        cursor_col++;
        if (cursor_col >= ((windows[0].width - 4) / 9)) {
            cursor_col = 0;
            cursor_row++;
        }
        i++;
    }
}

char os_read_char(void) {
    last_key_pressed = '\0';
    // Halt cpu until a valid character is pressed
    while (last_key_pressed == '\0') {
        __asm__ __volatile__("hlt");
    }
    char c = last_key_pressed;
    last_key_pressed = '\0';
    return c;
}

int os_read_line(char* buffer, int max_length) {
    // Clear the global key_buffer
    key_buffer[0] = '\0';
    user_input_requested = 1;
    user_input_ready = 0;

    // Block until the ENTER key is pressed
    while (user_input_ready == 0) {
        __asm__ __volatile__("hlt");
    }

    user_input_requested = 0;
    
    // Copy the typed contents into the user buffer
    int len = strlen(key_buffer);
    if (len > max_length - 1) len = max_length - 1;
    
    for (int i = 0; i < len; i++) {
        buffer[i] = key_buffer[i];
    }
    buffer[len] = '\0';
    
    // Clear global buffer for next time
    key_buffer[0] = '\0';

    return len;
}

void sys_draw_rect(int x, int y, int width, int height, uint8_t color) {
    draw_rect(x, y, width, height, color);
}
