# Claude-Nutzungsanzeige

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Zeigt die Limits deines Claude-Abos auf einem **LILYGO T-Display-S3**: die 5-Stunden-Session und die Woche, in Prozent und mit Zeit bis zum Reset. Das Board holt die Werte selbst, auch wenn der PC aus ist.

<img src="docs/readme/claude-usage.gif" width="400" alt="Anzeige mit erfundenen Werten: wenig verbraucht, fast voll, Limit, alte Werte">

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-claude-usage/?lang=de)** · **[Demo](https://h0lzh0lz.github.io/esp32-claude-usage/demo/?lang=de)** · **[Schnellstart (PDF)](docs/Schnellstart.pdf)**

> **Stand:** Firmware gebaut, Zeichencode und Webseiten am PC geprüft, aber noch nicht am Board getestet.
>
> Ein privates Bastelprojekt, kein Produkt von Anthropic. Alle Bilder zeigen erfundene Werte.

## Funktionen

- Session (5 Stunden) und Woche mit Prozent, Balken, Uhrzeit des Resets und Countdown
- **ohne PC:** Das Board fragt alle 10 Minuten selbst ab, mit einem Token, das du einmal einträgst
- **mit Claude Code:** Die Statuszeile schickt nach jeder Antwort die Werte, dazu Modell, Kontext und Kosten; eine vorhandene Statuszeile läuft weiter
- Orange als einzige Farbe: Der Balken wird mit dem Verbrauch dunkler und pulsiert ab 90 % langsam; alte Werte werden grau
- Helligkeit und Nachtabsenkung, Display um 180° drehbar
- Einstellungsseite mit Live-Bild, Status und Protokoll, deutsch und englisch

<!-- Feste Spaltenbreite: In einer Markdown-Tabelle werden die Bilder am Handy verschieden groß -->
<table>
<tr>
<td align="center" width="50%"><b>Wenig verbraucht</b><br><img src="docs/readme/anzeige.png" width="400" alt="Wenig verbraucht"></td>
<td align="center" width="50%"><b>Fast voll</b><br><img src="docs/readme/fast-voll.png" width="400" alt="Fast voll"></td>
</tr>
<tr>
<td align="center" width="50%"><b>Limit erreicht (pulsiert)</b><br><img src="docs/readme/limit.png" width="400" alt="Limit erreicht"></td>
<td align="center" width="50%"><b>Alte Werte</b><br><img src="docs/readme/alt.png" width="400" alt="Alte Werte"></td>
</tr>
<tr>
<td align="center" width="50%"><b>WLAN-Info (BOOT kurz)</b><br><img src="docs/readme/info.png" width="400" alt="WLAN-Info"></td>
<td align="center" width="50%"><b>Token abgelaufen</b><br><img src="docs/readme/token.png" width="400" alt="Token abgelaufen"></td>
</tr>
</table>

## Installation

**Schnellstart:** zwei Seiten zum Ausdrucken, [Deutsch](docs/Schnellstart.pdf) und [Englisch](docs/Quick-start.pdf)

- **Im Browser (am einfachsten):** [Projektseite](https://h0lzh0lz.github.io/esp32-claude-usage/?lang=de#installation) in Chrome oder Edge am PC öffnen, Board anschließen, „Firmware installieren“. Bei einem Update das Löschen nicht ankreuzen, dann bleiben WLAN, Token und Einstellungen erhalten.
- **Arduino IDE:** [ClaudeUsage.zip](https://h0lzh0lz.github.io/esp32-claude-usage/arduino/ClaudeUsage.zip) entpacken, `ClaudeUsage/ClaudeUsage.ino` öffnen. Im Boardverwalter „esp32 by Espressif“ installieren (geprüft mit 3.3.12), im Bibliotheksverwalter *LovyanGFX* 1.3.1 und *ArduinoJson* 7.2.1. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, hochladen.
- **PlatformIO:** Repository klonen, dann `pio run -t upload`.

Board nicht erkannt? `BOOT` halten, `RST` drücken, `BOOT` loslassen und neu versuchen.

### Einrichten

1. Handy mit dem WLAN `Claude-Usage` verbinden, `http://192.168.4.1` öffnen, eigenes Netz wählen. Danach liegt die Seite unter `http://claude-usage.local`.
2. **Token eintragen**, damit das Board selbst abfragt: am PC mit Claude Code `claude setup-token` ausführen und das Token (beginnt mit `sk-ant-oat`) auf der Einstellungsseite unter **Werte von Claude** einfügen. Es gilt etwa ein Jahr. Lehnt der Server es ab, geht auch der ganze Inhalt von `~/.claude/.credentials.json`; das Token darin läuft aber nach einigen Stunden ab.
3. Wahlweise zusätzlich den **PC verbinden** (nächster Abschnitt).

> Die Abfrage nutzt `https://api.anthropic.com/api/oauth/usage`, dieselbe Quelle wie `/usage` in Claude Code. Anthropic hat sie nicht öffentlich beschrieben, sie kann sich ändern. Das Board erneuert das Token nie, damit die Anmeldung am PC gültig bleibt.

## PC verbinden

Claude Code ruft nach jeder Antwort seine [Statuszeile](https://code.claude.com/docs/en/statusline) auf und übergibt ihr die Werte als JSON. Das Skript zeigt sie wie gewohnt an und schickt sie im Hintergrund an das Board (`POST /update`). Dann kennt das Board auch Modell, Kontext und Kosten.

**Am einfachsten mit einem Befehl.** Das Board liefert das Skript selbst aus, mit seiner Adresse schon eingetragen:

```bash
curl -fsSL http://claude-usage.local/install.sh | bash
```

Unter Windows in PowerShell:

```powershell
irm http://claude-usage.local/install.ps1 | iex
```

Das legt die Statuszeile in `~/.claude/` ab, trägt sie in `~/.claude/settings.json` ein (vorher gesichert als `settings.json.vor-claude-usage`) und lässt eine vorhandene Statuszeile weiterlaufen. Wieder entfernen: `… | bash -s -- --remove`, unter Windows vorher `$env:CLAUDE_USAGE_REMOVE=1`. Die Einstellungsseite zeigt die Befehle mit der richtigen Adresse. Ein automatischer Start vom USB-Kabel aus geht nicht: Windows und macOS führen von USB-Laufwerken aus Sicherheitsgründen nichts selbst aus.

**Von Hand – macOS, Linux, Git Bash:** [`pc/statusline.sh`](pc/statusline.sh) nach `~/.claude/statusline.sh` kopieren (braucht `curl` und `jq` oder `python3`) und in `~/.claude/settings.json` eintragen:

```json
{
  "statusLine": { "type": "command", "command": "bash ~/.claude/statusline.sh" }
}
```

**Von Hand – Windows (PowerShell):** [`pc/statusline.ps1`](pc/statusline.ps1) nach `%USERPROFILE%\.claude\` kopieren, Befehl `powershell -NoProfile -File C:\\Users\\<Name>\\.claude\\statusline.ps1`.

- Adresse des Boards, falls `.local` nicht klappt: `CLAUDE_USAGE_URL=http://192.168.178.57/update` (IP zeigt `BOOT` lang).
- Schon eine Statuszeile? Ihren Befehl in `CLAUDE_USAGE_NEXT` eintragen, dann läuft sie unverändert weiter und das Skript schickt nur zusätzlich.
- Werte kommen nur, während Claude Code läuft; die Limits (`rate_limits`) liefert es laut Doku nur bei Pro- und Max-Abos. Ist das Board aus, passiert nichts, das Skript wartet höchstens 2 Sekunden im Hintergrund.
- Kommen Werte vom PC, fragt das Board 5 Minuten lang nicht selbst.

## Bedienung

| Taste | kurz | lang (0,7 s) |
|---|---|---|
| BOOT | WLAN-Info anzeigen | WLAN-Info anzeigen, Setup-WLAN öffnen |
| KEY | Helligkeit in Stufen | – |

### Einstellungen im Browser

Im Heimnetz unter `http://claude-usage.local`, im Setup-WLAN unter `http://192.168.4.1`. Ohne Board kannst du alles in der [Demo](https://h0lzh0lz.github.io/esp32-claude-usage/demo/?lang=de) ausprobieren. Mehrere Boards im selben Netz nummerieren sich selbst: Das erste heißt `claude-usage-1.local`, das zweite `claude-usage-2.local`. Auf `claude-usage.local` hört das erste.

| Einstellung | Bedeutung | Standard |
|---|---|---|
| Token | damit das Board selbst abfragt; wird nie wieder angezeigt | keins |
| Sprache auf dem Display | Deutsch oder Englisch | Deutsch |
| Display um 180° drehen | für die USB-Buchse auf der anderen Seite | aus |
| Helligkeit | 5 bis 100 % | 80 % |
| Nachts abdunkeln | mit Beginn, Ende und eigener Helligkeit (1 bis 100 %) | aus; 22 bis 6 Uhr, 10 % |
| Zeitzone | 24 Zonen, Sommerzeit stellt sich von selbst um | Europe/Berlin |
| Zeitserver (NTP) | eigener Server möglich, z. B. der Router | de.pool.ntp.org |
| Passwort des Setup-WLANs | leer oder 8–63 Zeichen | offen |
| Name im Netz | Adresse der Seite, dahinter gehört immer `.local` | claude-usage |

Alles wirkt sofort und bleibt gespeichert. Dazu zeigt die Seite ein Live-Bild des Displays mit den Tasten, den Status (Alter der Werte, letzte und nächste Abfrage, Gültigkeit des Tokens) und ein Protokoll. Mit **Testwerte** lässt sich das Display ohne Token ausprobieren, es zeigt dann das Schild BEISPIEL. „Einstellungen auf Standard“ lässt WLAN, Token, Name im Netz und Zeitserver stehen, „Alles löschen“ nicht.

**WLAN:** Bis zu 8 Netze lassen sich speichern, das Board nimmt das stärkste. Der ESP32 kann nur 2,4 GHz. Für das Setup-WLAN kannst du ein Passwort festlegen (8 bis 63 Zeichen). Vergessen? `BOOT` lang drücken, das Display zeigt es an.

**Sicherheit:** Das Token liegt nur im Speicher des Boards. Die Seite zeigt es nie wieder an, es steht in keinem Protokoll, und keine Adresse der Schnittstelle gibt es heraus. Die Verbindung zu `api.anthropic.com` prüft das Zertifikat. Die Einstellungsseite hat kein eigenes Passwort: Wer im selben WLAN ist, kann das Token ersetzen oder löschen, aber nicht lesen. Gespeicherte WLAN-Passwörter zeigt sie ebenfalls nie an. Wer in der Arduino IDE „Core Debug Level: Verbose“ wählt, sieht das Token beim Speichern im seriellen Monitor; für den Betrieb eine niedrigere Stufe nehmen.

## Hardware

Gebraucht wird nur das [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) und ein USB-C-Datenkabel, zu verdrahten ist nichts. **Nicht geeignet** sind die Versionen AMOLED, Pro und Long, sie haben andere Displays. Die Touch-Version sollte gehen, der Touchscreen wird aber nicht benutzt.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM |
| Display | 1,9″-LCD, ST7789, 320 × 170 Pixel, 8-Bit-Parallelbus |
| Daten D0 bis D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht / Display-Strom | GPIO 38 / 15 |
| Tasten BOOT / KEY | GPIO 0 / 14 |

## Technik

Der Zeichencode in `src/usage` kennt weder Arduino noch WLAN. Er schreibt in einen Bildspeicher mit 320 × 170 Punkten. Dieselben Dateien laufen auf dem Board, in den Tests am PC und als WebAssembly auf der Projektseite. Neu gezeichnet wird nur, wenn sich etwas ändert; beim Pulsieren zehnmal pro Sekunde.

Display und Tasten laufen auf dem einen Prozessorkern, WLAN, Einstellungsseite und Abfrage auf dem anderen. So bleibt die Anzeige auch während einer langsamen Abfrage flüssig.

**Weg der Daten:** Entweder fragt das Board selbst (`GET https://api.anthropic.com/api/oauth/usage` mit dem Token, alle 10 Minuten, nie öfter als alle 2 Minuten; bittet der Server um eine Pause, hält es sich daran, nach Fehlern wartet es 10, 20, dann 30 Minuten), oder der PC schickt das JSON der Statuszeile:

```
curl -X POST http://claude-usage.local/update -H 'Content-Type: application/json' \
  -d '{"model":{"display_name":"Opus"},"rate_limits":{"five_hour":{"used_percentage":22,"resets_at":1798720000},"seven_day":{"used_percentage":41,"resets_at":1799100000}}}'
```

**Datenschutz:** Vom PC kommen nur Modell, Kontext, Kosten und Limits; die Skripte filtern alles andere heraus (Ordner, Pfade, Sitzungs-IDs), ohne `jq` oder `python3` schicken sie nichts. Das Board spricht nur mit `api.anthropic.com` (mit Token) und dem Zeitserver. Die letzten Limits bleiben über einen Neustart erhalten und erscheinen dann als „Stand vor Neustart“.

## Fehlersuche

| Problem | Abhilfe |
|---|---|
| Kein Port zur Auswahl | `BOOT` halten, `RST` antippen, `BOOT` loslassen und erneut versuchen. Sonst ein anderes USB-Kabel nehmen, manche laden nur. |
| Display bleibt nach der Installation dunkel | `RST` drücken oder das Board kurz abstecken. |
| „Warte auf Werte“ | Noch kein Token eingetragen und nichts vom PC gekommen. |
| „Token abgelehnt“ | Neues Token mit `claude setup-token` erzeugen oder den Inhalt von `~/.claude/.credentials.json` eintragen. |
| „Token abgelaufen“ | Das Token aus `.credentials.json` gilt nur kurz. Besser ein langlebiges von `claude setup-token` nehmen oder die Statuszeile nutzen. |
| „Pause bis …“ | Der Server möchte gerade keine Anfragen. Das Board fragt zur angezeigten Zeit wieder. |
| Werte grau, „Stand vor … min“ | Seit 15 Minuten nichts Neues: WLAN, Token und Protokoll auf der Einstellungsseite prüfen. |
| Statuszeile schickt nichts | `CLAUDE_USAGE_URL` auf die IP-Adresse setzen, unter Windows klappt `.local` oft nicht. |
| `claude-usage.local` öffnet sich nicht | `BOOT` lang drücken und die angezeigte IP-Adresse im Browser eingeben. Manche Router und Gastnetze lassen `.local`-Namen nicht durch. |
| Reset-Zeit geht um Stunden falsch | Zeitzone auf der Einstellungsseite prüfen. |
| Das Heimnetz erscheint nicht in der Liste | Der ESP32 kann nur 2,4 GHz. Am Router prüfen, ob dieses Band eingeschaltet ist. |
| Bildstörungen | In `src/board.h` `LCD_FREQ` auf 16000000 senken. |

## Selbst bauen

```
pip install platformio==6.1.18 ziglang==0.15.2 pillow
pio run -t upload               # Firmware bauen und aufspielen
bash tests/run.sh               # Tests am PC
bash tools/build_web.sh         # Projektseite, Demo, Firmware und Arduino-ZIP nach site/
python3 tools/make_images.py    # Bilder für diese README, aus dem echten Zeichencode
node tools/make_schnellstart.js # Schnellstart-PDFs (braucht Playwright)
```

### Aufbau

| Pfad | Inhalt |
|---|---|
| `src/usage/` | Zeichencode ohne Hardware: `meter` Inhalt und Tasten, `canvas` Zeichenfläche, `fonts.h` Raleway, `settings.h` Einstellungen, `samples` erfundene Werte |
| `src/` | Firmware: `main` Start, Display und Speichern, `net` WLAN, `web` Schnittstelle, `fetch` eigene Abfrage, `feed` JSON lesen, `certs.h` Stammzertifikate, `board.h` Pins |
| `web/` | Einstellungsseite, Projektseite, ESP Web Tools, simuliertes Gerät für die Demo |
| `emu/` | bindet den Zeichencode als WebAssembly an die Seiten an |
| `pc/` | Statuszeile für Claude Code |
| `tests/`, `tools/` | Tests am PC, Bau der Seiten, Schrift, Zertifikate, Bilder und PDFs |

### Version

Die erste Stelle zeigt den Stand: `0` noch nicht am Board getestet, `1` getestet, `2` getestet und auf einem fremden Projekt aufgebaut. Die mittlere zählt größere Änderungen, die letzte kleinere. Diese zählt von selbst: Jeder Commit mit einer Änderung an Code oder Webseite erhöht sie um eins, reine Text- und Doku-Änderungen nicht. Für eine größere Änderung setzt man die Grundversion `FIRMWARE_VERSION` in `src/config.h` von Hand, zum Beispiel auf `0.2.0`. `python3 tools/version.py` zeigt die aktuelle Nummer. Auf dem Gerät steht sie unter „Status“ auf der Einstellungsseite und in der WLAN-Info auf dem Display (`BOOT` kurz).

## Herkunft und Lizenzen

Eigener Code: [MIT](LICENSE). Claude ist eine Marke von Anthropic; dieses Projekt ist nicht von Anthropic und wird von Anthropic nicht unterstützt.

| Baustein | Wofür | Lizenz |
|---|---|---|
| [esp32-retro-clock](https://github.com/H0LZH0LZ/esp32-retro-clock) | WLAN, Einstellungsseite, Projektseite, Bildspeicher, Display-Einrichtung übernommen | MIT |
| [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | deutsche Fassung der Browser-Installation | MIT |
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | Ansteuerung des Displays | FreeBSD |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | JSON lesen | MIT |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) | Grundlage der Firmware | LGPL 2.1 |
| [ESP Web Tools](https://github.com/esphome/esp-web-tools) | Installation im Browser, übersetzt | Apache 2.0 |
| [Raleway](https://github.com/impallari/Raleway) | Schrift auf Display, Webseiten und Schnellstart | SIL OFL 1.1 |
| [Mozilla CA](https://wiki.mozilla.org/CA) | Stammzertifikate für HTTPS | MPL 2.0 |
| Anthropic | Datenquelle: Nutzung des eigenen Claude-Kontos (nicht öffentlich beschrieben) | – |
| [pool.ntp.org](https://www.ntppool.org/) | Uhrzeit | – |

Nur als Idee und Vorbild für das Aussehen, ohne Code zu übernehmen: [Clawdmeter](https://github.com/HermannBjorgvin/Clawdmeter) (keine Lizenz angegeben), codeMeter, Claude TV.
