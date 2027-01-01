// Mission 9 und 10: Flitzi fährt mit. Tacho und Logbuch für Schlitten, Downhill, Wandern und Laufen, dazu zehn Spiele.
//
// Diese Firmware ist eingefroren wie die Missionen davor. Neues kommt nur ins Flitzi Box OS (firmware/flitzi/flitzi.ino), hier werden
// nur grobe Fehler behoben. Sie ist aus dem Box OS entstanden, ohne Internet, Freunde, Schatzsuche, Wetter und Forschen. Fahrten,
// Rekorde und die Nummern der Aktivitäten sind dieselben: Kommt nach Mission 10 das Box OS auf Flitzi, ist alles noch da.
#include <FlitziWeb.h>   // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <FlitziGesicht.h>   // Flitzi lebt: Gesicht mit federndem Hals, Blinzeln, Schwindel …
#include <FlitziStimme.h>    // Flitzis Pieps-Sprache: zwitschern, plappern, kreischen
#include <U8g2lib.h>
#include <FlitziBuckel.h>   // echte Buckel vom Gerüttel unterscheiden
#include <FlitziFelder.h>    // welche Werte neben dem Gesicht stehen, je Aktivität
#include <FlitziTacho.h>     // Zeiger-Tacho rechts neben dem Gesicht (nach U8g2lib.h)
#include <FlitziAus.h>       // ausschalten mit dem Stoppknopf
#include <Adafruit_BNO08x.h>
#include <FlitziSinne.h>     // Bewegungssensor und GPS sicher lesen
#include <FlitziFlug.h>        // misst die Flugzeit bei Sprüngen
#include <TinyGPSPlus.h>
#include <FlitziKartoffel.h> // Heiße Kartoffel: Flitzi tickt und wird weitergegeben
#include <ESP_I2S.h>
#include <Preferences.h>
#include <LittleFS.h>      // Fahrten-Logbuch im eingebauten Speicher
#include <FlitziFahrten.h>  // Logbuch auf der Handy-Seite
#include <FlitziSpeicher.h> // öffnet den Fahrten-Speicher, ohne etwas zu löschen
#include <FlitziListe.h>   // „Unsere Lieder“ am Handy
#include <FlitziQuizSpiel.h> // Song-Quiz mit euren Liedern
#include <FlitziEmpfang.h>   // wie laut ist jeder Satellit?
#include <FlitziStart.h>   // Start, Pause und Ende einer Fahrt
#include <FlitziZeichen.h>   // große Zeichen für Start, Pause und Stopp
#include <FlitziMetronom.h> // Tick-Tack zum Üben
#include <FlitziBlitzer.h>  // stoppt das Tempo über eine abgemessene Strecke
#include <FlitziEi.h>        // Eierlauf: 30 Schritte, ohne dass das Ei aus dem Löffel fällt
#include <FlitziTanz.h>      // Stopptanz: Musik aus, stillhalten
#include <FlitziDuell.h>     // Knopf-Duell: Wer drückt nach dem Piep zuerst?
#include <FlitziSagt.h>      // Flitzi sagt: Bewegungen merken und nachmachen
#include <FlitziEcken.h>     // Eckenjagd: Flitzi ruft eine Ecke, ihr rennt hin
#include <FlitziLiebling.h>  // durch welche Aktivitäten man am Gerät blättert
#include <FlitziKugel.h>     // Kugel-Labyrinth: kippen und rollen lassen
#include <FlitziWach.h>      // hält im Schlaf die Powerbank wach
#include <FlitziTest.h>     // Selbsttest am Handy
#include <FlitziRuf.h>      // I²C-Suche: Wer antwortet an D4 und D5?
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_BNO08x bno;  sh2_SensorValue_t wert;
TinyGPSPlus gps;  I2SClass ton;  Preferences speicher;

float g = 9.8, v = 0, top = 0, rekord = 0;
int buckel = 0, womit = 0;
// Dieselben Nummern wie im Box OS, sie stehen so in den Fahrten. Was dazwischen fehlt, gibt es erst dort.
const int SCHLITTEN = 0, DOWNHILL = 1, WANDERN = 7, LAUFEN = 8;
const int KARTOFFEL = 17, QUIZ = 18, METRONOM = 19, BLITZER = 20, EIERLAUF = 21, TANZ = 22, DUELL = 23, SAGT = 24, ECKEN = 25, KUGEL = 26;
const int AKTIVITAETEN = 27;
const char* const AKTIVITAET[AKTIVITAETEN] = { "Schlitten", "Downhill", "", "", "", "", "", "Wandern", "Laufen", "", "", "", "", "", "", "", "",
  "Kartoffel", "Song-Quiz", "Metronom", "Blitzer", "Eierlauf", "Stopptanz", "Knopf-Duell", "Flitzi sagt", "Eckenjagd", "Labyrinth" };
bool gibtEs(int nr) { return nr >= 0 && nr < AKTIVITAETEN && *AKTIVITAET[nr]; }
bool ohneFahrt() { return womit >= KARTOFFEL; }    // die Spiele: kein Tacho und kein Logbuch
FlitziGesicht::Szene szene() {
  switch (womit) {
    case SCHLITTEN: return FlitziGesicht::RODELN;
    case DOWNHILL: return FlitziGesicht::DOWNHILL;
    case WANDERN: return FlitziGesicht::WANDERN;
    case LAUFEN: return FlitziGesicht::RENNEN;
    default: return FlitziGesicht::TANZEN;
  }
}
// Durch diese blättert man am Gerät, am Handy stehen alle
const uint32_t LIEBLINGE = 1UL << SCHLITTEN | 1UL << DOWNHILL | 1UL << WANDERN | 1UL << LAUFEN | 1UL << EIERLAUF | 1UL << TANZ | 1UL << SAGT;
const char* vorweg() { return ohneFahrt() ? "Spiel:" : "Heute:"; }
bool mitSchritten() { return womit == WANDERN || womit == LAUFEN; }
long schritte = 0;                                 // seit dem Start der Fahrt, zählt der Bewegungssensor selbst
float losAb() { return womit == WANDERN ? 3 : womit == LAUFEN ? 5 : 6; }          // schneller als das: er ist unterwegs
float stehtUnter() { return womit == WANDERN ? 1.5 : womit == LAUFEN ? 3 : 4; }   // langsamer als das: er steht
unsigned long pausenzeit() { return womit == WANDERN ? 300000 : womit == LAUFEN ? 60000 : 20000; }   // so lange stehen: Rast
unsigned long vorlauf() { return mitSchritten() ? 0 : 5000; }   // da braucht man beide Hände: Countdown vor dem Start
unsigned long punktAlle() { return womit == WANDERN ? 5000 : 1000; }   // so oft ein Punkt ins Logbuch, eine Wanderung dauert Stunden
unsigned long letzterDruck = 0;
FlitziBuckel::Zaehler rumpeln;
String name;                                       // aus Mission 2

// ---- Stoppknopf (Mission 10): zweiter Knopf zwischen D8 und GND. 2 Sekunden halten und loslassen sperrt ab,
// nochmal dasselbe sperrt auf. 5 Sekunden halten schaltet ihn aus (FlitziAus.h), ein Druck wieder an.
// Beide Knöpfe zusammen 5 Sekunden halten startet ihn neu. Kurz drücken und noch einmal bestätigen beendet und speichert die Fahrt.
// Läuft keine Fahrt, öffnet ein kurzer Druck die Auswahl vom Einschalten: Jeder weitere blättert, der Startknopf legt los.
// Ohne diesen Knopf läuft Flitzi ganz normal.
bool abgeschlossen = false, displayAus = false;
unsigned long schlafAb = 0;

// ---- Fahrten-Logbuch: jede Fahrt landet in /fahrten.txt (Format siehe logbuch.html auf der Projektseite)
const char* LOGBUCH = "/fahrten.txt";
bool speicherOk = false, unterwegs = false;
int fahrtenAnzahl = 0, buckelSekunde = 0, schritteSekunde = 0;
float stossSekunde = 0;                             // stärkster Stoß in dieser Sekunde, m/s²
unsigned long fahrtStart = 0, letzterPunkt = 0, sprungSekunde = 0;
FlitziStart::Fahrt start;                           // Start und Pause mit dem Startknopf, Ende mit dem Stoppknopf
unsigned long haltAb = 0, frageAb = 0;              // haltAb: seit wann die Fahrtuhr steht, 0: läuft. frageAb: „Wirklich beenden?“
bool frageKlingel = false;                          // gefragt mit dem Startknopf: Dann bestätigt er auch
const unsigned long FRAGE = 6000;                   // so lange wartet er auf den zweiten Druck
bool aufgeschrieben = false;                        // die Fahrt steht schon in der Datei, vorher ist sie nur im Speicher
FlitziZeichen::Zeichen zeichen = FlitziZeichen::KEINS;
const char* zeichenText = "";
unsigned long zeichenAb = 0, zeichenDauer = 0;
unsigned long heuteAb = 0;                         // am Handy gewechselt: 3 Sekunden lang groß zeigen, was jetzt dran ist
bool stoppDa = false;                               // der Stoppknopf hat sich schon gemeldet. Ohne ihn blättert der Startknopf
unsigned long waehltAb = 0;                        // die Auswahl ist offen, zuletzt gedrückt um
void zeige(FlitziZeichen::Zeichen z, const char* text, unsigned long ms = 1800) { zeichen = z; zeichenText = text; zeichenAb = millis(); zeichenDauer = ms; }
double haltLat = 0, haltLon = 0;                    // wo er angehalten hat
FlitziFelder::Mess mess;                            // Weg, Runden und so weiter der laufenden Fahrt
long fahrtSekunden = 0;
bool nimmtAuf() { return unterwegs && !haltAb; }
FlitziFlug::Messer flug;                            // stoppt Sprünge
String puffer;                                      // Punkte sammeln, alle 10 Sekunden speichern
size_t logbuchGroesse = 0;
bool voll = false, fastVoll = false;                // voll: Es wird nichts mehr aufgezeichnet. fastVoll: drei Viertel sind belegt
const char* const VOLL = "Speicher voll: Fahrten herunterladen und löschen.";
void platzPruefen() {
  size_t alles = LittleFS.totalBytes(), belegt = LittleFS.usedBytes();
  voll = alles - belegt < 64 * 1024;
  fastVoll = belegt > alles / 4 * 3;
}

