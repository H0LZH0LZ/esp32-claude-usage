// Liest Werte aus JSON: die Statuszeile von Claude Code (POST /update) und die Antwort von
// /api/oauth/usage (eigene Abfrage). Fehlende Felder behalten den Wert aus base.
#pragma once
#include <Arduino.h>
#include "usage/meter.h"

namespace feed {
// false = kein JSON oder keine bekannten Felder; error sagt warum (ohne Inhalt der Anfrage)
bool parse(const char* json, size_t len, const cu::Data& base, cu::Data& out, String& error);
}
