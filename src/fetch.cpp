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
#include "plan.h"

namespace fetch {
namespace {
SemaphoreHandle_t mutex;
String   token;                       // nur unter mutex
int64_t  expires = 0;
uint32_t gen = 0;                     // zählt bei jedem neuen Token: alte Ergebnisse verwerfen
std::atomic<int> misses{0};           // Fehlversuche in Folge, für die Pause

Status   st;                          // nur unter mutex

// Zeitplan übersteht einen Neustart ohne Stromausfall (Absturz, „Neu starten“): sonst würde jeder
// Neustart sofort fragen und eine Pause des Servers vergessen. Einfache Werte, kein Konstruktor.
constexpr uint32_t ST_MAGIC = 0xC1A0DE02;
RTC_NOINIT_ATTR uint32_t rtcMagic;
RTC_NOINIT_ATTR int32_t  rtcCode;
RTC_NOINIT_ATTR int64_t  rtcLast, rtcNext;

void keep() { rtcCode = st.code; rtcLast = st.last; rtcNext = st.next; rtcMagic = ST_MAGIC; }   // unter mutex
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
  int64_t exp;
  uint32_t myGen;
  { Guard g; tok = token; exp = expires; myGen = gen; }
  if (!tok.length()) { show(cu::Fetch::Off); return; }
  const int64_t t = now();
  if (exp && t >= exp - 60) {
    show(cu::Fetch::Expired);
    // Nicht jede Sekunde neu prüfen; ein neues Token setzt next zurück
    { Guard g; st.last = t; st.next = t + FETCH_EVERY_S; keep(); }
    return;
  }
  show(cu::Fetch::Busy);
  WiFiClientSecure tls;
  tls.setCACert(ROOT_CERTS);
  tls.setHandshakeTimeout(20);        // Sekunden, sonst bis zu 2 min „Frage ab …“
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
  // Kam inzwischen ein neues Token (oder wurde es gelöscht), gehört dieses Ergebnis nicht mehr dazu
  { Guard g; if (gen != myGen) return; }

  bool ok = false;
  if (code != 200) misses++;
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
      ok = true;
    } else {
      logbook::add("Abfrage: Antwort nicht verstanden (%s)", err.c_str());
      show(cu::Fetch::Error);
      misses++;
    }
  }
  const int64_t next = plan::next(code, retryAfter.toInt(), misses, now());
  if (code == 401 || code == 403) {
    logbook::add("Abfrage: Token abgelehnt (HTTP %d)", code);   // ein neues Token fragt sofort
    show(cu::Fetch::Rejected);
  } else if (code == 429) {
    logbook::add("Abfrage: Server bittet um Pause (%ld s)", long(next - now()));
    show(cu::Fetch::Throttled, next);
  } else if (code != 200) {
    if (code < 0) logbook::add("Abfrage: keine Verbindung (%s)", HTTPClient::errorToString(code).c_str());
    else logbook::add("Abfrage: HTTP %d", code);
    show(code < 0 ? cu::Fetch::Offline : cu::Fetch::Error);
  }
  Guard g;
  if (gen != myGen) return;
  st.code = code;
  st.last = now();
  if (ok) st.lastOk = st.last;
  st.next = next;
  keep();
}

void task(void*) {
  for (;;) {
    delay(1000);
    if (!net::online() || !timeKnown()) continue;
    bool has;
    int64_t next, last;
    int code;
    {
      Guard g;
      has = token.length() > 0;
      next = st.next;
      last = st.last;
      code = st.code;
    }
    if (!has) continue;
    if (plan::due(now(), last, next, code, wanted.load(), pcAt.load())) {
      wanted = false;
      poll();
    }
  }
}

}  // namespace

void begin() {
  mutex = xSemaphoreCreateMutex();
  if (rtcMagic == ST_MAGIC) { st.code = rtcCode; st.last = rtcLast; st.next = rtcNext; }   // sonst war der Strom weg
  Preferences p;
  p.begin("cu-token");          // schreibend: legt den Bereich beim ersten Start an, sonst meldet NVS einen Fehler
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

const char* setToken(const String& text) {
  String tok;
  int64_t exp = 0;
  if (text.length()) {
    switch (feed::token(text, tok, exp)) {
      case feed::TokenResult::Ok: break;
      case feed::TokenResult::Refresh: return "refresh";
      case feed::TokenResult::ApiKey: return "apikey";
      default: return "invalid";
    }
  }
  {
    Guard g;
    token = tok;
    expires = exp;
    gen++;
    // Letzten Versuch behalten: auch ein neues Token fragt frühestens FETCH_MIN_S danach,
    // und eine Pause des Servers (429) gilt weiter. Nur die Stunde nach „abgelehnt“ entfällt.
    if (st.code != 429) { st.code = 0; st.next = 0; }
    keep();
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
  return "ok";
}

void requestNow() { wanted = true; }
void pcDelivered() { pcAt = now(); }

Status status() { Guard g; return st; }
}  // namespace fetch
