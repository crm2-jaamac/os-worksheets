#include "drivers/frame_buffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"
#include "drivers/input.h"

extern volatile int keyboard_echo;
void fb_demo(void);

struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static void cmd_help(char *args);

static void cmd_echo(char *args)     { fb_write_string(args); fb_newline(); }
static void cmd_clear(char *args)    { (void) args; fb_clear(); }
static void cmd_version(char *args)  { (void) args; fb_write_string("RashidOS version 1.0\n"); }
static void cmd_demo(char *args)     { (void) args; fb_demo(); fb_newline(); }
static void cmd_shutdown(char *args)
{
    (void) args;
    fb_write_string("Shutting down... it is now safe to turn off the machine.\n");
    disable_hardware_interrupts();
    __asm__ volatile ("hlt");
}

static struct command commands[] = {
    { "help",     "show this list",               cmd_help },
    { "echo",     "echo [text] - print the text", cmd_echo },
    { "clear",    "clear the screen",             cmd_clear },
    { "version",  "show the OS version",          cmd_version },
    { "demo",     "framebuffer demo (Part 1)",    cmd_demo },
    { "shutdown", "stop the OS",                  cmd_shutdown },
};
#define NUM_COMMANDS (sizeof(commands) / sizeof(commands[0]))

static void cmd_help(char *args)
{
    unsigned int i;
    (void) args;
    for (i = 0; i < NUM_COMMANDS; i++) {
        fb_set_color(FB_YELLOW, FB_BLACK);
        fb_write_string(commands[i].name);
        fb_set_color(FB_WHITE, FB_BLACK);
        fb_write_string(" - ");
        fb_write_string(commands[i].help);
        fb_newline();
    }
}

/* no C library, so we write our own string compare */
static int str_equal(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void run_command(char *line)
{
    char *args;
    unsigned int i;
    while (*line == ' ')                    /* skip spaces at the start */
        line++;
    if (*line == '\0')                      /* empty input: do nothing */
        return;
    args = line;
    while (*args && *args != ' ')           /* find the end of the command */
        args++;
    if (*args == ' ')
        *args++ = '\0';                     /* split: command \0 arguments */
    for (i = 0; i < NUM_COMMANDS; i++) {
        if (str_equal(line, commands[i].name)) {
            commands[i].function(args);
            return;
        }
    }
    fb_set_color(FB_LIGHT_RED, FB_BLACK);
    fb_write_string("Unknown command: ");
    fb_write_string(line);
    fb_write_string(" (type 'help')\n");
    fb_set_color(FB_WHITE, FB_BLACK);
}

void kmain(void)
{
    char line[80];
    fb_set_color(FB_WHITE, FB_BLACK);
    fb_clear();
    fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("Welcome to RashidOS! Type 'help' for commands.\n\n");
    interrupts_install_idt();
    keyboard_echo = 0;                      /* readline shows the keys now */
    enable_hardware_interrupts();
    while (1) {
        fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
        fb_write_string("myos> ");
        fb_set_color(FB_WHITE, FB_BLACK);
        readline(line, sizeof(line));
        run_command(line);
    }
}
