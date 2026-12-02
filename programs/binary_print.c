/* Snippet 1 for asm.c: print the object file as 32-bit binary.
 *
 * 1) Add print_bits() after #include <stdlib.h>.
 * 2) Add a -b flag in main (set showbits, use argv[argi]).
 * 3) Paste the dump block after fclose(obj); inside if (errorno == 0).
 * Run:  ./asm -b bubble.asm
 */
static void print_bits(unsigned int w) {
    int b;
    for (b = 31; b >= 0; b--)
        putchar(((w >> b) & 1) ? '1' : '0');
}

if (showbits) {
    printf("object file %s, %d word(s):\n", ofile, address);
    for (int i = 0; i < address; i++) {
        printf("%04X  %08X  ", i, mem[i]);
        print_bits(mem[i]);
        printf("  op=%u arg=%d\n", mem[i] & 0xFF, (int)mem[i] >> 8);
    }
}
