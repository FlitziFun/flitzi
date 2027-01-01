// FlitziSchallBild: das Forscher-Werkzeug „Schall“ auf dem Display. Kopf, Balken und Knöpfe zeichnet FlitziForscherBild.h.
//
//   FlitziSchallBild::zeichne(oled, ms, schall, mitte);
//   FlitziSchallBild::zeichen(oled, x, y);             // das kleine Bild in der Auswahl
#pragma once
#include <string.h>
#include "FlitziSchall.h"
#include "FlitziSpiel.h"

namespace FlitziSchallBild {
using FlitziSchall::Gewitter;
using FlitziSchall::Werkzeug;
using FlitziSpiel::mitte;
static const char* const NAME[] = {"Gewitter", "Schalltempo", "Zurück"};

namespace intern {
// Deutsche Zahl mit Komma, eine Stelle oder zwei
inline void zahl(char* t, size_t n, float wert, int stellen, const char* dahinter) {
  snprintf(t, n, "%.*f%s", stellen, wert, dahinter);
  for (char* p = t; *p; p++) if (*p == '.') { *p = ','; break; }
}
template <class D> void blitz(D& d, int x, int y) {
  d.drawTriangle(x + 3, y - 12, x - 6, y + 2, x + 1, y + 2);
  d.drawTriangle(x - 3, y + 12, x + 6, y - 2, x - 1, y - 2);
}
template <class D> void wellen(D& d, int x, int y) {
  for (int r = 7; r < 22; r += 6) for (int i = 0; i < 2; i++) for (int w = -40; w <= 40; w += 3)
    d.drawPixel(x + lroundf((r + i) * cosf(w * 0.0174533f)), y + lroundf((r + i) * sinf(w * 0.0174533f)));
}
// Zwei Topfdeckel, die zusammenschlagen
template <class D> void deckel(D& d, int x, int y) {
  for (int s = -1; s < 2; s += 2) {
    d.drawBox(s < 0 ? x - 4 : x + 2, y - 11, 3, 23);
    d.drawBox(s < 0 ? x - 7 : x + 5, y - 5, 3, 11);
    d.drawBox(s < 0 ? x - 10 : x + 8, y - 2, 3, 5);
  }
}
template <class D> void zweiZeilen(D& d, int m, const char* oben, const char* unten) {
  d.setFont(u8g2_font_helvB08_tf); mitte(d, m, 26, oben); mitte(d, m, 38, unten);
}
template <class D> void klein(D& d, int m, int y, const char* t) { d.setFont(u8g2_font_5x7_tf); mitte(d, m, y, t); }
template <class D> void gross(D& d, int m, const char* t) { d.setFont(u8g2_font_logisoso18_tf); mitte(d, m, 34, t); }

inline const char* zug(const Gewitter& g) {
  static char t[20];
  switch (g.zug()) {
    case Gewitter::NAEHER: return "kommt näher";
    case Gewitter::WEG: return "zieht weg";
    case Gewitter::GLEICH: return "etwa gleich weit";
    default: { const int n = Gewitter::BRAUCHT - g.anzahl(); snprintf(t, sizeof t, n == 1 ? "noch 1 Blitz" : "noch %d Blitze", n); return t; }
  }
}
template <class D> void ergebnis(D& d, int m, const Werkzeug& s) {
  char t[24];
  if (s.art == Werkzeug::GEWITTER) {
    const float km = s.gewitter.letzter();
    if (km < 1) gross(d, m, "< 1 km"); else { zahl(t, sizeof t, km, 1, " km"); gross(d, m, t); }
    klein(d, m, 43, zug(s.gewitter)); klein(d, m, 52, "Drinnen bleiben!");
    return;
  }
  snprintf(t, sizeof t, "%d", s.tempo.kmh());                                 // „km/h“ passt neben Flitzi nur klein
  d.setFont(u8g2_font_helvB08_tf); const int einheit = d.getUTF8Width("km/h");
  gross(d, m - einheit / 2 - 1, t); const int ende = m - einheit / 2 - 1 + d.getUTF8Width(t) / 2;
  d.setFont(u8g2_font_helvB08_tf); d.drawUTF8(ende + 2, 34, "km/h");
  char zeit[12]; zahl(zeit, sizeof zeit, s.tempo.sekunden(), 2, " s");
  snprintf(t, sizeof t, "%d m/s, %s", s.tempo.meterJeSekunde(), zeit); klein(d, m, 43, t);
  if (s.tempo.anzahl() == 1) snprintf(t, sizeof t, "1 Versuch"); else snprintf(t, sizeof t, "Mittel aus %d", s.tempo.anzahl());
  klein(d, m, 52, t);
}
}  // namespace intern

// art: -1 das Werkzeug selbst, sonst eine seiner zwei Messungen
template <class D> void zeichen(D& d, int x, int y, int art = -1) {
  if (art == Werkzeug::SCHALLTEMPO) intern::deckel(d, x - 10, y); else intern::blitz(d, x - 12, y);
  intern::wellen(d, x - 6 + (art == Werkzeug::SCHALLTEMPO ? 3 : 0), y);
}
template <class D> void auswahl(D& d, const Werkzeug& s) {
  const bool lang = s.art == Werkzeug::SCHALLTEMPO;         // passt nur kleiner neben das Bild
  d.setFont(lang ? u8g2_font_helvB08_tf : u8g2_font_helvB10_tf); mitte(d, 86, 33, NAME[s.art]);
  for (int i = 0; i < Werkzeug::ARTEN; i++) { const int x = 79 + i * 7; if (i == s.art) d.drawDisc(x, 42, 2); else d.drawPixel(x, 42); }
}
template <class D> void zeichne(D& d, uint32_t ms, const Werkzeug& s, int m) {
  using namespace intern;
  const bool gewitter = s.art == Werkzeug::GEWITTER;
  char t[24];
  if (const char* warum = s.panne(ms)) { zweiZeilen(d, m, warum, "Noch einmal!"); if (gewitter) klein(d, m, 51, "Drinnen bleiben!"); return; }
  switch (s.seite) {
    case Werkzeug::STRECKE: snprintf(t, sizeof t, "%d m", s.tempo.meter); gross(d, m, t); klein(d, m, 47, "Wie weit weg?"); return;
    case Werkzeug::BEREIT:
      zweiZeilen(d, m, gewitter ? "Blitz gesehen?" : "Seht ihr den", gewitter ? "Sofort Start!" : "Schlag? Start!");
      if (gewitter) klein(d, m, 51, "Nur von drinnen!"); else { snprintf(t, sizeof t, "%d m weit weg", s.tempo.meter); klein(d, m, 51, t); }
      return;
    case Werkzeug::ZAEHLT:
      zahl(t, sizeof t, s.gestoppt(ms) / 1000.0f, 1, " s"); gross(d, m, t);
      klein(d, m, 43, "Hört ihr schon");
      klein(d, m, 52, gewitter ? "den Donner?" : "den Schlag?");
      return;
    default: ergebnis(d, m, s);
  }
}
inline const char* startText(const Werkzeug& s) {
  const bool gewitter = s.art == Werkzeug::GEWITTER;
  if (s.seite == Werkzeug::STRECKE) return "passt";
  if (s.seite == Werkzeug::ZAEHLT) return gewitter ? "Donner" : "gehört";
  return gewitter ? "Blitz" : "gesehen";
}
inline const char* stoppText(const Werkzeug& s) { return s.seite == Werkzeug::STRECKE ? "weiter weg" : s.seite == Werkzeug::ZAEHLT ? "weg damit" : "zurück"; }
// 1: offen, 2: staunt
inline int mund(const Werkzeug& s) {
  if (s.seite == Werkzeug::ZAEHLT) return 1;
  return s.seite == Werkzeug::ERGEBNIS && s.art == Werkzeug::GEWITTER && s.gewitter.letzter() < 3.4f ? 2 : 0;   // unter zehn Sekunden: ganz nah
}
}  // namespace FlitziSchallBild
