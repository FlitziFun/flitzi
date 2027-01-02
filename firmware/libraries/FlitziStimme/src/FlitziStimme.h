// FlitziStimme – Flitzis Pieps-Sprache für den Lautsprecher (MAX98357A, I²S)
//
// Flitzi spricht nicht mit Wörtern, sondern mit Piepsern: kurze Silben, die
// hoch- und runtergleiten, trillern oder wackeln. Jeder Satz wird jedes Mal
// ein bisschen anders zusammengewürfelt, deshalb klingt es wie Plappern.
//
//   HALLO      fröhlich nach oben            beim Einschalten
//   PLAPPERN   ein paar zufällige Silben     ab und zu, wenn Flitzi sich langweilt
//   FRAGE      endet nach oben               „Hä?“
//   JA         zwei kurze helle Piepser      Knopf gedrückt
//   FREUDE     schnelles Trillern            schnell unterwegs
//   WUIII      langer Gleiter nach oben      Sprung
//   SCHRECK    Alarm-Schrei, wackelnd runter fallen gelassen: Flitzi in Gefahr!
//   BRUMMEL    tief und knurrig              Bremsen
//   SCHWINDEL  wackelig nach unten           schwindelig
//   TRAURIG    langsam abwärts               Rekord gelöscht
//   MUEDE      gähnend, ganz tief            schläft ein
//   REKORD     Fanfare mit Triller           neuer Rekord
//   KLING      heller, langer Ton            beim Mitzählen auf der Schaukel
//   HIER       lauter Ruf, dreimal hoch      „Flitzi suchen“ am Handy
//
// So benutzt man es (siehe firmware/flitzi/flitzi.ino):
//
//   #include <FlitziStimme.h>
//   FlitziStimme::start(ton);               // in setup(), nach ton.begin(...) mit 16000 Hz
//   FlitziStimme::sage(FlitziStimme::HALLO);
//
// Dazu ein kleines Schlagzeug, das über die Stimme gemischt wird:
//
//   FlitziStimme::trommel(FlitziStimme::TROMMEL_TIEF);   // auch TROMMEL_HOCH, BECKEN und KNUSPER, ein Biss in den Keks
//
//   FlitziStimme::klavierton(60);                        // ein Ton vom Klavier, 60 ist das mittlere C
//
// Und ein Ton, der stehen bleibt, für Experimente mit Tönen:
//
//   FlitziStimme::dauerton(441);                         // Hertz, 0: aus
//
// Die Töne laufen in einer eigenen Aufgabe (Task) nebenher: sage() kehrt
// sofort zurück, Flitzis Gesicht bleibt flüssig.
#pragma once

#include <math.h>
#include <stdint.h>

