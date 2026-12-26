# CLAUDE.md – esp32-claude-usage

Zeigt den Verbrauch von Claude (Limits in Prozent) auf dem LILYGO T-Display-S3.

**Stand (2026-12-26):** Erste Firmware baut (Bauplan Schritt 1, ohne Tests): Anzeige, Setup-WLAN mit einem Netz, `/update`, Einstellungsseite, Skripte in `pc/`. Zeichnet noch direkt mit LovyanGFX in `src/ui.cpp`, muss vor Demo und Projektseite nach `src/usage/` umziehen. Noch nicht am Board getestet. Diesen Stand nach jedem Schritt aktualisieren.

## Dieses Projekt
- Wie Firmware, Projektseite, Demo und READMEs gebaut werden sollen, steht im Bauplan [`STARTAUFTRAG.md`](STARTAUFTRAG.md).
  Spätere Entscheidungen hier gehen vor.
- Zugangsdaten und Token von Claude kommen nie ins Repository, nie auf die Projektseite und nie ins Protokoll.
- Demo, Tests und Bilder arbeiten mit erfundenen Werten.
- Entscheidungen, Aufbau und Datenquelle hier festhalten, sobald sie feststehen.

## Gemeinsamer Standard (gilt für alle meine ESP-Projekte)

### Hardware: LILYGO T-Display-S3
- ESP32-S3R8, 16 MB Flash, 8 MB PSRAM, 1,9"-LCD ST7789 mit 320×170 Pixeln am 8-Bit-Parallelbus. **Nicht** die AMOLED-, Pro- oder Long-Version.
- Pins:

| Funktion | GPIO |
|---|---|
| Daten D0 bis D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht | 38 |
| Display-Strom | 15, muss vor dem Start des Displays HIGH sein |
| Tasten | BOOT = 0, KEY = 14 |
| Akku-Messung | 4 |
| Touch (nur Touch-Version) | SDA 18, SCL 17, INT 16, RST 21 |

- Panel: Breite 170, Offset 35, Farben invertiert, Bustakt 20 MHz. Touch höchstens als Zugabe, alles muss mit den zwei Tasten gehen.

### Meine vorhandenen Projekte als Vorbild
Alle sind öffentlich. Bitte zuerst ansehen und bewährten Code aus den MIT-Projekten übernehmen, statt ihn neu zu erfinden:

| Repository | Was dort abzuschauen ist |
|---|---|
| `H0LZH0LZ/esp32-DigitalRain-Matrix` (MIT) | Schlankster Aufbau: Zeichencode ohne Hardware-Abhängigkeit, derselbe Code als WebAssembly (`emu/`, `tools/build_web.sh`), WLAN mit bis zu 8 Netzen (`FormulaRain/net.*`), Weboberfläche (`web/`, `FormulaRain/web.*`), Demo mit nachgebildeter Schnittstelle (`web/mock-api.js`), LovyanGFX-Konfiguration (`FormulaRain/board.h`, `lgfx_config.h`). Noch nicht am Board getestet. |
| `H0LZH0LZ/esp32-retro-clock` (MIT) | **Bestes Muster für den ganzen Aufbau:** `src/`, `web/`, `emu/`, `tests/`, `tools/build_web.sh`, `.github/workflows/pages.yml`, Projektseite `web/project.html`, READMEs |
| `H0LZH0LZ/esp32-mini-cpu` (MIT) | GitHub Actions für Bau und Veröffentlichung (`.github/workflows/web-flasher.yml`), ESP Web Tools auf Deutsch (`tools/ewt-de/`, `web/ewt/`), Projektseite, Regeln in `CLAUDE.md` |
| `H0LZH0LZ/esp32-textdisplay` (MIT) | Uhrzeit, Segmentschrift, Demo |
| `H0LZH0LZ/esp32-air-traffic-monitor` (**CC BY-NC-SA 4.0**) | Läuft auf dem Board. Vorbild für Aussehen, Bedienung, Weboberfläche und Projektseite, Protokoll, HTTPS mit Zertifikatsprüfung. **Nur ansehen, keinen Code kopieren:** Er baut auf FlightScnr auf und steht unter dessen Lizenz, die sich nicht mit MIT verträgt. |

Das neue Projekt bleibt trotzdem **eigenständig**: Übernommener Code wird hineinkopiert, es gibt keine Abhängigkeit von einem anderen Repository.

### Firmware
- PlatformIO mit Arduino, feste Versionen. Bewährt sind `espressif32@6.9.0` mit Board `lilygo-t-display-s3` und LovyanGFX 1.3.1.
- Zeichencode vom Rest trennen: Er schreibt in einen RGB565-Bildspeicher (320×170) und kennt weder WLAN noch Arduino. So laufen Board, PC-Tests und Browser-Demo mit demselben Code.
- Netzwerk und Zeichnen dürfen sich nicht blockieren, die Animation muss auch während einer Abfrage flüssig bleiben.
- Schriften mit Umlauten und geglätteten Kanten, nur mit freier Lizenz (z. B. SIL OFL).
- Einstellungen dauerhaft speichern (NVS). Keine Zugangsdaten im Quelltext.
- HTTPS-Zertifikate prüfen, nicht mit `setInsecure()` umgehen.

