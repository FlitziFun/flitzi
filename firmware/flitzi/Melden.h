// Wenn jemand etwas von Flitzi will: „Flitzi suchen“, „Wo bist du?“ und die Frage nach dem Druck auf den Startknopf.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// „Wo bist du?“ vom Empfangs-Flitzi. Unterwegs würde der Lärm erschrecken, und wer nicht gefunden werden will, bleibt still.
void suchrufe(bool test) {
  const bool darf = !test && !unterwegs && !start.zaehlt && womit != REITEN && !FlitziWeb::wartetAufKnopf() && (inDerKlasse() || FlitziFreunde::findbar());
  switch (FlitziSuchruf::lauf(millis(), darf, FlitziWeb::gesucht())) {
    case FlitziSuchruf::AN: FlitziWeb::rufen(); break;
    case FlitziSuchruf::AUS: FlitziWeb::gefunden(); break;
    default: break;
  }
}

// „Flitzi suchen“ auf der Handy-Seite: Er ruft und brummt eine Minute lang, auch wenn er abgeschlossen ist und schläft.
// Über Funk vom Empfangs-Flitzi geht es auch, dann kürzer. Schluss ist mit „Gefunden!“ am Handy oder mit dem Startknopf. Der Vibrationsmotor ist ein Extra: über einen
// Transistor an D9, nie direkt an den Pin. Ohne Motor piept er nur.
const int MOTOR = D9;
void finden(bool zu) {
  static bool laeuft = false, vorher = true, vonHand = false;
  static unsigned long seit = 0, ruf = 0;
  bool knopf = digitalRead(0) == LOW || digitalRead(D3) == LOW;
  if (laeuft && knopf && !vorher) vonHand = true;
  if (zu && knopf && !vorher) FlitziWeb::gefunden();   // aufgeschlossen kümmert sich loop() um den Knopf
  vorher = knopf;
  if (FlitziWeb::gesucht() && !laeuft) { laeuft = true; vonHand = false; seit = millis(); ruf = seit - 1500; }
  if (laeuft && millis() - seit > (FlitziSuchruf::perFunk() ? FlitziSuchruf::LAENGE : 60000)) FlitziWeb::gefunden();
  if (!FlitziWeb::gesucht()) {
    if (laeuft) {
      laeuft = false;
      digitalWrite(MOTOR, LOW); FlitziStimme::lautstaerke(tonJetzt()); FlitziStimme::sage(FlitziStimme::JA);
      FlitziSuchruf::vorbei(millis(), vonHand);
    }
    return;
  }
  FlitziStimme::lautstaerke(TONSTUFEN[3]);          // auch wenn der Ton aus ist
  if (zu) {                                         // geweckt: Bild an, danach schläft er von selbst weiter
    schlafAb = millis() + 3000;
    if (displayAus) { oled.setPowerSave(0); displayAus = false; }
  }
  if (millis() - ruf >= 1500) { ruf = millis(); FlitziStimme::sage(FlitziStimme::HIER); FlitziGesicht::zeige(FlitziGesicht::LACHEN, 1600); }
  digitalWrite(MOTOR, millis() - ruf < 800 ? HIGH : LOW);
}

// Jemand will am Handy löschen oder neue Firmware aufspielen. Das gilt erst nach einem Druck auf den Startknopf, denn
// das WLAN-Passwort kennt jeder. Flitzi piept und brummt dazu, damit man es auch mit dunklem Display merkt.
void knopfFrage(bool zu) {
  static bool laeuft = false, vorher = true;
  static unsigned long ruf = 0;
  bool knopf = digitalRead(0) == LOW || digitalRead(D3) == LOW;
  if (zu && knopf && !vorher && FlitziWeb::wartetAufKnopf()) FlitziWeb::knopfGedrueckt();   // aufgeschlossen kümmert sich loop() um den Knopf
  vorher = knopf;
  if (!FlitziWeb::wartetAufKnopf()) {
    if (laeuft) { laeuft = false; digitalWrite(MOTOR, LOW); FlitziStimme::lautstaerke(tonJetzt()); }
    return;
  }
  if (!laeuft) { laeuft = true; ruf = millis() - 1500; }
  FlitziStimme::lautstaerke(TONSTUFEN[3]);          // auch wenn der Ton aus ist
  if (zu) {                                         // geweckt: Bild an, danach schläft er von selbst weiter
    schlafAb = millis() + 3000;
    if (displayAus) { oled.setPowerSave(0); displayAus = false; }
  }
  if (millis() - ruf >= 1500) { ruf = millis(); FlitziStimme::sage(FlitziStimme::FRAGE); }
  digitalWrite(MOTOR, millis() - ruf < 300 ? HIGH : LOW);
}

// Das Startzeichen mit der Frage vom Handy, über allem anderen. false: Gerade fragt niemand.
bool knopfBild() {
  const char* frage = FlitziWeb::wartetAufKnopf();
  if (!frage) return false;
  oled.clearBuffer();
  FlitziZeichen::gross(oled, FlitziZeichen::START, frage);
  return true;
}
