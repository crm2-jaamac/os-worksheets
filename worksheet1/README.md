# Worksheet 1 – An echo of Assembler

**Module:** UFCFWK-15-2 Operating Systems
**Student:** Rashid Jaamac (25025683)
**Worked with:** nobody, this is individual work.

All programs are built and run on `csctcloud.uwe.ac.uk` using 32-bit x86 assembly (NASM). A small C program called `driver.c` calls the function `asm_main` in each program.
The `asm_io` library from the *PC Assembly Language* book (`print_int`, `print_string`, `read_int`, `read_char`, `print_nl`) is used for input and output.

## Folder layout

```
worksheet1/
├── Makefile
├── README.md
├── screenshots/
└── src/
    ├── asm_io.asm, asm_io.inc   (I/O library, from Blackboard)
    ├── driver.c                 (C main that calls asm_main)
    ├── task1.asm, task1_2.asm
    └── task2_welcome.asm, task2_array.asm, task2_range.asm
```

---

## Task 1 – Calling assembly from C

### How assembly and C work together
The C `main` function is in `driver.c`. It calls `asm_main` after declaring it with the **cdecl** calling convention:

```c
int __attribute__((cdecl)) asm_main( void );
```

After each file is converted to an **object file** (`.o`), all of the object files are linked into one program:

```
nasm -f elf task1.asm -o task1.o      # assemble my code
nasm -f elf asm_io.asm -o asm_io.o    # assemble the I/O library
gcc -m32 -c driver.c -o driver.o      # compile the C driver
gcc -m32 driver.o task1.o asm_io.o -o task1   # link them together
```

`-m32` is needed because the server is 64-bit but these programs are 32-bit.

### task1.asm – adding two numbers in memory (slide 18)
The two numbers are stored in the `.data` segment (values that start with a value), and the result goes in the `.bss` segment (space with no starting value).

```nasm
segment .data
    integer1    dd  15      ; dd = 4-byte number
    integer2    dd  6
segment .bss
    result      resd 1      ; reserve space for one 4-byte number
```

```nasm
    mov  eax, [integer1]    ; [ ] = the value stored at that address
    add  eax, [integer2]
    mov  [result], eax
    call print_int          ; prints whatever is in eax
```

`pusha` and `popa` save and restore all the registers, so the C code gets them back unchanged. `mov eax, 0` then `ret` returns 0 to `driver.c`, meaning the program finished OK.

![task1 output](screenshots/01_task1.png)

**Result:** prints `21` (15 + 6).

### task1_2.asm – reading two numbers from the user (slide 22)
This version asks the user for two numbers with `read_int` (the number ends up in `eax`) and prints a full sentence.

The key thing I learned here is the difference between an **address** and a **value**:

```nasm
    mov  eax, msg1          ; no brackets = ADDRESS of the string (print_string needs this)
    call print_string
    mov  eax, [integer1]    ; brackets = the VALUE stored there (print_int needs this)
    call print_int
```

Strings are defined with `db` and end with a `0` so `print_string` knows where to stop.

![task1_2 output](screenshots/02_task1_2.png)

---

## Task 2 – Loops and conditionals

In assembly there is no `if` or `for`. Instead:
- **if** = `cmp` (compare two values, which sets the FLAGS) followed by a conditional jump such as `je` (equal), `jl` (less), `jle` (less or equal), `jg` (greater), `jge` (greater or equal).
- **loop** = a label to jump back to, plus a counter.

### task2_welcome.asm – name and welcome message
The program asks for the user's name, then how many times to print a welcome message. The number must be **more than 50 and less than 100**, otherwise an error is shown.

**Reading the name.** `asm_io` has no "read string" function, so I read one character at a time with `read_char` until the Enter key (ASCII 10), storing each character in a 64-byte buffer, then add a `0` to end the string:

```nasm
read_loop:
    call read_char          ; next character -> al
    cmp  al, 10             ; Enter key?
    je   end_read
    mov  [ebx], al          ; store it in the buffer
    inc  ebx                ; move to the next byte
    jmp  read_loop
end_read:
    mov  byte [ebx], 0      ; null terminator
```

**Checking the range (the "if").**

```nasm
    cmp  eax, 50
    jle  too_small          ; 50 or less -> error
    cmp  eax, 100
    jge  too_big            ; 100 or more -> error
```

**Printing it N times (the "for loop").** The `loop` instruction uses `ecx` as the counter. It takes 1 off `ecx` and jumps back until `ecx` is 0:

