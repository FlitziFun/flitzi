// Was Flitzi sich im Betrieb merkt: läuft eine Fahrt, ist er abgeschlossen, was steht groß auf dem Display, ist noch Platz im Speicher.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

unsigned long letzterDruck = 0;
FlitziBuckel::Zaehler rumpeln;
String name;                                       // aus Mission 2

// ---- Forscher-Werkzeuge: Zu Hause sind sie eine Aktivität wie jede andere. Im Klassen-Modus, am Handy eingeschaltet, gibt es
// nur noch das Forschen: Fahrten, Rekorde, Freunde und Namen sind versteckt und bleiben, wie sie sind.
bool inDerKlasse() { return FlitziForschen::team() > 0; }

// ---- Stoppknopf (Mission 10): zweiter Knopf zwischen D8 und GND. 2 Sekunden halten und loslassen sperrt ab,
// nochmal dasselbe sperrt auf. 5 Sekunden halten schaltet ihn aus (FlitziAus.h), ein Druck wieder an.
// Beide Knöpfe zusammen 5 Sekunden halten startet ihn neu. Kurz drücken und noch einmal bestätigen beendet und speichert die Fahrt.
// Läuft keine Fahrt, öffnet ein kurzer Druck die Auswahl vom Einschalten: Jeder weitere blättert, der Startknopf legt los.
// Ohne diesen Knopf läuft Flitzi ganz normal.
bool abgeschlossen = false, displayAus = false;
unsigned long schlafAb = 0;

// ---- Fahrten-Logbuch: jede Fahrt landet in /fahrten.txt (Format siehe web/seite/logbuch/lesen.js)
const char* LOGBUCH = "/fahrten.txt";
bool speicherOk = false, unterwegs = false;
int fahrtenAnzahl = 0, buckelSekunde = 0, schritteSekunde = 0;
float stossSekunde = 0;                             // stärkster Stoß in dieser Sekunde, m/s²
bool ausDerPause = false, nachPause = false;        // jemand hat Pause gedrückt; der nächste Punkt ist der erste danach
unsigned long fahrtStart = 0, letzterPunkt = 0, sprungSekunde = 0;
FlitziStart::Fahrt start;                           // Start und Pause mit dem Startknopf, Ende mit dem Stoppknopf
unsigned long haltAb = 0, frageAb = 0;              // haltAb: seit wann die Fahrtuhr steht, 0: läuft. frageAb: „Wirklich beenden?“
bool frageKlingel = false;                          // gefragt mit dem Startknopf: Dann bestätigt er auch
const unsigned long FRAGE = 6000;                   // so lange wartet er auf den zweiten Druck
bool aufgeschrieben = false;                        // die Fahrt steht schon in der Datei, vorher ist sie nur im Speicher
FlitziZeichen::Zeichen zeichen = FlitziZeichen::KEINS;
const char* zeichenText = "";
unsigned long zeichenAb = 0, zeichenDauer = 0;
unsigned long handyBitteAb = 0;                       // seit wann er bittet, das Handy zu trennen, siehe bittetUmsHandy()
unsigned long heuteAb = 0;                         // am Handy gewechselt: 3 Sekunden lang groß zeigen, was jetzt dran ist
FlitziStartbild::Uhr uhr;
bool stoppDa = false;                               // der Stoppknopf hat sich schon gemeldet. Ohne ihn blättert der Startknopf
unsigned long waehltAb = 0;                        // die Auswahl ist offen, zuletzt gedrückt um
bool startbild = false;
unsigned long losSeit = 0;                          // losSeit: zuletzt hat jemand gedrückt, gespielt oder ist gefahren
void zeige(FlitziZeichen::Zeichen z, const char* text, unsigned long ms = 1800) { zeichen = z; zeichenText = text; zeichenAb = millis(); zeichenDauer = ms; }
double haltLat = 0, haltLon = 0;                    // wo er angehalten hat
FlitziFelder::Wahl felder[FlitziFelder::ARTEN];      // was auf dem Display steht, je Aktivität
uint32_t alleinBits = 0;                            // ein Bit je Aktivität: nur Zahlen auf dem ganzen Display, Flitzi versteckt sich
bool allein() { return !ohneFahrt() && womit != SCHATZ && (alleinBits >> womit & 1); }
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
