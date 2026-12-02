/* Snippet 2 for asm.c: reject operands that do not fit in the 24-bit field.
 *
 * Paste just ABOVE:
 *   mem[recs[i].addr] = (((unsigned int)value & 0xFFFFFF) << 8) | opcode;
 *
 * 24-bit field is sign-extended by the emulator, so range is -8388608..8388607.
 * data is exempt: it stores a full 32-bit word.
 */
if (ins->kind != OP_NONE &&
    (value < -0x800000 || value > 0x7FFFFF)) {
    sprintf(errlist[errorno++],
            "ERR: Line %d: operand %d does not fit in 24 bits (range -8388608..8388607)",
            recs[i].lineno, value);
    continue;
}
