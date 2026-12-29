/*
 * SIMP processor and devices. One iteration executes one instruction.
 * Static storage initializes the architectural state and all unused memory
 * to zero. All device events use elapsed cycles, independent of clks wrap.
 */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    MEMORY = 4096, ADDR_MASK = 4095, SECTORS = 128, SECTOR_SIZE = 128,
    DISK_WORDS = SECTORS * SECTOR_SIZE, LATENCY = 1024, PIXELS = 65536,
    IO_COUNT = 23, IMM = 1
};

enum {
    IRQ0ENABLE, IRQ1ENABLE, IRQ2ENABLE, IRQ0STATUS, IRQ1STATUS, IRQ2STATUS,
    IRQHANDLER, IRQRETURN, CLKS, LEDS, DISPLAY7SEG, TIMERENABLE,
    TIMERCURRENT, TIMERMAX, DISKCMD, DISKSECTOR, DISKBUFFER, DISKSTATUS,
    RESERVED18, RESERVED19, MONITORADDR, MONITORDATA, MONITORCMD
};
static const char *const names[IO_COUNT] = {
    "irq0enable", "irq1enable", "irq2enable", "irq0status", "irq1status",
    "irq2status", "irqhandler", "irqreturn", "clks", "leds", "display7seg",
    "timerenable", "timercurrent", "timermax", "diskcmd", "disksector",
    "diskbuffer", "diskstatus", "reserved", "reserved", "monitoraddr",
    "monitordata", "monitorcmd"
};
static const uint32_t masks[IO_COUNT] = {
    1, 1, 1, 1, 1, 1, 0xFFF, 0xFFF, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
    1, 0xFFFFFFFFu, 0xFFFFFFFFu, 3, 127, 0xFFF, 1, 0, 0, 0xFFFF, 255, 1
};

/* Index this array in the same order as the ten output arguments. */
enum {
    MEMOUT, REGOUT, TRACE, HWTRACE, CYCLES, LEDLOG, SEGLOG, DISKOUT,
    MONITOR, YUV, OUTPUTS
};
static FILE *out[OUTPUTS], *events;
static uint32_t mem[MEMORY], disk[DISK_WORDS], r[16], io[IO_COUNT], pc;
static uint8_t pixels[PIXELS];
static uint64_t cycles, next_irq, disk_due;
static uint32_t dma_sector, dma_buffer;
static int in_handler, event_pending;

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

