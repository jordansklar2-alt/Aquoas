#include "aquaos.h"

void panic(const char *msg)
{
    cli();
    console_puts("\nKERNEL PANIC: ");
    console_puts(msg);
    console_puts("\n");
    for (;;)
        hlt();
}
