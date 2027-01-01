// EmpfangsFunk: hört alles, was die Flitzis ringsum funken, und sagt dazu, von wem es kam und wie stark.
//
//   EmpfangsFunk::start();                                  // das WLAN muss schon laufen
//   EmpfangsFunk::Ruf r;  while (EmpfangsFunk::da(r)) …     // in loop()
//
// Anders als FlitziFunk.h merkt er sich die Nummer des Geräts. So zählt ein Flitzi nur einmal, auch wenn er zugleich nach
// Freunden ruft und im Werkzeug „Funk“ misst. Messwerte bekommt nur, wer den Code hat: Danach rufen die Flitzis, und er meldet
// sich. Die Zahlen reicht er weiter, ohne sie zu verstehen, so kommen neue Experimente ohne neue Software dazu:
//   EmpfangsFunk::Wert w;  while (EmpfangsFunk::wertDa(w)) …
// Sonst verschickt er die Frage „Wo bist du?“ an einen bestimmten Flitzi:
// und was die Lehrkraft am Laptop für alle drückt, siehe FlitziKlassenruf.h:
//   EmpfangsFunk::anAlle(FlitziKlassenruf::STARTE, 2);  EmpfangsFunk::stumm(true);  EmpfangsFunk::rufeAlle(ms);   // das letzte in loop()
//   EmpfangsFunk::frage(wer, true);  EmpfangsFunk::lauf(ms);   // in loop(), fragt nach, bis eine Antwort kommt
#pragma once
#include <esp_mac.h>
#include <FlitziSuchruf.h>
#include <FlitziForscherFunk.h>
#include <FlitziMesspost.h>
#include <FlitziKlassenruf.h>

