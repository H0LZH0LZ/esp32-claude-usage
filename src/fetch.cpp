#include "fetch.h"
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <atomic>
#include "app.h"
#include "certs.h"
#include "config.h"
#include "feed.h"
#include "log.h"
#include "net.h"

namespace fetch {
namespace {
SemaphoreHandle_t mutex;
String   token;                       // nur unter mutex
int64_t  expires = 0;
Status   st;
int      misses = 0;                  // Fehlversuche in Folge, für die Pause
std::atomic<bool>    wanted{false};
std::atomic<int64_t> pcAt{0};

struct Guard {
  Guard() { xSemaphoreTake(mutex, portMAX_DELAY); }
  ~Guard() { xSemaphoreGive(mutex); }
};

int64_t now() { return time(nullptr); }
bool timeKnown() { return now() > 1700000000; }   // ohne Uhrzeit lässt sich kein Zertifikat prüfen

void show(cu::Fetch f, int64_t retry = 0) {
  app::Lock lock;
  app::meter().setFetch(f, retry);
}

void save() {
  Preferences p;
  p.begin("cu-token");
  p.putString("t", token);
  p.putLong64("e", expires);
  p.end();
}

// Ein Versuch. Ergebnis in st, Anzeige über show()
void poll() {
  String tok;
  { Guard g; tok = token; }
  if (!tok.length()) { show(cu::Fetch::Off); return; }
  const int64_t t = now();
  if (expires && t >= expires - 60) {
    show(cu::Fetch::Expired);
    // Nicht jede Sekunde neu prüfen; ein neues Token setzt next zurück
    { Guard g; st.last = t; st.next = t + FETCH_EVERY_S; }
    return;
  }
  show(cu::Fetch::Busy);
  WiFiClientSecure tls;
  tls.setCACert(ROOT_CERTS);
  HTTPClient http;
  http.setConnectTimeout(15000);
  http.setTimeout(20000);
  http.setReuse(false);
  int code = -1;
  String body, retryAfter;
  if (http.begin(tls, USAGE_URL)) {
    static const char* KEEP[] = {"retry-after"};
    http.collectHeaders(KEEP, 1);
    http.addHeader("Authorization", "Bearer " + tok);
    http.addHeader("anthropic-beta", "oauth-2025-04-20");
    http.addHeader("Accept", "application/json");
    http.setUserAgent("esp32-claude-usage/" FIRMWARE_VERSION);
    code = http.GET();
    if (code > 0) {
      body = http.getString();
      retryAfter = http.header("retry-after");
    }
    http.end();
  }
  tok = String();

  int64_t next = now() + FETCH_EVERY_S;
  if (code == 200) {
    cu::Data d;
    String err;
    {
      app::Lock lock;
      d = app::meter().data();
    }
    if (feed::parse(body.c_str(), body.length(), d, d, err)) {
      app::Lock lock;
      app::data(d);
      app::meter().setFetch(cu::Fetch::Ok);
      misses = 0;
    } else {
      logbook::add("Abfrage: Antwort nicht verstanden (%s)", err.c_str());
      show(cu::Fetch::Error);
      misses++;
    }
  } else if (code == 401 || code == 403) {
    logbook::add("Abfrage: Token abgelehnt (HTTP %d)", code);
    show(cu::Fetch::Rejected);
    next = now() + 60 * 60;          // erst nach einer Stunde wieder, ein neues Token fragt sofort
    misses++;
  } else if (code == 429) {
    const long wait = retryAfter.toInt() > 0 ? retryAfter.toInt() : 10 * 60;
    next = now() + wait;
    logbook::add("Abfrage: Server bittet um Pause (%ld s)", wait);
    show(cu::Fetch::Throttled, next);
    misses++;
  } else {
    misses++;
    next = now() + 60 * (misses < 3 ? 10 * misses : 30);   // 10, 20, dann 30 min
    if (code < 0) logbook::add("Abfrage: keine Verbindung (%s)", HTTPClient::errorToString(code).c_str());
    else logbook::add("Abfrage: HTTP %d", code);
    show(code < 0 ? cu::Fetch::Offline : cu::Fetch::Error);
  }
  Guard g;
  st.code = code;
  st.last = now();
  if (code == 200) st.lastOk = st.last;
  st.next = next;
}

void task(void*) {
  for (;;) {
    delay(1000);
    if (!net::online() || !timeKnown()) continue;
    bool has;
    int64_t next, last;
    {
      Guard g;
      has = token.length() > 0;
      next = st.next;
      last = st.last;
    }
    if (!has) continue;
    const int64_t t = now();
    const bool asked = wanted.load() && t - last >= FETCH_MIN_S;
    // Kommen gerade Werte vom PC, nicht doppelt fragen
    const bool pcFresh = pcAt.load() && t - pcAt.load() < PC_QUIET_S;
    if (asked || (!pcFresh && t >= next)) {
      wanted = false;
      poll();
    }
  }
}

// Inhalt von .credentials.json oder das Token selbst
bool extract(const String& text, String& tok, int64_t& exp) {
  String s = text;
  s.trim();
  exp = 0;
  if (s.startsWith("{")) {
    JsonDocument doc;
    if (deserializeJson(doc, s)) return false;
    JsonVariantConst o = doc["claudeAiOauth"].isNull() ? doc.as<JsonVariantConst>() : JsonVariantConst(doc["claudeAiOauth"]);
    tok = o["accessToken"] | "";
    const double e = o["expiresAt"] | 0.0;
    exp = int64_t(e > 1e12 ? e / 1000 : e);
  } else {
    tok = s;
  }
  if (tok.length() < 20 || tok.length() > 400) return false;
  for (size_t i = 0; i < tok.length(); i++) if (tok[i] <= ' ' || tok[i] > '~') return false;
  return true;
}
}  // namespace

void begin() {
  mutex = xSemaphoreCreateMutex();
  Preferences p;
  p.begin("cu-token", true);
  token = p.getString("t", "");
  expires = p.getLong64("e", 0);
  p.end();
  if (token.length()) {
    logbook::add("Token gespeichert, das Board fragt selbst ab");
    app::Lock lock;
    app::meter().setFetch(cu::Fetch::Busy);
  }
  xTaskCreatePinnedToCore(task, "fetch", 12288, nullptr, 1, nullptr, 0);
}

bool hasToken() { Guard g; return token.length() > 0; }
int64_t expiresAt() { Guard g; return expires; }

bool setToken(const String& text) {
  String tok;
  int64_t exp = 0;
  if (text.length() && !extract(text, tok, exp)) return false;
  {
    Guard g;
    token = tok;
    expires = exp;
    st = Status();
    misses = 0;
    save();
  }
  if (tok.length()) {
    logbook::add("Neues Token gespeichert");
    show(cu::Fetch::Busy);
    wanted = true;
  } else {
    logbook::add("Token gelöscht");
    show(cu::Fetch::Off);
  }
  return true;
}

void requestNow() { wanted = true; }
void pcDelivered() { pcAt = now(); }

Status status() { Guard g; return st; }
}  // namespace fetch
