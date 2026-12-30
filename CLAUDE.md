# CLAUDE.md – esp32-claude-usage

Zeigt den Verbrauch von Claude (Limits in Prozent) auf dem LILYGO T-Display-S3.

**Stand (2026-12-26):** Firmware mit eigener Abfrage per Token und `/update` vom PC, Einstellungsseite, Demo (WebAssembly), Projektseite, Schnellstart-PDFs und ZIP für die Arduino IDE gebaut und am PC geprüft (Tests, Chromium), READMEs Deutsch und Englisch. **Noch nicht am Board getestet.** Diesen Stand nach jedem Schritt aktualisieren.

## Dieses Projekt
- Wie Firmware, Projektseite, Demo und READMEs gebaut werden sollen, steht im Bauplan [`STARTAUFTRAG.md`](STARTAUFTRAG.md).
  Spätere Entscheidungen hier gehen vor.
- Zugangsdaten und Token von Claude kommen nie ins Repository, nie auf die Projektseite und nie ins Protokoll.
- Demo, Tests und Bilder arbeiten mit erfundenen Werten.
- Entscheidungen, Aufbau und Datenquelle hier festhalten, sobald sie feststehen.

### Entscheidungen
- **Das Board fragt selbst ab (2026-12-26, Wunsch des Nutzers: „auch ohne den PC nutzen“).** Das ersetzt die Regel aus
  `STARTAUFTRAG.md`, dass kein Token aufs Board kommt. Datenquelle: `GET https://api.anthropic.com/api/oauth/usage`
  mit `Authorization: Bearer <Token>` und `anthropic-beta: oauth-2025-04-20` (nicht offiziell dokumentiert, kann sich ändern).
  - Token wird auf der Einstellungsseite eingetragen (`claude setup-token` oder Inhalt von `~/.claude/.credentials.json`),
    liegt nur im NVS (`cu-token`), wird nie angezeigt, nie ins Protokoll geschrieben, nie über die Schnittstelle herausgegeben.
  - Nie ein Refresh-Token benutzen oder erneuern: Das würde die Anmeldung von Claude Code am PC ungültig machen.
  - Zertifikate prüfen (`src/certs.h` aus `tools/make_certs.py`), alle 10 min, nie öfter als alle 2 min, 429 mit `retry-after` befolgen,
    sonst Pause 10 → 20 → 30 min. 401/403: „Token abgelehnt“, erst nach einer Stunde wieder.
  - `"five_hour": null` in der Antwort heißt: gerade keine Session, also 0 % ohne Reset (nicht den alten Wert behalten).
  - Der Weg über die Statuszeile (`POST /update`, `pc/`) bleibt. Kommen Werte vom PC, fragt das Board 5 min nicht selbst.
  - Statuszeile einrichten mit einem Befehl (2026-12-26, Frage des Nutzers nach USB-Massenspeicher): Das Board liefert
    `/install.sh` und `/install.ps1` aus `pc/` aus und setzt dabei seine Adresse ein (Host der Anfrage). Das Skript trägt sich in
    `settings.json` ein (`env.CLAUDE_USAGE_URL`, alte Statuszeile in `env.CLAUDE_USAGE_NEXT`), sichert sie einmalig, `--remove` macht es rückgängig.
    Kein USB-Massenspeicher: Autostart von USB führen Windows und macOS nicht aus, und TinyUSB würde Installation und Protokoll stören.
  - Die Statuszeile schickt nur Modell, Kontext, Kosten und Limits, nie Pfade oder Sitzungs-IDs.
  - Zeitplan (`st`) übersteht einen Neustart ohne Stromausfall (RTC-Speicher), auch ein neues Token fragt frühestens 2 min
    nach dem letzten Versuch, eine 429-Pause gilt weiter. Ergebnisse eines alten Tokens werden verworfen (`gen`).
  - Rückrufe aus lwIP (z. B. NTP) laufen mit kleinem Stack: dort nur Merker setzen, nichts protokollieren.
