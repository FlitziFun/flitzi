// Flitzi Box OS, die fertige Software. Kommt nach Mission 10 auf das Board (Schlitten, Downhill-Rad, Pumptrack, Seifenkiste, Einrad, Ski, Wandern, Laufen, Inliner, Abenteuer, RC-Auto, Reiten, Segeln, Schneeschuhwandern, Eislaufen), Schatzsuche, und die Spiele Heiße Kartoffel, Song-Quiz, Metronom, Blitzer und Eierlauf
#include <FlitziWeb.h>   // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <FlitziGesicht.h>   // Flitzi lebt: Gesicht mit federndem Hals, Blinzeln, Schwindel …
#include <FlitziStimme.h>    // Flitzis Pieps-Sprache: zwitschern, plappern, kreischen
#include <U8g2lib.h>
#include <FlitziGangart.h>  // Reiten: Schritt, Trab oder Galopp
#include <FlitziBuckel.h>   // echte Buckel vom Gerüttel unterscheiden
#include <FlitziNeigung.h>  // Segeln: wie schräg liegt das Boot?
#include <FlitziFelder.h>    // welche Werte neben dem Gesicht stehen, je Aktivität
#include <FlitziTacho.h>     // Zeiger-Tacho rechts neben dem Gesicht (nach U8g2lib.h)
#include <FlitziAus.h>       // ausschalten mit dem Stoppknopf
#include <Adafruit_BNO08x.h>
#include <FlitziSinne.h>     // Bewegungssensor und GPS sicher lesen
#include <FlitziTrampolin.h>   // zählt Sprünge auf dem Trampolin
#include <FlitziFlug.h>        // misst die Flugzeit bei Sprüngen
#include <TinyGPSPlus.h>
#include <FlitziSchatz.h>    // Schatzsuche mit Pfeil statt Tacho (nach allen anderen Flitzi-Teilen)
#include <FlitziKartoffel.h> // Heiße Kartoffel: Flitzi tickt und wird weitergegeben
#include <ESP_I2S.h>
#include <Preferences.h>
#include <LittleFS.h>      // Fahrten-Logbuch im eingebauten Speicher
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
#include <FlitziForscherBild.h> // Forscher-Werkzeuge: für Experimente
#include <FlitziWetter.h>    // Tipp zum Wetter, Sonne, Temperatur und Luftdruck
#include <FlitziLiebling.h>  // durch welche Aktivitäten man am Gerät blättert
#include <FlitziKugel.h>     // Kugel-Labyrinth: kippen und rollen lassen
#include <FlitziKruemel.h>   // Krümeljagd: im Labyrinth Krümel fressen, Gespenster jagen Flitzi
#include <FlitziPiste.h>     // Pistenflitzer: auf dem Schlitten den Hindernissen ausweichen
#include <FlitziHopp.h>      // Hopp, Flitzi!: hüpfen und ducken mit zwei Knöpfen
#include <FlitziStartbild.h> // Uhrzeit, Datum und Wetter, wenn nichts los ist
#include <FlitziStartname.h> // beim Einschalten: welche Software läuft
#include <FlitziNetz.h>    // Logbuch auf der Handy-Seite, auf Wunsch Fahrten nach flitzi.fun
#include <FlitziWach.h>      // hält im Schlaf die Powerbank wach
#include <FlitziMissweisung.h>   // vom Magnetpol zum echten Norden
#include <FlitziKompassSeite.h>  // „Kompass einrichten“ am Handy
#include <FlitziEinbauSeite.h>   // „Sensor einrichten“ am Handy
#include <FlitziTest.h>     // Selbsttest am Handy
#include <FlitziRuf.h>      // I²C-Suche: Wer antwortet an D4 und D5?
#include <FlitziFreunde.h> // andere Flitzis treffen und Avatare tauschen
#include <FlitziSuchruf.h>      // „Wo bist du?“ vom Empfangs-Flitzi
#include <FlitziKlassenruf.h>   // öffnen, starten, anhalten und Töne aus, vom Laptop für alle
#include <FlitziForscherFunk.h> // Forscher-Werkzeuge: Funk messen und geheime Wörter schicken

// Diese Funktionen braucht schon eine Datei, die weiter oben eingebunden ist
void auswahlAuf(bool ton);  void auswahlWeiter();  void auswahlZu();      // Auswahl.h
bool startbildZu();  bool uhrZuSehen();                                   // Ruhe.h
void eierlaufWert();                                                      // Einstellungen.h
void wetterKnopf();                                                       // Spiele.h
int empfangsBalken();                                                     // Statuszeile.h
bool testLaeuft();                                                        // Selbsttest.h

U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_BNO08x bno;  sh2_SensorValue_t wert;
TinyGPSPlus gps;  I2SClass ton;  Preferences speicher;

