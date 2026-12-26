#include "feed.h"
#include <ArduinoJson.h>
#include <cstring>
#include <string>

namespace feed {
namespace {

// resets_at: Unix-Sekunden (Statuszeile) oder ISO-Zeit in UTC (Abfrage), null = Fenster läuft nicht
int64_t toTime(JsonVariantConst v) {
  if (v.is<double>() || v.is<long long>()) {
    double t = v.as<double>();
    if (t > 1e12) t /= 1000;                        // Millisekunden
    return int64_t(t);
  }
  if (!v.is<const char*>()) return 0;
  int y, mo, d, h, mi, s;
  if (sscanf(v.as<const char*>(), "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &s) != 6) return 0;
  // Tage seit 1970 nach H. Hinnant, ohne Zeitzone der Bibliothek
  y -= mo <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
  const int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const int64_t days = int64_t(era) * 146097 + doe - 719468;
  return days * 86400 + h * 3600 + mi * 60 + s;
}

// Steht der Schlüssel im Objekt, auch mit null?
bool present(JsonVariantConst o, const char* key) {
  for (JsonPairConst kv : o.as<JsonObjectConst>())
    if (kv.key() == key) return true;
  return false;
}

// Fenster lesen. Liefert false, wenn das Feld fehlt (dann bleibt der alte Wert).
// Die Abfrage schickt null, solange kein Fenster läuft: dann 0 % ohne Reset.
bool window(JsonVariantConst parent, const char* key, bool nullMeansIdle, cu::Window& w) {
  JsonVariantConst v = parent[key];
  if (v.isNull()) {
    if (!nullMeansIdle || !present(parent, key)) return false;
    w.valid = true;
    w.used = 0;
    w.resets = 0;
    return true;
  }
  JsonVariantConst p = v["used_percentage"];
  if (p.isNull()) p = v["utilization"];
  if (p.isNull()) return false;
  w.valid = true;
  w.used = p.as<float>();
  w.resets = toTime(v["resets_at"]);
  return true;
}
}  // namespace

bool parse(const char* json, size_t len, const cu::Data& base, cu::Data& out, String& error) {
  JsonDocument filter;
  filter["model"]["display_name"] = true;
  filter["context_window"]["used_percentage"] = true;
  filter["cost"]["total_cost_usd"] = true;
  for (const char* w : {"five_hour", "seven_day"}) {
    for (const char* k : {"used_percentage", "utilization", "resets_at"}) {
      filter["rate_limits"][w][k] = true;
      filter[w][k] = true;
    }
  }
  filter["extra_usage"]["is_enabled"] = true;
  filter["extra_usage"]["utilization"] = true;
  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, json, len, DeserializationOption::Filter(filter));
  if (err) { error = String("JSON: ") + err.c_str(); return false; }

  out = base;
  out.restored = false;
  out.example = false;
  bool any = false;
  JsonVariantConst m = doc["model"]["display_name"];
  if (m.is<const char*>()) { strlcpy(out.model, m.as<const char*>(), sizeof(out.model)); any = true; }
  JsonVariantConst c = doc["context_window"]["used_percentage"];
  if (!c.isNull()) { out.hasContext = true; out.context = c.as<float>(); any = true; }
  JsonVariantConst k = doc["cost"]["total_cost_usd"];
  if (!k.isNull()) { out.hasCost = true; out.cost = k.as<float>(); any = true; }
  // Statuszeile: unter rate_limits; Abfrage: oben
  const bool api = doc["rate_limits"].isNull();
  JsonVariantConst lim = api ? doc.as<JsonVariantConst>() : JsonVariantConst(doc["rate_limits"]);
  any |= window(lim, "five_hour", api, out.session);
  any |= window(lim, "seven_day", api, out.week);
  JsonVariantConst x = doc["extra_usage"];
  if (x["is_enabled"].as<bool>() && !x["utilization"].isNull()) { out.hasExtra = true; out.extra = x["utilization"].as<float>(); any = true; }
  else if (x["is_enabled"].is<bool>()) out.hasExtra = false;
  if (!any) { error = "keine bekannten Felder"; return false; }
  out.any = true;
  return true;
}

TokenResult token(const String& text, String& tok, int64_t& exp) {
  std::string s(text.c_str());
  auto trim = [&s] {
    const size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    s = a == std::string::npos ? "" : s.substr(a, b - a + 1);
  };
  trim();
  exp = 0;
  if (!s.empty() && s[0] == '{') {
    JsonDocument doc;
    if (deserializeJson(doc, s)) return TokenResult::Invalid;
    JsonVariantConst o = doc["claudeAiOauth"].isNull() ? doc.as<JsonVariantConst>() : JsonVariantConst(doc["claudeAiOauth"]);
    s = o["accessToken"] | "";
    const double e = o["expiresAt"] | 0.0;
    exp = int64_t(e > 1e12 ? e / 1000 : e);
  } else {
    for (const char* pre : {"export ", "CLAUDE_CODE_OAUTH_TOKEN=", "Bearer ", "bearer "})
      if (s.rfind(pre, 0) == 0) { s.erase(0, strlen(pre)); trim(); }
    while (s.size() >= 2 && (s[0] == '"' || s[0] == '\'') && s.back() == s[0]) { s = s.substr(1, s.size() - 2); trim(); }
  }
  if (s.rfind("sk-ant-ort", 0) == 0) return TokenResult::Refresh;   // nie benutzen, siehe CLAUDE.md
  if (s.rfind("sk-ant-api", 0) == 0) return TokenResult::ApiKey;
  if (s.size() < 20 || s.size() > 400) return TokenResult::Invalid;
  for (char c : s) if (c <= ' ' || c > '~') return TokenResult::Invalid;
  tok = s.c_str();
  return TokenResult::Ok;
}
}  // namespace feed
