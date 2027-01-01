// Wenn wenig los ist: plaudern, Uhr und Wetter zeigen, einschlafen, Display dunkler und aus.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Wenn sich Flitzis Gesicht ändert, sagt er etwas dazu.
void reden() {
  static FlitziGesicht::Stimmung vorher = FlitziGesicht::BEREIT;
  static unsigned long plauderZeit = 8000;
  FlitziGesicht::Stimmung jetzt = FlitziGesicht::stimmung();
  if (jetzt != vorher) {
    switch (jetzt) {
      case FlitziGesicht::SPRUNG:      FlitziStimme::sage(v < 5 ? FlitziStimme::SCHRECK : FlitziStimme::WUIII); break;
      case FlitziGesicht::BREMSEN:     FlitziStimme::sage(FlitziStimme::BRUMMEL); break;
      case FlitziGesicht::SCHWINDELIG: FlitziStimme::sage(FlitziStimme::SCHWINDEL); break;
      case FlitziGesicht::MUEDE:       FlitziStimme::sage(FlitziStimme::MUEDE); break;
      case FlitziGesicht::AUFWACHEN:   FlitziStimme::sage(FlitziStimme::AUFWACHEN); break;
      case FlitziGesicht::SCHNELL:     FlitziStimme::sage(FlitziStimme::FREUDE); break;
      default: break;
    }
    vorher = jetzt; plauderZeit = millis() + 8000;
  }
  // Steht Flitzi herum, plappert er ab und zu vor sich hin.
  if (jetzt == FlitziGesicht::BEREIT && (long)(millis() - plauderZeit) > 0 && !FlitziStimme::spricht()) {
    plauderZeit = millis() + random(8000, 20000);
    FlitziStimme::sage(random(3) ? FlitziStimme::PLAPPERN : FlitziStimme::FRAGE);
  }
}

// Standby: Schläft Flitzi, ist das Display dunkler, und er schnarcht ab und zu. Nach einer halben Stunde geht es aus.
// Das gilt überall, nur beim Metronom und in einer laufenden Runde bleibt er wach.
// Sobald ihn jemand bewegt oder der Startknopf drückt, ist es wieder hell.
bool spieltGerade() { return womit == METRONOM || (womit == BLITZER && FlitziBlitzer::wach(millis())) || FlitziEi::gross() || spielLaeuft() || FlitziKartoffel::laeuft() || FlitziQuizSpiel::laeuft() || (womit == SCHATZ && FlitziSchatz::misst()); }

// Startbild: Liegt er eine Minute still und nichts läuft, kommen Uhrzeit, Datum und Wetter. Zehn Minuten später schläft er ein.
// Zurück geht es nur mit einem Knopf oder am Handy. Bewegen allein ändert nichts, weckt ihn aber aus dem Schlaf zurück zum Startbild.
// Weiß er die Uhrzeit nicht, schläft er wie früher schon nach einer Minute.
void startbildPruefen() {
  static unsigned long uhrAb = 0;
  uint32_t ms, z = FlitziNetz::zeit(ms);
  if (z) uhr.stelle(z, ms);
  if (millis() - uhrAb > 10000) {
    uhrAb = millis();
    if (gps.time.age() < 1500 && (z = gpsZeit())) { uhr.stelle(z, millis()); if (uhr.geht()) FlitziNetz::zeitBekannt(); }
    if (FlitziSinne::ortBekannt(gps)) FlitziNetz::ort(gps.location.lat(), gps.location.lng());
  }
  bool darf = !inDerKlasse() && uhr.geht() && !unterwegs && !start.offen() && !start.zaehlt && (!waehltAb || stoppDa) && !frageAb && !heuteAb && !spieltGerade() && !testLaeuft()
      && !(womit == SCHATZ && FlitziSchatz::versteckt()) && !FlitziWeb::gesucht() && !FlitziNetz::wartet();
  bool schlaeft = FlitziGesicht::schlaeftSeit();
  if (!darf || schlaeft) losSeit = millis();        // danach erst wieder eine Minute die Aktivität zeigen
  if (!schlaeft) FlitziGesicht::schlafNach(darf ? 660000 : 60000);
  if (!darf) startbild = false;
  else if (!schlaeft && FlitziGesicht::liegtStill() > 60000 && millis() - losSeit > 60000) startbild = true;
}
bool startbildZu() {                                // der erste Druck holt nur zurück, sonst tut er nichts
  bool war = startbild;
  startbild = false; losSeit = millis();
  return war;
}
bool uhrZuSehen() { return startbild && !FlitziGesicht::schlaeftSeit(); }

void standby() {
  if (start.zaehlt || (waehltAb && !stoppDa) || spieltGerade()) FlitziGesicht::wachbleiben();
  int laut = FlitziGesicht::schlaflaut();
  if (laut == 1) FlitziStimme::sage(FlitziStimme::SCHNARCHEN);
  if (laut == 2 && (womit == SCHATZ || ohneFahrt())) FlitziStimme::sage(FlitziStimme::AUFWACHEN);   // sonst macht das reden()
  static int hell = 111;                            // die normale Helligkeit
  unsigned long seit = FlitziGesicht::schlaeftSeit();
  int soll = seit ? 25 : uhrZuSehen() ? 70 : 111;
  if (soll != hell) oled.setContrast(hell = soll);
  bool aus = seit > 1800000;
  if (aus != displayAus) { displayAus = aus; oled.setPowerSave(aus); }
}
