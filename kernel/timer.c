#include "aquaos.h"

#define PIT_HZ 1193182u

static volatile uint32_t ticks;
static volatile uint32_t uptime_secs;

static void timer_isr(regs_t *r)
{
    (void)r;
    ticks++;
    if (ticks % 100 == 0) {
        uptime_secs++;
        g_screen_dirty = 1;
    }
}

void timer_init(uint32_t hz)
{
    uint32_t div = PIT_HZ / hz;
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)(div & 0xFF));
    outb(0x40, (uint8_t)((div >> 8) & 0xFF));
    irq_install(0, timer_isr);
}

uint32_t timer_ticks(void)
{
    return ticks;
}

uint32_t timer_seconds(void)
{
    return uptime_secs;
}
