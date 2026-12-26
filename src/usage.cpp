#include "usage.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace usage {
namespace {
Usage cur;
bool  dirty = false;
uint32_t lastSave = 0;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// resets_at kommt als Unix-Sekunden; zur Sicherheit auch ISO-Zeit ("2026-12-26T17:00:00Z")
time_t toTime(JsonVariantConst v) {
  if (v.is<double>() || v.is<long long>()) {
    double t = v.as<double>();
    if (t > 1e12) t /= 1000;           // Millisekunden
    return (time_t)t;
  }
  if (v.is<const char*>()) {
    struct tm tm = {};
    const char* s = v.as<const char*>();
    if (strptime(s, "%Y-%m-%dT%H:%M:%S", &tm)) {
      // als UTC deuten (Angaben mit Z oder +00:00)
      int y = tm.tm_year + 1900, m = tm.tm_mon + 1, d = tm.tm_mday;
      y -= m <= 2;
      const int era = y / 400, yoe = y - era * 400;
      const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
      const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
      const long days = era * 146097L + doe - 719468;
      return days * 86400L + tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec;
    }
  }
  return 0;
}

void readLimit(JsonVariantConst v, Limit& l) {
  if (v.isNull()) return;
  JsonVariantConst p = v["used_percentage"];
  if (p.isNull()) p = v["utilization"];
  if (!p.isNull()) { l.valid = true; l.used = constrain(p.as<float>(), 0.f, 100.f); }
  JsonVariantConst r = v["resets_at"];
  if (!r.isNull()) l.resets = toTime(r);
}
}  // namespace

bool parse(const char* json, size_t len, String& error) {
  JsonDocument filter;
  filter["model"]["display_name"] = true;
  filter["context_window"]["used_percentage"] = true;
  filter["cost"]["total_cost_usd"] = true;
  for (const char* w : {"five_hour", "seven_day"}) {
    filter["rate_limits"][w]["used_percentage"] = true;
    filter["rate_limits"][w]["utilization"] = true;
    filter["rate_limits"][w]["resets_at"] = true;
  }
  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, json, len, DeserializationOption::Filter(filter));
  if (err) { error = err.c_str(); return false; }

  Usage u = get();
  JsonVariantConst m = doc["model"]["display_name"];
  if (m.is<const char*>()) strlcpy(u.model, m.as<const char*>(), sizeof(u.model));
  JsonVariantConst c = doc["context_window"]["used_percentage"];
  if (!c.isNull()) { u.hasContext = true; u.context = c.as<float>(); }
  JsonVariantConst k = doc["cost"]["total_cost_usd"];
  if (!k.isNull()) { u.hasCost = true; u.cost = k.as<float>(); }
  readLimit(doc["rate_limits"]["five_hour"], u.session);
  readLimit(doc["rate_limits"]["seven_day"], u.weekly);
  u.any = true;
  u.restored = false;
  u.receivedMs = millis();
  portENTER_CRITICAL(&mux);
  cur = u;
  dirty = true;
  portEXIT_CRITICAL(&mux);
  return true;
}

Usage get() {
  portENTER_CRITICAL(&mux);
  Usage u = cur;
  portEXIT_CRITICAL(&mux);
  return u;
}

String toJson() {
  const Usage u = get();
  JsonDocument d;
  d["received"] = u.any;
  if (u.any) d["age_s"] = (millis() - u.receivedMs) / 1000;
  d["model"] = u.model;
  if (u.hasContext) d["context_percent"] = u.context;
  if (u.hasCost) d["cost_usd"] = u.cost;
  auto lim = [&](const char* n, const Limit& l) {
    if (!l.valid) return;
    d[n]["used_percentage"] = l.used;
    d[n]["resets_at"] = (long long)l.resets;
  };
  lim("five_hour", u.session);
  lim("seven_day", u.weekly);
  String s;
  serializeJson(d, s);
  return s;
}

// Nur die Limits merken: nach einem Neustart sieht man den letzten Stand (grau, als alt).
void load() {
  Preferences p;
  p.begin("cu-usage", true);
  Usage u;
  u.session.valid = p.getBool("sv", false);
  u.session.used = p.getFloat("su", 0);
  u.session.resets = p.getLong64("sr", 0);
  u.weekly.valid = p.getBool("wv", false);
  u.weekly.used = p.getFloat("wu", 0);
  u.weekly.resets = p.getLong64("wr", 0);
  p.getString("m", u.model, sizeof(u.model));
  p.end();
  u.any = u.session.valid || u.weekly.valid;
  u.restored = u.any;
  portENTER_CRITICAL(&mux);
  cur = u;
  portEXIT_CRITICAL(&mux);
}

void saveIfDue() {
  const uint32_t now = millis();
  if (!dirty || (lastSave && now - lastSave < 600000)) return;
  lastSave = now;
  dirty = false;
  const Usage u = get();
  Preferences p;
  p.begin("cu-usage");
  p.putBool("sv", u.session.valid);
  p.putFloat("su", u.session.used);
  p.putLong64("sr", u.session.resets);
  p.putBool("wv", u.weekly.valid);
  p.putFloat("wu", u.weekly.used);
  p.putLong64("wr", u.weekly.resets);
  p.putString("m", u.model);
  p.end();
}
}  // namespace usage
