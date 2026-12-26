# Bauplan: Claude-Nutzungsanzeige (`esp32-claude-usage`)

So sollen Firmware, Projektseite, Demo und READMEs der Nutzungsanzeige gebaut werden, damit sie zu den anderen ESP-Projekten
passt. Die allgemeinen Regeln stehen in [`CLAUDE.md`](CLAUDE.md), hier steht, was speziell für dieses Projekt gilt.

**Muster für alles:** [`esp32-retro-clock`](https://github.com/H0LZH0LZ/esp32-retro-clock) (MIT). Dateien von dort kopieren und
anpassen, nicht neu erfinden.

## Was das Gerät zeigt
- Verbrauch im **5-Stunden-Fenster** und im **7-Tage-Fenster**, jeweils in Prozent, mit Balken und Zeit bis zum Zurücksetzen
- dazu Kontext in Prozent, Modell und geschätzte Kosten der Sitzung, soweit die Daten da sind
- umschaltbar zwischen verbraucht und übrig
- alte Werte deutlich als alt kennzeichnen, abgelaufene Fenster nicht weiter als verbraucht zeigen, fehlende Werte nicht erfinden

## Woher die Daten kommen
Die **Statuszeile von Claude Code** auf dem PC liefert die Werte. Ein kleines Skript schickt sie im Heimnetz an das Board:

`Claude Code → Skript im Ordner pc/ → POST http://claude-usage.local/update → Display`

- **Geändert am 2026-12-26 auf Wunsch des Nutzers:** Das Board kann die Limits auch selbst abfragen, mit einem Token aus der
  Einstellungsseite. Es gilt, was dazu in `CLAUDE.md` steht. Der Weg über den PC bleibt die zweite Möglichkeit, dabei werden nur die angezeigten Werte übertragen.
- Das Skript bremst Claude Code nicht: kurze Wartezeit, und wenn das Board aus ist, passiert einfach nichts.
- Anleitung und Skript für Windows, macOS und Linux. Eine schon vorhandene Statuszeile muss weiter funktionieren.
- Klar dazuschreiben, wann keine Werte kommen, zum Beispiel wenn Claude Code gerade nicht läuft. Aussagen dazu an der offiziellen Doku prüfen.

## Aufbau des Codes

| Pfad | Inhalt |
|---|---|
| `src/usage/` | Auswerten und Zeichnen in einen Bildspeicher mit 320×170 Pixeln, **ohne Arduino, WLAN und LovyanGFX** |
| `src/main.cpp` | Display, Tasten, Uhrzeit |
| `src/net.*`, `src/web.*` | WLAN mit bis zu 8 Netzen, Einstellungsseite, `/update` |
| `src/config.h` | feste Vorgaben und Version, siehe `CLAUDE.md` |
| `emu/` | derselbe Zeichencode als WebAssembly |
| `web/index.html` | Einstellungsseite am Gerät, zugleich Demo |
| `web/project.html` | Projektseite |
| `web/mock-api.js` | nachgebildetes Gerät für die Demo |
| `web/ewt/`, `web/font.woff2` | Installation im Browser und Schrift Raleway, unverändert aus der Retro-Uhr |
| `pc/` | Skript für die Statuszeile |
| `tests/run.sh` | Tests am PC |
| `tools/build_web.sh` | baut alles nach `site/` |
| `.github/workflows/pages.yml` | prüft, baut und veröffentlicht bei jedem Push auf `main` |

Wichtig ist die Trennung in `src/usage/`: Nur wenn der Zeichencode ohne Arduino auskommt, laufen Board, Tests und Demo mit demselben
Code. Zeichnet die erste Fassung noch direkt mit LovyanGFX, das bitte **vor** Demo und Projektseite umstellen.

## Bedienung

| Taste | kurz | lang |
|---|---|---|
| BOOT | verbraucht oder übrig | WLAN-Info, Setup-WLAN öffnen |
| KEY | Helligkeit | frei |

Das ist ein Vorschlag und darf angepasst werden. Setup-WLAN: `Claude-Usage`, Adresse im Heimnetz: `http://claude-usage.local`.

## Einstellungsseite am Gerät
- Live-Bild des Displays, Status, WLAN, Protokoll, Zurücksetzen, wie bei der Retro-Uhr
- verbraucht oder übrig, Helligkeit, Nachtabsenkung, Bild um 180° drehen, Sprache, Zeitzone
- **„PC verbinden“:** Skript und Anleitung mit der Adresse dieses Boards zum Kopieren
- Knopf für Testwerte, am Display deutlich als Beispiel erkennbar

## Projektseite
Adresse: `https://h0lzh0lz.github.io/esp32-claude-usage/`. Aufbau aus `web/project.html` der Retro-Uhr, eigene Akzentfarbe, hell und
dunkel, Deutsch und Englisch. Oben das laufende Display, daneben die Version als Schild. Reihenfolge:

1. **Projekt** und **Links & Dokumente** (ohne Nummer). Kacheln in dieser Reihenfolge: Demo, GitHub, Schnellstart (PDF), „Installieren“ (Im Browser, Arduino IDE, PlatformIO), „Vorbilder und Quellen“. Kein eigener Demo-Knopf an anderer Stelle
2. **1 Überblick:** was angezeigt wird, was nicht
3. **2 Hardware:** T-Display-S3, Pins, welche Versionen nicht passen
4. **3 Installation:** die drei Wege Im Browser, Arduino IDE und PlatformIO, dann WLAN einrichten, dann Token eintragen oder den PC verbinden
5. **4 Bedienung:** Tasten, Einstellungsseite, am Ende „Alle Einstellungen im Überblick“ mit Standardwerten
6. **5 Technik:** Weg der Daten, Schnittstelle `/update` mit Beispiel, Datenschutz
7. **6 Fehlersuche:** keine Daten, alte Werte, `.local` geht nicht, Board nicht gefunden
8. **Herkunft und Lizenzen** (ohne Nummer)

Dazu der Hinweis, dass es ein privates Projekt ist und **nicht von Anthropic** stammt. Kein Claude- oder Anthropic-Logo verwenden,
auch nicht als Symbol der Seite.

## Demo
Unter `/demo/`: die echte Einstellungsseite mit simuliertem Display und den Tasten BOOT und KEY. Es laufen **nur erfundene Werte**,
das steht auch dort. Zum Umschalten: wenig verbraucht, fast voll, Limit erreicht, alte Werte, noch keine Daten, kein WLAN.

## Drei Lademöglichkeiten
1. **Im Browser** über die Projektseite
2. **Arduino IDE:** ein ZIP zum Herunterladen, gebaut von `tools/make_arduino.py` aus der Retro-Uhr (Name, Quellordner und Bibliotheken oben anpassen). GitHub Actions entpackt und übersetzt es bei jedem Push, siehe Lauf `arduino` in deren `pages.yml`
3. **PlatformIO:** `pio run -t upload`

Der Code muss dafür mit Arduino-Core 2.0.17 (PlatformIO) **und** 3.3.x (Arduino IDE) laufen. Unterschiede gab es bisher bei der
Zeitabfrage (`esp_sntp_…`) und bei Zertifikaten.

## READMEs
`README.md` und `README.en.md`, gegenseitig verlinkt, ausführlich und in der Reihenfolge aus `CLAUDE.md`. Zusätzlich ein eigener
Abschnitt „PC verbinden“ direkt nach der Installation. Bilder entstehen aus dem echten Zeichencode, alle 320 Pixel breit.

## Schnellstart als PDF
Zwei Seiten A4 je Sprache, `docs/Schnellstart.pdf` und `docs/Quick-start.pdf`, nach der Vorlage der Retro-Uhr (`docs/schnellstart/`,
`tools/make_schnellstart.js`). Vorne Tasten und vier Schritte bis zur ersten Anzeige, hinten PC verbinden, Einstellungen und Hilfe.

## Veröffentlichen
- GitHub Pages ist laut Nutzer schon auf „GitHub Actions“ gestellt. Solange der Ablauf `pages.yml` fehlt, zeigt die Adresse 404.
- Bootloader, Partitionen, boot_app0 und Firmware getrennt aufspielen, damit Einstellungen bei Updates bleiben.
- Lizenz MIT. Version startet bei `0.1.0` und zählt danach selbst, `1.0.0` erst nach dem bestätigten Test am Board.

## Reihenfolge
1. Firmware lauffähig machen, Zeichencode abtrennen, Tests.
2. Vorschaubilder erzeugen und dem Nutzer zeigen.
3. WLAN, Einstellungsseite, Skript für den PC.
4. Demo und Projektseite, beide Sprachen, in Chromium prüfen.
5. READMEs, Lizenz, automatischer Bau, veröffentlichen.
6. Der Nutzer testet am Board. Vorher nirgends „am Board getestet“ schreiben.

**Fertig ist Version 1**, wenn Demo und Projektseite in beiden Sprachen online sind, sich die Firmware im Browser installieren lässt
und ein PC mit der Anleitung Werte ans Board schickt.
