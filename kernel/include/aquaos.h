#ifndef AQUAOS_H
#define AQUAOS_H

#include <stdint.h>
#include <stddef.h>

#define BOOTINFO_ADDR      0x500
#define KERNEL_STACK_TOP   0x200000
#define COM1               0x3F8

typedef struct {
    uint32_t boot_drive;
    uint32_t mem_kb;
} bootinfo_t;

typedef struct {
    uint8_t hour, minute, second;
} rtc_time_t;

typedef struct regs {
    uint32_t gs, fs, es, ds;
    uint32_t di, si, bp, sp, bx, dx, cx, ax;
    uint32_t int_no, err;
    uint32_t eip, cs, eflags;
} regs_t;

typedef void (*irq_handler_t)(regs_t *r);

extern const bootinfo_t *g_bootinfo;
extern volatile int g_screen_dirty;
extern int g_serial_console;

static inline void outb(uint16_t port, uint8_t v)
{
    __asm__ volatile("outb %0, %1" :: "a"(v), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static inline void io_wait(void)
{
    outb(0x80, 0);
}

static inline void insw(uint16_t port, void *addr, uint32_t n)
{
    __asm__ volatile("rep insw"
                     : "+D"(addr), "+c"(n)
                     : "d"(port)
                     : "memory");
}

static inline void outsw(uint16_t port, const void *addr, uint32_t n)
{
    __asm__ volatile("rep outsw"
                     : "+S"(addr), "+c"(n)
                     : "d"(port)
                     : "memory");
}

static inline void cli(void)   { __asm__ volatile("cli"); }
static inline void sti(void)   { __asm__ volatile("sti"); }
static inline void hlt(void)   { __asm__ volatile("hlt"); }

/* string.c */
void *memset(void *dst, int c, size_t n);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
char *u32_to_dec(uint32_t v, char *buf);

/* ata.c */
void ata_init(void);
int ata_available(void);
uint32_t ata_sectors(void);
int ata_read(uint32_t lba, uint32_t count, void *buf);
int ata_write(uint32_t lba, uint32_t count, const void *buf);

/* fs.c */
int fs_mount(void);
int fs_read_file(const char *name, void *buf, uint32_t max);
int fs_write_file(const char *name, const void *buf, uint32_t len);

/* console.c */
void console_init(void);
void console_set_theme(uint8_t attr);
void console_putc(char c);
void console_puts(const char *s);
void console_clear(void);
void console_move(int row, int col);
void console_cell(int row, int col, char ch, uint8_t attr);
void console_fill(int row0, int col0, int row1, int col1, uint8_t attr);

/* serial.c */
void serial_init(void);
void serial_putc(char c);
int serial_getchar(void);

/* gdt.c */
void gdt_init(void);

/* pic.c */
void pic_remap(void);
void pic_eoi(int irq);

/* idt.c */
void idt_init(void);
void isr_handler(regs_t *r);
void irq_install(int irq, irq_handler_t fn);

/* timer.c */
void timer_init(uint32_t hz);
uint32_t timer_seconds(void);
uint32_t timer_ticks(void);

/* keyboard.c */
void keyboard_init(void);
int keyboard_getchar(void);

/* cmos.c */
int rtc_time(rtc_time_t *t);

/* shell.c */
void terminal_app(void);
int shell_readline(char *buf, int max);

/* phone.c */
void phone_app(void);
void messages_app(void);

/* ui.c */
int ui_getchar(void);
void ui_maybe_refresh(void);
void ui_status_bar(void);
void ui_run(const bootinfo_t *bi);

/* main.c */
void panic(const char *msg) __attribute__((noreturn));

#endif
