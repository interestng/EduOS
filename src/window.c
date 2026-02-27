#include "../include/window.h"
#include "../include/screen.h"
#include "../include/string.h"
#include "../include/panic.h"

Window windows[MAX_WINDOWS];
int window_count = 0;

#define MAX_DESKTOP_ICONS 16
DesktopIcon desktop_icons[MAX_DESKTOP_ICONS];
int desktop_icon_count = 0;

// Exported for the kernel click handler
DesktopIcon* get_desktop_icon(int index) {
    if (index >= 0 && index < desktop_icon_count) {
        return &desktop_icons[index];
    }
    return 0;
}

void add_default_icons(void) {
    desktop_icon_count = 0;
    
    DesktopIcon doom = { .x = 100, .y = 150, .w = 32, .h = 32 };
    
    // Manual strcpy to avoid linking issues with full libc strncpy inside the kernel yet
    const char* t = "DOOM";
    int i = 0;
    while(t[i] && i < ICON_TITLE_MAX - 1) { doom.title[i] = t[i]; i++; }
    doom.title[i] = '\0';
    
    const char* e = "DOOM.ELF";
    i = 0;
    while(e[i] && i < ICON_PATH_MAX - 1) { doom.exe_name[i] = e[i]; i++; }
    doom.exe_name[i] = '\0';
    
    desktop_icons[desktop_icon_count++] = doom;
    klog("Desktop: Doom shortcut initialized at (100, 150)");
}

void draw_desktop_icon(const DesktopIcon *icon) {
    klog("Drawing desktop icon...");
    // Fill background (RED for visibility test)
    draw_rect(icon->x, icon->y, icon->w, icon->h, COLOR_RED); 
    
    // Draw simple border (Black)
    draw_rect(icon->x, icon->y, icon->w, 1, COLOR_BORDER);
    draw_rect(icon->x, icon->y + icon->h - 1, icon->w, 1, COLOR_BORDER);
    draw_rect(icon->x, icon->y, 1, icon->h, COLOR_BORDER);
    draw_rect(icon->x + icon->w - 1, icon->y, 1, icon->h, COLOR_BORDER);
    
    // Draw "D" inside the icon as a primitive logo
    draw_char_px('D', icon->x + 12, icon->y + 10, COLOR_TITLE_BAR, COLOR_WHITE);
    draw_char_px('M', icon->x + 12 + 8, icon->y + 10, COLOR_TITLE_BAR, COLOR_WHITE);

    // Draw label centered under icon
    // Label length in pixels roughly: length * 8
    int len = 0;
    while(icon->title[len]) len++;
    int label_w = len * 8;
    int label_x = icon->x + (icon->w / 2) - (label_w / 2);
    int label_y = icon->y + icon->h + 4;
    
    for (int j = 0; j < len; j++) {
        draw_char_px(icon->title[j], label_x + (j * 8), label_y, COLOR_TITLE_TXT, COLOR_DESKTOP_BG);
    }
}

int handle_desktop_click(int mx, int my) {
    for (int i = 0; i < desktop_icon_count; ++i) {
        DesktopIcon *ic = &desktop_icons[i];
        if (mx >= ic->x && mx < ic->x + ic->w &&
            my >= ic->y && my < ic->y + ic->h) {
            return i;
        }
    }
    return -1;
}

void init_window_manager() {
    window_count = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        windows[i].is_active = 0;
        windows[i].is_dragging = 0;
        windows[i].is_resizing = 0;
    }
    add_default_icons();
}

int create_window(const char* title, int x, int y, int width, int height) {
    if (window_count >= MAX_WINDOWS) return -1;

    int id = window_count;
    windows[id].id = id;
    windows[id].x = x;
    windows[id].y = y;
    windows[id].width = width;
    windows[id].height = height;
    
    // Copy the title string (up to 31 chars safely)
    int i = 0;
    while (title[i] != '\0' && i < 31) {
        windows[id].title[i] = title[i];
        i++;
    }
    windows[id].title[i] = '\0';
    
    // Make this the active window by default
    for (int j = 0; j < window_count; j++) {
        windows[j].is_active = 0;
    }
    windows[id].is_active = 1;
    windows[id].is_dragging = 0;
    windows[id].is_resizing = 0;

    window_count++;
    return id;
}

// --- Rendering Logic --- //

void draw_window(Window* w) {
    // 1. Draw the main window background and black border
    draw_rect(w->x, w->y, w->width, w->height, COLOR_BORDER);
    draw_rect(w->x + 1, w->y + 1, w->width - 2, w->height - 2, COLOR_WINDOW_BG);

    // 2. Draw the Title bar (top 15 pixels)
    int titlebar_color = w->is_active ? COLOR_TITLE_BAR : COLOR_DARK_GREY;
    draw_rect(w->x + 1, w->y + 1, w->width - 2, 12, titlebar_color);

    // 3. Draw the Window Title Text
    int text_x = w->x + 3;
    int text_y = w->y + 2; // Keep it centered in the 12px title bar
    
    int i = 0;
    while (w->title[i] != '\0') {
        int char_px = text_x + (i * 9); // Add 9 pixels of width per char
        
        // Only draw if it fits horizontally inside the title bar
        if (char_px + 9 < w->x + w->width) {
            draw_char_px(w->title[i], char_px, text_y, COLOR_TITLE_TXT, titlebar_color);
        }
        i++;
    }
    
    // 4. Draw Specific Inner Content for the "System Settings" window (ID 1)
    if (w->id == 1) {
        int content_x = w->x + 5;
        int content_y = w->y + 20; // Just below title bar
        
        // Mock Label 1
        const char* label1 = "Resolution: 320x200";
        int j = 0;
        while (label1[j] != '\0') {
            draw_char_px(label1[j], content_x + (j * 9), content_y, COLOR_BLACK, COLOR_WINDOW_BG);
            j++;
        }
        
        // Mock Label 2
        content_y += 15;
        const char* label2 = "Color Depth: 8-bit";
        j = 0;
        while (label2[j] != '\0') {
            draw_char_px(label2[j], content_x + (j * 9), content_y, COLOR_BLACK, COLOR_WINDOW_BG);
            j++;
        }

        // Mock Button
        content_y += 20;
        draw_rect(content_x, content_y, 80, 15, COLOR_DARK_GREY);
        const char* btn = "Apply";
        j = 0;
        while (btn[j] != '\0') {
            draw_char_px(btn[j], content_x + 5 + (j * 9), content_y + 3, COLOR_WHITE, COLOR_DARK_GREY);
            j++;
        }
    }
    
    // 5. Draw the Resize Handle in the bottom-right corner
    draw_rect(w->x + w->width - 8, w->y + w->height - 8, 8, 8, COLOR_DARK_GREY);
}