namespace EmpfangsFunk {
enum Art : uint8_t { FREUND, NAME, KLASSE, MESS, WORT, LAGE, ECHO };   // ab KLASSE steht das Team dabei, außer beim ECHO
struct Ruf { uint16_t wer; Art art; uint8_t team, nr; int8_t dbm; char text[25]; uint8_t werkzeug, schritt; };   // wer: die letzten vier Stellen der Gerätenummer
struct Wert { uint16_t wer; int8_t dbm; FlitziMesspost::Messung m; };

namespace intern {
static uint8_t geraet[6];                                   // seine eigene Nummer
static volatile bool gerufen = false;                       // ein Flitzi mit seinem Code sucht ihn
static QueueHandle_t messpost;
static const char FREUNDE[] = "FLZ1", NAMEN[] = "FLZN", FORSCHER[] = "FLZF";   // Marken aus FlitziFreunde.h und FlitziForscherFunk.h
static QueueHandle_t post;
static FlitziSuchruf::Frage frage;
static int nochmal = 0;                                     // so oft fragt er noch nach
static uint32_t naechste = 0;
static const int OFT = 12, TAKT = 80;
static FlitziKlassenruf::Ruf klassenruf = {};                // der letzte Wunsch für alle
static int klasseNochmal = 0;
static uint32_t klasseNaechster = 0;
static const uint8_t ALLE[6] = {255, 255, 255, 255, 255, 255};

inline bool istMesspost(const Ruf& r, const uint8_t* daten, int laenge) {
  FlitziMesspost::Frage f;
  if (laenge == sizeof f && !memcmp(daten, FlitziMesspost::FRAGEN, 4)) {
    memcpy(&f, daten, sizeof f);
    if (f.code == FlitziMesspost::codeVon(geraet)) gerufen = true;
    return true;
  }
  if (memcmp(daten, FlitziMesspost::MESSUNGEN, 4)) return false;
  Wert w = {r.wer, r.dbm, {}};
  if (laenge != sizeof w.m) return true;
  memcpy(&w.m, daten, sizeof w.m);
  if (w.m.fassung == FlitziMesspost::FASSUNG && w.m.team <= 10 && w.m.anzahl <= FlitziMesspost::WERTE) xQueueSend(messpost, &w, 0);
  return true;
}
inline void empfangen(const esp_now_recv_info_t* info, const uint8_t* daten, int laenge) {   // läuft in der WLAN-Aufgabe: nur einwerfen
  Ruf r = {};
  r.wer = info->src_addr[4] << 8 | info->src_addr[5]; r.dbm = info->rx_ctrl->rssi;
  FlitziForscherFunk::Paket p;
  if (laenge < 4 || istMesspost(r, daten, laenge)) return;
  if (laenge >= 8 && !memcmp(daten, FREUNDE, 4)) r.art = FREUND;
  else if (laenge == 4 + sizeof r.text && !memcmp(daten, NAMEN, 4)) { r.art = NAME; memcpy(r.text, daten + 4, sizeof r.text - 1); }
  else if (laenge == sizeof(FlitziSuchruf::Anwesend) && !memcmp(daten, FlitziSuchruf::ANWESENDE, 4)) { r.art = KLASSE; r.team = daten[4]; if (r.team > 10) return; }
  else if (laenge == sizeof(FlitziKlassenruf::Lage) && !memcmp(daten, FlitziKlassenruf::LAGEN, 4)) {
    FlitziKlassenruf::Lage l;
    memcpy(&l, daten, sizeof l);
    if (l.team > 10 || l.code != FlitziMesspost::codeVon(geraet)) return;   // hört auf einen anderen Empfänger
    r.art = LAGE; r.team = l.team; r.werkzeug = l.werkzeug; r.schritt = l.schritt;
  } else if (laenge == sizeof(FlitziSuchruf::Echo) && !memcmp(daten, FlitziSuchruf::ECHOS, 4)) { r.art = ECHO; r.nr = daten[4]; if (r.nr > FlitziSuchruf::GEFUNDEN) return; }
  else if (laenge == sizeof p && !memcmp(daten, FORSCHER, 4)) {
    memcpy(&p, daten, sizeof p);
    if (p.team > 10) return;
    r.art = p.art == FlitziForscherFunk::WORT ? WORT : MESS; r.team = p.team; r.nr = p.nr;
    memcpy(r.text, p.text, sizeof r.text); r.text[sizeof r.text - 1] = 0;
  } else return;
  xQueueSend(post, &r, 0);
}

// Jedes Wort kommt fünfmal an, zählt aber nur einmal
inline bool kenntSchon(const Ruf& r) {
  static uint32_t letzte[12] = {};
  static int stelle = 0;
  const uint32_t dies = 1u << 24 | (uint32_t)r.wer << 8 | r.nr;
  for (uint32_t l : letzte) if (l == dies) return true;
  letzte[stelle] = dies; stelle = (stelle + 1) % 12;
  return false;
}
}  // namespace intern

inline bool start() {
  intern::post = xQueueCreate(48, sizeof(Ruf));
  intern::messpost = xQueueCreate(32, sizeof(Wert));
  esp_read_mac(intern::geraet, ESP_MAC_WIFI_STA);           // WiFi.macAddress() ist gleich nach dem Start noch leer, der Code war dann 0000
  memcpy(intern::klassenruf.marke, FlitziKlassenruf::RUFE, 4);
  intern::klassenruf.code = FlitziMesspost::codeVon(intern::geraet); intern::klassenruf.nr = esp_random();   // nach dem Umstecken nicht wieder dieselben Nummern
  esp_now_peer_info_t alle = {};                            // Kanal 0: der, auf dem er gerade ist
  memcpy(alle.peer_addr, intern::ALLE, 6); alle.ifidx = WIFI_IF_STA;
  return esp_now_init() == ESP_OK && esp_now_add_peer(&alle) == ESP_OK && esp_now_register_recv_cb(intern::empfangen) == ESP_OK;
}

inline uint16_t code() { return FlitziMesspost::codeVon(intern::geraet); }
// In jedem loop(): meldet sich bei Flitzis, die nach seinem Code rufen
inline void melden() {
  if (!intern::gerufen) return;
  intern::gerufen = false;
  FlitziMesspost::Antwort a;
  memcpy(a.marke, FlitziMesspost::ANTWORTEN, 4); memcpy(a.geraet, intern::geraet, 6);
  esp_now_send(intern::ALLE, (const uint8_t*)&a, sizeof a);
}

inline void anAlle(FlitziKlassenruf::Tun tun, uint8_t werkzeug) {
  intern::klassenruf.tun = tun; intern::klassenruf.werkzeug = werkzeug; intern::klassenruf.nr++;
  intern::klasseNochmal = FlitziKlassenruf::OFT; intern::klasseNaechster = millis();
}
inline void stumm(bool ja) {
  intern::klassenruf.stumm = ja;
  intern::klasseNochmal = FlitziKlassenruf::OFT; intern::klasseNaechster = millis();
}
inline bool istStumm() { return intern::klassenruf.stumm; }
// Sind die Töne aus, erinnert er immer wieder daran. Der letzte Wunsch geht dabei nicht noch einmal mit, sonst träfe er Nachzügler
inline void rufeAlle(uint32_t ms) {
  using namespace intern;
  if ((!klasseNochmal && !klassenruf.stumm) || (int32_t)(ms - klasseNaechster) < 0) return;
  if (klasseNochmal) klasseNochmal--; else klassenruf.tun = FlitziKlassenruf::NICHTS;
  klasseNaechster = ms + (klasseNochmal ? FlitziKlassenruf::TAKT : FlitziKlassenruf::ERINNERE);
  esp_now_send(ALLE, (const uint8_t*)&klassenruf, sizeof klassenruf);
}
inline bool wertDa(Wert& w) { return xQueueReceive(intern::messpost, &w, 0) == pdTRUE; }

inline void frage(uint16_t wer, bool an) {
  memcpy(intern::frage.marke, FlitziSuchruf::FRAGEN, 4);
  intern::frage.wer = wer; intern::frage.an = an;
  intern::nochmal = intern::OFT; intern::naechste = 0;
}
// Falsch genau einmal: Er hat oft genug gefragt, und niemand hat geantwortet
inline bool lauf(uint32_t ms) {
  using namespace intern;
  if (!nochmal || (naechste && (int32_t)(ms - naechste) < 0)) return true;
  if (nochmal == 1) { nochmal = 0; return false; }          // nach der letzten Frage noch einen Takt gewartet
  nochmal--; naechste = (ms + TAKT) | 1;
  esp_now_send(ALLE, (const uint8_t*)&intern::frage, sizeof intern::frage);
  return true;
}
// true: Darauf hat er gewartet
inline bool beantwortet(uint16_t wer) {
  if (!intern::nochmal || wer != intern::frage.wer) return false;
  intern::nochmal = 0;
  return true;
}
inline bool da(Ruf& r) {
  while (xQueueReceive(intern::post, &r, 0) == pdTRUE) if (r.art != WORT || !intern::kenntSchon(r)) return true;
  return false;
}
}  // namespace EmpfangsFunk
