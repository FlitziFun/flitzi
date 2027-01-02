// FlitziAcht: den Magnetsensor einstellen. Wer Flitzi dreht und kippt, schickt einen Ball über eine liegende Acht, und die Linie füllt sich.
//
// Der Magnetsensor lernt, was Flitzis eigene Teile ausmachen, wenn er das Erdmagnetfeld aus vielen Richtungen sieht.
// Der Hersteller rät, den Sensor um alle drei Achsen weit hin und her zu drehen. Genau das passiert, wenn man eine Acht in die Luft malt.
// Wohin Flitzi durch die Luft wandert, kann er nicht messen, wie er gerade liegt schon. Darum rollt der Ball immer auf der Linie,
// so schnell, wie Flitzi sich dreht, und gleichmäßig. Nur wer weit genug schwenkt, kommt voran. Wie man ihn dabei hält, ist egal.
// Fertig ist es nach einer ganzen Runde, wenn auch der Magnetsensor zufrieden ist. Der meldet das oft schon nach dem ersten Kippen.
// Mehr Richtungen machen ihn genauer, und man sieht den Ball rollen. Braucht er länger, bleibt die Linie voll und der Ball rollt weiter.
//
//   acht.starte(ms);                            // auf Wunsch neu einstellen, auch wenn die Richtung schon bekannt ist
//   acht.begleite(eingestellt, ms);               // in jedem Durchlauf: öffnet und schließt die Acht von selbst und rollt den Ball
//   acht.fuehle(r, i, j, k, ms);                  // Lage aus SH2_GAME_ROTATION_VECTOR
//   if (acht.offen()) acht.zeichne(oled, mitte, ms);
// Reines C++, läuft auch am Computer. Nach FlitziSpiel.h einbinden.
#pragma once
#include <math.h>
#include <stdint.h>
#include "FlitziSpiel.h"

struct FlitziAcht {
  enum Hinweis : uint8_t { MALE, LANGSAMER, KIPPEN, WEITER, GESCHAFFT };
  static const int TEILE = 32;                               // Punkte auf der Linie
  static constexpr float RUNDE = 7.5f;                       // rad: so viel Drehen gehört zu einer Runde, etwa 430 Grad
  static constexpr float FLOTT = TEILE / 3.0f;               // Teile je Sekunde: Eine Runde dauert mindestens drei Sekunden, sonst sieht man nichts
  static constexpr float WEIT = 0.45f;                       // rad, etwa 26 Grad: So weit muss er zuletzt geschwenkt sein. Wackeln zählt nicht
  static constexpr float SCHNELL = 5.0f, BEWEGT = 0.3f;      // rad/s im Mittel. Der Hersteller rät zu etwa einer halben Drehung je Sekunde
  static const int MERKT = 16;                               // so viele Lagen merkt er sich, alle 100 ms eine
  static const int32_t ZEIGE = 900, JUBEL = 1500, ZOEGERT = 2500, LUECKE = 300;   // ms: Hinweis, „Geschafft!“, nichts Neues, Sensor setzt aus

  void zu() { *this = FlitziAcht(); }
  void starte(uint32_t ms) { zu(); seit = neu = ms | 1; gewuenscht = true; }
  void begleite(bool eingestellt, uint32_t ms) {
    if (!seit) { if (!eingestellt) seit = neu = ms | 1; return; }
    if (fertig) { if ((int32_t)(ms - fertig) > JUBEL) zu(); return; }
    rolle(ms);
    if (eingestellt && voll()) { fertig = ms | 1; return; }
    if (!gewuenscht && eingestellt && ball < 1) zu();        // noch gar nicht bewegt: Er war nie verstellt
  }
  bool offen() const { return seit; }
  bool voll() const { return ball >= TEILE; }
  bool aufWunsch() const { return gewuenscht; }
  bool geschafft() const { return fertig; }
  int prozent() const { return voll() ? 100 : (int)(ball * 100 / TEILE); }
  uint32_t ruht(uint32_t ms) const { return ms - neu; }      // so lange wurde nicht mehr richtig geschwenkt

