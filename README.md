# IITPSx Assembler and Emulator

A two-pass assembler and an emulator for the IITPSx processor, written in C99. Built as the mini project for the Digital Logic and Computer Organisation course (CS2102).

Write a program in IITPSx assembly, assemble it into an object file, then run it on the emulator to see the registers and memory.

```
bubble.asm  --asm-->  bubble.o + bubble.lst  --emu-->  registers + memory dump
```

## Requirements

- gcc (or any C99 compiler)
- make
- Python 3 with tkinter (only for the optional GUI)

## Build

```sh
make          # builds ./asm and ./emu
make test     # assembles and runs every sample program, writes the .log files
make clean    # removes binaries and generated .o/.lst files
```

Both programs compile with no warnings under `-std=c99 -pedantic -Wall -Wextra`. They also build without the Makefile:

```sh
gcc asm.c -o asm
gcc emu.c -o emu
```

## Usage

### Assemble

```sh
./asm bubble.asm
```

This writes two files next to the source:

- `bubble.o`: the object file, one 32-bit little-endian word per instruction, starting at address 0
- `bubble.lst`: the listing, showing address, machine word and source for each line

It also prints any errors, warnings and the symbol table. If there is any error, no output files are written and `asm` exits with status 1.

### Run

```sh
./emu -after bubble.o
```

The emulator runs until `halt` and prints the step count, the registers (A, B, PC, SP) and a memory dump. Locations written during execution are marked with `*`.

| Option    | Effect                                  |
|-----------|-----------------------------------------|
| `-trace`  | print each instruction as it runs       |
| `-read`   | print every memory read                 |
| `-write`  | print every memory write                |
| `-before` | dump memory before execution            |
| `-after`  | dump memory after execution             |
| `-wipe`   | clear the "written" markers before running |
| `-isa`    | print the instruction set and exit      |

### GUI (optional)

```sh
make
python3 ui.py
```

A small tkinter window with an editor, a Run button and an output pane. It opens with `bubble.asm` loaded, and runs `asm` and `emu` on whatever is in the editor.

## The IITPSx machine

- Two registers used as a stack: **A** and **B**, plus **PC** and **SP**
- 64K words of memory (32-bit words)
- Each instruction is one word: the opcode is in the low 8 bits and a signed 24-bit operand is in the high 24 bits

### Instruction set

| Opcode | Mnemonic | Operand | Action |
|-------:|----------|---------|--------|
| 0  | `ldc`    | value  | B = A; A = value |
| 1  | `adc`    | value  | A = A + value |
| 2  | `ldl`    | offset | B = A; A = mem[SP + offset] |
| 3  | `stl`    | offset | mem[SP + offset] = A; A = B |
| 4  | `ldnl`   | offset | A = mem[A + offset] |
| 5  | `stnl`   | offset | mem[A + offset] = B |
| 6  | `add`    |        | A = B + A |
| 7  | `sub`    |        | A = B - A |
| 8  | `shl`    |        | A = B << A |
| 9  | `shr`    |        | A = B >> A |
| 10 | `adj`    | value  | SP = SP + value |
| 11 | `a2sp`   |        | SP = A; A = B |
| 12 | `sp2a`   |        | B = A; A = SP |
| 13 | `call`   | label  | B = A; A = PC; PC = PC + offset |
| 14 | `return` |        | PC = A; A = B |
| 15 | `brz`    | label  | if A == 0, PC = PC + offset |
| 16 | `brlz`   | label  | if A < 0, PC = PC + offset |
| 17 | `br`     | label  | PC = PC + offset |
| 18 | `halt`   |        | stop |
| 19 | `mul`    |        | A = B * A |
| 20 | `div`    |        | A = B / A (divide by zero is a runtime error) |

Pseudo-instructions:

- `data value`: puts a raw 32-bit word at the current address
- `label: SET value`: makes `label` a constant equal to `value` instead of an address

Branch operands are labels. The assembler turns them into offsets relative to the next instruction.

### Syntax

```asm
; comments start with a semicolon
loop:   ldl 0          ; optional label, then mnemonic and operand
        brz done
        br loop
done:   halt
count:  data 5
```

- Mnemonics are case-insensitive.
- Labels start with a letter and contain only letters and digits.
- Numbers can be decimal (`10`), hex (`0x1000`) or octal (`012`).

## How it works

### Assembler (`asm.c`)

- **Pass 1:** reads the file line by line, strips comments, splits each line into label, mnemonic and operand, and stores it in an array of records. It also builds the symbol table and assigns addresses.
- **Pass 2:** goes through the stored records, resolves labels and numbers, and encodes each word as `(operand << 8) | opcode`.

Errors are collected and reported together: invalid label, duplicate label, unknown mnemonic, undefined label, missing operand, unexpected operand, invalid `data` value, invalid `SET` value, and `SET` without a label.

Warnings: unused label, and a `br` to itself (possible infinite loop).

### Emulator (`emu.c`)

It loads the object file into memory and runs a fetch-decode-execute loop. It stops with an error message and exit status 1 on:

- a memory read or write outside 0..65535
- PC out of range
- an unknown opcode
- divide by zero
- more than 10,000,000 steps (assumed infinite loop)

## Sample programs

| File | What it does | Result |
|------|--------------|--------|
| `bubble.asm`          | bubble sort of [5, 3, 8, 1, 4] in place | memory holds [1, 3, 4, 5, 8] |
| `programs/test01.asm` | 2x² + 3x + 4 at x = 5 (Horner's method, uses `mul`) | 69 |
| `programs/test02.asm` | divides by zero | runtime error, exit status 1 |
| `programs/test03.asm` | sum of 1..5 with a loop | 15 |
| `programs/test04.asm` | 4! with a loop and `mul` | 24 |
| `programs/test05.asm` | sum of the array [10, 20, 30] using `ldnl` | 60 |

Each program has a matching `.log` file with the full assembler and emulator output. Run `make test` to regenerate them.

`programs/binary_print.c` and `programs/overflow_24bit.c` are not standalone programs. They are code snippets for possible extensions to `asm.c` (printing the object file in binary, and rejecting operands that do not fit in 24 bits). The comment at the top of each file says where it goes.

## Project layout

```
.
├── asm.c          assembler
├── emu.c          emulator
├── Makefile
├── ui.py          optional tkinter GUI
├── bubble.asm     bubble sort sample + bubble.log
├── claims         what the submission claims to implement
└── programs/      test programs, their logs, and code snippets
```

## Author

Harshil Chukkala (2501CS39)
