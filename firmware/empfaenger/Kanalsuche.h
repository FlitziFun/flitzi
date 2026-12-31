// Kanalsuche: findet einen Flitzi wieder, der auf einem anderen Funkkanal steht.
//
// Ist ein Flitzi mit dem WLAN zu Hause verbunden, funkt er auf dessen Kanal und nicht auf dem gemeinsamen. Sein eigenes WLAN
// „Flitzi“ ist aber immer zu sehen, samt Kanal und Gerätenummer. Bleibt es still, sucht der Empfänger danach und zieht um.
#pragma once
#include <WiFi.h>
#include <esp_wifi.h>
#include <FlitziFunk.h>

namespace Kanalsuche {
struct Fund { uint16_t wer; int kanal, dbm; };                // kanal 0: weit und breit kein Flitzi
static const char FLITZIS[] = "Flitzi";                       // so heißt das WLAN jedes Flitzis, siehe FlitziWeb.h
static const uint32_t STILLE = 8000, PAUSE = 15000;           // ein Flitzi ruft alle 2 bis 3,5 Sekunden

namespace intern {
static uint32_t ruhigSeit = 0, wiederAb = 0;
static bool sucht = false;
static int hier = FlitziFunk::KANAL;

inline Fund staerkster(int anzahl) {
  Fund f = {0, 0, -128};
  for (int i = 0; i < anzahl; i++) {
    const uint8_t* nummer = WiFi.BSSID(i);
    if (!nummer || WiFi.SSID(i) != FLITZIS || WiFi.RSSI(i) <= f.dbm) continue;
    f.wer = nummer[4] << 8 | nummer[5]; f.kanal = WiFi.channel(i); f.dbm = WiFi.RSSI(i);
  }
  return f;
}
}  // namespace intern

inline int kanal() { return intern::hier; }
inline void wechsle(int kanal) { if (esp_wifi_set_channel(kanal, WIFI_SECOND_CHAN_NONE) == ESP_OK) intern::hier = kanal; }
inline void gehoert(uint32_t ms) { intern::ruhigSeit = ms; }

// In jedem loop(). true: Eine Suche ist fertig, das Ergebnis steht in f
inline bool lauf(uint32_t ms, Fund& f) {
  using namespace intern;
  if (!sucht) {
    if (ms - ruhigSeit < STILLE || (int32_t)(ms - wiederAb) < 0) return false;
    sucht = WiFi.scanNetworks(true) != WIFI_SCAN_FAILED;
    if (!sucht) wiederAb = ms + PAUSE;
    return false;
  }
  const int anzahl = WiFi.scanComplete();
  if (anzahl == WIFI_SCAN_RUNNING) return false;
  sucht = false;
  wiederAb = ms + PAUSE;
  f = staerkster(anzahl);                                     // ist die Suche misslungen, ist anzahl negativ
  WiFi.scanDelete();
  wechsle(f.kanal ? f.kanal : FlitziFunk::KANAL);
  return anzahl >= 0;
}
}  // namespace Kanalsuche
