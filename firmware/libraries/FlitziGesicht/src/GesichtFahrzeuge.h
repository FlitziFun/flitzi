// Zeichnet ihn unterwegs: Schlitten, Rad, Ski, Pferd, Boot und alle anderen, dazu den Boden, der vorbeizieht.
// Gehört zu FlitziGesicht.h. Dort steht, wie man es benutzt.
#pragma once
#include "GesichtKoerper.h"

namespace FlitziGesicht {
namespace intern {

// ---------------------------------------------------------------- Flitzi fährt: Schlitten, Downhill, Pumptrack, Seifenkiste, Einrad, Ski, zu Fuß, Inliner
// Gerechnet wird im ganz herausgezoomten Bild (x 0 … 65, y 0 … 63), die Kamera rückt es zurecht.
struct Kamera {
  float u, yb;
  float X(float x) const { return 32 + (x - 32) * u; }
  float Y(float y) const { return yb + (y - 31) * u; }
};
// Wo steht das Fahrzeug? Hinterer und vorderer Auflagepunkt, Richtung (e) und nach oben (n), Rumpf
struct Lage {
  float rx, ry, fx, fy, ex, ey, nx, ny, tx, ty;
  float X(float a, float b) const { return rx + ex * a + nx * b; }
  float Y(float a, float b) const { return ry + ey * a + ny * b; }
};

// Der Boden zieht von rechts nach links vorbei
static float bodenY(float x) {
  float w = x + strecke;
  switch (pose) {
    case PUMPTRACK: return 58.5f + 3.2f * sinf(w / 8.5f);                               // Wellen
    case DOWNHILL: return 57.5f + (x - 32) * 0.2f + 1.3f * sinf(w / 4) * sinf(w / 11);    // steil und holprig
    case SEIFENKISTE: return 57.5f + (x - 32) * 0.17f;                                 // glatte Straße bergab
    case EINRAD: case RENNEN: case INLINER: case REITEN: case EISLAUFEN: return 59;
    case TRAMPOLIN: return 63;
    case SEGELN: return 56.5f + 1.3f * sinf(w / 6) + 0.6f * sinf(w / 2.7f);                 // kleine Wellen
    case SKI: return 56 + (x - 32) * 0.18f + 0.5f * sinf(w / 7);                        // Piste
    case ABENTEUER: return 58 + 1.8f * sinf(w / 10);                                   // Hügel
    case RCAUTO: return 58.5f + 0.8f * sinf(w / 5) * sinf(w / 13);                     // Hof mit kleinen Hubbeln
    case SCHNEESCHUH: return 58 - (x - 32) * 0.08f + 1.2f * sinf(w / 9);                 // verschneiter Hang
    case WANDERN: return 57.5f - (x - 32) * 0.12f + 0.8f * sinf(w / 7);                 // bergauf
    default: return 57 + (x - 32) * 0.13f + 0.5f * sinf(w / 6);                         // Rodelbahn
  }
}

// So weit sind die Beine beim Gehen, Laufen und Skaten
static float schritt() { return strecke / (pose == WANDERN || pose == SCHNEESCHUH || pose == ABENTEUER ? 6.5f : (pose == RENNEN ? 3.2f : 9)); }

// Trampolin: Wie hoch ist er gerade? Nach der Landung drückt er kurz das Tuch hinunter (unter 0), dann fliegt er (bis 1).
static float hopser() {
  uint32_t seit = letzte - huepfAb;
  if (huepfAb && seit < 3000 && seit > (uint32_t)huepfTakt * 5 / 4) return 0;             // der nächste Sprung bleibt aus: Er steht und wartet
  float p = huepfAb && seit < 3000 ? fminf(1, seit / (float)huepfTakt) : (letzte % 950) / 950.0f;
  if (p < 0.24f) return -0.35f * sinf(p / 0.24f * 3.1416f);
  p = (p - 0.24f) / 0.76f;
  return 4 * p * (1 - p);
}

static Lage lage() {
  Lage l;
  if (pose == TRAMPOLIN) {
    float h = hopser();
    l.rx = 6; l.fx = 58; l.ry = l.fy = 53;
    l.ex = 1; l.ey = 0; l.nx = 0; l.ny = -1; l.tx = 32; l.ty = 36 - h * (h > 0 ? 9 : 11);
    return l;
  }
  if (pose == REITEN) {   // sitzt im Sattel und geht mit dem Pferd auf und ab
    l.rx = 14; l.fx = 46;
    l.ry = l.fy = 40 - (gangart == 1 ? 0.7f * sinf(schritt() * 2) : (gangart == 3 ? 2.5f * sinf(schritt()) : 1.5f * sinf(schritt() * 2)));
    l.ex = 1; l.ey = 0; l.nx = 0; l.ny = -1; l.tx = 25; l.ty = l.ry - 11;
    return l;
  }
  if (pose == SEGELN) {   // sitzt in der Jolle, die Wellen heben sie
    l.rx = 8; l.fx = 58; l.ry = l.fy = 46 + 0.8f * (bodenY(30) - 56.5f);
    l.ex = 1; l.ey = 0; l.nx = 0; l.ny = -1; l.tx = 22; l.ty = l.ry - 10;
    return l;
  }
  if (pose > EINRAD && pose != RCAUTO) {   // steht auf eigenen Füßen
    l.rx = 20; l.fx = 44; l.ry = bodenY(20); l.fy = bodenY(44);
    float dy = l.fy - l.ry, len = sqrtf(576 + dy * dy);
    l.ex = 24 / len; l.ey = dy / len; l.nx = l.ey; l.ny = -l.ex;
    float hoch = pose == SKI ? 23 : (pose == INLINER || pose == EISLAUFEN ? 26.5f : 27);                    // auf Skiern geht er in die Knie
    l.tx = 32 + (pose == INLINER || pose == EISLAUFEN ? 1.5f * sinf(schritt()) : (pose == RENNEN ? 1.5f : 0));
    l.ty = bodenY(32) - hoch - (pose == RENNEN ? 1.8f : 0.8f) * fabsf(sinf(schritt())) * (pose == RENNEN || pose == WANDERN || pose == SCHNEESCHUH || pose == ABENTEUER);
    return l;
  }
  if (pose == EINRAD) {   // Nabe unter dem Sattel, oben wackelt er um sein Gleichgewicht
    float w = letzte / 1000.0f;
    l.rx = l.fx = 32; l.ry = l.fy = bodenY(32) - 8;
    l.ex = 1; l.ey = 0; l.nx = 0; l.ny = -1;
    l.tx = 32 + 2.2f * sinf(w * 2.6f) + 0.8f * sinf(w * 5.9f); l.ty = l.ry - 21;
    return l;
  }
  bool rc = pose == RCAUTO, kiste = pose == SEIFENKISTE || rc, rad = pose != RODELN && !kiste;
  float xr = rad || kiste ? 14 : 12, xf = rad || kiste ? 48 : 44;
  float hoch = rad ? 6.5f : (rc ? 6 : kiste ? 4.5f : 0);   // Radachsen liegen über dem Boden
  l.rx = xr; l.ry = bodenY(xr) - hoch; l.fx = xf; l.fy = bodenY(xf) - hoch;
  float dx = xf - xr, dy = l.fy - l.ry, len = sqrtf(dx * dx + dy * dy);
  l.ex = dx / len; l.ey = dy / len; l.nx = l.ey; l.ny = -l.ex;
  if (rad) {   // steht auf den Pedalen; geht es die Welle hoch, geht er in die Knie
    l.tx = l.X(13, 1) + 1;
    l.ty = l.Y(13, 1) - 21 + (pose == PUMPTRACK ? klemm((l.ry - l.fy) * 0.3f, -2, 3) : 0);
  } else if (rc) {      // sitzt oben auf dem Dach
    l.tx = l.X(13, 8); l.ty = l.Y(13, 8) - 9;
  } else if (kiste) {   // sitzt in der Kiste, nur der Oberkörper schaut heraus
    l.tx = l.X(12, 8); l.ty = l.Y(12, 8) - 8;
  } else {     // sitzt auf dem Schlitten
    l.tx = l.X(10, 7); l.ty = l.Y(10, 7) - 11;
  }
  return l;
}

template <class D> static void fahrt(D& d, uint32_t ms, const Kamera& K, const Lage& l) {
  float t = ms / 1000.0f, u = K.u;
  auto L = [&](float a0, float b0, float a1, float b1) {   // Linie am Fahrzeug
    linie(d, K.X(l.X(a0, b0)), K.Y(l.Y(a0, b0)), K.X(l.X(a1, b1)), K.Y(l.Y(a1, b1)));
  };
  auto B = [&](float x0, float y0, float x1, float y1) { linie(d, K.X(x0), K.Y(y0), K.X(x1), K.Y(y1)); };   // Linie im Bild

  if (pose == TRAMPOLIN) {
    float tx = K.X(l.tx), ty = K.Y(l.ty);
    float h = hopser(), oben = klemm(h, 0, 1), tief = h < 0 ? -h * 14 : 0;                  // tief: So weit hängt das Tuch durch
    B(2, 53, 62, 53); B(2, 54, 5, 54); B(59, 54, 62, 54);                                    // Rahmen
    d.setDrawColor(0); B(10, 53, 54, 53); d.setDrawColor(1);
    for (int k = 0; k < 2; k++) for (int i = 0; i < 8; i++) {                                 // Tuch
      auto y = [&](float x) { float a = (x - 32) / 25; return 53 + tief * (1 - a * a) + k; };
      B(8 + i * 6, y(8 + i * 6), 14 + i * 6, y(14 + i * 6));
    }
    for (int s = -1; s <= 1; s += 2) { B(32 + s * 25, 54, 32 + s * 28, 62); B(32 + s * 28, 62, 32 + s * 22, 62); B(32 + s * 29, 53, 32 + s * 29, 44); }   // Beine, Netzstangen
    for (int s = -1; s <= 1; s += 2) {
      float hx = tx + s * 4 * u, hy = ty + 11 * u, fx = tx + s * (5 + 3 * oben) * u, fy = K.Y(l.ty + 17 - 3 * oben + (h < 0 ? tief * 0.05f : 0));
      if (h <= 0) fy = K.Y(50 + tief);
      float kx = (hx + fx) / 2 + s * (2 + 2 * oben) * u, ky = (hy + fy) / 2;
      dick(d, hx, hy, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.drawBox(rund(fx - (s > 0 ? 1.5f : 3.5f) * u), rund(fy), rund(5 * u), rund(2.5f * u));
    }
    rumpf(d, t, tx, ty, u);
    for (int s = -1; s <= 1; s += 2) {                                                        // oben reißt er die Arme hoch
      float sx = tx + s * 7 * u, sy = ty + 2 * u, ex = tx + s * 12 * u, ey = ty + (4 - 5 * oben) * u, hx = tx + s * (15 + oben) * u, hy = ty + (8 - 17 * oben) * u;
      dick(d, sx, sy, ex, ey, u); dick(d, ex, ey, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    }
    if (oben > 0.75f) for (int s = -1; s <= 1; s += 2) { B(32 + s * 12, 47, 32 + s * 12, 50); B(32 + s * 16, 45, 32 + s * 16, 49); }   // Schwung
    return;
  }

  // Boden
  for (int bx = -9; bx < 72; bx += 3) B(bx, bodenY(bx), bx + 3, bodenY(bx + 3));

  float tx = K.X(l.tx), ty = K.Y(l.ty);
  if (pose == RODELN) {
    // Schnee: Flocken ziehen vorbei, hinter den Kufen stiebt es
    for (int i = 0; i < 6; i++) {
      float fx = 66 - fmodf(strecke * (0.5f + i * 0.07f) + i * 23, 70), fy = fmodf(i * 17 + t * 9, 50);
      d.drawPixel(rund(fx), rund(fy));
    }
    for (int i = 0; i < 5; i++) {
      float p = fmodf(t * 3 + i * 0.2f, 1);
      d.drawPixel(rund(K.X(l.X(-2 - p * 9, 0.5f + p * (2 + i)))), rund(K.Y(l.Y(-2 - p * 9, 0.5f + p * (2 + i)))));
    }
    // Schlitten: Kufen mit Horn, Streben, Sitzbrett
    L(-5, 0, 30, 0); L(30, 0, 34, 2); L(34, 2, 35, 6); L(35, 6, 32, 8);
    L(-2, 7, 32, 7); L(-2, 8, 32, 8);
    L(2, 0, 2, 7); L(24, 0, 24, 7);
    // ein Bein nach vorne, Fuß ans Horn
    float fx = K.X(l.X(28, 9)), fy = K.Y(l.Y(28, 9));
    float kx = tx + 12 * u, ky = ty + 6 * u;
    dick(d, tx + 5 * u, ty + 9 * u, kx, ky, u); dick(d, kx, ky, fx, fy, u);
    d.drawBox(rund(fx - 1 * u), rund(fy - 3 * u), rund(3 * u), rund(4 * u));
    // Schal flattert nach hinten
    float sx = tx - 3 * u, sy = ty - 1.5f * u;
    for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++)
      linie(d, sx - i * 3 * u, sy + k * 2 * u + sinf(t * 14 + i * 1.3f + k) * (i * 0.6f) * u,
               sx - (i + 1) * 3 * u, sy + k * 2 * u + sinf(t * 14 + (i + 1) * 1.3f + k) * ((i + 1) * 0.6f) * u);
    rumpf(d, t, tx, ty, u);
    // Arme: beide Hände an der Leine
    float hx = tx + 11 * u, hy = ty + (3 + sinf(t * 9) * 0.6f) * u;
    dick(d, tx + 6 * u, ty + 2 * u, tx + 9 * u, ty + 5 * u, u);
    dick(d, tx + 9 * u, ty + 5 * u, hx, hy, u);
    linie(d, hx, hy, K.X(l.X(35, 6)), K.Y(l.Y(35, 6)));
    d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    return;
  }

  if (pose == SEIFENKISTE) {
    // Bordstein: Striche ziehen unter der Straße vorbei
    for (float bx = -12 - fmodf(strecke, 12); bx < 66; bx += 12) B(bx, bodenY(bx) + 4, bx + 5, bodenY(bx + 5) + 4);
    // kleine Räder mit Speichen; die Kiste verdeckt sie oben
    float w = strecke / 4.5f;
    for (int i = 0; i < 2; i++) {
      float ax = K.X(i ? l.fx : l.rx), ay = K.Y(i ? l.fy : l.ry), r = 4.5f * u;
      if (ax - r >= 0) d.drawCircle(rund(ax), rund(ay), rund(r));
      else for (int k = 0; k < 16; k++)
        linie(d, ax + cosf(k * 0.3927f) * r, ay + sinf(k * 0.3927f) * r, ax + cosf((k + 1) * 0.3927f) * r, ay + sinf((k + 1) * 0.3927f) * r);
      for (int k = 0; k < 2; k++) {
        float c = cosf(w + k * 1.5708f) * (r - 1), sn = sinf(w + k * 1.5708f) * (r - 1);
        linie(d, ax - c, ay - sn, ax + c, ay + sn);
      }
    }
    // Fähnchen hinten an der Stange
    L(-3, 8, -4, 20);
    for (int k = 0; k < 2; k++) for (int i = 0; i < 3; i++)
      L(-4 - i * 2.5f, 20 - k * 3 + sinf(t * 12 + i * 1.2f) * i * 0.5f, -4 - (i + 1) * 2.5f, 20 - k * 3 + sinf(t * 12 + (i + 1) * 1.2f) * (i + 1) * 0.5f);
    rumpf(d, t, tx, ty, u);
    // Kiste: innen schwarz, damit sie Rumpf und Räder vorne verdeckt
    auto P = [&](float a, float b, int& x, int& y) { x = rund(K.X(l.X(a, b))); y = rund(K.Y(l.Y(a, b))); };
    int x0, y0, x1, y1, x2, y2, x3, y3, x4, y4;
    P(-5, 1, x0, y0); P(-5, 8, x1, y1); P(20, 8, x2, y2); P(38, 3.5f, x3, y3); P(38, 1, x4, y4);
    d.setDrawColor(0);
    d.drawTriangle(x0, y0, x1, y1, x2, y2); d.drawTriangle(x0, y0, x2, y2, x4, y4); d.drawTriangle(x2, y2, x3, y3, x4, y4);
    d.setDrawColor(1);
    L(-5, 1, -5, 8); L(-5, 8, 20, 8); L(20, 8, 38, 3.5f); L(38, 3.5f, 38, 1); L(38, 1, -5, 1);
    float nx = K.X(l.X(8, 4.5f)), ny = K.Y(l.Y(8, 4.5f));          // Startnummer an der Seite
    d.drawCircle(rund(nx), rund(ny), rund(2.2f * u));
    // Lenkrad an der Lenksäule, beide Hände dran
    L(24, 7, 20.5f, 11.5f); L(19, 10, 22, 13);
    float gx = K.X(l.X(20.5f, 11.5f)), gy = K.Y(l.Y(20.5f, 11.5f));
    for (int seite = -1; seite <= 1; seite += 2) {
      float sx = tx + (seite > 0 ? 6 : -1) * u, sy = ty + 3 * u;
      float ex = (sx + gx) / 2, ey = (sy + gy) / 2 + 1.5f * u;
      dick(d, sx, sy, ex, ey, u); dick(d, ex, ey, gx, gy, u);
    }
    d.drawDisc(rund(gx), rund(gy), rund(1.6f * u));
    return;
  }

  if (pose == RCAUTO) {
    for (float bx = -10 - fmodf(strecke, 10); bx < 66; bx += 10) B(bx, 62, bx + 4, 62);   // Hof
    for (int i = 0; i < 4; i++) {   // Steinchen fliegen nach hinten
      float p = fmodf(t * 4 + i * 0.25f, 1);
      d.drawPixel(rund(K.X(l.rx - 6 - p * 9)), rund(K.Y(l.ry + 6 - p * (3 + i * 1.5f))));
    }
    // Antenne hinten, sie federt nach, oben ein Fähnchen
    float wedel = 3 * sinf(t * 9), ax = -6 - 3 - wedel, ay = 30;
    L(-4, 6, -6 - wedel * 0.3f, 18); L(-6 - wedel * 0.3f, 18, ax, ay);
    L(ax, ay, ax - 7, ay - 2 + sinf(t * 13)); L(ax - 7, ay - 2 + sinf(t * 13), ax, ay - 5);
    // Beine baumeln vorne über die Haube
    for (int k = 0; k < 2; k++) {
      float kx = tx + (9 + k * 3) * u, ky = ty + (8 - k) * u, fx = kx + 6 * u, fy = ky + (3 + sinf(t * 8 + k * 3)) * u;
      dick(d, tx + 3 * u, ty + 9 * u, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.drawBox(rund(fx - 1 * u), rund(fy - 2 * u), rund(3 * u), rund(5 * u));
    }
    rumpf(d, t, tx, ty, u);
    // flache Karosserie mit Heckflügel, innen schwarz
    auto P = [&](float a, float b, int& x, int& y) { x = rund(K.X(l.X(a, b))); y = rund(K.Y(l.Y(a, b))); };
    int x0, y0, x1, y1, x2, y2, x3, y3;
    P(-6, 0, x0, y0); P(-6, 8, x1, y1); P(22, 8, x2, y2); P(41, 1, x3, y3);
    d.setDrawColor(0); d.drawTriangle(x0, y0, x1, y1, x2, y2); d.drawTriangle(x0, y0, x2, y2, x3, y3); d.setDrawColor(1);
    L(-6, 0, -6, 8); L(-6, 8, 22, 8); L(22, 8, 41, 1); L(41, 1, -6, 0); L(41, 1, 41, 4);
    L(-10, 12, -1, 12); L(-10, 13, -1, 13); L(-5, 8, -5, 12);
    linie(d, K.X(l.X(4, 4)), K.Y(l.Y(4, 4)), K.X(l.X(20, 4)), K.Y(l.Y(20, 4)));
    // dicke Reifen mit Stollen, sie stehen vor der Karosserie
    float w = strecke / 6;
    for (int i = 0; i < 2; i++) {
      float cx = K.X(i ? l.fx : l.rx), cy = K.Y(i ? l.fy : l.ry), r = 6 * u;
      if (cx - r - 1 < 0) continue;
      d.drawDisc(rund(cx), rund(cy), rund(r));
      d.setDrawColor(0); d.drawDisc(rund(cx), rund(cy), rund(3 * u)); d.setDrawColor(1);
      linie(d, cx - cosf(w) * 3 * u, cy - sinf(w) * 3 * u, cx + cosf(w) * 3 * u, cy + sinf(w) * 3 * u);
      for (int k = 0; k < 6; k++) { float c = cosf(w + k * 1.0472f), sn = sinf(w + k * 1.0472f); linie(d, cx + c * r, cy + sn * r, cx + c * (r + 1.2f * u), cy + sn * (r + 1.2f * u)); }
    }
    // Arme in die Luft, juhu!
    for (int seite = -1; seite <= 1; seite += 2) {
      float wink = 2 * sinf(t * 10 + seite), sx = tx + (seite > 0 ? 6 : -6) * u, ex = tx + seite * 13 * u, ey = ty - 1 * u;
      float hx = tx + seite * (16 + wink * 0.5f) * u, hy = ty - (10 + wink) * u;
      dick(d, sx, ty + 2 * u, ex, ey, u); dick(d, ex, ey, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    }
    return;
  }

  if (pose == REITEN) {
    for (float bx = 70 - fmodf(strecke, 23); bx > -4; bx -= 23) { B(bx, 59, bx - 2, 56); B(bx + 2, 59, bx + 2, 55); B(bx + 4, 59, bx + 6, 56); }   // Gras
    float ph = schritt(), h = l.ry, nick = 1.2f * sinf(ph * 2 + 1);                  // h: Höhe vom Pferderücken
    auto X = [&](float a) { return rund(K.X(a)); };
    auto Y = [&](float b) { return rund(K.Y(b)); };
    // Beine: immer zwei über Kreuz zugleich, wie im Trab
    for (int k = 0; k < 4; k++) {
      bool vorn = k > 1;
      static const float FOLGE[4][4] = {{0, 0.5f, 0.5f, 0}, {0, 0.5f, 0.25f, 0.75f}, {0, 0.5f, 0.5f, 0}, {0, 0.15f, 0.55f, 0.7f}};   // wann jedes Bein dran ist: Schritt vier Takte, Trab zwei, Galopp erst hinten, dann vorn
      float p = ph + 6.2832f * FOLGE[gangart][k], hx = (vorn ? 40 : 14) + (k & 1) * 4;
      float fx = hx + (gangart == 3 ? 8 : 5) * cosf(p), fy = 57.5f - 4 * klemm(-sinf(p), 0, 1), kx = (hx + fx) / 2 + (vorn ? 2 : -1.5f), ky = (h + 9 + fy) / 2;
      dick(d, K.X(hx), K.Y(h + 8), K.X(kx), K.Y(ky), 1.3f * u); dick(d, K.X(kx), K.Y(ky), K.X(fx), K.Y(fy), u);
      d.drawBox(X(fx - 1), Y(fy - 0.5f), rund(3.5f * u), rund(2 * u));
    }
    // Schweif weht nach hinten
    for (int k = 0; k < 3; k++) { float w = sinf(t * 7 + k * 0.5f); B(10, h + 2 + k, 5, h + 2 + k + w); B(5, h + 2 + k + w, 1, h + 8 + k * 1.5f + 2 * w); }
    // Rumpf, Hals und Kopf: ein Schimmel
    d.drawDisc(X(15), Y(h + 5), rund(5.5f * u)); d.drawDisc(X(42), Y(h + 5), rund(5.5f * u));
    d.drawBox(X(15), Y(h), rund(28 * u), rund(10 * u));
    d.drawTriangle(X(36), Y(h + 1), X(48), Y(h + 7), X(57), Y(h - 11 + nick)); d.drawTriangle(X(36), Y(h + 1), X(57), Y(h - 11 + nick), X(49), Y(h - 13 + nick));
    d.drawTriangle(X(49), Y(h - 14 + nick), X(52), Y(h - 5 + nick), X(63), Y(h - 5 + nick)); d.drawTriangle(X(49), Y(h - 14 + nick), X(64), Y(h - 9 + nick), X(63), Y(h - 5 + nick));
    d.drawTriangle(X(49), Y(h - 12 + nick), X(53), Y(h - 13 + nick), X(51), Y(h - 18 + nick));                                                   // Ohr
    for (int k = 0; k < 4; k++) B(47 - k * 3.2f, h - 12 + k * 3.3f + nick, 43 - k * 3.2f, h - 11 + k * 3.3f + sinf(t * 9 + k));                    // Mähne
    d.setDrawColor(0);
    d.drawBox(X(54), Y(h - 10 + nick), rund(1.6f * u), rund(1.6f * u)); d.drawPixel(X(62), Y(h - 7 + nick));                                    // Auge, Nüster
    B(57, h - 11 + nick, 56, h - 5 + nick);                                                                                                  // Halfter
    // Sattel und Bein mit Stiefel heben sich dunkel ab
    B(18, h + 1, 32, h + 1); B(18, h + 2, 32, h + 2);
    float kx = K.X(31), ky = K.Y(h + 4), fx = K.X(28), fy = K.Y(h + 10);
    dick(d, K.X(27), K.Y(h + 1), kx, ky, 2.6f * u); dick(d, kx, ky, fx, fy, 2.6f * u);
    d.drawBox(rund(fx - 2 * u), rund(fy - 1 * u), rund(8 * u), rund(5 * u));
    d.setDrawColor(1);
    d.drawBox(rund(fx - 1 * u), rund(fy), rund(6 * u), rund(3 * u));
    rumpf(d, t, tx, ty, u);
    // beide Hände an den Zügeln
    float gx = K.X(37), gy = K.Y(h - 5 + nick * 0.5f);
    dick(d, tx + 7 * u, ty + 3 * u, tx + 9 * u, ty + 7 * u, u); dick(d, tx + 9 * u, ty + 7 * u, gx, gy, u);
    d.setDrawColor(0); linie(d, gx, gy, K.X(56), K.Y(h - 6 + nick)); d.setDrawColor(1);
    d.drawDisc(rund(gx), rund(gy), rund(1.6f * u));
    return;
  }

  if (pose == SEGELN) {
    float h = l.ry;
    B(43, h, 43, 3); B(44, h, 44, 3);                                                 // Mast
    float bauch = 1.5f * sinf(t * 1.7f);                                              // das Segel zieht
    d.drawTriangle(rund(K.X(46)), rund(K.Y(5)), rund(K.X(46)), rund(K.Y(37)), rund(K.X(62 + bauch * 0.5f)), rund(K.Y(37)));
    d.setDrawColor(0); B(46, 16, 52, 16); B(46, 26, 57, 26); d.setDrawColor(1);
    d.drawTriangle(rund(K.X(43)), rund(K.Y(1)), rund(K.X(43)), rund(K.Y(6)), rund(K.X(36)), rund(K.Y(3 + sinf(t * 8))));   // Wimpel
    rumpf(d, t, tx, ty, u);
    // Rumpf der Jolle, davor die Wellen
    d.setDrawColor(1);
    for (int k = 0; k < rund(11 * u); k++) { float b = k / u; linie(d, K.X(5 + b * 0.35f), K.Y(h) + k, K.X(62 - b * 0.9f), K.Y(h) + k); }
    d.setDrawColor(0); B(8, h + 3, 57, h + 3);
    for (int bx = -3; bx < 72; bx += 2) { float y = bodenY(bx); for (int k = 0; k < 9; k++) linie(d, K.X(bx), K.Y(y) + k, K.X(bx + 2), K.Y(bodenY(bx + 2)) + k); }
    d.setDrawColor(1);
    for (int bx = -3; bx < 72; bx += 3) B(bx, bodenY(bx), bx + 3, bodenY(bx + 3));
    for (float bx = 74 - fmodf(strecke, 19); bx > -8; bx -= 19) B(bx, 61, bx + 6, 61);
    // eine Hand an der Pinne, eine an der Schot
    float px = K.X(7), py = K.Y(h - 4), sx = K.X(38), sy = K.Y(h - 8 + bauch * 0.4f);
    dick(d, tx - 7 * u, ty + 3 * u, tx - 10 * u, ty + 6 * u, u); dick(d, tx - 10 * u, ty + 6 * u, px, py, u);
    linie(d, px, py, K.X(3), K.Y(h + 1)); d.drawDisc(rund(px), rund(py), rund(1.6f * u));
    dick(d, tx + 7 * u, ty + 3 * u, tx + 10 * u, ty + 5 * u, u); dick(d, tx + 10 * u, ty + 5 * u, sx, sy, u);
    linie(d, sx, sy, K.X(46), K.Y(37)); d.drawDisc(rund(sx), rund(sy), rund(1.6f * u));
    return;
  }

  if (pose == EINRAD) {
    // Pflaster: Fugen ziehen vorbei
    for (float bx = -9 - fmodf(strecke, 9); bx < 66; bx += 9) B(bx, 60, bx - 2, 63);
    float ax = K.X(l.rx), ay = K.Y(l.ry), r = 8 * u, w = strecke / 8, sx = tx, sy = ty + 12.5f * u;
    d.drawCircle(rund(ax), rund(ay), rund(r)); d.drawCircle(rund(ax), rund(ay), rund(r) - 1);
    for (int k = 0; k < 2; k++) {
      float c = cosf(w + k * 1.5708f) * (r - 1), sn = sinf(w + k * 1.5708f) * (r - 1);
      linie(d, ax - c, ay - sn, ax + c, ay + sn);
    }
    linie(d, sx, sy, ax, ay); linie(d, sx + 1, sy, ax + 1, ay);                       // Gabel
    for (int k = 0; k < 2; k++) linie(d, sx - 4 * u, sy - k, sx + 5 * u, sy - k);      // Sattel
    // Beine treten: die Füße kreisen mit den Pedalen um die Nabe
    for (int seite = -1; seite <= 1; seite += 2) {
      float ph = w + (seite > 0 ? 0 : 3.1416f);
      float hx = tx + seite * 4 * u, hy = ty + 11 * u;
      float fx = ax + (seite * 3 + cosf(ph) * 4) * u, fy = ay + sinf(ph) * 4 * u;
      float kx = (hx + fx) / 2 + seite * 4 * u, ky = (hy + fy) / 2 - 1 * u;
      dick(d, hx, hy, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.setDrawColor(0); d.drawBox(rund(fx - 3 * u), rund(fy - 1 * u), rund(6 * u), rund(4 * u)); d.setDrawColor(1);
      d.drawBox(rund(fx - 2 * u), rund(fy), rund(5 * u), rund(2 * u));
    }
    rumpf(d, t, tx, ty, u);
    // Arme weit ausgestreckt: kippt er nach rechts, geht der rechte Arm hoch
    float kipp = klemm((l.tx - 32) * 1.6f, -5, 5);
    for (int seite = -1; seite <= 1; seite += 2) {
      float ex = tx + seite * 12 * u, ey = ty + (3 - seite * kipp * 0.4f) * u;
      float hx = tx + seite * 19 * u, hy = ty + (1 - seite * kipp) * u;
      dick(d, tx + seite * 7 * u, ty + 2 * u, ex, ey, u); dick(d, ex, ey, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    }
    return;
  }

  if (pose == SKI) {
    for (int i = 0; i < 6; i++) {   // Schneeflocken
      float fx = 66 - fmodf(strecke * (0.5f + i * 0.07f) + i * 23, 70), fy = fmodf(i * 17 + t * 9, 48);
      d.drawPixel(rund(fx), rund(fy));
    }
    for (int i = 0; i < 6; i++) {   // hinten stiebt es
      float p = fmodf(t * 3 + i * 0.17f, 1);
      d.drawPixel(rund(K.X(l.X(-6 - p * 11, 1 + p * (2 + i)))), rund(K.Y(l.Y(-6 - p * 11, 1 + p * (2 + i)))));
    }
    // zwei Ski, der hintere etwas versetzt, vorne hochgebogen
    L(-5, 0.5f, 29, 0.5f); L(-5, 1.5f, 29, 1.5f); L(29, 1, 33, 4);
    L(0, 4, 32, 4); L(32, 4, 36, 7);
    for (int seite = -1; seite <= 1; seite += 2) {   // gebeugte Knie
      float hx = tx + seite * 3 * u, hy = ty + 11 * u;
      float fx = K.X(l.X(12 + seite * 2, seite > 0 ? 5 : 2.5f)), fy = K.Y(l.Y(12 + seite * 2, seite > 0 ? 5 : 2.5f));
      float kx = (hx + fx) / 2 + 5 * u, ky = (hy + fy) / 2;
      dick(d, hx, hy, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.drawBox(rund(fx - 2 * u), rund(fy - 1 * u), rund(6 * u), rund(2 * u));
    }
    rumpf(d, t, tx, ty, u);
    for (int seite = -1; seite <= 1; seite += 2) {   // Stöcke zeigen nach hinten
      float hx = tx + (seite > 0 ? 13 : -11) * u, hy = ty + (7 + sinf(t * 5 + seite) * 0.8f) * u;
      dick(d, tx + seite * 7 * u, ty + 2 * u, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
      linie(d, hx + 1 * u, hy - 2 * u, hx - 15 * u, hy + 8 * u);
      linie(d, hx - 13 * u, hy + 4.5f * u, hx - 11 * u, hy + 8.5f * u);               // Teller
    }
    return;
  }

  if (pose == WANDERN || pose == RENNEN || pose == INLINER || pose == ABENTEUER || pose == SCHNEESCHUH || pose == EISLAUFEN) {
    float ph = schritt();
    if (pose == SCHNEESCHUH || pose == EISLAUFEN) for (int i = 0; i < 7; i++) {   // es schneit
      float fx = 66 - fmodf(strecke * (0.3f + i * 0.05f) + i * 23, 70), fy = fmodf(i * 17 + t * 7, 52);
      d.drawPixel(rund(fx), rund(fy));
    }
    if (pose == EISLAUFEN) {        // Kratzer im Eis ziehen vorbei, hinter der Kufe spritzt es
      for (float bx = -14 - fmodf(strecke, 28); bx < 66; bx += 28) { B(bx, 62, bx + 9, 61); B(bx + 14, 60.5f, bx + 18, 60.5f); }
      for (int i = 0; i < 4; i++) { float p = fmodf(t * 3 + i * 0.25f, 1); d.drawPixel(rund(K.X(20 - p * 12)), rund(K.Y(58 - p * (2 + i * 2)))); }
    } else if (pose == WANDERN || pose == SCHNEESCHUH) {          // Tannen ziehen vorbei
      float bx = 72 - fmodf(strecke * 0.5f, 84), by = bodenY(bx);
      B(bx, by, bx, by - 3); B(bx - 5, by - 3, bx + 5, by - 3); B(bx - 5, by - 3, bx, by - 13); B(bx + 5, by - 3, bx, by - 13);
    } else if (pose == ABENTEUER) {   // Wegweiser zeigen in alle Richtungen
      float bx = 74 - fmodf(strecke * 0.5f, 88), by = bodenY(bx);
      B(bx, by, bx, by - 17);
      for (int k = 0; k < 2; k++) {
        float r = k ? -1 : 1, y = by - 15 + k * 6;
        B(bx - 5 * r, y, bx + 5 * r, y); B(bx - 5 * r, y + 4, bx + 5 * r, y + 4); B(bx - 5 * r, y, bx - 5 * r, y + 4); B(bx + 5 * r, y, bx + 8 * r, y + 2); B(bx + 5 * r, y + 4, bx + 8 * r, y + 2);
      }
    } else for (float bx = -12 - fmodf(strecke, 12); bx < 66; bx += 12) B(bx, 62, bx + 6, 62);   // Weg
    if (pose != WANDERN && pose != SCHNEESCHUH && pose != ABENTEUER) for (int i = 0; i < 3; i++) {                                 // Fahrtwind
      float ly = ty - 14 * u + i * 9 * u;
      linie(d, 1, ly, 1 + (6 + 4 * sinf(t * 13 + i * 2)) * u, ly);
    }
    for (int seite = -1; seite <= 1; seite += 2) {
      float p = ph + (seite > 0 ? 3.1416f : 0), hx = tx + seite * 1.5f * u, hy = ty + 11 * u, fx, fy, knie;
      if (pose == INLINER || pose == EISLAUFEN) {   // ein Bein rollt, das andere stößt nach hinten ab
        float ab = klemm(sinf(p), 0, 1);
        fx = tx + (seite * 2.5f - 11 * ab) * u; fy = K.Y(55.5f - 4.5f * ab * ab); knie = 3 * u;
      } else {
        float weit = pose == RENNEN ? 7 : pose == SCHNEESCHUH ? 6.5f : 5, hoch = klemm(-sinf(p), 0, 1);
        fx = tx + (cosf(p) * weit - 1) * u;
        fy = K.Y(bodenY(32 + cosf(p) * weit) - (pose == SCHNEESCHUH ? 7 : 3)) - hoch * (pose == RENNEN ? 6 : pose == SCHNEESCHUH ? 5 : 3) * u;
        knie = (1 + 3 * hoch) * u;
      }
      float kx = (hx + fx) / 2 + knie, ky = (hy + fy) / 2;
      dick(d, hx, hy, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.drawBox(rund(fx - 1.5f * u), rund(fy), rund(6 * u), rund(pose == INLINER || pose == EISLAUFEN ? 2 * u : 3 * u));
      if (pose == INLINER) for (int k = 0; k < 3; k++) d.drawBox(rund(fx + (k * 2.5f - 1.5f) * u), rund(fy + 2.5f * u), rund(1.4f * u), rund(1.4f * u));   // Rollen
      if (pose == EISLAUFEN) {      // Kufe, vorne hochgebogen
        linie(d, fx - 3 * u, fy + 3.5f * u, fx + 5 * u, fy + 3.5f * u); linie(d, fx + 5 * u, fy + 3.5f * u, fx + 6.5f * u, fy + 2 * u);
        linie(d, fx, fy + 2 * u, fx, fy + 3.5f * u); linie(d, fx + 3 * u, fy + 2 * u, fx + 3 * u, fy + 3.5f * u);
      }
      if (pose == SCHNEESCHUH) {    // großer Schuh unter dem Fuß, hinten hängt er durch
        float hebt = klemm(-sinf(p), 0, 1) * 3 * u, y = fy + 3 * u;
        for (int k = 0; k < 2; k++) linie(d, fx - 7 * u, y + k + hebt, fx + 9 * u, y + k);     // Rahmen, vorne hochgebogen
        for (int k = 0; k < 2; k++) linie(d, fx + 9 * u, y + k, fx + 12 * u, y + k - 2.5f * u);
        linie(d, fx - 7 * u, y - 1 + hebt, fx - 7 * u, y + 2 + hebt);
      }
    }
    if (pose == WANDERN || pose == SCHNEESCHUH) {   // Rucksack mit Schlafrolle
      d.setDrawColor(0); d.drawBox(rund(tx - 14 * u), rund(ty), rund(8 * u), rund(10 * u)); d.setDrawColor(1);
      d.drawRFrame(rund(tx - 14 * u), rund(ty), rund(8 * u), rund(10 * u), rund(2 * u));
      linie(d, tx - 13 * u, ty + 5 * u, tx - 8 * u, ty + 5 * u);
      d.drawDisc(rund(tx - 11 * u), rund(ty - 1.5f * u), rund(2 * u));
    }
    rumpf(d, t, tx, ty, u);
    for (int seite = -1; seite <= 1; seite += 2) {
      float a = cosf(ph + (seite > 0 ? 0 : 3.1416f)), sx = tx + seite * 7 * u, sy = ty + 2 * u, ex, ey, hx, hy;
      if (pose == SCHNEESCHUH) {    // zwei Stöcke mit Teller, einer vorne, einer hinten
        hx = tx + (seite * 12 + 2 * a) * u; hy = ty + (5 - a) * u; ex = (sx + hx) / 2; ey = hy + 1 * u;
        float bx = hx + (a * 2 - 2) * u, by = K.Y(bodenY(32 + seite * 12));
        linie(d, hx + 1 * u, hy - 3 * u, bx, by); linie(d, bx - 2 * u, by - 3 * u, bx + 2 * u, by - 3 * u);
      } else if (pose == WANDERN && seite > 0) {   // Wanderstock, setzt bei jedem zweiten Schritt auf
        hx = tx + (13 + 2 * a) * u; hy = ty + 5 * u; ex = (sx + hx) / 2; ey = hy + 1 * u;
        linie(d, hx + 1 * u, hy - 4 * u, hx + a * 2 * u, K.Y(bodenY(45)));
      } else if (pose == WANDERN) {
        ex = sx - 2 * u; ey = ty + 5 * u; hx = tx - (4 - 2 * a) * u; hy = ty + 7 * u;     // Daumen am Rucksackgurt
      } else if (pose == ABENTEUER && seite > 0) {   // schwenkt seine Fahne
        float s = sinf(t * 3) * 2;
        hx = tx + (13 + s * 0.5f) * u; hy = ty - 1 * u; ex = tx + 11 * u; ey = ty + 4 * u;
        linie(d, hx, hy + 3 * u, hx + s * u, hy - 19 * u);
        for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++)
          linie(d, hx + (s + i * 2.5f) * u, hy - (19 - k * 7) * u + sinf(t * 10 + i * 1.2f) * i * 0.5f * u, hx + (s + (i + 1) * 2.5f) * u, hy - (19 - k * 7) * u + sinf(t * 10 + (i + 1) * 1.2f) * (i + 1) * 0.5f * u);
        linie(d, hx + (s + 10) * u, hy - 19 * u + sinf(t * 10 + 4.8f) * 2 * u, hx + (s + 10) * u, hy - 12 * u + sinf(t * 10 + 4.8f) * 2 * u);
      } else if (pose == INLINER || pose == EISLAUFEN) {
        ex = sx + (seite * 3 + a * 2) * u; ey = ty + 5 * u; hx = ex + (seite * 2 + a * 5) * u; hy = ty + (7 - a * 2) * u;
      } else {                      // angewinkelt, pumpen vor und zurück
        ex = tx + (seite * 9.5f - a) * u; ey = ty + 7 * u; hx = ex + (2.5f + 3 * a) * u; hy = ey - (2 + 2.5f * a) * u;
      }
      dick(d, sx, sy, ex, ey, u); dick(d, ex, ey, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    }
    return;
  }

  // Fahrrad: Räder mit Speichen, Rahmen, Lenker, Sattel
  float w = strecke / 6.5f;
  for (int i = 0; i < 2; i++) {
    float ax = K.X(i ? l.fx : l.rx), ay = K.Y(i ? l.fy : l.ry), r = 6.5f * u;
    if (ax - r >= 0) d.drawCircle(rund(ax), rund(ay), rund(r));
    else for (int k = 0; k < 16; k++)   // Rad schaut links aus dem Bild: als Vieleck, das linie() abschneidet
      linie(d, ax + cosf(k * 0.3927f) * r, ay + sinf(k * 0.3927f) * r, ax + cosf((k + 1) * 0.3927f) * r, ay + sinf((k + 1) * 0.3927f) * r);
    for (int k = 0; k < 2; k++) {
      float c = cosf(w + k * 1.5708f) * (r - 1), sn = sinf(w + k * 1.5708f) * (r - 1);
      linie(d, ax - c, ay - sn, ax + c, ay + sn);
    }
  }
  L(0, 0, 13, 1); L(13, 1, 9, 8); L(9, 8, 26, 8); L(13, 1, 27, 5); L(0, 0, 9, 8);   // Rahmen
  L(26, 8, 34, 0);                                                                  // Gabel
  L(26, 8, 25, 11); L(23, 11, 27, 11);                                              // Vorbau und Lenker
  L(6, 9, 11, 9);                                                                   // Sattel
  L(10, 1, 16, 1);                                                                  // Pedale
  if (pose == DOWNHILL) for (int i = 0; i < 4; i++) {   // Staub und Steinchen hinter dem Hinterrad
    float p = fmodf(t * 4 + i * 0.25f, 1);
    d.drawPixel(rund(K.X(l.rx - 6 - p * 9)), rund(K.Y(l.ry + 6.5f - p * (3 + i * 1.5f))));
  }
  // Beine: steht auf den Pedalen
  for (int seite = -1; seite <= 1; seite += 2) {
    float hx = tx + seite * 3 * u, hy = ty + 11 * u;
    float fx = K.X(l.X(13 + seite * 3, 2)), fy = K.Y(l.Y(13 + seite * 3, 2));
    float kx = (hx + fx) / 2 + 2 * u, ky = (hy + fy) / 2;
    linie(d, hx, hy, kx, ky); linie(d, kx, ky, fx, fy);   // dünn, damit man den Rahmen noch sieht
    d.drawBox(rund(fx - 1.5f * u), rund(fy - 1 * u), rund(4 * u), rund(2 * u));
  }
  rumpf(d, t, tx, ty, u);
  // Arme zum Lenker
  float gx = K.X(l.X(25, 11.5f)), gy = K.Y(l.Y(25, 11.5f));
  for (int seite = -1; seite <= 1; seite += 2) {
    float sx = tx + (seite > 0 ? 6 : -1) * u, sy = ty + 3 * u;
    float ex = (sx + gx) / 2, ey = (sy + gy) / 2 + 2 * u;
    dick(d, sx, sy, ex, ey, u); dick(d, ex, ey, gx, gy, u);
  }
  d.drawDisc(rund(gx), rund(gy), rund(1.6f * u));
}

}  // namespace intern
}  // namespace FlitziGesicht
