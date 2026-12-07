#include "drivers/keyboard.h"
#include "drivers/io.h"

#define KEYBOARD_DATA_PORT 0x60

/* read the scan code (NOT an ASCII character) of the key */
u8int keyboard_read_scan_code(void)
{
    return inb(KEYBOARD_DATA_PORT);
}

/* scan code -> ASCII lookup table for a US QWERTY keyboard (0 = no char) */
static const char scancode_ascii[] = {
    0, 0, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    0, 'q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0, 'a','s','d','f','g','h','j','k','l',';','\'','`',
    0, '\\','z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' '
};

u8int keyboard_scan_code_to_ascii(u8int scan_code)
{
    if (scan_code & 0x80)                           /* key released */
        return 0;
    if ((unsigned int) scan_code >= sizeof(scancode_ascii))
        return 0;
    return scancode_ascii[scan_code];
}
