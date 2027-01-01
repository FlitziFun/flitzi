// FlitziKlassenruf: Die Lehrkraft öffnet, startet und hält am Laptop ein Werkzeug für alle Flitzis der Klasse. Der Empfangs-Flitzi
// ruft es über Funk, jeder Flitzi im Klassen-Modus macht mit und sagt zurück, was er gerade offen hat.
//
//   FlitziKlassenruf::start();                                 // in setup()
//   FlitziKlassenruf::Ruf r; if (FlitziKlassenruf::da(r, code, ms)) …   // in loop(): ein neuer Wunsch. code 0: nicht in der Klasse
//   if (FlitziKlassenruf::stumm(ms)) …                         // Die Lehrkraft hat die Töne ausgeschaltet
//   FlitziKlassenruf::melde(ms, code, team, werkzeug, schritt);   // in loop(): was er gerade offen hat
//
// Es zählen nur Rufe mit dem Code, der am Flitzi beim Klassen-Modus eingetippt ist. Zu Hause hört er auf niemanden.
// Verschlüsselt ist das nicht. Mehr als messen und still sein kann man damit aber nicht auslösen.
#pragma once
#include <stdint.h>
#include <string.h>

namespace FlitziKlassenruf {
enum Tun : uint8_t { NICHTS, OEFFNE, STARTE, HALTE };         // NICHTS: Nur das mit den Tönen gilt
struct __attribute__((packed)) Ruf { char marke[4]; uint16_t code, nr; uint8_t tun, werkzeug, stumm; };   // werkzeug wie in FlitziForschen.h
struct __attribute__((packed)) Lage { char marke[4]; uint16_t code; uint8_t team, werkzeug, schritt; };   // schritt wie in FlitziForschen.h
static const char RUFE[] = "FLZK", LAGEN[] = "FLZL";
static const int OFT = 12;                                    // so oft geht jeder Wunsch hinaus, denn auf Rufe an alle antwortet keiner
static const uint32_t TAKT = 80, ERINNERE = 3000;             // sind die Töne aus, sagt er das immer wieder, auch für Flitzis, die später kommen
static const uint32_t STUMM_BIS = 60000;                      // so lange nach dem letzten Ruf bleibt er still, danach ist die Stunde wohl vorbei

// Was von den vielen Rufen zählt. Rechnet nur, läuft deshalb auch am Computer
class Ohr {
  uint16_t letzte = 0; bool kennt = false;
  bool still = false; uint32_t stillSeit = 0;                 // Töne aus, zuletzt gehört um

 public:
  void vergiss() { kennt = still = false; }
  // true: ein Wunsch, den er noch nicht hatte
  bool neu(const Ruf& r, uint32_t ms) {
    still = r.stumm; stillSeit = ms;
    if (r.tun == NICHTS || (kennt && r.nr == letzte)) return false;
    letzte = r.nr; kennt = true;
    return true;
  }
  bool stumm(uint32_t ms) const { return still && ms - stillSeit < STUMM_BIS; }
};
}  // namespace FlitziKlassenruf

#ifdef ARDUINO
#include "FlitziFunk.h"
namespace FlitziKlassenruf {
namespace intern {
static QueueHandle_t post = nullptr;
static Ohr ohr;
static uint32_t naechste = 0;                                 // dann sagt er wieder, was er offen hat

inline void gehoert(const uint8_t* d, int n, int) {           // läuft in der WLAN-Aufgabe: nur einwerfen
  Ruf r;
  if (n != sizeof r) return;
  memcpy(&r, d, sizeof r);
  xQueueSend(post, &r, 0);
}
}  // namespace intern

inline void start() {
  if (intern::post) return;
  intern::post = xQueueCreate(8, sizeof(Ruf));
  FlitziFunk::hoere(RUFE, intern::gehoert);
}
inline bool da(Ruf& r, uint16_t code, uint32_t ms) {
  using namespace intern;
  if (!code) ohr.vergiss();
  while (post && xQueueReceive(post, &r, 0) == pdTRUE) {
    if (!code || r.code != code || !ohr.neu(r, ms)) continue;
    naechste = ms + esp_random() % 300;                       // gleich antworten, aber nicht alle zugleich
    return true;
  }
  return false;
}
inline bool stumm(uint32_t ms) { return intern::ohr.stumm(ms); }
inline void melde(uint32_t ms, uint16_t code, int team, int werkzeug, int schritt) {
  if (!code || (int32_t)(ms - intern::naechste) < 0) return;
  intern::naechste = ms + 2000 + esp_random() % 1500;
  Lage l;
  memcpy(l.marke, LAGEN, 4); l.code = code; l.team = team; l.werkzeug = werkzeug; l.schritt = schritt;
  FlitziFunk::sende(&l, sizeof l);
}
}  // namespace FlitziKlassenruf
#endif
