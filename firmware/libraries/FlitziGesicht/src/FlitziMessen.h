// FlitziMessen: die Rechnung hinter den Forscher-Werkzeugen. Kennt kein Display und keine Knöpfe, lässt sich also am Computer prüfen.
//
//   Kurve:     wie stark es gerade drückt. 1 heißt ganz ruhig, 0 schwerelos, 2 doppelt so schwer
//   Schaukel:  stoppt zehnmal hin und her. Los geht es, sobald es schaukelt
//   Winkel:    wie schräg er liegt, verglichen mit null()
//   Magnet:    wie viel Magnetkraft seit null() dazugekommen ist
//   Funk:      wie viel vom anderen Flitzi ankommt
//   Kompass:   Himmelsrichtung vom GPS und vom Magnetsensor, dazu der Ort
//   Geheimcode: schiebt Buchstaben im Alphabet zurück
//
// Die Schwellen sind geschätzt und noch an keiner echten Schaukel und keinem echten Magneten ausprobiert.
#pragma once
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "FlitziNeigung.h"

struct FlitziAcht;

namespace FlitziMessen {
static const float SCHWERE = 9.81f;

class Kurve {
  static const int SPALTEN = 128;
  static const uint32_t BREIT = 50;                          // Millisekunden je Spalte: Ein Display voll sind gut 6 Sekunden
  float oben[SPALTEN], unten[SPALTEN], o = 1, u = 1;
  int naechste = 0, voll = 0;
  uint32_t ab = 0;
  bool leer = true;

 public:
  float hoch = 1, tief = 1;                                  // seit neu()
  uint32_t alle = 0;                                         // so viele Spalten gab es seit neu(), auch die nicht mehr sichtbaren
  void neu() { naechste = voll = 0; alle = 0; leer = true; hoch = tief = 1; anfang = true; }
  void fuehle(float g, uint32_t ms) {
    float w = g / SCHWERE;
    if (anfang) { hoch = tief = w; anfang = false; ab = ms; }
    if (w > hoch) hoch = w;
    if (w < tief) tief = w;
    if (leer) { o = u = w; leer = false; }
    if (w > o) o = w;
    if (w < u) u = w;
    if (ms - ab < BREIT) return;
    ab = ms; leer = true;
    oben[naechste] = o; unten[naechste] = u;
    naechste = (naechste + 1) % SPALTEN;
    if (voll < SPALTEN) voll++;
    alle++;
  }
  int anzahl(int platz) const { return voll < platz ? voll : platz; }
  // her: 0 ist die neueste Spalte
  void spalte(int her, float& tiefste, float& hoechste) const { int i = (naechste - 1 - her + 2 * SPALTEN) % SPALTEN; tiefste = unten[i]; hoechste = oben[i]; }
  // So weit schlägt die sichtbare Kurve aus. Mindestens 0,1, sonst sähe das Rauschen vom Sensor wie ein Erdbeben aus
  float weite(int platz) const {
    float w = 0.1f;
    for (int i = 0, n = anzahl(platz); i < n; i++) { float a, b; spalte(i, a, b); w = fmaxf(w, fmaxf(fabsf(a - 1), fabsf(b - 1))); }
    return w;
  }
 private:
  bool anfang = true;
};

// Jede Schwingung dreht Flitzi einmal hin und einmal zurück. Er merkt sich, um welche Achse, und zählt jedes Mal,
// wenn die Drehung in dieselbe Richtung umkehrt. So ist es egal, wie herum er im Rucksack steckt.
class Schaukel {
  static constexpr float LEISE = 0.12f;                      // rad/s, darunter schaukelt nichts
  float wx = 0, wy = 0, wz = 0, ax = 0, ay = 0, az = 0;      // geglättete Drehung, Achse
  float stark = 0, vorher = 0;
  uint32_t zuletzt = 0, start0 = 0, ende = 0, null0 = 0, erste = 0, letzte0 = 0;
  bool unten = false;
  int n = -1;                                                // -1: schaukelt noch nicht

