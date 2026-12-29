# SIMP Processor

**Computer Organization (0512.4400) · Tel Aviv University**  
Academic year 2026–2027, Semester A

A C implementation project for the SIMP instruction set architecture: a two-pass assembler, a processor simulator, and four assembly-language test programs.

**Team:** Ewan and Yazan Sultan  
**Status:** All six implementation files, all four test programs and their generated outputs, and the project report are included. The integrated implementation passed all four mandatory tests in Windows CMD using a direct Visual Studio 2022 MSVC build.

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

The assembler and CPU core are integrated with the peripheral implementation: hardware registers (`in`/`out`), interrupt controller and `reti`, timer, LEDs, seven-segment display, monitor, and disk controller with DMA.

## Repository structure

```text
SIMP-Processor/
├── asm/                 # Assembler C source and Visual Studio solution
├── sim/                 # Simulator C source and Visual Studio solution
├── sort/                # Bubble sort test
├── tribonacci/          # Recursive Tribonacci test
├── triangle/            # Monitor drawing test
├── disktest/            # Disk and DMA test
├── README.txt           # Submission build and run instructions
├── README.md            # Project overview and verification status
├── project1_326177003_324290733.pdf  # External project documentation
└── run_tests.bat        # Assemble and execute all four tests
```

## Mandatory assembly programs

| Program | Intended behavior |
|---|---|
| `sort.asm` | Sort 16 signed values at RAM addresses `0x100–0x10F` in ascending order. |
| `tribonacci.asm` | Recursively calculate T(n), reading n from `0x100` and storing the result at `0x101`. |
| `triangle.asm` | Draw a filled white right triangle from vertices stored at `0x100–0x102`, including its boundaries. |
| `disktest.asm` | Sum corresponding words from disk sectors 0–7 and write the 128 result words into sector 8. |

## Build and run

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

### Verification status

Both C programs were compiled directly with the Visual Studio 2022 MSVC compiler. The repository implementation and inputs were compared against the complete local archive (only the disk input line endings differ). The repository's `run_tests.bat` was executed in Windows CMD.

| Program | Cycles | Trace rows | Archive output comparison | Independent result check |
|---|---:|---:|---:|---|
| `sort.asm` | 837 | 837 | 11/11 matched | 16 signed words sorted correctly |
| `tribonacci.asm` | 1,665 | 1,665 | 11/11 matched | T(9) = 44 |
| `triangle.asm` | 21,834 | 21,834 | 11/11 matched | All 65,536 pixels checked; 3,553 white |
| `disktest.asm` | 15,819 | 15,819 | 11/11 matched | All 128 sums correct; other sectors unchanged |

All 44 generated files (the assembler memory image and ten simulator outputs for each program) matched the local archive byte-for-byte and are included in the repository. The separate Fibonacci reference comparison, full instruction/interrupt edge-case suite, and Visual Studio solution build were not rerun in this verification pass. The direct assembler build reported one non-blocking unreachable-code warning.

## Submission requirements

Preserve the official Visual Studio and test-directory structure, generate all required output files, and prepare the external documentation PDF using the course-specified filename `project1_id1_id2_id3.pdf`. Exclude unnecessary build directories (such as `x64` and `.vs`) from the final submission. See the original [README.txt](README.txt) and official project specification for details.
