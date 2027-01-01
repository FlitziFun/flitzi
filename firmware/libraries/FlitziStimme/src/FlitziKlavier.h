// FlitziKlavier – Flitzi spielt Klavier. Lieder stehen als Noten im Text, zum Nachlesen und Selberschreiben:
//
//   "[C] G4:3 A4:1 G4:2 E4:6 -:4"
//   G4:3  Note G in der Oktave 4, drei Sechzehntel lang. F#4 ist Fis, Bb4 ist B.
//   -:4   Pause, vier Sechzehntel
//   [C]   Begleitung mit der linken Hand: C-Dur, leise dazu
//
//   FlitziKlavier::band("K-h-S-h-K-h-S-hh");  // dazu Schlagzeug und Bass, 16 Zeichen je Takt: K große Trommel, S kleine, h Becken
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

// Die Band zum Tanzen: Trommeln und Bass laufen im Takt mit. Der Bass spielt den Grundton der linken Hand.
static const char* volatile neuerTakt = nullptr;
static const char* takt = nullptr;
static volatile int schritt = 1;                                  // so viele Längeneinheiten der Noten hat ein Sechzehntel
static int schlag = -1;                                           // Sechzehntel seit Beginn des Lieds
static float trommelLaut = 0, trommelHoehe = 0, trommelPhase = 0, schnarrt = 0, zischt = 0, bassLaut = 0;
static uint32_t bassPhase = 0, bassSchritt = 0, rauschen = 2463534242UL;
static bool mitBass = false;

static void schlage() {
  int i = ++schlag, lang = 0;
  while (takt[lang]) lang++;
  const char c = takt[i % lang];
  if (c == 'K') { trommelLaut = 1; trommelHoehe = 190; trommelPhase = 0; }
  if (c == 'S') { schnarrt = 1; trommelLaut = 0.5f; trommelHoehe = 230; trommelPhase = 0; }
  if (c == 'h') zischt = 1;
  if (!mitBass || i % 2) return;
  bassSchritt = (uint32_t)(440.0f * powf(2, (links - 69 + (i % 4 ? 12 : 0)) / 12.0f) / RATE * 4294967296.0f);   // hüpft zwischen tief und hoch
  bassLaut = 1;
}
static float band() {                                             // ein Sample von Trommeln und Bass
  rauschen ^= rauschen << 13; rauschen ^= rauschen >> 17; rauschen ^= rauschen << 5;
  const float r = (int8_t)(rauschen >> 24);
  static float vorher = 0;
  const float hell = r - vorher; vorher = r;                      // nur das Helle vom Rauschen, das klingt nach Becken
  float v = welle[(uint8_t)(trommelPhase * 256)] * trommelLaut * 0.75f + r * schnarrt * 0.45f + hell * zischt * 0.18f;
  trommelPhase += trommelHoehe / RATE; if (trommelPhase >= 1) trommelPhase -= 1;
  trommelHoehe += (62 - trommelHoehe) * 0.0016f;
  trommelLaut *= 0.99955f; schnarrt *= 0.9991f; zischt *= 0.9972f;
  v += (int8_t)(bassPhase >> 24) * bassLaut * 0.3f;               // Sägezahn: den hört man auch aus dem kleinen Lautsprecher
  bassPhase += bassSchritt; bassLaut *= 0.99985f;
  return v;
}

