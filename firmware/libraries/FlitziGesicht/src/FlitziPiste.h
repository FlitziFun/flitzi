// FlitziPiste – das Spiel Pistenflitzer: Flitzi saust auf dem Schlitten den Berg hinunter.
// Flitzi kippen lenkt an Tannen und Schneemännern vorbei. Über eine Schanze springt er, in der Luft trifft ihn nichts.
// Gespielt wird im Sitzen, nie auf der eigenen Fahrt.
//
//   FlitziPiste::an(rekord);                     // Spiel gewählt: So viele Meter waren es bisher höchstens
//   FlitziPiste::druecke(millis());             // Startknopf: los
//   FlitziPiste::fuehle(ax);                    // Beschleunigung quer, mit Schwerkraft
//   switch (FlitziPiste::weiter(millis())) …    // HUI, RUMMS, VORBEI …
//   FlitziPiste::zeichne(oled, millis());
#pragma once

#include "FlitziSpiel.h"

namespace FlitziPiste {
enum Stand : uint8_t { BEREIT, ZAEHLEN, FAEHRT, ENDE };
enum Ereignis : uint8_t { NICHTS, ZAEHLT, LOS, HUI, GELANDET, RUMMS, VORBEI };
enum Art : uint8_t { TANNE, SCHNEEMANN, SCHANZE };

// Entfernungen in „Längen“: Bei 1 fährt Flitzi, bei FERN taucht alles auf. Quer geht die Piste von -1 bis 1.
struct Ding { float weit, quer; Art art; bool gezaehlt; };

namespace intern {
static const int MAX = 20, MITTE = 47, HORIZONT = 15, TIEF = 45, BREIT = 62, SPUREN = 5, HERZEN = 3;
static constexpr float FERN = 11, SPUR = 0.39f, RAND = 0.84f, NAH = 0.25f, FOLGT = 0.45f, METER = 4, SPRUNG = 1100, VOLL = 4;
// Die Piste ist breiter als das Display, das Bild fährt mit Flitzi ein Stück mit (FOLGT). VOLL: so viel m/s² quer lenkt ganz an den Rand, etwa 24 Grad
static Stand lage = BEREIT;
static bool besser = false;                                // Rekord in dieser Fahrt geschafft
static Ding dinge[MAX];
static int beste = 0, anzahl = 0, herzen = HERZEN, gezaehlt = 0, frei = 2;       // frei: Spur, die in der letzten Reihe offen war
static float ax = 0, nullX = 0, x = 0, weg = 0, tempo = 0, naechste = 0;
static uint32_t seit = 0, letzte = 0, losAb = 0, rummsAb = 0, flugAb = 0;
static FlitziSpiel::Zufall zufall;

inline float ziel() { return fmaxf(-RAND, fminf(RAND, -(ax - nullX) / VOLL * RAND)); }     // dorthin lenkt ihr gerade
inline void neu(Stand s, uint32_t t) { lage = s; seit = t; }
inline bool benommen(uint32_t t) { return rummsAb && t - rummsAb < 1600; }     // nach einem Rumms kurz unverwundbar
// Wie hoch ist er im Sprung? 0 am Boden, 1 ganz oben
inline float hoch(uint32_t t) { if (!flugAb) return 0; float f = (t - flugAb) / SPRUNG; return f < 1 ? 4 * f * (1 - f) : 0; }
inline void stelle(int spur, Art art) {
  if (anzahl < MAX) dinge[anzahl++] = {FERN, (spur - SPUREN / 2) * SPUR, art, false};
}
// Eine Reihe lässt immer eine Spur frei, und zwar höchstens eine Spur neben der letzten freien
inline void reihe(uint32_t t) {
  const uint32_t um = t - losAb;
  const int alt = frei;
  int neu = frei + (int)zufall.bis(3) - 1;
  frei = neu < 0 ? 0 : neu >= SPUREN ? SPUREN - 1 : neu;
  bool voll[SPUREN] = {};
  voll[frei] = true;
  int viele = um > 45000 ? 3 + zufall.bis(2) : um > 15000 ? 2 + zufall.bis(2) : 2;
  if (frei != alt) { stelle(alt, zufall.bis(2) ? TANNE : SCHNEEMANN); voll[alt] = true; viele--; }   // hier war gerade noch frei: Man muss lenken
  while (viele > 0) { int s = zufall.bis(SPUREN); if (!voll[s]) { stelle(s, zufall.bis(5) < 3 ? TANNE : SCHNEEMANN); voll[s] = true; viele--; } }
  if (um < 4000 || zufall.bis(100) >= 45) return;
  int s = zufall.bis(SPUREN);                               // zwischen den Hindernissen lockt manchmal eine Schanze
  if (!voll[s] || s == frei) stelle(s, SCHANZE);
}
// Piste als Bild: wie weit unten, wie groß und wie weit seitlich ist etwas in dieser Entfernung?
inline float gross(float weit) { return 1 / weit; }
inline int zeile(float weit) { return HORIZONT + lroundf(TIEF * gross(weit)); }
inline float kurve() { return 20 * sinf(weg / 13) * fminf(1, weg / 30); }
inline float mitte(float weit) { float f = 1 - fminf(1, gross(weit)); return MITTE + kurve() * f * f - FOLGT * x * BREIT * gross(weit); }
inline int spalte(float weit, float quer) { return lroundf(mitte(weit) + quer * BREIT * gross(weit)); }
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline bool laeuft() { return intern::lage == ZAEHLEN || intern::lage == FAEHRT; }
inline int meter() { return (int)(intern::weg * intern::METER); }
inline int rekord() { return intern::beste; }
inline bool neuerRekord() { return intern::besser; }
inline void an(int rekord) { intern::beste = rekord; intern::lage = BEREIT; }
inline void stopp() { intern::lage = BEREIT; }
inline void fuehle(float ax) { intern::ax += (ax - intern::ax) * 0.3f; }

inline void druecke(uint32_t t) {
  using namespace intern;
  if (laeuft() || (lage == ENDE && t - seit < 900)) return;
  zufall.ruehre(t); anzahl = 0; herzen = HERZEN; gezaehlt = 0; frei = 2; x = weg = 0; rummsAb = flugAb = 0; naechste = 1;
  neu(ZAEHLEN, t);
}

inline Ereignis weiter(uint32_t t) {
  using namespace intern;
  float dt = fminf((t - letzte) / 1000.0f, 0.1f);
  letzte = t;
  if (lage == ZAEHLEN) {
    int n = (t - seit) / 700;
    if (n > gezaehlt && n < 3) { gezaehlt = n; return ZAEHLT; }
    if (n < 3) return NICHTS;
    nullX = fmaxf(-1.7f, fminf(1.7f, ax));                 // so, wie ihr ihn jetzt haltet, ist geradeaus
    neu(FAEHRT, t); losAb = t; tempo = 2.4f; return LOS;
  }
  if (lage != FAEHRT) return NICHTS;
  float will = 2.4f + 3.6f * fminf(1, (t - losAb) / 90000.0f);      // in anderthalb Minuten langsam auf volles Tempo
  if (benommen(t)) will *= 0.5f;
  if (flugAb) will *= 1.4f;                                        // im Sprung geht es schneller voran
  tempo += (will - tempo) * fminf(1, 3 * dt);
  x += (ziel() - x) * fminf(1, 9 * dt);
  weg += tempo * dt;
  naechste -= tempo * dt;
  if (naechste <= 0) { reihe(t); naechste = tempo * (2.0f - 0.9f * fminf(1, (t - losAb) / 90000.0f)); }
  Ereignis was = NICHTS;
  if (flugAb && t - flugAb >= SPRUNG) { flugAb = 0; was = GELANDET; }
  int bleibt = 0;
  for (int i = 0; i < anzahl; i++) {
    Ding g = dinge[i];
    g.weit -= tempo * dt;
    if (!g.gezaehlt && g.weit < 1.06f) {
      g.gezaehlt = true;
      bool drauf = fabsf(g.quer - x) < NAH && !flugAb;
      if (drauf && g.art == SCHANZE) { flugAb = t | 1; was = HUI; }
      else if (drauf && !benommen(t)) { herzen--; rummsAb = t | 1; was = RUMMS; }
    }
    if (g.weit > 0.78f) dinge[bleibt++] = g;
  }
  anzahl = bleibt;
  if (!herzen) { besser = meter() > beste; if (besser) beste = meter(); neu(ENDE, t); return VORBEI; }
  return was;
}

namespace intern {
using FlitziGesicht::intern::linie;                                    // schneidet am Rand vom Display ab, drawLine kann das nicht
// Ein Kasten, der links aus dem Bild ragen darf
template <class D> void block(D& d, int x, int y, int b, int h) { if (x < 0) { b += x; x = 0; } if (b > 0 && h > 0) d.drawBox(x, y, b, h); }
template <class D> void punkt(D& d, int x, int y) { if (x >= 0) d.drawPixel(x, y); }
template <class D> void kasten(D& d, int x, int y, int b, int h) {      // innen schwarz, außen weiß
  if (x < 0 || y < 0 || b < 1 || h < 1) return;
  d.setDrawColor(0); d.drawBox(x, y, b, h); d.setDrawColor(1); if (b > 2 && h > 2) d.drawFrame(x, y, b, h); else d.drawBox(x, y, b, h);
}
template <class D> void kugel(D& d, int x, int y, int r) {
  if (r < 1) { d.drawPixel(x, y); return; }
  for (int i = -r; i <= r; i++) { int b = lroundf(sqrtf((r + 0.4f) * (r + 0.4f) - i * i)); block(d, x - b, y + i, 2 * b + 1, 1); }
}
// Torstange mit Fähnchen am Rand der Piste
template <class D> void stange(D& d, int x, int y, float g, int seite) {
  int h = lroundf(17 * g), f = lroundf(6 * g);
  if (x - f < 0 || x + f > 94) return;
  d.drawLine(x, y, x, y - h);
  if (f > 1) d.drawTriangle(x, y - h, x + seite * f, y - h + f / 2, x, y - h + f);
}
template <class D> void tanne(D& d, int x, int y, float s) {
  int b = lroundf(9 * s), h = lroundf(24 * s), st = lroundf(3 * s), w = (h - st) / 3;
  if (b < 1) { punkt(d, x, y); return; }
  block(d, x - st / 3, y - st, st / 3 * 2 + 1, st + 1);
  if (s < 0.4f) {                                                      // weit weg: ein voller Umriss, sonst zerfällt sie in einzelne Punkte
    for (int i = 0; i < h - st; i++) { int bi = b * (h - st - i) / (h - st); block(d, x - bi, y - st - i, 2 * bi + 1, 1); }
    return;
  }
  for (int i = 0; i < 3; i++) {                                        // drei Stockwerke, dazwischen ein dunkler Spalt
    int u = y - st - i * w, bi = b * (4 - i) / 4;
    d.drawTriangle(x - bi, u, x + bi, u, x, u - w * 3 / 2);
    if (s > 0.35f && i < 2) { d.setDrawColor(0); linie(d, x - bi, u - w, x + bi, u - w); d.setDrawColor(1); }
  }
}
template <class D> void schneemann(D& d, int x, int y, float s) {
  int r = lroundf(7 * s), k = lroundf(4.5f * s);                       // mit Hut, Augen und Knöpfen
  kugel(d, x, y - r, r); kugel(d, x, y - 2 * r - k + 1, k);
  int o = y - 2 * r - 2 * k + 1, hut = lroundf(3 * s);
  if (hut) { block(d, x - hut, o - hut, 2 * hut + 1, hut + 1); linie(d, x - k, o + 1, x + k, o + 1); }
  if (s > 0.4f) { d.setDrawColor(0); int ay = y - 2 * r - k; linie(d, x - k, o + 2, x + k, o + 2); punkt(d, x - 1, ay + 1); punkt(d, x + 1, ay + 1); punkt(d, x, y - r - 2); punkt(d, x, y - r + 1); d.setDrawColor(1); }
}
// Schanze: eine Rampe mit Pfeilen nach oben
template <class D> void schanze(D& d, int x, int y, float s) {
  int b = lroundf(11 * s), o = lroundf(8 * s), h = lroundf(9 * s);
  if (h < 3) { linie(d, x - b, y, x + b, y); return; }
  d.setDrawColor(0); d.drawTriangle(x - b, y, x + b, y, x - o, y - h); d.drawTriangle(x - o, y - h, x + o, y - h, x + b, y); d.setDrawColor(1);
  linie(d, x - b, y, x - o, y - h); linie(d, x + b, y, x + o, y - h); linie(d, x - b, y, x + b, y);
  block(d, x - o, y - h, 2 * o + 1, h > 6 ? 2 : 1);
  int p = lroundf(4 * s);
  for (int i = 0; i < 2 && p > 1; i++) { int py = y - 2 - i * 3 + p / 2; if (py > y - 1) py = y - 1; linie(d, x - p, py, x, py - p / 2 - 1); linie(d, x, py - p / 2 - 1, x + p, py); }
}
template <class D> void ding(D& d, const Ding& g) {
  int x = spalte(g.weit, g.quer), y = zeile(g.weit);
  if (y > 63) y = 63;
  if (g.art == TANNE) tanne(d, x, y, gross(g.weit)); else if (g.art == SCHNEEMANN) schneemann(d, x, y, gross(g.weit)); else schanze(d, x, y, gross(g.weit));
}
// Flitzi auf dem Schlitten, von hinten. Kopf und Helm zeichnet dieselbe Routine wie überall, nur ohne Gesicht
template <class D> void schlitten(D& d, uint32_t t, int x, int y, float lehnt, float hoehe) {
  namespace F = FlitziGesicht::intern;
  const float s = 0.28f;
  if (hoehe > 0) d.drawFilledEllipse(x, y, 9 - lroundf(3 * hoehe), 1);  // Schatten im Schnee
  y -= lroundf(15 * hoehe);
  const int kx = x + lroundf(2 * lehnt);
  d.setDrawColor(0); d.drawBox(x - 9, y - 6, 19, 7); d.drawBox(kx - 4, y - 11, 9, 6); d.setDrawColor(1);
  d.drawBox(x - 9, y - 5, 19, 2);                                      // Sitzbrett und zwei Kufen
  d.drawBox(x - 8, y - 3, 2, 4); d.drawBox(x + 7, y - 3, 2, 4);
  d.drawFrame(kx - 4, y - 10, 9, 6);                              // Rücken
  const float hw = 23 * s, hh = 21 * s, ky = y - 10 - hh;
  const int x0 = F::rund(kx - hw), y0 = F::rund(ky - hh), b = F::rund(2 * hw), h = F::rund(2 * hh);
  d.setDrawColor(0); d.drawBox(x0, y0, b, h); d.setDrawColor(1);
  F::achteck(d, x0, y0, x0 + b - 1, y0 + h - 1, 2);
  d.drawBox(x0 - 2, F::rund(ky - 2), 2, 4); d.drawBox(x0 + b, F::rund(ky - 2), 2, 4);
  F::ant = 0.6f * sinf(t / 200.0f);
  F::helm(d, kx, ky - hh, hw, s);
}
template <class D> void piste(D& d, uint32_t t) {
  int schub = lroundf(kurve() / 4);                                    // Berge am Horizont, sie wandern in der Kurve
  d.drawLine(0, HORIZONT, 94, HORIZONT);
  const int berge[3][3] = {{8, 21, 4}, {38, 46, 8}, {58, 71, 2}};      // links unten, Gipfel, Höhe vom Gipfel
  for (auto& b : berge) {
    int l = b[0] - schub, m = b[1] - schub, o = b[2] + 1, w = m - l;
    d.drawLine(l, HORIZONT, m, o); d.drawLine(m, o, m + w, HORIZONT);
    if (b[2] < 6) d.drawTriangle(m, o, m - 3, o + 3, m + 3, o + 3);        // Schnee auf dem Gipfel
  }
  // Auf der Piste liegt nichts, was man für ein Hindernis halten könnte (Wunsch vom Nutzer).
  // Das Tempo sieht man am Rand: Die Linien sind gestrichelt und ziehen mit den Fähnchen vorbei
  int links = 0, rechts = 0;
  for (int y = HORIZONT + 3; y < 64; y++) {
    float weit = (float)TIEF / (y - HORIZONT);
    int l = spalte(weit, -1), r = spalte(weit, 1);
    if (y > HORIZONT + 3 && (weit > 5 || fmodf(weit + weg, 0.8f) < 0.5f)) { linie(d, links, y - 1, l, y); if (r <= 94) d.drawLine(rechts, y - 1, r, y); }
    links = l; rechts = r;
  }
  for (int i = 5; i >= 0; i--) {
    float weit = i * 1.6f + 2.3f - fmodf(weg, 1.6f);
    for (int seite = -1; seite <= 1; seite += 2) stange(d, spalte(weit, seite * 1.06f), zeile(weit), gross(weit), seite);
  }
  for (uint32_t i = 0; i < 4; i++) d.drawPixel((i * 29 + t / (90 + i * 7)) % 94, (i * 5 + t / (90 + i * 12)) % (HORIZONT - 2));   // Schneeflocken nur am Himmel
}
template <class D> void herz(D& d, int x, int y, bool voll) {
  if (!voll) { d.drawPixel(x, y); return; }
  d.drawBox(x - 3, y - 2, 3, 3); d.drawBox(x + 1, y - 2, 3, 3); d.drawBox(x - 2, y, 5, 2); d.drawBox(x - 1, y + 2, 3, 1); d.drawPixel(x, y + 3);
}
}  // namespace intern

template <class D> void zeichne(D& d, uint32_t t) {
  using namespace intern;
  char z[28];
  if (lage == BEREIT) {
    snprintf(z, sizeof z, "Rekord %d m", beste);
    FlitziSpiel::bereit(d, t, "Pistenflitzer", beste ? z : "Weicht aus!", "Kippen lenkt", "Start: los!"); return;
  }
  if (lage == ENDE) {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, besser ? 1 : 0);
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, 92, 14, besser ? "Rekord!" : "Geschafft:");
    d.setFont(u8g2_font_helvB12_tf); snprintf(z, sizeof z, "%d", meter()); FlitziSpiel::mitte(d, 92, 32, z);
    d.setFont(u8g2_font_6x12_tf); FlitziSpiel::mitte(d, 92, 44, "Meter");
    d.setDrawColor(0); d.drawBox(0, 52, 128, 12); d.setDrawColor(1);
    if (t % 1200 < 900) FlitziSpiel::mitte(d, 64, 62, "Start: nochmal!");
    return;
  }
  const bool rums = benommen(t);
  d.setClipWindow(0, 0, 95, 64);
  piste(d, t);
  int i = anzahl - 1;
  for (; i >= 0 && dinge[i].weit >= 1; i--) ding(d, dinge[i]);
  int wackeln = rums && t - rummsAb < 500 ? (t / 60 % 2 ? 2 : -2) : 0;
  if (!rums || t / 120 % 2) schlitten(d, t, spalte(1, x) + wackeln, zeile(1), fmaxf(-1, fminf(1, (ziel() - x) * 3)), hoch(t));
  for (; i >= 0; i--) ding(d, dinge[i]);
  d.setMaxClipWindow();

  FlitziGesicht::kopf(d, t, 111, 23, 0.5f, rums ? 2 : flugAb ? 1 : 0, rums ? 0 : lroundf(x * 3));      // Flitzi schaut dorthin, wohin ihr lenkt
  d.setFont(u8g2_font_helvB08_tf);
  if (rums) { d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 111, 48, "Rumms!"); }
  else if (flugAb) FlitziSpiel::mitte(d, 111, 49, "Hui!");
  else { snprintf(z, sizeof z, "%d m", meter()); FlitziSpiel::mitte(d, 111, 49, z); }
  for (int h = 0; h < HERZEN; h++) herz(d, 101 + h * 10, 57, h < herzen);
  if (lage == ZAEHLEN) {
    snprintf(z, sizeof z, "%d", 3 - gezaehlt);
    kasten(d, 34, 20, 27, 27); d.setFont(u8g2_font_helvB18_tn); FlitziSpiel::mitte(d, 47, 42, z);
  }
}
}  // namespace FlitziPiste
