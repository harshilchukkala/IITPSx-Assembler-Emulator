/* Name: Harshil Chukkala , Roll No: 2501CS39, I declare this is my own work.
 *
 * Two-pass assembler for the IITPSx processor. Pass 1 parses the source into
 * an internal form (the rec array) and builds the symbol table. Pass 2 walks
 * that internal form, finds operands, encodes each 32-bit word as
 * (operand << 8) | opcode, and writes the object and listing files.
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>

typedef enum { OP_NONE, OP_VALUE, OP_BRANCH } OpKind;

/*instruction table for mnemonic, opcode, operand kind. */
typedef struct {
    const char *name;
    int opcode;
    OpKind kind;
} Instr;

typedef struct {
    char name[64];
    int addr;
    int used;
    int ispc;
} sym;

typedef struct {
    char label[64];
    char mnem[16];
    char operand[128];
    int addr;
    int lineno;
} rec;

static const Instr table[] = {
    {"data",   -1, OP_VALUE},
    {"ldc",     0, OP_VALUE},
    {"adc",     1, OP_VALUE},
    {"ldl",     2, OP_VALUE},
    {"stl",     3, OP_VALUE},
    {"ldnl",    4, OP_VALUE},
    {"stnl",    5, OP_VALUE},
    {"add",     6, OP_NONE},
    {"sub",     7, OP_NONE},
    {"shl",     8, OP_NONE},
    {"shr",     9, OP_NONE},
    {"adj",    10, OP_VALUE},
    {"a2sp",   11, OP_NONE},
    {"sp2a",   12, OP_NONE},
    {"call",   13, OP_BRANCH},
    {"return", 14, OP_NONE},
    {"brz",    15, OP_BRANCH},
    {"brlz",   16, OP_BRANCH},
    {"br",     17, OP_BRANCH},
    {"halt",   18, OP_NONE},
    {"mul",    19, OP_NONE},
    {"div",    20, OP_NONE},
    {"set",    -2, OP_VALUE},
    {NULL,      0, OP_NONE}
};

/* Shared between passes symbols, buffered diagnostics, listing text. */
sym symtable[250] = {0};
int symtablecount = 0;
char errlist[300][300];
char warnlist[300][300];
int nwarn = 0;