 public:
  static const int ZIEL = 10;
  void start(uint32_t ms) { *this = Schaukel(); start0 = ms; }
  void halt(uint32_t ms) { if (!ende) ende = ms; }
  int zahl() const { return n; }
  uint32_t letzte() const { return letzte0; }
  // Angehalten zählt die Zeit bis dahin, nach zehnmal genau bis zur zehnten Umkehr
  uint32_t dauer(uint32_t ms) const { return (ende ? ende : ms) - (n >= 0 ? erste : start0); }
  float einmal() const { return n > 0 ? (letzte0 - erste) / (float)n : 0; }

  void drehe(float x, float y, float z, uint32_t ms) {
    if (ende) return;
    float dt = zuletzt ? (ms - zuletzt) / 1000.0f : 0.01f;
    if (dt > 0.1f) dt = 0.1f;
    zuletzt = ms;
    float k = dt / (0.08f + dt);                             // Zittern glätten
    wx += (x - wx) * k; wy += (y - wy) * k; wz += (z - wz) * k;
    float richtung = wx * ax + wy * ay + wz * az < 0 ? -1 : 1, q = dt / (0.7f + dt);
    ax += (richtung * wx - ax) * q; ay += (richtung * wy - ay) * q; az += (richtung * wz - az) * q;
    float lang = sqrtf(ax * ax + ay * ay + az * az);
    if (lang < 1e-4f) return;
    float s = (wx * ax + wy * ay + wz * az) / lang;
    stark = fmaxf(fabsf(s), stark - stark * dt / 4);         // Ausschlag der letzten Sekunden
    float schwelle = fmaxf(LEISE, stark * 0.3f);
    if (vorher < 0 && s >= 0) null0 = ms - (uint32_t)lroundf(dt * 1000 * s / (s - vorher));   // genau zwischen zwei Messungen
    vorher = s;
    if (s < -schwelle) unten = true;
    if (!unten || s < schwelle || !null0) return;
    unten = false;
    if (n >= 0 && null0 - letzte0 < 700) return;             // so schnell schwingt keine Schaukel
    if (n < 0) { n = 0; erste = null0; } else n++;
    letzte0 = null0;
    if (n >= ZIEL) ende = null0;
  }
};

class Winkel {
  FlitziNeigung::Messer lage;

 public:
  Winkel() { lage.folgt = 0.05f; }                           // schneller als beim Segeln: Es rutscht ganz plötzlich
  void fuehle(float ax, float ay, float az) { lage.fuehle(ax, ay, az); }
  void null() { lage.gerade(); }
  int grad() const { return lage.grad(); }
};

// Flitzi hat selbst einen Magneten im Lautsprecher, und die Erde ist auch einer. Beide stören nicht, solange er sich nicht
// dreht: Er merkt sich die Richtung und die Stärke am Start und zeigt nur, wie weit es davon weg ist. Immer ohne Minus.
class Magnet {
  static const uint32_t RUHE = 600;                          // so lange fühlt er, bevor er sich selbst auf null stellt
  static constexpr float ENDE_XY = 1250, ENDE_Z = 2400;      // Mikrotesla, mehr kann der Sensor nicht
  float x = 0, y = 0, z = 0, nx = 0, ny = 0, nz = 0;
  uint32_t erste = 0, zuletzt = 0;
  bool genullt = false, voll = false;

