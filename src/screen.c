#include "../include/screen.h"
#include "../include/ports.h"
#include "../include/font.h"
#include "../include/string.h"

// In VGA Mode 13h, video memory starts at 0xA0000.
// There are no character cells, just 320x200 bytes, each representing 1 pixel color.
unsigned char* vga = (unsigned char*) 0xA0000;

// Double Buffering: We draw everything here first to prevent flickering, 
// then copy it all to the VGA memory in one go.
// We assign this to 0x50000 (320KB mark) in RAM to prevent it from overwriting our kernel or GDT.
unsigned char* back_buffer = (unsigned char*) 0x50000;

#include "../include/window.h"

// Cursor tracking for the Terminal Window
int cursor_col = 0;
int cursor_row = 0;

// The Terminal Window bounds calculated dynamically based on its resizable size.
#define MAX_COLS ((windows[0].width - 4) / 9)
#define MAX_ROWS ((windows[0].height - 16) / 10)

// --- Pixel Drawing Primitives --- //

void put_pixel(int x, int y, unsigned char color) {
    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
        back_buffer[y * SCREEN_WIDTH + x] = color;
    }
}

void swap_buffers() {
    // Copy the entire 64,000 byte back buffer to the actual video RAM
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        vga[i] = back_buffer[i];
    }
}

void vga_set_palette_entry(unsigned char index, unsigned char r, unsigned char g, unsigned char b) {
    // VGA DAC expects 6-bit color values (0-63), but callers pass 8-bit (0-255).
    // Shift right by 2 to convert.
    port_byte_out(0x3C8, index);
    port_byte_out(0x3C9, r >> 2);
    port_byte_out(0x3C9, g >> 2);
    port_byte_out(0x3C9, b >> 2);
}

void draw_rect(int x, int y, int width, int height, unsigned char color) {
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            put_pixel(x + j, y + i, color);
        }
    }
}

void clear_screen() {
    // Only clear the Terminal Window's inner area, not the whole screen
    for (int y = windows[0].y + 15; y < windows[0].y + windows[0].height; y++) {
        for (int x = windows[0].x + 1; x < windows[0].x + windows[0].width - 1; x++) {
            if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
                back_buffer[y * SCREEN_WIDTH + x] = COLOR_WINDOW_BG;
            }
        }
    }
    cursor_col = 0;
    cursor_row = 0;
}

// --- Font Rendering --- //

void draw_char_px(char c, int px, int py, unsigned char fg_color, unsigned char bg_color) {
    // Get the 8x8 bitmap for this character
    const uint8_t* glyph = font8x8_basic[(int)c];

    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            // Check if the bit is set at (x, y)
            // The font arrays usually map the MSB (Most Significant Bit) to the left-most pixel (x=0)
            if (glyph[y] & (1 << (7 - x))) {
                put_pixel(px + x, py + y, fg_color);
            } else {
                // We only draw the background if it's not a transparent request (e.g. bg_color == -1)
                // For simplicity now, we'll assume solid backgrounds.
                put_pixel(px + x, py + y, bg_color);
            }
        }
    }
}

void draw_char(char c, int col, int row, unsigned char fg_color, unsigned char bg_color) {
    int pixel_x = col * 9;
    int pixel_y = row * 10;
    draw_char_px(c, pixel_x, pixel_y, fg_color, bg_color);
}

void scroll() {
    // Copy pixels up inside the Terminal Window bounds
    int term_x = windows[0].x + 1;
    int term_y = windows[0].y + 15;
    int term_w = windows[0].width - 2;
    int term_h = windows[0].height - 16;
    
    // Move everything up by 10 pixels
    for (int y = term_y + 10; y < term_y + term_h; y++) {
        for (int x = term_x; x < term_x + term_w; x++) {
            back_buffer[(y - 10) * SCREEN_WIDTH + x] = back_buffer[y * SCREEN_WIDTH + x];
        }
    }
    
    // Clear the bottom row
    for (int y = term_y + term_h - 10; y < term_y + term_h; y++) {
        for (int x = term_x; x < term_x + term_w; x++) {
            back_buffer[y * SCREEN_WIDTH + x] = COLOR_WINDOW_BG;
        }
    }
    cursor_row--;
}

