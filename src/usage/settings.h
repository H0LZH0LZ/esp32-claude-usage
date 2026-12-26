// Einstellungen der Anzeige. Diese Tabelle gilt für Firmware, Einstellungsseite und Demo;
// Grenzen und Standardwerte stehen nur hier. Gespeichert wird unter dem Schlüssel.
#pragma once
#include <stdint.h>

namespace cu {

enum Param : uint8_t { P_REMAIN, P_LANG, P_BRIGHT, P_NIGHT, P_NFROM, P_NTO, P_NBRIGHT, P_ROT, P_TZ, PARAM_COUNT };

constexpr int TZ_COUNT = 24;   // Tabelle: src/timezones.h (prüft die Anzahl selbst)

struct ParamInfo { const char* key; int16_t min, max, def; };   // key: höchstens 15 Zeichen (NVS)

static const ParamInfo PARAMS[PARAM_COUNT] = {
  {"remain",   0, 1, 0},               // 0 verbraucht, 1 übrig anzeigen
  {"lang",     0, 1, 0},               // 0 Deutsch, 1 Englisch
  {"bright",   5, 100, 80},            // Display-Beleuchtung, %
  {"night",    0, 1, 0},               // Nachtabsenkung
  {"nfrom",    0, 1439, 22 * 60},      // ... von, Minuten seit Mitternacht
  {"nto",      0, 1439, 6 * 60},       // ... bis
  {"nbright",  1, 100, 10},            // ... Helligkeit, %
  {"rot",      0, 1, 0},               // 1 = um 180° gedreht
  {"tz",       0, TZ_COUNT - 1, 0},
};

struct Settings {
  int16_t v[PARAM_COUNT];
  Settings() { reset(); }
  void reset() { for (int i = 0; i < PARAM_COUNT; i++) v[i] = PARAMS[i].def; }
  void set(int i, long x) {
    v[i] = int16_t(x < PARAMS[i].min ? PARAMS[i].min : x > PARAMS[i].max ? PARAMS[i].max : x);
  }
  int operator[](int i) const { return v[i]; }
};

}  // namespace cu
