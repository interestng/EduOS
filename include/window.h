#ifndef WINDOW_H
#define WINDOW_H

// A simple structure to hold the definition of an OS window
typedef struct {
    int id;               // Unique ID for the window
    int x;                // Top-left X coordinate
    int y;                // Top-left Y coordinate
    int width;            // Total width of the window
    int height;           // Total height
    char title[32];       // The text rendered in the title bar
    
    // State Flags
    int is_active;        // Is this the top-most focused window?
    int is_dragging;      // Is the user currently dragging this window?
    int is_resizing;      // Is the user dragging the bottom-right corner?
    
    // Internal calculations
    int drag_start_x;     // Where the mouse was when the drag started
    int drag_start_y;     
} Window;

#define MAX_WINDOWS 5

#define ICON_TITLE_MAX 16
#define ICON_PATH_MAX  64

typedef struct {
    int x, y;
    int w, h;
    char title[ICON_TITLE_MAX];
    char exe_name[ICON_PATH_MAX]; // e.g. "DOOM.ELF"
} DesktopIcon;

void add_default_icons(void);
void draw_desktop_icon(const DesktopIcon *icon);
int handle_desktop_click(int mx, int my); // returns icon index or -1

// Define standard desktop colors
#define COLOR_DESKTOP_BG 3   // Cyan
#define COLOR_TASKBAR    8   // Dark Grey
#define COLOR_WINDOW_BG  7   // Light Grey
#define COLOR_TITLE_BAR  1   // Blue
#define COLOR_TITLE_TXT  15  // White
#define COLOR_BORDER     0   // Black

// Note: To match the actual screen.h colors without causing redefining issues, we use literal ints or rely on screen.h values. 
// Since screen.h includes hardware colors, let's just use the macros from screen.h by depending on the user including screen.h first, or relying on the included values in window.c.
// Actually, safer to just use the raw VGA palette indices since this is a header file that might be included before screen.h.
#undef COLOR_DESKTOP_BG
#undef COLOR_TASKBAR
#undef COLOR_WINDOW_BG
#undef COLOR_TITLE_BAR
#undef COLOR_TITLE_TXT
#undef COLOR_BORDER
#define COLOR_DESKTOP_BG 3   
#define COLOR_TASKBAR    8   
#define COLOR_WINDOW_BG  7   
#define COLOR_TITLE_BAR  1   
#define COLOR_TITLE_TXT  15  
#define COLOR_BORDER     0   

// Export the global window storage for the screen terminal renderer
extern Window windows[MAX_WINDOWS];
extern int window_count;

// Public Window Manager API
void init_window_manager();
int create_window(const char* title, int x, int y, int width, int height);

// Draw the entire desktop environment (Background, taskbar, all windows)
void render_desktop();

// Handle graphical mouse clicks to detect if a window is being dragged/clicked
void handle_window_click(int mouse_x, int mouse_y, int left_click);

// Handle dragging logic when the mouse moves while a button is held
void handle_window_drag(int mouse_x, int mouse_y);

#endif
