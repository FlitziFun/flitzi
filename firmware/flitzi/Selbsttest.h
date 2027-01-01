// Selbsttest, „Sensor einrichten“ und die Suche nach angeschlossenen Teilen, alles vom Handy aus.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Selbsttest: läuft, solange die Seite am Handy offen ist. Nicht während einer Fahrt, die geht vor.
bool testLaeuft() {
  if (!FlitziTest::an()) return false;
  if (start.offen() || unterwegs || start.zaehlt) { FlitziTest::melde("{\"halt\":\"Es läuft noch eine Fahrt. Beendet sie erst, dann kann Flitzi sich untersuchen.\"}"); return false; }
  if (abgeschlossen) { FlitziTest::melde("{\"halt\":\"Flitzi ist abgeschlossen. Haltet den Stoppknopf 2 Sekunden, dann kann er sich untersuchen.\"}"); return false; }
  return true;
}

// „Sensor einrichten“ am Handy: einmal flach hinlegen, einmal zu sich kippen
void sensorEinrichten(bool darf) {
  static FlitziEinbau::Schritt vorher = FlitziEinbau::AUS;
  const bool los = FlitziEinbauSeite::losgedrueckt();
  if (!FlitziEinbauSeite::offen()) { FlitziEinbau::stopp(); vorher = FlitziEinbau::AUS; return; }
  FlitziEinbauSeite::halt(!FlitziSinne::frisch() ? "Der Bewegungssensor schickt keine Werte. Schaut im Selbsttest nach." : darf ? nullptr : "Beendet erst die Fahrt oder das Spiel. Ist Flitzi abgeschlossen, haltet den Stoppknopf 2 Sekunden.");
  if (!darf) { FlitziEinbau::stopp(); return; }
  FlitziGesicht::wecken(); FlitziGesicht::wachbleiben();
  if (los) FlitziEinbau::starte(millis());
  const FlitziEinbau::Schritt jetzt = FlitziEinbau::schritt();
  if (jetzt == vorher) return;
  vorher = jetzt;
  FlitziEinbauSeite::zeige(jetzt);
  if (jetzt == FlitziEinbau::KIPPEN) FlitziStimme::sage(FlitziStimme::PIEP);
  if (jetzt == FlitziEinbau::FERTIG) { speicher.putUChar("einbau", FlitziEinbau::viertel); FlitziKompass::neu(); FlitziStimme::sage(FlitziStimme::FREUDE); }
}

// I²C-Suche: eine Leitung hängt fest, wenn sie in Ruhe nie auf 3,3 Volt kommt. digitalRead geht hier nicht, die Stifte gehören gerade Wire.
bool leitungFrei(int stift) {
  for (int i = 0; i < 20; i++) { if (gpio_get_level((gpio_num_t)digitalPinToGPIONumber(stift))) return true; delayMicroseconds(50); }
  return false;
}
int i2cRuf(uint8_t adresse) { Wire.beginTransmission(adresse); return Wire.endTransmission(); }

void selbsttest(bool an) {
  static bool lief = false;
  static FlitziRuf::Suche suche;
  static FlitziTest::Teil bild, fuehler, ort;
  static FlitziTest::Knopf startKnopf, stoppKnopf;
  static unsigned long geprueft = 0, gemeldet = 0, brummAb = 0, gesucht = 0, saetze = 0, satzZeit = 0;
  static float schwere = 9.8;
  if (!an) {
    if (lief) { lief = false; digitalWrite(MOTOR, LOW); FlitziStimme::lautstaerke(tonJetzt()); }
    return;
  }
  unsigned long ms = millis();
  char w = FlitziTest::wunsch();
  if (!lief || w == 'i') suche.neu(leitungFrei(D4), leitungFrei(D5));
  if (!lief || w == 'n') { bild = fuehler = ort = FlitziTest::Teil(); }
  if (!lief) {
    lief = true; startKnopf = stoppKnopf = FlitziTest::Knopf(); waehltAb = 0; schwere = 9.8; saetze = gps.passedChecksum(); satzZeit = ms;
    if (w == 't' || w == 'm') w = 0;                // ein alter Wunsch
  }
  FlitziGesicht::wecken(); FlitziGesicht::wachbleiben();
  if (w == 't') { FlitziStimme::lautstaerke(TONSTUFEN[3]); FlitziStimme::sage(FlitziStimme::HIER); }   // auch wenn der Ton aus ist
  if (w == 'm') brummAb = ms | 1;
  digitalWrite(MOTOR, brummAb && ms - brummAb < 700 ? HIGH : LOW);
  startKnopf.sieht(digitalRead(D3) == LOW, ms);
  stoppKnopf.sieht(digitalRead(D8) == LOW, ms);
  schwere += (g - schwere) * 0.05f;
  if (gps.passedChecksum() != saetze) { saetze = gps.passedChecksum(); satzZeit = ms; }

  if (ms - geprueft >= 60) {                        // oft genug, um beim Rütteln auch kurze Aussetzer zu erwischen
    geprueft = ms;
    bool vorher = bild.da, da = false;
    for (int i = 0; i < 3 && !da; i++) { Wire.beginTransmission(0x3C); da = Wire.endTransmission() == 0; }
    bild.sieht(da);
    if (da && !vorher && bild.fehlte) { oled.begin(); oled.setPowerSave(0); }   // war stromlos: neu einrichten
    fuehler.sieht(FlitziSinne::frisch() || FlitziSinne::antwortet());   // kommen Werte, muss ihn keiner fragen
    ort.sieht(!FlitziEmpfang::still(ms));
    if (fuehler.da && !FlitziSinne::sensorDa && ms - gesucht > 3000) { gesucht = ms; FlitziSinne::start(bno, true); }   // beim Einschalten war er nicht da
  }
  suche.weiter(i2cRuf);
  if (ms - gemeldet >= 300) {
    gemeldet = ms;
    int sensor = !fuehler.da ? 0 : (!FlitziSinne::sensorDa || FlitziSinne::schweigt() ? 1 : 2);
    int empfang = !ort.da ? 0 : (ms - satzZeit > 3500 ? 1 : 2);
    char gerufen[128], t[440];
    suche.json(gerufen, sizeof gerufen);
    snprintf(t, sizeof t, "{\"d\":[%d,%d],\"s\":[%d,%d],\"g\":%.1f,\"n\":%d,\"p\":[%d,%d],\"ort\":%d,\"sat\":%d,\"k\":[%d,%d],\"m\":[%d,%d],\"u\":%d,\"i\":%s}",
      bild.da, bild.wackler, sensor, fuehler.wackler, schwere, FlitziEinbau::neigung(), empfang, ort.wackler, FlitziSinne::ortBekannt(gps), FlitziEmpfang::gehoert(ms),
      startKnopf.stand(ms), stoppKnopf.stand(ms), speicherOk, speicherOk ? (int)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024) : 0, esp_reset_reason() == ESP_RST_BROWNOUT, gerufen);
    FlitziTest::melde(t);
  }
  oled.clearBuffer();
  FlitziZeichen::test(oled, stoppKnopf.unten, startKnopf.unten, ms);
  if (bild.da) oled.sendBuffer();                   // ohne Display würde jedes Bild lange warten
  FlitziWeb::schirm(oled.getBufferPtr());
}
