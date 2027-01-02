// Start, Countdown, Pause, Rast und weiter: Was eine Fahrt in Gang setzt und anhält.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

void fahrtBeginn(bool suche) {
  if (!logbuchGroesse) puffer = "FLITZI-FAHRTEN 1\n";
  puffer += "F," + String(gpsZeit()) + "," + String(womit) + "\n";
  if (suche) puffer += "Z," + String(FlitziSchatz::ortLat(), 6) + "," + String(FlitziSchatz::ortLon(), 6) + "\n";   // wo der Schatz liegt
  unterwegs = true; fahrtStart = letzterPunkt = millis(); haltAb = 0; aufgeschrieben = false;
  buckelSekunde = 0; stossSekunde = 0; sprungSekunde = 0; schritteSekunde = 0; schritte = 0;
  if (!suche) { top = 0; buckel = 0; }
  fahrt = FlitziAbzeichen::Fahrt(); fahrt.art = womit;
  mess = FlitziFelder::Mess(); fahrtSekunden = 0;
  runde = FlitziTrampolin::Runde(); huepfSekunde = 0; zurufAb = 0;
  neigung.gerade(); schraegSekunde = 0;
  fahrtenAnzahl++;                                  // in die Datei kommt sie erst nach 10 Sekunden
}

// Ein Punkt ohne Ort und ohne Stoß: Daran erkennt das Logbuch die Pause (lesen.js). Er kommt sofort beim Weiterfahren,
// dann zählt der Weg schon ab dem nächsten Punkt. Beim Wandern gingen sonst die ersten Schritte verloren.
void pauseAufschreiben() { puffer += "P," + String((millis() - fahrtStart) / 1000) + ",,," + String(v, 1) + ",0,0,0\n"; }

bool weitWeg() {                                    // mehr als 300 m weg von der Stelle, an der er angehalten hat: Dazwischen ist er mitgefahren
  return womit != TRAMPOLIN && haltLat && FlitziSinne::ortBekannt(gps) && TinyGPSPlus::distanceBetween(gps.location.lat(), gps.location.lng(), haltLat, haltLon) > 300;
}

// Was Start, Pause und Ende bedeuten. In der Pause steht die Fahrtuhr, ins Logbuch kommt nichts.
void fahrtTut(FlitziStart::Ereignis e) {
  switch (e) {
    case FlitziStart::WARTEN:
      if (voll) { start.ende(); zeige(FlitziZeichen::STOPP, "Speicher voll!", 4000); FlitziWeb::sage(VOLL); FlitziStimme::sage(FlitziStimme::TRAURIG); return; }
      if (womit != TRAMPOLIN && !FlitziSinne::ortBekannt(gps)) zeige(FlitziZeichen::WARTEN, "GPS sucht noch", 2500);
      FlitziStimme::sage(FlitziStimme::JA);
      break;
    case FlitziStart::ZAEHLEN:
      FlitziGesicht::wecken(); zeichen = FlitziZeichen::KEINS; heuteAb = 0;
      FlitziStimme::sage(FlitziStimme::JA); FlitziWeb::sage("Festhalten! Gleich geht es los.");
      break;
    case FlitziStart::ABBRUCH:
      if (start.haelt()) zeige(FlitziZeichen::PAUSE, "Pause"); else zeige(FlitziZeichen::STOPP, "Abgebrochen");
      FlitziStimme::sage(FlitziStimme::NEIN); FlitziWeb::sage("Dann eben nicht.");
      break;
    case FlitziStart::START:
      fahrtBeginn(false);
      zeige(FlitziZeichen::START, AKTIVITAET[womit], 3000);   // „Wandern“, damit alle wissen, was aufgezeichnet wird
      FlitziStimme::sage(FlitziStimme::FREUDE); FlitziWeb::sage("Los geht's! Die Fahrt läuft.");
      break;
    case FlitziStart::ANHALTEN: case FlitziStart::AUTO:
      haltAb = millis() | 1; ausDerPause = start.z == FlitziStart::PAUSE;
      haltLat = haltLon = 0;
      if (FlitziSinne::ortBekannt(gps)) { haltLat = gps.location.lat(); haltLon = gps.location.lng(); }
      if (aufgeschrieben) logbuchSpeichern();
      if (start.z == FlitziStart::PAUSE) zeige(FlitziZeichen::PAUSE, e == FlitziStart::AUTO ? "Pause: Auto?" : "Pause");
      if (start.z == FlitziStart::PAUSE) FlitziStimme::sage(FlitziStimme::MUEDE);
      if (e == FlitziStart::AUTO) FlitziWeb::sage("So schnell zu Fuß? Ich glaube, wir sitzen im Auto. Ich mache Pause.");
      break;
    case FlitziStart::WEITER: {
      unsigned long d = millis() - haltAb;          // die Pause aus der Fahrtuhr nehmen
      fahrtStart += d; letzterPunkt += d; haltAb = 0;
      if (ausDerPause) { pauseAufschreiben(); mess.pause(); fahrt.pause(); }   // nach einer Rast nicht: Da ist er schon unterwegs
      zeige(FlitziZeichen::START, "Weiter!");
      buckelSekunde = 0; stossSekunde = 0; sprungSekunde = 0; schritteSekunde = 0;
      FlitziStimme::sage(FlitziStimme::JA);
      break;
    }
    case FlitziStart::NEU:                          // die alte Fahrt abschließen, die neue beginnt gleich
      rekordPruefen(); fahrtEnde(); fahrtTut(start.knopf(millis(), false));
      break;
    case FlitziStart::ENDE: rekordPruefen(); fahrtEnde(); break;
    case FlitziStart::ERINNERN:
      FlitziStimme::sage(FlitziStimme::FRAGE); FlitziWeb::sage("Soll ich mitschreiben? Dann den Startknopf drücken.");
      break;
    default: break;
  }
}

