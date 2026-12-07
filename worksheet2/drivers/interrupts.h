#ifndef INCLUDE_INTERRUPTS_H
#define INCLUDE_INTERRUPTS_H
#include "drivers/type.h"

struct IDT {                    /* what lidt loads */
    u16int size;
    u32int address;
} __attribute__((packed));

struct IDTDescriptor {          /* one entry in the IDT (8 bytes) */
    u16int offset_low;          /* handler address bits 0-15 */
    u16int segment_selector;    /* code segment (0x08) */
    u8int  reserved;
    u8int  type_and_attr;       /* present, privilege, gate type */
    u16int offset_high;         /* handler address bits 16-31 */
} __attribute__((packed));

struct cpu_state {              /* in this order because edi was pushed last */
    u32int edi, esi, ebp, edx, ecx, ebx, eax;
} __attribute__((packed));

struct stack_state {
    u32int error_code, eip, cs, eflags;
} __attribute__((packed));

void interrupt_handler(struct cpu_state cpu, u32int interrupt, struct stack_state stack);
void interrupts_install_idt(void);
void load_idt(u32int idt_address);
void interrupt_handler_33(void);

#endif
