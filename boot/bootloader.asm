[ORG 0x7C00]
[BITS 16]

boot:
    cli
    cld
    mov [boot_drive], dl
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    mov ax, 0x0003
    int 0x10
    mov si, boot_msg
    call print_string

    call load_kernel
    test ax, ax
    jnz disk_error

    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:protected_mode

print_string:
    push ax
    push bx
.loop:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .loop
.done:
    pop bx
    pop ax
    ret

load_kernel:
    mov ax, 0x1000
    mov es, ax
    xor bx, bx
    xor ah, ah
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    mov ah, 0x02
    mov al, 32
    mov ch, 0
    mov cl, 2
    mov dh, 0
    mov dl, [boot_drive]
    int 0x13
    jc disk_error
    xor ax, ax
    ret

disk_error:
    mov si, disk_error_msg
    call print_string
    cli
.halt:
    hlt
    jmp .halt

[BITS 32]
protected_mode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000
    jmp 0x08:0x10000

[BITS 16]
align 8
gdt_start:
    dq 0
gdt_code:
    dw 0xffff
    dw 0
    db 0
    db 10011010b
    db 11001111b
    db 0
gdt_data:
    dw 0xffff
    dw 0
    db 0
    db 10010010b
    db 11001111b
    db 0
gdt_end:
gdt_descriptor:
    dw gdt_end-gdt_start-1
    dd gdt_start

boot_msg: db "Booting Custom OS...", 13, 10, 0
disk_error_msg: db "Disk read error", 13, 10, 0
boot_drive: db 0

times 510-($-$$) db 0
dw 0xAA55
