; load dh sectors to es:bx from drive dl
disk_load:
    push dx
    push bx

    mov al, dh       ; total sectors to read
    mov ch, 0x00     ; start at cylinder 0
    mov dh, 0x00     ; start at head 0
    mov cl, 0x02     ; start at sector 2 (sector 1 = bootloader)

.read_loop:
    cmp al, 0
    je .done

    push ax
    mov ah, 0x02     ; BIOS read sector
    mov al, 1        ; read 1 sector at a time
    int 0x13
    jc disk_error
    pop ax

    dec al
    add bx, 512
    jnc .skip_es_update
    ; bx overflowed 0xFFFF and wrapped to 0x0000
    ; Advance the ES segment by 64KB (0x1000 paragraphs) to continue reading
    push ax
    mov ax, es
    add ax, 0x1000
    mov es, ax
    pop ax
.skip_es_update:

    inc cl
    cmp cl, 19       ; past sector 18? (floppy sectors are 1-18)
    jl .read_loop    ; not yet, keep going on this track

    ; --- Track exhausted, move to next head/cylinder ---
    mov cl, 1        ; reset to sector 1
    inc dh
    cmp dh, 2        ; past head 1?
    jl .read_loop    ; no, use next head

    ; --- Both heads done, next cylinder ---
    mov dh, 0
    inc ch
    jmp .read_loop

.done:
    pop bx
    pop dx
    ret

disk_error:
    mov bx, DISK_ERROR_MSG
    call print_string
    jmp $

DISK_ERROR_MSG db "Disk read error!", 0
