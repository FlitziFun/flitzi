// FlitziStart: Start, Pause und Ende einer Fahrt. Der Startknopf startet, macht Pause und fährt fort, der Stoppknopf beendet.
//
//   FlitziStart::Ereignis e = start.knopf(ms, weitWeg);    // Startknopf kurz gedrückt
//   e = start.ende();                                      // Stoppknopf kurz gedrückt
//   e = start.lauf(ms, lage);                              // in loop()
//   start.vorlauf = 5000;                                 // so lange zählt er vor dem Start und dem Weiterfahren herunter, 0: gar nicht
//   if (start.zaehlt) zeichne(start.rest(ms));             // noch so viele Sekunden
// Hier steht nur, was wann passiert. Schreiben, Piepen und Zeichnen macht der Sketch.
//
// Vergessen? Fährt er los, ohne dass jemand gestartet hat, kommt einmal ERINNERN. Steht er lange, macht er von selbst
// Rast und fährt beim Losfahren fort. Nach 30 Minuten Rast oder 2 Stunden Pause ist die Fahrt zu Ende.
// Wird er beim Wandern oder Laufen schneller als 25 km/h, sitzt er im Auto: Pause.
// Fährt jemand los, bevor der Countdown zu Ende ist, geht es sofort los. Noch ein Druck auf den Startknopf bricht ihn ab.
#pragma once
#include <stdint.h>

namespace FlitziStart {
enum Zustand { BEREIT, WARTET, LAEUFT, RAST, PAUSE };       // WARTET: gestartet, aber das GPS weiß noch nicht, wo er ist
enum Ereignis { NICHTS, WARTEN, START, ANHALTEN, AUTO, WEITER, NEU, ENDE, ABBRUCH, ERINNERN, ZAEHLEN };   // NEU: anderswo weitergefahren, das ist eine neue Fahrt

struct Lage {
  float v, sicher;                                          // km/h: gemessen und verlässlich
  bool ort;                                                 // GPS weiß, wo er ist
  bool weitWeg;                                             // weit von der Stelle entfernt, an der er angehalten hat
  bool zuFuss;                                              // Wandern oder Laufen gewählt
  float losAb, stehtUnter;                                  // km/h
  uint32_t rastNach;                                        // so lange stehen: Rast
};

struct Fahrt {
  static const uint32_t RAST_ENDE = 1800000, PAUSE_ENDE = 7200000;
  Zustand z = BEREIT;
  uint32_t seit = 0, steht = 0, schnell = 0;
  uint32_t vorlauf = 0, zaehlt = 0;                         // Countdown: wie lange, und seit wann er läuft (0: keiner)
  bool erinnert = false;

  bool offen() const { return z >= LAEUFT; }
  bool haelt() const { return z == RAST || z == PAUSE; }

  int rest(uint32_t ms) const { return ms - zaehlt >= vorlauf ? 0 : (vorlauf - (ms - zaehlt) + 999) / 1000; }

  Ereignis knopf(uint32_t ms, bool weitWeg) {
    if (zaehlt) { zaehlt = 0; if (z == WARTET) z = BEREIT; return ABBRUCH; }   // in der Pause bleibt es bei der Pause
    if (z == BEREIT) { z = WARTET; return WARTEN; }
    if (z == WARTET) { z = BEREIT; return ABBRUCH; }
    if (z == LAEUFT) { z = PAUSE; seit = ms; return ANHALTEN; }
    if (vorlauf && !weitWeg) return zaehle(ms);             // weit weg beginnt eine neue Fahrt, die zählt selbst
    return weiter(weitWeg);
  }
  Ereignis ende() {
    Zustand alt = z;
    z = BEREIT; steht = schnell = zaehlt = 0; erinnert = true;
    return alt >= LAEUFT ? ENDE : alt == WARTET ? ABBRUCH : NICHTS;
  }
  Ereignis lauf(uint32_t ms, const Lage& l) {
    if (!ms) ms = 1;                                        // 0 heißt: läuft nicht
    if (zaehlt && haelt()) return l.sicher > l.losAb || !rest(ms) ? weiter(false) : NICHTS;
    if (l.v < l.stehtUnter) { if (!steht) steht = ms; } else steht = 0;
    bool lange = steht && ms - steht > l.rastNach;
    switch (z) {
      case BEREIT:
        if (lange) erinnert = false;                        // vor der nächsten Fahrt wieder
        if (l.sicher <= l.losAb) schnell = 0; else if (!schnell) schnell = ms;
        if (!erinnert && schnell && ms - schnell > 3000) { erinnert = true; return ERINNERN; }
        return NICHTS;
      case WARTET:
        if (!zaehlt && !l.ort) return NICHTS;
        if (vorlauf && l.sicher <= l.losAb) {
          if (!zaehlt) return zaehle(ms);
          if (rest(ms)) return NICHTS;
        }
        z = LAEUFT; steht = zaehlt = 0;
        return START;
      case LAEUFT:
        if (l.zuFuss && l.sicher > 25) { z = PAUSE; seit = ms; return AUTO; }
        if (lange) { z = RAST; seit = ms; return ANHALTEN; }
        return NICHTS;
      case RAST:
        if (ms - seit > RAST_ENDE) return ende();
        return l.v > l.losAb && l.ort ? weiter(l.weitWeg) : NICHTS;
      case PAUSE:
        return ms - seit > PAUSE_ENDE ? ende() : NICHTS;
    }
    return NICHTS;
  }

 private:
  Ereignis zaehle(uint32_t ms) { zaehlt = ms ? ms : 1; return ZAEHLEN; }
  Ereignis weiter(bool weitWeg) { z = weitWeg ? WARTET : LAEUFT; steht = zaehlt = 0; return weitWeg ? NEU : WEITER; }
};
}  // namespace FlitziStart
