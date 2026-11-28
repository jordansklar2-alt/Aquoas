#include "aquaos.h"

void serial_init(void)
{
    outb(COM1 + 1, 0x00);       /* disable interrupts */
    outb(COM1 + 3, 0x80);       /* DLAB on */
    outb(COM1 + 0, 0x01);       /* divisor 1 -> 115200 baud */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);       /* 8N1 */
    outb(COM1 + 2, 0xC7);       /* FIFO on, clear */
    outb(COM1 + 4, 0x0B);       /* DTR, RTS, OUT2 */
}

void serial_putc(char c)
{
    int timeout = 100000;
    while (!(inb(COM1 + 5) & 0x20) && timeout--)
        ;
    outb(COM1, (uint8_t)c);
}

int serial_getchar(void)
{
    if (!(inb(COM1 + 5) & 0x01))
        return -1;
    return (char)inb(COM1);
}