// ---- Abzeichen: Regeln in FlitziAbzeichen.h. Was Flitzi einmal vergeben hat, bleibt, auch wenn die Fahrten gelöscht werden.
FlitziAbzeichen::Fahrt fahrt;
uint64_t abzeichen = 0, neueAbzeichen = 0;          // ein Bit je Abzeichen; neue: noch nicht verkündet

void abzeichenMerken(uint64_t verdient) {           // gleich speichern, falls jemand die Powerbank abzieht
  uint64_t neu = verdient & ~abzeichen;
  if (!neu) return;
  abzeichen |= neu; neueAbzeichen |= neu;
  speicher.putULong64("abz64", abzeichen);
  speicher.putUInt("abzeichen", (uint32_t)abzeichen);   // die ersten 32, falls jemand eine ältere Firmware einspielt
  FlitziWeb::abzeichen(abzeichen);
}

bool sensorDa = false, klingelDa = false;           // haben sich schon gemeldet, für „Flitzi gebaut“

bool abzeichenSagen() {                             // true, wenn es etwas zu feiern gibt
  if (!neueAbzeichen) return false;
  String text;
  int n = 0;
  for (int i = 0; i < FlitziAbzeichen::ANZAHL; i++)
    if (neueAbzeichen >> i & 1) { if (n++) text += ", "; text += FlitziAbzeichen::NAME[i]; }
  neueAbzeichen = 0;
  FlitziWeb::sage((n > 1 ? "Neue Abzeichen: " : "Neues Abzeichen: ") + text + "!");
  return true;
}

// Unix-Zeit aus dem GPS (UTC), 0 wenn es noch keine Uhrzeit hat
uint32_t gpsZeit() {
  if (!gps.date.isValid() || !gps.time.isValid() || gps.date.year() < 2024) return 0;
  int j = gps.date.year(), m = gps.date.month(), t = gps.date.day();
  j -= m <= 2;                                      // Tage seit 1970 (Rechnung nach H. Hinnant)
  long era = j / 400, yoe = j - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t - 1;
  long tage = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
  return tage * 86400UL + gps.time.hour() * 3600UL + gps.time.minute() * 60UL + gps.time.second();
}

void logbuchStand() { FlitziWeb::fahrtenStand(fahrtenAnzahl, (logbuchGroesse + 1023) / 1024); }

// Schreiben dauert einen Moment, deshalb gesammelt und nicht bei jedem Punkt
void logbuchSpeichern() {
  aufgeschrieben = true;
  File f = LittleFS.open(LOGBUCH, FILE_APPEND);
  if (f) { f.print(puffer); logbuchGroesse = f.size(); f.close(); }
  puffer = "";
  platzPruefen();
  logbuchStand();
}

// Fahrt beenden und speichern: Stoppknopf gedrückt, abgeschlossen, etwas anderes gewählt oder sehr lange Rast
void fahrtEnde() {
  start.ende(); frageAb = 0;
  if (!unterwegs) return;
  unterwegs = false;
  if (!aufgeschrieben) {   // keine 10 Sekunden: war wohl ein Versehen
    puffer = ""; fahrtenAnzahl--; haltAb = 0;
    zeige(FlitziZeichen::STOPP, "Zu kurz!");
    FlitziWeb::sage("Das waren keine 10 Sekunden. Diese Fahrt habe ich nicht gespeichert.");
    return;
  }
  fahrt.ende(); abzeichenMerken(fahrt.verdient);
  puffer += "E," + String(((haltAb ? haltAb : millis()) - fahrtStart) / 1000) + "\n";
  haltAb = 0;
  logbuchSpeichern();
  zeige(FlitziZeichen::STOPP, voll ? "Speicher voll!" : fastVoll ? "OK, bald voll!" : "Gespeichert!", voll || fastVoll ? 4000 : 2500);
  if (voll) FlitziWeb::sage(VOLL);
  else FlitziWeb::sage("Fahrt " + String(fahrtenAnzahl) + " gespeichert." + (fastVoll ? " Der Speicher ist bald voll: Ladet eure Fahrten herunter und räumt auf." : ""));
}

// Jede Aktivität hat ihren eigenen Rekord, nur das Wandern keinen.
String rekordName(int nr) { return "rek" + String(nr); }
void rekordLaden() { rekord = ohneFahrt() ? 0 : speicher.getFloat(rekordName(womit).c_str(), 0); }
void rekordPruefen() {                              // unten angekommen, neuer Rekord
  if (top <= rekord || top <= 5 || womit == WANDERN || ohneFahrt()) return;
  rekord = top; speicher.putFloat(rekordName(womit).c_str(), rekord);
  FlitziGesicht::jubeln(5000);                      // Sternaugen, dann Schlagzeug-Solo
  FlitziWeb::sage("Neuer Rekord, " + name + ": " + String(rekord, 0) + " km/h!");
  FlitziStimme::sage(FlitziStimme::REKORD);
}

// Ein Knopf, den man eine Weile hält. Es zählt erst beim Loslassen und nur bis 10 Sekunden: Ist der Knopf
// nass oder verkehrt angeschlossen und klemmt dauernd auf „gedrückt“, passiert nichts.
struct Halteknopf {
  unsigned long seit = 0;                           // 0: nicht gedrückt
  bool scharf = false, gemeldet = false;            // scharf: war seit dem Einschalten schon einmal offen
  bool gehalten(bool zu, unsigned long ms) {        // einmal true, sobald lang genug gehalten
    if (zu && scharf && !seit) { seit = millis(); gemeldet = false; }
    if (!zu || !seit || gemeldet || millis() - seit < ms) return false;
    return gemeldet = true;
  }
  bool losgelassen(bool zu, unsigned long ms) {     // einmal true beim Loslassen
    if (zu) return false;
    unsigned long dauer = seit ? millis() - seit : 0;
    scharf = true; seit = 0;
    return dauer >= ms && dauer < 10000;
  }
};

// Liefert true, solange Flitzi abgeschlossen ist. Dann schläft er: Bild aus, Ton aus, Startknopf ohne
// Wirkung, Löschen gesperrt. Die Startseite im WLAN bleibt an, Fahrten herunterladen geht also.
// Nach dem Einstecken der Powerbank ist er immer offen.
bool schloss() {
  static Halteknopf knopf;
  FlitziAus::neustart(oled, [] { rekordPruefen(); fahrtEnde(); });
  if (FlitziAus::beide() || (womit == DUELL && FlitziDuell::laeuft())) { knopf = Halteknopf(); return abgeschlossen; }   // beim Duell gehört der Stoppknopf einem Kind
  bool zu = digitalRead(D8) == LOW;
  if (knopf.gehalten(zu, 2000)) FlitziStimme::sage(FlitziStimme::JA);   // lang genug, loslassen
  if (zu && knopf.gemeldet && millis() - knopf.seit >= FlitziAus::HALTEN && millis() - knopf.seit < FlitziAus::KLEMMT) {
    FlitziAus::ausschalten(oled, knopf.seit, [] { rekordPruefen(); fahrtEnde(); });
    knopf = Halteknopf();                           // er klemmt: erst wieder zählen, wenn er offen war
    if (displayAus) oled.setPowerSave(1);
    return abgeschlossen;
  }
  unsigned long dauer = !zu && knopf.seit ? millis() - knopf.seit : 0;
  if (dauer > 60 && !stoppDa) { stoppDa = true; speicher.putBool("stoppDa", true); }
  if (dauer > 60 && dauer < 2000 && !abgeschlossen) {   // kurz: Fahrt zu Ende, sonst zur Auswahl
    bool schlief = FlitziGesicht::wecken();
    if (start.offen() && frageAb) { rekordPruefen(); fahrtEnde(); FlitziStimme::sage(FlitziStimme::FREUDE); }
    else if (start.offen()) { frageAb = millis() | 1; frageKlingel = false; start.zaehlt = 0; FlitziStimme::sage(FlitziStimme::FRAGE); }   // erst fragen, der zweite Druck zählt
    else if (start.ende() == FlitziStart::ABBRUCH) FlitziWeb::sage("Dann eben nicht.");
    else if (waehltAb) auswahlWeiter();
    else if (!schlief && !FlitziWeb::gesucht()) auswahlAuf(true);   // schlief er, weckt ihn der erste Druck nur
  }
  if (knopf.losgelassen(zu, 2000)) {
    abgeschlossen = !abgeschlossen; waehltAb = 0;
    if (abgeschlossen) {
      rekordPruefen(); fahrtEnde(); abzeichenSagen();
      top = 0; buckel = 0; schlafAb = millis() + 3000;
      FlitziGesicht::zeige(FlitziGesicht::SCHLAEFT, 5000);
      FlitziStimme::sage(FlitziStimme::MUEDE);
      FlitziWeb::sage("Abgeschlossen. Gute Nacht, " + name + "!");
    } else {
      start.erinnert = false;
      if (displayAus) { oled.setPowerSave(0); displayAus = false; }
      FlitziGesicht::zeige(FlitziGesicht::AUFWACHEN, 2600);
      FlitziStimme::sage(FlitziStimme::AUFWACHEN);
      FlitziWeb::sage("Guten Morgen, " + name + "!");
    }
  }
  if (frageAb && (long)(millis() - frageAb) > (long)FRAGE) frageAb = 0;   // mit Vorzeichen: frageAb kann eine Millisekunde voraus sein
  if (!abgeschlossen) return false;
  int nr; uint32_t zeit;
  if (FlitziWeb::wegGewuenscht(nr, zeit)) FlitziWeb::wegFertig("Flitzi ist abgeschlossen. Erst den Stoppknopf 2 Sekunden halten.");
  if (FlitziWeb::rekordeGewuenscht() | FlitziWeb::loeschenGewuenscht()) FlitziWeb::sage("Abgeschlossen: Erst den Stoppknopf halten, dann löschen.");
  if ((long)(millis() - schlafAb) > 0 && !displayAus) { oled.setPowerSave(1); displayAus = true; }
  return true;
}

void fahrtBeginn() {
  if (!logbuchGroesse) puffer = "FLITZI-FAHRTEN 1\n";
  puffer += "F," + String(gpsZeit()) + "," + String(womit) + "\n";
  unterwegs = true; fahrtStart = letzterPunkt = millis(); haltAb = 0; aufgeschrieben = false;
  buckelSekunde = 0; stossSekunde = 0; sprungSekunde = 0; schritteSekunde = 0; schritte = 0;
  top = 0; buckel = 0;
  fahrt = FlitziAbzeichen::Fahrt(); fahrt.art = womit;
  mess = FlitziFelder::Mess(); fahrtSekunden = 0;
  fahrtenAnzahl++;                                  // in die Datei kommt sie erst nach 10 Sekunden
}

