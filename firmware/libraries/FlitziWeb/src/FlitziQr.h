// FlitziQr: QR-Codes für Flitzis Display, damit das Handy ohne Tippen ins WLAN und auf die Startseite kommt.
// Benutzt wird es über FlitziWeb::qrCode(oled), siehe FlitziWeb.h.
//
// Immer dieselbe Größe: 29 × 29 Punkte (Version 3, Fehlerstufe L), Platz für 53 Zeichen. Doppelt so groß
// gezeichnet passt das gerade auf 64 Zeilen. tools/qr.py macht dieselben Codes für die Bauanleitung.
#pragma once
#include <stdint.h>
#include <string.h>
#include "FlitziVersion.h"

extern "C" const uint8_t u8g2_font_6x12_tf[], u8g2_font_5x7_tf[];   // Schriften aus U8g2, das der Sketch erst nach FlitziWeb.h einbindet

namespace FlitziQr {

static const int N = 29;
struct Code { bool an[N][N], fest[N][N]; };              // [Zeile][Spalte]; fest: gehört zum Muster, nicht zum Text

inline void setze(Code& c, int x, int y, bool an) {
  if (x < 0 || y < 0 || x >= N || y >= N) return;
  c.an[y][x] = an; c.fest[y][x] = true;
}

inline uint8_t mal(uint8_t a, uint8_t b) {               // Rechnen wie im QR-Standard (GF 256)
  uint8_t e = 0;
  for (int i = 7; i >= 0; i--) { e = (e << 1) ^ ((e >> 7) * 0x1D); if ((b >> i) & 1) e ^= a; }
  return e;
}

inline bool mache(Code& c, const char* text) {           // false: Text zu lang
  const int DATEN = 55, PRUEF = 15;
  size_t n = strlen(text);
  if (n > 53) return false;
  memset(&c, 0, sizeof c);

  uint8_t w[DATEN + PRUEF] = {};
  w[0] = 0x40 | (n >> 4); w[1] = n << 4;                 // „ab hier Text“ und die Länge, um ein halbes Byte versetzt
  for (size_t i = 0; i < n; i++) { w[i + 1] |= (uint8_t)text[i] >> 4; w[i + 2] = (uint8_t)text[i] << 4; }
  for (int i = n + 2, k = 0; i < DATEN; i++, k++) w[i] = k % 2 ? 0x11 : 0xEC;

  uint8_t teiler[PRUEF] = {}, wurzel = 1;                // Prüfzeichen (Reed-Solomon)
  teiler[PRUEF - 1] = 1;
  for (int i = 0; i < PRUEF; i++) {
    for (int j = 0; j < PRUEF; j++) { teiler[j] = mal(teiler[j], wurzel); if (j + 1 < PRUEF) teiler[j] ^= teiler[j + 1]; }
    wurzel = mal(wurzel, 2);
  }
  uint8_t* rest = w + DATEN;
  for (int i = 0; i < DATEN; i++) {
    uint8_t f = w[i] ^ rest[0];
    memmove(rest, rest + 1, PRUEF - 1); rest[PRUEF - 1] = 0;
    for (int j = 0; j < PRUEF; j++) rest[j] ^= mal(teiler[j], f);
  }

  for (int i = 0; i < N; i++) { setze(c, 6, i, i % 2 == 0); setze(c, i, 6, i % 2 == 0); }
  const int ECKE[3][2] = { { 3, 3 }, { N - 4, 3 }, { 3, N - 4 } };
  for (auto& e : ECKE)
    for (int y = -4; y <= 4; y++) for (int x = -4; x <= 4; x++) {
      int d = abs(x) > abs(y) ? abs(x) : abs(y);
      setze(c, e[0] + x, e[1] + y, d != 2 && d != 4);
    }
  for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) setze(c, 22 + x, 22 + y, (abs(x) > abs(y) ? abs(x) : abs(y)) != 1);
  const int FORMAT = 0x77C4;                             // Stufe L, Maske 0
  for (int i = 0; i < 15; i++) {
    bool an = (FORMAT >> i) & 1;
    if (i < 6) setze(c, 8, i, an); else if (i < 8) setze(c, 8, i + 1, an); else if (i == 8) setze(c, 7, 8, an); else setze(c, 14 - i, 8, an);
    if (i < 8) setze(c, N - 1 - i, 8, an); else setze(c, 8, N - 15 + i, an);
  }
  setze(c, 8, N - 8, true);

  int bit = 0;                                           // Text im Zickzack von rechts unten einfüllen
  for (int rechts = N - 1; rechts >= 1; rechts -= 2) {
    if (rechts == 6) rechts = 5;
    for (int i = 0; i < N; i++) for (int j = 0; j < 2; j++) {
      int x = rechts - j, y = ((rechts + 1) & 2) == 0 ? N - 1 - i : i;
      if (c.fest[y][x]) continue;
      bool an = bit < (DATEN + PRUEF) * 8 && ((w[bit / 8] >> (7 - bit % 8)) & 1);
      bit++;
      c.an[y][x] = an != ((x + y) % 2 == 0);
    }
  }
  return true;
}

// Links der Code (dunkel auf leuchtendem Grund, wie auf Papier), rechts drei kurze Zeilen
template <class OLED> void male(OLED& oled, const Code& c, const char* a, const char* b, const char* d) {
  oled.clearBuffer();
  oled.setDrawColor(1);
  oled.drawBox(0, 0, 66, 64);
  oled.setDrawColor(0);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (c.an[y][x]) oled.drawBox(4 + 2 * x, 3 + 2 * y, 2, 2);
  oled.setDrawColor(1);
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawUTF8(70, 11, a); oled.drawUTF8(70, 25, b); oled.drawUTF8(70, 39, d);
  oled.setFont(u8g2_font_5x7_tf);                        // welche Firmware läuft
  oled.drawUTF8(70, 54, "Version " FLITZI_VERSION);
  oled.drawUTF8(70, 63, FLITZI_BUILD ? "Build " FLITZI_TEXT(FLITZI_BUILD) : "Eigenbau");
  oled.sendBuffer();
}

// Erst der Code fürs WLAN. Sobald ein Handy da ist, der für die Startseite. Dann geht es los.
// Nach 15 Sekunden ohne Handy oder bei einem Knopfdruck auch.
template <class OLED, class Verbunden, class Offen>
void begruesse(OLED& oled, int knopf, const char* wlan, const char* seite, Verbunden verbunden, Offen offen) {
  static Code c;
  if (!mache(c, wlan)) return;
  pinMode(0, INPUT_PULLUP); pinMode(knopf, INPUT_PULLUP);
  bool da = false, los = false;                          // los: Knopf war schon einmal offen, klemmt also nicht
  male(oled, c, "Handy-", "Kamera", "drauf!");
  for (unsigned long seit = millis(); millis() - seit < (da ? 30000UL : 15000UL); delay(20)) {
    bool gedrueckt = digitalRead(0) == LOW || digitalRead(knopf) == LOW;
    if (gedrueckt && los) break;
    if (!gedrueckt) los = true;
    if (offen()) break;
    if (!da && verbunden()) {
      da = true; seit = millis();
      mache(c, seite);
      male(oled, c, "Super!", "Nochmal", "scannen");
    }
  }
  // Dieser Druck zählt nicht fürs Spiel: loslassen abwarten, aber nicht ewig, falls der Knopf klemmt
  for (int i = 0; i < 400 && los && (digitalRead(0) == LOW || digitalRead(knopf) == LOW); i++) delay(5);
  delay(60);
}

}  // namespace FlitziQr
