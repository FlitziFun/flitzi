// FlitziKompass – der Schatz-Kompass rechts neben Flitzis Gesicht: ein Pfeil zum Ziel und die Meter
//
// Ein Magnet-Kompass hilft hier nicht: Lautsprecher und Powerbank lenken ihn ab. Flitzi macht es anders.
// Der Bewegungssensor weiß genau, wie weit sich Flitzi gedreht hat, aber nicht, wo Norden ist. Das GPS weiß
// beim Gehen, in welche Himmelsrichtung es geht. Nach ein paar Schritten geradeaus passt beides zusammen,
// und der Pfeil stimmt auch dann noch, wenn man stehen bleibt und sich umdreht.
//
// Das Forscher-Werkzeug „Kompass“ folgt dem Magnetsensor. Norden vom GPS steht dort nur auf einer eigenen Seite zum Vergleichen.
//
//   FlitziSinne::start(bno, true);                 // true: der Sensor meldet auch die Drehung
//   FlitziKompass::dreh(r, i, j, k);               // SH2_GAME_ROTATION_VECTOR
//   FlitziKompass::gehe(grad, kmh, millis());      // jede neue GPS-Messung mit gutem Empfang
//   FlitziKompass::magnet(r, i, j, k, status, drehtempo, millis());   // SH2_ROTATION_VECTOR, nur solange das Werkzeug offen ist
//   FlitziKompass::laufe(grad, kmh, wackeln, millis());    // dasselbe strenger, nur für das Werkzeug. wackeln: FlitziSinne::wackeln
//   FlitziKompass::blickGps(millis());  FlitziKompass::blickMagnet(millis());   // 0 bis 360 Grad, unter 0: unbekannt
//   FlitziKompass::zeichne(oled, zielGrad, meter, millis());
// Bereich: x = 67 … 127, rechts neben dem Gesicht. Nach <U8g2lib.h> einbinden.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include "FlitziOben.h"

