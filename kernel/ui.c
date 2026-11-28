#include "aquaos.h"

static int cc_airplane, cc_wifi = 1, cc_bt, cc_flash;
static int cc_brightness = 7;
int g_serial_console;

static void print_centered(int row, const char *s, uint8_t attr)
{
    int col = (80 - (int)strlen(s)) / 2;
    if (col < 0)
        col = 0;
    for (int i = 0; s[i]; i++)
        console_cell(row, col + i, s[i], attr);
}

int ui_getchar(void)
{
    int c = keyboard_getchar();
    if (c < 0) {
        c = serial_getchar();
        if (c >= 0)
            g_serial_console = 1;
    }
    return c;
}

void ui_maybe_refresh(void)
{
    if (g_screen_dirty) {
        g_screen_dirty = 0;
        ui_status_bar();
    }
}

void ui_status_bar(void)
{
    rtc_time_t t;
    char msg[6];
    int have_time = (rtc_time(&t) == 0);

    console_fill(0, 0, 0, 79, 0x0F);
    if (have_time) {
        msg[0] = '0' + t.hour / 10;
        msg[1] = '0' + t.hour % 10;
        msg[2] = ':';
        msg[3] = '0' + t.minute / 10;
        msg[4] = '0' + t.minute % 10;
        msg[5] = '\0';
    } else {
        msg[0] = '9';
        msg[1] = ':';
        msg[2] = '4';
        msg[3] = '1';
        msg[4] = '\0';
    }
    for (int i = 0; msg[i]; i++)
        console_cell(0, 2 + i, msg[i], 0x0F);

    const char *right = cc_airplane ? "Airplane" : "5G  100%";
    int col = 79 - (int)strlen(right) - 1;
    for (int i = 0; right[i]; i++)
        console_cell(0, col + i, right[i], 0x0F);
    /* battery glyph */
    console_cell(0, 76, 0xDB, 0x0F);
    console_cell(0, 79, 0x10, 0x0F);
}

static void draw_icon(int row, int col, char letter, uint8_t color)
{
    uint8_t solid = (uint8_t)((color << 4) | color);
    uint8_t glyph = (uint8_t)((color << 4) | 0x00);
    for (int r = 0; r < 2; r++)
        for (int c = 0; c < 5; c++)
            console_cell(row + r, col + c, 0xDB, solid);
    console_cell(row, col + 2, letter, glyph);
}

static void draw_label(int row, int col, const char *name)
{
    int off = 2 - ((int)strlen(name) - 1) / 2;
    for (int i = 0; name[i]; i++)
        console_cell(row, col + off + i, name[i], 0x0B);
}

static const struct {
    const char *name;
    char letter;
    uint8_t color;
} apps[8] = {
    { "Phone",     'P', 0x02 },
    { "Messages",  'M', 0x0A },
    { "Terminal",  'T', 0x08 },
    { "Notes",     'N', 0x06 },
    { "Clock",     'C', 0x04 },
    { "Calc",      '=', 0x03 },
    { "Settings",  'S', 0x07 },
    { "About",     'i', 0x05 },
};

static void draw_home(void)
{
    static const int grid_col[4] = { 6, 25, 44, 63 };
    static const int dock_col[4] = { 20, 30, 40, 50 };

    console_set_theme(0x07);
    console_fill(1, 0, 24, 79, 0x07);

    if (g_serial_console) {
        console_puts("\nAquaOS home\n"
                     "  [1] Phone    [2] Messages  [3] Terminal  [4] Notes\n"
                     "  [5] Clock    [6] Calc      [7] Settings  [8] About\n"
                     "  [c] Control Center\n"
                     "Press a key: ");
        return;
    }

    for (int i = 0; i < 8; i++) {
        int row = (i < 4) ? 3 : 7;
        int col = grid_col[i % 4];
        draw_icon(row, col, apps[i].letter, apps[i].color);
        draw_label(row + 2, col, apps[i].name);
    }

    print_centered(11, "press 1-8 to open an app  c = Control Center", 0x08);

    /* clock widget */
    rtc_time_t t;
    if (rtc_time(&t) == 0) {
        char line[9];
        line[0] = '0' + t.hour / 10;
        line[1] = '0' + t.hour % 10;
        line[2] = ':';
        line[3] = '0' + t.minute / 10;
        line[4] = '0' + t.minute % 10;
        line[5] = ':';
        line[6] = '0' + t.second / 10;
        line[7] = '0' + t.second % 10;
        line[8] = '\0';
        print_centered(14, line, 0x0F);
    }

    /* dock */
    console_fill(21, 16, 22, 63, 0x80);
    for (int i = 0; i < 4; i++)
        draw_icon(21, dock_col[i], apps[i].letter, apps[i].color);

    /* home indicator */
    for (int c = 32; c <= 47; c++)
        console_cell(24, c, 0xDB, 0x07);
}

