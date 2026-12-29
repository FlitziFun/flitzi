// FlitziSpiel – was die Spiele Stopptanz, Knopf-Duell, Flitzi sagt, Eckenjagd und Labyrinth gemeinsam haben
#pragma once

#include "FlitziGesicht.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>

namespace FlitziSpiel {

struct Zufall {
  uint32_t w = 20261;
  void ruehre(uint32_t n) { w ^= n * 2654435761u; if (!w) w = 1; }
  uint32_t bis(uint32_t n) { w ^= w << 13; w ^= w >> 17; w ^= w << 5; return w % n; }              // 0 … n-1
};

template <class D> void mitte(D& d, int cx, int y, const char* t) { d.drawUTF8(cx - d.getUTF8Width(t) / 2, y, t); }

// Vor dem Spiel: Flitzi links, rechts der Name und zwei Zeilen, unten was zu tun ist
template <class D> void bereit(D& d, uint32_t ms, const char* name, const char* z1, const char* z2, const char* unten, int gesicht = 0) {
  FlitziGesicht::kopf(d, ms, 27, 32, 0.85f, gesicht);
  d.setFont(u8g2_font_helvB08_tf); mitte(d, 92, 14, name);
  d.setFont(u8g2_font_5x7_tf); mitte(d, 92, 28, z1); mitte(d, 92, 38, z2);
  d.setDrawColor(0); d.drawBox(0, 52, 128, 12); d.setDrawColor(1);
  d.setFont(u8g2_font_6x12_tf);
  if (ms % 1200 < 900) mitte(d, 64, 62, unten);
}

// Die Zeichen der zwei Knöpfe: ▶ und ■
template <class D> void start(D& d, int cx, int cy, int r) { d.drawTriangle(cx - r, cy - r, cx - r, cy + r, cx + r, cy); }
template <class D> void stopp(D& d, int cx, int cy, int r) { d.drawBox(cx - r, cy - r, 2 * r + 1, 2 * r + 1); }

}  // namespace FlitziSpiel
