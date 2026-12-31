// FlitziSuchruf: „Wo bist du?“ über Funk. Der Empfangs-Flitzi fragt, der gemeinte Flitzi macht sich bemerkbar und antwortet.
//
//   FlitziSuchruf::start(nummer);                      // in setup(): die letzten vier Stellen seiner Gerätenummer
//   switch (FlitziSuchruf::lauf(ms, darf, sucht)) …    // in loop(): AN, AUS oder NICHTS. darf: gerade passt es, sucht: er macht schon Lärm
//   FlitziSuchruf::hierBin(ms, team);                  // im Klassen-Modus in loop(): sagt alle paar Sekunden nur seine Teamnummer
//   FlitziSuchruf::vorbei(ms, vonHand);                // der Lärm ist zu Ende. vonHand: Jemand hat am Flitzi gedrückt
//
// Der Funk ist offen, jeder könnte so einen Ruf verschicken. Darum kann niemand Flitzi dauernd piepen lassen: Ein Ruf gilt
// nur LAENGE lang, danach ist PAUSE. Wer den Lärm GENUG-mal kurz hintereinander am Flitzi wegdrückt, hat für RUHE keinen mehr.
#pragma once
#include <stdint.h>
#include <string.h>

namespace FlitziSuchruf {
enum Wunsch : uint8_t { NICHTS, AN, AUS };
enum Antwort : uint8_t { RUFT, SPAETER, GEFUNDEN };        // SPAETER: Er ist unterwegs, hat gerade Pause oder will nicht gefunden werden
struct __attribute__((packed)) Frage { char marke[4]; uint16_t wer; uint8_t an; };
struct __attribute__((packed)) Anwesend { char marke[4]; uint8_t team; };
struct __attribute__((packed)) Echo { char marke[4]; uint8_t antwort; };
static const char FRAGEN[] = "FLZS", ECHOS[] = "FLZA", ANWESENDE[] = "FLZT";
static const uint32_t LAENGE = 20000, PAUSE = 10000, RUHE = 1800000, KURZ = 600000;
static const int GENUG = 3;

// Wann ein Ruf zählt. Rechnet nur, läuft deshalb auch am Computer
struct Regel {
  uint32_t seit = 0, lang = 0;                              // Pause seit wann und wie lange
  uint32_t erster = 0; int gedrueckt = 0;                   // so oft hat jemand seit „erster“ am Flitzi gedrückt
  bool frei(uint32_t ms) const { return !lang || ms - seit >= lang; }
  void vorbei(uint32_t ms, bool vonHand) {
    seit = ms; lang = PAUSE;
    if (!vonHand) return;
    if (!gedrueckt || ms - erster > KURZ) { erster = ms; gedrueckt = 0; }
    if (++gedrueckt >= GENUG) { lang = RUHE; gedrueckt = 0; }
  }
};
}  // namespace FlitziSuchruf

#ifdef ARDUINO
#include "FlitziFunk.h"
namespace FlitziSuchruf {
namespace intern {
static QueueHandle_t post = nullptr;
static uint16_t ich = 0;
static Regel regel;
static bool ueberFunk = false;                              // diesen Lärm hat ein Ruf über Funk ausgelöst

inline void gehoert(const uint8_t* d, int n, int) {         // läuft in der WLAN-Aufgabe: nur einwerfen
  Frage f;
  if (n != sizeof f) return;
  memcpy(&f, d, sizeof f);
  if (f.wer == ich) xQueueSend(post, &f.an, 0);
}
inline void antworte(Antwort a) {
  Echo e;
  memcpy(e.marke, ECHOS, 4); e.antwort = a;
  FlitziFunk::sende(&e, sizeof e);
}
}  // namespace intern

inline void start(uint16_t nummer) {
  using namespace intern;
  if (post) return;
  ich = nummer;
  post = xQueueCreate(8, sizeof(uint8_t));
  FlitziFunk::hoere(FRAGEN, gehoert);
}

// Der Empfänger fragt mehrmals, bis er eine Antwort hört. Darum bekommt jede Frage eine, auch wenn er schon ruft
inline Wunsch lauf(uint32_t ms, bool darf, bool sucht) {
  using namespace intern;
  FlitziFunk::start();                                      // zuhören, auch wenn er sonst gerade nichts funkt
  uint8_t an;
  if (!post || xQueueReceive(post, &an, 0) != pdTRUE) return NICHTS;
  xQueueReset(post);
  if (!an) { antworte(GEFUNDEN); return sucht && ueberFunk ? AUS : NICHTS; }
  if (sucht) { antworte(RUFT); return NICHTS; }
  if (!darf || !regel.frei(ms)) { antworte(SPAETER); return NICHTS; }
  ueberFunk = true;
  antworte(RUFT);
  return AN;
}
inline void hierBin(uint32_t ms, int team) {
  static uint32_t naechster = 0;
  if ((int32_t)(ms - naechster) < 0) return;
  naechster = ms + 2000 + esp_random() % 1500;              // nicht im Takt, sonst rufen zwei immer gleichzeitig
  Anwesend a;
  memcpy(a.marke, ANWESENDE, 4); a.team = team;
  FlitziFunk::sende(&a, sizeof a);
}
inline bool perFunk() { return intern::ueberFunk; }
inline void vorbei(uint32_t ms, bool vonHand) {
  using namespace intern;
  if (vonHand) antworte(GEFUNDEN);
  if (ueberFunk) regel.vorbei(ms, vonHand);
  ueberFunk = false;
}
}  // namespace FlitziSuchruf
#endif
