// Die letzte Wahl und die Lieblinge: aus dem Speicher holen, auch wie ältere Firmware sie abgelegt hat, und wieder ablegen.
// Wird von flitzi.ino eingebunden und kennt, was dort darüber steht. Prüfung mit alten Speicherständen: tools/gemerkt_pruefung/pruefen.sh
#pragma once

// Mit Trampolin und anderen neuen Aktivitäten rückten die Spiele früher weiter, deshalb heißt der Schlüssel jedes Mal anders. Neue Spiele kommen hinten dazu, da bleibt er.
template <class S> int letzteWahl(S& s) {
  int nr = s.getInt("womit", 0);                       // bis Build 398
  nr = s.getInt("akt", nr >= 11 ? nr + 1 : nr);        // bis Build 469
  nr = s.getInt("akt2", nr >= 12 ? nr + 4 : nr);       // bis Build 575
  nr = s.getInt("akt3", nr >= 16 ? nr + 1 : nr);
  return nr < 0 ? 0 : nr >= AKTIVITAETEN ? AKTIVITAETEN - 1 : nr;
}

// Die Nummern 0 bis 31 bleiben unter „lieb3“, wie bis Version 1.11. Ab 32 stehen sie unter „lieb3b“.
// So gelten alte Lieblinge ohne Umzug weiter, auch wenn jemand zwischendurch eine ältere Firmware einspielt.
template <class S> uint64_t gemerkteLieblinge(S& s) {
  uint32_t unten = s.getUInt("lieb", 0);               // bis Build 575 ohne Trampolin: Die Spiele rücken eins weiter
  unten = s.getUInt("lieb2", (unten & 0xFFFF) | (unten >> 16) << 17);
  unten = s.getUInt("lieb3", unten ? unten | 1UL << FORSCHEN : 0);   // bis Build 603 ohne Forschen: Das kommt einmal dazu
  return FlitziLiebling::sauber((uint64_t)s.getUInt("lieb3b", 0) << 32 | unten, AKTIVITAETEN, LIEBLINGE);
}
template <class S> void merkeLieblinge(S& s, uint64_t bits) {
  s.putUInt("lieb3", (uint32_t)bits);
  s.putUInt("lieb3b", (uint32_t)(bits >> 32));
}
