// Messwerte: was bei welchem Experiment an den Empfangs-Flitzi geht. Wie es dorthin kommt, steht in FlitziMesspost.h.
// Nur die Experimente schicken etwas: die Forscher-Werkzeuge, Wandern (Schulhof), RC-Auto (Ausrollen), Blitzer, Schatzsuche (Erde)
// und die Sonne beim Wetter. Von anderen Fahrten erfährt der Empfänger nichts.
// Wird von flitzi.ino eingebunden und kennt dessen Variablen.
#pragma once
#include <FlitziMesspost.h>

namespace Messwerte {
using namespace FlitziMesspost;
static const uint32_t TAKT = 250;                            // so oft geht der neueste Stand hinaus

namespace intern {
inline void vomWerkzeug(bool dran) {
  int32_t w[WERTE];
  const bool fertig = FlitziForschen::neuesErgebnis();
  if (!fertig && (!dran || FlitziForschen::schritt() != FlitziForschen::MISST)) return;
  const Was was = (Was)FlitziForschen::werkzeug();           // dieselben Nummern
  if (was == SCHALL && !fertig) return;                      // dazwischen gibt es nichts zu zeigen
  const int n = FlitziForschen::werte(w, millis());
  if (!n || (was == SCHAUKELUHR && !w[0])) return;              // hat noch gar nicht geschaukelt
  if (fertig) ergebnis(was, FlitziForschen::team(), w, n);
  else zeige(was, FlitziForschen::team(), w, n);
}
inline void vonDerFahrt() {
  if (womit == WANDERN) { const int32_t w[] = {lroundf(mess.meter), (int32_t)schritte, (int32_t)fahrtSekunden}; zeige(WEG, 0, w, 3); }
  if (womit == RCAUTO) { const int32_t w[] = {lroundf(v * 10), lroundf(top * 10)}; zeige(TEMPO, 0, w, 2); }
}
// Zehn Sekunden still gestanden, und der Ort ist gemerkt
inline void vomSchatz() {
  static bool hatGemessen = false;
  const bool misst = womit == SCHATZ && FlitziSchatz::misst();
  if (hatGemessen && !misst && womit == SCHATZ && FlitziSchatz::versteckt()) {
    const int32_t w[] = {(int32_t)(llround(fabs(FlitziSchatz::ortLat()) * 1e6) % 1000000)};
    ergebnis(BREITE, 0, w, 1);
  }
  hatGemessen = misst;
}
inline void vonDerSonne() {
  if (womit != WETTER || !FlitziWetter::zeigtSonne() || !uhr.geht() || !FlitziNetz::ortDa()) return;
  int32_t w[2];
  if (FlitziWetter::sonnenzeiten(uhr.utc(millis()), FlitziNetz::breite(), FlitziNetz::laenge(), w[0], w[1])) zeige(SONNE, 0, w, 2);
}
}  // namespace intern

// Vor fahrtEnde() aufrufen, solange die Zahlen noch da sind
inline void fahrtZuEnde() {
  if (womit == WANDERN) { const int32_t w[] = {lroundf(mess.meter), (int32_t)schritte, (int32_t)fahrtSekunden}; ergebnis(WEG, 0, w, 3); }
  if (womit == RCAUTO) { const int32_t w[] = {0, lroundf(top * 10)}; ergebnis(TEMPO, 0, w, 2); }
}
inline void geblitzt() {
  const int32_t w[] = {lroundf(FlitziBlitzer::tempo() * 10), FlitziBlitzer::strecke(), lroundf(FlitziBlitzer::sekunden() * 1000)};
  ergebnis(GEBLITZT, 0, w, 3);
}

// In jedem loop(). dran: gerade wird gemessen, keine Auswahl ist offen und Flitzi ist nicht abgeschlossen
inline void lauf(bool dran) {
  static uint32_t zuletzt = 0;
  int code;
  if (FlitziWeb::neuerEmpfaenger(code)) { FlitziMesspost::an(code); speicher.putUShort("empf", code); }
  FlitziMesspost::lauf(millis());
  FlitziWeb::empfaenger(FlitziMesspost::empfaenger(), FlitziMesspost::da(millis()));
  intern::vomSchatz();
  if (womit == FORSCHEN && FlitziForschen::werkzeug() == FlitziForschen::KURVE) { intern::vomWerkzeug(dran); return; }   // sagt selbst, wann vier neue Spalten da sind
  if (millis() - zuletzt < TAKT) return;
  zuletzt = millis();
  if (womit == FORSCHEN) intern::vomWerkzeug(dran);
  else if (dran && unterwegs) intern::vonDerFahrt();
  else if (dran) intern::vonDerSonne();
}
}  // namespace Messwerte
