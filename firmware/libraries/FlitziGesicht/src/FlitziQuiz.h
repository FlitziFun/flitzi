// FlitziQuiz – die Bilder für das Song-Quiz. Füllt das ganze Display.
//
//   FlitziQuiz::bereit(oled, millis(), runde, "Flitzi piept");
//   FlitziQuiz::raten(oled, millis(), anschlaege, fortschritt, durchgang, pause);
//   FlitziQuiz::countdown(oled, millis(), nochMs);
//   FlitziQuiz::loesung(oled, "Für Elise", "Ludwig van Beethoven");
// Nach <U8g2lib.h> einbinden.
#pragma once

#include "FlitziGesicht.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace FlitziQuiz {
namespace intern {
static uint32_t gezaehlt = 0, schlug = 0, noteSeit[4] = {0, 0, 0, 0};
static int noteNr = 0;

template <class D> void mittig(D& d, int cx, int y, const char* t) { d.drawUTF8(cx - d.getUTF8Width(t) / 2, y, t); }

// Bricht einen Text an den Leerzeichen um. Liefert die Zahl der Zeilen; mit malen = false wird nur gezählt.
template <class D> int umbruch(D& d, const char* text, int y, int abstand, int hoechstens, bool malen) {
  char zeile[96] = "";
  int n = 0;
  while (*text || *zeile) {
    size_t l = strcspn(text, " ");
    char probe[96];
    if (l > 40) l = 40;
    snprintf(probe, sizeof probe, "%s%s%.*s", zeile, *zeile && l ? " " : "", (int)l, text);
    if (*text && (!*zeile || d.getUTF8Width(probe) <= 124)) {
      strcpy(zeile, probe); text += l; while (*text == ' ') text++;
      continue;
    }
    if (malen && n < hoechstens) mittig(d, 64, y + n * abstand, zeile);
    n++; *zeile = 0;
  }
  return n;
}
}  // namespace intern

template <class D> void bereit(D& d, uint32_t ms, int runde, const char* art) {
  using namespace intern;
  FlitziGesicht::kopf(d, ms, 27, 32, 0.85f, 0);
  char z[16]; snprintf(z, sizeof z, "Runde %d", runde);
  d.setFont(u8g2_font_helvB10_tf); mittig(d, 91, 24, z);
  d.setFont(u8g2_font_6x12_tf);
  if (ms % 1000 < 700) mittig(d, 91, 42, "Knopf!");
  mittig(d, 64, 61, art);
}

// Flitzi mit Körper, Armen und Beinen. Er bewegt sich bei jedem Ton und gleitet dazwischen weiter.
//   art 0: dirigieren, 1: tanzen, 2: verbeugen (kurz bevor das Lied noch einmal kommt)
namespace intern {
template <class D> void glied(D& d, float x0, float y0, float x1, float y1) {   // zwei Pixel dick
  int a = lroundf(x0), b = lroundf(y0), c = lroundf(x1), e = lroundf(y1);
  d.drawLine(a, b, c, e);
  if (abs(c - a) > abs(e - b)) d.drawLine(a, b + 1, c, e + 1); else d.drawLine(a + 1, b, c + 1, e);
}

template <class D> void figur(D& d, uint32_t ms, int cx, uint32_t ton, int art) {
  static const int8_t TAKT[4][4] = {{12, 7, -12, 7}, {4, 1, -14, 0}, {15, 0, -5, 1}, {10, -12, -10, -12}};   // unten, innen, außen, oben: rechte und linke Hand
  float p = (ms - schlug) / 190.0f;
  if (p > 1) p = 1;
  p = p * p * (3 - 2 * p);                                        // weich losfahren und ankommen
  float hx = 0, hy = 0, kopfX = 0, kopfY = 0, rx, ry, lx, ly, bein = 0;
  if (art == 0) {
    const int8_t *v = TAKT[(ton + 3) & 3], *n = TAKT[ton & 3];
    rx = v[0] + (n[0] - v[0]) * p; ry = v[1] + (n[1] - v[1]) * p;
    lx = v[2] + (n[2] - v[2]) * p; ly = v[3] + (n[3] - v[3]) * p;
    kopfX = rx / 8;
  } else if (art == 1) {
    float s = (ton & 1 ? 1 : -1) * (2 * p - 1);                   // -1 … 1: links und rechts im Wechsel
    hx = 4 * s; hy = -3 * sinf(p * 3.1416f); kopfX = -2 * s; bein = s;
    rx = 12; ry = -10 * s; lx = -12; ly = 10 * s;
  } else { rx = 7; ry = 7; lx = -7; ly = 7; kopfY = 3; }
  namespace G = FlitziGesicht::intern;                            // dieselben Teile wie beim Flitzi neben dem Tacho, nur etwas kleiner
  const float u = 0.8f;
  int x = cx + lroundf(hx), y = 31 + lroundf(hy);
  d.setDrawColor(1);
  for (int seite = -1; seite <= 1; seite += 2) {                  // Beine: ein Fuß hebt sich
    float hoch = bein * seite < 0 ? 3 * fabsf(bein) : 0, fx = cx + seite * (5 + (hoch ? 1 : 0)), fy = 48 - hoch;
    G::dick(d, x + seite * 3, y + 8, (x + seite * 3 + fx) / 2 + seite, (y + 8 + fy) / 2, u);
    G::dick(d, (x + seite * 3 + fx) / 2 + seite, (y + 8 + fy) / 2, fx, fy, u);
    d.drawBox(lroundf(fx) - (seite > 0 ? 1 : 3), lroundf(fy), 5, 2);
  }
  G::rumpf(d, ms / 1000.0f, x, y, u);
  for (int seite = -1; seite <= 1; seite += 2) {
    float ax = x + seite * 5, ay = y + 2, wx = ax + (seite > 0 ? rx : lx) * 0.85f, wy = ay + (seite > 0 ? ry : ly) * 0.9f;
    G::dick(d, ax, ay, wx, wy, u);
    d.drawDisc(lroundf(wx), lroundf(wy), 2);
    if (art == 0 && seite > 0) d.drawLine(lroundf(wx), lroundf(wy), lroundf(wx) + 6, lroundf(wy) - 9);   // Taktstock
  }
  int kx = x + lroundf(kopfX), ky = y - 14 + lroundf(kopfY);
  if (ky < 16) ky = 16;                                           // die Antenne bleibt im Bild, sonst zieht das Display einen Strich nach unten
  d.setDrawColor(0); d.drawBox(kx - 12, ky - 11, 24, 23);         // der Kopf ist vor Armen und Körper
  d.setDrawColor(1); if (y > ky + 11) d.drawLine(kx, ky + 11, x, y);               // Hals
  FlitziGesicht::kopf(d, ms, kx, ky, 0.5f, art != 2 && ms - schlug < 150 ? 1 : 0);
}
}  // namespace intern