static void clock_app(void)
{
    uint32_t last = (uint32_t)-1;

    console_set_theme(0x07);
    console_clear();

    for (;;) {
        uint32_t up = timer_seconds();
        if (up != last) {
            last = up;
            char b[11];
            char line[32];
            const char *prefix = "uptime: ";
            int p = 0, i = 0;
            while (prefix[i]) line[p++] = prefix[i++];
            u32_to_dec(up, b);
            i = 0;
            while (b[i]) line[p++] = b[i++];
            line[p] = '\0';
            console_fill(8, 0, 8, 79, 0x07);
            print_centered(8, line, 0x0B);
            rtc_time_t t;
            if (rtc_time(&t) == 0) {
                char tm[9];
                tm[0] = '0' + t.hour / 10;
                tm[1] = '0' + t.hour % 10;
                tm[2] = ':';
                tm[3] = '0' + t.minute / 10;
                tm[4] = '0' + t.minute % 10;
                tm[5] = ':';
                tm[6] = '0' + t.second / 10;
                tm[7] = '0' + t.second % 10;
                tm[8] = '\0';
                console_fill(10, 0, 10, 79, 0x07);
                print_centered(10, tm, 0x0F);
            }
        }
        ui_maybe_refresh();
        if (ui_getchar() >= 0)
            break;
        hlt();
    }
}

static void settings_app(void)
{
    static int light;

    light = !light;
    console_set_theme(light ? 0x70 : 0x07);
    console_clear();
    console_move(10, 0);
    print_centered(10, light ? "Theme: Light" : "Theme: Dark (OLED)", 0x0F);
    print_centered(12, "press any key to go home", 0x08);
    for (;;) {
        ui_maybe_refresh();
        if (ui_getchar() >= 0)
            break;
        hlt();
    }
    console_set_theme(0x07);
}

static void about_app(void)
{
    console_set_theme(0x07);
    console_clear();
    print_centered(6, "AquaOS 0.1.0 (i386)", 0x0F);
    print_centered(8, "a from-scratch hobby kernel with an", 0x07);
    print_centered(9, "iPhone Pro OLED-inspired interface", 0x07);
    print_centered(11, "boot drive / bootinfo -> kernel @ 1 MiB", 0x08);
    print_centered(12, "GDT, IDT, PIC, PIT, PS/2, VGA, COM1", 0x08);
    print_centered(14, "not affiliated with Apple Inc.", 0x08);
    print_centered(17, "press any key to go home", 0x0B);
    for (;;) {
        ui_maybe_refresh();
        if (ui_getchar() >= 0)
            break;
        hlt();
    }
}

static void notes_app(void)
{
    static char notes[1536];
    static int notes_len;
    static int loaded;
    int fs_ok;

    if (!loaded) {
        loaded = 1;
        fs_ok = (fs_mount() == 0);
        if (fs_ok) {
            int n = fs_read_file("notes.txt", notes, sizeof(notes) - 1);
            notes_len = (n > 0) ? n : 0;
        } else {
            notes_len = 0;
        }
    } else {
        fs_ok = (fs_mount() == 0);
    }

    console_set_theme(0x07);
    console_clear();
    console_puts("\n Notes");
    console_puts("\n ------\n");
    if (notes_len)
        console_puts(notes);
    else
        console_puts(" (no notes yet)\n");
    if (!fs_ok)
        console_puts(" (no ATA disk - notes kept in memory only)\n");
    console_puts("\nType a note; an empty line saves and goes home.\n\n> ");

    char line[80];
    for (;;) {
        int len = shell_readline(line, sizeof(line));
        if (len == 0)
            break;
        if (notes_len + len + 1 < (int)sizeof(notes)) {
            for (int i = 0; i < len; i++)
                notes[notes_len++] = line[i];
            notes[notes_len++] = '\n';
        }
        console_puts("> ");
    }

    if (fs_ok) {
        if (fs_write_file("notes.txt", notes, (uint32_t)notes_len) == 0)
            console_puts("\nNotes saved to disk.\n");
        else
            console_puts("\nSave failed.\n");
    }
}

