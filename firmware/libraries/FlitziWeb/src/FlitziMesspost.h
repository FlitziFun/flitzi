// FlitziMesspost: schickt Messwerte über Funk an genau einen Empfangs-Flitzi, den mit dem eingetippten Code.
//
//   FlitziMesspost::an(0x3C4D);                        // Code vom Empfänger, 0: niemandem etwas schicken
//   FlitziMesspost::lauf(ms);                          // in loop()
//   int32_t w[] = {24};
//   FlitziMesspost::zeige(FlitziMesspost::WINKEL, team, w, 1);      // so steht es gerade, geht etwas verloren, macht das nichts
//   FlitziMesspost::ergebnis(FlitziMesspost::WINKEL, team, w, 1);   // kommt sicher an: Er schickt es, bis der Empfänger es hat
//
// Für eine neue Messung braucht es nur eine neue Zahl in Was und ihre Bedeutung in web/seite/empfaenger-messen.js. Der Empfänger
// reicht alle Zahlen weiter, ohne sie zu kennen, und bleibt deshalb, wie er ist.
//
// Der Code sind die letzten vier Stellen seiner Gerätenummer. Flitzi ruft danach, der Empfänger antwortet mit der ganzen Nummer,
// und ab da gehen die Werte nur noch an ihn. Andere Empfänger bekommen sie nicht. Verschlüsselt sind sie nicht.
// Bevor er seit dem Einschalten einmal geantwortet hat, merkt sich Flitzi nichts: Was zu Hause passiert, kommt nie in die Schule.
#pragma once
#include <stdint.h>
#include <string.h>

namespace FlitziMesspost {
// 0 bis 8 wie die Werkzeuge in FlitziForschen.h. Dahinter steht, was in den Zahlen steckt
enum Was : uint8_t {
  KURVE = 0,       // höchster und tiefster Wert, dann bis zu vier Spalten (tief, hoch), alles in Tausendstel der Schwerkraft
  SCHAUKELUHR = 1, // so oft hin und her, Millisekunden, Millisekunden für einmal
  WINKEL = 2,      // Grad
  MAGNET = 4,      // Mikrotesla, 1: zu stark für den Sensor
  FUNK = 5,        // dBm, 1: gerade ist er zu hören, die letzten vier Stellen seiner Nummer (nach Version 1.11, 0: unbekannt)
  SCHALL = 8,      // Meter, Millisekunden: ein Schlag
  WEG = 20,        // Meter, Schritte, Sekunden
  TEMPO = 21,      // Zehntel km/h: jetzt und Top
   GEBLITZT = 22,   // Zehntel km/h, Meter, Millisekunden
  BREITE = 23,     // sechs Ziffern hinter dem Komma vom Breitengrad. Die Grad davor bleiben hier, damit niemand den Ort erfährt
  SONNE = 24       // Aufgang und Untergang in Minuten seit Mitternacht
};
static const int WERTE = 10;
struct __attribute__((packed)) Messung { char marke[4]; uint8_t fassung, team, was, fest; uint16_t nr; uint8_t anzahl, frei; int32_t wert[WERTE]; };
struct __attribute__((packed)) Frage { char marke[4]; uint16_t code; };
struct __attribute__((packed)) Antwort { char marke[4]; uint8_t geraet[6]; };
static const char MESSUNGEN[] = "FLZM", FRAGEN[] = "FLZW", ANTWORTEN[] = "FLZE";
static const uint8_t FASSUNG = 1;
inline uint16_t codeVon(const uint8_t* geraet) { return geraet[4] << 8 | geraet[5]; }

// Ergebnisse, die noch unterwegs sind. Rechnet nur, läuft deshalb auch am Computer
class Stapel {
  static const int PLATZ = 12;
  static const uint32_t HALTBAR = 30 * 60000UL;             // danach ist die Stunde vorbei
  Messung liste[PLATZ]; uint32_t seit[PLATZ];
  int n = 0;

 public:
  int anzahl() const { return n; }
  void leer() { n = 0; }
  void weg() { if (!n) return; n--; memmove(liste, liste + 1, n * sizeof *liste); memmove(seit, seit + 1, n * sizeof *seit); }
  void dazu(const Messung& m, uint32_t ms) { if (n == PLATZ) weg(); liste[n] = m; seit[n++] = ms; }   // voll: Das älteste fällt heraus
  const Messung* erste(uint32_t ms) { while (n && ms - seit[0] > HALTBAR) weg(); return n ? liste : nullptr; }
};
}  // namespace FlitziMesspost

