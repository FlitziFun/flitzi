// FlitziGangart: Schritt, Trab oder Galopp? Flitzi spürt es am Takt.
//
//   FlitziGangart::Erkenner gang;
//   gang.fuehle(g, millis());                  // jeder Messwert vom Bewegungssensor, g mit Schwerkraft in m/s²
//   int art = gang.lauf(millis(), kmh);         // kmh: Tempo vom GPS oder -1, wenn es keins gibt (Reithalle)
//   FlitziGangart::NAME[art]
//
// Im Schritt wiegt das Pferd nur sanft. Im Trab hüpft es bei jedem Tritt, etwa 2,5- bis 3-mal in der Sekunde.
// Im Galopp ist es ein großer Sprung, etwa 1,5- bis 2-mal in der Sekunde. Das Tempo hilft nur bei klaren Fehlern.
// Die Grenzen sind geschätzt und noch auf keinem Pferd geprüft.
#pragma once
#include <math.h>
#include <stdint.h>

namespace FlitziGangart {
enum Art { STEHT, SCHRITT, TRAB, GALOPP };
static const char* const NAME[] = {"Steht", "Schritt", "Trab", "Galopp"};

static const float STILL = 0.4f;                    // schwächer als das, m/s²: Es steht
static const float HUEPFT = 2.5f;                   // stärker als das: Trab oder Galopp
static const float TAKT = 0.45f;                    // Sekunden von Hüpfer zu Hüpfer: kürzer ist Trab, länger Galopp

struct Erkenner {
  float stark = 0, takt = 0;                        // zuletzt gemessen, zum Nachsehen

  void fuehle(float g, uint32_t ms) {
    if (!anzahl || ms - ab > 1000) { neu(); ab = ms; }   // erster Wert oder eine Lücke
    while (ms - ab >= SCHRITTWEITE) {
      if (anzahl) letzter = summe / anzahl;
      ring[platz] = letzter; platz = (platz + 1) % N;
      if (voll < N) voll++;
      summe = 0; anzahl = 0; ab += SCHRITTWEITE;
    }
    summe += g; anzahl++;
  }

  int lauf(uint32_t ms, float kmh) {
    if (ms - geprueft < 1000) return art;
    geprueft = ms;
    if (voll < N) return art = STEHT;
    int a = rate(kmh);
    if (a == vorher) art = a;                       // erst wenn es zweimal hintereinander stimmt
    vorher = a;
    return art;
  }

  void neu() { voll = platz = anzahl = 0; summe = 0; letzter = 9.81f; art = vorher = STEHT; stark = takt = 0; }

 private:
  static const int N = 100;                         // 4 Sekunden
  static const uint32_t SCHRITTWEITE = 40;          // Millisekunden je Wert
  float ring[N] = {0}, summe = 0, letzter = 9.81f;
  int platz = 0, voll = 0, anzahl = 0, art = STEHT, vorher = STEHT;
  uint32_t ab = 0, geprueft = 0;

  int rate(float kmh) {
    float x[N], mitte = 0, q = 0;
    for (int i = 0; i < N; i++) mitte += x[i] = ring[(platz + i) % N];
    mitte /= N;
    for (int i = 0; i < N; i++) { x[i] -= mitte; q += x[i] * x[i]; }
    stark = sqrtf(q / N); takt = 0;
    if (stark < STILL || (kmh >= 0 && kmh < 1.5f && stark < 1)) return STEHT;
    if (stark < HUEPFT || (kmh >= 0 && kmh < 4)) return SCHRITT;
    // Wie weit muss man das Wackeln verschieben, damit es wieder auf sich selbst passt? Das ist der Takt.
    float r[22], beste = 0;
    for (int k = 4; k < 22; k++) {
      float s = 0;
      for (int i = k; i < N; i++) s += x[i] * x[i - k];
      r[k] = s / (N - k) * N / q;
      if (k > 4 && k < 21 && r[k] > beste) beste = r[k];
    }
    if (beste < 0.2f) return art == STEHT ? SCHRITT : art;   // gerüttelt ohne Takt: Es bleibt, wie es war
    for (int k = 5; k < 21; k++)                    // der erste gute Takt, nicht sein Doppeltes
      if (r[k] >= r[k - 1] && r[k] >= r[k + 1] && r[k] >= 0.65f * beste) { takt = k * SCHRITTWEITE / 1000.0f; break; }
    if (!takt) return art == STEHT ? SCHRITT : art;
    int a = takt < TAKT ? TRAB : GALOPP;
    if (a == GALOPP && kmh >= 0 && kmh < 7) a = TRAB;
    if (a == TRAB && kmh > 24) a = GALOPP;
    return a;
  }
};
}  // namespace FlitziGangart
