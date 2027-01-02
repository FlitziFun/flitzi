// FlitziForschen: die Forscher-Werkzeuge. Kurve, Schaukeluhr, Winkel, Ton, Magnet, Funk, Geheimcode, Kompass, Schall und Stoppuhr.
//
//   FlitziForschen::an();  FlitziForschen::aus();          // gewählt oder verlassen
//   FlitziForschen::klasse(4);                             // Klassen-Modus für Team 4, 0: zu Hause
//   FlitziForschen::fuehle(ax, ay, az, ms);                // jeder Wert mit Schwerkraft
//   FlitziForschen::drehe(x, y, z, ms);                    // jede Drehung (rad/s)
//   FlitziForschen::magnetfeld(x, y, z, ms);               // solange braucht() MAGNET ist
//   FlitziForschen::hoere(id, nummer, art, name, dbm, ms);  // solange braucht() FUNK ist
//   FlitziForschen::nachricht("IOLWCL", team);             // solange braucht() CODE ist
//   FlitziForschen::norden(kompass);                       // Richtung und Ort, solange braucht() KOMPASS ist
//   FlitziForschen::stoppGedrueckt(ms);                    // beim Drücken, stoppknopf() kommt erst beim Loslassen
//   FlitziForschen::startknopf(ms);  FlitziForschen::stoppknopf(ms);  FlitziForschen::zurueck(ms);
//   FlitziForschen::starteNeu(WINKEL, ms);  FlitziForschen::halteAn(ms);   // vom Laptop aus für die ganze Klasse
//   int32_t w[10]; int n = FlitziForschen::werte(w, ms);   // die Messwerte für den Empfangs-Flitzi, 0: gerade gibt es keine
//   if (FlitziForschen::neuesErgebnis()) …               // einmal, wenn eine Messung fest ist
//   switch (FlitziForschen::weiter(ms, nurEinKnopf)) …     // in loop(): was gerade passiert ist
//
// Zuerst sucht man ein Werkzeug aus: ■ blättert, ▶ legt los, ▶ 3 Sekunden halten führt ins Hauptmenü. Beim Messen hält ▶ an oder fängt neu an, ■ geht zurück.
// Beim Ton machen die Knöpfe höher und tiefer, zurück geht es, wenn man ▶ 3 Sekunden hält.
// Bei der Stoppuhr heißt es wie auf den Knöpfen: ▶ startet und merkt sich Runden, ■ stoppt, stellt auf null und geht dann zurück.
// Mit nur einem Knopf blättert er, nach 5 Sekunden geht es los, und 3 Sekunden halten geht zurück.
// Nichts davon kommt ins Logbuch. Die Rechnung steht in FlitziMessen.h, das Bild in FlitziForscherBild.h.
#pragma once
#include "FlitziMessen.h"
#include "FlitziSchall.h"
#include "FlitziStoppuhr.h"

