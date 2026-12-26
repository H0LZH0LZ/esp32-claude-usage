#include "meter.h"
#include <initializer_list>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "fonts.h"

namespace cu {
namespace {

const Rgb BG = {6, 6, 8}, CARD_T = {22, 19, 18}, CARD_B = {14, 12, 12}, LINE = {150, 80, 34};   // Karten mit dünnem orangem Rand
// Orange als einzige Akzentfarbe, Text weiß oder grau
const Rgb TEXT = {240, 240, 245}, MUTE = {150, 150, 162}, ACC = {255, 140, 46}, TRACK = {44, 36, 33};
const Rgb BAR_LOW = {255, 206, 150}, BAR_HIGH = {238, 98, 16};   // Balken: hell- bis dunkelorange
const Rgb OK = MUTE, WARN = ACC, BAD = ACC;
constexpr float PULSE_FROM = 90;      // ab hier pulsiert der Balken
constexpr uint32_t PULSE_MS = 2400;   // eine Periode, langsam

constexpr uint32_t TOAST_MS = 1400, INFO_MS = 30000;
constexpr int BRIGHT_STEPS[] = {5, 10, 25, 50, 75, 100};

const char* const DAYS[2][7] = {{"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"}, {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"}};

Rgb levelColor(float used) { return mix(BAR_LOW, BAR_HIGH, used < 0 ? 0 : used > 100 ? 1 : used / 100); }
// Helligkeit beim Pulsieren: 0,55 bis 1, weich
float pulse(uint32_t now) { return 0.775f + 0.225f * cosf(float(now % PULSE_MS) * 6.2831853f / PULSE_MS); }

// Oberkante der Großbuchstaben bzw. Ziffern statt Oberkante der Zeile: so stehen Schriften verschiedener Größe bündig
int capOffset(const Font& f) {
  const Glyph* g = f.find('0');
  return g ? g->y : 0;
}
void capText(Canvas& c, const Font& f, int x, int y, const char* s, Rgb col) { c.text(f, x, y - capOffset(f), s, col); }
void capRight(Canvas& c, const Font& f, int right, int y, const char* s, Rgb col) { capText(c, f, right - c.textWidth(f, s), y, s, col); }
void capCenter(Canvas& c, const Font& f, int y, const char* s, Rgb col) { capText(c, f, (W - c.textWidth(f, s)) / 2, y, s, col); }
int capHeight(const Font& f) {
  const Glyph* g = f.find('0');
  return g ? g->h : f.ascent;
}

void add(char*& p, char* end, const char* fmt, const char* a = "", const char* b = "") {
  if (p >= end) return;
  const int n = snprintf(p, size_t(end - p), fmt, a, b);
  if (n > 0) p += n < end - p ? n : end - p - 1;
}

}  // namespace

void localParts(int64_t unix, int32_t offset, int& weekday, int& hour, int& minute, int& yday) {
  const int64_t t = unix + offset;
  int64_t days = t / 86400, rest = t % 86400;
  if (rest < 0) { rest += 86400; days--; }
  weekday = int(((days % 7) + 7 + 3) % 7);       // 1.1.1970 war ein Donnerstag
  hour = int(rest / 3600);
  minute = int(rest / 60 % 60);
  yday = int(days);
}

void formatUntil(int64_t s, bool en, char* out, size_t size) {
  if (s < 60) { snprintf(out, size, "%s", en ? "in a moment" : "gleich"); return; }
  const long m = long(s / 60), h = m / 60, d = h / 24;
  if (d > 0)      snprintf(out, size, en ? "in %ld d %ld h" : "in %ld T %ld h", d, h % 24);
  else if (h > 0) snprintf(out, size, "in %ld h %ld min", h, m % 60);
  else            snprintf(out, size, "in %ld min", m);
}

void formatAge(uint32_t ms, bool en, char* out, size_t size) {
  const uint32_t s = ms / 1000, m = s / 60, h = m / 60;
  if (s < 60)       snprintf(out, size, "%s", en ? "just now" : "gerade eben");
  else if (m < 60)  snprintf(out, size, en ? "%u min ago" : "vor %u min", unsigned(m));
  else if (h < 48)  snprintf(out, size, en ? "%u h ago" : "vor %u h", unsigned(h));
  else              snprintf(out, size, en ? "%u d ago" : "vor %u T", unsigned(h / 24));
}

void Meter::setData(const Data& d, uint32_t now) {
  data_ = d;
  data_.at = now;
}

void Meter::setTime(int64_t unix, int32_t offset, bool valid) {
  unix_ = unix;
  offset_ = offset;
  timeValid_ = valid;
}

Screen Meter::screen() const {
  if (data_.any) return Screen::Usage;
  if (net_.online) return Screen::Waiting;
  if (net_.ap) return Screen::Setup;
  return Screen::Connecting;
}

bool Meter::stale(uint32_t now) const { return data_.restored || now - data_.at >= STALE_MS; }

float Meter::shownUsed(const Window& w) const {
  if (!w.valid) return 0;
  if (w.resets && timeValid_ && unix_ >= w.resets) return 0;      // Fenster abgelaufen
  return clampf(w.used, 0, 100);
}

bool Meter::night() const {
  if (!set[P_NIGHT] || !timeValid_) return false;
  int wd, h, m, yd;
  localParts(unix_, offset_, wd, h, m, yd);
  const int a = set[P_NFROM], b = set[P_NTO], x = h * 60 + m;
  if (a == b) return false;
  return a < b ? x >= a && x < b : x >= a || x < b;                // über Mitternacht hinweg
}

int Meter::backlight() const { return set[night() ? P_NBRIGHT : P_BRIGHT]; }

bool Meter::fetchProblem(char* out, size_t size) const {
  const bool e = en();
  switch (fetch_) {
    case Fetch::Expired:  snprintf(out, size, "%s", e ? "Token expired" : "Token abgelaufen"); return true;
    case Fetch::Rejected: snprintf(out, size, "%s", e ? "Token rejected" : "Token abgelehnt"); return true;
    case Fetch::Offline:  snprintf(out, size, "%s", e ? "Server not reachable" : "Server nicht erreichbar"); return true;
    case Fetch::Error:    snprintf(out, size, "%s", e ? "Unexpected answer" : "Unerwartete Antwort"); return true;
    case Fetch::Throttled:
      if (retry_ && timeValid_ && retry_ > unix_) {
        int wd, h, m, yd;
        localParts(retry_, offset_, wd, h, m, yd);
        snprintf(out, size, e ? "Paused until %02d:%02d" : "Pause bis %02d:%02d", h, m);
      } else snprintf(out, size, "%s", e ? "Paused by the server" : "Pause vom Server");
      return true;
    default: return false;
  }
}

void Meter::toast(const char* text, int bar, uint32_t now) {
  snprintf(toast_, sizeof(toast_), "%s", text);
  toastBar_ = bar;
  toastUntil_ = now + TOAST_MS;
  toastOn_ = true;
}

void Meter::showInfo(uint32_t now, uint32_t ms) {
  infoOn_ = true;
  infoUntil_ = now + ms;
}

int Meter::press(Key key, bool longPress, uint32_t now) {
  if (key == Key::Boot && longPress) { showInfo(now, INFO_MS); return -1; }
  if (infoOn_) { infoOn_ = false; return -1; }                     // erst die Info schließen
  if (longPress) return -1;                                        // KEY lang: frei
  if (key == Key::Boot) {
    set.set(P_REMAIN, !set[P_REMAIN]);
    toast(set[P_REMAIN] ? (en() ? "Showing: remaining" : "Anzeige: übrig") : (en() ? "Showing: used" : "Anzeige: verbraucht"), -1, now);
    return P_REMAIN;
  }
  // Helligkeit: nächste Stufe, ganz oben wieder von vorn; nachts die der Nachtabsenkung
  const int p = night() ? P_NBRIGHT : P_BRIGHT;
  int next = BRIGHT_STEPS[0];
  for (int b : BRIGHT_STEPS) if (b > set[p]) { next = b; break; }
  set.set(p, next);
  char t[40];
  snprintf(t, sizeof(t), "%s %d %%", p == P_NBRIGHT ? (en() ? "Night brightness" : "Helligkeit nachts") : (en() ? "Brightness" : "Helligkeit"), next);
  toast(t, next, now);
  return p;
}

// Alle sichtbaren Texte und Werte. Ändert sich nichts daran, muss nicht neu gezeichnet werden.
void Meter::text(uint32_t now, char* out, size_t size) const {
  char* p = out;
  char* end = out + size;
  *out = 0;
  const bool e = en();
  char b[64];
  if (infoOn_) add(p, end, "info|%s|%s|", net_.online ? net_.ip : "-", net_.ap ? net_.apName : "-");
  if (toastOn_) { snprintf(b, sizeof(b), "%d", toastBar_); add(p, end, "toast|%s|%s|", toast_, b); }
  int wd = 0, h = 0, m = 0, yd = 0;
  if (timeValid_) localParts(unix_, offset_, wd, h, m, yd);
  snprintf(b, sizeof(b), "%d|%02d:%02d|%d|%d|%d|", int(screen()), h, m, timeValid_, net_.online, net_.ap);
  add(p, end, "%s%s", b);
  switch (screen()) {
    case Screen::Setup:      add(p, end, "%s|%s|", net_.apName, net_.apPass); add(p, end, "%s|", net_.apIp); break;
    case Screen::Connecting: add(p, end, "%s|", net_.ssid); break;
    case Screen::Waiting:    add(p, end, "%s|%s|", net_.host, net_.ip); break;
    case Screen::Usage: {
      const Window* ws[2] = {&data_.session, &data_.week};
      for (const Window* w : ws) {
        snprintf(b, sizeof(b), "%d|%d|%d|", w->valid, int(shownUsed(*w) * 10), set[P_REMAIN]);
        add(p, end, "%s", b);
        if (w->valid && w->resets && timeValid_ && unix_ < w->resets) {
          formatUntil(w->resets - unix_, e, b, sizeof(b));
          add(p, end, "%s|", b);
        }
      }
      snprintf(b, sizeof(b), "%d|%d|%d|%d|%d|%d|", data_.hasContext, int(data_.context), data_.hasCost, int(data_.cost * 100),
               data_.hasExtra, int(data_.extra));
      add(p, end, "%s%s|", b, data_.model);
      if (!data_.restored) formatAge(now - data_.at, e, b, sizeof(b)); else b[0] = 0;
      add(p, end, "%s|%s|", b, stale(now) ? "old" : "new");
      add(p, end, "%s|", data_.example ? "ex" : "");
      break;
    }
  }
  char f[48];
  if (fetchProblem(f, sizeof(f))) add(p, end, "%s|", f);
  // Pulsieren: Phase in 20 Stufen, damit neu gezeichnet wird
  if (pulsing(now)) {
    char ph[8];
    snprintf(ph, sizeof(ph), "p%u|", unsigned(now % PULSE_MS * 20 / PULSE_MS));
    add(p, end, "%s", ph);
  }
  snprintf(b, sizeof(b), "f%d|lang%d", int(fetch_), set[P_LANG]);
  add(p, end, "%s", b);
}

bool Meter::pulsing(uint32_t now) const {
  if (infoOn_ || screen() != Screen::Usage || stale(now)) return false;
  for (const Window* w : {&data_.session, &data_.week})
    if (w->valid && shownUsed(*w) >= PULSE_FROM && !(w->resets && timeValid_ && unix_ >= w->resets)) return true;
  return false;
}

bool Meter::render(uint16_t* frame, uint32_t now) {
  if (toastOn_ && int32_t(now - toastUntil_) >= 0) toastOn_ = false;
  if (infoOn_ && int32_t(now - infoUntil_) >= 0) infoOn_ = false;
  char t[sizeof(last_)];
  text(now, t, sizeof(t));
  if (drawn_ && !strcmp(t, last_)) return false;
  strcpy(last_, t);
  drawn_ = true;

  Canvas c(frame);
  c.fill(0, 0, W, H, BG);
  if (infoOn_) drawInfo(c);
  else {
    const bool e = en();
    switch (screen()) {
      case Screen::Usage: drawUsage(c, now); break;
      case Screen::Waiting: {
        char a[64], b[40];
        snprintf(a, sizeof(a), "http://%s.local", net_.host);
        snprintf(b, sizeof(b), "IP %s", net_.ip);
        header(c);
        char f[48];
        if (fetch_ == Fetch::Busy || fetch_ == Fetch::Ok) {
          const char* l[] = {e ? "Fetching values …" : "Frage Werte ab …", a};
          drawCenter(c, l, 2);
        } else if (fetchProblem(f, sizeof(f))) {
          const char* l[] = {f, e ? "Enter a new token on the board's page:" : "Neues Token auf der Seite des Boards:", a};
          drawCenter(c, l, 3);
        } else {
          const char* l[] = {e ? "Waiting for data" : "Warte auf Werte", e ? "Enter a token or connect a PC:" : "Token eintragen oder PC verbinden:", a, b};
          drawCenter(c, l, 4);
        }
        break;
      }
      case Screen::Setup: {
        char a[64], b[80], d[48];
        snprintf(a, sizeof(a), e ? "Join the Wi-Fi “%s”" : "Mit dem WLAN „%s“ verbinden", net_.apName);
        if (net_.apPass[0]) snprintf(b, sizeof(b), e ? "Password: %s" : "Passwort: %s", net_.apPass);
        else snprintf(b, sizeof(b), "%s", e ? "No password" : "Ohne Passwort");
        snprintf(d, sizeof(d), e ? "then open http://%s" : "dann http://%s öffnen", net_.apIp);
        const char* l[] = {e ? "Set up Wi-Fi" : "WLAN einrichten", a, b, d};
        header(c);
        drawCenter(c, l, 4);
        break;
      }
      case Screen::Connecting: {
        const char* l[] = {e ? "Connecting to Wi-Fi …" : "Verbinde mit WLAN …", net_.ssid};
        header(c);
        drawCenter(c, l, net_.ssid[0] ? 2 : 1);
        break;
      }
    }
  }
  if (toastOn_) drawToast(c);
  return true;
}

void Meter::header(Canvas& c) const {
  capText(c, FONT_M, 8, 5, en() ? "Claude usage" : "Claude-Nutzung", ACC);
  // WLAN-Striche: orange verbunden, grau ohne Verbindung
  for (int i = 0; i < 4; i++) {
    const float h = 4.f + 3 * i;
    c.roundRect(float(W - 26 + 5 * i), 18 - h, 3, h, 1, net_.online ? ACC : TRACK, net_.online ? ACC : TRACK);
  }
  int right = W - 34;
  if (timeValid_) {
    int wd, h, m, yd;
    localParts(unix_, offset_, wd, h, m, yd);
    char b[8];
    snprintf(b, sizeof(b), "%02d:%02d", h, m);
    capRight(c, FONT_M, right, 5, b, TEXT);
    right -= c.textWidth(FONT_M, b) + 10;
  }
  if (screen() == Screen::Usage && data_.example) {
    const char* s = en() ? "EXAMPLE" : "BEISPIEL";
    const int w = c.textWidth(FONT_S, s) + 12;
    c.roundRect(float(right - w), 3, float(w), 17, 4, ACC, ACC);
    capText(c, FONT_S, right - w + 6, 7, s, BG);
  }
}

void Meter::drawCard(Canvas& c, int y, const char* title, const Window& w, bool old, uint32_t now) const {
  const bool e = en();
  c.roundRect(4, float(y), W - 8, 62, 8, LINE, LINE);
  c.roundRect(5, float(y + 1), W - 10, 60, 7, CARD_T, CARD_B);
  capText(c, FONT_S, 14, y + 8, title, MUTE);

  if (!w.valid) {
    capText(c, FONT_BIG, 14, y + 22, "–", MUTE);
    capText(c, FONT_M, 14 + c.textWidth(FONT_BIG, "100%") + 10, y + 30, e ? "no data" : "keine Angabe", MUTE);
    return;
  }
  const bool past = w.resets && timeValid_ && unix_ >= w.resets;
  const float used = shownUsed(w);
  const bool remain = set[P_REMAIN];
  Rgb col = old ? MUTE : levelColor(used);
  if (!old && !past && used >= PULSE_FROM) col = mix(BG, col, pulse(now));
  capRight(c, FONT_S, W - 14, y + 8, remain ? (e ? "remaining" : "übrig") : (e ? "used" : "verbraucht"), MUTE);

  char pct[8];
  snprintf(pct, sizeof(pct), "%d%%", int(remain ? 100 - used + .5f : used + .5f));
  capText(c, FONT_BIG, 13, y + 22, pct, old ? MUTE : ACC);

  // Balken zeigt immer den Verbrauch
  // Balken beginnt rechts von „100%“
  const float bx = float(14 + c.textWidth(FONT_BIG, "100%") + 10), by = float(y + 25), bw = W - 14 - bx, bh = 10;
  c.roundRect(bx, by, bw, bh, 5, TRACK, TRACK);
  if (used > 0) c.roundRect(bx, by, bw * used / 100 < bh ? bh : bw * used / 100, bh, 5, col, col);

  char sub[64] = "";
  if (past) snprintf(sub, sizeof(sub), "%s", e ? "window has reset" : "zurückgesetzt");
  else if (w.resets && timeValid_) {
    int wd, h, m, yd, nwd, nh, nm, nyd;
    localParts(w.resets, offset_, wd, h, m, yd);
    localParts(unix_, offset_, nwd, nh, nm, nyd);
    char when[16], until[32];
    if (yd == nyd) snprintf(when, sizeof(when), "%02d:%02d", h, m);
    else snprintf(when, sizeof(when), "%s %02d:%02d", DAYS[e][wd], h, m);
    formatUntil(w.resets - unix_, e, until, sizeof(until));
    snprintf(sub, sizeof(sub), "%s %s · %s", e ? "Resets" : "Reset", when, until);
  } else if (!w.resets && used <= 0) snprintf(sub, sizeof(sub), "%s", e ? "no window running" : "läuft gerade nicht");
  else if (w.resets) snprintf(sub, sizeof(sub), "%s", e ? "reset time: clock not set yet" : "Reset: Uhrzeit fehlt noch");
  capText(c, FONT_S, int(bx), y + 44, sub, MUTE);
}

void Meter::drawUsage(Canvas& c, uint32_t now) const {
  const bool e = en(), old = stale(now);
  header(c);
  drawCard(c, 24, e ? "SESSION · 5 hours" : "SESSION · 5 Stunden", data_.session, old, now);
  drawCard(c, 89, e ? "WEEK · 7 days" : "WOCHE · 7 Tage", data_.week, old, now);

  char b[32], age[48];
  Rgb ageCol = MUTE;
  if (fetchProblem(age, sizeof(age))) ageCol = WARN;
  else if (data_.restored) { snprintf(age, sizeof(age), "%s", e ? "from before restart" : "Stand vor Neustart"); ageCol = WARN; }
  else {
    formatAge(now - data_.at, e, b, sizeof(b));
    snprintf(age, sizeof(age), "%s%s", old ? (e ? "as of " : "Stand ") : "", b);
    ageCol = old ? ACC : MUTE;
  }
  capRight(c, FONT_S, W - 8, 157, age, ageCol);

  // Links so viele Angaben, wie neben die rechte passen; die hinteren fallen zuerst weg
  char items[4][32];
  int n = 0;
  if (data_.model[0]) snprintf(items[n++], 32, "%s", data_.model);
  if (data_.hasContext) snprintf(items[n++], 32, e ? "context %d %%" : "Kontext %d %%", int(data_.context + .5f));
  if (data_.hasExtra) snprintf(items[n++], 32, "Extra %d %%", int(data_.extra + .5f));
  if (data_.hasCost) snprintf(items[n++], 32, "$%.2f", double(data_.cost));
  const int room = W - 16 - c.textWidth(FONT_S, age) - 12;
  for (; n > 0; n--) {
    char left[140] = "";
    for (int i = 0; i < n; i++) {
      if (i) strcat(left, " · ");
      strcat(left, items[i]);
    }
    if (c.textWidth(FONT_S, left) <= room) { capText(c, FONT_S, 8, 157, left, MUTE); break; }
  }
}

void Meter::drawCenter(Canvas& c, const char* const* lines, int n) const {
  // Erste Zeile groß, Abstände gleichmäßig zwischen Kopfzeile und unterem Rand
  int total = capHeight(FONT_L) + (n - 1) * capHeight(FONT_M);
  const int top = 24, gap = (H - top - total) / (n + 1);
  int y = top + gap;
  for (int i = 0; i < n; i++) {
    // Zu breite Zeilen in der kleinen Schrift
    const Font& f = !i ? FONT_L : c.textWidth(FONT_M, lines[i]) <= W - 12 ? FONT_M : FONT_S;
    capCenter(c, f, y + (capHeight(FONT_M) - capHeight(f)) / 2, lines[i], i ? TEXT : ACC);
    y += capHeight(FONT_M) - capHeight(f);
    y += capHeight(f) + gap;
  }
}

void Meter::drawInfo(Canvas& c) const {
  const bool e = en();
  struct Line { const char* label; char value[72]; } l[6];
  int n = 0;
  auto row = [&](const char* label, const char* fmt, const char* a, const char* b = "") {
    if (n == 6) return;
    l[n].label = label;
    snprintf(l[n].value, sizeof(l[n].value), fmt, a, b);
    n++;
  };
  if (net_.online) {
    row(e ? "Home network" : "Heimnetz", "%s", net_.ssid);
    row(e ? "Address" : "Adresse", "%s.local", net_.host);
    row("IP", "%s", net_.ip);
  }
  if (net_.ap) {
    row(e ? "Setup Wi-Fi" : "Setup-WLAN", "%s", net_.apName);
    row(e ? "Password" : "Passwort", "%s", net_.apPass[0] ? net_.apPass : e ? "none" : "keins");
    row(e ? "Page" : "Seite", "http://%s", net_.apIp);
  }
  if (!n) row("WLAN", "%s", e ? "connecting …" : "verbinde …");
  capCenter(c, FONT_L, 12, e ? "Wi-Fi info" : "WLAN-Info", ACC);
  const int rowH = 22, top = 46 + (6 - n) * rowH / 2;
  for (int i = 0; i < n; i++) {
    capText(c, FONT_M, 20, top + i * rowH, l[i].label, MUTE);
    capText(c, FONT_M, 124, top + i * rowH, l[i].value, TEXT);
  }
}

void Meter::drawToast(Canvas& c) const {
  const int w = c.textWidth(FONT_M, toast_) + 32 > 200 ? c.textWidth(FONT_M, toast_) + 32 : 200;
  const int h = toastBar_ >= 0 ? 50 : 34, x = (W - w) / 2, y = H - h - 10;
  c.roundRect(float(x - 1), float(y - 1), float(w + 2), float(h + 2), 9, LINE, LINE);
  c.roundRect(float(x), float(y), float(w), float(h), 8, CARD_T, CARD_T);
  capCenter(c, FONT_M, y + 11, toast_, TEXT);
  if (toastBar_ >= 0) {
    c.roundRect(float(x + 16), float(y + 33), float(w - 32), 6, 3, TRACK, TRACK);
    c.roundRect(float(x + 16), float(y + 33), (w - 32) * toastBar_ / 100.f, 6, 3, ACC, ACC);
  }
}

}  // namespace cu
