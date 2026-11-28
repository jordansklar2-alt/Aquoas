#include "aquaos.h"

const bootinfo_t *g_bootinfo;

void kmain(const bootinfo_t *bi)
{
    console_init();
    serial_init();
    ui_status_bar();

    g_bootinfo = bi;

    gdt_init();
    idt_init();
    timer_init(100);
    keyboard_init();
    sti();

    ui_run(bi);

    for (;;)
        hlt();
}
