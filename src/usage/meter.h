// Die Anzeige ohne Hardware: bekommt Werte, Uhrzeit, WLAN-Zustand und Tastendrücke und zeichnet das Bild.
// Firmware, PC-Tests und Browser-Demo benutzen genau diese Klasse.
#pragma once
#include "canvas.h"
#include "settings.h"

namespace cu {

// Ein Limit-Fenster (5 Stunden oder 7 Tage)
struct Window {
  bool    valid = false;
  float   used = 0;          // Prozent verbraucht
  int64_t resets = 0;        // Unix-Zeit des Zurücksetzens, 0 = unbekannt
};

// Was zuletzt vom PC kam
struct Data {
  bool     any = false;      // überhaupt schon Werte
  bool     example = false;  // Testwerte von der Einstellungsseite
  bool     restored = false; // nur der gespeicherte Stand von vor dem Neustart
  uint32_t at = 0;           // Zeitpunkt des Empfangs (now von render), nicht bei restored
  Window   session, week;
  bool     hasExtra = false; // Zusatz-Budget in Prozent, falls bekannt
  float    extra = 0;
  bool     hasContext = false;
  float    context = 0;      // Kontext in Prozent
  bool     hasCost = false;
  float    cost = 0;         // geschätzte Kosten der Sitzung in USD
  char     model[32] = "";
};

struct Net {
  bool online = false, ap = false;
  char ssid[33] = "", ip[16] = "", host[40] = "";        // Heimnetz
  char apName[24] = "", apPass[64] = "", apIp[16] = "";  // Setup-WLAN
};

// Eigene Abfrage des Boards (mit Token), falls eingerichtet
enum class Fetch : uint8_t { Off, Ok, Busy, Expired, Rejected, Throttled, Offline, Error };

enum class Key : uint8_t { Boot, Key };
enum class Screen : uint8_t { Setup, Connecting, Waiting, Usage };

constexpr uint32_t STALE_MS = 15 * 60000;   // ab hier gelten Werte als alt

class Meter {
public:
  Settings set;                             // Änderungen greifen beim nächsten render()

  void setData(const Data& d, uint32_t now);
  const Data& data() const { return data_; }
  void setNet(const Net& n) { net_ = n; }
  // Zustand der eigenen Abfrage; retry: Unix-Zeit des nächsten Versuchs, 0 = unbekannt
  void setFetch(Fetch f, int64_t retry = 0) { fetch_ = f; retry_ = retry; }
  Fetch fetch() const { return fetch_; }
  const Net& net() const { return net_; }
  // Uhrzeit: Unix-Sekunden und Abstand der Ortszeit zu UTC in Sekunden. valid = false: noch unbekannt
  void setTime(int64_t unix, int32_t offset, bool valid);

  // BOOT kurz: WLAN-Info, lang: WLAN-Info und Setup-WLAN. KEY kurz: Helligkeit.
  // Rückgabe: geänderte Einstellung (Param) oder -1. Das Setup-WLAN zu BOOT lang öffnet die Firmware.
  int  press(Key key, bool longPress, uint32_t now);
  void showInfo(uint32_t now, uint32_t ms);
  bool infoOn() const { return infoOn_; }

  bool render(uint16_t* frame, uint32_t now);  // true, wenn sich das Bild geändert hat
  bool night() const;
  int  backlight() const;                   // Beleuchtung in % für die aktuelle Uhrzeit

  // Für Tests offen
  Screen screen() const;
  bool   stale(uint32_t now) const;
  float  shownUsed(const Window& w) const;  // 0, wenn das Fenster schon abgelaufen ist
  void   text(uint32_t now, char* out, size_t size) const;   // alle sichtbaren Texte, eine Zeile je Element

private:
  void drawUsage(Canvas& c, uint32_t now) const;
  void drawCard(Canvas& c, int y, const char* title, const Window& w, bool old, uint32_t now) const;
  bool pulsing(uint32_t now) const;   // ein Balken ist fast voll und pulsiert
  void drawCenter(Canvas& c, const char* const* lines, int n) const;
  void drawInfo(Canvas& c) const;
  void drawToast(Canvas& c) const;
  void header(Canvas& c) const;
  bool fetchProblem(char* out, size_t size) const;   // Text, wenn die eigene Abfrage hakt
  void toast(const char* text, int bar, uint32_t now);
  bool en() const { return set[P_LANG] == 1; }

  Data     data_;
  Net      net_;
  Fetch    fetch_ = Fetch::Off;
  int64_t  retry_ = 0;
  int64_t  unix_ = 0;
  int32_t  offset_ = 0;
  bool     timeValid_ = false;
  char     toast_[40] = "";
  int      toastBar_ = -1;
  uint32_t toastUntil_ = 0;
  bool     toastOn_ = false;
  bool     infoOn_ = false;
  uint32_t infoUntil_ = 0;
  char     last_[768] = "";                 // zuletzt gezeichneter Inhalt
  bool     drawn_ = false;
};

// Hilfen, auch für Tests
void formatUntil(int64_t seconds, bool en, char* out, size_t size);   // "in 2 h 45 min"
void formatAge(uint32_t ms, bool en, char* out, size_t size);         // "vor 3 min"
// Ortszeit aus Unix-Zeit: Wochentag 0 = Montag
void localParts(int64_t unix, int32_t offset, int& weekday, int& hour, int& minute, int& yday);

}  // namespace cu
