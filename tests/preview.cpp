// Schreibt ein Bild aus dem echten Zeichencode als PPM nach stdout.
//   preview <Beispiel> <Sprache 0/1> <frei, 0> <Info 0/1> <Abfrage (Fetch)>
#include <stdio.h>
#include <stdlib.h>
#include "../src/usage/samples.h"

int main(int argc, char** argv) {
  if (argc < 6) return 1;
  static cu::Meter m;
  static uint16_t frame[cu::W * cu::H];
  const int64_t unix = 1798711200 + 23 * 60;   // Donnerstag, 31.12.2026 11:23 MEZ
  const uint32_t now = 9998400;              // Vielfaches der Pulsperiode: Balken bei voller Helligkeit
  m.set.set(cu::P_LANG, atoi(argv[2]));
  (void)argv[3];                                   // früher: übrig zeigen, entfällt
  m.setTime(unix, 3600, true);
  cu::applySample(m, atoi(argv[1]), unix, now);
  cu::Data d = m.data();
  d.example = false;                          // in den Bildern ohne Schild
  m.setData(d, d.at);
  m.setFetch(cu::Fetch(atoi(argv[5])), unix + 25 * 60);
  if (atoi(argv[4])) m.showInfo(now, 30000);
  m.render(frame, now);
  printf("P6 %d %d 255\n", cu::W, cu::H);
  for (uint16_t p : frame) { const cu::Rgb c = cu::unpack(p); fwrite(&c, 1, 3, stdout); }
}