bool weitWeg() {                                    // mehr als 300 m weg von der Stelle, an der er angehalten hat: Dazwischen ist er mitgefahren
  return haltLat && FlitziSinne::ortBekannt(gps) && TinyGPSPlus::distanceBetween(gps.location.lat(), gps.location.lng(), haltLat, haltLon) > 300;
}

// Was Start, Pause und Ende bedeuten. In der Pause steht die Fahrtuhr, ins Logbuch kommt nichts.
void fahrtTut(FlitziStart::Ereignis e) {
  switch (e) {
    case FlitziStart::WARTEN:
      if (voll) { start.ende(); zeige(FlitziZeichen::STOPP, "Speicher voll!", 4000); FlitziWeb::sage(VOLL); FlitziStimme::sage(FlitziStimme::TRAURIG); return; }
      if (!FlitziSinne::ortBekannt(gps)) zeige(FlitziZeichen::WARTEN, "GPS sucht noch", 2500);
      FlitziStimme::sage(FlitziStimme::JA);
      break;
    case FlitziStart::ZAEHLEN:
      FlitziGesicht::wecken(); zeichen = FlitziZeichen::KEINS; heuteAb = 0;
      FlitziStimme::sage(FlitziStimme::JA); FlitziWeb::sage("Festhalten! Gleich geht es los.");
      break;
    case FlitziStart::ABBRUCH:
      if (start.haelt()) zeige(FlitziZeichen::PAUSE, "Pause"); else zeige(FlitziZeichen::STOPP, "Abgebrochen");
      FlitziStimme::sage(FlitziStimme::NEIN); FlitziWeb::sage("Dann eben nicht.");
      break;
    case FlitziStart::START:
      fahrtBeginn();
      zeige(FlitziZeichen::START, AKTIVITAET[womit], 3000);   // „Wandern“, damit alle wissen, was aufgezeichnet wird
      FlitziStimme::sage(FlitziStimme::FREUDE); FlitziWeb::sage("Los geht's! Die Fahrt läuft.");
      break;
    case FlitziStart::ANHALTEN: case FlitziStart::AUTO:
      haltAb = millis() | 1;
      haltLat = haltLon = 0;
      if (FlitziSinne::ortBekannt(gps)) { haltLat = gps.location.lat(); haltLon = gps.location.lng(); }
      if (aufgeschrieben) logbuchSpeichern();
      if (start.z == FlitziStart::PAUSE) zeige(FlitziZeichen::PAUSE, e == FlitziStart::AUTO ? "Pause: Auto?" : "Pause");
      if (start.z == FlitziStart::PAUSE) FlitziStimme::sage(FlitziStimme::MUEDE);
      if (e == FlitziStart::AUTO) FlitziWeb::sage("So schnell zu Fuß? Ich glaube, wir sitzen im Auto. Ich mache Pause.");
      break;
    case FlitziStart::WEITER: {
      unsigned long d = millis() - haltAb;          // die Pause aus der Fahrtuhr nehmen
      fahrtStart += d; letzterPunkt += d; haltAb = 0;
      zeige(FlitziZeichen::START, "Weiter!");
      buckelSekunde = 0; stossSekunde = 0; sprungSekunde = 0; schritteSekunde = 0;
      FlitziStimme::sage(FlitziStimme::JA);
      break;
    }
    case FlitziStart::NEU:                          // die alte Fahrt abschließen, die neue beginnt gleich
      rekordPruefen(); fahrtEnde(); fahrtTut(start.knopf(millis(), false));
      break;
    case FlitziStart::ENDE: rekordPruefen(); fahrtEnde(); break;
    case FlitziStart::ERINNERN:
      FlitziStimme::sage(FlitziStimme::FRAGE); FlitziWeb::sage("Soll ich mitschreiben? Dann den Startknopf drücken.");
      break;
    default: break;
  }
}

void fahrtLauf() {
  FlitziStart::Lage l;
  l.v = v; l.sicher = FlitziSinne::sicher; l.ort = FlitziSinne::ortBekannt(gps);
  l.weitWeg = start.haelt() && weitWeg(); l.zuFuss = mitSchritten();
  l.losAb = losAb(); l.stehtUnter = stehtUnter(); l.rastNach = pausenzeit();
  start.vorlauf = vorlauf();
  FlitziStart::Ereignis e = start.lauf(millis(), l);
  if (e != FlitziStart::NICHTS) fahrtTut(e);
  static int gepiept = 0;                           // Countdown: die letzten drei Sekunden hört man
  int rest = start.zaehlt ? start.rest(millis()) : 0;
  if (rest != gepiept) { gepiept = rest; if (rest && rest <= 3) FlitziStimme::sage(FlitziStimme::PIEP); }
  static unsigned long rollt = 0;                   // in der Pause losgefahren: einmal fragen, ob es weitergeht
  static bool gefragt = false;
  if (start.z != FlitziStart::PAUSE) { rollt = 0; gefragt = false; }
  else if (l.sicher <= losAb()) rollt = 0;
  else if (!rollt) rollt = millis() | 1;
  else if (!gefragt && millis() - rollt > 10000) {
    gefragt = true;
    zeige(FlitziZeichen::PAUSE, "Weiter? Knopf!", 4000);
    FlitziStimme::sage(FlitziStimme::FRAGE);
  }
}

const char* fahrtText() {                           // unten im Tacho, sonst stehen dort Top und Rekord
  switch (start.z) {
    case FlitziStart::WARTET: return "GPS sucht";
    case FlitziStart::PAUSE: return (millis() / 1500) & 1 ? "Knopf: weiter" : "Pause";
    case FlitziStart::RAST: return "Rast";
    default: if (unterwegs) return nullptr; return v > losAb() || (millis() / 2500) & 1 ? "Knopf: los!" : nullptr;
  }
}

// Eine Fahrt aus dem Logbuch nehmen: alles andere in eine neue Datei schreiben und dann tauschen. Geht dabei der Strom aus,
// bleibt die alte Datei. Liefert "" oder den Grund, warum es nicht geht.
const char* fahrtLoeschen(int nr, uint32_t zeit) {
  if (unterwegs) return "Erst die laufende Fahrt beenden, dann löschen.";
  const char* NEU = "/fahrten.neu";
  File f = LittleFS.open(LOGBUCH);
  if (!f) return "Diese Fahrt ist nicht mehr da.";
  size_t gross = f.size(), a = 0, b = 0;
  for (int i = 0; i <= nr; i++) if (!FlitziFahrten::naechsteFahrt(f, b, gross, a, b)) { f.close(); return "Diese Fahrt ist nicht mehr da."; }
  f.seek(a + 2);
  if (strtoul(f.readStringUntil(',').c_str(), nullptr, 10) != zeit) { f.close(); return "Das Logbuch hat sich geändert. Bitte die Seite neu laden."; }
  LittleFS.remove(NEU);
  if (LittleFS.totalBytes() - LittleFS.usedBytes() < gross - (b - a) + 32 * 1024) { f.close(); return "Dafür ist zu wenig Platz. Ladet alle Fahrten herunter und löscht sie dann zusammen."; }
  File n = LittleFS.open(NEU, FILE_WRITE);
  bool gut = n;
  uint8_t stueck[1024];
  for (size_t p = 0; gut && p < gross;) {
    if (p == a) { p = b; continue; }
    size_t menge = min(sizeof stueck, (p < a ? a : gross) - p);
    f.seek(p);
    gut = f.read(stueck, menge) == menge && n.write(stueck, menge) == menge;
    p += menge;
  }
  f.close();
  if (n) n.close();
  if (!gut || !LittleFS.rename(NEU, LOGBUCH)) { LittleFS.remove(NEU); return "Das hat nicht geklappt. Eure Fahrten sind noch da."; }
  logbuchGroesse = gross - (b - a);
  fahrtenAnzahl--;
  platzPruefen();
  logbuchStand();
  return "";
}

// Der Fahrten-Speicher ging beim Einschalten nicht auf. Neu eingerichtet wird er nur, wenn es jemand am Handy will.
void speicherKaputt() {
  if (!FlitziWeb::loeschenGewuenscht()) return;
  if (FlitziSpeicher::neuEinrichten(speicher)) ESP.restart();
  FlitziWeb::sage("Der Speicher lässt sich nicht neu einrichten.");
  FlitziStimme::sage(FlitziStimme::TRAURIG);
}

void logbuch() {
  if (!speicherOk) { speicherKaputt(); return; }
  int nr; uint32_t zeit;
  if (FlitziWeb::wegGewuenscht(nr, zeit)) FlitziWeb::wegFertig(fahrtLoeschen(nr, zeit));
  if (FlitziWeb::loeschenGewuenscht()) {
    if (LittleFS.exists(LOGBUCH) && !LittleFS.remove(LOGBUCH)) LittleFS.format();   // ganz voll: neu einrichten
    fahrtenAnzahl = 0; start.ende(); unterwegs = false; haltAb = 0; puffer = ""; logbuchGroesse = 0; platzPruefen();
    FlitziWeb::sage("Alle Fahrten gelöscht."); logbuchStand();
  }
  if (!ohneFahrt()) fahrtLauf();
  if (!nimmtAuf()) return;
  fahrtSekunden = (millis() - fahrtStart) / 1000;
  if (millis() - letzterPunkt >= punktAlle()) {          // einmal pro Sekunde ein Punkt, beim Wandern alle 5 Sekunden
    letzterPunkt += punktAlle();
    String z = "P," + String((letzterPunkt - fahrtStart) / 1000) + ",";
    bool ort = FlitziSinne::ortBekannt(gps);
    if (ort) z += String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
    else z += ",";
    z += "," + String(v, 1) + "," + String((int)(stossSekunde * 10)) + "," + String(buckelSekunde) + "," + String(sprungSekunde);
    if (mitSchritten()) {                               // zu Fuß dazu: Schritte und Meter über dem Meer
      z += "," + String(schritteSekunde);
      if (gps.altitude.isValid() && gps.altitude.age() < 3000) z += "," + String((int)lround(gps.altitude.meters()));
    }
    z += "\n";
    puffer += z;
    mess.punkt(womit, (letzterPunkt - fahrtStart) / 1000, ort, gps.location.lat(), gps.location.lng(), v, sprungSekunde > 0);
    fahrt.punkt((letzterPunkt - fahrtStart) / 1000, ort, gps.location.lat(), gps.location.lng(), v, buckelSekunde, sprungSekunde, schritteSekunde);
    abzeichenMerken(fahrt.verdient);
    buckelSekunde = 0; stossSekunde = 0; sprungSekunde = 0; schritteSekunde = 0;
    if ((letzterPunkt - fahrtStart) / 1000 % 10 == 0) logbuchSpeichern();
    if (voll) { fahrtEnde(); return; }
  }
}

