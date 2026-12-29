// FlitziWach: hält die Powerbank wach. Viele schalten sich ab, wenn länger nur wenig Strom fließt, so wie im Schlaf.
//
//   FlitziWach::halte(schlaeft);   // in jedem loop()
//   FlitziWach::funke(…);          // einmal, macht FlitziAus.h beim Ausgeschaltet-Sein
//
// Solange Flitzi schläft oder ausgeschaltet ist, funkt er alle 10 Sekunden kurz mit voller Kraft. Das kostet viel mehr
// Strom, ohne Licht und ohne Ton. Die Funkpakete sind leer und tragen Flitzis eigene Kennung, andere Geräte beachten sie
// nicht. Ob das reicht, hängt von der Powerbank ab.
#pragma once
#include <WiFi.h>
#include <esp_wifi.h>

namespace FlitziWach {
static const uint32_t PAUSE = 10000, DAUER = 1500;

// Funkt DAUER lang, solange weiter() ja sagt
template <class F> void funke(wifi_interface_t netz, F weiter) {
  static uint8_t paket[1000] = {0xD0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};   // Action-Frame an alle
  uint8_t* m = paket + 10;
  if (esp_wifi_get_mac(netz, m) != ESP_OK) return;
  memcpy(paket + 16, m, 6);
  paket[24] = 127;                                     // herstellereigen, dahinter die Kennung
  memcpy(paket + 25, m, 3);
  for (uint32_t t = millis(); weiter() && millis() - t < DAUER;)
    vTaskDelay(esp_wifi_80211_tx(netz, paket, sizeof paket, true) == ESP_OK ? 1 : pdMS_TO_TICKS(5));   // sonst ist die Schlange voll
}

namespace intern {
static volatile bool an = false;
inline void aufgabe(void*) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(PAUSE));
    funke(WIFI_IF_AP, [] { return (bool)an; });
  }
}
}  // namespace intern

inline void halte(bool schlaeft) {
  static bool laeuft = false;
  intern::an = schlaeft;
  if (schlaeft && !laeuft) laeuft = xTaskCreatePinnedToCore(intern::aufgabe, "FlitziWach", 3072, nullptr, 1, nullptr, 0) == pdPASS;
}
}  // namespace FlitziWach
