#include "aquaos.h"

static volatile char kb_buf[32];
static volatile int kb_head, kb_tail;
static int shift;

static const char map_norm[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',
    0, '*', 0, ' ', 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static const char map_shift[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?',
    0, '*', 0, ' ', 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static void kb_isr(regs_t *r)
{
    uint8_t sc = inb(0x60);
    (void)r;

    if (sc == 0x2A || sc == 0x36) {
        shift = 1;
        return;
    }
    if (sc == 0xAA || sc == 0xB6) {
        shift = 0;
        return;
    }
    if (sc & 0x80)
        return;
    if (sc >= 128)
        return;

    char c = shift ? map_shift[sc] : map_norm[sc];
    if (!c)
        return;

    int next = (kb_head + 1) % 32;
    if (next == kb_tail)
        return;                 /* buffer full, drop */
    kb_buf[kb_head] = c;
    kb_head = next;
}

void keyboard_init(void)
{
    kb_head = kb_tail = 0;
    shift = 0;
    inb(0x60);                  /* drain pending scancode */
    irq_install(1, kb_isr);
}

int keyboard_getchar(void)
{
    int c = -1;

    if (kb_head == kb_tail)
        return -1;
    cli();
    if (kb_head != kb_tail) {
        c = (uint8_t)kb_buf[kb_tail];
        kb_tail = (kb_tail + 1) % 32;
    }
    sti();
    return c;
}
