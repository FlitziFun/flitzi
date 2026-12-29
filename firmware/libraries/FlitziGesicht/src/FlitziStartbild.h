// FlitziStartbild: Liegt Flitzi still und nichts läuft, zeigt er Uhrzeit, Datum und Wetter. Er selbst steht mittendrin.
//
//   FlitziStartbild::Uhr uhr;
//   uhr.stelle(unixZeit, millis());                    // vom GPS oder aus dem Internet
//   FlitziStartbild::Wetter w = {FlitziStartbild::SCHNEE, -2};
//   FlitziStartbild::hinten(oled, w, millis());        // Himmel. Danach FlitziGesicht::zeichne(), der steht davor
//   FlitziStartbild::vorne(oled, uhr.lokal(millis()), w);
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace FlitziStartbild {

enum Himmel { KEINS = -1, SONNE, MOND, HALB, WOLKE, REGEN, SCHNEE, GEWITTER, NEBEL, ANZAHL };   // so nummeriert sie auch der Server
struct Wetter { int himmel; int grad; };

struct Datum { int jahr, monat, tag, wochentag, stunde, minute; };   // wochentag: 0 Sonntag

inline Datum zerlege(uint32_t t) {                      // Rechnung nach H. Hinnant
  int32_t tage = t / 86400, z = tage + 719468, era = z / 146097, doe = z - era * 146097;
  int32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  int m = mp < 10 ? mp + 3 : mp - 9;
  return {(int)(yoe + era * 400 + (m <= 2)), m, (int)(doy - (153 * mp + 2) / 5 + 1), (int)((tage + 4) % 7), (int)(t % 86400 / 3600), (int)(t % 3600 / 60)};
}
inline uint32_t tageBis(int j, int m, int t) {
  j -= m <= 2;
  int32_t era = j / 400, yoe = j - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t - 1;
  return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

// Unsere Zeit: eine Stunde vor UTC, im Sommer zwei. Umgestellt wird am letzten Sonntag im März und im Oktober um 1 Uhr UTC.
inline uint32_t beiUns(uint32_t utc) {
  int j = zerlege(utc).jahr;
  auto wechsel = [&](int monat) { uint32_t d = tageBis(j, monat, 31); return (d - (d + 4) % 7) * 86400UL + 3600; };
  return utc + (utc >= wechsel(3) && utc < wechsel(10) ? 7200 : 3600);
}

// „Sun, 27 Dec 2026 15:02:33 GMT“, das schickt jeder Webserver mit. 0, wenn es nicht passt
inline uint32_t ausKopf(const char* s) {
  static const char* M = "JanFebMarAprMayJunJulAugSepOctNovDec";
  int t, j, h, m, sek; char mon[4] = "";
  if (!s || sscanf(s, "%*3s, %d %3s %d %d:%d:%d", &t, mon, &j, &h, &m, &sek) != 6) return 0;
  const char* p = strlen(mon) == 3 ? strstr(M, mon) : nullptr;
  if (!p || (p - M) % 3 || j < 2026 || j > 2100 || t < 1 || t > 31 || h < 0 || h > 23 || m < 0 || m > 59 || sek < 0 || sek > 60) return 0;
  return tageBis(j, (p - M) / 3 + 1, t) * 86400UL + h * 3600UL + m * 60UL + sek;
}

struct Uhr {
  void stelle(uint32_t utc, uint32_t ms) { if (utc > 1767225600UL) { basis = utc; ab = ms; } }   // vor 2026: Das GPS weiß es noch nicht
  bool geht() const { return basis; }
  uint32_t utc(uint32_t ms) const { return basis ? basis + (ms - ab) / 1000 : 0; }
  uint32_t lokal(uint32_t ms) const { return basis ? beiUns(utc(ms)) : 0; }
 private:
  uint32_t basis = 0, ab = 0;
};

namespace intern {
template <class D> void wolke(D& d, int x, int y) {      // 21 breit, 12 hoch
  d.drawDisc(x + 4, y + 7, 4); d.drawDisc(x + 10, y + 5, 5); d.drawDisc(x + 16, y + 7, 4); d.drawBox(x + 4, y + 7, 13, 5);
}
// Nur der Umriss: Zieht sie hinter Flitzi vorbei, sieht sie nicht aus wie ein Hut.
template <class D> void zarteWolke(D& d, int x, int y) {
  wolke(d, x, y);
  d.setDrawColor(0); d.drawDisc(x + 4, y + 7, 3); d.drawDisc(x + 10, y + 5, 4); d.drawDisc(x + 16, y + 7, 3); d.drawBox(x + 4, y + 7, 13, 4); d.setDrawColor(1);
}
template <class D> void mond(D& d, int x, int y, int r) {
  d.setDrawColor(1); d.drawDisc(x, y, r);
  d.setDrawColor(0); d.drawDisc(x + r / 2 + 1, y - r / 3, r - 1);
  d.setDrawColor(1);
}
template <class D> void blitz(D& d, int x, int y) { d.drawLine(x + 3, y, x, y + 4); d.drawLine(x, y + 4, x + 3, y + 4); d.drawLine(x + 3, y + 4, x, y + 8); }

// Kleines Bild neben der Temperatur, 21 x 19
template <class D> void bild(D& d, int x, int y, int h) {
  if (h == SONNE) {
    d.drawDisc(x + 10, y + 9, 5);
    for (int k = 0; k < 8; k++) { float w = k * 0.7854f; d.drawLine(x + 10 + lroundf(7.5f * cosf(w)), y + 9 + lroundf(7.5f * sinf(w)), x + 10 + lroundf(9.5f * cosf(w)), y + 9 + lroundf(9.5f * sinf(w))); }
  } else if (h == MOND) { mond(d, x + 9, y + 9, 8); d.drawPixel(x + 18, y + 3); }
  else if (h == HALB) {
    d.drawDisc(x + 15, y + 5, 4); d.drawLine(x + 15, y - 1, x + 15, y - 1); d.drawLine(x + 20, y + 1, x + 21, y); d.drawLine(x + 21, y + 6, x + 22, y + 6);
    d.setDrawColor(0); d.drawDisc(x + 9, y + 8, 6); d.setDrawColor(1); wolke(d, x - 1, y + 4);
  } else if (h == NEBEL) for (int k = 0; k < 5; k++) d.drawBox(x + (k % 2) * 4, y + 1 + k * 4, 16, 2);
  else {
    int o = h == WOLKE ? 3 : 0;
    wolke(d, x, y + o);
    if (h == GEWITTER) { blitz(d, x + 5, y + 11); blitz(d, x + 12, y + 11); }
    else if (h != WOLKE) for (int k = 0; k < 3; k++) {
      int px = x + 4 + k * 6, py = y + 15 + (k % 2) * 2;
      if (h == SCHNEE) { d.drawPixel(px, py - 1); d.drawPixel(px - 1, py); d.drawPixel(px + 1, py); d.drawPixel(px, py + 1); }
      else d.drawLine(px + 1, py - 1, px - 1, py + 2);
    }
  }
}
}  // namespace intern

// Der Himmel hinter Flitzi, linke Hälfte. Vor FlitziGesicht::zeichne() aufrufen
template <class D> void hinten(D& d, const Wetter& w, uint32_t ms) {
  using namespace intern;
  d.setDrawColor(1);
  switch (w.himmel) {
    case SONNE: {
      d.drawDisc(0, 0, 10);
      for (int k = 0; k < 5; k++) { float a = 0.02f + k * 0.38f + 0.12f * sinf(ms / 900.0f), c = cosf(a), s = sinf(a); if (s < 0) s = 0; if (c < 0) c = 0; d.drawLine(13 * c, 13 * s, 17 * c, 17 * s); }
      break;
    }
    case MOND:
      mond(d, 6, 8, 6);
      for (int k = 0; k < 7; k++) if ((ms / 600 + k * 3) % 7) d.drawPixel((k * 29 + 17) % 63, (k * 17 + 2) % 40);   // Sterne, sie funkeln
      break;
    case HALB: case WOLKE: {
      if (w.himmel == HALB) d.drawDisc(0, 0, 8);
      d.setClipWindow(0, 0, 64, 64);
      int x = (ms / 250) % 88;                          // zieht langsam durch
      if (x >= 24) zarteWolke(d, x - 24, 1);
      if (w.himmel == WOLKE) { x = (ms / 250 + 44) % 88; if (x >= 24) zarteWolke(d, x - 24, 6); }
      d.setMaxClipWindow();
      break;
    }
    case REGEN: case GEWITTER:
      for (int k = 0; k < 14; k++) { int x = (k * 37 + 5) % 60 + 2, y = (k * 23 + ms / 18) % 58; d.drawLine(x + 1, y, x - 1, y + 4); }
      if (w.himmel == GEWITTER && ms % 5000 < 260 && ms % 100 < 60) { d.drawLine(10, 0, 4, 14); d.drawLine(4, 14, 10, 14); d.drawLine(10, 14, 3, 30); }
      break;
    case SCHNEE:
      for (int k = 0; k < 16; k++) { int y = (k * 23 + ms / (70 + k % 3 * 25)) % 62, x = (k * 37 + 5) % 58 + 2 + lroundf(2 * sinf(ms / 700.0f + k)); d.drawBox(x, y, k % 3 ? 2 : 1, k % 3 ? 2 : 1); }
      break;
    case NEBEL:
      for (int k = 0; k < 6; k++) for (int n = 0; n < 2; n++) { int x = (n * 44 + k * 19 + ms / (150 + k * 20)) % 84; int a = x < 20 ? 0 : x - 20, b = x > 64 ? 64 : x; if (b > a) d.drawLine(a, 5 + k * 10, b, 5 + k * 10); }
      break;
    default: break;
  }
}

// Uhrzeit, Datum und Temperatur, rechte Hälfte. Rückt jede Minute einen Punkt weiter, damit sich nichts einbrennt.
template <class D> void vorne(D& d, uint32_t lokal, const Wetter& w) {
  static const char* TAG[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
  static const char* MONAT[] = {"Jan", "Feb", "Mär", "Apr", "Mai", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"};
  Datum t = zerlege(lokal);
  bool da = w.himmel > KEINS && w.himmel < ANZAHL;
  int mx = 96 + t.minute % 2, oy = t.minute / 2 % 2 + (da ? 0 : 12);
  char zeile[24];
  auto mitte = [&](int x, int y, const char* s) { d.drawUTF8(x - d.getUTF8Width(s) / 2, y, s); };
  d.setDrawColor(0); d.drawBox(66, 0, 62, 64); d.setDrawColor(1);
  d.setFont(u8g2_font_logisoso20_tn);
  snprintf(zeile, sizeof zeile, "%d:%02d", t.stunde, t.minute); mitte(mx, 21 + oy, zeile);
  d.setFont(u8g2_font_6x10_tf);
  snprintf(zeile, sizeof zeile, "%s %d. %s", TAG[t.wochentag], t.tag, MONAT[t.monat - 1]); mitte(mx, 35 + oy, zeile);
  if (!da) return;
  intern::bild(d, 71 + t.minute % 2, 43 + oy, w.himmel);
  d.setFont(u8g2_font_helvB12_tf);
  snprintf(zeile, sizeof zeile, "%d°", w.grad); mitte(mx + 14, 59 + oy, zeile);
}

}  // namespace FlitziStartbild