static volatile float schwungWunsch = 1;                          // 1: normal, 0: leise und langsam, siehe schwung()
static float schwungIst = 1, vorschub = 0;
static volatile float lautstaerke = 1;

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
    if (!*lied) { lied = nullptr; takt = nullptr; laeuft = false; return; }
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
  if (haltAn) { haltAn = false; lied = nullptr; takt = nullptr; trommelLaut = schnarrt = zischt = bassLaut = 0; laeuft = false; for (auto& s : saiten) s.abfall = 0.998f; }
  if (neuesLied) { takt = neuerTakt; neuerTakt = nullptr; schlag = -1; mitBass = false; for (const char* p = neuesLied; *p; p++) mitBass |= *p == '['; lied = neuesLied; neuesLied = nullptr; sechzehntel = RATE * 15 / neuesTempo; warten = RATE / 5; pause = false; laeuft = true; gespielt = 0; auftakt = true; }
  bool klingt = false;
  for (int i = 0; i < n; i++) {
    schwungIst += (schwungWunsch - schwungIst) * 0.0003f;         // weich, sonst knackt es
    vorschub += 0.5f + 0.5f * schwungIst;                         // ohne Schwung läuft das Lied halb so schnell, die Töne bleiben gleich hoch
    const bool vor = vorschub >= 0.9999f;
    if (vor) vorschub -= 1;
    if (lied && !pause && vor) { if (!warten) { auftakt = false; lies(); } if (warten) { warten--; if (!auftakt) gespielt = gespielt + 1; } }
    float v = 0;
    if (takt && lied && !pause && !auftakt && gespielt / (sechzehntel * schritt) != (uint32_t)schlag) schlage();
    if (takt) { v += band(); klingt = true; }
    for (auto& s : saiten) {
      if (s.laut < 0.002f) continue;
      v += welle[s.phase >> 24] * s.laut;
      s.phase += s.schritt; s.laut *= s.abfall;
      klingt = true;
    }
    v *= 135 * (0.3f + 0.7f * schwungIst) * lautstaerke;
    puffer[i] = (int16_t)(v > 32000 ? 32000 : (v < -32000 ? -32000 : v));
  }
  return klingt || lied;
}

inline void spiele(const char* noten, int tempo) {
  uint32_t lang = 0;                                              // alle Notenlängen zusammen, das sind die Zahlen hinter dem Doppelpunkt
  for (const char* p = noten; *p;) if (*p++ == ':') { uint32_t l = 0; while (*p >= '0' && *p <= '9') l = l * 10 + *p++ - '0'; lang += l; }
  intern::gesamt = lang * (RATE * 15 / tempo);
  intern::schwungWunsch = 1; intern::neuesTempo = tempo; intern::laeuft = true; intern::neuesLied = noten;
}
// Vor spiele(), gilt für dieses eine Lied. schritt 4 für Klingeltöne aus FlitziMelodie, dort sind die Längen feiner
inline void band(const char* takt, int schritt = 1) { intern::neuerTakt = takt; intern::schritt = schritt; }
// Musik einschlafen lassen: 1 normal, 0 leise und halb so schnell. Jedes neue Lied beginnt wieder mit 1
inline void schwung(float s) { intern::schwungWunsch = s; }
// Gilt, bis jemand etwas anderes sagt: 1 normal, 0 stumm
inline void laut(float f) { intern::lautstaerke = f; }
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
inline uint32_t viertel() { return intern::gespielt / (intern::sechzehntel * 4 * intern::schritt); }   // so viele Viertel des Lieds sind vorbei
inline float viertelWeit() { return intern::gespielt % (intern::sechzehntel * 4 * intern::schritt) / float(intern::sechzehntel * 4 * intern::schritt); }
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
static bool (*volatile mitspieler)(int16_t*, int) = nullptr;
static void aufgabe(void*) {
  static int16_t puffer[256];
  bool lief = false;
  for (;;) {
    bool klingt = mische(puffer, 256);
    if (mitspieler && mitspieler(puffer, 256)) klingt = true;
    if (klingt || lief) i2s->write((uint8_t*)puffer, sizeof(puffer));   // am Ende einmal Stille hinterher
    else vTaskDelay(pdMS_TO_TICKS(10));
    lief = klingt;
  }
}
}  // namespace intern
// Darf mehrmals gerufen werden: Song-Quiz, Metronom und die Spiele teilen sich eine Aufgabe, sonst klingt es zerhackt.
inline void start(I2SClass& ton) {
  if (intern::i2s) return;
  intern::i2s = &ton;
  xTaskCreatePinnedToCore(intern::aufgabe, "FlitziKlavier", 4096, nullptr, 2, nullptr, 0);
}
// Wer mit der Musik zusammen klingen will, legt seine Samples in den Puffer dazu: FlitziKlavier::mit(FlitziStimme::dazu)
inline void mit(bool (*dazu)(int16_t*, int)) { intern::mitspieler = dazu; }
}  // namespace FlitziKlavier
#endif
