// Was in ihm vorgeht: welche Stimmung aus den Messwerten wird, wann die Kamera zurückfährt und wie der Kopf federt.
// Gehört zu FlitziGesicht.h. Dort steht, wie man es benutzt.
#pragma once
#include "GesichtZustand.h"

namespace FlitziGesicht {
namespace intern {

// ---------------------------------------------------------------- Stimmung
static void neueStimmung(Stimmung st, uint32_t ms) {
  if (st == stimmung) return;
  stimmung = st;
  wechsel = ms;
  vs += 2.2f;                 // Kopf ploppt kurz auf
  blinzelBis = ms + 150;      // und blinzelt dabei
}

static void denke(uint32_t ms, float dt) {
  // Flug: fast keine Schwerkraft mehr
  if (g < 3 && fahrzeug != TRAMPOLIN && !(zuFuss() && kmh > losAb())) {     // beim Laufen ist bei jedem Schritt kurz kein Fuß am Boden
    if (!flugSeit) flugSeit = ms;
    flugBis = ms + 350;
  } else if (flugSeit) {
    if (ms - flugSeit > 400 && kmh < 5) schwindelBis = ms + 3500;   // zu Hause fallen gelassen: schwindelig
    flugSeit = 0;
  }
  // schnell drehen macht schwindelig
  if (dreh > 5) drehZeit += dt; else drehZeit = drehZeit > dt ? drehZeit - dt : 0;
  if (drehZeit > 0.6f) { schwindelBis = ms + 3500; drehZeit = 0; }
  // Bremsen: deutlich und eine Weile
  if (laengs < -3) { if (!bremsSeit) bremsSeit = ms; } else if (laengs > -1.5f) bremsSeit = 0;
  // Ruhe: nichts bewegt sich
  bool bewegt = fabsf(quer) + fabsf(laengs) > 1.2f || dreh > 0.8f || echt > 3 || g < 7 || g > 12.5f;
  if (bewegt || !ruhigSeit) ruhigSeit = ms;

  // Ganz still: Es zählt vor allem der Bewegungssensor. Das GPS zappelt drinnen, davon glaubt er nur sicheren Messungen.
  // Redet Flitzi, wackelt die Dose vom Lautsprecher, dann zählt nur die Drehung. Ein einzelner Rums macht nichts.
  if (zeigDauer) { zeigBis = ms + zeigDauer; zeigDauer = 0; }
  if (!hatSensor || ms < zeigBis) ruhigSeit = stillSeit = ms;
  bool still = redet ? dreh < 0.5f : ruck < 0.5f && dreh < 0.25f && fabsf(g - gMittel) < 0.6f;
  if (still && !redet && fabsf(g - 9.8f) < 1.5f) gMittel += (g - gMittel) * klemm(dt, 0, 1);
  unruhe = still ? (unruhe > dt ? unruhe - dt : 0) : (unruhe < 0.5f ? unruhe + dt : unruhe);
  if (echt >= 6 || unruhe > 0.2f || !stillSeit) stillSeit = ms;
  if (!hatSensor || echt >= 6 || unruhe > 0.2f || !liegtSeit) liegtSeit = ms;
  if (ms < zeigBis) { schlaeft = false; neueStimmung(zeigWas, ms); return; }
  if (schlaeft) {
    // Bewegen weckt: hochheben, kippen, schieben oder rütteln, zusammen eine Viertelsekunde. Oder die Fahrt geht los.
    // Beim Schnarchen brummt der Lautsprecher in der Dose mit, dann zählt nur die Drehung.
    bool brummt = redet || (schnarchSeit && ms - schnarchSeit < SCHNARCH_MS + 300);
    if (dreh > 0.5f || (!brummt && ruck > 0.8f)) bewegtZeit += dt;
    else bewegtZeit = bewegtZeit > dt / 2 ? bewegtZeit - dt / 2 : 0;
    if (bewegtZeit < 0.25f && echt < 6 && !geweckt) { neueStimmung(SCHLAEFT, ms); return; }
    schlaeft = geweckt = false; aufwachSeit = ms; aufwachLaut = true;
    ruhigSeit = stillSeit = ms; schwindelBis = flugBis = flugSeit = bremsSeit = 0; drehZeit = 0;
  } else if (ms - stillSeit > schlafDauer) {
    schlaeft = true; bewegtZeit = 0; eingeschlafen = ms; schnarcher = 2; schnarchAb = ms + 2000; schnarchSeit = 0;
    neueStimmung(SCHLAEFT, ms);
    return;
  }
  if (aufwachSeit) {
    if (ms - aufwachSeit < AUFWACH_MS) { neueStimmung(AUFWACHEN, ms); return; }
    aufwachSeit = 0; ruhigSeit = ms;
  }

  Stimmung st = BEREIT;
  if (ms < schwindelBis) st = SCHWINDELIG;
  else if (ms < flugBis) st = SPRUNG;
  else if (ms < jubelBis) st = REKORD;
  else if (bremsSeit && ms - bremsSeit > 120) st = BREMSEN;
  else if (kmh > 25) st = SCHNELL;
  else if (ms - ruhigSeit > 20000 && ms - stillSeit > schlafDauer - 20000) st = MUEDE;   // in der Hand bleibt er munter
  neueStimmung(st, ms);
}

// Setzt Flitzi ans Klavier. Liefert, wie lange das Lied dauert (ms).
static uint32_t ansKlavier(uint32_t ms, const FlitziAmKlavier::Lied& lied) {
  klavierLied = &lied; klavierAb = ms + 500; achtelAlt = -1;      // erst ist die Kamera hinten, dann geht es los
  return 500 + lied.achtel * lied.laenge;
}
// Gibt Flitzi das Saxophon. Liefert, wie lange das Lied dauert (ms).
static uint32_t ansSaxophon(uint32_t ms) {
  saxLied = &FlitziAmSaxophon::LIEDER[zufall() < 0.5f]; saxAb = ms + 500; saxAlt = -1;
  return 500 + saxLied->schritt * saxLied->laenge;
}
// Welches Instrument ist dran? Alle gleich oft
static Szene instrument() {
  if (!kannMusik) return SCHLAGZEUG;
  const float w = zufall();
  return w < 0.333f ? SCHLAGZEUG : w < 0.667f ? KLAVIER : SAXOPHON;
}
static const FlitziAmKlavier::Lied& kinderlied() { return FlitziAmKlavier::LIEDER[(int)(zufall() * 2.99f)]; }

// Regie: wann fährt die Kamera zurück, und was macht Flitzi dann?
static void regie(uint32_t ms, float dt) {
  bool frei = (stimmung == BEREIT || (stimmung == SCHNELL && (szene == NAH || faehrt(szene))))
              && fabsf(quer) < 2.5f && fabsf(laengs) < 2.5f;
  if (stimmung == REKORD) {                       // erst die Sternaugen groß, dann das Solo
    szene = ms - wechsel > 700 ? SCHLAGZEUG : NAH;
    szeneAb = ms + 6000;
  } else if (!frei) {                             // es passiert etwas: zurück ans Gesicht
    szene = NAH;
    if (szeneAb < ms + 3000) szeneAb = ms + 3000;
  } else if (szene != NAH) {
    if (ms > szeneBis) { szene = NAH; szeneAb = ms + 5000 + (uint32_t)(zufall() * (kmh > losAb() ? 4000 : 6000)); }
  } else if (ms > szeneAb) {
    if (sucht && !ersteSzene) szene = zufall() < 0.75f ? KARTE : WINKEN;
    else if (kmh > losAb()) szene = fahrzeug;          // unterwegs: Schlitten, Downhill, Pumptrack, Wandern und so weiter
    else if (ersteSzene) szene = WINKEN;          // Hallo!
    else { float w = zufall(); szene = w < 0.3f ? WINKEN : (w < 0.65f ? TANZEN : instrument()); }
    ersteSzene = false;
    szeneBis = ms + (szene == KLAVIER ? ansKlavier(ms, kinderlied()) + 300 : szene == SAXOPHON ? ansSaxophon(ms) + 300 : 3000 + (uint32_t)(zufall() * 1500));
  }
  if (szene != NAH) pose = szene;                 // beim Heranfahren die Haltung behalten
  if (fahrzeug == TRAMPOLIN && kmh > losAb() && (stimmung == BEREIT || stimmung == MUEDE)) { szene = TRAMPOLIN; szeneBis = ms + 1500; ersteSzene = false; }   // solange gehüpft wird, hüpft er mit
  zoom += ((szene != NAH ? 1 : 0) - zoom) * klemm(dt * 7, 0, 1);
  strecke += dt * (25 + kmh * 1.2f);
  if (strecke > 30000) strecke -= 30000;
}

// Takt am Schlagzeug: Schläge pro Sekunde und Hand
static float takt() { return stimmung == REKORD ? 5.0f : 3.0f; }
// Wie weit ist der Schlag der Hand? 0 = ausgeholt, 1 = trifft. n zählt die Schläge mit.
static float schlag(float t, int seite, int& n) {
  float p = t * takt() + (seite > 0 ? 0.5f : 0);
  n = (int)floorf(p + 0.5f);
  float k = 0.5f + 0.5f * cosf(6.2832f * p);
  return k * k;
}
static float laufTempo() { return klemm(9 + kmh * 0.3f, 9, 17); }

static void bewege(uint32_t ms, float dt) {
  float t = ms / 1000.0f;
  float schnell = klemm(kmh / 40, 0, 1);
  bremsen += (klemm(-laengs / 7, 0, 1) - bremsen) * klemm(dt * 8, 0, 1);
  float anfahren = klemm(laengs / 5, 0, 1);

  // Ziele: Kurve drückt nach außen, Tempo drückt zurück, Bremsen zieht nach vorne
  float zx = klemm(-quer * 1.6f, -11, 11);
  float zs = 1 - 0.26f * schnell - 0.10f * anfahren + 0.30f * bremsen;
  float zy = -7 * schnell - 3 * anfahren + 6 * bremsen + sinf(t * 2.1f) * 1.2f;   // atmen

  switch (stimmung) {
    case SPRUNG: zy -= 6; zs += 0.05f; break;
    case REKORD: zy -= fabsf(sinf(t * 9)) * 5; break;
    case SCHWINDELIG: {
      float rest = (schwindelBis - ms) / 1000.0f;
      if (rest < 0.6f) zx += sinf(t * 55) * 5 * (rest / 0.6f);   // wach schütteln
      else { zx += cosf(t * 7) * 5; zy += sinf(t * 7) * 3; }
      break;
    }
    case MUEDE: zy += 4 + sinf(t * 1.3f) * 1.5f; zs -= 0.04f; break;
    case SCHLAEFT: zy += 7 + sinf(t * 0.9f) * 2; zs -= 0.07f - sinf(t * 0.9f) * 0.02f; break;   // tief und langsam atmen
    case AUFWACHEN: {
      float p = (ms - wechsel) / 1000.0f;
      if (p < 1.8f) zy += 4 - p * 2 + sinf(t * 20) * 0.6f * (p > 0.3f);   // Kopf kommt hoch, wackelt beim Reiben
      else zs += 0.06f * sinf((p - 1.8f) * 6);                          // streckt sich
      break;
    }
    case LACHEN: zy -= fabsf(sinf(t * 14)) * 3; zx += sinf(t * 14) * 2; break;   // schüttelt sich vor Lachen
    case SAUER: zs += 0.10f; zx += sinf(t * 30) * 0.8f; break;                    // kommt nah heran und bebt
    case TRAURIG: zy += 5; zs -= 0.05f; break;
    default: break;
  }
  if (stimmung == BEREIT || stimmung == REKORD) switch (szene) {        // der Kopf macht bei der Szene mit
    case TANZEN: zx += sinf(t * 6) * 4; break;
    case SCHLAGZEUG: if (stimmung == BEREIT) zy += sinf(t * 3.1416f * takt()) * 2.5f; break;
    case SAXOPHON: zx += sinf((ms - saxAb) * 3.1416f / (saxLied->schritt * 4)) * 2; break;
    case KLAVIER: zx += sinf((ms - klavierAb) * 3.1416f / (klavierLied->achtel * 4)) * 3; zy += fabsf(sinf((ms - klavierAb) * 3.1416f / (klavierLied->achtel * 2))) * 2; break;   // wiegt sich im Takt
    case LAUFEN: zy += fabsf(sinf(t * laufTempo())) * 3; break;
    case WINKEN: zx -= 2; break;
    default: break;
  }
  feder(x, vx, zx, 70, 7, dt);
  feder(y, vy, zy, 70, 8, dt);
  feder(s, vs, klemm(zs, 0.65f, 1.3f), 90, 10, dt);
  float antZiel = klemm(-vx * 0.035f, -0.9f, 0.9f);
  if (stimmung == SCHLAEFT) antZiel += 0.7f;                       // Antenne hängt im Schlaf
  feder(ant, vant, antZiel, 80, 4, dt);                            // und schwingt immer nach

  // Blick: in Ruhe umherschauen, in der Kurve hineinschauen, schnell nach vorne
  if (fabsf(quer) > 2) { zielBlickX = klemm(quer * 0.5f, -2.5f, 2.5f); zielBlickY = 0; }
  else if (stimmung == SCHNELL || stimmung == SCHLAEFT || stimmung == AUFWACHEN) { zielBlickX = 0; zielBlickY = stimmung == SCHNELL ? -1.5f : 0; }
  else if (ms > blickAb) {
    zielBlickX = (zufall() - 0.5f) * 5;
    zielBlickY = (zufall() - 0.5f) * 3;
    blickAb = ms + 900 + (uint32_t)(zufall() * 2400);
    if (zufall() < 0.22f) lachBis = ms + 1500;   // ab und zu lacht er mit den Augen
  }
  float k = klemm(dt * 14, 0, 1);
  blickX += (zielBlickX - blickX) * k;
  blickY += (zielBlickY - blickY) * k;

  // Blinzeln, manchmal doppelt
  if (stimmung == SCHLAEFT) blinzelBis = 0;
  else if (stimmung == AUFWACHEN) {   // nach dem Reiben zweimal schnell blinzeln
    float p = (ms - wechsel) / 1000.0f;
    if ((p > 1.95f && p < 2.05f) || (p > 2.2f && p < 2.3f)) blinzelBis = ms + 40;
  } else if (ms > blinzelAb) {
    blinzelBis = ms + 130;
    blinzelAb = ms + (zufall() < 0.2f ? 260 : 1800 + (uint32_t)(zufall() * 3200));
  }
}

}  // namespace intern
}  // namespace FlitziGesicht
