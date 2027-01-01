// FlitziEcken – das Spiel Eckenjagd: vier Ecken auf der Wiese merken. Flitzi ruft eine Nummer, ihr rennt hin.
//
//   FlitziEcken::ort(gut, lat, lon);           // laufend: Weiß das GPS genau genug, wo wir sind?
//   FlitziEcken::druecke(millis());            // Startknopf kurz: Ecke merken, dann los
//   FlitziEcken::vergiss();                    // 2 Sekunden halten: andere Ecken
//   switch (FlitziEcken::weiter(millis())) …
//   FlitziEcken::zeichne(oled, millis());
// GPS ist auf etwa 5 Meter genau. Deshalb liegen die Ecken mindestens 20 Meter auseinander, und 8 Meter zählen als da.
// Die Ecken stehen nur im Arbeitsspeicher: Nach dem Ausschalten sind sie weg.
#pragma once

#include "FlitziSpiel.h"

namespace FlitziEcken {
enum Stand : uint8_t { SETZEN, FERTIG, COUNTDOWN, RENNEN, ZIEL };
enum Ereignis : uint8_t { NICHTS, GEMERKT, ZU_NAH, KEIN_GPS, ZAEHLT, RUFT, GESCHAFFT, ABBRUCH };
static const int ECKEN = 4, LAEUFE = 6;
static const float ABSTAND = 20, DA = 8;

namespace intern {
static Stand lage = SETZEN;
static double lat[ECKEN], lon[ECKEN], hierLat = 0, hierLon = 0;
static bool gut = false;
static int anzahl = 0, ziel = 0, laeufe = 0, gezaehlt = 0;
static uint32_t seit = 0, losAb = 0, hinweisAb = 0, dauer = 0, beste = 0;
static Ereignis hinweis = NICHTS, wartet = NICHTS;
static FlitziSpiel::Zufall zufall;
inline void neu(Stand s, uint32_t t) { lage = s; seit = t; }
inline float weit(int i) {
  double y = (hierLat - lat[i]) * 111320, x = (hierLon - lon[i]) * 111320 * cos(hierLat * 0.017453292519943);
  return sqrt(x * x + y * y);
}
inline void sagt(Ereignis e, uint32_t t) { hinweis = wartet = e; hinweisAb = t; }
inline void naechste() {                                 // irgendeine, nur nicht die, an der ihr steht
  int n;
  do n = zufall.bis(ECKEN); while (n == ziel || weit(n) < DA + 4);
  ziel = n;
}
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline bool laeuft() { return intern::lage == COUNTDOWN || intern::lage == RENNEN; }
inline int ecke() { return intern::ziel + 1; }
inline int gemerkt() { return intern::anzahl; }
inline float sekunden() { return intern::dauer / 1000.0f; }
inline bool rekord() { return intern::dauer && intern::dauer == intern::beste; }
inline void ort(bool gut, double lat, double lon) { intern::gut = gut; if (gut) { intern::hierLat = lat; intern::hierLon = lon; } }
inline void stopp() { if (laeuft()) intern::lage = FERTIG; }
inline void vergiss() { intern::lage = SETZEN; intern::anzahl = 0; intern::beste = intern::dauer = 0; intern::hinweis = NICHTS; }

inline void druecke(uint32_t t) {
  using namespace intern;
  if (lage == ZIEL && t - seit < 1200) return;
  if (laeuft()) return;
  if (!gut) { sagt(KEIN_GPS, t); return; }
  if (lage == SETZEN) {
    for (int i = 0; i < anzahl; i++) if (weit(i) < ABSTAND) { sagt(ZU_NAH, t); return; }
    lat[anzahl] = hierLat; lon[anzahl] = hierLon; anzahl++;
    sagt(GEMERKT, t);
    if (anzahl == ECKEN) neu(FERTIG, t);
    return;
  }
  zufall.ruehre(t); laeufe = 0; gezaehlt = 0; hinweis = NICHTS; neu(COUNTDOWN, t);
}

inline Ereignis weiter(uint32_t t) {
  using namespace intern;
  if (wartet != NICHTS) { Ereignis e = wartet; wartet = NICHTS; return e; }
  uint32_t ms = t - seit;
  if (lage == COUNTDOWN) {
    int n = ms / 1000;
    if (n > gezaehlt && n < 3) { gezaehlt = n; return ZAEHLT; }
    if (n < 3) return NICHTS;
    naechste(); neu(RENNEN, t); losAb = t; return RUFT;
  }
  if (lage != RENNEN) return NICHTS;
  if (ms > 120000) { lage = FERTIG; return ABBRUCH; }     // niemand rennt mehr
  if (!gut || weit(ziel) > DA) return NICHTS;
  if (++laeufe < LAEUFE) { naechste(); seit = t; return RUFT; }
  dauer = t - losAb; if (!beste || dauer < beste) beste = dauer;
  neu(ZIEL, t); return GESCHAFFT;
}

template <class D> void zeichne(D& d, uint32_t t) {
  using namespace intern;
  char z[28], y[28];
  uint32_t ms = t - seit;
  if (lage == SETZEN || lage == FERTIG) {
    bool neulich = hinweis != NICHTS && t - hinweisAb < 2500;
    if (lage == SETZEN) { snprintf(z, sizeof z, "Geht zu"); snprintf(y, sizeof y, "Ecke %d", anzahl + 1); }
    else { snprintf(z, sizeof z, "Alle vier"); snprintf(y, sizeof y, "gemerkt!"); }
    if (neulich && hinweis == ZU_NAH) { snprintf(z, sizeof z, "Zu nah!"); snprintf(y, sizeof y, "20 m Abstand"); }
    if (neulich && hinweis == GEMERKT && lage == SETZEN) { snprintf(z, sizeof z, "Ecke %d", anzahl); snprintf(y, sizeof y, "gemerkt!"); }
    if (!gut) { snprintf(z, sizeof z, "Suche"); snprintf(y, sizeof y, "Satelliten"); }
    FlitziSpiel::bereit(d, t, "Eckenjagd", z, y, !gut ? "Unter freien Himmel" : lage == SETZEN ? "Start: merken" : "Start: los!", neulich && hinweis == GEMERKT);
    return;
  }
  if (lage == COUNTDOWN) {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 1);
    snprintf(z, sizeof z, "%d", 3 - (int)(ms / 1000 > 2 ? 2 : ms / 1000));
    d.setFont(u8g2_font_logisoso32_tf); FlitziSpiel::mitte(d, 92, 48, z);
  } else if (lage == RENNEN) {
    if (ms < 1200 && ms / 150 & 1) { d.drawBox(0, 0, 60, 64); d.setDrawColor(0); }     // neue Ecke: blinkt
    d.setFont(u8g2_font_logisoso42_tn); snprintf(z, sizeof z, "%d", ziel + 1); FlitziSpiel::mitte(d, 30, 54, z);
    d.setDrawColor(1);
    d.setFont(u8g2_font_helvB18_tf);
    if (gut) snprintf(z, sizeof z, "%d m", (int)lroundf(weit(ziel))); else snprintf(z, sizeof z, "? m");
    FlitziSpiel::mitte(d, 94, 30, z);
    for (int i = 0; i < LAEUFE; i++) if (i < laeufe) d.drawDisc(69 + i * 10, 42, 3); else d.drawCircle(69 + i * 10, 42, 3);
    d.setFont(u8g2_font_5x7_tf); snprintf(z, sizeof z, "%d,%d Sekunden", (int)((t - losAb) / 1000), (int)((t - losAb) / 100 % 10)); FlitziSpiel::mitte(d, 94, 61, z);
  } else {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 1);
    snprintf(z, sizeof z, "%d,%d", (int)(dauer / 1000), (int)(dauer / 100 % 10));
    d.setFont(u8g2_font_helvB12_tf); FlitziSpiel::mitte(d, 92, 15, z);
    d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 92, 25, "Sekunden");
    d.setFont(u8g2_font_6x12_tf);
    if (rekord()) snprintf(y, sizeof y, "Bestzeit!"); else snprintf(y, sizeof y, "Beste: %d,%d", (int)(beste / 1000), (int)(beste / 100 % 10));
    FlitziSpiel::mitte(d, 92, 38, y);
    d.setDrawColor(0); d.drawBox(0, 52, 128, 12); d.setDrawColor(1);
    FlitziSpiel::mitte(d, 64, 62, ms / 2000 & 1 ? "Halten: neue Ecken" : "Start: noch mal");
  }
}
}  // namespace FlitziEcken
