global outb
; outb - send a byte to an I/O port
; [esp + 8] = data byte, [esp + 4] = port, [esp] = return address
outb:
    mov al, [esp + 8]
    mov dx, [esp + 4]
    out dx, al
    ret

global inb
; inb - read a byte from an I/O port (used later for the keyboard)
inb:
    mov dx, [esp + 4]
    in  al, dx
    ret
