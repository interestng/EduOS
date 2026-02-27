#include "../include/panic.h"
#include "../include/screen.h"
#include "../include/serial.h"

// Convert an integer to a string (hex for pointers, dec for lines)
// We'll write a small local helper since we don't have sprint
static void itoa_simple(int n, char* str) {
    int i = 0;
    if (n == 0) {
        str[i++] = '0';
        str[i] = '\0';
        return;
    }
    
    // We only need positive integers for line numbers
    int temp = n;
    while (temp > 0) {
        temp /= 10;
        i++;
    }
    str[i] = '\0';
    
    while (n > 0) {
        str[--i] = (n % 10) + '0';
        n /= 10;
    }
}

void kernel_panic(const char* message, const char* file, int line) {
    // 1. Wipe the screen RED for maximum visibility
    // Standard VGA 256-color palette: 4 = Dark Red
    draw_rect(0, 0, 320, 200, 4); 
    
    // 2. Draw white text
    int y = 20;
    int x = 20;
    int i;
    
    // Title
    const char* title = "=== KERNEL PANIC ===";
    i = 0;
    while (title[i] != '\0') {
        draw_char_px(title[i], x + (i * 9), y, 15, 4); // 15=White, 4=Red
        i++;
    }
    y += 20;
    
    // Message
    i = 0;
    while (message[i] != '\0') {
        draw_char_px(message[i], x + (i * 9), y, 15, 4);
        i++;
    }
    y += 20;
    
    // File
    const char* file_lbl = "File: ";
    i = 0;
    while (file_lbl[i] != '\0') {
        draw_char_px(file_lbl[i], x + (i * 9), y, 15, 4);
        i++;
    }
    int offset = i * 9;
    i = 0;
    while (file[i] != '\0') {
        draw_char_px(file[i], x + offset + (i * 9), y, 15, 4);
        i++;
    }
    y += 15;
    
    // Line
    const char* line_lbl = "Line: ";
    i = 0;
    while (line_lbl[i] != '\0') {
        draw_char_px(line_lbl[i], x + (i * 9), y, 15, 4);
        i++;
    }
    offset = i * 9;
    
    char line_str[16];
    itoa_simple(line, line_str);
    i = 0;
    while (line_str[i] != '\0') {
        draw_char_px(line_str[i], x + offset + (i * 9), y, 15, 4);
        i++;
    }
    
    y += 30;
    const char* halt_msg = "System Halted. Please restart.";
    i = 0;
    while (halt_msg[i] != '\0') {
        draw_char_px(halt_msg[i], x + (i * 9), y, 14, 4); // 14=Yellow
        i++;
    }

    // 3. Immediately swap buffers to make sure the panic is visible
    swap_buffers();

    // 4. Halt the CPU permanently
    while (1) {
        __asm__ __volatile__("cli; hlt");
    }
}

void klog(const char* message) {
    serial_write_string("[KLOG] ");
    serial_write_string(message);
    serial_write_string("\r\n");
}
