// FlitziForschen: die Forscher-Werkzeuge. Sieben für Experimente: Kurve, Stoppuhr, Winkel, Ton, Magnet, Funk und Geheimcode.
//
//   FlitziForschen::an();  FlitziForschen::aus();          // gewählt oder verlassen
//   FlitziForschen::klasse(4);                             // Klassen-Modus für Team 4, 0: zu Hause
//   FlitziForschen::fuehle(ax, ay, az, ms);                // jeder Wert mit Schwerkraft
//   FlitziForschen::drehe(x, y, z, ms);                    // jede Drehung (rad/s)
//   FlitziForschen::magnetfeld(x, y, z, ms);               // solange braucht() MAGNET ist
//   FlitziForschen::hoere(id, dbm, ms);                    // solange braucht() FUNK ist
//   FlitziForschen::nachricht("IOLWCL", team);             // solange braucht() CODE ist
//   FlitziForschen::startknopf(ms);  FlitziForschen::stoppknopf(ms);  FlitziForschen::zurueck(ms);
//   int32_t w[10]; int n = FlitziForschen::werte(w, ms);   // die Messwerte für den Empfangs-Flitzi, 0: gerade gibt es keine
//   if (FlitziForschen::neuesErgebnis()) …               // einmal, wenn eine Messung fest ist
//   switch (FlitziForschen::weiter(ms, nurEinKnopf)) …     // in loop(): was gerade passiert ist
//
// Zuerst sucht man ein Werkzeug aus: ■ blättert, ▶ legt los, ▶ 3 Sekunden halten führt ins Hauptmenü. Beim Messen hält ▶ an oder fängt neu an, ■ geht zurück.
// Beim Ton machen die Knöpfe höher und tiefer, zurück geht es, wenn man ▶ 3 Sekunden hält.
// Mit nur einem Knopf blättert er, nach 5 Sekunden geht es los, und 3 Sekunden halten geht zurück.
// Nichts davon kommt ins Logbuch. Die Rechnung steht in FlitziMessen.h, das Bild in FlitziForscherBild.h.
#pragma once
#include "FlitziMessen.h"

