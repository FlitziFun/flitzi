// Zeichnet Flitzis Saxophon. Kommt nach dem Kopf und vor den Armen: Das Mundstück sitzt am Mund, die Hände liegen darauf.
// Gehört zu FlitziGesicht.h. Dort steht, wie man es benutzt.
#pragma once
#include "GesichtKoerper.h"

namespace FlitziGesicht {
namespace intern {

static float saxX = 0, saxY = 0, saxDreh = 0;      // wo der Mund ist und wie weit das Saxophon angehoben ist (rad)

// Punkt auf dem Saxophon, gemessen vom Mundstück, mitgedreht
static float saxPunktX(float a, float b, float u) { return saxX + (a * cosf(saxDreh) + b * sinf(saxDreh)) * u; }
static float saxPunktY(float a, float b, float u) { return saxY + (b * cosf(saxDreh) - a * sinf(saxDreh)) * u; }

// Im Takt wippt es, bei langen Tönen hebt er es hoch
static float saxSchwung(uint32_t ms) {
  if (ms < saxAb) return 0;
  const float p = (ms - saxAb) / (float)saxLied->schritt;
  const FlitziAmSaxophon::Ton ton = FlitziAmSaxophon::ton(*saxLied, (int)p);
  const float hoch = ton.lang >= 4 ? sinf((ton.seit + p - floorf(p)) / ton.lang * 3.1416f) : 0;
  return 0.06f * sinf(p * 1.5708f) + 0.3f * hoch;
}

// Viereck aus zwei Dreiecken, mit Rand, damit zwischen den Stücken keine Lücke bleibt
template <class D> static void viereck(D& d, const float (&x)[4], const float (&y)[4]) {
  d.drawTriangle(rund(x[0]), rund(y[0]), rund(x[1]), rund(y[1]), rund(x[2]), rund(y[2]));
  d.drawTriangle(rund(x[0]), rund(y[0]), rund(x[2]), rund(y[2]), rund(x[3]), rund(y[3]));
  for (int i = 0; i < 4; i++) linie(d, x[i], y[i], x[(i + 1) % 4], y[(i + 1) % 4]);
}

template <class D> static void saxophon(D& d, uint32_t ms, float cx, float cy, float sk, float ty0, float u) {
  // Weg des Rohrs: dünner Hals, gerades Rohr, enger Bogen und der weite Trichter. x, y, halbe Breite
  static const float ROHR[][3] = {{0, 0, 0.5f}, {5, -2, 0.5f}, {9, -1.5f, 0.6f}, {11, 2, 0.8f}, {12, 5, 1.4f}, {16, 22, 2.4f}, {17.5f, 26, 2.6f}, {21, 28, 2.7f},
                                  {24.5f, 26, 2.7f}, {26.5f, 22, 2.7f}, {28.5f, 14, 3}, {29.7f, 10, 4}, {30.5f, 7.5f, 5.7f}, {31, 6, 7.5f}};
  const int TEILE = sizeof ROHR / sizeof ROHR[0];
  saxX = cx; saxY = cy + 11 * sk; saxDreh = saxSchwung(ms);
  d.setDrawColor(0); kasten(d, cx - 11 * sk, cy + 3 * sk, 22 * sk, 14 * sk);                        // statt zu lächeln bläst er
  for (int lage = 0; lage < 2; lage++) {                                                          // erst schwarz und breiter, das gibt den Rand
    d.setDrawColor(lage);
    float x[4], y[4];
    for (int i = 0; i < TEILE; i++) {
      const float *v = ROHR[i ? i - 1 : 0], *n = ROHR[i < TEILE - 1 ? i + 1 : i], *p = ROHR[i];
      const float dx = n[0] - v[0], dy = n[1] - v[1], l = sqrtf(dx * dx + dy * dy), w = p[2] + 1.2f - lage * 1.2f;
      x[1] = saxPunktX(p[0] - dy / l * w, p[1] + dx / l * w, u); y[1] = saxPunktY(p[0] - dy / l * w, p[1] + dx / l * w, u);
      x[2] = saxPunktX(p[0] + dy / l * w, p[1] - dx / l * w, u); y[2] = saxPunktY(p[0] + dy / l * w, p[1] - dx / l * w, u);
      if (i) viereck(d, x, y);
      x[0] = x[1]; y[0] = y[1]; x[3] = x[2]; y[3] = y[2];
    }
  }
  // Mechanik: eine Stange neben dem Rohr mit Klappen daran, und ein Steg zum Trichter
  linie(d, saxPunktX(16.5f, 8, u), saxPunktY(16.5f, 8, u), saxPunktX(19.5f, 21, u), saxPunktY(19.5f, 21, u));
  for (int i = 0; i < 4; i++) linie(d, saxPunktX(14 + i * 0.9f, 9 + i * 3.6f, u), saxPunktY(14 + i * 0.9f, 9 + i * 3.6f, u), saxPunktX(17 + i * 0.9f, 9 + i * 3.6f, u), saxPunktY(17 + i * 0.9f, 9 + i * 3.6f, u));
  linie(d, saxPunktX(18.5f, 17, u), saxPunktY(18.5f, 17, u), saxPunktX(26, 17, u), saxPunktY(26, 17, u));
  if (ms < saxAb) return;
  // Aus dem Trichter steigen Noten auf, alle vier Schritte eine
  const float p = (ms - saxAb) / (saxLied->schritt * 4.0f);
  for (int i = (int)p; i >= 0 && i > (int)p - 3; i--) {
    const float weit = (p - i) / 2.6f;
    if (weit < 1 && i * 4 < saxLied->laenge) note(d, 32 + (20 + (i % 2 ? 6 : 0) + 1.5f * sinf(weit * 8)) * u, ty0 + (-4 - 26 * weit) * u);
  }
}

}  // namespace intern
}  // namespace FlitziGesicht
