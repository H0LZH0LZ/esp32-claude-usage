#include "samples.h"
#include <stdio.h>

namespace cu {

Data sampleData(int sample, int64_t unix) {
  Data d;
  d.any = sample != S_NONE && sample != S_NOWIFI;
  d.example = true;
  d.session.valid = d.week.valid = true;
  snprintf(d.model, sizeof(d.model), "%s", "Opus 5.5");
  d.hasContext = true;
  d.hasCost = true;
  switch (sample) {
    case S_HIGH:
      d.session.used = 78; d.session.resets = unix + 47 * 60;
      d.week.used = 64;    d.week.resets = unix + 2 * 86400 + 5 * 3600;
      d.context = 71; d.cost = 4.12f;
      break;
    case S_FULL:
      d.session.used = 100; d.session.resets = unix + 83 * 60;
      d.week.used = 93;     d.week.resets = unix + 86400 + 9 * 3600;
      d.context = 88; d.cost = 9.80f;
      d.hasExtra = true; d.extra = 37;
      break;
    default:
      d.session.used = 22; d.session.resets = unix + 2 * 3600 + 45 * 60;
      d.week.used = 41;    d.week.resets = unix + 4 * 86400 + 21 * 3600;
      d.context = 42; d.cost = 0.73f;
      break;
  }
  return d;
}

Net sampleNet(bool online) {
  Net n;
  n.online = online;
  n.ap = !online;
  snprintf(n.ssid, sizeof(n.ssid), "%s", online ? "Heimnetz" : "");
  snprintf(n.ip, sizeof(n.ip), "%s", online ? "192.168.178.57" : "");
  snprintf(n.host, sizeof(n.host), "%s", "claude-usage");
  snprintf(n.apName, sizeof(n.apName), "%s", "Claude-Usage");
  snprintf(n.apIp, sizeof(n.apIp), "%s", "192.168.4.1");
  return n;
}

void applySample(Meter& m, int sample, int64_t unix, uint32_t now) {
  m.setNet(sampleNet(sample != S_NOWIFI));
  m.setFetch(Fetch::Off);
  Data d = sampleData(sample, unix);
  // Alte Werte: vor 40 Minuten empfangen
  const uint32_t age = sample == S_OLD ? 40 * 60000u : 0;
  m.setData(d, now - age);
}

}  // namespace cu
