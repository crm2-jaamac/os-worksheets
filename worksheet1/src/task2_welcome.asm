%include "asm_io.inc"

segment .data
    ask_name  db "Enter your name: ", 0
    ask_num   db "How many times (51-99)? ", 0
    welcome   db "Welcome, ", 0
    err_small db "Error: number too small (must be more than 50)", 0
    err_big   db "Error: number too large (must be less than 100)", 0

segment .bss
    name   resb 64          ; 64 bytes of space for the name
    count  resd 1

segment .text
    global asm_main
asm_main:
    pusha

    ; ---- ask for name, read it one character at a time ----
    mov  eax, ask_name
    call print_string
    mov  ebx, name          ; ebx = address of the start of the buffer
read_loop:
    call read_char          ; next character -> al
    cmp  al, 10             ; 10 = newline (Enter key)
    je   end_read           ; if Enter, stop reading
    mov  [ebx], al          ; store the character in the buffer
    inc  ebx                ; move to the next slot
    jmp  read_loop
end_read:
    mov  byte [ebx], 0      ; end the string with 0 (null terminator)

    ; ---- ask for the number ----
    mov  eax, ask_num
    call print_string
    call read_int
    mov  [count], eax

    ; ---- check: must be > 50 and < 100 ----
    cmp  eax, 50
    jle  too_small
    cmp  eax, 100
    jge  too_big
    mov  ecx, [count]
print_loop:
    mov  eax, welcome
    call print_string
    mov  eax, name
    call print_string
    call print_nl
    loop print_loop
    jmp  done
too_small:
    mov  eax, err_small
    call print_string
    call print_nl
    jmp  done
too_big:
    mov  eax, err_big
    call print_string
    call print_nl
done:
    popa
    mov  eax, 0
    ret
