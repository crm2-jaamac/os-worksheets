#ifndef INCLUDE_PIC_H
#define INCLUDE_PIC_H
#include "drivers/type.h"

#define PIC_1_COMMAND   0x20
#define PIC_1_DATA      0x21
#define PIC_2_COMMAND   0xA0
#define PIC_2_DATA      0xA1
#define PIC_1_OFFSET    0x20    /* IRQ 0-7  -> interrupts 32-39 */
#define PIC_2_OFFSET    0x28    /* IRQ 8-15 -> interrupts 40-47 */
#define PIC_2_END       (PIC_2_OFFSET + 7)
#define PIC_ACKNOWLEDGE 0x20
#define PIC_ICW1_INIT   0x10
#define PIC_ICW1_ICW4   0x01
#define PIC_ICW4_8086   0x01

void pic_remap(s32int offset1, s32int offset2);
void pic_acknowledge(u32int interrupt);

#endif
