// FlitziKompassBild: das Forscher-Werkzeug „Kompass“ auf dem Display. Kopf, Balken und Knöpfe zeichnet FlitziForscherBild.h.
//
//   FlitziKompassBild::zeichne(oled, ms, kompass, mitFlitzi, ortSeite);
//   FlitziKompassBild::zeichen(oled, x, y);            // das kleine Bild in der Auswahl
#pragma once
#include "FlitziAcht.h"
#include "FlitziMessen.h"
#include "FlitziSpiel.h"

namespace FlitziKompassBild {
using FlitziMessen::Kompass;
using FlitziSpiel::mitte;

namespace intern {
static const char* const KURZ[] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
static const char* const LANG[] = {"Norden", "Nordost", "Osten", "Südost", "Süden", "Südwest", "Westen", "Nordwest"};

// Die volle Nadel zeigt nach Norden, die Buchstaben drehen sich mit. Oben ist da, wo Flitzi hinschaut.
// Kennt Flitzi beide Richtungen, zeigt der Strich mit dem Ring, wo der Magnetsensor Norden sieht.
template <class D> void rose(D& d, int cx, int cy, const Kompass& k) {
  const float n = -k.blick() * 0.0174533f;
  auto x = [&](float w, float r) { return cx + (int)lroundf(sinf(w) * r); };
  auto y = [&](float w, float r) { return cy - (int)lroundf(cosf(w) * r); };
  d.setFont(u8g2_font_5x7_tr);
  static const char* const BUCHSTABE[] = {"N", "O", "S", "W"};
  for (int i = 0; i < 4; i++) {
    const float w = n + i * 1.5708f;
    d.drawStr(x(w, 17) - 2, y(w, 17) + 3, BUCHSTABE[i]);
    d.drawPixel(x(w + 0.7854f, 17), y(w + 0.7854f, 17));
  }
  const float q = n + 1.5708f;
  d.drawTriangle(x(n, 12), y(n, 12), x(q, 4), y(q, 4), x(q, -4), y(q, -4));             // nach Norden: voll
  d.drawLine(x(n, -10), y(n, -10), x(q, 4), y(q, 4)); d.drawLine(x(n, -10), y(n, -10), x(q, -4), y(q, -4));
  if (!k.beide()) return;
  const float m = -k.magnet * 0.0174533f;
  d.drawLine(cx, cy, x(m, 8), y(m, 8));
  d.setDrawColor(0); d.drawDisc(x(m, 10), y(m, 10), 3); d.setDrawColor(1);
  d.drawCircle(x(m, 10), y(m, 10), 2);
}
// „GPS 42°“, unbekannt: „GPS ?“
template <class D> void quelle(D& d, int x, int y, const char* name, float grad) {
  char t[12];
  if (grad < 0) snprintf(t, sizeof t, "%s ?", name); else snprintf(t, sizeof t, "%s %d°", name, (int)lroundf(grad) % 360);
  d.setFont(u8g2_font_5x7_tf); d.drawUTF8(x, y, t);
}
// „N 47,07420°“
template <class D> void ortszeile(D& d, int m, int y, double wert, char plus, char minus) {
  const long teile = lround(fabs(wert) * 100000);
  char t[32]; snprintf(t, sizeof t, "%c %ld,%05ld°", wert < 0 ? minus : plus, teile / 100000, teile % 100000);
  mitte(d, m, y, t);
}
template <class D> void ort(D& d, int m, const Kompass& k) {
  char t[24];
  if (!k.ort) {
    snprintf(t, sizeof t, "%d Satelliten", k.satelliten);
    d.setFont(u8g2_font_helvB08_tf); mitte(d, m, 28, "Geh raus!"); mitte(d, m, 40, t);
    return;
  }
  d.setFont(u8g2_font_6x12_tf); ortszeile(d, m, 25, k.lat, 'N', 'S'); ortszeile(d, m, 38, k.lon, 'O', 'W');
  snprintf(t, sizeof t, "etwa %d m genau", k.meterGenau());
  d.setFont(u8g2_font_5x7_tf); mitte(d, m, 50, t);
}
}  // namespace intern

template <class D> void zeichen(D& d, int x, int y) {
  d.drawCircle(x, y, 13);
  d.drawTriangle(x + 4, y - 9, x + 2, y + 2, x - 3, y - 2);
  d.drawLine(x - 4, y + 9, x + 2, y + 2); d.drawLine(x - 4, y + 9, x - 3, y - 2);
}

template <class D> void zeichne(D& d, uint32_t ms, const Kompass& k, bool mitFlitzi, bool ortSeite) {
  using namespace intern;
  const int m = mitFlitzi ? 87 : 64;
  if (ortSeite) { ort(d, m, k); return; }
  if (k.acht && k.acht->offen()) { k.acht->zeichne(d, m, ms); return; }
  if (k.blick() < 0) return;                                 // der Sensor meldet sich gleich
  rose(d, mitFlitzi ? 66 : 28, 34, k);
  const int x = mitFlitzi ? 88 : 68;
  d.setFont(u8g2_font_helvB14_tf); mitte(d, mitFlitzi ? 107 : 88, 30, (mitFlitzi ? KURZ : LANG)[k.achtel()]);
  quelle(d, x, 42, mitFlitzi ? "GPS" : "GPS   ", k.gps); quelle(d, x, 52, mitFlitzi ? "Mag" : "Magnet", k.magnet);
}
}  // namespace FlitziKompassBild
