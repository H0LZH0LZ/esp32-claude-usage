// Feste Vorgaben. Was man im Betrieb ändern kann, steht in usage/settings.h.
#pragma once
#include <stdint.h>

#define FIRMWARE_VERSION "0.1.0"
// Grundversion, die letzte Stelle zählt der Bau selbst hoch: tools/version.py
#ifdef BUILD_VERSION
#define VERSION_TEXT_(x) #x
#define VERSION_TEXT(x) VERSION_TEXT_(x)
#undef FIRMWARE_VERSION
#define FIRMWARE_VERSION VERSION_TEXT(BUILD_VERSION)
#endif

static constexpr const char* AP_NAME      = "Claude-Usage";       // Setup-WLAN
static constexpr const char* HOST_DEFAULT = "claude-usage";       // http://claude-usage.local
static constexpr const char* NTP_DEFAULT  = "de.pool.ntp.org";
static constexpr const char* NTP_FALLBACK = "pool.ntp.org";

static constexpr uint32_t FRAME_MS      = 100;                    // höchstens 10 Bilder/s, gezeichnet wird nur bei Änderung

// Eigene Abfrage mit Token (src/fetch.cpp), Zeiten in Sekunden
static constexpr const char* USAGE_URL  = "https://api.anthropic.com/api/oauth/usage";
static constexpr uint32_t FETCH_EVERY_S = 10 * 60;                // regelmäßig
static constexpr uint32_t FETCH_MIN_S   = 2 * 60;                 // nie öfter, auch nicht von Hand
static constexpr uint32_t PC_QUIET_S    = 5 * 60;                 // kommen Werte vom PC, so lange nicht selbst fragen

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS = 30;
static constexpr uint32_t BTN_LONG_MS     = 700;
