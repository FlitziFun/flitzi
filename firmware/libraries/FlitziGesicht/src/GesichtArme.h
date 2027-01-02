// Zeichnet Arme und Hände, am Schlagzeug mit Stöcken. Kommt nach dem Kopf, damit die Hände davor liegen.
// Gehört zu FlitziGesicht.h. Dort steht, wie man es benutzt.
#pragma once
#include "GesichtSaxophon.h"

namespace FlitziGesicht {
namespace intern {

// Arme und Hände, am Schlagzeug mit Stöcken. Kommt nach dem Kopf, damit die Hände davor liegen.
template <class D> static void arme(D& d, uint32_t ms, float tx, float ty, float u) {
  float t = ms / 1000.0f;
  for (int seite = -1; seite <= 1; seite += 2) {
    float sx = tx + seite * 7 * u, sy = ty + 2 * u;         // Schulter
    float hx = tx + seite * 10 * u, hy = ty + 10 * u;       // Hand: hängt herunter
    float ex = (sx + hx) / 2 + seite * 1 * u, ey = (sy + hy) / 2;   // Ellbogen
    bool stock = false; float sw = 0;
    switch (pose) {
      case WINKEN:
        if (seite > 0) {
          float w = sinf(t * 10) * 0.5f;                   // Unterarm wedelt
          ex = tx + 11 * u; ey = ty + 1 * u;
          hx = ex + sinf(w + 0.25f) * 8 * u; hy = ey - cosf(w + 0.25f) * 8 * u;
        }
        break;
      case TANZEN: {
        float w = sinf(t * 6 + (seite > 0 ? 0 : 3.1416f));
        ex = tx + seite * 11 * u; ey = ty + 3 * u;
        hx = tx + seite * 13 * u; hy = ty + 3 * u - w * 7 * u;
        break;
      }
      case LAUFEN: {
        float ph = t * laufTempo() + (seite > 0 ? 0 : 3.1416f);
        float a = cosf(ph);                                // angewinkelt, pumpen vor und zurück
        ex = tx + seite * 9.5f * u - a * 1 * u; ey = ty + 7 * u;
        hx = ex + (2.5f + 3 * a) * u; hy = ey - (2 + 2.5f * a) * u;
        break;
      }
      case SCHLAGZEUG: {
        int n; float k = schlag(t, seite, n);
        bool becken = seite > 0 && n % 4 == 0;
        float zx = becken ? 15 : 12, zy = becken ? 3 : 9.5f, zw = becken ? -0.26f : 0.61f;   // Hand und Stock beim Treffer
        hx = tx + seite * (13 + (zx - 13) * k) * u; hy = ty + (2.5f + (zy - 2.5f) * k) * u;
        sw = -1.0f + (zw + 1.0f) * k;                      // ausgeholt zeigt der Stock nach oben
        ex = (sx + hx) / 2 + seite * 1.5f * u; ey = (sy + hy) / 2 + 2 * u;
        stock = true;
        break;
      }
      case KLAVIER: {
        const FlitziAmKlavier::Hand h = klavierhand(ms, seite);
        hx = tasteX(h.taste, u); hy = ty + (TASTE_OBEN + (h.gedrueckt < 0 ? 0 : 2) - 5 * h.hoch) * u;
        ex = (sx + hx) / 2 + seite * 3 * u; ey = (sy + hy) / 2 + 1 * u;
        break;
      }
      case SAXOPHON: {                                        // eine Hand oben, eine unten, abwechselnd drücken sie Klappen
        const float p = ms < saxAb ? 0 : (ms - saxAb) / (float)saxLied->schritt, druck = klemm(sinf(p * 3.1416f + (seite > 0 ? 3.1416f : 0)), 0, 1);
        const float a = seite < 0 ? 10.5f : 13, b = seite < 0 ? 9 : 19;
        hx = saxPunktX(a - druck, b, u); hy = saxPunktY(a - druck, b, u);
        ex = (sx + hx) / 2 + (seite < 0 ? -1 : 2) * u; ey = (sy + hy) / 2 + 3 * u;
        break;
      }
      default: break;
    }
    if (pose == KARTE) {                                     // hält die Schatzkarte vor sich, die Arme sind dahinter
      float wipp = sinf(t * 5) * 0.8f;
      if (seite < 0) {
        int mx = rund(tx - 13 * u), my = rund(ty + (1 + wipp) * u), mb = rund(27 * u), mh = rund(15 * u);
        d.setDrawColor(0); d.drawBox(mx - 1, my - 1, mb + 2, mh + 2); d.setDrawColor(1);
        d.drawFrame(mx, my, mb, mh);
        for (int k = 1; k < 3; k++) { linie(d, mx + mb * k / 3, my, mx + mb * k / 3, my + 2); linie(d, mx + mb * k / 3, my + mh - 3, mx + mb * k / 3, my + mh - 1); }   // Falten
        static const uint8_t WEG[][2] = {{4, 11}, {7, 9}, {10, 9}, {13, 7}, {15, 5}};
        for (auto& w : WEG) d.drawBox(mx + rund(w[0] * u), my + rund(w[1] * u), 2, 1);
        linie(d, mx + 18 * u, my + 3 * u, mx + 22 * u, my + 7 * u); linie(d, mx + 22 * u, my + 3 * u, mx + 18 * u, my + 7 * u);
      }
      d.drawDisc(rund(tx + (seite < 0 ? -13 : 14) * u), rund(ty + (8 + wipp) * u), rund(2 * u));
      continue;
    }
    dick(d, sx, sy, ex, ey, u);
    dick(d, ex, ey, hx, hy, u);
    if (stock) {
      float px = hx + seite * cosf(sw) * 9 * u, py = hy + sinf(sw) * 9 * u;
      linie(d, hx, hy, px, py);
      d.drawDisc(rund(px), rund(py), u > 1.4f ? 2 : 1);
    }
    if (pose == KLAVIER || pose == SAXOPHON) { d.setDrawColor(0); d.drawDisc(rund(hx), rund(hy), rund(1.6f * u) + 1); d.setDrawColor(1); }   // schwarzer Rand, sonst verschwindet die Hand in den Tasten
    d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
  }
}

template <class D> static void achteck(D& d, int x0, int y0, int x1, int y1, int c) {
  d.drawLine(x0 + c, y0, x1 - c, y0); d.drawLine(x1 - c, y0, x1, y0 + c);
  d.drawLine(x1, y0 + c, x1, y1 - c); d.drawLine(x1, y1 - c, x1 - c, y1);
  d.drawLine(x1 - c, y1, x0 + c, y1); d.drawLine(x0 + c, y1, x0, y1 - c);
  d.drawLine(x0, y1 - c, x0, y0 + c); d.drawLine(x0, y0 + c, x0 + c, y0);
}

}  // namespace intern
}  // namespace FlitziGesicht
