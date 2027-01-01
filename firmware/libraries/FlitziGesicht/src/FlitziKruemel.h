// FlitziKruemel – Krümeljagd: Flitzi sammelt im Labyrinth Kekskrümel, Gespenster jagen ihn. Gelenkt wird durch Kippen.
// Name, Figuren und Musik sind eigene. Die Lieder stehen wie in FlitziKlavier.h, dort laufen auch Trommeln und Bass mit.
//
//   FlitziKruemel::an(stufe);                    // Spiel gewählt: hier geht es weiter
//   FlitziKruemel::druecke(millis());            // Startknopf: los
//   FlitziKruemel::fuehle(ax, ay);               // Beschleunigung mit Schwerkraft
//   switch (FlitziKruemel::weiter(millis())) …   // KRUEMEL, LAMPE, ERWISCHT …
//   FlitziKruemel::zeichne(oled, millis());
#pragma once

#include "FlitziSpiel.h"
#include <string.h>

namespace FlitziKruemel {
enum Stand : uint8_t { BEREIT, FLACH, JAGD, AUTSCH, SATT, VORBEI };
enum Ereignis : uint8_t { NICHTS, ZAEHLT, LOS, KRUEMEL, LAMPE, LAMPE_AUS, VERSCHEUCHT, ERWISCHT, GESCHAFFT, VERLOREN };

// Schleichmusik, solange die Gespenster jagen
static const char SCHLEICHT[] =
  "[Dm] D4:1 -:1 F4:1 -:1 A4:1 -:1 F4:1 -:1 G#4:2 A4:1 -:5 [Dm] D4:1 -:1 F4:1 -:1 A4:1 -:1 D5:1 -:1 C5:2 A4:1 -:5 "
  "[Gm] G4:1 -:1 Bb4:1 -:1 D5:1 -:1 Bb4:1 -:1 C#5:2 D5:1 -:5 [A] E5:1 -:1 C#5:1 -:1 A4:1 -:1 G4:1 -:1 E4:2 C#4:1 -:5 "
  "[Dm] D5:1 -:1 D5:1 -:1 A4:1 -:1 F4:1 -:1 E4:1 F4:1 A4:1 -:5 [Bb] D5:1 -:1 D5:1 -:1 Bb4:1 -:1 F4:1 -:1 E4:1 F4:1 Bb4:1 -:5 "
  "[Gm] G4:1 A4:1 Bb4:1 -:1 D5:1 -:1 G5:1 -:1 F5:1 -:1 D5:1 -:1 Bb4:1 -:3 [A] A4:1 -:1 C#5:1 -:1 E5:1 -:1 G5:1 -:1 F5:1 E5:1 C#5:1 -:5 ";
static const char TAKT_SCHLEICHT[] = "K--h--h-S--h--hh";
// Mit der Taschenlampe dreht Flitzi den Spieß um
static const char LICHT[] =
  "[D] D5:1 F#5:1 A5:1 F#5:1 D5:1 F#5:1 A5:2 [G] B5:1 G5:1 D5:1 G5:1 B5:2 -:2 [A] C#5:1 E5:1 A5:1 E5:1 C#5:1 E5:1 A5:2 [D] F#5:1 A5:1 D6:1 A5:1 F#5:2 -:2 "
  "[D] D5:1 F#5:1 A5:1 F#5:1 D5:1 F#5:1 A5:2 [G] B5:1 G5:1 D5:1 G5:1 B5:2 -:2 [A] A5:1 G5:1 E5:1 C#5:1 E5:1 G5:1 A5:2 [D] D6:2 A5:2 D5:2 -:2 ";
static const char TAKT_LICHT[] = "K-hhS-hhK-hKS-hh";

namespace intern {
static const int S = 8, Z = 5, N = S * Z, GROSS = 12, GEISTER = 3;   // 12 Punkte je Feld: auf dem Display etwa 5 mm
static const uint32_t LEUCHTET = 7000, WEG = 5000;                    // so lange hält eine Batterie, so lange bleibt ein Gespenst weg
static const float KIPPT = 1.3f;                                      // m/s², etwa 8 Grad

struct Wesen { int feld = 0, wohin = -1; float weit = 0; };           // unterwegs von feld nach wohin (Richtung), weit 0 bis 1
struct Geist : Wesen { uint32_t wegBis = 0; };

static Stand lage = BEREIT;
static int nr = 1, herzen = 3, gezaehlt = 0, uebrig = 0, geister = 1, schaut = 0;
static uint8_t offen[N], essen[N];                                    // offen: Bit 0 nach rechts, Bit 1 nach unten. essen: 1 Krümel, 2 Batterie
static float ax = 0, ay = 0, nullX = 0, nullY = 0;
static uint32_t seit = 0, letzte = 0, lampeBis = 0, gebissen = 0;
static Wesen flitzi;
static Geist geist[GEISTER];
static FlitziSpiel::Zufall zufall;

inline void neu(Stand s, uint32_t t) { lage = s; seit = t; }
inline bool leuchtet(uint32_t t) { return (int32_t)(lampeBis - t) > 0; }
inline bool amRand(int f, int r) { int s = f % S, z = f / S; return (r == 0 && s + 1 == S) || (r == 1 && z + 1 == Z) || (r == 2 && !s) || (r == 3 && !z); }
inline int nachbar(int f, int r) { return r == 0 ? f + 1 : r == 1 ? f + S : r == 2 ? f - 1 : f - S; }
inline bool geht(int f, int r) {                                      // 0 rechts, 1 unten, 2 links, 3 oben
  if (r < 0 || amRand(f, r)) return false;
  return r < 2 ? offen[f] >> r & 1 : offen[nachbar(f, r)] >> (r - 2) & 1;
}
inline void oeffne(int f, int r) { if (r < 2) offen[f] |= 1 << r; else offen[nachbar(f, r)] |= 1 << (r - 2); }
inline int wege(int f) { int n = 0; for (int r = 0; r < 4; r++) n += geht(f, r); return n; }

inline void baue() {
  int stapel[N], h = 0;
  bool da[N] = {false};
  memset(offen, 0, sizeof offen);
  stapel[h++] = 0; da[0] = true;
  while (h) {                                                         // erst ein Labyrinth, in dem jedes Feld zu erreichen ist
    int f = stapel[h - 1], wahl[4], w = 0;
    for (int r = 0; r < 4; r++) if (!amRand(f, r) && !da[nachbar(f, r)]) wahl[w++] = r;
    if (!w) { h--; continue; }
    int r = wahl[zufall.bis(w)];
    oeffne(f, r); da[nachbar(f, r)] = true; stapel[h++] = nachbar(f, r);
  }
  for (int f = 0; f < N; f++) while (wege(f) < 2) {                   // dann jede Sackgasse öffnen: Flitzi kann immer weiterlaufen
    int r = zufall.bis(4);
    if (!amRand(f, r)) oeffne(f, r);
  }
}
inline void entfernungen(int von, int* weit) {
  int reihe[N], a = 0, e = 0;
  for (int i = 0; i < N; i++) weit[i] = -1;
  weit[von] = 0; reihe[e++] = von;
  while (a < e) { int f = reihe[a++]; for (int r = 0; r < 4; r++) if (geht(f, r) && weit[nachbar(f, r)] < 0) { weit[nachbar(f, r)] = weit[f] + 1; reihe[e++] = nachbar(f, r); } }
}
inline void aufstellen(uint32_t t) {                                  // Flitzi links oben, die Gespenster weit weg
  static const int ECKE[GEISTER] = {N - 1, S - 1, N - S};
  flitzi = Wesen(); schaut = 0; lampeBis = t;
  for (int i = 0; i < GEISTER; i++) { geist[i] = Geist(); geist[i].feld = ECKE[i]; geist[i].wegBis = t + i * 2500; }
}
inline void fuelle() {
  for (int f = 0; f < N; f++) essen[f] = 1;
  essen[0] = 0; uebrig = N - 1;
  essen[2 * S + 1] = essen[2 * S + S - 2] = 2;                        // zwei Batterien, links und rechts
}
inline float mitteX(const Wesen& w) { return w.feld % S * GROSS + GROSS / 2 + (w.wohin == 0 ? w.weit : w.wohin == 2 ? -w.weit : 0) * GROSS; }
inline float mitteY(const Wesen& w) { return w.feld / S * GROSS + GROSS / 2 + (w.wohin == 1 ? w.weit : w.wohin == 3 ? -w.weit : 0) * GROSS; }

// Wohin kippt das Kind? eins: die stärkere Richtung, zwei: die schwächere. -1: gerade gehalten
inline void gekippt(int& eins, int& zwei) {
  const float x = -(ax - nullX), y = ay - nullY;
  int quer = fabsf(x) > KIPPT ? (x > 0 ? 0 : 2) : -1, hoch = fabsf(y) > KIPPT ? (y > 0 ? 1 : 3) : -1;
  bool querMehr = fabsf(x) >= fabsf(y);
  eins = querMehr ? quer : hoch; zwei = querMehr ? hoch : quer;
}
inline int lenke() {                                                  // Ist der Weg zu, gilt die zweite Richtung, sonst geht es geradeaus weiter
  int eins, zwei;
  gekippt(eins, zwei);
  return geht(flitzi.feld, eins) ? eins : geht(flitzi.feld, zwei) ? zwei : geht(flitzi.feld, flitzi.wohin) ? flitzi.wohin : -1;
}
inline int jage(const Geist& g, uint32_t t) {                         // ein Gespenst sucht den Weg, manchmal irrt es sich. Vor der Lampe flieht es
  int weit[N], beste = -1, wahl[4], w = 0;
  entfernungen(flitzi.feld, weit);
  const bool flieht = leuchtet(t);
  for (int r = 0; r < 4; r++) if (geht(g.feld, r) && (flieht || g.wohin < 0 || r != (g.wohin + 2) % 4)) {
    wahl[w++] = r;
    int d = weit[nachbar(g.feld, r)];
    if (beste < 0 || (flieht ? d > weit[nachbar(g.feld, beste)] : d < weit[nachbar(g.feld, beste)])) beste = r;
  }
  int schlau = nr > 8 ? 85 : 45 + nr * 5;                             // von 100 Abzweigungen nimmt es so viele richtig
  return w > 1 && !flieht && (int)zufall.bis(100) >= schlau ? wahl[zufall.bis(w)] : beste;
}
template <class F> void laufe(Wesen& w, float strecke, F entscheide) {
  if (w.wohin < 0) w.wohin = entscheide();
  if (w.wohin < 0) return;
  w.weit += strecke;
  if (w.weit < 1) return;
  w.feld = nachbar(w.feld, w.wohin); w.weit -= 1;
  w.wohin = entscheide();
  if (w.wohin < 0) w.weit = 0;
}
// Scheint die Taschenlampe auf das Gespenst? Sie leuchtet ein Feld weit nach vorne, nicht durch Wände.
inline bool angeleuchtet(const Geist& g) {
  float vor = (mitteX(g) - mitteX(flitzi)) * (schaut == 0 ? 1 : schaut == 2 ? -1 : 0) + (mitteY(g) - mitteY(flitzi)) * (schaut == 1 ? 1 : schaut == 3 ? -1 : 0);
  float quer = schaut % 2 ? fabsf(mitteX(g) - mitteX(flitzi)) : fabsf(mitteY(g) - mitteY(flitzi));
  return vor > 0 && vor < GROSS * 1.4f && quer < 4 && geht(flitzi.feld, schaut);
}
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline int stufe() { return intern::nr; }
inline int krumen() { return intern::uebrig; }                       // so viele Krümel liegen noch
inline bool lampe(uint32_t t) { return intern::lage == JAGD && intern::leuchtet(t); }
inline bool laeuft() { return intern::lage == FLACH || intern::lage == JAGD || intern::lage == AUTSCH; }
inline void stopp() { intern::lage = BEREIT; }
inline void an(int stufe) { intern::nr = stufe < 1 ? 1 : stufe > 99 ? 99 : stufe; intern::lage = BEREIT; }
inline void fuehle(float x, float y) { intern::ax += (x - intern::ax) * 0.3f; intern::ay += (y - intern::ay) * 0.3f; }

inline void druecke(uint32_t t) {
  using namespace intern;
  if (laeuft() || ((lage == SATT || lage == VORBEI) && t - seit < 900)) return;
  if (lage == SATT && nr < 99) nr++;
  zufall.ruehre(t); baue(); fuelle(); aufstellen(t);
  geister = nr == 1 ? 1 : nr < 5 ? 2 : 3; herzen = 3; gezaehlt = 0; neu(FLACH, t);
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
    neu(JAGD, t); aufstellen(t); return LOS;
  }
  if (lage == AUTSCH) { if (um > 1600) { if (!herzen) { neu(VORBEI, t); return VERLOREN; } aufstellen(t); lage = JAGD; } return NICHTS; }
  if (lage != JAGD) return NICHTS;

