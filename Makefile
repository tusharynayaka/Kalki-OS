CC = gcc
LD = ld

CFLAGS = -m32 \
         -ffreestanding \
         -fno-pie \
         -fno-stack-protector \
         -nostdlib \
         -nostartfiles \
         -nodefaultlibs \
         -Wall \
         -Wextra

CFLAGS += -mgeneral-regs-only -fno-asynchronous-unwind-tables

LDFLAGS = -m elf_i386 -T linker.ld -z noexecstack

.PHONY: all clean iso run

all: kalki.bin

boot/boot.o: boot/boot.s
	$(CC) -m32 -c boot/boot.s -o boot/boot.o

kernel/main.o: kernel/main.c
	$(CC) $(CFLAGS) -c kernel/main.c -o kernel/main.o

kernel/idt.o: kernel/idt.c
	$(CC) $(CFLAGS) -c kernel/idt.c -o kernel/idt.o

kernel/pic.o: kernel/pic.c
	$(CC) $(CFLAGS) -c kernel/pic.c -o kernel/pic.o

kernel/isr.o: kernel/isr.s
	$(CC) -m32 -c kernel/isr.s -o kernel/isr.o

OBJS = boot/boot.o kernel/main.o kernel/idt.o kernel/pic.o kernel/isr.o

kalki.bin: linker.ld $(OBJS)
	$(LD) $(LDFLAGS) -o kalki.bin $(OBJS)

iso: kalki.bin
	cp kalki.bin iso/boot/kalki.bin
	grub-mkrescue -o kalki.iso iso

run: kalki.bin
	qemu-system-i386 -kernel kalki.bin -serial stdio

clean:
	rm -f boot/*.o kernel/*.o kalki.bin
