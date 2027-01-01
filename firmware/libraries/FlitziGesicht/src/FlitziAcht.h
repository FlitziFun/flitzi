// FlitziAcht: den Magnetsensor einstellen. Wer Flitzi kippt, führt einen Punkt über eine liegende Acht, und die Linie füllt sich.
//
// Der Magnetsensor lernt, was Flitzis eigene Teile ausmachen, wenn er das Erdmagnetfeld aus vielen Richtungen sieht.
// Wohin Flitzi durch die Luft wandert, kann er nicht messen. Wie er gekippt ist und wie schnell er sich dreht, misst er genau.
// Darum füllt sich nur, was wirklich gekippt wurde. Fertig ist es erst, wenn der Magnetsensor das selbst meldet.
//
//   acht.begleite(richtungBekannt, status, ms);   // in jedem Durchlauf: öffnet und schließt die Acht von selbst
//   acht.fuehle(r, i, j, k, drehtempo, ms);   // Lage aus SH2_GAME_ROTATION_VECTOR, drehtempo in rad/s
//   if (acht.offen()) acht.zeichne(oled, mitte, ms);
// Reines C++, läuft auch am Computer. Nach FlitziSpiel.h einbinden.
#pragma once
#include <math.h>
#include <stdint.h>
#include "FlitziSpiel.h"

struct FlitziAcht {
  enum Hinweis : uint8_t { FOLGE, LANGSAMER, FLACHER, NOCHMAL, GESCHAFFT };
  static const int TEILE = 32;
  static constexpr float BREIT = 0.60f, HOCH = 0.34f;        // Sinus der Kippwinkel: etwa 37 Grad zur Seite, 20 nach vorne
  static constexpr float NAH = 0.16f;                        // so weit darf der Punkt neben der Linie sein, etwa 9 Grad
  static constexpr float SCHNELL = 3.0f, STEHT = 0.12f;      // rad/s. Schneller als eine halbe Drehung je Sekunde: zu wenig Messungen
  static constexpr float STEIL = 0.60f;                      // aufrecht ist 1, darunter über 53 Grad gekippt
  static const int32_t ZEIGE = 900, JUBEL = 1500, KURZ = 1500;   // ms: Hinweis, „Geschafft!“, und so lange braucht der Sensor für seine erste Meldung

  void zu() { *this = FlitziAcht(); }
  // status: So sicher ist sich der Magnetsensor, ab 2 ist er eingestellt
  void begleite(bool bekannt, int status, uint32_t ms) {
    if (!seit) { if (!bekannt) seit = ms | 1; return; }
    if (fertig) { if ((int32_t)(ms - fertig) > JUBEL) zu(); return; }
    if (!bekannt) return;
    if (status < 2 || (int32_t)(ms - seit) < KURZ) { zu(); return; }   // das GPS war schneller, oder er war gar nicht verstellt
    fertig = ms | 1; voll = 0xFFFFFFFFu;
  }
  bool offen() const { return seit; }

  void fuehle(float r, float i, float j, float k, float drehtempo, uint32_t ms) {
    x = 2 * (r * j - i * k); y = -2 * (j * k + r * i);       // rechte Kante tief: nach rechts, obere Kante tief: nach oben
    if (!seit || fertig) return;
    if (drehtempo > SCHNELL) { sage(LANGSAMER, ms); return; }
    if (1 - 2 * (i * i + j * j) < STEIL) { sage(FLACHER, ms); return; }
    if (drehtempo < STEHT) return;                           // wer stillhält, misst nichts Neues
    for (int t = 0; t < TEILE; t++) if (hypotf(x - linieX(t), y - linieY(t)) < NAH && beste(t)) voll |= 1u << t;
    if (voll == 0xFFFFFFFFu) { voll = 0; sage(NOCHMAL, ms); }
  }

  Hinweis hinweis(uint32_t ms) const { return fertig ? GESCHAFFT : gesagt && (int32_t)(ms - gesagt) < ZEIGE ? sagt : FOLGE; }
  int teile() const { int n = 0; for (int t = 0; t < TEILE; t++) n += voll >> t & 1; return n; }

  template <class D> void zeichne(D& d, int m, uint32_t ms) const {
    static const char* const TEXT[] = {"Kipp mich!", "Langsamer!", "Flacher!", "Noch eine!", "Geschafft!"};
    auto px = [&](float wert) { return m + (int)lroundf(wert / BREIT * 29); };
    auto py = [&](float wert) { return 30 - (int)lroundf(wert / HOCH * 10); };
    for (int t = 0; t < TEILE; t++) {
      if (!(voll >> t & 1)) { d.drawPixel(px(linieX(t)), py(linieY(t))); continue; }
      for (float s = t - 0.5f; s <= t + 0.5f; s += 0.25f) d.drawDisc(px(linieX(s)), py(linieY(s)), 1);
    }
    if (!fertig) {
      auto halt = [](float w, float g) { return w > g ? g : w < -g ? -g : w; };
      const int kx = px(halt(x, BREIT * 1.15f)), ky = py(halt(y, HOCH * 1.35f));
      d.setDrawColor(0); d.drawDisc(kx, ky, 5); d.setDrawColor(1); d.drawDisc(kx, ky, 3);
    }
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, m, 53, TEXT[hinweis(ms)]);
  }

  static float linieX(float t) { return BREIT * sinf(t * 6.2831853f / TEILE); }
  static float linieY(float t) { return HOCH * sinf(t * 12.566371f / TEILE); }

 private:
  // Nur das nächste Stück der Linie füllt sich, in der Mitte kreuzen sich zwei
  bool beste(int t) const {
    const float hier = hypotf(x - linieX(t), y - linieY(t));
    return hier <= hypotf(x - linieX(t + 1), y - linieY(t + 1)) && hier <= hypotf(x - linieX(t - 1), y - linieY(t - 1));
  }
  void sage(Hinweis h, uint32_t ms) { sagt = h; gesagt = ms | 1; }

  uint32_t voll = 0, gesagt = 0, seit = 0, fertig = 0;
  Hinweis sagt = FOLGE;
  float x = 0, y = 0;                                        // Punkt auf der Acht, Sinus der Kippwinkel
};
