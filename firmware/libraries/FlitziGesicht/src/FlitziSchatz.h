// FlitziSchatz – die Schatzsuche: Ort merken, Flitzi weitergeben, dem Pfeil folgen
//
//   FlitziSchatz::start(speicher);             // in setup(): weiß noch, wo der letzte Schatz liegt
//   FlitziSchatz::an();  FlitziSchatz::aus();  // beim Umschalten der Aktivität
//   FlitziSchatz::knopf(gps);                  // kurz gedrückt: weiter
//                                              // Ein Ort geht auch am Handy: Startseite, „Wo liegt der Schatz?“
//   FlitziSchatz::vergiss();                   // Schatz vergessen, bereit für den nächsten
//   if (FlitziSchatz::lauf(gps)) …             // in loop(); einmal true, wenn der Schatz gefunden ist
//   FlitziSchatz::zeichne(oled, gps);          // rechts neben dem Gesicht, statt des Tachos
//
// Braucht den Sensor mit Drehung: FlitziSinne::start(bno, true), und FlitziKompass::dreh(…) für jede Meldung.
// Einbinden nach FlitziWeb.h, FlitziGesicht.h, FlitziStimme.h, U8g2lib.h, FlitziSinne.h und TinyGPSPlus.h.
#pragma once

#include <Preferences.h>
#include "FlitziKompass.h"