### Weboberfläche am Gerät
- Ohne bekanntes WLAN öffnet das Gerät ein Setup-WLAN mit Einrichtungsseite unter `http://192.168.4.1`. Bis zu 8 Netze speichern, das stärkste nehmen, Suche nach Netzen in Reichweite, optionales Passwort fürs Setup-WLAN.
- Im Heimnetz erreichbar unter einem Namen mit `.local`.
- Live-Bild des Displays, Status, Einstellungen (wirken sofort und werden gespeichert), Protokoll, Zurücksetzen.
- Zugangsdaten werden nie wieder angezeigt. Für Handys optimiert, Tippflächen mindestens 44 px.

### Projektseite (GitHub Pages)
- Adresse `https://h0lzh0lz.github.io/<repository>/`, gleicher Aufbau und gleiches Aussehen wie meine anderen Projektseiten (Code aus `esp32-retro-clock`, `web/project.html`): Kopfleiste, Seitenmenü mit Sprache und Darstellung, aufklappbare Abschnitte, Kacheln, hell/dunkel/automatisch, Schrift Raleway.
- Abschnitte in fester Reihenfolge und nummeriert, wie in `esp32-retro-clock`. Das Display steht ganz oben, die Version als Schild neben dem Titel.
- Am Ende von „Bedienung“ eine Tabelle „Alle Einstellungen im Überblick“ mit Bedeutung und Standardwert.
- Keine Abrufe von fremden Servern: Schrift und ESP Web Tools (`web/ewt/`) liegen im Repository.
- **Installation im Browser** mit ESP Web Tools. Bootloader, Partitionen, boot_app0 und Firmware getrennt schreiben (0x0, 0x8000, 0xE000, 0x10000), damit gespeicherte Einstellungen bei einem Update erhalten bleiben.

- Einmalig muss der Nutzer unter Settings → Pages die Source auf „GitHub Actions“ stellen. Bitte daran erinnern.

### READMEs
- Ausführlich, Deutsch und Englisch, gleiche Reihenfolge: Bild, Links, Funktionen, Installation, Bedienung (mit „Einstellungen im Browser“, WLAN, Sicherheit), Hardware mit Pins, Technik, Fehlersuche, Selbst bauen (mit Aufbau des Codes und „Version“), Herkunft und Lizenzen.
- Werte und Standards aus dem Code übernehmen, nicht schätzen. Alle Bilder gleich groß (320 px breit), auch am Handy.

### Demo-Seite
- Unter `/demo/`: die echte Einstellungsseite des Geräts mit simuliertem Display und den Tasten BOOT und KEY, ohne Board nutzbar.
- Das Display läuft als WebAssembly aus dem unveränderten Zeichencode der Firmware (Zig: `pip install ziglang`, Ziel `wasm32-wasi`).

### Zwei Sprachen
- Deutsch und Englisch für Projektseite, Demo, Weboberfläche, Display-Texte und README (`README.md` und `README.en.md`, gegenseitig verlinkt).
- Umschaltbar im Menü, `?lang=de` und `?lang=en` in der Adresse erzwingen die Sprache. Jede inhaltliche Änderung in beiden Sprachen.
- Code-Kommentare und Commit-Texte auf Deutsch.

### Automatischer Bau und Tests
- GitHub Actions baut bei jedem Push auf `main` Firmware, Demo und Projektseite und veröffentlicht sie.
- Tests am PC ohne Hardware. Vorschaubilder und ein GIF für die README aus dem echten Zeichencode erzeugen.
- Die Webseiten in Chromium prüfen: Handy und Desktop, hell und dunkel, beide Sprachen, keine JavaScript-Fehler.

### Zusammenarbeit
- Antworte auf Deutsch und eher knapp.
- Kleine Schritte: nach jedem lauffähigen Stand committen und mir ein Bild oder die Demo zeigen.
- Ich teste selbst am Board. Schreibe **nie** „am Gerät getestet“, bevor ich es bestätigt habe.
- Dieser Standard kommt in die `CLAUDE.md` des Repositorys, damit er auch in späteren Sitzungen gilt.
- Lizenz MIT, sofern übernommener Code nichts anderes verlangt. Abschnitt „Herkunft und Lizenzen“ mit allen Vorbildern, Bibliotheken, Schriften und Datenquellen.
- Kleine Entscheidungen triffst du selbst und nennst sie kurz. Frage nur, wenn es ohne mich nicht weitergeht.

## Version (gilt für alle ESP-Projekte)
- In `src/config.h` steht die Grundversion. Dieser Block gehört dort hinein, sonst findet `tools/version.py` sie nicht:

```cpp
#define FIRMWARE_VERSION "0.1.0"
// Grundversion, die letzte Stelle zählt der Bau selbst hoch: tools/version.py
#ifdef BUILD_VERSION
#define VERSION_TEXT_(x) #x
#define VERSION_TEXT(x) VERSION_TEXT_(x)
#undef FIRMWARE_VERSION
#define FIRMWARE_VERSION VERSION_TEXT(BUILD_VERSION)
#endif
```

- In `platformio.ini` gehört `extra_scripts = post:tools/pio_version.py`, in GitHub Actions `fetch-depth: 0` beim Checkout.
- `tools/version.py` zählt die letzte Stelle mit jedem Commit an Code oder Webseite selbst hoch. **Nicht von Hand erhöhen.**
- Firmware, Installer (`manifest.json`) und Projektseite zeigen dieselbe Nummer, das Bauskript holt sie mit `python3 tools/version.py`.
- Nur für größere Schritte die Grundversion setzen, letzte Stelle dabei `0` (neue Funktion: `0.2.0`, großer Umbau: `2.0.0`).
- Commits des automatischen Baus enthalten „neu gebaut“ und zählen nicht. Diese Worte sonst in keiner Commit-Nachricht verwenden.
