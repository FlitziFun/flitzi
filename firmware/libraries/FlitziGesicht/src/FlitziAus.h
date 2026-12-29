// FlitziAus – Flitzi ausschalten und neu starten. Dafür braucht er den Stoppknopf aus Mission 10 (D8 und GND).
//
//   FlitziAus::weiterschlafen();              // ganz oben in setup(): hält ausgeschaltet nur kurz die Powerbank wach
//   FlitziAus::start();                       // in setup()
//   FlitziAus::aufwachen(oled);               // in setup(), sobald das Bild geht: nach dem Schlafen reibt er sich die Augen
//   FlitziAus::lauf(oled, millis());          // in loop(): 5 Sekunden halten und loslassen schaltet aus
//
// Danach schläft der ganze Rechner, mit WLAN und Bild. Ein Druck auf einen der zwei Knöpfe startet ihn neu.
// GPS, Bewegungssensor und Verstärker hängen weiter am Strom: Ganz aus ist er erst ohne Powerbank.
// Stoppknopf und Startknopf zusammen 5 Sekunden halten startet ihn neu, auch wenn das Programm hängt.
// Ohne Stoppknopf passiert nichts. Nach <U8g2lib.h> einbinden.
#pragma once

#include "FlitziGesicht.h"
#include <stdint.h>

namespace FlitziAus {
static const uint32_t HALTEN = 5000, KLEMMT = 10000;   // so lange halten; länger gedrückt heißt: nass oder klemmt

template <class D> void text(D& d, const char* gross, const char* z1, const char* z2) {
  auto mittig = [&](int y, const char* t) { d.drawStr(95 - d.getStrWidth(t) / 2, y, t); };
  d.setFont(u8g2_font_helvB08_tr); mittig(22, gross);
  d.setFont(u8g2_font_6x12_tr); mittig(40, z1); mittig(53, z2);
}

// Flitzi mit geschlossenen Augen
template <class D> void bild(D& d, uint32_t ms) {
  text(d, "Gute Nacht!", "Jetzt", "loslassen");
  FlitziGesicht::kopf(d, ms, 28, 38, 0.85f, 3);
  FlitziGesicht::intern::zzz(d, ms, 28, 38);
}

template <class D> void neuBild(D& d, uint32_t ms) {
  text(d, "Bis gleich!", "Ich starte", "neu");
  FlitziGesicht::kopf(d, ms, 28, 38, 0.85f, 0);
}
}  // namespace FlitziAus

#ifdef ARDUINO
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <FlitziWach.h>   // hält die Powerbank wach

namespace FlitziAus {
static const gpio_num_t KNOPF = (gpio_num_t)D8, START = (gpio_num_t)D3, MOTOR = (gpio_num_t)D9;

namespace intern {
static volatile bool beide = false, neu = false;
static bool gedrueckt = false;                      // ein Knopf kam, während er nur die Powerbank wach hielt

// Läuft neben dem Programm her und schaut nur auf die zwei Knöpfe. So klappt der Neustart auch, wenn loop() hängt.
inline void wache(void*) {
  bool scharf = false;                              // beide waren seit dem Start schon einmal offen
  uint32_t seit = 0;
  for (;; vTaskDelay(pdMS_TO_TICKS(20))) {
    bool a = digitalRead(KNOPF) == LOW, b = digitalRead(D3) == LOW;
    if (!a && !b) { scharf = true; beide = false; }
    if (!scharf || !a || !b) { seit = 0; continue; }
    beide = true;
    if (!seit) seit = millis() | 1;
    if ((int32_t)(millis() - seit) < (int32_t)HALTEN) continue;   // mit Vorzeichen: seit kann eine Millisekunde voraus sein
    neu = true;                                     // loop() speichert und startet neu, siehe neustart()
    vTaskDelay(pdMS_TO_TICKS(3000));
    esp_restart();                                  // keine Antwort: dann eben so
  }
}

RTC_DATA_ATTR static bool startWeckt = true;       // hängt der Startknopf beim Einschlafen fest, zählt er erst wieder, wenn er offen war

// Beide Knöpfe an dem Teil des Chips, der auch im Tiefschlaf wach ist
inline void knopfWach() {
  for (gpio_num_t k : {KNOPF, START}) {
    rtc_gpio_init(k); rtc_gpio_set_direction(k, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_en(k); rtc_gpio_pulldown_dis(k);
  }
}
inline bool knopfUnten() {                          // ein Wackler zählt nicht
  for (gpio_num_t k : {KNOPF, START}) {
    if (k == START && !startWeckt) continue;
    if (rtc_gpio_get_level(k)) continue;
    delay(20);
    if (!rtc_gpio_get_level(k)) return true;
  }
  return false;
}

// Ab in den Tiefschlaf. Stoppknopf und Startknopf wecken ihn, und alle paar Sekunden er sich selbst, siehe weiterschlafen().
inline void schlafen() {
  gpio_hold_en(MOTOR);                              // der Vibrationsmotor bleibt aus
  knopfWach();
  delay(5);
  startWeckt = rtc_gpio_get_level(START);           // nass oder verklemmt: sonst ginge er sofort wieder an
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);   // sonst fehlt im Schlaf der Pull-up
  esp_sleep_enable_ext1_wakeup(1ULL << KNOPF | (startWeckt ? 1ULL << START : 0), ESP_EXT1_WAKEUP_ANY_LOW);
  esp_sleep_enable_timer_wakeup(FlitziWach::PAUSE * 1000ULL);
  esp_wifi_stop();
  esp_deep_sleep_start();
}

// Ging er mitten in einem Gespräch mit Sensor oder Display schlafen, hält der Sensor die Leitung fest. Dann bliebe alles
// dunkel. Neun Takte lassen ihn ausreden.
inline void leitungFrei() {
  pinMode(D4, INPUT_PULLUP);
  pinMode(D5, OUTPUT_OPEN_DRAIN); digitalWrite(D5, HIGH);
  delayMicroseconds(20);
  for (int i = 0; i < 9 && digitalRead(D4) == LOW; i++) { digitalWrite(D5, LOW); delayMicroseconds(10); digitalWrite(D5, HIGH); delayMicroseconds(10); }
  pinMode(D5, INPUT_PULLUP);
}
}  // namespace intern

// Ganz oben in setup(). Hat er sich nur selbst geweckt, zieht er kurz Strom und schläft weiter: Display und Ton bleiben
// aus. Drückt in dem Moment jemand einen Knopf, geht es normal weiter.
inline void weiterschlafen() {
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) {
    intern::knopfWach();
    delay(5);
    auto zu = [] { if (!intern::gedrueckt) intern::gedrueckt = intern::knopfUnten(); return !intern::gedrueckt; };
    if (zu()) {
      WiFi.persistent(false);
      if (WiFi.mode(WIFI_STA)) FlitziWach::funke(WIFI_IF_STA, zu);
      WiFi.persistent(true);
    }
    if (zu()) intern::schlafen();
    WiFi.mode(WIFI_OFF);
  }
  intern::leitungFrei();
}

