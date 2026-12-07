%include "asm_io.inc"

segment .data
    msg1    db  "Enter a number: ", 0
    msg2    db  "The sum of ", 0
    msg3    db  " and ", 0
    msg4    db  " is: ", 0

segment .bss
    integer1    resd 1
    integer2    resd 1
    result      resd 1

segment .text
    global asm_main
asm_main:
    pusha
    mov  eax, msg1          ; eax = ADDRESS of msg1 (no brackets)
    call print_string
    call read_int           ; user types a number -> goes into eax
    mov  [integer1], eax
    mov  eax, msg1
    call print_string
    call read_int
    mov  [integer2], eax

    mov  eax, [integer1]    ; eax = VALUE of integer1 (brackets)
    add  eax, [integer2]
    mov  [result], eax

    mov  eax, msg2
    call print_string
    mov  eax, [integer1]
    call print_int
    mov  eax, msg3
    call print_string
    mov  eax, [integer2]
    call print_int
    mov  eax, msg4
    call print_string
    mov  eax, [result]
    call print_int
    call print_nl
    popa
    mov  eax, 0
    ret
