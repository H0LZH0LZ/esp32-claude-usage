# Claude-Nutzungsanzeige

Kleine Anzeige für das **LILYGO T-Display-S3**, die zeigt, wie viel von deinen Claude-Limits verbraucht ist: das 5-Stunden-Fenster, das Wochenlimit, wann beide zurückgesetzt werden, dazu Modell, Kontext und die geschätzten Kosten der Sitzung.

<img src="docs/img/main.png" width="480" alt="Anzeige mit Session 22 % und Woche 91 %">

> **Stand:** Firmware gebaut, Bildschirm am PC gerendert (Bilder oben und unten), aber noch nicht am Board getestet.

## So funktioniert es

Claude Code bekommt bei jeder Antwort die aktuellen Werte und gibt sie an ein Statuszeilen-Skript weiter. Das Skript in `pc/` zeigt sie im Terminal an und schickt sie zusätzlich per WLAN an das Board (`POST /update`). Das Board rechnet die Zeit bis zum Reset selbst weiter.

- Daten kommen nur, solange du **Claude Code im Terminal** benutzt. Die Claude-Desktop-App und claude.ai führen keine Statuszeile aus.
- Die Limits (5 h, Woche) liefert Claude Code nur mit einem **Pro- oder Max-Abo** und erst nach der ersten Antwort einer Sitzung.
- Die Kosten sind eine Schätzung zum Listenpreis. Mit Abo zahlst du sie nicht zusätzlich, ein Restguthaben gibt es nicht.

## Installation

1. Projekt mit [PlatformIO](https://platformio.org/) öffnen, Board per USB anschließen:
   ```bash
   pio run -t upload
   ```
   Wird das Board nicht erkannt: BOOT halten, RST drücken, BOOT loslassen, neu hochladen.
2. **WLAN einrichten:** Handy mit dem WLAN `Claude-Usage` verbinden, `http://192.168.4.1` öffnen, eigenes Netz wählen. Danach ist das Board unter `http://claude-usage.local` erreichbar. Die IP-Adresse zeigt es, wenn du KEY lange drückst.
3. **Statuszeile einrichten** (siehe unten).
4. Auf der Seite des Boards kannst du mit „Test-Daten senden“ prüfen, ob die Anzeige klappt, oder vom PC aus mit `pc/test.sh 30 70`.

<table>
<tr>
<td align="center" width="50%"><b>Setup-WLAN</b><br><img src="docs/img/setup.png" width="320" alt="WLAN einrichten"></td>
<td align="center" width="50%"><b>Wartet auf Daten</b><br><img src="docs/img/wait.png" width="320" alt="Warte auf Daten"></td>
</tr>
</table>

## Statuszeile einrichten

### macOS, Linux, Git Bash

`jq` und `curl` müssen installiert sein.

```bash
cp pc/statusline.sh ~/.claude/claude-usage-statusline.sh
```

In `~/.claude/settings.json`:

```json
{
  "statusLine": { "type": "command", "command": "~/.claude/claude-usage-statusline.sh" }
}
```

### Windows (PowerShell)

`pc\statusline.ps1` nach `%USERPROFILE%\.claude\` kopieren und in `%USERPROFILE%\.claude\settings.json` eintragen:

```json
{
  "statusLine": {
    "type": "command",
    "command": "powershell -NoProfile -ExecutionPolicy Bypass -File %USERPROFILE%\\.claude\\statusline.ps1"
  }
}
```

### Adresse des Boards

Standard ist `http://claude-usage.local/update`. Wenn dein Rechner `.local`-Namen nicht auflöst, setze die IP-Adresse fest, zum Beispiel:

```bash
export CLAUDE_USAGE_URL=http://192.168.178.57/update
```

Unter Windows: `setx CLAUDE_USAGE_URL http://192.168.178.57/update`. Am besten gibst du dem Board im Router eine feste IP.

Im Terminal steht dann zum Beispiel `Opus 5.5 · Kontext 42% · 5h 22% · Woche 58% · $0.73`.

## Bedienung

| Taste | kurz | lang (0,7 s) |
|---|---|---|
| BOOT | verbraucht ↔ übrig | WLAN-Info, Setup-WLAN für 5 Minuten öffnen |
| KEY | Helligkeit (4 Stufen) | WLAN-Info |

Farben: grün unter 60 %, gelb bis 85 %, rot darüber. Unten rechts steht, wie alt die Werte sind. Nach einem Neustart zeigt das Board den zuletzt gespeicherten Stand mit „vor Neustart“, bis neue Daten kommen.

<img src="docs/img/remaining.png" width="480" alt="Anzeige im Modus übrig">

## Schnittstelle

| Adresse | Zweck |
|---|---|
| `POST /update` | JSON der Claude-Code-Statuszeile (Content-Type `application/json`) |
| `GET /api/state` | aktueller Stand als JSON |
| `GET /` | Seite mit Stand, WLAN-Einrichtung und Test |

Verwendet werden aus dem JSON: `model.display_name`, `context_window.used_percentage`, `cost.total_cost_usd`, `rate_limits.five_hour` und `rate_limits.seven_day` (je `used_percentage` und `resets_at` in Unix-Sekunden). Felder, die fehlen, behalten ihren letzten Wert.

## Aufbau

| Datei | Inhalt |
|---|---|
| `src/main.cpp` | Start, Tasten, Takt |
| `src/ui.cpp` | Zeichnen in einen Puffer (LovyanGFX), Helligkeit |
| `src/usage.cpp` | JSON lesen, Stand merken |
| `src/net.cpp` | WLAN, Setup-WLAN, Uhrzeit, Webserver |
| `src/page.h` | Einstellungsseite |
| `src/board.h`, `src/lgfx_config.h`, `src/button.*` | aus [esp32-retro-clock](https://github.com/H0LZH0LZ/esp32-retro-clock) |
| `pc/` | Statuszeile für Bash und PowerShell, Testskript |
