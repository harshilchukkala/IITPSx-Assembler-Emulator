/* Name: Harshil Chukkala, Roll No: 2501CS39, I declare this is my own work. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEMSIZE (1 << 16)
#define MAXSTEPS 10000000

/*A , B are the register stack, plus PC, SP and 64K words. */
typedef struct {
    int A, B, PC, SP;
    int mem[MEMSIZE];
} CPU;

static CPU cpu;
static char written[MEMSIZE];

static int showtrace = 0;
static int showread = 0;
static int showwrite = 0;
static int dumpbefore = 0;
static int dumpafter = 0;
static int wipeflags = 0;

static const char *insname[] = {
    "ldc", "adc", "ldl", "stl", "ldnl", "stnl", "add", "sub",
    "shl", "shr", "adj", "a2sp", "sp2a", "call", "return",
    "brz", "brlz", "br", "halt", "mul", "div"
};

/* Bounds checked memory access; an invalid address is a runtime error. */
static int rd(int a) {
    if (a < 0 || a >= MEMSIZE) {
        fprintf(stderr, "runtime error: bad read at %d (PC=%d)\n", a, cpu.PC - 1);
        exit(1);
    }
    if (showread) printf("read  mem[%d] -> %d\n", a, cpu.mem[a]);
    return cpu.mem[a];
}

static void wr(int a, int v) {
    if (a < 0 || a >= MEMSIZE) {
        fprintf(stderr, "runtime error: bad write at %d (PC=%d)\n", a, cpu.PC - 1);
        exit(1);
    }
    cpu.mem[a] = v;
    written[a] = 1;
    if (showwrite) printf("write mem[%d] = %d\n", a, v);
}

/* Print the first n words ,  '*' marks a location written during execution. */
static void dumpmem(int n) {
    int i;
    for (i = 0; i < n; i++)
        printf("%04X %08X%s\n", i, (unsigned int)cpu.mem[i], written[i] ? " *" : "");
}

static void usage(const char *p) {
    fprintf(stderr, "usage: %s [options] file.o\n", p);
    fprintf(stderr, "-trace  show instruction trace\n");
    fprintf(stderr, "-read   show memory reads\n");
    fprintf(stderr, "-write  show memory writes\n");
    fprintf(stderr, "-before show memory dump before execution\n");
    fprintf(stderr, "-after  show memory dump after execution\n");
    fprintf(stderr, "-wipe   wipe written flags before execution\n");
    fprintf(stderr, "-isa    display ISA\n");
}

static void isaprint(void) {
    int i;
    for (i = 0; i <= 20; i++)
        printf("%2d  %s\n", i, insname[i]);
}

int main(int argc, char *argv[]) {
    int i;
    int n;
    const char *filename = NULL;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-trace") == 0) showtrace = 1;
        else if (strcmp(argv[i], "-read") == 0) showread = 1;
        else if (strcmp(argv[i], "-write") == 0) showwrite = 1;
        else if (strcmp(argv[i], "-before") == 0) dumpbefore = 1;
        else if (strcmp(argv[i], "-after") == 0) dumpafter = 1;
        else if (strcmp(argv[i], "-wipe") == 0) wipeflags = 1;
        else if (strcmp(argv[i], "-isa") == 0) { isaprint(); return 0; }
        else filename = argv[i];
    }

    if (filename == NULL) {
        usage(argv[0]);
        return 1;
    }

    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        perror("fopen");
        return 1;
    }

    n = (int)fread(cpu.mem, sizeof(int), MEMSIZE, fp);
    fclose(fp);

    if (wipeflags) memset(written, 0, sizeof(written));

    cpu.A = cpu.B = 0;
    cpu.PC = 0;
    cpu.SP = 0;

    if (dumpbefore) {
        printf("memory before execution:\n");
        dumpmem(n);
    }

    int steps = 0;
    while (1) {
        int word, op, arg, t;

        if (cpu.PC < 0 || cpu.PC >= MEMSIZE) {
            fprintf(stderr, "runtime error: PC out of range (%d)\n", cpu.PC);
            return 1;
        }

        word = cpu.mem[cpu.PC++];
        op = word & 0xFF;
        arg = word >> 8;

        if (showtrace) {
            if (op >= 0 && op <= 20)
                printf("%04X: %08X  %-5s %d\n", cpu.PC - 1, (unsigned int)word, insname[op], arg);
            else
                printf("%04X: %08X  ???  %d\n", cpu.PC - 1, (unsigned int)word, arg);
        }

        switch (op) {
        case 0:
            cpu.B = cpu.A;
            cpu.A = arg;
            break;
        case 1:
            cpu.A += arg;
            break;
        case 2:
            cpu.B = cpu.A;
            cpu.A = rd(cpu.SP + arg);
            break;
        case 3:
            wr(cpu.SP + arg, cpu.A);
            cpu.A = cpu.B;
            break;
        case 4:
            cpu.A = rd(cpu.A + arg);
            break;
        case 5:
            wr(cpu.A + arg, cpu.B);
            break;
        case 6:
            cpu.A = cpu.B + cpu.A;
            break;
        case 7:
            cpu.A = cpu.B - cpu.A;
            break;
        case 8:
            cpu.A = (int)((unsigned int)cpu.B << (cpu.A & 31));
            break;
        case 9:
            cpu.A = (int)((unsigned int)cpu.B >> (cpu.A & 31));
            break;
        case 10:
            cpu.SP += arg;
            break;
        case 11:
            cpu.SP = cpu.A;
            cpu.A = cpu.B;
            break;
        case 12:
            cpu.B = cpu.A;
            cpu.A = cpu.SP;
            break;
        case 13:
            cpu.B = cpu.A;
            cpu.A = cpu.PC;
            cpu.PC += arg;
            break;
        case 14:
            cpu.PC = cpu.A;
            cpu.A = cpu.B;
            break;
        case 15:
            if (cpu.A == 0) cpu.PC += arg;
            break;
        case 16:
            if (cpu.A < 0) cpu.PC += arg;
            break;
        case 17:
            cpu.PC += arg;
            break;
        case 18:
            printf("halted after %d steps\n", steps);
            printf("A = %d ,B = %d ,PC = %d ,SP = %d\n", cpu.A, cpu.B, cpu.PC, cpu.SP);
            if (dumpafter) printf("memory after execution:\n");
            else           printf("memory dump (0..%d):\n", n - 1);
            dumpmem(n);
            return 0;
        case 19:
            cpu.A = cpu.B * cpu.A;
            break;
        case 20:
            if (cpu.A == 0) {
                fprintf(stderr, "runtime error: divide by zero\n");
                return 1;
            }
            t = cpu.B / cpu.A;
            cpu.A = t;
            break;
        default:
            fprintf(stderr, "runtime error: unknown opcode %d at %d\n", op, cpu.PC - 1);
            return 1;
        }
        steps++;
        if (steps > MAXSTEPS) {
            fprintf(stderr, "runtime error: too many steps (possible infinite loop)\n");
            return 1;
        }
    }
    return 0;
}