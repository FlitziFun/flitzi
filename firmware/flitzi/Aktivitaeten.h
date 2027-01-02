// Welche Aktivitäten es gibt, in der Reihenfolge ihrer Nummern, und was bei jeder gilt: Spiel oder Fahrt, ab welchem Tempo er unterwegs ist, wann Rast ist.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht.
#pragma once

const FlitziGesicht::Szene FAHRZEUG[] = { FlitziGesicht::RODELN, FlitziGesicht::DOWNHILL, FlitziGesicht::PUMPTRACK, FlitziGesicht::SEIFENKISTE, FlitziGesicht::KARTE, FlitziGesicht::EINRAD,
  FlitziGesicht::SKI, FlitziGesicht::WANDERN, FlitziGesicht::RENNEN, FlitziGesicht::INLINER, FlitziGesicht::ABENTEUER, FlitziGesicht::RCAUTO, FlitziGesicht::REITEN, FlitziGesicht::SEGELN, FlitziGesicht::SCHNEESCHUH, FlitziGesicht::EISLAUFEN, FlitziGesicht::TRAMPOLIN, FlitziGesicht::TANZEN, FlitziGesicht::TANZEN, FlitziGesicht::TANZEN, FlitziGesicht::TANZEN, FlitziGesicht::TANZEN,
  FlitziGesicht::TANZEN, FlitziGesicht::TANZEN, FlitziGesicht::TANZEN, FlitziGesicht::TANZEN, FlitziGesicht::TANZEN, FlitziGesicht::WINKEN, FlitziGesicht::WINKEN, FlitziGesicht::TANZEN, FlitziGesicht::RODELN, FlitziGesicht::TANZEN };
const int SCHATZ = 4;                               // zu Fuß: Pfeil statt Tacho, kein Tempo-Rekord
const int EINRAD = 5, SKI = 6, WANDERN = 7, LAUFEN = 8, INLINER = 9, ABENTEUER = 10;
const int RCAUTO = 11;
const int REITEN = 12;                             // Pferde erschrecken leicht: Da ist Flitzi still, und es gibt keinen Tempo-Rekord
const int SEGELN = 13;
const int SCHNEESCHUH = 14, EISLAUFEN = 15;        // wie Wandern und wie Inlineskaten
const int TRAMPOLIN = 16;                          // zählt Sprünge, ohne GPS (FlitziTrampolin.h)
const int KARTOFFEL = 17;                          // kein Tacho und kein Logbuch: die Box ist die Kartoffel
const int QUIZ = 18;                               // auch ohne Tacho und Logbuch
const int METRONOM = 19;                           // ebenso
const int BLITZER = 20;                            // Flitzi bleibt draußen und stoppt mit dem Startknopf
const int EIERLAUF = 21;                           // das Ei rollt im Löffel, jeder Schritt lässt es wackeln
const int TANZ = 22, DUELL = 23, SAGT = 24, ECKEN = 25, KUGEL = 26;   // siehe spiel()
const int WETTER = 27;                             // kein Spiel: Der Startknopf blättert durch fünf Bilder
const int FORSCHEN = 28;                           // misst für Experimente (FlitziForschen.h), ohne Logbuch und Rekord
const int KRUEMEL = 29, PISTE = 30, HOPP = 31;     // wieder Spiele
const char* const AKTIVITAET[] = { "Schlitten", "Downhill", "Pumptrack", "Seifenkiste", "Schatzsuche", "Einrad", "Skifahren", "Wandern", "Laufen", "Inliner", "Abenteuer", "RC-Auto", "Reiten", "Segeln", "Schneeschuh", "Eislaufen", "Trampolin", "Kartoffel", "Song-Quiz", "Metronom", "Blitzer", "Eierlauf",
  "Stopptanz", "Knopf-Duell", "Flitzi sagt", "Eckenjagd", "Labyrinth", "Wetter", "Werkzeuge", "Krümeljagd", "Pistenflitzer", "Hopp, Flitzi!" };
