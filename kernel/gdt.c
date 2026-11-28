#include "aquaos.h"

extern void gdt_flush(uint32_t gdtr_addr);

static uint64_t gdt[3];

static struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) gdtr;

void gdt_init(void)
{
    gdt[0] = 0;
    gdt[1] = 0x00CF9A000000FFFFULL;   /* 0x08: code, base 0, 4 GiB */
    gdt[2] = 0x00CF92000000FFFFULL;   /* 0x10: data, base 0, 4 GiB */
    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base = (uint32_t)gdt;
    gdt_flush((uint32_t)&gdtr);
}