static void calc_app(void)
{
    console_set_theme(0x07);
    console_clear();
    console_puts("\n Calc\n -----\n");

    char line[64];
    for (;;) {
        console_puts("\ncalc> ");
        int len = shell_readline(line, sizeof(line));
        if (len == 0)
            break;

        long a = 0, b = 0;
        int i = 0, neg = 1;
        while (line[i] == ' ')
            i++;
        if (line[i] == '-') {
            neg = -1;
            i++;
        }
        int got_a = 0;
        while (line[i] >= '0' && line[i] <= '9') {
            a = a * 10 + (line[i] - '0');
            got_a = 1;
            i++;
        }
        a *= neg;
        while (line[i] == ' ')
            i++;
        char op = line[i];
        if (!got_a || (op != '+' && op != '-' && op != '*' && op != '/')) {
            console_puts("  usage: <num> <+ - * /> <num>\n");
            continue;
        }
        i++;
        while (line[i] == ' ')
            i++;
        neg = 1;
        if (line[i] == '-') {
            neg = -1;
            i++;
        }
        int got_b = 0;
        while (line[i] >= '0' && line[i] <= '9') {
            b = b * 10 + (line[i] - '0');
            got_b = 1;
            i++;
        }
        b *= neg;

        if (!got_b) {
            console_puts("  usage: <num> <+ - * /> <num>\n");
            continue;
        }

        char out[32];
        long res;
        const char *err = 0;
        switch (op) {
        case '+': res = a + b; break;
        case '-': res = a - b; break;
        case '*': res = a * b; break;
        default:
            if (b == 0)
                err = "  error: division by zero\n";
            else
                res = a / b;
            break;
        }
        if (err) {
            console_puts(err);
            continue;
        }
        int p = 0;
        if (res < 0) {
            out[p++] = '-';
            res = -res;
        }
        if (res == 0) {
            out[p++] = '0';
        } else {
            char tmp[12];
            int n = 0;
            while (res) {
                tmp[n++] = (char)('0' + res % 10);
                res /= 10;
            }
            while (n--)
                out[p++] = tmp[n];
        }
        out[p] = '\0';
        console_puts("  = ");
        console_puts(out);
        console_puts("\n");
    }
}

static void cc_tile(int row, int col, const char *name, int on, uint8_t on_color)
{
    uint8_t attr = on ? (uint8_t)((on_color << 4) | 0x0F) : 0x87;
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 24; c++)
            console_cell(row + r, col + c, ' ', attr);
    for (int i = 0; name[i]; i++)
        console_cell(row + 1, col + 2 + i, name[i], attr);
    const char *st = on ? "ON" : "OFF";
    for (int i = 0; st[i]; i++)
        console_cell(row + 1, col + 18 + i, st[i], attr);
}

static void control_center(void)
{
    static const struct { int row, col; const char *name; uint8_t color; int *flag; } tiles[4] = {
        { 5, 12, "Airplane",  0x0E, &cc_airplane },
        { 5, 42, "Wi-Fi",     0x0B, &cc_wifi },
        { 9, 12, "Bluetooth", 0x0B, &cc_bt },
        { 9, 42, "Flashlight", 0x0F, &cc_flash },
    };

    console_fill(3, 8, 21, 71, 0x87);
    print_centered(4, "Control Center", 0x0F);

    for (int i = 0; i < 4; i++)
        cc_tile(tiles[i].row, tiles[i].col, tiles[i].name,
                *tiles[i].flag, tiles[i].color);

    console_cell(13, 14, 'B', 0x0F);
    console_cell(13, 15, ':', 0x0F);
    console_cell(13, 18, '-', 0x0F);
    console_cell(13, 59, '+', 0x0F);
    console_cell(13, 21, '0' + cc_brightness / 10, 0x0F);
    console_cell(13, 22, '0' + cc_brightness % 10, 0x0F);
    for (int i = 0; i < 10; i++)
        console_cell(13, 25 + i * 3, 0xDB, i < cc_brightness ? 0x0F : 0x08);

    console_cell(16, 12, 0x10, 0x0B);
    print_centered(16, "AquaTunes - OLED Dreams", 0x0F);
    console_cell(16, 65, 0x11, 0x0B);

    print_centered(20, "1-4 toggles  -/+ brightness  c/Esc close", 0x08);

    uint32_t last = (uint32_t)-1;
    for (;;) {
        ui_maybe_refresh();

        uint32_t up = timer_seconds();
        if (up != last) {
            last = up;
            int prog = (int)(up % 180) * 36 / 180;
            for (int i = 0; i < 36; i++)
                console_cell(17, 22 + i, i < prog ? 0xDB : 0xB0,
                             i < prog ? 0x0B : 0x08);
        }

        int c = ui_getchar();
        if (c < 0) {
            hlt();
            continue;
        }
        if (c == 27 || c == 'c' || c == 'C' || c == 'q')
            break;
        if (c >= '1' && c <= '4') {
            *tiles[c - '1'].flag = !*tiles[c - '1'].flag;
            cc_tile(tiles[c - '1'].row, tiles[c - '1'].col,
                    tiles[c - '1'].name, *tiles[c - '1'].flag,
                    tiles[c - '1'].color);
        } else if (c == '-' && cc_brightness > 1) {
            cc_brightness--;
        } else if (c == '+' && cc_brightness < 10) {
            cc_brightness++;
        }
        if (c == '-' || c == '+') {
            console_cell(13, 21, '0' + cc_brightness / 10, 0x0F);
            console_cell(13, 22, '0' + cc_brightness % 10, 0x0F);
            for (int i = 0; i < 10; i++)
                console_cell(13, 25 + i * 3, 0xDB,
                             i < cc_brightness ? 0x0F : 0x08);
        }
    }
    g_screen_dirty = 1;
}

