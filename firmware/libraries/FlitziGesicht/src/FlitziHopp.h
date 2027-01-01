// FlitziHopp – das Spiel „Hopp, Flitzi!“: Flitzi läuft von selbst, das Kind hüpft und duckt sich.
// Name, Figur und Musik sind eigene. Das Lied steht wie in FlitziKlavier.h.
//
//   FlitziHopp::an(rekord);                       // Spiel gewählt: So viele Meter waren es bisher höchstens
//   FlitziHopp::zweiKnoepfe(stoppDa);             // Ohne Stoppknopf gibt es nichts zum Ducken
//   FlitziHopp::druecke(ms);                      // Startknopf: los
//   FlitziHopp::knoepfe(startZu, stoppZu, ms);    // in jedem Durchlauf: Ist der Knopf gerade gedrückt?
//   switch (FlitziHopp::weiter(ms)) …             // HUEPFT, DUCKT, BUMM …
//   FlitziHopp::zeichne(oled, ms);
//
// Startknopf kurz: kleiner Hüpfer. Lang: hoch und weit. Stoppknopf: kurz ducken, in der Luft schnell herunter.
// Stoppknopf 3 Sekunden halten hört auf, ohne Stoppknopf der Startknopf. So lange muss man im Spiel nie drücken.
#pragma once

#include "FlitziSpiel.h"

