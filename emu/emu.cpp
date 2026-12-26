// Browser-Demo: bindet den unveränderten Zeichencode der Firmware (src/usage) an JavaScript an.
// Gebaut von tools/build_web.sh, benutzt über web/usage-view.js. Alle Werte sind erfunden (usage/samples.cpp).
#include "../src/timezones.h"
#include "../src/usage/samples.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static cu::Meter anzeige;
static uint16_t  frame[cu::W * cu::H];
static uint32_t  rgba[cu::W * cu::H];
static int64_t   unixNow = 0;

EXPORT(params) int params_() { return cu::PARAM_COUNT; }
EXPORT(key) const char* key_(int i) { return cu::PARAMS[i].key; }
EXPORT(limit) int limit_(int i, int what) {   // 0 kleinster, 1 größter, 2 Standardwert
  return what == 0 ? cu::PARAMS[i].min : what == 1 ? cu::PARAMS[i].max : cu::PARAMS[i].def;
}
EXPORT(get) int get_(int i) { return anzeige.set[i]; }
EXPORT(set) void set_(int i, int v) { anzeige.set.set(i, v); }
EXPORT(zones) int zones_() { return cu::TZ_COUNT; }
EXPORT(zone) const char* zone_(int i) { return TIMEZONES[i].name; }
EXPORT(backlight) int backlight_() { return anzeige.backlight(); }

// Unix-Sekunden und Abstand der Ortszeit zu UTC in Sekunden
EXPORT(time) void time_(double unix, int offset) {
  unixNow = int64_t(unix);
  anzeige.setTime(unixNow, offset, true);
}
// Beispiel aus usage/samples.h; example = 1: mit dem Schild BEISPIEL
EXPORT(sample) void sample_(int kind, int example, double now) {
  cu::applySample(anzeige, kind, unixNow, uint32_t(now));
  cu::Data d = anzeige.data();
  d.example = example != 0;
  anzeige.setData(d, d.at);
}
// Zustand der eigenen Abfrage (cu::Fetch), retry in Unix-Sekunden
EXPORT(fetch) void fetch_(int state, double retry) { anzeige.setFetch(cu::Fetch(state), int64_t(retry)); }
EXPORT(age) double age_(double now) {   // Sekunden seit den letzten Werten, -1 = keine
  return anzeige.data().any ? (uint32_t(now) - anzeige.data().at) / 1000.0 : -1;
}

EXPORT(press) int press_(int key, int longPress, double now) {
  return anzeige.press(key ? cu::Key::Key : cu::Key::Boot, longPress != 0, uint32_t(now));
}

EXPORT(frame) const uint32_t* frame_(double now) {   // 0, wenn sich nichts geändert hat
  if (!anzeige.render(frame, uint32_t(now))) return nullptr;
  for (int i = 0; i < cu::W * cu::H; i++) {
    const cu::Rgb c = cu::unpack(frame[i]);
    rgba[i] = 0xFF000000u | uint32_t(c.b) << 16 | uint32_t(c.g) << 8 | c.r;
  }
  return rgba;
}
