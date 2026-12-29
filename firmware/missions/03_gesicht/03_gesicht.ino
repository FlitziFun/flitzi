// Mission 3: Flitzi bekommt ein Gesicht. Startknopf drücken: Er zeigt ein Gefühl, und ihr ratet.
#include <FlitziWeb.h>       // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <FlitziGesicht.h>   // Flitzi lebt: atmet, blinzelt, winkt, tanzt
#include <U8g2lib.h>
#include <Preferences.h>
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Preferences speicher;
String name;
bool vorher = false;

struct Gefuehl { FlitziGesicht::Stimmung gesicht; const char* wort; };
const Gefuehl GEFUEHL[] = {
  { FlitziGesicht::LACHEN, "fröhlich" }, { FlitziGesicht::SAUER, "sauer" }, { FlitziGesicht::TRAURIG, "traurig" },
  { FlitziGesicht::MUEDE, "müde" }, { FlitziGesicht::SCHWINDELIG, "schwindelig" }, { FlitziGesicht::REKORD, "stolz" },
};
int dran = 0;
unsigned long geraten = 0;   // wann das Rätsel begann, 0 = gerade keins

void setup() {
  FlitziWeb::start(3, "Flitzi bekommt ein Gesicht");   // immer als Erstes, sonst fehlt das Zahnrad
  oled.setBusClock(400000);                            // schneller zum Display: flüssige Animation
  oled.begin();
  pinMode(0, INPUT_PULLUP);                            // BOOT-Knopf
  pinMode(D3, INPUT_PULLUP);                           // Startknopf
  speicher.begin("flitzi", true);
  name = speicher.getString("name", "Erfinder");       // aus Mission 2
  FlitziWeb::qrCode(oled, D3);                         // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
}

void zeile(int y, const char* text) { oled.drawUTF8(68, y, text); }

void loop() {
  bool knopf = digitalRead(D3) == LOW || digitalRead(0) == LOW;
  if (knopf && !vorher) {
    dran = (dran + random(1, 6)) % 6;                  // nie zweimal das gleiche hintereinander
    FlitziGesicht::zeige(GEFUEHL[dran].gesicht, 8000);
    geraten = millis();
  }
  vorher = knopf;

  oled.clearBuffer();
  FlitziGesicht::zeichne(oled, millis());
  oled.setFont(u8g2_font_6x12_tf);
  unsigned long seit = millis() - geraten;
  if (geraten && seit < 5000) { zeile(20, "Wie geht"); zeile(34, "es mir?"); oled.setCursor(68, 54); oled.print(5 - seit / 1000); }
  else if (geraten && seit < 8000) {
    zeile(26, "Ich bin"); oled.setFont(u8g2_font_5x8_tf); zeile(42, GEFUEHL[dran].wort);
  } else {
    if (geraten) { FlitziWeb::sage(String("Ich war ") + GEFUEHL[dran].wort + "."); geraten = 0; }
    zeile(26, "Hallo"); oled.setFont(u8g2_font_5x8_tf); zeile(42, name.c_str());
  }
  oled.sendBuffer();
  delay(5);
}
