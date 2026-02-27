#ifndef SCREEN_H
#define SCREEN_H

#define VIDEO_ADDRESS 0xA0000
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 200

// Common VGA Mode 13h Colors (0-255)
#define COLOR_BLACK 0
#define COLOR_BLUE 1
#define COLOR_GREEN 2
#define COLOR_CYAN 3
#define COLOR_RED 4
#define COLOR_MAGENTA 5
#define COLOR_BROWN 6
#define COLOR_LIGHT_GREY 7
#define COLOR_DARK_GREY 8
#define COLOR_LIGHT_BLUE 9
#define COLOR_LIGHT_GREEN 10
#define COLOR_LIGHT_CYAN 11
#define COLOR_LIGHT_RED 12
#define COLOR_LIGHT_MAGENTA 13
#define COLOR_YELLOW 14
#define COLOR_WHITE 15

// Public kernel API
void clear_screen(void);
void kprint_at(const char* message, int col, int row);
void kprint(const char* message);
void kprint_backspace(void);
void draw_mouse_cursor(int x, int y, int left_click, int right_click);
void reset_mouse_cursor_bg(void);
void draw_rect(int x, int y, int width, int height, unsigned char color);
void draw_char_px(char c, int px, int py, unsigned char fg_color, unsigned char bg_color);
void swap_buffers(void);
void put_pixel(int x, int y, unsigned char color);

// VGA Palette Programming
void vga_set_palette_entry(unsigned char index, unsigned char r, unsigned char g, unsigned char b);

// Shared framebuffer for user-space access
extern unsigned char* back_buffer;

#endif
