// FlitziLiebling: Am Gerät blättert man nur durch die Lieblinge, am Handy sucht man sie aus. Ein Bit pro Aktivität.
//   int p = FlitziLiebling::weiter(platz(womit), AKTIVITAETEN, [](int p) { return dabei(anPlatz(p)); });
#pragma once
#include <stdint.h>

namespace FlitziLiebling {

constexpr int HOECHSTENS = 53;   // Die Bits sind 64 breit, aber im Handy rechnet JavaScript nur bis 53 Bits genau

// Steht in dieser Reihenfolge jede Nummer von 0 bis anzahl - 1 genau einmal?
template <int N> constexpr bool jedeEinmal(const int (&folge)[N], int anzahl) {
  uint64_t da = 0;
  for (int nr : folge) { if (nr < 0 || nr >= anzahl || da >> nr & 1) return false; da |= 1ULL << nr; }
  return N == anzahl;
}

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
inline uint64_t sauber(uint64_t lieb, int anzahl, uint64_t sonst) {
  lieb &= (1ULL << anzahl) - 1;
  return lieb ? lieb : sonst;
}

}  // namespace FlitziLiebling