namespace FlitziKompass {

namespace intern {
static const float GRAD = 57.29578f;
static const int CX = 97;
static int CY = 25, R = 24;                  // mit Statuszeile darüber etwas tiefer und kleiner
static float roh = 0;                        // Drehung vom Sensor, im Uhrzeigersinn, 0 ist irgendwo
static float sx = 0, sy = 0;                 // Mittel aus „Himmelsrichtung minus Drehung“, neue Schritte zählen mehr
static float zeiger = 0, zeigerV = 0;
static uint32_t letzte = 0;
// Das Werkzeug „Kompass“ zeigt eine Zahl, an die man glaubt. Darum zählt dort nur ein echtes Stück geradeaus:
static float lx = 0, ly = 0;                 // „Himmelsrichtung minus Drehung“, aufsummiert über das Stück
static uint32_t losgelaufen = 0, zuletzt = 0; // Anfang des Stücks, 0: keines, und letzte Messung darin
static float versatz = 0;                    // Ergebnis des letzten Stücks, das lang genug war
static uint32_t bestaetigt = 0;              // wann es zuletzt gestimmt hat, 0: noch nie
static float mx = 0, my = 0;                 // geglättete Richtung vom Magnetsensor
static uint32_t magnetZeit = 0;              // letzte brauchbare Messung davon, 0: noch keine
static int magnetStatus = 0;
static float abstand = 0;                     // „Magnet minus Drehung“, langsam nachgeführt. Bleibt gleich, solange nichts stört
static uint32_t gewandert = 0;               // wann der Magnet zuletzt davon wegwanderte, 0: gar nicht
static bool gelernt = false;                  // der Magnetsensor wurde schon einmal eingestellt
static uint32_t zweifel = 0;                 // so viele ms wird er schon gedreht und meldet trotzdem „unbrauchbar“
static const uint32_t STUECK = 5000, LUECKE = 2500;   // so lange geradeaus, und so lange darf das GPS dabei aussetzen
static const uint32_t HAELT = 300000;        // so lange gilt die Richtung nach dem Gehen, auch abgelegt. Die Drehung irrt laut Datenblatt um 0,5 Grad je Minute
static const uint32_t GEDULD = 15000;        // so lange drehen, ohne dass der Sensor sich fängt: dann neu einstellen
static constexpr float GEHT = 0.5f;          // m/s², wie in FlitziSinne::zappelt: Gehen rüttelt mehr
static float kurz(float a) { while (a > 180) a -= 360; while (a < -180) a += 360; return a; }   // immer der kürzere Weg
static float rundum(float a) { a = fmodf(a, 360); return a < 0 ? a + 360 : a; }
// Wohin zeigt die Vorderseite (y-Achse des Sensors)? Quaternion in eine Drehung um die Senkrechte umrechnen.
static float drehung(float r, float i, float j, float k) { return atan2f(2 * (i * j - r * k), 1 - 2 * (i * i + k * k)) * GRAD; }
}  // namespace intern

inline void neu() { intern::sx = intern::sy = 0; intern::losgelaufen = intern::bestaetigt = intern::magnetZeit = intern::gewandert = 0; }

inline void dreh(float r, float i, float j, float k) { intern::roh = intern::drehung(r, i, j, k); }

inline void gehe(float grad, float kmh, uint32_t ms) {
  using namespace intern;
  if (kmh < 2.5f) return;                    // im Stehen rät das GPS die Richtung nur
  float d = (grad - roh) / GRAD;
  sx = sx * 0.8f + cosf(d); sy = sy * 0.8f + sinf(d);
}

// Drinnen springt der Ort, das GPS meldet dann Tempo und Richtung, obwohl niemand geht. Darum muss Flitzi dabei wackeln
// wie beim Gehen, und Himmelsrichtung und Drehung müssen 5 Sekunden lang zusammenpassen.
inline void laufe(float grad, float kmh, float wackeln, uint32_t ms) {
  using namespace intern;
  if (kmh < 2.5f || wackeln < GEHT) { losgelaufen = 0; return; }
  const float d = grad - roh;
  if (!losgelaufen || ms - zuletzt > LUECKE || fabsf(kurz(d - atan2f(ly, lx) * GRAD)) > 25) { lx = ly = 0; losgelaufen = ms | 1; }
  lx += cosf(d / GRAD); ly += sinf(d / GRAD); zuletzt = ms;
  if ((int32_t)(ms - losgelaufen) >= (int32_t)STUECK) { versatz = atan2f(ly, lx) * GRAD; bestaetigt = ms | 1; }
}

// Erst wenn mehrere Schritte dasselbe sagen, ist die Richtung sicher
inline bool weiss() { return intern::sx * intern::sx + intern::sy * intern::sy > 2.2f * 2.2f; }
inline float blick() { return intern::roh + atan2f(intern::sy, intern::sx) * intern::GRAD; }
inline float blickGps(uint32_t ms) {
  using namespace intern;
  if (bestaetigt && (int32_t)(ms - bestaetigt) > (int32_t)HAELT) bestaetigt = 0;
  return bestaetigt ? rundum(roh + versatz) : -1;
}

inline void magnetNeu() { intern::magnetZeit = 0; intern::magnetStatus = 0; intern::gewandert = 0; }
// Dreht sich die Richtung, ohne dass sich Flitzi dreht, zieht ein Magnet daran, etwa ein Handy, oder er war eben noch da
inline bool wandert(uint32_t ms) { return intern::gewandert && (int32_t)(ms - intern::gewandert) < 5000; }
inline int eingemessen() { return intern::magnetStatus; }
inline bool eingestellt() { return intern::gelernt; }
inline void stelleEin(bool ja) { intern::gelernt = ja; intern::zweifel = 0; }
// status: So sicher ist sich der Sensor, 0 bis 3. Ab 2 ist er eingestellt. Im Stehen sinkt das oft wieder, die Richtung stimmt dann
// meist weiter. Darum gilt sie nur noch als ungefähr. Neu einstellen muss man erst, wenn er sich auch beim Drehen nicht mehr fängt.
inline void magnet(float r, float i, float j, float k, int status, float drehtempo, uint32_t ms) {
  using namespace intern;
  magnetStatus = status;
  if (status >= 2) gelernt = true;
  if (status) zweifel = 0;
  else if (gelernt && drehtempo > 0.3f && (zweifel += 20) > GEDULD) stelleEin(false);   // eine Messung alle 20 ms
  if (!gelernt) return;
  const float a = drehung(r, i, j, k) / GRAD;
  if (!magnetZeit || ms - magnetZeit > 1000) { mx = cosf(a); my = sinf(a); abstand = a * GRAD - roh; }
  const float weg = kurz(a * GRAD - roh - abstand);
  abstand = kurz(abstand + weg * 0.002f);    // in etwa 10 Sekunden
  if (fabsf(weg) > 8) gewandert = ms | 1;
  // Beim Drehen folgt die Nadel sofort, in Ruhe glättet er stärker, damit die Zahl nicht flackert
  const float folgt = fabsf(kurz((a - atan2f(my, mx)) * GRAD)) > 3 ? 0.6f : 0.15f;
  mx += (cosf(a) - mx) * folgt; my += (sinf(a) - my) * folgt;
  magnetZeit = ms | 1;
}
inline float blickMagnet(uint32_t ms) {
  using namespace intern;
  return magnetZeit && (int32_t)(ms - magnetZeit) < 1000 ? rundum(atan2f(my, mx) * GRAD) : -1;
}

template <class D> void zeichne(D& d, float zielGrad, float meter, uint32_t ms) {
  using namespace intern;
  float dt = letzte ? (ms - letzte) / 1000.0f : 0.03f;
  if (dt > 0.05f) dt = 0.05f;
  letzte = ms;
  if (FlitziOben::belegt) { CY = 30; R = 19; }
  d.drawCircle(CX, CY, R);
  if (!weiss()) {                            // zwei Füße: erst einmal losgehen
    bool links = ms / 400 % 2;
    for (int f = 0; f < 2; f++) {
      int x = CX - 7 + f * 14, y = CY + ((f == 0) == links ? -5 : 3);
      d.drawFilledEllipse(x, y, 4, 7);
      d.drawDisc(x, y + 11, 3);
    }
  } else {
    float n = -blick() / GRAD;               // Norden wandert außen mit
    int nx = CX + lroundf(sinf(n) * (R - 5)), ny = CY - lroundf(cosf(n) * (R - 5));
    for (int s = 1; s < 4; s++) {
      float w = n + s * 1.5708f;
      d.drawDisc(CX + lroundf(sinf(w) * (R - 4)), CY - lroundf(cosf(w) * (R - 4)), 1);
    }
    zeigerV += (60 * kurz(kurz(zielGrad - blick()) - zeiger) - 11 * zeigerV) * dt;   // der Pfeil federt weich nach
    zeiger = kurz(zeiger + zeigerV * dt);
    float w = zeiger / GRAD, vx = sinf(w), vy = -cosf(w);
    const int vorn = R - 8;
    auto px = [&](float v, float q) { return (int)lroundf(CX + vx * v - vy * q); };
    auto py = [&](float v, float q) { return (int)lroundf(CY + vy * v + vx * q); };
    d.drawTriangle(px(vorn, 0), py(vorn, 0), px(-11, 10), py(-11, 10), px(-5, 0), py(-5, 0));
    d.drawTriangle(px(vorn, 0), py(vorn, 0), px(-11, -10), py(-11, -10), px(-5, 0), py(-5, 0));
    d.setFont(u8g2_font_5x7_tr);
    d.setDrawColor(0); d.drawBox(nx - 3, ny - 4, 7, 9);
    d.setDrawColor(1); d.drawStr(nx - 2, ny + 4, "N");
  }
  char z[16];
  if (!weiss()) snprintf(z, sizeof z, "Geh los!");
  else if (meter < 1000) snprintf(z, sizeof z, "%d m", (int)lroundf(meter));
  else snprintf(z, sizeof z, "%.1f km", meter / 1000);
  d.setFont(u8g2_font_helvB10_tr);
  d.drawStr(CX - d.getStrWidth(z) / 2, 63, z);
}

}  // namespace FlitziKompass
