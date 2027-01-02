// FlitziSchall: die Rechnung hinter dem Forscher-Werkzeug „Schall“. Licht ist sofort da, der Schall kommt hinterher.
//
//   Gewitter:    ▶ beim Blitz, ▶ beim Donner. Die Zeit dazwischen ergibt die Kilometer, mehrere Blitze ergeben, wohin es zieht
//   Schalltempo: ▶ wenn man den Schlag sieht, ▶ wenn man ihn hört. Die Strecke durch die Zeit ergibt das Tempo
//
// Kennt kein Display, lässt sich also am Computer prüfen. Das Bild steht in FlitziSchallBild.h, die Knöpfe verteilt FlitziForschen.h.
// Flitzi sagt nie, dass ein Gewitter ungefährlich ist: Wer Donner hört, ist nah genug für einen Blitz.
#pragma once
#include <math.h>
#include <stdint.h>

namespace FlitziSchall {
static const float TEMPO = 340;                              // Meter je Sekunde, bei etwa 15 Grad. Kälte oder Hitze ändern daran höchstens 5 von 100

class Gewitter {
  static const int PLATZ = 6;
  static const uint32_t VORBEI = 30 * 60000UL;               // so lange ohne Donner: Der nächste gehört zu einem neuen Gewitter
  static constexpr float DEUTLICH = 1.5f;                    // Kilometer. Blitze schlagen kreuz und quer ein, weniger sagt nichts
  float weit[PLATZ];
  uint32_t wann[PLATZ];
  int n = 0;

 public:
  enum Zug { UNKLAR, NAEHER, WEG, GLEICH };
  static const int BRAUCHT = 3;                              // so viele Blitze, bevor er etwas dazu sagt
  static float kilometer(uint32_t dauer) { return dauer * TEMPO / 1e6f; }
  void donner(uint32_t dauer, uint32_t ms) {
    if (n && ms - wann[n - 1] > VORBEI) n = 0;
    if (n == PLATZ) { for (int i = 1; i < n; i++) { weit[i - 1] = weit[i]; wann[i - 1] = wann[i]; } n--; }
    weit[n] = kilometer(dauer); wann[n++] = ms;
  }
  bool laeuft(uint32_t ms) const { return n && ms - wann[n - 1] <= VORBEI; }
  int anzahl() const { return n; }
  float letzter() const { return n ? weit[n - 1] : 0; }
  // Eine Gerade durch alle Blitze: Wie viel näher oder weiter ist es vom ersten bis zum letzten geworden?
  Zug zug() const {
    if (n < BRAUCHT) return UNKLAR;
    float mt = 0, mw = 0, oben = 0, unten = 0;
    for (int i = 0; i < n; i++) { mt += (wann[i] - wann[0]) / 1000.0f / n; mw += weit[i] / n; }
    for (int i = 0; i < n; i++) { const float t = (wann[i] - wann[0]) / 1000.0f - mt; oben += t * (weit[i] - mw); unten += t * t; }
    const float anders = unten > 0 ? oben / unten * (wann[n - 1] - wann[0]) / 1000.0f : 0;
    return anders <= -DEUTLICH ? NAEHER : anders >= DEUTLICH ? WEG : GLEICH;
  }
};

class Tempo {
  float summe = 0;                                           // Sekunden aller Versuche
  int n = 0;

