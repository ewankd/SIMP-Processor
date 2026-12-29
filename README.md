# SIMP Processor

**Computer Organization (0512.4400) · Tel Aviv University**  
Academic year 2026–2027, Semester A

A C implementation project for the SIMP instruction set architecture: a two-pass assembler, a processor simulator, and four assembly-language test programs.

**Team:** Ewan and Yazan Sultan  
**Status:** University skeleton uploaded and organized. Implementation, integration, and verification are pending.

## Architecture

| Specification | SIMP |
|---|---|
| CPU registers | 16 × 32-bit registers |
| Main memory | 4,096 × 20-bit words |
| Program counter | 12 bits |
| Instruction set | 22 opcodes (0–21) |
| Instruction formats | R-format (one word), I-format (two words) |
| Execution | One cycle per executed instruction |
| Peripherals | 23 hardware-register slots, timer, interrupts, LEDs, seven-segment display, monitor, disk and DMA |
| Monitor | 256 × 256, 8-bit grayscale |
| Disk | 128 sectors × 128 words; 1,024-cycle DMA latency |

The official `isaproject.pdf` specification governs instruction semantics, device behavior, I/O formats, and submission requirements.

## Team responsibilities

| Ewan | Yazan Sultan |
|---|---|
| Two-pass assembler and label resolution | Hardware registers and I/O |
| Instruction encoding and decoding | Interrupt controller and timer |
| ALU, memory access, branches and function calls | Disk controller and DMA |
| `sort.asm`, `tribonacci.asm` | `triangle.asm`, `disktest.asm` |

### Mutual work — Ewan and Yazan Sultan

- CPU state and execution loop
- LEDs, seven-segment display and monitor
- Interface design, integration, verification, and documentation

These are planned responsibilities, not a claim that the code has already been completed.

## Repository structure

```text
SIMP-Processor/
├── asm/                 # Assembler C source and Visual Studio solution
├── sim/                 # Simulator C source and Visual Studio solution
├── sort/                # Bubble sort test
├── tribonacci/          # Recursive Tribonacci test
├── triangle/            # Monitor drawing test
├── disktest/            # Disk and DMA test
├── README.txt           # Original university skeleton instructions
├── README.md            # Project overview and development plan
└── run_tests.bat        # Assemble and execute all four tests
```

## Mandatory assembly programs

| Program | Intended behavior |
|---|---|
| `sort.asm` | Sort 16 signed values at RAM addresses `0x100–0x10F` in ascending order. |
| `tribonacci.asm` | Recursively calculate T(n), reading n from `0x100` and storing the result at `0x101`. |
| `triangle.asm` | Draw a filled white right triangle from vertices stored at `0x100–0x102`, including its boundaries. |
| `disktest.asm` | Sum corresponding words from disk sectors 0–7 and write the 128 result words into sector 8. |

## Build and run (after implementation)

1. Open `asm/asm.sln` in Visual Studio Community 2022 and build in **Release x64**.
2. Open `sim/sim.sln` and build in **Release x64**.
3. Open Windows CMD in the repository root and run:

```bat
run_tests.bat
```

The two executables use command-line filenames rather than hardcoded paths:

```bat
asm.exe program.asm memin.txt
sim.exe memin.txt diskin.txt irq2in.txt memout.txt regout.txt trace.txt hwregtrace.txt cycles.txt leds.txt display7seg.txt diskout.txt monitor.txt monitor.yuv
```

## Verification plan

- Compare assembler and simulator outputs with the supplied Fibonacci reference example.
- Test all 22 instructions, sign extension, memory boundaries, branches, function calls, and recursion.
- Verify interrupt entry/return, timer operation, device logs, monitor pixels, and disk/DMA behavior.
- Run all four mandatory programs and check their generated outputs and cycle traces.
- Confirm alternative command-line filenames work.

No passing build or test results are claimed for the current skeleton.

## Submission requirements

Preserve the official Visual Studio and test-directory structure, generate all required output files, and prepare the external documentation PDF using the course-specified filename `project1_id1_id2_id3.pdf`. Exclude unnecessary build directories (such as `x64` and `.vs`) from the final submission. See the original [README.txt](README.txt) and official project specification for details.
