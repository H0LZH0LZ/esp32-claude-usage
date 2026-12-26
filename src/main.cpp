// Claude-Nutzungsanzeige für das LILYGO T-Display-S3 (ESP32-S3, 1,9"-Display 320x170).
//
//   usage/      die Anzeige ohne Hardware: Zeichencode, Einstellungen (auch für Tests und Demo)
//   app.h       gemeinsamer Zustand beider Kerne      net.cpp    WLAN
//   main.cpp    Display, Tasten, Uhrzeit, Speichern   web.cpp    Einstellungsseite, /update
//   fetch.cpp   eigene Abfrage mit Token              feed.cpp   JSON lesen
//
// BOOT kurz: verbraucht oder übrig · lang: WLAN-Info anzeigen, Setup-WLAN öffnen
// KEY  kurz: Helligkeit            · lang: frei
#include <Preferences.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <atomic>
#include "app.h"
#include "button.h"
#include "config.h"
#include "fetch.h"
#include "lgfx_config.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "timezones.h"
#include "web.h"

static LGFX              lcd;
static cu::Meter         anzeige;
static Button            bootButton(board::BTN_BOOT), keyButton(board::BTN_KEY);
static SemaphoreHandle_t mutex;
static uint16_t*         picture = nullptr;
static uint32_t          pictureNumber = 1;
static uint32_t          unsaved = 0, changedAt = 0;      // ein Bit je Param
static bool              dataUnsaved = false;
static uint32_t          dataSavedAt = 0;
static cu::Data          realData;                 // letzte echte Werte, nie die Testwerte
static float             rate = 0;
static String            ntpServer;             // nur vom Netzwerk-Kern benutzt
static char              ntpBuffer[64];                   // SNTP merkt sich nur den Zeiger
static std::atomic<uint8_t>  source{0};
static std::atomic<uint32_t> syncedAt{0};
static std::atomic<bool>     ntpFirst{false};      // erste Zeit aus dem Internet, Protokoll schreibt networkTask

namespace app {
Lock::Lock()  { xSemaphoreTake(mutex, portMAX_DELAY); }
Lock::~Lock() { xSemaphoreGive(mutex); }

cu::Meter& meter()       { return anzeige; }
uint16_t*  frame()       { return picture; }
uint32_t   frameNumber() { return pictureNumber; }
float      fps()         { return rate; }

void changed(int param) {
  unsaved |= 1u << param;
  changedAt = millis();
}
void set(int param, int value) {
  const int old = anzeige.set[param];
  anzeige.set.set(param, value);
  if (anzeige.set[param] != old) changed(param);
}

void data(const cu::Data& d) {
  anzeige.setData(d, millis());
  if (!d.example) { realData = d; dataUnsaved = true; }
}

// Letzte echte Limits für einen Neustart merken, höchstens alle 10 Minuten (schont den Flash).
// now = 0: sofort, vor einem Neustart
static void saveData(uint32_t now) {
  cu::Data d;
  {
    Lock lock;
    if (!dataUnsaved || (now && dataSavedAt && now - dataSavedAt < 600000)) return;
    dataUnsaved = false;
    dataSavedAt = now ? now : millis();
    d = realData;
  }
  Preferences p;
  p.begin("cu-data");
  p.putBytes("s", &d.session, sizeof(d.session));
  p.putBytes("w", &d.week, sizeof(d.week));
  p.putString("m", d.model);
  p.end();
}

static void loadData() {
  cu::Data d;
  Preferences p;
  p.begin("cu-data");          // schreibend, siehe fetch::begin
  const bool ok = p.getBytes("s", &d.session, sizeof(d.session)) == sizeof(d.session) &&
                  p.getBytes("w", &d.week, sizeof(d.week)) == sizeof(d.week);
  p.getString("m", d.model, sizeof(d.model));
  p.end();
  if (!ok || !(d.session.valid || d.week.valid)) return;
  d.any = d.restored = true;
  anzeige.setData(d, 0);
}

// Erst speichern, wenn 1,5 s Ruhe ist: beim Schieben eines Reglers kommen viele Werte.
// now = 0: alles Vorgemerkte sofort, vor einem Neustart
void saveSoon(uint32_t now) {
  saveData(now);
  uint32_t mask;
  cu::Settings copy;
  {
    Lock lock;
    if (!unsaved || (now && now - changedAt < 1500)) return;
    mask = unsaved;
    unsaved = 0;
    copy = anzeige.set;
  }
  Preferences p;
  p.begin("cu-set");
  for (int i = 0; i < cu::PARAM_COUNT; i++) if (mask >> i & 1) p.putShort(cu::PARAMS[i].key, copy[i]);
  p.end();
}

String host() { return names::base(); }
String ntp()  { return ntpServer; }

static void putString(const char* key, const String& value) {
  Preferences p;
  p.begin("cu-set");
  p.putString(key, value);
  p.end();
}

static bool validName(const String& s, size_t max) {
  if (!s.length() || s.length() > max || s[0] == '-' || s[s.length() - 1] == '-') return false;
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (!isalnum(uint8_t(c)) && c != '-' && c != '.' && c != ':') return false;
  }
  return true;
}

