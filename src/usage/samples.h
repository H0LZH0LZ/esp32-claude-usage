// Erfundene Werte für Demo, Tests, Vorschaubilder und den Knopf „Testwerte“ der Einstellungsseite.
#pragma once
#include "meter.h"

namespace cu {

enum Sample : uint8_t { S_LOW, S_HIGH, S_FULL, S_OLD, S_NONE, S_NOWIFI, SAMPLE_COUNT };

// Setzt Werte und WLAN-Zustand passend zum Beispiel. unix: aktuelle Uhrzeit, now: Millisekunden wie bei render()
void applySample(Meter& m, int sample, int64_t unix, uint32_t now);
// Nur die Werte, als Beispiel gekennzeichnet
Data sampleData(int sample, int64_t unix);
// WLAN wie im Heimnetz der Demo
Net sampleNet(bool online);

}  // namespace cu
