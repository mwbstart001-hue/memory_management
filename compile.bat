@echo off
echo Compiling Memory Manager Simulation...
gcc memory_manager.c -o mem_sim.exe
if %ERRORLEVEL% EQU 0 (
    echo Compilation successful! Run mem_sim.exe to start.
) else (
    echo Compilation failed. Please ensure GCC is installed.
)
pause
