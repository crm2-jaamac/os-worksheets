%include "asm_io.inc"

segment .data
    msg   db "Sum of 1 to 100 is: ", 0

segment .bss
    array resd 100          ; 100 numbers, 4 bytes each

segment .text
    global asm_main
asm_main:
    pusha
    ; ---- fill the array with 1..100 ----
    mov  ecx, 0             ; ecx = index (i)
fill_loop:
    mov  eax, ecx
    inc  eax                ; value = i + 1
    mov  [array + ecx*4], eax   ; array[i] = i + 1
    inc  ecx
    cmp  ecx, 100
    jl   fill_loop          ; repeat while i < 100    ; ---- add them all up ----
    mov  eax, 0             ; eax = total
    mov  ecx, 0
sum_loop:
    add  eax, [array + ecx*4]   ; total += array[i]
    inc  ecx
    cmp  ecx, 100
    jl   sum_loop

    mov  ebx, eax           ; keep the total safe in ebx
    mov  eax, msg
    call print_string
    mov  eax, ebx
    call print_int
    call print_nl
    popa
    mov  eax, 0
    ret
