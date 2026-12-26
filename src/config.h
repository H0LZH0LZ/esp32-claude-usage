// Feste Vorgaben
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

static constexpr const char* AP_NAME   = "Claude-Usage";             // Setup-WLAN
static constexpr const char* HOST_NAME = "claude-usage";             // http://claude-usage.local
static constexpr const char* NTP_1     = "de.pool.ntp.org";
static constexpr const char* NTP_2     = "pool.ntp.org";
static constexpr const char* TZ_INFO   = "CET-1CEST,M3.5.0,M10.5.0/3"; // Deutschland mit Sommerzeit

static constexpr uint32_t FRAME_MS     = 250;      // Anzeige neu zeichnen
static constexpr uint32_t STALE_MS     = 15 * 60000; // ab hier gelten die Werte als alt (grau)

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS = 30;
static constexpr uint32_t BTN_LONG_MS     = 700;
