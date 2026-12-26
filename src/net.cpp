#include "net.h"
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include "config.h"
#include "page.h"
#include "usage.h"

namespace net {
namespace {
constexpr uint32_t JOIN_MS = 20000, RETRY_MS = 60000, AP_OPEN_MS = 300000;

WebServer server(80);
DNSServer dns;
String    ssid, pass;
bool      ap = false, joining = false, wasOnline = false;
uint32_t  joinStart = 0, apUntil = 0;

void loadCreds() {
  Preferences p;
  p.begin("cu-wifi", true);
  ssid = p.getString("s", "");
  pass = p.getString("p", "");
  p.end();
}

void saveCreds() {
  Preferences p;
  p.begin("cu-wifi");
  p.putString("s", ssid);
  p.putString("p", pass);
  p.end();
}

void apStart(uint32_t until) {
  apUntil = until;
  if (ap) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_NAME);
  dns.start(53, "*", WiFi.softAPIP());
  ap = true;
  Serial.printf("Setup-WLAN \"%s\" offen, http://%s\n", AP_NAME, WiFi.softAPIP().toString().c_str());
}

void apStop() {
  if (!ap) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  ap = false;
}

void join(uint32_t now) {
  if (!ssid.length()) return;
  Serial.printf("Verbinde mit \"%s\"\n", ssid.c_str());
  WiFi.disconnect();
  WiFi.begin(ssid.c_str(), pass.length() ? pass.c_str() : nullptr);
  joining = true;
  joinStart = now;
}

void sendJson(int code, const String& body) {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(code, "application/json", body);
}

// POST /update: JSON der Claude-Code-Statuszeile
void handleUpdate() {
  const String& body = server.arg("plain");
  if (!body.length()) { sendJson(400, "{\"ok\":false,\"error\":\"leer\"}"); return; }
  String err;
  if (!usage::parse(body.c_str(), body.length(), err)) {
    sendJson(400, "{\"ok\":false,\"error\":\"" + err + "\"}");
    return;
  }
  sendJson(200, "{\"ok\":true}");
}

void handleScan() {
  const int n = WiFi.scanNetworks();
  String s = "[";
  for (int i = 0; i < n; i++) {
    String name = WiFi.SSID(i);
    if (!name.length() || s.indexOf("\"" + name + "\"") >= 0) continue;
    name.replace("\\", "\\\\");
    name.replace("\"", "\\\"");
    if (s.length() > 1) s += ",";
    s += "{\"ssid\":\"" + name + "\",\"rssi\":" + WiFi.RSSI(i) + "}";
  }
  WiFi.scanDelete();
  sendJson(200, s + "]");
}

void handleWifi() {
  const String s = server.arg("ssid"), p = server.arg("pass");
  if (!s.length() || s.length() > 32 || (p.length() && (p.length() < 8 || p.length() > 63))) {
    sendJson(400, "{\"ok\":false,\"error\":\"Name 1-32 Zeichen, Passwort leer oder 8-63 Zeichen\"}");
    return;
  }
  ssid = s;
  pass = p;
  saveCreds();
  sendJson(200, "{\"ok\":true}");
  join(millis());
  // Setup-WLAN noch eine Minute offen lassen, damit die Seite die neue Adresse zeigen kann
  if (ap) apUntil = (millis() + 60000) | 1;
}

void handleNetInfo() {
  const ui::NetView v = view();
  String s = "{\"online\":";
  s += v.online ? "true" : "false";
  s += ",\"ssid\":\"" + v.ssid + "\",\"ip\":\"" + v.ip + "\",\"host\":\"" + v.host + "\",\"version\":\"" FIRMWARE_VERSION "\"}";
  sendJson(200, s);
}

void handleRoot() { server.send_P(200, "text/html; charset=utf-8", PAGE_HTML); }

// Im Setup-WLAN: alle fremden Adressen auf die Seite leiten, damit das Handy sie von selbst öffnet
void handleNotFound() {
  if (ap) {
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  } else {
    server.send(404, "text/plain", "nicht gefunden");
  }
}
}  // namespace

void begin() {
  loadCreds();
  WiFi.persistent(false);
  WiFi.setHostname(HOST_NAME);
  WiFi.mode(WIFI_STA);
  configTzTime(TZ_INFO, NTP_1, NTP_2);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/update", HTTP_POST, handleUpdate);
  server.on("/api/state", HTTP_GET, [] { sendJson(200, usage::toJson()); });
  server.on("/api/net", HTTP_GET, handleNetInfo);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/wifi", HTTP_POST, handleWifi);
  server.onNotFound(handleNotFound);
  server.begin();

  if (ssid.length()) join(millis());
  else apStart(0);
}

void openSetup() { apStart((millis() + AP_OPEN_MS) | 1); }

void loop(uint32_t now) {
  if (ap) dns.processNextRequest();
  server.handleClient();

  const bool online = WiFi.status() == WL_CONNECTED;
  if (online && !wasOnline) {
    joining = false;
    Serial.printf("Verbunden: http://%s.local, http://%s\n", HOST_NAME, WiFi.localIP().toString().c_str());
    MDNS.end();
    MDNS.begin(HOST_NAME);
    MDNS.addService("http", "tcp", 80);
  }
  wasOnline = online;

  if (!online) {
    if (joining && now - joinStart > JOIN_MS) {       // klappt nicht: Setup-WLAN auf, später neu
      joining = false;
      joinStart = now;
      if (!ap) apStart(0);
    } else if (!joining && ssid.length() && now - joinStart > RETRY_MS && !WiFi.softAPgetStationNum()) {
      join(now);
    }
  }
  // Setup-WLAN schließen, sobald das Heimnetz steht und die Frist um ist
  if (ap && online && (apUntil == 0 || int32_t(now - apUntil) >= 0) && !WiFi.softAPgetStationNum()) apStop();
  if (ap && apUntil && int32_t(now - apUntil) >= 0 && !online) apUntil = 0;   // offen lassen
}

ui::NetView view() {
  ui::NetView v;
  v.online = WiFi.status() == WL_CONNECTED;
  v.ap = ap;
  v.ssid = ssid;
  v.ip = WiFi.localIP().toString();
  v.host = HOST_NAME;
  v.apName = AP_NAME;
  v.apIp = WiFi.softAPIP().toString();
  return v;
}
}  // namespace net
