// Mission 6: Flitzi spürt alles. Eierlauf: 30 Schritte, ohne dass das Ei aus dem Löffel fällt. Dann wird es schwerer.
// Knopf 2 Sekunden halten: Flitzi wird zur Wasserwaage, nochmal halten: zurück zum Eierlauf.
#include <FlitziWeb.h>       // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <FlitziGesicht.h>
#include <FlitziStimme.h>
#include <U8g2lib.h>
#include <FlitziEi.h>        // das Spiel Eierlauf (nach U8g2lib.h)
#include <FlitziWaage.h>     // Wasserwaage rechts neben dem Gesicht
#include <Adafruit_BNO08x.h>
#include <FlitziSinne.h>     // Bewegungssensor und GPS sicher lesen
#include <ESP_I2S.h>
#include <Preferences.h>
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_BNO08x bno;  sh2_SensorValue_t wert;
I2SClass ton;  Preferences speicher;
int rekord = 0;                                   // höchste geschaffte Stufe
bool waage = false;

// Startknopf (D3) oder BOOT: 1 beim Loslassen nach kurzem Druck, 2 sobald er 2 Sekunden gehalten ist, sonst 0
int knopf() {
  static bool vorher = true, erledigt = true;     // ein klemmender Knopf zählt nicht als Druck
  static unsigned long wechsel = 0;
  bool jetzt = digitalRead(D3) == LOW || digitalRead(0) == LOW;
  if (jetzt && !erledigt && millis() - wechsel > 2000) { erledigt = true; return 2; }
  if (jetzt == vorher || millis() - wechsel < 60) return 0;   // 60 ms: der Kontakt prellt
  wechsel = millis(); vorher = jetzt;
  if (jetzt) { erledigt = false; return 0; }
  bool kurz = !erledigt;
  erledigt = true;
  return kurz ? 1 : 0;
}

void setup() {
  FlitziWeb::start(6, "Flitzi spürt alles");      // immer als Erstes, sonst fehlt das Zahnrad
  oled.setBusClock(400000);
  oled.begin();
  pinMode(0, INPUT_PULLUP);
  pinMode(D3, INPUT_PULLUP);
  if (!FlitziSinne::start(bno)) FlitziWeb::sage("Ich finde meinen Bewegungssensor nicht. Kabel prüfen, dann neu einstecken.");
  ton.setPins(D0, D1, D2);
  ton.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  FlitziStimme::start(ton);
  FlitziStimme::sage(FlitziStimme::HALLO);
  speicher.begin("flitzi", false);
  rekord = speicher.getUChar("eistufe", 0);
  FlitziWeb::wert("Eierlauf", rekord ? "Stufe " + String(rekord) + " geschafft" : String("noch nicht geschafft"));
  FlitziWeb::qrCode(oled, D3);                 // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
}

void spueren() {
  while (FlitziSinne::fuehlt(bno, wert)) {
    if (wert.sensorId == SH2_ACCELEROMETER) {
      float x = wert.un.accelerometer.x, y = wert.un.accelerometer.y, z = wert.un.accelerometer.z;
      FlitziEi::fuehle(x, y, sqrt(x*x + y*y + z*z));   // in Ruhe etwa 9.8
      FlitziGesicht::fuehle(x, y, z);
      FlitziWaage::fuehle(x, y, z);
    } else if (wert.sensorId == SH2_LINEAR_ACCELERATION)
      FlitziGesicht::schiebe(wert.un.linearAcceleration.x, wert.un.linearAcceleration.y, wert.un.linearAcceleration.z);
    else if (wert.sensorId == SH2_GYROSCOPE_CALIBRATED)
      FlitziGesicht::drehe(wert.un.gyroscope.x, wert.un.gyroscope.y, wert.un.gyroscope.z);
  }
}

void eierlauf() {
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
      if (FlitziEi::stufe() > rekord) {
        rekord = FlitziEi::stufe();
        speicher.putUChar("eistufe", rekord);
        FlitziWeb::wert("Eierlauf", "Stufe " + String(rekord) + " geschafft");
      }
      break;
    default: break;
  }
}

// Liegt er eine halbe Sekunde ganz gerade, freut er sich einmal. Erst nach dem nächsten Kippen wieder.
void wasserwaage() {
  static bool gelobt = false;
  static unsigned long seit = 0;
  float grad = FlitziWaage::grad();
  if (grad >= 1) seit = millis();
  if (grad > 3) gelobt = false;
  if (!gelobt && millis() - seit > 500) {
    gelobt = true;
    FlitziGesicht::zeige(FlitziGesicht::LACHEN, 1500);
    FlitziStimme::sage(FlitziStimme::JA);
  }
}

void loop() {
  spueren();
  if (int l = FlitziGesicht::schlaflaut()) FlitziStimme::sage(l == 1 ? FlitziStimme::SCHNARCHEN : FlitziStimme::AUFWACHEN);   // liegt er eine Minute still, schläft er
  int druck = knopf();
  if (druck == 2) { waage = !waage; FlitziEi::stopp(); FlitziStimme::sage(FlitziStimme::FREUDE); }
  if (waage) {
    if (druck == 1) { FlitziWaage::null(); FlitziStimme::sage(FlitziStimme::JA); }   // so wie jetzt ist gerade
    wasserwaage();
    oled.clearBuffer();
    FlitziGesicht::zeichne(oled, millis());
    FlitziWaage::zeichne(oled);
    oled.sendBuffer();
    delay(5);
    return;
  }
  if (druck == 1) FlitziEi::druecke(millis());
  eierlauf();
  oled.clearBuffer();
  if (!FlitziEi::gross()) FlitziGesicht::zeichne(oled, millis());   // beim Laufen gehört das Display dem Löffel
  FlitziEi::zeichne(oled, millis());
  oled.sendBuffer();
  delay(5);
}