// anteil: wie weit der Ausschnitt ist (0 bis 1). durchgang: 0 beim ersten Mal. pause: gleich geht er von vorn los.
template <class D> void raten(D& d, uint32_t ms, uint32_t anschlaege, float anteil, int durchgang, bool pause) {
  using namespace intern;
  if (anschlaege != gezaehlt) { gezaehlt = anschlaege; schlug = ms; if (anschlaege % 2 == 0) { noteSeit[noteNr] = ms; noteNr = (noteNr + 1) & 3; } }
  for (int i = 0; i < 4; i++) {
    uint32_t alt = ms - noteSeit[i];
    if (!noteSeit[i] || alt > 1300) continue;
    int x = 62 + i * 18 + lroundf(3 * sinf(alt / 170.0f)), y = 41 - alt / 42;
    d.drawDisc(x, y, 2); d.drawLine(x + 2, y, x + 2, y - 7); d.drawLine(x + 3, y - 7, x + 5, y - 5);
  }
  figur(d, ms, 29, anschlaege, pause ? 2 : durchgang & 1);
  d.setDrawColor(0); d.drawBox(82, 3, 28, 41); d.setDrawColor(1);
  d.setFont(u8g2_font_logisoso32_tf); mittig(d, 96, 39 + lroundf(2 * sinf(ms / 260.0f)), "?");
  d.drawRFrame(1, 47, 126, 5, 2);                                 // Balken: Ist er voll, beginnt der Ausschnitt von vorn
  int voll = lroundf(122 * (anteil < 0 ? 0 : anteil > 1 ? 1 : anteil));
  if (voll) d.drawBox(3, 48, voll, 3);
  d.setFont(u8g2_font_6x12_tf); mittig(d, 64, 62, pause ? "Gleich noch mal!" : "Erkannt? Knopf!");
}

template <class D> void countdown(D& d, uint32_t ms, uint32_t noch) {
  using namespace intern;
  FlitziGesicht::kopf(d, ms, 27, 32, 0.85f, 2);
  char z[8]; snprintf(z, sizeof z, "%d", (int)((noch + 999) / 1000 % 100));
  int teil = noch % 1000;                                         // ein Kreis läuft jede Sekunde einmal herum
  for (int i = 0; i < 36; i++) if (i * 1000 / 36 < teil) {
    float w = i * 0.1745f - 1.5708f;
    d.drawDisc(94 + lroundf(24 * cosf(w)), 26 + lroundf(24 * sinf(w)), 1);
  }
  d.setFont(u8g2_font_logisoso28_tn); mittig(d, 94, 40, z);
  d.setFont(u8g2_font_6x12_tf); mittig(d, 64, 61, "Titel und Sänger?");
}

template <class D> void loesung(D& d, const char* titel, const char* saenger) {
  using namespace intern;
  d.setFont(u8g2_font_helvB12_tf);
  int hoch = 16, n = umbruch(d, titel, 0, 0, 9, false);
  if (n > 2) { d.setFont(u8g2_font_helvB10_tf); hoch = 13; n = umbruch(d, titel, 0, 0, 9, false); }
  if (n > 3) n = 3;
  int y = n == 3 ? 13 : 25 - (n - 2) * hoch / 2;
  umbruch(d, titel, y, hoch, n, true);
  d.drawLine(44, 47, 84, 47);
  d.setFont(u8g2_font_6x12_tf);
  if (d.getUTF8Width(saenger) > 126) d.setFont(u8g2_font_5x8_tf);
  mittig(d, 64, 60, saenger);
}

template <class D> void hinweis(D& d, uint32_t ms, const char* z1, const char* z2) {
  using namespace intern;
  FlitziGesicht::kopf(d, ms, 64, 28, 0.72f, 0);
  d.setFont(u8g2_font_6x10_tf); d.setDrawColor(0); d.drawBox(0, 44, 128, 20); d.setDrawColor(1);
  mittig(d, 64, 52, z1); mittig(d, 64, 62, z2);
}
}  // namespace FlitziQuiz