namespace FlitziHopp {
enum Stand : uint8_t { BEREIT, LAEUFT, AUTSCH, VORBEI };
enum Ereignis : uint8_t { NICHTS, LOS, HUEPFT, DUCKT, HUNDERT, REKORD, BUMM, PLATSCH, ZEIGT, AUFGEHOERT };
enum Art : uint8_t { STEIN, PFUETZE, TANNE, FLEDERMAUS, ARTEN };

static const char LAUF[] =
  "[C] G4:2 C5:1 E5:2 C5:1 G4:2 A4:1 C5:1 A4:1 G4:3 -:2 [F] A4:2 C5:1 F5:2 C5:1 A4:2 G4:1 A4:1 C5:1 A4:3 -:2 "
  "[G] B4:2 D5:1 G5:2 D5:1 B4:2 A4:1 B4:1 D5:1 F5:3 -:2 [C] E5:1 -:1 E5:1 D5:1 C5:2 G4:2 C5:2 -:2 G4:1 A4:1 B4:1 -:1 "
  "[Am] C5:2 E5:1 A5:2 E5:1 C5:2 B4:1 C5:1 E5:1 A4:3 -:2 [F] A4:2 C5:1 F5:2 E5:1 D5:2 C5:1 D5:1 F5:1 A5:3 -:2 "
  "[G] G5:1 -:1 F5:1 E5:1 D5:2 B4:2 G4:1 A4:1 B4:1 C5:1 D5:2 -:2 [C] E5:2 G5:2 C6:2 G5:1 E5:1 C5:2 -:6 ";
static const char TAKT[] = "K-h-S-hhK-hKS-h-";
static const int TEMPO = 126;

namespace intern {
static const int BODEN = 54, X = 22, VIELE = 4;                       // Bodenlinie, Flitzis Platz, so viele Hindernisse gibt es zugleich
static const float METER = 12;                                        // Punkte je Meter
static const uint32_t AUFHOEREN = 3000, GEDULD = 150, HUEPFT_MIN = 100, DUCKT_MIN = 250, DUCKT_MAX = 700, STEHT_MIN = 250, SPERRE = 900, PRELLT = 25;
static const float ABSPRUNG = 118, SCHWER = 520, SCHWEBT = 270;       // Punkte je Sekunde. Solange der Knopf gedrückt ist, zieht es ihn schwächer herunter

struct Ding { Art art = STEIN; float x = -99; int breit = 0, form = 0; bool weg = true; };

static Stand lage = BEREIT;
static Ding ding[VIELE];
static float hoch = 0, steigt = 0, weg = 0, naechstes = 0;            // hoch: Füße über dem Boden, weg: gelaufene Punkte
static bool startUnten = false, stoppUnten = false, zwei = true, schwebt = false, istRekord = false, nass = false;
static bool duckt = false, willDucken = false;
static uint32_t startSeit = 0, startWechsel = 0, stoppWechsel = 0, hopsSeit = 0, stoppSeit = 0, will = 0, seit = 0, letzte = 0, ducktSeit = 0, stehtSeit = 0;
static int bestes = 0, hundert = 0;
static uint8_t kennt = 0;                                             // welche Hindernisse schon da waren, je Art ein Bit
static Ereignis offen = NICHTS;
static FlitziSpiel::Zufall zufall;

inline int weit() { return weg / METER; }
inline float tempo() { float m = weit() * 0.12f; return 68 + (m > 52 ? 52 : m); }
inline bool amBoden() { return hoch <= 0 && steigt <= 0; }
inline int unterkante() { return zwei ? 15 : 26; }                    // ohne Stoppknopf fliegt die Fledermaus höher: Dann heißt es stehen bleiben statt hüpfen

inline void stelleAuf() {                                             // das nächste Hindernis kommt rechts ins Bild
  int i = 0;
  while (i < VIELE && !ding[i].weg) i++;
  if (i == VIELE) return;
  const int m = weit(), arten = m < 25 ? 1 : m < 50 ? 2 : m < 80 ? 3 : 4;   // eins nach dem anderen kennenlernen
  Art a = (Art)zufall.bis(arten);
  if (arten > 1 && !(kennt >> (arten - 1) & 1)) a = (Art)(arten - 1);
  const float schwerer = m > 400 ? 1 : m / 400.0f;
  Ding& d = ding[i];
  d.art = a; d.form = zufall.bis(2); d.x = 130; d.weg = false;
  d.breit = a == STEIN ? 14 : a == TANNE ? 11 : a == FLEDERMAUS ? 13 : (int)(tempo() * (0.38f + 0.1f * schwerer));   // die Pfütze wächst mit dem Tempo, sonst wäre sie bald ein Klacks
  naechstes = d.breit + tempo() * (1.55f - 0.5f * schwerer + zufall.bis(80) / 100.0f);
}
inline bool trifft(const Ding& d) {                                   // absichtlich etwas kleiner als das Bild
  const float l = X - 3 - d.x, r = X + 3 - d.x;                       // Flitzis Seiten, vom Hindernis aus
  switch (d.art) {
    case STEIN: return r > 4 && l < d.breit - 4 && hoch < 4;
    case TANNE: return (r > 4 && l < d.breit - 4 && hoch < 10) || (r > 2 && l < d.breit - 2 && hoch < 3);
    case PFUETZE: return hoch <= 0 && X > d.x + 1 && X < d.x + d.breit - 1;
    default: return r > 2 && l < d.breit - 2 && hoch < unterkante() + 6 && hoch + (duckt ? 10 : 20) > unterkante();
  }
}
inline void werte() { istRekord = weit() > bestes; if (istRekord) bestes = weit(); }
inline void sturz(const Ding& d, uint32_t t) {
  nass = d.art == PFUETZE; offen = nass ? PLATSCH : BUMM;
  werte();
  lage = AUTSCH; seit = t;
}
inline void huepf(uint32_t t) { steigt = ABSPRUNG; hoch = 0.01f; schwebt = true; hopsSeit = t; will = 0; duckt = false; offen = HUEPFT; }
inline void ducke(uint32_t t) {                                       // Er steht von selbst wieder auf, sonst käme man geduckt durch den ganzen Wald (Wunsch vom Nutzer)
  if (duckt && t - ducktSeit >= (stoppUnten ? DUCKT_MAX : DUCKT_MIN)) { duckt = false; stehtSeit = t; }
  if (!stoppUnten && t - stoppSeit > DUCKT_MIN) willDucken = false;   // längst losgelassen
  if (willDucken && !duckt && amBoden() && t - stehtSeit >= STEHT_MIN) { duckt = true; willDucken = false; ducktSeit = t; }   // je Druck einmal, und dazwischen steht er kurz
}
inline void lauf(float dt, uint32_t t) {
  const float v = tempo() * dt;
  weg += v; naechstes -= v;
  if (naechstes <= 0) stelleAuf();
  if (!startUnten && t - hopsSeit > HUEPFT_MIN) schwebt = false;        // auch der kürzeste Druck reicht über einen Stein
  ducke(t);
  if (amBoden()) { if (will && t - will < GEDULD) huepf(t); }         // schon kurz vor der Landung gedrückt: zählt trotzdem
  else {
    float zieht = schwebt && steigt > 0 ? SCHWEBT : SCHWER;
    if (zwei && stoppUnten && (int32_t)(stoppSeit - hopsSeit) >= 0) zieht = SCHWER * 3;
    steigt -= zieht * dt; hoch += steigt * dt;
    if (hoch <= 0) { hoch = 0; steigt = 0; }
  }
  for (Ding& d : ding) {
    if (d.weg) continue;
    d.x -= v;
    if (d.x < 100) kennt |= 1 << d.art;
    if (d.x < -d.breit - 2) d.weg = true;
    else if (trifft(d)) { sturz(d, t); return; }
  }
}
inline void los(uint32_t t) {
  zufall.ruehre(t);
  for (Ding& d : ding) d.weg = true;
  hoch = steigt = weg = 0; naechstes = 40; hundert = 0; will = 0; stehtSeit = t - STEHT_MIN; duckt = willDucken = schwebt = istRekord = false; kennt = 0;
  lage = LAEUFT; seit = letzte = t; offen = LOS;
}
}  // namespace intern

inline Stand stand() { return intern::lage; }
inline int meter() { return intern::weit(); }
inline int rekord() { return intern::bestes; }
inline bool neuerRekord() { return intern::istRekord; }
inline bool laeuft() { return intern::lage == LAEUFT || intern::lage == AUTSCH; }   // so lange gehört auch der Stoppknopf dem Spiel
inline void stopp() { intern::lage = BEREIT; }
inline void an(int rekord) { intern::bestes = rekord; intern::lage = BEREIT; }
inline void zweiKnoepfe(bool da) { if (!laeuft()) intern::zwei = da; }

inline void druecke(uint32_t t) {
  if (laeuft()) return;
  intern::los(t);
  intern::startUnten = true; intern::startSeit = intern::startWechsel = t;   // dieser Druck startet, er hüpft nicht auch noch
}
inline void knoepfe(bool startZu, bool stoppZu, uint32_t t) {
  using namespace intern;
  if (startZu != startUnten && t - startWechsel >= PRELLT) {            // zählt sofort, danach darf der Kontakt kurz prellen
    startUnten = startZu; startWechsel = t;
    if (startZu) { startSeit = t; if (lage == LAEUFT) will = t | 1; }
  }
  if (stoppZu != stoppUnten && t - stoppWechsel >= PRELLT) {
    stoppUnten = stoppZu; stoppWechsel = t;
    if (stoppZu) { stoppSeit = t; if (lage == LAEUFT && zwei) { willDucken = true; offen = DUCKT; } }
  }
}

inline Ereignis weiter(uint32_t t) {
  using namespace intern;
  uint32_t ms = t - letzte;
  letzte = t;
  if (ms > 100) ms = 100;
  if (lage == LAEUFT) {
    if (zwei ? stoppUnten && t - stoppSeit > AUFHOEREN : startUnten && t - startSeit > AUFHOEREN) { werte(); lage = BEREIT; return AUFGEHOERT; }
    const int vorher = weit();
    for (; ms && lage == LAEUFT; ms -= ms < 10 ? ms : 10) lauf((ms < 10 ? ms : 10) / 1000.0f, t);   // kleine Schritte: Es spielt sich gleich, auch wenn ein Bild länger braucht
    if (lage == LAEUFT && offen == NICHTS) {
      if (bestes && vorher <= bestes && weit() > bestes) offen = REKORD;
      else if (weit() / 100 > hundert) { hundert++; offen = HUNDERT; }
    }
  } else if (lage == AUTSCH && t - seit > SPERRE) { lage = VORBEI; seit = t; offen = ZEIGT; }   // so lange zählt kein Knopf, sonst ist das Ergebnis gleich weg
  const Ereignis e = offen;
  offen = NICHTS;
  return e;
}

// ---------------------------------------------------------------- Zeichnen
// Flitzi aus seinen echten Teilen: kopf kommt aus FlitziGesicht.h, rumpf und dick aus GesichtKoerper.h
template <class D> void flitzi(D& d, uint32_t t) {
  using namespace intern;
  namespace G = FlitziGesicht::intern;
  const float u = 0.45f;
  const int unten = BODEN - lroundf(hoch) + (lage == AUTSCH && nass ? 3 : 0);   // in der Pfütze steht er bis zu den Knöcheln
  const int mund = lage == AUTSCH ? 2 : !amBoden();
  auto kopf = [&](int cx, int cy, uint32_t zeit) {                    // schwarzer Rand, damit er sich vom Hintergrund abhebt
    d.setDrawColor(0); d.drawBox(cx - 8, cy - 6, 17, 12); d.setDrawColor(1);
    FlitziGesicht::kopf(d, zeit, cx, cy, 0.25f, mund);
  };
  if (duckt) {                                                        // rutscht auf dem Bauch, die Beine flattern hinterher
    const int z = t / 90 % 2;
    G::dick(d, X - 9, unten - 4, X - 14, unten - 5 + z, u); G::dick(d, X - 9, unten - 2, X - 14, unten - 1 - z, u);
    G::rumpf(d, t / 1000.0f, X - 6, unten - 6, u);
    kopf(X + 2, unten - 6, t);
    for (int i = 0; i < 3; i++) d.drawPixel(X - 16 - i * 3 - z, unten - 1 - (i + z) % 3);   // Staub
    return;
  }
  const float schritt = weg / 5.5f;
  for (int seite = -1; seite <= 1; seite += 2) {
    const float ph = schritt + (seite > 0 ? 3.1416f : 0);
    float fx = X - 1 + cosf(ph) * 4.5f, fy = unten - 2 - fmaxf(0, -sinf(ph)) * 3;
    if (!amBoden()) { fx = X + seite * 4; fy = unten - (seite > 0 ? 3 : 2); }                 // in der Luft gestreckt
    const float hx = X + seite * 1.2f, hy = unten - 6;
    G::dick(d, hx, hy, fx, fy, u);
    d.drawBox(lroundf(fx) - 1, lroundf(fy), 4, 2);
  }
  const int wippt = amBoden() ? (int)(fabsf(sinf(schritt)) * 1.9f) : 0;
  const int oben = unten - 11 - wippt;                                // Oberkante vom Rumpf
  G::rumpf(d, t / 1000.0f, X, oben, u);
  for (int seite = -1; seite <= 1; seite += 2) {                      // Arme: pumpen beim Laufen, hoch beim Hüpfen
    const float s = amBoden() ? sinf(schritt + (seite > 0 ? 3.1416f : 0)) * 2 : 0;
    G::linie(d, X + seite * 4, oben + 1, X + seite * 7 + s, amBoden() ? oben + 3 - s : oben - 2);
  }
  kopf(X, oben - 5, t);
}

template <class D> void zeichneDing(D& d, const intern::Ding& g, uint32_t t) {
  using namespace intern;
  const int x = lroundf(g.x);
  auto strich = [&](int a, int y, int breit) { int e = a + breit; if (a < 0) a = 0; if (e > 128) e = 128; if (e > a) d.drawBox(a, y, e - a, 1); };   // das Display kennt nichts links von 0
  auto kasten = [&](int a, int y, int breit, int h) { for (int i = 0; i < h; i++) strich(a, y + i, breit); };
  switch (g.art) {
    case STEIN: {                                                     // zwei Steine, rund und schief, jeder anders. Aussparungen sind Risse und Schatten
      static const uint16_t FORM[2][9] = {{0x01E0, 0x07F0, 0x0CF8, 0x1BFC, 0x1FFC, 0x3FEC, 0x3FDE, 0x3F9E, 0x3FFF},
                                          {0x0000, 0x0000, 0x0F00, 0x1FC0, 0x37E0, 0x2FF6, 0x3FDF, 0x3FBF, 0x3FFF}};
      for (int z = 0; z < 9; z++) for (int i = 0; i < 14; i++) if (FORM[g.form][z] >> (13 - i) & 1) strich(x + i, BODEN - 8 + z, 1);
      break;
    }
    case TANNE:
      for (int i = 0; i < 14; i++) { const int halb = i < 5 ? i * 3 / 4 : i < 10 ? (i - 3) * 3 / 4 : (i - 6) * 3 / 4; strich(x + 5 - halb, BODEN - 17 + i, 2 * halb + 1); }
      kasten(x + 4, BODEN - 3, 3, 4);
      d.setDrawColor(0); strich(x + 5, BODEN - 11, 1); strich(x + 3, BODEN - 6, 1); strich(x + 7, BODEN - 5, 1); d.setDrawColor(1);
      break;
    case PFUETZE:
      d.setDrawColor(0); strich(x, BODEN, g.breit); d.setDrawColor(1);
      for (int i = 0; i < g.breit; i++) {                             // kleine Wellen, der Rand geht nach unten
        const int px = x + i, rand = i < g.breit - 1 - i ? i : g.breit - 1 - i;
        if (px < 0 || px > 127) continue;
        const int welle = (i + t / 120) % 8 < 4;
        d.drawPixel(px, BODEN + (rand < 2 ? rand + 1 : 2 + welle));
        d.drawPixel(px, BODEN + (rand < 4 ? rand + 2 : 6));
      }
      break;
    default: {                                                        // Fledermaus, schlägt mit den Flügeln
      const int y = BODEN - unterkante() - 5, auf = t / 130 % 2;
      kasten(x + 5, y - 1, 3, 5); strich(x + 5, y - 2, 1); strich(x + 7, y - 2, 1);
      for (int i = 0; i < 5; i++) {
        const int h = auf ? y - 1 - i / 2 : y + 1 + i / 2, dick = 3 - i / 2;
        kasten(x + 4 - i, h, 1, dick); kasten(x + 8 + i, h, 1, dick);
      }
      d.setDrawColor(0); strich(x + 5, y, 1); strich(x + 7, y, 1); d.setDrawColor(1);
    }
  }
}

template <class D> void gegend(D& d, uint32_t t) {                    // alle 150 Meter sieht es anders aus: Tag, Nacht, Schnee
  using namespace intern;
  const int wo = weit() / 150 % 3;
  const int w = weg;
  for (int x = 0; x < 128; x += 3) d.drawPixel(x, 41 - lroundf(5 * sinf((x + w / 5) * 0.045f) + 3 * sinf((x + w / 5) * 0.11f)));   // Hügel, weit weg
  if (wo == 0) for (int i = 0; i < 2; i++) {                          // Wolken
    const int x = 150 - (w / 8 + i * 85) % 180, y = 14 + i * 7;
    for (int k = 0; k < 14; k += 2) if (x + k >= 0 && x + k < 128) { d.drawPixel(x + k, y); if (k > 2 && k < 11) d.drawPixel(x + k, y - 3 + (k < 5 || k > 9)); }
  }
  if (wo == 1) {
    for (int i = 0; i < 12; i++) if ((t / 400 + i) % 7) d.drawPixel((i * 47 + 9) % 124 + 2, (i * 29) % 26 + 2);
    d.drawDisc(62, 9, 5); d.setDrawColor(0); d.drawDisc(65, 7, 4); d.setDrawColor(1);
  }
  if (wo == 2) for (int i = 0; i < 16; i++) d.drawPixel((i * 53 + 1280000 - w / 3 - t / 60 % 128 * (i % 2)) % 128, (i * 31 + t / (45 + i % 3 * 12)) % BODEN);
}

template <class D> void boden(D& d) {
  using namespace intern;
  d.drawLine(0, BODEN, 127, BODEN);
  for (int i = 0; i < 9; i++) {                                       // Steinchen
    const int x = 143 - ((int)weg + i * 37) % 146, y = BODEN + 3 + i * 5 % 7;
    if (x >= 0 && x < 126) d.drawBox(x, y, 1 + i % 3, 1);
  }
  if (bestes > 0 && !istRekord) {                                   // am eigenen Rekord steht eine Fahne
    const int x = X + lroundf(bestes * METER - weg);
    if (x >= 0 && x < 128) { d.drawLine(x, BODEN, x, BODEN - 22); for (int i = 0; i < 4; i++) if (x + 8 - i * 2 < 128) { d.drawBox(x, BODEN - 22 + i, 8 - i * 2, 1); d.drawBox(x, BODEN - 16 - i, 8 - i * 2, 1); } }
  }
}

template <class D> void hinweis(D& d) {                               // beim ersten Hindernis jeder Art steht da, was hilft. Wer schon weit war, braucht das nicht
  using namespace intern;
  if (bestes >= 150) return;
  static const int AB[ARTEN] = {0, 25, 50, 80};
  for (const Ding& g : ding) {
    if (g.weg || g.x < X - 4 || weit() > AB[g.art] + 24) continue;
    const char* z = g.art == STEIN ? "hüpfen!" : g.art != FLEDERMAUS ? "lang!" : zwei ? "ducken!" : "nicht hüpfen!";
    d.setFont(u8g2_font_6x12_tf);
    const int breit = d.getUTF8Width(z), x = 66 - breit / 2;
    d.setDrawColor(0); d.drawBox(x - 14, 13, breit + 17, 13); d.setDrawColor(1);
    if (g.art == FLEDERMAUS) { if (zwei) FlitziSpiel::stopp(d, x - 8, 19, 3); } else FlitziSpiel::start(d, x - 8, 19, 4);
    d.drawUTF8(x, 23, z);
    return;
  }
}

template <class D> void zeichne(D& d, uint32_t t) {
  using namespace intern;
  char z[28];
  if (lage == BEREIT || lage == VORBEI) {
    const bool fertig = lage == VORBEI;
    FlitziGesicht::kopf(d, t, 27, 32, 0.85f, fertig && intern::istRekord ? t / 180 % 2 : 0);
    d.setFont(u8g2_font_helvB08_tf);
    FlitziSpiel::mitte(d, 92, 12, !fertig ? "Hopp, Flitzi!" : istRekord ? "Rekord!" : nass ? "Platsch!" : "Bumm!");
    if (fertig) {
      snprintf(z, sizeof z, "%d", weit()); d.setFont(u8g2_font_helvB18_tn);
      const int b = d.getStrWidth(z); d.drawStr(88 - b / 2, 36, z);
      d.setFont(u8g2_font_6x12_tf); d.drawStr(91 + b / 2, 36, "m");
      d.setFont(u8g2_font_6x12_tf); snprintf(z, sizeof z, "Rekord %d m", bestes); FlitziSpiel::mitte(d, 90, 49, z);
    } else {
      d.setFont(u8g2_font_6x12_tf);
      FlitziSpiel::start(d, zwei ? 68 : 62, 25, 4);
      if (zwei) { d.drawUTF8(78, 29, "hüpfen"); FlitziSpiel::stopp(d, 68, 39, 4); d.drawUTF8(78, 43, "ducken"); }
      else { d.setFont(u8g2_font_5x7_tf); d.drawUTF8(71, 28, "kurz: klein"); d.drawUTF8(71, 40, "lang: weit"); }
    }
    d.setDrawColor(0); d.drawBox(0, 52, 128, 12); d.setDrawColor(1);
    d.setFont(u8g2_font_6x12_tf);
    if (t % 1200 < 900) FlitziSpiel::mitte(d, 64, 62, fertig ? "Start: nochmal!" : "Start: los!");
    return;
  }
  gegend(d, t); boden(d);
  for (const Ding& g : ding) if (!g.weg) zeichneDing(d, g, t);
  if (lage == AUTSCH) {
    const int um = t - seit;
    if (nass) for (int i = 0; i < 9; i++) {                           // Tropfen fliegen
      const float s = um / 1000.0f, tx = X + (i - 4) * 26 * s, ty = BODEN - (60 + i * 37 % 40) * s + 170 * s * s;
      if (tx >= 0 && ty >= 0 && ty < BODEN) d.drawBox(tx, ty, 2, 2);
    } else for (int i = 0; i < 3; i++) {                              // Sternchen kreisen um den Kopf
      const int sx = X + lroundf(14 * cosf(um / 160.0f + i * 2.1f)), sy = BODEN - 24 - lroundf(hoch) + lroundf(4 * sinf(um / 160.0f + i * 2.1f));
      d.drawLine(sx - 2, sy, sx + 2, sy); d.drawLine(sx, sy - 2, sx, sy + 2);
    }
  }
  flitzi(d, t);
  snprintf(z, sizeof z, "%d m", weit());
  d.setFont(u8g2_font_6x12_tf);
  const int b = d.getStrWidth(z);
  d.setDrawColor(0); d.drawBox(125 - b, 0, b + 3, 11); d.setDrawColor(1);
  d.drawStr(127 - b, 9, z);
  if (lage == LAEUFT) hinweis(d);
}
}  // namespace FlitziHopp
