// FlitziAmKlavier – was Flitzi am Klavier spielt: Lieder, Takt und wo seine Hände gerade sind.
// Das Zeichnen macht GesichtKoerper.h (Szene KLAVIER), den Ton spielt der Sketch: FlitziGesicht::tasten().
//
// Lieder sind Text, ein Zeichen je Achtelnote: 0 … 9, A, B = weiße Taste von links, Punkt = Ton liegt oder Pause.
// Die Tasten gehen von F bis C: 4 ist das mittlere C, B das C darüber. Nur freie, alte Kinderlieder.
#pragma once

#include <math.h>
#include <stdint.h>

namespace FlitziAmKlavier {
static const int WEISSE = 12;                                                                  // so viele weiße Tasten
static const uint8_t NOTE[WEISSE] = {53, 55, 57, 59, 60, 62, 64, 65, 67, 69, 71, 72};           // als Midi-Nummer
static const bool SCHWARZ_DANACH[WEISSE] = {true, true, true, false, true, true, false, true, true, true, false, false};

struct Lied { const char* rechts; const char* links; int achtel, laenge; };                     // ms je Achtel, Achtel im Lied
static const Lied LIEDER[] = {
  {"45678.8.99998...", "1...1...0...1...", 240, 16},   // Alle meine Entchen
  {"6678876544566.55", "1...0...1...1...", 240, 16},   // Freude, schöner Götterfunken
  {"45644564678.678.", "1...1...1...1...", 240, 16},   // Bruder Jakob
};

// Die Taste, die in Achtel i angeschlagen wird, -1 = keine
inline int taste(const char* stimme, int laenge, int i) {
  const char c = i < 0 || i >= laenge ? '.' : stimme[i];
  return c == '.' ? -1 : c >= 'A' ? c - 'A' + 10 : c - '0';
}

struct Hand { float taste, hoch; int gedrueckt; };   // über welcher Taste, wie weit angehoben (0 … 1), welche ist unten (-1 = keine)

// Wo ist eine Hand nach ms Millisekunden? Sie bleibt kurz liegen und hüpft dann im Bogen zur nächsten Taste.
inline Hand hand(const char* stimme, const Lied& lied, uint32_t ms) {
  const float p = ms / (float)lied.achtel;
  const int jetzt = (int)p;
  int vor = jetzt, nach = jetzt + 1;
  while (vor >= 0 && taste(stimme, lied.laenge, vor) < 0) vor--;
  while (nach < lied.laenge && taste(stimme, lied.laenge, nach) < 0) nach++;
  const int a = vor < 0 ? taste(stimme, lied.laenge, nach) : taste(stimme, lied.laenge, vor);
  const int b = nach < lied.laenge ? taste(stimme, lied.laenge, nach) : a;
  if (nach >= lied.laenge) return {(float)a, 0, p < lied.laenge ? a : -1};
  const float weg = (p - (nach - 0.55f)) / 0.55f;      // das letzte halbe Achtel gehört dem Sprung
  if (weg <= 0) return {(float)a, 0, vor < 0 ? -1 : a};
  return {a + (b - a) * weg, sinf(weg * 3.1416f), -1};
}
}  // namespace FlitziAmKlavier
