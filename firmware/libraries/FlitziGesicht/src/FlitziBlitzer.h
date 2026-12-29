// FlitziBlitzer: stoppt, wie schnell etwas über eine abgemessene Strecke flitzt, zum Beispiel ein ferngesteuertes Auto
//
//   FlitziBlitzer::an(speicher); FlitziBlitzer::aus();     // Blitzer gewählt oder verlassen
//   switch (FlitziBlitzer::knopf(millis())) …              // beim Drücken, nicht beim Loslassen: Start, Ziel, weiter
//   FlitziBlitzer::takt();                                 // in loop(): neue Strecke vom Handy
//   FlitziBlitzer::zeichne(oled, millis());                // statt des Tachos
// Gestoppt wird von Hand. Je länger die Strecke, desto weniger macht ein zu früher oder zu später Druck aus.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include "FlitziQuiz.h"

namespace FlitziBlitzer {
enum Ereignis { NICHTS, LOS, GEMESSEN, REKORD, UNSINN };
static const int KURZ = 10, LANG = 200;                // so lang darf die Strecke sein, in Metern
static const uint32_t ZU_LANG = 120000;                // so lange wartet er aufs Ziel
namespace intern {
enum Phase { BEREIT, MISST, FERTIG };
static Phase phase = BEREIT;
static int meter = 20;
static uint32_t los = 0, dauer = 0, zuletzt = 0;       // zuletzt: letzter Druck, 0: noch keiner
static float kmh = 0, rekord = 0;
static uint32_t schlagNr = 0;
static bool neuerRekord = false, aktiv = false;

inline void zahl(char* z, size_t n, float v, bool immer = false) {   // 7,4 und 23, mit Komma
  if (v < 9.95f || immer) { int h = lroundf(v * 10); snprintf(z, n, "%d,%d", h / 10, h % 10); }
  else snprintf(z, n, "%d", (int)lroundf(v));
}
}  // namespace intern

inline void halt() { if (intern::phase == intern::MISST) intern::phase = intern::BEREIT; }
inline float tempo() { return intern::kmh; }
inline int strecke() { return intern::meter; }
inline float sekunden() { return intern::dauer / 1000.0f; }
inline void strecke(int m) { intern::meter = m < KURZ ? KURZ : (m > LANG ? LANG : m); intern::phase = intern::BEREIT; }

// Beim Messen bleibt er wach und noch 5 Minuten danach, denn beim Warten liegt er still
inline bool wach(uint32_t ms) { return intern::phase == intern::MISST || (intern::zuletzt && ms - intern::zuletzt < 300000); }

inline Ereignis knopf(uint32_t ms) {
  using namespace intern;
  zuletzt = ms | 1;
  if (phase == BEREIT) { los = ms; phase = MISST; return LOS; }
  if (phase == FERTIG) { if (ms - los - dauer > 700) phase = BEREIT; return NICHTS; }   // gleich noch mal gedrückt: war ein Versehen
  dauer = ms - los;
  kmh = dauer ? meter * 3600.0f / dauer : 999;
  if (dauer < 300 || kmh > 150) { phase = BEREIT; return UNSINN; }                      // doppelt gedrückt
  phase = FERTIG;
  neuerRekord = kmh > rekord;
  if (!neuerRekord) return GEMESSEN;
  rekord = kmh;
  return REKORD;
}

inline bool abgelaufen(uint32_t ms) {                  // niemand hat im Ziel gedrückt
  if (intern::phase != intern::MISST || ms - intern::los < ZU_LANG) return false;
  intern::phase = intern::BEREIT;
  return true;
}

template <class D> void zeichne(D& d, uint32_t ms) {
  using namespace intern;
  using namespace FlitziQuiz::intern;
  char z[24], a[8];
  bool wechsel = (ms / 2500) & 1;
  d.setDrawColor(1);
  if (phase == FERTIG && neuerRekord) { if (ms - schlug > 260) { schlug = ms; schlagNr++; } figur(d, ms, 23, schlagNr, 1); }
  else figur(d, ms, 23, 0, 2);
  d.setDrawColor(0); d.drawBox(46, 0, 82, 52); d.setDrawColor(1);
  if (phase == BEREIT) {
    d.setFont(u8g2_font_6x12_tf); mittig(d, 87, 10, "Strecke");
    snprintf(z, sizeof z, "%d m", meter);
    d.setFont(u8g2_font_helvB18_tf); mittig(d, 87, 34, z);
    d.drawLine(56, 46, 118, 46);                         // Start- und Ziellinie
    for (int i = 0; i < 2; i++) { int x = i ? 118 : 56; d.drawLine(x, 40, x, 50); }
    int x = 60 + (ms / 40) % 48; d.drawBox(x, 41, 7, 3); d.drawPixel(x + 1, 44); d.drawPixel(x + 5, 44);
    d.setFont(u8g2_font_6x12_tf);
    if (wechsel && rekord > 0) { zahl(a, sizeof a, rekord); snprintf(z, sizeof z, "Rekord: %s km/h", a); mittig(d, 64, 62, z); }
    else mittig(d, 64, 62, "Start: Knopf drücken");
  } else if (phase == MISST) {
    d.setFont(u8g2_font_6x12_tf); mittig(d, 87, 10, "Zeit läuft");
    zahl(a, sizeof a, (ms - los) / 1000.0f, true);
    d.setFont(u8g2_font_logisoso24_tn); mittig(d, 87, 42, a);
    d.setFont(u8g2_font_6x12_tf); mittig(d, 64, 62, "Im Ziel: Knopf!");
  } else {
    zahl(a, sizeof a, kmh);
    d.setFont(u8g2_font_logisoso32_tn); mittig(d, 87, 34, a);
    d.setFont(u8g2_font_6x12_tf); mittig(d, 87, 48, "km/h");
    zahl(a, sizeof a, dauer / 1000.0f, true);
    snprintf(z, sizeof z, "%d m in %s s", meter, a);
    mittig(d, 64, 62, wechsel ? z : neuerRekord ? "Neuer Rekord!" : "Knopf: noch einmal");
  }
}
}  // namespace FlitziBlitzer

// ---------------------------------------------------------------- Auf dem ESP32
#if defined(ARDUINO) && defined(ESP32)
#include <Arduino.h>
#include <Preferences.h>

namespace FlitziBlitzer {
namespace intern {
static Preferences* fach = nullptr;
static void frage() { FlitziWeb::eingabe("Wie lang ist die Strecke? (10 bis 200 Meter)", String(meter)); }
}  // namespace intern

inline void an(Preferences& speicher) {
  using namespace intern;
  fach = &speicher;
  strecke(speicher.getInt("blitzM", 20));
  rekord = speicher.getFloat("blitz", 0);
  aktiv = true; zuletzt = millis() | 1;
  frage();
}
inline void aus() {
  halt();
  if (intern::aktiv) FlitziWeb::eingabe("");           // das Feld auf der Handy-Seite wieder weg
  intern::aktiv = false;
}
inline void merken() { if (intern::fach) intern::fach->putFloat("blitz", intern::rekord); }
inline void takt() {
  using namespace intern;
  if (!aktiv || !FlitziWeb::neueEingabe()) return;
  int n = FlitziWeb::eingegeben().toInt();
  if (n) { strecke(n); fach->putInt("blitzM", meter); zuletzt = millis() | 1; }
  frage();
}
}  // namespace FlitziBlitzer
#endif
