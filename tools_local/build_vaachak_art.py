#!/usr/bin/env python3
"""Regenerate Vaachak's built-in 1-bit artwork headers.

Draws the splash card, the sleep card and the Home hero picture (an open
book) and writes them as the C arrays in src/hellosticky/. All art is
original line drawing; the only font is Bitter (SIL OFL), already shipped
in assets_local/reader-fonts.

    python3 tools_local/build_vaachak_art.py [--preview DIR]
"""

import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONTS = ROOT / "assets_local/reader-fonts/sd-card/fonts/Bitter"
HEADERS = ROOT / "src/hellosticky"
INK, PAPER = 0, 1


def font(size, bold=True):
    name = "bitter-Bold.ttf" if bold else "bitter-Regular.ttf"
    return ImageFont.truetype(str(FONTS / name), size)


def canvas(w, h):
    im = Image.new("1", (w, h), PAPER)
    return im, ImageDraw.Draw(im)


def star(d, cx, cy, r, filled=True):
    pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5
        rr = r if i % 2 == 0 else r * 0.45
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    d.polygon(pts, fill=INK if filled else None, outline=INK)


def moon(d, cx, cy, r):
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=INK)
    o = r * 0.55
    d.ellipse((cx - r + o, cy - r - o * 0.35, cx + r + o, cy + r - o * 0.35), fill=PAPER)


def leaf(d, cx, cy, r):
    """A small leaf: Vaachak's corner and divider motif."""
    d.chord((cx - r, cy - r / 2, cx + r, cy + r * 1.2), 200, 340, fill=INK)
    d.chord((cx - r, cy - r * 1.2, cx + r, cy + r / 2), 20, 160, fill=INK)


def open_book(d, cx, cy, w, h, lines=True, width=3):
    """An open book seen from the front, spine at cx."""
    top, bottom = cy - h / 2, cy + h / 2
    half = w / 2
    for side in (-1, 1):
        outer = cx + side * half
        # page block: gently curved top edge, flat bottom
        pts = []
        steps = 24
        for i in range(steps + 1):
            t = i / steps
            x = cx + side * half * t
            y = top + h * 0.10 * math.sin(math.pi * t) * -1 + h * 0.08 * t
            pts.append((x, y))
        pts += [(outer, bottom - h * 0.06), (cx, bottom)]
        d.polygon(pts, fill=PAPER, outline=INK, width=width)
        if lines:
            for k in range(1, 6):
                yy = top + h * (0.18 + k * 0.12)
                x0 = cx + side * half * 0.16
                x1 = cx + side * half * 0.84
                d.line((x0, yy + h * 0.02, x1, yy + h * 0.06 * (1 if side > 0 else 1)), fill=INK, width=max(1, width - 1))
    # cover edge under the pages
    d.line((cx - half - 4, bottom - h * 0.04, cx, bottom + 6), fill=INK, width=width)
    d.line((cx, bottom + 6, cx + half + 4, bottom - h * 0.04), fill=INK, width=width)
    d.line((cx, top + h * 0.02, cx, bottom), fill=INK, width=width)


def frame(d, w, h):
    d.rounded_rectangle((3, 3, w - 4, h - 4), radius=14, outline=INK, width=3)
    d.rounded_rectangle((10, 10, w - 11, h - 11), radius=9, outline=INK, width=1)
    for x, y in ((18, 18), (w - 19, 18), (18, h - 19), (w - 19, h - 19)):
        leaf(d, x, y, 5)


def centered(d, text, y, f, w):
    box = d.textbbox((0, 0), text, font=f)
    d.text(((w - (box[2] - box[0])) / 2 - box[0], y), text, font=f, fill=INK)


def splash():
    w, h = 320, 192
    im, d = canvas(w, h)
    frame(d, w, h)
    open_book(d, w / 2, 62, 112, 62)
    star(d, w / 2 - 82, 44, 7)
    star(d, w / 2 + 82, 44, 7)
    centered(d, "Vaachak", 104, font(34), w)
    centered(d, "Read  ·  Learn  ·  Play", 150, font(15, bold=False), w)
    return im


def sleep():
    w, h = 320, 192
    im, d = canvas(w, h)
    frame(d, w, h)
    moon(d, w / 2 - 6, 58, 30)
    for x, y, r in ((w / 2 - 70, 38, 6), (w / 2 + 52, 30, 5), (w / 2 + 78, 70, 7), (w / 2 - 92, 82, 4), (w / 2 + 30, 92, 4)):
        star(d, x, y, r)
    centered(d, "Vaachak is resting", 104, font(24), w)
    centered(d, "Press Power to wake", 146, font(15, bold=False), w)
    return im


def hero():
    w, h = 120, 120
    im, d = canvas(w, h)
    open_book(d, w / 2, 66, 104, 64)
    # ribbon bookmark from the spine
    d.polygon(((w / 2 + 6, 40), (w / 2 + 16, 40), (w / 2 + 16, 104), (w / 2 + 11, 97), (w / 2 + 6, 104)), fill=INK)
    star(d, 22, 18, 8)
    star(d, 98, 14, 5)
    star(d, 104, 32, 4)
    return im


def pack(im):
    w, h = im.size
    rb = (w + 7) // 8
    out = bytearray(rb * h)
    px = im.load()
    for y in range(h):
        for x in range(w):
            if px[x, y] == INK:
                out[y * rb + x // 8] |= 0x80 >> (x % 8)
    return bytes(out)


def array_text(name, data, per_line):
    rows = []
    for i in range(0, len(data), per_line):
        rows.append("  " + ", ".join(f"0x{b:02X}" for b in data[i : i + per_line]) + ",")
    return f"constexpr uint8_t {name}[{len(data)}] = {{\n" + "\n".join(rows) + "\n};\n"


def write_screen(path, prefix, im):
    w, h = im.size
    data = pack(im)
    text = (
        "#pragma once\n#include <cstdint>\n\n"
        "// Generated by tools_local/build_vaachak_art.py; do not edit by hand.\n"
        "namespace hellosticky {\n"
        f"constexpr int {prefix}_W = {w};\nconstexpr int {prefix}_H = {h};\n"
        + array_text(prefix, data, 16)
        + "}  // namespace hellosticky\n"
    )
    path.write_text(text)


def write_hero(path, im):
    src = path.read_text()
    start = src.index("// ---------- 1-bit")
    end = src.index("};", src.index("kHkReadBitmap[")) + 3
    data = pack(im)
    block = (
        "// ---------- 1-bit Open Book Picture (120x120) ----------\n"
        "// Generated by tools_local/build_vaachak_art.py.\n"
        "constexpr int kHkReadW = 120;\nconstexpr int kHkReadH = 120;\n" + array_text("kHkReadBitmap", data, 15)
    )
    path.write_text(src[:start] + block + src[end:])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--preview", type=Path)
    args = ap.parse_args()
    arts = {"splash": splash(), "sleep": sleep(), "hero": hero()}
    if args.preview:
        args.preview.mkdir(parents=True, exist_ok=True)
        for k, im in arts.items():
            im.resize((im.width * 2, im.height * 2)).save(args.preview / f"{k}.png")
        return
    write_screen(HEADERS / "hk_screen_splash.h", "kSplashArt", arts["splash"])
    write_screen(HEADERS / "hk_screen_sleep.h", "kSleepArt", arts["sleep"])
    write_hero(HEADERS / "hk_home_bento.h", arts["hero"])


if __name__ == "__main__":
    main()