 public:
  void neu() { *this = Magnet(); }
  void fuehle(float mx, float my, float mz, uint32_t ms) {
    float dt = (ms - zuletzt) / 1000.0f;
    if (!zuletzt || dt > 1) { x = mx; y = my; z = mz; if (!erste) erste = ms; }
    else { float k = dt / (0.3f + dt); x += (mx - x) * k; y += (my - y) * k; z += (mz - z) * k; }
    zuletzt = ms ? ms : 1;
    voll = fabsf(mx) > ENDE_XY || fabsf(my) > ENDE_XY || fabsf(mz) > ENDE_Z;
    if (!genullt && ms - erste > RUHE) null();
  }
  void null() { nx = x; ny = y; nz = z; genullt = zuletzt; }
  bool da(uint32_t ms) const { return zuletzt && ms - zuletzt < 1000; }
  bool zuStark() const { return voll; }
  int wert() const { return genullt ? (int)lroundf(sqrtf((x - nx) * (x - nx) + (y - ny) * (y - ny) + (z - nz) * (z - nz))) : 0; }
  // 0 bis 10. Magnetkraft fällt sehr schnell ab, deshalb werden die Stufen immer größer
  int balken() const {
    static const int AB[] = {5, 10, 20, 40, 70, 110, 170, 300, 500, 800};
    if (voll) return 10;
    int n = 0;
    while (n < 10 && wert() >= AB[n]) n++;
    return n;
  }
  // Millisekunden bis zum nächsten Piep, 0: still. Je näher, desto schneller
  uint32_t takt() const { int n = balken(); return n < 2 ? 0 : 1350 - (n - 2) * 150; }
};

// Er merkt sich alle, die er hört, misst aber immer nur einen. Der bleibt dran, auch wenn nichts mehr ankommt: Dann ist er gut
// zugedeckt, und die Zahl von einem anderen wäre falsch. Den nächsten sucht man selbst aus.
// Flitzis gehen vor: Der Empfänger am Laptop kommt von selbst nur dran, solange kein Flitzi da ist.
class Funk {
 public:
  static const int LANG = 24;                                // so viele Zeichen hat ein Name höchstens
  enum Wer : uint8_t { FLITZI, EMPFAENGER };
  struct Sender { uint32_t id; uint16_t nummer; Wer art; char name[LANG + 1]; float glatt; uint32_t zuletzt; };   // nummer: die letzten vier Stellen seiner Funkadresse, 0: unbekannt

 private:
  static const int PLATZ = 10;
  static const uint32_t STILL = 2000, WEG = 30000;           // STILL: gerade kommt nichts an. WEG: so lange lässt er sich noch aussuchen
  Sender liste[PLATZ] = {};
  int anzahl = 0, dran = -1;
  bool selbst = false;                                       // jemand hat ihn ausgesucht

  bool da(const Sender& s, uint32_t ms) const { return ms - s.zuletzt < STILL; }
  int stelle(uint32_t id, uint32_t ms) {
    for (int i = 0; i < anzahl; i++) if (liste[i].id == id) return i;
    if (anzahl < PLATZ) return anzahl++;
    int alt = dran ? 0 : 1;
    for (int i = 0; i < PLATZ; i++) if (i != dran && ms - liste[i].zuletzt > ms - liste[alt].zuletzt) alt = i;
    return alt;
  }

 public:
  void neu() { *this = Funk(); }
  void hoere(uint32_t id, uint16_t nummer, Wer art, const char* name, int dbm, uint32_t ms) {
    const int i = stelle(id, ms);
    Sender& s = liste[i];
    if (s.id != id || !da(s, ms)) s.glatt = dbm;
    else { float dt = (ms - s.zuletzt) / 1000.0f; s.glatt += (dbm - s.glatt) * dt / (0.7f + dt); }   // eine einzelne Messung schwankt stark
    s.id = id; s.nummer = nummer; s.art = art; s.zuletzt = ms;
    snprintf(s.name, sizeof s.name, "%s", name);
    if (dran < 0 || (!selbst && liste[dran].art == EMPFAENGER && art == FLITZI)) dran = i;
  }
  // Der nächste, der noch in der Nähe ist
  void weiter(uint32_t ms) {
    for (int k = 1; k < anzahl; k++) {
      const int i = (dran + k) % anzahl;
      if (ms - liste[i].zuletzt < WEG) { dran = i; selbst = true; return; }
    }
  }
  int auswahl(uint32_t ms) const { int n = 0; for (int i = 0; i < anzahl; i++) n += i == dran || ms - liste[i].zuletzt < WEG; return n; }
  const Sender* wen() const { return dran < 0 ? nullptr : &liste[dran]; }   // nullptr: Er hat noch niemanden gehört
  bool da(uint32_t ms) const { return dran >= 0 && da(liste[dran], ms); }
  int dbm() const { return dran < 0 ? 0 : (int)lroundf(liste[dran].glatt); }
  // Ein Balken sind 5 dB. Zehn gibt es, wenn beide dicht beieinander liegen
  int balken(uint32_t ms) const { if (!da(ms)) return 0; int n = (dbm() + 88) / 5; return n < 1 ? 1 : n > 10 ? 10 : n; }
};

// Rechnet kaum selbst: Die Richtungen kommen aus FlitziKompass.h, der Ort vom GPS
struct Kompass {
  enum Seite : uint8_t { RICHTUNG, ORT, VERGLEICH };         // ▶ blättert. VERGLEICH: Norden vom Magneten und vom GPS, für das Experiment
  static Seite danach(Seite s) { return s == VERGLEICH ? RICHTUNG : (Seite)(s + 1); }

