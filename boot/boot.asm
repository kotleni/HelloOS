%define STACK_SIZE 0x4000

FMBALIGN  equ  1 << 0            ; align loaded modules on page boundaries
FMEMINFO  equ  1 << 1            ; provide memory map
FVIDMODE  equ  1 << 2            ; try to set graphics mode
FLAGS     equ  FMBALIGN | FMEMINFO | FVIDMODE
MAGIC     equ  0x1BADB002
CHECKSUM  equ -(MAGIC + FLAGS)

bits 32
section .text
        ; multiboot spec
        align 4

        dd MAGIC        ; magic
        dd FLAGS        ; flags
        dd CHECKSUM     ; checksum

        ; address tag
        dd 0            ; header_addr
        dd 0            ; load_addr
        dd 0            ; load_end_addr
        dd 0            ; bss_end_addr
        dd 0            ; entry_addr

        ; graphics tag
        dd 0            ; mode_type
        dd 640          ; width
        dd 480          ; height
        dd 32           ; depth

global start
extern kmain
extern _bss_start
extern _bss_end

start:
  ; disable interrupts
  cli

  ; set stack to top of reserved area
  mov esp, stack_space

  ; save multiboot magic (eax) and info addr (ebx):
  ; rep stosd below clobbers eax/ecx/edi, and the stack
  ; lives inside .bss so we must not push before zeroing
  mov esi, eax
  mov edx, ebx

  ; enable FPU/SSE: clang emits movss/ucomiss/addss even for
  ; a simple float loop, which faults (#UD -> triple fault ->
  ; reboot) when CR4.OSFXSR is clear
  mov eax, cr0
  and ax, 0xFFFB
  or ax, 0x2
  mov cr0, eax
  mov eax, cr4
  or ax, 0x600
  mov cr4, eax

  ; zero .bss (uninitialized malloc nodes etc.)
  mov edi, _bss_start
  mov ecx, _bss_end
  sub ecx, edi
  shr ecx, 2
  xor eax, eax
  rep stosd

  ; push magic and multiboot_info_t addr
  push edx
  push esi

  ; call function from c
  call kmain
  hlt

section .bss
resb STACK_SIZE
stack_space:
