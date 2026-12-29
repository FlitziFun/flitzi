// FlitziNeigung: Wie schräg liegt das Boot?
//
//   FlitziNeigung::Messer lage;
//   lage.fuehle(ax, ay, az);        // jeder Messwert, mit Schwerkraft
//   lage.gerade();                  // so, wie er jetzt liegt, ist gerade. Einmal beim Start
//   lage.grad();                    // so viele Grad liegt er jetzt anders
//
// Er vergleicht nur, wohin die Schwerkraft zieht. Deshalb ist es egal, wie herum er im Boot liegt.
#pragma once
#include <math.h>

namespace FlitziNeigung {
struct Messer {
  float folgt = 0.01f;                              // so schnell folgt er jedem Messwert, 100 kommen pro Sekunde
  void fuehle(float ax, float ay, float az) {       // Wellen und Rucke glätten, beim Segeln etwa eine Sekunde
    if (!da) { x = ax; y = ay; z = az; da = true; return; }
    x += (ax - x) * folgt; y += (ay - y) * folgt; z += (az - z) * folgt;
  }
  void gerade() { gx = x; gy = y; gz = z; }
  int grad() const {
    float a = sqrtf(x * x + y * y + z * z), b = sqrtf(gx * gx + gy * gy + gz * gz);
    if (a < 1 || b < 1) return 0;
    float c = (x * gx + y * gy + z * gz) / (a * b);
    return (int)lroundf(acosf(c > 1 ? 1 : (c < -1 ? -1 : c)) * 57.29578f);
  }
 private:
  bool da = false;
  float x = 0, y = 0, z = 0, gx = 0, gy = 0, gz = 0;
};
}  // namespace FlitziNeigung
