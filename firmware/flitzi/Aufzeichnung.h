// Was von einer Fahrt bleibt: Abzeichen vergeben und verkünden, die Uhrzeit vom GPS und das Schreiben ins Logbuch.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// ---- Abzeichen: Regeln in FlitziAbzeichen.h. Was Flitzi einmal vergeben hat, bleibt, auch wenn die Fahrten gelöscht werden.
FlitziAbzeichen::Fahrt fahrt;
uint64_t abzeichen = 0, neueAbzeichen = 0;          // ein Bit je Abzeichen; neue: noch nicht verkündet

void abzeichenMerken(uint64_t verdient) {           // gleich speichern, falls jemand die Powerbank abzieht
  uint64_t neu = verdient & ~abzeichen;
  if (!neu) return;
  abzeichen |= neu; neueAbzeichen |= neu;
  speicher.putULong64("abz64", abzeichen);
  speicher.putUInt("abzeichen", (uint32_t)abzeichen);   // die ersten 32, falls jemand eine ältere Firmware einspielt
  FlitziWeb::abzeichen(abzeichen);
}

bool sensorDa = false, klingelDa = false;           // haben sich schon gemeldet, für „Flitzi gebaut“

bool abzeichenSagen() {                             // true, wenn es etwas zu feiern gibt
  if (!neueAbzeichen) return false;
  String text;
  int n = 0;
  for (int i = 0; i < FlitziAbzeichen::ANZAHL; i++)
    if (neueAbzeichen >> i & 1) { if (n++) text += ", "; text += FlitziAbzeichen::NAME[i]; }
  neueAbzeichen = 0;
  FlitziWeb::sage((n > 1 ? "Neue Abzeichen: " : "Neues Abzeichen: ") + text + "!");
  return true;
}

// Unix-Zeit aus dem GPS (UTC), 0 wenn es noch keine Uhrzeit hat
uint32_t gpsZeit() {
  if (!gps.date.isValid() || !gps.time.isValid() || gps.date.year() < 2024) return 0;
  int j = gps.date.year(), m = gps.date.month(), t = gps.date.day();
  j -= m <= 2;                                      // Tage seit 1970 (Rechnung nach H. Hinnant)
  long era = j / 400, yoe = j - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t - 1;
  long tage = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
  return tage * 86400UL + gps.time.hour() * 3600UL + gps.time.minute() * 60UL + gps.time.second();
}

void logbuchStand() { FlitziWeb::fahrtenStand(fahrtenAnzahl, (logbuchGroesse + 1023) / 1024); }

// Schreiben dauert einen Moment, deshalb gesammelt und nicht bei jedem Punkt
void logbuchSpeichern() {
  aufgeschrieben = true;
  File f = LittleFS.open(LOGBUCH, FILE_APPEND);
  if (f) { f.print(puffer); logbuchGroesse = f.size(); f.close(); }
  puffer = "";
  platzPruefen();
  logbuchStand();
}
