// Zeichnet den ganzen Flitzi: Rumpf, Beine, Füße, Schlagzeug und Klavier.
// Gehört zu FlitziGesicht.h. Dort steht, wie man es benutzt.
#pragma once
#include "GesichtKopf.h"

namespace FlitziGesicht {
namespace intern {

// ---------------------------------------------------------------- Der ganze Flitzi
template <class D> static void dick(D& d, float x0, float y0, float x1, float y1, float u) {
  // Linie für Arme und Beine, 2 Pixel breit (in der Nähe breiter)
  int n = rund(u * 1.6f);
  if (n < 2) n = 2;
  bool flach = fabsf(x1 - x0) > fabsf(y1 - y0);
  for (int k = 0; k < n; k++) linie(d, x0 + (flach ? 0 : k), y0 + (flach ? k : 0), x1 + (flach ? 0 : k), y1 + (flach ? k : 0));
}

// Rumpf: innen schwarz, mit Herzlicht und Lüftungsschlitzen
template <class D> static void rumpf(D& d, float t, float tx, float ty, float u) {
  int rx = rund(tx - 7 * u), ry = rund(ty), rb = rund(14 * u), rh = rund(11 * u), rr = rund(2 * u);
  d.setDrawColor(0);
  d.drawBox(rx, ry, rb, rh);
  d.setDrawColor(1);
  d.drawRFrame(rx, ry, rb, rh, rr);
  if (fmodf(t, 1.0f) < 0.6f) d.drawDisc(rund(tx - 3 * u), rund(ty + 4 * u), rund(1.6f * u));
  else d.drawCircle(rund(tx - 3 * u), rund(ty + 4 * u), rund(1.6f * u));
  linie(d, tx + 1 * u, ty + 3 * u, tx + 4.5f * u, ty + 3 * u);
  linie(d, tx + 1 * u, ty + 5 * u, tx + 4.5f * u, ty + 5 * u);
  linie(d, tx - 5 * u, ty + 8 * u, tx + 5 * u, ty + 8 * u);
}

// Gefülltes Rechteck, vorher aufs Display zugeschnitten (warum, steht bei linie())
template <class D> static void kasten(D& d, float x, float y, float b, float h) {
  const int l = rund(klemm(x, 0, 128)), o = rund(klemm(y, 0, 64)), r = rund(klemm(x + b, 0, 128)), un = rund(klemm(y + h, 0, 64));
  if (r > l && un > o) d.drawBox(l, o, r - l, un - o);
}

// ---------------------------------------------------------------- Flitzi am Klavier
static uint32_t liedzeit(uint32_t ms) { return ms > klavierAb ? ms - klavierAb : 0; }
static FlitziAmKlavier::Hand klavierhand(uint32_t ms, int seite) {
  return FlitziAmKlavier::hand(seite > 0 ? klavierLied->rechts : klavierLied->links, *klavierLied, liedzeit(ms));
}
static float tasteX(float taste, float u) { return 32 + (taste - 5.5f) * 4 * u; }   // Mitte der weißen Taste, das Klavier steht in der Bildmitte
static const int TASTE_OBEN = 13, TASTE_LANG = 9;                                    // unter der Schulterhöhe

// Eine kleine Achtelnote
template <class D> static void note(D& d, float x, float y) {
  if (x < 2 || x > 61 || y < 7 || y > 60) return;
  d.drawBox(rund(x) - 1, rund(y) - 1, 3, 2);
  linie(d, x + 1, y - 6, x + 1, y);
  linie(d, x + 2, y - 5, x + 3, y - 4);
}

// Klavier auf zwei Beinen, die gedrückten Tasten gehen nach unten, und neben Flitzi steigen Noten auf
template <class D> static void klavier(D& d, uint32_t ms, float ty0, float boden, float u) {
  using namespace FlitziAmKlavier;
  const int rechts = klavierhand(ms, 1).gedrueckt, links = klavierhand(ms, -1).gedrueckt;
  const float oben = ty0 + TASTE_OBEN * u, lang = TASTE_LANG * u, li = tasteX(-0.5f, u), re = tasteX(WEISSE - 0.5f, u);
  for (int s = -1; s <= 1; s += 2) dick(d, 32 + s * 21 * u, oben + lang, 32 + s * 23 * u, boden, u);
  d.setDrawColor(0); kasten(d, li - 2 * u, oben - 2 * u, re - li + 4 * u, lang + 4 * u); d.setDrawColor(1);
  for (int k = 0; k < 2; k++) linie(d, li - 2, oben - 2 * u + k, re + 1, oben - 2 * u + k);      // Deckel
  linie(d, li - 2, oben - 2 * u, li - 2, oben + lang + 1); linie(d, re + 1, oben - 2 * u, re + 1, oben + lang + 1);
  linie(d, li - 2, oben + lang + 1, re + 1, oben + lang + 1);
  for (int i = 0; i < WEISSE; i++) {
    const bool unten = i == rechts || i == links;
    kasten(d, tasteX(i - 0.5f, u), oben + (unten ? 2 * u : 0), 4 * u - 1, lang - 1 - (unten ? 2 * u : 0));
  }
  d.setDrawColor(0);
  for (int i = 0; i < WEISSE; i++) if (SCHWARZ_DANACH[i]) kasten(d, tasteX(i + 0.5f, u) - 1.5f * u, oben, 2 * u, 5 * u);
  d.setDrawColor(1);
  const float p = liedzeit(ms) / (klavierLied->achtel * 2.0f);      // jedes Viertel löst sich eine Note, abwechselnd links und rechts
  for (int i = (int)p; i >= 0 && i > (int)p - 4; i--) {
    const float weit = (p - i) / 4;
    if (ms < klavierAb || i * 2 >= klavierLied->laenge) continue;
    note(d, 32 + (i % 2 ? 1 : -1) * (23 + 2 * sinf(weit * 9)) * u, ty0 + (8 - 30 * weit) * u);
  }
}

// Rumpf, Beine, Füße, Boden, das Schlagzeug und das Klavier. (tx, ty) = Mitte oben am Rumpf, u = Größe (1 = ganz zu sehen)
template <class D> static void koerper(D& d, uint32_t ms, float tx, float ty, float ty0, float u) {
  float t = ms / 1000.0f;
  float gy = ty0 + 24 * u, boden = gy + 3 * u + 1;   // Fußhöhe und Bodenlinie

  // Boden: beim Laufen ziehen Striche nach hinten vorbei
  if (pose == LAUFEN) {
    int ab = (int)(t * 6 * laufTempo()) % 12;
    for (int bx = 64 - ab; bx > -8; bx -= 12) linie(d, bx < 0 ? 0 : bx, boden, bx + 7, boden);
    for (int i = 0; i < 3; i++) {   // Fahrtwind
      float ly = ty - 14 * u + i * 9 * u, lang = (6 + 4 * sinf(t * 13 + i * 2)) * u;
      linie(d, 1, ly, 1 + lang, ly);
    }
  } else if (pose == KARTE) {                               // die Spur am Boden führt zum Kreuz
    linie(d, 1, boden, 64, boden);
    float xx = 78 - fmodf(t * 14, 100);
    if (xx > 3 && xx < 61) for (int k = 0; k < 2; k++) { linie(d, xx - 3 + k, boden - 6, xx + 3 + k, boden - 1); linie(d, xx + 3 + k, boden - 6, xx - 3 + k, boden - 1); }
    for (float bx = xx - 7; bx > 2; bx -= 6) if (bx < 62) d.drawBox(rund(bx), rund(boden) + 2, 3, 1);
  } else linie(d, 3, boden, 62, boden);

  // Schlagzeug: zwei Trommeln und ein Becken, steht fest in der Bildmitte
  if (pose == SCHLAGZEUG) {
    for (int seite = -1; seite <= 1; seite += 2) {
      int n; float k = schlag(t, seite, n);
      bool becken = seite > 0 && n % 4 == 0;
      float ix = 32 + seite * 12 * u, ax = 32 + seite * 27 * u, oben = ty0 + 15 * u, unten = ty0 + 23 * u;
      float li = ix < ax ? ix : ax, re = ix < ax ? ax : ix;
      d.drawFrame(rund(li), rund(oben), rund(re - li) + 1, rund(unten - oben) + 1);
      linie(d, li, oben + 2 * u, re, oben + 2 * u);                           // Spannreifen
      for (int i = 1; i < 4; i++) linie(d, li + (re - li) * i / 4, oben + 2 * u, li + (re - li) * i / 4 + u, unten);   // Schnüre
      linie(d, li + 1, unten, li - 1 * u, boden); linie(d, re - 1, unten, re + 1 * u, boden);   // Beine
      if (k > 0.7f && !becken) {   // Treffer: Funken über dem Fell
        float fx = 32 + seite * 19.5f * u, fy = oben - 2 * u;
        linie(d, fx - 3 * u, fy - 1 * u, fx - 6 * u, fy - 4 * u);
        linie(d, fx, fy - 2 * u, fx, fy - 6 * u);
        linie(d, fx + 3 * u, fy - 1 * u, fx + 6 * u, fy - 4 * u);
      }
    }
    // Becken: scheppert nach jedem vierten Schlag der rechten Hand
    float pr = t * takt() + 0.5f, seit = (pr - floorf(pr / 4) * 4) / takt();
    float kipp = sinf(seit * 28) * expf(-seit * 3.5f) * 0.45f;
    float bx = 32 + 24 * u, by = ty0 + 1 * u;   // weit genug innen, dass es im Startbild nicht an das Datum stößt
    linie(d, bx, by, bx, ty0 + 15 * u);
    for (int k = 0; k < 2; k++) linie(d, bx - cosf(kipp) * 6 * u, by - sinf(kipp) * 6 * u + k, bx + cosf(kipp) * 6 * u, by + sinf(kipp) * 6 * u + k);
    d.drawPixel(rund(bx), rund(by) - 1);
    if (seit < 0.12f) for (int i = 0; i < 3; i++) {   // Krach!
      float w = -2.3f + i * 0.75f;
      linie(d, bx + cosf(w) * 8 * u, by + sinf(w) * 5 * u, bx + cosf(w) * 11 * u, by + sinf(w) * 8 * u);
    }
  }

  // Beine und Füße
  for (int seite = -1; seite <= 1; seite += 2) {
    float hx = tx + seite * 4 * u, hy = ty + 11 * u;
    float fx = tx + seite * 5 * u, fy = gy, knie = 0;
    int zeh = seite;                                     // Füße zeigen nach außen
    switch (pose) {
      case TANZEN: {
        float hoch = klemm(sinf(t * 6 + (seite > 0 ? 3.1416f : 0)), 0, 1);
        fy -= hoch * 4 * u; fx += seite * hoch * 2 * u; knie = seite * hoch * 2 * u;
        break;
      }
      case LAUFEN: {
        float ph = t * laufTempo() + (seite > 0 ? 3.1416f : 0);
        float hoch = klemm(-sinf(ph), 0, 1);             // vorne hoch, hinten am Boden
        hx = tx + seite * 1.5f * u;                      // von der Seite: beide Beine aus der Mitte
        fx = tx - 1 * u + cosf(ph) * 6 * u; fy -= hoch * 5 * u; knie = (1 + 3 * hoch) * u;
        zeh = 1;                                         // er läuft nach rechts, zum Tacho hin
        break;
      }
      case KARTE: {
        float ph = t * 5 + (seite > 0 ? 3.1416f : 0), hoch = klemm(-sinf(ph), 0, 1);
        hx = tx + seite * 1.5f * u; fx = tx - 1 * u + cosf(ph) * 4 * u; fy -= hoch * 3 * u; knie = (1 + 2 * hoch) * u;
        zeh = 1;
        break;
      }
      case SCHLAGZEUG:
        if (seite > 0) fy -= klemm(sinf(t * 6.2832f * takt() / 2), 0, 1) * 2 * u;   // der Fuß tippt mit
        break;
      case KLAVIER:
        if (seite > 0) fy -= klemm(sinf((ms - klavierAb) * 3.1416f / klavierLied->achtel), 0, 1) * 2 * u;   // tippt im Takt
        break;
      default: break;
    }
    float kx = (hx + fx) / 2 + knie, ky = (hy + fy) / 2;
    dick(d, hx, hy, kx, ky, u);
    dick(d, kx, ky, fx, fy, u);
    int fb = rund(6 * u), fh = rund(3 * u);
    d.drawBox(rund(zeh > 0 ? fx - 1.5f * u : fx - 4.5f * u), rund(fy), fb, fh);
  }

  rumpf(d, t, tx, ty, u);
  if (pose == KLAVIER) klavier(d, ms, ty0, boden, u);       // steht vor ihm
}

}  // namespace intern
}  // namespace FlitziGesicht
