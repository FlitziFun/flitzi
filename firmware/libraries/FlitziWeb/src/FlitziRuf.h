// FlitziRuf – I²C-Suche für den Selbsttest: Wer antwortet auf den Leitungen D4 (SDA) und D5 (SCL)?
//
//   FlitziRuf::Suche suche;
//   suche.neu(datenFrei, taktFrei);          // von vorne; hängt eine Leitung fest, ist sie gleich fertig
//   suche.weiter(ruf);                       // ruft ein paar Adressen, ruf(adresse) gibt 0 (antwortet), 2 (niemand da) oder 5 (Leitung hängt)
//   suche.json(text, groesse);               // {"z":Stand,"n":Zahl,"a":[Adresse,Antworten, …]}
//
// Jede Adresse wird dreimal gerufen: Wer nur manchmal antwortet, hat wahrscheinlich ein loses Kabel.
#pragma once
#include <stdint.h>
#include <stdio.h>

namespace FlitziRuf {

constexpr uint8_t ERSTE = 0x08, LETZTE = 0x77;   // davor und danach ist für besondere Zwecke reserviert
constexpr int RUFE = 3;
constexpr int PLATZ = 12;                        // so viele Teile merkt er sich, mehr hängen nie daran

struct Suche {
  enum Stand { SUCHT, FERTIG, DATEN_HAENGT, TAKT_HAENGT, GESTOERT };
  Stand stand = FERTIG;
  int gefunden = 0;
  uint8_t adresse[PLATZ] = {}, antworten[PLATZ] = {};

  void neu(bool datenFrei, bool taktFrei) {
    gefunden = haenger = 0;
    naechste = ERSTE;
    stand = !taktFrei ? TAKT_HAENGT : !datenFrei ? DATEN_HAENGT : SUCHT;
  }

  // Nur ein paar Adressen auf einmal, damit das Bild nicht stockt.
  template <class Ruf> void weiter(Ruf ruf, int anzahl = 8) {
    for (; stand == SUCHT && anzahl > 0; anzahl--) {
      int ja = 0;
      for (int i = 0; i < RUFE && stand == SUCHT; i++) {
        int antwort = ruf(naechste);
        if (antwort == 0) ja++;
        haenger = antwort == 5 ? haenger + 1 : 0;
        if (haenger >= RUFE) stand = GESTOERT;     // jeder weitere Ruf würde nur lange warten
      }
      if (ja) merke(naechste, ja);
      if (naechste++ == LETZTE && stand == SUCHT) stand = FERTIG;
    }
  }

  void json(char* text, size_t groesse) const {
    size_t n = snprintf(text, groesse, "{\"z\":%d,\"n\":%d,\"a\":[", stand, gefunden);
    for (int i = 0; i < gefunden && i < PLATZ && n < groesse; i++)
      n += snprintf(text + n, groesse - n, "%s%d,%d", i ? "," : "", adresse[i], antworten[i]);
    if (n < groesse) snprintf(text + n, groesse - n, "]}");
  }

 private:
  uint8_t naechste = ERSTE;
  int haenger = 0;

  void merke(uint8_t wer, int wieOft) {
    if (gefunden < PLATZ) { adresse[gefunden] = wer; antworten[gefunden] = wieOft; }
    gefunden++;
  }
};

}  // namespace FlitziRuf
