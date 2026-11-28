/*
 * Kernel entry point. Stage 2 jumps here at 0x100000 in 32-bit protected
 * mode with a flat GDT (code 0x08, data 0x10). We zero .bss, set up a
 * stack and call kmain with the boot-info pointer.
 */

.code32
.section .text.boot, "ax"
.globl _start
.extern kmain
_start:
    movl $0x200000, %esp
    xorl %ebp, %ebp
    cld
    movl $__bss_start, %edi
    movl $__bss_end, %ecx
    subl %edi, %ecx
    shrl $2, %ecx
    xorl %eax, %eax
    rep stosl
    pushl $0x500
    call kmain
.Lhang:
    hlt
    jmp .Lhang

/*
 * gdt_flush(uint32_t gdtr_addr): load a new GDT and reload all segment
 * registers with the flat selectors.
 */
.globl gdt_flush
gdt_flush:
    movl 4(%esp), %eax
    lgdt (%eax)
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss
    ljmp $0x08, $1f
1:  ret