void fahrtLauf() {
  FlitziStart::Lage l;
  l.v = v; l.sicher = FlitziSinne::sicher; l.ort = FlitziSinne::ortBekannt(gps);
  if (womit == TRAMPOLIN) { l.v = l.sicher = springt() ? 10 : 0; l.ort = true; }   // hier zählt das Hüpfen, das geht auch in der Halle
  l.weitWeg = start.haelt() && weitWeg(); l.zuFuss = wandert() || womit == LAUFEN;
  l.losAb = losAb(); l.stehtUnter = stehtUnter(); l.rastNach = pausenzeit();
  start.vorlauf = vorlauf();
  FlitziStart::Ereignis e = start.lauf(millis(), l);
  if (e != FlitziStart::NICHTS) fahrtTut(e);
  static int gepiept = 0;                           // Countdown: die letzten drei Sekunden hört man
  int rest = start.zaehlt ? start.rest(millis()) : 0;
  if (rest != gepiept) { gepiept = rest; if (rest && rest <= 3) FlitziStimme::sage(FlitziStimme::PIEP); }
  static unsigned long rollt = 0;                   // in der Pause losgefahren: einmal fragen, ob es weitergeht
  static bool gefragt = false;
  if (start.z != FlitziStart::PAUSE) { rollt = 0; gefragt = false; }
  else if (l.sicher <= losAb()) rollt = 0;
  else if (!rollt) rollt = millis() | 1;
  else if (!gefragt && millis() - rollt > 10000) {
    gefragt = true;
    zeige(FlitziZeichen::PAUSE, "Weiter? Knopf!", 4000);
    FlitziStimme::sage(FlitziStimme::FRAGE);
  }
}

const char* fahrtText() {                           // unten im Tacho, sonst stehen dort Top und Rekord
  switch (start.z) {
    case FlitziStart::WARTET: return "GPS sucht";
    case FlitziStart::PAUSE: return (millis() / 1500) & 1 ? "Knopf: weiter" : "Pause";
    case FlitziStart::RAST: return "Rast";
    case FlitziStart::LAEUFT:
      if (womit == TRAMPOLIN && zurufAb && millis() - zurufAb < 3000) return zuruf.c_str();
      return womit == TRAMPOLIN && runde.serie > 2 && huepfer.mahnt(millis()) ? "Weiterhüpfen!" : nullptr;
    default: if (unterwegs) return nullptr; return v > losAb() || springt() || (millis() / 2500) & 1 ? "Knopf: los!" : nullptr;
  }
}
