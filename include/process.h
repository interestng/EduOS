#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>
#include "isr.h"

#define MAX_PROCESSES 10
#define PROCESS_STACK_SIZE 4096

// Per-process file descriptor
#define MAX_FDS 16
typedef struct {
    uint8_t* data;       // File contents (kmalloc'd buffer, loaded on open)
    uint32_t size;       // Total file size in bytes
    uint32_t position;   // Current read/seek cursor
    int      in_use;     // 1 if this FD slot is active, 0 if free
} FileDescriptor;

typedef enum {
    PROCESS_READY,
    PROCESS_RUNNING,
    PROCESS_SLEEPING,
    PROCESS_DEAD,
    PROCESS_EMPTY
} ProcessState;

// Process Control Block (PCB)
typedef struct {
    uint32_t pid;
    ProcessState state;
    
    // CPU Registers that must be saved during a Context Switch
    uint32_t eax, ebx, ecx, edx;
    uint32_t esi, edi, ebp, esp;
    uint32_t eip, eflags;
    
    // Virtual memory tracking
    uint32_t page_directory;
    
    // Stack bounds (Kernel Stack)
    uint32_t kernel_stack_base;
    uint32_t kernel_stack_top;
    
    // Stack bounds (User Stack - only valid for Ring 3 tasks)
    uint32_t user_stack_base;
    uint32_t user_stack_top;
    
    int is_user_process;
    
    // Per-process file descriptor table
    FileDescriptor fd_table[MAX_FDS];
    
    // User heap management (for sys_sbrk)
    uint32_t brk;        // Current program break (end of user heap)
    uint32_t brk_base;   // Base of user heap (set by ELF loader after BSS)
} ProcessControlBlock;

void init_scheduler(void);
int create_kernel_process(void (*entry_point)(void));
int create_user_process(uint32_t entry_point, uint32_t user_stack_top);
void process_exit(void);
uint32_t schedule(uint32_t esp);

#endif
