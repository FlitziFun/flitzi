// Mission 2: Flitzi lernt deinen Namen. Am Handy eintippen, auf dem Display steht er dann.
#include <FlitziWeb.h>   // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
#include <U8g2lib.h>
#include <Wire.h>
#include <Preferences.h>   // Flitzis Gedächtnis, bleibt auch ohne Strom
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Preferences speicher;
String name;
const char* GRUSS[] = { "Hallo", "Guten Morgen", "Servus", "Ahoi", "Moin" };
int gruss = 0;
bool vorher = false;

void setup() {
  FlitziWeb::start(2, "Flitzi lernt deinen Namen");   // immer als Erstes, sonst fehlt das Zahnrad
  oled.begin();
  pinMode(0, INPUT_PULLUP);                           // BOOT-Knopf
  pinMode(D3, INPUT_PULLUP);                          // Startknopf: ein Kontakt an D3, der andere an GND
  speicher.begin("flitzi", false);
  name = speicher.getString("name", "Erfinder");
  Wire.beginTransmission(0x3C);                       // Ist da ein Display?
  if (Wire.endTransmission() != 0) FlitziWeb::sage("Ich finde mein Display nicht. Sitzen alle vier Kabel richtig?");
  FlitziWeb::eingabe("Wie heißt du?", name);          // Textfeld auf Flitzis Startseite
  FlitziWeb::qrCode(oled, D3);                        // Handy-Kamera drauf: WLAN und Startseite (Knopf überspringt)
}

void loop() {
  if (FlitziWeb::neueEingabe() && FlitziWeb::eingegeben().length() > 0) {
    name = FlitziWeb::eingegeben();
    speicher.putString("name", name);                 // merken, auch für die nächsten Missionen
    FlitziWeb::sage("Hallo " + name + "! Den Namen merke ich mir.");
  }
  bool knopf = digitalRead(D3) == LOW || digitalRead(0) == LOW;
  if (knopf && !vorher) gruss = (gruss + 1) % 5;      // jeder Druck: ein neuer Gruß
  vorher = knopf;

  oled.clearBuffer();
  oled.setFont(u8g2_font_helvR12_tf);
  oled.drawUTF8((128 - oled.getUTF8Width(GRUSS[gruss])) / 2, 22, GRUSS[gruss]);
  oled.setFont(u8g2_font_helvB18_tf);                 // groß, und wenn es nicht passt, kleiner
  if (oled.getUTF8Width(name.c_str()) > 126) oled.setFont(u8g2_font_helvB12_tf);
  if (oled.getUTF8Width(name.c_str()) > 126) oled.setFont(u8g2_font_helvB08_tf);
  int breite = oled.getUTF8Width(name.c_str());
  int huepf = (millis() / 250) % 4 == 0 ? 2 : 0;      // der Name hüpft ein bisschen
  oled.drawUTF8(breite < 128 ? (128 - breite) / 2 : 0, 52 - huepf, name.c_str());
  oled.sendBuffer();
  delay(30);
}