 public:
  static const int KURZ = 100, LANG = 600, SCHRITT = 50;     // Meter
  int meter = 200;                                           // darunter ist die eigene Reaktion fast so lang wie der Weg vom Schall
  void neu() { summe = 0; n = 0; }
  void mehr() { meter = meter >= LANG ? KURZ : meter + SCHRITT; neu(); }
  void knall(uint32_t dauer) { summe += dauer / 1000.0f; n++; }
  int anzahl() const { return n; }
  float sekunden() const { return n ? summe / n : 0; }       // im Mittel
  int meterJeSekunde() const { return n ? (int)lroundf(meter / sekunden()) : 0; }
  // So kennen Kinder es vom Tacho. Auf Zehner gerundet, genauer stoppt niemand; mehr als vier Stellen passen nicht aufs Display
  int kmh() const { const long z = n ? lroundf(meter / sekunden() * 0.36f) * 10 : 0; return z > 9990 ? 9990 : (int)z; }
};

// Der Ablauf: erst aussuchen, dann stoppen. ▶ und ■ kommen hier an
class Werkzeug {
  static const uint32_t ZU_KURZ = 120;                       // Millisekunden, so schnell drückt niemand zweimal mit Absicht
  static constexpr uint32_t ZU_LANG[] = {60000, 4000};                         // Donner hört man höchstens 16 km weit, das sind 47 Sekunden. Der Schlag braucht keine 2
  static const uint32_t HINWEIS = 2500;
  uint32_t ab = 0, seit = 0, dauer0 = 0, panne0 = 0;
  const char* grund = nullptr;

  bool hatErgebnis(uint32_t ms) const { return art == GEWITTER ? gewitter.laeuft(ms) : tempo.anzahl() > 0; }
  void verwerfen(const char* warum, uint32_t ms) { grund = warum; panne0 = ms; seite = hatErgebnis(ms) ? ERGEBNIS : BEREIT; seit = ms; }

 public:
  enum Art { GEWITTER, SCHALLTEMPO, ZURUECK, ARTEN };
  enum Seite { AUSSUCHEN, STRECKE, BEREIT, ZAEHLT, ERGEBNIS };
  int art = GEWITTER;
  Seite seite = AUSSUCHEN;
  Gewitter gewitter;
  Tempo tempo;

  void oeffne(uint32_t ms) { seite = AUSSUCHEN; art = GEWITTER; grund = nullptr; seit = ms; }   // das Gewitter von eben bleibt gemerkt
  bool suchtAus() const { return seite == AUSSUCHEN || seite == STRECKE; }
  void weiter(uint32_t ms) { if (seite == AUSSUCHEN) art = (art + 1) % ARTEN; else if (seite == STRECKE) tempo.mehr(); seit = ms; }
  uint32_t ruht(uint32_t ms) const { return ms - seit; }     // so lange hat niemand gedrückt
  uint32_t gestoppt(uint32_t ms) const { return seite == ZAEHLT ? ms - ab : dauer0; }
  bool gestopptGilt(uint32_t ms) const { return seite == ERGEBNIS && !panne(ms); }   // gleich nach dem Druck: Es war kein Versehen
  const char* panne(uint32_t ms) const { return grund && ms - panne0 < HINWEIS ? grund : nullptr; }

  // false: „Zurück“ war ausgesucht
  bool start(uint32_t ms) {
    seit = ms;
    switch (seite) {
      case AUSSUCHEN:
        if (art == ZURUECK) return false;
        if (art == SCHALLTEMPO) { tempo.neu(); seite = STRECKE; } else seite = gewitter.laeuft(ms) ? ERGEBNIS : BEREIT;
        return true;
      case STRECKE: seite = BEREIT; return true;
      case BEREIT: case ERGEBNIS: grund = nullptr; ab = ms; seite = ZAEHLT; return true;   // auch nach einem Ergebnis zählt gleich der nächste Blitz
      case ZAEHLT:
        if (ms - ab < ZU_KURZ) { verwerfen("Zu schnell!", ms); return true; }
        dauer0 = ms - ab;
        if (art == GEWITTER) gewitter.donner(dauer0, ms); else tempo.knall(dauer0);
        seite = ERGEBNIS;
    }
    return true;
  }
  // Blättert, verwirft oder geht einen Schritt zurück
  void stopp(uint32_t ms) {
    if (suchtAus()) weiter(ms);
    else if (seite == ZAEHLT) verwerfen("Zählt nicht", ms);
    else { seite = AUSSUCHEN; seit = ms; }
  }
  void zeitLaeuft(uint32_t ms) { if (seite == ZAEHLT && ms - ab > ZU_LANG[art]) verwerfen("Nichts gehört", ms); }
};
}  // namespace FlitziSchall
