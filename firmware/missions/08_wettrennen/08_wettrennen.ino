// Mission 8: Flitzi misst das Tempo. Knopf drücken, 3 – 2 – 1 – los: Wer ist in 10 Sekunden am schnellsten?
#include <FlitziWeb.h>       // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <FlitziGesicht.h>
#include <FlitziStimme.h>
#include <U8g2lib.h>
#include <FlitziTacho.h>     // Zeiger-Tacho rechts neben dem Gesicht (nach U8g2lib.h)
#include <FlitziEmpfang.h>   // wie laut ist jeder Satellit?
#include <Adafruit_BNO08x.h>
#include <FlitziSinne.h>     // Bewegungssensor und GPS sicher lesen
#include <TinyGPSPlus.h>
#include <ESP_I2S.h>
#include <Preferences.h>
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_BNO08x bno;  sh2_SensorValue_t wert;
TinyGPSPlus gps;  I2SClass ton;  Preferences speicher;
float v = 0, top = 0, rekord = 0;
int rennen = 0, gezaehlt = 0;                     // rennen: 0 keins, 1 Countdown, 2 läuft
unsigned long seit = 0, gedruecktSeit = 0;

void setup() {
  FlitziWeb::start(8, "Flitzis Wettrennen");      // immer als Erstes, sonst fehlt das Zahnrad
  oled.setBusClock(400000);
  oled.begin();
  pinMode(0, INPUT_PULLUP);
  pinMode(D3, INPUT_PULLUP);
  if (!FlitziSinne::start(bno)) FlitziWeb::sage("Ich finde meinen Bewegungssensor nicht. Kabel prüfen, dann neu einstecken.");
  Serial1.begin(9600, SERIAL_8N1, D7, -1);        // nur zuhören: GPS-TX an D7
  ton.setPins(D0, D1, D2);
  ton.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  FlitziStimme::start(ton);
  FlitziStimme::sage(FlitziStimme::HALLO);
  speicher.begin("flitzi", false);
  rekord = speicher.getFloat("rekord", 0);        // bleibt auch ohne Strom gespeichert
  FlitziWeb::qrCode(oled, D3);                 // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
}

void spueren() {
  while (FlitziSinne::fuehlt(bno, wert)) {
    if (wert.sensorId == SH2_ACCELEROMETER) FlitziGesicht::fuehle(wert.un.accelerometer.x, wert.un.accelerometer.y, wert.un.accelerometer.z);
    else if (wert.sensorId == SH2_LINEAR_ACCELERATION) FlitziGesicht::schiebe(wert.un.linearAcceleration.x, wert.un.linearAcceleration.y, wert.un.linearAcceleration.z);
    else if (wert.sensorId == SH2_GYROSCOPE_CALIBRATED) FlitziGesicht::drehe(wert.un.gyroscope.x, wert.un.gyroscope.y, wert.un.gyroscope.z);
  }
}

// Kurz drücken: neues Rennen. 3 bis 10 Sekunden halten und loslassen: Rekord löschen.
void knopf() {
  static bool vorher = true;                      // true: ein klemmender Knopf zählt nicht als Druck
  static unsigned long wechsel = 0;
  bool jetzt = digitalRead(D3) == LOW || digitalRead(0) == LOW;
  if (jetzt == vorher || millis() - wechsel < 60) return;   // 60 ms: der Kontakt prellt
  wechsel = millis(); vorher = jetzt;
  if (jetzt) { gedruecktSeit = seit = millis(); rennen = 1; gezaehlt = 0; top = 0; return; }
  unsigned long dauer = gedruecktSeit ? millis() - gedruecktSeit : 0;
  gedruecktSeit = 0;
  if (dauer > 3000 && dauer < 10000 && rekord > 0) {
    rekord = 0; speicher.putFloat("rekord", 0); rennen = 0;
    FlitziStimme::sage(FlitziStimme::TRAURIG);
  }
}

