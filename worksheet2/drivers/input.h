#ifndef INCLUDE_INPUT_H
#define INCLUDE_INPUT_H
#include "drivers/type.h"
#define INPUT_BUFFER_SIZE 256
u8int getc(void);
int readline(char *buf, int size);
#endif
