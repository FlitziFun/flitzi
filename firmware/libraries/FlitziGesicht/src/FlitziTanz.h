// FlitziTanz – das Spiel Stopptanz: Flitzi spielt Musik, ihr tanzt mit ihm in der Hand. Stoppt die Musik, heißt es stillhalten.
//
//   FlitziTanz::druecke(millis());             // Startknopf: los
//   FlitziTanz::fuehle(ax, ay, az, millis());
//   switch (FlitziTanz::weiter(millis())) …    // MUSIK: Lied starten, STILLE: Lied aus, ERWISCHT, GESCHAFFT
//   FlitziTanz::zeichne(oled, millis(), FlitziKlavier::anschlaege());
// Die Melodien sind frei: Die Komponisten sind über 70 Jahre tot, oder es sind alte Volkslieder.
#pragma once

#include "FlitziBewegung.h"
#include "FlitziQuiz.h"
#include "FlitziSpiel.h"

namespace FlitziTanz {
enum Stand : uint8_t { BEREIT, TANZEN, STARR, GUT, RAUS };
enum Ereignis : uint8_t { NICHTS, MUSIK, STILLE, GESCHAFFT, ERWISCHT };
static const uint32_t GNADE = 900, HALTEN = 3000;      // so lange darf man noch ausschwingen, so lange muss man stillhalten
static const float ZAPPELT = 1.5f;                      // m/s²

static const char* const LIEDER[] = {
  "Can-Can:d=8,o=5,b=170:2c,d,f,e,d,4g,4g,g,a,e,f,4d,4d,d,f,e,d,c,c6,b,a,g,f,e,d,4c",
  "Old MacDonald:d=4,o=5,b=170:g,g,g,d,e,e,2d,b,b,a,a,2g.,d,g,g,g,d,e,e,2d,b,b,a,a,1g",
  "Yankee Doodle:d=8,o=5,b=110:g,g,a,b,g,b,4a,g,g,a,b,4g,4f#,g,g,a,b,c6,b,a,g,f#,d,e,f#,4g,4g",
  "Wilhelm Tell:d=16,o=5,b=140:d,d,8d,d,d,8d,d,d,8g,8a,8b,d,d,8d,d,d,8g,b,b,8a,8f#,8d,d,d,8d,d,d,8d,d,d,8g,8a,8b,g,b,4d6,c6,b,a,8g,8b,8g",
  "La Cucaracha:d=8,o=5,b=130:c,c,c,4f.,4a,c,c,c,4f.,4a,p,4f,f,e,e,d,d,4c",
  "Oh Susanna:d=4,o=5,b=170:8c,8d,e,g,g.,8a,g,e,c.,8d,e,e,d,c,2d.,8c,8d,e,g,g.,8a,g,e,c.,8d,e,e,d,d,1c",
  "Bergkoenig:d=8,o=5,b=130:a4,b4,c,d,e,c,4e,d#,b4,4d#,d,a#4,4d,a4,b4,c,d,e,c,e,a,g,e,c,e,2g",
};
static const int ANZAHL = sizeof LIEDER / sizeof *LIEDER;

namespace intern {
static Stand lage = BEREIT;
static uint32_t seit = 0, dauer = 0, faulSeit = 0;
static int runde = 0, bestes = 0, lied = 0;
static bool faul = false;
static FlitziBewegung::Messer mess;
static FlitziSpiel::Zufall zufall;
inline void neu(Stand s, uint32_t t) { lage = s; seit = t; }
inline Ereignis tanz(uint32_t t) {
  neu(TANZEN, t); dauer = 6000 + zufall.bis(11001); faulSeit = t; faul = false;
  lied = (lied + 1 + zufall.bis(ANZAHL - 1)) % ANZAHL;
  return MUSIK;
}
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline bool laeuft() { return intern::lage == TANZEN || intern::lage == STARR || intern::lage == GUT; }
inline int geschafft() { return intern::runde; }
inline const char* lied() { return LIEDER[intern::lied]; }
inline void naechstes() { intern::lied = (intern::lied + 1 + intern::zufall.bis(ANZAHL - 1)) % ANZAHL; }   // Lied zu Ende, aber es wird noch getanzt
inline void stopp() { intern::lage = BEREIT; }
inline void aus() { stopp(); intern::bestes = 0; }
inline void fuehle(float x, float y, float z, uint32_t ms) { intern::mess.fuehle(x, y, z, ms); }

inline void druecke(uint32_t t) {
  using namespace intern;
  if (laeuft() || (lage == RAUS && t - seit < 900)) return;
  zufall.ruehre(t); runde = 0;
  neu(GUT, t - 1500);                                   // gleich spielt die Musik
}

inline Ereignis weiter(uint32_t t) {
  using namespace intern;
  uint32_t ms = t - seit;
  if (lage == GUT && ms >= 1500) return tanz(t);
  if (lage == TANZEN) {
    if (mess.unruhe() > 2) { faulSeit = t; faul = false; } else if (t - faulSeit > 2500) faul = true;   // wer nur dasteht, wird angefeuert
    if (ms >= dauer) { neu(STARR, t); return STILLE; }
  }
  if (lage == STARR && ms > GNADE) {
    if (mess.unruhe() > ZAPPELT) { neu(RAUS, t); return ERWISCHT; }
    if (ms > GNADE + HALTEN) { runde++; if (runde > bestes) bestes = runde; neu(GUT, t); return GESCHAFFT; }
  }
  return NICHTS;
}

template <class D> void zeichne(D& d, uint32_t t, uint32_t anschlaege) {
  using namespace intern;
  char z[24];
  uint32_t ms = t - seit;
  if (lage == BEREIT) {
    if (bestes) snprintf(z, sizeof z, "Rekord: %d", bestes); else snprintf(z, sizeof z, "Musik aus:");
    FlitziSpiel::bereit(d, t, "Stopptanz", z, bestes ? "Stopps" : "stillhalten!", "Start: Musik!");
    return;
  }
  d.setFont(u8g2_font_helvB12_tf);
  if (lage == TANZEN) {
    namespace Q = FlitziQuiz::intern;
    if (anschlaege != Q::gezaehlt) { Q::gezaehlt = anschlaege; Q::schlug = t; }
    Q::figur(d, t, 28, anschlaege, 1);
    d.setFont(u8g2_font_helvB12_tf); FlitziSpiel::mitte(d, 91, 24, faul ? "Mehr!" : "Tanzen!");
    int h = (int)(fminf(1, mess.unruhe() / 8) * 60);      // je wilder, desto voller
    d.drawRFrame(60, 34, 64, 7, 3); if (h > 4) d.drawRBox(62, 36, h, 3, 1);
    snprintf(z, sizeof z, "Runde %d", runde + 1);
  } else if (lage == STARR) {
    d.drawBox(0, 0, 128, 64); d.setDrawColor(0);          // das Bild kippt um: das sieht man auch von der Seite
    d.setFont(u8g2_font_logisoso24_tf); FlitziSpiel::mitte(d, 64, 33, "STOPP!");
    int b = ms < GNADE ? 0 : (int)(116 * (ms - GNADE) / HALTEN);
    d.drawRFrame(4, 46, 120, 12, 4); if (b > 6) d.drawRBox(6, 48, b, 8, 3);
    d.setDrawColor(1);
    return;
  } else if (lage == GUT) {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 1);
    d.setFont(u8g2_font_helvB12_tf); FlitziSpiel::mitte(d, 92, 28, runde ? "Super!" : "Los!");
    snprintf(z, sizeof z, runde ? "Stopps: %d" : "Gut festhalten!", runde);
  } else {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 0);
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, 92, 18, "Gewackelt!");
    d.setFont(u8g2_font_6x12_tf);
    snprintf(z, sizeof z, "%d Stopp%s", runde, runde == 1 ? "" : "s"); FlitziSpiel::mitte(d, 92, 34, z);
    FlitziSpiel::mitte(d, 64, 62, ms / 2000 & 1 ? "Start: noch mal" : "Weitergeben!");
    return;
  }
  d.setFont(u8g2_font_6x12_tf); FlitziSpiel::mitte(d, 92, 58, z);
}
}  // namespace FlitziTanz
