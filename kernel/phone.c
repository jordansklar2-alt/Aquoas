#include "aquaos.h"

static void print_centered(int row, const char *s, uint8_t attr)
{
    int col = (80 - (int)strlen(s)) / 2;
    if (col < 0)
        col = 0;
    for (int i = 0; s[i]; i++)
        console_cell(row, col + i, s[i], attr);
}

void phone_app(void)
{
    static const struct { char key; const char *sub; } keys[12] = {
        { '1', "" },      { '2', "ABC" },   { '3', "DEF" },
        { '4', "GHI" },   { '5', "JKL" },   { '6', "MNO" },
        { '7', "PQRS" },  { '8', "TUV" },   { '9', "WXYZ" },
        { '*', "" },      { '0', "+" },     { '#', "" },
    };
    static const int kcol[3] = { 32, 40, 48 };
    static const int krow[4] = { 6, 9, 12, 15 };
    char num[12];
    int len = 0;

    console_set_theme(0x07);
    console_clear();

    for (int i = 0; i < 12; i++) {
        int r = krow[i / 3], c = kcol[i % 3];
        for (int rr = 0; rr < 2; rr++)
            for (int cc = 0; cc < 5; cc++)
                console_cell(r + rr, c + cc, 0xDB, 0x88);
        console_cell(r, c + 2, keys[i].key, 0x8F);
        int sc = c + 2 - (int)strlen(keys[i].sub) / 2;
        for (int j = 0; keys[i].sub[j]; j++)
            console_cell(r + 2, sc + j, keys[i].sub[j], 0x08);
    }

    /* call and delete buttons */
    for (int rr = 0; rr < 2; rr++)
        for (int cc = 0; cc < 7; cc++)
            console_cell(18 + rr, 30 + cc, 0xDB, 0x22);
    print_centered(18, "call", 0x20);
    for (int rr = 0; rr < 2; rr++)
        for (int cc = 0; cc < 7; cc++)
            console_cell(18 + rr, 43 + cc, 0xDB, 0x88);
    print_centered(18, "del", 0x80);

    console_fill(3, 15, 3, 64, 0x07);
    console_cell(4, 39, '_', 0x08);

    for (;;) {
        ui_maybe_refresh();
        int c = ui_getchar();
        if (c < 0) {
            hlt();
            continue;
        }
        if (c == 27)
            return;
        if (c == '\b') {
            if (len > 0)
                len--;
        } else if (c == '\n' || c == '\r') {
            if (len == 0)
                continue;
            break;
        } else if ((c >= '0' && c <= '9') || c == '*' || c == '#') {
            if (len < 10)
                num[len++] = (char)c;
        } else {
            continue;
        }

        char line[20];
        int p = 0;
        const char *ccp = "+1 ";
        while (*ccp)
            line[p++] = *ccp++;
        if (len == 0)
            line[p++] = '_';
        for (int i = 0; i < len; i++)
            line[p++] = num[i];
        line[p] = '\0';
        console_fill(3, 15, 4, 64, 0x07);
        print_centered(3, line, 0x0F);
    }

    /* call screen */
    num[len] = '\0';
    console_set_theme(0x07);
    console_clear();
    print_centered(7, "Calling...", 0x08);
    print_centered(9, "+1", 0x0F);
    print_centered(10, num, 0x0F);

    uint32_t last = (uint32_t)-1;
    for (;;) {
        ui_maybe_refresh();
        uint32_t up = timer_seconds();
        if (up != last) {
            last = up;
            char line[24] = "00:00";
            line[3] = (char)('0' + (up % 60) / 10);
            line[4] = (char)('0' + up % 10);
            console_fill(13, 0, 13, 79, 0x07);
            print_centered(13, line, 0x0B);
        }
        if (ui_getchar() >= 0)
            break;
        hlt();
    }
}

void messages_app(void)
{
    static const char *replies[] = {
        "hey! welcome to AquaOS",
        "the OLED theme is looking sharp",
        "brb, rebooting the kernel",
        "did you try the calculator app?",
    };
    int next = 0;

    console_set_theme(0x07);
    console_clear();
    console_puts("\n Messages\n ---------\n");
    console_puts(" Aqua: hi! this is Aqua, your phone's first contact.\n");

    char line[80];
    for (;;) {
        console_puts("\n you: ");
        int len = shell_readline(line, sizeof(line));
        if (len == 0)
            break;
        console_puts(" Aqua: ");
        console_puts(replies[next % 4]);
        console_puts("\n");
        next++;
    }
}
