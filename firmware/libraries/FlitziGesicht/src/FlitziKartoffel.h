// FlitziKartoffel: die Aktivität Heiße Kartoffel
//
// Flitzi wird im Kreis weitergegeben und tickt immer schneller. Wer ihn hält, wenn er schreit, ist raus.
// Wie lange eine Runde dauert, weiß niemand: 12 bis 40 Sekunden.
//   FlitziKartoffel::bereit();                 // wartet auf den Startknopf, auch als Abbruch
//   FlitziKartoffel::knopf();                  // startet eine Runde
//   int p = FlitziKartoffel::takt(millis());   // in loop(): 1 = tick, 2 = erwischt, sonst 0
//   FlitziKartoffel::zeichne(oled, millis());  // statt des Tachos
#pragma once
#include <Arduino.h>

namespace FlitziKartoffel {

namespace intern {
static bool tickt = false, erwischt = false;
static unsigned long start = 0, dauer = 0, naechster = 0, letzter = 0, ende = 0;
}  // namespace intern

inline bool laeuft() { return intern::tickt; }
inline void bereit() { intern::tickt = intern::erwischt = false; }
static inline void los() {
  using namespace intern;
  tickt = true; erwischt = false;
  start = millis(); letzter = 0; naechster = start + 400;
  dauer = 12000 + esp_random() % 28001;
}
inline void knopf() { if (!intern::tickt) los(); }

inline int takt(unsigned long t) {
  using namespace intern;
  if (!tickt) return 0;
  if (t - start >= dauer) { tickt = false; erwischt = true; ende = t; return 2; }
  if ((long)(t - naechster) < 0) return 0;
  letzter = t;
  naechster = t + 850 - (unsigned long)(690.0f * (t - start) / dauer);   // von 850 bis 160 ms
  return 1;
}

template <class OLED> void zeichne(OLED& d, unsigned long t) {
  using namespace intern;
  float p = erwischt ? 1 : (tickt ? (float)(t - start) / dauer : 0);
  int x = 64, y = 28;
  if (tickt && letzter && t - letzter < 90) y -= 2 + (int)(3 * p);       // hüpft bei jedem Ticken
  if (tickt && p > .5f) x += (int)(sinf(t * .06f) * 3 * p);
  d.drawFilledEllipse(x - 7, y + 1, 21, 17); d.drawFilledEllipse(x + 9, y - 1, 19, 16);   // die Kartoffel, ein bisschen krumm
  d.setDrawColor(0);
  if (erwischt) {                                                             // Augen zu Kreuzen
    for (int s = -1; s <= 1; s += 2) { int ex = x + s * 9; d.drawLine(ex - 3, y - 6, ex + 3, y); d.drawLine(ex - 3, y, ex + 3, y - 6); }
    d.drawCircle(x, y + 12, 6, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  } else {
    int r = p > .6f ? 4 : 3;
    d.drawDisc(x - 9, y - 3, r); d.drawDisc(x + 9, y - 3, r);
    if (p > .6f) d.drawDisc(x, y + 8, 3); else d.drawCircle(x, y + 3, 6, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  }
  d.drawPixel(x - 20, y + 5); d.drawPixel(x + 21, y - 4); d.drawPixel(x + 19, y + 6); d.drawPixel(x - 17, y - 8);
  d.setDrawColor(1);
  if (tickt)                                                                  // Dampf, je heißer, desto mehr
    for (int i = 0; i < 2 + (int)(4 * p); i++) {
      int sx = (i & 1) ? 98 + (i / 2) * 9 : 30 - (i / 2) * 9;
      for (int k = 0; k < 18; k++) d.drawPixel(sx + (int)lroundf(sinf(k * .5f + t * .012f + i) * 2.5f), 40 - k);
    }
  d.setFont(u8g2_font_helvB08_tr);
  const char* z = erwischt ? (((t - ende) / 2000) & 1 ? "Start: noch mal" : "Erwischt!") : (tickt ? "Weitergeben!" : "Start: los!");
  d.drawStr(64 - d.getStrWidth(z) / 2, 62, z);
}

}  // namespace FlitziKartoffel