static void face_id_anim(void)
{
    uint32_t start = timer_ticks();
    uint32_t last = 0;
    int phase = 0;

    console_set_theme(0x07);
    console_fill(1, 0, 24, 79, 0x07);

    for (int c = 0; c < 8; c++) {
        console_cell(7, 36 + c, 0xDB, 0x0B);
        console_cell(14, 36 + c, 0xDB, 0x0B);
    }
    for (int r = 8; r < 14; r++) {
        console_cell(r, 36, 0xDB, 0x0B);
        console_cell(r, 43, 0xDB, 0x0B);
    }
    console_cell(9, 38, '^', 0x0B);
    console_cell(9, 41, '^', 0x0B);
    console_cell(11, 39, '-', 0x0B);
    console_cell(11, 40, '-', 0x0B);
    print_centered(17, "Face ID", 0x0F);

    while (timer_ticks() - start < 100) {
        uint32_t now = timer_ticks();
        if (now != last) {
            last = now;
            if (now % 10 == 0) {
                phase = (phase + 1) % 4;
                char dots[4];
                for (int i = 0; i < 3; i++)
                    dots[i] = (i < phase) ? '.' : ' ';
                dots[3] = '\0';
                char line[12] = "Face ID";
                for (int i = 0; i < 3; i++)
                    line[7 + i] = dots[i];
                line[10] = '\0';
                console_fill(17, 20, 17, 59, 0x07);
                print_centered(17, line, 0x0F);
            }
        }
        hlt();
    }
}

static void lock_screen(void)
{
    console_set_theme(0x07);
    console_fill(1, 0, 24, 79, 0x07);

    if (g_serial_console) {
        console_puts("\nAquaOS locked (serial console mode)."
                     " Press Enter to unlock.\n");
    }

    print_centered(4, "AquaOS", 0x0F);
    print_centered(5, "Pro OLED", 0x08);

    rtc_time_t t;
    char last[6] = "";
    for (;;) {
        if (rtc_time(&t) == 0) {
            char now[6];
            now[0] = '0' + t.hour / 10;
            now[1] = '0' + t.hour % 10;
            now[2] = ':';
            now[3] = '0' + t.minute / 10;
            now[4] = '0' + t.minute % 10;
            now[5] = '\0';
            if (strcmp(now, last) != 0) {
                for (int k = 0; k < 6; k++)
                    last[k] = now[k];
                console_fill(9, 20, 10, 59, 0x07);
                print_centered(9, now, 0x0F);
            }
        }
        ui_maybe_refresh();
        if (ui_getchar() >= 0)
            break;
        hlt();
    }

    face_id_anim();
}

void ui_run(const bootinfo_t *bi)
{
    g_bootinfo = bi;
    lock_screen();
    draw_home();

    for (;;) {
        ui_maybe_refresh();
        int c = ui_getchar();
        if (c < 0) {
            hlt();
            continue;
        }
        if (c >= '1' && c <= '8') {
            switch (c) {
            case '1': phone_app(); break;
            case '2': messages_app(); break;
            case '3': terminal_app(); break;
            case '4': notes_app(); break;
            case '5': clock_app(); break;
            case '6': calc_app(); break;
            case '7': settings_app(); break;
            case '8': about_app(); break;
            }
            draw_home();
            continue;
        }
        if (c == 'c' || c == 'C') {
            control_center();
            draw_home();
        }
    }
}
