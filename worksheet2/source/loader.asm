global loader                   ; entry point for the linker

MAGIC_NUMBER equ 0x1BADB002     ; multiboot magic number GRUB looks for
FLAGS        equ 0x0            ; multiboot flags
CHECKSUM     equ -MAGIC_NUMBER  ; magic + flags + checksum = 0

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE         ; write 0xCAFEBABE into eax
.loop:
    jmp .loop                   ; loop forever
