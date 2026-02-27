# EduOS (My Custom OS)

> A custom 32-bit OS built from scratch as a personal hobby project. Features a custom bootloader, virtual memory, FAT16 filesystem, ring 3 user-space, a graphical desktop GUI... and Doom!
Welcome to my personal hobby OS project! I built this from scratch to learn how operating systems actually work under the hood. It's a 32-bit protected mode OS with its own custom bootloader, kernel, memory management, and even a graphical desktop environment. 

And yes... **IT RUNS DOOM.** 👹

## What are my main accomplishments for this OS?

I didn't just want a "hello world" kernel. I built out the core infrastructure needed to run real user-space applications:
*   **Custom Bootloader:** A 2-stage assembly bootloader that drops us from 16-bit real mode into full 32-bit protected mode.
*   **Memory Management:** Physical Memory Management (PMM) and Virtual Memory Management (VMM) with full paging enabled.
*   **Preemptive Multitasking & Ring 3 User Space:** Apps run in their own isolated user space and interact with the kernel via a custom (`int 0x80`) syscall interface.
*   **FAT16 File System:** Reads directly from an IDE ATA hard drive disk image.
*   **ELF Loader:** Can parse and load standard standard ELF executables from the disk into memory.
*   **Graphical Window Manager:** A custom VGA Mode 13h (320x200 256-color) desktop environment with PS/2 mouse and keyboard drivers. Includes window dragging, active window focusing, and a desktop icon system.

## The Toughest Errors

Building an OS is basically an exercise in debugging without modern tools. Some of the most brutal bugs I fought included:
*   **The 64KB Bootloader Barrier:** As the kernel grew with the GUI, the OS suddenly stopped booting and hung at "Loading kernel". It turned out the 16-bit `bx` register in the BIOS disk reading loop wrapped around `0xFFFF` back to `0x0000`, silently overwriting the BIOS Interrupt Vector Table! I had to patch the assembly to dynamically advance the Extra Segment (`es`) across 64KB boundaries.
*   **The Premature Freeing Page Fault:** Doom kept crashing randomly. I chased down a bug where the `elf_load_buffer` was being `kfree`'d too early in the kernel, causing a massive page fault when the user-space process tried to access it later.
*   **Input Bleed-through:** Getting the keyboard and mouse to cleanly switch focus between the active desktop environment and a fullscreen user-space application (like Doom) so tying in the game didn't accidentally spam the background kernel terminal.

## Future Goals

*   Implement proper per-process virtual memory (right now we rely heavily on identity mapping).
*   Add more user-space applications and continue fleshing out the standard library (`libc`).
*   Sound Blaster 16 audio driver so Doom actually has sound!
*   Maybe a basic network stack one day?

## How to Build
Just run `./build.bat`. It will compile the bootloader, kernel, drivers, and user space apps (including Doom), bundle them into the FAT16 `disk.img`, and fire up QEMU!
