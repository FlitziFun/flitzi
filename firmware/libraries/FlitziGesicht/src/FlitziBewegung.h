// FlitziBewegung – erkennt, was jemand mit Flitzi macht: kippen, schütteln, im Kreis drehen oder ganz still halten
//
//   FlitziBewegung::Messer m;
//   m.fuehle(ax, ay, az, millis());     // Beschleunigung mit Schwerkraft, etwa 100-mal pro Sekunde
//   m.drehe(gx, gy, gz, millis());      // Drehung
//   m.gerade();                         // so, wie er gerade liegt, ist ab jetzt „flach“
//   int b = m.holt();                   // LINKS, RECHTS, VOR, ZURUECK, SCHUETTELN, DREHEN oder -1
//   m.unruhe();                         // wie sehr er wackelt, in m/s²: in der ruhigen Hand unter 0,5
// Flitzi liegt dabei flach wie ein Tablett, so wie beim Eierlauf. Reines C++, läuft auch am Computer.
// Die Grenzen sind geschätzt und noch nicht auf einem echten Flitzi ausprobiert.
#pragma once

#include <math.h>
#include <stdint.h>

namespace FlitziBewegung {

enum Art : int8_t { NICHTS = -1, LINKS, RECHTS, VOR, ZURUECK, SCHUETTELN, DREHEN, STILL };

struct Messer {
  static constexpr float KIPP = 4.4f, WIEDER_FLACH = 2.4f;        // m/s² zur Seite: ab etwa 27 Grad gilt es als gekippt
  float x = 0, y = 0, z = 9.8f, lx = 0, ly = 0, lz = 9.8f, wackel = 0, nx = 0, ny = 0, weg = 0;
  uint32_t kipptSeit = 0, stossSeit = 0, dreht = 0, ruhigSeit = 1;
  int stoesse = 0;
  bool oben = false, gesperrt = false, zurueck = false, los = false;
  Art was = NICHTS, richtung = NICHTS;

  void fuehle(float ax, float ay, float az, uint32_t ms) {
    if (!los) { los = true; x = lx = ax; y = ly = ay; z = lz = az; }
    lx += (ax - lx) * 0.06f; ly += (ay - ly) * 0.06f; lz += (az - lz) * 0.06f;      // langsam: nur die Schwerkraft
    x += (ax - x) * 0.15f; y += (ay - y) * 0.15f; z += (az - z) * 0.15f;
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

    float sx = x - nx, sy = y - ny, g = sqrtf(x * x + y * y + z * z), quer = hypotf(sx, sy);
    if (zurueck && quer < WIEDER_FLACH) zurueck = false;
    bool klar = !zurueck && wackel < 2.2f && fabsf(g - 9.8f) < 2 && ms - dreht > 300 && quer > KIPP;
    Art r = fabsf(sx) > fabsf(sy) ? (sx > 0 ? LINKS : RECHTS) : (sy > 0 ? ZURUECK : VOR);
    if (!klar || r != richtung || fmaxf(fabsf(sx), fabsf(sy)) < 1.3f * fminf(fabsf(sx), fabsf(sy))) { kipptSeit = 0; richtung = klar ? r : NICHTS; return; }
    if (!kipptSeit) kipptSeit = ms | 1;
    else if (ms - kipptSeit > 220) { melde(r); zurueck = true; kipptSeit = 0; }
  }

  void drehe(float gx, float gy, float gz, uint32_t ms) {                            // im Kreis: die Drehung um die Achse, die nach oben zeigt
    float g = sqrtf(lx * lx + ly * ly + lz * lz), rate = g < 1 ? 0 : (gx * lx + gy * ly + gz * lz) / g;
    static const float DT = 0.01f;
    if (fabsf(rate) > 0.9f) { if (weg * rate < 0) weg = 0; weg += rate * DT; dreht = ms; }
    else if (ms - dreht > 700) weg = 0;
    if (fabsf(weg) > 5.2f && !gesperrt) { melde(DREHEN); weg = 0; gesperrt = true; }  // etwa 300 Grad reichen
  }

  void melde(Art a) { was = a; }
  void gerade() { nx = fmaxf(-1.7f, fminf(1.7f, x)); ny = fmaxf(-1.7f, fminf(1.7f, y)); vergiss(); }   // höchstens 10 Grad schief
  void vergiss() { was = NICHTS; stoesse = 0; kipptSeit = 0; weg = 0; }
  int holt() { Art a = was; was = NICHTS; return a; }
  float unruhe() const { return wackel; }
};

}  // namespace FlitziBewegung
