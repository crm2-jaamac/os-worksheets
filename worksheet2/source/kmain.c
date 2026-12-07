#include "drivers/frame_buffer.h"
/* C functions called from loader.asm */

int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int factorial(int n)
{
    int result = 1;
    for (int i = 2; i <= n; i++)
        result = result * i;
    return result;
}

int max_of_two(int a, int b)
{
    if (a > b)
        return a;
    return b;
}

/* kmain - tests the framebuffer driver */
void fb_demo(void)
{
    unsigned char c;

    fb_set_color(FB_WHITE, FB_BLACK);
    fb_clear();

    fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("Welcome to RashidOS!\n\n");

    fb_set_color(FB_WHITE, FB_BLACK);
    fb_write_string("sum_of_three(1, 2, 3) = ");
    fb_write_int(sum_of_three(1, 2, 3));
    fb_write_string("\nfactorial(5) = ");
    fb_write_int(factorial(5));
    fb_write_string("\nmax_of_two(4, 9) = ");
    fb_write_int(max_of_two(4, 9));
    fb_write_string("\nnegative number: ");
    fb_write_int(-42);

    fb_move(30, 12);
    fb_set_color(FB_YELLOW, FB_BLUE);
    fb_write_string(" fb_move(30, 12) works! ");

    fb_move(0, 20);
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_write_string("Colours: ");
    for (c = 1; c < 16; c++) {
        fb_set_color(c, FB_BLACK);
        fb_write_char('#');
    }
}
