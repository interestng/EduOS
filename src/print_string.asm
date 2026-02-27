; Prints a string in 16-bit real mode
; ebx must point to the null-terminated string
print_string:
    pusha
.loop:
    mov al, [bx]
    cmp al, 0
    je .done

    mov ah, 0x0e
    int 0x10

    add bx, 1
    jmp .loop

.done:
    popa
    ret
