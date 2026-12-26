// Letzter Stand der Nutzung, wie ihn die Statuszeile von Claude Code schickt.
#pragma once
#include <Arduino.h>
#include <time.h>

struct Limit {
  bool   valid  = false;
  float  used   = 0;   // Prozent verbraucht
  time_t resets = 0;   // Unix-Zeit des Zurücksetzens, 0 = unbekannt
};

struct Usage {
  bool     any = false;        // schon einmal Daten bekommen
  bool     restored = false;   // nur der gespeicherte Stand von vor dem Neustart
  uint32_t receivedMs = 0;     // millis() beim Empfang
  Limit    session;            // 5-Stunden-Fenster
  Limit    weekly;             // 7-Tage-Fenster
  bool     hasContext = false;
  float    context = 0;        // Kontext in Prozent
  bool     hasCost = false;
  float    cost = 0;           // geschätzte Kosten der Sitzung in USD
  char     model[32] = "";
};

namespace usage {
// Nimmt das JSON der Statuszeile (oder eine eigene, kleinere Form) entgegen.
// Felder, die fehlen, behalten ihren alten Wert. false = kein gültiges JSON.
bool parse(const char* json, size_t len, String& error);
Usage get();          // Kopie, threadsicher
String toJson();      // aktueller Stand für /api/state
void load();          // letzten Stand aus dem Flash
void saveIfDue();     // höchstens alle 10 Minuten in den Flash
}
