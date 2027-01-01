// FlitziTanz – das Spiel Stopptanz: Flitzi spielt Musik, ihr tanzt mit ihm in der Hand. Stoppt die Musik, heißt es stillhalten.
//
//   FlitziTanz::druecke(millis());             // Startknopf: los
//   FlitziTanz::fuehle(ax, ay, az, millis());
//   switch (FlitziTanz::weiter(millis())) …    // MUSIK: Lied starten, STILLE: Lied aus, ERWISCHT, GESCHAFFT
//   FlitziTanz::zeichne(oled, millis(), FlitziKlavier::viertel(), FlitziKlavier::viertelWeit());
// Vier Lieder sind selbst geschrieben. Die anderen Melodien sind frei: Die Komponisten sind über 70 Jahre tot, oder es sind alte Volkslieder.
#pragma once

#include "FlitziBewegung.h"
#include "FlitziQuiz.h"
#include "FlitziSpiel.h"

namespace FlitziTanz {
enum Stand : uint8_t { BEREIT, TANZEN, STARR, GUT, RAUS };
enum Ereignis : uint8_t { NICHTS, MUSIK, STILLE, GESCHAFFT, ERWISCHT };
static const uint32_t GNADE = 900, HALTEN = 3000;      // so lange darf man noch ausschwingen, so lange muss man stillhalten
static const float ZAPPELT = 1.5f, TANZT = 2;           // m/s²: so viel Wackeln stört beim Stillhalten, ab so viel gilt es als Tanzen
static const uint32_t VOLL = 6000, JE_PUNKT = 600;      // ms Tanzen: so lange, bis der Balken voll ist, und so lange für einen Punkt
static const int FUERS_STILLHALTEN = 5;                // Extrapunkte
static const uint32_t NIEMAND_DA = 60000;              // tanzt eine Minute lang keiner, ist Schluss

// takt: Schlagzeug, siehe FlitziKlavier::band(). tempo 0: Die Noten stehen als Klingelton da (FlitziMelodie), sonst wie in FlitziKlavier.
struct Lied { const char* takt; int tempo; const char* noten; };
static const Lied LIEDER[] = {
  {"K-h-S-h-K-h-S-hh", 124,   // Flitzi-Disco, selbst geschrieben
    "[Am] A4:2 -:1 A4:1 C5:2 E5:2 D5:2 C5:2 A4:2 G4:2 [F] A4:2 -:1 A4:1 C5:2 F5:2 E5:2 D5:2 C5:4 [C] G4:2 -:1 G4:1 C5:2 E5:2 G5:2 E5:2 D5:2 C5:2 [G] D5:2 -:1 D5:1 B4:2 D5:2 G5:4 -:4 "
    "[Am] A5:1 -:1 A5:1 -:1 E5:2 G5:2 A5:2 G5:2 E5:4 [F] F5:1 -:1 F5:1 -:1 C5:2 E5:2 F5:2 E5:2 C5:4 [C] E5:1 -:1 E5:1 -:1 C5:2 D5:2 E5:2 G5:2 E5:4 [G] D5:2 E5:2 D5:2 B4:2 G4:4 -:4 "},
  {"K-K-S--KK-K-S-hh", 138,   // Roboter-Rock, selbst geschrieben
    "[E] E4:2 E4:2 G4:2 E4:2 A4:2 E4:2 Bb4:1 A4:1 G4:2 [E] E4:2 E4:2 G4:2 E4:2 D5:2 B4:2 G4:4 [A] A4:2 A4:2 C5:2 A4:2 D5:2 A4:2 Eb5:1 D5:1 C5:2 [E] E4:2 E4:2 G4:2 B4:2 E5:4 -:4 "
    "[C] E5:4 G5:2 E5:2 C5:4 -:4 [D] F#5:4 A5:2 F#5:2 D5:4 -:4 [E] G5:2 E5:2 B4:2 E5:2 G5:2 E5:2 B4:2 G4:2 [E] E4:1 E4:1 -:2 E4:1 E4:1 -:2 E5:4 -:4 "},
  {"K--hS-hK-hK-S-h-", 108,   // Weltraum-Funk, selbst geschrieben
    "[Dm] D5:1 -:2 D5:1 F5:2 D5:1 C5:1 A4:2 -:2 C5:2 D5:2 [Dm] D5:1 -:2 D5:1 F5:2 G5:1 F5:1 D5:4 -:4 [G] B4:1 -:2 B4:1 D5:2 B4:1 A4:1 G4:2 -:2 B4:2 D5:2 [A] C#5:2 E5:2 A5:2 G5:1 E5:1 C#5:4 -:4 "
    "[Bb] F5:3 D5:1 Bb4:4 D5:2 F5:2 G5:4 [C] E5:3 G5:1 C5:4 E5:2 G5:2 A5:4 [Dm] A5:1 -:1 A5:1 G5:1 F5:2 D5:2 F5:1 -:1 F5:1 E5:1 D5:2 C5:2 [Dm] D5:2 A4:2 C5:2 A4:2 D5:4 -:4 "},
  {"K-hKS-hKK-hKS-hh", 128,   // Hüpf-Samba, selbst geschrieben
    "[C] G4:2 C5:1 E5:3 D5:2 C5:2 E5:4 G5:2 [Am] A5:3 G5:1 E5:2 C5:2 D5:2 E5:4 -:2 [F] A4:2 C5:1 F5:3 E5:2 D5:2 F5:4 A5:2 [G] G5:3 F5:1 D5:2 B4:2 G4:4 -:4 "
    "[C] E5:1 E5:1 -:1 E5:1 G5:2 E5:2 C5:2 -:2 G5:4 [F] F5:1 F5:1 -:1 F5:1 A5:2 F5:2 C5:2 -:2 A5:4 [G] G5:1 G5:1 -:1 G5:1 B5:2 G5:2 D5:2 F5:2 D5:4 [C] C5:2 E5:2 G5:2 E5:2 C6:4 -:4 "},
  {"KhS-", 0, "Can-Can:d=8,o=5,b=170:2c,d,f,e,d,4g,4g,g,a,e,f,4d,4d,d,f,e,d,c,c6,b,a,g,f,e,d,4c"},
  {"K-h-S-h-", 0, "Old MacDonald:d=4,o=5,b=170:g,g,g,d,e,e,2d,b,b,a,a,2g.,d,g,g,g,d,e,e,2d,b,b,a,a,1g"},
  {"K-h-S-hh", 0, "Yankee Doodle:d=8,o=5,b=110:g,g,a,b,g,b,4a,g,g,a,b,4g,4f#,g,g,a,b,c6,b,a,g,f#,d,e,f#,4g,4g"},
  {"KhShKhSh", 0, "Wilhelm Tell:d=16,o=5,b=140:d,d,8d,d,d,8d,d,d,8g,8a,8b,d,d,8d,d,d,8g,b,b,8a,8f#,8d,d,d,8d,d,d,8d,d,d,8g,8a,8b,g,b,4d6,c6,b,a,8g,8b,8g"},
  {"K-hKS-h-", 0, "La Cucaracha:d=8,o=5,b=130:c,c,c,4f.,4a,c,c,c,4f.,4a,p,4f,f,e,e,d,d,4c"},
  {"K-h-S-h-", 0, "Oh Susanna:d=4,o=5,b=170:8c,8d,e,g,g.,8a,g,e,c.,8d,e,e,d,c,2d.,8c,8d,e,g,g.,8a,g,e,c.,8d,e,e,d,d,1c"},
  {"K-h-S-h-", 0, "Bergkoenig:d=8,o=5,b=130:a4,b4,c,d,e,c,4e,d#,b4,4d#,d,a#4,4d,a4,b4,c,d,e,c,e,a,g,e,c,e,2g"},
};
static const int ANZAHL = sizeof LIEDER / sizeof *LIEDER;

// Alle acht Viertel kommt der nächste Tanz. Eine Pose: Körper, Kopf, Hände von der Schulter aus, Füße von der Mitte aus und wie hoch sie sind.
struct Pose { int8_t x, y, kopfX, kopfY, rechtsX, rechtsY, linksX, linksY, fussR, fussL, hochR, hochL; };
enum Art : uint8_t { GERADE, OFFENE_HAND, SCHNELL, KOPFSTAND };             // OFFENE_HAND: Ellbogen am Körper, Hände wie zwei Tabletts. SCHNELL: zwei Posen je Viertel. KOPFSTAND: siehe kopfkreisel()
struct Tanz { const char* name; Art art; uint8_t posen; Pose pose[8]; };
static const Tanz TAENZE[] = {
  {"Hüftschwung!", SCHNELL, 4, {{-6, 0, 3, 0, 17, 4, 24, 9, 6, -6, 0, 0}, {6, 0, -3, 0, -24, 9, -17, 4, 6, -6, 0, 0}, {-6, 0, 3, 0, 17, 4, 24, 9, 6, -6, 0, 0}, {6, 0, -3, 0, -24, 9, -17, 4, 6, -6, 0, 0}}},
  {"6 oder 7?", OFFENE_HAND, 2, {{-1, 0, -2, 0, 11, -5, -11, 7, 5, -5, 0, 0}, {1, 0, 2, 0, 11, 7, -11, -5, 5, -5, 0, 0}}},
  {"Wackelknie!", GERADE, 8, {{2, 3, 1, 0, -10, 9, 10, 3, 7, -7, 0, 0}, {-2, 0, -1, 0, -10, 3, 10, 9, 5, -5, 0, 0}, {2, 3, 1, 0, -10, 9, 10, 3, 7, -7, 0, 0}, {-2, 0, -1, 0, -10, 3, 10, 9, 5, -5, 0, 0},   // Hände übereinander
    {3, 0, 3, 0, 13, -13, -9, 6, 6, -6, 0, 0}, {-3, 0, -3, 0, 9, 6, -13, -13, 6, -6, 0, 0}, {6, 4, -2, 0, 3, -18, -9, 6, 5, -5, 0, 0}, {-6, 4, 2, 0, 3, -18, -9, 6, 5, -5, 0, 0}}},   // Daumen über die Schulter, Hand an die Stirn
  {"Hatschi!", GERADE, 4, {{0, 0, 0, 0, 8, 7, -8, 7, 5, -5, 0, 0}, {2, 3, 5, 3, 17, -15, 13, -8, 8, -6, 0, 0}, {0, 0, 0, 0, 8, 7, -8, 7, 5, -5, 0, 0}, {-2, 3, -5, 3, -13, -8, -17, -15, 6, -8, 0, 0}}},
  {"Zappelbein!", SCHNELL, 4, {{-3, -2, 0, 0, 5, -19, -10, 5, 17, -4, 7, 0}, {0, 0, 0, 0, 5, -19, -10, 8, 4, -4, 0, 0}, {3, -2, 0, 0, 5, -19, -10, 5, 4, -17, 0, 7}, {0, 0, 0, 0, 5, -19, -10, 8, 4, -4, 0, 0}}},
  {"Wildes Huhn!", SCHNELL, 4, {{0, 3, 3, 1, 12, -6, -12, -6, 8, -8, 0, 0}, {0, 1, -3, 0, 9, 6, -9, 6, 8, -8, 0, 4}, {0, 3, 3, 1, 12, -6, -12, -6, 8, -8, 0, 0}, {0, 1, -3, 0, 9, 6, -9, 6, 8, -8, 4, 0}}},
  {"Kasatschok!", SCHNELL, 4, {{-3, 6, 0, 0, -9, 4, 9, 4, 20, -5, 7, 0}, {0, 8, 0, 0, -9, 5, 9, 5, 6, -6, 0, 0}, {3, 6, 0, 0, -9, 4, 9, 4, 5, -20, 0, 7}, {0, 8, 0, 0, -9, 5, 9, 5, 6, -6, 0, 0}}},   // in der Hocke, die Beine fliegen
  {"Kopfkreisel!", KOPFSTAND, 1, {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}}},
  {"Hampelmann!", GERADE, 2, {{0, 3, 0, 0, 6, 10, -6, 10, 4, -4, 0, 0}, {0, -4, 0, 0, 9, -13, -9, -13, 12, -12, 0, 0}}},
  {"Discofinger!", GERADE, 2, {{3, 0, 3, 0, 12, -14, -7, 8, 8, -5, 0, 0}, {-2, 2, -2, 0, -9, 9, -7, 8, 8, -5, 0, 0}}},
  {"Roboter!", GERADE, 4, {{0, 0, 0, 0, 14, 0, -14, 0, 5, -5, 0, 0}, {0, 0, 0, 0, 14, -10, -14, 10, 5, -5, 0, 0}, {0, 0, 0, 0, 14, 0, -14, 0, 5, -5, 0, 0}, {0, 0, 0, 0, 14, 10, -14, -10, 5, -5, 0, 0}}},
  {"Luftsprung!", GERADE, 2, {{0, 5, 0, 0, 13, -3, -13, -3, 10, -10, 0, 0}, {0, -9, 0, 0, 10, -13, -10, -13, 6, -6, 9, 9}}}};
