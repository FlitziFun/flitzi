// FlitziAbzeichen – welche Abzeichen eine Fahrt verdient
//
// Dieselben Regeln stehen in web/seite/logbuch/zeigen.js (Funktion abzeichenVon), dort für jede einzelne Fahrt aus der
// Datei. Flitzi merkt sich dagegen alle, die er je vergeben hat. Namen und Bilder: tools/abzeichen.py.
#pragma once

#include <Arduino.h>
#include "FlitziAbzeichenBilder.h"

namespace FlitziAbzeichen {

// Reihenfolge wie NAME in FlitziAbzeichenBilder.h. Nie umsortieren, die Nummern stehen im Speicher.
enum Nr { LOSGEFLITZT, PISTENRAKETE, TRAILRAKETE, PUMPRAKETE, KISTENRAKETE, BUCKELPROFI, FLIEGER, AUSDAUER, RUNDENKOENIG, WELLENREITER, BREMSPROFI,
          GEBAUT,                                    // gehört zu keiner Fahrt: vergibt der Sketch, wenn alle Teile funktionieren
          SCHATZSUCHER,                              // vergibt der Sketch bei der Schatzsuche
          EINRADRAKETE, BALANCE,
          SKIRAKETE, WANDERVOGEL, WEITWANDERER, LAUFRAKETE, DAUERLAEUFER, SKATERAKETE, KILOMETERFLITZER,
          ABENTEURER, SCHRITTMEISTER,
          FUENF_FLITZIS, ZEHN_FLITZIS,             // vergibt der Sketch, wenn er andere Flitzis trifft (FlitziFreunde.h)
          RCRAKETE,
          SATTELFEST, HUFEISEN,                    // Reiten: kein Abzeichen fürs Tempo, niemand soll das Pferd antreiben
          SEEBAER,
          SCHNEESTAPFER, EISFLITZER,
          KAENGURU };                              // Nummer 32: Seitdem sind es 64 Bits

// Bekommt jede Sekunde denselben Punkt wie das Logbuch. verdient hat ein Bit für jedes Abzeichen.
struct Fahrt {
  int art = 0;                                      // 0 Schlitten, 1 Downhill, 2 Pumptrack, 3 Seifenkiste, 5 Einrad, 6 Ski, 7 Wandern, 8 Laufen, 9 Inliner, 10 Abenteuer, 11 RC-Auto, 12 Reiten, 13 Segeln, 14 Schneeschuhwandern, 15 Eislaufen, 16 Trampolin (4 ist die Schatzsuche)
  uint64_t verdient = 0;
  int punkte = 0, orte = 0, buckel = 0, runden = 0;
  long erste = 0, oben = -1;                        // oben: seit wann er ohne Absteigen fährt, -1: steht
  float letztesTempo = 0;
  double startLat = 0, startLon = 0;               // Pumptrack: Start der Runde. Ab 7: letzte Stelle, bis zu der meter zählt
  double meter = 0;
  long schritte = 0;
  bool nachPause = false;                           // beim nächsten Ort neu ansetzen, siehe pause()
  bool weg = false;                                 // weit genug vom Start entfernt, die Runde läuft

  double abstand(double lat, double lon) {          // Meter bis startLat, startLon
    double x = (lon - startLon) * 111320 * cos(lat * PI / 180), y = (lat - startLat) * 110540;
    return sqrt(x * x + y * y);
  }
  // In der Pause wandert der Ort weiter, im Rucksack oder weil das GPS zappelt. Das zählt nicht zum Weg
  void pause() { nachPause = true; }
  void gib(int nr) { verdient |= 1ULL << nr; }

  void punkt(long sekunde, bool ort, double lat, double lon, float tempo, int neueBuckel, unsigned long sprungMs, int neueSchritte = 0) {
    static const int SCHNELL[] = {30, 35, 24, 30, 999, 12, 30, 999, 12, 20, 999, 25, 999, 999, 999, 999, 999};
    static const int RAKETE[] = {PISTENRAKETE, TRAILRAKETE, PUMPRAKETE, KISTENRAKETE, 0, EINRADRAKETE, SKIRAKETE, 0, LAUFRAKETE, SKATERAKETE, 0, RCRAKETE, 0, 0, 0, 0, 0};
    if (!punkte++) erste = sekunde;
    letztesTempo = tempo;
    buckel += neueBuckel;
    schritte += neueSchritte;
    if ((art == 7 || art == 10 || art == 14) && schritte >= 2000) gib(SCHRITTMEISTER);
    if (art == 10 && sekunde - erste >= 1800) gib(ABENTEURER);
    if (art == 16 && schritte >= 500) gib(KAENGURU);     // da sind es Sprünge
    if (punkte > 1) gib(LOSGEFLITZT);
    if (tempo >= SCHNELL[art]) gib(RAKETE[art]);
    if (sekunde - erste >= 120) gib(AUSDAUER);
    if (art == 5) {
      if (tempo < 2) oben = -1; else if (oben < 0) oben = sekunde;
      if (oben >= 0 && sekunde - oben >= 60) gib(BALANCE);
    } else if (art != 3 && art != 7 && art != 8 && art < 12 && sprungMs >= 300) gib(FLIEGER);
    if (art >= 7) {                                 // Weg in Schritten ab 5 m: Im Stehen zappelt das GPS, das zählt nicht
      if (ort) {
        if (nachPause) { nachPause = false; orte = 0; }
        double m = orte++ ? abstand(lat, lon) : 5;
        if (m >= 5) { if (orte > 1) meter += m; startLat = lat; startLon = lon; }
      }
      if (art == 7 && meter >= 1000) gib(WANDERVOGEL);
      if (art == 7 && meter >= 3000) gib(WEITWANDERER);
      if (art == 9 && meter >= 2000) gib(KILOMETERFLITZER);
      if (art == 8) {                               // 5 Minuten laufen, ohne langsamer als 4 km/h zu werden
        if (tempo < 4) oben = -1; else if (oben < 0) oben = sekunde;
        if (oben >= 0 && sekunde - oben >= 300) gib(DAUERLAEUFER);
      }
      if (art == 12 && meter >= 2000) gib(HUFEISEN);
      if (art == 12 && sekunde - erste >= 1200) gib(SATTELFEST);
      if (art == 13 && meter >= 3000) gib(SEEBAER);
      if (art == 14 && meter >= 2000) gib(SCHNEESTAPFER);
      if (art == 15 && meter >= 2000) gib(EISFLITZER);
      if (art < 9 || (art >= 12 && art != 15)) return;   // zu Fuß, auf dem Pferd und im Boot zählen keine Buckel
    }
    if (art != 2) { if (buckel >= 10) gib(BUCKELPROFI); return; }
    if (buckel >= 40) gib(WELLENREITER);
    if (!ort) return;
    if (!orte++) { startLat = lat; startLon = lon; }
    // Runde: mehr als 15 m vom Start weg und wieder auf 8 m heran
    double m = abstand(lat, lon);
    if (m > 15) weg = true;
    else if (weg && m < 8) { weg = false; if (++runden >= 10) gib(RUNDENKOENIG); }
  }

  void ende() { if (art == 3 && punkte > 3 && letztesTempo < 3) gib(BREMSPROFI); }
};

}  // namespace FlitziAbzeichen
