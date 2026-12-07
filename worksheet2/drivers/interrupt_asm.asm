extern interrupt_handler

%macro no_error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword 0                    ; fake error code
    push dword %1                   ; the interrupt number
    jmp  common_interrupt_handler
%endmacro

common_interrupt_handler:
    push eax                        ; save the registers
    push ebx
    push ecx
    push edx
    push ebp
    push esi
    push edi
    call interrupt_handler          ; call the C handler
    pop  edi                        ; restore the registers
    pop  esi
    pop  ebp
    pop  edx
    pop  ecx
    pop  ebx
    pop  eax
    add  esp, 8                     ; remove interrupt number + error code
    iret                            ; return to whatever was interrupted

no_error_code_interrupt_handler 33  ; interrupt 33 = keyboard (IRQ1)
