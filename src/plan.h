// Zeitplan der eigenen Abfrage, ohne Arduino, damit tests/test_plan.cpp ihn am PC prüfen kann.
// Zeiten in Unix-Sekunden. Regeln: alle FETCH_EVERY_S, nie öfter als FETCH_MIN_S, 429 mit
// retry-after befolgen (auch gegen „Jetzt abfragen“), 401/403 erst nach einer Stunde, sonst 10, 20, 30 min.
#pragma once
#include <stdint.h>
#include "config.h"

namespace plan {
static constexpr int64_t REJECTED_S   = 60 * 60;
static constexpr int64_t RETRY_MAX_S  = 24 * 60 * 60;   // unsinnig lange Pausen begrenzen

// Nächste Abfrage nach einem Versuch. misses = Fehlversuche in Folge, diesen schon mitgezählt.
// retryAfter = Wert des Kopfes retry-after in Sekunden, 0 = fehlt oder kein Zahlenwert.
inline int64_t next(int code, long retryAfter, int misses, int64_t now) {
  int64_t wait;
  if (code == 200) wait = FETCH_EVERY_S;
  else if (code == 401 || code == 403) wait = REJECTED_S;
  else if (code == 429) wait = retryAfter > 0 ? retryAfter : 10 * 60;
  else wait = 60 * (misses < 3 ? 10 * (misses < 1 ? 1 : misses) : 30);
  if (wait < int64_t(FETCH_MIN_S)) wait = FETCH_MIN_S;
  if (wait > RETRY_MAX_S) wait = RETRY_MAX_S;
  return now + wait;
}

// Jetzt fragen? asked = „Jetzt abfragen“ oder neues Token, pcAt = letzte Werte vom PC (0 = nie),
// lastCode = Ergebnis des letzten Versuchs.
inline bool due(int64_t now, int64_t last, int64_t nextAt, int lastCode, bool asked, int64_t pcAt) {
  // Werte aus der Zukunft (Uhr zurückgestellt, alter Stand nach Neustart) nicht ewig warten lassen
  if (last > now) last = 0;
  if (nextAt > now + RETRY_MAX_S) nextAt = now;
  const bool throttled = lastCode == 429 && now < nextAt;
  if (asked && !throttled && now - last >= int64_t(FETCH_MIN_S)) return true;
  const bool pcFresh = pcAt && now - pcAt < int64_t(PC_QUIET_S);
  return !pcFresh && now >= nextAt && now - last >= int64_t(FETCH_MIN_S);
}
}  // namespace plan
