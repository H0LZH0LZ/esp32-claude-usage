#include "ui.h"
#include <Preferences.h>
#include <time.h>
#include "board.h"
#include "config.h"
#include "lgfx_config.h"
#include "usage.h"

namespace ui {
namespace {
LGFX        lcd;
LGFX_Sprite fb(&lcd);

constexpr int W = 320, H = 170;

// Farben (RGB888, LovyanGFX wandelt um)
constexpr uint32_t C_BG      = 0x141413;
constexpr uint32_t C_CARD    = 0x1F1E1D;
constexpr uint32_t C_LINE    = 0x3A3936;
constexpr uint32_t C_TEXT    = 0xF0EEE6;
constexpr uint32_t C_DIM     = 0x9C9A92;
constexpr uint32_t C_ACCENT  = 0xD97757;   // Orange
constexpr uint32_t C_OK      = 0x5DBB63;
constexpr uint32_t C_WARN    = 0xE8A33D;
constexpr uint32_t C_BAD     = 0xE5534B;

const uint8_t LEVELS[] = {255, 150, 70, 25};
int      level = 0;
bool     remaining = false;
uint32_t infoUntil = 0;

uint32_t col(uint32_t rgb) { return lcd.color888(rgb >> 16, (rgb >> 8) & 0xFF, rgb & 0xFF); }

uint32_t levelColor(float used) {
  if (used < 60) return C_OK;
  if (used < 85) return C_WARN;
  return C_BAD;
}

bool timeValid() { return time(nullptr) > 1700000000; }

// "in 2 h 45 min", "in 4 T 21 h", "in 12 min"
String untilText(time_t t) {
  long s = (long)(t - time(nullptr));
  if (s < 60) return "gleich";
  const long m = s / 60, h = m / 60, d = h / 24;
  char b[32];
  if (d > 0)      snprintf(b, sizeof b, "in %ld T %ld h", d, h % 24);
  else if (h > 0) snprintf(b, sizeof b, "in %ld h %ld min", h, m % 60);
  else            snprintf(b, sizeof b, "in %ld min", m);
  return b;
}

// "17:05" heute, sonst "Do 09:00"
String clockText(time_t t) {
  static const char* DAYS[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
  struct tm a, n;
  const time_t now = time(nullptr);
  localtime_r(&t, &a);
  localtime_r(&now, &n);
  char b[16];
  if (a.tm_yday == n.tm_yday && a.tm_year == n.tm_year) snprintf(b, sizeof b, "%02d:%02d", a.tm_hour, a.tm_min);
  else snprintf(b, sizeof b, "%s %02d:%02d", DAYS[a.tm_wday], a.tm_hour, a.tm_min);
  return b;
}

void card(int y, const char* title, const Limit& l) {
  const int x = 4, w = W - 8, h = 62;
  fb.fillRoundRect(x, y, w, h, 8, col(C_CARD));
  fb.drawRoundRect(x, y, w, h, 8, col(C_LINE));

  fb.setFont(&fonts::efontJA_12);
  fb.setTextDatum(textdatum_t::top_left);
  fb.setTextColor(col(C_DIM));
  fb.drawString(title, x + 10, y + 6);

  // Fenster schon abgelaufen: die Werte gelten nicht mehr
  const bool past = l.valid && l.resets && timeValid() && time(nullptr) >= l.resets;
  if (!l.valid) {
    fb.setFont(&fonts::efontJA_16);
    fb.setTextColor(col(C_DIM));
    fb.drawString("keine Angabe", x + 10, y + 26);
    return;
  }
  const float used = past ? 0 : l.used;
  const float shown = remaining ? 100 - used : used;
  const uint32_t c = levelColor(used);

  char pct[8];
  snprintf(pct, sizeof pct, "%d%%", (int)lroundf(shown));
  fb.setFont(&fonts::FreeSansBold18pt7b);
  fb.setTextColor(col(c));
  fb.drawString(pct, x + 8, y + 20);

  fb.setFont(&fonts::efontJA_12);
  fb.setTextColor(col(C_DIM));
  fb.setTextDatum(textdatum_t::top_right);
  fb.drawString(remaining ? "übrig" : "verbraucht", x + w - 10, y + 6);

  // Balken zeigt immer den Verbrauch
  const int bx = x + 112, by = y + 25, bw = w - 122, bh = 10;
  fb.fillRoundRect(bx, by, bw, bh, 5, col(C_LINE));
  const int fill = (int)(bw * used / 100.f);
  if (fill > 0) fb.fillRoundRect(bx, by, max(fill, bh), bh, 5, col(c));

  fb.setTextDatum(textdatum_t::top_left);
  fb.setTextColor(col(C_DIM));
  String sub;
  if (past) sub = "zurückgesetzt";
  else if (l.resets && timeValid()) sub = "Reset " + clockText(l.resets) + " · " + untilText(l.resets);
  else if (l.resets) sub = "Reset bekannt, Uhrzeit fehlt";
  fb.drawString(sub.c_str(), bx, by + 17);
}

void header(const NetView& net) {
  fb.setFont(&fonts::FreeSansBold9pt7b);
  fb.setTextDatum(textdatum_t::middle_left);
  fb.setTextColor(col(C_ACCENT));
  // kleines Sternchen als Logo
  const int cx = 12, cy = 11;
  for (int i = 0; i < 4; i++) {
    const float a = i * PI / 4;
    fb.drawWideLine(cx - 6 * cosf(a), cy - 6 * sinf(a), cx + 6 * cosf(a), cy + 6 * sinf(a), 1.2f, col(C_ACCENT));
  }
  fb.drawString("Claude Usage", 24, 11);

  fb.setFont(&fonts::efontJA_16);
  fb.setTextDatum(textdatum_t::middle_right);
  fb.setTextColor(col(C_TEXT));
  if (timeValid()) {
    struct tm t;
    const time_t now = time(nullptr);
    localtime_r(&now, &t);
    char b[8];
    snprintf(b, sizeof b, "%02d:%02d", t.tm_hour, t.tm_min);
    fb.drawString(b, W - 18, 11);
  }
  fb.fillCircle(W - 8, 11, 3, col(net.online ? C_OK : (net.ap ? C_WARN : C_BAD)));
}

void footer(const Usage& u) {
  fb.setFont(&fonts::efontJA_12);
  fb.setTextDatum(textdatum_t::bottom_left);
  fb.setTextColor(col(C_DIM));
  String s = u.model;
  if (u.hasContext) s += String(s.length() ? " · " : "") + "Kontext " + String((int)lroundf(u.context)) + " %";
  if (u.hasCost) s += String(s.length() ? " · " : "") + "$" + String(u.cost, 2);
  fb.drawString(s.c_str(), 6, H - 2);

  fb.setTextDatum(textdatum_t::bottom_right);
  String age;
  uint32_t c = C_DIM;
  if (u.restored) { age = "vor Neustart"; c = C_WARN; }
  else {
    const uint32_t a = (millis() - u.receivedMs) / 1000;
    if (a < 60) { age = "aktuell"; c = C_OK; }
    else if (a < 3600) age = "vor " + String(a / 60) + " min";
    else age = "vor " + String(a / 3600) + " h";
    if (a * 1000 >= STALE_MS) c = C_WARN;
  }
  fb.setTextColor(col(c));
  fb.drawString(age.c_str(), W - 6, H - 2);
}

void centerLines(const char* const* lines, int n, int y0) {
  fb.setTextDatum(textdatum_t::top_center);
  for (int i = 0; i < n; i++) {
    fb.setFont(i == 0 ? &fonts::efontJA_16_b : &fonts::efontJA_14);
    fb.setTextColor(col(i == 0 ? C_ACCENT : C_TEXT));
    fb.drawString(lines[i], W / 2, y0 + i * 24 + (i ? 6 : 0));
  }
}

void info(const NetView& net) {
  String l[5];
  int n = 0;
  l[n++] = "WLAN-Info";
  if (net.online) {
    l[n++] = "Netz: " + net.ssid;
    l[n++] = "http://" + net.host + ".local";
    l[n++] = "http://" + net.ip;
  } else {
    l[n++] = "nicht im Heimnetz";
  }
  if (net.ap) l[n++] = "Setup-WLAN \"" + net.apName + "\", http://" + net.apIp;
  else l[n++] = "Version " FIRMWARE_VERSION;
  const char* p[5];
  for (int i = 0; i < n; i++) p[i] = l[i].c_str();
  centerLines(p, n, 18);
}

void push() { fb.pushSprite(0, 0); }
}  // namespace

void begin() {
  pinMode(board::LCD_POWER, OUTPUT);
  digitalWrite(board::LCD_POWER, HIGH);
  lcd.init();
  lcd.setRotation(1);   // quer, Tasten links
  Preferences p;
  p.begin("cu-ui", true);
  level = p.getUChar("bl", 0) % sizeof(LEVELS);
  remaining = p.getBool("rem", false);
  p.end();
  lcd.setBrightness(LEVELS[level]);
  fb.setPsram(true);
  fb.setColorDepth(16);
  fb.createSprite(W, H);
  fb.fillScreen(col(C_BG));
  push();
}

void message(const char* a, const char* b) {
  fb.fillScreen(col(C_BG));
  const char* l[] = {a, b};
  centerLines(l, b && *b ? 2 : 1, 60);
  push();
}

void toggleRemaining() {
  remaining = !remaining;
  Preferences p;
  p.begin("cu-ui");
  p.putBool("rem", remaining);
  p.end();
}

void nextBrightness() {
  level = (level + 1) % sizeof(LEVELS);
  lcd.setBrightness(LEVELS[level]);
  Preferences p;
  p.begin("cu-ui");
  p.putUChar("bl", level);
  p.end();
}

void showInfo(uint32_t ms) { infoUntil = (millis() + ms) | 1; }

void draw(const NetView& net) {
  fb.fillScreen(col(C_BG));
  if (infoUntil && int32_t(millis() - infoUntil) >= 0) infoUntil = 0;
  const Usage u = usage::get();

  if (infoUntil) {
    info(net);
  } else if (!u.any) {
    header(net);
    if (net.online) {
      const String a = "http://" + net.host + ".local", b = "IP " + net.ip;
      const char* l[] = {"Warte auf Daten von Claude Code", a.c_str(), b.c_str(), "Statuszeile einrichten: siehe README"};
      centerLines(l, 4, 36);
    } else if (net.ap) {
      const String a = "Mit WLAN \"" + net.apName + "\" verbinden", b = "http://" + net.apIp + " öffnen";
      const char* l[] = {"WLAN einrichten", a.c_str(), b.c_str(), "dort dein Heimnetz wählen"};
      centerLines(l, 4, 36);
    } else {
      const char* l[] = {"Verbinde mit WLAN ...", net.ssid.c_str()};
      centerLines(l, 2, 60);
    }
  } else {
    header(net);
    card(24, "SESSION · 5 Stunden", u.session);
    card(89, "WOCHE · 7 Tage", u.weekly);
    footer(u);
  }
  push();
}
}  // namespace ui