const float TONSTUFEN[] = {0, 0.2, 0.55, 0.9};      // aus, leise, normal, laut
int tonstufe = 2;
float tonJetzt() { return TONSTUFEN[tonstufe]; }   // Suchen und Selbsttest am Handy sind trotzdem laut

void spielWert();
// Einstellungen von der Handy-Seite: Name, Ton und Rekorde
void einstellungen() {
  String neuerName; int neuerTon;
  if (FlitziWeb::neuesIch(neuerName, neuerTon)) {
    neuerName.trim();
    if (neuerName.length() && neuerName != name) { name = neuerName; speicher.putString("name", name); FlitziWeb::sage("Hallo, " + name + "!"); }
    if (neuerTon >= 0 && neuerTon <= 3) { tonstufe = neuerTon; speicher.putInt("ton", tonstufe); }
    FlitziWeb::ich(name, tonstufe);
    FlitziStimme::lautstaerke(tonJetzt());
    FlitziStimme::sage(FlitziStimme::JA);
  }
  if (!abgeschlossen && FlitziWeb::rekordeGewuenscht()) {
    for (int i = 0; i < FlitziFelder::ARTEN; i++) speicher.putFloat(rekordName(i).c_str(), 0);
    speicher.putFloat("blitz", 0);
    speicher.putUChar("eistufe", 0); speicher.putUChar("sagt", 0); speicher.putUChar("kugel", 0);
    if (womit == KUGEL) FlitziKugel::an(1);
    spielWert();
    if (womit == BLITZER) FlitziBlitzer::an(speicher);
    if (womit == EIERLAUF) eierlaufWert();
    rekord = 0;
    FlitziWeb::sage("Alle Rekorde gelöscht. Auf ein Neues!");
    FlitziStimme::sage(FlitziStimme::TRAURIG);
  }
}

// Flitzi sagt: längste Folge. Labyrinth: höchste geschaffte Stufe. Beide bleiben ohne Strom gemerkt.
void spielWert() {
  if (womit == SAGT) FlitziWeb::wert("Flitzi sagt", "Rekord " + String(speicher.getUChar("sagt", 0)));
  if (womit == KUGEL) FlitziWeb::wert("Labyrinth", "Stufe " + String(speicher.getUChar("kugel", 0)) + " geschafft");
}

// Eierlauf: höchste geschaffte Stufe auf der Handy-Seite, dieselbe wie in Mission 6
void eierlaufWert() {
  int s = speicher.getUChar("eistufe", 0);
  FlitziWeb::wert("Eierlauf", s ? "Stufe " + String(s) + " geschafft" : String("noch nicht geschafft"));
}

// Was machen wir heute? Bleibt gespeichert, bis jemand etwas anderes wählt.
// Die fünf Spiele Stopptanz, Knopf-Duell, Flitzi sagt, Eckenjagd und Labyrinth: gewählt und verlassen
void spielAnfang() {
  if (womit == TANZ) { static bool da = false; if (!da) { da = true; FlitziKlavier::start(ton); } }   // Aufgabe für den Klavierton, startet nur einmal
  if (womit == DUELL) FlitziDuell::an();
  if (womit == KUGEL) FlitziKugel::an(speicher.getUChar("kugel", 0) + 1);
  spielWert();
}
void spielEnde() {
  if (FlitziTanz::laeuft()) FlitziKlavier::stopp();
  FlitziTanz::aus(); FlitziDuell::aus(); FlitziSagt::stopp(); FlitziEcken::vergiss(); FlitziKugel::stopp();
}
bool spielLaeuft() {
  return (womit == TANZ && FlitziTanz::laeuft()) || (womit == DUELL && FlitziDuell::laeuft()) || (womit == SAGT && FlitziSagt::laeuft()) || (womit == ECKEN && FlitziEcken::laeuft()) || (womit == KUGEL && FlitziKugel::laeuft());
}

void aktivitaet(int neu) {
  fahrtEnde(); start.erinnert = false;
  rekordPruefen();   // eine laufende Fahrt gehört noch zum alten Fahrzeug
  womit = neu; top = 0; buckel = 0; schritte = 0;
  mess = FlitziFelder::Mess(); fahrtSekunden = 0;
  rekordLaden();
  FlitziKartoffel::bereit();
  FlitziQuizSpiel::aus();
  FlitziMetronom::aus();
  FlitziBlitzer::aus();
  FlitziEi::aus();
  spielEnde();
  speicher.putInt("akt3", womit);
  FlitziWeb::waehle(womit);
  FlitziWeb::werteLeeren();
  if (womit == QUIZ) FlitziQuizSpiel::an(ton);
  if (womit == METRONOM) FlitziMetronom::an(ton);
  if (womit == BLITZER) FlitziBlitzer::an(speicher);
  if (womit == EIERLAUF) eierlaufWert();
  spielAnfang();
  FlitziGesicht::aktivitaet(szene());
  FlitziStimme::lautstaerke(tonJetzt());
  FlitziGesicht::spiele(szene(), 3500);     // zeigt gleich, was er jetzt macht
  FlitziStimme::sage(FlitziStimme::JA);
}

// Die Auswahl: rechts neben Flitzi steht, was dran ist. Beim Einschalten und nach einem kurzen Druck auf den Stoppknopf.
const unsigned long WAHL = 5000;                    // so lange wartet er auf den nächsten Druck
bool dabei(int nr) { return nr == womit || LIEBLINGE >> nr & 1; }   // was am Handy gewählt wurde, steht auch dabei
void auswahlText() {
  auto zeile = [](int y, const char* t) { oled.drawStr(97 - oled.getStrWidth(t) / 2, y, t); };
  oled.setFont(u8g2_font_helvB08_tr);
  if (womit == EIERLAUF) FlitziEi::bildchen(oled, 77, 0); else zeile(16, vorweg());
  zeile(35, AKTIVITAET[womit]);
  int alle, hier;
  FlitziLiebling::punkte(womit, AKTIVITAETEN, dabei, alle, hier);
  int weit = alle > 8 ? 56 / (alle - 1) : 7;         // bis acht Punkte passen bequem hin
  for (int i = 0; i < alle; i++) { int x = 97 - (alle - 1) * weit / 2 + i * weit; if (i == hier) oled.drawDisc(x, 42, 2); else oled.drawPixel(x, 42); }
  oled.setFont(u8g2_font_5x7_tr);
  oled.setDrawColor(0); oled.drawBox(63, 54, 65, 10); oled.setDrawColor(1);   // damit die Piste nicht durch die Schrift läuft
  if (!stoppDa) { zeile(62, "Knopf: weiter"); return; }
  oled.drawBox(64, 57, 5, 5); oled.drawStr(73, 62, "weiter");
  oled.drawTriangle(106, 56, 106, 63, 110, 59); oled.drawStr(113, 62, "los");
}
void auswahlAuf(bool ton) {
  waehltAb = millis() | 1; heuteAb = 0; zeichen = FlitziZeichen::KEINS;
  FlitziGesicht::spiele(szene(), WAHL + 500);
  if (ton) FlitziStimme::sage(FlitziStimme::FRAGE);
}
void auswahlWeiter() {
  aktivitaet(FlitziLiebling::weiter(womit, AKTIVITAETEN, dabei));
  waehltAb = millis() | 1; zeichen = FlitziZeichen::KEINS;
  FlitziGesicht::spiele(szene(), WAHL + 500);
}
void auswahlZu() { waehltAb = 0; start.erinnert = false; FlitziStimme::sage(FlitziStimme::JA); }

// Wenn sich Flitzis Gesicht ändert, sagt er etwas dazu.
void reden() {
  static FlitziGesicht::Stimmung vorher = FlitziGesicht::BEREIT;
  static unsigned long plauderZeit = 8000;
  FlitziGesicht::Stimmung jetzt = FlitziGesicht::stimmung();
  if (jetzt != vorher) {
    switch (jetzt) {
      case FlitziGesicht::SPRUNG:      FlitziStimme::sage(v < 5 ? FlitziStimme::SCHRECK : FlitziStimme::WUIII); break;
      case FlitziGesicht::BREMSEN:     FlitziStimme::sage(FlitziStimme::BRUMMEL); break;
      case FlitziGesicht::SCHWINDELIG: FlitziStimme::sage(FlitziStimme::SCHWINDEL); break;
      case FlitziGesicht::MUEDE:       FlitziStimme::sage(FlitziStimme::MUEDE); break;
      case FlitziGesicht::AUFWACHEN:   FlitziStimme::sage(FlitziStimme::AUFWACHEN); break;
      case FlitziGesicht::SCHNELL:     FlitziStimme::sage(FlitziStimme::FREUDE); break;
      default: break;
    }
    vorher = jetzt; plauderZeit = millis() + 8000;
  }
  // Steht Flitzi herum, plappert er ab und zu vor sich hin.
  if (jetzt == FlitziGesicht::BEREIT && (long)(millis() - plauderZeit) > 0 && !FlitziStimme::spricht()) {
    plauderZeit = millis() + random(8000, 20000);
    FlitziStimme::sage(random(3) ? FlitziStimme::PLAPPERN : FlitziStimme::FRAGE);
  }
}

// Standby: Schläft Flitzi, ist das Display dunkler, und er schnarcht ab und zu. Nach einer halben Stunde geht es aus.
// Das gilt überall, nur beim Metronom und in einer laufenden Runde bleibt er wach.
// Sobald ihn jemand bewegt oder der Startknopf drückt, ist es wieder hell.
bool spieltGerade() { return womit == METRONOM || (womit == BLITZER && FlitziBlitzer::wach(millis())) || FlitziEi::gross() || spielLaeuft() || FlitziKartoffel::laeuft() || FlitziQuizSpiel::laeuft(); }

