#include "../include/kmalloc.h"
#include "../include/serial.h"
#include "../include/panic.h"

// Block header placed before every allocation.
// Linked list of blocks covers the entire heap.
typedef struct block_header {
    uint32_t size;              // Size of the data area (excluding this header)
    uint32_t magic;             // Magic number for corruption detection
    int is_free;                // 1 if this block is free, 0 if allocated
    struct block_header* next;  // Next block in the list
} block_header_t;

#define BLOCK_MAGIC 0xDEADBEEF
#define HEADER_SIZE sizeof(block_header_t)

// Minimum split threshold: don't split a block unless the remainder
// can hold at least this many bytes of usable data.
#define MIN_SPLIT_SIZE 16

// Head of the block linked list
static block_header_t* heap_head = 0;

void init_heap() {
    // The entire heap starts as one giant free block
    heap_head = (block_header_t*)HEAP_START;
    heap_head->size = HEAP_SIZE - HEADER_SIZE;
    heap_head->magic = BLOCK_MAGIC;
    heap_head->is_free = 1;
    heap_head->next = 0;

    klog("Kernel Heap Initialized: 6MB (0x200000 - 0x800000)");
}

// Split a block if it's significantly larger than the requested size.
static void split_block(block_header_t* block, uint32_t size) {
    // Only split if there's enough room for a new header + usable data
    if (block->size >= size + HEADER_SIZE + MIN_SPLIT_SIZE) {
        block_header_t* new_block = (block_header_t*)((uint8_t*)block + HEADER_SIZE + size);
        new_block->size = block->size - size - HEADER_SIZE;
        new_block->magic = BLOCK_MAGIC;
        new_block->is_free = 1;
        new_block->next = block->next;

        block->size = size;
        block->next = new_block;
    }
}

void* kmalloc(uint32_t size) {
    if (size == 0) return 0;

    // Align size to 4 bytes for proper memory alignment
    size = (size + 3) & ~3;

    block_header_t* current = heap_head;

    // First-fit search
    while (current) {
        if (current->magic != BLOCK_MAGIC) {
            klog("HEAP CORRUPTION: Invalid magic in block header!");
            return 0;
        }

        if (current->is_free && current->size >= size) {
            // Found a suitable block
            split_block(current, size);
            current->is_free = 0;
            // Return pointer to the data area (just past the header)
            return (void*)((uint8_t*)current + HEADER_SIZE);
        }
        current = current->next;
    }

    klog("kmalloc: Out of heap memory!");
    return 0;
}

void kfree(void* ptr) {
    if (!ptr) return;

    // The header is located just before the data pointer
    block_header_t* block = (block_header_t*)((uint8_t*)ptr - HEADER_SIZE);

    if (block->magic != BLOCK_MAGIC) {
        klog("kfree: Invalid pointer or heap corruption!");
        return;
    }

    block->is_free = 1;

    // Coalesce adjacent free blocks to prevent fragmentation
    block_header_t* current = heap_head;
    while (current) {
        if (current->is_free && current->next && current->next->is_free) {
            // Merge current and next
            current->size += HEADER_SIZE + current->next->size;
            current->next = current->next->next;
            // Don't advance — check again in case there are multiple adjacent free blocks
            continue;
        }
        current = current->next;
    }
}

void* kcalloc(uint32_t count, uint32_t size) {
    uint32_t total = count * size;
    void* ptr = kmalloc(total);
    if (ptr) {
        // Zero-fill
        uint8_t* p = (uint8_t*)ptr;
        for (uint32_t i = 0; i < total; i++) {
            p[i] = 0;
        }
    }
    return ptr;
}

void* krealloc(void* ptr, uint32_t new_size) {
    if (!ptr) return kmalloc(new_size);
    if (new_size == 0) {
        kfree(ptr);
        return 0;
    }

    block_header_t* block = (block_header_t*)((uint8_t*)ptr - HEADER_SIZE);
    if (block->magic != BLOCK_MAGIC) {
        klog("krealloc: Invalid pointer!");
        return 0;
    }

    // If the current block is already big enough, just return it
    if (block->size >= new_size) {
        return ptr;
    }

    // Allocate new block, copy data, free old block
    void* new_ptr = kmalloc(new_size);
    if (!new_ptr) return 0;

    uint8_t* src = (uint8_t*)ptr;
    uint8_t* dst = (uint8_t*)new_ptr;
    for (uint32_t i = 0; i < block->size; i++) {
        dst[i] = src[i];
    }

    kfree(ptr);
    return new_ptr;
}
