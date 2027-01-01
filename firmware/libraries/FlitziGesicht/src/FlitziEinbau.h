// FlitziEinbau: Wie herum sitzt der Bewegungssensor in der Box? Dreht seine Messwerte so, dass rechts wirklich rechts ist.
//
//   FlitziEinbau::viertel = 2;                 // um so viele Vierteldrehungen sitzt er verdreht, 0 bis 3
//   FlitziEinbau::richte(x, y);                // macht FlitziSinne schon mit allen Messwerten
//   FlitziEinbau::starte(ms);                  // herausfinden: Flitzi flach hinlegen, dann einmal zu sich kippen
//   if (FlitziEinbau::fuehle(ax, ay, az, ms))  // true: gerade gefunden, viertel stimmt jetzt und gehört gespeichert
//   FlitziEinbau::schritt()                    // was die Handy-Seite zeigt
// Ab dann gilt überall: x zeigt nach rechts, y nach vorne, also vom Kind weg. Reines C++, läuft auch am Computer.
#pragma once
#include <math.h>
#include <stdint.h>

namespace FlitziEinbau {
enum Schritt : uint8_t { AUS, FLACH, KIPPEN, FERTIG, ZU_LANGE };
enum Neigung : uint8_t { LIEGT, ZU_EUCH, WEG, LINKS, RECHTS };
static int viertel = 0;

namespace intern {
static const uint32_t GEDULD = 60000, RUHIG = 700, FEST = 400;
static constexpr float EBEN = 2.0f, GEKIPPT = 4.4f;            // m/s² zur Seite: etwa 12 und 27 Grad
static Schritt stand = AUS;
static float x = 0, y = 0, z = 0, nx = 0, ny = 0;              // geglättet, und was beim Hinlegen „flach“ war
static uint32_t begonnen = 0, seit = 0;
static int richtung = -1;

inline void neu(Schritt s, uint32_t ms) { stand = s; begonnen = ms; seit = 0; richtung = -1; }
// Bei wie vielen weiteren Vierteldrehungen zeigt (sx, sy) nach +y? Kippt er zum Kind, zeigt y nach oben. -1: schräg dazwischen
inline int fehlt(float sx, float sy) {
  if (fmaxf(fabsf(sx), fabsf(sy)) < 1.8f * fminf(fabsf(sx), fabsf(sy))) return -1;
  return fabsf(sx) > fabsf(sy) ? (sx > 0 ? 3 : 1) : (sy > 0 ? 0 : 2);
}
}  // namespace intern

inline void richte(float& x, float& y) {
  for (int i = 0; i < viertel; i++) { const float alt = x; x = y; y = -alt; }
}
// Dieselbe Drehung für die Lage im Raum (Quaternion), die der Schatz-Kompass braucht
inline void richteLage(float& r, float& i, float& j, float& k) {
  const float w = viertel * 0.7853982f, c = cosf(w), s = sinf(w), r0 = r, i0 = i, j0 = j, k0 = k;
  r = r0 * c - k0 * s; i = i0 * c + j0 * s; j = j0 * c - i0 * s; k = k0 * c + r0 * s;
}

inline Schritt schritt() { return intern::stand; }
inline bool laeuft() { return intern::stand == FLACH || intern::stand == KIPPEN; }
inline void starte(uint32_t ms) { intern::neu(FLACH, ms); }
inline void stopp() { intern::stand = AUS; }

// Bekommt die Werte schon gerichtet. Deshalb kommt die neue Drehung zur alten dazu
inline bool fuehle(float ax, float ay, float az, uint32_t ms) {
  using namespace intern;
  x += (ax - x) * 0.1f; y += (ay - y) * 0.1f; z += (az - z) * 0.1f;
  if (!laeuft()) return false;
  if (ms - begonnen > GEDULD) { neu(ZU_LANGE, ms); return false; }
  if (stand == FLACH) {
    if (hypotf(x, y) > EBEN || z < 8 || fabsf(ax - x) + fabsf(ay - y) > 1) { seit = 0; return false; }
    if (!seit) seit = ms | 1;
    if (ms - seit > RUHIG) { nx = x; ny = y; neu(KIPPEN, ms); }
    return false;
  }
  const float sx = x - nx, sy = y - ny;
  const int f = hypotf(sx, sy) > GEKIPPT ? fehlt(sx, sy) : -1;
  if (f < 0 || f != richtung) { richtung = f; seit = ms; return false; }
  if (ms - seit < FEST) return false;
  viertel = (viertel + f) % 4;
  neu(FERTIG, ms);
  return true;
}

// Für den Selbsttest: Wohin ist er gerade gekippt?
inline Neigung neigung() {
  using namespace intern;
  if (hypotf(x, y) < 3.4f) return LIEGT;
  if (fabsf(x) > fabsf(y)) return x > 0 ? LINKS : RECHTS;
  return y > 0 ? ZU_EUCH : WEG;
}
}  // namespace FlitziEinbau
