@echo off
echo Compiling bootloader...
nasm -f bin boot.asm -o boot.bin
if %errorlevel% neq 0 (
    echo [ERROR] Compilation failed! Make sure NASM is installed and added to your system PATH.
    echo Download NASM: https://www.nasm.us/
    pause
    exit /b
)

echo Compilation successful! Running in QEMU...
qemu-system-x86_64 boot.bin
if %errorlevel% neq 0 (
    echo [ERROR] Failed to start QEMU! Make sure QEMU is installed and added to your system PATH.
    echo Download QEMU: https://www.qemu.org/download/#windows
    pause
    exit /b
)
