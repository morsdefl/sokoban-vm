BITS 16
ORG 0x7C00

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov si, msg_title
    call print_str
    mov si, msg_map
    call print_str
    mov si, msg_key
    call print_str

    xor ah, ah
    int 0x16

    mov si, msg_done
    call print_str

.halt:
    cli
    hlt
    jmp .halt

print_str:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0x00
    mov bl, 0x07
    int 0x10
    jmp print_str
.done:
    ret

msg_title db "SOKOBAN BOOT SECTOR", 13, 10, 0
msg_map  db "#######", 13, 10, "# . # #", 13, 10, "#  $  #", 13, 10, "# .@$ #", 13, 10, "#     #", 13, 10, "#######", 13, 10, 0
msg_key  db "Press any key...", 13, 10, 0
msg_done db "Key received. Halted.", 13, 10, 0

times 510 - ($ - $$) db 0
dw 0xAA55