float g = 9.8, v = 0, top = 0, rekord = 0;
int buckel = 0, womit = 0;                         // womit: 0 Schlitten, 1 Downhill, 2 Pumptrack, 3 Seifenkiste, 4 Schatzsuche, 5 Einrad, 6 Ski, 7 Wandern, 8 Laufen, 9 Inliner, 10 Abenteuer (alles gemischt, speichert alles), 11 RC-Auto (fährt oben auf dem ferngesteuerten Auto mit), 12 Reiten, 13 Segeln, 14 Schneeschuhwandern, 15 Eislaufen, 16 Trampolin, 17 Heiße Kartoffel, 18 Song-Quiz, 19 Metronom, 20 Blitzer, 21 Eierlauf, 22 Stopptanz, 23 Knopf-Duell, 24 Flitzi sagt, 25 Eckenjagd, 26 Kugel-Labyrinth, 27 Wetter, 28 Forscher-Werkzeuge, 29 Krümeljagd, 30 Pistenflitzer, 31 Hopp, Flitzi! (neue Spiele kommen hinten dazu, dann verschiebt sich nichts Gespeichertes, siehe platz())

// Die Teile von diesem Programm. Die Reihenfolge zählt: Jeder kennt nur, was über ihm steht.
#include "Aktivitaeten.h"   // Welche Aktivitäten es gibt, in der Reihenfolge ihrer Nummern, und was bei jeder gilt
#include "Gemerkt.h"        // Letzte Wahl und Lieblinge im Speicher
#include "Zustand.h"        // Was Flitzi sich im Betrieb merkt
#include "Aufzeichnung.h"   // Was von einer Fahrt bleibt
#include "Messwerte.h"        // für den Empfangs-Flitzi am Laptop

#include "Fahrtende.h"      // Das Ende einer Fahrt
#include "Schloss.h"        // Der Stoppknopf
#include "Fahrt.h"          // Start, Countdown, Pause, Rast und weiter
#include "Logbuch.h"        // Das Logbuch im eingebauten Speicher
#include "Einstellungen.h"  // Was man am Handy einstellt
#include "Auswahl.h"        // Was machen wir heute? Die Aktivität wechseln und am Gerät durch die Auswahl blättern
#include "Forschen.h"       // Die Forscher-Werkzeuge und der Klassen-Modus
#include "Ruhe.h"           // Wenn wenig los ist
#include "Melden.h"         // Wenn jemand etwas von Flitzi will
#include "Statuszeile.h"    // Kleine Anzeigen, die überall gleich sind
#include "Spiele.h"         // Alle Spiele und das Wetter

// Ein anderer Flitzi ist da. Gezählt wird sofort, gewinkt erst, wenn Flitzi steht.
void freunde() {
  static FlitziFreunde::Treffen offen = FlitziFreunde::NIEMAND;
  FlitziFreunde::Treffen t = FlitziFreunde::lauf();
  if (t == FlitziFreunde::NEUER || (t == FlitziFreunde::BEKANNTER && offen == FlitziFreunde::NIEMAND)) offen = t;
  int n = FlitziFreunde::zahl();
  if (n >= 5) abzeichenMerken(1ULL << FlitziAbzeichen::FUENF_FLITZIS);
  if (n >= 10) abzeichenMerken(1ULL << FlitziAbzeichen::ZEHN_FLITZIS);
  if (offen == FlitziFreunde::NIEMAND || v >= stehtUnter() || womit == SCHATZ || ohneFahrt() || FlitziWeb::gesucht()) return;
  if (offen == FlitziFreunde::NEUER) FlitziWeb::sage("Neuer Freund! Das ist Flitzi Nummer " + String(n) + ".");
  else FlitziWeb::sage("Den Flitzi kenne ich schon. Hallo!");
  FlitziGesicht::spiele(FlitziGesicht::WINKEN, 4000);
  FlitziStimme::sage(FlitziStimme::HALLO);
  offen = FlitziFreunde::NIEMAND;
}

