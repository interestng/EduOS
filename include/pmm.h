#ifndef PMM_H
#define PMM_H

#include <stdint.h>

#define PAGE_SIZE 4096
#define PHYSICAL_MEMORY_SIZE (32 * 1024 * 1024) // Assume 32 MB of RAM for now
#define TOTAL_PAGES (PHYSICAL_MEMORY_SIZE / PAGE_SIZE)

void init_pmm(void);
void* pmm_alloc_page(void);
void pmm_free_page(void* ptr);

#endif