  int eins, zwei;
  gekippt(eins, zwei);
  if (flitzi.wohin >= 0 && eins == (flitzi.wohin + 2) % 4) {          // umdrehen geht sofort, auch zwischen zwei Feldern
    flitzi.feld = nachbar(flitzi.feld, flitzi.wohin); flitzi.wohin = eins; flitzi.weit = 1 - flitzi.weit;
  }
  laufe(flitzi, ms * 0.0023f, lenke);
  if (flitzi.wohin >= 0) schaut = flitzi.wohin;
  const bool hell = leuchtet(t);
  const float tempo = hell ? 0.0009f : 0.0011f + 0.0001f * (nr > 7 ? 7 : nr);
  Ereignis was = !hell && lampeBis + ms > t && lampeBis > seit + ms ? LAMPE_AUS : NICHTS;
  for (int i = 0; i < geister; i++) {
    Geist& g = geist[i];
    if ((int32_t)(g.wegBis - t) > 0) continue;
    laufe(g, ms * tempo, [&g, t] { return jage(g, t); });
    const bool nah = hypotf(mitteX(g) - mitteX(flitzi), mitteY(g) - mitteY(flitzi)) < 6;
    if (hell && (nah || angeleuchtet(g))) { g = Geist(); g.feld = flitzi.feld % S < S / 2 ? N - 1 : N - S; g.wegBis = t + WEG; was = VERSCHEUCHT; }
    else if (nah) { herzen--; neu(AUTSCH, t); return ERWISCHT; }
  }
  if (was == VERSCHEUCHT) return was;
  uint8_t& hier = essen[flitzi.weit > 0.7f && flitzi.wohin >= 0 ? nachbar(flitzi.feld, flitzi.wohin) : flitzi.feld];
  if (hier) {
    const bool batterie = hier == 2;
    hier = 0; gebissen = t;
    if (!--uebrig) { neu(SATT, t); return GESCHAFFT; }
    if (batterie) { lampeBis = t + LEUCHTET; return LAMPE; }
    return KRUEMEL;
  }
  return was;
}

// Die Gespenster, 9 × 9 Punkte: ein Tropfen mit Schwänzchen. Mit Angst sind sie nur noch ein Umriss.
template <class D> void gespenst(D& d, int cx, int cy, uint32_t t, bool angst, bool nachLinks) {
  static const uint16_t FORM[2][9] = {{0x038, 0x07C, 0x0FE, 0x0FE, 0x0FE, 0x0FE, 0x07E, 0x01E, 0x003}, {0x038, 0x044, 0x082, 0x082, 0x082, 0x082, 0x062, 0x01A, 0x007}};
  if (angst) cx += t / 90 % 2; else cy += t / 260 % 2;                // zittern oder schweben
  d.setDrawColor(0); d.drawBox(cx - 4, cy - 4, 9, 9);
  d.setDrawColor(1);
  for (int z = 0; z < 9; z++) for (int s = 0; s < 9; s++) if (FORM[angst][z] >> (nachLinks ? s : 8 - s) & 1) d.drawPixel(cx - 4 + s, cy - 4 + z);
  if (!angst) d.setDrawColor(0);
  const int blick = angst ? 0 : nachLinks ? -1 : 1, hoch = angst ? 1 : 2;   // Augen
  d.drawBox(cx - 1 + blick, cy - 2, 1, hoch); d.drawBox(cx + 1 + blick, cy - 2, 1, hoch);
  if (angst) d.drawBox(cx, cy, 1, 2);                                 // der Mund steht offen
  d.setDrawColor(1);
}
template <class D> void herz(D& d, int x, int y, bool voll) {         // 7 × 6 Punkte
  static const uint8_t FORM[2][6] = {{0x36, 0x49, 0x41, 0x22, 0x14, 0x08}, {0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08}};
  for (int z = 0; z < 6; z++) for (int s = 0; s < 7; s++) if (FORM[voll][z] >> (6 - s) & 1) d.drawPixel(x + s, y + z);
}
template <class D> void batterie(D& d, int cx, int cy) { d.drawFrame(cx - 3, cy - 2, 6, 5); d.drawBox(cx - 2, cy - 1, 3, 3); d.drawBox(cx + 3, cy - 1, 1, 3); }

template <class D> void lichtkegel(D& d, int cx, int cy) {            // gepunktet, wird nach vorne breiter
  using namespace intern;
  if (!geht(flitzi.feld, schaut) && flitzi.wohin < 0) return;
  const int dx = schaut == 0 ? 1 : schaut == 2 ? -1 : 0, dy = schaut == 1 ? 1 : schaut == 3 ? -1 : 0;
  for (int v = 6; v < 17; v++) for (int q = -(v - 3) / 3; q <= (v - 3) / 3; q++) if ((v + q) % 2 == 0) d.drawPixel(cx + dx * v + dy * q, cy + dy * v + dx * q);
}

template <class D> void rand(D& d, uint32_t t) {                      // rechts: Stufe, wie viele Krümel noch, Herzen
  using namespace intern;
  char z[12];
  d.setFont(u8g2_font_5x7_tf); snprintf(z, sizeof z, "St. %d", nr); FlitziSpiel::mitte(d, 113, 8, z);
  if (lage == FLACH) { FlitziSpiel::mitte(d, 113, 22, "flach!"); snprintf(z, sizeof z, "%d", 3 - gezaehlt); d.setFont(u8g2_font_helvB18_tn); FlitziSpiel::mitte(d, 113, 45, z); }
  else if (leuchtet(t) && lage == JAGD) {                             // die Batterie wird leer
    const int rest = (lampeBis - t) * 16 / LEUCHTET + 1;
    d.drawFrame(107, 20, 13, 20); d.drawBox(110, 18, 7, 2);
    if (rest > 4 || t % 300 < 200) d.drawBox(109, 38 - rest, 9, rest);
  } else { snprintf(z, sizeof z, "%d", uebrig); d.setFont(u8g2_font_helvB18_tn); FlitziSpiel::mitte(d, 113, 41, z); d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 113, 19, "noch"); }
  for (int i = 0; i < 3; i++) if (i != herzen || lage != AUTSCH || t % 300 < 150) herz(d, 101 + i * 9, 54, i < herzen + (lage == AUTSCH));
}