void setup() {
  FlitziAus::weiterschlafen();                      // ausgeschaltet: nur kurz die Powerbank wach halten
  FlitziKompassSeite::start();                      // Seite „Kompass einrichten“
  FlitziEinbauSeite::start();                       // Seite „Sensor einrichten“
  FlitziTest::start();                              // Seite „Selbsttest“
  FlitziFreunde::start();                           // Seite „Flitzi-Freunde“
  FlitziForscherFunk::start();
  FlitziSuchruf::start(FlitziFreunde::kennung());
  FlitziMesspost::start();
  FlitziKlassenruf::start();
  FlitziNetz::start(LittleFS, LOGBUCH);             // Logbuch-Seite und „Internet verbinden“
  FlitziWeb::start(9, "Flitzi Box OS");                  // vor allem anderen, sonst fehlt das Zahnrad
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
  FlitziOben::belegt = true;                          // oben rechts steht immer die Statuszeile
  FlitziGesicht::einbau(1, 2);                        // x quer, y nach vorne (siehe FlitziGesicht.h)
  Serial1.setRxBufferSize(1024);                      // GPS nicht verpassen, während Flitzi speichert
  Serial1.begin(9600, SERIAL_8N1, D7, -1);            // nur zuhören: GPS-TX an D7
  speicher.begin("flitzi", false);
  speicherOk = FlitziSpeicher::oeffnen(speicher);   // vor „rek0“: Daran erkennt er, dass hier schon einmal ein Tacho lief
  FlitziEinbau::viertel = speicher.getUChar("einbau", 0) % 4;
  stoppDa = speicher.getBool("stoppDa", false);
  magnetErinnern();
  if (!speicher.isKey("rek0")) speicher.putFloat("rek0", speicher.getFloat("rekord", 0));   // früher gab es einen für alles, der gehört jetzt dem Schlitten
  for (int i = 0; i < FlitziFelder::ARTEN; i++) felder[i] = FlitziFelder::VOREIN[i];
  size_t alteFelder = speicher.getBytesLength("felder");   // vor einer neuen Aktivität gespeichert: kürzer, gilt trotzdem
  if (alteFelder && alteFelder <= sizeof felder && alteFelder % sizeof felder[0] == 0) speicher.getBytes("felder", felder, sizeof felder);
  for (int i = 0; i < FlitziFelder::ARTEN; i++) felder[i] = FlitziFelder::sauber(i, felder[i]);
  alleinBits = speicher.getUInt("allein", 0);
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
  womit = letzteWahl(speicher);
  FlitziForschen::ohneFlitzi(speicher.getUShort("fohne2", speicher.getUChar("fohne", 0)));   // seit dem neunten Werkzeug reichen acht Bits nicht mehr
  FlitziForschen::klasse(constrain(speicher.getInt("klasse", 0), 0, 10));
  FlitziMesspost::an(speicher.getUShort("empf", 0));
  if (inDerKlasse()) womit = FORSCHEN;
  huepfer.amKind = speicher.getBool("sitz", false);
  FlitziStimme::lautstaerke(tonJetzt());
  rekordLaden(); felderZeigen();
  FlitziWeb::auswahl("Was machen wir heute?", "Schlitten|Downhill|Pumptrack|Seifenkiste|Schatzsuche|Einrad|Skifahren|Wandern|Laufen|Inlineskaten|Abenteuer|RC-Auto|Reiten|Segeln|Schneeschuhwandern|Eislaufen|Trampolin|=Spiele=Heiße Kartoffel|Song-Quiz|Metronom|Blitzer|Eierlauf|Stopptanz|Knopf-Duell|Flitzi sagt|Eckenjagd|Kugel-Labyrinth|=Flitzi weiß es=Wetter|Forscher-Werkzeuge|Krümeljagd|Pistenflitzer|Hopp, Flitzi!", womit);
  lieblinge = gemerkteLieblinge(speicher);
  FlitziWeb::lieblinge(lieblinge);
  FlitziWeb::suchen();                              // Knopf „Flitzi suchen“ auf der Handy-Seite
  FlitziWeb::knopfPflicht();                        // neue Firmware und Löschen nur mit Druck am Flitzi
  FlitziSchatz::start(speicher);
  if (speicherOk) FlitziListe::start(LittleFS, true);   // nur Textfeld, ohne Klavier
  if (womit == QUIZ) FlitziQuizSpiel::an(ton);
  if (womit == METRONOM) FlitziMetronom::an(ton);
  if (womit == BLITZER) FlitziBlitzer::an(speicher);
  if (womit == EIERLAUF) eierlaufWert();
  spielAnfang();
  if (womit == SCHATZ) FlitziSchatz::an();
  FlitziGesicht::aktivitaet(FAHRZEUG[womit]);
  if (!FlitziAus::geweckt()) FlitziStimme::sage(FlitziStimme::HALLO);
  startname();
  FlitziWeb::wlanNach(FlitziForschen::team());      // vor dem QR-Code: Im Klassen-Modus heißt das WLAN nach dem Team
  FlitziWeb::qrCode(oled, D3);                 // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
  FlitziForschen::warte(millis());
  if (!inDerKlasse()) auswahlAuf(false);            // was ist heute dran?
}

#include "Selbsttest.h"     // Selbsttest, „Sensor einrichten“ und die Suche nach angeschlossenen Teilen, alles vom Handy aus

