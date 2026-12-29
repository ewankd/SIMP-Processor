/*
 * SIMP processor: CPU integration baseline.
 * CPU registers, RAM, decoding, arithmetic, branches, calls and memory.
 * Hardware registers, interrupt and device behavior remain to be integrated.
 */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MEMORY = 4096, ADDR_MASK = 4095, IMM = 1 };

/* Index this array in the same order as the ten output arguments. */
enum {
    MEMOUT, REGOUT, TRACE, HWTRACE, CYCLES, LEDLOG, SEGLOG, DISKOUT,
    MONITOR, YUV, OUTPUTS
};
static FILE *out[OUTPUTS];
static uint32_t mem[MEMORY], r[16], pc;
static uint64_t cycles;

static FILE *open_file(const char *name, const char *mode)
{
    FILE *f = fopen(name, mode);
    if (f == NULL) {
        perror(name);
        exit(EXIT_FAILURE);
    }
    return f;
}

/* Load only the supplied prefix. The remainder retains its reset value. */
static void load_words(const char *path, uint32_t *words, int limit)
{
    char line[512];
    int i = 0;
    FILE *f = open_file(path, "r");
    while (fgets(line, sizeof line, f)) {
        char *end;
        unsigned long value = strtoul(line, &end, 16);
        if (end == line && strspn(line, " \t\r\n") == strlen(line))
            continue;
        if (i >= limit || end == line || value > 0xFFFFFu ||
            end[strspn(end, " \t\r\n")] != '\0') {
            fprintf(stderr, "Invalid memory image %s at word %d\n", path, i);
            exit(EXIT_FAILURE);
        }
        words[i++] = (uint32_t)value;
    }
    if (ferror(f)) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    fclose(f);
}

/* The full command-line interface is retained. Until integration,
 * accept only empty device inputs rather than ignoring real requests. */
static void require_empty_device_input(const char *path)
{
    FILE *f = open_file(path, "r");
    int ch;
    while ((ch = fgetc(f)) != EOF) {
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
            fprintf(stderr, "Device input requires peripheral integration: %s\n", path);
            fclose(f);
            exit(EXIT_FAILURE);
        }
    }
    if (ferror(f)) {
        perror(path);
        fclose(f);
        exit(EXIT_FAILURE);
    }
    fclose(f);
}

/* Extend bit 19 without relying on the host's signed right shift. */
static uint32_t extend20(uint32_t x)
{
    return (x ^ 0x80000u) - 0x80000u;
}

static uint32_t arithmetic_right(uint32_t x, uint32_t n)
{
    if (x & 0x80000000u)
        return ~((~x) >> n);
    return x >> n;
}

/* Trace the decoded immediate, but all other registers before execution. */
static void trace_instruction(uint32_t inst)
{
    int i;
    fprintf(out[TRACE], "%03X %05X", (unsigned)pc, (unsigned)inst);
    for (i = 0; i < 16; ++i)
        fprintf(out[TRACE], " %08X", (unsigned)r[i]);
    fputc('\n', out[TRACE]);
}

/* Flip the sign bit to compare signed two's-complement values as unsigned. */
static int branch_taken(uint32_t op, uint32_t a, uint32_t b)
{
    a ^= 0x80000000u;
    b ^= 0x80000000u;
    switch (op) {
    case 9:  return a == b;
    case 10: return a != b;
    case 11: return a < b;
    case 12: return a > b;
    case 13: return a <= b;
    default: return a >= b; /* bge */
    }
}

/* One fetch, decode and execute. Snapshot operands before any writeback,
 * including when jal uses the same register for target and link. Use
 * unsigned arithmetic for modulo-2^32 results. Return 1 only for halt. */