/* Keep just the next external event, so input length is unbounded. */
static void read_event(void)
{
    char line[512];
    event_pending = 0;
    while (fgets(line, sizeof line, events)) {
        char *end;
        next_irq = strtoull(line, &end, 10);
        if (end == line)
            continue;
        event_pending = 1;
        break;
    }
    if (ferror(events)) {
        perror("External interrupt input");
        exit(EXIT_FAILURE);
    }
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

/* Capture a command's addresses once. Completion is visible exactly
 * 1024 clocks after the OUT, even when the clock register wraps. */
static void start_disk(uint32_t command)
{
    if (io[DISKSTATUS] || (command != 1 && command != 2))
        return;
    dma_sector = io[DISKSECTOR];
    dma_buffer = io[DISKBUFFER];
    io[DISKCMD] = command;
    io[DISKSTATUS] = 1;
    disk_due = cycles + LATENCY;
}

/* Commit a complete sector as one DMA transaction at the deadline. */
static void finish_disk(void)
{
    uint32_t i;
    for (i = 0; i < SECTOR_SIZE; ++i) {
        uint32_t m = (dma_buffer + i) & ADDR_MASK;
        uint32_t d = dma_sector * SECTOR_SIZE + i;
        if (io[DISKCMD] == 1)
            mem[m] = disk[d];
        else
            disk[d] = mem[m];
    }
    io[DISKSTATUS] = 0;
    io[DISKCMD] = 0;
    io[IRQ1STATUS] = 1;
}

/* At the start of the cycle, update devices before testing interrupts.
 * Check equality before incrementing the timer (period timermax + 1). */
static void begin_cycle(void)
{
    int i;
    if (io[TIMERENABLE]) {
        if (io[TIMERCURRENT] == io[TIMERMAX]) {
            io[TIMERCURRENT] = 0;
            io[IRQ0STATUS] = 1;
        } else {
            ++io[TIMERCURRENT];
        }
    }
    if (io[DISKSTATUS] && cycles == disk_due)
        finish_disk();
    if (in_handler)
        return;
    for (i = 0; i < 3; ++i) {
        if (io[IRQ0ENABLE + i] && io[IRQ0STATUS + i]) {
            io[IRQRETURN] = pc;
            pc = io[IRQHANDLER];
            in_handler = 1;
            break;
        }
    }
}

/* The supplied Fibonacci trace samples irq2 at the end of cycle c.
 * Its first event (100) dispatches the handler at cycle 101. The line
 * is a pulse, but the status bit stays set until software clears it. */
static void end_cycle(void)
{
    while (event_pending && cycles == next_irq) {
        io[IRQ2STATUS] = 1;
        read_event();
    }
    ++cycles;
    ++io[CLKS];
}

/* Record CPU bus traffic, including writes which leave a device unchanged. */
static void log_io(uint32_t index, const char *direction, uint32_t value)
{
    if (index >= IO_COUNT) {
        fprintf(stderr, "Invalid I/O register %u\n", (unsigned)index);
        exit(EXIT_FAILURE);
    }
    fprintf(out[HWTRACE], "%llu %s %s %08X\n",
            (unsigned long long)cycles, direction, names[index], (unsigned)value);
}

static uint32_t read_io(uint32_t index)
{
    uint32_t value = index < IO_COUNT ? io[index] : 0;
    log_io(index, "READ", value);
    return value;
}

/* Narrow the stored value to the hardware width. Monitor commands are
 * strobes and hence never leave a nonzero value for the next IN. */
static void write_io(uint32_t index, uint32_t value)
{
    uint32_t old;
    log_io(index, "WRITE", value);
    value &= masks[index];
    old = io[index];
    if (index == DISKCMD) {
        start_disk(value);
    } else if (index == MONITORCMD) {
        if (value)
            pixels[io[MONITORADDR]] = (uint8_t)io[MONITORDATA];
    } else if (index != DISKSTATUS) {
        io[index] = value;
        if ((index == LEDS || index == DISPLAY7SEG) && old != value) {
            FILE *log = out[index == LEDS ? LEDLOG : SEGLOG];
            fprintf(log, "%llu %08X\n", (unsigned long long)cycles, (unsigned)value);
        }
    }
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
    case 18:
        next = io[IRQRETURN];
        in_handler = 0;
        writeback = 0;
        break;
    case 19: result = read_io(a + b); break;
    case 20:
        write_io(a + b, dest);
        writeback = 0;
        break;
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

/* The binary Y plane always includes all 65,536 pixels. */
static void write_state(void)
{
    int i, length = PIXELS;
    dump_words(out[MEMOUT], mem, MEMORY);
    dump_words(out[DISKOUT], disk, DISK_WORDS);
    for (i = 2; i < 16; ++i)
        fprintf(out[REGOUT], "%08X\n", (unsigned)r[i]);
    fprintf(out[CYCLES], "%llu\n", (unsigned long long)cycles);
    while (length && !pixels[length - 1])
        --length;
    for (i = 0; i < length; ++i)
        fprintf(out[MONITOR], "%02X\n", (unsigned)pixels[i]);
    if (fwrite(pixels, 1, PIXELS, out[YUV]) != PIXELS) {
        perror("Monitor output");
        exit(EXIT_FAILURE);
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
    load_words(argv[2], disk, DISK_WORDS);
    events = open_file(argv[3], "r");
    read_event();
    for (i = 0; i < OUTPUTS; ++i)
        out[i] = open_file(argv[i + 4], i == YUV ? "wb" : "w");
    do {
        begin_cycle();
        halted = step();
        end_cycle();
    } while (!halted);
    write_state();
    fclose(events);
    for (i = 0; i < OUTPUTS; ++i) {
        int error = ferror(out[i]);
        if (fclose(out[i]) || error) {
            fprintf(stderr, "Failed to write %s\n", argv[i + 4]);
            failed = 1;
        }
    }
    return failed;
}