void standby() {
  if (start.zaehlt || waehltAb || spieltGerade()) FlitziGesicht::wachbleiben();
  int laut = FlitziGesicht::schlaflaut();
  if (laut == 1) FlitziStimme::sage(FlitziStimme::SCHNARCHEN);
  if (laut == 2 && ohneFahrt()) FlitziStimme::sage(FlitziStimme::AUFWACHEN);   // sonst macht das reden()
  static int hell = 111;                            // die normale Helligkeit
  unsigned long seit = FlitziGesicht::schlaeftSeit();
  int soll = seit ? 25 : 111;
  if (soll != hell) oled.setContrast(hell = soll);
  bool aus = seit > 1800000;
  if (aus != displayAus) { displayAus = aus; oled.setPowerSave(aus); }
}

// „Flitzi suchen“ auf der Handy-Seite: Er ruft und brummt eine Minute lang, auch wenn er abgeschlossen ist und schläft.
// Schluss ist mit „Gefunden!“ am Handy oder mit dem Startknopf. Der Vibrationsmotor ist ein Extra: über einen
// Transistor an D9, nie direkt an den Pin. Ohne Motor piept er nur.
const int MOTOR = D9;
void finden(bool zu) {
  static bool laeuft = false, vorher = true;
  static unsigned long seit = 0, ruf = 0;
  bool knopf = digitalRead(0) == LOW || digitalRead(D3) == LOW;
  if (zu && knopf && !vorher) FlitziWeb::gefunden();   // aufgeschlossen kümmert sich loop() um den Knopf
  vorher = knopf;
  if (FlitziWeb::gesucht() && !laeuft) { laeuft = true; seit = millis(); ruf = seit - 1500; }
  if (laeuft && millis() - seit > 60000) FlitziWeb::gefunden();
  if (!FlitziWeb::gesucht()) {
    if (laeuft) { laeuft = false; digitalWrite(MOTOR, LOW); FlitziStimme::lautstaerke(tonJetzt()); FlitziStimme::sage(FlitziStimme::JA); }
    return;
  }
  FlitziStimme::lautstaerke(TONSTUFEN[3]);          // auch wenn der Ton aus ist
  if (zu) {                                         // geweckt: Bild an, danach schläft er von selbst weiter
    schlafAb = millis() + 3000;
    if (displayAus) { oled.setPowerSave(0); displayAus = false; }
  }
  if (millis() - ruf >= 1500) { ruf = millis(); FlitziStimme::sage(FlitziStimme::HIER); FlitziGesicht::zeige(FlitziGesicht::LACHEN, 1600); }
  digitalWrite(MOTOR, millis() - ruf < 800 ? HIGH : LOW);
}

// Schläft er bei einem Spiel, liegt sein Gesicht neben dem Namen des Spiels.
void schlafbild() {
  auto zeile = [](int y, const char* t) { oled.drawStr(97 - oled.getStrWidth(t) / 2, y, t); };
  oled.setFont(u8g2_font_helvB08_tr);
  zeile(30, AKTIVITAET[womit]);
  oled.setFont(u8g2_font_5x7_tr);
  zeile(46, "Knopf!");
}

// Einmal pro Sekunde: alle Satelliten für die Übersicht hinter dem Zahnrad auf der Handy-Seite
void satelliten() {
  static unsigned long zuletzt = 0;
  if (millis() - zuletzt < 1000) return;
  zuletzt = millis();
  static char daten[800];
  FlitziEmpfang::alsJson(daten, sizeof daten, millis(), FlitziSinne::ortBekannt(gps), gps.satellites.value(), gps.hdop.hdop());
  FlitziWeb::satelliten(daten);
}

// Heiße Kartoffel: der Startknopf startet jede Runde. Abschließen oder „Flitzi suchen“ bricht sie ab.
void kartoffel(bool zu) {
  static unsigned long brummBis = 0;
  if (zu || waehltAb || FlitziWeb::gesucht()) FlitziKartoffel::bereit();
  int p = FlitziKartoffel::takt(millis());
  if (p == 1) FlitziStimme::trommel(FlitziStimme::TROMMEL_HOCH);
  if (p == 2) { FlitziStimme::sage(FlitziStimme::SCHRECK); brummBis = millis() + 1200; digitalWrite(MOTOR, HIGH); }
  if (brummBis && (long)(millis() - brummBis) >= 0) { brummBis = 0; if (!FlitziWeb::gesucht()) digitalWrite(MOTOR, LOW); }
}

// Blitzer: erster Druck am Start, zweiter im Ziel
void blitzer() {
  String text = String(FlitziBlitzer::strecke()) + " m in ";
  FlitziBlitzer::Ereignis e = FlitziBlitzer::knopf(millis());
  text += String(FlitziBlitzer::sekunden(), 1) + " Sekunden: " + String(FlitziBlitzer::tempo(), 0) + " km/h";
  text.replace(".", ",");
  switch (e) {
    case FlitziBlitzer::LOS: FlitziStimme::sage(FlitziStimme::JA); break;
    case FlitziBlitzer::GEMESSEN: FlitziStimme::sage(FlitziStimme::FREUDE); FlitziWeb::sage(text + "!"); break;
    case FlitziBlitzer::REKORD: FlitziBlitzer::merken(); FlitziStimme::sage(FlitziStimme::REKORD); FlitziWeb::sage(text + ". Neuer Rekord!"); break;
    case FlitziBlitzer::UNSINN: FlitziStimme::sage(FlitziStimme::NEIN); FlitziWeb::sage("Das war zu schnell gedrückt. Noch einmal!"); break;
    default: break;
  }
}

// Die fünf Spiele: Töne und Sätze zu dem, was gerade passiert. Auswahl, Abschließen oder „Flitzi suchen“ bricht ab.
void spielTon(FlitziStimme::Laut laut, FlitziGesicht::Stimmung miene, const String& satz) {
  FlitziGesicht::zeige(miene, 3000);
  FlitziStimme::sage(laut);
  if (satz.length()) FlitziWeb::sage(satz);
}
void spiel(bool zu) {
  if (womit < TANZ) return;
  bool weg = zu || waehltAb || FlitziWeb::gesucht();
  if (weg) {
    if (FlitziTanz::laeuft()) FlitziKlavier::stopp();
    FlitziTanz::stopp(); FlitziDuell::stopp(); FlitziSagt::stopp(); FlitziEcken::stopp(); FlitziKugel::stopp();
    return;
  }
  const auto TIEF = FlitziStimme::TROMMEL_TIEF, HOCH = FlitziStimme::TROMMEL_HOCH;
  static char noten[1200];
  if (womit == TANZ) {
    static bool spielt = false; static unsigned long seit = 0;
    auto lied = [&] { int tempo = 100; const FlitziTanz::Lied& neu = FlitziTanz::lied();
      if (!neu.tempo) FlitziMelodie::melodie(neu.noten, noten, sizeof noten, tempo);
      FlitziKlavier::band(neu.takt, neu.tempo ? 1 : 4); FlitziKlavier::spiele(neu.tempo ? neu.noten : noten, neu.tempo ? neu.tempo : tempo); spielt = true; seit = millis(); };
    switch (FlitziTanz::weiter(millis())) {
      case FlitziTanz::MUSIK: lied(); break;
      case FlitziTanz::STILLE: spielt = false; FlitziKlavier::stopp(); break;
      case FlitziTanz::GESCHAFFT: spielTon(FlitziStimme::JA, FlitziGesicht::LACHEN, ""); break;
      case FlitziTanz::ERWISCHT: spielTon(FlitziStimme::KICHERN, FlitziGesicht::LACHEN, "Gewackelt! Ihr habt " + String(FlitziTanz::punkte()) + (FlitziTanz::punkte() == 1 ? " Punkt." : " Punkte.")); break;
      default: if (spielt && FlitziTanz::stand() == FlitziTanz::TANZEN && !FlitziKlavier::spielt() && millis() - seit > 1000) { FlitziTanz::naechstes(); lied(); }   // Lied zu Ende
    }
    if (FlitziTanz::stand() == FlitziTanz::TANZEN) FlitziKlavier::schwung(FlitziTanz::schwung(millis()));   // wer stehen bleibt, lässt die Musik einschlafen
  } else if (womit == DUELL) {
    switch (FlitziDuell::weiter(millis(), digitalRead(D8) == LOW, digitalRead(D3) == LOW)) {
      case FlitziDuell::PIEP: FlitziStimme::sage(FlitziStimme::PIEP); break;
      case FlitziDuell::TREFFER: spielTon(FlitziStimme::JA, FlitziGesicht::LACHEN, ""); break;
      case FlitziDuell::ZU_FRUEH: FlitziStimme::sage(FlitziStimme::NEIN); break;
      case FlitziDuell::GLEICH: FlitziStimme::sage(FlitziStimme::FRAGE); break;
      case FlitziDuell::GEWONNEN: spielTon(FlitziStimme::REKORD, FlitziGesicht::LACHEN, "Das Duell ist entschieden!"); break;
      default: break;
    }
  } else if (womit == SAGT) {
    switch (FlitziSagt::weiter(millis())) {
      case FlitziSagt::ZAEHLT: FlitziStimme::trommel(HOCH); break;
      case FlitziSagt::ZEIGT: case FlitziSagt::RICHTIG: FlitziStimme::trommel(TIEF); break;
      case FlitziSagt::IHR: FlitziStimme::sage(FlitziStimme::PIEP); break;
      case FlitziSagt::RUNDE: spielTon(FlitziStimme::JA, FlitziGesicht::LACHEN, ""); break;
      case FlitziSagt::FALSCH: {
        int n = FlitziSagt::geschafft();
        bool neu = n > speicher.getUChar("sagt", 0);
        if (neu) { speicher.putUChar("sagt", n); spielWert(); }
        spielTon(neu ? FlitziStimme::REKORD : FlitziStimme::TRAURIG, neu ? FlitziGesicht::REKORD : FlitziGesicht::TRAURIG, "Flitzi sagt: " + String(n) + " Bewegungen gemerkt." + (neu ? " Neuer Rekord!" : ""));
        break;
      }
      default: break;
    }
  } else if (womit == ECKEN) {
    static int rufe = 0; static unsigned long ruf = 0;
    FlitziEcken::ort(FlitziSinne::ortBekannt(gps) && gps.hdop.isValid() && gps.hdop.hdop() < 3 && gps.satellites.value() >= 5, gps.location.lat(), gps.location.lng());
    switch (FlitziEcken::weiter(millis())) {
      case FlitziEcken::GEMERKT: FlitziStimme::sage(FlitziStimme::JA); break;
      case FlitziEcken::ZU_NAH: case FlitziEcken::KEIN_GPS: FlitziStimme::sage(FlitziStimme::NEIN); break;
      case FlitziEcken::ZAEHLT: FlitziStimme::trommel(TIEF); break;
      case FlitziEcken::RUFT: rufe = FlitziEcken::ecke(); ruf = millis(); break;
      case FlitziEcken::GESCHAFFT: {
        String zeit = String(FlitziEcken::sekunden(), 1); zeit.replace(".", ",");
        rufe = 0; spielTon(FlitziStimme::REKORD, FlitziGesicht::LACHEN, "Eckenjagd in " + zeit + " Sekunden!" + (FlitziEcken::rekord() ? " Eure beste Zeit!" : "")); break;
      }
      case FlitziEcken::ABBRUCH: rufe = 0; break;
      default: break;
    }
    if (rufe && (long)(millis() - ruf) >= 0) { rufe--; ruf = millis() + 280; FlitziStimme::trommel(HOCH); }   // Ecke 3 ruft er mit drei Schlägen
  } else {
    switch (FlitziKugel::weiter(millis())) {
      case FlitziKugel::ZAEHLT: FlitziStimme::trommel(HOCH); break;
      case FlitziKugel::LOS: FlitziStimme::sage(FlitziStimme::JA); break;
      case FlitziKugel::LOCH: FlitziStimme::sage(FlitziStimme::SCHRECK); break;
      case FlitziKugel::GESCHAFFT:
        if (FlitziKugel::stufe() > speicher.getUChar("kugel", 0)) { speicher.putUChar("kugel", FlitziKugel::stufe()); spielWert(); }
        spielTon(FlitziStimme::FREUDE, FlitziGesicht::LACHEN, "Labyrinth " + String(FlitziKugel::stufe()) + " geschafft!"); break;
      default: break;
    }
  }
}
void spielKnopf(bool gedrueckt) {
  static unsigned long ab = 0;
  if (womit == ECKEN) {                             // kurz: merken oder los. 2 Sekunden halten: andere Ecken
    if (gedrueckt) { ab = millis() | 1; return; }
    if (!ab) return;
    if (millis() - ab < 2000) FlitziEcken::druecke(millis());
    else if (!FlitziEcken::laeuft()) { FlitziEcken::vergiss(); FlitziStimme::sage(FlitziStimme::FRAGE); }
    ab = 0;
    return;
  }
  if (!gedrueckt) return;
  if (womit == TANZ) FlitziTanz::druecke(millis());
  else if (womit == DUELL) { if (stoppDa) FlitziDuell::druecke(millis()); else FlitziWeb::sage("Fürs Duell brauche ich zwei Knöpfe. Drückt einmal den Stoppknopf."); }
  else if (womit == SAGT) FlitziSagt::druecke(millis());
  else FlitziKugel::druecke(millis());
}
void spielBild() {
  if (womit == TANZ) FlitziTanz::zeichne(oled, millis(), FlitziKlavier::viertel(), FlitziKlavier::viertelWeit());
  else if (womit == DUELL) FlitziDuell::zeichne(oled, millis());
  else if (womit == SAGT) FlitziSagt::zeichne(oled, millis(), speicher.getUChar("sagt", 0));
  else if (womit == ECKEN) FlitziEcken::zeichne(oled, millis());
  else FlitziKugel::zeichne(oled, millis());
}

