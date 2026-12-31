// Display: das Display auf dem Rechner des Empfängers, Waveshare ESP32-S3-Touch-LCD-1.47 (Treiber JD9853).
//
// Pins und Startbefehle stammen aus dem Beispiel 01_gfx_helloworld von Waveshare zu genau diesem Board.
#pragma once
#include <SPI.h>
#include "Bild.h"

namespace Display {
static const int TAKT = 38, DATEN = 39, WAHL = 21, BEFEHL = 45, NEUSTART = 40, LICHT = 46;
static const int RAND = 34;                                 // der Treiber kann 240 Spalten, das Glas zeigt 172 davon in der Mitte
static SPISettings TEMPO(40000000, MSBFIRST, SPI_MODE3);

namespace intern {
// Je Befehl: Nummer, Anzahl der Werte, Werte
static const uint8_t START[] = {
  0xDF, 2, 0x98, 0x53,  0xB2, 1, 0x23,  0xB7, 4, 0x00, 0x47, 0x00, 0x6F,  0xBB, 6, 0x1C, 0x1A, 0x55, 0x73, 0x63, 0xF0,
  0xC0, 2, 0x44, 0xA4,  0xC1, 1, 0x16,  0xC3, 8, 0x7D, 0x07, 0x14, 0x06, 0xCF, 0x71, 0x72, 0x77,
  0xC4, 12, 0x00, 0x00, 0xA0, 0x79, 0x0B, 0x0A, 0x16, 0x79, 0x0B, 0x0A, 0x16, 0x82,
  0xC8, 32, 0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
            0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
  0xD0, 5, 0x04, 0x06, 0x6B, 0x0F, 0x00,  0xD7, 2, 0x00, 0x30,  0xE6, 1, 0x14,
  0xDE, 1, 0x01,  0xB7, 5, 0x03, 0x13, 0xEF, 0x35, 0x35,  0xC1, 3, 0x14, 0x15, 0xC0,  0xC2, 2, 0x06, 0x3A,  0xC4, 2, 0x72, 0x12,  0xBE, 1, 0x00,
  0xDE, 1, 0x02,  0xE5, 3, 0x00, 0x02, 0x00,  0xE5, 3, 0x01, 0x02, 0x00,
  0xDE, 1, 0x00,  0x35, 1, 0x00,  0x3A, 1, 0x05,  0x2A, 4, 0x00, 0x22, 0x00, 0xCD,  0x2B, 4, 0x00, 0x00, 0x01, 0x3F,
  0xDE, 1, 0x02,  0xE5, 3, 0x00, 0x02, 0x00,  0xDE, 1, 0x00,  0x36, 1, 0x00,  0x21, 0};

inline void sende(uint8_t befehl, const uint8_t* werte = nullptr, int anzahl = 0) {
  digitalWrite(BEFEHL, LOW); SPI.write(befehl);
  digitalWrite(BEFEHL, HIGH);
  if (anzahl) SPI.writeBytes(werte, anzahl);
}
inline void anfang() { SPI.beginTransaction(TEMPO); digitalWrite(WAHL, LOW); }
inline void ende() { digitalWrite(WAHL, HIGH); SPI.endTransaction(); }
}  // namespace intern

inline void start() {
  using namespace intern;
  for (int pin : {WAHL, BEFEHL, NEUSTART, LICHT}) pinMode(pin, OUTPUT);
  digitalWrite(LICHT, LOW); digitalWrite(WAHL, HIGH);
  digitalWrite(NEUSTART, LOW); delay(10); digitalWrite(NEUSTART, HIGH); delay(120);
  SPI.begin(TAKT, -1, DATEN, -1);
  anfang(); sende(0x11); ende();                            // aufwachen
  delay(120);
  anfang();
  for (size_t i = 0; i < sizeof START; i += 2 + START[i + 1]) sende(START[i], START + i + 2, START[i + 1]);
  ende();
  delay(10);
  anfang(); sende(0x29); ende();                            // Anzeige an, das Licht kommt mit dem ersten Bild
}

// Schickt das ganze Bild, etwa 25 Millisekunden. Auf dem Kopf stehend, wenn das Board andersherum steckt.
inline void zeige(bool kopfueber) {
  using namespace intern;
  static uint8_t zeile[Bild::BREITE * 2];
  uint8_t farben[Bild::FARBEN][2];
  for (int i = 0; i < Bild::FARBEN; i++) {
    const uint32_t f = Bild::RGB[i];
    const uint16_t kurz = (f >> 8 & 0xF800) | (f >> 5 & 0x07E0) | (f >> 3 & 0x001F);
    farben[i][0] = kurz >> 8; farben[i][1] = kurz;
  }
  const uint8_t drehung = kopfueber ? 0xC0 : 0x00, spalten[] = {0, RAND, 0, RAND + Bild::BREITE - 1}, zeilen[] = {0, 0, (Bild::HOEHE - 1) >> 8, (Bild::HOEHE - 1) & 0xFF};
  anfang();
  sende(0x36, &drehung, 1); sende(0x2A, spalten, 4); sende(0x2B, zeilen, 4); sende(0x2C);
  for (auto& reihe : Bild::punkte) {
    for (int x = 0; x < Bild::BREITE; x++) memcpy(zeile + x * 2, farben[reihe[x]], 2);
    SPI.writeBytes(zeile, sizeof zeile);
  }
  ende();
  digitalWrite(LICHT, HIGH);
}
}  // namespace Display
