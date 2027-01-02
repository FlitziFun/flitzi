// FlitziStartname: zeigt beim Einschalten kurz, welche Software läuft. Flitzis Kopf, darunter der Name und die Version.
//   FlitziStartname::zeichne(oled, millis(), "Flitzi Box OS");
#pragma once
#include "FlitziGesicht.h"
#include "FlitziVersion.h"

namespace FlitziStartname {

template <class D> void zeichne(D& d, uint32_t ms, const char* name) {
  auto mitte = [&d](int y, const char* t) { d.drawUTF8(64 - d.getUTF8Width(t) / 2, y, t); };
  d.setDrawColor(1);
  FlitziGesicht::kopf(d, ms, 64, 21, 0.55f, 0);
  d.setFont(u8g2_font_helvB12_tf); mitte(50, name);
  d.setFont(u8g2_font_5x7_tf);
  mitte(62, FLITZI_BUILD ? "Version " FLITZI_VERSION ", Build " FLITZI_TEXT(FLITZI_BUILD) : "Version " FLITZI_VERSION ", Eigenbau");
}

}  // namespace FlitziStartname
