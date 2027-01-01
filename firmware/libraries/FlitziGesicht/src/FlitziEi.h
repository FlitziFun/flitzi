// FlitziEi – das Spiel Eierlauf: Das Ei rollt im Löffel, jeder Schritt lässt es wackeln.
// Geschafft nach 30 Schritten, dann kommt die nächste Stufe: flacherer Löffel, schnellerer Takt, mehr Wackeln.
//
//   FlitziEi::druecke(millis());               // Knopf: los, nochmal oder nächste Stufe
//   FlitziEi::fuehle(x, y, g);                 // Beschleunigung mit Schwerkraft und ihre Länge
//   switch (FlitziEi::weiter(millis())) …      // was gerade passiert ist, siehe Ereignis
//   FlitziEi::zeichne(oled, millis());         // vorher das Gesicht zeichnen, wenn !gross()
// Nach <U8g2lib.h> einbinden.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>

namespace FlitziEi {

enum Stand : uint8_t { BEREIT, RUHIG, LAEUFT, KAPUTT, ZIEL };
enum Ereignis : uint8_t { NICHTS, ZAEHLT, LOS, SCHRITT, PLATSCH, GESCHAFFT };
static const int SCHRITTE = 30;
static const float RAND = 21;                 // so weit darf die Mitte vom Ei rollen (Pixel)

namespace intern {
static Stand lage = BEREIT;
static int nr = 1, gelaufen = 0, gezaehlt = 0;
static float ax = 0, ay = 0, g = 9.8f, nullX = 0, nullY = 0;       // Neigung und was beim Start „flach“ war
static float x = 0, y = 0, vx = 0, vy = 0;                         // wo das Ei liegt und wie schnell es rollt
static uint32_t seit = 0, letzte = 0, zufallWert = 20261;

static float zufall() { zufallWert = zufallWert * 1103515245u + 12345u; return ((zufallWert >> 8) & 0xFFFF) / 65535.0f; }
inline int schwer() { return nr > 8 ? 7 : nr - 1; }          // 0 … 7
inline float mulde() { return 6.0f - 0.45f * schwer(); }           // wie stark der Löffel das Ei zur Mitte holt
inline uint32_t takt() { return 1000 - 50 * schwer(); }            // ms pro Schritt

inline void rolle(float dt) {
  float nx = lage == LAEUFT ? ax - nullX : ax, ny = lage == LAEUFT ? ay - nullY : ay;
  vx += (nx * 45 - x * mulde() - vx * 1.8f) * dt;
  vy += (ny * 45 - y * mulde() - vy * 1.8f) * dt;
  x += vx * dt; y += vy * dt;
}

template <class D> void ei(D& d, int cx, int cy, bool bang) {
  d.setDrawColor(0); d.drawFilledEllipse(cx, cy, 9, 11);
  d.setDrawColor(1); d.drawFilledEllipse(cx, cy + 2, 8, 8); d.drawFilledEllipse(cx, cy - 1, 6, 9);
  d.setDrawColor(0);
  d.drawBox(cx - 4, cy - 2, 2, bang ? 4 : 3); d.drawBox(cx + 3, cy - 2, 2, bang ? 4 : 3);
  if (bang) d.drawDisc(cx, cy + 5, 1);
  else { d.drawPixel(cx - 3, cy + 4); d.drawPixel(cx + 3, cy + 4); d.drawLine(cx - 2, cy + 5, cx + 2, cy + 5); }
  d.setDrawColor(1);
}

template <class D> void kreuz(D& d, int cx, int cy) { d.drawLine(cx - 1, cy - 1, cx + 1, cy + 1); d.drawLine(cx - 1, cy + 1, cx + 1, cy - 1); }

template <class D> void mitte(D& d, int cx, int y, const char* s) { d.drawStr(cx - d.getStrWidth(s) / 2, y, s); }

// Das Ei fällt auf den Boden und zerplatzt: von oben sieht es aus wie ein Spiegelei
template <class D> void platsch(D& d, uint32_t ms) {
  if (ms < 400) { float t = ms / 400.0f; ei(d, 97, -10 + (int)(54 * t * t), true); return; }
  float gr = ms < 550 ? 0.5f + (ms - 400) / 300.0f : 1;                                // es läuft auseinander
  static const int8_t WEISS[][4] = {{0, 0, 21, 14}, {-14, 4, 12, 9}, {13, -5, 12, 9}, {10, 7, 12, 8}, {-9, -7, 11, 8}};
  for (auto& w : WEISS) d.drawFilledEllipse(97 + lroundf(w[0] * gr), 46 + lroundf(w[1] * gr), lroundf(w[2] * gr), lroundf(w[3] * gr));
  d.drawDisc(69, 38, 1); d.drawDisc(124, 57, 1);                                       // zwei Spritzer
  d.setDrawColor(0); d.drawDisc(97, 46, 10);                                           // der Dotter mit Rand
  d.setDrawColor(1); d.drawDisc(97, 46, 8);
  d.setDrawColor(0); kreuz(d, 94, 44); kreuz(d, 100, 44);
  d.drawLine(95, 50, 99, 50); d.drawPixel(94, 51); d.drawPixel(100, 51);
  d.setDrawColor(1);
  d.setFont(u8g2_font_helvB10_tr); mitte(d, 97, 12, "Platsch!");
  char z[16]; snprintf(z, sizeof z, "%d Schritt%s", gelaufen, gelaufen == 1 ? "" : "e");
  d.setFont(u8g2_font_5x8_tf); mitte(d, 97, 23, z);
}

template <class D> void geschafft(D& d, uint32_t ms) {
  d.setFont(u8g2_font_helvB08_tr); mitte(d, 97, 11, "Geschafft!");
  int h = ms % 600 < 300 ? (int)(ms % 300) / 50 : 0;                                   // das Ei hüpft
  ei(d, 97, 34 - h, false);
  for (int i = 0; i < 6; i++) {                                                        // Konfetti
    int kx = 70 + (i * 37) % 54, ky = 16 + (ms / 40 + i * 13) % 32;
    if (abs(kx - 97) > 11) d.drawBox(kx, ky, 2, 2);
  }
  char z[20]; snprintf(z, sizeof z, "Stufe %d", nr + 1);
  d.setFont(u8g2_font_6x10_tf); mitte(d, 97, 62, z);
}

// Während des Laufs gehört das ganze Display dem Löffel. Der Ring außen zeigt, wie weit es noch ist.
template <class D> void loeffel(D& d) {
  const int CX = 47, CY = 32;
  d.drawRBox(0, CY - 4, 18, 9, 3);
  d.drawCircle(CX, CY, 27); d.drawCircle(CX, CY, 26);
  for (int i = 0; i < gelaufen * 6; i++) {
    float w = i * 6.2831853f / (SCHRITTE * 6);
    int px = CX + lroundf(sinf(w) * 31), py = CY - lroundf(cosf(w) * 31);
    d.drawPixel(px, py); d.drawPixel(CX + lroundf(sinf(w) * 30), CY - lroundf(cosf(w) * 30));
  }
  ei(d, CX - lroundf(x), CY + lroundf(y), hypotf(x, y) > RAND * 0.55f);
  char z[16];
  d.setFont(u8g2_font_helvB18_tn);
  if (lage == RUHIG) snprintf(z, sizeof z, "%d", 3 - gezaehlt); else snprintf(z, sizeof z, "%d", gelaufen);
  mitte(d, 106, 31, z);
  d.setFont(u8g2_font_6x10_tf);
  snprintf(z, sizeof z, "Stufe %d", nr); mitte(d, 104, 8, z);
  if (lage == RUHIG) mitte(d, 104, 44, "Ganz"); else { snprintf(z, sizeof z, "von %d", SCHRITTE); mitte(d, 104, 44, z); }
  if (lage == RUHIG) mitte(d, 104, 55, "flach!"); else { d.setFont(u8g2_font_5x8_tf); mitte(d, 103, 54, "Schritten"); }
}
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline int stufe() { return intern::nr; }
inline int schritt() { return intern::gelaufen; }
inline bool gross() { return intern::lage == RUHIG || intern::lage == LAEUFT; }      // braucht das ganze Display
inline void stopp() { intern::lage = BEREIT; intern::x = intern::y = intern::vx = intern::vy = 0; }

inline void aus() { stopp(); intern::nr = 1; }            // ein anderes Spiel: das nächste Mal wieder von vorne

// Kleines Bild für die Auswahl: ein Ei im Löffel, 40 breit und 25 hoch, x/y ist oben links
template <class D> void bildchen(D& d, int x, int y) {
  d.drawRBox(x, y + 14, 18, 4, 1);
  d.drawFilledEllipse(x + 27, y + 14, 12, 10, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  d.setDrawColor(0); d.drawFilledEllipse(x + 27, y + 10, 9, 10);
  d.setDrawColor(1); d.drawFilledEllipse(x + 27, y + 11, 7, 7); d.drawFilledEllipse(x + 27, y + 9, 5, 8);
  d.setDrawColor(0); d.drawBox(x + 24, y + 8, 2, 3); d.drawBox(x + 29, y + 8, 2, 3); d.drawLine(x + 26, y + 14, x + 28, y + 14); d.setDrawColor(1);
}

inline void fuehle(float x, float y, float g) {
  intern::ax += (x - intern::ax) * 0.3f; intern::ay += (y - intern::ay) * 0.3f; intern::g = g;
}

inline void druecke(uint32_t jetzt) {
  using namespace intern;
  if (gross()) return;
  if ((lage == KAPUTT || lage == ZIEL) && jetzt - seit < 900) return;                // erst schauen, was passiert ist
  if (lage == ZIEL) nr++;
  lage = RUHIG; seit = jetzt; gelaufen = 0; gezaehlt = 0;
  x = y = vx = vy = 0;
  zufallWert ^= jetzt;
}

inline Ereignis weiter(uint32_t jetzt) {
  using namespace intern;
  uint32_t ms = jetzt - letzte;
  letzte = jetzt;
  if (ms > 100) ms = 100;
  if (lage == RUHIG) {                                                                // 3, 2, 1: So, wie ihr ihn jetzt haltet, ist flach
    int n = (jetzt - seit) / 700;
    if (n > gezaehlt && n < 3) { gezaehlt = n; return ZAEHLT; }
    if (n < 3) return NICHTS;
    nullX = fmaxf(-1.7f, fminf(1.7f, ax)); nullY = fmaxf(-1.7f, fminf(1.7f, ay));      // höchstens 10 Grad schief
    lage = LAEUFT; seit = jetzt;
    return LOS;
  }
  if (lage != LAEUFT && lage != BEREIT) return NICHTS;
  for (uint32_t i = 0; i < ms; i += 5) rolle((ms - i < 5 ? ms - i : 5) / 1000.0f);
  float w = hypotf(x, y);
  if (lage == BEREIT) {                                                               // beim Üben bleibt es am Rand liegen
    if (w > RAND - 5) { x *= (RAND - 5) / w; y *= (RAND - 5) / w; vx = vy = 0; }
    return NICHTS;
  }
  if (w > RAND || g < 4 || g > 17) { lage = KAPUTT; seit = jetzt; return PLATSCH; }
  if (jetzt - seit < takt()) return NICHTS;
  seit += takt();
  if (++gelaufen >= SCHRITTE) { lage = ZIEL; seit = jetzt; return GESCHAFFT; }
  float stoss = (28 + 4 * schwer()) * (0.7f + 0.6f * gelaufen / SCHRITTE) * (0.7f + 0.6f * zufall()), wohin = zufall() * 6.2831853f;
  vx += cosf(wohin) * stoss; vy += sinf(wohin) * stoss;                                // der Schritt schubst das Ei
  return SCHRITT;
}

template <class D> void zeichne(D& d, uint32_t jetzt) {
  using namespace intern;
  if (gross()) { loeffel(d); return; }
  if (lage == KAPUTT) { platsch(d, jetzt - seit); return; }
  if (lage == ZIEL) { geschafft(d, jetzt - seit); return; }
  d.drawCircle(97, 27, 26); d.drawCircle(97, 27, 25);
  ei(d, 97 - lroundf(x), 27 + lroundf(y), hypotf(x, y) > 11);
  char z[20]; if (jetzt / 2000 % 2) snprintf(z, sizeof z, "Knopf: Los!"); else snprintf(z, sizeof z, "%d Schritte", SCHRITTE);
  d.setFont(u8g2_font_5x8_tf); mitte(d, 97, 63, z);
}

}  // namespace FlitziEi
