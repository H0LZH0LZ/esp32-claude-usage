#!/usr/bin/env python3
"""Erzeugt die Bilder in docs/img/ aus dem echten Zeichencode (src/usage), mit erfundenen Werten.

  pip install pillow
  python3 tools/make_images.py
"""
import os
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs/img"
W, H = 320, 170
# Name: Beispiel, Sprache, übrig, Info, Abfrage (0 aus, 3 Token abgelaufen, 5 Pause)
SHOTS = {
    "anzeige": (0, 0, 0, 0, 0),
    "fast-voll": (1, 0, 0, 0, 0),
    "limit": (2, 0, 0, 0, 0),
    "alt": (3, 0, 0, 0, 0),
    "uebrig": (0, 0, 1, 0, 0),
    "warten": (4, 0, 0, 0, 0),
    "setup": (5, 0, 0, 0, 0),
    "token": (4, 0, 0, 0, 3),
    "info": (0, 0, 0, 1, 0),
    "display-en": (0, 1, 0, 0, 0),
    "remaining-en": (0, 1, 1, 0, 0),
    "setup-en": (5, 1, 0, 0, 0),
    "almost-full-en": (1, 1, 0, 0, 0),
    "limit-en": (2, 1, 0, 0, 0),
    "old-en": (3, 1, 0, 0, 0),
}


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        exe = f"{tmp}/preview"
        sources = sorted(map(str, (ROOT / "src/usage").glob("*.cpp")))
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-O2", "-o", exe, str(ROOT / "tests/preview.cpp"), *sources], check=True)
        film = []
        for name, args in SHOTS.items():
            data = subprocess.run([exe, *map(str, args)], capture_output=True, check=True).stdout
            img = Image.frombytes("RGB", (W, H), data[len(b"P6 320 170 255\n"):])
            img.resize((W * 2, H * 2), Image.NEAREST).save(OUT / f"{name}.png", optimize=True)
            if name in ("anzeige", "fast-voll", "limit", "alt", "uebrig"):
                film.append(img)
        film = [f.quantize(64, dither=Image.Dither.NONE) for f in film]
        film[0].save(OUT / "claude-usage.gif", save_all=True, append_images=film[1:], duration=1800, loop=0)
    for p in sorted(OUT.iterdir()):
        print(f"{p.name}: {p.stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
