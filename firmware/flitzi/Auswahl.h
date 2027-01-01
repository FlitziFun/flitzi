// Was machen wir heute? Die Aktivität wechseln und am Gerät durch die Auswahl blättern.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Was machen wir heute? Bleibt gespeichert, bis jemand etwas anderes wählt.
// Die acht Spiele Stopptanz, Knopf-Duell, Flitzi sagt, Eckenjagd, Labyrinth, Krümeljagd, Pistenflitzer und „Hopp, Flitzi!“, Wetter und Forscher-Werkzeuge: gewählt und verlassen
void spielAnfang() {
  if (womit == TANZ || womit == KRUEMEL || womit == HOPP) { FlitziKlavier::mit(FlitziStimme::dazu); FlitziKlavier::start(ton); }
  FlitziKlavier::laut(1);
  if (womit == DUELL) FlitziDuell::an();
  if (womit == WETTER) FlitziWetter::an();
  if (womit == FORSCHEN) FlitziForschen::an(millis());
  forschenZeigen();
  if (womit == KUGEL) FlitziKugel::an(speicher.getUChar("kugel", 0) + 1);
  if (womit == KRUEMEL) FlitziKruemel::an(speicher.getUChar("kruemel", 0) + 1);
  if (womit == PISTE) FlitziPiste::an(speicher.getUInt("piste", 0));
  if (womit == HOPP) FlitziHopp::an(speicher.getUInt("hopp", 0));
  spielWert();
}
void spielEnde() {
  if (FlitziTanz::laeuft() || FlitziKruemel::laeuft() || FlitziHopp::laeuft()) FlitziKlavier::stopp();
  FlitziKruemel::stopp(); FlitziStimme::verleihe(false);
  FlitziTanz::aus(); FlitziDuell::aus(); FlitziSagt::stopp(); FlitziEcken::vergiss(); FlitziKugel::stopp(); FlitziPiste::stopp(); FlitziHopp::stopp();
  FlitziForschen::aus();
}
bool spielLaeuft() {
  return (womit == TANZ && FlitziTanz::laeuft()) || (womit == DUELL && FlitziDuell::laeuft()) || (womit == SAGT && FlitziSagt::laeuft()) || (womit == ECKEN && FlitziEcken::laeuft()) || (womit == KUGEL && FlitziKugel::laeuft()) || (womit == KRUEMEL && FlitziKruemel::laeuft()) || (womit == PISTE && FlitziPiste::laeuft()) || (womit == HOPP && FlitziHopp::laeuft()) || (womit == FORSCHEN && FlitziForschen::misst(millis()));
}

void aktivitaet(int neu) {
  fahrtEnde(); start.erinnert = false;
  if (womit == SCHATZ && neu != SCHATZ) FlitziSchatz::aus();
  if (womit != SCHATZ) rekordPruefen();   // eine laufende Fahrt gehört noch zum alten Fahrzeug
  womit = neu; top = 0; buckel = 0; schritte = 0;
  mess = FlitziFelder::Mess(); fahrtSekunden = 0;
  runde = FlitziTrampolin::Runde(); zurufAb = 0;
  rekordLaden(); felderZeigen();
  FlitziKartoffel::bereit();
  FlitziQuizSpiel::aus();
  FlitziMetronom::aus();
  FlitziBlitzer::aus();
  FlitziEi::aus();
  spielEnde();
  speicher.putInt("akt3", womit);
  FlitziWeb::waehle(womit);
  FlitziWeb::werteLeeren();
  if (womit == QUIZ) FlitziQuizSpiel::an(ton);
  if (womit == METRONOM) FlitziMetronom::an(ton);
  if (womit == BLITZER) FlitziBlitzer::an(speicher);
  if (womit == EIERLAUF) eierlaufWert();
  spielAnfang();
  if (womit == SCHATZ) FlitziSchatz::an();
  FlitziGesicht::aktivitaet(FAHRZEUG[womit]);
  FlitziStimme::lautstaerke(tonJetzt());
  if (womit == REITEN) FlitziWeb::sage("Beim Reiten bin ich still, damit das Pferd nicht erschrickt.");
  FlitziGesicht::spiele(FAHRZEUG[womit], 3500);     // zeigt gleich, was er jetzt macht
  FlitziStimme::sage(FlitziStimme::JA);
}

