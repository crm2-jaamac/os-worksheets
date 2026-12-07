# Worksheet 2 – Part 1: Starting a Tiny OS

**Module:** UFCFWK-15-2 Operating Systems
**Student:** Rashid Jaamac (25025683)
**Worked with:** nobody, this is individual work.

In this worksheet I built a tiny operating system that boots the machine from scratch using GRUB, calls C functions from assembly, and writes coloured text to the screen with a framebuffer driver. It follows chapters 1–4 of *The Little Book about OS Development*. Everything is built on `csctcloud.uwe.ac.uk` and run in the **qemu** emulator.

## Folder layout

```
worksheet2/
├── Makefile
├── README.md
├── screenshots/
├── drivers/
│   ├── io.asm, io.h                       (outb / inb – talk to hardware ports)
│   └── frame_buffer.c, frame_buffer.h     (framebuffer driver)
├── source/
│   ├── loader.asm                         (entry point, multiboot header, stack)
│   ├── kmain.c                            (C functions + test kernel)
│   └── link.ld                            (linker script)
└── iso/boot/grub/
    ├── menu.lst                           (GRUB config)
    └── stage2_eltorito                    (GRUB Legacy boot file)
```

![folder structure](screenshots/01_task1_structure.png)

---

## Task 1 – Booting from scratch

### The smallest OS
The first kernel only does one thing: it puts `0xCAFEBABE` in the `eax` register and loops forever.

```nasm
MAGIC_NUMBER equ 0x1BADB002     ; GRUB looks for this number
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER  ; magic + flags + checksum must equal 0

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE
.loop:
    jmp .loop
```

There is no operating system underneath us, so there is no C library and no `main`. GRUB (the bootloader) loads our kernel instead. Before GRUB jumps to our code, it checks for the **multiboot header**: the magic number `0x1BADB002`, the flags, and a checksum. They must add up to 0, which is how GRUB knows this is a real kernel and not random data.

### Linker script
Normally `gcc` links programs for us, but here we need to control **where in memory** the kernel goes, so I used a custom linker script (`link.ld`) with `ld`:

```
ENTRY(loader)              /* start running at the 'loader' label */
SECTIONS {
    . = 0x00100000;        /* load the kernel at 1 MB */
    .text ALIGN (0x1000) : { *(.text) }
    ...
}
```

The kernel is loaded at **1 MB (0x00100000)** because the memory below that is used by GRUB, the BIOS and memory-mapped I/O. Each section is aligned to 4 KB.

### Building the ISO and running it
The Makefile assembles `loader.asm`, links it into `kernel.elf`, copies it into `iso/boot/`, and uses `genisoimage` to make a bootable CD image (`os.iso`) with GRUB on it. `menu.lst` tells GRUB where the kernel is:

```
default=0
timeout=0
title os
kernel /boot/kernel.elf
```

`make run` boots the ISO in qemu, with CPU logging turned on (`-d cpu -D logQ.txt`):

![GRUB booting the kernel](screenshots/02_task1_grub_boot.png)

GRUB shows `Multiboot-elf` and the kernel loaded at `0x100000`, exactly where the linker script put it.

### Proof that it worked
The log file shows every CPU state, so I searched it for the value:

```
grep -m1 "EAX=cafebabe" logQ.txt
```

![EAX = cafebabe](screenshots/03_task1_cafebabe.png)

`EAX=cafebabe` means the machine booted and ran my code.

**Note on running qemu:** the shared server doesn't let me quit qemu with Ctrl-C, and the telnet port in the worksheet could clash with other students on the same server. Instead, my `run` rule uses `timeout --foreground` so qemu stops by itself after a few seconds and the log is written. (`--foreground` is needed, otherwise qemu can't use the terminal and freezes.)

---

## Task 2 – Calling C from assembly

C code needs a **stack** (for function arguments, return addresses and local variables), and there isn't one yet, so the loader creates one. I reserve 4 KB in the `.bss` section and point `esp` at the **top** of it, because the stack grows **downwards**:

```nasm
KERNEL_STACK_SIZE equ 4096

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE
```

Then the loader calls three C functions from `kmain.c` using the **cdecl** calling convention:
- arguments are pushed **right to left**
- the result comes back in **eax**
- the caller removes the arguments afterwards with `add esp, …`

```nasm
    push dword 3
    push dword 2
    push dword 1
    call sum_of_three     ; sum_of_three(1, 2, 3)
    add  esp, 12          ; 3 arguments x 4 bytes
    mov  ebx, eax         ; save the result in ebx
```

The three functions (`sum_of_three` from the book, plus `factorial` and `max_of_two` which I chose):

```c
int sum_of_three(int arg1, int arg2, int arg3) { return arg1 + arg2 + arg3; }
int factorial(int n)       { /* loop multiplying 2..n */ }
int max_of_two(int a, int b) { if (a > b) return a; return b; }
```

