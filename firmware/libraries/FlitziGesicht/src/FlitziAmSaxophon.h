// FlitziAmSaxophon – was Flitzi auf dem Saxophon spielt: Lieder und Takt.
// Das Zeichnen macht GesichtSaxophon.h (Szene SAXOPHON), den Ton spielt der Sketch: FlitziGesicht::blaest().
//
// Lieder sind Text, ein Zeichen je Schritt: C D E F G A H = Ton, Punkt = er hält den Ton weiter. Nur freie, alte Lieder.
#pragma once

#include <stdint.h>

namespace FlitziAmSaxophon {
struct Lied { const char* noten; int schritt, laenge; };                     // ms je Schritt, Schritte im Lied
static const Lied LIEDER[] = {
  {"CEFG...CEFG...CEFG.E.C.E.D....", 190, 30},   // Oh When the Saints
  {"CDE.G.GA.GE.C.DE.E.D.C.D...", 190, 27},      // Oh! Susanna
};
struct Ton { int midi, seit, lang; };                                        // welcher Ton (0 = keiner), seit wie vielen Schritten, wie lang er ist

// Welcher Ton klingt in Schritt i?
inline Ton ton(const Lied& lied, int i) {
  static const uint8_t MIDI[] = {69, 71, 60, 62, 64, 65, 67, 71};            // A B C D E F G H, B und H sind hier dasselbe
  if (i < 0 || i >= lied.laenge) return {0, 0, 0};
  int ab = i, bis = i + 1;
  while (ab > 0 && lied.noten[ab] == '.') ab--;
  while (bis < lied.laenge && lied.noten[bis] == '.') bis++;
  return {MIDI[lied.noten[ab] - 'A'], i - ab, bis - ab};
}
}  // namespace FlitziAmSaxophon