// Flitzi holt sich neue Firmware: Bis sie da ist, zählt kein Knopf, und er schläft nicht ein.
void lernbild() {
  static unsigned long zuletzt = 0;
  if (FlitziWeb::gesucht()) FlitziWeb::gefunden();
  digitalWrite(MOTOR, LOW);
  if (displayAus) { oled.setPowerSave(0); displayAus = false; }
  if (millis() - zuletzt < 100) return;             // selten genug, damit das Laden schnell geht
  zuletzt = millis();
  FlitziGesicht::wecken(); FlitziGesicht::wachbleiben();
  oled.clearBuffer();
  FlitziZeichen::lernen(oled, FlitziNetz::laedt(), zuletzt);
  oled.sendBuffer();
  FlitziWeb::schirm(oled.getBufferPtr());
}

void loop() {
  while (Serial1.available()) { char c = Serial1.read(); gps.encode(c); FlitziEmpfang::hoere(c, millis()); }
  satelliten();
  FlitziSinne::hoere(gps);
  FlitziWeb::fahrtLaeuft(unterwegs);
  v = womit == TRAMPOLIN ? 0 : FlitziSinne::tempo;   // auf dem Trampolin zappelt nur das GPS
  if (FlitziNetz::laedt() >= 0) { FlitziWach::halte(false); lernbild(); return; }
  einstellungen();
  bool test = testLaeuft();                         // solange zählen die Knöpfe nur für den Selbsttest
  bool zu = !test && schloss();
  suchrufe(test);
  finden(zu);
  knopfFrage(zu || test);
  const bool ruhig = !zu && !unterwegs && !start.zaehlt && !start.offen() && !spielLaeuft();   // Zeit zum Einrichten
  sensorEinrichten(ruhig);
  FlitziWach::halte((zu || startbild || FlitziGesicht::schlaeftSeit()) && !FlitziNetz::beschaeftigt());
  kartoffel(zu || test);
  eierlauf(zu || test);
  spiel(zu || test);
  forschen(zu || test, kompassEinrichten(ruhig && !test));
  Messwerte::lauf(!zu && !test && !waehltAb);
  if (zu || test || waehltAb || FlitziWeb::gesucht()) { FlitziQuizSpiel::halt(); FlitziMetronom::halt(); FlitziBlitzer::halt(); } else { FlitziQuizSpiel::takt(); FlitziMetronom::takt(); FlitziBlitzer::takt(); }
  auswahlOffen();
  bool suche = womit == SCHATZ, heiss = womit == KARTOFFEL, quiz = womit == QUIZ;
  if (!zu && !suche && womit != TRAMPOLIN && nimmtAuf() && FlitziSinne::sicher > top) top = FlitziSinne::sicher;
  if (womit == TRAMPOLIN) FlitziGesicht::tempo(!zu && springt() ? 10 : 0);
  else FlitziGesicht::tempo(zu || suche || ohneFahrt() ? 0 : v, zu || suche || ohneFahrt() ? 0 : FlitziSinne::sicher);
  static unsigned long geredet = 0;                 // der Verstärker klingt kurz nach
  if (FlitziStimme::spricht()) geredet = millis() | 1;
  FlitziGesicht::spricht(geredet && millis() - geredet < 400);
  FlitziNetz::lage(!inDerKlasse() && !unterwegs && !start.zaehlt && !quiz && !FlitziMetronom::laeuft() && !(womit == BLITZER && FlitziBlitzer::wach(millis())) && !FlitziEi::gross() && !spielLaeuft() && !FlitziKartoffel::laeuft() && (zu || v < stehtUnter()) && !(suche && FlitziSchatz::phase() == FlitziSchatz::SUCHEN), logbuchGroesse, !zu && !FlitziGesicht::schlaeftSeit());

  while (FlitziSinne::fuehlt(bno, wert)) {
    sensorDa = true;
    if (wert.sensorId == SH2_ACCELEROMETER) {
      float ax = wert.un.accelerometer.x, ay = wert.un.accelerometer.y, az = wert.un.accelerometer.z;
      g = sqrt(ax*ax + ay*ay + az*az);
      FlitziEinbau::fuehle(ax, ay, az, millis());
      FlitziGesicht::fuehle(ax, ay, az);
      FlitziEi::fuehle(ax, ay, g);
      if (womit == TANZ) FlitziTanz::fuehle(ax, ay, az, millis());
      if (womit == SAGT) FlitziSagt::fuehle(ax, ay, az, millis());
      if (womit == KUGEL) FlitziKugel::fuehle(ax, ay);
      if (womit == KRUEMEL) FlitziKruemel::fuehle(ax, ay);
      if (womit == PISTE) FlitziPiste::fuehle(ax);
      if (womit == FORSCHEN) FlitziForschen::fuehle(ax, ay, az, millis());
      if (rumpeln.fuehle(ax, ay, az, millis()) && nimmtAuf() && !huepft() && v > stehtUnter()) { buckel++; buckelSekunde++; }
      if (womit == REITEN) gang.fuehle(g, millis());
      if (womit == SEGELN) { neigung.fuehle(ax, ay, az); if (nimmtAuf() && neigung.grad() > schraegSekunde) schraegSekunde = neigung.grad(); }
      if (g > stossSekunde) stossSekunde = g;
      unsigned long d = flug.fuehle(g, wert.sequence, micros());   // in der Luft: Sprung mitstoppen
      if (d > sprungSekunde && !huepft()) sprungSekunde = d;
      if (womit == TRAMPOLIN) {
        int n = huepfer.fuehle(ax, ay, az, d, millis());
        FlitziGesicht::huepfer(huepfer.letzter, huepfer.takt);
        if (n && (nimmtAuf() || start.z == FlitziStart::RAST)) {   // der erste Sprung nach der Rast holt ihn zurück und zählt mit
          runde.dazu(n); huepfSekunde += n; mess.spruenge = runde.alle;
          if (huepfer.luft > (int)sprungSekunde) sprungSekunde = huepfer.luft;
          if (huepfer.luft > runde.luft) runde.luft = huepfer.luft;
          int m = runde.marke(n);
          if (m) { rufe(String(m) + " am Stück!"); FlitziGesicht::jubeln(1500); FlitziStimme::sage(FlitziStimme::REKORD); }
        }
      }
    } else if (wert.sensorId == SH2_LINEAR_ACCELERATION) {
      FlitziGesicht::schiebe(wert.un.linearAcceleration.x, wert.un.linearAcceleration.y, wert.un.linearAcceleration.z);
    } else if (wert.sensorId == SH2_GYROSCOPE_CALIBRATED) {
      FlitziGesicht::drehe(wert.un.gyroscope.x, wert.un.gyroscope.y, wert.un.gyroscope.z);
      drehtempo = sqrtf(wert.un.gyroscope.x * wert.un.gyroscope.x + wert.un.gyroscope.y * wert.un.gyroscope.y + wert.un.gyroscope.z * wert.un.gyroscope.z);
      if (womit == SAGT) FlitziSagt::drehe(wert.un.gyroscope.x, wert.un.gyroscope.y, wert.un.gyroscope.z, millis());
      if (womit == FORSCHEN) FlitziForschen::drehe(wert.un.gyroscope.x, wert.un.gyroscope.y, wert.un.gyroscope.z, millis());
    } else if (wert.sensorId == SH2_STEP_COUNTER) {
      int n = FlitziSinne::neueSchritte(wert);
      if (n && v < 15 && (nimmtAuf() || !start.offen())) { schritte += n; schritteSekunde += n; letzterSchritt = millis() | 1; }   // schneller geht niemand: dann rüttelt das Rad
    } else if (wert.sensorId == SH2_MAGNETIC_FIELD_UNCALIBRATED) {
      const auto& m = wert.un.magneticFieldUncal;
      if (womit == FORSCHEN) FlitziForschen::magnetfeld(m.x, m.y, m.z, millis());
    } else if (wert.sensorId == SH2_GAME_ROTATION_VECTOR) {
      const auto& l = wert.un.gameRotationVector;
      FlitziKompass::dreh(l.real, l.i, l.j, l.k);
      acht.fuehle(l.real, l.i, l.j, l.k, millis());
    } else if (wert.sensorId == SH2_ROTATION_VECTOR) {
      const auto& l = wert.un.rotationVector;
      FlitziKompass::magnet(l.real, l.i, l.j, l.k, wert.status & 3, drehtempo, millis());
    }
  }

  if (womit == TRAMPOLIN && runde.serie && huepfer.pause(millis())) {   // die Serie ist gerissen
    int war = runde.riss();
    if (war >= 5 && nimmtAuf()) { rufe("Serie: " + String(war)); if (war <= rekord) FlitziStimme::sage(FlitziStimme::NEIN); }
  }
  if (womit == REITEN) { gangart = gang.lauf(millis(), FlitziSinne::ortBekannt(gps) ? v : -1); FlitziGesicht::gangart(gangart); }

  static bool stumm = false;                        // steht am Handy unter „Flitzi sagt“
  if (FlitziSinne::schweigt() != stumm) {
    stumm = !stumm;
    FlitziWeb::sage(stumm ? "Mein Bewegungssensor meldet sich nicht. Ich starte ihn neu." : "Mein Bewegungssensor ist wieder da.");
  }

  selbsttest(test);
  if (test) { delay(5); return; }

  if (zu) {                                         // abgeschlossen: noch kurz einschlafen, dann nichts mehr tun
    if (!displayAus) { oled.clearBuffer(); FlitziGesicht::zeichne(oled, millis()); knopfBild(); oled.sendBuffer(); }
    FlitziWeb::schirm(displayAus ? nullptr : oled.getBufferPtr());
    delay(20);
    return;
  }
  if (inDerKlasse()) {
    FlitziFreunde::weghoeren(); FlitziSuchruf::hierBin(millis(), FlitziForschen::team());
    FlitziKlassenruf::melde(millis(), FlitziMesspost::empfaenger(), FlitziForschen::team(), FlitziForschen::werkzeug(), FlitziForschen::schritt());
  } else freunde();
  if (!inDerKlasse() && sensorDa && klingelDa && FlitziSinne::ortBekannt(gps)) abzeichenMerken(1ULL << FlitziAbzeichen::GEBAUT);
  if (suche && FlitziSchatz::lauf(gps)) abzeichenMerken(1ULL << FlitziAbzeichen::SCHATZSUCHER);
  if (!ohneFahrt() && (v < stehtUnter() || suche)) {
    rekordPruefen();
    if (abzeichenSagen()) { FlitziGesicht::jubeln(5000); FlitziStimme::sage(FlitziStimme::REKORD); }
  }

  // BOOT oder Startknopf: kurz drücken heißt Start, Pause und weiter. 3 Sekunden halten fragt „Ende?“, noch ein Druck beendet die Fahrt.
  // Bei der Schatzsuche: kurz heißt weiter, 3 Sekunden vergisst den Schatz.
  static Halteknopf klingel;
  static bool vorher = true;                        // true: ein klemmender Knopf zählt nicht als Druck
  static unsigned long wechsel = 0;
  bool gedrueckt = digitalRead(0) == LOW || digitalRead(D3) == LOW;
  if (FlitziAus::beide()) { klingel = Halteknopf(); gedrueckt = vorher = true; letzterDruck = 0; }   // Neustart: zählt sonst für nichts
  if (gedrueckt != vorher && millis() - wechsel > 60) {   // 60 ms: der Kontakt prellt
    wechsel = millis(); vorher = gedrueckt;
    if (gedrueckt && digitalRead(D3) == LOW) klingelDa = true;
    // Auswahl offen: Der Startknopf legt gleich los, mit der Fahrt oder dem Spiel.
    bool los = auswahlZuSehen() && gedrueckt && stoppDa && !suche && womit != BLITZER && womit != ECKEN && womit != FORSCHEN && !FlitziWeb::gesucht() && !FlitziNetz::wartet() && !FlitziWeb::wartetAufKnopf();
    if (los) { waehltAb = 0; start.erinnert = false; }
    if (gedrueckt && FlitziWeb::wartetAufKnopf()) { // am Handy gefragt: löschen oder neue Firmware? Der Druck zählt sonst für nichts
      FlitziWeb::knopfGedrueckt(); letzterDruck = 0; FlitziStimme::sage(FlitziStimme::JA);
    } else if (gedrueckt && FlitziWeb::gesucht()) {        // gefunden! Der Druck zählt sonst für nichts
      FlitziWeb::gefunden(); letzterDruck = 0;
    } else if (gedrueckt && FlitziNetz::wartet()) {        // auf der Handy-Seite gefragt: „Seid ihr das?“
      FlitziNetz::ja(); letzterDruck = 0; FlitziStimme::sage(FlitziStimme::JA);
    } else if (gedrueckt && (FlitziGesicht::wecken() | startbildZu()) && !start.haelt()) {   // der erste Druck weckt ihn nur, vom Startbild holt er zurück. In der Pause schläft er nach einer Minute ein, da geht es gleich weiter
      letzterDruck = 0;
    } else if (waehltAb && !los) {                  // Auswahl offen, das Loslassen zählt für nichts
      if (gedrueckt && stoppDa) auswahlZu();        // Blitzer, Eckenjagd, Forschen und Schatzsuche: nur hinein, der Druck hat dort eine eigene Bedeutung
      else if (gedrueckt) { auswahlWeiter(); suche = womit == SCHATZ; heiss = womit == KARTOFFEL; quiz = womit == QUIZ; }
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
    } else if (suche) {
      if (gedrueckt) letzterDruck = millis();
      else if (letzterDruck && millis() - letzterDruck < 3000) FlitziSchatz::knopf(gps);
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
  if (lang && womit == FORSCHEN) {                  // immer einen Schritt zurück: vom Messen zu den Werkzeugen, von dort ins Hauptmenü
    if (FlitziForschen::schritt() != FlitziForschen::WAHL) { FlitziForschen::zurueck(millis()); FlitziStimme::sage(FlitziStimme::JA); }
    else if (!inDerKlasse()) auswahlWeiter();
  }
  if (lang && !ohneFahrt()) {
    if (suche ? FlitziSchatz::versteckt() : start.offen()) FlitziStimme::sage(FlitziStimme::FRAGE);   // „Wirklich?“
    if (!suche && start.offen()) { frageAb = millis() | 1; frageKlingel = true; start.zaehlt = 0; }
    else if (!suche && start.ende() == FlitziStart::ABBRUCH) FlitziWeb::sage("Dann eben nicht.");
  }
  if (klingel.losgelassen(vorher, 3000)) {
    if (suche && FlitziSchatz::versteckt()) FlitziSchatz::vergiss();
    if (frageAb && frageKlingel) frageAb = millis() | 1;   // die Zeit zum Bestätigen läuft ab dem Loslassen
  }

  if (FlitziWeb::neueLieblinge(lieblinge)) merkeLieblinge(speicher, lieblinge);
  if (inDerKlasse()) FlitziWeb::waehle(womit);      // da gibt es nichts anderes
  if ((FlitziWeb::getippt() && waehltAb) || FlitziWeb::gewaehlt() != womit) { FlitziGesicht::wecken(); aktivitaet(FlitziWeb::gewaehlt()); waehltAb = 0; heuteAb = millis() | 1; suche = womit == SCHATZ; heiss = womit == KARTOFFEL; quiz = womit == QUIZ; }   // am Handy umgeschaltet

  if (womit == BLITZER && FlitziBlitzer::abgelaufen(millis())) FlitziWeb::sage("Niemand hat im Ziel gedrückt. Ich fange von vorne an.");
  logbuch();
  if (!suche && !ohneFahrt() && !FlitziWeb::gesucht() && !start.zaehlt && !waehltAb && !uhrZuSehen()) reden();                              // beim Suchen meldet er sich nur mit warm oder kalt

  delay(1);
  static unsigned long zuletzt = 0, zuletztBild = 0;
  if (millis() - zuletzt > 100) {
    zuletzt = millis();
    if (suche) {
      FlitziWeb::wert("Satelliten", String(gps.satellites.value()));
      FlitziWeb::wert("Zum Schatz", FlitziSchatz::meter() > 0 ? String(FlitziSchatz::meter(), 0) + " m" : String("–"));
    } else if (womit == TRAMPOLIN) {
      FlitziWeb::wert("Sprünge", String(runde.alle));
      FlitziWeb::wert("Serie", String(runde.serie));
      FlitziWeb::wert("Längste Serie", String(runde.beste));
      FlitziWeb::wert("Rekord", String(rekord, 0) + " am Stück");
      if (huepfer.amKind && huepfer.luft) FlitziWeb::wert("Letzter Sprung", String(huepfer.luft / 1000.0, 1) + " s, ungefähr " + String(FlitziTrampolin::hoehe(huepfer.luft)) + " cm");
      FlitziWeb::wert("Runde", start.zaehlt ? "Countdown" : start.z == FlitziStart::LAEUFT ? "läuft" : start.z == FlitziStart::PAUSE ? "Pause" : start.z == FlitziStart::RAST ? "Rast" : "Startknopf drücken");
    } else if (!ohneFahrt()) {
      FlitziWeb::wert("Tempo", String(v, 0) + " km/h");
      FlitziWeb::wert("Top", String(top, 0) + " km/h");
      if (womit != REITEN) FlitziWeb::wert("Rekord", String(rekord, 0) + " km/h");
      FlitziWeb::wert("Fahrt", start.zaehlt ? "Countdown" : start.z == FlitziStart::LAEUFT ? "läuft" : start.z == FlitziStart::PAUSE ? "Pause" : start.z == FlitziStart::RAST ? "Rast" : start.z == FlitziStart::WARTET ? "wartet auf GPS" : "Startknopf drücken");
      if (womit == REITEN) FlitziWeb::wert("Gangart", FlitziGangart::NAME[gangart]);
      if (womit == SEGELN) { FlitziWeb::wert("Knoten", String(v / 1.852, 1)); if (nimmtAuf()) FlitziWeb::wert("Schräglage", String(neigung.grad()) + "°"); }
      if (!huepft() || womit == ABENTEUER) FlitziWeb::wert("Buckel", String(buckel));
      if (mitSchritten()) FlitziWeb::wert("Schritte", String(schritte));
    }
  }
  if (millis() - zuletztBild >= 33) {               // etwa 30 Bilder pro Sekunde
    zuletztBild = millis();
    oled.clearBuffer();
    startbildPruefen();
    bool nurZahlen = allein() && !waehltAb && !uhrZuSehen() && !FlitziGesicht::schlaeftSeit();   // beim Schlafen kommt er wieder hervor
    FlitziGesicht::untenFrei(uhrZuSehen() || auswahlZuSehen() || suche || ohneFahrt() ? 0 : 10);   // da steht der Name der Aktivität
    if (uhrZuSehen()) FlitziStartbild::hinten(oled, FlitziNetz::wetter(uhr.utc(millis())), millis());
    const bool musik = !ohneFahrt() || uhrZuSehen();   // zu hören ist er unterwegs und im Startbild mit der Uhr. Klavier und Saxophon spielt er auch nur dort
    FlitziGesicht::mitMusik(musik);
    FlitziGesicht::zeichne(oled, millis());
    int tr = FlitziGesicht::treffer();              // am Schlagzeug: jeder Schlag bekommt seinen Ton
    if (tr && musik && !nurZahlen) FlitziStimme::trommel(tr == 3 ? FlitziStimme::BECKEN : (tr == 1 ? FlitziStimme::TROMMEL_TIEF : FlitziStimme::TROMMEL_HOCH));
    int rechts, links;
    if (FlitziGesicht::tasten(rechts, links) && musik && !nurZahlen) {   // am Klavier genauso
      if (rechts) FlitziStimme::klavierton(rechts);
      if (links) FlitziStimme::klavierton(links);
    }
    int hoehe, dauer;
    if (FlitziGesicht::blaest(hoehe, dauer) && musik && !nurZahlen) FlitziStimme::saxton(hoehe, dauer);   // und am Saxophon
    if (uhrZuSehen()) FlitziStartbild::vorne(oled, uhr.lokal(millis()), FlitziNetz::wetter(uhr.utc(millis())));
    else if (auswahlZuSehen()) auswahlText();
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
    else if (suche) FlitziSchatz::zeichne(oled, gps);    // Pfeil und Meter
    else {                                          // Tacho oder große Zahl, darunter ein Hinweis oder abwechselnd die kleinen Werte
      const FlitziFelder::Wahl& w = felder[womit];
      FlitziFelder::Stand s = { v, top, rekord, fahrtSekunden, schritte, (int)lround(gps.altitude.meters()), gps.altitude.isValid() && gps.altitude.age() < 5000, buckel, &mess, nimmtAuf() ? neigung.grad() : 0, FlitziGangart::NAME[gangart], runde.serie, runde.beste, huepfer.amKind ? huepfer.luft : 0, womit == TRAMPOLIN };
      const char* text = fahrtText();
      char klein[28] = "";
      int n = 0;
      while (n < 3 && w.neben[n] != FlitziFelder::LEER) n++;
      if (nurZahlen) { oled.clearBuffer(); FlitziFelder::allein(oled, w, s, text, millis()); }
      else {
      if (!text) { if (n) FlitziFelder::zeile(klein, sizeof klein, w.neben[millis() / 4000 % n], s); text = klein; }
      if (w.haupt == FlitziFelder::TEMPO) FlitziTacho::zeichne(oled, v, top, rekord, millis(), -1, text, FlitziFelder::SKALA[womit]);
      else FlitziFelder::zahl(oled, w.haupt, s, text);
      }
    }
    if (uhrZuSehen() || auswahlZuSehen() || !ohneFahrt()) statusZeile();   // rückt jede Minute, damit sich nichts einbrennt
    if (!uhrZuSehen() && !auswahlZuSehen() && !ohneFahrt()) {   // links oben, ob die Fahrt läuft, darunter die Aktivität
      if (!suche) FlitziZeichen::klein(oled, start.z == FlitziStart::LAEUFT ? FlitziZeichen::START : start.haelt() ? FlitziZeichen::PAUSE : FlitziZeichen::KEINS, millis(), 0);
      if (!suche && !nurZahlen) FlitziZeichen::name(oled, AKTIVITAET[womit]);
    }
    if (heuteAb && millis() - heuteAb >= 3000) heuteAb = 0;
    if (heuteAb) { oled.clearBuffer(); FlitziZeichen::heute(oled, vorweg(), AKTIVITAET[womit], millis()); }
    if (frageAb && start.offen()) { oled.clearBuffer(); FlitziZeichen::gross(oled, FlitziZeichen::STOPP, "Ende? Nochmal!"); }
    else if (zeichen && millis() - zeichenAb < zeichenDauer) { oled.clearBuffer(); FlitziZeichen::gross(oled, zeichen, zeichenText); }
    else if (bittetUmsHandy()) { oled.clearBuffer(); FlitziWetter::weg(oled, FlitziWetter::HANDY, "Trennt kurz das Handy", "Dann schicke ich Fahrten", millis()); }
    if (acht.aufWunsch() && acht.offen()) { oled.clearBuffer(); FlitziZeichen::kompass(oled, acht, millis()); }
    if (start.zaehlt && !ohneFahrt()) { oled.clearBuffer(); FlitziZeichen::countdown(oled, start.rest(millis()), AKTIVITAET[womit], millis()); }
    knopfBild();
    oled.sendBuffer();
    standby();
    FlitziWeb::schirm(displayAus ? nullptr : oled.getBufferPtr());
  }
}
