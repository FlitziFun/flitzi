// FlitziKugel – das Kugel-Labyrinth: Flitzi kippen, die Kugel rollt. Jede Stufe hat ein neues, engeres Labyrinth, ab Stufe 4 mit Löchern.
//
//   FlitziKugel::an(stufe);                      // Spiel gewählt: hier geht es weiter
//   FlitziKugel::druecke(millis());              // Startknopf: los
//   FlitziKugel::fuehle(ax, ay);                 // Beschleunigung mit Schwerkraft
//   switch (FlitziKugel::weiter(millis())) …     // LOCH, GESCHAFFT …
//   FlitziKugel::zeichne(oled, millis());
#pragma once

#include "FlitziSpiel.h"
#include <string.h>

namespace FlitziKugel {
enum Stand : uint8_t { BEREIT, FLACH, ROLLT, GEFALLEN, ZIEL };
enum Ereignis : uint8_t { NICHTS, ZAEHLT, LOS, LOCH, GESCHAFFT, ABBRUCH };

namespace intern {
static const int MAXC = 11, MAXR = 7, R = 2;               // die Kugel ist 5 Pixel breit
static Stand lage = BEREIT;
static int nr = 1, gross = 15, spalten = 6, reihen = 4, gezaehlt = 0, ziel = 0, loecher = 0;
static uint8_t offen[MAXC * MAXR], loch[6];                 // offen: Bit 0 nach rechts, Bit 1 nach unten
static float ax = 0, ay = 0, nullX = 0, nullY = 0, x = 0, y = 0, vx = 0, vy = 0;
static uint32_t seit = 0, losAb = 0, letzte = 0, dauer = 0;
static FlitziSpiel::Zufall zufall;
inline void neu(Stand s, uint32_t t) { lage = s; seit = t; }
inline int mitteX(int f) { return f % spalten * gross + gross / 2; }
inline int mitteY(int f) { return f / spalten * gross + gross / 2; }
inline bool geht(int f, int r) {                            // 0 rechts, 1 unten, 2 links, 3 oben
  int c = f % spalten, z = f / spalten;
  if (r == 0) return c + 1 < spalten && offen[f] & 1;
  if (r == 1) return z + 1 < reihen && offen[f] & 2;
  if (r == 2) return c > 0 && offen[f - 1] & 1;
  return z > 0 && offen[f - spalten] & 2;
}
inline int nachbar(int f, int r) { return r == 0 ? f + 1 : r == 1 ? f + spalten : r == 2 ? f - 1 : f - spalten; }

inline void baue() {
  gross = nr == 1 ? 15 : nr == 2 ? 12 : nr < 7 ? 10 : 8;
  spalten = 92 / gross; reihen = 62 / gross;
  if (spalten > MAXC) spalten = MAXC;
  if (reihen > MAXR) reihen = MAXR;
  int n = spalten * reihen, stapel[MAXC * MAXR], h = 0;
  bool da[MAXC * MAXR] = {false};
  memset(offen, 0, sizeof offen);
  stapel[h++] = 0; da[0] = true;
  while (h) {                                               // jedes Feld ist auf genau einem Weg zu erreichen
    int f = stapel[h - 1], wahl[4], w = 0;
    for (int r = 0; r < 4; r++) {
      int c = f % spalten, z = f / spalten;
      if ((r == 0 && c + 1 == spalten) || (r == 1 && z + 1 == reihen) || (r == 2 && !c) || (r == 3 && !z)) continue;
      if (!da[nachbar(f, r)]) wahl[w++] = r;
    }
    if (!w) { h--; continue; }
    int r = wahl[zufall.bis(w)], g = nachbar(f, r);
    if (r == 0) offen[f] |= 1; else if (r == 1) offen[f] |= 2; else if (r == 2) offen[g] |= 1; else offen[g] |= 2;
    da[g] = true; stapel[h++] = g;
  }
  int weit[MAXC * MAXR], reihe[MAXC * MAXR], a = 0, e = 0;  // das Ziel ist das Feld mit dem längsten Weg
  for (int i = 0; i < n; i++) weit[i] = -1;
  weit[0] = 0; reihe[e++] = 0;
  while (a < e) { int f = reihe[a++]; for (int r = 0; r < 4; r++) if (geht(f, r) && weit[nachbar(f, r)] < 0) { weit[nachbar(f, r)] = weit[f] + 1; reihe[e++] = nachbar(f, r); } }
  ziel = reihe[n - 1];
  loecher = 0;                                              // Löcher nur in Sackgassen: Der richtige Weg bleibt immer frei
  int will = nr < 4 ? 0 : nr - 3 > 6 ? 6 : nr - 3;
  for (int i = n - 2; i > 0 && loecher < will; i--) {
    int f = reihe[i], w = 0;
    for (int r = 0; r < 4; r++) w += geht(f, r);
    if (w == 1) loch[loecher++] = f;
  }
}
inline void anfang() { x = mitteX(0); y = mitteY(0); vx = vy = 0; }

// Ist an dieser Stelle eine Wand? Wände liegen auf den Linien zwischen den Feldern.
inline bool wand(int px, int py) {
  if (px <= 0 || py <= 0 || px >= spalten * gross || py >= reihen * gross) return true;
  bool sx = px % gross == 0, sy = py % gross == 0;
  if (!sx && !sy) return false;
  int c = px / gross, z = py / gross, f = z * spalten + c;
  if (sx && sy) return !(offen[f - 1] & 1) || !(offen[f - 1 - spalten] & 1) || !(offen[f - spalten] & 2) || !(offen[f - spalten - 1] & 2);
  return sx ? !(offen[f - 1] & 1) : !(offen[f - spalten] & 2);
}
inline bool stoesst(float a, float b) {
  int px = lroundf(a), py = lroundf(b);
  for (int i = -R; i <= R; i++) if (wand(px + i, py - R) || wand(px + i, py + R) || wand(px - R, py + i) || wand(px + R, py + i)) return true;
  return false;
}
inline void rolle(float dt) {
  float nx = ax - nullX, ny = ay - nullY;
  vx += (-nx * 34 - vx * 1.8f) * dt; vy += (ny * 34 - vy * 1.8f) * dt;
  vx = fmaxf(-75, fminf(75, vx)); vy = fmaxf(-75, fminf(75, vy));
  float a = x + vx * dt, b = y + vy * dt;                  // höchstens ein halber Pixel pro Schritt: Keine Wand wird übersprungen
  if (stoesst(a, y)) vx *= -0.25f; else x = a;
  if (stoesst(x, b)) vy *= -0.25f; else y = b;
}
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline int stufe() { return intern::nr; }
inline bool laeuft() { return intern::lage == FLACH || intern::lage == ROLLT || intern::lage == GEFALLEN; }
inline float sekunden() { return intern::dauer / 1000.0f; }
inline void stopp() { intern::lage = BEREIT; }
inline void an(int stufe) { intern::nr = stufe < 1 ? 1 : stufe > 99 ? 99 : stufe; intern::lage = BEREIT; }
inline void fuehle(float x, float y) { intern::ax += (x - intern::ax) * 0.3f; intern::ay += (y - intern::ay) * 0.3f; }

inline void druecke(uint32_t t) {
  using namespace intern;
  if (laeuft() || (lage == ZIEL && t - seit < 900)) return;
  if (lage == ZIEL && nr < 99) nr++;
  zufall.ruehre(t); baue(); anfang(); gezaehlt = 0; neu(FLACH, t);
}

inline Ereignis weiter(uint32_t t) {
  using namespace intern;
  uint32_t ms = t - letzte, um = t - seit;
  letzte = t;
  if (ms > 100) ms = 100;
  if (lage == FLACH) {
    int n = um / 700;
    if (n > gezaehlt && n < 3) { gezaehlt = n; return ZAEHLT; }
    if (n < 3) return NICHTS;
    nullX = fmaxf(-1.7f, fminf(1.7f, ax)); nullY = fmaxf(-6, fminf(6, ay));   // so, wie ihr ihn haltet, ist gerade: zu euch gekippt bis etwa 38 Grad
    neu(ROLLT, t); losAb = t; return LOS;
  }
  if (lage == GEFALLEN) { if (um > 1100) { anfang(); lage = ROLLT; } return NICHTS; }
  if (lage != ROLLT) return NICHTS;
  if (t - losAb > 300000) { lage = BEREIT; return ABBRUCH; }        // fünf Minuten: Da spielt niemand mehr
  for (uint32_t i = 0; i < ms; i += 5) rolle((ms - i < 5 ? ms - i : 5) / 1000.0f);
  for (int i = 0; i < loecher; i++) if (hypotf(x - mitteX(loch[i]), y - mitteY(loch[i])) < 2.6f) { neu(GEFALLEN, t); return LOCH; }
  if (hypotf(x - mitteX(ziel), y - mitteY(ziel)) < 3.2f) { dauer = t - losAb; neu(ZIEL, t); return GESCHAFFT; }
  return NICHTS;
}

template <class D> void zeichne(D& d, uint32_t t) {
  using namespace intern;
  char z[28];
  uint32_t um = t - seit;
  if (lage == BEREIT) { snprintf(z, sizeof z, "Stufe %d", nr); FlitziSpiel::bereit(d, t, "Labyrinth", z, "Ruhig halten!", "Start: los!"); return; }
  if (lage == ZIEL) {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 1);
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, 92, 14, "Im Ziel!");
    d.setFont(u8g2_font_6x12_tf); snprintf(z, sizeof z, "%d,%d", (int)(dauer / 1000), (int)(dauer / 100 % 10)); FlitziSpiel::mitte(d, 92, 30, z); FlitziSpiel::mitte(d, 92, 42, "Sekunden");
    d.setDrawColor(0); d.drawBox(0, 52, 128, 12); d.setDrawColor(1);
    snprintf(z, sizeof z, "Start: Stufe %d", nr + 1); if (t % 1200 < 900) FlitziSpiel::mitte(d, 64, 62, z);
    return;
  }
  const int b = spalten * gross, h = reihen * gross;
  d.drawFrame(0, 0, b + 1, h + 1);
  for (int f = 0; f < spalten * reihen; f++) {
    int l = f % spalten * gross, o = f / spalten * gross;
    if (f % spalten + 1 < spalten && !(offen[f] & 1)) d.drawLine(l + gross, o, l + gross, o + gross);
    if (f / spalten + 1 < reihen && !(offen[f] & 2)) d.drawLine(l, o + gross, l + gross, o + gross);
  }
  for (int i = 0; i < loecher; i++) d.drawCircle(mitteX(loch[i]), mitteY(loch[i]), gross > 8 ? 3 : 2);
  int fx = mitteX(ziel), fy = mitteY(ziel);                         // Fahne
  d.drawLine(fx - 1, fy - 3, fx - 1, fy + 3); d.drawTriangle(fx, fy - 3, fx, fy + 1, fx + 3, fy - 1);
  if (lage != GEFALLEN) d.drawDisc(lroundf(x), lroundf(y), R);
  else if (um < 500) d.drawDisc(lroundf(x), lroundf(y), um < 250 ? 1 : 0);
  d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 111, 8, "Stufe");
  d.setFont(u8g2_font_helvB12_tf); snprintf(z, sizeof z, "%d", nr); FlitziSpiel::mitte(d, 111, 24, z);
  if (lage == FLACH) { d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 111, 36, "flach!"); snprintf(z, sizeof z, "%d", 3 - gezaehlt); d.setFont(u8g2_font_helvB18_tn); FlitziSpiel::mitte(d, 111, 60, z); }
  else if (lage == GEFALLEN) { d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 111, 42, "Plumps!"); }
  else { d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 111, 40, "Zeit"); d.setFont(u8g2_font_6x12_tf); snprintf(z, sizeof z, "%d", (int)((t - losAb) / 1000)); FlitziSpiel::mitte(d, 111, 52, z); }
}
}  // namespace FlitziKugel
