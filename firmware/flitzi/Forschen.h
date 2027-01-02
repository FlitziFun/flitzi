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

static const uint32_t EMPFAENGER_ID = 0;                     // Flitzis würfeln ihre Zahl immer ungerade, 0 ist also frei
void hoereFlitzi(const FlitziForscherFunk::Paket& p, int dbm) {
  uint16_t nummer; const char* name; char text[16] = "Flitzi";
  FlitziForscherFunk::werRuft(p, nummer, name);
  if (nummer) snprintf(text, sizeof text, "Flitzi %04X", nummer);
  FlitziForschen::hoere(p.id, nummer, FlitziMessen::Funk::FLITZI, *name ? name : text, dbm, millis());
}

// Funk und Geheimcode: senden und hören, solange das Werkzeug offen ist
void forscherFunk() {
  const bool misst = FlitziForschen::braucht() == FlitziForschen::FUNK, code = FlitziForschen::braucht() == FlitziForschen::CODE;
  static bool lief = false;
  String wort;
  const bool schickt = FlitziWeb::neuesWort(wort) && code;
  int dbm;
  FlitziMesspost::messen(misst);
  if (!misst && !code) { lief = false; return; }
  if (!lief) { lief = true; FlitziForscherFunk::weghoeren(); FlitziMesspost::staerke(dbm); }   // was vorher ankam, zählt nicht
  if (schickt) {
    char sauber[FlitziMessen::Geheimcode::LANG + 1];
    FlitziMessen::Geheimcode::sauber(wort.c_str(), sauber);
    if (*sauber) { FlitziForscherFunk::schicke(sauber, FlitziForschen::team()); FlitziForschen::geschickt(sauber, millis()); FlitziStimme::sage(FlitziStimme::WUIII); }
  }
  FlitziForscherFunk::messen(misst, FlitziFreunde::kennung(), FlitziForschen::team() ? "" : FlitziFreunde::eigenerName().c_str());   // in der Klasse bleibt der Name zu Hause
  FlitziForscherFunk::lauf();
  FlitziForscherFunk::Paket p;
  while (FlitziForscherFunk::da(p, dbm)) {
    if (misst && p.team == FlitziForschen::team()) hoereFlitzi(p, dbm);   // auch ein Wort lässt sich messen
    if (code && p.art == FlitziForscherFunk::WORT) FlitziForschen::nachricht(p.text, p.team);
  }
  if (misst && FlitziMesspost::staerke(dbm)) FlitziForschen::hoere(EMPFAENGER_ID, FlitziMesspost::empfaenger(), FlitziMessen::Funk::EMPFAENGER, "Empfänger", dbm, millis());
}

FlitziAcht acht;                                             // „Mal eine 8!“: stellt den Magnetsensor ein
float drehtempo = 0;                                         // rad/s

// Einmal eingestellt, bleibt der Magnetsensor es auch nach dem Ausschalten: Flitzi merkt sich, dass es geschafft ist, der Sensor, was er gelernt hat
bool magnetGemerkt = false;
void magnetErinnern() { magnetGemerkt = speicher.getBool("magnetgut", false); FlitziKompass::stelleEin(magnetGemerkt); }   // beim Einschalten
void magnetLaeuft() {
  const int status = FlitziKompass::eingemessen();
  if (acht.voll() && status == 1) FlitziKompass::stelleEin(true);   // eine ganze Runde und fast sicher: lieber ungefähr als gar nicht
  if (status >= 2 && !magnetGemerkt) FlitziSinne::merkeMagnet();    // zum ersten Mal geschafft: gleich sichern, falls jemand ausschaltet
  if (magnetGemerkt != FlitziKompass::eingestellt()) speicher.putBool("magnetgut", magnetGemerkt = FlitziKompass::eingestellt());
}
// Gesichert wird nur, was er beim Malen von Achten gelernt hat. Liegt er bloß neben einem Handy, lernt er dessen Magnete mit, und das soll er nicht behalten
float magnetGedreht = 0;                                     // rad, seit der Kompass offen ist
void magnetSichern(bool gemalt) {
  static const float ZWEI_ACHTEN = 15;
  if (FlitziKompass::eingemessen() >= 2 && !FlitziKompass::wandert(millis()) && (gemalt || magnetGedreht > ZWEI_ACHTEN)) FlitziSinne::merkeMagnet();
}

// Der Magnetsensor zeigt zum Magnetpol. Weiß Flitzi, wo er ist, berichtigt er das und merkt es sich, auch fürs Haus ohne Empfang
float missweisung(bool ort) {
  static float grad = speicher.getFloat("missweisung", 0);
  static uint32_t zuletzt = 0;
  if (!ort || (zuletzt && millis() - zuletzt < 60000)) return grad;
  zuletzt = millis() | 1;
  const float neu = FlitziMissweisung::grad(gps.location.lat(), gps.location.lng());
  if (fabsf(neu - grad) > 0.5f) speicher.putFloat("missweisung", grad = neu);
  return grad;
}

