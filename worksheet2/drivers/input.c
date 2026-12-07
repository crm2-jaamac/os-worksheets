#include "drivers/input.h"
#include "drivers/frame_buffer.h"
#include "drivers/hardware_interrupt_enabler.h"

/* the circular buffer lives in interrupts.c (filled by the keyboard interrupt) */
extern volatile u8int  input_buffer[INPUT_BUFFER_SIZE];
extern volatile u32int buffer_head;
extern volatile u32int buffer_tail;

/* getc - wait for a key, remove it from the buffer and return it */
u8int getc(void)
{
    u8int c;
    while (buffer_head == buffer_tail)          /* buffer empty */
        __asm__ volatile ("hlt");               /* sleep until next interrupt */
    disable_hardware_interrupts();              /* stop the handler changing it */
    c = input_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
    enable_hardware_interrupts();
    return c;
}

/* readline - read keys until Enter, store at most size-1 chars + '\0' */
int readline(char *buf, int size)
{
    int len = 0;
    u8int c;
    while (1) {
        c = getc();
        if (c == '\n') {
            fb_newline();
            break;
        }
        if (c == '\b') {
            if (len > 0) {                      /* never delete the prompt */
                len--;
                fb_backspace();
            }
            continue;
        }
        if (len < size - 1) {                   /* stop if the buffer is full */
            buf[len++] = c;
            fb_write_char(c);
        }
    }
    buf[len] = '\0';
    return len;
}
