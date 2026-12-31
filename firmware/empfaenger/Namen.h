// Namen: wie ein Flitzi hier heißt, solange er selbst keinen Namen mitschickt. Die Namen bleiben auf dem Empfänger, oft sind es die von Kindern. Rechnet nur, speichern tut empfaenger.ino.
#pragma once
#include <stdint.h>
#include <string.h>

namespace Namen {
static const int PLATZ = 30, LANG = 25;                    // 24 Zeichen, Umlaute zählen doppelt
struct Eintrag { uint16_t wer; char name[LANG]; };
static Eintrag liste[PLATZ];
static int anzahl = 0;

// Ein Name darf eine Zeile JSON nicht zerbrechen, egal ob getippt oder über Funk gekommen
inline void uebernimm(char (&ziel)[LANG], const char* name) {
  size_t n = strnlen(name, LANG - 1);
  while (name[n] && n && (name[n] & 0xC0) == 0x80) n--;    // einen Umlaut nicht zerteilen
  memmove(ziel, name, n); ziel[n] = 0;
  for (char* z = ziel; *z; z++) if ((uint8_t)*z < 32 || *z == '"' || *z == '\\') *z = ' ';
}

inline int stelle(uint16_t wer) { int i = 0; while (i < anzahl && liste[i].wer != wer) i++; return i; }
inline const char* von(uint16_t wer) { const int i = stelle(wer); return i < anzahl ? liste[i].name : nullptr; }

// Leer löscht ihn. Falsch heißt: kein Platz mehr
inline bool setze(uint16_t wer, const char* name) {
  const int i = stelle(wer);
  if (!*name) { if (i < anzahl) liste[i] = liste[--anzahl]; return true; }
  if (i == PLATZ) return false;
  if (i == anzahl) anzahl++;
  Eintrag& e = liste[i];
  e.wer = wer;
  uebernimm(e.name, name);
  return true;
}
}  // namespace Namen
