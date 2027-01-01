// Die Forscher-Werkzeuge und der Klassen-Modus: Funk, Kompass, Befehle vom Laptop der Lehrkraft.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Klassen-Modus an (Team 1 bis 10) oder aus (0). Danach macht er weiter, was vorher dran war.
void klasse(int team) {
  bool war = inDerKlasse();
  if (team && !war) speicher.putInt("vorKlasse", womit);
  FlitziForschen::klasse(team);
  speicher.putInt("klasse", team);
  if (!team == !war) { forschenZeigen(); return; }  // nur eine andere Teamnummer
  aktivitaet(team ? FORSCHEN : constrain(speicher.getInt("vorKlasse", 0), 0, AKTIVITAETEN - 1));
  waehltAb = heuteAb = 0; startbildZu();
}

// Funk und Geheimcode: senden und hören, solange das Werkzeug offen ist
void forscherFunk() {
  const bool misst = FlitziForschen::braucht() == FlitziForschen::FUNK, code = FlitziForschen::braucht() == FlitziForschen::CODE;
  static bool lief = false;
  String wort;
  const bool schickt = FlitziWeb::neuesWort(wort) && code;
  if (!misst && !code) { lief = false; return; }
  if (!lief) { lief = true; FlitziForscherFunk::weghoeren(); }   // was vorher ankam, zählt nicht
  if (schickt) {
    char sauber[FlitziMessen::Geheimcode::LANG + 1];
    FlitziMessen::Geheimcode::sauber(wort.c_str(), sauber);
    if (*sauber) { FlitziForscherFunk::schicke(sauber, FlitziForschen::team()); FlitziForschen::geschickt(sauber, millis()); FlitziStimme::sage(FlitziStimme::WUIII); }
  }
  FlitziForscherFunk::messen(misst);
  FlitziForscherFunk::lauf();
  FlitziForscherFunk::Paket p; int dbm;
  while (FlitziForscherFunk::da(p, dbm)) {
    if (misst && p.team == FlitziForschen::team()) FlitziForschen::hoere(p.id, dbm, millis());   // auch ein Wort lässt sich messen
    if (code && p.art == FlitziForscherFunk::WORT) FlitziForschen::nachricht(p.text, p.team);
  }
}

FlitziAcht acht;                                             // „Kipp mich!“: stellt den Magnetsensor ein
float drehtempo = 0;                                         // rad/s

// Kompass: Norden vom GPS beim Gehen, Norden vom Magnetsensor und der Ort
void kompass(bool an) {
  static bool lief = false;
  static int neustarts = 0;
  if (neustarts != FlitziSinne::neustarts) { neustarts = FlitziSinne::neustarts; FlitziKompass::neu(); }   // seine Drehung zählt ab jetzt anders, das trifft auch die Schatzsuche
  FlitziSinne::norden(bno, an);
  if (an && !lief) { FlitziKompass::magnetNeu(); acht.zu(); }
  lief = an;
  if (!an) return;
  FlitziMessen::Kompass k;
  k.ort = FlitziSinne::ortBekannt(gps); k.satelliten = gps.satellites.value(); k.hdop = gps.hdop.hdop();
  if (gps.course.isUpdated() && k.ort && gps.hdop.isValid() && k.hdop < 3 && k.satelliten >= 5) FlitziKompass::laufe(gps.course.deg(), gps.speed.kmph(), FlitziSinne::wackeln, millis());
  k.lat = gps.location.lat(); k.lon = gps.location.lng();
  k.gps = FlitziKompass::blickGps(FlitziSinne::wackeln, millis()); k.magnet = FlitziKompass::blickMagnet(millis());
  acht.begleite(k.blick() >= 0, FlitziKompass::eingemessen(), millis()); k.acht = &acht;
  FlitziForschen::norden(k);
}

// Was die Lehrkraft am Laptop für alle drückt
void klassenruf(bool zu) {
  static bool warStumm = false;
  FlitziKlassenruf::Ruf r;
  const bool neu = FlitziKlassenruf::da(r, inDerKlasse() ? FlitziMesspost::empfaenger() : 0, millis());
  const bool stumm = FlitziKlassenruf::stumm(millis());
  if (stumm != warStumm && !FlitziWeb::gesucht()) { warStumm = stumm; FlitziStimme::lautstaerke(tonJetzt()); }   // „Wo bist du?“ piept trotzdem
  if (!neu || zu) return;
  FlitziGesicht::wecken(); waehltAb = heuteAb = 0;
  if (r.tun == FlitziKlassenruf::HALTE) FlitziForschen::halteAn(millis());
  if (r.werkzeug >= FlitziForschen::WERKZEUGE) return;
  if (r.tun == FlitziKlassenruf::OEFFNE) FlitziForschen::nimm(r.werkzeug, millis());
  if (r.tun == FlitziKlassenruf::STARTE) FlitziForschen::starteNeu(r.werkzeug, millis());
}

// Forschen: Auswahl, Abschließen oder „Flitzi suchen“ halten die Messung nicht an, sie läuft einfach weiter.
void forschen(bool zu) {
  int team, nr, ohne, um;
  const bool dran = womit == FORSCHEN && !zu && !waehltAb;
  klassenruf(zu);
  FlitziForschen::stumm(!tonstufe || FlitziKlassenruf::stumm(millis()));
  FlitziStimme::dauerton(dran && !FlitziWeb::gesucht() ? FlitziForschen::dauerton() : 0);
  FlitziSinne::magnet(bno, dran && FlitziForschen::braucht() == FlitziForschen::MAGNET);
  kompass(dran && FlitziForschen::braucht() == FlitziForschen::KOMPASS);
  if (!zu && FlitziWeb::neueKlasse(team)) { FlitziGesicht::wecken(); klasse(constrain(team, 0, 10)); }
  if (FlitziWeb::neuesWerkzeug(nr) && womit == FORSCHEN && !zu && nr >= 0 && nr < FlitziForschen::WERKZEUGE) {
    FlitziGesicht::wecken(); waehltAb = heuteAb = 0;
    FlitziForschen::nimm(nr, millis());
    FlitziStimme::sage(FlitziStimme::JA);
  }
  if (FlitziWeb::neuesOhneFlitzi(ohne)) { FlitziForschen::ohneFlitzi(ohne); speicher.putUShort("fohne2", ohne); }
  if (FlitziWeb::gedreht(um) && dran) FlitziForschen::dreh(um, millis());
  if (waehltAb) FlitziForschen::warte(millis());    // die 5 Sekunden zählen erst, wenn die Auswahl zu ist
  if (womit != FORSCHEN || zu || waehltAb) return;
  forscherFunk();
  switch (FlitziForschen::weiter(millis(), !stoppDa)) {
    case FlitziForschen::GEBLAETTERT: FlitziStimme::sage(FlitziStimme::JA); break;   // wie in der Auswahl vom Hauptmenü
    case FlitziForschen::SCHWINGT: FlitziStimme::sage(FlitziStimme::PIEP); break;   // ab jetzt zählt er
    case FlitziForschen::GEZAEHLT: FlitziStimme::trommel(FlitziStimme::TROMMEL_HOCH); break;
    case FlitziForschen::FERTIG:   FlitziStimme::sage(FlitziStimme::FREUDE); break;
    case FlitziForschen::AUFHOEREN: auswahlWeiter(); break;
    case FlitziForschen::NAEHER:   FlitziStimme::trommel(FlitziStimme::TROMMEL_HOCH); break;
    case FlitziForschen::POST:     FlitziStimme::sage(FlitziStimme::HALLO); break;
    default: break;
  }
  forschenZeigen();
}
