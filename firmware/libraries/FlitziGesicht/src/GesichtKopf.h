// Zeichnet den Kopf: Augen und Mund je Stimmung, Hals, Helm und die Zzz.
// Gehört zu FlitziGesicht.h. Dort steht, wie man es benutzt.
#pragma once
#include "GesichtLaune.h"

namespace FlitziGesicht {
namespace intern {

// ---------------------------------------------------------------- Zeichnen
// Linie, vorher aufs Display zugeschnitten. U8g2 rechnet mit Koordinaten ohne Vorzeichen:
// Ein Punkt links vom Rand (x = -5) würde zu x = 251, und die Linie liefe quer übers ganze Bild.
// Beim Herauszoomen liegen Boden und Räder kurz links außerhalb, darum hier abschneiden.
template <class D> static void linie(D& d, float x0, float y0, float x1, float y1) {
  float t0 = 0, t1 = 1, dx = x1 - x0, dy = y1 - y0;
  const float p[4] = { -dx, dx, -dy, dy }, q[4] = { x0, 127 - x0, y0, 63 - y0 };
  for (int i = 0; i < 4; i++) {
    if (p[i] == 0) { if (q[i] < 0) return; continue; }
    float r = q[i] / p[i];
    if (p[i] < 0) { if (r > t1) return; if (r > t0) t0 = r; }
    else { if (r < t0) return; if (r < t1) t1 = r; }
  }
  d.drawLine(rund(x0 + t0 * dx), rund(y0 + t0 * dy), rund(x0 + t1 * dx), rund(y0 + t1 * dy));
}

template <class D> static void stern(D& d, float cx, float cy, float r, float dreh) {
  float px[10], py[10];
  for (int i = 0; i < 10; i++) {
    float w = dreh - 1.5708f + i * 0.6283f, rr = i % 2 ? r * 0.45f : r;
    px[i] = cx + cosf(w) * rr; py[i] = cy + sinf(w) * rr;
  }
  for (int i = 0; i < 10; i += 2) {   // Zacken
    int a = (i + 9) % 10, b = (i + 1) % 10;
    d.drawTriangle(rund(px[a]), rund(py[a]), rund(px[i]), rund(py[i]), rund(px[b]), rund(py[b]));
  }
  d.drawDisc(rund(cx), rund(cy), rund(r * 0.5f));
}

template <class D> static void spirale(D& d, float cx, float cy, float r, float phase) {
  float ax = cx, ay = cy;
  for (int i = 1; i <= 26; i++) {
    float w = i * 0.42f, rr = r * i / 26.0f;
    float bx = cx + cosf(w + phase) * rr, by = cy + sinf(w + phase) * rr;
    linie(d, ax, ay, bx, by);
    ax = bx; ay = by;
  }
}

template <class D> static void hals(D& d, float kx, float unten, float s, float bx, float by) {
  // vom Rumpf (in der Nahaufnahme unter dem Displayrand) bis unter den Kopf, als Feder mit Ringen
  if (unten >= by - 1) return;
  float breite = 4 * s, my = (by + unten) / 2;
  float lx = bx, ly = by;
  int n = by - unten > 24 ? 12 : (by - unten > 10 ? 6 : 2);
  for (int i = 1; i <= n; i++) {
    float t = i / (float)n, u = 1 - t;
    float px = u * u * bx + 2 * u * t * bx + t * t * kx;   // Kurve: unten gerade, oben zum Kopf
    float py = u * u * by + 2 * u * t * my + t * t * unten;
    linie(d, lx - breite, ly, px - breite, py);
    linie(d, lx + breite, ly, px + breite, py);
    if (i % 2 == 0 || n < 12) linie(d, px - breite, py, px + breite, py);   // Ringe
    lx = px; ly = py;
  }
}

template <class D> static void augenZu(D& d, float cx, float ey, float ex, float s) {
  linie(d, cx - ex - 5 * s, ey, cx - ex + 5 * s, ey);
  linie(d, cx + ex - 5 * s, ey, cx + ex + 5 * s, ey);
}

template <class D> static void schlafAugen(D& d, float cx, float ey, float ex, float s) {
  // zu wie zwei Bögen nach unten
  d.drawCircle(rund(cx - ex), rund(ey - 2 * s), rund(4.5f * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  d.drawCircle(rund(cx + ex), rund(ey - 2 * s), rund(4.5f * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
}

template <class D> static void faust(D& d, float fx, float fy, float ux, float uy, float s) {
  // Faust mit Ärmchen von (ux, uy); schwarzer Rand, damit sie vor dem Gesicht liegt
  float r = 4.2f * s;
  d.setDrawColor(0);
  for (int k = -2; k <= 2; k++) linie(d, ux + k, uy, fx + k, fy);
  d.drawDisc(rund(fx), rund(fy), rund(r + 1.5f));
  d.setDrawColor(1);
  linie(d, ux - 1, uy, fx - 1, fy); linie(d, ux + 1, uy, fx + 1, fy);   // Ärmchen
  d.drawDisc(rund(fx), rund(fy), rund(r));
  d.setDrawColor(0);   // Finger
  for (int k = -1; k <= 1; k++) linie(d, fx + k * r * 0.5f, fy - r * 0.9f, fx + k * r * 0.5f, fy - r * 0.1f);
  d.setDrawColor(1);
}

template <class D> static void laecheln(D& d, float cx, float cy, float s) {
  // flacher Bogen mit kleinen Mundwinkeln, mit Abstand zu den Augen
  float y = cy + 4 * s;
  d.drawEllipse(rund(cx), rund(y), rund(9 * s), rund(5 * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  if (s > 0.8f) {
    linie(d, cx - 9 * s, y, cx - 11 * s, y - 1.5f * s);
    linie(d, cx + 9 * s, y, cx + 11 * s, y - 1.5f * s);
  }
}

template <class D> static void lachAugen(D& d, float cx, float ey, float ex, float s) {
  // zwei Bögen nach oben: Flitzi freut sich
  for (int seite = -1; seite <= 1; seite += 2)
    for (int k = 0; k <= (s > 0.8f ? 1 : 0); k++)
      d.drawCircle(rund(cx + seite * ex), rund(ey + 2 * s) + k, rund(4.5f * s), U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
}

template <class D> static void gesicht(D& d, uint32_t ms, float cx, float cy, float s) {
  float t = ms / 1000.0f;
  float ex = 10 * s, ey = cy - 5 * s, my = cy + 6 * s;
  float bx = blickX * s, by = blickY * s;
  bool zu = ms < blinzelBis;

  switch (stimmung) {
    case BEREIT:
      if (zu) augenZu(d, cx, ey, ex, s);
      else if (ms < lachBis || zoom > 0.5f) lachAugen(d, cx, ey, ex, s);
      else for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex + bx, ay = ey + by;
        d.drawDisc(rund(ax), rund(ay), rund(4 * s));
        if (s > 0.8f) {   // Glanzpunkt
          d.setDrawColor(0);
          d.drawBox(rund(ax - 2 * s), rund(ay - 2 * s), s > 1.1f ? 2 : 1, s > 1.1f ? 2 : 1);
          d.setDrawColor(1);
        }
      }
      laecheln(d, cx, cy, s);
      break;

    case SCHNELL:
      if (zu) augenZu(d, cx, ey, ex, s);
      else for (int seite = -1; seite <= 1; seite += 2) {
        d.drawDisc(rund(cx + seite * ex), rund(ey - 1 * s), rund(5.5f * s));
        d.setDrawColor(0);
        d.drawDisc(rund(cx + seite * ex + bx * 1.2f), rund(ey - 1 * s + by * 1.2f), rund(2.2f * s));
        d.setDrawColor(1);
      }
      d.drawDisc(rund(cx), rund(my - 1 * s), rund(7.5f * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;

    case SPRUNG:
      for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex;
        linie(d, ax - 5 * s, ey + 3 * s, ax, ey - 3 * s);
        linie(d, ax, ey - 3 * s, ax + 5 * s, ey + 3 * s);
      }
      d.drawFilledEllipse(rund(cx), rund(my + 2 * s), rund(5 * s), rund((5.5f + 1.5f * sinf(t * 18)) * s));
      break;

    case BREMSEN: {
      float zit = (zufall() - 0.5f) * 1.2f;   // zittert
      for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex + zit, spitze = ax - seite * 4 * s;
        linie(d, ax + seite * 5 * s, ey - 4 * s, spitze, ey);
        linie(d, spitze, ey, ax + seite * 5 * s, ey + 4 * s);
      }
      float zb = 20 * s, zh = 8 * s, zx0 = cx - zb / 2, zy0 = my - 1 * s;
      d.drawFrame(rund(zx0), rund(zy0), rund(zb), rund(zh));
      for (int i = 1; i < 4; i++) linie(d, zx0 + zb * i / 4, zy0, zx0 + zb * i / 4, zy0 + zh - 1);
      break;
    }

    case REKORD: {
      float r = (5.5f + 1.2f * sinf(t * 8)) * s;
      stern(d, cx - ex, ey, r, t * 2);
      stern(d, cx + ex, ey, r, -t * 2);
      d.drawDisc(rund(cx), rund(my - 1 * s), rund(7.5f * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;
    }

    case SCHWINDELIG: {
      spirale(d, cx - ex, ey, 6 * s, t * 9);
      spirale(d, cx + ex, ey, 6 * s, -t * 9);
      float lx = cx - 9 * s, ly = my + 3 * s;
      for (int i = 1; i <= 12; i++) {   // wackeliger Mund
        float nx = cx - 9 * s + i * 1.5f * s, ny = my + 3 * s + sinf(i * 0.9f + t * 10) * 2 * s;
        linie(d, lx, ly, nx, ny);
        lx = nx; ly = ny;
      }
      break;
    }

    case MUEDE: {
      // halb zu, ab und zu ganz zu
      bool schlaeft = fmodf(t, 7) > 3.5f;
      for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex;
        if (schlaeft || zu) d.drawCircle(rund(ax), rund(ey - 1 * s), rund(4 * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
        else { d.drawDisc(rund(ax), rund(ey), rund(4 * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT); linie(d, ax - 4 * s, ey, ax + 4 * s, ey); }
      }
      d.drawFilledEllipse(rund(cx), rund(my + 2 * s), rund(2.5f * s), rund((2 + fabsf(sinf(t * 1.3f))) * s));
      break;
    }

    case SCHLAEFT: {
      schlafAugen(d, cx, ey, ex, s);
      float atem = 0.5f + 0.5f * sinf(t * 0.9f);
      d.drawEllipse(rund(cx - 1 * s), rund(my + 2 * s), rund(2.5f * s), rund((1.2f + 1.5f * atem) * s));   // Mund leicht offen
      // Rotzblase: wächst mit dem Atem und platzt ab und zu
      float zyklus = fmodf(t / 7.0f, 1);
      if (zyklus < 0.9f) d.drawCircle(rund(cx + 5 * s), rund(my - 1 * s), rund((1 + 4.5f * atem * zyklus / 0.9f) * s));
      else for (int i = 0; i < 4; i++) {
        float w = i * 1.5708f + 0.78f;
        d.drawPixel(rund(cx + 5 * s + cosf(w) * 5 * s), rund(my - 1 * s + sinf(w) * 5 * s));
      }
      break;
    }

    case AUFWACHEN: {
      float p = (ms - wechsel) / 1000.0f;
      bool reiben = p > 0.25f && p < 1.75f;
      if (p < 0.25f) schlafAugen(d, cx, ey, ex, s);
      else if (reiben) {   // Augen zugekniffen
        linie(d, cx - ex - 4 * s, ey - 1 * s, cx - ex + 4 * s, ey + 1 * s);
        linie(d, cx + ex + 4 * s, ey - 1 * s, cx + ex - 4 * s, ey + 1 * s);
      } else if (zu) augenZu(d, cx, ey, ex, s);
      else { d.drawDisc(rund(cx - ex), rund(ey), rund(4 * s)); d.drawDisc(rund(cx + ex), rund(ey), rund(4 * s)); }
      // Mund: erst gähnen, dann lächeln
      if (p < 1.9f) {
        float auf = klemm(sinf(klemm(p / 1.9f, 0, 1) * 3.1416f) * 1.3f, 0, 1);
        d.drawFilledEllipse(rund(cx), rund(my + 2 * s), rund((2.5f + 2 * auf) * s), rund((1.5f + 4 * auf) * s));
      } else laecheln(d, cx, cy, s);
      // Fäuste kommen von unten hoch, reiben im Kreis und gehen wieder runter
      if (p > 0.2f && p < 1.95f) {
        float hoch = klemm((p - 0.2f) / 0.25f, 0, 1) * klemm((1.95f - p) / 0.25f, 0, 1);
        for (int seite = -1; seite <= 1; seite += 2) {
          float w = t * 16 * seite;
          float fx = cx + seite * ex + cosf(w) * 3 * s;
          float fy = ey + 3 * s + sinf(w) * 2.5f * s + (1 - hoch) * 22 * s;
          faust(d, fx, fy, cx + seite * 16 * s, cy + 20 * s, s);
        }
      }
      break;
    }

    case LACHEN:
      lachAugen(d, cx, ey, ex, s);
      d.drawDisc(rund(cx), rund(my - 1 * s), rund((7 + 1.5f * fabsf(sinf(t * 14))) * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;

    case SAUER:
    case TRAURIG: {
      bool sauer = stimmung == SAUER;
      for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex;
        if (zu) linie(d, ax - 4 * s, ey + 1 * s, ax + 4 * s, ey + 1 * s);
        else d.drawDisc(rund(ax), rund(ey + 1 * s), rund(3.5f * s));
        // Augenbrauen: sauer fallen sie zur Mitte ab, traurig steigen sie zur Mitte an
        float innen = sauer ? -3 : -9, aussen = sauer ? -9 : -4;
        for (int k = 0; k <= (s > 0.8f ? 1 : 0); k++)
          linie(d, ax - seite * 5 * s, ey + innen * s + k, ax + seite * 6 * s, ey + aussen * s + k);
      }
      // Mundwinkel nach unten
      d.drawEllipse(rund(cx), rund(my + 6 * s), rund(8 * s), rund(4.5f * s), U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
      if (!sauer) {   // eine Träne läuft herunter
        float p = fmodf(t * 0.7f, 1);
        d.drawDisc(rund(cx + ex + 3 * s), rund(ey + (6 + 10 * p) * s), rund(1.6f * s));
      }
      break;
    }
  }
}

// Helm mit WLAN: Kuppel mit Rippen, Krempe, darüber ein Stab mit zwei Bögen, der nachwippt.
static bool helmGross(float s) { return s > 0.7f; }
static int helmKuppel(float s) { return s > 1.1f ? 8 : rund(7 * s); }
static int helmStab(float s) { return s > 1.1f ? 0 : (helmGross(s) ? 2 : 0); }   // ganz nah am Display bleibt kein Platz für den Stab
static int helmHoehe(float s) { return helmKuppel(s) + helmStab(s) + 5; }   // so weit ragt er über den Kopf hinaus

// kante = Oberkante vom Kopf, hw = halbe Breite vom Kopf
template <class D> static void helm(D& d, float cx, float kante, float hw, float s) {
  bool gross = helmGross(s);
  int mx = rund(cx), breit = rund(hw + 0.5f), dick = gross ? 2 : 1, kuppel = helmKuppel(s), rx = rund(hw - 2.5f * s);
  int ky = rund(kante) + (gross ? 3 : 1);
  // Lücke unter und über der Krempe, damit man Kopf, Krempe und Kuppel unterscheiden kann
  d.setDrawColor(0); d.drawBox(mx - breit, rund(kante), 2 * breit + 1, ky - rund(kante) + dick + 1);
  d.setDrawColor(1); d.drawBox(mx - breit, ky, 2 * breit + 1, dick);
  int ku = ky - (gross ? 2 : 1);            // unterste Zeile der Kuppel
  for (int i = 0; i < kuppel; i++) {
    float h = (i + 0.5f) / kuppel;
    int b = rund(rx * powf(1 - h * h, 0.42f));
    d.drawBox(mx - b, ku - i, 2 * b + 1, 1);
  }
  if (gross) {                              // Rippen
    d.setDrawColor(0);
    for (int seite = -1; seite <= 1; seite++)
      linie(d, mx + seite * rx * 0.62f, ku, mx + seite * rx * 0.46f, ku - kuppel + 2);
    d.setDrawColor(1);
  }
  // Stab und Bögen, oben schwingen sie am weitesten aus
  int w = rund(sinf(ant) * 3), ay = ku - kuppel - helmStab(s);
  d.drawLine(mx, ku - kuppel, mx + w / 2, ay - 1);
  if (gross) {
    d.drawBox(mx + w / 2 - 1, ay - 2, 3, 1);        // kleiner Bogen
    d.drawPixel(mx + w / 2 - 2, ay - 1); d.drawPixel(mx + w / 2 + 2, ay - 1);
  }
  int r = gross ? 3 : 1, by = ay - (gross ? 4 : 3);   // großer Bogen
  d.drawBox(mx + w - r, by, 2 * r + 1, 1);
  for (int k = 1; k <= (gross ? 2 : 1); k++) { d.drawPixel(mx + w - r - k, by + k); d.drawPixel(mx + w + r + k, by + k); }
}

template <class D> static void zzz(D& d, uint32_t ms, float cx, float cy, bool fest = false) {
  // kleine z steigen rechts über dem Kopf auf, im Tiefschlaf mehr und größer
  int n = fest ? 3 : 2;
  for (int i = 0; i < n; i++) {
    float p = fmodf(ms / (fest ? 2400.0f : 1600.0f) + i / (float)n, 1);
    float zx = cx + 20 + p * 6, zy = cy - 24 - p * 12, g = (fest ? 2.5f : 2) + p * (fest ? 3 : 2);
    if (zy - g < 2 || zx + g > 64) continue;
    d.setDrawColor(0);                      // Rand, damit man sie auch vor dem Helm sieht
    d.drawBox(rund(zx - g) - 1, rund(zy - g) - 1, rund(2 * g) + 3, rund(2 * g) + 3);
    d.setDrawColor(1);
    linie(d, zx - g, zy - g, zx + g, zy - g);
    linie(d, zx + g, zy - g, zx - g, zy + g);
    linie(d, zx - g, zy + g, zx + g, zy + g);
  }
}

}  // namespace intern
}  // namespace FlitziGesicht
