// WLAN, Setup-WLAN, Uhrzeit aus dem Netz und die Web-Schnittstelle.
#pragma once
#include "ui.h"

namespace net {
void begin();
void loop(uint32_t now);
void openSetup();          // Setup-WLAN für 5 Minuten öffnen
ui::NetView view();
}
