OUTPUT_FORMAT(elf32-i386)
ENTRY(start)

PHDRS
{
    text PT_LOAD FLAGS (rx);
    data PT_LOAD FLAGS (rw);
}

SECTIONS
{
    . = 2M;
    PROVIDE (_kernel_base = .);

    .text : 
    { 
        *(.multiboot)
        *(.text) 
    } :text

    .rodata :
    {
        *(.rodata*)
    } :text

    .data : 
    { 
        *(.data) 
    } :data

    .bss : 
    {
        PROVIDE (_bss_start = .);
        *(.bss)
        *(COMMON)
        PROVIDE (_bss_end = .);
        PROVIDE (_malloc_base = .);
    } :data
}