/* Case insensitive comparison. */
bool insenstrcmp(const char *a,const char *b){
    while(*a && *b){
        if(tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

bool isvalidlabel(const char *label){
    if(!isalpha((unsigned char)*label)) return false;
    while(*label != '\0'){
        if(!isalnum((unsigned char)*label)) return false;
        label++;
    }
    return true;
}

/* Finding a mnemonic in the instruction table (NULL if unknown). */
const Instr *lookup(const char* mn){
    for(const Instr *p = table; p -> name != NULL; p++){
        if(insenstrcmp(p->name,mn)) return p;
    }
    return NULL;
}

/* Parse a decimal, hex (0x...) or octal (0...) number reject trailing junk. */
bool isnumber(const char *s, int *out) {
    if (*s == '\0') return false;
    char *end;
    int v = (int)strtol(s, &end, 0);
    if (end == s) return false;
    if (*end != '\0') return false;
    *out = v;
    return true;
}

/* Look up a label for pass 2 marks it used so it is not warned about. */
static int findlabel(const char *name, int *out) {
    for (int i = 0; i < symtablecount; i++) {
        if (strcmp(symtable[i].name, name) == 0) {
            *out = symtable[i].addr;
            symtable[i].used = 1;
            return 1;
        }
    }
    return 0;
}

static const char *label_at(int addr) {
    for (int i = 0; i < symtablecount; i++) {
        if (symtable[i].ispc && symtable[i].addr == addr)
            return symtable[i].name;
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file>\n", argv[0]);
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (fp == NULL) {
        perror("fopen");
        return 1;
    }

    char filewithoutasm[2000];
    char *findpoint;
    strcpy(filewithoutasm,argv[1]);

    findpoint = strrchr(filewithoutasm,'.');

    if(findpoint != NULL) *findpoint = '\0';

    char ofile[2000];
    char lstfile[2000];

    strcpy(ofile,filewithoutasm);
    strcat(ofile,".o");
    strcpy(lstfile,filewithoutasm);
    strcat(lstfile,".lst");

    char line[256];
    int lineno=0;
    int address = 0;

    int errorno = 0;

    rec recs[500];
    int recno = 0;

    /*Pass 1: parse each line into recs[] and build the symbol table*/
    while (fgets(line, sizeof line, fp) != NULL) {
        lineno++;

        char* findcomment = strchr(line,';');
        if(findcomment != NULL){
            *findcomment = '\0';
        }

        line[strcspn(line, "\r\n")] = '\0';
        if(strspn(line ," \t") == strlen(line)) continue;

        char* p = line;

        char label[256] = "\0";
        char nemonic[32] = "\0";
        char operand[128] = "\0";
        bool addlabel = false;

        while(*p == ' ' || *p == '\t') p++;
        char *iflabel = strchr(p,':');

        if(iflabel != NULL){
            int lenlabel = iflabel - p;
            for(int i=0;i<lenlabel;i++){
                label[i] = *p;
                p++;
            }
            if(!isvalidlabel(label)){
                sprintf(errlist[errorno++], "ERR: Line %d: invalid label '%s'",lineno,label);
            }
            else{
                bool foundlabelbef = false;
                for(int i=0;i<symtablecount;i++){
                    if(strcmp(symtable[i].name,label) == 0){
                        foundlabelbef = true;
                        break;
                    }
                }
                if(foundlabelbef){
                    sprintf(errlist[errorno++], "ERR: Line %d: duplicate label '%s'",lineno,label);
                }
                else{
                    strcpy(symtable[symtablecount].name,label);
                    symtable[symtablecount].addr = address;
                    symtable[symtablecount].ispc = 1;
                    symtablecount++;
                    addlabel = true;
                }
            }
            p++;
        }
        int branch = sscanf(p,"%31s %127s",nemonic,operand);

        const Instr *ins = lookup(nemonic);

        if(branch <= 0){
            strcpy(recs[recno].label,   label);
            strcpy(recs[recno].mnem,    nemonic);
            strcpy(recs[recno].operand, operand);
            recs[recno].addr   = address;
            recs[recno].lineno = lineno;
            recno++;
        }
        else if(ins == NULL){
            sprintf(errlist[errorno++], "ERR: Line %d: unknown mnemonic '%s'", lineno,nemonic);
            address++;
        }
        else if(ins->opcode == -2){
            char *end;
            int v = (int)strtol(operand, &end, 0);
            if (end == operand || *end != '\0') {
                sprintf(errlist[errorno++], "ERR: Line %d: invalid SET value", lineno);
            }
            else if(addlabel) {
                strcpy(recs[recno].label,   label);
                strcpy(recs[recno].mnem,    nemonic);
                strcpy(recs[recno].operand, operand);
                recs[recno].addr   = address;
                recs[recno].lineno = lineno;
                recno++;
                symtable[symtablecount-1].addr = v;
                symtable[symtablecount-1].ispc = 0;
            }
            else{
                sprintf(errlist[errorno++], "ERR: Line %d: SET must follow a label", lineno);
            }
        }
        else{
            strcpy(recs[recno].label,   label);
            strcpy(recs[recno].mnem,    nemonic);
            strcpy(recs[recno].operand, operand);
            recs[recno].addr   = address;
            recs[recno].lineno = lineno;
            recno++;
            address++;
        }
    }
    unsigned int mem[4096] = {0};

    /*Pass 2: encode the records into mem[] and resolve operands*/
    for(int i=0;i<recno;i++){
        if(recs[i].mnem[0] == '\0') continue;

        const Instr *ins = lookup(recs[i].mnem);
        if (ins == NULL) {
            mem[recs[i].addr] = 0;
            continue;
        }
        if (ins->opcode == -2) continue;
        int value = 0;
        if (ins->opcode == -1) {
            if (recs[i].operand[0] == '\0' || !isnumber(recs[i].operand, &value)) {
                sprintf(errlist[errorno++], "ERR: Line %d: invalid DATA value", recs[i].lineno);
                value = 0;
            }
            mem[recs[i].addr] = (unsigned int)value;
            continue;
        }
        if (ins->kind == OP_NONE) {
            if (recs[i].operand[0] != '\0') {
                sprintf(errlist[errorno++], "ERR: Line %d: unexpected operand", recs[i].lineno);
                isnumber(recs[i].operand, &value);
            }
        }
        else {
            if (recs[i].operand[0] == '\0') {
                sprintf(errlist[errorno++], "ERR: Line %d: missing operand", recs[i].lineno);
                continue;
            }
            if (!isnumber(recs[i].operand, &value)) {
                int a;
                if (!findlabel(recs[i].operand, &a)) {
                    sprintf(errlist[errorno++], "ERR: Line %d: undefined label '%s'", recs[i].lineno, recs[i].operand);
                    continue;
                }
                value = a;

                if (ins->kind == OP_BRANCH) value = a - (recs[i].addr + 1);
            }
        }
        if (ins->opcode == 17 && value == -1) {
            sprintf(warnlist[nwarn++], "WARN: Line %d: possible infinite loop (backward jump)", recs[i].lineno);
        }

        /*24-bit operand high bits, opcode low 8 bits. */
        mem[recs[i].addr] = (((unsigned int)value & 0xFFFFFF) << 8) | ((unsigned int)ins->opcode & 0xFF);
    }

    /* Warning about labels that were defined but never used. */
    for(int i=0;i<symtablecount;i++){
        if(symtable[i].used == 0){
            sprintf(warnlist[nwarn++], "WARN: Label '%s' defined but never used", symtable[i].name);
        }
    }

    /* write output when the assembly has no errors. */
    if (errorno == 0) {
        FILE *obj = fopen(ofile, "wb");
        if (obj == NULL) {
            perror("fopen");
            return 1;
        }
        for (int i = 0; i < address; i++) {
            unsigned char b[4];
            b[0] = (unsigned char)(mem[i] & 0xFF);
            b[1] = (unsigned char)((mem[i] >> 8) & 0xFF);
            b[2] = (unsigned char)((mem[i] >> 16) & 0xFF);
            b[3] = (unsigned char)((mem[i] >> 24) & 0xFF);
            fwrite(b, 1, 4, obj);
        }
        fclose(obj);

        FILE *objx = fopen(lstfile, "w");
        if (objx == NULL) {
            perror("fopen");
            return 1;
        }

        for (int i = 0; i < recno; i++) {
            const Instr *ins = lookup(recs[i].mnem);

            if (ins != NULL && ins->opcode == -2) continue;
            if (recs[i].label[0] != '\0')
                fprintf(objx, "%08X          %s:\n", recs[i].addr, recs[i].label);
            if (recs[i].mnem[0] == '\0') continue;

            if (ins != NULL && ins->kind == OP_BRANCH) {
                int disp = (int)(mem[recs[i].addr] >> 8);
                const char *target;
                if (disp & 0x800000) disp -= 0x1000000;
                target = label_at(recs[i].addr + 1 + disp);
                if (target != NULL)
                    fprintf(objx, "%08X %08X %s %s\n", recs[i].addr, mem[recs[i].addr], recs[i].mnem, target);
                else
                    fprintf(objx, "%08X %08X %s %d\n", recs[i].addr, mem[recs[i].addr], recs[i].mnem, disp);
            } else {
                fprintf(objx, "%08X %08X %s %s\n", recs[i].addr, mem[recs[i].addr], recs[i].mnem, recs[i].operand);
            }
        }
        fclose(objx);
    }

    printf("Assemble output\n\n\n");
    if(errorno > 0){
        printf("ERRORS:\n\n");
        for(int i=0;i<errorno;i++) printf("%s\n", errlist[i]);
    }
    if(nwarn > 0){
        printf("warnings\n\n");
        for(int i=0;i<nwarn;i++) printf("%s\n", warnlist[i]);
    }
    printf("labels\n\n");
    for(int i=0;i<symtablecount;i++) printf("%s : %d\n", symtable[i].name, symtable[i].addr);
    if(errorno == 0) printf("Program assembled.\n");

    fclose(fp);
    return errorno > 0 ? 1 : 0;
}