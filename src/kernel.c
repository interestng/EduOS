#include "../include/screen.h"
#include "../include/isr.h"
#include "../include/keyboard.h"
#include "../include/serial.h"
#include "../include/mouse.h"
#include "../include/window.h"
#include "../include/pmm.h"
#include "../include/vmm.h"
#include "../include/gdt.h"
#include "../include/ata.h"
#include "../include/panic.h"
#include "../include/timer.h"
#include "../include/process.h"
#include "../include/process.h"
#include "../include/fat16.h"
#include "../include/string.h"
#include "../include/elf.h"
#include "../include/kmalloc.h"

extern volatile int mouse_x;
extern volatile int mouse_y;
extern volatile int mouse_left_click;
extern volatile int mouse_right_click;
extern volatile int mouse_event_received;

// Global tracking flag for applications running
volatile int doom_running = 0;

// Trigger a Ring 3 System Call via int 0x80
static inline int syscall3(int sys_num, int arg1, int arg2, int arg3) {
    int ret;
    __asm__ __volatile__(
        "int $0x80"
        : "=a" (ret)
        : "a" (sys_num), "b" (arg1), "c" (arg2), "d" (arg3)
    );
    return ret;
}

void main() {
    // Initialize COM1 serial port FIRST so we can log crashes
    init_serial();
    klog("====== KERNEL BOOT SEQUENCE STARTED ======");

    // Set up hardware interrupts
    isr_install();
    klog("Kernel Boot: isr_install OK");

    // Reconfigure the Global Descriptor Table (GDT) and enable User Space Rings
    init_gdt();
    klog("Kernel Boot: init_gdt OK");

    // Initialize keyboard driver
    init_keyboard();
    // Initialize PS/2 Mouse 
    init_mouse();
    klog("Kernel Boot: Input Drivers OK");

    // Initialize Physical Memory Manager (PMM)
    init_pmm();
    klog("Kernel Boot: init_pmm OK");

    // Initialize Virtual Memory Manager (VMM) and Enable Paging
    init_vmm();
    klog("Kernel Boot: init_vmm OK");

    // Initialize the Kernel Heap Allocator (uses identity-mapped memory at 2MB-8MB)
    init_heap();
    klog("Kernel Boot: init_heap OK");

    // Initialize the Hard Drive IDE Controller
    init_ata();
    klog("Kernel Boot: init_ata OK");


    
    // Initialize FAT16 parser on the primary ATA disk
    fat_init();
    klog("Kernel Boot: fat_init OK");
    
    // Initialize the Timer and Multitasking Scheduler
    // Set timer tick to ~100Hz
    init_timer(100);
    klog("Kernel Boot: init_timer OK");
    
    init_scheduler();
    klog("Kernel Boot: Multitasking Scheduler initialized OK");

    
    // --- INTEGRATION TEST: Software Interrupt / Syscall framework ---
    klog("Testing System Call Interface (int 0x80)...");
    
    // Test 1: Intentional Failure (passing a Kernel Space pointer to Ring 3 Syscall)
    const char* root_str = "This string is in the kernel data section.\n";
    int ret1 = syscall3(1, 1, (int)root_str, strlen(root_str));
    if (ret1 == -14) {
        klog("Syscall Test 1: PASS (-EFAULT caught kernel read attempt)");
    } else {
        klog("Syscall Test 1: FAIL (Security bypass!)");
    }
    
    // Test 2: Success (passing a pointer allocated > 1MB)
    char* fake_user_mem = (char*)pmm_alloc_page();
    const char* hw = "Hello from Software Interrupts (int 0x80)!\n";
    for(int i = 0; hw[i]; i++) fake_user_mem[i] = hw[i];
    
    int ret2 = syscall3(1, 1, (int)fake_user_mem, strlen(hw));
    if (ret2 > 0) {
        klog("Syscall Test 2: PASS (Safely printed from userspace-allowed memory)");
    } else {
        klog("Syscall Test 2: FAIL");
    }
    // ----------------------------------------------------------------

    // Initialize the Graphical Desktop Environment
    init_window_manager();
    create_window("EduOS Terminal", 10, 10, 200, 100);
    clear_screen(); // Clear the text buffer for the newly created Terminal Window
    create_window("System Settings", 50, 40, 150, 80);
    
    // Draw the desktop and initial windows
    render_desktop();
    
    // Print the initial terminal prompt into the EduOS Terminal
    kprint("> ");

    // Enable external interrupts (STI command) after all drivers are hooked
    __asm__ __volatile__("sti");

    // Double-click detection state
    uint32_t last_click_time_ms = 0;
    int last_click_icon = -1;
    #define DOUBLE_CLICK_MS 400

    // Hang the kernel in an infinite loop, but halt the CPU until an interrupt 
    // (mouse movement, keyboard press) occurs to prevent 100% CPU usage and lag.
    while(1) {
        __asm__ __volatile__("hlt");

        if (!doom_running) {
            // The CPU just woke up from an interrupt! Process GUI changes.
            if (mouse_event_received) {
                mouse_event_received = 0;
                
                static int last_left_click = 0;
                if (mouse_left_click && !last_left_click) { // on Mouse Down Event
                    // 1. Check if an icon was clicked
                    int icon_idx = handle_desktop_click((int)mouse_x, (int)mouse_y);
                    
                    if (icon_idx >= 0) {
                        uint32_t now = get_tick_count() * 10; // 100Hz = 10ms per tick
                        if (icon_idx == last_click_icon && (now - last_click_time_ms) <= DOUBLE_CLICK_MS) {
                            // double click -> launch
                            doom_running = 1;
                            
                            // Load and run the ELF file
                            #define ELF_LOAD_MAX (1024 * 1024)
                            uint8_t* elf_load_buffer = (uint8_t*)kmalloc(ELF_LOAD_MAX);
                            if (elf_load_buffer) {
                                // For now, we only have DOOM.ELF
                                int elf_size = fat_read_file("DOOM.ELF", elf_load_buffer, ELF_LOAD_MAX);
                                if (elf_size > 0) {
                                    klog("Launching DOOM.ELF from desktop shortcut!");
                                    int elf_pid = elf_load_and_run(elf_load_buffer);
                                    if (elf_pid < 0) {
                                        klog("Failed to spawn DOOM.ELF process!");
                                        doom_running = 0;
                                    }
                                } else {
                                    klog("Failed to read DOOM.ELF from disk!");
                                    doom_running = 0;
                                    kfree(elf_load_buffer);
                                }
                            } else {
                                klog("OOM: Failed to allocate ELF buffer!");
                                doom_running = 0;
                            }
                        }
                        last_click_icon = icon_idx;
                        last_click_time_ms = now;
                    } else {
                        // 2. Not an icon, check window manager
                        handle_window_click((int)mouse_x, (int)mouse_y, (int)mouse_left_click);
                    }
                } 
                else if (!mouse_left_click && last_left_click) { // mouse Up
                    handle_window_click((int)mouse_x, (int)mouse_y, 0); // Drop windows
                }
                
                last_left_click = mouse_left_click;
                handle_window_drag((int)mouse_x, (int)mouse_y);
            }

            // Always redraw the mouse cursor at its current position before syncing to screen
            draw_mouse_cursor((int)mouse_x, (int)mouse_y, (int)mouse_left_click, (int)mouse_right_click);
            
            swap_buffers();
        }
    }
}
