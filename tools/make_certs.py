#!/usr/bin/env python3
"""Erzeugt src/certs.h: Stammzertifikate, mit denen das Board die Verbindung zu api.anthropic.com prüft.

  python3 tools/make_certs.py [Zertifikatsordner]     Standard: /etc/ssl/certs (Debian, Ubuntu)

Mehrere verbreitete Stammzertifikate, damit ein Wechsel der Zertifizierungsstelle des Servers
das Board nicht gleich aussperrt. Nur nötig, wenn sich die Liste ändert; das Ergebnis liegt im Repository.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAMES = ["GTS_Root_R1", "GTS_Root_R3", "GTS_Root_R4", "ISRG_Root_X1", "ISRG_Root_X2", "DigiCert_Global_Root_G2",
         "DigiCert_Global_Root_G3", "Amazon_Root_CA_1", "Starfield_Services_Root_Certificate_Authority_-_G2",
         "USERTrust_RSA_Certification_Authority"]

folder = Path(sys.argv[1] if len(sys.argv) > 1 else "/etc/ssl/certs")
pem = "".join((folder / f"{n}.pem").read_text().strip() + "\n" for n in NAMES)
out = ("// ERZEUGT von tools/make_certs.py, nicht von Hand ändern.\n"
       "// Stammzertifikate aus dem Mozilla-Zertifikatsspeicher: " + ", ".join(NAMES) + "\n"
       "#pragma once\n\nstatic const char ROOT_CERTS[] = R\"PEM(\n" + pem + ")PEM\";\n")
(ROOT / "src/certs.h").write_text(out, encoding="utf-8")
print(f"{len(NAMES)} Zertifikate, {len(pem)} Bytes")
