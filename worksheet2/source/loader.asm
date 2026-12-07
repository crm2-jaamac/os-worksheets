global loader
extern sum_of_three
extern factorial
extern max_of_two
extern kmain

MAGIC_NUMBER      equ 0x1BADB002
FLAGS             equ 0x0
CHECKSUM          equ -MAGIC_NUMBER
KERNEL_STACK_SIZE equ 4096

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE

    push dword 3
    push dword 2
    push dword 1
    call sum_of_three
    add  esp, 12
    mov  ebx, eax

    push dword 5
    call factorial
    add  esp, 4
    mov  esi, eax

    push dword 9
    push dword 4
    call max_of_two
    add  esp, 8
    mov  edi, eax

    call kmain
    mov  eax, 0xCAFEBABE
.loop:
    jmp .loop
