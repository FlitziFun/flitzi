// FlitziLiebling: Am Gerät blättert man nur durch die Lieblinge, am Handy sucht man sie aus. Ein Bit pro Aktivität.
//   int p = FlitziLiebling::weiter(platz(womit), AKTIVITAETEN, [](int p) { return dabei(anPlatz(p)); });
#pragma once
#include <stdint.h>

namespace FlitziLiebling {

// Der nächste Platz, der dabei ist. Gibt es keinen anderen, bleibt es beim alten.
template <class F> int weiter(int platz, int anzahl, F dabei) {
  for (int i = 1; i < anzahl; i++) { int p = (platz + i) % anzahl; if (dabei(p)) return p; }
  return platz;
}
// Wie viele sind dabei, und der wievielte ist dieser?
template <class F> void punkte(int platz, int anzahl, F dabei, int& alle, int& hier) {
  alle = hier = 0;
  for (int p = 0; p < anzahl; p++) if (dabei(p)) { if (p == platz) hier = alle; alle++; }
}
// Gespeicherte Bits aufräumen: nur, was es gibt, und nie gar keiner
inline uint32_t sauber(uint32_t lieb, int anzahl, uint32_t sonst) {
  if (anzahl < 32) lieb &= (1UL << anzahl) - 1;              // mehr als 32 passen nicht in die Bits
  return lieb ? lieb : sonst;
}

}  // namespace FlitziLiebling
