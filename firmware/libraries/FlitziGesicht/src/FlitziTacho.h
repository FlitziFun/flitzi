// FlitziTacho – der Tacho rechts neben Flitzis Gesicht: Zeiger-Tacho mit Nadel, darunter die Zahl
//
//   ┌──────────────┐
//   │   ╭─────╮    │   Halbkreis 0 … 60 km/h, Striche alle 10 km/h
//   │  ╱   ╱   ╲   │   die Nadel federt weich von links nach rechts
//   │ 0   ●    60 │   kleiner Punkt am Rand = Top dieser Fahrt
//   │    23 km/h   │
//   │ Top36 Rek40  │
//   └──────────────┘
//
// Nach <U8g2lib.h> einbinden, dann etwa 30-mal pro Sekunde:
//   FlitziTacho::zeichne(oled, v, top, rekord, millis());
// Bereich: x = 67 … 127, rechts neben dem Gesicht.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include "FlitziFelder.h"
#include "FlitziOben.h"

namespace FlitziTacho {

namespace intern {
static float skala = 60;                     // Ende der Skala, km/h
static const int CX = 97;                    // Mitte des Halbkreises
static int CY = 30, R = 28;                  // mit Statuszeile darüber etwas tiefer und kleiner
static float nadel = 0, nadelV = 0;
static uint32_t letzte = 0;

static int rund(float w) { return (int)lroundf(w); }
// km/h -> Winkel: 0 links (180°), skala rechts (0°)
static float winkel(float kmh) {
  float a = kmh / skala;
  a = a < 0 ? 0 : (a > 1.04f ? 1.04f : a);   // knapp über Vollausschlag darf sie anschlagen
  return 3.14159f * (1 - a);
}
static float px(float w, float r) { return CX + cosf(w) * r; }
static float py(float w, float r) { return CY - sinf(w) * r; }
}  // namespace intern

template <class D> void zeichne(D& d, float kmh, float top, float rekord, uint32_t ms, long schritte = -1, const char* text = nullptr, int bis = 60) {   // schritte ab 0 oder text: stehen unten statt Top und Rekord
  using namespace intern;
  skala = bis;
  if (FlitziOben::belegt) { CY = 33; R = 23; }
  // Nadel als gedämpfte Feder: das GPS meldet sich nur einmal pro Sekunde
  float dt = letzte ? (ms - letzte) / 1000.0f : 0.03f;
  if (dt > 0.05f) dt = 0.05f;
  letzte = ms;
  nadelV += (40 * (kmh - nadel) - 9 * nadelV) * dt;
  nadel += nadelV * dt;
  if (nadel < 0) { nadel = 0; nadelV = 0; }

  // Skala: Bogen und Striche
  d.drawCircle(CX, CY, R, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  for (int k = 0; k <= bis; k += bis > 20 ? 5 : 2) {
    float w = winkel(k);
    float innen = k % 10 ? R - 3 : R - 6;   // lang alle 10 km/h, kurz dazwischen
    d.drawLine(rund(px(w, innen)), rund(py(w, innen)), rund(px(w, R)), rund(py(w, R)));
  }
  d.setFont(u8g2_font_4x6_tr);
  d.drawStr(68, CY + 7, "0");
  char ende[4]; snprintf(ende, sizeof ende, "%d", bis);
  d.drawStr(119, CY + 7, ende);
  // Top dieser Fahrt: kleiner Punkt außen am Bogen (nur wenn Platz ist)
  if (top > 0.5f && top <= bis) {
    float w = winkel(top);
    d.drawDisc(rund(px(w, R - 9)), rund(py(w, R - 9)), 1);
  }
  // Nadel mit Nabe
  float w = winkel(nadel);
  float sx = px(w, R - 4), sy = py(w, R - 4), qx = -sinf(w) * 1.2f, qy = -cosf(w) * 1.2f;
  d.drawTriangle(rund(CX - qx * 1.5f), rund(CY - qy * 1.5f), rund(CX + qx * 1.5f), rund(CY + qy * 1.5f), rund(sx), rund(sy));
  d.drawLine(CX, CY, rund(sx), rund(sy));
  d.drawDisc(CX, CY, 3);

  // Zahl darunter
  char z[8];
  snprintf(z, sizeof z, "%d", (int)lroundf(kmh < 0 ? 0 : kmh));
  d.setFont(u8g2_font_logisoso16_tn);
  int bz = d.getStrWidth(z);
  d.setFont(u8g2_font_5x8_tr);
  int be = d.getStrWidth("km/h");
  int x0 = CX - (bz + 2 + be) / 2;
  d.setFont(u8g2_font_logisoso16_tn);
  d.drawStr(x0, 53, z);
  d.setFont(u8g2_font_5x8_tr);
  d.drawStr(x0 + bz + 2, 53, "km/h");

  // Top und Rekord in einer Zeile
  char zeile[24];
  if (text) return FlitziFelder::unten(d, text, 63);
  if (schritte >= 0) { d.setFont(u8g2_font_4x6_tr); snprintf(zeile, sizeof zeile, "%ld Schritte", schritte); }
  else snprintf(zeile, sizeof zeile, "Top%d Rek%d", (int)lroundf(top), (int)lroundf(rekord));
  d.drawStr(CX - d.getStrWidth(zeile) / 2, 63, zeile);
}

}  // namespace FlitziTacho