namespace FlitziStimme {

enum Laut { HALLO, PLAPPERN, FRAGE, JA, FREUDE, WUIII, SCHRECK, BRUMMEL, SCHWINDEL, TRAURIG, MUEDE, REKORD, SCHNARCHEN, AUFWACHEN, NEIN, KICHERN, HIER, PIEP, HOPP, DUCKEN, BUMS, KLING, ANZAHL_LAUTE };

static const int RATE = 16000;   // Samples pro Sekunde

// Eine Silbe: Ton von … bis (Hz), Dauer, Art
enum Art : uint8_t { GLEITEN, TRILLER, WACKELN, PAUSE, KNURREN };
struct Silbe { float von, bis; uint16_t ms; Art art; float laut; };

namespace intern {
static const int MAX = 28;
static Silbe satz[MAX];
static int anzahl = 0, nr = 0;
static uint32_t pos = 0, laenge = 0;
static float phase = 0, phase2 = 0, lautstaerke = 0.55f;
static uint32_t zufallWert = 4711;

static float zufall() {
  zufallWert = zufallWert * 1103515245u + 12345u;
  return ((zufallWert >> 8) & 0xFFFF) / 65535.0f;
}
static float zwischen(float a, float b) { return a + (b - a) * zufall(); }

static void dazu(float von, float bis, int ms, Art art = GLEITEN, float laut = 1) {
  if (anzahl < MAX) satz[anzahl++] = {von, bis, (uint16_t)ms, art, laut};
}
static void pause(int ms) { dazu(0, 0, ms, PAUSE, 0); }

// eine zufällige Plapper-Silbe
static void silbe(float tief = 900, float hoch = 2800) {
  float a = zwischen(tief, hoch), b = zwischen(tief, hoch);
  int ms = (int)zwischen(45, 130);
  float w = zufall();
  dazu(a, b, ms, w < 0.6f ? GLEITEN : (w < 0.85f ? TRILLER : WACKELN));
  if (zufall() < 0.7f) pause((int)zwischen(15, 60));
}

static void plane(Laut l) {
  anzahl = 0;
  switch (l) {
    case HALLO:
      dazu(1100, 1800, 70); pause(30); dazu(1500, 2400, 90); pause(25); dazu(2000, 2600, 60, TRILLER); pause(20);
      dazu(1800, 3200, 140);
      break;
    case PLAPPERN: {
      int n = 3 + (int)(zufall() * 5);
      for (int i = 0; i < n; i++) silbe();
      break;
    }
    case FRAGE:
      silbe(); silbe(1000, 1800);
      dazu(1200, 1100, 90); pause(20); dazu(1100, 2900, 220);
      break;
    case JA:
      dazu(2200, 2300, 55); pause(40); dazu(2700, 2800, 70);
      break;
    case FREUDE:
      for (int i = 0; i < 3; i++) { dazu(zwischen(1600, 2200), zwischen(2600, 3200), 90, TRILLER); pause(25); }
      dazu(2200, 3400, 120);
      break;
    case WUIII:
      dazu(700, 3400, 550, WACKELN); pause(30); dazu(3000, 3300, 90, TRILLER);
      break;
    case SCHRECK:   // Alarm: hoher wackelnder Schrei, der abstürzt
      dazu(3200, 2600, 180, WACKELN); dazu(2600, 3300, 160, WACKELN); dazu(3300, 2200, 220, WACKELN);
      dazu(2400, 3100, 140, WACKELN); dazu(3100, 500, 650, WACKELN);
      break;
    case BRUMMEL:
      dazu(220, 160, 180, KNURREN); pause(30); dazu(260, 140, 260, KNURREN);
      break;
    case SCHWINDEL:
      dazu(2400, 1800, 260, WACKELN); dazu(1900, 1300, 260, WACKELN); dazu(1400, 700, 420, WACKELN);
      break;
    case TRAURIG:
      dazu(1400, 1250, 260); pause(60); dazu(1200, 900, 300); pause(60); dazu(950, 500, 520, WACKELN, 0.8f);
      break;
    case MUEDE:
      dazu(900, 700, 300, GLEITEN, 0.7f); dazu(700, 300, 700, WACKELN, 0.5f);
      break;
    case SCHNARCHEN:   // einatmen: leises Knarzen, ausatmen: Pfeifen
      dazu(110, 150, 700, KNURREN, 0.3f); pause(250); dazu(1500, 900, 600, GLEITEN, 0.2f);
      break;
    case AUFWACHEN:    // langes Strecken und Gähnen, dann munter
      dazu(450, 1300, 600, WACKELN, 0.6f); dazu(1300, 700, 450, GLEITEN, 0.5f); pause(120);
      dazu(1800, 2600, 70); pause(30); dazu(2200, 3000, 110, TRILLER);
      break;
    case REKORD: {
      const float ton[] = {523, 659, 784, 1047};
      for (int i = 0; i < 4; i++) { dazu(ton[i], ton[i], i == 3 ? 380 : 140); pause(25); }
      dazu(1047 * 2, 1319 * 2, 300, TRILLER); pause(30); dazu(1800, 3400, 180);
      break;
    }
    case NEIN:         // zwei Töne nach unten: „nö-ö“
      dazu(1300, 1200, 130); pause(50); dazu(850, 700, 260);
      break;
    case KICHERN:
      for (int i = 0; i < 6; i++) { float f = zwischen(1900, 2500); dazu(f, f + 500, 55); pause(40); }
      dazu(2300, 3200, 110, TRILLER);
      break;
    case HIER:         // laut und hoch, damit man ihn aus der Schublade hört
      for (int i = 0; i < 3; i++) { dazu(2300, 3100, 150, GLEITEN, 2.4f); pause(50); }
      dazu(2600, 3200, 260, TRILLER, 2.4f);
      break;
    case PIEP:         // Countdown: ein kurzer lauter Ton
      dazu(1000, 1000, 170, GLEITEN, 1.6f);
      break;
    case HOPP:         // hüpft: kurz nach oben
      dazu(480, 1250, 110);
      break;
    case DUCKEN:       // duckt sich: kurz nach unten
      dazu(900, 380, 120);
      break;
    case BUMS:         // stolpert
      dazu(700, 180, 320);
      break;
    case KLING:        // zählt mit: hell und lang, damit man ihn draußen und im Rucksack hört
      dazu(2600, 2600, 350, GLEITEN, 1.6f);   // mehr würde auf „laut“ verzerren
      break;
    default: break;
  }
  nr = 0; pos = 0;
  laenge = anzahl ? satz[0].ms * RATE / 1000 : 0;
}

// Ein Sample der aktuellen Silbe
static float klang(const Silbe& s, float t) {
  if (s.art == PAUSE) return 0;
  float f = s.von + (s.bis - s.von) * t;                                    // gleiten
  if (s.art == TRILLER) f = fmodf(t * s.ms / 1000.0f * 28, 1) < 0.5f ? s.von : s.bis;   // 28 mal pro Sekunde hin und her
  if (s.art == WACKELN) f *= 1 + 0.08f * sinf(t * s.ms / 1000.0f * 6.2832f * 14);
  phase += f / RATE;
  if (phase >= 1) phase -= 1;
  float w;
  if (s.art == KNURREN) {   // tief und kratzig: Rechteck plus Rauheit
    phase2 += 37.0f / RATE; if (phase2 >= 1) phase2 -= 1;
    w = (phase < 0.5f ? 0.8f : -0.8f) * (0.6f + 0.4f * (phase2 < 0.5f));
  } else {                  // Sinus mit etwas Oberton: klingt elektronisch, aber freundlich
    w = sinf(phase * 6.2832f) * 0.8f + sinf(phase * 3 * 6.2832f) * 0.15f;
  }
  // Hüllkurve: weich an und aus, sonst knackt es
  float an = t * s.ms / 6.0f, aus = (1 - t) * s.ms / 10.0f;
  float h = an < 1 ? an : 1;
  if (aus < 1) h *= aus;
  return w * h * s.laut;
}
}  // namespace intern

// Plant einen neuen Satz (ersetzt einen laufenden). Nur intern und für die Vorschau.
inline void beginne(Laut l) { intern::plane(l); }

// Füllt puffer mit bis zu n Samples. Gibt zurück, wie viele es waren (0 = Satz fertig).
inline int erzeuge(int16_t* puffer, int n) {
  using namespace intern;
  int i = 0;
  while (i < n && nr < anzahl) {
    const Silbe& s = satz[nr];
    float t = laenge ? (float)pos / laenge : 1;
    float v = klang(s, t) * lautstaerke;
    puffer[i++] = (int16_t)(v * 32000);
    if (++pos >= laenge) {
      nr++; pos = 0;
      laenge = nr < anzahl ? satz[nr].ms * RATE / 1000 : 0;
    }
  }
  return i;
}

// ---------------------------------------------------------------- Schlagzeug
enum Schlag { TROMMEL_TIEF, TROMMEL_HOCH, BECKEN, KNUSPER, KLAVIERTON };   // ab KLAVIERTON: dazu kommt die Midi-Nummer

namespace intern {
// Bis zu 5 Schläge und Klaviertöne klingen gleichzeitig aus
struct Klang { int art = -1; uint32_t pos = 0; float phase = 0, laut = 0; };
static const int KLAENGE = 5;
static Klang klaenge[KLAENGE];
static bool trommelt() { for (auto& k : klaenge) if (k.art >= 0) return true; return false; }
// Eine Klavierwelle als Tabelle, Grundton und ein paar Obertöne: So viele Sinus je Sample wären dem Board zu viel
static float klavierwelle[256];
static void stimmeKlavier() {
  for (int i = 0; i < 256; i++) { const float w = i * 6.2831853f / 256; klavierwelle[i] = sinf(w) + 0.42f * sinf(2 * w) + 0.18f * sinf(3 * w) + 0.08f * sinf(4 * w); }
}
static uint32_t rauschWert = 99;
static float rauschAlt = 0;
static float rauschen() {
  rauschWert = rauschWert * 1664525u + 1013904223u;
  return ((rauschWert >> 9) & 0x7FFF) / 16384.0f - 1;
}
}  // namespace intern

// Startet einen Schlag. Nur intern und für die Vorschau; im Sketch trommel() benutzen.
inline void schlage(Schlag art) {
  using namespace intern;
  int frei = 0;
  if (art >= KLAVIERTON && klavierwelle[64] == 0) stimmeKlavier();
  for (int i = 0; i < KLAENGE; i++) { if (klaenge[i].art < 0) { frei = i; break; } if (klaenge[i].pos > klaenge[frei].pos) frei = i; }
  klaenge[frei].art = art; klaenge[frei].pos = 0; klaenge[frei].phase = 0; klaenge[frei].laut = 0.3f;
}

// Mischt die laufenden Schläge in puffer (n Samples). Gibt zurück, ob noch etwas klingt.
inline bool mische(int16_t* puffer, int n) {
  using namespace intern;
  bool klingt = false;
  for (Klang& s : klaenge) {
    if (s.art < 0) continue;
    const float hertz = s.art >= KLAVIERTON ? 440 * powf(2, (s.art - KLAVIERTON - 69) / 12.0f) : 0;
    const float abfall = expf(-(1.6f + hertz / 330) / RATE);      // hohe Töne verklingen schneller
    for (int i = 0; i < n; i++) {
      float t = (float)s.pos / RATE, w;
      float r = rauschen(), hell = r - rauschAlt;   // Rauschen ohne Tiefen: zischt
      rauschAlt = r;
      if (s.art >= KLAVIERTON) {
        w = klavierwelle[(int)(s.phase * 256) & 255] * s.laut;
        s.phase += hertz / RATE; if (s.phase >= 1) s.phase -= 1;
        s.laut *= abfall;
        if (s.laut < 0.003f) { s.art = -1; break; }
      } else if (s.art == BECKEN) {
        w = hell * 0.5f * expf(-t * 9) + sinf(t * 6.2832f * 5300) * 0.08f * expf(-t * 14);
        if (t > 0.45f) { s.art = -1; break; }
      } else if (s.art == KNUSPER) {   // drei kurze, dumpfe Knackser
        const float seit = t < 0.022f ? t : t < 0.048f ? t - 0.022f : t - 0.048f;
        s.phase += (r - s.phase) * 0.36f;
        w = s.phase * 2.4f * expf(-seit * 167) * (t < 0.022f ? 1 : 0.7f);
        if (t > 0.08f) { s.art = -1; break; }
      } else {   // Trommel: Ton fällt schnell ab, dazu ein kurzer Klack vom Stock
        float f0 = s.art == TROMMEL_TIEF ? 330 : 520;
        float f = f0 * (0.5f + 0.5f * expf(-t * 30));
        s.phase += f / RATE; if (s.phase >= 1) s.phase -= 1;
        w = sinf(s.phase * 6.2832f) * 0.9f * expf(-t * 22) + hell * 0.35f * expf(-t * 90);
        if (t > 0.2f) { s.art = -1; break; }
      }
      s.pos++;
      float v = puffer[i] + w * lautstaerke * 30000;
      puffer[i] = (int16_t)(v > 32000 ? 32000 : (v < -32000 ? -32000 : v));
    }
    if (s.art >= 0) klingt = true;
  }
  return klingt;
}

// ---------------------------------------------------------------- Saxophon
namespace intern {
static float saxWelle[256];                                  // viele Obertöne, das schnarrt wie ein Rohrblatt
static volatile int saxMidi = 0, saxMs = 0;                  // Wunsch von außen
static float saxHertz = 0, saxZiel = 0, saxPhase = 0, saxLaut = 0;
static int saxPos = 0, saxRest = 0;                          // Samples seit dem Anblasen und bis zum Ende
static bool blaest() { return saxMidi || saxRest > 0 || saxLaut > 0; }
static void stimmeSaxophon() {
  static const float OBER[] = {1, 0.85f, 0.6f, 0.45f, 0.3f, 0.24f, 0.16f, 0.1f, 0.06f};
  for (int i = 0; i < 256; i++) { saxWelle[i] = 0; for (int k = 0; k < 9; k++) saxWelle[i] += OBER[k] * sinf(i * 6.2831853f / 256 * (k + 1) + k * 0.7f) * 0.42f; }
}
}  // namespace intern

// Ein Ton vom Saxophon, 60 ist das mittlere C. Ein neuer Ton löst den alten ab, er bläst immer nur einen.
inline void saxton(int midi, int ms) { intern::saxMs = ms; intern::saxMidi = midi; }

// Mischt das Saxophon in puffer: weich anblasen, kurz von unten in den Ton hinein, bei langen Tönen zittert er ein wenig
inline void blase(int16_t* puffer, int n) {
  using namespace intern;
  if (!blaest()) return;
  if (saxWelle[32] == 0) stimmeSaxophon();
  if (saxMidi) {
    saxZiel = 440 * powf(2, (saxMidi - 69) / 12.0f); saxMidi = 0;
    if (saxLaut < 0.05f) saxHertz = saxZiel * 0.94f;
    saxRest = (saxMs - 35) * (RATE / 1000); saxPos = 0;
  }
  for (int i = 0; i < n; i++) {
    saxLaut += saxRest > 0 ? (0.5f - saxLaut) * 0.004f : -0.0006f;
    if (saxLaut < 0) saxLaut = 0;
    if (saxRest > 0) saxRest--;
    saxHertz += (saxZiel - saxHertz) * 0.0025f;
    const float t = ++saxPos / (float)RATE, zittern = t > 0.25f ? sinf(t * 34) * 0.008f : 0;
    saxPhase += saxHertz * (1 + zittern) / RATE; if (saxPhase >= 1) saxPhase -= 1;
    const float v = puffer[i] + (saxWelle[(int)(saxPhase * 256) & 255] + rauschen() * 0.035f) * saxLaut * lautstaerke * 30000;
    puffer[i] = (int16_t)(v > 32000 ? 32000 : (v < -32000 ? -32000 : v));
  }
}

// ---------------------------------------------------------------- Dauerton
namespace intern {
static volatile int dauerHertz = 0;
static uint32_t dauerPhase = 0, dauerSchritt = 0;            // ganze Zahlen: Zwei Flitzis mit derselben Zahl laufen nicht auseinander
static float dauerLaut = 0;                                  // steigt und fällt weich, sonst knackt es
}  // namespace intern

inline void dauerton(int hertz) { intern::dauerHertz = hertz; }

// Mischt den Dauerton in puffer. Ein reiner Sinus, damit man das Wummern zweier Töne gut zählen kann.
inline bool summe(int16_t* puffer, int n) {
  using namespace intern;
  int hertz = dauerHertz;
  if (hertz) dauerSchritt = (uint32_t)(((uint64_t)hertz << 32) / RATE);
  else if (dauerLaut <= 0) return false;
  for (int i = 0; i < n; i++) {
    dauerLaut += hertz ? 0.003f : -0.003f;
    dauerLaut = dauerLaut > 1 ? 1 : dauerLaut < 0 ? 0 : dauerLaut;
    dauerPhase += dauerSchritt;
    float v = puffer[i] + sinf(dauerPhase * (6.2831853f / 4294967296.0f)) * dauerLaut * lautstaerke * 28000;
    puffer[i] = (int16_t)(v > 32000 ? 32000 : (v < -32000 ? -32000 : v));
  }
  return true;
}

inline void lautstaerke(float wert) { intern::lautstaerke = wert < 0 ? 0 : (wert > 1 ? 1 : wert); }

inline void zufallsStart(uint32_t s) { intern::zufallWert = s ? s : 1; }

}  // namespace FlitziStimme

