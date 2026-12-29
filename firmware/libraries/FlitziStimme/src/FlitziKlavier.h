// FlitziKlavier – Flitzi spielt Klavier. Lieder stehen als Noten im Text, zum Nachlesen und Selberschreiben:
//
//   "[C] G4:3 A4:1 G4:2 E4:6 -:4"
//   G4:3  Note G in der Oktave 4, drei Sechzehntel lang. F#4 ist Fis, Bb4 ist B.
//   -:4   Pause, vier Sechzehntel
//   [C]   Begleitung mit der linken Hand: C-Dur, leise dazu
//
//   FlitziKlavier::start(ton);                 // einmal in setup(), nach ton.begin(…, 16000, …)
//   FlitziKlavier::spiele(noten, 95);          // 95 Viertel pro Minute
//   FlitziKlavier::spielt();                   // läuft das Lied noch?
//   FlitziKlavier::fortschritt();              // wie weit ist es? 0 bis 1
#pragma once

#include <math.h>
#include <stdint.h>

namespace FlitziKlavier {
static const int RATE = 16000;

namespace intern {
struct Saite { uint32_t phase, schritt; float laut, abfall; };
static Saite saiten[8] = {};
static int naechste = 0;
static int8_t welle[256];
static bool gestimmt = false;
static const char* volatile neuesLied = nullptr;                 // Wunsch von außen, der Ton holt ihn sich ab
static volatile int neuesTempo = 100;
static volatile bool haltAn = false;
static const char* lied = nullptr;
static uint32_t sechzehntel = 2400, warten = 0;
static volatile bool laeuft = false, pause = false;
static bool auftakt = false;                                      // die kurze Stille vor dem ersten Ton
static volatile int rechts = 60, links = 48;                     // zuletzt angeschlagen, für das Bild
static volatile uint32_t anschlaege = 0;
static volatile uint32_t gespielt = 0, gesamt = 0;                // Samples: schon gespielt und das ganze Lied

static void stimmen() {                                          // eine Klavierwelle: Grundton und ein paar Obertöne
  for (int i = 0; i < 256; i++) {
    float w = i * 6.2831853f / 256;
    welle[i] = (int8_t)(74 * (sinf(w) + 0.42f * sinf(2 * w) + 0.18f * sinf(3 * w) + 0.08f * sinf(4 * w)));
  }
  gestimmt = true;
}

static void taste(int note, float laut) {
  Saite& s = saiten[naechste];
  naechste = (naechste + 1) & 7;
  float f = 440.0f * powf(2, (note - 69) / 12.0f);
  s.phase = 0;
  s.schritt = (uint32_t)(f / RATE * 4294967296.0f);
  s.laut = laut;
  s.abfall = expf(-(1.6f + f / 330.0f) / RATE);                  // hohe Töne verklingen schneller
}

static int tonNr(const char*& p) {                               // liest C, F#, Bb … ohne Oktave
  static const int8_t STUFE[] = {9, 11, 0, 2, 4, 5, 7};          // A … G
  int n = STUFE[*p++ - 'A'];
  if (*p == '#') { n++; p++; } else if (*p == 'b') { n--; p++; }
  return n;
}

static void lies() {                                             // bis zur nächsten Note oder Pause
  while (lied) {
    while (*lied == ' ') lied++;
    if (!*lied) { lied = nullptr; laeuft = false; return; }
    if (*lied == '[') {
      lied++;
      int n = 48 + tonNr(lied);
      if (n > 55) n -= 12;
      bool moll = *lied == 'm';
      while (*lied && *lied++ != ']') {}
      taste(n, 0.34f); taste(n + (moll ? 3 : 4), 0.2f); taste(n + 7, 0.2f);
      links = n;
      continue;
    }
    int note = 0;
    if (*lied == '-') lied++;
    else if (*lied >= 'A' && *lied <= 'G') { note = tonNr(lied); note += 12 * (*lied++ - '0' + 1); }
    else { lied++; continue; }
    int lang = 0;
    if (*lied == ':') { lied++; while (*lied >= '0' && *lied <= '9') lang = lang * 10 + *lied++ - '0'; }
    if (note) { taste(note, 0.62f); rechts = note; anschlaege = anschlaege + 1; }
    warten = lang * sechzehntel;
    if (warten) return;
  }
}
}  // namespace intern

// Füllt puffer mit n Samples. Gibt zurück, ob noch etwas klingt.
inline bool mische(int16_t* puffer, int n) {
  using namespace intern;
  if (!gestimmt) stimmen();
  if (haltAn) { haltAn = false; lied = nullptr; laeuft = false; for (auto& s : saiten) s.abfall = 0.998f; }
  if (neuesLied) { lied = neuesLied; neuesLied = nullptr; sechzehntel = RATE * 15 / neuesTempo; warten = RATE / 5; pause = false; laeuft = true; gespielt = 0; auftakt = true; }
  bool klingt = false;
  for (int i = 0; i < n; i++) {
    if (lied && !pause) { if (!warten) { auftakt = false; lies(); } if (warten) { warten--; if (!auftakt) gespielt = gespielt + 1; } }
    float v = 0;
    for (auto& s : saiten) {
      if (s.laut < 0.002f) continue;
      v += welle[s.phase >> 24] * s.laut;
      s.phase += s.schritt; s.laut *= s.abfall;
      klingt = true;
    }
    v *= 135;
    puffer[i] = (int16_t)(v > 32000 ? 32000 : (v < -32000 ? -32000 : v));
  }
  return klingt || lied;
}

inline void spiele(const char* noten, int tempo) {
  uint32_t lang = 0;                                              // alle Notenlängen zusammen, das sind die Zahlen hinter dem Doppelpunkt
  for (const char* p = noten; *p;) if (*p++ == ':') { uint32_t l = 0; while (*p >= '0' && *p <= '9') l = l * 10 + *p++ - '0'; lang += l; }
  intern::gesamt = lang * (RATE * 15 / tempo);
  intern::neuesTempo = tempo; intern::laeuft = true; intern::neuesLied = noten;
}
inline void stopp() { intern::haltAn = true; }
inline void pause(bool an) { intern::pause = an; }
inline bool pause() { return intern::pause; }
inline bool spielt() { return intern::laeuft; }
inline float fortschritt() {                                     // 0 am Anfang, 1 am Ende
  using namespace intern;
  if (neuesLied || !gesamt) return 0;
  float f = (float)gespielt / gesamt;
  return f > 1 ? 1 : f;
}
inline int rechteHand() { return intern::rechts; }
inline int linkeHand() { return intern::links; }
inline uint32_t anschlaege() { return intern::anschlaege; }
}  // namespace FlitziKlavier

// ---------------------------------------------------------------- Auf dem ESP32
#if defined(ARDUINO) && defined(ESP32)
#include <Arduino.h>
#include <ESP_I2S.h>

namespace FlitziKlavier {
namespace intern {
static I2SClass* i2s = nullptr;
static void aufgabe(void*) {
  static int16_t puffer[256];
  bool lief = false;
  for (;;) {
    bool klingt = mische(puffer, 256);
    if (klingt || lief) i2s->write((uint8_t*)puffer, sizeof(puffer));   // am Ende einmal Stille hinterher
    else vTaskDelay(pdMS_TO_TICKS(10));
    lief = klingt;
  }
}
}  // namespace intern
inline void start(I2SClass& ton) {
  intern::i2s = &ton;
  xTaskCreatePinnedToCore(intern::aufgabe, "FlitziKlavier", 4096, nullptr, 2, nullptr, 0);
}
}  // namespace FlitziKlavier
#endif
