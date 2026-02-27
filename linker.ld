ENTRY(_start)

SECTIONS
{
    /* The kernel is loaded at 0x8000 by the bootloader */
    . = 0x8000;

    .text : ALIGN(16)
    {
        *(.entry)
        *(.text)
    }

    .rodata : ALIGN(16)
    {
        *(.rodata)
    }

    .data : ALIGN(16)
    {
        *(.data)
    }

    .bss : ALIGN(16)
    {
        __bss_start = .;
        *(COMMON)
        *(.bss)
        __bss_end = .;
    }
}
