// Zeichnet die Anzeige des Empfängers am Computer, aufgerufen von bild.sh
#include "../Bild.h"
static void speichere(const char* name) {
  FILE* f = fopen(name, "wb");
  fprintf(f, "P6 %d %d 255\n", Bild::BREITE, Bild::HOEHE);
  for (auto& r : Bild::punkte) for (uint8_t p : r) for (int s = 16; s >= 0; s -= 8) fputc(Bild::RGB[p] >> s & 255, f);
  fclose(f);
}
static void bild(const Senderliste& l, uint32_t ms, const char* name) { Bild::zeichne(l, ms, "8", 1, 0x3C4D); speichere(name); }
int main() {
  Senderliste l;
  bild(l, 1000, "1-leer.ppm");
  l.gehoert(0x3C4D, -52, false, 0, 20000);
  bild(l, 20000, "2-einer.ppm");
  l.gehoert(0x1A2B, -76, true, 3, 20000); l.gehoert(0x99FE, -88, true, 10, 5000);
  Namen::setze(0x3C4D, "Sausewind Müller"); l.heisst(0x3C4D, "Blitz");
  bild(l, 20500, "3-drei.ppm");
  l.sucht(0x3C4D, RUFT, 20000); l.sucht(0x99FE, KEINE_ANTWORT, 20000);
  bild(l, 20500, "3-suche.ppm");
  for (int i = 1; i < 10; i++) if (i != 3) l.gehoert(i, -40 - i * 5, true, i, 20000);
  l.sucht(1, RUFT, 20000); l.sucht(2, FRAGT, 20000); l.sucht(4, SPAETER, 20000); l.sucht(5, GEFUNDEN, 20000); l.sucht(6, KEINE_ANTWORT, 20000);
  bild(l, 20500, "4-klasse.ppm");
  Bild::zeichneCode(0x3C4D); speichere("5-code.ppm");
}
