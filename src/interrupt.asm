; This file contains the actual assembly routines for the CPU Exceptions (ISRs)
; and Hardware Interrupts (IRQs) that we mapped in our C Code.
[bits 32]

extern isr_handler
extern irq_handler

; Common ISR code
isr_common_stub:
    ; 1. Save CPU state
    pusha
    
    mov ax, ds
    push eax
    
    mov ax, 0x10  ; load the kernel data segment descriptor
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    ; 2. Call C handler
    push esp      ; push the current stack pointer (registers_t *)
    call isr_handler
    add esp, 4    ; restore esp after C call
    
    ; 3. Restore state
    pop ebx       ; pop the original data segment descriptor
    mov ds, bx
    mov es, bx
    mov fs, bx
    mov gs, bx
    
    popa
    add esp, 8    ; cleans up the pushed error code and pushed ISR number
    sti
    iret

; Common IRQ code. This is very similar to ISR code
irq_common_stub:
    pusha
    
    mov ax, ds
    push eax
    
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    push esp
    ; `irq_handler` in C takes `registers_t *r` and returns `uint32_t` (the new esp)
    call irq_handler 
    ; The returned `esp` is in EAX now!
    mov esp, eax
    
    pop ebx
    mov ds, bx
    mov es, bx
    mov fs, bx
    mov gs, bx
    
    popa
    add esp, 8
    sti
    iret

; -----------------------------------------------------------------------------
; We have to manually write a quick entry stub for every single interrupt
; number (0-255). We will just do the CPU exceptions (0-31) and the two IRQs
; we care about right now: IRQ0 (Timer) and IRQ1 (Keyboard).

; Macro to generate ISR stubs without error codes
%macro ISR_NOERRCODE 1
    global isr%1
    isr%1:
        cli
        push dword 0 ; push dummy error code
        push dword %1 ; push interrupt number
        jmp isr_common_stub
%endmacro

; Macro to generate ISR stubs with error codes
%macro ISR_ERRCODE 1
    global isr%1
    isr%1:
        cli
        ; Error code is automatically pushed by CPU
        push dword %1 ; push interrupt number
        jmp isr_common_stub
%endmacro

; Macro to generate IRQ stubs
%macro IRQ 2
    global irq%1
    irq%1:
        cli
        push dword 0
        push dword %2
        jmp irq_common_stub
%endmacro

; CPU Exception Interrupts
ISR_NOERRCODE 0
ISR_NOERRCODE 1
ISR_NOERRCODE 2
ISR_NOERRCODE 3
ISR_NOERRCODE 4
ISR_NOERRCODE 5
ISR_NOERRCODE 6
ISR_NOERRCODE 7
ISR_ERRCODE 8
ISR_NOERRCODE 9
ISR_ERRCODE 10
ISR_ERRCODE 11
ISR_ERRCODE 12
ISR_ERRCODE 13
ISR_ERRCODE 14
ISR_NOERRCODE 15
ISR_NOERRCODE 16
ISR_ERRCODE 17
ISR_NOERRCODE 18
ISR_NOERRCODE 19
ISR_NOERRCODE 20
ISR_NOERRCODE 21
ISR_NOERRCODE 22
ISR_NOERRCODE 23
ISR_NOERRCODE 24
ISR_NOERRCODE 25
ISR_NOERRCODE 26
ISR_NOERRCODE 27
ISR_NOERRCODE 28
ISR_NOERRCODE 29
ISR_ERRCODE 30
ISR_NOERRCODE 31

; Software Interrupts
ISR_NOERRCODE 128

; Hardware IRQs
; These are remapped by the PIC to interrupts 32-47.
IRQ 0, 32  ; Timer
IRQ 1, 33  ; Keyboard
IRQ 12, 44 ; Mouse
