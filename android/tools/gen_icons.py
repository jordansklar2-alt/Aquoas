#!/usr/bin/env python3
"""Generate flat Windows-Phone-style launcher icons (pure stdlib, no PIL).

Draws a solid accent tile with a white aqua "wave" glyph, then writes
PNGs at every launcher density into android/res/mipmap-*.
"""
import struct, zlib, os, math

ROOT = os.path.join(os.path.dirname(__file__), "..", "res")

ACCENT = (27, 161, 226, 255)   # WP blue #1ba1e2
BG     = (0, 0, 0, 255)
WHITE  = (255, 255, 255, 255)


def write_png(path, size, px):
    """px: list of rows, each row list of (r,g,b,a)."""
    raw = b""
    for row in px:
        raw += b"\x00" + b"".join(struct.pack("4B", *p) for p in row)

    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def render(size):
    px = [[BG for _ in range(size)] for _ in range(size)]
    # flat accent square inset like a WP tile
    m = max(1, size // 16)                # small margin
    for y in range(m, size - m):
        for x in range(m, size - m):
            px[y][x] = ACCENT
    # white wave: two stacked sine bands, centered
    cx, cy = size / 2, size / 2
    amp = size * 0.10
    for y in range(size):
        for x in range(size):
            dx = (x - cx) / size
            for phase in (0.0, math.pi * 0.9):
                yline = cy + math.sin(dx * math.pi * 3 + phase) * amp + (size * 0.06 if phase else -size * 0.02)
                if abs(y - yline) < max(1.2, size * 0.022):
                    px[y][x] = WHITE
    return px


DENSITIES = {
    "mipmap-mdpi": 48,
    "mipmap-hdpi": 72,
    "mipmap-xhdpi": 96,
    "mipmap-xxhdpi": 144,
    "mipmap-xxxhdpi": 192,
}

for d, s in DENSITIES.items():
    out = os.path.join(ROOT, d, "ic_launcher.png")
    write_png(out, s, render(s))
    print("wrote", out, s, "px")
