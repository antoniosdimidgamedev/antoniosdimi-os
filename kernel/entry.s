.section .text
.code32
.global _start
.global asm_keyboard_handler
.global asm_timer_handler
.extern kernel_main
.extern keyboard_interrupt_handler
.extern pit_interrupt_handler
.extern __bss_start
.extern __bss_end

_start:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss
    mov $0x90000, %esp
    mov $0x90000, %ebp
    cld
    mov $__bss_start, %edi
    mov $__bss_end, %ecx
    sub %edi, %ecx
    xor %eax, %eax
    rep stosb
    call kernel_main

.halt:
    cli
    hlt
    jmp .halt

asm_keyboard_handler:
    pushal
    cld
    call keyboard_interrupt_handler
    mov $0x20, %al
    outb %al, $0x20
    popal
    iret

asm_timer_handler:
    pushal
    cld
    call pit_interrupt_handler
    mov $0x20, %al
    outb %al, $0x20
    popal
    iret