static const int TANZARTEN = sizeof TAENZE / sizeof *TAENZE;
static int ersterTanz = 0;                                      // jede Runde beginnt mit einem anderen
inline const Tanz& tanzart(uint32_t viertel) { return TAENZE[(viertel / 8 + ersterTanz) % TANZARTEN]; }
inline const Pose& pose(const Tanz& z, uint32_t viertel, int halb) { return z.pose[(z.art == SCHNELL ? viertel % 8 * 2 + halb : viertel % 8) % z.posen]; }


namespace intern {
static Stand lage = BEREIT;
static uint32_t seit = 0, dauer = 0, faulSeit = 0, getanzt = 0, zuletzt = 0;   // dauer und getanzt zählen nur Zeit, in der getanzt wird
static uint32_t starrViertel = 0;                       // in dieser Pose friert Flitzi beim Stopp ein
static float starrWeit = 0;
static int runde = 0, gesammelt = 0, bestes = 0, lied = 0;
static bool rekord = false;
static bool faul = false;
static FlitziBewegung::Messer mess;
static FlitziSpiel::Zufall zufall;
inline void neu(Stand s, uint32_t t) { lage = s; seit = t; }
inline Ereignis tanz(uint32_t t) {
  neu(TANZEN, t); faulSeit = zuletzt = t; faul = false; getanzt = 0;
  dauer = VOLL + 500 + zufall.bis(6001);                // ist der Balken voll, kommt der Stopp irgendwann in den nächsten Sekunden
  lied = (lied + 1 + zufall.bis(ANZAHL - 1)) % ANZAHL;
  ersterTanz = zufall.bis(TANZARTEN);
  return MUSIK;
}
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline bool laeuft() { return intern::lage == TANZEN || intern::lage == STARR || intern::lage == GUT; }
inline int punkte() { return intern::gesammelt; }
// Wie viel Schwung die Musik hat: 1 beim Tanzen. Steht das Kind still, sinkt er nach einer Sekunde langsam bis 0
inline float schwung(uint32_t t) {
  if (intern::lage != TANZEN || t - intern::faulSeit < 1000) return 1;
  return fmaxf(0, 1 - (t - intern::faulSeit - 1000) / 3000.0f);
}
inline const Lied& lied() { return LIEDER[intern::lied]; }
inline void naechstes() { intern::lied = (intern::lied + 1 + intern::zufall.bis(ANZAHL - 1)) % ANZAHL; }   // Lied zu Ende, aber es wird noch getanzt
inline void stopp() { intern::lage = BEREIT; }
inline void aus() { stopp(); intern::bestes = 0; }
inline void fuehle(float x, float y, float z, uint32_t ms) { intern::mess.fuehle(x, y, z, ms); }

inline void druecke(uint32_t t) {
  using namespace intern;
  if (laeuft() || (lage == RAUS && t - seit < 900)) return;
  zufall.ruehre(t); runde = gesammelt = 0; rekord = false;
  neu(GUT, t - 1500);                                   // gleich spielt die Musik
}

inline Ereignis weiter(uint32_t t) {
  using namespace intern;
  uint32_t ms = t - seit;
  if (lage == GUT && ms >= 1500) return tanz(t);
  if (lage == TANZEN) {
    // Nur Tanzen zählt: Es bringt Punkte, füllt den Balken und führt zum Stopp. Im Stehen passiert nichts, die Musik schläft nur ein.
    if (mess.unruhe() > TANZT) {
      const uint32_t vorher = getanzt / JE_PUNKT;
      getanzt += t - zuletzt; gesammelt += getanzt / JE_PUNKT - vorher;
      faulSeit = t; faul = false;
    } else if (t - faulSeit > 2000) faul = true;
    zuletzt = t;
    if (t - faulSeit > NIEMAND_DA) { if (gesammelt > bestes) bestes = gesammelt; neu(BEREIT, t); return STILLE; }
    if (getanzt >= dauer) { neu(STARR, t); return STILLE; }
  }
  if (lage == STARR && ms > GNADE) {
    if (mess.unruhe() > ZAPPELT) { neu(RAUS, t); rekord = gesammelt > bestes; if (rekord) bestes = gesammelt; return ERWISCHT; }
    if (ms > GNADE + HALTEN) { runde++; gesammelt += FUERS_STILLHALTEN; neu(GUT, t); return GESCHAFFT; }
  }
  return NICHTS;
}

// Breakdance: Flitzi zeichnet sich aufrecht, dann wird das Bild auf den Kopf gestellt. Darum muss das Display dafür noch leer sein.
// Arme, Beine und Gesicht wandern so, als ob er sich um sich selbst dreht: eine Runde in zwei Vierteln.
template <class D> void kopfkreisel(D& d, uint32_t t, uint32_t viertel, float weit) {
  namespace G = FlitziGesicht::intern;
  const float w = 3.14159f * (viertel % 2 + weit), breit = cosf(w), seitlich = sinf(w);
  const int x = 29, y = 41;
  d.setDrawColor(1);
  for (int seite = -1; seite <= 1; seite += 2) {                 // die Beine in der Grätsche
    float fx = x + seite * 17 * breit, fy = 56 + seite * 3 * seitlich;
    G::dick(d, x + seite * 3 * breit, y + 8, fx, fy, 0.8f);
    d.drawBox(lroundf(fx) - 2, lroundf(fy), 5, 2);
  }
  G::rumpf(d, t / 1000.0f, x, y, 0.8f);
  for (int seite = -1; seite <= 1; seite += 2) {                 // die Hände stützen am Boden
    float hx = x + seite * 19 * breit, hy = 7 + seite * 2 * seitlich;
    G::dick(d, x + seite * 5 * breit, y + 2, hx, hy, 0.8f); d.drawDisc(lroundf(hx), lroundf(hy), 2);
  }
  d.setDrawColor(0); d.drawBox(x - 12, 5, 24, 23); d.setDrawColor(1);
  FlitziGesicht::kopf(d, t, x, 16, 0.5f, 1);
  if (fabsf(seitlich) > 0.35f || breit < 0) {                    // von der Seite wandert das Gesicht hinaus, von hinten ist es weg
    d.setDrawColor(0); d.drawBox(x - 10, 9, 20, 15); d.setDrawColor(1);
    if (breit > 0) for (int seite = -1; seite <= 1; seite += 2) { int ax = x + lroundf(seitlich * 8) + seite * 3; if (abs(ax - x) < 9) d.drawBox(ax - 1, 12, 2, 4); }
  }
  uint8_t* b = d.getBufferPtr();
  auto kippe = [](uint8_t v) { v = v >> 4 | v << 4; v = (v & 0xCC) >> 2 | (v & 0x33) << 2; return (uint8_t)((v & 0xAA) >> 1 | (v & 0x55) << 1); };
  for (int s = 0; s < 128; s++) for (int z = 0; z < 4; z++) { uint8_t oben = b[z * 128 + s]; b[z * 128 + s] = kippe(b[(7 - z) * 128 + s]); b[(7 - z) * 128 + s] = kippe(oben); }
}

template <class D> void taenzer(D& d, uint32_t t, uint32_t viertel, float weit) {
  namespace G = FlitziGesicht::intern;
  const Tanz& z = tanzart(viertel);
  if (z.art == KOPFSTAND) return kopfkreisel(d, t, viertel, weit);
  const int halb = z.art == SCHNELL && weit >= 0.5f;
  const Pose &zu = pose(z, viertel, halb), &von = halb ? pose(z, viertel, 0) : pose(viertel && tanzart(viertel - 1).art != KOPFSTAND ? tanzart(viertel - 1) : z, viertel ? viertel - 1 : 0, 1);
  float p = z.art == SCHNELL ? (weit - halb * 0.5f) * 3 : weit * 2.4f;
  if (p > 1) p = 1;
  p = p * p * (3 - 2 * p);                                       // zackig auf den Schlag, dann kurz halten
  auto w = [&](int8_t Pose::*teil) { return von.*teil + (zu.*teil - von.*teil) * p; };
  const int cx = 29, boden = 60, x = cx + lroundf(w(&Pose::x)), y = 42 + lroundf(w(&Pose::y));
  d.setDrawColor(1);
  for (int seite = -1; seite <= 1; seite += 2) {
    float fx = cx + (seite > 0 ? w(&Pose::fussR) : w(&Pose::fussL)), fy = boden - (seite > 0 ? w(&Pose::hochR) : w(&Pose::hochL));
    float kx = (x + seite * 3 + fx) / 2 + seite * 2, ky = (y + 8 + fy) / 2;
    G::dick(d, x + seite * 3, y + 8, kx, ky, 0.8f); G::dick(d, kx, ky, fx, fy, 0.8f);
    d.drawBox(lroundf(fx) - (seite > 0 ? 1 : 3), lroundf(fy), 5, 2);
  }
  G::rumpf(d, t / 1000.0f, x, y, 0.8f);
  int kx = x + lroundf(w(&Pose::kopfX)), ky = y - 14 + lroundf(w(&Pose::kopfY));
  if (ky < 16) ky = 16;                                          // die Antenne bleibt im Bild
  d.setDrawColor(0); d.drawBox(kx - 12, ky - 11, 24, 23); d.setDrawColor(1);
  FlitziGesicht::kopf(d, t, kx, ky, 0.5f, weit < 0.4f ? 1 : 0);
  for (int seite = -1; seite <= 1; seite += 2) {                 // die Arme vor dem Kopf, sonst verschwinden sie beim Jubeln
    float ax = x + seite * 5, ay = y + 2, hx = ax + (seite > 0 ? w(&Pose::rechtsX) : w(&Pose::linksX)), hy = ay + (seite > 0 ? w(&Pose::rechtsY) : w(&Pose::linksY));
    if (z.art == OFFENE_HAND) {
      float ex = ax + seite * 5, ey = ay + 5;
      G::dick(d, ax, ay, ex, ey, 0.8f); G::dick(d, ex, ey, hx, hy, 0.8f);
      d.drawBox(lroundf(hx) - 3, lroundf(hy) - 1, 8, 2);
    } else { 
      G::dick(d, ax, ay, hx, hy, 0.8f);
      d.setDrawColor(0); d.drawDisc(lroundf(hx), lroundf(hy), 3);   // mit dunklem Rand, sonst verschwindet die Hand vor dem Bauch
      d.setDrawColor(1); d.drawDisc(lroundf(hx), lroundf(hy), 2);
    }
  }
}
// Discokugel mit Lichtern, die im Takt springen
template <class D> void disco(D& d, uint32_t t, uint32_t viertel) {
  d.drawLine(92, 0, 92, 3); d.drawDisc(92, 9, 6);
  d.setDrawColor(0);
  for (int k = 0; k < 6; k++) d.drawPixel(88 + (k * 3 + t / 150) % 9, 6 + k % 3 * 3);
  d.setDrawColor(1);
  static const int8_t LICHT[8][2] = {{70, 5}, {80, 16}, {104, 16}, {116, 6}, {64, 15}, {121, 16}, {76, 3}, {109, 4}};
  for (int k = viertel % 2; k < 8; k += 2) { int x = LICHT[k][0], y = LICHT[k][1]; d.drawLine(x - 1, y, x + 1, y); d.drawLine(x, y - 1, x, y + 1); }
}

inline void zahl(char* z, size_t lang) { snprintf(z, lang, "%d Punkt%s", intern::gesammelt, intern::gesammelt == 1 ? "" : "e"); }

// viertel: so viele Viertel der Musik sind vorbei, weit: 0 bis 1 bis zum nächsten
template <class D> void zeichne(D& d, uint32_t t, uint32_t viertel, float weit) {
  using namespace intern;
  char z[24];
  uint32_t ms = t - seit;
  if (lage == BEREIT) {
    if (bestes) snprintf(z, sizeof z, "Rekord: %d", bestes); else snprintf(z, sizeof z, "Musik aus:");
    FlitziSpiel::bereit(d, t, "Stopptanz", z, bestes ? "Punkte" : "stillhalten!", "Start: Musik!");
    return;
  }
  d.setFont(u8g2_font_helvB12_tf);
  if (lage == TANZEN) {
    starrViertel = viertel; starrWeit = weit;
    if (tanzart(viertel).art == KOPFSTAND) { starrViertel -= viertel % 2; starrWeit = 0; }   // nicht von hinten einfrieren, sonst ist das Gesicht weg
    taenzer(d, t, viertel, weit);
    disco(d, t, viertel);
    const char* ruf = faul ? "Tanzt mit!" : tanzart(viertel).name;   // so heißt der Tanz, zum Mitmachen
    d.setFont(u8g2_font_helvB10_tf); if (d.getUTF8Width(ruf) > 66) d.setFont(u8g2_font_helvB08_tf);
    FlitziSpiel::mitte(d, 92, 32, ruf);
    const bool voll = getanzt >= VOLL;                    // dann blinkt der Balken: Gleich kommt der Stopp
    int h = voll ? 60 : (int)(getanzt * 60 / VOLL);
    d.drawRFrame(60, 38, 64, 7, 3); if (h > 4 && (!voll || t / 200 & 1)) d.drawRBox(62, 40, h, 3, 1);
    if (tanzart(viertel).art == KOPFSTAND && !faul) {     // das soll kein Kind nachmachen
      d.setFont(u8g2_font_5x7_tf); FlitziSpiel::mitte(d, 92, 54, "Kann nur ich!"); FlitziSpiel::mitte(d, 92, 63, "Dreht euch!");
      return;
    }
    zahl(z, sizeof z);
  } else if (lage == STARR) {
    // Flitzi friert mitten im Tanz ein. Der Balken steht hell auf dunkel: Umgekehrt blieben an seinen runden Enden helle Streifen stehen.
    taenzer(d, seit, starrViertel, starrWeit);
    d.setDrawColor(1); d.drawRBox(59, 8, 66, 24, 4);
    d.setDrawColor(0); d.setFont(u8g2_font_helvB12_tf); FlitziSpiel::mitte(d, 92, 26, "STOPP!");
    d.setDrawColor(1);
    int b = ms < GNADE ? 0 : (int)(60 * (ms - GNADE) / HALTEN);
    d.drawRFrame(60, 38, 64, 7, 3); if (b > 4) d.drawRBox(62, 40, b, 3, 1);
    d.setFont(u8g2_font_6x12_tf); FlitziSpiel::mitte(d, 92, 58, "Stillhalten");
    return;
  } else if (lage == GUT) {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 1);
    d.setFont(u8g2_font_helvB12_tf); FlitziSpiel::mitte(d, 92, 28, runde ? "Super!" : "Los!");
    if (runde) { d.setFont(u8g2_font_6x12_tf); FlitziSpiel::mitte(d, 92, 44, "+5 Punkte"); zahl(z, sizeof z); }
    else snprintf(z, sizeof z, "Gut festhalten!");
  } else {
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, 0);
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, 92, 18, "Gewackelt!");
    d.setFont(u8g2_font_6x12_tf);
    zahl(z, sizeof z); FlitziSpiel::mitte(d, 92, 34, z);
    if (rekord) snprintf(z, sizeof z, "Rekord!"); else snprintf(z, sizeof z, "Rekord: %d", bestes);
    FlitziSpiel::mitte(d, 92, 48, z);
    FlitziSpiel::mitte(d, 64, 62, ms / 2000 & 1 ? "Start: noch mal" : "Weitergeben!");
    return;
  }
  d.setFont(u8g2_font_6x12_tf); FlitziSpiel::mitte(d, 92, 58, z);
}
}  // namespace FlitziTanz
