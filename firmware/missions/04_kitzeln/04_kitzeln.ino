// Mission 4: Der Startknopf. Einmal drücken kitzelt Flitzi, zu oft macht ihn sauer.
#include <FlitziWeb.h>       // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <FlitziGesicht.h>
#include <U8g2lib.h>
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
int gekitzelt = 0, hintereinander = 0;
unsigned long letztesMal = 0, sauerBis = 0;

// true genau einmal pro Druck, Startknopf (D3) oder BOOT
bool klick() {
  static bool vorher = false;
  static unsigned long zuletzt = 0;
  bool jetzt = digitalRead(D3) == LOW || digitalRead(0) == LOW;
  bool neu = jetzt && !vorher && millis() - zuletzt > 60;   // 60 ms: der Kontakt prellt
  if (jetzt != vorher) zuletzt = millis();
  vorher = jetzt;
  return neu;
}

void setup() {
  FlitziWeb::start(4, "Flitzi ist kitzelig");   // immer als Erstes, sonst fehlt das Zahnrad
  oled.setBusClock(400000);
  oled.begin();
  pinMode(0, INPUT_PULLUP);
  pinMode(D3, INPUT_PULLUP);                    // Startknopf: ein Kontakt an D3, der andere an GND
  FlitziWeb::qrCode(oled, D3);                 // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
}

void loop() {
  if (klick()) {
    hintereinander = millis() - letztesMal < 1500 ? hintereinander + 1 : 1;
    letztesMal = millis();
    gekitzelt++;
    if (hintereinander >= 5) {                  // fünfmal schnell hintereinander: jetzt reicht's!
      FlitziGesicht::zeige(FlitziGesicht::SAUER, 4000);
      sauerBis = millis() + 4000;
      FlitziWeb::sage("Hey! Das ist zu viel!");
    } else if (millis() > sauerBis) FlitziGesicht::zeige(FlitziGesicht::LACHEN, 1500);
    FlitziWeb::wert("Gekitzelt", String(gekitzelt));
  }

  oled.clearBuffer();
  FlitziGesicht::zeichne(oled, millis());
  oled.setFont(u8g2_font_6x12_tf);
  if (millis() < sauerBis) { oled.drawUTF8(68, 28, "Hör auf!"); oled.drawUTF8(68, 44, "Grrr!"); }
  else if (letztesMal && millis() - letztesMal < 1500) oled.drawUTF8(68, 36, "Hihihi!");
  else { oled.drawUTF8(68, 28, "Gekitzelt"); oled.setCursor(68, 46); oled.print(gekitzelt); oled.print("-mal"); }
  oled.sendBuffer();
  delay(5);
}
