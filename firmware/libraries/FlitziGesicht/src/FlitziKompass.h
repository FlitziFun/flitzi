// FlitziKompass – der Schatz-Kompass rechts neben Flitzis Gesicht: ein Pfeil zum Ziel und die Meter
//
// Ein Magnet-Kompass hilft hier nicht: Lautsprecher und Powerbank lenken ihn ab. Flitzi macht es anders.
// Der Bewegungssensor weiß genau, wie weit sich Flitzi gedreht hat, aber nicht, wo Norden ist. Das GPS weiß
// beim Gehen, in welche Himmelsrichtung es geht. Nach ein paar Schritten geradeaus passt beides zusammen,
// und der Pfeil stimmt auch dann noch, wenn man stehen bleibt und sich umdreht.
//
//   FlitziSinne::start(bno, true);                 // true: der Sensor meldet auch die Drehung
//   FlitziKompass::dreh(r, i, j, k);               // SH2_GAME_ROTATION_VECTOR
//   FlitziKompass::gehe(grad, kmh);                // jede neue GPS-Messung mit gutem Empfang
//   FlitziKompass::zeichne(oled, zielGrad, meter, millis());
// Bereich: x = 67 … 127, rechts neben dem Gesicht. Nach <U8g2lib.h> einbinden.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>

namespace FlitziKompass {

namespace intern {
static const float GRAD = 57.29578f;
static const int CX = 97, CY = 25, R = 24;
static float roh = 0;                        // Drehung vom Sensor, im Uhrzeigersinn, 0 ist irgendwo
static float sx = 0, sy = 0;                 // Mittel aus „Himmelsrichtung minus Drehung“, neue Schritte zählen mehr
static float zeiger = 0, zeigerV = 0;
static uint32_t letzte = 0;
static float kurz(float a) { while (a > 180) a -= 360; while (a < -180) a += 360; return a; }   // immer der kürzere Weg
}  // namespace intern

inline void neu() { intern::sx = intern::sy = 0; }

// Wohin zeigt die Vorderseite (y-Achse des Sensors)? Quaternion in eine Drehung um die Senkrechte umrechnen.
inline void dreh(float r, float i, float j, float k) {
  intern::roh = atan2f(2 * (i * j - r * k), 1 - 2 * (i * i + k * k)) * intern::GRAD;
}

inline void gehe(float grad, float kmh) {
  using namespace intern;
  if (kmh < 2.5f) return;                    // im Stehen rät das GPS die Richtung nur
  float d = (grad - roh) / GRAD;
  sx = sx * 0.8f + cosf(d); sy = sy * 0.8f + sinf(d);
}

// Erst wenn mehrere Schritte dasselbe sagen, ist die Richtung sicher
inline bool weiss() { return intern::sx * intern::sx + intern::sy * intern::sy > 2.2f * 2.2f; }
inline float blick() { return intern::roh + atan2f(intern::sy, intern::sx) * intern::GRAD; }

template <class D> void zeichne(D& d, float zielGrad, float meter, uint32_t ms) {
  using namespace intern;
  float dt = letzte ? (ms - letzte) / 1000.0f : 0.03f;
  if (dt > 0.05f) dt = 0.05f;
  letzte = ms;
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
    auto px = [&](float v, float q) { return (int)lroundf(CX + vx * v - vy * q); };
    auto py = [&](float v, float q) { return (int)lroundf(CY + vy * v + vx * q); };
    d.drawTriangle(px(16, 0), py(16, 0), px(-11, 10), py(-11, 10), px(-5, 0), py(-5, 0));
    d.drawTriangle(px(16, 0), py(16, 0), px(-11, -10), py(-11, -10), px(-5, 0), py(-5, 0));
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
