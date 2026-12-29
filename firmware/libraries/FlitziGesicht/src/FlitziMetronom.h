// FlitziMetronom: das Tick-Tack fürs Musiküben. Das Pendel schlägt links und rechts aus, jeder Schlag klingt gleich, und Flitzi wippt mit.
//
//   FlitziMetronom::an(ton); FlitziMetronom::aus();   // Metronom gewählt oder verlassen
//   FlitziMetronom::halt();                           // anhalten
//   FlitziMetronom::knopf(gedrueckt);                 // kurz: Start und Stopp
//   FlitziMetronom::takt();                           // in loop(): lang halten macht schneller
//   FlitziMetronom::zeichne(oled, millis());          // statt des Tachos
// Den Takt zählt der Ton selbst in Samples, darum bleibt er genau, auch wenn das Display gerade zeichnet.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include "FlitziQuiz.h"

namespace FlitziMetronom {
static const int LANGSAM = 40, SCHNELL = 208, RATE = 16000;
namespace intern {
static volatile bool laeuft = false;
static volatile int bpm = 80;
static volatile uint32_t schlaege = 0;              // so oft hat er seit dem Start getickt
static uint32_t rest = 0, klickZeit = 0, bruch = 0;
static unsigned long gedruecktAb = 0, schneller = 0;
static bool aktiv = false;

// Füllt puffer mit n Samples. Liefert true, wenn darin ein Schlag beginnt.
static bool mische(int16_t* puffer, int n, bool neu) {
  static bool stumm = true;
  if (neu) { rest = RATE / 8; schlaege = 0; bruch = 0; stumm = true; }
  bool schlag = false;
  for (int i = 0; i < n; i++) {
    if (!rest) {
      schlaege = schlaege + 1; klickZeit = 0; stumm = false; schlag = true;
      uint32_t t = RATE * 60u + bruch;              // den Rest mitnehmen, sonst läuft der Takt langsam davon
      rest = t / bpm; bruch = t % bpm;
    }
    rest--;
    float v = 0;
    if (!stumm) {
      float s = klickZeit++ / (float)RATE;
      if (s < 0.09f) { float an = s < 0.001f ? s * 1000 : 1; v = 15000 * an * expf(-s * 55) * (sinf(6.2831853f * 1250 * s) + 0.35f * sinf(6.2831853f * 3000 * s)); }
      else stumm = true;
    }
    puffer[i] = (int16_t)(v > 32000 ? 32000 : (v < -32000 ? -32000 : v));
  }
  return schlag;
}
}  // namespace intern

inline bool laeuft() { return intern::laeuft; }
inline int tempo() { return intern::bpm; }
inline void tempo(int neu) { intern::bpm = neu < LANGSAM ? LANGSAM : (neu > SCHNELL ? SCHNELL : neu); }
inline void halt() { intern::laeuft = false; intern::gedruecktAb = 0; }

template <class D> void zeichne(D& d, uint32_t ms) {
  using namespace FlitziQuiz::intern;
  static uint32_t gezaehlt = 0, zeigt = 0, hoerbar = 0;
  uint32_t n = intern::laeuft ? intern::schlaege : 0;
  if (n != gezaehlt) { gezaehlt = n; hoerbar = ms + 80; }          // so lange braucht der Ton bis zum Lautsprecher
  if (!n) zeigt = 0;
  else if (zeigt != n && (int32_t)(ms - hoerbar) >= 0) { zeigt = n; schlug = ms; }
  figur(d, ms, 23, zeigt, zeigt ? 1 : 2);
  float aus = 0;                                    // -1 ganz links, 1 ganz rechts: Beim Tick dreht das Pendel um
  if (zeigt) {
    float t = (ms - schlug) * intern::bpm / 60000.0f;
    aus = cosf(3.1416f * (t > 1 ? 1 : t)) * (zeigt & 1 ? -1 : 1);
  }
  float w = aus * 0.5f, sx = sinf(w), sy = -cosf(w);
  d.setDrawColor(0); d.drawBox(45, 0, 83, 52); d.setDrawColor(1);
  d.drawLine(54, 50, 72, 50); d.drawLine(55, 49, 71, 49);           // Fuß
  glied(d, 63, 48, 63 + 40 * sx, 48 + 40 * sy);
  d.drawDisc(63 + lroundf(29 * sx), 48 + lroundf(29 * sy), 4);      // Gewicht
  char z[8]; snprintf(z, sizeof z, "%d", intern::bpm);
  d.setFont(u8g2_font_logisoso24_tn); mittig(d, 105, 38, z);
  d.setFont(u8g2_font_6x12_tf);
  mittig(d, 64, 62, intern::laeuft ? "Knopf: Stopp" : (ms / 2500) & 1 ? "Halten: schneller" : "Knopf: los!");
}
}  // namespace FlitziMetronom

// ---------------------------------------------------------------- Auf dem ESP32
#if defined(ARDUINO) && defined(ESP32)
#include <Arduino.h>
#include <ESP_I2S.h>

namespace FlitziMetronom {
namespace intern {
static I2SClass* i2s = nullptr;
static void aufgabe(void*) {
  static int16_t puffer[160];
  bool lief = false;
  for (;;) {
    bool los = laeuft;
    if (los) { mische(puffer, 160, !lief); i2s->write((uint8_t*)puffer, sizeof(puffer)); }
    else {
      if (lief) { memset(puffer, 0, sizeof puffer); i2s->write((uint8_t*)puffer, sizeof(puffer)); }
      vTaskDelay(pdMS_TO_TICKS(10));
    }
    lief = los;
  }
}
static void zeigTempo() { FlitziWeb::eingabe("Wie schnell? (40 bis 208 Schläge pro Minute)", String(bpm)); }
}  // namespace intern

inline void an(I2SClass& ton) {
  if (!intern::i2s) { intern::i2s = &ton; xTaskCreatePinnedToCore(intern::aufgabe, "FlitziMetronom", 4096, nullptr, 3, nullptr, 0); }
  intern::aktiv = true; intern::gedruecktAb = 0;
  intern::zeigTempo();
}
inline void aus() {
  halt();
  if (intern::aktiv) FlitziWeb::eingabe("");        // das Feld auf der Handy-Seite wieder weg
  intern::aktiv = false;
}
inline void knopf(bool gedrueckt) {
  using namespace intern;
  if (gedrueckt) { gedruecktAb = millis() | 1; schneller = 0; return; }
  bool kurz = gedruecktAb && !schneller;
  gedruecktAb = 0;
  if (schneller) zeigTempo();
  else if (kurz) { bool los = !intern::laeuft; if (los) schlaege = 0; intern::laeuft = los; }
}
inline void takt() {
  using namespace intern;
  if (!aktiv) return;
  if (gedruecktAb && (long)(millis() - gedruecktAb) > 700 && (long)(millis() - schneller) > 250) {   // halten: in Vierer-Schritten schneller, nach 208 kommt 40
    schneller = millis() | 1;
    bpm = bpm >= SCHNELL ? LANGSAM : (bpm / 4 + 1) * 4;
  }
  if (FlitziWeb::neueEingabe()) { int n = FlitziWeb::eingegeben().toInt(); if (n) tempo(n); zeigTempo(); }
}
}  // namespace FlitziMetronom
#endif
