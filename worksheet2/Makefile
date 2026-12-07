ASM      = nasm
ASMFLAGS = -f elf
CC       = gcc
CFLAGS   = -I. -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie -nostartfiles -nodefaultlibs -Wall -Wextra -c
LDFLAGS  = -T source/link.ld -melf_i386

ASM_SRC  = $(filter-out source/loader.asm, $(wildcard source/*.asm drivers/*.asm))
C_SRC    = $(wildcard source/*.c drivers/*.c)
OBJECTS  = source/loader.o $(ASM_SRC:.asm=.o) $(C_SRC:.c=.o)

all: os.iso

kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o os.iso iso

run: os.iso
	timeout --foreground 15 qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.asm
	$(ASM) $(ASMFLAGS) $< -o $@

clean:
	rm -f source/*.o drivers/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt

.PHONY: all run clean

run-curses: os.iso
	-timeout --foreground 120 qemu-system-i386 -display curses -boot d -cdrom os.iso -m 32
	@stty sane