void kprint_char(char c, int col, int row) {
    // Check scrolling
    if (row >= MAX_ROWS) {
        scroll();
        row = MAX_ROWS - 1;
        cursor_row = row;
    }

    if (c == '\n') {
        cursor_col = 0;
        cursor_row++;
    } else {
        // Draw character relative to the Terminal Window (windows[0])
        int px = windows[0].x + 2 + (col * 9);
        int py = windows[0].y + 16 + (row * 10);
        draw_char_px(c, px, py, COLOR_BLACK, COLOR_WINDOW_BG);
        
        cursor_col++;
        if (cursor_col >= MAX_COLS) {
            cursor_col = 0;
            cursor_row++;
        }
    }
}

void kprint_at(const char* message, int col, int row) {
    if (col >= 0 && row >= 0) {
        cursor_col = col;
        cursor_row = row;
    }
    
    int i = 0;
    while (message[i] != '\0') {
        kprint_char(message[i], cursor_col, cursor_row);
        i++;
    }
}

void kprint(const char* message) {
    kprint_at(message, -1, -1);
}

void kprint_backspace() {
    if (cursor_col > 0) {
        cursor_col--;
    } else if (cursor_row > 0) {
        cursor_row--;
        cursor_col = MAX_COLS - 1;
    }

    // Draw a blank space over the old character in the Terminal Window
    int px = windows[0].x + 2 + (cursor_col * 9);
    int py = windows[0].y + 16 + (cursor_row * 10);
    draw_char_px(' ', px, py, COLOR_BLACK, COLOR_WINDOW_BG);
}

// --- Smooth Pixel Mouse Cursor --- //

// We need to save the 7x10 pixel block the mouse is sitting on
// so we don't leave a trail when we move the mouse.
unsigned char mouse_under_buffer[7][10];
int last_mouse_x = -1;
int last_mouse_y = -1;

void reset_mouse_cursor_bg() {
    last_mouse_x = -1;
    last_mouse_y = -1;
}

void restore_mouse_background() {
    if (last_mouse_x < 0 || last_mouse_y < 0) return;
    
    for (int y = 0; y < 10; y++) {
        for (int x = 0; x < 7; x++) {
            put_pixel(last_mouse_x + x, last_mouse_y + y, mouse_under_buffer[x][y]);
        }
    }
}

void save_mouse_background(int mx, int my) {
    for (int y = 0; y < 10; y++) {
        for (int x = 0; x < 7; x++) {
            // Check bounds to avoid reading outside the screen
            if (mx + x < SCREEN_WIDTH && my + y < SCREEN_HEIGHT) {
                // IMPORTANT: Read from the back_buffer, not VGA, to avoid capturing tearing artifacts
                mouse_under_buffer[x][y] = back_buffer[(my + y) * SCREEN_WIDTH + (mx + x)];
            } else {
                mouse_under_buffer[x][y] = COLOR_BLACK;
            }
        }
    }
}

// A small 7x10 binary arrow bitmap
const uint8_t mouse_pointer[] = {
    0b10000000,
    0b11000000,
    0b11100000,
    0b11110000,
    0b11111000,
    0b11111100,
    0b11111110,
    0b11100000,
    0b10110000,
    0b00011000
};

void draw_mouse_cursor(int mx, int my, int left_click, int right_click) {
    // 1. Put back the original pixels that were under the mouse
    restore_mouse_background();

    // 2. Take a snapshot of the new pixels we are about to hover over
    save_mouse_background(mx, my);
    last_mouse_x = mx;
    last_mouse_y = my;

    // 3. Determine arrow color (white default, green left click, red right click)
    unsigned char color = COLOR_WHITE;
    if (left_click) color = COLOR_LIGHT_GREEN;
    else if (right_click) color = COLOR_LIGHT_RED;

    // 4. Draw the pixel arrow
    for (int y = 0; y < 10; y++) {
        for (int x = 0; x < 7; x++) {
            // Read left-to-right (MSB to LSB matching the bitmap literal above)
            if (mouse_pointer[y] & (1 << (7 - x))) {
                put_pixel(mx + x, my + y, color);
            }
        }
    }
}
