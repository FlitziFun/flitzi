// FlitziGesicht – Flitzi lebt: sein Gesicht auf dem OLED ist ständig animiert
//
// Flitzis Kopf sitzt auf einem federnden Hals und spürt, was der Schlitten macht:
//
//   Kurve        Kopf wird nach außen gedrückt, der Hals biegt sich, die Augen schauen in die Kurve
//   Bremsen      Kopf kommt nach vorne, ans Display heran (wird größer), Augen > <, Zähne
//   schnell      Kopf wird in den Sitz gedrückt: langer Hals, Kopf weiter weg (kleiner), große Augen
//   Sprung       Kopf schwebt nach oben, Augen ^ ^, Mund offen „Wuiii“
//   Rekord       Sternaugen, Kopf hüpft vor Freude
//   zu Hause fallen lassen oder schnell drehen: Flitzi wird schwindelig (Spiralaugen),
//                 dann schüttelt er sich wieder wach
//   lange ruhig  nach 20 s wird Flitzi müde (Augen halb zu, Zzz), jede Bewegung macht ihn wieder munter
//   ganz still   nach 1 Minute ohne die kleinste Bewegung schläft er fest: Augen zu, Kopf sinkt,
//                Antenne hängt, Rotzblase, ab und zu schnarcht er (siehe schlaflaut). Wird er
//                bewegt, wacht er auf, reibt sich mit beiden Fäusten die Augen, gähnt und blinzelt.
//                Ein einzelner Rums am Tisch weckt ihn nicht
//
// Und immer: Er atmet, blinzelt, schaut sich um, lacht ab und zu mit den Augen, und die Antenne wippt nach.
// Bei jedem Wechsel des Gesichts blinzelt er und der Kopf ploppt kurz auf.
//
// Ab und zu fährt die Kamera zurück, dann sieht man den ganzen Flitzi mit Armen und Füßen:
//
//   winken       beim Einschalten und zwischendurch
//   tanzen       wenn nichts los ist: Füße tippeln, Arme rauf und runter
//   fahren       während der Fahrt (über 5 km/h) sieht man ihn alle paar Sekunden selbst fahren, je nach
//                Aktivität: auf dem Schlitten (RODELN), auf dem Rad bergab (DOWNHILL), über die
//                Wellen vom PUMPTRACK, in der SEIFENKISTE, auf dem EINRAD, auf SKI, beim WANDERN,
//                RENNEN, auf INLINERn, im ABENTEUER, auf dem RCAUTO, beim REITEN, SEGELN, mit SCHNEESCHUHen, beim EISLAUFEN oder auf dem TRAMPOLIN. Einstellen mit aktivitaet(...),
//                Standard ist der Schlitten.
//   schatzkarte  bei der Schatzsuche, einstellen mit aktivitaet(KARTE)
//   laufen       nur auf Wunsch mit spiele(LAUFEN, ...)
//   Schlagzeug   zwischendurch übt er, und bei einem neuen Rekord gibt es ein Solo mit Becken
//   Klavier      wechselt sich zwischendurch mit dem Schlagzeug ab: ein kurzes Kinderlied. Nur mit mitMusik(true)
//   Saxophon     genauso, mit zwei alten Liedern
//
// Kurve, Bremsen, Sprung und alles andere holen die Kamera sofort wieder ans Gesicht.
//
// So benutzt man es (siehe firmware/flitzi/flitzi.ino):
//
//   #include <FlitziGesicht.h>
//   FlitziGesicht::fuehle(ax, ay, az);    // Beschleunigung mit Schwerkraft, m/s² (SH2_ACCELEROMETER)
//   FlitziGesicht::schiebe(lx, ly, lz);   // Beschleunigung ohne Schwerkraft, m/s² (SH2_LINEAR_ACCELERATION)
//   FlitziGesicht::drehe(gx, gy, gz);     // Drehung, rad/s (SH2_GYROSCOPE_CALIBRATED)
//   FlitziGesicht::tempo(kmh);            // vom GPS
//   FlitziGesicht::jubeln(5000);          // neuer Rekord: 5 Sekunden Sternaugen und Schlagzeug-Solo
//   FlitziGesicht::aktivitaet(FlitziGesicht::DOWNHILL);   // womit ist Flitzi unterwegs? RODELN, DOWNHILL, PUMPTRACK, SEIFENKISTE, EINRAD, SKI, WANDERN, RENNEN, INLINER, ABENTEUER, RCAUTO
//   FlitziGesicht::spiele(FlitziGesicht::TANZEN, 4000);   // selbst eine Szene starten (WINKEN, TANZEN, LAUFEN, SCHLAGZEUG, RODELN …)
//   FlitziGesicht::zeige(FlitziGesicht::LACHEN, 2000);    // eine Stimmung selbst zeigen, auch SAUER und TRAURIG
//   int r, l; if (FlitziGesicht::tasten(r, l)) …   // am Klavier: neue Töne der rechten und linken Hand (Midi-Nummer, 0 = keiner)
//   int tr = FlitziGesicht::treffer();    // am Schlagzeug: 1 = linke Trommel, 2 = rechte, 3 = Becken, 0 = nichts
//   FlitziGesicht::schlafNach(60000);     // so lange ganz still, bis er einschläft (Standard 1 Minute)
//   int l = FlitziGesicht::schlaflaut();  // im Schlaf: 1 = jetzt schnarchen, 2 = gerade aufgewacht, 0 = nichts
//   FlitziGesicht::zeichne(oled, millis());   // etwa 30-mal pro Sekunde, zwischen clearBuffer() und sendBuffer()
//
// Das Gesicht bleibt links im Bereich x = 0 … 65, rechts ist Platz für Zahlen.
//
// Wie der Sensor in der Kiste liegt, sagt einbau(): welche Achse quer zur
// Fahrtrichtung zeigt und welche nach vorne (1 = x, 2 = y, 3 = z, minus = andersherum).
//   FlitziGesicht::einbau(1, 2);   // Standard: x quer, y nach vorne
// Kippt der Kopf in der Kurve zur falschen Seite: Vorzeichen der Querachse tauschen.
// Wird er beim Anfahren groß statt klein: Vorzeichen der Längsachse tauschen.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include "FlitziAmKlavier.h"
#include "FlitziAmSaxophon.h"

