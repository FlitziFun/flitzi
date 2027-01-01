// FlitziWetter: Die Aktivität „Wetter“ mit fünf Bildern. Der Startknopf blättert.
//   TIPP: Flitzi sagt, was man anziehen soll. Zuerst, denn das verstehen auch Kinder, die noch keine Kurve lesen.
//   TAG: jetzt und die nächsten drei Tageszeiten. KURVE: Temperatur, von jetzt an 24 Stunden.
//   SONNE: Aufgang und Untergang, rechnet Flitzi aus Ort und Datum selbst aus. DRUCK: Luftdruck und wohin er geht.
//
//   FlitziWetter::Verlauf w = FlitziNetz::verlauf();   // n = 0: noch keiner da
//   FlitziWetter::zeichne(oled, w, uhr.utc(millis()), ort, breite, laenge, "Kein Wetter da", "", millis());
//   FlitziWetter::weiter();                            // nächstes Bild
#pragma once
#include "FlitziGesicht.h"
#include "FlitziStartbild.h"

namespace FlitziWetter {

const int STUNDEN = 29;                                 // 24 zu sehen, der Rest reicht, bis neues Wetter kommt
struct Verlauf { uint32_t ab; int n; int8_t grad[STUNDEN]; uint8_t bild[STUNDEN]; int16_t druck[STUNDEN]; };   // ab: UTC der ersten Stunde

// „-2,0,3“ aus der Antwort des Servers. Gibt zurück, wie viele Zahlen es sind, 0 bei Unfug.
template <class T> int reihe(const char* s, T* ziel, int von, int bis) {
  int n = 0;
  while (*s && n < STUNDEN) {
    char* e; long w = strtol(s, &e, 10);
    if (e == s || w < von || w > bis || (*e && *e != ',')) return 0;
    ziel[n++] = w; s = *e ? e + 1 : e;
  }
  return n;
}
inline bool lies(Verlauf& v, const char* ab, const char* grad, const char* bild, const char* druck) {
  v = Verlauf();
  uint32_t t = strtoul(ab, nullptr, 10);
  int a = reihe(grad, v.grad, -60, 60), b = reihe(bild, v.bild, 0, FlitziStartbild::ANZAHL - 1), c = reihe(druck, v.druck, 850, 1100);
  if (t < 1767225600UL || a < 7 || a != b || a != c) return false;
  v.ab = t; v.n = a;
  return true;
}

// Sonnenaufgang und -untergang in UTC-Sekunden für den Tag, in dem „lokal“ liegt, auf etwa zwei Minuten genau
struct Sonne { uint32_t auf, unter; int immer; };       // immer: 1 geht nicht unter, -1 geht nicht auf (ganz im Norden)
inline Sonne sonne(uint32_t utc, float breite, float laenge) {
  const float R = 0.0174533f;
  uint32_t mittag = FlitziStartbild::beiUns(utc) / 86400 * 86400 + 43200;
  int jahr = FlitziStartbild::zerlege(mittag).jahr;
  float tag = (mittag / 86400) - FlitziStartbild::tageBis(jahr, 1, 1) + 0.5f - laenge / 360, g = 2 * 3.14159265f / 365.25f * tag;
  float gleich = 229.18f * (0.000075f + 0.001868f * cosf(g) - 0.032077f * sinf(g) - 0.014615f * cosf(2 * g) - 0.040849f * sinf(2 * g));   // Minuten, nach NOAA
  float neigung = 0.006918f - 0.399912f * cosf(g) + 0.070257f * sinf(g) - 0.006758f * cosf(2 * g) + 0.000907f * sinf(2 * g) - 0.002697f * cosf(3 * g) + 0.00148f * sinf(3 * g);
  float c = (cosf(90.833f * R) - sinf(breite * R) * sinf(neigung)) / (cosf(breite * R) * cosf(neigung));
  uint32_t hoch = mittag - lroundf(laenge * 240 + gleich * 60);
  if (c >= 1 || c <= -1) return {hoch, hoch, c >= 1 ? -1 : 1};
  uint32_t halb = lroundf(acosf(c) / R * 240);
  return {hoch - halb, hoch + halb, 0};
}
inline Sonne naechsteSonne(uint32_t utc, float breite, float laenge) {   // abends zählt schon der nächste Tag
  Sonne s = sonne(utc, breite, laenge);
  return !s.immer && utc >= s.unter ? sonne(utc + 86400, breite, laenge) : s;
}
inline bool hell(uint32_t utc, float breite, float laenge) {
  Sonne s = sonne(utc, breite, laenge);
  return s.immer ? s.immer > 0 : utc >= s.auf && utc < s.unter;
}

enum Seite { TIPP, SONNE, TAG, KURVE, DRUCK, SEITEN };
static int seite = TIPP;
inline void an() { seite = TIPP; }
inline bool zeigtSonne() { return seite == SONNE; }
// Aufgang und Untergang in Minuten seit Mitternacht, abends wie auf dem Bild schon vom nächsten Tag. false: Sie geht gerade gar nicht auf oder unter
inline bool sonnenzeiten(uint32_t utc, float breite, float laenge, int32_t& auf, int32_t& unter) {
  Sonne s = naechsteSonne(utc, breite, laenge);
  auf = FlitziStartbild::beiUns(s.auf) % 86400 / 60; unter = FlitziStartbild::beiUns(s.unter) % 86400 / 60;
  return !s.immer;
}
inline void weiter() { seite = (seite + 1) % SEITEN; }

// 1 steigt, -1 fällt, 0 bleibt etwa gleich: in den nächsten sechs Stunden um mindestens 2 hPa
inline int richtung(const Verlauf& v, int jetzt) {
  int bis = jetzt + 6 < v.n ? jetzt + 6 : v.n - 1, d = v.druck[bis] - v.druck[jetzt];
  return d >= 2 ? 1 : d <= -2 ? -1 : 0;
}

// Der Tipp für die nächsten drei Stunden, das Wichtigste zuerst
enum Mitgeben { NICHTS, SCHIRM, MUETZE, BRILLE };
struct Tipp { const char *oben, *unten; Mitgeben mit; };
inline Tipp tipp(const Verlauf& v, int jetzt, int stunde) {
  using FlitziStartbild::GEWITTER; using FlitziStartbild::REGEN; using FlitziStartbild::SCHNEE; using FlitziStartbild::NEBEL;
  bool sonnig = v.bild[jetzt] == FlitziStartbild::SONNE;   // SONNE allein ist hier die Seite
  if (stunde >= 20 || stunde < 5) return {"Gute", "Nacht!", MUETZE};
  bool blitz = false, nass = false, weiss = false;
  int kalt = v.grad[jetzt], warm = kalt;
  for (int i = jetzt; i < v.n && i <= jetzt + 3; i++) {
    blitz |= v.bild[i] == GEWITTER; nass |= v.bild[i] == REGEN; weiss |= v.bild[i] == SCHNEE;
    if (v.grad[i] < kalt) kalt = v.grad[i];
    if (v.grad[i] > warm) warm = v.grad[i];
  }
  if (blitz) return v.bild[jetzt] == GEWITTER ? Tipp{"Gewitter!", "Bleibt drin!", NICHTS} : Tipp{"Gewitter", "kommt bald!", NICHTS};
  if (nass) return v.bild[jetzt] == REGEN ? Tipp{"Regenjacke", "an!", SCHIRM} : Tipp{"Regenjacke", "mitnehmen!", SCHIRM};
  if (weiss) return {v.bild[jetzt] == SCHNEE ? "Es schneit!" : "Bald Schnee!", "Mütze auf!", MUETZE};
  if (kalt <= -10) return {"Eisig kalt!", "Dicke Jacke!", MUETZE};
  if (kalt <= 5) return {"Mütze", "auf!", MUETZE};
  if (v.bild[jetzt] == NEBEL) return {"Nebel!", "Bleibt nah!", NICHTS};
  if (kalt <= 14) return {"Jacke", "an!", NICHTS};
  if (warm >= 25) return {sonnig ? "Sonnenhut" : "Heiß heute!", sonnig ? "auf!" : "Viel trinken", BRILLE};
  return {"Raus", "mit euch!", sonnig ? BRILLE : NICHTS};
}

namespace intern {
using FlitziStartbild::beiUns; using FlitziStartbild::zerlege;
template <class D> void mitte(D& d, int x, int y, const char* s) { d.drawUTF8(x - d.getUTF8Width(s) / 2, y, s); }
inline void uhrzeit(char* z, size_t n, uint32_t utc) { auto t = zerlege(beiUns(utc + 30)); snprintf(z, n, "%d:%02d", t.stunde, t.minute); }
// Ausgeschrieben, denn „h“ und „min“ kennt nicht jedes Kind
inline void dauer(char* z, size_t n, int minuten) {
  const bool stunden = minuten >= 60;
  const int wert = stunden ? (minuten + 30) / 60 : minuten;
  snprintf(z, n, "%d %s%s", wert, stunden ? "Stunde" : "Minute", wert == 1 ? "" : "n");
}

template <class D> void tag(D& d, const Verlauf& v, int jetzt, uint32_t utc, const Sonne& s) {
  static const char* TEIL[] = {"Früh", "Mittag", "Abend", "Nacht"};
  static const int UM[] = {8, 13, 19, 1};
  static const char* WT[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
  char z[20];
  int k = 0;
  for (int i = jetzt; i < v.n && k < 4; i++) {
    int um = zerlege(beiUns(v.ab + i * 3600UL)).stunde, teil = -1;
    for (int t = 0; t < 4; t++) if (UM[t] == um) teil = t;
    if (i > jetzt && (teil < 0 || i < jetzt + 3)) continue;
    int x = 16 + k * 32;
    d.setFont(u8g2_font_5x7_tf); mitte(d, x, 7, k ? TEIL[teil] : "Jetzt");
    FlitziStartbild::intern::bild(d, x - 11, 11, v.bild[i]);
    d.setFont(u8g2_font_6x10_tf); snprintf(z, sizeof z, "%d°", v.grad[i]); mitte(d, x + 1, 44, z);
    if (k++) for (int y = 0; y < 50; y += 3) d.drawPixel(x - 16, y);
  }
  d.drawLine(0, 51, 127, 51);
  auto t = zerlege(beiUns(utc));
  d.setFont(u8g2_font_5x7_tf);
  snprintf(z, sizeof z, "%s %d.", WT[t.wochentag], t.tag); mitte(d, 64, 62, z);
  if (s.immer) return;
  d.drawDisc(4, 58, 2); uhrzeit(z, sizeof z, s.auf); d.drawUTF8(11, 62, z);
  uhrzeit(z, sizeof z, s.unter); d.drawUTF8(128 - d.getUTF8Width(z), 62, z);
  FlitziStartbild::intern::mond(d, 95, 58, 3);
}

// waagerecht 24 Stunden ab jetzt, darunter die Uhrzeiten 0, 6, 12, 18
const int LINKS = 12, RECHTS = 124;
inline int xBei(float h) { return LINKS + lroundf(h * (RECHTS - LINKS) / 24); }
template <class D> void stunden(D& d, uint32_t utc) {
  auto t = zerlege(beiUns(utc));
  float um = t.stunde + t.minute / 60.0f;
  char z[8];
  d.setFont(u8g2_font_5x7_tf);
  d.drawLine(0, 55, 127, 55);
  for (int h = 0; h < 48; h += 6) if (h >= um && h <= um + 24) {
    int x = xBei(h - um);
    snprintf(z, sizeof z, "%d", h % 24);
    d.drawLine(x, 53, x, 55);
    if (x > 3 && x < 123) mitte(d, x + 1, 63, z);
  }
}
// Alles hier ist Vorhersage, darum gepunktet. Der Abstand zählt entlang der Linie, sonst reißt sie auf, wo sie steil ist
template <class D, class W> void linie(D& d, const Verlauf& v, int jetzt, int oben, int unten, int mindestens, W wert, int* y0 = nullptr) {
  int lo = wert(jetzt), hi = lo, bis = jetzt + 24 < v.n ? jetzt + 24 : v.n - 1;
  for (int i = jetzt; i <= bis; i++) { int w = wert(i); if (w < lo) lo = w; if (w > hi) hi = w; }
  if (hi - lo < mindestens) { lo -= (mindestens - (hi - lo)) / 2; hi = lo + mindestens; }
  auto y = [&](int i) { return unten - lroundf((wert(i) - lo) * float(unten - oben) / (hi - lo)); };
  const float ABSTAND = 4.5f;
  float naechster = 0;                                  // so weit ist es ab dieser Stunde noch bis zum nächsten Punkt
  for (int i = jetzt; i < bis; i++) {
    float x = xBei(i - jetzt), dx = xBei(i - jetzt + 1) - x, dy = y(i + 1) - y(i), lang = hypotf(dx, dy);
    for (; naechster < lang; naechster += ABSTAND) d.drawBox(lroundf(x + dx * naechster / lang), lroundf(y(i) + dy * naechster / lang), 2, 2);
    naechster -= lang;
  }
  if (y0) *y0 = y(jetzt);
}
template <class D> void kurve(D& d, const Verlauf& v, int jetzt, uint32_t utc, float breite, float laenge, uint32_t ms) {
  char z[20];
  static uint32_t wann = 0; static uint8_t nacht[16];   // gerastert heißt dunkel, das ändert sich langsam
  if (utc / 300 != wann) {
    wann = utc / 300; memset(nacht, 0, sizeof nacht);
    for (int x = 0; x < 128; x++) if (!hell(utc + lroundf((x - LINKS) * 86400.0f / (RECHTS - LINKS)), breite, laenge)) nacht[x / 8] |= 1 << x % 8;
  }
  for (int x = 0; x < 128; x++) if (nacht[x / 8] >> x % 8 & 1) for (int y = 51; y < 55; y++) if ((x + y) % 2) d.drawPixel(x, y);
  stunden(d, utc);
  int y0 = 0, lo = v.grad[jetzt], hi = lo;
  for (int i = jetzt; i < v.n && i <= jetzt + 24; i++) { if (v.grad[i] < lo) lo = v.grad[i]; if (v.grad[i] > hi) hi = v.grad[i]; }
  linie(d, v, jetzt, 27, 47, 5, [&](int i) { return (int)v.grad[i]; }, &y0);
  d.setDrawColor(0); d.drawDisc(LINKS, y0 - 8, 10); d.setDrawColor(1);
  FlitziGesicht::kopf(d, ms, LINKS, y0 - 6, 0.42f, 0);  // Flitzi sitzt auf „jetzt“
  d.setFont(u8g2_font_helvB12_tf); snprintf(z, sizeof z, "%d°", v.grad[jetzt]); d.drawUTF8(30, 14, z);
  FlitziStartbild::intern::bild(d, 62, 1, v.bild[jetzt]);
  d.setFont(u8g2_font_5x7_tf);
  snprintf(z, sizeof z, "%d°", hi); d.drawTriangle(96, 7, 102, 7, 99, 2); d.drawUTF8(106, 8, z);
  snprintf(z, sizeof z, "%d°", lo); d.drawTriangle(96, 12, 102, 12, 99, 17); d.drawUTF8(106, 18, z);
}

template <class D> void bogen(D& d, uint32_t utc, float breite, float laenge, uint32_t ms) {
  Sonne s = sonne(utc, breite, laenge);
  bool tags = s.immer ? s.immer > 0 : utc >= s.auf && utc < s.unter;
  s = naechsteSonne(utc, breite, laenge);
  for (int k = 0; k <= 60; k++) if (k % 3 != 2) d.drawPixel(64 - lroundf(50 * cosf(3.14159f * k / 60)), 44 - lroundf(33 * sinf(3.14159f * k / 60)));
  if (tags) {
    float a = s.immer ? 1.57f : 3.14159f * (utc - s.auf) / (s.unter - s.auf);
    int x = 64 - lroundf(50 * cosf(a)), y = 44 - lroundf(33 * sinf(a));
    d.setDrawColor(0); d.drawDisc(x, y, 11); d.setDrawColor(1);
    FlitziStartbild::intern::bild(d, x - 10, y - 9, FlitziStartbild::SONNE);
  } else {
    FlitziStartbild::intern::mond(d, 26, 12, 7);
    for (int k = 0; k < 6; k++) if ((ms / 600 + k * 3) % 7) d.drawPixel(80 + k * 17 % 44, 3 + k * 11 % 24);
  }
  FlitziGesicht::kopf(d, ms, 64, 36, 0.62f, 0);
  d.setDrawColor(0); d.drawBox(0, 45, 128, 19); d.setDrawColor(1);
  d.drawLine(0, 44, 127, 44);
  char z[24];
  d.setFont(u8g2_font_6x10_tf);
  if (s.immer) { d.setFont(u8g2_font_5x7_tf); mitte(d, 64, 57, tags ? "Sonne geht nicht unter" : "Sonne geht nicht auf"); return; }
  uhrzeit(z, sizeof z, s.auf); d.drawUTF8(11, 55, z);
  d.drawTriangle(1, 54, 8, 54, 4, 48);
  uhrzeit(z, sizeof z, s.unter); d.drawUTF8(117 - d.getUTF8Width(z), 55, z);
  d.drawTriangle(119, 48, 126, 48, 123, 54);
  int rest = ((tags ? s.unter : s.auf) - utc + 59) / 60;
  d.setFont(u8g2_font_5x7_tf);
  char lang[16];
  dauer(lang, sizeof lang, rest);
  snprintf(z, sizeof z, tags ? "noch %s hell" : "hell in %s", lang);
  mitte(d, 64, 63, z);
}

template <class D> void rat(D& d, const Verlauf& v, int jetzt, uint32_t utc, const Sonne& s, uint32_t ms) {
  Tipp t = tipp(v, jetzt, zerlege(beiUns(utc)).stunde);
  bool tags = s.immer ? s.immer > 0 : utc >= s.auf && utc < s.unter;
  FlitziStartbild::hinten(d, {v.bild[jetzt], v.grad[jetzt]}, ms);
  int x = 31, y = t.mit == SCHIRM ? 45 : 40;
  d.setDrawColor(0); d.drawDisc(x, y, 18); d.setDrawColor(1);
  FlitziGesicht::kopf(d, ms, x, y, 0.8f, 0);
  const uint8_t OBEN = U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT;
  if (t.mit == SCHIRM) {
    d.setDrawColor(0); d.drawBox(x - 30, 0, 61, 19); d.setDrawColor(1);
    d.drawFilledEllipse(x, 17, 28, 15, OBEN);
    d.setDrawColor(0);
    for (int k = -1; k <= 1; k++) d.drawFilledEllipse(x + k * 19, 18, 8, 4, OBEN);
    d.drawLine(x - 3, 3, x - 9, 14); d.drawLine(x + 3, 3, x + 9, 14);
    d.setDrawColor(1); d.drawLine(x, 13, x, 22);
  } else if (t.mit == MUETZE) {                         // Strickmütze statt Helm
    d.setDrawColor(0); d.drawBox(x - 23, 8, 48, 20); d.setDrawColor(1);
    d.drawFilledEllipse(x + 1, 24, 20, 14, OBEN);
    d.drawDisc(x + 1, 7, 4);
    d.setDrawColor(0); d.drawLine(x - 19, 21, x + 21, 21);
    for (int k = -14; k <= 14; k += 7) { d.drawLine(x + 1 + k, 18, x + 4 + k, 15); d.drawLine(x + 4 + k, 15, x + 7 + k, 18); }
    d.setDrawColor(1); d.drawRBox(x - 22, 22, 47, 8, 2);
    d.setDrawColor(0); for (int k = -18; k <= 20; k += 4) d.drawLine(x + k, 23, x + k, 28);
    d.setDrawColor(1);
  } else if (t.mit == BRILLE) {
    d.drawRBox(x - 14, 31, 14, 11, 4); d.drawRBox(x + 4, 31, 14, 11, 4); d.drawBox(x - 1, 34, 6, 2);
    d.setDrawColor(0); d.drawLine(x - 10, 38, x - 6, 34); d.drawLine(x + 8, 38, x + 12, 34); d.setDrawColor(1);
  }
  auto gross = [&](int y, const char* z) { d.setFont(u8g2_font_helvB10_tf); if (d.getUTF8Width(z) > 62) d.setFont(u8g2_font_helvB08_tf); mitte(d, 96, y, z); };
  gross(15, t.oben); gross(30, t.unten);
  char z[24];
  d.setFont(u8g2_font_6x10_tf); snprintf(z, sizeof z, "%d°", v.grad[jetzt]); mitte(d, 97, 43, z);
  if (s.immer || !tags) return;
  int rest = (s.unter - utc + 59) / 60;                 // wie lange können wir noch draußen bleiben?
  dauer(z, sizeof z, rest);
  d.setFont(u8g2_font_5x7_tf); mitte(d, 96, 54, z); mitte(d, 96, 63, "hell");
}

template <class D> void druck(D& d, const Verlauf& v, int jetzt, uint32_t utc) {
  int r = richtung(v, jetzt);
  char z[20];
  stunden(d, utc);
  d.setFont(u8g2_font_helvB12_tf); snprintf(z, sizeof z, "%d", v.druck[jetzt]); d.drawUTF8(0, 13, z);
  int w = d.getUTF8Width(z);
  d.setFont(u8g2_font_5x7_tf); d.drawUTF8(w + 3, 13, "hPa");
  d.setFont(u8g2_font_5x7_tf); d.drawUTF8(0, 23, r > 0 ? "steigt: eher schöner" : r < 0 ? "fällt: eher Wolken" : "bleibt fast gleich");
  int x = 116, y = 9;                                   // Pfeil: dahin geht er in den nächsten sechs Stunden
  if (r > 0) { d.drawTriangle(x - 8, y, x + 8, y, x, y - 9); d.drawBox(x - 2, y, 5, 8); }
  else if (r < 0) { d.drawTriangle(x - 8, y, x + 8, y, x, y + 9); d.drawBox(x - 2, y - 8, 5, 8); }
  else { d.drawTriangle(x, y - 8, x, y + 8, x + 9, y); d.drawBox(x - 9, y - 2, 9, 5); }
  int y0 = 0;
  linie(d, v, jetzt, 29, 49, 10, [&](int i) { return (int)v.druck[i]; }, &y0);
  d.drawDisc(LINKS, y0, 3);
}
}  // namespace intern

// Der Weg zum Wetter: Flitzi, das Haus mit dem WLAN, die Wolke. Es bewegt sich nur die Strecke, auf der er wirklich gerade ist.
enum Weg : uint8_t { KEINER, SUCHT, HOLT, OHNE_WLAN, OHNE_ANTWORT, HANDY };

namespace intern {
enum Strecke : uint8_t { OFFEN, UNTERWEGS, FERTIG, UNTERBROCHEN };
template <class D> void strecke(D& d, int von, int punkte, Strecke s, uint32_t ms) {
  const int y = 22, lauf = ms / 120 % (punkte + 1);
  for (int i = 0; i < punkte; i++) {
    int x = von + i * 5;
    if (s == FERTIG) d.drawBox(x, y, 3, 2); else d.drawPixel(x, y);
    if (s == UNTERWEGS && i == lauf) d.drawDisc(x, y, 2);
    if (s == UNTERWEGS && i == lauf - 1) d.drawDisc(x, y, 1);
  }
  if (s != UNTERBROCHEN) return;
  int x = von + (punkte - 1) * 5 / 2;
  for (int k = 0; k < 2; k++) { d.drawLine(x - 3 + k, y - 3, x + 3 + k, y + 3); d.drawLine(x - 3 + k, y + 3, x + 3 + k, y - 3); }
}
template <class D> void haus(D& d, int x, int y) {
  d.drawTriangle(x - 10, y, x + 10, y, x, y - 9); d.drawBox(x - 7, y, 15, 10);
  d.setDrawColor(0); d.drawBox(x - 2, y + 4, 5, 6); d.setDrawColor(1);
}
template <class D> void handy(D& d, int x, int y) {
  d.drawRBox(x - 8, y - 14, 17, 29, 3);
  d.setDrawColor(0); d.drawBox(x - 6, y - 10, 13, 19); d.drawBox(x - 1, y + 11, 3, 2); d.setDrawColor(1);
}
}  // namespace intern

template <class D> void weg(D& d, Weg w, const char* text1, const char* text2, uint32_t ms) {
  using namespace intern;
  const int staunt = w == OHNE_WLAN || w == OHNE_ANTWORT ? 2 : 0;
  d.setDrawColor(1);
  if (w == HANDY) {                                     // beides zugleich kann er nicht: erst muss das Handy weg
    FlitziGesicht::kopf(d, ms, 34, 21, 0.55f, 0, ms / 1200 % 2 * 2);
    strecke(d, 53, 6, ms % 1200 < 600 ? OFFEN : UNTERBROCHEN, ms);
    handy(d, 98, 20);
  } else {
    FlitziGesicht::kopf(d, ms, 17, 21, 0.55f, staunt);
    strecke(d, 34, 5, w == SUCHT ? UNTERWEGS : w == OHNE_WLAN ? UNTERBROCHEN : w == KEINER ? OFFEN : FERTIG, ms);
    haus(d, 66, 20);
    strecke(d, 80, 4, w == HOLT ? UNTERWEGS : w == OHNE_ANTWORT ? UNTERBROCHEN : OFFEN, ms);
    FlitziStartbild::intern::bild(d, 103, 12, FlitziStartbild::WOLKE);
  }
  d.setFont(u8g2_font_helvB08_tf); mitte(d, 64, 50, text1);
  d.setFont(u8g2_font_5x7_tf); mitte(d, 64, 62, text2);
}

// Fehlt die Vorhersage für die Seite, die gerade offen ist? Die Sonne rechnet er selbst aus.
inline bool fehlt(const Verlauf& v, uint32_t utc) { return seite != SONNE && (!v.n || (utc >= v.ab ? (int)((utc - v.ab) / 3600) : 0) >= v.n - 6); }

// text1, text2: was zu sehen ist, solange etwas fehlt. ort: Flitzi weiß, wo er ist. holt: Er ist eingerichtet und holt das Wetter
template <class D> void zeichne(D& d, const Verlauf& v, uint32_t utc, bool ort, float breite, float laenge, const char* text1, const char* text2, uint32_t ms, bool holt = false, Weg w = KEINER) {
  using namespace intern;
  int jetzt = v.n && utc >= v.ab ? (utc - v.ab) / 3600 : 0;
  d.setDrawColor(1);
  if (!utc || !ort || fehlt(v, utc)) {
    if (holt) return weg(d, w, text1, text2, ms);       // die Uhrzeit kommt mit derselben Antwort
    FlitziGesicht::kopf(d, ms, 64, 20, 0.62f, 0);
    d.setFont(u8g2_font_helvB08_tf); mitte(d, 64, 50, utc || !ort ? text1 : "Uhrzeit fehlt noch");
    d.setFont(u8g2_font_5x7_tf); mitte(d, 64, 62, utc || !ort ? text2 : "Geht kurz nach draußen");
    return;
  }
  if (seite == TIPP) rat(d, v, jetzt, utc, sonne(utc, breite, laenge), ms);
  else if (seite == TAG) tag(d, v, jetzt, utc, sonne(utc, breite, laenge));
  else if (seite == KURVE) kurve(d, v, jetzt, utc, breite, laenge, ms);
  else if (seite == SONNE) bogen(d, utc, breite, laenge, ms);
  else druck(d, v, jetzt, utc);
}

}  // namespace FlitziWetter
