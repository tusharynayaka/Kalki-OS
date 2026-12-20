.set ALIGN,    1<<0
.set MEMINFO,  1<<1
.set FLAGS,    ALIGN | MEMINFO
.set MAGIC,    0x1BADB002
.set CHECKSUM, -(MAGIC + FLAGS)

.section .multiboot, "a"
.align 4
.long MAGIC
.long FLAGS
.long CHECKSUM

.section .bss
.align 16
stack_bottom:
.skip 16384
stack_top:

.section .text
.global _start
.type _start, @function

_start:
    /*
     * Multiboot entry state: EAX = magic, EBX = &multiboot_info.
     * Nothing below touches EAX/EBX until they are pushed as
     * kernel_main's arguments.
     */
    cli
    cld                         /* DF is undefined at entry; ABI needs 0 */

    lgdt gdtr                   /* replace the bootloader's GDT */
    ljmp $0x08, $1f             /* reload CS from our code descriptor */
1:
    mov $0x10, %cx              /* flat data selector */
    mov %cx, %ds
    mov %cx, %es
    mov %cx, %fs
    mov %cx, %gs
    mov %cx, %ss

    mov $stack_top, %esp        /* stack_top is 16-byte aligned */
    xor %ebp, %ebp              /* terminate frame-pointer chains */

    /*
     * kernel_main(uint32_t magic, uint32_t mbi), cdecl:
     * args are pushed right-to-left. 8 (pad) + 4 + 4 = 16 bytes, so
     * ESP is 16-byte aligned at the call; the call's return address
     * makes ESP = 12 (mod 16) on entry, as the i386 SysV ABI requires.
     */
    sub $8, %esp
    push %ebx                   /* arg 2: mbi   */
    push %eax                   /* arg 1: magic */
    call kernel_main

halt:
    cli
    hlt
    jmp halt

.size _start, . - _start

/*
 * Flat 4 GiB 32-bit GDT: null, 0x08 ring-0 code, 0x10 ring-0 data.
 * (Access 0x9A/0x92, flags 0xC = 4 KiB granularity, 32-bit.)
 */
.section .data
.align 8
gdt:
    .quad 0x0000000000000000
    .quad 0x00CF9A000000FFFF
    .quad 0x00CF92000000FFFF
gdt_end:

.align 4
gdtr:
    .word gdt_end - gdt - 1
    .long gdt

/* Fix executable stack linker warning */
.section .note.GNU-stack,"",@progbits