// Die Auswahl: rechts neben Flitzi steht, was dran ist. Beim Einschalten und nach einem kurzen Druck auf den Stoppknopf.
// Sie bleibt offen, bis der Startknopf drückt. Nur ohne Stoppknopf geht es nach einer Weile von selbst weiter: Da blättert der Startknopf.
const unsigned long WAHL = 5000;                    // so lange wartet er dann auf den nächsten Druck
// Reihenfolge in der Auswahl: hinter dem Labyrinth Krümeljagd, Pistenflitzer und „Hopp, Flitzi!“, dann die Schatzsuche, Wetter und Forscher-Werkzeuge.
// Die Nummern bleiben dabei, wie sie sind: Sie stehen so in den Fahrten und in den gespeicherten Lieblingen.
int platz(int nr) { return nr == KRUEMEL ? KUGEL : nr == PISTE ? KUGEL + 1 : nr == HOPP ? KUGEL + 2 : nr == SCHATZ ? KUGEL + 3 : nr >= WETTER ? nr + 3 : nr - (nr > SCHATZ); }
int anPlatz(int p) { return p == KUGEL ? KRUEMEL : p == KUGEL + 1 ? PISTE : p == KUGEL + 2 ? HOPP : p == KUGEL + 3 ? SCHATZ : p > KUGEL ? p - 3 : p + (p >= SCHATZ); }
bool dabei(int p) { return anPlatz(p) == womit || lieblinge >> anPlatz(p) & 1; }   // was am Handy gewählt wurde, steht auch dabei
void auswahlText() {
  auto zeile = [](int y, const char* t) { oled.drawUTF8(97 - oled.getUTF8Width(t) / 2, y, t); };
  oled.setFont(u8g2_font_helvB08_tf);              // mit Umlauten, für die Krümeljagd
  const bool bild = womit == SCHATZ || womit == EIERLAUF;   // Kiste und Ei sind höher als das Wort „Heute:“
  const int punkteY = bild ? 50 : 42;
  if (womit == SCHATZ) FlitziSchatz::kiste(oled, 77, 10); else if (womit == EIERLAUF) FlitziEi::bildchen(oled, 77, 10); else zeile(22, vorweg());
  zeile(bild ? 46 : 35, AKTIVITAET[womit]);
  int alle, hier;
  FlitziLiebling::punkte(platz(womit), AKTIVITAETEN, dabei, alle, hier);
  int weit = alle > 8 ? 56 / (alle - 1) : 7;         // bis acht Punkte passen bequem hin
  for (int i = 0; i < alle; i++) { int x = 97 - (alle - 1) * weit / 2 + i * weit; if (i == hier) oled.drawDisc(x, punkteY, 2); else oled.drawPixel(x, punkteY); }
  oled.setFont(u8g2_font_5x7_tr);
  oled.setDrawColor(0); oled.drawBox(63, 54, 65, 10); oled.setDrawColor(1);   // damit die Piste nicht durch die Schrift läuft
  if (!stoppDa) { zeile(62, "Knopf: weiter"); return; }
  oled.drawBox(64, 57, 5, 5); oled.drawStr(73, 62, "weiter");
  oled.drawTriangle(106, 56, 106, 63, 110, 59); oled.drawStr(113, 62, "los");
}
void auswahlAuf(bool ton) {
  waehltAb = millis() | 1; heuteAb = 0; zeichen = FlitziZeichen::KEINS;
  FlitziGesicht::spiele(FAHRZEUG[womit], WAHL + 500);
  if (ton) FlitziStimme::sage(FlitziStimme::FRAGE);
}
void auswahlOffen() {                               // in jedem loop()
  static unsigned long gespielt = 0;
  if (!waehltAb) return;
  if ((long)(millis() - waehltAb) < (long)WAHL) { gespielt = waehltAb; return; }
  if (!stoppDa) { auswahlZu(); return; }
  if (millis() - gespielt < WAHL || startbild || FlitziGesicht::schlaeftSeit()) return;
  gespielt = millis(); FlitziGesicht::spiele(FAHRZEUG[womit], WAHL + 500);   // Flitzi zeigt weiter, was dran ist
}
bool auswahlZuSehen() { return waehltAb && !uhrZuSehen() && !FlitziGesicht::schlaeftSeit(); }
void auswahlWeiter() {
  losSeit = millis();
  aktivitaet(anPlatz(FlitziLiebling::weiter(platz(womit), AKTIVITAETEN, dabei)));
  waehltAb = millis() | 1; zeichen = FlitziZeichen::KEINS;
  FlitziGesicht::spiele(FAHRZEUG[womit], WAHL + 500);
}
void auswahlZu() { waehltAb = 0; start.erinnert = false; FlitziStimme::sage(FlitziStimme::JA); }
