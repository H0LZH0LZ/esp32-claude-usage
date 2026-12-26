// Eigene Abfrage des Boards: fragt mit dem eingetragenen Token regelmäßig die Nutzung bei
// api.anthropic.com ab, damit das Board auch ohne PC Werte hat. Läuft in einer eigenen Aufgabe auf
// Kern 0, damit eine langsame Verbindung weder das Display noch die Einstellungsseite aufhält.
//
// Das Token liegt nur im NVS des Boards. Es wird nie angezeigt, nie ins Protokoll geschrieben und
// nie über die Schnittstelle herausgegeben.
#pragma once
#include <Arduino.h>

namespace fetch {
void begin();

bool   hasToken();
// Speichert ein Token. Nimmt das Token selbst oder den Inhalt von .credentials.json
// ({"claudeAiOauth":{"accessToken":…,"expiresAt":…}}). Leer = löschen.
// Ergebnis für die Seite: "ok", "invalid", "refresh" (Refresh-Token, nie benutzt), "apikey" (API-Schlüssel passt nicht)
const char* setToken(const String& text);
int64_t expiresAt();          // Unix-Sekunden, 0 = unbekannt
void   requestNow();          // bald abfragen, frühestens FETCH_MIN_S nach der letzten
void   pcDelivered();         // Werte kamen vom PC: eine Weile nicht selbst fragen

struct Status {
  int      code = 0;          // letzter HTTP-Status, 0 = noch keine Abfrage, -1 = keine Verbindung
  int64_t  last = 0;          // Unix-Zeit der letzten Abfrage
  int64_t  lastOk = 0;        // ... der letzten erfolgreichen
  int64_t  next = 0;          // ... der nächsten geplanten
};
Status status();
}