namespace FlitziForschen {
enum Werkzeug { KURVE, SCHAUKELUHR, WINKEL, TON, MAGNET, FUNK, CODE, KOMPASS, SCHALL, STOPPUHR, WERKZEUGE };   // die Nummern stehen im Speicher und in WebStartseite.h
enum Schritt { WAHL, BEREIT, MISST, FEST };                  // BEREIT: Schaukeluhr, Winkel, Ton und Stoppuhr warten auf ▶
enum Ereignis { NICHTS, SCHWINGT, GEZAEHLT, FERTIG, AUFHOEREN, NAEHER, POST, GEBLAETTERT, RUNDE };   // NAEHER: der Magnet lässt ihn piepsen
static const char* const NAME[] = {"Kurve", "Schaukeluhr", "Winkel", "Ton", "Magnet", "Funk", "Geheimcode", "Kompass", "Schall", "Stoppuhr", "Zurück"};
static const uint32_t VON_SELBST = 5000;                     // mit nur einem Knopf: So lange nichts gedrückt, dann geht es los
static const uint32_t WACH = 30 * 60000UL;                   // so lange misst er, ohne einzuschlafen
static const uint32_t TON_LANG = 5 * 60000UL;                // dann ist von selbst Ruhe, falls ihn jemand vergisst
static const uint32_t KNOBELN = 20000;                       // so lange bleibt eine Nachricht mindestens stehen
static const uint32_t EINPENDELN = 1000;                    // so lange fühlt der Winkel nach, bevor er vom Laptop aus auf null geht
static const int TIEFSTER = 420, HOECHSTER = 460;            // Hertz. Weiter weg vom a wummert es nicht mehr, es klingt nur schief

namespace intern {
static int dran = KURVE, team = 0;                           // dran: dieses Werkzeug, auch der Platz „Zurück“
static Schritt stand = WAHL;
static uint32_t seit = 0;                                    // letzter Druck oder letzter Wechsel
static uint16_t ohne = 0;                                    // ein Bit je Werkzeug: Flitzi ist ausgeblendet
static bool schluss = false, geblaettert = false;
static FlitziMessen::Kurve kurve;
static FlitziMessen::Schaukel uhr;
static FlitziMessen::Winkel winkel;
static FlitziMessen::Magnet magnet;
static FlitziMessen::Funk funk;
static FlitziMessen::Kompass kompass;
static FlitziSchall::Werkzeug schall;
static FlitziStoppuhr stoppuhr;
static Ereignis uhrKlingt = NICHTS;                          // Stoppuhr: was der letzte Druck getan hat
static bool schonGestoppt = false;                           // das Loslassen von ■ zählt dann nicht mehr
static bool einKnopf = false;
static FlitziMessen::Kompass::Seite kompassSeite = FlitziMessen::Kompass::RICHTUNG;   // ▶ blättert weiter
static int hertz = 440, schluessel = 0;
static bool stumm = false;                                   // am Handy ist der Ton aus
struct Nachricht { char text[FlitziMessen::Geheimcode::LANG + 1]; int team; };
static Nachricht nachricht = {}, neue = {};                  // neue: wartet, bis niemand mehr an der alten knobelt
static bool neueDa = false;
static uint32_t geknobelt = 0, geschickt = 0;

inline int plaetze() { return team ? WERKZEUGE : WERKZEUGE + 1; }   // in der Klasse gibt es kein „Zurück“
static bool ergebnis = false;                                // gerade fest geworden
static bool gleichLos = false;                               // Winkel: vom Laptop aus gestartet, pendelt sich noch ein
inline void geheZu(Schritt s, uint32_t ms) { ergebnis = s == FEST; gleichLos = false; stand = s; seit = ms; }
inline void oeffne(uint32_t ms) {
  if (dran == WERKZEUGE) { schluss = true; return; }
  if (dran == KURVE) kurve.neu();
  if (dran == MAGNET) magnet.neu();
  if (dran == FUNK) funk.neu();
  if (dran == KOMPASS) { kompass = {}; kompassSeite = FlitziMessen::Kompass::RICHTUNG; }
  if (dran == SCHALL) schall.oeffne(ms);
  if (dran == STOPPUHR) stoppuhr = {};
  geheZu(dran == SCHAUKELUHR || dran == WINKEL || dran == TON || dran == STOPPUHR ? BEREIT : MISST, ms);
}
inline void beginne(uint32_t ms) {
  if (dran == KURVE) kurve.neu();
  if (dran == SCHAUKELUHR) uhr.start(ms);
  if (dran == WINKEL) winkel.null();
  geheZu(MISST, ms);
}
inline void halte(uint32_t ms) {
  if (dran == SCHAUKELUHR) uhr.halt(ms);
  geheZu(FEST, ms);
}
// ▶ bei der Stoppuhr. Mit nur einem Knopf startet, stoppt und nullt er nacheinander
inline void uhrStoppt(uint32_t ms) { stoppuhr.stopp(ms); geheZu(FEST, ms); uhrKlingt = SCHWINGT; }
inline void uhrKnopf(uint32_t ms) {
  if (stand == MISST && einKnopf) uhrStoppt(ms);
  else if (stand == MISST) { stoppuhr.runde(ms); seit = ms; uhrKlingt = RUNDE; }
  else if (stand == FEST && einKnopf) oeffne(ms);
  else { stoppuhr.start(ms); geheZu(MISST, ms); uhrKlingt = SCHWINGT; }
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
inline uint16_t ohneFlitzi() { return intern::ohne; }
inline void ohneFlitzi(uint16_t bits) { intern::ohne = bits; }
inline void nimm(int nr, uint32_t ms) { intern::dran = nr; intern::oeffne(ms); }   // am Handy angetippt

// Dieses Werkzeug braucht gerade Magnetsensor, Funk, Nachrichten oder GPS. SCHALL, STOPPUHR und WERKZEUGE: keins davon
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
// Gerade gibt es etwas auszusuchen. Mit nur einem Knopf blättert er dann
inline bool suchtAus() { return intern::stand == WAHL || (intern::dran == SCHALL && intern::schall.suchtAus()); }
inline void blaettern(uint32_t ms) {
  intern::seit = ms; intern::geblaettert = true;
  if (intern::stand == WAHL) intern::dran = (intern::dran + 1) % intern::plaetze(); else intern::schall.weiter(ms);
}
// Die Stoppuhr hält schon beim Drücken an, sonst zählt sie mit, wie lange der Finger liegen bleibt
inline void stoppGedrueckt(uint32_t ms) {
  using namespace intern;
  schonGestoppt = dran == STOPPUHR && stand == MISST;
  if (schonGestoppt) uhrStoppt(ms);
}
inline void stoppknopf(uint32_t ms) {
  if (intern::schonGestoppt) { intern::schonGestoppt = false; return; }
  if (suchtAus()) blaettern(ms);
  else if (intern::dran == SCHALL) { intern::schall.stopp(ms); intern::seit = ms; }
  else if (dauerton()) dreh(-1, ms);
  else if (intern::dran == STOPPUHR && intern::stand == FEST) intern::oeffne(ms);   // auf null
  else zurueck(ms);
}
inline void startknopf(uint32_t ms) {
  using namespace intern;
  if (stand == WAHL) { oeffne(ms); return; }
  if (dauerton() || dran == CODE) { dreh(1, ms); return; }
  if (dran == MAGNET) { magnet.null(); seit = ms; return; }
  if (dran == KOMPASS) { kompassSeite = FlitziMessen::Kompass::danach(kompassSeite); seit = ms; return; }
  if (dran == FUNK) { funk.weiter(ms); seit = ms; return; }
  if (dran == SCHALL) {
    const bool zaehlte = schall.seite == FlitziSchall::Werkzeug::ZAEHLT;
    if (!schall.start(ms)) { zurueck(ms); return; }
    seit = ms;
    ergebnis = zaehlte && schall.gestopptGilt(ms) && schall.art == FlitziSchall::Werkzeug::SCHALLTEMPO;   // jeder Schlag ist ein Ergebnis
    return;
  }
  if (dran == STOPPUHR) { uhrKnopf(ms); return; }
  if (stand == MISST) { halte(ms); return; }
  if (stand == FEST && dran == WINKEL) { geheZu(BEREIT, ms); return; }   // vor jeder Messung liegt das Brett wieder flach
  beginne(ms);
}
// Alle fangen zugleich neu an, egal was sie gerade offen haben
inline void starteNeu(int nr, uint32_t ms) {
  using namespace intern;
  if (dran != nr || stand == WAHL) { nimm(nr, ms); if (stand == MISST) return; }   // Kurve, Magnet und Funk laufen gleich nach dem Öffnen
  if (dran >= FUNK) return;
  if (dran == MAGNET) { startknopf(ms); return; }
  if (dran == WINKEL && (stand != BEREIT || ms - seit < EINPENDELN)) { geheZu(BEREIT, ms); gleichLos = true; return; }
  beginne(ms);
}
// Magnet, Funk, Geheimcode, Kompass und Schall haben kein Ergebnis zum Festhalten, und die Stoppuhr drückt jeder selbst
inline void halteAn(uint32_t ms) {
  using namespace intern;
  if (gleichLos) gleichLos = false;
  if (stand != MISST || dran == MAGNET || dran >= FUNK) return;
  if (dran == TON) geheZu(BEREIT, ms); else halte(ms);
}

inline void fuehle(float ax, float ay, float az, uint32_t ms) {
  using namespace intern;
  if (dran == KURVE && stand == MISST) kurve.fuehle(sqrtf(ax * ax + ay * ay + az * az), ms);
  if (dran == WINKEL && stand != FEST) winkel.fuehle(ax, ay, az);
}
inline void drehe(float x, float y, float z, uint32_t ms) {
  using namespace intern;
  if (dran == SCHAUKELUHR && stand == MISST) uhr.drehe(x, y, z, ms);
}

inline void magnetfeld(float x, float y, float z, uint32_t ms) { if (braucht() == MAGNET) intern::magnet.fuehle(x, y, z, ms); }
inline void hoere(uint32_t id, uint16_t nummer, FlitziMessen::Funk::Wer art, const char* name, int dbm, uint32_t ms) {
  if (braucht() == FUNK) intern::funk.hoere(id, nummer, art, name, dbm, ms);
}
inline void norden(const FlitziMessen::Kompass& k) { intern::kompass = k; }
inline void nachricht(const char* text, int team) {
  FlitziMessen::Geheimcode::sauber(text, intern::neue.text);
  intern::neue.team = team; intern::neueDa = intern::neue.text[0];
}
// Das eigene Wort steht auch auf diesem Flitzi, unverraten beim Schlüssel 0: So kann es ein anderes Kind am selben Gerät knacken.
inline void geschickt(const char* wort, uint32_t ms) {
  intern::geschickt = ms ? ms : 1;
  snprintf(intern::nachricht.text, sizeof intern::nachricht.text, "%s", wort);
  intern::nachricht.team = intern::team; intern::schluessel = 0; intern::geknobelt = ms;
}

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
    case SCHAUKELUHR: w[0] = uhr.zahl() < 0 ? 0 : uhr.zahl(); w[1] = uhr.zahl() < 0 ? 0 : uhr.dauer(ms); w[2] = lroundf(uhr.einmal()); return 3;
    case WINKEL: w[0] = winkel.grad(); return 1;
    case MAGNET: w[0] = magnet.wert(); w[1] = magnet.zuStark(); return magnet.da(ms) ? 2 : 0;
    case FUNK: w[0] = funk.da(ms) ? funk.dbm() : 0; w[1] = funk.da(ms); w[2] = funk.wen() ? funk.wen()->nummer : 0; return 3;
    case SCHALL:                                             // nur das Experiment, wie weit ein Gewitter weg ist, bleibt auf dem Display
      if (schall.art != FlitziSchall::Werkzeug::SCHALLTEMPO || !schall.tempo.anzahl()) return 0;
      w[0] = schall.tempo.meter; w[1] = schall.gestoppt(ms); return 2;
    default: return 0;                                       // Ton und Geheimcode messen nichts, und wo er ist, verrät der Kompass niemandem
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
// Ein Piep, sobald er stoppt und wenn das Ergebnis da ist. Mit nur einem Knopf geht es nach 5 Sekunden von selbst weiter
inline Ereignis schallWeiter(uint32_t ms, bool nurEinKnopf) {
  static FlitziSchall::Werkzeug::Seite davor = FlitziSchall::Werkzeug::AUSSUCHEN;
  schall.zeitLaeuft(ms);
  if (nurEinKnopf && schall.suchtAus() && schall.ruht(ms) >= VON_SELBST && !schall.start(ms)) { zurueck(ms); return NICHTS; }
  const bool neu = schall.seite != davor;
  davor = schall.seite;
  return neu && schall.seite >= FlitziSchall::Werkzeug::ZAEHLT ? SCHWINGT : NICHTS;
}
}  // namespace intern

inline Ereignis weiter(uint32_t ms, bool nurEinKnopf) {
  using namespace intern;
  static int gezaehlt = -1;
  einKnopf = nurEinKnopf;
  if (nurEinKnopf && stand == WAHL && !schluss && ms - seit >= VON_SELBST) oeffne(ms);
  if (schluss) { schluss = false; dran = KURVE; return AUFHOEREN; }
  if (geblaettert) { geblaettert = false; return GEBLAETTERT; }
  if (gleichLos && ms - seit >= EINPENDELN) beginne(ms);
  if (dauerton() && ms - seit > TON_LANG) geheZu(BEREIT, ms);
  if (braucht() == MAGNET) return magnetPiept(ms);
  if (braucht() == CODE) return postIstDa(ms);
  if (stand != WAHL && dran == SCHALL) return schallWeiter(ms, nurEinKnopf);
  if (uhrKlingt != NICHTS) { const Ereignis e = uhrKlingt; uhrKlingt = NICHTS; return e; }
  if (dran != SCHAUKELUHR || stand != MISST) { gezaehlt = -1; return NICHTS; }
  int n = uhr.zahl();
  if (n == gezaehlt) return NICHTS;
  bool los = gezaehlt < 0 && n == 0;
  gezaehlt = n;
  if (n >= FlitziMessen::Schaukel::ZIEL) { geheZu(FEST, ms); return FERTIG; }
  return n < 0 ? NICHTS : los ? SCHWINGT : GEZAEHLT;
}
}  // namespace FlitziForschen
