// Senderliste: welche Flitzis gerade zu hören sind und wie stark. Rechnet nur, läuft deshalb auch am Computer.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include "Namen.h"

enum Suche : uint8_t { NIE, FRAGT, RUFT, SPAETER, GEFUNDEN, KEINE_ANTWORT };   // „Wo bist du?“
struct Sender {
  uint16_t wer; uint8_t team; float dbm; uint32_t zuletzt;
  char name[Namen::LANG];                                   // schickt er selbst mit
  Suche suche = NIE; uint32_t sucheSeit = 0;
};

struct Senderliste {
  static const int PLATZ = 20;
  static const uint32_t STILL = 12000, VERGESSEN = 60000;   // nach 12 Sekunden Stille ist er weg, nach einer Minute verschwindet er
  Sender liste[PLATZ];
  int anzahl = 0;

  // teamBekannt: Im Freunde-Ruf steht kein Team, dann bleibt das alte
  void gehoert(uint16_t wer, int dbm, bool teamBekannt, uint8_t team, uint32_t ms) {
    int i = 0;
    while (i < anzahl && liste[i].wer != wer) i++;
    if (i == PLATZ) return;
    if (i == anzahl) { Sender neu; neu.wer = wer; neu.team = 0; neu.dbm = dbm; neu.zuletzt = ms; neu.name[0] = 0; liste[i] = neu; anzahl++; }
    Sender& s = liste[i];
    s.dbm += (dbm - s.dbm) * 0.2f;                          // geglättet, sonst zappelt der Balken
    s.zuletzt = ms;
    if (teamBekannt) s.team = team;
    ordne();
  }
  void heisst(uint16_t wer, const char* name) { for (int i = 0; i < anzahl; i++) if (liste[i].wer == wer) Namen::uebernimm(liste[i].name, name); }
  void sucht(uint16_t wer, Suche was, uint32_t ms) { for (int i = 0; i < anzahl; i++) if (liste[i].wer == wer) { liste[i].suche = was; liste[i].sucheSeit = ms; } }
  // Was unter dem Namen steht, verschwindet nach ein paar Sekunden von selbst
  static Suche sucheJetzt(const Sender& s, uint32_t ms) { return ms - s.sucheSeit < (s.suche == RUFT ? 20000 : 4000) ? s.suche : NIE; }
  void raeumeAuf(uint32_t ms) {
    int bleibt = 0;
    for (int i = 0; i < anzahl; i++) if (ms - liste[i].zuletzt < VERGESSEN) liste[bleibt++] = liste[i];
    anzahl = bleibt;
  }
  bool still(const Sender& s, uint32_t ms) const { return ms - s.zuletzt > STILL; }
  int zuHoeren(uint32_t ms) const { int n = 0; for (int i = 0; i < anzahl; i++) n += !still(liste[i], ms); return n; }

 private:
  // Erst die Teams nach Nummer, dann die anderen. Nicht nach Stärke, sonst springen die Zeilen
  static uint32_t rang(const Sender& s) { return (uint32_t)(s.team ? s.team : 99) << 16 | s.wer; }
  void ordne() {
    for (int i = 1; i < anzahl; i++)
      for (int j = i; j > 0 && rang(liste[j]) < rang(liste[j - 1]); j--) { Sender t = liste[j]; liste[j] = liste[j - 1]; liste[j - 1] = t; }
  }
};

// In der Klasse steht immer die Teamnummer da, nie ein Name. Sonst gilt, was Flitzi mitschickt, dann der Name von hier, dann die Nummer
inline void senderName(const Sender& s, char* text, size_t groesse) {
  if (s.team) snprintf(text, groesse, "Team %d", s.team);
  else if (*s.name) snprintf(text, groesse, "%s", s.name);
  else if (const char* n = Namen::von(s.wer)) snprintf(text, groesse, "%s", n);
  else snprintf(text, groesse, "Flitzi %04X", s.wer);
}
inline const char* staerke(float dbm) { return dbm > -55 ? "sehr stark" : dbm > -70 ? "stark" : dbm > -82 ? "schwach" : "ganz schwach"; }   // wie auf der Seite
