#ifndef KMALLOC_H
#define KMALLOC_H

#include <stdint.h>

// Kernel Heap Allocator
// Provides general-purpose dynamic memory allocation for kernel-mode code.
// Built on top of the PMM (Physical Memory Manager).

// Heap region: 2MB to 8MB (6MB total)
#define HEAP_START  0x200000
#define HEAP_END    0x800000
#define HEAP_SIZE   (HEAP_END - HEAP_START)

// Initialize the kernel heap. Must be called after PMM and VMM are initialized.
void init_heap(void);

// Allocate 'size' bytes of memory. Returns NULL on failure.
void* kmalloc(uint32_t size);

// Free a previously allocated block.
void kfree(void* ptr);

// Allocate 'count * size' bytes, zero-initialized.
void* kcalloc(uint32_t count, uint32_t size);

// Resize a previously allocated block. Returns NULL on failure (old block untouched).
void* krealloc(void* ptr, uint32_t new_size);

#endif
