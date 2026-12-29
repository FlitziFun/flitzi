// FlitziDuell – das Spiel Knopf-Duell: zwei Kinder, zwei Knöpfe. Wer nach dem Piep zuerst drückt, bekommt den Punkt.
//
//   FlitziDuell::an(); FlitziDuell::aus();     // Spiel gewählt oder verlassen: hört auf beide Knöpfe
//   FlitziDuell::druecke(millis());            // Startknopf: los
//   switch (FlitziDuell::weiter(millis(), stoppOffen, startOffen)) …
//   FlitziDuell::zeichne(oled, millis());
// Wer zuerst war, merkt sich der Chip im Moment des Drucks. Das Bild und der Ton bremsen also niemanden aus.
// Zu früh gedrückt: Punkt für den anderen. Wer zuerst drei Punkte hat, gewinnt.
#pragma once

#include "FlitziSpiel.h"

namespace FlitziDuell {
enum Stand : uint8_t { BEREIT, HAENDE, WARTEN, JETZT, PUNKT, SIEG };
enum Ereignis : uint8_t { NICHTS, PIEP, TREFFER, ZU_FRUEH, GLEICH, GEWONNEN, NIEMAND };
static const int ZUM_SIEG = 3;

namespace intern {
static volatile uint32_t wann[2] = {0, 0};               // wann gedrückt wurde: 0 Stoppknopf, 1 Startknopf
static Stand lage = BEREIT;
static uint32_t seit = 0, dauer = 0, reaktion = 0;
static int punkte[2] = {0, 0}, wer = -1;
static Ereignis zuletzt = NICHTS;
static bool offen = false;
static FlitziSpiel::Zufall zufall;
inline void neu(Stand s, uint32_t t) { lage = s; seit = t; }
inline Ereignis punkt(int fuer, Ereignis e, uint32_t t) { wer = fuer; if (fuer >= 0) punkte[fuer]++; zuletzt = e; neu(PUNKT, t); return e; }
}  // namespace intern

inline void meldet(int knopf, uint32_t t) { if (!intern::wann[knopf]) intern::wann[knopf] = t | 1; }
inline Stand stand() { return intern::lage; }
inline bool laeuft() { return intern::lage != BEREIT && intern::lage != SIEG; }   // so lange gehört auch der Stoppknopf dem Spiel
inline void stopp() { intern::lage = BEREIT; }

inline void druecke(uint32_t t) {
  using namespace intern;
  if (laeuft() || (lage == SIEG && t - seit < 1200)) return;
  zufall.ruehre(t); punkte[0] = punkte[1] = 0; neu(HAENDE, t);
}

// stoppZu, startZu: Ist der Knopf gerade gedrückt?
inline Ereignis weiter(uint32_t t, bool stoppZu, bool startZu) {
  using namespace intern;
  bool zu = stoppZu || startZu;
  uint32_t ms = t - seit;
  switch (lage) {
    case HAENDE:                                        // erst, wenn beide Knöpfe eine Weile offen sind
      if (zu) seit = t;
      else if (ms > 1500) { wann[0] = wann[1] = 0; dauer = 1500 + zufall.bis(4501); neu(WARTEN, t); }
      return NICHTS;
    case WARTEN:
      if (wann[0] || wann[1]) {
        if (wann[0] && wann[1]) return punkt(-1, GLEICH, t);
        return punkt(wann[0] ? 1 : 0, ZU_FRUEH, t);
      }
      if (ms < dauer) return NICHTS;
      neu(JETZT, t); return PIEP;
    case JETZT: {
      if (!wann[0] && !wann[1]) { if (ms > 8000) { lage = BEREIT; return NIEMAND; } return NICHTS; }
      if (!wann[0] != !wann[1] && t - (wann[0] ? wann[0] : wann[1]) < 8) return NICHTS;   // ganz knapp: auf den anderen warten
      int32_t a = wann[0] ? (int32_t)(wann[0] - seit) : 99999, b = wann[1] ? (int32_t)(wann[1] - seit) : 99999;
      int32_t erste = a < b ? a : b;
      if (erste < 60) return punkt(a < b ? 1 : 0, ZU_FRUEH, t);          // so schnell ist niemand: Das war geraten
      reaktion = erste;
      if (a - b < 6 && b - a < 6) return punkt(-1, GLEICH, t);
      return punkt(a < b ? 0 : 1, TREFFER, t);
    }
    case PUNKT:
      if (zu || ms < 2400) return NICHTS;
      if (wer >= 0 && punkte[wer] >= ZUM_SIEG) { neu(SIEG, t); return GEWONNEN; }
      neu(HAENDE, t); return NICHTS;
    default: return NICHTS;
  }
}

template <class D> void zeichne(D& d, uint32_t t) {
  using namespace intern;
  if (lage == BEREIT) { FlitziSpiel::bereit(d, t, "Knopf-Duell", "Ein Kind,", "ein Knopf", "Start: los!"); return; }
  char z[28];
  if (lage == JETZT) {
    d.drawBox(0, 0, 128, 64); d.setDrawColor(0);
    d.setFont(u8g2_font_logisoso24_tf); FlitziSpiel::mitte(d, 64, 44, "JETZT!");
    d.setDrawColor(1); return;
  }
  for (int i = 0; i < 2; i++) {                           // links der Stoppknopf, rechts der Startknopf
    int cx = i ? 108 : 20;
    if (i) FlitziSpiel::start(d, cx, 10, 6); else FlitziSpiel::stopp(d, cx, 10, 6);
    snprintf(z, sizeof z, "%d", punkte[i]);
    bool an = lage == HAENDE || lage == WARTEN || i != wer || t / 200 & 1;   // beim Punkt blinkt die Zahl
    d.setFont(u8g2_font_logisoso24_tn); if (an) FlitziSpiel::mitte(d, cx, 46, z);
  }
  if (lage == SIEG) FlitziGesicht::kopf(d, t, 64, 27, 0.7f, 1); else FlitziGesicht::kopf(d, t, 64, 27, 0.7f, lage == PUNKT && zuletzt == TREFFER ? 1 : 0);
  d.setDrawColor(0); d.drawBox(0, 52, 128, 12); d.setDrawColor(1);
  d.setFont(u8g2_font_6x12_tf);
  if (lage == HAENDE) snprintf(z, sizeof z, "Finger bereit!");
  else if (lage == WARTEN) snprintf(z, sizeof z, "Warten …");
  else if (lage == SIEG) snprintf(z, sizeof z, (t - seit) / 2000 & 1 ? "Start: noch mal" : "Gewonnen!");
  else if (zuletzt == TREFFER) snprintf(z, sizeof z, "%d,%02d Sekunden!", (int)(reaktion / 1000), (int)(reaktion / 10 % 100));
  else snprintf(z, sizeof z, zuletzt == GLEICH ? "Gleich schnell!" : "Zu früh gedrückt!");
  if (lage == WARTEN) { d.setFont(u8g2_font_6x10_tf); snprintf(z, sizeof z, "Warten..."); }
  FlitziSpiel::mitte(d, 64, 62, z);
}
}  // namespace FlitziDuell

#if defined(ARDUINO) && defined(ESP32)
#include <Arduino.h>
namespace FlitziDuell {
namespace intern {
static void IRAM_ATTR stoppIsr() { if (!wann[0]) wann[0] = (uint32_t)(esp_timer_get_time() / 1000) | 1; }
static void IRAM_ATTR startIsr() { if (!wann[1]) wann[1] = (uint32_t)(esp_timer_get_time() / 1000) | 1; }
static bool hoert = false;
}
inline void an() {
  if (intern::hoert) return;
  intern::hoert = true;
  attachInterrupt(digitalPinToInterrupt(D8), intern::stoppIsr, FALLING);
  attachInterrupt(digitalPinToInterrupt(D3), intern::startIsr, FALLING);
}
inline void aus() {
  stopp();
  if (!intern::hoert) return;
  intern::hoert = false;
  detachInterrupt(digitalPinToInterrupt(D8)); detachInterrupt(digitalPinToInterrupt(D3));
}
}  // namespace FlitziDuell
#endif
