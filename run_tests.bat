@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "ASM=%~dp0asm\x64\Release\asm.exe"
set "SIM=%~dp0sim\x64\Release\sim.exe"
if not exist "%ASM%" (
    echo Build asm\asm.sln in Release x64 first.
    goto fail
)
if not exist "%SIM%" (
    echo Build sim\sim.sln in Release x64 first.
    goto fail
)
for %%P in (sort tribonacci triangle disktest) do (
    echo === %%P
    pushd "%%P" || goto fail
    "%ASM%" %%P.asm memin.txt || goto program_error
    "%SIM%" memin.txt diskin.txt irq2in.txt memout.txt regout.txt trace.txt hwregtrace.txt cycles.txt leds.txt display7seg.txt diskout.txt monitor.txt monitor.yuv || goto program_error
    type cycles.txt
    popd
)
popd
exit /b 0
:program_error
echo Failed in "%CD%".
popd
:fail
popd
exit /b 1
