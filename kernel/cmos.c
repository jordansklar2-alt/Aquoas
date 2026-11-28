#include "aquaos.h"

static uint8_t cmos_read(uint8_t reg)
{
    outb(0x70, reg);
    return inb(0x71);
}

static uint8_t bcd_to_bin(uint8_t v)
{
    return (uint8_t)((v & 0x0F) + (v >> 4) * 10);
}

/* Read the wall-clock time from the RTC. Returns 0 on success. */
int rtc_time(rtc_time_t *t)
{
    uint8_t s, m, h, status_b;

    if (cmos_read(0x0A) & 0x80)
        return -1;              /* update in progress, try later */

    s = cmos_read(0x00);
    m = cmos_read(0x02);
    h = cmos_read(0x04);
    status_b = cmos_read(0x0B);

    if (!(status_b & 0x04)) {
        s = bcd_to_bin(s);
        m = bcd_to_bin(m);
        h = bcd_to_bin((uint8_t)(h & 0x7F));
    } else {
        h &= 0x7F;
    }

    if (!(status_b & 0x02) && (cmos_read(0x04) & 0x80) && h < 12)
        h = (uint8_t)(h + 12);

    if (h > 23 || m > 59 || s > 59)
        return -1;

    t->second = s;
    t->minute = m;
    t->hour = h;
    return 0;
}
