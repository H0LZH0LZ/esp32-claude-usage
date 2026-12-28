#!/usr/bin/env python3
"""Baut aus web/ alles, was der Browser bekommt:

  gen_pages.py device                  src/webpage.h: Einstellungsseite (gzip), Schrift und Skripte aus pc/ für die Firmware
  gen_pages.py site <ordner> <wasm>    Projektseite und Demo; usage.js enthält die Anzeige als WebAssembly

Den ersten Aufruf macht PlatformIO selbst (tools/pio_page.py), den zweiten tools/build_web.sh.
"""
import base64
import gzip
import hashlib
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NOTE = "ERZEUGT von tools/gen_pages.py, nicht von Hand ändern."
DEMO = '''<div class="demo"><span data-i="demo"><b>Demo:</b> Das ist die Seite, die dein Board ausliefert. Das Display läuft mit dem Code der Firmware, alle Werte sind erfunden.</span>
<label for="sceneSel" data-i="scene">Beispiel</label><select id="sceneSel"></select></div>'''


def read(p):
    return (ROOT / p).read_text(encoding="utf-8")


def c_array(name, data):
    rows = (",".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32))
    return f"static const uint8_t {name}[] PROGMEM = {{\n" + ",\n".join(rows) + f"\n}};\nstatic const size_t {name}_LEN = {len(data)};\n"


def device():
    page = read("web/index.html")
    for mark in ("<script>/*VIEW*/</script>\n", "<script>/*MOCK*/</script>\n"):
        assert mark in page
        page = page.replace(mark, "")
    page = re.sub(r"<!--.*?-->\n?", "", page, flags=re.S)
    gz = gzip.compress(page.encode(), 9, mtime=0)
    out = (f"// {NOTE}\n// Quelle: web/index.html; Schrift Raleway, SIL Open Font License (web/font-OFL.txt)\n"
           "#pragma once\n#include <Arduino.h>\n\n" + c_array("PAGE_GZ", gz) + c_array("FONT_WOFF2", (ROOT / "web/font.woff2").read_bytes()))
    # Skripte für den PC, als Text mit Endnull; @@BOARD@@ ersetzt das Board beim Ausliefern durch seine Adresse
    for name, src in (("PC_STATUSLINE_SH", "pc/statusline.sh"), ("PC_STATUSLINE_PS1", "pc/statusline.ps1"),
                      ("PC_INSTALL_SH", "pc/install.sh"), ("PC_INSTALL_PS1", "pc/install.ps1")):
        out += c_array(name, (ROOT / src).read_bytes().replace(b"\r\n", b"\n") + b"\0")
    target = ROOT / "src/webpage.h"
    if not target.exists() or target.read_text(encoding="utf-8") != out:      # sonst baut PlatformIO unnötig neu
        target.write_text(out, encoding="utf-8")
    print(f"Einstellungsseite: {len(page.encode())} Bytes, komprimiert {len(gz)}")


def site(out, wasm):
    out = Path(out)
    (out / "demo").mkdir(parents=True, exist_ok=True)
    view = f"/* {NOTE} */\nwindow.USAGE_WASM='{base64.b64encode(Path(wasm).read_bytes()).decode()}';\n" + read("web/usage-view.js")
    (out / "usage.js").write_text(view, encoding="utf-8")
    # Versionskennung, damit Browser nach einer Änderung nicht die alte Datei benutzen
    tag = hashlib.sha256(view.encode()).hexdigest()[:8]
    (out / "index.html").write_text(read("web/project.html").replace("usage.js", f"usage.js?v={tag}"), encoding="utf-8")
    page = read("web/index.html")
    page = page.replace("<script>/*VIEW*/</script>", f'<script src="../usage.js?v={tag}"></script>')
    page = page.replace("/*MOCK*/", read("web/mock-api.js")).replace("<!--DEMO-->", DEMO)
    (out / "demo/index.html").write_text(page.replace("<title>Claude-Nutzung</title>", "<title>Claude-Nutzung – Demo</title>").replace("</head>", "<style>\n" + read("web/board.css") + "</style></head>", 1).replace("</body>", "<script src=\"tasten.js\"></script>\n<script>boardKeys.demo('.pcb','#kBoot','#kKey')</script>\n</body>", 1), encoding="utf-8")
    shutil.copy(ROOT / "web/font.woff2", out / "demo/font.woff2")
    shutil.copy(ROOT / "web/tasten.js", out / "demo/tasten.js")   # Tasten am gezeichneten Board, auch für die Projektseite
    shutil.copytree(ROOT / "web/ewt", out / "ewt", dirs_exist_ok=True)
    shutil.copytree(ROOT / "docs/img", out / "img", dirs_exist_ok=True)
    (out / ".nojekyll").touch()


if __name__ == "__main__":
    if sys.argv[1:] == ["device"]:
        device()
    elif len(sys.argv) == 4 and sys.argv[1] == "site":
        site(*sys.argv[2:])
    else:
        sys.exit(__doc__)