I stored each result in a different register (`ebx`, `esi`, `edi`). These are "callee-saved" in cdecl, so the next C call won't overwrite them. Then I checked them in the qemu log:

![C function results](screenshots/04_task2_c_functions.png)

| Call | Expected | Register | Result |
|---|---|---|---|
| `sum_of_three(1, 2, 3)` | 6 | EBX | ✅ `00000006` |
| `factorial(5)` | 120 = 0x78 | ESI | ✅ `00000078` |
| `max_of_two(4, 9)` | 9 | EDI | ✅ `00000009` |

`ESP=00102000` also shows the stack pointer is at the top of my 4 KB stack.

The C files are compiled with flags like `-m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector`, because there is **no standard C library** in our OS, so we can't use `printf` or anything like it.

---

## Task 3 – Framebuffer driver

### How the screen works
The text screen is **80 × 25 cells**, and it is **memory-mapped I/O**: writing to memory starting at `0xB8000` changes what's on screen. Each cell is **2 bytes**:

| Byte | Meaning |
|---|---|
| 1st | the ASCII character |
| 2nd | the colour: background in the top 4 bits, foreground in the bottom 4 bits |

```c
static void fb_write_cell(unsigned int i, char c, unsigned char col)
{
    fb[i * 2] = c;          /* character */
    fb[i * 2 + 1] = col;    /* colour */
}
```

Cell number `i` for position (x, y) is `y * 80 + x`.

### Moving the cursor with I/O ports
The blinking cursor isn't memory-mapped. It is controlled through **I/O ports** with the `out` instruction. C can't use `out` directly, so I wrote `outb` in assembly (`io.asm`):

```nasm
outb:
    mov al, [esp + 8]   ; the data byte
    mov dx, [esp + 4]   ; the port number
    out dx, al
    ret
```

The cursor position is 16 bits but the port only takes 8 bits at a time, so it's sent in two halves: port `0x3D4` says which half is coming (14 = high byte, 15 = low byte) and port `0x3D5` gets the data.

```c
outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
outb(FB_DATA_PORT, (pos >> 8) & 0x00FF);
outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
outb(FB_DATA_PORT, pos & 0x00FF);
```

I also added `inb` (read from a port), which I will need for the keyboard in Part 2.

### My framebuffer API

| Function | What it does |
|---|---|
| `fb_clear()` | fills the screen with spaces and moves the cursor to (0, 0) |
| `fb_move(x, y)` | moves the cursor to column x, row y |
| `fb_set_color(fg, bg)` | sets the text and background colour (16 colours) |
| `fb_write_char(c)` | writes one character and moves the cursor on; `\n` goes to a new line |
| `fb_write_string(s)` | writes a whole string |
| `fb_write_int(n)` | writes a number, including negative numbers |
| `fb_newline()` | goes to the start of the next line, and scrolls if at the bottom |
| `fb_backspace()` | deletes the last character (for the keyboard in Part 2) |

`fb_write_int` works by taking the last digit with `% 10`, dividing by 10, and repeating. That gives the digits backwards, so they're stored in a small array and printed in reverse.

When the cursor goes past the bottom row, `fb_scroll()` copies every line up by one and clears the last line.

### Testing it
`kmain()` is called from the loader and tests every part of the API: colours, numbers (including a negative one), `fb_move` to the middle of the screen, and all 16 colours. I ran it with `make run-curses`, which runs qemu in **curses** mode so the framebuffer shows in the terminal:

![framebuffer test](screenshots/05_task3_framebuffer.png)

Everything shows correctly: the green welcome message, the three C function results, `-42`, the yellow-on-blue text at position (30, 12), and the row of coloured `#` characters.

---

## Makefile

The Makefile finds every `.c` and `.asm` file in `source/` and `drivers/` automatically using `wildcard`, so new driver files are built without changing it. `loader.o` is always linked first so the multiboot header is at the start of the kernel.

| Command | What it does |
|---|---|
| `make` | builds `os.iso` |
| `make run` | boots it in qemu (no screen) and writes the CPU log to `logQ.txt` |
| `make run-curses` | boots it and shows the screen in the terminal |
| `make clean` | deletes everything that was built |

---

## What I learned
- How a computer boots: BIOS → GRUB → my kernel, and why the multiboot header is needed.
- Why the kernel is loaded at 1 MB and how a linker script controls that.
- C needs a stack, and the stack grows downwards from the top.
- The cdecl calling convention: push arguments right to left, result in `eax`, caller cleans up.
- The difference between memory-mapped I/O (the framebuffer at `0xB8000`) and I/O ports (the cursor, with `out`).

## Use of AI
I used an AI assistant (Claude) as a learning aid to explain the concepts, help debug build problems and help me set up the Makefile. I built, ran and tested the OS myself and can explain how each part works.
