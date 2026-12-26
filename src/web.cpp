#include "web.h"
#include <WebServer.h>
#include <WiFi.h>
#include "app.h"
#include "fetch.h"
#include "feed.h"
#include "usage/samples.h"
#include "config.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "timezones.h"
#include "webpage.h"

// Auf Stufe „Verbose“ schreibt WebServer alle Formularfelder auf die serielle Schnittstelle, auch das Token
#if defined(CORE_DEBUG_LEVEL) && CORE_DEBUG_LEVEL >= 5
#warning "Core Debug Level Verbose: Das Token erscheint beim Speichern im seriellen Protokoll. Für den Betrieb niedriger stellen."
#endif

namespace web {
namespace {
WebServer server(80);
uint16_t* shot = nullptr;                    // Kopie des Bildes, damit das Senden niemanden aufhält
uint32_t  pcAt = 0;                          // millis() der letzten Werte vom PC, 0 = noch nie
bool      reconnectPending = false, restartPending = false, resetPending = false;
uint32_t  pendingAt = 0;
constexpr size_t SHOT_SIZE = size_t(cu::W) * cu::H * 2;

String quote(const String& s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (uint8_t(c) < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  return o + '"';
}

void json(const String& s) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}
void result(const char* code) { json(String("{\"r\":\"") + code + "\"}"); }   // Text dazu hat die Seite

// Ändernde Anfragen nur von der eigenen Seite annehmen, nicht von fremden Webseiten im selben Browser
void onPost(const char* path, void (*handler)()) {
  server.on(path, HTTP_POST, [handler] {
    const String origin = server.header("Origin");
    if (origin.length() && origin != "http://" + server.hostHeader()) { server.send(403, "text/plain", "origin"); return; }
    handler();
  });
}

void sendConfig(const char* bad = "") {
  cu::Settings s;
  { app::Lock lock; s = app::meter().set; }
  String j = "{\"p\":{";
  j.reserve(1500);
  for (int i = 0; i < cu::PARAM_COUNT; i++) {
    const cu::ParamInfo& p = cu::PARAMS[i];
    if (i) j += ',';
    j += String('"') + p.key + "\":[" + s[i] + ',' + p.min + ',' + p.max + ',' + p.def + ']';
  }
  j += "},\"host\":" + quote(app::host()) + ",\"ntp\":" + quote(app::ntp()) + ",\"bad\":\"" + bad + "\",\"zones\":[";
  for (int i = 0; i < cu::TZ_COUNT; i++) j += String(i ? ",\"" : "\"") + TIMEZONES[i].name + '"';
  json(j + "]}");
}

void postConfig() {
  {
    app::Lock lock;
    for (int i = 0; i < cu::PARAM_COUNT; i++)
      if (server.hasArg(cu::PARAMS[i].key)) app::set(i, int(constrain(server.arg(cu::PARAMS[i].key).toInt(), -1L, 32767L)));
  }
  const char* bad = "";
  if (server.hasArg("host") && !app::setHost(server.arg("host"))) bad = "host";
  if (server.hasArg("ntp") && !app::setNtp(server.arg("ntp"))) bad = "ntp";
  sendConfig(bad);
}

void postDefaults() {
  {
    app::Lock lock;
    for (int i = 0; i < cu::PARAM_COUNT; i++) if (i != cu::P_LANG) app::set(i, cu::PARAMS[i].def);
  }
  logbook::add("Einstellungen auf Standard zurückgesetzt");
  sendConfig();
}

void postPress() {
  const bool boot = server.arg("key") == "boot", isLong = server.arg("long") == "1";
  if (boot && isLong) net::requestAp();
  {
    app::Lock lock;
    const int param = app::meter().press(boot ? cu::Key::Boot : cu::Key::Key, isLong, millis());
    if (param >= 0) app::changed(param);
  }
  sendConfig();
}

void sendScreen() {
  uint32_t number;
  {
    app::Lock lock;
    number = app::frameNumber();
    if (!shot || !app::frame() || strtoul(server.arg("since").c_str(), nullptr, 10) == number) number = 0;
    else memcpy(shot, app::frame(), SHOT_SIZE);
  }
  server.sendHeader("Cache-Control", "no-store");
  if (!number) { server.send(204, "text/plain", ""); return; }
  server.sendHeader("X-Frame", String(number));
  server.send_P(200, "application/octet-stream", reinterpret_cast<const char*>(shot), SHOT_SIZE);
}

void postTime() {
  const double ms = server.arg("t").toDouble();
  const bool known = time(nullptr) > 1700000000;         // sonst hat die Uhrzeit aus dem Internet Vorrang
  if (ms < 1.7e12 || ms > 4.1e12) { result("invalid"); return; }
  if (!known || server.arg("force") == "1") app::setClock(ms);
  result("ok");
}

void sendStatus() {
  const bool on = net::online();
  char clock[40] = "";
  float fps;
  bool  night;
  cu::Data d;
  {
    app::Lock lock;
    fps = app::fps();
    night = app::meter().night();
    d = app::meter().data();
  }
  const time_t t = time(nullptr);
  if (t > 1700000000) {
    tm local;
    localtime_r(&t, &local);
    strftime(clock, sizeof(clock), "%Y-%m-%d %H:%M:%S", &local);
  }
  const fetch::Status f = fetch::status();
  const uint32_t sync = app::lastSync();
  String j = "{" + names::json() + ",\"online\":" + (on ? 1 : 0) + ",\"ssid\":" + quote(on ? WiFi.SSID() : String()) +
             ",\"ip\":\"" + (on ? WiFi.localIP().toString() : String()) + "\",\"rssi\":" + (on ? WiFi.RSSI() : 0) +
             ",\"ap\":" + (net::apOn() ? 1 : 0) + ",\"appass\":" + (net::apPass().length() ? 1 : 0) +
             ",\"fps\":" + String(fps, 1) + ",\"heap\":" + ESP.getFreeHeap() / 1024 + ",\"psram\":" + ESP.getFreePsram() / 1024 +
             ",\"up\":" + millis() / 1000 + ",\"night\":" + (night ? 1 : 0) + ",\"src\":" + int(app::timeSource()) +
             ",\"sync\":" + (sync ? int(t - sync) : -1) +
             ",\"v\":\"" FIRMWARE_VERSION "\",\"time\":\"" + clock + "\"" +
             // Werte: Alter in Sekunden (-1 = keine, -2 = nur der Stand vor dem Neustart) und woher
             ",\"age\":" + (!d.any ? -1 : d.restored ? -2 : int((millis() - d.at) / 1000)) + ",\"example\":" + (d.example ? 1 : 0) +
             ",\"pc\":" + (pcAt ? int((millis() - pcAt) / 1000) : -1) +
             // Eigene Abfrage; das Token selbst gibt es hier nie
             ",\"token\":" + (fetch::hasToken() ? 1 : 0) + ",\"texp\":" + String((double)fetch::expiresAt(), 0) +
             ",\"fcode\":" + f.code + ",\"flast\":" + (f.last ? int(t - f.last) : -1) + ",\"fok\":" + (f.lastOk ? int(t - f.lastOk) : -1) +
             ",\"fnext\":" + (f.next ? int(f.next - t) : -1) + ",\"nets\":[";
  for (int i = 0; i < net::count(); i++) j += (i ? "," : "") + quote(net::ssid(i));
  json(j + "]}");
}

// Adresse des Boards so, wie der PC es erreicht hat (Host der Anfrage), sonst die IP.
// Nur harmlose Zeichen, denn sie landet in einem Skript, das der PC ausführt.
String boardUrl() {
  String h = server.hostHeader();
  bool ok = h.length() > 0 && h.length() < 64;
  for (size_t i = 0; ok && i < h.length(); i++) {
    const char c = h[i];
    ok = isalnum((unsigned char)c) || c == '.' || c == '-' || c == ':';
  }
  if (!ok) h = WiFi.localIP().toString();
  return "http://" + h;
}

void sendScript(const uint8_t* text, bool withAddress) {
  String s(reinterpret_cast<const char*>(text));
  if (withAddress) s.replace("@@BOARD@@", boardUrl());
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain; charset=utf-8", s);
}

// POST /update: JSON der Statuszeile von Claude Code (oder die Antwort von /api/oauth/usage)
void postUpdate() {
  const String& body = server.arg("plain");
  cu::Data base, d;
  {
    app::Lock lock;
    base = app::meter().data();
  }
  String err;
  if (!body.length() || !feed::parse(body.c_str(), body.length(), base, d, err)) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":" + quote(body.length() ? err : String("leer")) + "}");
    return;
  }
  {
    app::Lock lock;
    app::data(d);
  }
  if (!pcAt) logbook::add("Erste Werte vom PC (%s)", server.client().remoteIP().toString().c_str());
  pcAt = millis() | 1;
  fetch::pcDelivered();
  server.send(200, "application/json", "{\"ok\":true}");
}

