// FlitziFahrten: das Logbuch auf Flitzi selbst, http://192.168.4.1/logbuch, und die Suche nach einer Fahrt in der Datei
//
//   FlitziFahrten::seiten();                             // in setup(), vor FlitziWeb::start(). Das Box OS macht das in FlitziNetz::start()
//   if (FlitziFahrten::naechsteFahrt(f, von, bis, a, b)) // sie steht zwischen a und b
#pragma once
#include <algorithm>
#include <FlitziWeb.h>
#include "FlitziLogbuch.h"

namespace FlitziFahrten {
// Sucht ab „von“ die nächste Fahrt: Sie beginnt mit einer Zeile „F,“ und endet nach „E,“ oder vor der nächsten Fahrt
// (wenn mittendrin der Strom weg war). Bricht das Lesen ab, gilt nichts als gefunden und „lesefehler“ wird wahr: Der Rest
// der Datei darf dann nicht als eine einzige Fahrt gelten.
inline bool naechsteFahrt(File& f, size_t von, size_t bis, size_t& a, size_t& b, bool* lesefehler = nullptr) {
  uint8_t stueck[256];
  bool anfang = true, drin = false, letzte = false;
  auto kaputt = [&] { if (lesefehler) *lesefehler = true; return false; };
  if (lesefehler) *lesefehler = false;
  if (!f.seek(von)) return kaputt();
  for (size_t p = von; p < bis;) {
    size_t n = f.read(stueck, std::min(sizeof stueck, bis - p));
    if (!n || n > sizeof stueck) return kaputt();
    for (size_t i = 0; i < n; i++, p++) {
      char c = stueck[i];
      if (anfang && c == 'F') {                        // „F,…“ oder „FLITZI-FAHRTEN 1“
        if (drin) { b = p; return true; }
        a = p; drin = true;
      } else if (anfang && c == 'E') letzte = drin;
      else if (drin && p == a + 1 && c != ',') drin = false;   // war nur die Kopfzeile
      anfang = c == '\n';
      if (anfang && letzte) { b = p + 1; return true; }
    }
  }
  b = bis;
  return drin;
}

namespace intern {
inline void datei(const char* art, const uint8_t* d, size_t n, bool gz, bool merken) {
  WebServer& s = FlitziWeb::intern::server;
  if (gz) s.sendHeader("Content-Encoding", "gzip");
  s.sendHeader("Cache-Control", merken ? "public, max-age=31536000, immutable" : "no-cache");   // merken: die Adresse ändert sich mit dem Inhalt
  s.send_P(200, art, (PGM_P)d, n);
}
}  // namespace intern

inline void seiten() {
  WebServer& s = FlitziWeb::intern::server;
  s.on("/logbuch", HTTP_GET, [] { intern::datei("text/html; charset=utf-8", FlitziLogbuch::SEITE, sizeof FlitziLogbuch::SEITE, true, false); });
  s.on("/logbuch/flitzi.wasm", HTTP_GET, [] { intern::datei("application/wasm", FlitziLogbuch::BILD, sizeof FlitziLogbuch::BILD, true, true); });
  s.on("/logbuch/baloo2.woff2", HTTP_GET, [] { intern::datei("font/woff2", FlitziLogbuch::BALOO, sizeof FlitziLogbuch::BALOO, false, true); });
  s.on("/logbuch/nunito.woff2", HTTP_GET, [] { intern::datei("font/woff2", FlitziLogbuch::NUNITO, sizeof FlitziLogbuch::NUNITO, false, true); });
}
}  // namespace FlitziFahrten
