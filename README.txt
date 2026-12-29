SIMP processor | Computer Organization 0512.4400 | Semester A, 2026-2027
Tel Aviv University

Team members:
  Ewan   326177003
  Yazan  324290733

BUILD AND RUN

1. Use Visual Studio Community 2022 with Desktop development with C++,
   the MSVC v143 toolset and a Windows SDK. Both projects compile C.
2. Open asm\asm.sln, select Release and x64, then Build Solution.
   Repeat for sim\sim.sln. The projects build independently.
3. In Windows CMD, go to the extracted project folder and run
   run_tests.bat. The script stops on failure and recreates memin.txt
   and the ten simulator outputs in each of the four test directories.

From a VS 2022 Developer Command Prompt, the equivalent commands are:

msbuild asm\asm.sln /p:Configuration=Release /p:Platform=x64
msbuild sim\sim.sln /p:Configuration=Release /p:Platform=x64
run_tests.bat

DIRECT EXECUTION

From any test folder, substitute its program name for program.asm.

..\asm\x64\Release\asm.exe program.asm memin.txt
..\sim\x64\Release\sim.exe memin.txt diskin.txt irq2in.txt memout.txt regout.txt trace.txt hwregtrace.txt cycles.txt leds.txt display7seg.txt diskout.txt monitor.txt monitor.yuv

Every filename comes from the command line. The three input files must
exist. Empty diskin.txt represents a zero disk; empty irq2in.txt schedules
no external interrupts. Empty change logs and zero-length text images
represent unchanged devices or all-zero images. The binary monitor is
always a full 256 x 256, row-major, 8-bit Y plane.

INCLUDED EXAMPLES

sort           837 cycles   16 signed words sorted at 0x100-0x10F
tribonacci    1665 cycles   T(9) = 44, memory[0x101] = 0002C
triangle     21834 cycles   3553 white pixels; 65536 pixels checked
disktest     15819 cycles   Sector 8 contains the 128 sums of sectors 0-7

The disk input contains ten sectors. For absolute word index i, its value
is (4099*i + 17 + 101*floor(i/128)) modulo 2^20. Remaining sectors start
at zero. Sector 9 is deliberately nonzero to check isolation.

VALIDATION

Both native C programs were built successfully in Visual Studio Community
2022 (Release x64) and executed in Windows CMD. All four mandatory examples
passed their independent result checks and have one trace line per cycle.
The supplied Fibonacci example ran for 847 cycles and all eleven generated
files (assembler memory image plus ten simulator outputs) matched the
course reference byte-for-byte on Windows.

Supplementary tests exercised all 22 opcodes, signed arithmetic, memory
address 0xFFF, 20-bit truncation, IRQ0/1/2, non-nested interrupts and reti,
timer operation, LED and seven-segment change logs, monitor pixels, disk
DMA and its 1024-cycle latency. Alternative command-line filenames were
also exercised. An independent GCC rebuild reproduced all 55 generated
files from the four required programs and Fibonacci example, allowing
only the platform's different text line endings.

A passing test suite does not constitute proof against every hidden test.
The submission includes the original solution/project files, sources and
generated example results. Temporary verification files and build
artifacts are intentionally excluded.

External documentation: project1_326177003_324290733.pdf
