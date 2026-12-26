// Prüft den Zeitplan der eigenen Abfrage (src/plan.h) am PC
#include <cstdio>
#include "../src/plan.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main() {
  const int64_t T = 1798711200;
  // nächste Abfrage
  CHECK(plan::next(200, 0, 0, T) == T + 600);
  CHECK(plan::next(401, 0, 1, T) == T + 3600);
  CHECK(plan::next(403, 0, 5, T) == T + 3600);
  CHECK(plan::next(429, 900, 1, T) == T + 900);          // retry-after befolgen
  CHECK(plan::next(429, 0, 1, T) == T + 600);            // fehlt: 10 min
  CHECK(plan::next(429, 5, 1, T) == T + 120);            // nie öfter als alle 2 min
  CHECK(plan::next(429, 999999, 1, T) == T + 86400);     // höchstens einen Tag
  CHECK(plan::next(500, 0, 1, T) == T + 600);            // 10, 20, dann 30 min
  CHECK(plan::next(-1, 0, 2, T) == T + 1200);
  CHECK(plan::next(-1, 0, 3, T) == T + 1800);
  CHECK(plan::next(502, 0, 9, T) == T + 1800);

  // jetzt fragen?
  CHECK(plan::due(T, 0, 0, 0, false, 0));                         // noch nie gefragt
  CHECK(!plan::due(T, T - 60, T + 540, 200, false, 0));           // wartet auf next
  CHECK(plan::due(T, T - 600, T, 200, false, 0));                 // next erreicht
  CHECK(!plan::due(T, T - 60, T + 540, 200, true, 0));            // von Hand, aber erst vor 1 min
  CHECK(plan::due(T, T - 120, T + 480, 200, true, 0));            // von Hand nach 2 min
  CHECK(!plan::due(T, T - 300, T + 600, 429, true, 0));           // Pause des Servers gilt auch von Hand
  CHECK(plan::due(T, T - 900, T, 429, true, 0));                  // Pause vorbei
  CHECK(!plan::due(T, T - 600, T, 200, false, T - 60));           // PC liefert gerade
  CHECK(plan::due(T, T - 600, T, 200, false, T - 300));           // PC seit 5 min still
  CHECK(plan::due(T, T - 300, T + 300, 200, true, T - 10));       // von Hand trotz PC

  // neues Token (next = 0) fragt trotzdem nicht öfter als alle 2 min
  CHECK(!plan::due(T, T - 30, 0, 0, false, 0));
  CHECK(!plan::due(T, T - 30, 0, 0, true, 0));
  CHECK(plan::due(T, T - 120, 0, 0, true, 0));
  // Werte aus der Zukunft blockieren nicht
  CHECK(plan::due(T, T + 3600, 0, 200, false, 0));
  CHECK(plan::due(T, T - 600, T + 400000, 200, false, 0));

  if (fails) { printf("%d Fehler\n", fails); return 1; }
  printf("Zeitplan der Abfrage: alle Tests bestanden\n");
  return 0;
}
