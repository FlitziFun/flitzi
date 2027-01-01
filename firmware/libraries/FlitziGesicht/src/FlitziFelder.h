// FlitziFelder: was rechts neben dem Gesicht steht. Jede Aktivität hat einen großen Wert und bis zu drei kleine, die sich
// darunter abwechseln. Aussuchen kann man sie am Handy.
//
//   FlitziFelder::Mess m;  m.punkt(art, sekunde, ort, lat, lon, tempo, sprung);   // bei jedem Punkt im Logbuch, rechnet wie das Logbuch (web/seite/logbuch/lesen.js)
//   FlitziFelder::Wahl w = FlitziFelder::VOREIN[art];
//   FlitziFelder::zahl(oled, w.haupt, stand, "412 Schritte");
// Nach <U8g2lib.h> einbinden. Ist der große Wert das Tempo, zeichnet FlitziTacho.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "FlitziOben.h"

namespace FlitziFelder {
enum Feld : uint8_t { TEMPO, TOP, REKORD, WEG, ZEIT, SCHRITTE, HOEHE, RUNDEN, RUNDE, BESTE, OBEN, LAENGSTE, SPRUENGE, BUCKEL, GANGART, KNOTEN, LAGE, SERIE, LANGSERIE, LUFT, HOCH, FELDER, LEER = 255 };
static const char* const NAME[] = {"km/h", "Top", "Rekord", "Weg", "Zeit", "Schritte", "Höhe", "Runden", "Letzte Runde", "Beste Runde", "Oben", "Am längsten oben", "Sprünge", "Buckel", "Gangart", "Knoten", "Schräglage", "Serie", "Längste Serie", "Luftzeit", "Sprunghöhe"};
static const char* const KURZ[] = {"km/h", "Top", "Rekord", "Weg", "Zeit", "Schritte", "Höhe", "Runden", "Letzte", "Beste", "Oben", "Beste", "Sprünge", "Buckel", "Gangart", "Knoten", "Schräg", "Serie", "Beste", "Luft", "Hoch"};

struct Wahl { uint8_t haupt, neben[3]; };
static const int ARTEN = 17;                                // Nummern wie AKTIVITAET in flitzi.ino, 4 ist die Schatzsuche und hat keine Felder
static const Wahl VOREIN[ARTEN] = {
  {TEMPO, {TOP, REKORD, LEER}}, {TEMPO, {SPRUENGE, TOP, LEER}}, {RUNDEN, {RUNDE, BESTE, LEER}}, {TEMPO, {TOP, REKORD, LEER}}, {TEMPO, {LEER, LEER, LEER}},
  {OBEN, {LAENGSTE, WEG, LEER}}, {TEMPO, {TOP, WEG, LEER}}, {WEG, {SCHRITTE, ZEIT, HOEHE}}, {WEG, {ZEIT, TEMPO, LEER}}, {TEMPO, {WEG, TOP, LEER}}, {WEG, {SCHRITTE, ZEIT, LEER}}, {TEMPO, {TOP, REKORD, LEER}}, {GANGART, {WEG, ZEIT, TEMPO}}, {KNOTEN, {LAGE, WEG, ZEIT}}, {WEG, {SCHRITTE, ZEIT, HOEHE}}, {TEMPO, {WEG, TOP, LEER}}, {SPRUENGE, {SERIE, LANGSERIE, ZEIT}}};
#define FELD(x) (1UL << (x))
static const uint32_t ALLE = FELD(TEMPO) | FELD(TOP) | FELD(REKORD) | FELD(WEG) | FELD(ZEIT);
static const uint32_t DARF[ARTEN] = {                       // was man aussuchen kann
  ALLE | FELD(BUCKEL) | FELD(SPRUENGE), ALLE | FELD(BUCKEL) | FELD(SPRUENGE), ALLE | FELD(RUNDEN) | FELD(RUNDE) | FELD(BESTE) | FELD(BUCKEL) | FELD(SPRUENGE), ALLE | FELD(BUCKEL), 0,
  ALLE | FELD(OBEN) | FELD(LAENGSTE), ALLE | FELD(HOEHE) | FELD(SPRUENGE), (ALLE & ~FELD(REKORD)) | FELD(SCHRITTE) | FELD(HOEHE), ALLE | FELD(SCHRITTE), ALLE, ALLE | FELD(SCHRITTE) | FELD(HOEHE) | FELD(BUCKEL) | FELD(SPRUENGE), ALLE | FELD(BUCKEL) | FELD(SPRUENGE), (ALLE & ~FELD(REKORD)) | FELD(GANGART), ALLE | FELD(KNOTEN) | FELD(LAGE), (ALLE & ~FELD(REKORD)) | FELD(SCHRITTE) | FELD(HOEHE), ALLE, FELD(SPRUENGE) | FELD(SERIE) | FELD(LANGSERIE) | FELD(REKORD) | FELD(ZEIT) | FELD(LUFT) | FELD(HOCH)};
#undef FELD
static const uint8_t SKALA[ARTEN] = {40, 60, 40, 40, 20, 20, 60, 20, 20, 40, 40, 60, 40, 20, 20, 40, 20};   // so weit geht der Zeiger, km/h

inline bool erlaubt(int art, uint8_t f) { return art >= 0 && art < ARTEN && f < FELDER && (DARF[art] >> f & 1); }
// Unbekanntes und Doppeltes raus. Ist der große Wert unbrauchbar, gilt wieder die Voreinstellung.
inline Wahl sauber(int art, Wahl w) {
  if (art < 0 || art >= ARTEN) return VOREIN[4];
  if (!erlaubt(art, w.haupt)) return VOREIN[art];
  Wahl s = {w.haupt, {LEER, LEER, LEER}};
  int n = 0;
  for (uint8_t f : w.neben) if (erlaubt(art, f) && f != s.haupt && f != s.neben[0] && f != s.neben[1]) s.neben[n++] = f;
  return s;
}

// Rechnet unterwegs mit, nach denselben Regeln wie das Logbuch: Dort steht nachher dieselbe Zahl.
struct Mess {
  float meter = 0;
  int runden = 0, spruenge = 0;
  long letzte = 0, beste = 0, laengste = 0, obenSeit = -1, jetzt = 0;
  void pause() { nachPause = true; }                         // was sich der Ort in der Pause bewegt, zählt nicht zum Weg
  void punkt(int art, long s, bool ort, double lat, double lon, float tempo, bool sprung) {
    jetzt = s;
    if (sprung) spruenge++;
    if (tempo < 2) obenSeit = -1; else { if (obenSeit < 0) obenSeit = s; if (s - obenSeit > laengste) laengste = s - obenSeit; }
    if (!ort) return;
    if (!orte++) { startLat = vorLat = lat; startLon = vorLon = lon; rundeAb = s; return; }
    if (nachPause) { nachPause = false; vorLat = lat; vorLon = lon; }
    float m = abstand(vorLat, vorLon, lat, lon);
    if (art < 7 || m >= 5) { meter += m; vorLat = lat; vorLon = lon; }
    if (art != 2) return;
    float d = abstand(startLat, startLon, lat, lon);
    if (d > 15) weg = true;
    else if (weg && d < 8) { weg = false; runden++; letzte = s - rundeAb; rundeAb = s; if (!beste || letzte < beste) beste = letzte; }
  }
  long oben() const { return obenSeit < 0 ? 0 : jetzt - obenSeit; }
 private:
  int orte = 0;
  long rundeAb = 0;
  bool weg = false, nachPause = false;
  double startLat = 0, startLon = 0, vorLat = 0, vorLon = 0;
  static float abstand(double a, double o, double lat, double lon) {
    double x = (lon - o) * 111320 * cos(lat * 3.14159265358979 / 180), y = (lat - a) * 110540;
    return sqrt(x * x + y * y);
  }
};

struct Stand { float tempo, top, rekord; long zeit, schritte; int hoehe; bool hoeheDa; int buckel; const Mess* mess; int lage; const char* gangart; int serie = 0, langserie = 0, luft = 0; bool huepft = false; };   // luft in ms; huepft: Trampolin, da ist der Rekord eine Serie

inline void uhr(char* z, size_t n, long s, const char*& einheit) {
  if (s < 3600) snprintf(z, n, "%ld:%02ld", s / 60, s % 60);
  else { snprintf(z, n, "%ld:%02ld", s / 3600, s / 60 % 60); einheit = "h"; }
}
// Der Wert als Text, die Einheit extra
inline void wert(char* z, size_t n, uint8_t f, const Stand& s, const char*& einheit) {
  einheit = "";
  switch (f) {
    case TEMPO: snprintf(z, n, "%d", (int)lroundf(s.tempo)); einheit = "km/h"; break;
    case TOP: snprintf(z, n, "%d", (int)lroundf(s.top)); einheit = "km/h"; break;
    case REKORD: snprintf(z, n, "%d", (int)lroundf(s.rekord)); einheit = s.huepft ? "" : "km/h"; break;
    case WEG:
      if (s.mess->meter < 1000) { snprintf(z, n, "%d", (int)s.mess->meter); einheit = "m"; }
      else { int h = (int)(s.mess->meter / 100); snprintf(z, n, "%d,%d", h / 10, h % 10); einheit = "km"; }
      break;
    case ZEIT: uhr(z, n, s.zeit, einheit); break;
    case SCHRITTE: snprintf(z, n, "%ld", s.schritte); break;
    case HOEHE: if (s.hoeheDa) snprintf(z, n, "%d", s.hoehe); else snprintf(z, n, "-");
      einheit = s.hoeheDa ? "m" : ""; break;
    case RUNDEN: snprintf(z, n, "%d", s.mess->runden); break;
    case RUNDE: case BESTE: { long t = f == RUNDE ? s.mess->letzte : s.mess->beste; if (t) uhr(z, n, t, einheit); else snprintf(z, n, "-"); break; }
    case OBEN: uhr(z, n, s.mess->oben(), einheit); break;
    case LAENGSTE: uhr(z, n, s.mess->laengste, einheit); break;
    case SPRUENGE: snprintf(z, n, "%d", s.mess->spruenge); break;
    case BUCKEL: snprintf(z, n, "%d", s.buckel); break;
    case GANGART: snprintf(z, n, "%s", s.gangart ? s.gangart : "-"); break;
    case KNOTEN: { int k = (int)lroundf(s.tempo / 0.1852f); snprintf(z, n, "%d,%d", k / 10, k % 10); einheit = "kn"; break; }
    case LAGE: snprintf(z, n, "%d", s.lage); einheit = "°"; break;
    case SERIE: snprintf(z, n, "%d", s.serie); break;
    case LANGSERIE: snprintf(z, n, "%d", s.langserie); break;
    case LUFT: if (s.luft) { snprintf(z, n, "%d,%d", s.luft / 1000, s.luft / 100 % 10); einheit = "s"; } else snprintf(z, n, "-"); break;
    case HOCH: if (s.luft) { snprintf(z, n, "%d", (int)(s.luft / 1000.0f * s.luft / 1000 * 122.6f)); einheit = "cm"; } else snprintf(z, n, "-"); break;   // wie FlitziTrampolin::hoehe()
    default: z[0] = 0;
  }
}
inline void zeile(char* z, size_t n, uint8_t f, const Stand& s) {   // „Zeit 12:40“, „3412 Schritte“
  char w[12]; const char* e;
  wert(w, sizeof w, f, s, e);
  if (f == SCHRITTE || f == SPRUENGE || f == BUCKEL) snprintf(z, n, "%s %s", w, KURZ[f]);
  else if (f == TEMPO || f == KNOTEN) snprintf(z, n, "%s %s", w, e);
  else if (f == GANGART) snprintf(z, n, "%s", w);
  else if (f == LAGE) snprintf(z, n, "%s %s%s", KURZ[f], w, e);
  else snprintf(z, n, "%s %s%s%s", KURZ[f], w, *e && f != TOP && f != REKORD ? " " : "", f == TOP || f == REKORD ? "" : e);
}

// Die Zeile ganz unten: so groß, wie sie hineinpasst
template <class D> void unten(D& d, const char* t, int y) {
  d.setFont(u8g2_font_helvB08_tf);
  if (d.getUTF8Width(t) > 60) d.setFont(u8g2_font_helvR08_tf);
  if (d.getUTF8Width(t) > 61) d.setFont(u8g2_font_5x7_tf);
  if (d.getUTF8Width(t) > 63) d.setFont(u8g2_font_4x6_tf);
  int b = d.getUTF8Width(t);
  d.setDrawColor(0); d.drawBox(64, y - 9, 64, 11); d.setDrawColor(1);   // damit die Piste nicht durch die Schrift läuft
  d.drawUTF8(97 - b / 2, y, t);
}

template <class D> void zahl(D& d, uint8_t f, const Stand& s, const char* text) {
  char z[12]; const char* e;
  wert(z, sizeof z, f, s, e);
  d.setFont(u8g2_font_5x7_tf);
  d.drawUTF8(93 - d.getUTF8Width(KURZ[f]) / 2, 8 + FlitziOben::rueck(10), KURZ[f]);
  d.setFont(u8g2_font_helvB08_tf);
  int be = *e ? d.getUTF8Width(e) + 2 : 0;
  if (f == GANGART) {                               // ein Wort, keine Zahl
    d.setFont(u8g2_font_helvB14_tf);
    if (d.getUTF8Width(z) > 56) d.setFont(u8g2_font_helvB12_tf);
    d.drawUTF8(97 - d.getUTF8Width(z) / 2, 35 + FlitziOben::rueck(4), z);
    d.drawLine(68, 47, 126, 47);
    if (text) unten(d, text, 60);
    return;
  }
  d.setFont(u8g2_font_logisoso24_tn);
  int b = d.getStrWidth(z);
  if (b + be > 60) { d.setFont(u8g2_font_logisoso16_tn); b = d.getStrWidth(z); }
  int x = 97 - (b + be) / 2;
  d.drawStr(x, 41 + FlitziOben::rueck(3), z);
  d.setFont(u8g2_font_helvB08_tf);
  if (*e) d.drawUTF8(x + b + 2, 41 + FlitziOben::rueck(3), e);
  d.drawLine(68, 47, 126, 47);
  if (text) unten(d, text, 60);
}
// Ohne Flitzi: eine Zahl über das ganze Display, damit man sie auch von weiter weg lesen kann.
// Darunter der Hinweis oder die kleinen Werte: nebeneinander, wenn sie passen, sonst im Wechsel.
template <class D> void allein(D& d, const Wahl& w, const Stand& s, const char* text, uint32_t ms) {
  char z[12]; const char* e;
  wert(z, sizeof z, w.haupt, s, e);
  if (!*e || w.haupt == TOP || w.haupt == REKORD || w.haupt == HOEHE || w.haupt == ZEIT) {   // sonst sagt die Einheit schon, was es ist
    d.setFont(u8g2_font_5x7_tf);
    d.drawUTF8((FlitziOben::belegt ? 40 : 93) - d.getUTF8Width(KURZ[w.haupt]) / 2, 8, KURZ[w.haupt]);
  }
  const uint8_t* einheit = w.haupt == LAGE ? u8g2_font_helvB18_tf : u8g2_font_helvB10_tf;
  d.setFont(einheit);
  int be = *e ? d.getUTF8Width(e) + 3 : 0;
  if (w.haupt == GANGART) {
    d.setFont(u8g2_font_helvB24_tf);
    d.drawUTF8(64 - d.getUTF8Width(z) / 2, 42, z);
  } else {
    d.setFont(u8g2_font_logisoso38_tn);
    if (d.getStrWidth(z) + be > 126) d.setFont(u8g2_font_logisoso32_tn);
    if (d.getStrWidth(z) + be > 126) d.setFont(u8g2_font_logisoso24_tn);
    int b = d.getStrWidth(z), x = 64 - (b + be) / 2;
    d.drawStr(x, 48, z);
    d.setFont(einheit);
    if (*e) d.drawUTF8(x + b + 3, w.haupt == LAGE ? 28 : 48, e);
  }
  int n = 0;
  while (n < 3 && w.neben[n] != LEER) n++;
  char klein[3][28], ganz[96] = "";
  if (!text) {
    d.setFont(u8g2_font_helvR08_tf);
    int breit = 0;
    for (int i = 0; i < n; i++) { zeile(klein[i], sizeof klein[i], w.neben[i], s); breit += d.getUTF8Width(klein[i]) + (i ? 10 : 0); }
    if (n > 1 && breit <= 124) {
      int x = 64 - breit / 2;
      for (int i = 0; i < n; i++) { d.drawUTF8(x, 61, klein[i]); x += d.getUTF8Width(klein[i]) + 10; }
      return;
    }
    if (n) text = strcpy(ganz, klein[ms / 4000 % n]);
  }
  if (!text) return;
  d.setFont(u8g2_font_helvB08_tf);
  if (d.getUTF8Width(text) > 126) d.setFont(u8g2_font_5x7_tf);
  d.drawUTF8(64 - d.getUTF8Width(text) / 2, 61, text);
}
}  // namespace FlitziFelder
