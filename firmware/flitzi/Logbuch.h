// Das Logbuch im eingebauten Speicher: jede Sekunde mitschreiben, eine Fahrt oder alles löschen, den Speicher neu einrichten.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Eine Fahrt aus dem Logbuch nehmen: alles andere in eine neue Datei schreiben und dann tauschen. Geht dabei der Strom aus,
// bleibt die alte Datei. Liefert "" oder den Grund, warum es nicht geht.
const char* fahrtLoeschen(int nr, uint32_t zeit) {
  if (unterwegs) return "Erst die laufende Fahrt beenden, dann löschen.";
  const char* NEU = "/fahrten.neu";
  File f = LittleFS.open(LOGBUCH);
  if (!f) return "Diese Fahrt ist nicht mehr da.";
  size_t gross = f.size(), a = 0, b = 0;
  for (int i = 0; i <= nr; i++) if (!FlitziFahrten::naechsteFahrt(f, b, gross, a, b)) { f.close(); return "Diese Fahrt ist nicht mehr da."; }
  f.seek(a + 2);
  if (strtoul(f.readStringUntil(',').c_str(), nullptr, 10) != zeit) { f.close(); return "Das Logbuch hat sich geändert. Bitte die Seite neu laden."; }
  LittleFS.remove(NEU);
  if (LittleFS.totalBytes() - LittleFS.usedBytes() < gross - (b - a) + 32 * 1024) { f.close(); return "Dafür ist zu wenig Platz. Ladet alle Fahrten herunter und löscht sie dann zusammen."; }
  File n = LittleFS.open(NEU, FILE_WRITE);
  bool gut = n;
  uint8_t stueck[1024];
  for (size_t p = 0; gut && p < gross;) {
    if (p == a) { p = b; continue; }
    size_t menge = min(sizeof stueck, (p < a ? a : gross) - p);
    f.seek(p);
    gut = f.read(stueck, menge) == menge && n.write(stueck, menge) == menge;
    p += menge;
  }
  f.close();
  if (n) n.close();
  if (!gut || !LittleFS.rename(NEU, LOGBUCH)) { LittleFS.remove(NEU); return "Das hat nicht geklappt. Eure Fahrten sind noch da."; }
  logbuchGroesse = gross - (b - a);
  fahrtenAnzahl--;
  platzPruefen();
  FlitziNetz::geloescht(a, b);
  logbuchStand();
  return "";
}

// Der Fahrten-Speicher ging beim Einschalten nicht auf. Neu eingerichtet wird er nur, wenn es jemand am Handy will.
void speicherKaputt() {
  if (!FlitziWeb::loeschenGewuenscht()) return;
  if (FlitziSpeicher::neuEinrichten(speicher)) ESP.restart();
  FlitziWeb::sage("Der Speicher lässt sich nicht neu einrichten.");
  FlitziStimme::sage(FlitziStimme::TRAURIG);
}

void logbuch() {
  if (!speicherOk) { speicherKaputt(); return; }
  int nr; uint32_t zeit;
  if (FlitziNetz::dateiFrei()) {
   if (FlitziWeb::wegGewuenscht(nr, zeit)) FlitziWeb::wegFertig(fahrtLoeschen(nr, zeit));
   FlitziNetz::dateiFertig();
  }
  if (FlitziNetz::dateiFrei()) {                    // sonst schickt Flitzi gerade eine Fahrt ins Internet: gleich noch mal
   if (FlitziWeb::loeschenGewuenscht()) {
    if (LittleFS.exists(LOGBUCH) && !LittleFS.remove(LOGBUCH)) LittleFS.format();   // ganz voll: neu einrichten
    fahrtenAnzahl = 0; start.ende(); unterwegs = false; haltAb = 0; puffer = ""; logbuchGroesse = 0; platzPruefen();
    FlitziNetz::geloescht();
    FlitziWeb::sage("Alle Fahrten gelöscht."); logbuchStand();
   }
   FlitziNetz::dateiFertig();
  }
  bool suche = womit == SCHATZ && FlitziSchatz::phase() == FlitziSchatz::SUCHEN;
  if (womit != SCHATZ && !ohneFahrt()) fahrtLauf();
  else if (!unterwegs && suche && !voll && FlitziSinne::ortBekannt(gps)) fahrtBeginn(true);   // die Schatzsuche schreibt von selbst mit
  if (!nimmtAuf()) return;
  fahrtSekunden = (millis() - fahrtStart) / 1000;
  if (millis() - letzterPunkt >= punktAlle()) {          // einmal pro Sekunde ein Punkt, beim Wandern alle 5 Sekunden
    letzterPunkt += punktAlle();
    String z = "P," + String((letzterPunkt - fahrtStart) / 1000) + ",";
    bool ort = womit != TRAMPOLIN && FlitziSinne::ortBekannt(gps);   // das Trampolin steht zu Hause, das muss niemand wissen
    if (nachPause) { nachPause = ort = false; stossSekunde = 0; }   // ohne Ort und ohne Stoß: Daran erkennt das Logbuch die Pause (lesen.js)
    if (ort) z += String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
    else z += ",";
    z += "," + String(v, 1) + "," + String((int)(stossSekunde * 10)) + "," + String(buckelSekunde) + "," + String(sprungSekunde);
    if (mitSchritten()) {                               // zu Fuß und beim Abenteuer dazu: Schritte und Meter über dem Meer
      z += "," + String(schritteSekunde);
      if (gps.altitude.isValid() && gps.altitude.age() < 3000) z += "," + String((int)lround(gps.altitude.meters()));
    }
    if (womit == REITEN) z += "," + String(gangart);        // 0 steht, 1 Schritt, 2 Trab, 3 Galopp
    if (womit == SEGELN) z += "," + String(schraegSekunde);  // größte Schräglage in Grad
    if (womit == TRAMPOLIN) z += "," + String(huepfSekunde) + "," + String(runde.beste);   // Sprünge seit dem letzten Punkt, längste Serie bisher
    z += "\n";
    puffer += z;
    if (womit != SCHATZ) {
      mess.punkt(womit, (letzterPunkt - fahrtStart) / 1000, ort, gps.location.lat(), gps.location.lng(), v, sprungSekunde > 0);
      fahrt.punkt((letzterPunkt - fahrtStart) / 1000, ort, gps.location.lat(), gps.location.lng(), v, buckelSekunde, sprungSekunde, womit == TRAMPOLIN ? huepfSekunde : schritteSekunde);
      abzeichenMerken(fahrt.verdient);
    }
    buckelSekunde = 0; stossSekunde = 0; sprungSekunde = 0; schritteSekunde = 0; schraegSekunde = 0; huepfSekunde = 0;
    if ((letzterPunkt - fahrtStart) / 1000 % 10 == 0) logbuchSpeichern();
    if (voll) { fahrtEnde(); return; }
  }
  if (womit == SCHATZ) { if (!suche) fahrtEnde(); return; }   // gefunden oder abgebrochen; stehen bleiben ist erlaubt
}