// ---------------------------------------------------------------- Auf dem ESP32
#if defined(ARDUINO) && defined(ESP32)
#include <Arduino.h>
#include <ESP_I2S.h>

namespace FlitziStimme {
namespace intern {
static I2SClass* i2s = nullptr;
static volatile int wunsch = -1;
static volatile bool spricht = false;
static volatile uint8_t schlagListe[8];
static volatile uint8_t schlagRein = 0, schlagRaus = 0;

static volatile bool verliehen = false, rechnet = false, borgt = false;   // siehe dazu()

// Die nächsten n Samples von allem, was Flitzi gerade sagt und trommelt. Gibt zurück, ob etwas klingt.
static bool fuelle(int16_t* puffer, int n) {
  int w = wunsch;
  if (w >= 0) { wunsch = -1; zufallsStart(esp_random()); plane((Laut)w); spricht = true; }
  while (schlagRaus != schlagRein) { schlage((Schlag)schlagListe[schlagRaus]); schlagRaus = (schlagRaus + 1) & 7; }
  if (!spricht && !trommelt() && !blaest() && !dauerHertz && dauerLaut <= 0) return false;
  int da = spricht ? erzeuge(puffer, n) : 0;
  if (da == 0) spricht = false;
  for (int i = da; i < n; i++) puffer[i] = 0;           // Rest mit Stille füllen
  mische(puffer, n);                                    // Schlagzeug obendrauf
  blase(puffer, n);
  summe(puffer, n);
  return true;
}

static void aufgabe(void*) {
  static int16_t puffer[256];
  for (;;) {
    static bool lief = false;
    rechnet = true;
    const bool frei = !verliehen && !borgt, klingt = frei && fuelle(puffer, 256);
    rechnet = false;
    if (klingt) {
      i2s->write((uint8_t*)puffer, sizeof(puffer));
      lief = true;
    } else if (lief && frei) {   // fertig: einmal Stille hinterher, damit nichts nachbrummt
      for (int i = 0; i < 256; i++) puffer[i] = 0;
      i2s->write((uint8_t*)puffer, sizeof(puffer));
      lief = false;
    } else {
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
}
}  // namespace intern

// Einmal in setup() aufrufen, nachdem ton.begin(I2S_MODE_STD, 16000, …) gelaufen ist.
inline void start(I2SClass& ton) {
  intern::i2s = &ton;
  xTaskCreatePinnedToCore(intern::aufgabe, "FlitziStimme", 4096, nullptr, 2, nullptr, 0);
}

// Flitzi sagt etwas. Kehrt sofort zurück; ein neuer Satz unterbricht den alten.
inline void sage(Laut l) { intern::wunsch = (int)l; }

// Ein Schlag aufs Schlagzeug, wird über die Stimme gemischt. Kehrt sofort zurück.
inline void trommel(Schlag art) {
  intern::schlagListe[intern::schlagRein] = (uint8_t)art;
  intern::schlagRein = (intern::schlagRein + 1) & 7;
}

// Ein Ton vom Klavier, 60 ist das mittlere C. Kehrt sofort zurück.
inline void klavierton(int midi) { trommel((Schlag)(KLAVIERTON + midi)); }

// Stimme und Musik zugleich: Solange die Stimme verliehen ist, schreibt sie nicht selbst in den Lautsprecher.
// Dann holt FlitziKlavier sie mit dazu() ab und mischt sie in die Musik. Sonst schrieben beide abwechselnd, und es klänge zerhackt.
inline void verleihe(bool an) { intern::verliehen = an; }
inline bool dazu(int16_t* puffer, int n) {
  using namespace intern;
  static int16_t eigen[256];
  borgt = true;
  const bool klingt = verliehen && !rechnet && n <= 256 && fuelle(eigen, n);
  borgt = false;
  if (klingt) for (int i = 0; i < n; i++) { float v = puffer[i] + eigen[i] * 0.7f; puffer[i] = (int16_t)(v > 32000 ? 32000 : (v < -32000 ? -32000 : v)); }
  return klingt;
}

// Redet Flitzi gerade?
inline bool spricht() { return intern::spricht || intern::wunsch >= 0; }
}  // namespace FlitziStimme
#endif
