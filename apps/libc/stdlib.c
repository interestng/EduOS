#include "stdlib.h"
#include "string.h"
#include "syscall.h"

// --- malloc/free implementation using sbrk --- //
// Simple linked-list allocator, same pattern as the kernel heap
// but using sys_sbrk to grow the user-space heap.

typedef struct block_header {
    size_t size;
    unsigned int magic;
    int is_free;
    struct block_header* next;
} block_header_t;

#define UHEAP_MAGIC 0xCAFEBABE
#define UHEADER_SIZE sizeof(block_header_t)
#define MIN_BLOCK 16

static block_header_t* heap_head = NULL;

// Request more memory from the kernel via sbrk
static block_header_t* request_space(size_t size) {
    size_t total = UHEADER_SIZE + size;
    // Align to page boundary for efficiency
    if (total < 4096) total = 4096;
    
    void* ptr = (void*)_sys_sbrk((int)total);
    if ((int)ptr == -1) return NULL;
    
    block_header_t* block = (block_header_t*)ptr;
    block->size = total - UHEADER_SIZE;
    block->magic = UHEAP_MAGIC;
    block->is_free = 1;
    block->next = NULL;
    
    return block;
}

void* malloc(size_t size) {
    if (size == 0) return NULL;
    size = (size + 3) & ~3; // Align to 4 bytes
    
    // Search existing free blocks
    block_header_t* current = heap_head;
    block_header_t* prev = NULL;
    
    while (current) {
        if (current->is_free && current->size >= size) {
            // Split if significantly larger
            if (current->size >= size + UHEADER_SIZE + MIN_BLOCK) {
                block_header_t* new_block = (block_header_t*)((char*)current + UHEADER_SIZE + size);
                new_block->size = current->size - size - UHEADER_SIZE;
                new_block->magic = UHEAP_MAGIC;
                new_block->is_free = 1;
                new_block->next = current->next;
                current->size = size;
                current->next = new_block;
            }
            current->is_free = 0;
            return (void*)((char*)current + UHEADER_SIZE);
        }
        prev = current;
        current = current->next;
    }
    
    // No suitable block found — request more memory
    block_header_t* new_block = request_space(size);
    if (!new_block) return NULL;
    
    if (prev) {
        prev->next = new_block;
    } else {
        heap_head = new_block;
    }
    
    // Split if needed
    if (new_block->size >= size + UHEADER_SIZE + MIN_BLOCK) {
        block_header_t* split = (block_header_t*)((char*)new_block + UHEADER_SIZE + size);
        split->size = new_block->size - size - UHEADER_SIZE;
        split->magic = UHEAP_MAGIC;
        split->is_free = 1;
        split->next = new_block->next;
        new_block->size = size;
        new_block->next = split;
    }
    
    new_block->is_free = 0;
    return (void*)((char*)new_block + UHEADER_SIZE);
}

void free(void* ptr) {
    if (!ptr) return;
    
    block_header_t* block = (block_header_t*)((char*)ptr - UHEADER_SIZE);
    if (block->magic != UHEAP_MAGIC) return; // Corruption guard
    
    block->is_free = 1;
    
    // Coalesce adjacent free blocks
    block_header_t* current = heap_head;
    while (current) {
        if (current->is_free && current->next && current->next->is_free) {
            current->size += UHEADER_SIZE + current->next->size;
            current->next = current->next->next;
            continue;
        }
        current = current->next;
    }
}

void* calloc(size_t count, size_t size) {
    size_t total = count * size;
    void* ptr = malloc(total);
    if (ptr) memset(ptr, 0, total);
    return ptr;
}

void* realloc(void* ptr, size_t new_size) {
    if (!ptr) return malloc(new_size);
    if (new_size == 0) { free(ptr); return NULL; }
    
    block_header_t* block = (block_header_t*)((char*)ptr - UHEADER_SIZE);
    if (block->magic != UHEAP_MAGIC) return NULL;
    
    if (block->size >= new_size) return ptr;
    
    void* new_ptr = malloc(new_size);
    if (!new_ptr) return NULL;
    memcpy(new_ptr, ptr, block->size);
    free(ptr);
    return new_ptr;
}

// --- Conversions --- //

int atoi(const char* s) {
    int result = 0;
    int sign = 1;
    while (*s == ' ') s++;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') {
        result = result * 10 + (*s - '0');
        s++;
    }
    return sign * result;
}

long strtol(const char* nptr, char** endptr, int base) {
    long result = 0;
    int sign = 1;
    const char* s = nptr;
    
    while (*s == ' ') s++;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') s++;
    
    if (base == 0) {
        if (*s == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }
        else if (*s == '0') { base = 8; s++; }
        else base = 10;
    } else if (base == 16 && *s == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }
    
    while (1) {
        int digit;
        if (*s >= '0' && *s <= '9') digit = *s - '0';
        else if (*s >= 'a' && *s <= 'f') digit = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'F') digit = *s - 'A' + 10;
        else break;
        if (digit >= base) break;
        result = result * base + digit;
        s++;
    }
    
    if (endptr) *endptr = (char*)s;
    return sign * result;
}

double atof(const char* str) {
    if (!str) return 0.0;
    while (*str == ' ' || *str == '\t' || *str == '\n') str++;
    
    double sign = 1.0;
    if (*str == '-') { sign = -1.0; str++; }
    else if (*str == '+') str++;
    
    double val = 0.0;
    while (*str >= '0' && *str <= '9') {
        val = val * 10.0 + (*str - '0');
        str++;
    }
    
    if (*str == '.') {
        str++;
        double fraction = 1.0;
        while (*str >= '0' && *str <= '9') {
            fraction /= 10.0;
            val += (*str - '0') * fraction;
            str++;
        }
    }
    return sign * val;
}

int system(const char* command) {
    // We don't have a shell or subprocess execution in user space yet
    // Return an error or just 0 as if succeeding instantly
    return -1;
}

// --- Math --- //

int abs(int x) { return x < 0 ? -x : x; }

// --- Random --- //

static unsigned int rand_seed = 12345;

void srand(unsigned int seed) { rand_seed = seed; }

int rand(void) {
    rand_seed = rand_seed * 1103515245 + 12345;
    return (int)((rand_seed >> 16) & RAND_MAX);
}

// --- Sorting --- //

// Simple insertion sort (good enough for Doom's needs)
void qsort(void* base, size_t nmemb, size_t size, int (*compar)(const void*, const void*)) {
    char* arr = (char*)base;
    char* tmp = (char*)malloc(size);
    if (!tmp) return;
    
    for (size_t i = 1; i < nmemb; i++) {
        memcpy(tmp, arr + i * size, size);
        size_t j = i;
        while (j > 0 && compar(arr + (j-1) * size, tmp) > 0) {
            memcpy(arr + j * size, arr + (j-1) * size, size);
            j--;
        }
        memcpy(arr + j * size, tmp, size);
    }
    
    free(tmp);
}

// --- Process --- //

void exit(int status) {
    _sys_exit(status);
    while(1); // Should never reach here
}
