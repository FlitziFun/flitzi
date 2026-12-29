// FlitziFunk: Funk von Flitzi zu Flitzi ohne WLAN-Verbindung (ESP-NOW). Alle hören alles, die vier Zeichen vorne sagen, wofür es ist.
//
//   FlitziFunk::hoere("FLZ1", gehoert);        // void gehoert(const uint8_t* daten, int laenge, int dbm)
//   FlitziFunk::sende(&paket, sizeof paket);   // startet den Funk beim ersten Mal, das WLAN muss schon laufen
//
// gehoert() läuft in der WLAN-Aufgabe: dort nur in eine Warteschlange werfen.
#pragma once
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

namespace FlitziFunk {
using Hoerer = void (*)(const uint8_t* daten, int laenge, int dbm);
static const int KANAL = 1;                             // alle Flitzis funken auf demselben

namespace intern {
struct Eintrag { char marke[5]; Hoerer hoerer; };
static Eintrag liste[4] = {};
static volatile int anzahl = 0;
static const uint8_t ALLE[6] = {255, 255, 255, 255, 255, 255};

inline void empfangen(const esp_now_recv_info_t* info, const uint8_t* daten, int laenge) {
  if (laenge < 4) return;
  for (int i = 0; i < anzahl; i++) if (!memcmp(daten, liste[i].marke, 4)) liste[i].hoerer(daten, laenge, info->rx_ctrl->rssi);
}

// Nach dem Schicken ins Internet kann Flitzis WLAN noch auf dem Kanal von zu Hause stehen
inline void richteKanal() {
  uint8_t kanal; wifi_second_chan_t zweiter;
  if (WiFi.getMode() == WIFI_AP && !WiFi.softAPgetStationNum() && esp_wifi_get_channel(&kanal, &zweiter) == ESP_OK && kanal != KANAL)
    esp_wifi_set_channel(KANAL, WIFI_SECOND_CHAN_NONE);
}
}  // namespace intern

inline void hoere(const char* marke, Hoerer h) {
  if (intern::anzahl >= 4) return;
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
  laeuft = esp_now_add_peer(&p) == ESP_OK && esp_now_register_recv_cb(intern::empfangen) == ESP_OK;
  if (!laeuft) esp_now_deinit();
  return laeuft;
}

inline void sende(const void* daten, int laenge) {
  if (!start()) return;
  intern::richteKanal();
  esp_now_send(intern::ALLE, (const uint8_t*)daten, laenge);
}
}  // namespace FlitziFunk
