# Kalki OS

> A small experimental operating system built from scratch.

```text
 _  __     _ _    _ ___
| |/ /__ _| | | _( ) |                                 Kalki OS v0.0.2
| ' </ _` | | |/ / | |                                 x86 32-bit
| . \ (_| | |   <| | |                                 Tushar Y Nayaka
|_|\_\__,_|_|_|\_\_|_|                                 Kalki OS — Built for next ERA
       T Y N
```

i386 kernel booted via GRUB (Multiboot 1), with a VGA text shell, IDT/PIC/PIT, and keyboard input with command history.

## Build & run

Requires `gcc` (multilib), `ld`, `make`, `qemu-system-i386`, and for the ISO `grub-mkrescue` (+ `xorriso`).

```sh
make            # build kalki.bin
make run        # boot in QEMU
make iso        # build kalki.iso
```

## Layout

```text
boot/boot.s     Multiboot header, GDT, entry
kernel/         main.c, idt.c, pic.c, isr.s
linker.ld       Loads kernel at 1 MiB
```
