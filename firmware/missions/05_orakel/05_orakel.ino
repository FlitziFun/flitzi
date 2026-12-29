// Mission 5: Flitzi bekommt eine Stimme. Stellt ihm eine Frage und drückt: Er antwortet Ja oder Nein.
#include <FlitziWeb.h>       // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <FlitziGesicht.h>
#include <FlitziStimme.h>    // Flitzis Pieps-Sprache
#include <U8g2lib.h>
#include <ESP_I2S.h>
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
I2SClass ton;
const char* antwort = "";
int naechste = 0, hintereinander = 0;             // naechste: 0 nichts, 1 Ja, 2 Nein
unsigned long letztesMal = 0, antwortUm = 0, antwortBis = 0;

// true genau einmal pro Druck, Startknopf (D3) oder BOOT
bool klick() {
  static bool vorher = false;
  static unsigned long zuletzt = 0;
  bool jetzt = digitalRead(D3) == LOW || digitalRead(0) == LOW;
  bool neu = jetzt && !vorher && millis() - zuletzt > 60;
  if (jetzt != vorher) zuletzt = millis();
  vorher = jetzt;
  return neu;
}

void setup() {
  FlitziWeb::start(5, "Flitzis Pieps-Orakel");    // immer als Erstes, sonst fehlt das Zahnrad
  oled.setBusClock(400000);
  oled.begin();
  pinMode(0, INPUT_PULLUP);
  pinMode(D3, INPUT_PULLUP);
  ton.setPins(D0, D1, D2);                        // BCLK, LRC, DIN
  ton.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  FlitziStimme::start(ton);                       // Stimme läuft nebenher, das Gesicht ruckelt nicht
  FlitziStimme::sage(FlitziStimme::HALLO);
  FlitziWeb::qrCode(oled, D3);                 // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
}

void loop() {
  if (klick()) {
    hintereinander = millis() - letztesMal < 1500 ? hintereinander + 1 : 1;
    letztesMal = millis();
    if (hintereinander >= 5) {                    // immer noch kitzelig: zu oft macht sauer
      naechste = 0; antwort = "Grrr!"; antwortBis = millis() + 3000;
      FlitziGesicht::zeige(FlitziGesicht::SAUER, 3000);
      FlitziStimme::sage(FlitziStimme::BRUMMEL);
    } else {
      naechste = random(2) + 1; antwortUm = millis() + 1600; antwortBis = 0;
      FlitziStimme::sage(FlitziStimme::FRAGE);    // Flitzi denkt nach
    }
  }
  if (naechste && millis() > antwortUm) {
    bool ja = naechste == 1;
    naechste = 0; antwort = ja ? "JA!" : "NEIN"; antwortBis = millis() + 3000;
    FlitziGesicht::zeige(ja ? FlitziGesicht::LACHEN : FlitziGesicht::TRAURIG, 2500);
    FlitziStimme::sage(ja ? FlitziStimme::FREUDE : FlitziStimme::NEIN);
    FlitziWeb::sage(ja ? "Das Orakel sagt: Ja!" : "Das Orakel sagt: Nein.");
  }

  oled.clearBuffer();
  FlitziGesicht::zeichne(oled, millis());
  int tr = FlitziGesicht::treffer();              // übt er Schlagzeug, hört man jeden Schlag
  if (tr) FlitziStimme::trommel(tr == 3 ? FlitziStimme::BECKEN : (tr == 1 ? FlitziStimme::TROMMEL_TIEF : FlitziStimme::TROMMEL_HOCH));
  if (millis() < antwortBis) { oled.setFont(u8g2_font_helvB14_tf); oled.drawUTF8(70, 40, antwort); }
  else {
    oled.setFont(u8g2_font_6x12_tf);
    if (naechste) oled.drawUTF8(70, 36, "Hmmm ...");
    else { oled.drawUTF8(70, 28, "Frag mich"); oled.drawUTF8(70, 44, "etwas!"); }
  }
  oled.sendBuffer();
  delay(5);
}
