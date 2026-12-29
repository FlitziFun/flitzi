// FlitziQuizSpiel: das Song-Quiz als Spiel im Tacho-Programm, nur mit euren eigenen Liedern (FlitziListe.h)
//
// Flitzi piept ein Lied. Wer es erkennt, drückt den Knopf und hat 5 Sekunden für Titel und Sänger.
//   FlitziQuizSpiel::an(ton); FlitziQuizSpiel::aus();   // Spiel gewählt oder verlassen
//   FlitziQuizSpiel::halt();                            // Runde abbrechen, Ton aus
//   FlitziQuizSpiel::knopf(gedrueckt);                  // bei jedem Drücken und Loslassen
//   FlitziQuizSpiel::takt();                            // in loop()
//   FlitziQuizSpiel::zeichne(oled, millis());           // statt des Tachos
// Nach <U8g2lib.h> und <FlitziListe.h> einbinden.
#pragma once
#include <Arduino.h>
#include <ESP_I2S.h>
#include <FlitziKlavier.h>
#include <FlitziMelodie.h>
#include "FlitziQuiz.h"

namespace FlitziQuizSpiel {
namespace intern {
enum Phase { BEREIT, RATEN, COUNTDOWN, LOESUNG };
static const unsigned long BEDENKZEIT = 5000;
static const int MAX_LIEDER = 400;
static Phase phase = BEREIT;
static bool aktiv = false;
static unsigned long seit = 0, stille = 0, gedruecktAb = 0;
static String lieder;                               // nur im Speicher, solange gespielt wird
static uint16_t anfang[MAX_LIEDER];                 // wo jedes Lied im Text anfängt, gemischt
static int anzahl = 0, naechstes = 0, runde = 1, durchgang = 0, puffer = 0, tempo = 100;
static char titel[96], saenger[96], noten[2][2400]; // zwei Puffer: Der Ton liest vielleicht noch im alten

static void neuePhase(Phase p) { phase = p; seit = millis(); stille = 0; }

static void mischen() {                             // alle Lieder mit Melodie suchen und mischen
  anzahl = naechstes = 0;
  const char* text = lieder.c_str();
  for (const char* p = text; *p && anzahl < MAX_LIEDER;) {
    bool melodie = FlitziMelodie::lies(p, titel, saenger, sizeof titel);
    if (*titel && melodie) anfang[anzahl++] = p - text;
    p += strcspn(p, "\n");
    if (*p) p++;
  }
  for (int i = anzahl - 1; i > 0; i--) { int j = random(i + 1); uint16_t t = anfang[i]; anfang[i] = anfang[j]; anfang[j] = t; }
}

static void naechsteRunde() {
  FlitziKlavier::stopp();
  neuePhase(BEREIT);
  if (naechstes >= anzahl) mischen();               // alle waren dran: neu mischen
  *titel = *saenger = 0;
  if (anzahl) {
    const char* z = lieder.c_str() + anfang[naechstes++];
    FlitziMelodie::lies(z, titel, saenger, sizeof titel);
    puffer = 1 - puffer;
    FlitziMelodie::melodie(z, noten[puffer], sizeof noten[0], tempo);
  }
  FlitziWeb::wert("Runde", String(runde));
  FlitziWeb::wert("Lieder", String(anzahl));
}

static void laden() { lieder = FlitziListe::alle(); runde = 1; anzahl = naechstes = 0; naechsteRunde(); }
}  // namespace intern

inline void an(I2SClass& ton) {
  static bool gestartet = false;
  if (!gestartet) { gestartet = true; FlitziKlavier::start(ton); }
  intern::aktiv = true; intern::gedruecktAb = 0;
  FlitziListe::neu();
  intern::laden();
}
inline bool laeuft() { return intern::aktiv && (intern::phase == intern::RATEN || intern::phase == intern::COUNTDOWN); }
inline void halt() {
  if (!intern::aktiv) return;
  if (intern::phase == intern::RATEN || intern::phase == intern::COUNTDOWN) { FlitziKlavier::stopp(); intern::neuePhase(intern::BEREIT); }
  intern::gedruecktAb = 0;
}
inline void aus() {
  if (!intern::aktiv) return;
  halt();
  FlitziKlavier::stopp();
  intern::aktiv = false; intern::anzahl = 0;
  intern::lieder = String();
}

inline void knopf(bool gedrueckt) {                 // beim Raten zählt schon das Drücken, sonst das Loslassen
  using namespace intern;
  if (gedrueckt) {
    gedruecktAb = 0;
    if (phase == RATEN) { neuePhase(COUNTDOWN); FlitziKlavier::spiele("[C] C6:4 C6:4 C6:4 C6:4 C6:4 [G] G6:4", 60); }   // jede Sekunde ein Ton
    else if (phase != COUNTDOWN) gedruecktAb = millis() | 1;
    return;
  }
  bool kurz = gedruecktAb && millis() - gedruecktAb < 2000;
  gedruecktAb = 0;
  if (!kurz) return;
  if (phase == LOESUNG) { runde++; naechsteRunde(); }
  else if (phase == BEREIT && anzahl) { neuePhase(RATEN); durchgang = 0; FlitziKlavier::spiele(noten[puffer], tempo); }
}

inline void takt() {
  using namespace intern;
  if (!aktiv) return;
  if (FlitziListe::neu()) laden();                  // am Handy gespeichert
  if (phase == RATEN && !FlitziKlavier::spielt()) { // keiner drückt: nach einer Pause noch einmal von vorn
    if (!stille) stille = millis();
    if (durchgang >= 9) neuePhase(BEREIT);          // zehnmal gespielt und niemand da: Schluss, dann kann er schlafen
    else if (millis() - stille > 1500) { stille = 0; durchgang++; FlitziKlavier::spiele(noten[puffer], tempo); }
  } else if (phase == COUNTDOWN && millis() - seit >= BEDENKZEIT) {
    neuePhase(LOESUNG);
    FlitziWeb::sage(String("Das war: ") + titel + (*saenger ? String(" von ") + saenger : String("")));
  }
}

template <class OLED> void zeichne(OLED& d, uint32_t ms) {
  using namespace intern;
  if (phase == BEREIT && !anzahl) FlitziQuiz::hinweis(d, ms, "Noch keine Lieder.", "Handy: Unsere Lieder");
  else if (phase == BEREIT) FlitziQuiz::bereit(d, ms, runde, "Unsere Lieder");
  else if (phase == RATEN) FlitziQuiz::raten(d, ms, FlitziKlavier::anschlaege(), FlitziKlavier::fortschritt(), durchgang, stille);
  else if (phase == COUNTDOWN) { unsigned long um = millis() - seit; FlitziQuiz::countdown(d, ms, um < BEDENKZEIT ? BEDENKZEIT - um : 0); }
  else FlitziQuiz::loesung(d, titel, saenger);
}
}  // namespace FlitziQuizSpiel
