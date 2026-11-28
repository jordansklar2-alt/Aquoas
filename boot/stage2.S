/*
 * AquaOS stage 2 bootloader.
 *
 * Loaded by stage 1 at 0000:7E00. Enables the A20 line, enters 32-bit
 * protected mode with a flat GDT, copies the kernel image from physical
 * 0x10000 to 0x100000 (1 MiB) and jumps to its entry point.
 */

.set KERNEL_SRC, 0x10000
.set KERNEL_DST, 0x100000
.set KERNEL_BYTES, 65536         /* KERNEL_SECTORS * 512, must match stage 1 */

.code16
.text
.globl _start
_start:
    cli
    xorw %ax, %ax
    movw %ax, %ds
    movw %ax, %ss
    movw $0x7000, %sp
    sti

    /* enable A20: BIOS fast gate first, then fast A20 (port 0x92) */
    movw $0x2401, %ax
    int $0x15
    inb $0x92, %al
    orb $2, %al
    andb $0xFE, %al
    outb %al, $0x92

    lgdt gdt_desc
    movl %cr0, %eax
    orl $1, %eax
    movl %eax, %cr0
    ljmp $0x08, $pm_entry

.code32
pm_entry:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss
    movl $0x90000, %esp
    cld
    movl $KERNEL_SRC, %esi
    movl $KERNEL_DST, %edi
    movl $KERNEL_BYTES/4, %ecx
    rep movsl
    ljmp $0x08, $KERNEL_DST

.align 8
gdt:
    .quad 0                      /* null */
    .quad 0x00CF9A000000FFFF     /* 0x08: code, base 0, 4 GiB */
    .quad 0x00CF92000000FFFF     /* 0x10: data, base 0, 4 GiB */
gdt_desc:
    .word gdt_desc - gdt - 1
    .long gdt
