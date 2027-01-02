// FlitziMissweisung: wie weit eine Kompassnadel neben dem echten Norden liegt. In Österreich und Deutschland sind es 2027 drei bis fünf Grad.
//
//   FlitziMissweisung::grad(lat, lon)     // so viel zum Magnetkompass dazuzählen. Plus: Die Nadel zeigt zu weit nach Osten
#pragma once
#include <math.h>
#include <stdint.h>

namespace FlitziMissweisung {
namespace intern {
static const int SUED = -50, ZEILEN = 13, SPALTEN = 36;      // alle 10 Grad ein Wert
// Halbe Grad, von 50 Grad Süd bis 70 Grad Nord, je Zeile von 180 Grad West nach Osten. Gerechnet von tools/missweisung.py
static const int8_t TABELLE[ZEILEN][SPALTEN] = {
// TABELLE ANFANG
  {64, 64, 64, 62, 61, 61, 60, 58, 54, 46, 34, 20, 5, -8, -17, -23, -28, -33, -42, -55, -70, -85, -98, -108, -114, -116, -114, -104, -86, -58, -25, 6, 30, 46, 56, 62},
  {46, 47, 47, 46, 46, 45, 45, 45, 42, 36, 24, 7, -11, -25, -34, -38, -39, -40, -43, -52, -65, -77, -87, -92, -93, -87, -76, -60, -40, -21, -5, 9, 21, 31, 38, 43},
  {35, 36, 36, 36, 35, 34, 33, 33, 31, 25, 12, -6, -24, -37, -44, -47, -47, -45, -41, -41, -47, -56, -63, -66, -63, -55, -44, -30, -16, -6, 1, 8, 15, 22, 28, 32},
  {27, 28, 28, 28, 27, 26, 25, 24, 22, 15, 2, -15, -32, -43, -47, -48, -45, -38, -29, -21, -20, -25, -32, -36, -35, -30, -23, -14, -5, 0, 3, 6, 11, 17, 22, 25},
  {23, 22, 22, 22, 22, 21, 19, 18, 16, 9, -4, -20, -34, -43, -44, -41, -34, -25, -16, -8, -4, -5, -10, -16, -17, -16, -12, -6, -1, 2, 2, 3, 7, 13, 18, 21},
  {20, 20, 19, 19, 18, 18, 17, 15, 12, 4, -9, -23, -34, -40, -38, -32, -23, -14, -7, -2, 3, 3, 0, -5, -7, -7, -6, -3, 0, 1, -1, 0, 4, 10, 15, 19},
  {18, 18, 18, 18, 18, 18, 16, 14, 9, 1, -12, -24, -33, -35, -32, -24, -16, -8, -2, 2, 5, 6, 4, 1, -2, -3, -3, -2, -1, -2, -4, -4, 0, 5, 11, 16},
  {16, 17, 18, 19, 20, 20, 18, 15, 8, -2, -14, -25, -31, -31, -27, -19, -11, -4, 1, 4, 7, 8, 7, 4, 2, 1, 0, -1, -2, -4, -8, -9, -6, 0, 6, 12},
  {12, 16, 19, 22, 23, 24, 22, 17, 8, -3, -16, -26, -30, -28, -23, -17, -9, -2, 3, 6, 8, 10, 9, 7, 6, 4, 3, 0, -3, -8, -12, -14, -12, -7, -1, 6},
  {8, 14, 20, 24, 27, 28, 25, 19, 9, -5, -18, -28, -31, -29, -23, -16, -9, -2, 3, 7, 10, 12, 13, 13, 12, 10, 7, 2, -4, -11, -17, -20, -19, -14, -7, 0},
  {4, 12, 20, 26, 30, 32, 30, 22, 10, -7, -22, -32, -35, -33, -27, -19, -11, -4, 3, 9, 13, 17, 20, 22, 22, 19, 14, 6, -5, -15, -23, -26, -24, -20, -13, -5},
  {1, 10, 19, 27, 33, 36, 34, 25, 9, -12, -30, -41, -44, -41, -34, -26, -17, -7, 2, 10, 18, 25, 31, 35, 36, 34, 26, 13, -4, -19, -28, -32, -30, -25, -17, -9},
  {-4, 6, 17, 26, 33, 36, 34, 23, 1, -27, -48, -57, -58, -53, -45, -34, -23, -11, 1, 13, 25, 36, 45, 53, 58, 58, 50, 32, 6, -19, -33, -38, -37, -31, -23, -14},
  // TABELLE ENDE
};
}  // namespace intern

// Näher an den Polen dreht sich die Richtung zu schnell für die grobe Tabelle, dort bleibt es bei 0
inline float grad(double lat, double lon) {
  using namespace intern;
  const float y = (lat - SUED) / 10, x = (lon + 180) / 10;
  if (!(y >= 0 && y <= ZEILEN - 1 && x >= 0 && x <= SPALTEN)) return 0;
  const int i = y < ZEILEN - 1 ? (int)y : ZEILEN - 2, j = (int)x;
  const float fy = y - i, fx = x - j;
  auto zeile = [&](int z) { return TABELLE[z][j % SPALTEN] * (1 - fx) + TABELLE[z][(j + 1) % SPALTEN] * fx; };
  return (zeile(i) * (1 - fy) + zeile(i + 1) * fy) / 2;
}
}  // namespace FlitziMissweisung