// Kompass: Norden vom Magnetsensor, der Ort, und zum Vergleichen Norden vom GPS beim Gehen
void kompass(bool an) {
  static bool warGeschafft = false;
  static int neustarts = 0;
  if (neustarts != FlitziSinne::neustarts) { neustarts = FlitziSinne::neustarts; FlitziKompass::neu(); }   // seine Drehung zählt ab jetzt anders, das trifft auch die Schatzsuche
  static uint32_t zuletzt = 0;
  static bool kompassOffen = false;
  if (!an && kompassOffen) magnetSichern(false);
  FlitziSinne::norden(bno, an);
  if (an && !kompassOffen) { magnetGedreht = 0; zuletzt = millis(); FlitziKompass::magnetNeu(); if (!acht.aufWunsch()) acht.zu(); }
  kompassOffen = an;
  if (!an) return;
  magnetGedreht += drehtempo * min(millis() - zuletzt, (uint32_t)100) / 1000; zuletzt = millis();
  magnetLaeuft();
  FlitziMessen::Kompass k;
  k.ort = FlitziSinne::ortBekannt(gps); k.satelliten = gps.satellites.value(); k.empfang = empfangsBalken(); k.hdop = gps.hdop.hdop();
  if (gps.course.isUpdated() && k.ort && gps.hdop.isValid() && k.hdop < 3 && k.satelliten >= 5) FlitziKompass::laufe(gps.course.deg(), gps.speed.kmph(), FlitziSinne::wackeln, millis());
  k.lat = gps.location.lat(); k.lon = gps.location.lng();
  if (k.ort) k.gps = FlitziKompass::blickGps(millis());        // ohne Empfang ist die Richtung alt, dann steht dort „GPS ...“
  k.missweisung = missweisung(k.ort);
  k.magnet = FlitziKompass::blickMagnet(millis()); k.magnetUngefaehr = FlitziKompass::eingemessen() < 2 || FlitziKompass::wandert(millis());
  // auf Wunsch neu eingestellt: Dann reicht nicht, was er von früher weiß
  acht.begleite(FlitziKompass::eingestellt() && (!acht.aufWunsch() || FlitziKompass::eingemessen()), millis()); k.acht = &acht;
  if (!acht.geschafft()) warGeschafft = false;
  else if (!warGeschafft) { warGeschafft = true; magnetSichern(true); }   // nach der ganzen Runde weiß er mehr als beim ersten Speichern
  FlitziForschen::norden(k);
}

// „Kompass einrichten“ am Handy: dieselbe Acht, ohne das Werkzeug zu öffnen. Läuft weiter, wenn das Handy beim Malen ausgeht.
// true: Der Magnetsensor wird gebraucht
bool kompassEinrichten(bool darf) {
  using namespace FlitziKompassSeite;
  static const uint32_t GEDULD = 60000;                      // so lange ohne neue Lage, dann hört er auf
  static Stand ende = NOCH_NIE;                              // wie es ausging, bis die Seite zugeht
  const bool los = losgedrueckt(), laeuft = acht.aufWunsch() && acht.offen();
  if (!offen() && !laeuft) { ende = NOCH_NIE; return false; }
  halt(!FlitziSinne::frisch() ? "Der Bewegungssensor schickt keine Werte. Schaut im Selbsttest nach." : darf ? nullptr : "Beendet erst die Fahrt oder das Spiel. Ist Flitzi abgeschlossen, haltet den Stoppknopf 2 Sekunden.");
  if (!darf) { if (laeuft) acht.zu(); return false; }
  if (los) { ende = NOCH_NIE; if (laeuft) acht.zu(); else acht.starte(millis()); }
  if (acht.aufWunsch() && acht.offen()) {
    FlitziGesicht::wecken(); FlitziGesicht::wachbleiben();
    if (acht.geschafft() && ende != FERTIG) { ende = FERTIG; FlitziStimme::sage(FlitziStimme::FREUDE); }
    if (!acht.geschafft() && acht.ruht(millis()) > GEDULD) { ende = ZU_LANGE; acht.zu(); }
  }
  if (ende) zeige(ende);
  else if (acht.aufWunsch() && acht.offen()) zeige(LAEUFT, acht.prozent());
  else zeige(!FlitziKompass::eingestellt() ? NOCH_NIE : FlitziKompass::eingemessen() < 2 ? UNGEFAEHR : EINGESTELLT);
  return true;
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
void forschen(bool zu, bool kompassAmHandy) {
  int team, nr, ohne, um;
  const bool dran = womit == FORSCHEN && !zu && !waehltAb;
  klassenruf(zu);
  FlitziWeb::wlanNach(FlitziForschen::team());      // im Klassen-Modus heißt Flitzis WLAN nach dem Team
  FlitziForschen::stumm(!tonstufe || FlitziKlassenruf::stumm(millis()));
  FlitziStimme::dauerton(dran && !FlitziWeb::gesucht() ? FlitziForschen::dauerton() : 0);
  FlitziSinne::magnet(bno, dran && FlitziForschen::braucht() == FlitziForschen::MAGNET);
  kompass(kompassAmHandy || (dran && FlitziForschen::braucht() == FlitziForschen::KOMPASS));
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
    case FlitziForschen::GEZAEHLT: case FlitziForschen::RUNDE: FlitziStimme::sage(FlitziStimme::KLING); break;
    case FlitziForschen::FERTIG:   FlitziStimme::sage(FlitziStimme::FREUDE); break;
    case FlitziForschen::AUFHOEREN: auswahlWeiter(); break;
    case FlitziForschen::NAEHER:   FlitziStimme::trommel(FlitziStimme::TROMMEL_HOCH); break;
    case FlitziForschen::POST:     FlitziStimme::sage(FlitziStimme::HALLO); break;
    default: break;
  }
  forschenZeigen();
}
