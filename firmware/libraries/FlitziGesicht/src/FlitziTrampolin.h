// FlitziTrampolin: zählt Sprünge auf dem Trampolin und merkt, wie viele davon ohne Pause kommen (die Serie).
//
//   FlitziTrampolin::Zaehler huepfer;  huepfer.amKind = false;     // außen am Trampolin oder am Kind
//   int neu = huepfer.fuehle(ax, ay, az, flugMs, millis());        // bei jeder Messung, neue Sprünge: 0, 1 oder 2
//   FlitziTrampolin::Runde runde;  runde.dazu(neu);  if (huepfer.pause(millis())) runde.riss();
//
// Außen am Rahmen oder an der Netzstange spürt er jede Landung als Ruck. Wie stark, ist bei jedem Trampolin anders. Deshalb
// merkt er sich, wie kräftig die letzten Landungen waren, und zählt, was ähnlich stark ist. Am Kind zählt die Zeit in der Luft
// (FlitziFlug.h), daraus kommt auch die ungefähre Höhe. Ein einzelner Ruck ist noch kein Hüpfen: Erst mit dem zweiten zählt er beide.
// Die Schwellen sind geschätzt und noch auf keinem echten Trampolin ausprobiert.
#pragma once
#include <math.h>
#include <stdint.h>

namespace FlitziTrampolin {
static const uint32_t RISS = 3000;                         // so lange kein Sprung: Die Serie ist gerissen
static const uint32_t MAHNEN = 1700;                       // ab hier sagt er: weiterhüpfen!
static const int LUFT_MIN = 200;                           // kürzer in der Luft ist ein Schritt, kein Sprung (ms)

class Zaehler {
  float mx = 0, my = 0, mz = 9.8f, stark = 0;              // Schwerkraft ohne Wackeln, Stärke der letzten Landungen
  float ruck = 0, gipfel = 0;                              // gipfel: das Stärkste seit der letzten Landung
  uint32_t vorher = 0, ruhigAb = 0;
  bool bereit = true, wartet = false, da = false;          // wartet: ein Ruck war da, der zweite fehlt noch

 public:
  bool amKind = false;
  uint32_t letzter = 0;                                    // wann er zuletzt gelandet ist, 0: noch nie
  int takt = 900;                                          // von Landung zu Landung (ms)
  int luft = 0;                                            // so lange war er zuletzt in der Luft (ms), nur am Kind

  int fuehle(float ax, float ay, float az, int flugMs, uint32_t ms) {
    float dt = vorher ? (ms - vorher) / 1000.0f : 0;
    if (dt > 0.1f) dt = 0.1f;
    vorher = ms;
    if (!da) { da = true; mx = ax; my = ay; mz = az; }
    if (amKind) return flugMs >= LUFT_MIN && ms - letzter > 300 ? (luft = flugMs, landung(ms)) : 0;
    luft = 0;
    float k = dt / 1.5f;                                   // langsam mitgehen: hängt er schief, stört das nicht
    mx += (ax - mx) * k; my += (ay - my) * k; mz += (az - mz) * k;
    float d = sqrtf((ax - mx) * (ax - mx) + (ay - my) * (ay - my) + (az - mz) * (az - mz));
    ruck += (d - ruck) * (d > ruck ? fminf(1, dt / 0.02f) : fminf(1, dt / 0.09f));   // schnell hinauf, langsam hinunter
    if (letzter && ms - letzter > RISS) stark -= stark * fminf(1, dt / 4);            // danach darf auch jemand Leichteres hüpfen
    if (ms - ruhigAb < 420 || ruck > gipfel) gipfel = fmaxf(gipfel, ruck);
    float ab = fmaxf(0.5f, (bereit ? stark : fmaxf(stark, gipfel)) * 0.5f);
    if (!bereit && ruck < ab) { bereit = true; stark = stark ? stark + (gipfel - stark) * 0.5f : gipfel; ab = fmaxf(0.5f, stark * 0.6f); }
    if (!bereit || ruck < ab || ms - ruhigAb < 420) return 0;                         // Nachwackeln zählt nicht
    bereit = false; ruhigAb = ms; gipfel = ruck;
    return landung(ms);
  }
  bool springt(uint32_t ms) const { return letzter && !wartet && ms - letzter < RISS; }
  bool pause(uint32_t ms) const { return !letzter || ms - letzter >= RISS; }
  bool mahnt(uint32_t ms) const { return springt(ms) && ms - letzter > MAHNEN; }

 private:
  int landung(uint32_t ms) {
    uint32_t seit = letzter ? ms - letzter : RISS;
    letzter = ms ? ms : 1;
    if (seit >= RISS) { wartet = true; return 0; }
    takt = (int)seit;
    bool erst = wartet;
    wartet = false;
    return erst ? 2 : 1;
  }
};

// Was in dieser Runde zusammenkam
struct Runde {
  int alle = 0, serie = 0, beste = 0, luft = 0;            // luft: längste Zeit in der Luft (ms)
  void dazu(int n) { alle += n; serie += n; if (serie > beste) beste = serie; }
  int riss() { int alt = serie; serie = 0; return alt; }
  // Hat die Serie mit den letzten n Sprüngen eine runde Zahl erreicht? 10, 25, 50, 100 und dann jede 100. Sonst 0
  int marke(int n) const {
    static const int M[] = {10, 25, 50, 100};
    for (int m : M) if (serie >= m && serie - n < m) return m;
    return n && serie > 100 && serie / 100 > (serie - n) / 100 ? serie / 100 * 100 : 0;
  }
};

inline int hoehe(int luftMs) { float t = luftMs / 1000.0f; return (int)lroundf(9.81f * t * t / 8 * 100); }   // cm: halb hinauf, halb hinunter
}  // namespace FlitziTrampolin
