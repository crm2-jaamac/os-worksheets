#include "drivers/frame_buffer.h"
#include "drivers/io.h"

/* The screen is memory at 0xB8000. Each cell is 2 bytes:
   byte 1 = the character, byte 2 = colour (background << 4 | foreground) */
#define FB_ADDRESS 0x000B8000
#define FB_WIDTH   80
#define FB_HEIGHT  25

/* The cursor is moved with I/O ports, not memory */
#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

static char *fb = (char *) FB_ADDRESS;
static unsigned short cursor_x = 0;
static unsigned short cursor_y = 0;
static unsigned char colour = (FB_BLACK << 4) | FB_LIGHT_GREY;

static void fb_write_cell(unsigned int i, char c, unsigned char col)
{
    fb[i * 2] = c;
    fb[i * 2 + 1] = col;
}

static void fb_update_cursor(void)
{
    unsigned short pos = cursor_y * FB_WIDTH + cursor_x;
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (pos >> 8) & 0x00FF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0x00FF);
}

static void fb_scroll(void)
{
    unsigned int i;
    for (i = 0; i < FB_WIDTH * (FB_HEIGHT - 1); i++) {
        fb[i * 2] = fb[(i + FB_WIDTH) * 2];
        fb[i * 2 + 1] = fb[(i + FB_WIDTH) * 2 + 1];
    }
    for (i = FB_WIDTH * (FB_HEIGHT - 1); i < FB_WIDTH * FB_HEIGHT; i++)
        fb_write_cell(i, ' ', colour);
    cursor_y = FB_HEIGHT - 1;
}

void fb_move(unsigned short x, unsigned short y)
{
    if (x >= FB_WIDTH)  x = FB_WIDTH - 1;
    if (y >= FB_HEIGHT) y = FB_HEIGHT - 1;
    cursor_x = x;
    cursor_y = y;
    fb_update_cursor();
}

void fb_set_color(unsigned char fg, unsigned char bg)
{
    colour = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void fb_clear(void)
{
    unsigned int i;
    for (i = 0; i < FB_WIDTH * FB_HEIGHT; i++)
        fb_write_cell(i, ' ', colour);
    fb_move(0, 0);
}

void fb_newline(void)
{
    cursor_x = 0;
    cursor_y++;
    if (cursor_y >= FB_HEIGHT)
        fb_scroll();
    fb_update_cursor();
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, c, colour);
    cursor_x++;
    if (cursor_x >= FB_WIDTH)
        fb_newline();
    else
        fb_update_cursor();
}

void fb_backspace(void)
{
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {
        cursor_y--;
        cursor_x = FB_WIDTH - 1;
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, ' ', colour);
    fb_update_cursor();
}

void fb_write_string(const char *s)
{
    while (*s)
        fb_write_char(*s++);
}

void fb_write_int(int n)
{
    char buf[12];
    int i = 0;
    unsigned int u = (n < 0) ? -(unsigned int)n : (unsigned int)n;
    if (n < 0)
        fb_write_char('-');
    do {
        buf[i++] = '0' + (u % 10);
        u = u / 10;
    } while (u > 0);
    while (i > 0)
        fb_write_char(buf[--i]);
}
