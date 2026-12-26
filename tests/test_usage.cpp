// Tests des Zeichencodes am PC, ohne Board: bash tests/run.sh
#include <stdio.h>
#include <string.h>
#include "../src/usage/samples.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)
#define CHECK_STR(a, b) do { if (strcmp(a, b)) { printf("FEHLER %s:%d: \"%s\" statt \"%s\"\n", __FILE__, __LINE__, a, b); fails++; } } while (0)

using namespace cu;
static uint16_t frame[W * H];
static const int64_t T0 = 1798711200;      // Donnerstag, 31.12.2026 10:00 UTC

static void testFormat() {
  char b[40];
  formatUntil(30, false, b, sizeof b);              CHECK_STR(b, "gleich");
  formatUntil(12 * 60, false, b, sizeof b);         CHECK_STR(b, "in 12 min");
  formatUntil(2 * 3600 + 45 * 60, false, b, sizeof b); CHECK_STR(b, "in 2 h 45 min");
  formatUntil(4 * 86400 + 21 * 3600 + 59, false, b, sizeof b); CHECK_STR(b, "in 4 T 21 h");
  formatUntil(4 * 86400 + 21 * 3600, true, b, sizeof b); CHECK_STR(b, "in 4 d 21 h");
  formatAge(5000, false, b, sizeof b);              CHECK_STR(b, "gerade eben");
  formatAge(3 * 60000, false, b, sizeof b);         CHECK_STR(b, "vor 3 min");
  formatAge(3 * 3600000, true, b, sizeof b);        CHECK_STR(b, "3 h ago");
}

static void testLocal() {
  int wd, h, m, yd;
  localParts(T0, 3600, wd, h, m, yd);
  CHECK(wd == 3 && h == 11 && m == 0);              // Donnerstag 11:00 MEZ
  localParts(0, 0, wd, h, m, yd);
  CHECK(wd == 3 && h == 0 && yd == 0);              // 1.1.1970 war ein Donnerstag
  localParts(-1, 0, wd, h, m, yd);
  CHECK(wd == 2 && h == 23 && m == 59);
}

static void testWindows() {
  Meter m;
  m.setTime(T0, 3600, true);
  Window w;
  CHECK(m.shownUsed(w) == 0);                       // fehlt: nicht erfinden
  w.valid = true; w.used = 64; w.resets = T0 + 60;
  CHECK(m.shownUsed(w) == 64);
  w.resets = T0;                                    // abgelaufen: nicht mehr als verbraucht zeigen
  CHECK(m.shownUsed(w) == 0);
  w.used = 140; w.resets = 0;
  CHECK(m.shownUsed(w) == 100);
}

static void testScreens() {
  Meter m;
  m.setTime(T0, 3600, true);
  CHECK(m.screen() == Screen::Connecting);
  applySample(m, S_NOWIFI, T0, 1000);
  CHECK(m.screen() == Screen::Setup);
  applySample(m, S_NONE, T0, 1000);
  CHECK(m.screen() == Screen::Waiting);
  applySample(m, S_LOW, T0, 1000);
  CHECK(m.screen() == Screen::Usage);
  CHECK(!m.stale(1000 + STALE_MS - 1));
  CHECK(m.stale(1000 + STALE_MS));
  applySample(m, S_OLD, T0, 50000000);
  CHECK(m.stale(50000000));
  Data d = m.data();
  d.restored = true;
  m.setData(d, 50000000);
  CHECK(m.stale(50000000));
}

static void testRender() {
  Meter m;
  m.setTime(T0, 3600, true);
  applySample(m, S_LOW, T0, 1000);
  CHECK(m.render(frame, 1000));
  CHECK(!m.render(frame, 1500));                    // nichts geändert: nicht neu zeichnen
  CHECK(m.render(frame, 1000 + 60000));             // „vor 1 min“
  m.setTime(T0 + 60, 3600, true);
  CHECK(m.render(frame, 1000 + 60000));             // Uhrzeit und Countdown
  char t[768];
  m.text(61000, t, sizeof t);
  CHECK(strstr(t, "in 2 h 44 min"));
  // Jedes Beispiel in beiden Sprachen und mit Info zeichnen, ohne über den Rand zu schreiben
  for (int s = 0; s < SAMPLE_COUNT; s++)
    for (int l = 0; l < 2; l++)
      for (int f = 0; f < 8; f++) {
        Meter k;
        k.set.set(P_LANG, l);
        k.setTime(T0, 3600, true);
        applySample(k, s, T0, 1000);
        k.setFetch(Fetch(f), T0 + 600);
        CHECK(k.render(frame, 1000));
        k.showInfo(1000, 30000);
        CHECK(k.render(frame, 1001));
      }
}

static void testPress() {
  Meter m;
  m.setTime(T0, 3600, true);
  CHECK(m.press(Key::Boot, false, 0) == -1 && m.infoOn());           // BOOT kurz: WLAN-Info
  CHECK(m.press(Key::Boot, false, 0) == -1 && !m.infoOn());          // nochmal: wieder zu
  const int b = m.set[P_BRIGHT];
  CHECK(m.press(Key::Key, false, 0) == P_BRIGHT && m.set[P_BRIGHT] == 100 && b == 80);
  CHECK(m.press(Key::Key, false, 0) == P_BRIGHT && m.set[P_BRIGHT] == 5);
  CHECK(m.press(Key::Key, true, 0) == -1);          // KEY lang ist frei
  CHECK(m.press(Key::Boot, true, 0) == -1 && m.infoOn());
  CHECK(m.press(Key::Key, false, 0) == -1 && !m.infoOn());   // erst die Info schließen
  m.showInfo(0, 100);
  m.render(frame, 200);
  CHECK(!m.infoOn());
}

static void testNight() {
  Meter m;
  m.set.set(P_NIGHT, 1);
  m.setTime(T0 + 12 * 3600, 3600, true);            // 23:00
  CHECK(m.night() && m.backlight() == m.set[P_NBRIGHT]);
  m.setTime(T0 - 5 * 3600, 3600, true);             // 06:00: vorbei
  CHECK(!m.night() && m.backlight() == m.set[P_BRIGHT]);
  m.setTime(T0 + 12 * 3600, 3600, false);           // ohne Uhrzeit nie
  CHECK(!m.night());
  m.set.set(P_BRIGHT, 1000);
  CHECK(m.set[P_BRIGHT] == 100);
}

int main() {
  testFormat();
  testLocal();
  testWindows();
  testScreens();
  testRender();
  testPress();
  testNight();
  if (fails) { printf("%d Fehler\n", fails); return 1; }
  printf("Alle Tests bestanden\n");
}
