// FlitziSagt – das Spiel Flitzi sagt: Er zeigt Bewegungen, ihr macht sie nach. Jede Runde kommt eine dazu.
//
//   FlitziSagt::druecke(millis());               // Startknopf: los
//   FlitziSagt::fuehle(ax, ay, az, millis()); FlitziSagt::drehe(gx, gy, gz, millis());
//   switch (FlitziSagt::weiter(millis())) …      // ZEIGT: ein Ton zum Bild, RICHTIG, RUNDE, FALSCH …
//   FlitziSagt::zeichne(oled, millis());
#pragma once

#include <stdlib.h>

#include "FlitziBewegung.h"
#include "FlitziSpiel.h"

namespace FlitziSagt {
using namespace FlitziBewegung;
enum Stand : uint8_t { BEREIT, FLACH, ZEIGEN, DRAN, GUT, VORBEI };
enum Ereignis : uint8_t { NIX, ZAEHLT, ZEIGT, IHR, RICHTIG, RUNDE, FALSCH };
static const int LAENGSTE = 20;
static const uint32_t ZEITLIMIT = 8000, STILLZEIT = 3000;
static const uint32_t FREUDE = 700, GEDULD = 6000;                                  // nach jeder richtigen Bewegung steht die Zeit: erst das Häkchen, dann bis Flitzi wieder gerade ist, höchstens GEDULD
static const char* const NAME[] = {"nach links kippen", "nach rechts kippen", "von euch weg kippen", "zu euch her kippen", "schütteln", "flach im Kreis drehen", "stillhalten"};

namespace intern {
static Stand lage = BEREIT;
static uint32_t seit = 0, stillAb = 0, richtigAb = 0;
static uint8_t folge[LAENGSTE];
static int lang = 0, stelle = 0, gezaehlt = 0, falsch = -1;
static bool langsam = false;
static Messer mess;
static FlitziSpiel::Zufall zufall;
inline void neu(Stand s, uint32_t t) { lage = s; seit = t; }
inline uint32_t takt() { return lang > 8 ? 800 : 1300 - 60 * lang; }                 // je länger, desto schneller zeigt er
inline void laenger() {                                                             // erst nur kippen, dann kommen Schütteln, Drehen und Stillhalten dazu
  int arten = lang < 2 ? 4 : lang < 3 ? 5 : lang < 4 ? 6 : 7, n;
  do n = zufall.bis(arten); while (lang && n == folge[lang - 1] && (n >= 4 || (lang > 1 && n == folge[lang - 2])));
  folge[lang++] = n;
}

inline bool freut(uint32_t t) { return stelle && t - richtigAb < FREUDE; }

template <class D> void pfeil(D& d, int cx, int cy, int r, int dx, int dy) {        // dicker Pfeil
  int sx = cx + dx * r, sy = cy + dy * r, w = r * 2 / 3;
  d.drawTriangle(sx, sy, cx + dy * w, cy + dx * w, cx - dy * w, cy - dx * w);
  if (dx) d.drawBox(dx > 0 ? cx - r : cx, cy - r / 4, r + 1, r / 2 + 1); else d.drawBox(cx - r / 4, dy > 0 ? cy - r : cy, r / 2 + 1, r + 1);
}
// Ein Quadrat schräg von oben, so wie das Kind Flitzi vor sich hält: um grad Grad gekippt oder flach im Kreis gedreht
template <class D> void quadrat(D& d, int cx, int cy, int r, int was, float grad) {
  const float s = sinf(grad / 57.3f), c = cosf(grad / 57.3f);
  auto punkt = [&](float x, float y, int& px, int& py) {
    float X = x, Y = y, Z = 0;
    if (was == LINKS) { X = x * c; Z = x * s; } else if (was == RECHTS) { X = x * c; Z = -x * s; }
    else if (was == VOR) { Y = y * c; Z = -y * s; } else if (was == ZURUECK) { Y = y * c; Z = y * s; }
    else { X = x * c + y * s; Y = y * c - x * s; }                                  // DREHEN, rechts herum wie der Pfeil
    const float nah = 1 / (1 + 0.25f * (Y * 0.64f - Z * 0.77f));                    // was weiter weg ist, wird kleiner
    px = cx + lroundf(X * r * nah); py = cy - lroundf((Y * 0.77f + Z * 0.64f) * r * nah);
  };
  int x[4], y[4];
  for (int i = 0; i < 4; i++) punkt(i == 0 || i == 3 ? -0.9f : 0.9f, i < 2 ? 0.9f : -0.9f, x[i], y[i]);
  d.drawTriangle(x[0], y[0], x[1], y[1], x[2], y[2]); d.drawTriangle(x[0], y[0], x[2], y[2], x[3], y[3]);
  for (int i = 0; i < 4; i++) d.drawLine(x[i], y[i], x[(i + 1) % 4], y[(i + 1) % 4]);   // schließt die Naht zwischen den Dreiecken
  if (was != DREHEN) return;
  int px, py; punkt(0, 0.5f, px, py);                                               // ein Punkt am Rand, sonst sähe man die Drehung kaum
  d.setDrawColor(0); d.drawDisc(px, py, r / 7); d.setDrawColor(1);
}
inline bool mitQuadrat(int was) { return was <= ZURUECK || was == DREHEN; }
template <class D> void bild(D& d, int was, int cx, int cy, int r, uint32_t t) {
  switch (was) {
    case LINKS: pfeil(d, cx, cy, r, -1, 0); break;
    case RECHTS: pfeil(d, cx, cy, r, 1, 0); break;
    case VOR: pfeil(d, cx, cy, r, 0, -1); break;
    case ZURUECK: pfeil(d, cx, cy, r, 0, 1); break;
    case SCHUETTELN: {                                                              // eine Kiste, die wackelt
      int w = r > 10 ? lroundf(3 * sinf(t * 0.05f)) : 0, k = r * 2 / 3;
      d.drawRBox(cx - k + w, cy - k * 3 / 4, 2 * k + 1, k * 3 / 2 + 1, r > 10 ? 3 : 1);
      for (int s = -1; s <= 1; s += 2) for (int i = 0; i < (r > 10 ? 2 : 1); i++) { int x = cx + s * (k + 4 + i * 4); d.drawLine(x, cy - k / 2, x + s * 2, cy); d.drawLine(x + s * 2, cy, x, cy + k / 2); }
      break;
    }
    case DREHEN: {                                                                  // ein Kreis mit Pfeilspitze
      for (int i = 0; i < 2 + (r > 10); i++) d.drawCircle(cx, cy, r - 2 - i, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      int k = r > 10 ? 6 : 3;
      d.drawTriangle(cx, cy - r + 3 - k, cx, cy - r + 3 + k, cx + k + 2, cy - r + 3);
      break;
    }
    default: {                                                                      // eine Hand voll Ruhe: Pausenzeichen
      int b = r / 3; d.drawBox(cx - r * 2 / 3, cy - r * 3 / 4, b + 1, r * 3 / 2); d.drawBox(cx + r * 2 / 3 - b, cy - r * 3 / 4, b + 1, r * 3 / 2);
    }
  }
}
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline bool laeuft() { return intern::lage != BEREIT && intern::lage != VORBEI; }
inline int runde() { return intern::lang; }                                        // so viele Bewegungen hat die Folge
inline int geschafft() { return intern::lang ? intern::lang - 1 : 0; }
inline int zeigt() { return intern::folge[intern::stelle]; }
inline void stopp() { intern::lage = BEREIT; }
inline void fuehle(float x, float y, float z, uint32_t ms) { intern::mess.fuehle(x, y, z, ms); }
inline void drehe(float x, float y, float z, uint32_t ms) { intern::mess.drehe(x, y, z, ms); }

inline void druecke(uint32_t t) {
  using namespace intern;
  if (laeuft() || (lage == VORBEI && t - seit < 1200)) return;
  zufall.ruehre(t); lang = 0; laenger(); gezaehlt = 0; neu(FLACH, t);
}

inline Ereignis weiter(uint32_t t) {
  using namespace intern;
  uint32_t ms = t - seit;
  switch (lage) {
    case FLACH: {                                                                   // 3, 2, 1: so, wie ihr ihn jetzt haltet, ist gerade
      int n = ms / 700;
      if (n > gezaehlt && n < 3) { gezaehlt = n; return ZAEHLT; }
      if (n < 3) return NIX;
      mess.gerade(); stelle = 0; neu(ZEIGEN, t); return ZEIGT;
    }
    case ZEIGEN:
      if (ms < takt()) return NIX;
      if (++stelle < lang) { seit = t; return ZEIGT; }
      stelle = 0; mess.vergiss(); mess.erwarte(folge[0]); stillAb = richtigAb = t; neu(DRAN, t); return IHR;
    case DRAN: {
      if (freut(t) || (mess.nochGekippt() && t - richtigAb < GEDULD)) { seit = t; ms = 0; }
      int was = mess.holt(), soll = folge[stelle];
      bool ok = false;
      if (soll == STILL && was == NICHTS) {
        if (ms < 500 || mess.unruhe() > 1.2f) stillAb = t;                          // nach der letzten Bewegung erst zur Ruhe kommen
        ok = t - stillAb >= STILLZEIT;
      }
      if (was != NICHTS && was != soll) { falsch = was; langsam = false; neu(VORBEI, t); return FALSCH; }
      if (was == NICHTS && !ok) {
        if (ms > ZEITLIMIT && !mess.drehtSich(t)) { falsch = -1; langsam = true; neu(VORBEI, t); return FALSCH; }
        return NIX;
      }
      seit = stillAb = t;
      richtigAb = t;
      if (++stelle < lang) { mess.erwarte(folge[stelle]); return RICHTIG; }
      neu(GUT, t); return RUNDE;
    }
    case GUT:
      if (ms < 1500) return NIX;
      if (lang < LAENGSTE) laenger();
      stelle = 0; neu(ZEIGEN, t); return ZEIGT;
    default: return NIX;
  }
}

template <class D> void zeichne(D& d, uint32_t t, int rekord) {
  using namespace intern;
  char z[28];
  uint32_t ms = t - seit;
  if (lage == BEREIT) {
    if (rekord) snprintf(z, sizeof z, "Rekord: %d", rekord); else snprintf(z, sizeof z, "Zuschauen,");
    FlitziSpiel::bereit(d, t, "Flitzi sagt", z, rekord ? "" : "nachmachen!", "Start: los!");
    return;
  }
  d.setFont(u8g2_font_6x12_tf);
  if (lage == FLACH) {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 0);
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, 92, 13, "Ruhig halten!"); d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 92, 25, "wie ihr mögt");
    snprintf(z, sizeof z, "%d", 3 - (int)(ms / 700 > 2 ? 2 : ms / 700));
    d.setFont(u8g2_font_logisoso24_tn); FlitziSpiel::mitte(d, 92, 58, z);
  } else if (lage == ZEIGEN) {
    if (ms + 180 < takt()) { if (mitQuadrat(folge[stelle])) { quadrat(d, 38, 28, 21, folge[stelle], folge[stelle] == DREHEN ? fminf(ms / (takt() - 280.0f), 1) * 360 : fminf(ms / 400.0f, 1) * 38); bild(d, folge[stelle], 98, 26, 16, t); } else bild(d, folge[stelle], 64, 24, 20, t);
      FlitziSpiel::mitte(d, 64, 62, NAME[folge[stelle]]); }
    d.setFont(u8g2_font_5x7_tf); snprintf(z, sizeof z, "%d/%d", stelle + 1, lang); d.drawStr(0, 7, z);
  } else if (lage == DRAN) {
    const bool gut = freut(t), warten = !gut && mess.nochGekippt() && t - richtigAb < GEDULD;
    d.setFont(u8g2_font_helvB12_tf); FlitziSpiel::mitte(d, 64, 13, gut ? "Gut!" : warten ? "Gerade halten!" : "Ihr seid dran!");
    if (gut) {                                                                      // Häkchen
      d.drawDisc(22, 33, 14); d.setDrawColor(0);
      for (int i = 0; i < 3; i++) { d.drawLine(14, 32 + i, 20, 38 + i); d.drawLine(20, 38 + i, 30, 26 + i); }
      d.setDrawColor(1);
    } else {                                                                        // so spürt Flitzi euch: Der Punkt läuft dorthin, wohin ihr kippt
      float x = -mess.schiefSeite() / Messer::KIPP, y = mess.schiefVorn() / Messer::KIPP, w = hypotf(x, y);
      if (w > 1) { x /= w; y /= w; }
      d.drawCircle(22, 33, 14); d.drawDisc(22 + lroundf(x * 10), 33 + lroundf(y * 10), 3);
      const int kreis = lroundf(mess.gedreht() * 44);                               // dreht ihr ihn, wird der Rand so weit dick, wie ihr herum seid
      for (int i = 0; abs(kreis) > 4 && i <= abs(kreis); i++) { const float w = (kreis > 0 ? -i : i) / 7.0f; d.drawDisc(22 + lroundf(14 * sinf(w)), 33 - lroundf(14 * cosf(w)), 1); }
    }
    int nah = lang > 10 ? 10 : lang, breit = nah > 6 ? 8 : 12, ab = 84 - (nah - 1) * breit / 2;   // ein Punkt für jede Bewegung
    for (int i = 0; i < nah; i++) if (i < stelle - (lang - nah)) d.drawDisc(ab + i * breit, 33, nah > 6 ? 3 : 4); else d.drawCircle(ab + i * breit, 33, nah > 6 ? 3 : 4);
    int b = gut || warten ? 116 : ms < ZEITLIMIT ? 116 - 116 * (int)ms / (int)ZEITLIMIT : 0;   // die Zeit läuft
    d.drawRFrame(4, 53, 120, 9, 3); if (b > 4) d.drawRBox(6, 55, b, 5, 2);
  } else if (lage == GUT) {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 1);
    d.setFont(u8g2_font_helvB12_tf); FlitziSpiel::mitte(d, 92, 26, "Richtig!");
    d.setFont(u8g2_font_6x12_tf); FlitziSpiel::mitte(d, 92, 46, "Noch eins!");
  } else {
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, 64, 10, langsam ? "Zu langsam! Richtig war:" : "Falsch! Richtig war:");
    if (mitQuadrat(folge[stelle])) { quadrat(d, 42, 30, 16, folge[stelle], folge[stelle] == DREHEN ? ms / 1500.0f * 360 : 38); bild(d, folge[stelle], 90, 30, 13, t); } else bild(d, folge[stelle], 64, 28, 13, t);
    d.setFont(u8g2_font_6x12_tf);
    static const char* const GESPUERT[] = {"links", "rechts", "weg von euch", "zu euch", "Schütteln", "Drehen"};
    const int zeile = ms / 2000 % 3;
    if (zeile == 1 && falsch >= 0) snprintf(z, sizeof z, "Ihr: %s", GESPUERT[falsch]);
    else if (zeile == 2) snprintf(z, sizeof z, "Start: noch mal"); else snprintf(z, sizeof z, "Geschafft: %d", geschafft());
    FlitziSpiel::mitte(d, 64, 62, z);
  }
}
}  // namespace FlitziSagt
