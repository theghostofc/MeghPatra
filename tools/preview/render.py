#!/usr/bin/env python3
"""Render a Waveshare UART e-paper command stream to a PNG (approximation).

Usage: render.py input.bin output.png

Decodes the frames wepdl sends (A5 <len> <cmd> <payload> CC 33 C3 3C <xor>) and
draws them with Pillow. The built-in display font is approximated with a
monospace TTF at the same cell size (16x32, 24x48, 32x64), and text is drawn
with a transparent background.
"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

GRAY = {0: 0, 1: 0x55, 2: 0xAA, 3: 0xFF}          # BLACK, DARK, LIGHT, WHITE
CELL = {1: (16, 32), 2: (24, 48), 3: (32, 64)}    # SIZE32 / SIZE48 / SIZE64
FONT_CANDIDATES = [
    "/System/Library/Fonts/Menlo.ttc",
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "C:/Windows/Fonts/consola.ttf",
]


def load_font(cell_w):
    size = int(cell_w / 0.6)                       # monospace advance is ~0.6 em
    for path in FONT_CANDIDATES:
        if Path(path).exists():
            return ImageFont.truetype(path, size)
    return ImageFont.load_default(size)


def frames(data):
    i = 0
    while i + 9 <= len(data):
        if data[i] != 0xA5:
            i += 1
            continue
        n = (data[i + 1] << 8) | data[i + 2]
        f = data[i:i + n]
        if len(f) < n or f[n - 5:n - 1] != b"\xCC\x33\xC3\x3C":
            raise ValueError(f"bad frame at byte {i}")
        x = 0
        for b in f[:n - 1]:
            x ^= b
        if x != f[n - 1]:
            raise ValueError(f"bad checksum at byte {i}")
        yield f[3], f[4:n - 5]
        i += n


def u16(p, k):
    return (p[2 * k] << 8) | p[2 * k + 1]


def s16(p, k):
    v = u16(p, k)
    return v - 0x10000 if v & 0x8000 else v


def render(data):
    img = Image.new("L", (800, 600), 255)
    d = ImageDraw.Draw(img)
    fg, bg, font_size = 0, 255, 1
    fonts = {}
    for cmd, p in frames(data):
        if cmd == 0x10:                                   # set colour
            fg, bg = GRAY[p[0]], GRAY[p[1]]
        elif cmd == 0x1E:                                 # English font size
            font_size = p[0]
        elif cmd == 0x2E:                                 # clear screen
            d.rectangle([0, 0, 799, 599], fill=bg)
        elif cmd == 0x20:                                 # pixel
            d.point((s16(p, 0), s16(p, 1)), fill=fg)
        elif cmd == 0x22:                                 # line
            d.line([s16(p, 0), s16(p, 1), s16(p, 2), s16(p, 3)], fill=fg, width=1)
        elif cmd in (0x24, 0x25):                         # rectangle fill / outline
            x0, y0, x1, y1 = (s16(p, k) for k in range(4))
            box = [min(x0, x1), min(y0, y1), max(x0, x1), max(y0, y1)]
            d.rectangle(box, fill=fg if cmd == 0x24 else None, outline=fg)
        elif cmd in (0x26, 0x27):                         # circle outline / fill
            x, y, r = (s16(p, k) for k in range(3))
            d.ellipse([x - r, y - r, x + r, y + r], fill=fg if cmd == 0x27 else None, outline=fg)
        elif cmd in (0x28, 0x29):                         # triangle outline / fill
            pts = [(s16(p, 2 * k), s16(p, 2 * k + 1)) for k in range(3)]
            d.polygon(pts, fill=fg if cmd == 0x29 else None, outline=fg)
        elif cmd == 0x30:                                 # text
            x, y = s16(p, 0), s16(p, 1)
            s = bytes(p[4:]).split(b"\0")[0].decode("latin-1")
            cw, ch = CELL.get(font_size, (16, 32))
            font = fonts.setdefault(cw, load_font(cw))
            top = font.getbbox("Hg")
            d.text((x, y + (ch - (top[3] - top[1])) // 2 - top[1]), s, fill=fg, font=font)
        # 0x07 memory, 0x08 sleep, 0x0A update, 0x0D rotate: nothing to draw
    return img


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    render(Path(sys.argv[1]).read_bytes()).save(sys.argv[2])
    print("wrote", sys.argv[2])