- **Kein Umschalten verbraucht/übrig** (Wunsch des Nutzers, 2026-12-26): Das Display zeigt immer den Verbrauch, das Wort „verbraucht“ bleibt auf den Karten. BOOT kurz zeigt die WLAN-Info.
- `HermannBjorgvin/Clawdmeter` hat keine Lizenz und enthält fremde Schriften und Figuren: nur als Ideengeber nennen, keinen Code übernehmen.
- Farben nach Wunsch des Nutzers (2026-12-26), Vorbild codeMeter: **Orange als einzige Akzentfarbe**, Text weiß oder grau, schwarzer Grund,
  Karten mit dünnem orangem Rand. Balken von hell- nach dunkelorange je nach Verbrauch, ab 90 % pulsieren sie langsam (2,4 s).
  Webseiten: `--acc` `#ff8c2e` dunkel, `#b4530a` hell. Kein Logo von Claude oder Anthropic, Hinweis „kein Produkt von Anthropic“.

### Aufbau
| Pfad | Inhalt |
|---|---|
| `src/usage/` | Anzeige ohne Hardware: `meter.*` (Inhalt, Tasten), `canvas.*`, `fonts.h` (Raleway wie die Webseiten, aus `tools/make_font.py`), `settings.h`, `samples.*` (erfundene Werte) |
| `src/main.cpp`, `app.h` | Kern 1: Display, Tasten, Uhrzeit, Speichern. Gemeinsamer Zustand nur mit `app::Lock` |
| `src/net.*`, `src/web.*` | Kern 0: WLAN und Einstellungsseite, Schnittstelle in `web.h` |
| `src/fetch.*`, `src/feed.*`, `src/plan.h` | eigene Abfrage mit Token; JSON von Statuszeile und Abfrage lesen; Zeitplan der Abfrage ohne Arduino (`tests/test_plan.cpp`) |
| `web/index.html` | Einstellungsseite, `src/webpage.h` wird beim Bauen daraus erzeugt; mit `web/mock-api.js` und `web/usage-view.js` die Demo |
| `web/project.html` | Projektseite; `tools/build_web.sh` baut alles nach `site/` (mit `NO_FIRMWARE=1` nur die Seiten) |
| `emu/emu.cpp` | Zeichencode als WebAssembly für Demo und Projektseite |
| `docs/schnellstart/` | Schnellstart-PDFs, neu bauen mit `node tools/make_schnellstart.js` |
| `pc/` | Statuszeile für Claude Code (bash und PowerShell) |
| `tests/run.sh`, `tools/make_images.py` | Tests am PC (Zeichencode; `test_feed.cpp` liest JSON mit ArduinoJson aus `.pio/libdeps`, braucht vorher `pio run`), Bilder in `docs/img/` |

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
- **Links & Dokumente** in fester Reihenfolge: Demo, GitHub, Schnellstart (PDF), „Installieren“ (Im Browser, Arduino IDE, PlatformIO), „Vorbilder und Quellen“. Die Demo steht nur dort als Kachel, kein eigener Knopf.
- **Schnellstart:** zweiseitige PDFs in Deutsch und Englisch, Schrift Raleway, als Kachel nach GitHub verlinkt. Vorlage: `docs/schnellstart/` und `tools/make_schnellstart.js` in `esp32-retro-clock`.
- **Querformat ist Standard** (Wunsch des Nutzers): Grundeinstellung, Demo, Bilder und Anleitungen zeigen das Display quer, USB-Buchse rechts, KEY oben, BOOT unten.
- **Board in Demo und README:** Die Demo bekommt es über `web/board.css` (nur dort, nicht in der Firmware). README-Bilder liegen mit Board in `docs/readme/`: Bild in `docs/img/` ändern, dann `python3 tools/make_board_images.py`.
- **Menü der Einstellungsseite in allen Projekten gleich** (Wunsch des Nutzers, nur die Oszi-Uhr darf abweichen): Sprache, Darstellung, dann „Abschnitte“ mit dem Eigenen des Projekts, danach WLAN, Status, Protokoll, Zurücksetzen, zuletzt „Hilfe“ mit dem Link zur Projektseite.
- **WLAN in allen Projekten gleich:** bis zu 8 Netze, das stärkste zuerst; ist keins erreichbar, öffnet sich das Setup-WLAN von selbst (Passwort einstellbar, das Display zeigt es). Kein Neustart nach Änderungen.
- **Mehrere Boards im selben Netz nummerieren sich** (Wunsch des Nutzers). `names.h/.cpp` ist in allen Projekten dieselbe Datei: `<Name>-1.local`, `-2.local` …, auf `<Name>.local` hört das erste. Änderungen daran in alle Projekte übernehmen; der Test liegt in `esp32-DigitalRain-Matrix/tests/names/`.
- **Board zeichnen:** T-Display-S3 wie auf den Produktfotos: Platine schwarz, blau ist nur der Streifen am Display. Die Zeichnung steckt als SVG in `docs/schnellstart/*.html` und als CSS-Hintergrund der Anzeige auf der Projektseite, von dort kopieren.
- **Tasten am gezeichneten Board** (Wunsch des Nutzers): Auf Projektseite und Demo bedient man BOOT und KEY direkt am gemalten Board, darunter stehen nur zwei Textzeilen und keine Knöpfe. Das macht `tasten.js`, in allen Projekten dieselbe Datei; Änderungen in alle übernehmen. Auf dem Gerät selbst bleiben die Knöpfe, dort ist kein Board gezeichnet.
- **Schnellstart ohne Installationswege:** Schritt 1 verweist nur auf die Links der Projektseite.
- **Links**, die von der Seite wegführen, öffnen einen neuen Tab, Sprünge innerhalb der Seite nicht.
- **Drei Lademöglichkeiten** immer anbieten, in README und Projektseite: im Browser, Arduino IDE, PlatformIO.
- Das ZIP für die Arduino IDE baut `tools/make_arduino.py` (Vorlage in `esp32-retro-clock`, dort auch der Prüflauf `arduino` in `pages.yml`). Der Code muss mit Arduino-Core 3.3.x **und** mit dem Core von PlatformIO laufen.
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
- **Vorne:** `0` = noch nie am Board getestet. Nach dem Test `1` = eigenes Projekt oder `2` = baut auf einem fremden Projekt auf. Umstellen nur, wenn der Nutzer den Test bestätigt hat, die beiden anderen Stellen bleiben dabei. Die Zahl fällt nie zurück, auch wenn später Ungetestetes dazukommt. **Dieses Projekt: `0`, nach dem Test `1`** (eigenes Projekt).
- **Mitte:** größere Änderung, also etwas Neues, das man bemerkt (neuer Stil, neue Ansicht, neue Einstellung). Dafür in der Grundversion `FIRMWARE_VERSION` in `src/config.h` die mittlere Stelle um eins erhöhen und die letzte auf `0` setzen. Mehrere Neuerungen, die zusammen hochgeladen werden, zählen einmal.
- **Hinten:** kleinere Änderung (Fehler, Aussehen, Texte). `tools/version.py` zählt sie mit jedem Commit an Code oder Webseite selbst hoch. **Nicht von Hand erhöhen.**
- Im Zweifel ist es eine kleinere Änderung.
- **Nummer sichtbar** (Wunsch des Nutzers): Jede Firmware zeigt ihre Nummer an, auf der Webseite des Geräts unter „Status“ und auf dem Display in der WLAN-Info oder beim Einschalten. Immer `FIRMWARE_VERSION` benutzen, nie eine Zahl von Hand eintragen.
- Firmware, Installer (`manifest.json`) und Projektseite zeigen dieselbe Nummer, das Bauskript holt sie mit `python3 tools/version.py`.
- Commits des automatischen Baus enthalten „neu gebaut“ und zählen nicht. Diese Worte sonst in keiner Commit-Nachricht verwenden.
