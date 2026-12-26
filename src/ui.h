// Zeichnet die Anzeige (320 x 170, quer) in einen Puffer und schiebt ihn aufs Display.
#pragma once
#include <Arduino.h>

namespace ui {
struct NetView {
  bool   online = false;   // im Heimnetz
  bool   ap = false;       // Setup-WLAN offen
  String ssid, ip, host, apName, apIp;
};

void begin();
void draw(const NetView& net);
void toggleRemaining();         // verbraucht <-> übrig
void nextBrightness();
void showInfo(uint32_t ms);     // WLAN-Info einblenden
void message(const char* line1, const char* line2 = "");  // beim Start
}