// Testwerte, auf dem Display als Beispiel gekennzeichnet
void postExample() {
  const int kind = constrain(int(server.arg("kind").toInt()), 0, int(cu::S_FULL));
  {
    app::Lock lock;
    app::data(cu::sampleData(kind, time(nullptr)));
  }
  result("ok");
}

// Erster Aufruf startet die Suche, weitere (mit ?poll) holen das Ergebnis ab
void sendScan() {
  if (!server.hasArg("poll")) net::startScan();
  if (net::scanning()) { json("{\"running\":1}"); return; }
  String j = "{\"running\":0,\"networks\":[";
  for (int i = 0; i < net::foundCount(); i++) {
    const net::Found& f = net::found(i);
    j += String(i ? "," : "") + "{\"ssid\":" + quote(f.ssid) + ",\"rssi\":" + f.rssi + ",\"open\":" + (f.open ? 1 : 0) + "}";
  }
  json(j + "]}");
}

void soon(bool& what) { what = true; pendingAt = millis() + 500; }   // erst antworten

void postWifi() {
  String ssid = server.arg("ssid");
  ssid.trim();
  if (!net::validNet(ssid, server.arg("pw"))) { result("invalid"); return; }
  if (!net::add(ssid, server.arg("pw"))) { result("full"); return; }
  result("ok");
  soon(reconnectPending);
}

