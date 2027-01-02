// FlitziStoppuhr: die Rechnung hinter dem Forscher-Werkzeug „Stoppuhr“. Man startet und stoppt sie selbst.
//
//   uhr.start(ms);  uhr.stopp(ms);  uhr.start(ms);          // nach dem Stoppen läuft sie dort weiter
//   uhr.runde(ms);                                          // merkt sich eine Zwischenzeit
//
// Kennt kein Display, lässt sich also am Computer prüfen. Das Bild steht in FlitziForscherBild.h, die Knöpfe verteilt FlitziForschen.h.
#pragma once
#include <stdint.h>
#include <stdio.h>

class FlitziStoppuhr {
  uint32_t vorher = 0, seit = 0;                             // Zeit bis zum letzten Stopp und der letzte Start
  uint32_t rundenstart = 0, letzte = 0;                      // beides in der Zeit dieser Uhr
  int fertige = 0;
  bool an = false;

 public:
  void start(uint32_t ms) { if (!an) { an = true; seit = ms; } }
  void stopp(uint32_t ms) { vorher = dauer(ms); an = false; }
  uint32_t dauer(uint32_t ms) const { return an ? vorher + (ms - seit) : vorher; }
  void runde(uint32_t ms) { const uint32_t jetzt = dauer(ms); letzte = jetzt - rundenstart; rundenstart = jetzt; fertige++; }
  // Läuft sie, zählt die letzte fertige Runde. Gestoppt ist auch die angefangene zu Ende
  bool hatRunden() const { return fertige; }
  int rundennummer() const { return an ? fertige : fertige + 1; }
  uint32_t rundenzeit() const { return an ? letzte : vorher - rundenstart; }

  // „12,3 s“, „1:02,3“ oder „1:02:03“, mit Hundertsteln „12,34 s“. Schneidet ab wie jede Stoppuhr: 59,99 wird nicht 60,0
  static void text(char* t, size_t n, uint32_t ms, bool hundertstel) {
    const unsigned s = ms / 1000, rest = hundertstel ? ms % 1000 / 10 : ms % 1000 / 100;
    const int stellen = hundertstel ? 2 : 1;
    if (s < 60) snprintf(t, n, "%u,%0*u s", s, stellen, rest);
    else if (s < 3600) snprintf(t, n, "%u:%02u,%0*u", s / 60, s % 60, stellen, rest);
    else snprintf(t, n, "%u:%02u:%02u", s / 3600, s / 60 % 60, s % 60);
  }
};