#ifndef U8G2_DRAW_LOWER_LEFT   // sonst aus U8g2lib.h
#define U8G2_DRAW_UPPER_RIGHT 0x01
#define U8G2_DRAW_UPPER_LEFT 0x02
#define U8G2_DRAW_LOWER_LEFT 0x04
#define U8G2_DRAW_LOWER_RIGHT 0x08
#endif

#include "GesichtZustand.h"     // Was Flitzi gerade spürt und fühlt
#include "GesichtLaune.h"       // Was in ihm vorgeht
#include "GesichtKopf.h"        // Zeichnet den Kopf
#include "GesichtKoerper.h"     // Zeichnet den ganzen Flitzi
#include "GesichtFahrzeuge.h"   // Zeichnet ihn unterwegs
#include "GesichtArme.h"        // Zeichnet Arme und Hände, am Schlagzeug mit Stöcken. Kommt nach dem Kopf, damit die Hände davor liegen

namespace FlitziGesicht {

// ---------------------------------------------------------------- Für den Sketch
inline void einbau(int querAchse, int laengsAchse) { intern::achseQuer = querAchse; intern::achseLaengs = laengsAchse; }

inline void fuehle(float ax, float ay, float az) { intern::hatSensor = true; intern::g = sqrtf(ax * ax + ay * ay + az * az); }

inline void schiebe(float lx, float ly, float lz) {
  intern::ruck = sqrtf(lx * lx + ly * ly + lz * lz);
  intern::quer = intern::achse(intern::achseQuer, lx, ly, lz);
  intern::laengs = intern::achse(intern::achseLaengs, lx, ly, lz);
  if (intern::fahrzeug == TRAMPOLIN) intern::quer = intern::laengs = 0;   // jede Landung wackelt, das ist keine Kurve und kein Bremsen
}

// Der Bewegungssensor schweigt: Die letzten Werte gelten nicht mehr, sonst hinge Flitzi zum Beispiel ewig beim Bremsen fest.
inline void ohneSensor() {
  using namespace intern;
  hatSensor = false; g = 9.8f; quer = laengs = ruck = dreh = 0;
  if (schlaeft) geweckt = true;             // Bewegen könnte ihn jetzt nicht wecken
}

inline void drehe(float gx, float gy, float gz) { intern::dreh = sqrtf(gx * gx + gy * gy + gz * gz); }

// Wackelt das GPS, gehört als zweiter Wert dazu, was sicher stimmt (FlitziSinne::sicher): Nur das hält ihn wach.
inline void tempo(float kmh, float sicher = -1) { intern::kmh = kmh; intern::echt = sicher < 0 ? kmh : sicher; }
// true, solange sein Lautsprecher zu hören ist: Das Brummen in der Dose ist keine Bewegung
inline void spricht(bool an) { intern::redet = an; }

inline void jubeln(uint32_t ms) { intern::jubelBis = intern::letzte + ms; }

// Zeigt eine Zeit lang genau diese Stimmung, egal was der Sensor sagt, z. B. zeige(LACHEN, 2000).
inline void zeige(Stimmung st, uint32_t ms) { intern::zeigWas = st; intern::zeigDauer = ms; }

inline Stimmung stimmung() { return intern::stimmung; }

// Was zeigt die Kamera gerade? NAH = nur das Gesicht.
inline Szene szene() { return intern::szene; }

// Womit ist Flitzi unterwegs? RODELN (Standard), DOWNHILL, PUMPTRACK, SEIFENKISTE, EINRAD, SKI, WANDERN, RENNEN, INLINER, ABENTEUER, RCAUTO, REITEN, SEGELN, SCHNEESCHUH, EISLAUFEN oder TRAMPOLIN.
// Das sieht man, wenn die Kamera während der Fahrt zurückfährt.
// Beim Reiten: welche Gangart? 0 unbekannt, 1 Schritt, 2 Trab, 3 Galopp (FlitziGangart.h). Dann läuft das Pferd passend.
inline void gangart(int a) { intern::gangart = a < 0 || a > 3 ? 0 : a; }
// Auf dem Trampolin: wann die letzte Landung war und wie lange ein Sprung dauert (ms). Dann hüpft er im selben Takt.
inline void huepfer(uint32_t ab, int takt) { intern::huepfAb = ab; intern::huepfTakt = takt < 400 ? 400 : takt > 2500 ? 2500 : takt; }
// KARTE ist die Schatzsuche: Dann läuft er im Stand und unterwegs mit der Schatzkarte.
inline void aktivitaet(Szene fahrzeug) { intern::sucht = fahrzeug == KARTE; if (intern::faehrt(fahrzeug)) intern::fahrzeug = fahrzeug; }

// Am Schlagzeug: Hat Flitzi seit dem letzten Aufruf etwas getroffen?
// 0 = nichts, 1 = linke Trommel, 2 = rechte Trommel, 3 = Becken. Damit kann der Sketch den Ton dazu spielen.
inline int treffer() { int tr = intern::trefferNeu; intern::trefferNeu = 0; return tr; }

// Am Saxophon: Beginnt ein neuer Ton? Midi-Nummer und wie lange er dauert (ms).
inline bool blaest(int& midi, int& ms) { midi = intern::saxTon; ms = intern::saxDauer; intern::saxTon = 0; return midi; }

// Darf er zwischendurch auch Klavier und Saxophon spielen? Nur einschalten, wenn der Sketch die Töne aus tasten() und blaest() auch spielt.
inline void mitMusik(bool an) { intern::kannMusik = an; }

// Am Klavier: Hat Flitzi seit dem letzten Aufruf neue Tasten gedrückt? Midi-Nummern für den Ton, 0 = diese Hand nicht.
inline bool tasten(int& rechts, int& links) {
  rechts = intern::tasteRechts; links = intern::tasteLinks; intern::tasteRechts = intern::tasteLinks = 0;
  return rechts || links;
}

// Startet selbst eine Szene mit dem ganzen Flitzi, z. B. spiele(TANZEN, 4000).
// Klappt nur, wenn Flitzi gerade BEREIT ist; Kurve, Bremsen usw. brechen sie ab.
inline void spiele(Szene sz, uint32_t ms) {
  intern::szene = sz; intern::szeneBis = intern::letzte + ms; intern::ersteSzene = false;
  if (sz == KLAVIER) intern::ansKlavier(intern::letzte, intern::kinderlied());
  if (sz == SAXOPHON) intern::ansSaxophon(intern::letzte);
}

// So lange muss Flitzi ganz still liegen, bis er einschläft (Millisekunden).
inline void schlafNach(uint32_t ms) { intern::schlafDauer = ms; }

// Weckt ihn, zum Beispiel mit dem Startknopf. false: Er war schon wach.
inline bool wecken() { if (!intern::schlaeft) return false; intern::geweckt = true; return true; }

// Nicht einschlafen, solange zum Beispiel ein Spiel läuft: immer wieder aufrufen.
inline void wachbleiben() { intern::stillSeit = intern::letzte; if (intern::schlaeft) intern::geweckt = true; }

// So lange hat ihn niemand bewegt (Millisekunden), auch wenn er dabei redet oder Gesichter zieht.
inline uint32_t liegtStill() { return intern::letzte - intern::liegtSeit; }

// So lange schläft er schon (Millisekunden), 0 = wach.
inline uint32_t schlaeftSeit() { return intern::schlaeft ? intern::letzte - intern::eingeschlafen + 1 : 0; }

// Nach zeichne() aufrufen: 1 = jetzt schnarchen, 2 = gerade aufgewacht, 0 = nichts. Jeden Laut meldet er einmal.
// Er schnarcht zweimal, dann ist 30 bis 90 Sekunden Pause. Nach einer halben Stunde schläft er ganz leise weiter.
inline int schlaflaut() {
  using namespace intern;
  if (aufwachLaut) { aufwachLaut = false; return 2; }
  if (!schlaeft || letzte - eingeschlafen > SCHNARCH_ENDE || (int32_t)(letzte - schnarchAb) < 0) return 0;
  schnarchSeit = letzte;
  if (--schnarcher > 0) schnarchAb = letzte + 5500;
  else { schnarcher = 2; schnarchAb = letzte + 30000 + (uint32_t)(zufall() * 60000); }
  return 1;
}

// Zeichnet Flitzi links aufs Display. Etwa 30-mal pro Sekunde aufrufen.
template <class D> void zeichne(D& d, uint32_t ms) {
  using namespace intern;
  float dt = letzte ? klemm((ms - letzte) / 1000.0f, 0, 0.05f) : 0.03f;
  letzte = ms;
  denke(ms, dt);
  regie(ms, dt);
  bewege(ms, dt);

  // Kamera: nah ist der Kopf groß und der Rumpf unter dem Displayrand,
  // herausgezoomt ist der Kopf halb so groß und der ganze Flitzi im Bild
  float z = zoom, t = ms / 1000.0f;
  float eng = 1 - frei / 64.0f;             // steht unten etwas, wird der ganze Flitzi samt Fahrzeug so viel kleiner
  Kamera K = {(2 - z) * (1 - (1 - eng) * z), 66 - (66 - 31 * eng) * z};
  float u = K.u;
  bool unterwegs = faehrt(pose);
  Lage l = {};
  float txZ = 32, tyZ = 31;                 // Rumpf im herausgezoomten Bild: Mitte oben
  if (unterwegs) { l = lage(); txZ = l.tx; tyZ = l.ty; }
  if (pose == SAXOPHON) txZ = 23;           // steht weiter links, das Saxophon braucht Platz

  float nah = s * (frei ? 0.82f : 1);       // steht unten etwas, rückt das nahe Gesicht darüber zusammen
  float sk = nah * (1 - z) + 0.5f * eng * (0.7f + 0.3f * s) * z;
  float hw = 23 * sk, hh = 21 * sk, ohr = 5 * sk;
  float cx = 32 + (txZ - 32) * eng * z + x * (1 - 0.5f * z), cy = 31 - (frei ? 1.5f : 0) * (1 - z) + ((tyZ - 14) * eng - 31) * z + y * (1 - 0.6f * z);
  // Koordinaten dürfen nicht negativ werden: Kopf bleibt im Bild
  float lo = hw + ohr + 1, hi = 65 - lo;
  cx = lo > hi ? 32.5f : klemm(cx, lo, hi);
  float oben = hh + helmHoehe(sk);
  if (frei) cy = fminf(cy, 60 - frei - hh);  // auch beim Schnarchen bleibt das Kinn über dem Text
  if (cy < oben) cy = oben;

  // Rumpf: hüpft beim Tanzen und Laufen, lehnt sich beim Laufen nach vorne
  float ty0 = K.Y(31), ty = K.Y(tyZ), tx = K.X(txZ);
  if (z > 0.03f) {
    if (pose == TANZEN) ty -= fabsf(sinf(t * 6)) * 2 * u * z;
    if (pose == LAUFEN) { ty -= fabsf(sinf(t * laufTempo())) * 1.5f * u * z; tx += 1.5f * z; }
  }

  // Schlagzeug: jeden Treffer merken, damit der Sketch den Ton dazu spielen kann
  if (intern::szene == SCHLAGZEUG && z > 0.6f) {
    for (int i = 0; i < 2; i++) {
      float p = t * takt() + (i ? 0.5f : 0);
      if (floorf(p) != floorf(schlagAlt[i]) && schlagAlt[i] > 0) trefferNeu = i ? ((int)floorf(p) % 4 == 0 ? 3 : 2) : 1;
      schlagAlt[i] = p;
    }
  } else schlagAlt[0] = schlagAlt[1] = 0;
  // Klavier: jedes neue Achtel einmal melden
  if (intern::szene == KLAVIER && ms >= klavierAb) {
    const int i = (ms - klavierAb) / klavierLied->achtel;
    if (i != achtelAlt) {
      const int r = FlitziAmKlavier::taste(klavierLied->rechts, klavierLied->laenge, i), l = FlitziAmKlavier::taste(klavierLied->links, klavierLied->laenge, i);
      tasteRechts = r < 0 ? 0 : FlitziAmKlavier::NOTE[r]; tasteLinks = l < 0 ? 0 : FlitziAmKlavier::NOTE[l]; achtelAlt = i;
    }
  }

  // Saxophon: jeden neuen Ton einmal melden
  if (intern::szene == SAXOPHON && ms >= saxAb) {
    const int i = (ms - saxAb) / saxLied->schritt;
    const FlitziAmSaxophon::Ton ton = FlitziAmSaxophon::ton(*saxLied, i);
    if (i != saxAlt && ton.midi && !ton.seit) { saxTon = ton.midi; saxDauer = ton.lang * saxLied->schritt; }
    saxAlt = i;
  }

  d.setClipWindow(0, 0, 66, 64 - frei);
  hals(d, cx, cy + hh, sk, tx, ty);
  if (z > 0.1f) {
    if (unterwegs) fahrt(d, ms, K, l);
    else koerper(d, ms, tx, ty, ty0, u);
  }

  // Kopf: innen schwarz (deckt den Hals ab), Rahmen weiß mit schrägen Ecken
  int kx0 = rund(cx - hw), ky0 = rund(cy - hh), kw = rund(2 * hw), kh = rund(2 * hh), kr = rund(5 * sk);
  d.setDrawColor(0);
  d.drawRBox(kx0, ky0, kw, kh, kr);
  d.setDrawColor(1);
  achteck(d, kx0, ky0, kx0 + kw - 1, ky0 + kh - 1, kr);
  if (sk > 1.12f) achteck(d, kx0 + 1, ky0 + 1, kx0 + kw - 2, ky0 + kh - 2, kr);
  // Ohren mit Schlitz
  for (int seite = -1; seite <= 1; seite += 2) {
    int ox = rund(seite < 0 ? cx - hw - ohr : cx + hw), ob = rund(ohr);
    d.drawFrame(ox, rund(cy - 7 * sk), ob, rund(14 * sk));
    if (ob >= 4) d.drawLine(ox + ob / 2, rund(cy - 3 * sk), ox + ob / 2, rund(cy + 2 * sk));
  }
  helm(d, cx, cy - hh, hw, sk);

  gesicht(d, ms, cx, cy, sk);
  if (z > 0.2f && pose == SAXOPHON) saxophon(d, ms, cx, cy, sk, ty0, u);
  if (z > 0.2f && !unterwegs) arme(d, ms, tx, ty, u);
  if (intern::stimmung == MUEDE || intern::stimmung == SCHLAEFT) zzz(d, ms, cx, cy, intern::stimmung == SCHLAEFT);
  d.setMaxClipWindow();
}

// Unten links Platz für eine Zeile Text lassen: So viele Zeilen zeichnet Flitzi nicht
inline void untenFrei(int zeilen) { intern::frei = zeilen; }

// Nur der Kopf, für die Spiele: Mitte bei cx/cy, s = 1 ist so groß wie im Tacho. mund: 0 lächelt, 1 singt, 2 staunt, 3 schläft.
// blick: so viele Punkte schauen die Augen zur Seite. Ohne Helm ist oben Platz für eine Mütze.
template <class D> void kopf(D& d, uint32_t ms, int cx, int cy, float s, int mund, int blick = 0, bool mitHelm = true) {
  using namespace intern;
  float hw = 23 * s, hh = 21 * s, ohr = 5 * s, ex = 10 * s, ey = cy - 5 * s;
  int x0 = rund(cx - hw), y0 = rund(cy - hh), b = rund(2 * hw), h = rund(2 * hh);
  d.setDrawColor(1);
  achteck(d, x0, y0, x0 + b - 1, y0 + h - 1, rund(5 * s));
  for (int seite = -1; seite <= 1; seite += 2) {
    int ox = rund(seite < 0 ? cx - hw - ohr : cx + hw), ob = rund(ohr);
    d.drawFrame(ox, rund(cy - 7 * s), ob, rund(14 * s));
    if (ob >= 4) d.drawLine(ox + ob / 2, rund(cy - 3 * s), ox + ob / 2, rund(cy + 2 * s));
  }
  if (mitHelm) { ant = 0.6f * sinf(ms / 420.0f); helm(d, cx, cy - hh, hw, s); }   // die Antenne wippt
  if (mund == 3) schlafAugen(d, cx, ey, ex, s);
  else if (mund != 2 && ms % 3700 < 130) augenZu(d, cx, ey, ex, s);
  else if (mund != 2 && s < 0.6f) lachAugen(d, cx, ey, ex, s);     // so klein wie der ganze Flitzi: dieselben Augen wie dort
  else for (int seite = -1; seite <= 1; seite += 2) {
    int ax = rund(cx + seite * ex) + blick, ay = rund(ey), glanz = mund == 2 ? 2 : 1;
    d.drawDisc(ax, ay, rund((mund == 2 ? 5 : 4) * s));
    d.setDrawColor(0); d.drawBox(ax - 2, ay - 2, glanz, glanz); d.setDrawColor(1);
  }
  if (mund == 1) d.drawFilledEllipse(cx, rund(cy + 8 * s), rund(5 * s), rund(4 * s));
  else if (mund == 2) d.drawCircle(cx, rund(cy + 9 * s), rund(3 * s));
  else if (mund == 3) d.drawCircle(cx, rund(cy + 9 * s), 2);
  else laecheln(d, cx, cy, s);
}

}  // namespace FlitziGesicht
