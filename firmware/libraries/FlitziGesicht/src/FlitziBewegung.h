// FlitziBewegung – erkennt, was jemand mit Flitzi macht: kippen, schütteln, im Kreis drehen oder ganz still halten
//
//   FlitziBewegung::Messer m;
//   m.fuehle(ax, ay, az, millis());     // Beschleunigung mit Schwerkraft, etwa 100-mal pro Sekunde
//   m.drehe(gx, gy, gz, millis());      // Drehung
//   m.gerade();                         // so, wie er gerade gehalten wird, ist ab jetzt „gerade“
//   int b = m.holt();                   // LINKS, RECHTS, VOR, ZURUECK, SCHUETTELN, DREHEN oder -1
//   m.unruhe();                         // wie sehr er wackelt, in m/s²: in der ruhigen Hand unter 0,5
//   m.erwarte(VOR);                     // diese Bewegung ist dran: Sie zählt schon früher als eine falsche
// Gerechnet wird in Grad, ausgehend davon, wie Flitzi gerade gehalten wird. Kaum jemand hält ihn wirklich flach: Wer aufs Display
// schaut, hält ihn 20 bis 40 Grad zu sich gekippt. Reines C++, läuft auch am Computer. Die Grenzen sind geschätzt.
#pragma once

#include <math.h>
#include <stdint.h>

namespace FlitziBewegung {

enum Art : int8_t { NICHTS = -1, LINKS, RECHTS, VOR, ZURUECK, SCHUETTELN, DREHEN, STILL };

struct Messer {
  static constexpr float KIPP = 20, KIPP_FALSCH = 28, WIEDER_GERADE = 10;   // Grad
  static constexpr float RUNDHERUM = 4.7f, RUNDHERUM_FALSCH = 5.2f;         // Bogenmaß: 270 Grad reichen, wenn das Drehen dran ist, sonst 300
  float x = 0, y = 0, z = 9.8f, lx = 0, ly = 0, lz = 9.8f, wackel = 0, weg = 0;
  float vorn = 0, seite = 0, mitteVorn = 0, mitteSeite = 0;       // Grad: wie er gerade gekippt ist (zu euch und nach links ist plus) und wie er bequem gehalten wird
  float tief = 0, tempo = 0;                                      // wie weit dieses Kippen ging, und wie schnell er sich neigt, in Grad je Sekunde
  uint32_t kipptSeit = 0, stossSeit = 0, dreht = 0, drehZuletzt = 0, ruhigSeit = 1;
  int stoesse = 0;
  bool oben = false, gesperrt = false, zurueck = false, los = false;
  Art was = NICHTS, richtung = NICHTS, soll = NICHTS;

  float schiefVorn() const { return vorn - mitteVorn; }
  float schiefSeite() const { return seite - mitteSeite; }
  float schief() const { return hypotf(schiefVorn(), schiefSeite()); }
  Art wohin() const { return fabsf(schiefSeite()) > fabsf(schiefVorn()) ? (schiefSeite() > 0 ? LINKS : RECHTS) : (schiefVorn() > 0 ? ZURUECK : VOR); }

  void fuehle(float ax, float ay, float az, uint32_t ms) {
    if (!los) { los = true; x = lx = ax; y = ly = ay; z = lz = az; }
    lx += (ax - lx) * 0.06f; ly += (ay - ly) * 0.06f; lz += (az - lz) * 0.06f;      // langsam: nur die Schwerkraft
    x += (ax - x) * 0.2f; y += (ay - y) * 0.2f; z += (az - z) * 0.2f;
    neige();
    float d = sqrtf((ax - lx) * (ax - lx) + (ay - ly) * (ay - ly) + (az - lz) * (az - lz));
    wackel += (d - wackel) * 0.12f;
    if (wackel > 1.2f) ruhigSeit = 0; else if (!ruhigSeit) ruhigSeit = ms | 1;

    if (stoesse && ms - stossSeit > 1300) stoesse = 0;                               // Schütteln: vier kräftige Stöße kurz nacheinander
    if (!oben && d > 7) { oben = true; if (!stoesse++) stossSeit = ms; } else if (oben && d < 4) oben = false;
    if (gesperrt) {                                                                  // erst wieder, wenn er kurz ruhig war
      stoesse = 0; kipptSeit = 0;
      if (ruhigSeit && ms - ruhigSeit > 250 && ms - dreht > 300) gesperrt = false;
      return;
    }
    if (stoesse >= 4) { melde(SCHUETTELN); gesperrt = true; return; }

    kippe(ms);
  }

