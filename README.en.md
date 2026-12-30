# Claude usage display

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Shows the limits of your Claude plan on a **LILYGO T-Display-S3**: the 5-hour session and the week, in percent and with the time until the reset. The board fetches the values itself, even while the PC is off.

<img src="docs/readme/claude-usage.gif" width="400" alt="Display with made-up values: little used, almost full, limit, old values">

**[Project page with installation in the browser](https://h0lzh0lz.github.io/esp32-claude-usage/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-claude-usage/demo/?lang=en)** · **[Quick start (PDF)](docs/Quick-start.pdf)**

> **Status:** firmware built, drawing code and web pages checked on a PC, but not yet tested on a board.
>
> A private hobby project, not a product of Anthropic. All pictures show made-up values.

## Features

- Session (5 hours) and week with percent, bar, reset time and countdown
- **without a PC:** the board fetches by itself every 10 minutes, with a token you enter once
- **with Claude Code:** the status line sends the values after every answer, plus model, context and cost; an existing status line keeps working
- Orange as the only colour: the bar gets darker as usage rises and slowly pulses from 90 %; old values turn grey
- Brightness and night dimming, display can be turned by 180°
- Settings page with live picture, status and log, in German and English

<!-- Fixed column width: in a Markdown table the pictures end up different sizes on phones -->
<table>
<tr>
<td align="center" width="50%"><b>Little used</b><br><img src="docs/readme/display-en.png" width="400" alt="Little used"></td>
<td align="center" width="50%"><b>Almost full</b><br><img src="docs/readme/almost-full-en.png" width="400" alt="Almost full"></td>
</tr>
<tr>
<td align="center" width="50%"><b>Limit reached (pulsing)</b><br><img src="docs/readme/limit-en.png" width="400" alt="Limit reached"></td>
<td align="center" width="50%"><b>Old values</b><br><img src="docs/readme/old-en.png" width="400" alt="Old values"></td>
</tr>
<tr>
<td align="center" width="50%"><b>Wi-Fi info (BOOT short)</b><br><img src="docs/readme/info-en.png" width="400" alt="Wi-Fi info"></td>
<td align="center" width="50%"><b>Setting up Wi-Fi</b><br><img src="docs/readme/setup-en.png" width="400" alt="Setting up Wi-Fi"></td>
</tr>
</table>

## Installation

**Quick start:** two pages for printing, [English](docs/Quick-start.pdf) and [German](docs/Schnellstart.pdf)

- **In the browser (easiest):** open the [project page](https://h0lzh0lz.github.io/esp32-claude-usage/?lang=en#installation) in Chrome or Edge on a PC, connect the board, “Install firmware”. For an update do not tick erasing, then Wi-Fi, token and settings are kept.
- **Arduino IDE:** unpack [ClaudeUsage.zip](https://h0lzh0lz.github.io/esp32-claude-usage/arduino/ClaudeUsage.zip), open `ClaudeUsage/ClaudeUsage.ino`. In the Boards Manager install “esp32 by Espressif” (checked with 3.3.12), in the Library Manager *LovyanGFX* 1.3.1 and *ArduinoJson* 7.2.1. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, upload.
- **PlatformIO:** clone the repository, then `pio run -t upload`.

Board not detected? Hold `BOOT`, press `RST`, release `BOOT` and try again.

### Setting up

1. Connect your phone to the Wi-Fi `Claude-Usage`, open `http://192.168.4.1`, choose your network. Afterwards the page is at `http://claude-usage.local`.
2. **Enter a token** so the board fetches by itself: on a PC with Claude Code run `claude setup-token` and paste the token (starts with `sk-ant-oat`) on the settings page under **Values from Claude**. It lasts about a year. If the server rejects it, the whole content of `~/.claude/.credentials.json` works too, but the token in it expires after a few hours.
3. Optionally also **connect a PC** (next section).

> The request uses `https://api.anthropic.com/api/oauth/usage`, the same source as `/usage` in Claude Code. Anthropic has not documented it publicly, it may change. The board never renews the token, so the PC stays signed in.

## Connecting a PC

Claude Code runs its [status line](https://code.claude.com/docs/en/statusline) after every answer and passes it the values as JSON. The script shows it as usual and sends it to the board in the background (`POST /update`). The board then also knows model, context and cost.

**Easiest with one command.** The board serves the script itself, with its address already filled in:

```bash
curl -fsSL http://claude-usage.local/install.sh | bash
```

On Windows in PowerShell:

```powershell
irm http://claude-usage.local/install.ps1 | iex
```

This puts the status line into `~/.claude/`, adds it to `~/.claude/settings.json` (backed up first as `settings.json.vor-claude-usage`) and keeps an existing status line running. To remove it: `… | bash -s -- --remove`, on Windows first `$env:CLAUDE_USAGE_REMOVE=1`. The settings page shows the commands with the right address. Starting automatically from the USB cable is not possible: Windows and macOS do not run anything from USB drives by themselves, for security.

**By hand – macOS, Linux, Git Bash:** copy [`pc/statusline.sh`](pc/statusline.sh) to `~/.claude/statusline.sh` (needs `curl` and `jq` or `python3`) and add to `~/.claude/settings.json`:

```json
{
  "statusLine": { "type": "command", "command": "bash ~/.claude/statusline.sh" }
}
```

**By hand – Windows (PowerShell):** copy [`pc/statusline.ps1`](pc/statusline.ps1) to `%USERPROFILE%\.claude\`, command `powershell -NoProfile -File C:\\Users\\<name>\\.claude\\statusline.ps1`.

- Address of the board if `.local` does not work: `CLAUDE_USAGE_URL=http://192.168.178.57/update` (a long press on `BOOT` shows the IP).
- Already have a status line? Put its command in `CLAUDE_USAGE_NEXT`; it keeps running unchanged and the script only sends in addition.
- Values only come while Claude Code runs; according to the docs it only provides the limits (`rate_limits`) for Pro and Max plans. If the board is off, nothing happens; the script waits at most 2 seconds in the background.
- While values come from the PC, the board does not ask by itself for 5 minutes.

## Operation

| Button | short | long (0.7 s) |
|---|---|---|
| BOOT | show Wi-Fi info | show Wi-Fi info, open the setup Wi-Fi |
| KEY | brightness in steps | – |

### Settings in the browser

In your home network at `http://claude-usage.local`, in the setup Wi-Fi at `http://192.168.4.1`. Without a board you can try everything in the [demo](https://h0lzh0lz.github.io/esp32-claude-usage/demo/?lang=en). Several boards on the same network number themselves: the first is called `claude-usage-1.local`, the second `claude-usage-2.local`. The first one also answers to `claude-usage.local`.

| Setting | Meaning | Default |
|---|---|---|
| Token | lets the board fetch by itself; never shown again | none |
| Language on the display | German or English | German |
| Turn the display by 180° | for the USB socket on the other side | off |
| Brightness | 5 to 100 % | 80 % |
| Dim at night | with start, end and its own brightness (1 to 100 %) | off; 22:00 to 6:00, 10 % |
| Time zone | 24 zones, daylight saving time changes by itself | Europe/Berlin |
| Time server (NTP) | your own server is possible, e.g. the router | de.pool.ntp.org |
| Password of the setup Wi-Fi | empty or 8–63 characters | open |
| Name in the network | address of the page, always followed by `.local` | claude-usage |

Everything applies at once and stays saved. The page also shows a live picture of the display with the buttons, the status (age of the values, last and next fetch, token validity) and a log. **Test values** let you try the display without a token; it then shows the EXAMPLE badge. “Settings to defaults” keeps Wi-Fi, token, network name and time server, “Delete everything” does not.

**Wi-Fi:** up to 8 networks can be saved, the board picks the strongest. The ESP32 only does 2.4 GHz. You can set a password for the setup Wi-Fi (8 to 63 characters). Forgotten? Long-press `BOOT`, the display shows it.

**Security:** the token is only stored on the board. The page never shows it again, it is in no log, and no address of the interface gives it out. The connection to `api.anthropic.com` checks the certificate. The settings page has no password of its own: anyone on the same Wi-Fi can replace or delete the token, but not read it. Saved Wi-Fi passwords are never shown either. If you pick “Core Debug Level: Verbose” in the Arduino IDE, the token shows up in the serial monitor when saved; use a lower level for normal use.

## Hardware

All you need is the [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) and a USB-C data cable, no wiring. The AMOLED, Pro and Long versions are **not suitable**, they have other displays. The touch version should work, but the touch screen is not used.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB flash, 8 MB PSRAM |
| Display | 1.9″ LCD, ST7789, 320 × 170 pixels, 8-bit parallel bus |
| Data D0 to D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Backlight / display power | GPIO 38 / 15 |
| Buttons BOOT / KEY | GPIO 0 / 14 |

## How it works

The drawing code in `src/usage` knows neither Arduino nor Wi-Fi. It writes into a frame buffer of 320 × 170 pixels. The same files run on the board, in the tests on a PC and as WebAssembly on the project page. It only redraws when something changes; while pulsing ten times a second.

Display and buttons run on one processor core, Wi-Fi, settings page and fetching on the other. That keeps the display smooth even during a slow request.

**Data path:** either the board asks by itself (`GET https://api.anthropic.com/api/oauth/usage` with the token, every 10 minutes, never more often than every 2 minutes; if the server asks for a pause it keeps to it, after errors it waits 10, 20, then 30 minutes), or the PC sends the status line JSON:

```
curl -X POST http://claude-usage.local/update -H 'Content-Type: application/json' \
  -d '{"model":{"display_name":"Opus"},"rate_limits":{"five_hour":{"used_percentage":22,"resets_at":1798720000},"seven_day":{"used_percentage":41,"resets_at":1799100000}}}'
```

**Privacy:** the PC only sends model, context, cost and limits; the scripts filter out everything else (folders, paths, session IDs), and without `jq` or `python3` they send nothing. The board only talks to `api.anthropic.com` (with the token) and the time server. The last limits survive a restart and are then shown as “from before restart”.

## Troubleshooting

| Problem | Fix |
|---|---|
| No port to choose | Hold `BOOT`, tap `RST`, release `BOOT` and try again. Otherwise try another USB cable, some only charge. |
| Display stays dark after installing | Press `RST` or unplug the board briefly. |
| “Waiting for data” | No token entered yet and nothing came from the PC. |
| “Token rejected” | Create a new token with `claude setup-token` or enter the content of `~/.claude/.credentials.json`. |
| “Token expired” | The token from `.credentials.json` only lasts a short time. Better use a long-lived one from `claude setup-token` or the status line. |
| “Paused until …” | The server does not want requests right now. The board asks again at the time shown. |
| Values grey, “as of … min ago” | Nothing new for 15 minutes: check Wi-Fi, token and log on the settings page. |
| Status line sends nothing | Set `CLAUDE_USAGE_URL` to the IP address; `.local` often fails on Windows. |
| `claude-usage.local` does not open | Long-press `BOOT` and enter the IP address shown in the browser. Some routers and guest networks block `.local` names. |
| Reset time is off by hours | Check the time zone on the settings page. |
| Home network missing from the list | The ESP32 only does 2.4 GHz. Check on the router that this band is on. |
| Picture glitches | Lower `LCD_FREQ` in `src/board.h` to 16000000. |

## Building it yourself

```
pip install platformio==6.1.18 ziglang==0.15.2 pillow
pio run -t upload               # build and upload the firmware
bash tests/run.sh               # tests on a PC
bash tools/build_web.sh         # project page, demo, firmware and Arduino ZIP into site/
python3 tools/make_images.py    # pictures for this README, from the real drawing code
node tools/make_schnellstart.js # quick start PDFs (needs Playwright)
```

### Layout

| Path | Content |
|---|---|
| `src/usage/` | drawing code without hardware: `meter` content and buttons, `canvas` drawing surface, `fonts.h` Raleway, `settings.h` settings, `samples` made-up values |
| `src/` | firmware: `main` start, display and saving, `net` Wi-Fi, `web` interface, `fetch` own fetching, `feed` reading JSON, `certs.h` root certificates, `board.h` pins |
| `web/` | settings page, project page, ESP Web Tools, simulated device for the demo |
| `emu/` | connects the drawing code to the pages as WebAssembly |
| `pc/` | status line for Claude Code |
| `tests/`, `tools/` | tests on a PC, building the pages, font, certificates, pictures and PDFs |

### Version

The first digit shows the status: `0` not yet tested on the board, `1` tested, `2` tested and based on someone else’s project. The middle one counts larger changes, the last one smaller ones. It counts by itself: every commit that changes code or the web pages raises it by one, pure text and doc changes do not. For a larger change, set the base version `FIRMWARE_VERSION` in `src/config.h` by hand, for example to `0.2.0`. `python3 tools/version.py` shows the current number. On the device it is listed under “Status” on the settings page and in the Wi-Fi info on the display (press `BOOT`).

## Origin and licenses

Own code: [MIT](LICENSE). Claude is a trademark of Anthropic; this project is not made or endorsed by Anthropic.

| Component | Purpose | License |
|---|---|---|
| [esp32-retro-clock](https://github.com/H0LZH0LZ/esp32-retro-clock) | Wi-Fi, settings page, project page, frame buffer, display setup taken from it | MIT |
| [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | German version of the browser installer | MIT |
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | display driver | FreeBSD |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | reading JSON | MIT |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) | basis of the firmware | LGPL 2.1 |
| [ESP Web Tools](https://github.com/esphome/esp-web-tools) | installation in the browser, translated | Apache 2.0 |
| [Raleway](https://github.com/impallari/Raleway) | font on the display, web pages and quick start | SIL OFL 1.1 |
| [Mozilla CA](https://wiki.mozilla.org/CA) | root certificates for HTTPS | MPL 2.0 |
| Anthropic | data source: usage of your own Claude account (not publicly documented) | – |
| [pool.ntp.org](https://www.ntppool.org/) | time | – |

Only as an idea and model for the look, without taking any code: [Clawdmeter](https://github.com/HermannBjorgvin/Clawdmeter) (no license stated), codeMeter, Claude TV.