```nasm
    mov  ecx, [count]
print_loop:
    ...print "Welcome, <name>"...
    loop print_loop
```

**Testing.** I tested a valid number and both error cases. To prove it prints exactly 55 lines I piped the output into `grep -c`, which counts the matching lines:

![55 welcome messages](screenshots/03_task2_welcome_55.png)

| Input | Expected | Result |
|---|---|---|
| Rashid, 55 | 55 welcome lines | ✅ `grep -c` shows 55 |
| Rashid, 20 | "too small" error | ✅ |
| Rashid, 150 | "too large" error | ✅ |

![error tests](screenshots/04_task2_welcome_errors.png)

### task2_array.asm – array of 1 to 100, summed
An array of 100 numbers is reserved with `resd 100` (100 × 4 bytes). One loop fills it with 1–100 and a second loop adds them up.

```nasm
fill_loop:
    mov  eax, ecx
    inc  eax                    ; value = index + 1
    mov  [array + ecx*4], eax   ; array[index] = value
    inc  ecx
    cmp  ecx, 100
    jl   fill_loop
```

`[array + ecx*4]` is the assembly version of `array[i]`: start at the array's address and move forward `i × 4` bytes, because each number is 4 bytes.

![array sum](screenshots/05_task2_array.png)

**Result:** `5050`, which is correct (1 + 2 + … + 100 = 100 × 101 / 2 = 5050).

### task2_range.asm – summing a range chosen by the user
This extends the previous program. The user enters a start and an end, and the program checks the range is valid before summing:

```nasm
    cmp  dword [start], 1
    jl   bad_range          ; start must be at least 1
    cmp  dword [finish], 100
    jg   bad_range          ; end must be at most 100
    mov  eax, [start]
    cmp  eax, [finish]
    jg   bad_range          ; start must not be bigger than end
```

Arrays start at index 0, so the number 1 is stored at index 0. That is why the loop starts at `start - 1` (`dec ecx`).

| Start | End | Expected | Result |
|---|---|---|---|
| 1 | 100 | 5050 | ✅ 5050 |
| 10 | 20 | 165 | ✅ 165 |
| 50 | 10 | error (start > end) | ✅ |
| 0 | 5 | error (start < 1) | ✅ |
| 5 | 200 | error (end > 100) | ✅ |

![range tests](screenshots/06_task2_range.png)

---

## Task 3 – Makefile

Instead of typing four commands for every program, the `Makefile` builds everything with one command: `make`.

A rule looks like this: **target: prerequisites**, then the **recipe** (indented with a TAB) underneath.

```make
PROGRAMS = task1 task1_2 task2_welcome task2_array task2_range

all: $(PROGRAMS)                      # first rule = default for 'make'

$(SRC)/%.o: $(SRC)/%.asm $(SRC)/asm_io.inc
	$(ASM) $(ASMFLAGS) -I$(SRC)/ $< -o $@

$(PROGRAMS): %: $(SRC)/%.o $(SRC)/driver.o $(SRC)/asm_io.o
	$(CC) $(CFLAGS) $^ -o $@
```

- `$@` is the target, `$<` is the first prerequisite, `$^` is all the prerequisites.
- `%` is a pattern, so one rule works for every `taskX.asm` instead of writing a rule for each one.
- `all` is first, so plain `make` builds all five programs.
- `make clean` deletes all the `.o` files and programs.

`make` only rebuilds a file if one of its prerequisites has changed. Running `make` a second time without changing anything gives "Nothing to be done for 'all'":

![make output](screenshots/07_task3_make.png)

The linker warnings (`missing .note.GNU-stack`, `DT_TEXTREL in a PIE`) are only warnings: `asm_io.asm` is older code written before these checks existed. The programs still build and run correctly.

A `.gitignore` stops the `.o` files and built programs being committed, so only source code goes into the repo.

---

## What I learned
- How a C program and an assembly function are linked together, and what object files are.
- The difference between an address (`msg`) and the value stored at an address (`[integer1]`).
- How `if` statements and loops are built from `cmp` and jumps.
- How arrays are stored in memory and accessed with `base + index × size`.
- How `make` uses dependencies to only rebuild what has changed.

## Use of AI
I used an AI assistant (Claude) as a learning aid to explain assembly concepts, help debug build errors and set up my server and GitHub access. I built, ran and tested every program myself and can explain how each one works.
