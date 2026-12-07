#include "drivers/pic.h"
#include "drivers/io.h"

/* pic_remap - move the hardware interrupts to 32-47 so they
   don't clash with the CPU's own exceptions (0-31) */
void pic_remap(s32int offset1, s32int offset2)
{
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_1_DATA, offset1);      /* master PIC starts at offset1 */
    outb(PIC_2_DATA, offset2);      /* slave PIC starts at offset2 */
    outb(PIC_1_DATA, 4);            /* slave is connected to IRQ2 */
    outb(PIC_2_DATA, 2);
    outb(PIC_1_DATA, PIC_ICW4_8086);
    outb(PIC_2_DATA, PIC_ICW4_8086);
    outb(PIC_1_DATA, 0xFF);         /* mask (turn off) every IRQ for now */
    outb(PIC_2_DATA, 0xFF);
}

/* pic_acknowledge - tell the PIC we've finished handling the interrupt */
void pic_acknowledge(u32int interrupt)
{
    if (interrupt < PIC_1_OFFSET || interrupt > PIC_2_END)
        return;
    if (interrupt >= PIC_2_OFFSET)
        outb(PIC_2_COMMAND, PIC_ACKNOWLEDGE);
    outb(PIC_1_COMMAND, PIC_ACKNOWLEDGE);
}
