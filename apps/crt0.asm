[bits 32]

global _start
extern main

section .text
_start:
    ; The kernel sets up the stack and parameters before jumping here.
    ; For now, we don't pass argc/argv. Just call main.
    call main
    
    ; After main returns, loop infinitely as requested by user.
    ; mov eax, 0
    ; int 0x80
    
    ; We should never reach here, but just in case, loop forever cleanly
.hang:
    jmp .hang