static void startNtp() {
  strlcpy(ntpBuffer, ntpServer.c_str(), sizeof(ntpBuffer));
#if ESP_IDF_VERSION_MAJOR >= 5   // Arduino-Core 3.x (Arduino IDE)
  esp_sntp_stop();
  esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
  esp_sntp_setservername(0, ntpBuffer);
  esp_sntp_setservername(1, NTP_FALLBACK);
  esp_sntp_init();
#else                            // Arduino-Core 2.x (PlatformIO)
  sntp_stop();
  sntp_setoperatingmode(SNTP_OPMODE_POLL);
  sntp_setservername(0, ntpBuffer);
  sntp_setservername(1, NTP_FALLBACK);
  sntp_init();
#endif
}

bool setHost(const String& name) {
  if (!names::set(name)) return false;
  logbook::add("Name im Netz: %s.local", names::base().c_str());
  return true;
}

bool setNtp(const String& server) {
  if (!validName(server, sizeof(ntpBuffer) - 1)) return false;
  ntpServer = server;
  putString("ntp", server);
  startNtp();
  return true;
}

void setClock(double unixMs) {
  const timeval tv = {time_t(unixMs / 1000), suseconds_t(fmod(unixMs, 1000) * 1000)};
  settimeofday(&tv, nullptr);
  source = uint8_t(TimeSource::Phone);
  logbook::add("Uhrzeit vom Browser übernommen");
}

TimeSource timeSource() { return TimeSource(source.load()); }
uint32_t   lastSync()   { return syncedAt; }

void factoryReset() {
  for (const char* space : {"cu-set", "cu-wifi", "cu-token", "cu-data"}) {
    Preferences p;
    p.begin(space);
    p.clear();
    p.end();
  }
  names::erase();
  ESP.restart();
}
}  // namespace app

// Läuft in der Aufgabe von lwIP mit kleinem Stack: nur Merker setzen, nichts schreiben oder formatieren
static void onNtp(timeval* tv) {
  source = uint8_t(app::TimeSource::Internet);
  if (!syncedAt) ntpFirst = true;
  syncedAt = uint32_t(tv->tv_sec);
}

// WLAN und Weboberfläche auf Kern 0: Auch eine langsame Anfrage bremst die Anzeige nicht
static void networkTask(void*) {
  net::begin(HOST_DEFAULT);
  sntp_set_time_sync_notification_cb(onNtp);
  app::startNtp();
  web::begin();
  fetch::begin();
  for (;;) {
    const uint32_t now = millis();
    net::loop(now);
    web::loop();
    app::saveSoon(now);
    if (ntpFirst.exchange(false)) logbook::add("Uhrzeit aus dem Internet erhalten");
    delay(2);
  }
}

