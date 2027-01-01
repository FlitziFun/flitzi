// Alle Spiele und das Wetter: Töne, Sätze, Punkte, Knöpfe und Bilder. Die Regeln stehen in den Bibliotheken.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Heiße Kartoffel: der Startknopf startet jede Runde. Abschließen oder „Flitzi suchen“ bricht sie ab.
void kartoffel(bool zu) {
  static unsigned long brummBis = 0;
  if (zu || waehltAb || FlitziWeb::gesucht()) FlitziKartoffel::bereit();
  int p = FlitziKartoffel::takt(millis());
  if (p == 1) FlitziStimme::trommel(FlitziStimme::TROMMEL_HOCH);
  if (p == 2) { FlitziStimme::sage(FlitziStimme::SCHRECK); brummBis = millis() + 1200; digitalWrite(MOTOR, HIGH); }
  if (brummBis && (long)(millis() - brummBis) >= 0) { brummBis = 0; if (!FlitziWeb::gesucht()) digitalWrite(MOTOR, LOW); }
}

// Blitzer: erster Druck am Start, zweiter im Ziel
void blitzer() {
  String text = String(FlitziBlitzer::strecke()) + " m in ";
  FlitziBlitzer::Ereignis e = FlitziBlitzer::knopf(millis());
  text += String(FlitziBlitzer::sekunden(), 1) + " Sekunden: " + String(FlitziBlitzer::tempo(), 0) + " km/h";
  text.replace(".", ",");
  if (e == FlitziBlitzer::GEMESSEN || e == FlitziBlitzer::REKORD) Messwerte::geblitzt();
  switch (e) {
    case FlitziBlitzer::LOS: FlitziStimme::sage(FlitziStimme::JA); break;
    case FlitziBlitzer::GEMESSEN: FlitziStimme::sage(FlitziStimme::FREUDE); FlitziWeb::sage(text + "!"); break;
    case FlitziBlitzer::REKORD: FlitziBlitzer::merken(); FlitziStimme::sage(FlitziStimme::REKORD); FlitziWeb::sage(text + ". Neuer Rekord!"); break;
    case FlitziBlitzer::UNSINN: FlitziStimme::sage(FlitziStimme::NEIN); FlitziWeb::sage("Das war zu schnell gedrückt. Noch einmal!"); break;
    default: break;
  }
}