const int AKTIVITAETEN = 32;                       // ein neues Spiel bekommt die nächste Nummer, hier und in den beiden Listen oben
static_assert(sizeof FAHRZEUG / sizeof FAHRZEUG[0] == AKTIVITAETEN && sizeof AKTIVITAET / sizeof AKTIVITAET[0] == AKTIVITAETEN, "In FAHRZEUG oder AKTIVITAET fehlt eine Aktivität");
static_assert(AKTIVITAETEN <= FlitziLiebling::HOECHSTENS, "So viele Lieblinge kann die Handy-Seite nicht");
// In dieser Reihenfolge blättert man am Gerät. Die Nummern bleiben dabei, wie sie sind: Sie stehen so in den Fahrten und in den gespeicherten Lieblingen.
constexpr int REIHENFOLGE[] = { 0, 1, 2, 3, EINRAD, SKI, WANDERN, LAUFEN, INLINER, ABENTEUER, RCAUTO, REITEN, SEGELN, SCHNEESCHUH, EISLAUFEN, TRAMPOLIN, KARTOFFEL, QUIZ, METRONOM, BLITZER, EIERLAUF, TANZ, DUELL, SAGT, ECKEN, KUGEL, KRUEMEL, PISTE, HOPP, SCHATZ, WETTER, FORSCHEN };
static_assert(FlitziLiebling::jedeEinmal(REIHENFOLGE, AKTIVITAETEN), "In REIHENFOLGE fehlt eine Aktivität, oder eine steht doppelt da");
bool ohneFahrt() { return womit >= KARTOFFEL; }    // die Spiele, das Wetter und das Forschen
// Durch diese blättert man am Gerät, am Handy lassen sie sich ändern: Schlitten, Downhill, Schatzsuche, Wandern, Eierlauf, Stopptanz, Flitzi sagt, Wetter, Forscher-Werkzeuge
const uint64_t LIEBLINGE = 1ULL << 0 | 1ULL << 1 | 1ULL << SCHATZ | 1ULL << WANDERN | 1ULL << EIERLAUF | 1ULL << TANZ | 1ULL << SAGT | 1ULL << WETTER | 1ULL << FORSCHEN;
uint64_t lieblinge = LIEBLINGE;
const char* vorweg() { return womit == FORSCHEN ? "Forscher-" : ohneFahrt() && womit != WETTER ? "Spiel:" : "Heute:"; }
bool wandert() { return womit == WANDERN || womit == SCHNEESCHUH; }
bool mitSchritten() { return wandert() || womit == LAUFEN || womit == ABENTEUER; }
long schritte = 0;                                 // seit dem Start der Fahrt, zählt der Bewegungssensor selbst
unsigned long letzterSchritt = 0;
bool gehtGerade() { return letzterSchritt && millis() - letzterSchritt < 4000; }
bool zuFuss() { return wandert() || womit == LAUFEN || (womit == ABENTEUER && gehtGerade()); }   // jeder Schritt rüttelt: Buckel und Sprünge zählen nicht
bool huepft() { return zuFuss() || womit == REITEN || womit == SEGELN || womit == TRAMPOLIN; }   // jeder Schritt vom Pferd und jede Welle auch, auf dem Trampolin zählt er selbst
FlitziGangart::Erkenner gang;                       // Schritt, Trab oder Galopp?
int gangart = 0, schraegSekunde = 0;
FlitziTrampolin::Zaehler huepfer;                   // Trampolin: zählt die Landungen
FlitziTrampolin::Runde runde;                       // Sprünge und Serie, seit dem Start
int huepfSekunde = 0;
String zuruf; unsigned long zurufAb = 0;            // „25 am Stück!“ unter der großen Zahl
void rufe(const String& t) { zuruf = t; zurufAb = millis() | 1; }
bool springt() { return womit == TRAMPOLIN && huepfer.springt(millis()); }
FlitziNeigung::Messer neigung;                      // wie schräg das Boot liegt, seit dem Start
float losAb() { return wandert() || womit == ABENTEUER || womit == REITEN || womit == SEGELN ? 3 : (womit == EINRAD ? 4 : (womit == LAUFEN ? 5 : 6)); }          // schneller als das: er ist unterwegs
float stehtUnter() { return wandert() || womit == ABENTEUER || womit == REITEN || womit == SEGELN ? 1.5 : (womit == EINRAD ? 2 : (womit == LAUFEN ? 3 : 4)); }   // langsamer als das: er steht
unsigned long pausenzeit() { return wandert() || womit == ABENTEUER || womit == SEGELN ? 300000 : (womit == LAUFEN || womit == INLINER || womit == EISLAUFEN || womit == REITEN ? 60000 : womit == TRAMPOLIN ? 30000 : 20000); }   // so lange stehen: Rast
unsigned long vorlauf() { return womit < SCHATZ || womit == EINRAD || womit == SKI || womit == INLINER || womit == EISLAUFEN || womit == REITEN || womit == SEGELN || womit == TRAMPOLIN ? 5000 : 0; }   // da braucht man beide Hände: Countdown vor dem Start
unsigned long punktAlle() { return wandert() ? 5000 : (womit == ABENTEUER || womit == SEGELN ? 2000 : 1000); }   // so oft ein Punkt ins Logbuch, eine Wanderung dauert Stunden
