// FlitziFlug: misst, wie lange Flitzi in der Luft ist. Er fliegt, solange der Beschleunigungssensor fast nichts spürt.
//
//   FlitziFlug::Messer flug;
//   int ms = flug.fuehle(g, wert.sequence, micros());   // bei jeder Messung vom Sensor. Bei der Landung: Flugzeit, sonst 0
//
// Die Zeit im Messwert (wert.timestamp) taugt dafür nicht: Über I2C trägt die Bibliothek keine Uhrzeit ein.
// Und weil das Zeichnen dauert, holt der Sketch die Messungen in Schüben ab. Deshalb zählt der Messer die
// Messungen selbst: Der Sensor nummeriert sie von 0 bis 255 und liefert sie in gleichem Abstand.
#pragma once
#include <stdint.h>

namespace FlitziFlug {

static const int MIN_MS = 120, MAX_MS = 2000;            // kürzer ist Rütteln, länger ein Messfehler (das wären 20 Meter)

class Messer {
  float takt = 10000;                                    // Mikrosekunden von einer Messung zur nächsten
  uint8_t letzte = 0;
  bool kennt = false, fliegt = false;
  uint32_t anzahl = 0, eichStart = 0, flugAb = 0, startUs = 0;

 public:
  int fuehle(float g, uint8_t nr, uint32_t us) {
    uint8_t weiter = nr - letzte;
    letzte = nr;
    if (!kennt) { kennt = true; weiter = 0; eichStart = us; anzahl = 0; }
    anzahl += weiter;
    if (anzahl >= 300 && !fliegt) {                      // alle paar Sekunden nachmessen, wie schnell der Sensor wirklich ist
      float neu = (float)(us - eichStart) / anzahl;
      if (neu > 4000 && neu < 13000) takt = neu;
      anzahl = 0; eichStart = us;
    }
    if (g < 3) {                                         // in Ruhe 9.8, im freien Fall fast 0
      if (!fliegt) { fliegt = true; flugAb = anzahl; startUs = us; }
      return 0;
    }
    if (!fliegt) return 0;
    fliegt = false;
    float gezaehlt = (anzahl - flugAb) * takt / 1000, uhr = (us - startUs) / 1000.0f;
    float ms = gezaehlt - uhr > 80 || uhr - gezaehlt > 80 ? uhr : gezaehlt;   // Nummern durcheinander: dann gilt die Uhr
    return ms > MIN_MS && ms < MAX_MS ? (int)(ms + 0.5f) : 0;
  }
};

}  // namespace FlitziFlug
