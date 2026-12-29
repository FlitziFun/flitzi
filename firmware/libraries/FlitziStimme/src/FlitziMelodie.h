// FlitziMelodie – versteht Lieder im alten Klingelton-Format RTTTL, eine Zeile pro Lied:
//
//   Bruder Jakob - Kinderlied:d=4,o=5,b=160:c,d,e,c,c,d,e,c
//   Titel - Sänger           :Vorgaben     :Noten
//
//   d=4   ohne Zahl davor ist jede Note ein Viertel    8c   Achtel     c.  punktiert, anderthalbmal so lang
//   o=5   ohne Zahl dahinter liegt sie in Oktave 5     c6   Oktave 6   f#  Fis       p   Pause
//   b=160 160 Viertel pro Minute
//
// Ohne Vorgaben und Noten ist es nur ein Titel ohne Melodie. Reines C++, läuft auch am Computer.
#pragma once

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace FlitziMelodie {
namespace intern {
// Vorgaben und Noten finden: die letzten beiden Doppelpunkte, dazwischen steht etwas wie d=4,o=5,b=120
inline const char* noten(const char* z, size_t lang, size_t& kopf, int& d, int& o, int& b) {
  d = 4; o = 6; b = 63;                               // so ist es im Format festgelegt, wenn nichts dasteht
  kopf = lang;
  size_t zwei = lang;
  while (zwei > 0 && z[zwei - 1] != ':') zwei--;
  if (!zwei) return nullptr;                          // gar kein Doppelpunkt
  size_t eins = zwei - 1;
  while (eins > 0 && z[eins - 1] != ':') eins--;
  bool leer = true, gut = eins > 0;
  for (size_t i = zwei; i < lang; i++) if (!isspace((uint8_t)z[i])) leer = false;
  for (size_t i = eins; gut && i < zwei - 1; i++) {
    char c = tolower(z[i]);
    if (isspace((uint8_t)c) || c == ',') continue;
    int w = 0; size_t j = i + 1;
    while (j < zwei - 1 && z[j] == ' ') j++;
    if (!strchr("dobsl", c) || z[j] != '=') { gut = false; break; }
    for (j++; j < zwei - 1 && z[j] != ','; j++) if (isdigit((uint8_t)z[j]) && w < 1000) w = w * 10 + z[j] - '0';
    if (c == 'd' && w) d = w;
    if (c == 'o' && w) o = w;
    if (c == 'b' && w) b = w;
    i = j;
  }
  if (gut) { kopf = eins - 1; return leer ? nullptr : z + zwei; }
  if (leer) kopf = zwei - 1;                          // „Titel - Sänger:“, die Noten fehlen noch
  return nullptr;
}

inline void kopiere(char* ziel, size_t n, const char* von, size_t lang) {
  while (lang && isspace((uint8_t)*von)) { von++; lang--; }
  while (lang && isspace((uint8_t)von[lang - 1])) lang--;
  size_t j = 0;
  for (size_t i = 0; i < lang && j + 4 < n;) {
    uint8_t c = von[i];
    if (c == 0xE2 && i + 2 < lang && (uint8_t)von[i + 1] == 0x80) {   // Handys schreiben gern ’ „ “ und –, das Display kann das nicht
      uint8_t e = von[i + 2];
      ziel[j++] = e <= 0x95 ? '-' : (e <= 0x9B ? '\'' : '"');
      i += 3; continue;
    }
    int l = c < 0x80 ? 1 : (c < 0xE0 ? 2 : (c < 0xF0 ? 3 : 4));       // Umlaute nicht zerschneiden
    while (l-- && i < lang) ziel[j++] = von[i++];
  }
  ziel[j] = 0;
}
}  // namespace intern

// Titel und Sänger aus einer Zeile. Sagt, ob auch eine Melodie dabei ist.
inline bool lies(const char* zeile, char* titel, char* saenger, size_t n) {
  size_t lang = strcspn(zeile, "\r\n"), kopf;
  int d, o, b;
  const char* noten = intern::noten(zeile, lang, kopf, d, o, b);
  size_t ende = kopf, start = kopf, strich;
  for (size_t i = 0; i + 2 < kopf; i++) {
    strich = zeile[i + 1] == '-' ? 1 : (i + 4 < kopf && !strncmp(zeile + i + 1, "\xE2\x80\x93", 3) ? 3 : 0);
    if (zeile[i] == ' ' && strich && zeile[i + 1 + strich] == ' ') { ende = i; start = i + 2 + strich; break; }
  }
  intern::kopiere(titel, n, zeile, ende);
  intern::kopiere(saenger, n, zeile + start, kopf - start);
  return noten != nullptr;
}

// Übersetzt die Melodie für FlitziKlavier. Danach: FlitziKlavier::spiele(aus, tempo). Liefert die Zahl der Töne, 0 = geht nicht.
inline int melodie(const char* zeile, char* aus, size_t n, int& tempo) {
  size_t lang = strcspn(zeile, "\r\n"), kopf, j = 0;
  int d, o, b, toene = 0;
  const char* p = intern::noten(zeile, lang, kopf, d, o, b);
  aus[0] = 0;
  if (!p) return 0;
  if (b < 20) b = 20;
  if (b > 900) b = 900;
  tempo = b * 4;                                      // hier zählt FlitziKlavier in Vierundsechzigsteln statt in Sechzehnteln
  for (const char* ende = zeile + lang; p < ende;) {
    int w = 0, okt = o, halb = 0;
    bool punkt = false;
    while (p < ende && (isspace((uint8_t)*p) || *p == ',')) p++;
    while (p < ende && isdigit((uint8_t)*p)) { if (w < 1000) w = w * 10 + *p - '0'; p++; }
    if (p >= ende) break;
    char c = tolower(*p++);
    if (c == 'h') c = 'b';                            // deutsch H ist hier b
    bool pause = c == 'p';
    if (!pause && (c < 'a' || c > 'g')) { while (p < ende && *p != ',') p++; continue; }
    for (; p < ende && *p != ','; p++) {
      if (*p == '#' || *p == '_') halb = 1;
      else if (*p == '.') punkt = true;
      else if (isdigit((uint8_t)*p)) okt = *p - '0';
    }
    if (!w) w = d;
    int l = 64 / (w > 64 ? 64 : w);
    if (punkt) l = l * 3 / 2;
    if (okt < 3) okt = 3;
    if (okt > 7) okt = 7;
    if (j + 12 > n) break;                            // sehr langes Lied: der Anfang reicht zum Raten
    if (pause) j += snprintf(aus + j, n - j, "-:%d ", l);
    else { j += snprintf(aus + j, n - j, "%c%s%d:%d ", c - 32, halb ? "#" : "", okt, l); toene++; }
  }
  return toene;
}
}  // namespace FlitziMelodie
