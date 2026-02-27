[bits 32]
section .entry

[extern main]         ; Define calling point in our C code 'main'
[extern __bss_start]  ; BSS section boundaries from linker script
[extern __bss_end]

global _start         ; Export the symbol to the LD Linker script

; We jump here from our bootsector PM transition
_start:
    ; --- Early Boot Diagnostic: Write a green pixel to top-left of screen ---
    ; If we can see this pixel in QEMU, we know the CPU reached kernel code.
    mov byte [0xA0000], 2          ; pixel (0,0) = color 2 (green)
    mov byte [0xA0001], 2          ; pixel (1,0) = color 2 (green)
    mov byte [0xA0002], 2          ; pixel (2,0) = color 2 (green)

    ; --- Zero the BSS section ---
    ; With --oformat binary, BSS is NOT automatically zeroed.
    ; Large arrays like idt[256], interrupt_handlers[256], gdt_entries[]
    ; would contain disk garbage, causing immediate triple faults.
    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi                   ; ecx = size of BSS in bytes
    shr ecx, 2                     ; ecx = number of dwords (divide by 4)
    xor eax, eax                   ; eax = 0
    rep stosd                      ; zero fill BSS dword-by-dword

    call main     ; invoke main() in our C kernel
    jmp $         ; Hang forever if main() returns
