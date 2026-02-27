#ifndef SYSCALL_H
#define SYSCALL_H

#include <stdint.h>
#include "isr.h"

// Kernel handler for int 0x80
void syscall_handler(registers_t *r);

// Kernel safety helpers
int validate_user_ptr(const void *ptr, uint32_t size);
void copy_from_user(void *dest, const void *src, uint32_t n);
void copy_to_user(void *dest, const void *src, uint32_t n);

// Syscall Numbers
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

// Seek whence constants
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

#endif