  float magnet = -1;                                         // dahin schaut Flitzi, Norden 0, Osten 90. Unter 0: gerade unbekannt
  float missweisung = 0;                                     // so weit liegt die Magnetnadel am Ort neben dem echten Norden, siehe FlitziMissweisung.h
  float gps = -1;                                            // dasselbe vom GPS beim Gehen, nur für die Seite zum Vergleichen
  bool magnetUngefaehr = false;                              // der Magnetsensor ist sich gerade nicht sicher
  bool ort = false;
  double lat = 0, lon = 0;
  float hdop = 0;                                            // wie günstig die Satelliten stehen, 1 ist sehr gut
  int satelliten = 0;
  int empfang = 0;                                           // 0 bis 4 Balken, wie in der Statuszeile
  const FlitziAcht* acht = nullptr;                          // damit stellt man den Magnetsensor ein, siehe FlitziAcht.h

  // Der Magnet führt: Das GPS kennt die Richtung nur beim Gehen, im Stehen ist sie alt. Es verrät nur, wie weit man ihn berichtigen muss
  float blick() const { return magnet < 0 ? -1 : fmodf(magnet + missweisung + 360, 360); }
  int achtel() const { return (int)lroundf(blick() / 45) % 8; }   // 0 Norden, 1 Nordost, 2 Osten …
  // Das GPS nennt keine Meter. Bei besten Satelliten irrt es sich meist um höchstens 5 Meter, sonst entsprechend mehr
  int meterGenau() const { return hdop < 1 ? 5 : (int)lroundf(hdop * 5); }
};

namespace Geheimcode {
static const int LANG = 24;                                  // Buchstaben je Nachricht

// Nur A bis Z und einzelne Leerzeichen. Aus ä, ö, ü und ß werden zwei Buchstaben, alles andere fällt weg
inline void sauber(const char* von, char* nach) {
  int n = 0;
  auto dazu = [&](char c) { if (n < LANG && (c != ' ' || (n && nach[n - 1] != ' '))) nach[n++] = c; };
  for (const uint8_t* p = (const uint8_t*)von; *p; p++) {
    if (*p >= 'a' && *p <= 'z') dazu(*p - 32);
    else if ((*p >= 'A' && *p <= 'Z') || *p == ' ') dazu(*p);
    else if (*p == 0xC3 && p[1]) {
      p++;
      char erster = *p == 0xA4 || *p == 0x84 ? 'A' : *p == 0xB6 || *p == 0x96 ? 'O' : *p == 0xBC || *p == 0x9C ? 'U' : *p == 0x9F ? 'S' : 0;
      if (erster) { dazu(erster); dazu(erster == 'S' ? 'S' : 'E'); }
    }
  }
  if (n && nach[n - 1] == ' ') n--;
  nach[n] = 0;
}
// Schlüssel 3: Aus D wird wieder A
inline void zurueck(const char* geheim, int schluessel, char* klar) {
  for (; *geheim; geheim++) *klar++ = *geheim == ' ' ? ' ' : 'A' + (*geheim - 'A' + 26 - schluessel) % 26;
  *klar = 0;
}
}  // namespace Geheimcode
}  // namespace FlitziMessen
