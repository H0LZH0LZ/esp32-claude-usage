// Prüft das Lesen der Werte (src/feed.cpp) am PC: Statuszeile und eigene Abfrage, nur erfundene Werte
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include "../src/feed.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static bool parse(const char* j, const cu::Data& base, cu::Data& out) {
  String err;
  return feed::parse(j, strlen(j), base, out, err);
}

int main() {
  cu::Data none, d;

  // Statuszeile von Claude Code
  CHECK(parse(R"({"model":{"display_name":"Opus"},"context_window":{"used_percentage":42},
    "cost":{"total_cost_usd":0.73},"rate_limits":{"five_hour":{"used_percentage":22.5,"resets_at":1798720000},
    "seven_day":{"used_percentage":41,"resets_at":1799100000000}}})", none, d));
  CHECK(!strcmp(d.model, "Opus"));
  CHECK(d.hasContext && std::fabs(d.context - 42) < 0.01f);
  CHECK(d.hasCost && std::fabs(d.cost - 0.73f) < 0.001f);
  CHECK(d.session.valid && std::fabs(d.session.used - 22.5f) < 0.01f && d.session.resets == 1798720000);
  CHECK(d.week.valid && d.week.resets == 1799100000);            // Millisekunden erkannt

  // Statuszeile ohne Limits: alte Werte bleiben
  cu::Data d2;
  CHECK(parse(R"({"model":{"display_name":"Sonnet"}})", d, d2));
  CHECK(!strcmp(d2.model, "Sonnet") && d2.session.valid && std::fabs(d2.session.used - 22.5f) < 0.01f);

  // Antwort der eigenen Abfrage, ISO-Zeit in UTC
  cu::Data a;
  CHECK(parse(R"({"five_hour":{"utilization":64.0,"resets_at":"2026-12-31T13:00:00.123+00:00"},
    "seven_day":{"utilization":93,"resets_at":"2027-01-01T00:00:00Z"},"seven_day_opus":null,
    "extra_usage":{"is_enabled":true,"utilization":12.5}})", none, a));
  CHECK(a.session.valid && std::fabs(a.session.used - 64) < 0.01f);
  CHECK(a.session.resets == 1798722000);                            // 31.12.2026 13:00 UTC
  CHECK(a.week.resets == 1798761600);                               // 1.1.2027 0:00 UTC
  CHECK(a.hasExtra && std::fabs(a.extra - 12.5f) < 0.01f);

  // Keine Session aktiv: null heißt 0 % ohne Reset, nicht „alter Wert“
  cu::Data b;
  CHECK(parse(R"({"five_hour":null,"seven_day":{"utilization":41,"resets_at":"2027-01-01T00:00:00Z"}})", a, b));
  CHECK(b.session.valid && b.session.used == 0 && b.session.resets == 0);
  CHECK(std::fabs(b.week.used - 41) < 0.01f);

  // Fehler
  cu::Data e;
  CHECK(!parse("kein json", none, e));
  CHECK(!parse(R"({"foo":1})", none, e));

  // Token aus dem Eingabefeld (erfundene Werte)
  using TR = feed::TokenResult;
  const char* T = "sk-ant-oat01-ERFUNDEN-abcdefghijklmnopqrstuvwxyz";
  String tok; int64_t exp = 1;
  CHECK(feed::token(T, tok, exp) == TR::Ok && !strcmp(tok.c_str(), T) && exp == 0);
  CHECK(feed::token((std::string("  Bearer ") + T + "\n").c_str(), tok, exp) == TR::Ok && !strcmp(tok.c_str(), T));
  CHECK(feed::token((std::string("export CLAUDE_CODE_OAUTH_TOKEN=\"") + T + "\"").c_str(), tok, exp) == TR::Ok && !strcmp(tok.c_str(), T));
  CHECK(feed::token((std::string("'") + T + "'").c_str(), tok, exp) == TR::Ok && !strcmp(tok.c_str(), T));
  CHECK(feed::token((std::string(R"({"claudeAiOauth":{"accessToken":")") + T +
        R"(","refreshToken":"sk-ant-ort01-ERFUNDEN","expiresAt":1798714800000}})").c_str(), tok, exp) == TR::Ok);
  CHECK(!strcmp(tok.c_str(), T) && exp == 1798714800);             // Refresh-Token bleibt liegen
  CHECK(feed::token("sk-ant-ort01-ERFUNDEN-abcdefghijklmnopqrstuvwxyz", tok, exp) == TR::Refresh);
  CHECK(feed::token("sk-ant-api03-ERFUNDEN-abcdefghijklmnopqrstuvwxyz", tok, exp) == TR::ApiKey);
  CHECK(feed::token("zu kurz", tok, exp) == TR::Invalid);
  CHECK(feed::token("sk-ant-oat01-mit leerzeichen-abcdefghijklmnop", tok, exp) == TR::Invalid);
  CHECK(feed::token("{kaputt", tok, exp) == TR::Invalid);
  CHECK(feed::token(R"({"claudeAiOauth":{}})", tok, exp) == TR::Invalid);

  if (fails) { printf("%d Fehler\n", fails); return 1; }
  printf("Lesen der Werte: alle Tests bestanden\n");
  return 0;
}
