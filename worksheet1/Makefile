# Makefile for Worksheet 1
SRC      = src
ASM      = nasm
ASMFLAGS = -f elf
CC       = gcc
CFLAGS   = -m32

PROGRAMS = task1 task1_2 task2_welcome task2_array task2_range

all: $(PROGRAMS)

$(SRC)/driver.o: $(SRC)/driver.c
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC)/asm_io.o: $(SRC)/asm_io.asm $(SRC)/asm_io.inc
	$(ASM) $(ASMFLAGS) $< -o $@

$(SRC)/%.o: $(SRC)/%.asm $(SRC)/asm_io.inc
	$(ASM) $(ASMFLAGS) -I$(SRC)/ $< -o $@

$(PROGRAMS): %: $(SRC)/%.o $(SRC)/driver.o $(SRC)/asm_io.o
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f $(SRC)/*.o $(PROGRAMS)

.PHONY: all clean
