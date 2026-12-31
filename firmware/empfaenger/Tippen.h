// Tippen: wo jemand auf das Display des Empfängers tippt. Chip AXS5106L, Pins und Ablauf aus dem Beispiel 03_lvgl_arduino_v8 von Waveshare.
#pragma once
#include <Wire.h>
#include "Bild.h"

namespace Tippen {
static const int DATEN = 42, TAKT = 41, NEUSTART = 47, MELDET = 48;
static const uint8_t CHIP = 0x63, PUNKTE = 0x01;
static const uint32_t LOSGELASSEN = 200;                    // solange ein Finger liegt, meldet der Chip laufend

namespace intern {
static volatile bool neues = false;
static void IRAM_ATTR gemeldet() { neues = true; }

inline bool lies(int& x, int& y) {
  uint8_t d[6] = {};
  Wire.beginTransmission(CHIP);
  Wire.write(PUNKTE);
  if (Wire.endTransmission() || Wire.requestFrom(CHIP, sizeof d) != sizeof d) return false;
  Wire.readBytes(d, sizeof d);
  if (!d[1]) return false;                                  // Finger weg
  x = Bild::BREITE - 1 - ((d[2] & 0x0F) << 8 | d[3]);
  y = (d[4] & 0x0F) << 8 | d[5];
  return x >= 0 && y < Bild::HOEHE;
}
}  // namespace intern

inline void start() {
  pinMode(NEUSTART, OUTPUT);
  digitalWrite(NEUSTART, LOW); delay(200); digitalWrite(NEUSTART, HIGH); delay(300);
  Wire.begin(DATEN, TAKT);
  pinMode(MELDET, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(MELDET), intern::gemeldet, FALLING);
}

// true einmal je Tippen, y zählt von oben im Bild, auch wenn es auf dem Kopf steht
inline bool getippt(bool kopfueber, int& y, uint32_t ms) {
  static uint32_t zuletzt = 0;
  if (!intern::neues) return false;
  intern::neues = false;
  int x;
  if (!intern::lies(x, y)) return false;
  const bool erster = !zuletzt || ms - zuletzt > LOSGELASSEN;
  zuletzt = ms | 1;
  if (kopfueber) y = Bild::HOEHE - 1 - y;
  return erster;
}
}  // namespace Tippen