#ifdef ARDUINO
#include "FlitziFunk.h"
namespace FlitziMesspost {
namespace intern {
enum Zustellung : uint8_t { FREI, UNTERWEGS, ANGEKOMMEN, VERLOREN };
static const uint32_t FRAGETAKT = 3000, MESSTAKT = 200, STILL = 10000, GEDULD = 300;   // GEDULD: So lange wartet er auf die Quittung
static uint16_t code = 0, nr = 0;                           // nr zählt die Ergebnisse, damit keins doppelt in der Tabelle steht
static uint8_t geraet[6];
static QueueHandle_t post = nullptr;
static QueueHandle_t staerken = nullptr;                    // wie stark seine Antworten ankommen, für das Werkzeug „Funk“
static bool misst = false;
static bool gefunden = false;                               // seit dem Einschalten hat er einmal geantwortet
static uint32_t zuletztDa = 0, gefragt = 0, verschickt = 0, pause = 0;
static volatile Zustellung zustellung = FREI;
static bool warErgebnis = false, jetztDa = false;
static Stapel stapel;
static Messung jetzt;                                       // der neueste Stand, ein älterer interessiert niemanden mehr

inline void gehoert(const uint8_t* d, int n, int dbm) {         // läuft in der WLAN-Aufgabe: nur einwerfen
  Antwort a;
  if (n != sizeof a) return;
  memcpy(&a, d, sizeof a);
  if (!code || codeVon(a.geraet) != code) return;
  xQueueOverwrite(post, a.geraet);
  xQueueOverwrite(staerken, &dbm);
}
inline void quittung(bool angekommen) { if (zustellung == UNTERWEGS) zustellung = angekommen ? ANGEKOMMEN : VERLOREN; }
inline Messung packe(Was was, int team, const int32_t* werte, int anzahl, bool fest) {
  Messung m = {};
  memcpy(m.marke, MESSUNGEN, 4);
  m.fassung = FASSUNG; m.team = team; m.was = was; m.fest = fest; m.nr = nr;
  m.anzahl = anzahl > WERTE ? WERTE : anzahl;
  memcpy(m.wert, werte, m.anzahl * sizeof *werte);
  return m;
}
inline void schicke(const Messung& m, bool ergebnis, uint32_t ms) {
  warErgebnis = ergebnis; verschickt = ms; zustellung = UNTERWEGS;
  if (!FlitziFunk::sendeAn(geraet, &m, sizeof m)) zustellung = VERLOREN;
}
inline void ruf(uint32_t ms) {
  if (gefragt && ms - gefragt < (misst ? MESSTAKT : FRAGETAKT)) return;
  gefragt = ms | 1;
  Frage f; memcpy(f.marke, FRAGEN, 4); f.code = code;
  FlitziFunk::sende(&f, sizeof f);
}
}  // namespace intern

inline void start() {
  using namespace intern;
  if (post) return;
  post = xQueueCreate(1, sizeof geraet); staerken = xQueueCreate(1, sizeof(int));
  nr = esp_random();                                        // nach dem Einschalten nicht wieder dieselben Nummern
  FlitziFunk::hoere(ANTWORTEN, gehoert);
  FlitziFunk::quittung(quittung);
}
inline void an(uint16_t neu) {
  using namespace intern;
  if (neu == code) return;
  code = neu; gefunden = jetztDa = false; gefragt = 0; zustellung = FREI;
  stapel.leer();
}
inline uint16_t empfaenger() { return intern::code; }
// Werkzeug „Funk“: Er ruft fünfmal in der Sekunde nach dem Empfänger, und jede Antwort ist eine Messung. Der Empfänger braucht dafür nichts Neues
inline void messen(bool an) { intern::misst = an; }
inline bool staerke(int& dbm) { return intern::staerken && xQueueReceive(intern::staerken, &dbm, 0) == pdTRUE; }
inline bool da(uint32_t ms) { return intern::gefunden && ms - intern::zuletztDa < 2 * intern::STILL; }

inline void zeige(Was was, int team, const int32_t* werte, int anzahl) {
  using namespace intern;
  if (!gefunden) return;
  jetzt = packe(was, team, werte, anzahl, false); jetztDa = true;
}
inline void ergebnis(Was was, int team, const int32_t* werte, int anzahl) {
  using namespace intern;
  if (!gefunden) return;
  nr++;
  stapel.dazu(packe(was, team, werte, anzahl, true), millis());
  jetztDa = false; pause = 0;
}

inline void lauf(uint32_t ms) {
  using namespace intern;
  if (!code || !post) return;
  if (xQueueReceive(post, geraet, 0) == pdTRUE) { gefunden = true; zuletztDa = ms; pause = 0; }
  if (zustellung == ANGEKOMMEN) { zuletztDa = ms; if (warErgebnis) stapel.weg(); zustellung = FREI; }
  if (zustellung == VERLOREN || (zustellung == UNTERWEGS && ms - verschickt > GEDULD)) { pause = ms + 500; zustellung = FREI; }
  if (!gefunden || misst || ms - zuletztDa > STILL) ruf(ms);         // weg oder umgezogen: noch einmal nach ihm rufen
  if (!gefunden || zustellung != FREI || (pause && (int32_t)(ms - pause) < 0)) return;
  if (const Messung* m = stapel.erste(ms)) return schicke(*m, true, ms);
  if (jetztDa) { jetztDa = false; schicke(jetzt, false, ms); }
}
}  // namespace FlitziMesspost
#endif
