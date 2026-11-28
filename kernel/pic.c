#include "aquaos.h"

void pic_remap(void)
{
    outb(0x20, 0x11);
    io_wait();
    outb(0xA0, 0x11);
    io_wait();
    outb(0x21, 0x20);        /* master offsets to 0x20 (IRQ0 -> int 32) */
    io_wait();
    outb(0xA1, 0x28);        /* slave offsets to 0x28 (IRQ8 -> int 40) */
    io_wait();
    outb(0x21, 0x04);        /* slave on IRQ2 */
    io_wait();
    outb(0xA1, 0x02);        /* cascade identity */
    io_wait();
    outb(0x21, 0x01);        /* 8086 mode */
    io_wait();
    outb(0xA1, 0x01);
    io_wait();
    outb(0x21, 0xFC);        /* unmask IRQ0 (timer) and IRQ1 (keyboard) */
    outb(0xA1, 0xFF);
}

void pic_eoi(int irq)
{
    if (irq >= 8)
        outb(0xA0, 0x20);
    outb(0x20, 0x20);
}
