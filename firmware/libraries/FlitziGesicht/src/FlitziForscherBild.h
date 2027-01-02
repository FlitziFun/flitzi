// FlitziForscherBild: was beim Forschen auf dem Display steht. Links schaut Flitzi zu, wenn man ihn nicht ausblendet.
//
//   FlitziForschen::zeichne(oled, ms, nurEinKnopf);
#pragma once
#include "FlitziForschen.h"
#include "FlitziSpiel.h"
#include "FlitziKompassBild.h"
#include "FlitziSchallBild.h"
#include "FlitziZeichen.h"

namespace FlitziForschen {
namespace intern {
using FlitziSpiel::mitte;

// Deutsche Zahl mit Komma
inline void zahl(char* t, size_t n, float wert, int stellen, const char* dahinter = "") {
  snprintf(t, n, "%.*f%s", stellen, wert, dahinter);
  for (char* p = t; *p; p++) if (*p == '.') { *p = ','; break; }
}
template <class D> void kolben(D& d, int x, int y) {
  d.drawLine(x + 2, y, x + 6, y); d.drawLine(x + 3, y, x + 3, y + 3); d.drawLine(x + 5, y, x + 5, y + 3);
  d.drawLine(x + 3, y + 3, x, y + 8); d.drawLine(x + 5, y + 3, x + 8, y + 8);
  d.drawLine(x, y + 8, x + 8, y + 8); d.drawLine(x + 2, y + 6, x + 6, y + 6); d.drawLine(x + 1, y + 7, x + 7, y + 7);
}
// Der helle Balken oben zeigt immer, dass Flitzi gerade forscht
template <class D> void balken(D& d, const char* name) {
  char t[32];
  if (stand != WAHL && dran == CODE && nachricht.text[0] && nachricht.team) snprintf(t, sizeof t, "Post von Team %d", nachricht.team);
  else if (team) snprintf(t, sizeof t, "Team %d: %s", team, name); else snprintf(t, sizeof t, "%s", name);
  d.setDrawColor(1); d.drawBox(0, 0, 128, 12);
  d.setDrawColor(0); kolben(d, 3, 1);
  d.setFont(u8g2_font_helvB08_tf); mitte(d, team && stand != WAHL && dran == KOMPASS ? 64 : 68, 10, t);   // macht rechts Platz für die Balken vom GPS
  d.setDrawColor(1);
}
// Rechts im hellen Balken, dunkel: wie gut das GPS gerade hört. In der Klasse braucht der Name den Platz, da stehen nur die Balken
template <class D> void empfang(D& d, uint32_t ms) {
  d.setDrawColor(0);
  if (team) FlitziZeichen::balken(d, 116, 9, kompass.empfang, kompass.ort, ms);
  else FlitziZeichen::gps(d, 99, 2, kompass.empfang, kompass.ort, ms);
  d.setDrawColor(1);
}
template <class D> void knoepfe(D& d, const char* stopp, const char* start) {
  d.drawBox(2, 57, 5, 5); d.drawUTF8(10, 62, stopp);
  if (!*start) return;                                       // ▶ hat gerade nichts zu tun
  int w = d.getUTF8Width(start), x = 126 - w;
  d.drawUTF8(x, 62, start); d.drawTriangle(x - 8, 56, x - 8, 63, x - 4, 59);
}
// Was ▶ und ■ bei der Stoppuhr tun
inline const char* uhrText() { return stand == BEREIT ? "start" : stand == FEST ? einKnopf ? "auf null" : "weiter" : einKnopf ? "stopp" : "Runde"; }
inline const char* stoppText() { return dran != STOPPUHR || stand == BEREIT ? "zurück" : stand == FEST ? "auf null" : "stopp"; }
// Unten: was die Knöpfe tun. Mit nur einem Knopf steht abwechselnd da, was kurz und was lang drücken macht
template <class D> void unten(D& d, uint32_t ms, bool nurEinKnopf, const char* start) {
  d.setFont(u8g2_font_5x7_tf);
  if (!nurEinKnopf && !dauerton()) { knoepfe(d, stoppText(), start); return; }
  if (!nurEinKnopf) {                                        // beim Ton haben beide Knöpfe zu tun
    if ((ms / 2500) & 1) mitte(d, 64, 62, "Start lang: zurück"); else knoepfe(d, "tiefer", start);
    return;
  }
  char t[32];
  snprintf(t, sizeof t, "Knopf: %s", start);
  mitte(d, 64, 62, !*start || (ms / 2500) & 1 ? "3 Sekunden: zurück" : t);
}

template <class D> void brett(D& d, float grad, int cx, int cy) {
  float a = (grad > 80 ? 80 : grad) * 0.0174533f, c = cosf(a), s = sinf(a);
  if (a > 0.9f) { c *= 0.75f; s *= 0.75f; }                  // steil: kürzer, sonst stößt es oben an
  d.drawLine(cx, cy, cx + 40, cy);
  int x = cx + lroundf(38 * c), y = cy - lroundf(38 * s);
  d.drawLine(cx, cy, x, y); d.drawLine(cx, cy - 1, x, y - 1);
  if (a > 0.9f) return;                                      // die Dose liegt auf dem Brett, so steil rutscht sie längst
  int ex[4], ey[4];
  for (int i = 0; i < 4; i++) {
    float vor = i == 1 || i == 2 ? 31 : 19, hoch = i > 1 ? 9 : 1;
    ex[i] = cx + lroundf(vor * cosf(a) - hoch * sinf(a)); ey[i] = cy - lroundf(vor * sinf(a) + hoch * cosf(a));
  }
  for (int i = 0; i < 4; i++) d.drawLine(ex[i], ey[i], ex[(i + 1) % 4], ey[(i + 1) % 4]);
}
template <class D> void bildchen(D& d, int nr, uint32_t ms) {
  if (nr == KURVE) {
    d.drawFrame(6, 18, 38, 28);
    int alt = 32;
    for (int x = 8; x < 42; x++) { int y = 32 - lroundf(9 * sinf((x - 8) * 0.5f) * expf(-(x - 8) * 0.03f)); if (x > 8) d.drawLine(x - 1, alt, x, y); alt = y; }
  } else if (nr == SCHAUKELUHR) {
    d.drawBox(6, 18, 33, 2);
    for (int i = 0; i < 2; i++) { d.drawLine(8 + i, 20, 4 + i, 46); d.drawLine(35 + i, 20, 39 + i, 46); }
    d.drawLine(16, 20, 21, 39); d.drawLine(24, 20, 29, 37);
    for (int i = 0; i < 3; i++) d.drawLine(19, 40 + i, 31, 37 + i);
  } else if (nr == STOPPUHR) {
    d.drawCircle(24, 34, 11); d.drawBox(23, 19, 3, 3); d.drawLine(24, 34, 24, 27); d.drawLine(24, 34, 28, 37);
  } else if (nr == WINKEL) brett(d, 25, 4, 46);
  else if (nr == TON) {
    for (int i = 0; i < 2; i++) { d.drawDisc(14 + i * 16, 42 - i * 3, 4); d.drawBox(17 + i * 16, 21 - i * 3, 2, 21); }
    for (int i = 0; i < 4; i++) d.drawLine(17, 21 + i, 34, 18 + i);
  } else if (nr == MAGNET) {
    for (int r = 8; r < 15; r++) d.drawCircle(24, 31, r, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    d.drawBox(10, 31, 7, 8); d.drawBox(32, 31, 7, 8);
    d.drawFrame(10, 40, 7, 6); d.drawFrame(32, 40, 7, 6);
  } else if (nr == FUNK) {
    d.drawDisc(10, 42, 3);
    for (int r = 10; r < 29; r += 8) for (int i = 0; i < 2; i++) d.drawCircle(10, 42, r + i, U8G2_DRAW_UPPER_RIGHT);
  } else if (nr == CODE) {
    d.drawRBox(12, 30, 25, 17, 2);
    for (int r = 7; r < 10; r++) d.drawCircle(24, 28, r, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    d.setDrawColor(0); d.drawDisc(24, 36, 2); d.drawBox(24, 37, 1, 6); d.setDrawColor(1);
  }
  else if (nr == KOMPASS) FlitziKompassBild::zeichen(d, 24, 34);
  else if (nr == SCHALL) FlitziSchallBild::zeichen(d, 24, 32);
  else FlitziGesicht::kopf(d, ms, 24, 35, 0.6f, 0);
}
// Unten steht abwechselnd, was die Knöpfe tun und wie man wieder ins Hauptmenü kommt. In der Klasse geht das nur am Handy.
template <class D> void zeichneWahl(D& d, uint32_t ms, bool nurEinKnopf) {
  balken(d, team ? "Werkzeuge" : "Forscher-Werkzeuge");
  bildchen(d, dran, ms);
  d.setFont(u8g2_font_helvB10_tf); if (d.getUTF8Width(NAME[dran]) > 80) d.setFont(u8g2_font_helvB08_tf);
  mitte(d, 84, 33, NAME[dran]);
  for (int i = 0, n = plaetze(); i < n; i++) { int x = 84 - (n - 1) * 7 / 2 + i * 7; if (i == dran) d.drawDisc(x, 42, 2); else d.drawPixel(x, 42); }
  d.setFont(u8g2_font_5x7_tf);
  if (!team && (ms / 2500) & 1) mitte(d, 64, 62, nurEinKnopf ? "3 Sekunden: zurück" : "Start lang: zurück");
  else if (nurEinKnopf) mitte(d, 64, 62, "Knopf: weiter");
  else knoepfe(d, "weiter", "los");
}

// links: wo die Messung anfängt, 0 oder neben Flitzi. m: ihre Mitte
template <class D> void zeichneKurve(D& d, int links, int m) {
  char a[12], b[12];
  if (stand == FEST) {
    zahl(a, sizeof a, kurve.hoch, 2); zahl(b, sizeof b, kurve.tief, 2);
    int weit = links ? 20 : 30;
    d.setFont(links ? u8g2_font_helvB12_tf : u8g2_font_helvB18_tf);
    mitte(d, m - weit, 36, a); mitte(d, m + weit, 36, b);
    d.drawLine(m, 18, m, 44);
    d.setFont(u8g2_font_5x7_tf); mitte(d, m - weit, 48, "hoch"); mitte(d, m + weit, 48, "tief");
    return;
  }
  const int MITTE = 33, HOCH = 19;
  for (int x = links; x < 128; x += 4) d.drawPixel(x, MITTE);   // die Punkte sind 1, also ganz ruhig
  float masse = HOCH / kurve.weite(128 - links);
  int davor = MITTE;
  auto y = [&](float wert) { int p = MITTE - (int)lroundf((wert - 1) * masse); return p < MITTE - HOCH ? MITTE - HOCH : p > MITTE + HOCH ? MITTE + HOCH : p; };
  for (int i = 0, n = kurve.anzahl(128 - links); i < n; i++) {
    float unten, oben;
    kurve.spalte(n - 1 - i, unten, oben);
    int x = 128 - n + i, y1 = y(oben), y2 = y(unten);
    if (!i) davor = y1;
    if (davor < y1) y1 = davor; else if (davor > y2) y2 = davor;   // an die Spalte davor anschließen
    d.drawLine(x, y1, x, y2);
    davor = (y(oben) + y(unten)) / 2;
  }
}
template <class D> void zeichneUhr(D& d, uint32_t ms, int m) {
  char t[20];
  if (stand == BEREIT) {
    d.setFont(u8g2_font_helvB08_tf); mitte(d, m, 28, "Erst Start,"); mitte(d, m, 40, "dann schaukeln");
    return;
  }
  uint32_t dauer = uhr.dauer(ms);
  if (dauer < 600000) zahl(t, sizeof t, dauer / 1000.0f, 1, " s");
  else snprintf(t, sizeof t, "%u:%02u", (unsigned)(dauer / 60000), (unsigned)(dauer / 1000 % 60));
  d.setFont(u8g2_font_logisoso18_tf); mitte(d, m, 36, t);
  int n = uhr.zahl();
  if (stand == FEST && n > 0) zahl(t, sizeof t, uhr.einmal() / 1000, 2, " s");
  char z[32];
  if (stand == FEST && n > 0) snprintf(z, sizeof z, "einmal: %s", t);
  else if (n >= 0) snprintf(z, sizeof z, "%d von %d mal", n, FlitziMessen::Schaukel::ZIEL);
  else snprintf(z, sizeof z, "%s", stand == FEST ? "" : "läuft");
  d.setFont(u8g2_font_5x7_tf); mitte(d, m, 48, z);
}
template <class D> void zeichneStoppuhr(D& d, uint32_t ms, int platz, int m) {
  char t[20], z[40];
  FlitziStoppuhr::text(t, sizeof t, stoppuhr.dauer(ms), stand == FEST);
  d.setFont(u8g2_font_logisoso18_tf);
  if (d.getUTF8Width(t) > platz) d.setFont(u8g2_font_helvB14_tf);
  mitte(d, m, 36, t);
  if (!stoppuhr.hatRunden()) return;
  FlitziStoppuhr::text(t, sizeof t, stoppuhr.rundenzeit(), true);
  snprintf(z, sizeof z, "Runde %d: %s", stoppuhr.rundennummer(), t);
  d.setFont(u8g2_font_5x7_tf); mitte(d, m, 48, d.getUTF8Width(z) > platz ? z + 6 : z);   // zu lang: nur „2: 12:39,20“
}
template <class D> void zeichneWinkel(D& d, bool mitFlitzi, int m) {
  if (stand == BEREIT) {
    if (!mitFlitzi) brett(d, 0, 4, 46);
    d.setFont(u8g2_font_helvB08_tf); mitte(d, m, 28, "Leg mich"); mitte(d, m, 40, "flach hin");
    return;
  }
  char t[12];
  snprintf(t, sizeof t, "%d°", winkel.grad());
  if (!mitFlitzi) brett(d, winkel.grad(), 4, 49);
  d.setFont(u8g2_font_logisoso24_tf); mitte(d, m, stand == FEST ? 42 : 44, t);
  if (stand == FEST) { d.setFont(u8g2_font_5x7_tf); mitte(d, m, 52, "fest"); }
}
// Zwei kurze Zeilen, wenn es noch nichts zu messen gibt
template <class D> void hinweis(D& d, int m, const char* oben, const char* unten) {
  d.setFont(u8g2_font_helvB08_tf); mitte(d, m, 28, oben); mitte(d, m, 40, unten);
}
template <class D> void zeichneTon(D& d, uint32_t ms, int m) {
  char t[12];
  snprintf(t, sizeof t, "%d Hz", hertz);
  d.setFont(u8g2_font_logisoso18_tf); mitte(d, m, 36, t);
  if (stumm) { d.setFont(u8g2_font_5x7_tf); mitte(d, m, 48, "Ton ist aus"); return; }
  if (stand != MISST) return;
  int alt = 0;
  for (int x = -30; x <= 30; x++) { int y = 46 - lroundf(4 * sinf(x * 0.5f - ms * 0.012f)); if (x > -30) d.drawLine(m + x - 1, alt, m + x, y); alt = y; }
}
// Zehn Balken, voll oder leer, darunter die Zahl
template <class D> void zeichneBalken(D& d, bool mitFlitzi, int m, int voll, const char* zahl, int y = 16, int hoch = 20) {
  int breit = mitFlitzi ? 6 : 9, weit = mitFlitzi ? 8 : 12, x = m - (10 * weit - (weit - breit)) / 2;
  for (int i = 0; i < 10; i++, x += weit) if (i < voll) d.drawBox(x, y, breit, hoch); else d.drawFrame(x, y, breit, hoch);
  d.setFont(u8g2_font_helvB10_tf); mitte(d, m, 50, zahl);
}
template <class D> void zeichneMagnet(D& d, uint32_t ms, bool mitFlitzi, int m) {
  if (!magnet.da(ms)) { hinweis(d, m, "Mein Sensor", "sagt nichts"); return; }
  char t[16];
  snprintf(t, sizeof t, "%d µT", magnet.wert());
  zeichneBalken(d, mitFlitzi, m, magnet.balken(), magnet.zuStark() ? "sehr stark" : t);
}
template <class D> void zeichneFunk(D& d, uint32_t ms, bool mitFlitzi, int m) {
  const FlitziMessen::Funk::Sender* wen = funk.wen();
  if (!wen) { hinweis(d, m, "Wo ist der", "2. Flitzi?"); return; }
  char t[16], name[sizeof wen->name];
  snprintf(name, sizeof name, "%s", wen->name);
  d.setFont(u8g2_font_5x7_tf);
  while (*name && d.getUTF8Width(name) > (mitFlitzi ? 78 : 126)) {   // zu lang: hinten kürzen, ohne einen Umlaut zu zerteilen
    int n = strlen(name) - 1;
    while (n && (name[n] & 0xC0) == 0x80) n--;
    name[n] = 0;
  }
  mitte(d, m, 21, name);
  if (funk.da(ms)) snprintf(t, sizeof t, "%d dBm", funk.dbm()); else strcpy(t, "nichts da");
  zeichneBalken(d, mitFlitzi, m, funk.balken(ms), t, 24, 14);
}
// Ein Wort, groß, wenn es passt, sonst in zwei Zeilen. y: die untere Kante
template <class D> void wort(D& d, int m, int y, int platz, const char* t) {
  int n = strlen(t);
  if (n * 7 <= platz) { d.setFont(u8g2_font_7x13B_tf); mitte(d, m, y - 3, t); return; }
  d.setFont(u8g2_font_6x10_tf);
  if (n * 6 <= platz) { mitte(d, m, y - 4, t); return; }
  int bruch = platz / 6;
  while (bruch && t[bruch] != ' ') bruch--;                  // lieber zwischen zwei Wörtern umbrechen
  if (n - bruch - 1 > platz / 6) bruch = 0;
  char oben[FlitziMessen::Geheimcode::LANG + 1];
  snprintf(oben, sizeof oben, "%.*s", bruch ? bruch : platz / 6, t);
  mitte(d, m, y - 9, oben); mitte(d, m, y, t + (bruch ? bruch + 1 : platz / 6));
}
template <class D> void zeichneCode(D& d, uint32_t ms, bool mitFlitzi, int m) {
  if (geschickt && ms - geschickt < 2500) { hinweis(d, m, "Ist", "unterwegs!"); return; }
  if (!nachricht.text[0]) { hinweis(d, m, "Ich warte auf", "eine Nachricht"); return; }
  int platz = mitFlitzi ? 80 : 126;
  char klar[sizeof nachricht.text];
  wort(d, m, 31, platz, nachricht.text);
  for (int x = m - platz / 2; x < m + platz / 2; x += 3) d.drawPixel(x, 33);
  FlitziMessen::Geheimcode::zurueck(nachricht.text, schluessel, klar);
  wort(d, m, 53, platz, klar);
}
// Was ▶ gerade tut
inline const char* startText(uint32_t ms) {
  static char t[20];
  if (dran == STOPPUHR) return uhrText();
  if (dran == TON) return stand == MISST ? "höher" : "start";
  if (dran == MAGNET) return "auf null";
  if (dran == FUNK) return funk.auswahl(ms) > 1 ? "nächster" : "";
  if (dran == SCHALL) return FlitziSchallBild::startText(schall);
  if (dran == KOMPASS) return FlitziKompassBild::startText(kompassSeite);
  if (dran == CODE) { snprintf(t, sizeof t, "Schlüssel %d", schluessel); return t; }
  if (stand == BEREIT) return dran == WINKEL ? "null" : "start";
  if (stand == FEST) return "neu";
  return dran == WINKEL ? "festhalten" : "anhalten";
}
inline int mund(uint32_t ms) {                               // 1: offen, 2: staunt
  if (dran == SCHAUKELUHR && stand == MISST) return uhr.zahl() > 0 && ms - uhr.letzte() < 400;
  if (dran == WINKEL) return stand == FEST ? 2 : 0;
  if (dran == SCHALL) return FlitziSchallBild::mund(schall);
  if (dran == TON) return dauerton() && !stumm;
  if (dran == MAGNET) return magnet.da(ms) && magnet.balken() > 7 ? 2 : 0;
  return 0;
}
// „Schall“ hat zwei Messungen. Ausgesucht wird wie bei den Werkzeugen
template <class D> void zeichneSchall(D& d, uint32_t ms, bool nurEinKnopf, bool mitFlitzi) {
  using S = FlitziSchall::Werkzeug;
  if (schall.seite == S::AUSSUCHEN) {
    balken(d, NAME[SCHALL]);
    if (schall.art == S::ZURUECK) FlitziGesicht::kopf(d, ms, 24, 35, 0.6f, 0); else FlitziSchallBild::zeichen(d, 24, 32, schall.art);
    FlitziSchallBild::auswahl(d, schall);
    d.setFont(u8g2_font_5x7_tf);
    if (nurEinKnopf) mitte(d, 64, 62, "Knopf: weiter"); else knoepfe(d, "weiter", "los");
    return;
  }
  FlitziSchallBild::zeichne(d, ms, schall, mitFlitzi ? 88 : 64);
  if (mitFlitzi) FlitziGesicht::kopf(d, ms, 23, 37, 0.62f, mund(ms), 2);
  balken(d, FlitziSchallBild::NAME[schall.art]);
  d.setFont(u8g2_font_5x7_tf);
  if (nurEinKnopf) unten(d, ms, true, schall.seite == S::STRECKE ? "weiter weg" : startText(ms));
  else knoepfe(d, FlitziSchallBild::stoppText(schall), startText(ms));
}
}  // namespace intern

template <class D> void zeichne(D& d, uint32_t ms, bool nurEinKnopf) {
  using namespace intern;
  if (stand == WAHL) { zeichneWahl(d, ms, nurEinKnopf); return; }
  bool mitFlitzi = !(ohne >> dran & 1);
  if (dran == SCHALL) { zeichneSchall(d, ms, nurEinKnopf, mitFlitzi); return; }
  int links = mitFlitzi ? 48 : 0, m = mitFlitzi || dran == WINKEL ? 88 : 64;
  if (dran == KURVE) zeichneKurve(d, links, m);
  if (dran == SCHAUKELUHR) zeichneUhr(d, ms, m);
  if (dran == STOPPUHR) zeichneStoppuhr(d, ms, mitFlitzi ? 80 : 126, m);
  if (dran == WINKEL) zeichneWinkel(d, mitFlitzi, m);
  if (dran == TON) zeichneTon(d, ms, m);
  if (dran == MAGNET) zeichneMagnet(d, ms, mitFlitzi, m);
  if (dran == FUNK) zeichneFunk(d, ms, mitFlitzi, m);
  if (dran == KOMPASS) FlitziKompassBild::zeichne(d, ms, kompass, mitFlitzi, kompassSeite);
  if (mitFlitzi) FlitziGesicht::kopf(d, ms, 23, 37, 0.62f, mund(ms), 2);   // er schaut zur Messung
  if (dran == CODE) zeichneCode(d, ms, mitFlitzi, m);
  balken(d, NAME[dran]);
  if (dran == KOMPASS) empfang(d, ms);
  unten(d, ms, nurEinKnopf, startText(ms));
}
}  // namespace FlitziForschen