template <class D> void zeichne(D& d, uint32_t t) {
  using namespace intern;
  char z[28];
  if (lage == BEREIT) { snprintf(z, sizeof z, "Stufe %d", nr); FlitziSpiel::bereit(d, t, "Krümeljagd", z, "Ruhig halten!", "Start: los!", 1); return; }
  if (lage == SATT || lage == VORBEI) {
    const bool satt = lage == SATT;
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, satt ? (t - seit < 1500 && t / 180 % 2) : 2);
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, 92, 14, satt ? "Mjam, satt!" : "Erwischt!");
    d.setFont(u8g2_font_6x12_tf);
    if (satt) snprintf(z, sizeof z, "Stufe %d", nr); else snprintf(z, sizeof z, "Noch %d", uebrig);
    FlitziSpiel::mitte(d, 92, 30, z); FlitziSpiel::mitte(d, 92, 42, satt ? "geschafft" : "Krümel");
    d.setDrawColor(0); d.drawBox(0, 52, 128, 12); d.setDrawColor(1);
    if (satt) snprintf(z, sizeof z, "Start: Stufe %d", nr + 1); else snprintf(z, sizeof z, "Start: nochmal!");
    if (t % 1200 < 900) FlitziSpiel::mitte(d, 64, 62, z);
    return;
  }
  const int fx = lroundf(mitteX(flitzi)), fy = lroundf(mitteY(flitzi));
  if (leuchtet(t) && lage == JAGD) lichtkegel(d, fx, fy);
  d.drawFrame(0, 0, S * GROSS + 1, Z * GROSS + 1);
  for (int f = 0; f < N; f++) {
    int l = f % S * GROSS, o = f / S * GROSS, mx = l + GROSS / 2, my = o + GROSS / 2;
    if (!amRand(f, 0) && !(offen[f] & 1)) d.drawLine(l + GROSS, o, l + GROSS, o + GROSS);
    if (!amRand(f, 1) && !(offen[f] & 2)) d.drawLine(l, o + GROSS, l + GROSS, o + GROSS);
    if (essen[f] == 1) { d.drawBox(mx, my, 2, 2); if (f % 3) d.drawPixel(mx - 1, my + f % 2); else d.drawPixel(mx + f % 2, my - 1); }   // jeder Krümel ein bisschen anders
    if (essen[f] == 2 && t % 600 < 450) batterie(d, mx, my);
  }
  for (int i = 0; i < geister; i++) if ((int32_t)(geist[i].wegBis - t) <= 0)
    gespenst(d, lroundf(mitteX(geist[i])), lroundf(mitteY(geist[i])), t + i * 130, lage == JAGD && leuchtet(t), mitteX(geist[i]) > fx);
  if (lage != AUTSCH || (t - seit) % 300 < 200) {
    d.setDrawColor(0); d.drawBox(fx - 5, fy - 5, 11, 11); d.setDrawColor(1);
    FlitziGesicht::kopf(d, 1000, fx, fy, 0.25f, lage == AUTSCH ? 2 : t - gebissen < 130, 0, false);
  }
  rand(d, t);
}
}  // namespace FlitziKruemel
