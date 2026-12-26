// Liest Werte aus JSON: die Statuszeile von Claude Code (POST /update) und die Antwort von
// /api/oauth/usage (eigene Abfrage). Fehlende Felder behalten den Wert aus base.
#pragma once
#include <Arduino.h>
#include "usage/meter.h"

namespace feed {
// false = kein JSON oder keine bekannten Felder; error sagt warum (ohne Inhalt der Anfrage)
bool parse(const char* json, size_t len, const cu::Data& base, cu::Data& out, String& error);

// Token aus dem Eingabefeld: das Token selbst oder der Inhalt von .credentials.json
// ({"claudeAiOauth":{"accessToken":…,"expiresAt":…}}). Entfernt „Bearer “, Anführungszeichen und
// „CLAUDE_CODE_OAUTH_TOKEN=“. Ein Refresh-Token wird nie übernommen. exp = Ablauf in Unix-Sekunden, 0 = unbekannt.
enum class TokenResult { Ok, Invalid, Refresh, ApiKey };
TokenResult token(const String& text, String& tok, int64_t& exp);
}
