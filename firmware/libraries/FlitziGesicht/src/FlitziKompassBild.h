// FlitziKompassBild: das Forscher-Werkzeug „Kompass“ auf dem Display. Kopf, Balken und Knöpfe zeichnet FlitziForscherBild.h.
//
//   FlitziKompassBild::zeichne(oled, ms, kompass, mitFlitzi, seite);
//   FlitziKompassBild::zeichen(oled, x, y);            // das kleine Bild in der Auswahl
#pragma once
#include "FlitziAcht.h"
#include "FlitziMessen.h"
#include "FlitziSpiel.h"

namespace FlitziKompassBild {
using FlitziMessen::Kompass;
using FlitziSpiel::mitte;

inline const char* startText(Kompass::Seite s) { return s == Kompass::RICHTUNG ? "Ort" : s == Kompass::ORT ? "Vergleich" : "Kompass"; }

namespace intern {
static const char* const KURZ[] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
static const char* const LANG[] = {"Norden", "Nordost", "Osten", "Südost", "Süden", "Südwest", "Westen", "Nordwest"};

// Die volle Nadel zeigt nach Norden, die Buchstaben drehen sich mit. Oben ist da, wo Flitzi hinschaut.
template <class D> void rose(D& d, int cx, int cy, float blick) {
  const float n = -blick * 0.0174533f;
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
}
// Ein Strich mit Ring in derselben Rose: dort ist Norden vom GPS
template <class D> void ring(D& d, int cx, int cy, float blick) {
  const float g = -blick * 0.0174533f;
  const int x = cx + (int)lroundf(sinf(g) * 10), y = cy - (int)lroundf(cosf(g) * 10);
  d.drawLine(cx, cy, x, y);
  d.setDrawColor(0); d.drawDisc(x, y, 3); d.setDrawColor(1);
  d.drawCircle(x, y, 2);
}
// „GPS 42°“, ungefähr: „Mag~42°“, unbekannt: was gerade fehlt
template <class D> void quelle(D& d, int x, int y, const char* name, float grad, const char* fehlt, bool ungefaehr = false) {
  char t[16];
  if (grad < 0) snprintf(t, sizeof t, "%s %s", name, fehlt);
  else snprintf(t, sizeof t, "%s%c%d°", name, ungefaehr ? '~' : ' ', (int)lroundf(grad) % 360);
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

template <class D> void zeichne(D& d, uint32_t ms, const Kompass& k, bool mitFlitzi, Kompass::Seite seite) {
  using namespace intern;
  const int m = mitFlitzi ? 87 : 64;
  if (seite == Kompass::ORT) { ort(d, m, k); return; }
  if (k.acht && k.acht->offen()) { k.acht->zeichne(d, m, ms); return; }
  if (k.magnet < 0) return;                                  // der Sensor meldet sich gleich
  const int cx = mitFlitzi ? 66 : 28, rechts = mitFlitzi ? 107 : 88;
  if (seite == Kompass::VERGLEICH) {                                  // der Magnet unberichtigt, sonst sähe man den Unterschied nicht
    const int x = mitFlitzi ? 88 : 68;
    rose(d, cx, 34, k.magnet);
    if (k.gps >= 0) ring(d, cx, 34, k.gps);
    quelle(d, x, 32, mitFlitzi ? "Mag" : "Magnet", k.magnet, "?", k.magnetUngefaehr);
    quelle(d, x, 44, mitFlitzi ? "GPS" : "GPS   ", k.gps, k.ort ? "geh!" : "...");   // den Ort kennt er: ein Stück gehen. Sonst sucht er noch
    return;
  }
  rose(d, cx, 34, k.blick());
  d.setFont(u8g2_font_helvB14_tf); mitte(d, rechts, 32, (mitFlitzi ? KURZ : LANG)[k.achtel()]);
  quelle(d, mitFlitzi ? 88 : 62, 46, mitFlitzi ? "Mag" : "Magnet", k.blick(), "?", k.magnetUngefaehr);
}
}  // namespace FlitziKompassBild
