@echo off
REM Runs the assembler and the simulator on each of the four test programs and creates
REM all the files that must be submitted in each folder.
REM Build both solutions first (Release, x64), then run this file from a cmd window.
cd /d "%~dp0"
set ASM=%~dp0asm\x64\Release\asm.exe
set SIM=%~dp0sim\x64\Release\sim.exe
if not exist "%ASM%" ( echo Missing %ASM% - build asm.sln in Release x64 first & exit /b 1 )
if not exist "%SIM%" ( echo Missing %SIM% - build sim.sln in Release x64 first & exit /b 1 )
for %%P in (sort tribonacci triangle disktest) do (
    echo === %%P
    pushd %%P
    "%ASM%" %%P.asm memin.txt
    "%SIM%" memin.txt diskin.txt irq2in.txt memout.txt regout.txt trace.txt hwregtrace.txt cycles.txt leds.txt display7seg.txt diskout.txt monitor.txt monitor.yuv
    popd
)