void schiedsrichter() {
  unsigned long ms = millis() - seit;
  if (rennen == 1) {
    if (gezaehlt < 3 && ms >= gezaehlt * 1000UL) { gezaehlt++; FlitziStimme::sage(FlitziStimme::JA); }
    if (ms >= 3000) { rennen = 2; seit = millis(); FlitziStimme::sage(FlitziStimme::WUIII); }
  } else if (rennen == 2) {
    if (FlitziSinne::sicher > top) top = FlitziSinne::sicher;
    if (ms < 10000) return;
    rennen = 0;
    FlitziWeb::sage("Rennen: " + String(top, 1) + " km/h");
    if (top > rekord) {
      rekord = top; speicher.putFloat("rekord", rekord);
      FlitziGesicht::jubeln(5000);
      FlitziStimme::sage(FlitziStimme::REKORD);
      FlitziWeb::sage("Neuer Rekord!");
    } else FlitziStimme::sage(FlitziStimme::FREUDE);
  }
}

// Alles über den Empfang fürs Handy. Beim ersten Mal sagt Flitzi, wie lange die Suche gedauert hat.
void empfang() {
  static bool gefunden = false;
  static int meiste = 0;
  unsigned long ms = millis();
  bool ort = FlitziSinne::ortBekannt(gps);
  int gut = FlitziEmpfang::stark(ms), best = FlitziEmpfang::bestes(ms);
  static char daten[800];                          // Übersicht hinter dem Zahnrad
  static unsigned long zuletzt = 0;
  if (ms - zuletzt >= 1000) { zuletzt = ms; FlitziEmpfang::alsJson(daten, sizeof daten, ms, ort, gps.satellites.value(), gps.hdop.hdop()); FlitziWeb::satelliten(daten); }
  FlitziWeb::wert("Satelliten gehört", FlitziEmpfang::stumm(ms) ? String("GPS stumm") : String(FlitziEmpfang::gehoert(ms)));
  FlitziWeb::wert("Davon stark", String(gut) + (ort ? "" : " von " + String(FlitziEmpfang::GENUG)));
  FlitziWeb::wert("Bestes Signal", String(best) + (best >= 35 ? " super" : best >= FlitziEmpfang::GUT ? " gut" : best ? " schwach" : ""));
  if (gefunden) return;
  if (gut > meiste && gut <= FlitziEmpfang::GENUG && !rennen) { meiste = gut; FlitziStimme::sage(FlitziStimme::JA); }   // wieder einer mehr
  char zeit[12]; snprintf(zeit, sizeof zeit, "%lu:%02lu min", ms / 60000, ms / 1000 % 60);
  FlitziWeb::wert("GPS-Suche", ort ? String("fertig!") : String(zeit));
  if (ort) { gefunden = true; FlitziWeb::sage("Ich weiß, wo wir sind! Gesucht: " + String(zeit)); FlitziStimme::sage(FlitziStimme::FREUDE); }
}

void loop() {
  while (Serial1.available()) { char c = Serial1.read(); gps.encode(c); FlitziEmpfang::hoere(c, millis()); }
  FlitziSinne::hoere(gps);
  v = FlitziSinne::tempo;
  FlitziGesicht::tempo(v);
  spueren();
  knopf();
  schiedsrichter();
  empfang();
  if (int l = FlitziGesicht::schlaflaut()) FlitziStimme::sage(l == 1 ? FlitziStimme::SCHNARCHEN : FlitziStimme::AUFWACHEN);   // liegt er eine Minute still, schläft er
  FlitziWeb::wert("Tempo", String(v, 0) + " km/h");
  FlitziWeb::wert("Rekord", String(rekord, 0) + " km/h");

  oled.clearBuffer();
  FlitziGesicht::zeichne(oled, millis());
  int tr = FlitziGesicht::treffer();
  if (tr) FlitziStimme::trommel(tr == 3 ? FlitziStimme::BECKEN : (tr == 1 ? FlitziStimme::TROMMEL_TIEF : FlitziStimme::TROMMEL_HOCH));
  if (rennen == 1) {                              // 3 – 2 – 1
    oled.setFont(u8g2_font_logisoso28_tn); oled.setCursor(88, 46); oled.print(3 - (int)((millis() - seit) / 1000));
  } else if (!FlitziSinne::ortBekannt(gps)) {           // noch kein Ort: ein Balken für jeden Satelliten
    FlitziEmpfang::zeichne(oled, millis());
  } else FlitziTacho::zeichne(oled, v, top, rekord, millis());
  oled.sendBuffer();
  delay(5);
}
