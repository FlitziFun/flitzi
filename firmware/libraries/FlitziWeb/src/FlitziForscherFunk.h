// FlitziForscherFunk: was Flitzis beim Forschen funken: Messrufe für „Funk“ und Wörter für den Geheimcode.
//
//   FlitziForscherFunk::start();                       // in setup()
//   FlitziForscherFunk::messen(true);                  // ruft zehnmal in der Sekunde, der andere misst, wie viel ankommt
//   FlitziForscherFunk::schicke("IOLWCL", team);       // Ein Wort an alle, die gerade den Geheimcode offen haben
//   FlitziForscherFunk::Paket p; int dbm;
//   while (FlitziForscherFunk::da(p, dbm)) …           // in loop()
//
// Es geht nur hinaus, was jemand eintippt, dazu die Teamnummer und eine Zahl, die bei jedem Einschalten neu gewürfelt wird.
#pragma once
#include "FlitziFunk.h"

namespace FlitziForscherFunk {
enum Art : uint8_t { MESSRUF, WORT };
struct __attribute__((packed)) Paket { char marke[4]; uint32_t id; uint8_t team, art, nr; char text[25]; };

namespace intern {
static const char MARKE[] = "FLZF";
static const int TAKT = 100, OFT = 5;                   // Ein Wort geht fünfmal hinaus, falls eins verloren geht
struct Gehoert { Paket paket; int8_t dbm; };
static QueueHandle_t post = nullptr;
static Paket mein = {};
static bool misst = false;
static int nochmal = 0;

inline void gehoert(const uint8_t* d, int n, int dbm) {
  if (n != sizeof(Paket)) return;
  Gehoert g;
  memcpy(&g.paket, d, sizeof(Paket)); g.dbm = dbm;
  xQueueSend(post, &g, 0);
}
// Jedes Wort kommt mehrmals an, zählt aber nur einmal
inline bool kenntSchon(const Paket& p) {
  static uint64_t letzte[12] = {};
  static int stelle = 0;
  uint64_t wer = (uint64_t)p.id << 8 | p.nr;
  for (uint64_t l : letzte) if (l == wer) return true;
  letzte[stelle] = wer; stelle = (stelle + 1) % 12;
  return false;
}
}  // namespace intern

inline void start() {
  using namespace intern;
  if (post) return;
  post = xQueueCreate(16, sizeof(Gehoert));
  memcpy(mein.marke, MARKE, 4); mein.id = esp_random() | 1;
  FlitziFunk::hoere(MARKE, gehoert);
}
inline void messen(bool an) { intern::misst = an; }
inline void schicke(const char* text, int team) {
  using namespace intern;
  strlcpy(mein.text, text, sizeof mein.text);
  mein.team = team; mein.nr++; nochmal = OFT;
}

// In jedem loop(), solange „Funk“ oder „Geheimcode“ offen ist
inline void lauf() {
  using namespace intern;
  static uint32_t naechster = 0;
  FlitziFunk::start();                                  // zuhören, auch wenn es noch nichts zu senden gibt
  if ((int32_t)(millis() - naechster) < 0 || (!misst && !nochmal)) return;
  naechster = millis() + TAKT - 20 + esp_random() % 40; // nicht im Takt, sonst rufen zwei immer gleichzeitig
  mein.art = nochmal ? WORT : MESSRUF;
  if (nochmal) nochmal--;
  FlitziFunk::sende(&mein, sizeof mein);
}

inline bool da(Paket& p, int& dbm) {
  intern::Gehoert g;
  while (intern::post && xQueueReceive(intern::post, &g, 0) == pdTRUE) {
    g.paket.text[sizeof g.paket.text - 1] = 0;
    if (g.paket.team > 10 || (g.paket.art == WORT && intern::kenntSchon(g.paket))) continue;
    p = g.paket; dbm = g.dbm;
    return true;
  }
  return false;
}
inline void weghoeren() { if (intern::post) xQueueReset(intern::post); }
}  // namespace FlitziForscherFunk
