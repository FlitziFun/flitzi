// FlitziBuckel: Was ist ein echter Buckel und was nur Gerüttel?
//
//   FlitziBuckel::Zaehler zaehler;
//   if (zaehler.fuehle(ax, ay, az, millis())) buckel++;   // jeder Messwert (etwa alle 10 ms), mit Schwerkraft
//
// Auf festgefahrenem Schnee oder Schotter rattert es ständig kurz und hart. Ein Buckel schiebt länger nach oben.
// Deshalb zählt nur, was nach dem Glätten noch deutlich über dem Gerüttel der letzten Sekunden liegt.
#pragma once
#include <math.h>
#include <stdint.h>

namespace FlitziBuckel {
struct Zaehler {
  bool fuehle(float ax, float ay, float az, uint32_t ms) {
    if (!da) { x = ax; y = ay; z = az; da = true; return false; }
    x += (ax - x) * 0.01f; y += (ay - y) * 0.01f; z += (az - z) * 0.01f;            // wo ist unten? Etwa eine Sekunde
    float s = sqrtf(x * x + y * y + z * z);
    if (s < 1) return false;
    float hoch = (ax * x + ay * y + az * z) / s - 9.81f;                              // Schub nach oben, egal wie er eingebaut ist
    hoch = hoch > 20 ? 20 : (hoch < -20 ? -20 : hoch);                                // Schläge kappen
    a += (hoch - a) * 0.2f; b += (a - b) * 0.2f;                                     // zweimal glätten
    float grenze = 3 + 0.35f * laerm;
    laerm += (fabsf(hoch - a) - laerm) * 0.004f;                                          // so stark rüttelt es gerade sowieso, etwa 2,5 Sekunden
    if (oben) { if (b < 1) oben = false; return false; }
    if (b < grenze) { ab = 0; return false; }
    if (!ab) ab = ms ? ms : 1;
    if (ms - ab < 80 || (letzter && ms - letzter < 500)) return false;
    oben = true; ab = 0; letzter = ms ? ms : 1;
    return true;
  }
 private:
  bool da = false, oben = false;
  float x = 0, y = 0, z = 0, a = 0, b = 0, laerm = 0;
  uint32_t ab = 0, letzter = 0;
};
}  // namespace FlitziBuckel
