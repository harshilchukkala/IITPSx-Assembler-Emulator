# Makefile for the IITPSx assembler and emulator.
# Both programs are ISO C (compiled as C99, which the assignment permits).

CC      = gcc
CFLAGS  = -std=c99 -pedantic -W -Wall -Wextra -Wpointer-arith -Wwrite-strings -Wstrict-prototypes

PROGRAMS = bubble programs/test01 programs/test02 programs/test03 programs/test04 programs/test05

.PHONY: all test clean

all: asm emu

asm: asm.c
	$(CC) $(CFLAGS) asm.c -o asm

emu: emu.c
	$(CC) $(CFLAGS) emu.c -o emu

# Assemble and run every sample program, writing each one's output to <name>.log.
# test02 is meant to fail at run time (divide by zero), so run errors do not stop make.
test: asm emu
	@for p in $(PROGRAMS); do \
		{ ./asm $$p.asm; echo "=== Run output ==="; ./emu -after $$p.o 2>&1; } > $$p.log; \
		echo "$$p: $$(grep -E 'halted|runtime error' $$p.log)"; \
	done

clean:
	rm -f asm emu
	rm -f *.o *.lst programs/*.o programs/*.lst
