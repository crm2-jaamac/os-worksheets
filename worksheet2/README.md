# Worksheet 2 – Starting a Tiny OS (Part 1) & Inputs and Interrupts (Part 2)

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
My test kernel (first called `kmain()`, renamed `fb_demo()` in Part 2 so the `demo` command can still run it) tests every part of the API: colours, numbers (including a negative one), `fb_move` to the middle of the screen, and all 16 colours. I ran it with `make run-curses`, which runs qemu in **curses** mode so the framebuffer shows in the terminal:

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

## What I learned in Part 1
- How a computer boots: BIOS → GRUB → my kernel, and why the multiboot header is needed.
- Why the kernel is loaded at 1 MB and how a linker script controls that.
- C needs a stack, and the stack grows downwards from the top.
- The cdecl calling convention: push arguments right to left, result in `eax`, caller cleans up.
- The difference between memory-mapped I/O (the framebuffer at `0xB8000`) and I/O ports (the cursor, with `out`).

---

# Part 2 – Inputs & Interrupts

Part 2 adds keyboard input to the OS using **interrupts**, then builds an input buffer API and a small terminal on top of it. It follows chapter 6 of the OS book.

New files:

```
drivers/
├── type.h                              (u8int, u16int, u32int ... types)
├── pic.h, pic.c                        (Programmable Interrupt Controller)
├── interrupts.h, interrupts.c          (IDT setup + C interrupt handler + input buffer)
├── interrupt_handlers.asm              (load_idt)
├── interrupt_asm.asm                   (assembly entry for interrupt 33)
├── hardware_interrupt_enabler.h/.asm   (sti / cli)
├── keyboard.h, keyboard.c              (scan code -> ASCII)
└── input.h, input.c                    (getc, readline)
source/
└── kernel.c                            (kmain + the terminal)
```

## Task 1 – Display keyboard input

### How a key press reaches my code
1. A key is pressed and the keyboard sends **IRQ 1**.
2. The **PIC** turns IRQ 1 into **interrupt 33**. I remap the PIC so hardware interrupts start at 32, because 0–31 are used by the CPU for its own exceptions.
3. The CPU looks up entry 33 in the **IDT** (Interrupt Descriptor Table) and jumps to `interrupt_handler_33`.
4. The assembly handler pushes the interrupt number and saves all the registers, then calls the C function `interrupt_handler`.
5. The C handler reads the **scan code** from port `0x60`, converts it to ASCII and prints it.
6. It tells the PIC "done" (`pic_acknowledge`). Otherwise the PIC would never send another keyboard interrupt.
7. The registers are restored and `iret` returns to whatever the CPU was doing.

### The IDT
Each IDT entry is 8 bytes and says where the handler is:

```c
idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF;
idt_descriptors[index].offset_low  = address & 0xFFFF;
idt_descriptors[index].segment_selector = 0x08;   /* kernel code segment */
/* P = 1 (present), DPL = 0 (kernel only), 0xE = 32-bit interrupt gate */
idt_descriptors[index].type_and_attr = (0x01 << 7) | (0x00 << 5) | 0x0E;
```

`load_idt` uses the `lidt` instruction to tell the CPU where the table is. After the PIC is remapped, every IRQ is masked (switched off) and then only the keyboard (IRQ 1) is unmasked:

```c
outb(PIC_1_DATA, inb(PIC_1_DATA) & ~(1 << 1));
```

Masking matters: if the timer (IRQ 0) were left on, it would fire interrupt 32, which has no IDT entry, and the OS would crash.

### The assembly handler
The macro creates `interrupt_handler_33`, which pushes a fake error code and the interrupt number so the stack always looks the same. Then the common handler saves the registers, calls C, restores them, removes the 2 pushed values (`add esp, 8`) and returns with `iret`.

Because `edi` is pushed last, it is at the lowest address, so it is the **first** field of `struct cpu_state` in C.

### Scan codes
The keyboard doesn't send letters, it sends **scan codes** (a number for each key). I used a lookup table: the scan code is the index and the value is the ASCII character. Key **releases** have bit 7 set (`scan_code & 0x80`), so they are ignored.

```c
static const char scancode_ascii[] = {
    0, 0, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    0, 'q','w','e','r','t','y','u','i','o','p','[',']','\n', ...
};
```

Backspace calls `fb_backspace()`, Enter calls `fb_newline()`, and everything else is written with `fb_write_char()`.