void postWifiDelete() {
  const String ssid = server.arg("ssid");
  const bool current = net::online() && WiFi.SSID() == ssid;
  if (!net::remove(ssid)) { result("notfound"); return; }
  result("ok");
  if (current) soon(reconnectPending);
}
}  // namespace

void begin() {
  shot = static_cast<uint16_t*>(ps_malloc(SHOT_SIZE));
  static const char* const HEADERS[] = {"Origin"};
  server.collectHeaders(const_cast<const char**>(HEADERS), 1);
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char*>(PAGE_GZ), PAGE_GZ_LEN);
  });
  server.on("/font.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", reinterpret_cast<const char*>(FONT_WOFF2), FONT_WOFF2_LEN);
  });
  // Skripte für den PC: curl -fsSL http://claude-usage.local/install.sh | bash
  server.on("/install.sh", HTTP_GET, [] { sendScript(PC_INSTALL_SH, true); });
  server.on("/install.ps1", HTTP_GET, [] { sendScript(PC_INSTALL_PS1, true); });
  server.on("/pc/statusline.sh", HTTP_GET, [] { sendScript(PC_STATUSLINE_SH, false); });
  server.on("/pc/statusline.ps1", HTTP_GET, [] { sendScript(PC_STATUSLINE_PS1, false); });
  server.on("/api/config", HTTP_GET, [] { sendConfig(); });
  server.on("/api/screen", HTTP_GET, sendScreen);
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/scan", HTTP_GET, sendScan);
  server.on("/api/log", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain; charset=utf-8", logbook::text());
  });
  onPost("/api/config", postConfig);
  onPost("/update", postUpdate);
  onPost("/api/example", postExample);
  onPost("/api/token", [] { result(fetch::setToken(server.arg("token"))); });
  onPost("/api/fetch", [] { fetch::requestNow(); result(fetch::hasToken() ? "ok" : "notoken"); });
  onPost("/api/defaults", postDefaults);
  onPost("/api/press", postPress);
  onPost("/api/time", postTime);
  onPost("/api/wifi", postWifi);
  onPost("/api/wifi/delete", postWifiDelete);
  onPost("/api/appass", [] { result(net::setApPass(server.arg("pw")) ? "ok" : "invalid"); });
  onPost("/api/restart", [] { result("ok"); soon(restartPending); });
  onPost("/api/reset", [] { result("ok"); soon(resetPending); });
  server.onNotFound([] {
    if (!net::apOn()) { server.send(404, "text/plain", "404"); return; }
    // Setup-WLAN: das Handy fragt fremde Adressen ab und öffnet dann von selbst diese Seite
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  if (int32_t(millis() - pendingAt) < 0) return;
  if (resetPending) app::factoryReset();
  if (restartPending) { app::saveSoon(0); ESP.restart(); }   // Vorgemerktes nicht verlieren
  if (reconnectPending) {
    reconnectPending = false;
    net::reconnect();
  }
}
}  // namespace web