// Eierlauf: Der Startknopf startet jede Runde. Auswahl, Abschließen oder „Flitzi suchen“ bricht sie ab.
void eierlauf(bool zu) {
  if (womit != EIERLAUF) return;
  if (zu || waehltAb || FlitziWeb::gesucht()) { FlitziEi::stopp(); return; }
  switch (FlitziEi::weiter(millis())) {
    case FlitziEi::ZAEHLT:  FlitziStimme::trommel(FlitziStimme::TROMMEL_HOCH); break;
    case FlitziEi::LOS:     FlitziStimme::sage(FlitziStimme::JA); break;
    case FlitziEi::SCHRITT: FlitziStimme::trommel(FlitziStimme::TROMMEL_TIEF); break;   // der Takt zum Mitgehen
    case FlitziEi::PLATSCH:
      FlitziGesicht::zeige(FlitziGesicht::TRAURIG, 5000);
      FlitziStimme::sage(FlitziStimme::TRAURIG);
      FlitziWeb::sage("Platsch! Das Ei hielt " + String(FlitziEi::schritt()) + " von " + String(FlitziEi::SCHRITTE) + " Schritten.");
      break;
    case FlitziEi::GESCHAFFT:
      FlitziGesicht::zeige(FlitziGesicht::REKORD, 5000);
      FlitziStimme::sage(FlitziStimme::REKORD);
      FlitziWeb::sage("Das Ei ist heil! Stufe " + String(FlitziEi::stufe()) + " geschafft.");
      if (FlitziEi::stufe() > speicher.getUChar("eistufe", 0)) { speicher.putUChar("eistufe", FlitziEi::stufe()); eierlaufWert(); }
      break;
    default: break;
  }
}

void setup() {
  FlitziAus::weiterschlafen();                      // ausgeschaltet: nur kurz die Powerbank wach halten
  FlitziTest::start();                              // Seite „Selbsttest“
  FlitziFahrten::seiten();                          // Logbuch
  FlitziWeb::einfach();                             // ohne Internet und Freunde
  FlitziWeb::start(9, "Flitzi fährt mit");          // vor allem anderen, sonst fehlt das Zahnrad
  oled.setBusClock(400000);                         // schneller zum Display: flüssige Animation
  oled.begin();
  pinMode(0, INPUT_PULLUP);                         // BOOT-Knopf auf dem Board
  pinMode(D3, INPUT_PULLUP);                        // Startknopf (Mission 4)
  pinMode(MOTOR, OUTPUT); digitalWrite(MOTOR, LOW);   // Vibrationsmotor, falls eingebaut
  FlitziAus::start();                               // Stoppknopf an D8, falls eingebaut (Mission 10)
  ton.setPins(D0, D1, D2);
  ton.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  FlitziStimme::start(ton);                         // Stimme läuft nebenher, das Gesicht ruckelt nicht
  if (FlitziAus::geweckt()) FlitziStimme::sage(FlitziStimme::AUFWACHEN);
  FlitziAus::aufwachen(oled);                       // mit einem Knopf geweckt: erst mal die Augen reiben
  if (!FlitziSinne::start(bno, true)) FlitziWeb::sage("Ich finde meinen Bewegungssensor nicht. Kabel prüfen, dann neu einstecken.");
  FlitziGesicht::einbau(1, 2);                        // x quer, y nach vorne (siehe FlitziGesicht.h)
  Serial1.setRxBufferSize(1024);                      // GPS nicht verpassen, während Flitzi speichert
  Serial1.begin(9600, SERIAL_8N1, D7, -1);            // nur zuhören: GPS-TX an D7
  speicher.begin("flitzi", false);
  speicherOk = FlitziSpeicher::oeffnen(speicher);   // vor „rek0“: Daran erkennt er, dass hier schon einmal ein Tacho lief
  stoppDa = speicher.getBool("stoppDa", false);
  if (!speicher.isKey("rek0")) speicher.putFloat("rek0", speicher.getFloat("rekord", 0));   // früher gab es einen für alles, der gehört jetzt dem Schlitten
  tonstufe = constrain(speicher.getInt("ton", 2), 0, 3);
  FlitziStimme::lautstaerke(tonJetzt());
  name = speicher.getString("name", "Erfinder");
  FlitziWeb::ich(name, tonstufe);
  abzeichen = speicher.getULong64("abz64", 0) | speicher.getUInt("abzeichen", 0);
  FlitziWeb::abzeichen(abzeichen);
  FlitziWeb::fahrten(LittleFS, LOGBUCH);
  if (speicherOk) {
    LittleFS.remove("/fahrten.neu");                // blieb liegen, falls beim Löschen einer Fahrt der Strom ausging
    File f = LittleFS.open(LOGBUCH);                // gespeicherte Fahrten zählen
    if (f) {
      uint8_t stueck[512]; int n; bool anfang = true;   // jede Fahrt beginnt mit einer Zeile „F,…“
      char vorher = 0;
      logbuchGroesse = f.size();
      while ((n = f.read(stueck, sizeof stueck)) > 0)
        for (int i = 0; i < n; i++) {
          if (stueck[i] == ',' && vorher == 'F') fahrtenAnzahl++;
          vorher = anfang ? stueck[i] : 0;              // nur das erste Zeichen einer Zeile zählt
          anfang = stueck[i] == '\n';
        }
      f.close();
    }
    platzPruefen();
    if (voll) FlitziWeb::sage(VOLL);
    logbuchStand();
  } else FlitziWeb::fahrtenVerschlossen();
  womit = speicher.getInt("akt3", SCHLITTEN);       // die letzte Wahl
  if (!gibtEs(womit)) womit = SCHLITTEN;            // vorher lief das Box OS
  FlitziStimme::lautstaerke(tonJetzt());
  rekordLaden();
  FlitziWeb::auswahl("Was machen wir heute?", "Schlitten|Downhill||||||Wandern|Laufen|||||||||=Spiele=Heiße Kartoffel|Song-Quiz|Metronom|Blitzer|Eierlauf|Stopptanz|Knopf-Duell|Flitzi sagt|Eckenjagd|Kugel-Labyrinth", womit);
  FlitziWeb::suchen();                              // Knopf „Flitzi suchen“ auf der Handy-Seite
  if (speicherOk) FlitziListe::start(LittleFS, true);   // nur Textfeld, ohne Klavier
  if (womit == QUIZ) FlitziQuizSpiel::an(ton);
  if (womit == METRONOM) FlitziMetronom::an(ton);
  if (womit == BLITZER) FlitziBlitzer::an(speicher);
  if (womit == EIERLAUF) eierlaufWert();
  spielAnfang();
  FlitziGesicht::aktivitaet(szene());
  if (!FlitziAus::geweckt()) FlitziStimme::sage(FlitziStimme::HALLO);
  FlitziWeb::qrCode(oled, D3);                 // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
  auswahlAuf(false);            // was ist heute dran?
}

