[bits 16]
[org 0x7c00]

KERNEL_OFFSET equ 0x8000 ; The memory offset to which we will load our kernel

    ; Save the boot drive number dl
    mov [BOOT_DRIVE], dl

    ; Strictly define the Data Segments at 0 so offsets are exact linear addresses
    xor ax, ax
    mov ds, ax
    mov es, ax

    ; Setup stack safely out of the way of our growing kernel (at 0x90000 linear)
    mov ax, 0x9000
    mov ss, ax
    mov bp, 0xfffe
    mov sp, bp

    ; --- Serial debug: write '1' to COM1 (proves bootloader started) ---
    mov dx, 0x3F8
    mov al, '1'
    out dx, al

    mov bx, MSG_REAL_MODE
    call print_string

    ; Load the kernel from the disk into memory
    call load_kernel

    ; --- Serial debug: write '2' (proves disk_load returned) ---
    mov dx, 0x3F8
    mov al, '2'
    out dx, al

    ; Switch to VGA Graphics Mode 13h (320x200 256 colors)
    mov ah, 0x00
    mov al, 0x13
    int 0x10

    ; --- Serial debug: write '3' (proves VGA mode switch done) ---
    mov dx, 0x3F8
    mov al, '3'
    out dx, al

    ; Switch to 32 bit protected mode
    call switch_to_pm

    jmp $

; Include standard 16-bit printing routines
%include "print_string.asm"
%include "disk_load.asm"
%include "gdt.asm"
%include "print_string_pm.asm"
%include "switch_to_pm.asm"

[bits 16]
load_kernel:
    mov bx, MSG_LOAD_KERNEL
    call print_string

    mov bx, KERNEL_OFFSET ; Setup parameters for our disk_load routine
%ifdef KERNEL_SECTORS
    mov dh, KERNEL_SECTORS ; Auto-calculated by build.bat
%else
    mov dh, 80             ; Fallback: load 80 sectors (40KB)
%endif
    mov dl, [BOOT_DRIVE]
    call disk_load
    ret


[bits 32]
BEGIN_PM:
    ; --- Serial debug: write '4' (proves PM transition worked) ---
    mov dx, 0x3F8
    mov al, '4'
    out dx, al

    mov ebx, MSG_PROT_MODE
    call print_string_pm

    ; Jump to the loaded kernel!
    call KERNEL_OFFSET

    jmp $

; Data
BOOT_DRIVE      db 0
MSG_REAL_MODE   db 13, 10, "Started in 16-bit Real Mode", 13, 10, 0
MSG_PROT_MODE   db "Successfully landed in 32-bit Protected Mode", 0
MSG_LOAD_KERNEL db "Loading kernel into memory...", 13, 10, 0

; Bootsector padding
times 510-($-$$) db 0
dw 0xaa55