![keyboard input](screenshots/06_p2_task1_keyboard.png)

## Task 2 – Input buffer API: `getc()` and `readline()`

### Circular buffer
The interrupt handler stores every key in a **circular buffer** of 256 characters. `buffer_head` is where the next key is written and `buffer_tail` is where the next key is read. Both wrap around to 0 with `% INPUT_BUFFER_SIZE`, so the same memory is reused.

```c
if ((buffer_head + 1) % INPUT_BUFFER_SIZE != buffer_tail) {   /* not full */
    input_buffer[buffer_head] = ascii;
    buffer_head = (buffer_head + 1) % INPUT_BUFFER_SIZE;
}
```

- **Empty:** `head == tail`
- **Full:** `head + 1 == tail`. New keys are dropped instead of overwriting ones that haven't been read (this is how buffer overflow is handled).

The buffer variables are `volatile`, because they are changed by the interrupt handler, so the compiler must re-read them every time instead of keeping an old value.

### getc()
```c
while (buffer_head == buffer_tail)      /* nothing typed yet */
    __asm__ volatile ("hlt");           /* sleep until the next interrupt */
disable_hardware_interrupts();          /* cli */
c = input_buffer[buffer_tail];
buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
enable_hardware_interrupts();           /* sti */
```

- `hlt` makes the CPU sleep until a key is pressed, instead of spinning at 100%.
- **Synchronisation:** interrupts are switched off (`cli`) while reading the buffer, so the handler can't change it halfway through, then switched back on (`sti`).

### readline()
`readline(buf, size)` calls `getc()` until Enter is pressed, then adds `'\0'` to end the string.
- It only stores `size - 1` characters, so it can never write past the end of `buf`.
- Backspace removes the last character, but only if there is one, so you can't delete the `myos>` prompt.
- While `readline` is running, the interrupt handler's own echo is switched off (`keyboard_echo = 0`) and `readline` prints the characters itself.

## Task 3 – Terminal

`kmain` shows a `myos>` prompt, reads a line with `readline`, then runs the command, forever.

### Commands
Commands are stored in a table, as suggested in the worksheet, so adding a new command is just one new line:

```c
struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);     /* pointer to the function to run */
};

static struct command commands[] = {
    { "help",     "show this list",               cmd_help },
    { "echo",     "echo [text] - print the text", cmd_echo },
    { "clear",    "clear the screen",             cmd_clear },
    { "version",  "show the OS version",          cmd_version },
    { "demo",     "framebuffer demo (Part 1)",    cmd_demo },
    { "shutdown", "stop the OS",                  cmd_shutdown },
};
```

### Parsing
1. Skip any spaces at the start. If the line is empty, do nothing.
2. Find the first space and replace it with `'\0'`. Now the line is two strings: the **command** and the **arguments**.
3. Look the command up in the table with my own `str_equal` (there's no C library, so no `strcmp`).
4. Call its function with the arguments, or print an "Unknown command" error in red.

`shutdown` disables interrupts (`cli`) and halts the CPU (`hlt`), so nothing can wake it up again.

![help command](screenshots/07_p2_terminal_help.png)

### Testing

| Input | Expected | Result |
|---|---|---|
| `help` | list of all commands | ✅ |
| `echo hello from rashid` | prints `hello from rashid` | ✅ |
| `version` | `RashidOS version 1.0` | ✅ |
| `yellow` (not a command) | red "Unknown command" | ✅ |
| `echo testing backspace` (with backspaces while typing) | deleted letters don't appear | ✅ |
| empty line | nothing happens, new prompt | ✅ |

![terminal commands](screenshots/08_p2_terminal_commands.png)

`make run-curses` now runs for 120 seconds so there is time to type commands.

## What I learned in Part 2
- How hardware interrupts work: device → PIC → IDT → handler → acknowledge → `iret`.
- Why the PIC must be remapped and why unused IRQs must be masked.
- How the keyboard sends scan codes, not letters.
- How a circular buffer works and why the interrupt handler and `getc` need synchronising (`cli` / `sti`, `volatile`).
- How a shell splits a line into a command and arguments, and uses a table of function pointers to run commands.

## Use of AI
I used an AI assistant (Claude) as a learning aid to explain the concepts (booting, the stack, interrupts, the PIC and IDT), help debug build problems and help me set up the Makefile. I built, ran and tested the OS myself and can explain how each part works.