// Selbsttest: läuft, solange die Seite am Handy offen ist. Nicht während einer Fahrt, die geht vor.
bool testLaeuft() {
  if (!FlitziTest::an()) return false;
  if (start.offen() || unterwegs || start.zaehlt) { FlitziTest::melde("{\"halt\":\"Es läuft noch eine Fahrt. Beendet sie erst, dann kann Flitzi sich untersuchen.\"}"); return false; }
  if (abgeschlossen) { FlitziTest::melde("{\"halt\":\"Flitzi ist abgeschlossen. Haltet den Stoppknopf 2 Sekunden, dann kann er sich untersuchen.\"}"); return false; }
  return true;
}

// I²C-Suche: eine Leitung hängt fest, wenn sie in Ruhe nie auf 3,3 Volt kommt. digitalRead geht hier nicht, die Stifte gehören gerade Wire.
bool leitungFrei(int stift) {
  for (int i = 0; i < 20; i++) { if (gpio_get_level((gpio_num_t)digitalPinToGPIONumber(stift))) return true; delayMicroseconds(50); }
  return false;
}
int i2cRuf(uint8_t adresse) { Wire.beginTransmission(adresse); return Wire.endTransmission(); }

void selbsttest(bool an) {
  static bool lief = false;
  static FlitziRuf::Suche suche;
  static FlitziTest::Teil bild, fuehler, ort;
  static FlitziTest::Knopf startKnopf, stoppKnopf;
  static unsigned long geprueft = 0, gemeldet = 0, brummAb = 0, gesucht = 0, saetze = 0, satzZeit = 0;
  static float schwere = 9.8;
  if (!an) {
    if (lief) { lief = false; digitalWrite(MOTOR, LOW); FlitziStimme::lautstaerke(tonJetzt()); }
    return;
  }
  unsigned long ms = millis();
  char w = FlitziTest::wunsch();
  if (!lief || w == 'i') suche.neu(leitungFrei(D4), leitungFrei(D5));
  if (!lief || w == 'n') { bild = fuehler = ort = FlitziTest::Teil(); }
  if (!lief) {
    lief = true; startKnopf = stoppKnopf = FlitziTest::Knopf(); waehltAb = 0; schwere = 9.8; saetze = gps.passedChecksum(); satzZeit = ms;
    if (w == 't' || w == 'm') w = 0;                // ein alter Wunsch
  }
  FlitziGesicht::wecken(); FlitziGesicht::wachbleiben();
  if (w == 't') { FlitziStimme::lautstaerke(TONSTUFEN[3]); FlitziStimme::sage(FlitziStimme::HIER); }   // auch wenn der Ton aus ist
  if (w == 'm') brummAb = ms | 1;
  digitalWrite(MOTOR, brummAb && ms - brummAb < 700 ? HIGH : LOW);
  startKnopf.sieht(digitalRead(D3) == LOW, ms);
  stoppKnopf.sieht(digitalRead(D8) == LOW, ms);
  schwere += (g - schwere) * 0.05f;
  if (gps.passedChecksum() != saetze) { saetze = gps.passedChecksum(); satzZeit = ms; }

  if (ms - geprueft >= 60) {                        // oft genug, um beim Rütteln auch kurze Aussetzer zu erwischen
    geprueft = ms;
    bool vorher = bild.da, da = false;
    for (int i = 0; i < 3 && !da; i++) { Wire.beginTransmission(0x3C); da = Wire.endTransmission() == 0; }
    bild.sieht(da);
    if (da && !vorher && bild.fehlte) { oled.begin(); oled.setPowerSave(0); }   // war stromlos: neu einrichten
    fuehler.sieht(FlitziSinne::frisch() || FlitziSinne::antwortet());   // kommen Werte, muss ihn keiner fragen
    ort.sieht(!FlitziEmpfang::still(ms));
    if (fuehler.da && !FlitziSinne::sensorDa && ms - gesucht > 3000) { gesucht = ms; FlitziSinne::start(bno, true); }   // beim Einschalten war er nicht da
  }
  suche.weiter(i2cRuf);
  if (ms - gemeldet >= 300) {
    gemeldet = ms;
    int sensor = !fuehler.da ? 0 : (!FlitziSinne::sensorDa || FlitziSinne::schweigt() ? 1 : 2);
    int empfang = !ort.da ? 0 : (ms - satzZeit > 3500 ? 1 : 2);
    char gerufen[128], t[420];
    suche.json(gerufen, sizeof gerufen);
    snprintf(t, sizeof t, "{\"d\":[%d,%d],\"s\":[%d,%d],\"g\":%.1f,\"p\":[%d,%d],\"ort\":%d,\"sat\":%d,\"k\":[%d,%d],\"m\":[%d,%d],\"u\":%d,\"i\":%s}",
      bild.da, bild.wackler, sensor, fuehler.wackler, schwere, empfang, ort.wackler, FlitziSinne::ortBekannt(gps), FlitziEmpfang::gehoert(ms),
      startKnopf.stand(ms), stoppKnopf.stand(ms), speicherOk, speicherOk ? (int)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024) : 0, esp_reset_reason() == ESP_RST_BROWNOUT, gerufen);
    FlitziTest::melde(t);
  }
  oled.clearBuffer();
  FlitziZeichen::test(oled, stoppKnopf.unten, startKnopf.unten, ms);
  if (bild.da) oled.sendBuffer();                   // ohne Display würde jedes Bild lange warten
  FlitziWeb::schirm(oled.getBufferPtr());
}