// Die acht Spiele: Töne und Sätze zu dem, was gerade passiert. Auswahl, Abschließen oder „Flitzi suchen“ bricht ab.
void spielTon(FlitziStimme::Laut laut, FlitziGesicht::Stimmung miene, const String& satz) {
  FlitziGesicht::zeige(miene, 3000);
  FlitziStimme::sage(laut);
  if (satz.length()) FlitziWeb::sage(satz);
}
void kruemeljagd() {
  FlitziKlavier::laut(tonJetzt() * 1.2f);           // Musik und Stimme zusammen, beide so laut wie am Handy eingestellt
  auto musik = [] { const bool licht = FlitziKruemel::lampe(millis());
    FlitziKlavier::band(licht ? FlitziKruemel::TAKT_LICHT : FlitziKruemel::TAKT_SCHLEICHT);
    FlitziKlavier::spiele(licht ? FlitziKruemel::LICHT : FlitziKruemel::SCHLEICHT, licht ? 150 : 116); };
  switch (FlitziKruemel::weiter(millis())) {
    case FlitziKruemel::ZAEHLT: FlitziStimme::trommel(FlitziStimme::TROMMEL_HOCH); break;
    case FlitziKruemel::LOS: FlitziStimme::sage(FlitziStimme::JA); musik(); break;
    case FlitziKruemel::KRUEMEL: FlitziStimme::trommel(FlitziStimme::KNUSPER); break;
    case FlitziKruemel::LAMPE: FlitziStimme::sage(FlitziStimme::FREUDE); musik(); break;
    case FlitziKruemel::LAMPE_AUS: musik(); break;
    case FlitziKruemel::VERSCHEUCHT: FlitziStimme::sage(FlitziStimme::KICHERN); break;
    case FlitziKruemel::ERWISCHT: FlitziKlavier::stopp(); FlitziStimme::sage(FlitziStimme::SCHRECK); break;
    case FlitziKruemel::VERLOREN: spielTon(FlitziStimme::TRAURIG, FlitziGesicht::TRAURIG, "Die Gespenster haben mich erwischt. Noch " + String(FlitziKruemel::krumen()) + (FlitziKruemel::krumen() == 1 ? " Krümel war übrig." : " Krümel waren übrig.")); break;
    case FlitziKruemel::GESCHAFFT:
      FlitziKlavier::stopp();
      if (FlitziKruemel::stufe() > speicher.getUChar("kruemel", 0)) { speicher.putUChar("kruemel", FlitziKruemel::stufe()); spielWert(); }
      spielTon(FlitziStimme::REKORD, FlitziGesicht::LACHEN, "Krümeljagd Stufe " + String(FlitziKruemel::stufe()) + " geschafft!"); break;
    default: if (FlitziKruemel::stand() == FlitziKruemel::JAGD && !FlitziKlavier::spielt()) musik();   // Lied zu Ende, oder nach dem Schreck geht es weiter
  }
}
void pistenflitzer() {
  switch (FlitziPiste::weiter(millis())) {
    case FlitziPiste::ZAEHLT: FlitziStimme::trommel(FlitziStimme::TROMMEL_HOCH); break;
    case FlitziPiste::LOS: FlitziStimme::sage(FlitziStimme::JA); break;
    case FlitziPiste::HUI: FlitziStimme::sage(FlitziStimme::WUIII); break;
    case FlitziPiste::GELANDET: FlitziStimme::trommel(FlitziStimme::TROMMEL_TIEF); break;
    case FlitziPiste::RUMMS: FlitziStimme::trommel(FlitziStimme::BECKEN); FlitziStimme::sage(FlitziStimme::SCHRECK); break;
    case FlitziPiste::VORBEI: {
      const bool rekord = FlitziPiste::neuerRekord();
      if (rekord) { speicher.putUInt("piste", FlitziPiste::rekord()); spielWert(); }
      spielTon(rekord ? FlitziStimme::REKORD : FlitziStimme::FREUDE, FlitziGesicht::LACHEN, "Pistenflitzer: " + String(FlitziPiste::meter()) + (rekord ? " Meter, neuer Rekord!" : " Meter geschafft!")); break;
    }
    default: break;
  }
}
void hoppFlitzi() {
  FlitziKlavier::laut(tonJetzt() * 1.2f);           // wie bei der Krümeljagd
  auto musik = [] { FlitziKlavier::band(FlitziHopp::TAKT); FlitziKlavier::spiele(FlitziHopp::LAUF, FlitziHopp::TEMPO); };
  auto merke = [] { if (FlitziHopp::neuerRekord()) { speicher.putUInt("hopp", FlitziHopp::rekord()); spielWert(); } };
  FlitziHopp::zweiKnoepfe(stoppDa);
  FlitziHopp::knoepfe(digitalRead(0) == LOW || digitalRead(D3) == LOW, digitalRead(D8) == LOW, millis());   // direkt gelesen: Hüpfen und Ducken geht auch zugleich, sonst zählte dann keiner der Knöpfe
  switch (FlitziHopp::weiter(millis())) {
    case FlitziHopp::LOS: FlitziStimme::sage(FlitziStimme::JA); musik(); break;
    case FlitziHopp::HUEPFT: FlitziStimme::sage(FlitziStimme::HOPP); break;
    case FlitziHopp::DUCKT: FlitziStimme::sage(FlitziStimme::DUCKEN); break;
    case FlitziHopp::HUNDERT: FlitziStimme::sage(FlitziStimme::FREUDE); break;
    case FlitziHopp::REKORD: FlitziStimme::sage(FlitziStimme::WUIII); break;
    case FlitziHopp::BUMM: FlitziKlavier::stopp(); FlitziStimme::trommel(FlitziStimme::TROMMEL_TIEF); FlitziStimme::sage(FlitziStimme::BUMS); break;
    case FlitziHopp::PLATSCH: FlitziKlavier::stopp(); FlitziStimme::trommel(FlitziStimme::BECKEN); FlitziStimme::sage(FlitziStimme::KICHERN); break;
    case FlitziHopp::ZEIGT: {
      merke();
      const String satz = "Hopp, Flitzi! " + String(FlitziHopp::meter()) + " Meter";
      if (FlitziHopp::neuerRekord()) spielTon(FlitziStimme::REKORD, FlitziGesicht::LACHEN, satz + ", neuer Rekord!"); else FlitziWeb::sage(satz + " geschafft!");
      break;
    }
    case FlitziHopp::AUFGEHOERT: merke(); FlitziKlavier::stopp(); FlitziStimme::sage(FlitziStimme::JA); break;
    default: if (FlitziHopp::stand() == FlitziHopp::LAEUFT && !FlitziKlavier::spielt()) musik();   // Lied zu Ende
  }
}
void spiel(bool zu) {
  FlitziStimme::verleihe((womit == KRUEMEL && FlitziKruemel::laeuft()) || (womit == HOPP && FlitziHopp::laeuft()));   // da spielt Musik, und Flitzi knuspert oder hüpft dazu
  if (womit != KRUEMEL && womit != PISTE && womit != HOPP && (womit < TANZ || womit >= WETTER)) return;
  bool weg = zu || waehltAb || FlitziWeb::gesucht();
  if (weg) {
    if (FlitziTanz::laeuft() || FlitziKruemel::laeuft() || FlitziHopp::laeuft()) FlitziKlavier::stopp();
    FlitziTanz::stopp(); FlitziDuell::stopp(); FlitziSagt::stopp(); FlitziEcken::stopp(); FlitziKugel::stopp(); FlitziKruemel::stopp(); FlitziPiste::stopp(); FlitziHopp::stopp();
    return;
  }
  const auto TIEF = FlitziStimme::TROMMEL_TIEF, HOCH = FlitziStimme::TROMMEL_HOCH;
  static char noten[1200];
  if (womit == TANZ) {
    static bool spielt = false; static unsigned long seit = 0;
    auto lied = [&] { int tempo = 100; const FlitziTanz::Lied& neu = FlitziTanz::lied();
      if (!neu.tempo) FlitziMelodie::melodie(neu.noten, noten, sizeof noten, tempo);
      FlitziKlavier::band(neu.takt, neu.tempo ? 1 : 4); FlitziKlavier::spiele(neu.tempo ? neu.noten : noten, neu.tempo ? neu.tempo : tempo); spielt = true; seit = millis(); };
    switch (FlitziTanz::weiter(millis())) {
      case FlitziTanz::MUSIK: lied(); break;
      case FlitziTanz::STILLE: spielt = false; FlitziKlavier::stopp(); break;
      case FlitziTanz::GESCHAFFT: spielTon(FlitziStimme::JA, FlitziGesicht::LACHEN, ""); break;
      case FlitziTanz::ERWISCHT: spielTon(FlitziStimme::KICHERN, FlitziGesicht::LACHEN, "Gewackelt! Ihr habt " + String(FlitziTanz::punkte()) + (FlitziTanz::punkte() == 1 ? " Punkt." : " Punkte.")); break;
      default: if (spielt && FlitziTanz::stand() == FlitziTanz::TANZEN && !FlitziKlavier::spielt() && millis() - seit > 1000) { FlitziTanz::naechstes(); lied(); }   // Lied zu Ende
    }
    if (FlitziTanz::stand() == FlitziTanz::TANZEN) FlitziKlavier::schwung(FlitziTanz::schwung(millis()));   // wer stehen bleibt, lässt die Musik einschlafen
  } else if (womit == DUELL) {
    switch (FlitziDuell::weiter(millis(), digitalRead(D8) == LOW, digitalRead(D3) == LOW)) {
      case FlitziDuell::PIEP: FlitziStimme::sage(FlitziStimme::PIEP); break;
      case FlitziDuell::TREFFER: spielTon(FlitziStimme::JA, FlitziGesicht::LACHEN, ""); break;
      case FlitziDuell::ZU_FRUEH: FlitziStimme::sage(FlitziStimme::NEIN); break;
      case FlitziDuell::GLEICH: FlitziStimme::sage(FlitziStimme::FRAGE); break;
      case FlitziDuell::GEWONNEN: spielTon(FlitziStimme::REKORD, FlitziGesicht::LACHEN, "Das Duell ist entschieden!"); break;
      default: break;
    }
  } else if (womit == SAGT) {
    switch (FlitziSagt::weiter(millis())) {
      case FlitziSagt::ZAEHLT: FlitziStimme::trommel(HOCH); break;
      case FlitziSagt::ZEIGT: case FlitziSagt::RICHTIG: FlitziStimme::trommel(TIEF); break;
      case FlitziSagt::IHR: FlitziStimme::sage(FlitziStimme::PIEP); break;
      case FlitziSagt::RUNDE: spielTon(FlitziStimme::JA, FlitziGesicht::LACHEN, ""); break;
      case FlitziSagt::FALSCH: {
        int n = FlitziSagt::geschafft();
        bool neu = n > speicher.getUChar("sagt", 0);
        if (neu) { speicher.putUChar("sagt", n); spielWert(); }
        spielTon(neu ? FlitziStimme::REKORD : FlitziStimme::TRAURIG, neu ? FlitziGesicht::REKORD : FlitziGesicht::TRAURIG, "Flitzi sagt: " + String(n) + " Bewegungen gemerkt." + (neu ? " Neuer Rekord!" : ""));
        break;
      }
      default: break;
    }
  } else if (womit == ECKEN) {
    static int rufe = 0; static unsigned long ruf = 0;
    FlitziEcken::ort(FlitziSinne::ortBekannt(gps) && gps.hdop.isValid() && gps.hdop.hdop() < 3 && gps.satellites.value() >= 5, gps.location.lat(), gps.location.lng());
    switch (FlitziEcken::weiter(millis())) {
      case FlitziEcken::GEMERKT: FlitziStimme::sage(FlitziStimme::JA); break;
      case FlitziEcken::ZU_NAH: case FlitziEcken::KEIN_GPS: FlitziStimme::sage(FlitziStimme::NEIN); break;
      case FlitziEcken::ZAEHLT: FlitziStimme::trommel(TIEF); break;
      case FlitziEcken::RUFT: rufe = FlitziEcken::ecke(); ruf = millis(); break;
      case FlitziEcken::GESCHAFFT: {
        String zeit = String(FlitziEcken::sekunden(), 1); zeit.replace(".", ",");
        rufe = 0; spielTon(FlitziStimme::REKORD, FlitziGesicht::LACHEN, "Eckenjagd in " + zeit + " Sekunden!" + (FlitziEcken::rekord() ? " Eure beste Zeit!" : "")); break;
      }
      case FlitziEcken::ABBRUCH: rufe = 0; break;
      default: break;
    }
    if (rufe && (long)(millis() - ruf) >= 0) { rufe--; ruf = millis() + 280; FlitziStimme::trommel(HOCH); }   // Ecke 3 ruft er mit drei Schlägen
  } else if (womit == KRUEMEL) {
    kruemeljagd();
  } else if (womit == PISTE) {
    pistenflitzer();
  } else if (womit == HOPP) {
    hoppFlitzi();
  } else {
    switch (FlitziKugel::weiter(millis())) {
      case FlitziKugel::ZAEHLT: FlitziStimme::trommel(HOCH); break;
      case FlitziKugel::LOS: FlitziStimme::sage(FlitziStimme::JA); break;
      case FlitziKugel::LOCH: FlitziStimme::sage(FlitziStimme::SCHRECK); break;
      case FlitziKugel::GESCHAFFT:
        if (FlitziKugel::stufe() > speicher.getUChar("kugel", 0)) { speicher.putUChar("kugel", FlitziKugel::stufe()); spielWert(); }
        spielTon(FlitziStimme::FREUDE, FlitziGesicht::LACHEN, "Labyrinth " + String(FlitziKugel::stufe()) + " geschafft!"); break;
      default: break;
    }
  }
}
void spielKnopf(bool gedrueckt) {
  static unsigned long ab = 0;
  if (womit == ECKEN) {                             // kurz: merken oder los. 2 Sekunden halten: andere Ecken
    if (gedrueckt) { ab = millis() | 1; return; }
    if (!ab) return;
    if (millis() - ab < 2000) FlitziEcken::druecke(millis());
    else if (!FlitziEcken::laeuft()) { FlitziEcken::vergiss(); FlitziStimme::sage(FlitziStimme::FRAGE); }
    ab = 0;
    return;
  }
  if (womit == FORSCHEN && FlitziForschen::schritt() == FlitziForschen::WAHL && stoppDa) {   // zählt beim Loslassen, denn 3 Sekunden halten heißt Hauptmenü
    if (gedrueckt) { ab = millis() | 1; return; }
    if (ab && millis() - ab < 3000) FlitziForschen::startknopf(millis());
    ab = 0;
    return;
  }
  ab = 0;
  if (!gedrueckt) return;
  if (womit == FORSCHEN) { if (!stoppDa && FlitziForschen::suchtAus()) FlitziForschen::blaettern(millis()); else FlitziForschen::startknopf(millis()); }
  else if (womit == TANZ) FlitziTanz::druecke(millis());
  else if (womit == DUELL) { if (stoppDa) FlitziDuell::druecke(millis()); else FlitziWeb::sage("Fürs Duell brauche ich zwei Knöpfe. Drückt einmal den Stoppknopf."); }
  else if (womit == SAGT) FlitziSagt::druecke(millis());
  else if (womit == WETTER) wetterKnopf();
  else if (womit == KRUEMEL) FlitziKruemel::druecke(millis());
  else if (womit == PISTE) FlitziPiste::druecke(millis());
  else if (womit == HOPP) FlitziHopp::druecke(millis());
  else FlitziKugel::druecke(millis());
}
// Kommt gerade kein Wetter, weil etwas nicht geklappt hat? Dann heißt der Startknopf „noch einmal“, sonst blättert er.
void wetterKnopf() {
  const FlitziWetter::Weg w = FlitziNetz::wetterWeg();
  if ((w == FlitziWetter::OHNE_WLAN || w == FlitziWetter::OHNE_ANTWORT) && FlitziWetter::fehlt(FlitziNetz::verlauf(), uhr.utc(millis()))) FlitziNetz::wetterNochmal();
  else FlitziWetter::weiter();
}
void wetterBild() {
  FlitziNetz::wetterBald();
  const char *a = "Gleich geht es los", *b = "Ich hole das Wetter";
  char seit[24];
  const bool bereit = FlitziNetz::hatWlan() && FlitziNetz::wetterAn() && FlitziNetz::ortDa();
  const FlitziWetter::Weg weg = bereit ? FlitziNetz::wetterWeg() : FlitziWetter::KEINER;
  if (!FlitziNetz::hatWlan()) { a = "Erst ins Internet"; b = "Handy: Internet verbinden"; }
  else if (!FlitziNetz::wetterAn()) { a = "Wetter einschalten"; b = "Handy: Internet verbinden"; }
  else if (!FlitziNetz::ortDa()) { a = "Wo bin ich?"; b = "Geht kurz nach draußen"; }
  else if (inDerKlasse()) { a = "Kein Wetter"; b = "im Klassen-Modus"; }
  else if (weg == FlitziWetter::HANDY) { a = "Trennt kurz das Handy"; b = "Dann hole ich das Wetter"; }
  else if (weg == FlitziWetter::OHNE_WLAN) { a = "Ich finde kein WLAN"; b = "Startknopf: noch einmal"; }
  else if (weg == FlitziWetter::OHNE_ANTWORT) { a = "Keine Antwort"; b = "Startknopf: noch einmal"; }
  else if (weg != FlitziWetter::KEINER) {
    const int s = FlitziNetz::wetterWegSekunden();
    snprintf(seit, sizeof seit, "seit %d Sekunde%s", s, s == 1 ? "" : "n");
    a = weg == FlitziWetter::SUCHT ? "Ich suche euer WLAN" : "Ich hole das Wetter"; b = seit;
  }
  FlitziWetter::zeichne(oled, FlitziNetz::verlauf(), uhr.utc(millis()), FlitziNetz::ortDa(), FlitziNetz::breite(), FlitziNetz::laenge(), a, b, millis(), bereit && !inDerKlasse(), weg);
}
void spielBild() {
  if (womit == TANZ) FlitziTanz::zeichne(oled, millis(), FlitziKlavier::viertel(), FlitziKlavier::viertelWeit());
  else if (womit == DUELL) FlitziDuell::zeichne(oled, millis());
  else if (womit == SAGT) FlitziSagt::zeichne(oled, millis(), speicher.getUChar("sagt", 0));
  else if (womit == ECKEN) FlitziEcken::zeichne(oled, millis());
  else if (womit == WETTER) wetterBild();
  else if (womit == FORSCHEN) FlitziForschen::zeichne(oled, millis(), !stoppDa);
  else if (womit == KRUEMEL) FlitziKruemel::zeichne(oled, millis());
  else if (womit == PISTE) FlitziPiste::zeichne(oled, millis());
  else if (womit == HOPP) FlitziHopp::zeichne(oled, millis());
  else FlitziKugel::zeichne(oled, millis());
}

// Eierlauf: Der Startknopf startet jede Runde. Auswahl, Abschließen oder „Flitzi suchen“ bricht sie ab.
void eierlauf(bool zu) {
  if (womit != EIERLAUF) return;
  if (zu || waehltAb || FlitziWeb::gesucht()) { FlitziEi::stopp(); return; }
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
      if (FlitziEi::stufe() > speicher.getUChar("eistufe", 0)) { speicher.putUChar("eistufe", FlitziEi::stufe()); eierlaufWert(); }
      break;
    default: break;
  }
}
