// Bild: was auf dem Display des Empfängers steht, 172 × 320 Punkte. Zeichnet nur in den Speicher, das Display selbst
// steht in Display.h. Läuft deshalb auch am Computer: test/bild.sh macht daraus PNG-Dateien.
#pragma once
#ifdef ARDUINO
#include <U8g2lib.h>
#else
#include <u8g2.h>
#endif
#include <string.h>
#include "Senderliste.h"

namespace Bild {
static const int BREITE = 172, HOEHE = 320;
enum Farbe : uint8_t { NACHT, WEISS, HELLBLAU, GRUEN, GELB, ORANGE, ROT, RINNE, FARBEN };
static const uint32_t RGB[FARBEN] = {0x1B2A4A, 0xFFFFFF, 0xBFE1F7, 0x4CD070, 0xFFC24B, 0xFF8A3D, 0xFF6B60, 0x3A4D78};
static uint8_t punkte[HOEHE][BREITE];                       // je Punkt eine Farbnummer

namespace intern {
// u8g2 setzt nur die Schrift, in einen schmalen Streifen. Von dort kommt sie in ihrer Farbe ins Bild.
static const int STREIFEN = 32;
static uint8_t streifen[176 / 8 * STREIFEN];
static u8g2_t schrift;
static const u8x8_display_info_t GROESSE = {0, 1, 0, 0, 0, 0, 0, 0, 1000000, 0, 4, 0, 0, 22, STREIFEN / 8, 0, 0, 176, STREIFEN};
inline uint8_t keinDisplay(u8x8_t* u, uint8_t nachricht, uint8_t, void*) {
  if (nachricht == U8X8_MSG_DISPLAY_SETUP_MEMORY) u8x8_d_helper_display_setup_memory(u, &GROESSE);
  return 1;
}
inline void bereit() {
  static bool ist = false;
  if (ist) return;
  ist = true;
  u8g2_SetupDisplay(&schrift, keinDisplay, u8x8_dummy_cb, u8x8_dummy_cb, u8x8_dummy_cb);
  u8g2_SetupBuffer(&schrift, streifen, STREIFEN / 8, u8g2_ll_hvline_horizontal_right_lsb, U8G2_R0);
  u8g2_SetFontMode(&schrift, 1);
}
}  // namespace intern

inline void kasten(int x, int y, int b, int h, Farbe f) { for (int i = y; i < y + h; i++) memset(punkte[i] + x, f, b); }

enum Lage { LINKS, MITTE, RECHTS };
inline void text(int x, int grund, const char* t, const uint8_t* art, Farbe f, Lage lage = LINKS, int mal = 1) {   // grund: Linie, auf der die Buchstaben stehen, mal: so oft vergrößert
  using namespace intern;
  bereit();
  memset(streifen, 0, sizeof streifen);
  u8g2_SetFont(&schrift, art);
  if (lage) x -= mal * u8g2_GetUTF8Width(&schrift, t) / (lage == MITTE ? 2 : 1);
  u8g2_DrawUTF8(&schrift, 0, 24, t);
  for (int i = 0; i < STREIFEN * mal; i++) for (int j = 0; j < 176 * mal; j++) {
    const int zx = x + j, zy = grund - 24 * mal + i, q = j / mal;
    if ((streifen[i / mal * 22 + q / 8] >> (7 - q % 8) & 1) && zx >= 0 && zx < BREITE && zy >= 0 && zy < HOEHE) punkte[zy][zx] = f;
  }
}

static const uint8_t* const FETT = u8g2_font_helvB14_tf;
static const uint8_t* const KLEIN = u8g2_font_helvR12_tf;
static const uint8_t* const RIESIG = u8g2_font_helvB18_tr;

// Kürzt von hinten, bis es passt. Umlaute bestehen aus zwei Zeichen und werden nicht zerteilt
inline void passend(char* t, const uint8_t* art, int breite) {
  intern::bereit();
  u8g2_SetFont(&intern::schrift, art);
  while (*t && u8g2_GetUTF8Width(&intern::schrift, t) > breite) {
    char* ende = t + strlen(t) - 1;
    while (ende > t && (*ende & 0xC0) == 0x80) ende--;
    *ende = 0;
  }
}

inline Farbe farbe(float dbm) { return dbm > -70 ? GRUEN : dbm > -82 ? GELB : ORANGE; }
inline void balken(int x, int y, int b, int h, float dbm, bool still) {
  kasten(x, y, b, h, RINNE);
  int voll = (int)((dbm + 100) / 70 * b);                   // von -100 bis -30 dBm
  if (!still) kasten(x, y, voll < 4 ? 4 : voll > b ? b : voll, h, farbe(dbm));
}

inline const char* sucheWort(Suche s) { return s == FRAGT ? "Wo?" : s == RUFT ? "piept!" : s == SPAETER ? "später" : s == GEFUNDEN ? "gefunden" : "stumm"; }

inline void niemand() {
  text(BREITE / 2, 92, "Noch keiner da", FETT, WEISS, MITTE);
  text(BREITE / 2, 116, "Schaltet einen", KLEIN, HELLBLAU, MITTE);
  text(BREITE / 2, 134, "Flitzi ein.", KLEIN, HELLBLAU, MITTE);
}
inline void gross(const Sender& s, int y, uint32_t ms, bool still) {
  char name[Namen::LANG], zahl[16];
  const Suche suche = Senderliste::sucheJetzt(s, ms);
  senderName(s, name, sizeof name);
  passend(name, FETT, 152);
  text(10, y + 18, name, FETT, still ? HELLBLAU : WEISS);
  balken(10, y + 24, 152, 10, s.dbm, still);
  if (suche) return text(10, y + 48, sucheWort(suche), KLEIN, GELB);
  if (still) { snprintf(zahl, sizeof zahl, "%lu s", (unsigned long)((ms - s.zuletzt) / 1000)); text(10, y + 48, "still seit", KLEIN, ROT); }
  else { snprintf(zahl, sizeof zahl, "%d", (int)(s.dbm - 0.5f)); text(10, y + 48, staerke(s.dbm), KLEIN, HELLBLAU); }
  text(162, y + 48, zahl, KLEIN, still ? ROT : HELLBLAU, RECHTS);
}
inline void kompakt(const Sender& s, int y, uint32_t ms, bool still) {    // ab dem fünften Flitzi, damit eine Klasse Platz hat
  char name[Namen::LANG];
  senderName(s, name, sizeof name);
  passend(name, KLEIN, 84);
  text(10, y + 17, name, KLEIN, still ? ROT : WEISS);
  if (const Suche suche = Senderliste::sucheJetzt(s, ms)) return text(162, y + 17, sucheWort(suche), KLEIN, GELB, RECHTS);
  balken(98, y + 6, 64, 11, s.dbm, still);
}

static const int UNTEN = 258;                               // darunter stehen Code und Nummer
inline bool istUnten(int y) { return y > UNTEN; }
// Welcher Flitzi steht an dieser Stelle? -1: keiner. Dieselben Maße wie in zeichne()
inline int zeileBei(const Senderliste& l, int y) {
  const int hoch = l.anzahl <= 4 ? 55 : 22, i = (y - 36) / hoch;
  return y >= 36 && i < l.anzahl && i < 10 ? i : -1;
}

inline void zeichne(const Senderliste& l, uint32_t ms, const char* fassung, int kanal, uint16_t code) {
  char zeile[32];
  const int n = l.zuHoeren(ms);
  kasten(0, 0, BREITE, HOEHE, NACHT);
  snprintf(zeile, sizeof zeile, n == 1 ? "Ich höre 1 Flitzi" : "Ich höre %d Flitzis", n);
  text(BREITE / 2, 24, zeile, FETT, GELB, MITTE);
  kasten(10, 32, 152, 2, RINNE);
  if (!l.anzahl) niemand();
  else if (l.anzahl <= 4) for (int i = 0; i < l.anzahl; i++) gross(l.liste[i], 36 + i * 55, ms, l.still(l.liste[i], ms));
  else for (int i = 0; i < l.anzahl && i < 10; i++) kompakt(l.liste[i], 36 + i * 22, ms, l.still(l.liste[i], ms));
  kasten(10, UNTEN, 152, 2, RINNE);
  text(BREITE / 2, 276, l.anzahl ? "Tippen: Wo bist du?" : "Empfangs-Flitzi", KLEIN, WEISS, MITTE);
  snprintf(zeile, sizeof zeile, "Code %04X", code);
  text(BREITE / 2, 296, zeile, FETT, GELB, MITTE);
  snprintf(zeile, sizeof zeile, "Nr. %s   Kanal %d", fassung, kanal);
  text(BREITE / 2, 314, zeile, KLEIN, HELLBLAU, MITTE);
}

// Der Code allein und groß, zum Abtippen quer durchs Klassenzimmer
inline void zeichneCode(uint16_t code) {
  char zeile[8];
  kasten(0, 0, BREITE, HOEHE, NACHT);
  text(BREITE / 2, 44, "Mein Code", FETT, WEISS, MITTE);
  snprintf(zeile, sizeof zeile, "%04X", code);
  text(BREITE / 2, 128, zeile, RIESIG, GELB, MITTE, 2);
  text(BREITE / 2, 178, "Am Handy unter", KLEIN, HELLBLAU, MITTE);
  text(BREITE / 2, 198, "Einstellen, beim", KLEIN, HELLBLAU, MITTE);
  text(BREITE / 2, 218, "Klassen-Modus", KLEIN, HELLBLAU, MITTE);
  text(BREITE / 2, 238, "eintippen", KLEIN, HELLBLAU, MITTE);
  kasten(10, UNTEN, 152, 2, RINNE);
  text(BREITE / 2, 290, "Tippen: zurück", KLEIN, WEISS, MITTE);
}
}  // namespace Bild
