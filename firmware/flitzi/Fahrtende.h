// Das Ende einer Fahrt: speichern, zu kurze Fahrten vergessen, Rekorde prüfen.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Fahrt beenden und speichern: Stoppknopf gedrückt, abgeschlossen, etwas anderes gewählt oder sehr lange Rast
void fahrtEnde() {
  start.ende(); frageAb = 0;
  if (!unterwegs) return;
  unterwegs = false;
  Messwerte::fahrtZuEnde();
  if (!aufgeschrieben && !(womit == SCHATZ && FlitziSchatz::phase() == FlitziSchatz::GEFUNDEN)) {   // keine 10 Sekunden: war wohl ein Versehen
    puffer = ""; fahrtenAnzahl--; haltAb = 0;
    zeige(FlitziZeichen::STOPP, "Zu kurz!");
    FlitziWeb::sage("Das waren keine 10 Sekunden. Diese Fahrt habe ich nicht gespeichert.");
    return;
  }
  if (womit != SCHATZ) { fahrt.ende(); abzeichenMerken(fahrt.verdient); }
  bool gefunden = womit == SCHATZ && FlitziSchatz::phase() == FlitziSchatz::GEFUNDEN;
  puffer += "E," + String(((haltAb ? haltAb : millis()) - fahrtStart) / 1000) + (gefunden ? ",1\n" : "\n");
  haltAb = 0;
  logbuchSpeichern();
  zeige(FlitziZeichen::STOPP, voll ? "Speicher voll!" : fastVoll ? "OK, bald voll!" : "Gespeichert!", voll || fastVoll ? 4000 : 2500);
  handyBitteAb = millis() | 1;
  if (voll) FlitziWeb::sage(VOLL);
  else if (!gefunden) FlitziWeb::sage("Fahrt " + String(fahrtenAnzahl) + " gespeichert." + (fastVoll ? " Der Speicher ist bald voll: Ladet eure Fahrten herunter und räumt auf." : ""));
}

// Jede Aktivität hat ihren eigenen Rekord. Beim Wandern und Reiten gibt es keinen, auf dem Trampolin ist es die längste Serie.
String rekordName(int nr) { return "rek" + String(nr); }
void rekordLaden() { rekord = womit == SCHATZ || ohneFahrt() ? 0 : speicher.getFloat(rekordName(womit).c_str(), 0); }
void rekordPruefen() {                              // unten angekommen, neuer Rekord
  if (womit == TRAMPOLIN) {                         // erst wenn die Serie zu Ende ist
    if (runde.beste <= rekord || runde.beste < 5 || (nimmtAuf() && !huepfer.pause(millis()))) return;
    rekord = runde.beste; speicher.putFloat(rekordName(womit).c_str(), rekord);
    FlitziGesicht::jubeln(5000);
    rufe("Rekord: " + String(runde.beste) + "!");
    FlitziWeb::sage("Neuer Rekord, " + name + ": " + String(runde.beste) + " Sprünge am Stück!");
    FlitziStimme::sage(FlitziStimme::REKORD);
    return;
  }
  if (top <= rekord || top <= 5 || womit == SCHATZ || wandert() || womit == REITEN || ohneFahrt()) return;
  rekord = top; speicher.putFloat(rekordName(womit).c_str(), rekord);
  FlitziGesicht::jubeln(5000);                      // Sternaugen, dann Schlagzeug-Solo
  FlitziWeb::sage("Neuer Rekord, " + name + ": " + String(rekord, 0) + " km/h!");
  FlitziStimme::sage(FlitziStimme::REKORD);
}
