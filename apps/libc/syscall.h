#ifndef _LIBC_SYSCALL_H
#define _LIBC_SYSCALL_H

// Syscall Numbers (must match kernel's syscall.h)
#define SYS_EXIT          0
#define SYS_WRITE         1
#define SYS_OPEN          2
#define SYS_CLOSE         3
#define SYS_READ          5
#define SYS_LSEEK         6
#define SYS_SBRK          7
#define SYS_MMAP_FB       8
#define SYS_GETKEY        9
#define SYS_GETTICKS      10
#define SYS_SET_PALETTE   11
#define SYS_SWAP_BUFFERS  12

// Seek whence
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

// Raw syscall wrappers via int 0x80
static inline int _syscall0(int num) {
    int ret;
    __asm__ __volatile__("int $0x80" : "=a"(ret) : "a"(num));
    return ret;
}

static inline int _syscall1(int num, int a1) {
    int ret;
    __asm__ __volatile__("int $0x80" : "=a"(ret) : "a"(num), "b"(a1));
    return ret;
}

static inline int _syscall2(int num, int a1, int a2) {
    int ret;
    __asm__ __volatile__("int $0x80" : "=a"(ret) : "a"(num), "b"(a1), "c"(a2));
    return ret;
}

static inline int _syscall3(int num, int a1, int a2, int a3) {
    int ret;
    __asm__ __volatile__("int $0x80" : "=a"(ret) : "a"(num), "b"(a1), "c"(a2), "d"(a3));
    return ret;
}

static inline int _syscall4(int num, int a1, int a2, int a3, int a4) {
    int ret;
    __asm__ __volatile__("int $0x80" : "=a"(ret) : "a"(num), "b"(a1), "c"(a2), "d"(a3), "S"(a4));
    return ret;
}

// High-level syscall wrappers
static inline void _sys_exit(int code) { _syscall1(SYS_EXIT, code); }
static inline int _sys_write(int fd, const void* buf, int n) { return _syscall3(SYS_WRITE, fd, (int)buf, n); }
static inline int _sys_open(const char* path, int flags) { return _syscall2(SYS_OPEN, (int)path, flags); }
static inline int _sys_close(int fd) { return _syscall1(SYS_CLOSE, fd); }
static inline int _sys_read(int fd, void* buf, int count) { return _syscall3(SYS_READ, fd, (int)buf, count); }
static inline int _sys_lseek(int fd, int offset, int whence) { return _syscall3(SYS_LSEEK, fd, offset, whence); }
static inline int _sys_sbrk(int increment) { return _syscall1(SYS_SBRK, increment); }
static inline int _sys_mmap_fb(void) { return _syscall0(SYS_MMAP_FB); }
static inline int _sys_getkey(int* pressed, unsigned char* key) { return _syscall2(SYS_GETKEY, (int)pressed, (int)key); }
static inline int _sys_getticks(void) { return _syscall0(SYS_GETTICKS); }
static inline int _sys_set_palette(int idx, int r, int g, int b) { return _syscall4(SYS_SET_PALETTE, idx, r, g, b); }
static inline int _sys_swap_buffers(void) { return _syscall0(SYS_SWAP_BUFFERS); }

#endif