void render_desktop() {
    // 0. The entire screen is changing, invalidate the old mouse background
    reset_mouse_cursor_bg();

    // 1. Draw solid background
    draw_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, COLOR_DESKTOP_BG);
    
    // 1.5 Draw desktop icons
    for (int i = 0; i < desktop_icon_count; i++) {
        draw_desktop_icon(&desktop_icons[i]);
    }

    // 2. Draw Taskbar at bottom (20 pixels)
    draw_rect(0, SCREEN_HEIGHT - 20, SCREEN_WIDTH, 20, COLOR_TASKBAR);
    draw_rect(3, SCREEN_HEIGHT - 17, 30, 14, COLOR_LIGHT_GREY); // Fake "START" button

    // 3. Draw all windows (Back to Front)
    // inactive windows first
    for (int i = 0; i < window_count; i++) {
        if (!windows[i].is_active) {
            draw_window(&windows[i]);
        }
    }
    
    // Active window on top
    for (int i = 0; i < window_count; i++) {
        if (windows[i].is_active) {
            draw_window(&windows[i]);
            break;
        }
    }
}

// --- Window Input Handling --- //

void handle_window_click(int mouse_x, int mouse_y, int left_click) {
    if (!left_click) {
        // Drop all dragging if the mouse is released
        for (int i = 0; i < window_count; i++) {
            windows[i].is_dragging = 0;
            windows[i].is_resizing = 0;
        }
        return;
    }

    // We check windows from front to back to see which one was clicked
    // The active window is drawn last, so we check it first
    int clicked_id = -1;

    for (int i = window_count - 1; i >= 0; i--) {
        Window* w = &windows[i];
        
        // Is the mouse inside this window's bounding box?
        if (mouse_x >= w->x && mouse_x <= w->x + w->width &&
            mouse_y >= w->y && mouse_y <= w->y + w->height) {
            
            clicked_id = w->id;
            
            // Did they click the resize handle in the bottom right? (8x8 box)
            if (mouse_x >= w->x + w->width - 8 && mouse_y >= w->y + w->height - 8) {
                w->is_resizing = 1;
                w->drag_start_x = mouse_x;
                w->drag_start_y = mouse_y;
            }
            // Did they click the title bar specifically? (top 15 pixels)
            else if (mouse_y <= w->y + 15) {
                w->is_dragging = 1;
                w->drag_start_x = mouse_x - w->x;
                w->drag_start_y = mouse_y - w->y;
            }
            break; // Stop checking windows underneath
        }
    }

    // If a window was clicked, bring it to the front (make it active)
    if (clicked_id != -1) {
        // We simulate "bringing to front" by making everything inactive,
        // and then making the clicked one active. 
        // In our simple renderer, active is always drawn last (on top).
        for (int i = 0; i < window_count; i++) {
            windows[i].is_active = 0;
        }
        windows[clicked_id].is_active = 1;
        // Redraw to show the new active title bar color
        render_desktop();
    }
}

void handle_window_drag(int mouse_x, int mouse_y) {
    for (int i = 0; i < window_count; i++) {
        Window* w = &windows[i];
        if (w->is_resizing) {
            // Resize the window based on how far the mouse moved
            int dx = mouse_x - w->drag_start_x;
            int dy = mouse_y - w->drag_start_y;
            
            w->width += dx;
            w->height += dy;
            
            // Enforce minimum window sizes (e.g. 50x30)
            if (w->width < 80) w->width = 80;
            if (w->height < 50) w->height = 50;
            
            // Prevent expanding out of bounds entirely
            if (w->x + w->width >= SCREEN_WIDTH) w->width = SCREEN_WIDTH - w->x;
            if (w->y + w->height >= SCREEN_HEIGHT) w->height = SCREEN_HEIGHT - w->y;
            
            // Reset drag start for the next frame
            w->drag_start_x = mouse_x;
            w->drag_start_y = mouse_y;
            
            render_desktop();
            break;
        } else if (w->is_dragging) {
            // Move the window so that the point we clicked stays under the mouse
            w->x = mouse_x - w->drag_start_x;
            w->y = mouse_y - w->drag_start_y;
            
            // Prevent dragging completely off-screen
            if (w->x < 0) w->x = 0;
            if (w->y < 0) w->y = 0;
            if (w->x + w->width >= SCREEN_WIDTH) w->x = SCREEN_WIDTH - w->width;
            if (w->y + 15 >= SCREEN_HEIGHT) w->y = SCREEN_HEIGHT - 15;
            
            // Need a full screen redraw since the window moved
            // and we don't have a complex dirty-rectangle invalidation system.
            render_desktop();
            break;
        }
    }
}