  // Auf dem Gerät gehen Messungen verloren, während er zeichnet. Darum zählt der Winkel seit der letzten, nicht ihre Anzahl
  void fuehle(float r, float i, float j, float k, uint32_t ms) {
    if (!seit || fertig) return;
    const Lage jetzt = {r, i, j, k};
    const int32_t her = ms - gemessen;
    if (gemessen && her < 5) return;                         // zu dicht, um daraus ein Tempo zu rechnen
    if (gemessen && her < LUECKE) tempo += (winkel(jetzt, letzte) * 1000 / her - tempo) * (her > 250 ? 1 : her / 250.0f);
    letzte = jetzt; gemessen = ms | 1;
    if (!gemerkt || (int32_t)(ms - notiert) >= 100) { lagen[gemerkt++ % MERKT] = jetzt; notiert = ms; }
    if (tempo > BEWEGT) bewegt = ms | 1;
    if (tempo > SCHNELL) zuSchnell = ms | 1;                 // zu wenig Messungen, das zählt nicht
    schwenkt = tempo > BEWEGT && tempo <= SCHNELL && geschwenkt(jetzt);
    if (schwenkt) neu = ms | 1;
  }

  Hinweis hinweis(uint32_t ms) const {
    if (fertig) return GESCHAFFT;
    if (zuSchnell && (int32_t)(ms - zuSchnell) < ZEIGE) return LANGSAMER;
    if (bewegt && (int32_t)(ms - bewegt) < ZEIGE && (int32_t)(ms - neu) > ZOEGERT) return KIPPEN;
    return voll() ? WEITER : MALE;
  }
  float gerollt() const { return ball; }                     // in Teilen, 32 sind eine Runde

  template <class D> void zeichne(D& d, int m, uint32_t ms) const {
    static const char* const TEXT[] = {"Mal eine 8!", "Langsamer!", "Mehr kippen!", "Weiter so!", "Geschafft!"};
    auto px = [&](float t) { return m + (int)lroundf(sinf(t * 6.2831853f / TEILE) * 29); };
    auto py = [&](float t) { return 30 - (int)lroundf(sinf(t * 12.566371f / TEILE) * 10); };
    const float bis = fertig || ball > TEILE ? TEILE : ball;
    for (int t = 0; t < TEILE; t++) d.drawPixel(px(t), py(t));
    for (float t = 0; t <= bis; t += 0.25f) d.drawDisc(px(t), py(t), 1);
    if (!fertig) { d.setDrawColor(0); d.drawDisc(px(ball), py(ball), 5); d.setDrawColor(1); d.drawDisc(px(ball), py(ball), 3); }
    d.setFont(u8g2_font_helvB08_tf); FlitziSpiel::mitte(d, m, 53, TEXT[hinweis(ms)]);
  }

 private:
  struct Lage { float r, i, j, k; };
  static float winkel(const Lage& a, const Lage& b) {
    const float gleich = fabsf(a.r * b.r + a.i * b.i + a.j * b.j + a.k * b.k);
    return 2 * acosf(gleich > 1 ? 1 : gleich);
  }
  bool geschwenkt(const Lage& l) const {
    for (int n = 0; n < gemerkt && n < MERKT; n++) if (winkel(l, lagen[n]) > WEIT) return true;
    return false;
  }
  // Der Ball wird weich schneller und langsamer, bei jedem Bild ein Stück
  void rolle(uint32_t ms) {
    const int32_t her = zuletzt ? ms - zuletzt : 0;
    if (zuletzt && her <= 0) return;
    zuletzt = ms | 1;
    const float s = (her > 100 ? 100 : her) / 1000.0f;
    float ziel = schwenkt && (int32_t)(ms - gemessen) < LUECKE ? tempo / RUNDE * TEILE : 0;
    if (ziel > FLOTT) ziel = FLOTT;
    schwung += (ziel - schwung) * s * 6;
    ball += schwung * s;
  }

  Lage letzte = {}, lagen[MERKT] = {};
  int gemerkt = 0;
  bool gewuenscht = false, schwenkt = false;
  float tempo = 0, schwung = 0, ball = 0;                    // rad/s, Teile je Sekunde, und wo der Ball gerade ist
  uint32_t seit = 0, fertig = 0, neu = 0, bewegt = 0, zuSchnell = 0, gemessen = 0, notiert = 0, zuletzt = 0;
};