void loop() {
  while (Serial1.available()) { char c = Serial1.read(); gps.encode(c); FlitziEmpfang::hoere(c, millis()); }
  satelliten();
  FlitziSinne::hoere(gps);
  FlitziWeb::fahrtLaeuft(unterwegs);
  v = FlitziSinne::tempo;
  einstellungen();
  bool test = testLaeuft();                         // solange zählen die Knöpfe nur für den Selbsttest
  bool zu = !test && schloss();
  finden(zu);
  FlitziWach::halte(zu || FlitziGesicht::schlaeftSeit());
  kartoffel(zu || test);
  eierlauf(zu || test);
  spiel(zu || test);
  if (zu || test || waehltAb || FlitziWeb::gesucht()) { FlitziQuizSpiel::halt(); FlitziMetronom::halt(); FlitziBlitzer::halt(); } else { FlitziQuizSpiel::takt(); FlitziMetronom::takt(); FlitziBlitzer::takt(); }
  if (waehltAb && (long)(millis() - waehltAb) >= (long)WAHL) auswahlZu();
  bool heiss = womit == KARTOFFEL, quiz = womit == QUIZ;
  if (!zu && nimmtAuf() && FlitziSinne::sicher > top) top = FlitziSinne::sicher;
  FlitziGesicht::tempo(zu || ohneFahrt() ? 0 : v, zu || ohneFahrt() ? 0 : FlitziSinne::sicher);
  static unsigned long geredet = 0;                 // der Verstärker klingt kurz nach
  if (FlitziStimme::spricht()) geredet = millis() | 1;
  FlitziGesicht::spricht(geredet && millis() - geredet < 400);

  while (FlitziSinne::fuehlt(bno, wert)) {
    sensorDa = true;
    if (wert.sensorId == SH2_ACCELEROMETER) {
      float ax = wert.un.accelerometer.x, ay = wert.un.accelerometer.y, az = wert.un.accelerometer.z;
      g = sqrt(ax*ax + ay*ay + az*az);
      FlitziGesicht::fuehle(ax, ay, az);
      FlitziEi::fuehle(ax, ay, g);
      if (womit == TANZ) FlitziTanz::fuehle(ax, ay, az, millis());
      if (womit == SAGT) FlitziSagt::fuehle(ax, ay, az, millis());
      if (womit == KUGEL) FlitziKugel::fuehle(ax, ay);
      if (rumpeln.fuehle(ax, ay, az, millis()) && nimmtAuf() && !mitSchritten() && v > stehtUnter()) { buckel++; buckelSekunde++; }
      if (g > stossSekunde) stossSekunde = g;
      unsigned long d = flug.fuehle(g, wert.sequence, micros());   // in der Luft: Sprung mitstoppen
      if (d > sprungSekunde && !mitSchritten()) sprungSekunde = d;
    } else if (wert.sensorId == SH2_LINEAR_ACCELERATION) {
      FlitziGesicht::schiebe(wert.un.linearAcceleration.x, wert.un.linearAcceleration.y, wert.un.linearAcceleration.z);
    } else if (wert.sensorId == SH2_GYROSCOPE_CALIBRATED) {
      FlitziGesicht::drehe(wert.un.gyroscope.x, wert.un.gyroscope.y, wert.un.gyroscope.z);
      if (womit == SAGT) FlitziSagt::drehe(wert.un.gyroscope.x, wert.un.gyroscope.y, wert.un.gyroscope.z, millis());
    } else if (wert.sensorId == SH2_STEP_COUNTER) {
      int n = FlitziSinne::neueSchritte(wert);
      if (n && v < 15 && (nimmtAuf() || !start.offen())) { schritte += n; schritteSekunde += n; }   // schneller geht niemand: dann rüttelt das Rad
    }
  }

  static bool stumm = false;                        // steht am Handy unter „Flitzi sagt“
  if (FlitziSinne::schweigt() != stumm) {
    stumm = !stumm;
    FlitziWeb::sage(stumm ? "Mein Bewegungssensor meldet sich nicht. Ich starte ihn neu." : "Mein Bewegungssensor ist wieder da.");
  }

  selbsttest(test);
  if (test) { delay(5); return; }

  if (zu) {                                         // abgeschlossen: noch kurz einschlafen, dann nichts mehr tun
    if (!displayAus) { oled.clearBuffer(); FlitziGesicht::zeichne(oled, millis()); oled.sendBuffer(); }
    FlitziWeb::schirm(displayAus ? nullptr : oled.getBufferPtr());
    delay(20);
    return;
  }
  if (sensorDa && klingelDa && FlitziSinne::ortBekannt(gps)) abzeichenMerken(1ULL << FlitziAbzeichen::GEBAUT);
  if (!ohneFahrt() && v < stehtUnter()) {
    rekordPruefen();
    if (abzeichenSagen()) { FlitziGesicht::jubeln(5000); FlitziStimme::sage(FlitziStimme::REKORD); }
  }

  // BOOT oder Startknopf: kurz drücken heißt Start, Pause und weiter. 3 Sekunden halten fragt „Ende?“, noch ein Druck beendet die Fahrt.
  static Halteknopf klingel;
  static bool vorher = true;                        // true: ein klemmender Knopf zählt nicht als Druck
  static unsigned long wechsel = 0;
  bool gedrueckt = digitalRead(0) == LOW || digitalRead(D3) == LOW;
  if (FlitziAus::beide()) { klingel = Halteknopf(); gedrueckt = vorher = true; letzterDruck = 0; }   // Neustart: zählt sonst für nichts
  if (gedrueckt != vorher && millis() - wechsel > 60) {   // 60 ms: der Kontakt prellt
    wechsel = millis(); vorher = gedrueckt;
    if (gedrueckt && digitalRead(D3) == LOW) klingelDa = true;
    // Auswahl offen: Der Startknopf legt gleich los, mit der Fahrt oder dem Spiel.
    bool los = waehltAb && gedrueckt && stoppDa && womit != BLITZER && womit != ECKEN && !FlitziWeb::gesucht();
    if (los) { waehltAb = 0; start.erinnert = false; }
    if (gedrueckt && FlitziWeb::gesucht()) {        // gefunden! Der Druck zählt sonst für nichts
      FlitziWeb::gefunden(); letzterDruck = 0;
    } else if (gedrueckt && FlitziGesicht::wecken()) {   // der erste Druck weckt ihn nur
      letzterDruck = 0;
    } else if (waehltAb && !los) {                  // Auswahl offen, das Loslassen zählt für nichts
      if (gedrueckt && stoppDa) auswahlZu();        // Blitzer und Eckenjagd: nur hinein, der Druck hat dort eine eigene Bedeutung
      else if (gedrueckt) { auswahlWeiter(); heiss = womit == KARTOFFEL; quiz = womit == QUIZ; }
      letzterDruck = 0;
    } else if (heiss) {
      if (gedrueckt) FlitziKartoffel::knopf();
      letzterDruck = 0;
    } else if (quiz) {
      FlitziQuizSpiel::knopf(gedrueckt);
      letzterDruck = 0;
    } else if (womit == METRONOM) {
      FlitziMetronom::knopf(gedrueckt);
      letzterDruck = 0;
    } else if (womit == BLITZER) {
      if (gedrueckt) blitzer();                     // beim Drücken, nicht erst beim Loslassen
      letzterDruck = 0;
    } else if (womit == EIERLAUF) {
      if (gedrueckt) FlitziEi::druecke(millis());
      letzterDruck = 0;
    } else if (womit >= TANZ) {
      spielKnopf(gedrueckt);
      letzterDruck = 0;
    } else if (gedrueckt) {
      letzterDruck = millis() | 1;
    } else if (letzterDruck && millis() - letzterDruck < 3000) {   // zählt beim Loslassen, denn 3 Sekunden halten heißt Beenden
      if (frageAb && frageKlingel) { rekordPruefen(); fahrtEnde(); FlitziStimme::sage(FlitziStimme::FREUDE); }
      else if (frageAb) frageAb = 0;                // doch nicht beenden
      else if (speicherOk) fahrtTut(start.knopf(millis(), weitWeg()));
      else {
        zeige(FlitziZeichen::STOPP, "Speicher klemmt", 4000);
        FlitziStimme::sage(FlitziStimme::TRAURIG); FlitziWeb::sage("Mein Fahrten-Speicher geht nicht auf. Schaut am Handy unter „Fahrten“ nach.");
      }
      letzterDruck = 0;
    }
  }
  if (waehltAb) klingel = Halteknopf();             // lange halten heißt hier nichts
  bool lang = klingel.gehalten(vorher, 3000);
  if (lang && !ohneFahrt()) {
    if (start.offen()) { FlitziStimme::sage(FlitziStimme::FRAGE); frageAb = millis() | 1; frageKlingel = true; start.zaehlt = 0; }
    else if (start.ende() == FlitziStart::ABBRUCH) FlitziWeb::sage("Dann eben nicht.");
  }
  if (klingel.losgelassen(vorher, 3000)) {
    if (frageAb && frageKlingel) frageAb = millis() | 1;   // die Zeit zum Bestätigen läuft ab dem Loslassen
  }

  if (!gibtEs(FlitziWeb::gewaehlt())) FlitziWeb::waehle(womit);
  if (FlitziWeb::gewaehlt() != womit) { FlitziGesicht::wecken(); aktivitaet(FlitziWeb::gewaehlt()); waehltAb = 0; heuteAb = millis() | 1; heiss = womit == KARTOFFEL; quiz = womit == QUIZ; }   // am Handy umgeschaltet

  if (womit == BLITZER && FlitziBlitzer::abgelaufen(millis())) FlitziWeb::sage("Niemand hat im Ziel gedrückt. Ich fange von vorne an.");
  logbuch();
  if (!ohneFahrt() && !FlitziWeb::gesucht() && !start.zaehlt && !waehltAb) reden();

  delay(1);
  static unsigned long zuletzt = 0, zuletztBild = 0;
  if (millis() - zuletzt > 100) {
    zuletzt = millis();
    if (!ohneFahrt()) {
      FlitziWeb::wert("Tempo", String(v, 0) + " km/h");
      FlitziWeb::wert("Top", String(top, 0) + " km/h");
      if (womit != WANDERN) FlitziWeb::wert("Rekord", String(rekord, 0) + " km/h");
      FlitziWeb::wert("Fahrt", start.zaehlt ? "Countdown" : start.z == FlitziStart::LAEUFT ? "läuft" : start.z == FlitziStart::PAUSE ? "Pause" : start.z == FlitziStart::RAST ? "Rast" : start.z == FlitziStart::WARTET ? "wartet auf GPS" : "Startknopf drücken");
      if (!mitSchritten()) FlitziWeb::wert("Buckel", String(buckel));
      if (mitSchritten()) FlitziWeb::wert("Schritte", String(schritte));
    }
  }
  if (millis() - zuletztBild >= 33) {               // etwa 30 Bilder pro Sekunde
    zuletztBild = millis();
    oled.clearBuffer();
    FlitziGesicht::untenFrei(ohneFahrt() || waehltAb ? 0 : 10);   // da steht der Name der Aktivität
    FlitziGesicht::zeichne(oled, millis());
    int tr = FlitziGesicht::treffer();              // am Schlagzeug: jeder Schlag bekommt seinen Ton
    if (tr && !ohneFahrt()) FlitziStimme::trommel(tr == 3 ? FlitziStimme::BECKEN : (tr == 1 ? FlitziStimme::TROMMEL_TIEF : FlitziStimme::TROMMEL_HOCH));
    if (waehltAb) auswahlText();
    else if (ohneFahrt() && FlitziGesicht::schlaeftSeit()) schlafbild();
    else if (heiss) { oled.clearBuffer(); FlitziKartoffel::zeichne(oled, millis()); }
    else if (quiz) { oled.clearBuffer(); FlitziQuizSpiel::zeichne(oled, millis()); }
    else if (womit == METRONOM) { oled.clearBuffer(); FlitziMetronom::zeichne(oled, millis()); }
    else if (womit == BLITZER) { oled.clearBuffer(); FlitziBlitzer::zeichne(oled, millis()); }
    else if (womit == EIERLAUF) {                   // beim Laufen gehört das Display dem Löffel, sonst steht das Ei neben Flitzi
      if (FlitziEi::gross()) oled.clearBuffer(); else { oled.setDrawColor(0); oled.drawBox(64, 0, 64, 64); oled.setDrawColor(1); }
      FlitziEi::zeichne(oled, millis());
    }
    else if (womit >= TANZ) { oled.clearBuffer(); spielBild(); }
    else {                                          // Tacho oder große Zahl, darunter ein Hinweis oder abwechselnd die kleinen Werte
      const FlitziFelder::Wahl& w = FlitziFelder::VOREIN[womit];
      FlitziFelder::Stand s = { v, top, rekord, fahrtSekunden, schritte, (int)lround(gps.altitude.meters()), gps.altitude.isValid() && gps.altitude.age() < 5000, buckel, &mess, 0, nullptr };
      const char* text = fahrtText();
      char klein[28] = "";
      int n = 0;
      while (n < 3 && w.neben[n] != FlitziFelder::LEER) n++;
      if (!text) { if (n) FlitziFelder::zeile(klein, sizeof klein, w.neben[millis() / 4000 % n], s); text = klein; }
      if (w.haupt == FlitziFelder::TEMPO) FlitziTacho::zeichne(oled, v, top, rekord, millis(), -1, text, FlitziFelder::SKALA[womit]);
      else FlitziFelder::zahl(oled, w.haupt, s, text);
    }
    if (!ohneFahrt() && !waehltAb) {      // Statuszeile: Empfang und ob die Fahrt läuft
      int stark = FlitziEmpfang::stark(millis());
      FlitziZeichen::empfang(oled, stark >= 8 ? 4 : stark >= 6 ? 3 : stark >= 4 ? 2 : FlitziEmpfang::gehoert(millis()) > 0, FlitziSinne::ortBekannt(gps), millis());
      FlitziZeichen::klein(oled, start.z == FlitziStart::LAEUFT ? FlitziZeichen::START : start.haelt() ? FlitziZeichen::PAUSE : FlitziZeichen::KEINS, millis());
      FlitziZeichen::name(oled, AKTIVITAET[womit]);
    }
    if (heuteAb && millis() - heuteAb >= 3000) heuteAb = 0;
    if (heuteAb) { oled.clearBuffer(); FlitziZeichen::heute(oled, vorweg(), AKTIVITAET[womit], millis()); }
    if (frageAb && start.offen()) { oled.clearBuffer(); FlitziZeichen::gross(oled, FlitziZeichen::STOPP, "Ende? Nochmal!"); }
    else if (zeichen && millis() - zeichenAb < zeichenDauer) { oled.clearBuffer(); FlitziZeichen::gross(oled, zeichen, zeichenText); }
    if (start.zaehlt && !ohneFahrt()) { oled.clearBuffer(); FlitziZeichen::countdown(oled, start.rest(millis()), AKTIVITAET[womit], millis()); }
    oled.sendBuffer();
    standby();
    FlitziWeb::schirm(displayAus ? nullptr : oled.getBufferPtr());
  }
}