namespace FlitziSchatz {

enum Phase { LEER, MERKEN, VERSTECKT, SUCHEN, GEFUNDEN };

namespace intern {
static Preferences* speicher = nullptr;
static Phase phase = LEER;
static double zielLat = 0, zielLon = 0, summeLat = 0, summeLon = 0;
static int messungen = 0, nah = 0;
static float meter = 0, meterVorher = 0;
static unsigned long seit = 0, letzterTon = 0, dauer = 0, ortBis = 0;   // ortBis: so lange steht die Koordinate auf dem Display

inline void neuePhase(Phase p) {
  phase = p; seit = millis();
  FlitziGesicht::schlafNach(p == SUCHEN ? 3600000 : 60000);   // beim Suchen wird nicht geschlafen
}

// genau genug, um einen Ort zu merken?
template <class GPS> bool empfang(GPS& gps) {
  return FlitziSinne::ortBekannt(gps) && gps.hdop.isValid() && gps.hdop.hdop() < 3 && gps.satellites.value() >= 5;
}
// Ort speichern, bleibt auch ohne Strom gemerkt
inline void merke(double lat, double lon) {
  zielLat = lat; zielLon = lon;
  speicher->putDouble("schatzLat", lat); speicher->putDouble("schatzLon", lon); speicher->putBool("schatz", true);
  ortBis = millis() + 8000;
  neuePhase(VERSTECKT);
  FlitziWeb::schatz(1, lat, lon);
}
}  // namespace intern

inline Phase phase() { return intern::phase; }
inline float meter() { return intern::phase == SUCHEN ? intern::meter : 0; }
inline double ortLat() { return intern::zielLat; }    // fürs Logbuch
inline double ortLon() { return intern::zielLon; }
inline bool misst() { return intern::phase == MERKEN; }   // merkt sich gerade den Ort
inline bool versteckt() { return intern::phase >= VERSTECKT; }

inline void start(Preferences& speicher) {          // der Schatz bleibt auch ohne Strom gemerkt
  using namespace intern;
  intern::speicher = &speicher;
  if (!speicher.getBool("schatz", false)) return;
  zielLat = speicher.getDouble("schatzLat", 0); zielLon = speicher.getDouble("schatzLon", 0);
  intern::phase = VERSTECKT;
}

inline void an() {
  intern::neuePhase(versteckt() ? VERSTECKT : LEER);
  FlitziWeb::schatz(versteckt(), intern::zielLat, intern::zielLon);
}
inline void aus() { intern::neuePhase(versteckt() ? VERSTECKT : LEER); FlitziWeb::schatz(-1); }   // Suche abbrechen, der Schatz bleibt liegen

inline void vergiss() {
  intern::speicher->putBool("schatz", false); intern::neuePhase(LEER);
  FlitziWeb::schatz(0);
  FlitziStimme::sage(FlitziStimme::TRAURIG);
  FlitziWeb::sage("Schatz vergessen. Ihr könnt einen neuen verstecken.");
}

template <class GPS> void knopf(GPS& gps) {
  using namespace intern;
  if (intern::phase == LEER) {
    if (!empfang(gps)) { FlitziStimme::sage(FlitziStimme::NEIN); FlitziWeb::sage("Noch zu wenig Satelliten. Wartet kurz draußen."); return; }
    summeLat = summeLon = 0; messungen = 0; neuePhase(MERKEN);
    FlitziStimme::sage(FlitziStimme::JA);
  } else if (intern::phase == VERSTECKT) {
    FlitziKompass::neu(); intern::meter = meterVorher = nah = 0; neuePhase(SUCHEN);
    FlitziStimme::sage(FlitziStimme::WUIII); FlitziGesicht::zeige(FlitziGesicht::LACHEN, 1500);   // weckt ihn auch auf
  } else if (intern::phase == GEFUNDEN) neuePhase(VERSTECKT);   // derselbe Schatz für das nächste Kind
}

template <class GPS> bool lauf(GPS& gps) {
  using namespace intern;
  double lat, lon;
  if (FlitziWeb::neuerSchatz(lat, lon)) {           // am Handy eingegeben, zum Beispiel aus Google Maps
    merke(lat, lon);
    FlitziStimme::sage(FlitziStimme::FREUDE); FlitziGesicht::zeige(FlitziGesicht::LACHEN, 1500);   // weckt ihn auch auf
    String weg;
    if (FlitziSinne::ortBekannt(gps)) {
      double m = GPS::distanceBetween(gps.location.lat(), gps.location.lng(), lat, lon);
      weg = " Von hier sind es " + (m < 1000 ? String(m, 0) + " m." : String(m / 1000, 1) + " km.");
    }
    FlitziWeb::sage("Neuer Schatz gemerkt!" + weg);
    return false;
  }
  if (intern::phase == MERKEN) {                    // 10 Sekunden still stehen: Aus vielen Messungen wird der Ort genauer
    if (gps.location.isUpdated() && empfang(gps)) { summeLat += gps.location.lat(); summeLon += gps.location.lng(); messungen++; }
    if (millis() - seit < 10000) return false;
    if (messungen < 5) { neuePhase(LEER); FlitziStimme::sage(FlitziStimme::NEIN); return false; }
    merke(summeLat / messungen, summeLon / messungen);
    FlitziStimme::sage(FlitziStimme::FREUDE);
    FlitziWeb::sage("Schatz gemerkt! Gebt Flitzi weiter.");
    return false;
  }
  if (intern::phase != SUCHEN) return false;
  if (gps.course.isUpdated() && empfang(gps)) FlitziKompass::gehe(gps.course.deg(), gps.speed.kmph(), millis());
  if (!gps.location.isUpdated() || !FlitziSinne::ortBekannt(gps)) return false;
  intern::meter = GPS::distanceBetween(gps.location.lat(), gps.location.lng(), zielLat, zielLon);
  if (meterVorher == 0) meterVorher = intern::meter;
  // Warm oder kalt: je näher, desto öfter meldet er sich
  if (millis() - letzterTon > constrain(intern::meter * 150, 1500, 10000)) {
    letzterTon = millis();
    if (FlitziGesicht::liegtStill() > 20000) ;      // abgelegt: Dann zappelt nur das GPS, und er darf einschlafen
    else if (intern::meter < meterVorher - 1) { FlitziStimme::sage(FlitziStimme::JA); FlitziGesicht::zeige(FlitziGesicht::LACHEN, 1200); }
    else if (intern::meter > meterVorher + 3) FlitziStimme::sage(FlitziStimme::BRUMMEL);
    meterVorher = intern::meter;
  }
  nah = empfang(gps) && intern::meter < 6 ? nah + 1 : 0;   // GPS irrt sich um ein paar Meter: fünfmal nacheinander nah heißt da
  if (nah < 5) return false;
  dauer = (millis() - seit) / 1000;
  neuePhase(GEFUNDEN);
  FlitziGesicht::jubeln(6000);
  FlitziStimme::sage(FlitziStimme::REKORD);
  FlitziWeb::sage("Schatz gefunden in " + String(dauer / 60) + " Minuten und " + String(dauer % 60) + " Sekunden!");
  return true;
}

// Eine kleine Schatzkiste, 40 breit und 25 hoch, x/y ist oben links
template <class D> void kiste(D& d, int x, int y) {
  d.drawRFrame(x, y, 40, 14, 5);                    // Deckel
  d.drawFrame(x, y + 10, 40, 15);
  d.drawLine(x + 8, y + 1, x + 8, y + 23); d.drawLine(x + 31, y + 1, x + 31, y + 23);
  d.drawBox(x + 16, y + 8, 8, 9);
  d.setDrawColor(0); d.drawBox(x + 19, y + 11, 2, 3); d.setDrawColor(1);
}

template <class D, class GPS> void zeichne(D& d, GPS& gps) {
  using namespace intern;
  auto zeile = [&](int y, const char* t) { d.drawUTF8(97 - d.getUTF8Width(t) / 2, y + FlitziOben::rueck(y < 20 ? 6 : 4), t); };   // unter der Statuszeile
  d.setFont(u8g2_font_6x12_tf);
  if (intern::phase == GEFUNDEN) {
    char z[24]; snprintf(z, sizeof z, "%lu:%02lu", dauer / 60, dauer % 60);
    zeile(14, "Gefunden!"); zeile(44, "Schau"); zeile(56, "genau!");
    d.setFont(u8g2_font_helvB10_tr); zeile(30, z);
  } else if (intern::phase == VERSTECKT && (long)(ortBis - millis()) > 0) {   // gerade gemerkt: hier liegt er
    zeile(14, "Gemerkt!"); zeile(36, String(zielLat, 5).c_str()); zeile(50, String(zielLon, 5).c_str());
  } else if (intern::phase == VERSTECKT) {
    zeile(14, "Schatz"); zeile(26, "versteckt!"); zeile(46, "Suchen?"); zeile(58, "Knopf!");
  } else if (!FlitziSinne::ortBekannt(gps) || (intern::phase == LEER && !empfang(gps))) {   // noch kein guter Empfang: Satelliten zählen
    zeile(18, "Satelliten"); zeile(54, "Raus!");
    d.setFont(u8g2_font_helvB10_tr); zeile(36, String(gps.satellites.value()).c_str());
  } else if (intern::phase == LEER) {
    zeile(14, "Schatz"); zeile(26, "verstecken"); zeile(46, "dann"); zeile(58, "Knopf!");
  } else if (intern::phase == MERKEN) {
    zeile(12, "Still!");
    d.setFont(u8g2_font_logisoso28_tn);
    zeile(52, String(max(0, 10 - (int)((millis() - seit) / 1000))).c_str());
  } else
    FlitziKompass::zeichne(d, GPS::courseTo(gps.location.lat(), gps.location.lng(), zielLat, zielLon), intern::meter, millis());
}

}  // namespace FlitziSchatz