// Unix-Zeit und Abstand der Ortszeit zu UTC für die eingestellte Zeitzone
static void readTime() {
  static int zone = -1;
  if (zone != anzeige.set[cu::P_TZ]) {
    zone = anzeige.set[cu::P_TZ];
    setenv("TZ", TIMEZONES[zone].posix, 1);
    tzset();
  }
  const time_t t = time(nullptr);
  tm local, utc;
  localtime_r(&t, &local);
  gmtime_r(&t, &utc);
  int days = local.tm_yday - utc.tm_yday;
  if (days > 1) days = -1;                // Jahreswechsel
  if (days < -1) days = 1;
  const int32_t offset = days * 86400 + (local.tm_hour - utc.tm_hour) * 3600 + (local.tm_min - utc.tm_min) * 60;
  anzeige.setTime(t, offset, t > 1700000000);
}

static void press(cu::Key key, ButtonEvent e, uint32_t now) {
  if (e == ButtonEvent::None) return;
  const bool isLong = e == ButtonEvent::Long;
  if (key == cu::Key::Boot && isLong) net::requestAp();
  app::Lock lock;
  const int param = anzeige.press(key, isLong, now);
  if (param >= 0) app::changed(param);
}

void setup() {
  Serial.begin(115200);
  pinMode(board::LCD_POWER, OUTPUT);      // Display-Versorgung einschalten
  digitalWrite(board::LCD_POWER, HIGH);
  mutex = xSemaphoreCreateMutex();
  logbook::begin();

  Preferences p;
  p.begin("cu-set");
  for (int i = 0; i < cu::PARAM_COUNT; i++) anzeige.set.set(i, p.getShort(cu::PARAMS[i].key, cu::PARAMS[i].def));
  ntpServer = p.getString("ntp", NTP_DEFAULT);
  p.end();
  app::loadData();

  lcd.init();
  lcd.setRotation(anzeige.set[cu::P_ROT] ? 3 : 1);
  lcd.fillScreen(TFT_BLACK);
  lcd.setBrightness(0);                   // wird in loop() sanft hochgefahren

  // 106 KB im internen RAM, vor dem WLAN reserviert; zur Not im PSRAM
  const size_t size = size_t(cu::W) * cu::H * 2;
  picture = static_cast<uint16_t*>(heap_caps_calloc(1, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!picture) picture = static_cast<uint16_t*>(ps_calloc(1, size));
  logbook::add("Claude-Nutzungsanzeige " FIRMWARE_VERSION ", PSRAM %u KB frei", unsigned(ESP.getFreePsram() / 1024));
  if (!picture) logbook::add("FEHLER: kein Speicher für das Bild");

  bootButton.begin();
  keyButton.begin();
  xTaskCreatePinnedToCore(networkTask, "network", 12288, nullptr, 1, nullptr, 0);
}

void loop() {
  const uint32_t now = millis();
  press(cu::Key::Boot, bootButton.poll(now), now);
  press(cu::Key::Key, keyButton.poll(now), now);

  static uint32_t lastFrame = 0;
  if (!picture || now - lastFrame < FRAME_MS) { delay(1); return; }
  lastFrame = now;

  static int rotation = -1;
  int  target;
  bool draw;
  {
    app::Lock lock;
    readTime();
    // Zeit erst hier lesen: Kern 0 kann eben neue Werte mit späterem millis() abgelegt haben
    draw = anzeige.render(picture, millis());
    if (draw) pictureNumber++;
    target = 255 * anzeige.backlight() / 100;
    if (rotation != anzeige.set[cu::P_ROT]) {
      rotation = anzeige.set[cu::P_ROT];
      lcd.setRotation(rotation ? 3 : 1);
      draw = true;
    }
  }
  if (draw) lcd.pushImage(0, 0, cu::W, cu::H, reinterpret_cast<const lgfx::rgb565_t*>(picture));

  static int light = 0;                   // Helligkeit gleitend nachführen
  if (light != target) {
    const int step = max(1, abs(target - light) / 8);
    light += light < target ? step : -step;
    lcd.setBrightness(light);
  }

  static uint32_t frames = 0, since = 0;
  frames += draw;
  if (now - since >= 5000) {
    app::Lock lock;
    rate = frames * 1000.0f / (now - since);
    frames = 0;
    since = now;
  }
}
