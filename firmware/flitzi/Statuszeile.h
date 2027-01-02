// Kleine Anzeigen, die überall gleich sind: GPS und WLAN oben rechts, der Name beim Schlafen, die Satelliten fürs Handy.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Beim Einschalten steht kurz da, welche Software läuft.
void startname() {
  oled.clearBuffer();
  FlitziStartname::zeichne(oled, millis(), "Flitzi Box OS");
  oled.sendBuffer();
  delay(1500);
}

// Schläft er bei einem Spiel, liegt sein Gesicht neben dem Namen des Spiels.
void schlafbild() {
  auto zeile = [](int y, const char* t) { oled.drawStr(97 - oled.getStrWidth(t) / 2, y, t); };
  oled.setFont(u8g2_font_helvB08_tr);
  zeile(30, AKTIVITAET[womit]);
  oled.setFont(u8g2_font_5x7_tr);
  zeile(46, "Knopf!");
}

int empfangsBalken() {                              // 0 bis 4
  int stark = FlitziEmpfang::stark(millis());
  return stark >= 8 ? 4 : stark >= 6 ? 3 : stark >= 4 ? 2 : FlitziEmpfang::gehoert(millis()) > 0;
}
// Nach dem Speichern: Die Fahrt geht erst nach flitzi.fun, wenn kein Handy mehr in Flitzis WLAN ist. Das sagt er fünf Sekunden lang.
bool bittetUmsHandy() {
  if (!handyBitteAb || start.offen()) return false;
  if (millis() - handyBitteAb > 8000) { handyBitteAb = 0; return false; }
  return FlitziNetz::handyHaeltAuf();
}
void statusZeile() {                                // immer oben rechts, auf allen Bildern
  FlitziZeichen::status(oled, FlitziOben::X + millis() / 60000 % 2, 0, empfangsBalken(), FlitziSinne::ortBekannt(gps), FlitziNetz::zeichen(), millis());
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
