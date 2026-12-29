/*
 * Two-pass SIMP assembler. Each address denotes one 20-bit word.
 * Pass one binds labels using instruction lengths. Pass two encodes the
 * program, applying .word at absolute addresses without moving the PC.
 */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WORDS = 4096, MAX_LABEL = 50, IMM = 1, MASK = 0xFFFFF };

static const char *const opcodes[] = {
    "add", "sub", "mul", "and", "or", "xor", "sll", "sra", "srl",
    "beq", "bne", "blt", "bgt", "ble", "bge", "jal", "lw", "sw",
    "reti", "in", "out", "halt"
};
static const char *const registers[] = {
    "$zero", "$imm", "$v0", "$a0", "$a1", "$a2", "$a3", "$t0",
    "$t1", "$t2", "$s0", "$s1", "$s2", "$gp", "$sp", "$ra"
};

typedef struct {
    char name[MAX_LABEL + 1];
    int address;
} Symbol;

static Symbol *symbols;
static int symbol_count, capacity;
static uint32_t image[WORDS];
static int used, line_number;

/* Report a source error, including its line and offending token. */
static void fail(const char *message, const char *token)
{
    fprintf(stderr, "Line %d: %s %s\n", line_number, message, token);
    free(symbols);
    exit(EXIT_FAILURE);
}

/* The array indices are the actual ISA field values. */
static int field(const char *name, const char *const table[], int count)
{
    int i;
    for (i = 0; i < count; ++i)
        if (strcmp(name, table[i]) == 0)
            return i;
    fail("Unknown opcode or register", name);
    return 0;
}

static int lookup(const char *name)
{
    int i;
    for (i = 0; i < symbol_count; ++i)
        if (strcmp(symbols[i].name, name) == 0)
            return symbols[i].address;
    return -1;
}

/* A symbol names the current code address, even on a label-only line. */
static void define_label(const char *name, int pc)
{
    int i;
    if (!isalpha((unsigned char)name[0]) || strlen(name) > MAX_LABEL)
        fail("Invalid label", name);
    for (i = 1; name[i]; ++i)
        if (!isalnum((unsigned char)name[i]))
            fail("Invalid label", name);
    if (lookup(name) >= 0)
        fail("Duplicate label", name);
    if (symbol_count == capacity) {
        Symbol *grown;
        capacity = capacity ? capacity * 2 : 64;
        grown = realloc(symbols, (size_t)capacity * sizeof(Symbol));
        if (grown == NULL)
            fail("Cannot allocate symbol table", "");
        symbols = grown;
    }
    strcpy(symbols[symbol_count].name, name);
    symbols[symbol_count].address = pc;
    ++symbol_count;
}

/* A leading zero is decimal unless followed by x or X. */
static int64_t number(const char *text)
{
    const char *p = text;
    char *end;
    int base = 10;
    int64_t result;
    if (*p == '-' || *p == '+')
        ++p;
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
        base = 16;
    errno = 0;
    result = strtoll(text, &end, base);
    if (errno || end == text || *end)
        fail("Invalid number", text);
    return result;
}

/* Resolve an I-format operand only after the symbol table is complete. */
static uint32_t immediate(const char *text)
{
    int address;
    if (!isalpha((unsigned char)text[0]))
        return (uint32_t)number(text) & MASK;
    address = lookup(text);
    if (address < 0)
        fail("Undefined label", text);
    return (uint32_t)address;
}

/* Preserve explicit zero words, including the last word of an instruction. */
static void emit(int address, uint32_t data)
{
    image[address] = data & MASK;
    if (address >= used)
        used = address + 1;
}

/* Remove comments and bind any prefix labels. Split the remaining fields
 * in place, accepting spaces, tabs and optional space around commas. */
static int parse(char *line, char *tokens[], int pc, int pass)
{
    const char *delimiters = " \t\r\n\v\f,";
    char *p = strchr(line, '#');
    int count = 0;
    if (p)
        *p = '\0';
    while ((p = strchr(line, ':')) != NULL) {
        char *end = p;
        while (line < p && isspace((unsigned char)*line))
            ++line;
        while (end > line && isspace((unsigned char)end[-1]))
            --end;
        *end = '\0';
        if (pass == 1)
            define_label(line, pc);
        line = p + 1;
    }
    p = strtok(line, delimiters);
    while (p) {
        if (count == 5)
            fail("Unexpected operand", p);
        tokens[count++] = p;
        p = strtok(NULL, delimiters);
    }
    return count;
}

/* Both passes use exactly the same rule for instruction length. */
static void assemble(FILE *source, int pass)
{
    char line[512], *t[5];
    int pc = 0;
    line_number = 0;
    while (fgets(line, sizeof line, source)) {
        int count, op, rd, rs, rt, has_imm;
        char *start = line;
        ++line_number;
        if (line_number == 1 && strncmp(line, "\xEF\xBB\xBF", 3) == 0)
            start += 3;
        count = parse(start, t, pc, pass);
        if (!count)
            continue;
        if (strcmp(t[0], ".word") == 0) {
            int64_t address;
            if (count != 3)
                fail("Expected .word address data", "");
            address = number(t[1]);
            if (address < 0 || address >= WORDS)
                fail("Address outside memory", t[1]);
            if (pass == 2)
                emit((int)address, (uint32_t)number(t[2]));
            continue;
        }
        if (count != 5)
            fail("Expected opcode rd, rs, rt, imm for", t[0]);
        op = field(t[0], opcodes, 22);
        rd = field(t[1], registers, 16);
        rs = field(t[2], registers, 16);
        rt = field(t[3], registers, 16);
        has_imm = (rd == IMM || rs == IMM || rt == IMM);
        if (pc + 1 + has_imm > WORDS)
            fail("Instruction exceeds memory", t[0]);
        if (pass == 2) {
            emit(pc, (uint32_t)((op << 12) | (rd << 8) | (rs << 4) | rt));
            if (has_imm)
                emit(pc + 1, immediate(t[4]));
        }
        pc += 1 + has_imm;
    }
    if (ferror(source))
        fail("Cannot read source", "");
}

/* Open filenames from the command line and write the occupied memory prefix. */
int main(int argc, char *argv[])
{
    FILE *source, *output;
    int i, failed;
    if (argc != 3) {
        fprintf(stderr, "Usage: %s program.asm memin.txt\n", argv[0]);
        return EXIT_FAILURE;
    }
    source = fopen(argv[1], "r");
    if (!source) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    assemble(source, 1);
    rewind(source);
    assemble(source, 2);
    fclose(source);
    free(symbols);
    output = fopen(argv[2], "w");
    if (!output) {
        perror(argv[2]);
        return EXIT_FAILURE;
    }
    for (i = 0; i < used; ++i)
        fprintf(output, "%05X\n", (unsigned)image[i]);
    failed = ferror(output);
    if (fclose(output) || failed) {
        fprintf(stderr, "Failed to write %s\n", argv[2]);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
