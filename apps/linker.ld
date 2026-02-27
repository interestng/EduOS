ENTRY(_start)

/* Tell the linker to layout the executable starting at 16MB */
/* This matches the USER_SPACE_BASE in our ELF loader */
SECTIONS
{
    . = 0x1000000;

    .text : ALIGN(4K)
    {
        *(.text)
    }

    .rodata : ALIGN(4K)
    {
        *(.rodata*)
    }

    .data : ALIGN(4K)
    {
        *(.data)
    }

    .bss : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }

    /* Heap starts right after BSS (page-aligned) */
    . = ALIGN(4K);
    _heap_start = .;
}

