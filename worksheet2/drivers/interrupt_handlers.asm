global load_idt
; load_idt - load the IDT. [esp + 4] = address of the IDT
load_idt:
    mov eax, [esp + 4]
    lidt [eax]
    ret
