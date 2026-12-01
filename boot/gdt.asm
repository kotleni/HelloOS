bits 32
section .text

global gdt_flush
extern gdt_ptr

gdt_flush:
    lgdt [gdt_ptr]
    jmp 0x08:.reload
.reload:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    ret

section .data
align 8

gdt_start:
    dq 0x0000000000000000
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF

global gdt_ptr
gdt_ptr:
    dw gdt_ptr - gdt_start - 1
    dd gdt_start
