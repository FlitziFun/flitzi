// Was man am Handy einstellt: Werte auf dem Display, Name, Ton und Rekorde. Dazu, was die Handy-Seite davon anzeigt.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

// Welche Werte auf dem Display stehen: sagt der Handy-Seite, was gewählt ist und was es sonst gibt
void felderZeigen() {
  if (womit == SCHATZ || ohneFahrt()) { FlitziWeb::felder(""); return; }
  String t = "{\"darf\":[";
  for (int f = 0, n = 0; f < FlitziFelder::FELDER; f++) if (FlitziFelder::erlaubt(womit, f)) t += String(n++ ? "," : "") + "[" + String(f) + ",\"" + FlitziFelder::NAME[f] + "\"]";
  t += "],\"haupt\":" + String(felder[womit].haupt) + ",\"neben\":[";
  for (int i = 0; i < 3 && felder[womit].neben[i] != FlitziFelder::LEER; i++) t += String(i ? "," : "") + String(felder[womit].neben[i]);
  if (womit == TRAMPOLIN) t += "],\"sitz\":[" + String(huepfer.amKind ? 1 : 0);
  FlitziWeb::felder(t + "],\"allein\":" + (allein() ? "1}" : "0}"));
}

const float TONSTUFEN[] = {0, 0.2, 0.55, 0.9};      // aus, leise, normal, laut
int tonstufe = 2;
float tonJetzt() { return womit == REITEN || FlitziKlassenruf::stumm(millis()) ? 0 : TONSTUFEN[tonstufe]; }   // Suchen und Selbsttest am Handy sind trotzdem laut

void spielWert();
// Einstellungen von der Handy-Seite: Felder, Name, Ton und Rekorde
void einstellungen() {
  int art, haupt, neben[3];
  if (FlitziWeb::neueFelder(art, haupt, neben) && art >= 0 && art < FlitziFelder::ARTEN) {
    FlitziFelder::Wahl w = FlitziFelder::VOREIN[art];
    if (haupt >= 0) { w.haupt = haupt; for (int i = 0; i < 3; i++) w.neben[i] = neben[i]; }   // -1: wie am Anfang
    felder[art] = FlitziFelder::sauber(art, w);
    speicher.putBytes("felder", felder, sizeof felder);
    felderZeigen();
  }
  int an;
  if (FlitziWeb::neuesAllein(art, an) && art >= 0 && art < FlitziFelder::ARTEN && art != SCHATZ) {
    if (an) alleinBits |= 1UL << art; else alleinBits &= ~(1UL << art);
    speicher.putUInt("allein", alleinBits);
    felderZeigen();
  }
  if (FlitziWeb::neuerSitz(an)) {                   // Trampolin: außen am Rahmen oder am Kind
    huepfer = FlitziTrampolin::Zaehler(); huepfer.amKind = an;
    speicher.putBool("sitz", an);
    felderZeigen();
  }
  String neuerName; int neuerTon;
  if (FlitziWeb::neuesIch(neuerName, neuerTon)) {
    neuerName.trim();
    if (neuerName.length() && neuerName != name) { name = neuerName; speicher.putString("name", name); FlitziWeb::sage("Hallo, " + name + "!"); }
    if (neuerTon >= 0 && neuerTon <= 3) { tonstufe = neuerTon; speicher.putInt("ton", tonstufe); }
    FlitziWeb::ich(name, tonstufe);
    FlitziStimme::lautstaerke(tonJetzt());
    if (womit == REITEN) FlitziWeb::sage("Beim Reiten bin ich still, damit das Pferd nicht erschrickt.");
    FlitziStimme::sage(FlitziStimme::JA);
  }
  if (!abgeschlossen && FlitziWeb::rekordeGewuenscht()) {
    for (int i = 0; i < FlitziFelder::ARTEN; i++) speicher.putFloat(rekordName(i).c_str(), 0);
    speicher.putFloat("blitz", 0);
    speicher.putUChar("eistufe", 0); speicher.putUChar("sagt", 0); speicher.putUChar("kugel", 0); speicher.putUChar("kruemel", 0); speicher.putUInt("piste", 0); speicher.putUInt("hopp", 0);
    if (womit == KUGEL) FlitziKugel::an(1);
    if (womit == KRUEMEL) FlitziKruemel::an(1);
    if (womit == PISTE) FlitziPiste::an(0);
    if (womit == HOPP) FlitziHopp::an(0);
    spielWert();
    if (womit == BLITZER) FlitziBlitzer::an(speicher);
    if (womit == EIERLAUF) eierlaufWert();
    rekord = 0;
    FlitziWeb::sage("Alle Rekorde gelöscht. Auf ein Neues!");
    FlitziStimme::sage(FlitziStimme::TRAURIG);
  }
}

// Flitzi sagt: längste Folge. Labyrinth und Krümeljagd: höchste geschaffte Stufe. Pistenflitzer und Hopp, Flitzi!: die meisten Meter. Alles bleibt ohne Strom gemerkt.
void spielWert() {
  if (womit == SAGT) FlitziWeb::wert("Flitzi sagt", "Rekord " + String(speicher.getUChar("sagt", 0)));
  if (womit == KUGEL) FlitziWeb::wert("Labyrinth", "Stufe " + String(speicher.getUChar("kugel", 0)) + " geschafft");
  if (womit == KRUEMEL) FlitziWeb::wert("Krümeljagd", "Stufe " + String(speicher.getUChar("kruemel", 0)) + " geschafft");
  if (womit == PISTE) FlitziWeb::wert("Pistenflitzer", "Rekord " + String(speicher.getUInt("piste", 0)) + " Meter");
  if (womit == HOPP) FlitziWeb::wert("Hopp, Flitzi!", "Rekord " + String(speicher.getUInt("hopp", 0)) + " Meter");
}

// Sagt der Handy-Seite, was gemessen wird und ob der Klassen-Modus an ist
void forschenZeigen() {
  int nr = FlitziForschen::schritt() == FlitziForschen::WAHL ? -1 : FlitziForschen::werkzeug();
  FlitziWeb::forschen(womit == FORSCHEN, FlitziForschen::team(), nr, FlitziForschen::ohneFlitzi(), FlitziForschen::drehwert());
  FlitziWeb::kompass(FlitziKompass::eingestellt());
}

// Eierlauf: höchste geschaffte Stufe auf der Handy-Seite, dieselbe wie in Mission 6
void eierlaufWert() {
  int s = speicher.getUChar("eistufe", 0);
  FlitziWeb::wert("Eierlauf", s ? "Stufe " + String(s) + " geschafft" : String("noch nicht geschafft"));
}
