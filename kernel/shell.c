#include "aquaos.h"

#define LINE_MAX 128

static const char *banner =
    "\n"
    "  Terminal\n"
    "  --------\n"
    "  AquaOS 0.1.0 (i386) - type `help` for commands, `home` to exit.\n\n";

static void print_uptime(void)
{
    char b[11];
    uint32_t up = timer_seconds();
    u32_to_dec(up, b);
    console_puts("up ");
    console_puts(b);
    console_puts("s (");
    u32_to_dec(up / 3600, b);
    console_puts(b);
    console_puts("h ");
    u32_to_dec((up / 60) % 60, b);
    console_puts(b);
    console_puts("m ");
    u32_to_dec(up % 60, b);
    console_puts(b);
    console_puts("s)\n");
}

static void cmd_help(void)
{
    console_puts(
        "  help      list commands\n"
        "  echo      print text\n"
        "  clear     clear the screen\n"
        "  uname     kernel name and version\n"
        "  uptime    time since boot\n"
        "  time      wall-clock time (RTC)\n"
        "  meminfo   memory reported by the BIOS\n"
        "  disk      ATA disk and AquaFS status\n"
        "  about     about this system\n"
        "  home      return to the home screen\n"
        "  reboot    restart the machine\n"
        "  halt      stop the CPU\n");
}

static int read_word(const char **p, char *out, int max)
{
    const char *s = *p;
    int n = 0;
    while (*s == ' ')
        s++;
    while (*s && *s != ' ' && n < max - 1)
        out[n++] = *s++;
    out[n] = '\0';
    *p = s;
    return n;
}

static int execute(char *line)
{
    char cmd[32];
    const char *args = line;

    if (!read_word(&args, cmd, sizeof(cmd)))
        return 0;

    if (strcmp(cmd, "help") == 0) {
        cmd_help();
    } else if (strcmp(cmd, "echo") == 0) {
        while (*args == ' ')
            args++;
        console_puts(args);
        console_putc('\n');
    } else if (strcmp(cmd, "clear") == 0) {
        console_clear();
    } else if (strcmp(cmd, "uname") == 0) {
        console_puts("AquaOS 0.1.0 i386\n");
    } else if (strcmp(cmd, "uptime") == 0) {
        print_uptime();
    } else if (strcmp(cmd, "time") == 0) {
        rtc_time_t t;
        if (rtc_time(&t) == 0) {
            console_puts("RTC time: ");
            console_putc((char)('0' + t.hour / 10));
            console_putc((char)('0' + t.hour % 10));
            console_putc(':');
            console_putc((char)('0' + t.minute / 10));
            console_putc((char)('0' + t.minute % 10));
            console_putc(':');
            console_putc((char)('0' + t.second / 10));
            console_putc((char)('0' + t.second % 10));
            console_putc('\n');
        } else {
            console_puts("RTC busy, try again\n");
        }
    } else if (strcmp(cmd, "meminfo") == 0) {
        char b[11];
        console_puts("BIOS-reported memory: ");
        u32_to_dec(g_bootinfo->mem_kb / 1024, b);
        console_puts(b);
        console_puts(" MiB\n");
    } else if (strcmp(cmd, "disk") == 0) {
        char b[11];
        if (ata_available()) {
            console_puts("ATA disk: present, ");
            u32_to_dec(ata_sectors() / 2048, b);
            console_puts(b);
            console_puts(" MiB, AquaFS zone at LBA 144\n");
        } else {
            console_puts("no ATA disk detected (notes will not persist)\n");
        }
    } else if (strcmp(cmd, "about") == 0) {
        console_puts("AquaOS 0.1.0 (i386)\n");
        console_puts("A from-scratch hobby kernel with an iPhone Pro OLED-inspired UI.\n");
        console_puts("Not affiliated with Apple Inc.\n");
    } else if (strcmp(cmd, "home") == 0 || strcmp(cmd, "exit") == 0) {
        console_clear();
        return 1;
    } else if (strcmp(cmd, "reboot") == 0) {
        console_puts("rebooting...\n");
        outb(0x64, 0xFE);
        for (;;)
            hlt();
    } else if (strcmp(cmd, "halt") == 0) {
        console_puts("It is now safe to turn off your computer.\n");
        cli();
        for (;;)
            hlt();
    } else {
        console_puts("unknown command: ");
        console_puts(cmd);
        console_puts(" (try `help`)\n");
    }
    return 0;
}

int shell_readline(char *buf, int max)
{
    int len = 0;

    for (;;) {
        ui_maybe_refresh();
        int c = ui_getchar();
        if (c < 0) {
            hlt();
            continue;
        }
        if (c == '\n' || c == '\r') {
            console_putc('\n');
            break;
        }
        if (c == '\b') {
            if (len > 0) {
                len--;
                console_putc('\b');
            }
            continue;
        }
        if (c == '\t')
            continue;
        if (c >= 32 && c < 127 && len < max - 1) {
            buf[len++] = (char)c;
            console_putc((char)c);
        }
    }
    buf[len] = '\0';
    return len;
}

void terminal_app(void)
{
    char line[LINE_MAX];
    int done = 0;

    console_set_theme(0x07);
    console_clear();
    console_puts(banner);

    while (!done) {
        console_puts("user@aquaos ~ % ");
        shell_readline(line, sizeof(line));
        done = execute(line);
    }
}
