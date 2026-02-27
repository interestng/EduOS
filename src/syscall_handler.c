#include "../include/syscall.h"
#include "../include/screen.h"
#include "../include/panic.h"
#include "../include/process.h"
#include "../include/string.h"
#include "../include/fat16.h"
#include "../include/kmalloc.h"
#include "../include/keyboard_queue.h"
#include "../include/timer.h"

// Access to the process table and current PID
extern ProcessControlBlock process_table[];
extern int current_pid;

// Validate that a pointer is safe for the kernel to read/write.
// Returns 1 if safe, 0 if unsafe.
int validate_user_ptr(const void *ptr, uint32_t size) {
    if (ptr == 0) return 0;
    
    // The kernel is loaded in the lower memory (< 1MB).
    // User-space applications should only live in memory > 1MB.
    if ((uint32_t)ptr < 0x100000) return 0;
    
    // Make sure it doesn't wrap around memory
    if ((uint32_t)ptr + size < (uint32_t)ptr) return 0;
    return 1;
}

// Copy data safely from User Space to Kernel Space
void copy_from_user(void *dest, const void *src, uint32_t n) {
    if (!validate_user_ptr(src, n)) {
        PANIC("copy_from_user: Invalid user pointer access!");
    }
    char *d = (char*)dest;
    const char *s = (const char*)src;
    for (uint32_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
}

// Copy data safely from Kernel Space to User Space
void copy_to_user(void *dest, const void *src, uint32_t n) {
    if (!validate_user_ptr(dest, n)) {
        PANIC("copy_to_user: Invalid user pointer access!");
    }
    char *d = (char*)dest;
    const char *s = (const char*)src;
    for (uint32_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
}

// --- Syscall Implementations --- //

// Syscall 1: sys_write(int fd, const void *buf, size_t n)
static int sys_write(int fd, const void *buf, uint32_t n) {
    if (fd == 1 || fd == 2) {
        if (!validate_user_ptr(buf, n)) {
            return -14; // -EFAULT
        }
        
        char kbuf[256];
        uint32_t to_copy = (n > 255) ? 255 : n;
        copy_from_user(kbuf, buf, to_copy);
        kbuf[to_copy] = '\0';
        
        kprint(kbuf);
        klog(kbuf);
        return to_copy;
    }
    return -9; // -EBADF
}

// Syscall 2: sys_open(const char *path, int flags)
// Opens a file from FAT16 by reading it entirely into a kmalloc'd buffer.
// Returns a file descriptor number (3-15, since 0/1/2 are stdin/stdout/stderr).
static int sys_open(const char *user_path, int flags) {
    if (current_pid < 0) return -9;
    ProcessControlBlock* pcb = &process_table[current_pid];
    
    // Copy filename from user space
    char path[64];
    if (!validate_user_ptr(user_path, 1)) return -14;
    for (int i = 0; i < 63; i++) {
        path[i] = ((const char*)user_path)[i];
        if (path[i] == '\0') break;
    }
    path[63] = '\0';
    
    // Find a free FD slot (skip 0/1/2 reserved for stdio)
    int fd = -1;
    for (int i = 3; i < MAX_FDS; i++) {
        if (!pcb->fd_table[i].in_use) {
            fd = i;
            break;
        }
    }
    if (fd < 0) return -24; // -EMFILE (too many open files)
    
    // Get exact file size to prevent huge allocations blowing up the kernel heap
    int exact_size = fat_get_file_size(path);
    if (exact_size < 0) return -2; // -ENOENT (file not found)
    
    if (exact_size == 0) {
        // Handle empty files safely
        pcb->fd_table[fd].data = 0;
        pcb->fd_table[fd].size = 0;
        pcb->fd_table[fd].position = 0;
        pcb->fd_table[fd].in_use = 1;
        return fd;
    }
    
    uint8_t* file_data = (uint8_t*)kmalloc((uint32_t)exact_size);
    if (!file_data) {
        klog("sys_open: kmalloc failed for file block!");
        return -12; // -ENOMEM
    }
    
    int bytes_read = fat_read_file(path, file_data, (uint32_t)exact_size);
    if (bytes_read < 0) {
        kfree(file_data);
        return -5; // -EIO (IO Error during read)
    }
    
    // Set up the file descriptor
    pcb->fd_table[fd].data = file_data;
    pcb->fd_table[fd].size = (uint32_t)bytes_read;
    pcb->fd_table[fd].position = 0;
    pcb->fd_table[fd].in_use = 1;
    
    klog("sys_open: Opened file successfully");
    return fd;
}

// Syscall 3: sys_close(int fd)
static int sys_close(int fd) {
    if (current_pid < 0) return -9;
    ProcessControlBlock* pcb = &process_table[current_pid];
    
    if (fd < 3 || fd >= MAX_FDS) return -9; // -EBADF
    if (!pcb->fd_table[fd].in_use) return -9;
    
    kfree(pcb->fd_table[fd].data);
    pcb->fd_table[fd].data = 0;
    pcb->fd_table[fd].size = 0;
    pcb->fd_table[fd].position = 0;
    pcb->fd_table[fd].in_use = 0;
    
    return 0;
}

// Syscall 5: sys_read(int fd, void *buf, size_t count)
static int sys_read(int fd, void *user_buf, uint32_t count) {
    if (current_pid < 0) return -9;
    ProcessControlBlock* pcb = &process_table[current_pid];
    
    if (fd < 3 || fd >= MAX_FDS) return -9;
    if (!pcb->fd_table[fd].in_use) return -9;
    if (!validate_user_ptr(user_buf, count)) return -14;
    
    FileDescriptor* file = &pcb->fd_table[fd];
    
    // Calculate how many bytes we can actually read
    uint32_t remaining = file->size - file->position;
    uint32_t to_read = (count < remaining) ? count : remaining;
    
    if (to_read == 0) return 0; // EOF
    
    // Copy data from kernel file buffer to user buffer
    copy_to_user(user_buf, file->data + file->position, to_read);
    file->position += to_read;
    
    return (int)to_read;
}

// Syscall 6: sys_lseek(int fd, int offset, int whence)
static int sys_lseek(int fd, int offset, int whence) {
    if (current_pid < 0) return -9;
    ProcessControlBlock* pcb = &process_table[current_pid];
    
    if (fd < 3 || fd >= MAX_FDS) return -9;
    if (!pcb->fd_table[fd].in_use) return -9;
    
    FileDescriptor* file = &pcb->fd_table[fd];
    int new_pos;
    
    switch (whence) {
        case SEEK_SET:
            new_pos = offset;
            break;
        case SEEK_CUR:
            new_pos = (int)file->position + offset;
            break;
        case SEEK_END:
            new_pos = (int)file->size + offset;
            break;
        default:
            return -22; // -EINVAL
    }
    
    if (new_pos < 0) new_pos = 0;
    if ((uint32_t)new_pos > file->size) new_pos = (int)file->size;
    
    file->position = (uint32_t)new_pos;
    return new_pos;
}

// Syscall 7: sys_sbrk(int increment)
// Grows or queries the user-space heap.
// Returns the old break on success, -1 on failure.
static int sys_sbrk(int increment) {
    if (current_pid < 0) return -1;
    ProcessControlBlock* pcb = &process_table[current_pid];
    
    uint32_t old_brk = pcb->brk;
    
    if (increment == 0) {
        return (int)old_brk; // Just querying current break
    }
    
    uint32_t new_brk = old_brk + (uint32_t)increment;
    
    // Safety: don't let the heap grow into kernel space or overflow
    // User heap should stay within a reasonable range (e.g., up to 24MB)
    if (new_brk < pcb->brk_base || new_brk > 0x1800000) {
        return -1; // -ENOMEM
    }
    
    pcb->brk = new_brk;
    return (int)old_brk;
}

// Syscall 8: sys_mmap_fb()
// Returns the address of the VGA back buffer for user-space framebuffer access.
extern unsigned char* back_buffer;

static int sys_mmap_fb(void) {
    return (int)back_buffer;
}

// Syscall 9: sys_getkey(int *pressed_out, unsigned char *key_out)
// Pops the next key event from the keyboard queue.
// Returns 1 if event was available, 0 if queue empty.
static int sys_getkey(int *user_pressed, unsigned char *user_key) {
    uint8_t scancode;
    int pressed;
    
    int result = kb_queue_pop(&scancode, &pressed);
    if (result) {
        if (validate_user_ptr(user_pressed, sizeof(int))) {
            copy_to_user(user_pressed, &pressed, sizeof(int));
        }
        if (validate_user_ptr(user_key, 1)) {
            copy_to_user(user_key, &scancode, 1);
        }
    }
    return result;
}

// Syscall 10: sys_getticks()
// Returns the current tick count from the PIT timer.
extern volatile uint32_t tick_count;

static int sys_getticks(void) {
    return (int)tick_count;
}

// Syscall 11: sys_set_palette(int index, int r, int g, int b)
// Programs one VGA DAC palette entry.
static int sys_set_palette(int index, int r, int g, int b) {
    if (index < 0 || index > 255) return -22;
    vga_set_palette_entry((unsigned char)index, (unsigned char)r, (unsigned char)g, (unsigned char)b);
    return 0;
}

// Syscall 12: sys_swap_buffers()
// Copies the back buffer to VGA memory.
static int sys_swap_buffers(void) {
    swap_buffers();
    return 0;
}

// --- Main Syscall Dispatcher --- //

void syscall_handler(registers_t *r) {
    uint32_t syscall_num = r->eax;
    int ret = -38; // -ENOSYS (Function not implemented)
    
    switch (syscall_num) {
        case SYS_EXIT:
            klog("Syscall: sys_exit called!");
            process_exit();
            ret = 0;
            break;
            
        case SYS_WRITE:
            ret = sys_write((int)r->ebx, (const void *)r->ecx, (uint32_t)r->edx);
            break;
            
        case SYS_OPEN:
            ret = sys_open((const char *)r->ebx, (int)r->ecx);
            break;
            
        case SYS_CLOSE:
            ret = sys_close((int)r->ebx);
            break;
            
        case SYS_READ:
            ret = sys_read((int)r->ebx, (void *)r->ecx, (uint32_t)r->edx);
            break;
            
        case SYS_LSEEK:
            ret = sys_lseek((int)r->ebx, (int)r->ecx, (int)r->edx);
            break;
            
        case SYS_SBRK:
            ret = sys_sbrk((int)r->ebx);
            break;
            
        case SYS_MMAP_FB:
            ret = sys_mmap_fb();
            break;
            
        case SYS_GETKEY:
            ret = sys_getkey((int *)r->ebx, (unsigned char *)r->ecx);
            break;
            
        case SYS_GETTICKS:
            ret = sys_getticks();
            break;
            
        case SYS_SET_PALETTE:
            // Pack args: EBX=index, ECX=r, EDX=g, ESI=b (4 args via registers)
            ret = sys_set_palette((int)r->ebx, (int)r->ecx, (int)r->edx, (int)r->esi);
            break;
            
        case SYS_SWAP_BUFFERS:
            ret = sys_swap_buffers();
            break;
            
        default:
            klog("Syscall: Unknown syscall requested!");
            break;
    }
    
    r->eax = (uint32_t)ret;
}
