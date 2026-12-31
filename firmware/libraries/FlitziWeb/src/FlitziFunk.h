// FlitziFunk: Funk von Flitzi zu Flitzi ohne WLAN-Verbindung (ESP-NOW). Alle hören alles, die vier Zeichen vorne sagen, wofür es ist.
//
//   FlitziFunk::hoere("FLZ1", gehoert);        // void gehoert(const uint8_t* daten, int laenge, int dbm)
//   FlitziFunk::sende(&paket, sizeof paket);   // startet den Funk beim ersten Mal, das WLAN muss schon laufen
//   FlitziFunk::sendeAn(geraet, &paket, sizeof paket);   // nur an dieses eine Gerät, es quittiert den Empfang
//   FlitziFunk::quittung(fertig);              // void fertig(bool angekommen)
//
// gehoert() und fertig() laufen in der WLAN-Aufgabe: dort nur etwas merken oder in eine Warteschlange werfen.
#pragma once
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

namespace FlitziFunk {
using Hoerer = void (*)(const uint8_t* daten, int laenge, int dbm);
using Quittung = void (*)(bool angekommen);
static const int KANAL = 1;                             // alle Flitzis funken auf demselben

namespace intern {
struct Eintrag { char marke[5]; Hoerer hoerer; };
static const int PLATZ = 6;
static Eintrag liste[PLATZ] = {};
static volatile int anzahl = 0;
static const uint8_t ALLE[6] = {255, 255, 255, 255, 255, 255};

inline void empfangen(const esp_now_recv_info_t* info, const uint8_t* daten, int laenge) {
  if (laenge < 4) return;
  for (int i = 0; i < anzahl; i++) if (!memcmp(daten, liste[i].marke, 4)) liste[i].hoerer(daten, laenge, info->rx_ctrl->rssi);
}

static Quittung quittiert = nullptr;
inline void verschickt(const esp_now_send_info_t* info, esp_now_send_status_t stand) {
  if (quittiert && memcmp(info->des_addr, ALLE, 6)) quittiert(stand == ESP_NOW_SEND_SUCCESS);   // ein Ruf an alle hat keine Quittung
}

// Nach dem Schicken ins Internet kann Flitzis WLAN noch auf dem Kanal von zu Hause stehen
inline void richteKanal() {
  uint8_t kanal; wifi_second_chan_t zweiter;
  if (WiFi.getMode() == WIFI_AP && !WiFi.softAPgetStationNum() && esp_wifi_get_channel(&kanal, &zweiter) == ESP_OK && kanal != KANAL)
    esp_wifi_set_channel(KANAL, WIFI_SECOND_CHAN_NONE);
}
}  // namespace intern

inline void hoere(const char* marke, Hoerer h) {
  if (intern::anzahl >= intern::PLATZ) return;
  strlcpy(intern::liste[intern::anzahl].marke, marke, 5);
  intern::liste[intern::anzahl].hoerer = h;
  intern::anzahl = intern::anzahl + 1;
}

inline bool start() {
  static bool laeuft = false;
  if (laeuft) return true;
  if (esp_now_init() != ESP_OK) return false;
  esp_now_peer_info_t p = {};
  memcpy(p.peer_addr, intern::ALLE, 6);
  p.ifidx = WIFI_IF_AP;                                 // Kanal 0: der, auf dem Flitzis WLAN gerade ist
  laeuft = esp_now_add_peer(&p) == ESP_OK && esp_now_register_recv_cb(intern::empfangen) == ESP_OK
    && esp_now_register_send_cb(intern::verschickt) == ESP_OK;
  if (!laeuft) esp_now_deinit();
  return laeuft;
}

inline void sende(const void* daten, int laenge) {
  if (!start()) return;
  intern::richteKanal();
  esp_now_send(intern::ALLE, (const uint8_t*)daten, laenge);
}

inline void quittung(Quittung q) { intern::quittiert = q; }
inline bool sendeAn(const uint8_t* geraet, const void* daten, int laenge) {
  if (!start()) return false;
  if (!esp_now_is_peer_exist(geraet)) {
    static uint8_t voriges[6] = {};
    if (esp_now_is_peer_exist(voriges)) esp_now_del_peer(voriges);
    esp_now_peer_info_t p = {};
    memcpy(p.peer_addr, geraet, 6); memcpy(voriges, geraet, 6);
    p.ifidx = WIFI_IF_AP;
    if (esp_now_add_peer(&p) != ESP_OK) return false;
  }
  intern::richteKanal();
  return esp_now_send(geraet, (const uint8_t*)daten, laenge) == ESP_OK;
}
}  // namespace FlitziFunk
