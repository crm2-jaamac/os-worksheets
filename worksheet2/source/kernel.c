#include "drivers/frame_buffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"

void kmain(void)
{
    fb_set_color(FB_WHITE, FB_BLACK);
    fb_clear();
    fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("RashidOS - keyboard test (Part 2, Task 1)\n");
    fb_set_color(FB_WHITE, FB_BLACK);
    fb_write_string("Start typing:\n");
    interrupts_install_idt();           /* set up the IDT and the PIC */
    enable_hardware_interrupts();       /* sti - let interrupts happen */
}