static int step(void)
{
    uint32_t inst = mem[pc];
    uint32_t op = inst >> 12;
    uint32_t rd = (inst >> 8) & 15, rs = (inst >> 4) & 15, rt = inst & 15;
    uint32_t next = (pc + 1) & ADDR_MASK;
    uint32_t a, b, dest, result = 0;
    int writeback = 1;

    r[IMM] = 0;
    if (rd == IMM || rs == IMM || rt == IMM) {
        r[IMM] = extend20(mem[next]);
        next = (next + 1) & ADDR_MASK;
    }
    trace_instruction(inst);
    a = r[rs];
    b = r[rt];
    dest = r[rd];
    switch (op) {
    case 0: result = a + b; break;
    case 1: result = a - b; break;
    case 2: result = a * b; break;
    case 3: result = a & b; break;
    case 4: result = a | b; break;
    case 5: result = a ^ b; break;
    case 6: result = a << (b & 31); break;
    case 7: result = arithmetic_right(a, b & 31); break;
    case 8: result = a >> (b & 31); break;
    case 9: case 10: case 11: case 12: case 13: case 14:
        if (branch_taken(op, a, b))
            next = dest & ADDR_MASK;
        writeback = 0;
        break;
    case 15: /* jal */
        result = next;
        next = a & ADDR_MASK;
        break;
    case 16: result = extend20(mem[(a + b) & ADDR_MASK]); break;
    case 17:
        mem[(a + b) & ADDR_MASK] = dest & 0xFFFFFu;
        writeback = 0;
        break;
    /* TODO: integrate interrupt return and hardware-register I/O. */
    case 18: case 19: case 20:
        fprintf(stderr, "Opcode %u at PC %03X requires peripheral integration\n",
                (unsigned)op, (unsigned)pc);
        exit(EXIT_FAILURE);
    case 21: return 1;
    default:
        fprintf(stderr, "Unknown opcode at PC %03X\n", (unsigned)pc);
        exit(EXIT_FAILURE);
    }
    if (writeback && rd > IMM)
        r[rd] = result;
    pc = next;
    return 0;
}

/* Only a zero suffix may be omitted from text memory images. */
static void dump_words(FILE *f, const uint32_t *data, int size)
{
    int i;
    while (size && !data[size - 1])
        --size;
    for (i = 0; i < size; ++i)
        fprintf(f, "%05X\n", (unsigned)data[i]);
}

/* Write CPU state. Device output paths remain empty by default;
 * emit a blank Y plane solely to preserve the monitor file format for
 * CPU-only tests. Actual monitor behavior is pending integration. */
static void write_state(void)
{
    static const uint8_t blank_row[256] = {0};
    int i;
    dump_words(out[MEMOUT], mem, MEMORY);
    for (i = 2; i < 16; ++i)
        fprintf(out[REGOUT], "%08X\n", (unsigned)r[i]);
    fprintf(out[CYCLES], "%llu\n", (unsigned long long)cycles);
    for (i = 0; i < 256; ++i) {
        if (fwrite(blank_row, 1, sizeof blank_row, out[YUV]) != sizeof blank_row) {
            perror("Blank monitor placeholder");
            exit(EXIT_FAILURE);
        }
    }
}

int main(int argc, char *argv[])
{
    int i, halted, failed = 0;
    if (argc != 14) {
        fprintf(stderr, "Usage: %s memin.txt diskin.txt irq2in.txt memout.txt regout.txt "
                "trace.txt hwregtrace.txt cycles.txt leds.txt display7seg.txt diskout.txt "
                "monitor.txt monitor.yuv\n", argv[0]);
        return EXIT_FAILURE;
    }
    load_words(argv[1], mem, MEMORY);
    require_empty_device_input(argv[2]);
    require_empty_device_input(argv[3]);
    for (i = 0; i < OUTPUTS; ++i)
        out[i] = open_file(argv[i + 4], i == YUV ? "wb" : "w");
    do {
        halted = step();
        ++cycles;
    } while (!halted);
    write_state();
    for (i = 0; i < OUTPUTS; ++i) {
        int error = ferror(out[i]);
        if (fclose(out[i]) || error) {
            fprintf(stderr, "Failed to write %s\n", argv[i + 4]);
            failed = 1;
        }
    }
    return failed;
}
