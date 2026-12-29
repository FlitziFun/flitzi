// FlitziWaage – Wasserwaage rechts neben Flitzis Gesicht: Die Blase steigt immer zur höheren Seite
//
//   FlitziWaage::fuehle(x, y, z);              // Beschleunigung mit Schwerkraft
//   FlitziWaage::null();                       // so, wie er jetzt liegt, ist es gerade
//   FlitziWaage::zeichne(oled);
// Bereich: x = 67 … 127, rechts neben dem Gesicht. Nach <U8g2lib.h> einbinden.
#pragma once

#include <math.h>
#include <stdio.h>

namespace FlitziWaage {

namespace intern { static float kx = 0, ky = 0, nx = 0, ny = 0; }   // Kippwinkel in Grad und der Nullpunkt

inline void fuehle(float x, float y, float z) {
  using namespace intern;
  kx += (atan2f(x, z) * 57.29578f - kx) * 0.06f;                    // weich, damit die Blase nicht zittert
  ky += (atan2f(y, z) * 57.29578f - ky) * 0.06f;
}
inline void null() { intern::nx = intern::kx; intern::ny = intern::ky; }
inline float grad() { return hypotf(intern::kx - intern::nx, intern::ky - intern::ny); }

template <class D> void zeichne(D& d) {
  using namespace intern;
  const int CX = 97, CY = 25;
  float x = kx - nx, y = ky - ny, w = hypotf(x, y), weit = w < 12 ? w * 1.4f : 16.8f;   // ab 12 Grad stößt sie an
  d.drawCircle(CX, CY, 24);
  d.drawCircle(CX, CY, 8);
  for (int i = 0; i < 6; i++) { d.drawPixel(CX - 23 + i * 2, CY); d.drawPixel(CX + 23 - i * 2, CY); d.drawPixel(CX, CY - 23 + i * 2); d.drawPixel(CX, CY + 23 - i * 2); }
  int bx = CX + (w > 0 ? lroundf(x / w * weit) : 0), by = CY - (w > 0 ? lroundf(y / w * weit) : 0);
  d.drawDisc(bx, by, 6);
  d.setDrawColor(0); d.drawDisc(bx - 2, by - 2, 1); d.setDrawColor(1);
  char z[16];
  if (w < 1) snprintf(z, sizeof z, "Gerade!"); else snprintf(z, sizeof z, "%d Grad", (int)lroundf(w));
  d.setFont(u8g2_font_helvB10_tr);
  d.drawStr(CX - d.getStrWidth(z) / 2, 63, z);
}

}  // namespace FlitziWaage
