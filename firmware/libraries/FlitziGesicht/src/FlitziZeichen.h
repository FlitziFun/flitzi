// FlitziZeichen: große und kleine Zeichen für Start, Pause und Stopp, dazu Balken für den GPS-Empfang
//
//   FlitziZeichen::gross(oled, FlitziZeichen::PAUSE, "Pause");      // über das ganze Display
//   FlitziZeichen::klein(oled, FlitziZeichen::START, millis());     // blinkt oben rechts, mit x = 0 oben links
//   FlitziZeichen::empfang(oled, 3, ort, millis());                 // 0 bis 4 Balken ganz oben links
//   FlitziZeichen::status(oled, FlitziOben::X, 0, 3, ort, "F", millis());   // GPS und WLAN (F, H oder HS), im Box OS immer oben rechts
// Nach <U8g2lib.h> einbinden.
#pragma once
#include <stdint.h>
#include <stdio.h>

namespace FlitziZeichen {
enum Zeichen { KEINS, START, WARTEN, PAUSE, STOPP };

template <class D> void gross(D& d, Zeichen z, const char* text) {
  const int x = 64, y = 23;
  if (z == START) d.drawTriangle(x - 15, y - 21, x - 15, y + 21, x + 21, y);
  if (z == WARTEN) for (int i = 0; i < 3; i++) { d.drawLine(x - 15 + i, y - 21 + i * 2, x - 15 + i, y + 21 - i * 2); d.drawLine(x - 15, y - 21 + i, x + 21 - i, y); d.drawLine(x - 15, y + 21 - i, x + 21 - i, y); }
  if (z == PAUSE) { d.drawBox(x - 17, y - 20, 12, 41); d.drawBox(x + 6, y - 20, 12, 41); }
  if (z == STOPP) d.drawBox(x - 19, y - 19, 39, 39);
  d.setFont(u8g2_font_helvB10_tr);
  d.drawStr(x - d.getStrWidth(text) / 2, 61, text);
}

template <class D> void klein(D& d, Zeichen z, uint32_t ms, int x = 119) {
  if (z == KEINS || ms % 1600 >= 1100) return;
  if (z == START) for (int i = 0; i < 5; i++) d.drawLine(x + 1 + i, i, x + 1 + i, 8 - i);
  if (z == PAUSE) { d.drawBox(x, 0, 3, 9); d.drawBox(x + 5, 0, 3, 9); }
}

// Vier Balken, unten bei y. Ohne Ort blinken sie: Er sucht noch.
template <class D> void balken(D& d, int x, int y, int stufe, bool ort, uint32_t ms) {
  if (!ort && ms % 1000 >= 600) stufe = 0;
  for (int i = 0; i < 4; i++) {
    int h = 2 + i * 2;
    if (i < stufe) d.drawBox(x + i * 3, y + 1 - h, 2, h); else d.drawPixel(x + i * 3, y);
  }
}
template <class D> void empfang(D& d, int stufe, bool ort, uint32_t ms) {
  d.setDrawColor(0); d.drawBox(0, 0, 13, 10); d.setDrawColor(1);
  balken(d, 0, 7, stufe, ort, ms);
}
template <class D> void welle(D& d, int x, int y) {      // WLAN, 9 breit und 8 hoch
  d.drawLine(x + 2, y, x + 6, y); d.drawPixel(x + 1, y + 1); d.drawPixel(x + 7, y + 1); d.drawPixel(x, y + 2); d.drawPixel(x + 8, y + 2);
  d.drawLine(x + 3, y + 3, x + 5, y + 3); d.drawPixel(x + 2, y + 4); d.drawPixel(x + 6, y + 4);
  d.drawBox(x + 3, y + 6, 3, 2);
}
// „GPS“ mit Balken, 27 breit
template <class D> void gps(D& d, int x, int y, int stufe, bool ort, uint32_t ms) {
  d.setFont(u8g2_font_5x7_tr);
  d.drawStr(x, y + 8, "GPS");
  balken(d, x + 16, y + 7, stufe, ort, ms);
}
// Was ist verbunden? 52 breit und 9 hoch: GPS mit Balken, daneben die Welle mit F, H oder HS
template <class D> void status(D& d, int x, int y, int stufe, bool ort, const char* wlan, uint32_t ms) {
  d.setDrawColor(0); d.drawBox(x - 1, y, 55, 10); d.setDrawColor(1);
  gps(d, x, y, stufe, ort, ms);
  welle(d, x + 31, y);
  d.drawStr(x + 42, y + 8, wlan);
}
// WLAN: F steht für Flitzis eigenes, H für das WLAN zu Hause, HS für den Hotspot. Sein eigenes bleibt immer an.
// Die Aktivität: klein unter Flitzis Füßen und groß, wenn sie gerade gewechselt hat
template <class D> void name(D& d, const char* text) {
  d.setFont(u8g2_font_5x7_tr);
  int b = d.getStrWidth(text);
  d.setDrawColor(0); d.drawBox(28 - b / 2, 55, b + 4, 9); d.setDrawColor(1);
  d.drawStr(30 - b / 2, 63, text);
}
template <class D> void heute(D& d, const char* art, const char* text, uint32_t ms) {
  FlitziGesicht::kopf(d, ms, 28, 38, 0.85f, 0);
  d.setDrawColor(1);
  d.setFont(u8g2_font_5x7_tr); d.drawStr(94 - d.getStrWidth(art) / 2, 22, art);
  d.setFont(u8g2_font_helvB08_tr); d.drawStr(94 - d.getStrWidth(text) / 2, 38, text);
}
// Countdown vor dem Start: Flitzi, daneben groß die Sekunden. In den letzten drei staunt er.
template <class D> void countdown(D& d, int sekunden, const char* text, uint32_t ms) {
  FlitziGesicht::kopf(d, ms, 28, 38, 0.85f, sekunden <= 3 ? 2 : 0);
  d.setDrawColor(1);
  d.setFont(u8g2_font_5x7_tr); d.drawStr(94 - d.getStrWidth(text) / 2, 8, text);
  char zahl[4]; snprintf(zahl, sizeof zahl, "%d", sekunden);
  d.setFont(u8g2_font_logisoso32_tn); d.drawStr(94 - d.getStrWidth(zahl) / 2, 47, zahl);
  d.setFont(u8g2_font_5x7_tr); d.drawStr(94 - d.getStrWidth("Festhalten!") / 2, 62, "Festhalten!");
}
// Flitzi holt sich neue Firmware: Er staunt, daneben Text und Balken. Einbinden nach FlitziGesicht.h.
template <class D> void lernen(D& d, int prozent, uint32_t ms) {
  FlitziGesicht::kopf(d, ms, 28, 38, 0.85f, ms / 250 % 2 ? 2 : 0);
  d.setDrawColor(1);
  d.setFont(u8g2_font_6x12_tr);
  d.drawStr(68, 12, "Ich lerne"); d.drawStr(68, 24, "Neues!");
  d.drawFrame(68, 30, 58, 11); d.drawBox(70, 32, 54 * prozent / 100, 7);
  d.setFont(u8g2_font_5x7_tr); d.drawStr(68, 52, "Strom"); d.drawStr(68, 61, "dranlassen!");
}
// „Kompass einrichten“ am Handy: nur die Acht, damit man sie auch beim Schwenken gut sieht
template <class D, class Acht> void kompass(D& d, const Acht& acht, uint32_t ms) { d.setDrawColor(1); acht.zeichne(d, 64, ms); }
// Selbsttest: Flitzi und ein Rahmen bis ganz an den Rand. Die zwei Zeichen füllen sich, solange ihr Knopf gedrückt ist.
template <class D> void test(D& d, bool stopp, bool start, uint32_t ms) {
  FlitziGesicht::kopf(d, ms, 30, 38, 0.85f, 0);
  d.setDrawColor(1);
  d.drawFrame(0, 0, 128, 64);
  d.setFont(u8g2_font_6x12_tr); d.drawStr(94 - d.getStrWidth("Selbsttest") / 2, 20, "Selbsttest");
  if (stopp) d.drawBox(70, 32, 17, 17); else d.drawFrame(70, 32, 17, 17);
  if (start) d.drawTriangle(100, 31, 100, 50, 118, 40); else { d.drawLine(100, 31, 100, 49); d.drawLine(100, 31, 117, 40); d.drawLine(100, 49, 117, 40); }
}
}  // namespace FlitziZeichen