// true, sobald beide Knöpfe zusammen gedrückt sind, bis beide wieder offen sind: Dann zählt keiner für sich.
inline bool beide() { return intern::beide; }

inline void start() {
  rtc_gpio_deinit(KNOPF); rtc_gpio_deinit(START);   // nach dem Aufwecken wieder normale Pins
  gpio_hold_dis(MOTOR);
  pinMode(KNOPF, INPUT_PULLUP);
  pinMode(D3, INPUT_PULLUP);
  xTaskCreate(intern::wache, "knoepfe", 2560, nullptr, 5, nullptr);
}

inline bool geweckt() { return intern::gedrueckt || esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1; }

// Hat ihn ein Knopf geweckt, reibt er sich erst einmal die Augen. Der Druck zum Wecken soll nicht auch noch etwas starten.
template <class D> void aufwachen(D& oled) {
  if (!geweckt()) return;
  FlitziGesicht::zeige(FlitziGesicht::AUFWACHEN, 2600);
  for (uint32_t los = millis(); millis() - los < 2600 || (digitalRead(START) == LOW && millis() - los < 6000); delay(10)) {
    oled.clearBuffer();
    FlitziGesicht::zeichne(oled, millis());
    text(oled, "Hallo!", "Bin schon", "wach!");
    oled.sendBuffer();
  }
}

// Wurden beide Knöpfe 5 Sekunden gehalten? Dann noch speichern und neu starten.
template <class D, class F> void neustart(D& oled, F sichern) {
  if (!intern::neu) return;
  sichern();
  oled.setPowerSave(0);
  oled.clearBuffer(); neuBild(oled, 1000); oled.sendBuffer();
  delay(900);
  esp_restart();
}

// Der Knopf ist schon HALTEN lang gedrückt, seit ist der Anfang. Wartet aufs Loslassen und schaltet dann aus.
// Klemmt der Knopf, geht es weiter wie vorher. sichern() speichert, was noch offen ist.
template <class D, class F> void ausschalten(D& oled, uint32_t seit, F sichern) {
  oled.setPowerSave(0);
  uint32_t offen = 0;                               // 100 ms am Stück offen: wirklich losgelassen
  while (!offen || millis() - offen < 100) {
    if (digitalRead(KNOPF) != LOW) { if (!offen) offen = millis() | 1; } else offen = 0;
    if (beide() || (!offen && millis() - seit >= KLEMMT)) return;   // doch ein Neustart, oder er klemmt
    oled.clearBuffer(); bild(oled, millis()); oled.sendBuffer();
    delay(10);
  }
  sichern();
  delay(300);
  oled.setPowerSave(1);
  pinMode(MOTOR, OUTPUT); digitalWrite(MOTOR, LOW);
  intern::schlafen();
}

// Für Programme ohne Sperre: nur ausschalten. Ein Knopf, der seit dem Start gedrückt ist, zählt nicht.
template <class D> void lauf(D& oled, uint32_t ms) {
  static bool scharf = false;
  static uint32_t seit = 0;
  neustart(oled, [] {});
  if (beide()) { scharf = false; seit = 0; return; }
  if (digitalRead(KNOPF) != LOW) { scharf = true; seit = 0; return; }
  if (!scharf) return;
  if (!seit) seit = ms | 1;
  if ((int32_t)(ms - seit) < (int32_t)HALTEN) return;
  scharf = false;
  ausschalten(oled, seit, [] {});
}
}  // namespace FlitziAus
#endif
