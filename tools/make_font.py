#!/usr/bin/env python3
"""Erzeugt src/usage/fonts.h aus der Schrift Raleway (SIL OFL, tools/fonts/), wie auf den Webseiten.

  pip install pillow
  python3 tools/make_font.py

Nur nötig, wenn sich Größen oder Zeichenvorrat ändern; das Ergebnis liegt im Repository.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
TEXT = [chr(c) for c in range(32, 127)] + list("°·ÄÖÜßäöüéèàçñ–—‘’“”„…")
SETS = [  # Name, Gewicht, Größe, Zeichen – Raleway mit Versalziffern (lnum), wie auf den Webseiten
    ("FONT_S", 500, 14, TEXT),
    ("FONT_M", 600, 18, TEXT),
    ("FONT_L", 700, 22, TEXT),
    ("FONT_BIG", 700, 34, list("0123456789%–-")),
]
FEAT = ["lnum"]


def build(name, weight, size, chars):
    font = ImageFont.truetype(str(ROOT / "tools/fonts/Raleway.ttf"), size)
    font.set_variation_by_axes([weight])
    ascent, descent = font.getmetrics()
    glyphs, bits = [], bytearray()
    for ch in sorted(set(chars)):
        x0, y0, x1, y1 = font.getbbox(ch, features=FEAT)
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        img = Image.new("L", (w or 1, h or 1))
        ImageDraw.Draw(img).text((-x0, -y0), ch, 255, font=font, features=FEAT)
        ink = img.getbbox() or (0, 0, 0, 0)          # leeren Rand nicht mitspeichern
        img = img.crop(ink)
        x0, y0, w, h = x0 + ink[0], y0 + ink[1], ink[2] - ink[0], ink[3] - ink[1]
        px = img.load()
        glyphs.append((ord(ch), w, h, x0, y0, round(font.getlength(ch, features=FEAT)), len(bits)))
        for y in range(h):
            for x in range(0, w, 2):
                a = (px[x, y] + 8) // 17
                b = (px[x + 1, y] + 8) // 17 if x + 1 < w else 0
                bits.append(a << 4 | b)
    rows = "\n".join("  " + ",".join(map(str, bits[i:i + 40])) + "," for i in range(0, len(bits), 40))
    table = "\n".join("  {%d,%d,%d,%d,%d,%d,%d}," % g for g in glyphs)
    print(f"{name}: {len(glyphs)} Zeichen, {len(bits)} Bytes")
    return (f"static const uint8_t {name}_BITS[] = {{\n{rows}\n}};\nstatic const Glyph {name}_GLYPHS[] = {{\n{table}\n}};\n"
            f"static const Font {name} = {{{name}_GLYPHS, {len(glyphs)}, {ascent + descent}, {ascent}, {name}_BITS}};\n")


out = ("// ERZEUGT von tools/make_font.py, nicht von Hand ändern.\n"
       "// Schrift: Raleway, Copyright 2010 The Raleway Project Authors, SIL Open Font License 1.1 (tools/fonts/Raleway-OFL.txt)\n"
       '#pragma once\n#include "canvas.h"\n\nnamespace cu {\n\n' + "\n".join(build(*s) for s in SETS) + "\n}  // namespace cu\n")
(ROOT / "src/usage/fonts.h").write_text(out, encoding="utf-8")
