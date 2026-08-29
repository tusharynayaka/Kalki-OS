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

LDFLAGS = -m elf_i386 -T linker.ld -z noexecstack

all: kalki.bin

boot/boot.o: boot/boot.s
	$(CC) -m32 -c boot/boot.s -o boot/boot.o

kernel/main.o: kernel/main.c
	$(CC) $(CFLAGS) -c kernel/main.c -o kernel/main.o

kernel/idt.o: kernel/idt.c
	$(CC) $(CFLAGS) -c kernel/idt.c -o kernel/idt.o

kernel/pic.o: kernel/pic.c
	$(CC) $(CFLAGS) -c kernel/pic.c -o kernel/pic.o

kernel/keyboard.o: kernel/keyboard.s
	$(CC) -m32 -c kernel/keyboard.s -o kernel/keyboard.o

kalki.bin: boot/boot.o kernel/main.o kernel/idt.o kernel/pic.o kernel/keyboard.o
	$(LD) $(LDFLAGS) -o kalki.bin \
		boot/boot.o \
		kernel/main.o \
		kernel/idt.o \
		kernel/pic.o \
		kernel/keyboard.o

clean:
	rm -f boot/*.o kernel/*.o kalki.bin
