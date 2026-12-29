// FlitziEmpfang: zeigt, wie laut das GPS jeden einzelnen Satelliten hört, auch wenn es den Ort noch nicht kennt.
//
//   char c = Serial1.read(); gps.encode(c); FlitziEmpfang::hoere(c, millis());   // jedes Zeichen vom GPS
//   FlitziEmpfang::gehoert(millis());     // so viele Satelliten kommen an
//   FlitziEmpfang::stark(millis());       // so viele davon laut genug. Vier braucht das GPS mindestens
//   FlitziEmpfang::bestes(millis());      // das lauteste Signal, 0 bis etwa 50
//   FlitziEmpfang::alsJson(text, sizeof text, millis(), ort, hilft, hdop);   // für FlitziWeb::satelliten()
//   FlitziEmpfang::zeichne(oled, millis());   // Balken rechts neben dem Gesicht (nach <U8g2lib.h> einbinden)
//
// Das GPS schickt dafür jede Sekunde Zeilen wie $GPGSV,3,1,11,07,45,120,38,…: Satellit 7 kommt mit Stärke 38 an.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace FlitziEmpfang {

static const int GUT = 25, GENUG = 4;

namespace intern {
struct Satellit { uint16_t wer; uint8_t laut; uint32_t seit; };
static Satellit liste[40];
static int anzahl = 0;
static char zeile[100];
static int lang = 0;
static uint32_t letztesZeichen = 0;

inline void aufraeumen(uint32_t ms) {                    // 6 Sekunden nichts gehört: weg
  for (int i = 0; i < anzahl;) if (ms - liste[i].seit > 6000) liste[i] = liste[--anzahl]; else i++;
}

inline void merke(uint16_t wer, int laut, uint32_t ms) {
  for (int i = 0; i < anzahl; i++)
    if (liste[i].wer == wer) { liste[i].laut = laut; liste[i].seit = ms; return; }
  if (anzahl < 40) liste[anzahl++] = {wer, (uint8_t)laut, ms};
}

inline void lies(uint32_t ms) {
  zeile[lang] = 0;
  char* stern = strchr(zeile, '*');
  if (zeile[0] != '$' || lang < 12 || strncmp(zeile + 3, "GSV,", 4) || !stern) return;
  uint8_t summe = 0;
  for (char* p = zeile + 1; p < stern; p++) summe ^= *p;
  if (summe != strtol(stern + 1, nullptr, 16)) return;   // unterwegs verstümmelt
  *stern = 0;
  char* feld[24]; int n = 0;
  for (char* p = zeile; p && n < 24;) { feld[n++] = p; p = strchr(p, ','); if (p) *p++ = 0; }
  for (int i = 4; i + 3 < n; i += 4) {                   // immer vier Felder: Nummer, Höhe, Richtung, Stärke
    int laut = atoi(feld[i + 3]);
    if (feld[i][0] && laut > 0 && laut < 100) merke((zeile[2] << 8) ^ atoi(feld[i]), laut, ms);
  }
}
}  // namespace intern

inline void hoere(char c, uint32_t ms) {
  using namespace intern;
  letztesZeichen = ms;
  if (c == '$') lang = 0;
  if (c == '\n' || c == '\r') { if (lang) lies(ms); lang = 0; }
  else if (lang < (int)sizeof(zeile) - 1) zeile[lang++] = c;
}

inline int gehoert(uint32_t ms) { intern::aufraeumen(ms); return intern::anzahl; }
inline int stark(uint32_t ms) { int n = gehoert(ms), k = 0; for (int i = 0; i < n; i++) k += intern::liste[i].laut >= GUT; return k; }
inline int bestes(uint32_t ms) { int n = gehoert(ms), b = 0; for (int i = 0; i < n; i++) if (intern::liste[i].laut > b) b = intern::liste[i].laut; return b; }
inline bool stumm(uint32_t ms) { return ms - intern::letztesZeichen > 4000; }     // das GPS schickt gar nichts: Kabel prüfen

inline bool still(uint32_t ms) { return ms - intern::letztesZeichen > 2200; }      // es meldet sich sonst jede Sekunde

// {"stumm":0,"ort":1,"hilft":8,"hdop":1.2,"sat":[["P",7,38],…]}: System (P GPS, L GLONASS, A Galileo, B BeiDou), Nummer, Stärke
inline void alsJson(char* z, size_t gross, uint32_t ms, bool ort, int hilft, float hdop) {
  int n = gehoert(ms);
  size_t p = snprintf(z, gross, "{\"stumm\":%d,\"ort\":%d,\"hilft\":%d,\"hdop\":%.1f,\"gut\":%d,\"genug\":%d,\"sat\":[", stumm(ms), ort, ort ? hilft : 0, ort ? hdop : 0.0f, GUT, GENUG);
  for (int i = 0; i < n && p + 20 < gross; i++) {
    char s = intern::liste[i].wer >> 8;
    if (s < 'A' || s > 'Z') s = '?';
    p += snprintf(z + p, gross - p, "%s[\"%c\",%d,%d]", i ? "," : "", s, intern::liste[i].wer & 255, intern::liste[i].laut);
  }
  snprintf(z + p, gross - p, "]}");
}

template <class D> void zeichne(D& d, uint32_t ms) {
  auto mitte = [&](int y, const char* s) { d.drawStr(98 - d.getStrWidth(s) / 2, y, s); };
  d.setFont(u8g2_font_6x12_tf);
  if (stumm(ms)) { mitte(14, "GPS ist"); mitte(27, "stumm."); mitte(44, "Kabel T"); mitte(57, "an D7?"); return; }
  int n = gehoert(ms);
  char z[24];
  if (!n) {                                              // Funkwellen, damit man sieht: Flitzi sucht
    mitte(10, "Ich"); mitte(21, "lausche");
    for (int i = 0; i < 3; i++) { int r = (ms / 60 + i * 8) % 24; if (r > 1) d.drawCircle(98, 47, r, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT); }
    d.drawDisc(98, 47, 2);
    mitte(61, "Raus!");
    return;
  }
  uint8_t laut[40];
  for (int i = 0; i < n; i++) {                          // die lautesten zuerst
    int j = i;
    for (; j > 0 && laut[j - 1] < intern::liste[i].laut; j--) laut[j] = laut[j - 1];
    laut[j] = intern::liste[i].laut;
  }
  snprintf(z, sizeof z, "%d geh\xf6" "rt", n); mitte(10, z);
  int grenze = 49 - GUT * 34 / 50;
  for (int x = 68; x < 128; x += 4) d.drawPixel(x, grenze);   // ab hier ist ein Signal stark genug
  for (int i = 0; i < n && i < 10; i++) {
    int h = laut[i] * 34 / 50; if (h > 34) h = 34; if (h < 1) h = 1;
    if (laut[i] >= GUT) d.drawBox(69 + i * 6, 49 - h, 5, h); else d.drawFrame(69 + i * 6, 49 - h, 5, h);
  }
  d.drawLine(68, 50, 127, 50);
  int k = stark(ms);
  d.setFont(u8g2_font_5x8_tf);
  if (k < GENUG) { snprintf(z, sizeof z, "%d/%d stark", k, GENUG); mitte(61, z); }
  else mitte(61, ms % 1000 < 700 ? "Gleich!" : "");
}

}  // namespace FlitziEmpfang
