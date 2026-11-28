/*
 * AquaOS stage 1 bootloader (MBR).
 *
 * BIOS loads us at 0000:7C00. We normalize segments, query disk geometry,
 * load stage 2 (8 sectors @ LBA 1 -> 0000:7E00) and the kernel
 * (128 sectors @ LBA 9 -> 1000:0000 = physical 0x10000), store a small
 * boot-info block at 0x500, then jump to stage 2, which enables the A20
 * line, enters protected mode and relocates the kernel to 1 MiB.
 */

.set STAGE2_LBA, 1
.set STAGE2_SECTORS, 8
.set KERNEL_LBA, 9
.set KERNEL_SECTORS, 128
.set BOOTINFO, 0x500

.code16
.text
.globl _start
_start:
    ljmp $0, $setup

msg_loading:    .asciz "AquaOS boot\0"
msg_stage2:     .asciz " stage2\0"
msg_kernel:     .asciz " kernel\0"
msg_error:      .asciz "\r\nBoot error: disk read failed\0"

boot_drive:     .byte 0
v_spt:          .word 18
v_heads:        .word 2
v_cyl:          .word 0
v_head:         .word 0
v_sect:         .word 0
v_lba:          .long 0
v_count:        .word 0

setup:
    cli
    xorw %ax, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    movw $0x7C00, %sp
    sti

    movb %dl, boot_drive

    movw $0x0003, %ax
    int $0x10

    movw $msg_loading, %si
    call puts

    call query_geometry

    movl $BOOTINFO, %edi

    /* boot drive */
    movzbl boot_drive, %eax
    movl %eax, (%edi)

    /* extended memory size in KiB (int 15h AH=88h), fallback 32 MiB */
    movw $0x88, %ax
    int $0x15
    jnc 1f
    movw $32768, %ax
1:
    movw %ax, 4(%edi)
    movw $0, 6(%edi)

    /* load stage 2 at 0000:7E00 */
    movw $msg_stage2, %si
    call puts
    movw $0x7E00, %bx
    xorw %ax, %ax
    movw %ax, %es
    movl $STAGE2_LBA, %eax
    movw $STAGE2_SECTORS, %cx
    call load_lba

    /* load kernel at 1000:0000 (physical 0x10000) */
    movw $msg_kernel, %si
    call puts
    xorw %bx, %bx
    movw $0x1000, %ax
    movw %ax, %es
    movl $KERNEL_LBA, %eax
    movw $KERNEL_SECTORS, %cx
    call load_lba

    ljmp $0, $0x7E00

halt_error:
    movw $msg_error, %si
    call puts
2:  hlt
    jmp 2b

/*
 * puts: print NUL-terminated string at DS:SI via BIOS teletype.
 */
puts:
    lodsb
    testb %al, %al
    jz 1f
    movb $0x0E, %ah
    int $0x10
    jmp puts
1:  ret

/*
 * query_geometry: int 13h AH=08h -> sectors/track and heads; floppy defaults on failure.
 */
query_geometry:
    movzbl boot_drive, %edx
    movb $0x08, %ah
    int $0x13
    jnc 1f
    movw $18, v_spt
    movw $2, v_heads
    ret
1:
    andb $0x3F, %cl
    movzbl %cl, %eax
    movw %ax, v_spt
    movzbl %dh, %eax
    addl $1, %eax
    movw %ax, v_heads
    ret

/*
 * load_lba: read %cx sectors starting at LBA %eax into %es:%bx.
 * CHS reads via int 13h AH=02h, 3 retries per sector, disk reset between
 * retries. Clobbers general registers; caller sets up ES:BX per call.
 */
load_lba:
    movl %eax, v_lba
    movw %cx, v_count
.Llba_loop:
    cmpw $0, v_count
    je .Llba_done

    movw $3, %cx
.Lretry:
    pushl %ecx

    /* cylinder = lba / (spt * heads); tmp = lba % (spt * heads) */
    movl v_lba, %eax
    xorl %edx, %edx
    movzwl v_spt, %ecx
    movzwl v_heads, %edi
    imull %edi, %ecx
    divl %ecx
    movl %eax, %esi            /* esi = cylinder */
    movl %edx, %edi            /* edi = tmp */
    xorl %edx, %edx
    movzwl v_spt, %ecx
    movl %edi, %eax
    divl %ecx                  /* eax = head, edx = sector-1 */
    incl %edx

    /* esi = cylinder, eax = head, edx = sector; build CH/CL/DH */
    andl $0xFF, %esi           /* CH value */
    movl %esi, %ecx
    shrl $8, %ecx
    andl $0x03, %ecx
    shll $6, %ecx
    orl %edx, %ecx             /* CL = sector | ((cyl >> 8) & 3) << 6 */

    movb $2, %ah
    movb $1, %al
    movl %esi, %edx
    movb %dl, %ch              /* CH = cylinder low byte */
    /* CL already holds sector | cylinder high bits */
    movl %eax, %edx
    movb %dl, %dh              /* DH = head */
    movb boot_drive, %dl       /* DL = drive */
    int $0x13
    jnc .Lread_ok

    /* reset disk and retry */
    xorl %eax, %eax
    movzbl boot_drive, %edx
    int $0x13
    popl %ecx
    decl %ecx
    jnz .Lretry
    jmp halt_error

.Lread_ok:
    popl %ecx
    addl $512, v_lba
    addw $512, %bx
    jnc 1f
    movw %es, %ax
    addw $0x1000, %ax
    movw %ax, %es
1:
    decw v_count
    jmp .Llba_loop
.Llba_done:
    ret

    .fill 510 - (. - _start), 1, 0
    .word 0xAA55