namespace FlitziForschen {
enum Werkzeug { KURVE, STOPPUHR, WINKEL, TON, MAGNET, FUNK, CODE, WERKZEUGE };   // die Nummern stehen im Speicher und in FlitziWeb.h
enum Schritt { WAHL, BEREIT, MISST, FEST };                  // BEREIT: Stoppuhr, Winkel und Ton warten auf ▶
enum Ereignis { NICHTS, SCHWINGT, GEZAEHLT, FERTIG, AUFHOEREN, NAEHER, POST };   // NAEHER: der Magnet lässt ihn piepsen
static const char* const NAME[] = {"Kurve", "Stoppuhr", "Winkel", "Ton", "Magnet", "Funk", "Geheimcode", "Zurück"};
static const uint32_t VON_SELBST = 5000;                     // mit nur einem Knopf: So lange nichts gedrückt, dann geht es los
static const uint32_t WACH = 30 * 60000UL;                   // so lange misst er, ohne einzuschlafen
static const uint32_t TON_LANG = 5 * 60000UL;                // dann ist von selbst Ruhe, falls ihn jemand vergisst
static const uint32_t KNOBELN = 20000;                       // so lange bleibt eine Nachricht mindestens stehen
static const int TIEFSTER = 420, HOECHSTER = 460;            // Hertz. Weiter weg vom a wummert es nicht mehr, es klingt nur schief

namespace intern {
static int dran = KURVE, team = 0;                           // dran: dieses Werkzeug, auch der Platz „Zurück“
static Schritt stand = WAHL;
static uint32_t seit = 0;                                    // letzter Druck oder letzter Wechsel
static uint8_t ohne = 0;                                     // ein Bit je Werkzeug: Flitzi ist ausgeblendet
static bool schluss = false;
static FlitziMessen::Kurve kurve;
static FlitziMessen::Schaukel uhr;
static FlitziMessen::Winkel winkel;
static FlitziMessen::Magnet magnet;
static FlitziMessen::Funk funk;
static int hertz = 440, schluessel = 0;
static bool stumm = false;                                   // am Handy ist der Ton aus
struct Nachricht { char text[FlitziMessen::Geheimcode::LANG + 1]; int team; };
static Nachricht nachricht = {}, neue = {};                  // neue: wartet, bis niemand mehr an der alten knobelt
static bool neueDa = false;
static uint32_t geknobelt = 0, geschickt = 0;

inline int plaetze() { return team ? WERKZEUGE : WERKZEUGE + 1; }   // in der Klasse gibt es kein „Zurück“
static bool ergebnis = false;                                // gerade fest geworden
inline void geheZu(Schritt s, uint32_t ms) { ergebnis = s == FEST; stand = s; seit = ms; }
inline void oeffne(uint32_t ms) {
  if (dran == WERKZEUGE) { schluss = true; return; }
  if (dran == KURVE) kurve.neu();
  if (dran == MAGNET) magnet.neu();
  if (dran == FUNK) funk.neu();
  geheZu(dran == STOPPUHR || dran == WINKEL || dran == TON ? BEREIT : MISST, ms);
}
inline int rundum(int wert, int tief, int hoch) { return wert > hoch ? tief : wert < tief ? hoch : wert; }
}  // namespace intern

inline void an(uint32_t ms) { intern::dran = KURVE; intern::schluss = intern::neueDa = false; intern::nachricht.text[0] = 0; intern::geheZu(WAHL, ms); }
inline void aus() { intern::stand = WAHL; intern::schluss = false; }
inline void klasse(int team) { intern::team = team; if (intern::dran >= intern::plaetze()) intern::dran = KURVE; }
inline int team() { return intern::team; }
inline int werkzeug() { return intern::dran; }
inline Schritt schritt() { return intern::stand; }
inline bool misst(uint32_t ms) { return intern::stand != WAHL && ms - intern::seit < WACH; }   // auch eine angehaltene Messung bleibt stehen, zum Abschreiben
inline void warte(uint32_t ms) { if (intern::stand == WAHL) intern::seit = ms; }
inline uint8_t ohneFlitzi() { return intern::ohne; }
inline void ohneFlitzi(uint8_t bits) { intern::ohne = bits; }
inline void nimm(int nr, uint32_t ms) { intern::dran = nr; intern::oeffne(ms); }   // am Handy angetippt

// Dieses Werkzeug braucht gerade Magnetsensor, Funk oder Nachrichten. WERKZEUGE: keins davon
inline int braucht() { return intern::stand != WAHL && intern::dran >= MAGNET ? intern::dran : (int)WERKZEUGE; }
inline int dauerton() { return intern::dran == TON && intern::stand == MISST ? intern::hertz : 0; }   // Hertz, 0: still
inline void stumm(bool ja) { intern::stumm = ja; }
// Ton: 1 Hertz höher oder tiefer. Geheimcode: anderer Schlüssel, 0 heißt noch gar nicht verschoben
inline void dreh(int um, uint32_t ms) {
  using namespace intern;
  if (stand == WAHL) return;
  if (dran == TON) hertz = rundum(hertz + um, TIEFSTER, HOECHSTER);
  if (dran == CODE) { schluessel = rundum(schluessel + um, 0, 25); geknobelt = ms; }
  seit = ms;
}
inline int drehwert() { return intern::dran == CODE ? intern::schluessel : intern::hertz; }   // fürs Handy

inline void zurueck(uint32_t ms) { intern::geheZu(WAHL, ms); }
inline void blaettern(uint32_t ms) { intern::dran = (intern::dran + 1) % intern::plaetze(); intern::seit = ms; }
inline void stoppknopf(uint32_t ms) {
  if (intern::stand == WAHL) blaettern(ms);
  else if (dauerton()) dreh(-1, ms);
  else zurueck(ms);
}
inline void startknopf(uint32_t ms) {
  using namespace intern;
  if (stand == WAHL) { oeffne(ms); return; }
  if (dauerton() || dran == CODE) { dreh(1, ms); return; }
  if (dran == MAGNET) { magnet.null(); seit = ms; return; }
  if (stand == MISST) {
    if (dran == STOPPUHR) uhr.halt(ms);
    geheZu(FEST, ms);
    return;
  }
  if (stand == FEST && dran == WINKEL) { geheZu(BEREIT, ms); return; }   // vor jeder Messung liegt das Brett wieder flach
  if (dran == KURVE) kurve.neu();
  if (dran == STOPPUHR) uhr.start(ms);
  if (dran == WINKEL) winkel.null();
  geheZu(MISST, ms);
}

inline void fuehle(float ax, float ay, float az, uint32_t ms) {
  using namespace intern;
  if (dran == KURVE && stand == MISST) kurve.fuehle(sqrtf(ax * ax + ay * ay + az * az), ms);
  if (dran == WINKEL && stand != FEST) winkel.fuehle(ax, ay, az);
}
inline void drehe(float x, float y, float z, uint32_t ms) {
  using namespace intern;
  if (dran == STOPPUHR && stand == MISST) uhr.drehe(x, y, z, ms);
}

inline void magnetfeld(float x, float y, float z, uint32_t ms) { if (braucht() == MAGNET) intern::magnet.fuehle(x, y, z, ms); }
inline void hoere(uint32_t id, int dbm, uint32_t ms) { if (braucht() == FUNK && intern::stand == MISST) intern::funk.hoere(id, dbm, ms); }
inline void nachricht(const char* text, int team) {
  FlitziMessen::Geheimcode::sauber(text, intern::neue.text);
  intern::neue.team = team; intern::neueDa = intern::neue.text[0];
}
inline void geschickt(uint32_t ms) { intern::geschickt = ms ? ms : 1; }

inline bool neuesErgebnis() { bool ja = intern::ergebnis; intern::ergebnis = false; return ja; }
namespace intern {
// Höchster und tiefster Wert, beim Messen dahinter die letzten vier Spalten. Vorher sind nicht genug neue da: 0
inline int kurvenwerte(int32_t* w) {
  static const int SCHUB = 4;
  static uint32_t verschickt = 0;
  auto tausendstel = [](float g) { return (int32_t)lroundf(g * 1000); };
  w[0] = tausendstel(kurve.hoch); w[1] = tausendstel(kurve.tief);
  if (stand == FEST) return 2;
  if (kurve.alle < verschickt) verschickt = 0;               // die Kurve hat neu angefangen
  if (kurve.alle - verschickt < SCHUB) return 0;
  verschickt = kurve.alle;
  for (int i = 0; i < SCHUB; i++) {
    float tief, hoch;
    kurve.spalte(SCHUB - 1 - i, tief, hoch);
    w[2 + 2 * i] = tausendstel(tief); w[3 + 2 * i] = tausendstel(hoch);
  }
  return 2 + 2 * SCHUB;
}
}  // namespace intern
// Was die Zahlen bedeuten, steht in FlitziMesspost.h
inline int werte(int32_t* w, uint32_t ms) {
  using namespace intern;
  if (stand != MISST && stand != FEST) return 0;
  switch (dran) {
    case KURVE: return kurvenwerte(w);
    case STOPPUHR: w[0] = uhr.zahl() < 0 ? 0 : uhr.zahl(); w[1] = uhr.zahl() < 0 ? 0 : uhr.dauer(ms); w[2] = lroundf(uhr.einmal()); return 3;
    case WINKEL: w[0] = winkel.grad(); return 1;
    case MAGNET: w[0] = magnet.wert(); w[1] = magnet.zuStark(); return magnet.da(ms) ? 2 : 0;
    case FUNK: w[0] = funk.da(ms) ? funk.dbm() : 0; w[1] = funk.da(ms); return 2;
    default: return 0;                                       // der Ton und der Geheimcode messen nichts
  }
}

namespace intern {
inline Ereignis magnetPiept(uint32_t ms) {
  static uint32_t piep = 0;
  uint32_t takt = magnet.da(ms) ? magnet.takt() : 0;
  if (!takt || ms - piep < takt) return NICHTS;
  piep = ms;
  return NAEHER;
}
inline Ereignis postIstDa(uint32_t ms) {
  if (!neueDa || (nachricht.text[0] && ms - geknobelt < KNOBELN)) return NICHTS;
  nachricht = neue; neueDa = false; geknobelt = ms;
  return POST;
}
}  // namespace intern

inline Ereignis weiter(uint32_t ms, bool nurEinKnopf) {
  using namespace intern;
  static int gezaehlt = -1;
  if (nurEinKnopf && stand == WAHL && !schluss && ms - seit >= VON_SELBST) oeffne(ms);
  if (schluss) { schluss = false; dran = KURVE; return AUFHOEREN; }
  if (dauerton() && ms - seit > TON_LANG) geheZu(BEREIT, ms);
  if (braucht() == MAGNET) return magnetPiept(ms);
  if (braucht() == CODE) return postIstDa(ms);
  if (dran != STOPPUHR || stand != MISST) { gezaehlt = -1; return NICHTS; }
  int n = uhr.zahl();
  if (n == gezaehlt) return NICHTS;
  bool los = gezaehlt < 0 && n == 0;
  gezaehlt = n;
  if (n >= FlitziMessen::Schaukel::ZIEL) { geheZu(FEST, ms); return FERTIG; }
  return n < 0 ? NICHTS : los ? SCHWINGT : GEZAEHLT;
}
}  // namespace FlitziForschen
