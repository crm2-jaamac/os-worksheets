#include "drivers/interrupts.h"
#include "drivers/pic.h"
#include "drivers/io.h"
#include "drivers/frame_buffer.h"
#include "drivers/keyboard.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD 33

struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
struct IDT idt;

void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF;
    idt_descriptors[index].offset_low  = address & 0xFFFF;
    idt_descriptors[index].segment_selector = 0x08;     /* kernel code segment */
    idt_descriptors[index].reserved = 0x00;
    /* P = 1 (present), DPL = 0 (kernel only), 0xE = 32-bit interrupt gate */
    idt_descriptors[index].type_and_attr = (0x01 << 7) | (0x00 << 5) | 0x0E;
}

void interrupts_install_idt(void)
{
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);
    idt.address = (u32int) &idt_descriptors;
    idt.size = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT;
    load_idt((u32int) &idt);
    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);
    outb(PIC_1_DATA, inb(PIC_1_DATA) & ~(1 << 1));      /* unmask IRQ1 (keyboard) */
}

/* circular buffer of typed characters (used by getc in Task 2) */
#define INPUT_BUFFER_SIZE 256
volatile u8int  input_buffer[INPUT_BUFFER_SIZE];
volatile u32int buffer_head = 0;        /* next free slot */
volatile u32int buffer_tail = 0;        /* next character to read */
volatile int    keyboard_echo = 1;      /* 1 = show keys on screen */

void interrupt_handler(__attribute__((unused)) struct cpu_state cpu, u32int interrupt,
                       __attribute__((unused)) struct stack_state stack)
{
    u8int ascii;
    if (interrupt == INTERRUPTS_KEYBOARD) {
        while (inb(0x64) & 1) {                         /* keyboard has data */
            ascii = keyboard_scan_code_to_ascii(keyboard_read_scan_code());
            if (ascii == 0)
                continue;
            if (keyboard_echo) {
                if (ascii == '\b')      fb_backspace();
                else if (ascii == '\n') fb_newline();
                else                    fb_write_char(ascii);
            }
            if ((buffer_head + 1) % INPUT_BUFFER_SIZE != buffer_tail) {
                input_buffer[buffer_head] = ascii;
                buffer_head = (buffer_head + 1) % INPUT_BUFFER_SIZE;
            }
        }
    }
    pic_acknowledge(interrupt);
}
