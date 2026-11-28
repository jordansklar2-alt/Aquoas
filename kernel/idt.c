#include "aquaos.h"

extern void idt_load(uint32_t idtr_addr);
extern void isr_ignore(void);

extern void isr_0(void), isr_1(void), isr_2(void), isr_3(void), isr_4(void),
    isr_5(void), isr_6(void), isr_7(void), isr_8(void), isr_9(void),
    isr_10(void), isr_11(void), isr_12(void), isr_13(void), isr_14(void),
    isr_15(void), isr_16(void), isr_17(void), isr_18(void), isr_19(void),
    isr_20(void), isr_21(void), isr_22(void), isr_23(void), isr_24(void),
    isr_25(void), isr_26(void), isr_27(void), isr_28(void), isr_29(void),
    isr_30(void), isr_31(void);
extern void irq_0(void), irq_1(void), irq_2(void), irq_3(void), irq_4(void),
    irq_5(void), irq_6(void), irq_7(void), irq_8(void), irq_9(void),
    irq_10(void), irq_11(void), irq_12(void), irq_13(void), irq_14(void),
    irq_15(void);

typedef struct {
    uint16_t lo;
    uint16_t sel;
    uint8_t zero;
    uint8_t flags;
    uint16_t hi;
} __attribute__((packed)) idt_gate_t;

static idt_gate_t idt[256];

static struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) idtr;

static irq_handler_t irq_handlers[16];

static const char *exc_names[32] = {
    "Division Error", "Debug", "Non-Maskable Interrupt", "Breakpoint",
    "Overflow", "Bound Range Exceeded", "Invalid Opcode",
    "Device Not Available", "Double Fault", "Coprocessor Segment Overrun",
    "Invalid TSS", "Segment Not Present", "Stack-Segment Fault",
    "General Protection Fault", "Page Fault", "Reserved",
    "x87 Floating-Point Exception", "Alignment Check", "Machine Check",
    "SIMD Floating-Point Exception", "Virtualization Exception", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved", "Reserved"
};

void idt_set_gate(int n, uint32_t handler)
{
    idt[n].lo = (uint16_t)(handler & 0xFFFF);
    idt[n].sel = 0x08;
    idt[n].zero = 0;
    idt[n].flags = 0x8E;
    idt[n].hi = (uint16_t)(handler >> 16);
}

void irq_install(int irq, irq_handler_t fn)
{
    if (irq >= 0 && irq < 16)
        irq_handlers[irq] = fn;
}

static void exception_panic(regs_t *r) __attribute__((noreturn));

static void exception_panic(regs_t *r)
{
    char buf[11];
    const char *name = (r->int_no < 32) ? exc_names[r->int_no] : "Unknown";

    cli();
    console_set_theme(0x07);
    console_puts("\n\n  KERNEL PANIC\n\n  ");
    console_puts(name);
    console_puts(" (int ");
    u32_to_dec(r->int_no, buf);
    console_puts(buf);
    console_puts(", err ");
    u32_to_dec(r->err, buf);
    console_puts(buf);
    console_puts(") at eip 0x");
    u32_to_dec(r->eip, buf);
    console_puts(buf);
    console_puts("\n\n  The system has been halted. Reboot the machine.\n");
    for (;;)
        hlt();
}

void isr_handler(regs_t *r)
{
    if (r->int_no >= 32 && r->int_no < 48) {
        int irq = (int)r->int_no - 32;
        if (irq_handlers[irq])
            irq_handlers[irq](r);
        pic_eoi(irq);
        return;
    }
    if (r->int_no < 32)
        exception_panic(r);
}

void idt_init(void)
{
    int n;

    for (n = 0; n < 256; n++)
        idt_set_gate(n, (uint32_t)isr_ignore);

    idt_set_gate(0, (uint32_t)isr_0);
    idt_set_gate(1, (uint32_t)isr_1);
    idt_set_gate(2, (uint32_t)isr_2);
    idt_set_gate(3, (uint32_t)isr_3);
    idt_set_gate(4, (uint32_t)isr_4);
    idt_set_gate(5, (uint32_t)isr_5);
    idt_set_gate(6, (uint32_t)isr_6);
    idt_set_gate(7, (uint32_t)isr_7);
    idt_set_gate(8, (uint32_t)isr_8);
    idt_set_gate(9, (uint32_t)isr_9);
    idt_set_gate(10, (uint32_t)isr_10);
    idt_set_gate(11, (uint32_t)isr_11);
    idt_set_gate(12, (uint32_t)isr_12);
    idt_set_gate(13, (uint32_t)isr_13);
    idt_set_gate(14, (uint32_t)isr_14);
    idt_set_gate(15, (uint32_t)isr_15);
    idt_set_gate(16, (uint32_t)isr_16);
    idt_set_gate(17, (uint32_t)isr_17);
    idt_set_gate(18, (uint32_t)isr_18);
    idt_set_gate(19, (uint32_t)isr_19);
    idt_set_gate(20, (uint32_t)isr_20);
    idt_set_gate(21, (uint32_t)isr_21);
    idt_set_gate(22, (uint32_t)isr_22);
    idt_set_gate(23, (uint32_t)isr_23);
    idt_set_gate(24, (uint32_t)isr_24);
    idt_set_gate(25, (uint32_t)isr_25);
    idt_set_gate(26, (uint32_t)isr_26);
    idt_set_gate(27, (uint32_t)isr_27);
    idt_set_gate(28, (uint32_t)isr_28);
    idt_set_gate(29, (uint32_t)isr_29);
    idt_set_gate(30, (uint32_t)isr_30);
    idt_set_gate(31, (uint32_t)isr_31);

    idt_set_gate(32, (uint32_t)irq_0);
    idt_set_gate(33, (uint32_t)irq_1);
    idt_set_gate(34, (uint32_t)irq_2);
    idt_set_gate(35, (uint32_t)irq_3);
    idt_set_gate(36, (uint32_t)irq_4);
    idt_set_gate(37, (uint32_t)irq_5);
    idt_set_gate(38, (uint32_t)irq_6);
    idt_set_gate(39, (uint32_t)irq_7);
    idt_set_gate(40, (uint32_t)irq_8);
    idt_set_gate(41, (uint32_t)irq_9);
    idt_set_gate(42, (uint32_t)irq_10);
    idt_set_gate(43, (uint32_t)irq_11);
    idt_set_gate(44, (uint32_t)irq_12);
    idt_set_gate(45, (uint32_t)irq_13);
    idt_set_gate(46, (uint32_t)irq_14);
    idt_set_gate(47, (uint32_t)irq_15);

    pic_remap();

    idtr.limit = sizeof(idt) - 1;
    idtr.base = (uint32_t)idt;
    idt_load((uint32_t)&idtr);
}
