// Der Stoppknopf: abschließen, ausschalten, neu starten, Fahrt beenden. Dazu der Halteknopf, der auch für den Startknopf gilt.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Ein Knopf, den man eine Weile hält. Es zählt erst beim Loslassen und nur bis 10 Sekunden: Ist der Knopf
// nass oder verkehrt angeschlossen und klemmt dauernd auf „gedrückt“, passiert nichts.
struct Halteknopf {
  unsigned long seit = 0;                           // 0: nicht gedrückt
  bool scharf = false, gemeldet = false;            // scharf: war seit dem Einschalten schon einmal offen
  bool gehalten(bool zu, unsigned long ms) {        // einmal true, sobald lang genug gehalten
    if (zu && scharf && !seit) { seit = millis(); gemeldet = false; }
    if (!zu || !seit || gemeldet || millis() - seit < ms) return false;
    return gemeldet = true;
  }
  bool losgelassen(bool zu, unsigned long ms) {     // einmal true beim Loslassen
    if (zu) return false;
    unsigned long dauer = seit ? millis() - seit : 0;
    scharf = true; seit = 0;
    return dauer >= ms && dauer < 10000;
  }
};

// Liefert true, solange Flitzi abgeschlossen ist. Dann schläft er: Bild aus, Ton aus, Startknopf ohne
// Wirkung, Löschen gesperrt. Die Startseite im WLAN bleibt an, Fahrten herunterladen geht also.
// Nach dem Einstecken der Powerbank ist er immer offen.
bool schloss() {
  static Halteknopf knopf;
  FlitziAus::neustart(oled, [] { rekordPruefen(); fahrtEnde(); });
  if (FlitziAus::beide() || (womit == DUELL && FlitziDuell::laeuft()) || (womit == HOPP && FlitziHopp::laeuft())) { knopf = Halteknopf(); return abgeschlossen; }   // beim Duell gehört der Stoppknopf einem Kind, bei „Hopp, Flitzi!“ dem Ducken
  bool zu = digitalRead(D8) == LOW;
  const bool lag = knopf.seit;
  if (knopf.gehalten(zu, 2000)) FlitziStimme::sage(FlitziStimme::JA);   // lang genug, loslassen
  if (!lag && knopf.seit && womit == FORSCHEN && !abgeschlossen && !waehltAb && !startbild && !FlitziGesicht::schlaeftSeit() && !FlitziWeb::gesucht()) FlitziForschen::stoppGedrueckt(millis());
  if (zu && knopf.gemeldet && millis() - knopf.seit >= FlitziAus::HALTEN && millis() - knopf.seit < FlitziAus::KLEMMT) {
    FlitziAus::ausschalten(oled, knopf.seit, [] { rekordPruefen(); fahrtEnde(); });
    knopf = Halteknopf();                           // er klemmt: erst wieder zählen, wenn er offen war
    if (displayAus) oled.setPowerSave(1);
    return abgeschlossen;
  }
  unsigned long dauer = !zu && knopf.seit ? millis() - knopf.seit : 0;
  if (dauer > 60 && !stoppDa) { stoppDa = true; speicher.putBool("stoppDa", true); }
  if (dauer > 60 && dauer < 2000 && !abgeschlossen) {   // kurz: Fahrt zu Ende, sonst zur Auswahl
    bool schlief = FlitziGesicht::wecken() | startbildZu();
    if (start.offen() && frageAb) { rekordPruefen(); fahrtEnde(); FlitziStimme::sage(FlitziStimme::FREUDE); }
    else if (start.offen()) { frageAb = millis() | 1; frageKlingel = false; start.zaehlt = 0; FlitziStimme::sage(FlitziStimme::FRAGE); }   // erst fragen, der zweite Druck zählt
    else if (start.ende() == FlitziStart::ABBRUCH) FlitziWeb::sage("Dann eben nicht.");
    else if (waehltAb) { if (!schlief) auswahlWeiter(); }
    else if (womit == FORSCHEN) { if (!schlief && !FlitziWeb::gesucht()) FlitziForschen::stoppknopf(millis()); }
    else if (!schlief && !FlitziWeb::gesucht()) auswahlAuf(true);   // schlief er, weckt ihn der erste Druck nur
  }
  if (knopf.losgelassen(zu, 2000)) {
    abgeschlossen = !abgeschlossen; waehltAb = 0;
    if (abgeschlossen) {
      rekordPruefen(); fahrtEnde(); abzeichenSagen();
      top = 0; buckel = 0; schlafAb = millis() + 3000;
      FlitziGesicht::zeige(FlitziGesicht::SCHLAEFT, 5000);
      FlitziStimme::sage(FlitziStimme::MUEDE);
      FlitziWeb::sage("Abgeschlossen. Gute Nacht, " + name + "!");
    } else {
      start.erinnert = false;
      if (displayAus) { oled.setPowerSave(0); displayAus = false; }
      FlitziGesicht::zeige(FlitziGesicht::AUFWACHEN, 2600);
      FlitziStimme::sage(FlitziStimme::AUFWACHEN);
      FlitziWeb::sage("Guten Morgen, " + name + "!");
    }
  }
  if (frageAb && (long)(millis() - frageAb) > (long)FRAGE) frageAb = 0;   // mit Vorzeichen: frageAb kann eine Millisekunde voraus sein
  if (!abgeschlossen) return false;
  int nr; uint32_t zeit;
  if (FlitziWeb::wegGewuenscht(nr, zeit)) FlitziWeb::wegFertig("Flitzi ist abgeschlossen. Erst den Stoppknopf 2 Sekunden halten.");
  if (FlitziWeb::rekordeGewuenscht() | FlitziWeb::loeschenGewuenscht()) FlitziWeb::sage("Abgeschlossen: Erst den Stoppknopf halten, dann löschen.");
  if ((long)(millis() - schlafAb) > 0 && !displayAus) { oled.setPowerSave(1); displayAus = true; }
  return true;
}
