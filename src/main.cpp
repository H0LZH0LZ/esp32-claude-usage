// Claude-Nutzungsanzeige für das LILYGO T-Display-S3.
// Claude Code schickt über seine Statuszeile die Nutzung per WLAN an /update,
// das Board zeigt 5-Stunden- und Wochenlimit samt Reset-Zeit.
#include <Arduino.h>
#include "board.h"
#include "button.h"
#include "config.h"
#include "net.h"
#include "ui.h"
#include "usage.h"

Button btnBoot(board::BTN_BOOT), btnKey(board::BTN_KEY);

void setup() {
  Serial.begin(115200);
  ui::begin();
  ui::message("Claude Usage", "Version " FIRMWARE_VERSION);
  usage::load();
  btnBoot.begin();
  btnKey.begin();
  net::begin();
}

void loop() {
  const uint32_t now = millis();
  net::loop(now);

  switch (btnBoot.poll(now)) {
    case ButtonEvent::Short: ui::toggleRemaining(); break;
    case ButtonEvent::Long:  net::openSetup(); ui::showInfo(15000); break;
    default: break;
  }
  switch (btnKey.poll(now)) {
    case ButtonEvent::Short: ui::nextBrightness(); break;
    case ButtonEvent::Long:  ui::showInfo(15000); break;
    default: break;
  }

  static uint32_t lastFrame = 0;
  static bool dirty = true;
  if (dirty || now - lastFrame >= FRAME_MS) {
    lastFrame = now;
    dirty = false;
    ui::draw(net::view());
  }
  usage::saveIfDue();
  delay(5);
}
