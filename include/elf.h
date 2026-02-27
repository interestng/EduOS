#ifndef ELF_H
#define ELF_H

#include <stdint.h>

#define ELF_MAGIC 0x464C457F // 0x7F 'E' 'L' 'F'

typedef struct {
    uint32_t magic;
    uint8_t  bitness;     // 1 = 32-bit, 2 = 64-bit
    uint8_t  endianness;  // 1 = little, 2 = big
    uint8_t  version1;
    uint8_t  os_abi;
    uint8_t  abi_version;
    uint8_t  pad[7];
    uint16_t type;        // 1 = relocatable, 2 = executable
    uint16_t machine;     // 3 = x86
    uint32_t version2;
    uint32_t entry;       // Entry point virtual address
    uint32_t ph_offset;   // Program header table offset
    uint32_t sh_offset;   // Section header table offset
    uint32_t flags;
    uint16_t header_size;
    uint16_t ph_entry_size;
    uint16_t ph_count;
    uint16_t sh_entry_size;
    uint16_t sh_count;
    uint16_t sh_strndx;
} __attribute__((packed)) elf32_header_t;

typedef struct {
    uint32_t type;        // 1 = loadable segment (PT_LOAD)
    uint32_t offset;      // Offset of segment in file
    uint32_t vaddr;       // Virtual address in memory
    uint32_t paddr;       // Physical address (ignored)
    uint32_t file_size;   // Size of segment in file
    uint32_t mem_size;    // Size of segment in memory (BSS area is mem_size - file_size)
    uint32_t flags;       // 1 = Execute, 2 = Write, 4 = Read
    uint32_t align;
} __attribute__((packed)) elf32_phdr_t;

// Parses an ELF file buffer and creates a User Space process from it.
// Returns the PID, or -1 on failure.
int elf_load_and_run(uint8_t* elf_data);

#endif