  void neige() {                                                                     // aus der Schwerkraft die beiden Winkel
    const float g = sqrtf(x * x + y * y + z * z), v = vorn, s = seite;
    if (g < 1) return;
    vorn = atan2f(y, z) * 57.3f; seite = asinf(x / g) * 57.3f;
    tempo += (hypotf(vorn - v, seite - s) * 100 - tempo) * 0.1f;
  }
  void kippe(uint32_t ms) {
    const float quer = schief();
    if (zurueck) {                                                                   // erst wieder zurück, dann zählt das nächste Kippen
      tief = fmaxf(tief, quer);
      if (quer > WIEDER_GERADE && quer > tief * 0.45f) return;
      zurueck = false; kipptSeit = 0;
    }
    if (quer < KIPP - 2 && tempo < 12) { mitteVorn += schiefVorn() * 0.02f; mitteSeite += schiefSeite() * 0.02f; }   // die Haltung wandert beim Spielen, das ist kein Kippen
    const Art r = wohin();
    const bool dran = r == soll;
    const float gross = fmaxf(fabsf(schiefVorn()), fabsf(schiefSeite())), klein = fminf(fabsf(schiefVorn()), fabsf(schiefSeite()));
    const bool klar = dran ? gross > KIPP && gross > klein && wackel < 6
                           : gross > KIPP_FALSCH && gross > 1.4f * klein && wackel < 3 && ms - dreht > (soll == DREHEN ? 1500u : 300u);   // beim Umgreifen kippt er leicht mit, das ist nicht falsch
    if (!klar || r != richtung) { kipptSeit = klar ? ms | 1 : 0; richtung = klar ? r : NICHTS; return; }
    if (ms - kipptSeit > (dran ? 60u : 150u)) { melde(r); zurueck = true; tief = quer; kipptSeit = 0; }
  }

  void drehe(float gx, float gy, float gz, uint32_t ms) {                            // im Kreis: die Drehung um die Achse, die nach oben zeigt
    float g = sqrtf(lx * lx + ly * ly + lz * lz), rate = g < 1 ? 0 : (gx * lx + gy * ly + gz * lz) / g;
    const uint32_t her = drehZuletzt ? ms - drehZuletzt : 10;                        // echte Zeit: Kommen Messwerte zu selten an, fehlte sonst ein Teil der Drehung
    const float dt = (her > 200 ? 200 : her) / 1000.0f;
    const bool dran = soll == DREHEN;                                                // dann darf es langsam gehen, mit Pausen zum Umgreifen
    drehZuletzt = ms;
    if (fabsf(rate) > (dran ? 0.35f : 0.9f)) { if (weg * rate < 0) weg = 0; weg += rate * dt; dreht = ms; }
    else if (ms - dreht > (dran ? 1500u : 700u)) weg = 0;
    if (gesperrt) weg = 0;
    if (fabsf(weg) > rundherum()) { melde(DREHEN); weg = 0; gesperrt = true; }
  }
  float rundherum() const { return soll == DREHEN ? RUNDHERUM : RUNDHERUM_FALSCH; }
  float gedreht() const { return weg / rundherum(); }                                // -1 bis 1: wie viel vom Kreis schon geschafft ist, links herum ist plus
  bool drehtSich(uint32_t ms) const { return weg != 0 && ms - dreht < 300; }

  void melde(Art a) { was = a; }
  void gerade() { mitteVorn = fmaxf(-50, fminf(50, vorn)); mitteSeite = fmaxf(-30, fminf(30, seite)); vergiss(); }
  void vergiss() { zurueck = false; soll = NICHTS; was = NICHTS; stoesse = 0; kipptSeit = 0; weg = 0; }
  void erwarte(int a) {                                                              // ist er vom Mitmachen noch gekippt, zählt das nur, wenn es passt
    soll = (Art)a; kipptSeit = 0; richtung = NICHTS;
    if (schief() > WIEDER_GERADE && wohin() != soll) { zurueck = true; tief = schief(); }
  }
  bool nochGekippt() const { return zurueck; }
  int holt() { Art a = was; was = NICHTS; return a; }
  float unruhe() const { return wackel; }
};

}  // namespace FlitziBewegung
