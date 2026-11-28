#include "aquaos.h"

#define VGA_MEM  ((volatile uint16_t *)0xB8000)
#define COLS     80
#define ROWS     25

static volatile uint16_t *const vga = VGA_MEM;
static int row = 1;
static int col = 0;
static uint8_t theme = 0x07;
volatile int g_screen_dirty = 1;

void console_set_theme(uint8_t attr)
{
    theme = attr;
}

static void update_cursor(void)
{
    uint16_t pos = (uint16_t)(row * COLS + col);
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)(pos >> 8));
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
}

void console_cell(int r, int c, char ch, uint8_t attr)
{
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS)
        return;
    vga[r * COLS + c] = (uint16_t)((attr << 8) | (uint8_t)ch);
}

void console_fill(int row0, int col0, int row1, int col1, uint8_t attr)
{
    int r, c;
    for (r = row0; r <= row1; r++)
        for (c = col0; c <= col1; c++)
            console_cell(r, c, ' ', attr);
}

void console_clear(void)
{
    console_fill(1, 0, ROWS - 1, COLS - 1, theme);
    row = 1;
    col = 0;
    update_cursor();
}

void console_move(int r, int c)
{
    if (r < 1)
        r = 1;
    if (r >= ROWS)
        r = ROWS - 1;
    if (c < 0)
        c = 0;
    if (c >= COLS)
        c = COLS - 1;
    row = r;
    col = c;
    update_cursor();
}

void console_init(void)
{
    theme = 0x07;
    console_clear();
}

static void scroll(void)
{
    memmove((void *)(vga + COLS), (void *)(vga + 2 * COLS),
            (ROWS - 2) * COLS * sizeof(uint16_t));
    console_fill(ROWS - 1, 0, ROWS - 1, COLS - 1, theme);
}

void console_putc(char c)
{
    switch (c) {
    case '\n':
        col = 0;
        row++;
        break;
    case '\r':
        col = 0;
        break;
    case '\b':
        if (col > 0)
            col--;
        console_cell(row, col, ' ', theme);
        break;
    case '\t':
        col = (col + 8) & ~7;
        break;
    default:
        console_cell(row, col, c, theme);
        col++;
        break;
    }
    if (col >= COLS) {
        col = 0;
        row++;
    }
    if (row >= ROWS) {
        scroll();
        row = ROWS - 1;
    }
    update_cursor();
    serial_putc(c);
}

void console_puts(const char *s)
{
    while (*s)
        console_putc(*s++);
}
