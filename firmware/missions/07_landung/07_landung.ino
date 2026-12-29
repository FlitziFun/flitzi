// Mission 7: Fallen lassen! Flitzi misst, wie lange er fliegt und wie weich er landet, und zählt Buckel.
#include <FlitziWeb.h>       // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <FlitziGesicht.h>
#include <FlitziStimme.h>
#include <U8g2lib.h>
#include <Adafruit_BNO08x.h>
#include <FlitziSinne.h>     // Bewegungssensor und GPS sicher lesen
#include <FlitziFlug.h>      // misst die Flugzeit
#include <ESP_I2S.h>
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_BNO08x bno;  sh2_SensorValue_t wert;
I2SClass ton;
int buckel = 0, hoehe = 0, flugMs = 0;
float stoss = 0;                                  // stärkster Stoß bei der Landung
const char* urteil = "";
unsigned long landung = 0, letzterBuckel = 0;
FlitziFlug::Messer flug;

void setup() {
  FlitziWeb::start(7, "Flitzi kann fliegen");     // immer als Erstes, sonst fehlt das Zahnrad
  oled.setBusClock(400000);
  oled.begin();
  if (!FlitziSinne::start(bno)) FlitziWeb::sage("Ich finde meinen Bewegungssensor nicht. Kabel prüfen, dann neu einstecken.");
  ton.setPins(D0, D1, D2);
  ton.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  FlitziStimme::start(ton);
  FlitziStimme::sage(FlitziStimme::HALLO);
  FlitziWeb::qrCode(oled);                     // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
}

void kraft(float g, uint8_t nr) {                 // g: in Ruhe 9.8, im freien Fall fast 0. nr: Nummer der Messung
  int ms = flug.fuehle(g, nr, micros());
  if (ms && !landung) { flugMs = ms; stoss = 0; landung = millis(); }   // wieder Boden unter den Füßen (Nachhüpfen zählt nicht)
  if (landung) { if (g > stoss) stoss = g; }
  else if (g > 18 && millis() - letzterBuckel > 300) {
    buckel++; letzterBuckel = millis();
    FlitziStimme::sage(FlitziStimme::JA);
    FlitziWeb::wert("Buckel", String(buckel));
  }
}

void gelandet() {                                 // eine halbe Sekunde nach dem Aufkommen: Urteil
  landung = 0; letzterBuckel = millis();
  float t = flugMs / 1000.0;
  hoehe = 100 * 9.81 * t * t / 2;                 // so tief fällt man in dieser Zeit, in Zentimetern
  if (stoss < 30)      { urteil = "weich!"; FlitziGesicht::zeige(FlitziGesicht::LACHEN, 3000); FlitziStimme::sage(FlitziStimme::KICHERN); }
  else if (stoss < 55) { urteil = "geht so"; FlitziGesicht::zeige(FlitziGesicht::SCHWINDELIG, 3000); FlitziStimme::sage(FlitziStimme::SCHWINDEL); }
  else                 { urteil = "autsch!"; FlitziGesicht::zeige(FlitziGesicht::SAUER, 3000); FlitziStimme::sage(FlitziStimme::BRUMMEL); }
  FlitziWeb::wert("Flugzeit", String(t, 2) + " s");
  FlitziWeb::wert("Höhe", String(hoehe) + " cm");
  FlitziWeb::sage("Landung: " + String(urteil));
}

void loop() {
  while (FlitziSinne::fuehlt(bno, wert)) {
    if (wert.sensorId == SH2_ACCELEROMETER) {
      float x = wert.un.accelerometer.x, y = wert.un.accelerometer.y, z = wert.un.accelerometer.z;
      kraft(sqrt(x*x + y*y + z*z), wert.sequence);
      FlitziGesicht::fuehle(x, y, z);
    } else if (wert.sensorId == SH2_LINEAR_ACCELERATION)
      FlitziGesicht::schiebe(wert.un.linearAcceleration.x, wert.un.linearAcceleration.y, wert.un.linearAcceleration.z);
    else if (wert.sensorId == SH2_GYROSCOPE_CALIBRATED)
      FlitziGesicht::drehe(wert.un.gyroscope.x, wert.un.gyroscope.y, wert.un.gyroscope.z);
  }
  if (landung && millis() - landung > 500) gelandet();
  if (int l = FlitziGesicht::schlaflaut()) FlitziStimme::sage(l == 1 ? FlitziStimme::SCHNARCHEN : FlitziStimme::AUFWACHEN);   // liegt er eine Minute still, schläft er

  oled.clearBuffer();
  FlitziGesicht::zeichne(oled, millis());
  oled.setFont(u8g2_font_6x12_tf);
  if (hoehe > 0) {
    oled.setCursor(68, 14); oled.print(flugMs / 1000.0, 2); oled.print(" s");
    oled.setCursor(68, 28); oled.print(hoehe); oled.print(" cm");
    oled.drawUTF8(68, 42, urteil);
  } else { oled.drawUTF8(68, 14, "Lass mich"); oled.drawUTF8(68, 28, "aufs Bett"); oled.drawUTF8(68, 42, "fallen!"); }
  oled.setCursor(68, 60); oled.print("Buckel "); oled.print(buckel);
  oled.sendBuffer();
  delay(5);
}
