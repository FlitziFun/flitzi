// FlitziGesicht – Flitzi lebt: sein Gesicht auf dem OLED ist ständig animiert
//
// Flitzis Kopf sitzt auf einem federnden Hals und spürt, was der Schlitten macht:
//
//   Kurve        Kopf wird nach außen gedrückt, der Hals biegt sich, die Augen schauen in die Kurve
//   Bremsen      Kopf kommt nach vorne, ans Display heran (wird größer), Augen > <, Zähne
//   schnell      Kopf wird in den Sitz gedrückt: langer Hals, Kopf weiter weg (kleiner), große Augen
//   Sprung       Kopf schwebt nach oben, Augen ^ ^, Mund offen „Wuiii“
//   Rekord       Sternaugen, Kopf hüpft vor Freude
//   zu Hause fallen lassen oder schnell drehen: Flitzi wird schwindelig (Spiralaugen),
//                 dann schüttelt er sich wieder wach
//   lange ruhig  nach 20 s wird Flitzi müde (Augen halb zu, Zzz), jede Bewegung macht ihn wieder munter
//   ganz still   nach 1 Minute ohne die kleinste Bewegung schläft er fest: Augen zu, Kopf sinkt,
//                Antenne hängt, Rotzblase, ab und zu schnarcht er (siehe schlaflaut). Wird er
//                bewegt, wacht er auf, reibt sich mit beiden Fäusten die Augen, gähnt und blinzelt.
//                Ein einzelner Rums am Tisch weckt ihn nicht
//
// Und immer: Er atmet, blinzelt, schaut sich um, lacht ab und zu mit den Augen, und die Antenne wippt nach.
// Bei jedem Wechsel des Gesichts blinzelt er und der Kopf ploppt kurz auf.
//
// Ab und zu fährt die Kamera zurück, dann sieht man den ganzen Flitzi mit Armen und Füßen:
//
//   winken       beim Einschalten und zwischendurch
//   tanzen       wenn nichts los ist: Füße tippeln, Arme rauf und runter
//   fahren       während der Fahrt (über 5 km/h) sieht man ihn alle paar Sekunden selbst fahren, je nach
//                Aktivität: auf dem Schlitten (RODELN), auf dem Rad bergab (DOWNHILL), über die
//                Wellen vom PUMPTRACK, in der SEIFENKISTE, auf dem EINRAD, auf SKI, beim WANDERN,
//                RENNEN, auf INLINERn, im ABENTEUER, auf dem RCAUTO, beim REITEN, SEGELN, mit SCHNEESCHUHen, beim EISLAUFEN oder auf dem TRAMPOLIN. Einstellen mit aktivitaet(...),
//                Standard ist der Schlitten.
//   schatzkarte  bei der Schatzsuche, einstellen mit aktivitaet(KARTE)
//   laufen       nur auf Wunsch mit spiele(LAUFEN, ...)
//   Schlagzeug   zwischendurch übt er, und bei einem neuen Rekord gibt es ein Solo mit Becken
//
// Kurve, Bremsen, Sprung und alles andere holen die Kamera sofort wieder ans Gesicht.
//
// So benutzt man es (siehe firmware/flitzi/flitzi.ino):
//
//   #include <FlitziGesicht.h>
//   FlitziGesicht::fuehle(ax, ay, az);    // Beschleunigung mit Schwerkraft, m/s² (SH2_ACCELEROMETER)
//   FlitziGesicht::schiebe(lx, ly, lz);   // Beschleunigung ohne Schwerkraft, m/s² (SH2_LINEAR_ACCELERATION)
//   FlitziGesicht::drehe(gx, gy, gz);     // Drehung, rad/s (SH2_GYROSCOPE_CALIBRATED)
//   FlitziGesicht::tempo(kmh);            // vom GPS
//   FlitziGesicht::jubeln(5000);          // neuer Rekord: 5 Sekunden Sternaugen und Schlagzeug-Solo
//   FlitziGesicht::aktivitaet(FlitziGesicht::DOWNHILL);   // womit ist Flitzi unterwegs? RODELN, DOWNHILL, PUMPTRACK, SEIFENKISTE, EINRAD, SKI, WANDERN, RENNEN, INLINER, ABENTEUER, RCAUTO
//   FlitziGesicht::spiele(FlitziGesicht::TANZEN, 4000);   // selbst eine Szene starten (WINKEN, TANZEN, LAUFEN, SCHLAGZEUG, RODELN …)
//   FlitziGesicht::zeige(FlitziGesicht::LACHEN, 2000);    // eine Stimmung selbst zeigen, auch SAUER und TRAURIG
//   int tr = FlitziGesicht::treffer();    // am Schlagzeug: 1 = linke Trommel, 2 = rechte, 3 = Becken, 0 = nichts
//   FlitziGesicht::schlafNach(60000);     // so lange ganz still, bis er einschläft (Standard 1 Minute)
//   int l = FlitziGesicht::schlaflaut();  // im Schlaf: 1 = jetzt schnarchen, 2 = gerade aufgewacht, 0 = nichts
//   FlitziGesicht::zeichne(oled, millis());   // etwa 30-mal pro Sekunde, zwischen clearBuffer() und sendBuffer()
//
// Das Gesicht bleibt links im Bereich x = 0 … 65, rechts ist Platz für Zahlen.
//
// Wie der Sensor in der Kiste liegt, sagt einbau(): welche Achse quer zur
// Fahrtrichtung zeigt und welche nach vorne (1 = x, 2 = y, 3 = z, minus = andersherum).
//   FlitziGesicht::einbau(1, 2);   // Standard: x quer, y nach vorne
// Kippt der Kopf in der Kurve zur falschen Seite: Vorzeichen der Querachse tauschen.
// Wird er beim Anfahren groß statt klein: Vorzeichen der Längsachse tauschen.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#ifndef U8G2_DRAW_LOWER_LEFT   // sonst aus U8g2lib.h
#define U8G2_DRAW_UPPER_RIGHT 0x01
#define U8G2_DRAW_UPPER_LEFT 0x02
#define U8G2_DRAW_LOWER_LEFT 0x04
#define U8G2_DRAW_LOWER_RIGHT 0x08
#endif

namespace FlitziGesicht {

enum Stimmung { BEREIT, SCHNELL, SPRUNG, BREMSEN, REKORD, SCHWINDELIG, MUEDE, SCHLAEFT, AUFWACHEN, LACHEN, SAUER, TRAURIG };
// Was die Kamera zeigt: NAH = nur das Gesicht, sonst der ganze Flitzi
enum Szene { NAH, WINKEN, TANZEN, LAUFEN, SCHLAGZEUG, RODELN, DOWNHILL, PUMPTRACK, SEIFENKISTE, EINRAD, SKI, WANDERN, RENNEN, INLINER, ABENTEUER, RCAUTO, KARTE, REITEN, SEGELN, SCHNEESCHUH, EISLAUFEN, TRAMPOLIN };

namespace intern {
static int achseQuer = 1, achseLaengs = 2;
static float g = 9.8f, quer = 0, laengs = 0, ruck = 0, dreh = 0, kmh = 0;

static Stimmung stimmung = BEREIT;
static uint32_t letzte = 0, wechsel = 0, jubelBis = 0, schwindelBis = 0, flugSeit = 0, flugBis = 0;
static uint32_t bremsSeit = 0, ruhigSeit = 0, blinzelAb = 2200, blinzelBis = 0, blickAb = 1200;
static float drehZeit = 0, bremsen = 0;
// Schlafen, Schnarchen und Aufwachen
static uint32_t schlafDauer = 60000, stillSeit = 0, liegtSeit = 0, aufwachSeit = 0, eingeschlafen = 0, schnarchAb = 0, schnarchSeit = 0;
static float bewegtZeit = 0;               // so lange wird er im Schlaf schon bewegt (Sekunden)
static int schnarcher = 0;                 // so oft noch in dieser Runde
static bool schlaeft = false, geweckt = false, aufwachLaut = false;
static const uint32_t SCHNARCH_MS = 1800, SCHNARCH_ENDE = 1800000;   // ein Schnarcher; nach 30 Minuten ist Ruhe
static const uint32_t AUFWACH_MS = 2600;
static Stimmung zeigWas = BEREIT;          // vom Sketch gewünschte Stimmung, siehe zeige()
static uint32_t zeigBis = 0, zeigDauer = 0;
static float echt = 0;                      // Tempo, auf das man sich verlassen kann, siehe tempo()
static float unruhe = 0, gMittel = 9.8f;    // so lange wird er gerade bewegt (Sekunden); g in Ruhe, jeder Sensor misst etwas anders
static bool redet = false;                 // sein Lautsprecher brummt gerade, siehe spricht()
static bool hatSensor = false;             // ohne Bewegungssensor (Mission 3 bis 5) wird Flitzi nicht müde

// Federn: Kopf (x, y, Größe) und Antenne auf dem Helm
static float x = 0, vx = 0, y = 0, vy = 0, s = 1, vs = 0, ant = 0, vant = 0;
static float blickX = 0, blickY = 0, zielBlickX = 0, zielBlickY = 0;
static uint32_t zufallWert = 20261220;
// Kamera und Szenen
static int frei = 0;                       // so viele Zeilen bleiben unten frei, siehe untenFrei()
static Szene szene = NAH, pose = WINKEN, fahrzeug = RODELN;
static int gangart = 0;        // nur beim Reiten: 0 unbekannt, 1 Schritt, 2 Trab, 3 Galopp
static uint32_t huepfAb = 0;    // nur auf dem Trampolin: wann er zuletzt gelandet ist, siehe huepfer()
static int huepfTakt = 900;
static float strecke = 0;      // so weit ist der Boden schon vorbeigezogen (Pixel)
static int trefferNeu = 0;     // letzter Schlag am Schlagzeug, für den Ton
static float schlagAlt[2] = {0, 0};
static bool faehrt(Szene sz) { return sz == RODELN || sz == DOWNHILL || sz == PUMPTRACK || sz == SEIFENKISTE || (sz >= EINRAD && sz != KARTE); }
static bool sucht = false;   // Schatzsuche: er läuft mit der Schatzkarte
static bool zuFuss() { return fahrzeug == WANDERN || fahrzeug == SCHNEESCHUH || fahrzeug == RENNEN; }
static float losAb() { return fahrzeug == WANDERN || fahrzeug == SCHNEESCHUH || fahrzeug == ABENTEUER ? 2 : (fahrzeug == EINRAD ? 3 : (fahrzeug == RENNEN ? 4 : 5)); }   // ab diesem Tempo sieht man ihn fahren oder gehen
static uint32_t szeneAb = 900, szeneBis = 0, lachBis = 0;
static bool ersteSzene = true;
static float zoom = 0;   // 0 = nah am Gesicht, 1 = ganzer Flitzi

static float zufall() {
  zufallWert = zufallWert * 1103515245u + 12345u;
  return ((zufallWert >> 8) & 0xFFFF) / 65535.0f;
}
static float klemm(float w, float lo, float hi) { return w < lo ? lo : (w > hi ? hi : w); }
static float achse(int a, float ax, float ay, float az) {
  float w = abs(a) == 1 ? ax : (abs(a) == 2 ? ay : az);
  return a < 0 ? -w : w;
}
static void feder(float& p, float& v, float ziel, float k, float d, float dt) {
  v += (k * (ziel - p) - d * v) * dt;
  p += v * dt;
}
static int rund(float w) { return (int)lroundf(w); }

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
    else { float w = zufall(); szene = w < 0.3f ? WINKEN : (w < 0.65f ? TANZEN : SCHLAGZEUG); }
    ersteSzene = false;
    szeneBis = ms + 3000 + (uint32_t)(zufall() * 1500);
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

// ---------------------------------------------------------------- Zeichnen
// Linie, vorher aufs Display zugeschnitten. U8g2 rechnet mit Koordinaten ohne Vorzeichen:
// Ein Punkt links vom Rand (x = -5) würde zu x = 251, und die Linie liefe quer übers ganze Bild.
// Beim Herauszoomen liegen Boden und Räder kurz links außerhalb, darum hier abschneiden.
template <class D> static void linie(D& d, float x0, float y0, float x1, float y1) {
  float t0 = 0, t1 = 1, dx = x1 - x0, dy = y1 - y0;
  const float p[4] = { -dx, dx, -dy, dy }, q[4] = { x0, 127 - x0, y0, 63 - y0 };
  for (int i = 0; i < 4; i++) {
    if (p[i] == 0) { if (q[i] < 0) return; continue; }
    float r = q[i] / p[i];
    if (p[i] < 0) { if (r > t1) return; if (r > t0) t0 = r; }
    else { if (r < t0) return; if (r < t1) t1 = r; }
  }
  d.drawLine(rund(x0 + t0 * dx), rund(y0 + t0 * dy), rund(x0 + t1 * dx), rund(y0 + t1 * dy));
}

template <class D> static void stern(D& d, float cx, float cy, float r, float dreh) {
  float px[10], py[10];
  for (int i = 0; i < 10; i++) {
    float w = dreh - 1.5708f + i * 0.6283f, rr = i % 2 ? r * 0.45f : r;
    px[i] = cx + cosf(w) * rr; py[i] = cy + sinf(w) * rr;
  }
  for (int i = 0; i < 10; i += 2) {   // Zacken
    int a = (i + 9) % 10, b = (i + 1) % 10;
    d.drawTriangle(rund(px[a]), rund(py[a]), rund(px[i]), rund(py[i]), rund(px[b]), rund(py[b]));
  }
  d.drawDisc(rund(cx), rund(cy), rund(r * 0.5f));
}

template <class D> static void spirale(D& d, float cx, float cy, float r, float phase) {
  float ax = cx, ay = cy;
  for (int i = 1; i <= 26; i++) {
    float w = i * 0.42f, rr = r * i / 26.0f;
    float bx = cx + cosf(w + phase) * rr, by = cy + sinf(w + phase) * rr;
    linie(d, ax, ay, bx, by);
    ax = bx; ay = by;
  }
}

template <class D> static void hals(D& d, float kx, float unten, float s, float bx, float by) {
  // vom Rumpf (in der Nahaufnahme unter dem Displayrand) bis unter den Kopf, als Feder mit Ringen
  if (unten >= by - 1) return;
  float breite = 4 * s, my = (by + unten) / 2;
  float lx = bx, ly = by;
  int n = by - unten > 24 ? 12 : (by - unten > 10 ? 6 : 2);
  for (int i = 1; i <= n; i++) {
    float t = i / (float)n, u = 1 - t;
    float px = u * u * bx + 2 * u * t * bx + t * t * kx;   // Kurve: unten gerade, oben zum Kopf
    float py = u * u * by + 2 * u * t * my + t * t * unten;
    linie(d, lx - breite, ly, px - breite, py);
    linie(d, lx + breite, ly, px + breite, py);
    if (i % 2 == 0 || n < 12) linie(d, px - breite, py, px + breite, py);   // Ringe
    lx = px; ly = py;
  }
}

template <class D> static void augenZu(D& d, float cx, float ey, float ex, float s) {
  linie(d, cx - ex - 5 * s, ey, cx - ex + 5 * s, ey);
  linie(d, cx + ex - 5 * s, ey, cx + ex + 5 * s, ey);
}

template <class D> static void schlafAugen(D& d, float cx, float ey, float ex, float s) {
  // zu wie zwei Bögen nach unten
  d.drawCircle(rund(cx - ex), rund(ey - 2 * s), rund(4.5f * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  d.drawCircle(rund(cx + ex), rund(ey - 2 * s), rund(4.5f * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
}

template <class D> static void faust(D& d, float fx, float fy, float ux, float uy, float s) {
  // Faust mit Ärmchen von (ux, uy); schwarzer Rand, damit sie vor dem Gesicht liegt
  float r = 4.2f * s;
  d.setDrawColor(0);
  for (int k = -2; k <= 2; k++) linie(d, ux + k, uy, fx + k, fy);
  d.drawDisc(rund(fx), rund(fy), rund(r + 1.5f));
  d.setDrawColor(1);
  linie(d, ux - 1, uy, fx - 1, fy); linie(d, ux + 1, uy, fx + 1, fy);   // Ärmchen
  d.drawDisc(rund(fx), rund(fy), rund(r));
  d.setDrawColor(0);   // Finger
  for (int k = -1; k <= 1; k++) linie(d, fx + k * r * 0.5f, fy - r * 0.9f, fx + k * r * 0.5f, fy - r * 0.1f);
  d.setDrawColor(1);
}

template <class D> static void laecheln(D& d, float cx, float cy, float s) {
  // flacher Bogen mit kleinen Mundwinkeln, mit Abstand zu den Augen
  float y = cy + 4 * s;
  d.drawEllipse(rund(cx), rund(y), rund(9 * s), rund(5 * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  if (s > 0.8f) {
    linie(d, cx - 9 * s, y, cx - 11 * s, y - 1.5f * s);
    linie(d, cx + 9 * s, y, cx + 11 * s, y - 1.5f * s);
  }
}

template <class D> static void lachAugen(D& d, float cx, float ey, float ex, float s) {
  // zwei Bögen nach oben: Flitzi freut sich
  for (int seite = -1; seite <= 1; seite += 2)
    for (int k = 0; k <= (s > 0.8f ? 1 : 0); k++)
      d.drawCircle(rund(cx + seite * ex), rund(ey + 2 * s) + k, rund(4.5f * s), U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
}

template <class D> static void gesicht(D& d, uint32_t ms, float cx, float cy, float s) {
  float t = ms / 1000.0f;
  float ex = 10 * s, ey = cy - 5 * s, my = cy + 6 * s;
  float bx = blickX * s, by = blickY * s;
  bool zu = ms < blinzelBis;

  switch (stimmung) {
    case BEREIT:
      if (zu) augenZu(d, cx, ey, ex, s);
      else if (ms < lachBis || zoom > 0.5f) lachAugen(d, cx, ey, ex, s);
      else for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex + bx, ay = ey + by;
        d.drawDisc(rund(ax), rund(ay), rund(4 * s));
        if (s > 0.8f) {   // Glanzpunkt
          d.setDrawColor(0);
          d.drawBox(rund(ax - 2 * s), rund(ay - 2 * s), s > 1.1f ? 2 : 1, s > 1.1f ? 2 : 1);
          d.setDrawColor(1);
        }
      }
      laecheln(d, cx, cy, s);
      break;

    case SCHNELL:
      if (zu) augenZu(d, cx, ey, ex, s);
      else for (int seite = -1; seite <= 1; seite += 2) {
        d.drawDisc(rund(cx + seite * ex), rund(ey - 1 * s), rund(5.5f * s));
        d.setDrawColor(0);
        d.drawDisc(rund(cx + seite * ex + bx * 1.2f), rund(ey - 1 * s + by * 1.2f), rund(2.2f * s));
        d.setDrawColor(1);
      }
      d.drawDisc(rund(cx), rund(my - 1 * s), rund(7.5f * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;

    case SPRUNG:
      for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex;
        linie(d, ax - 5 * s, ey + 3 * s, ax, ey - 3 * s);
        linie(d, ax, ey - 3 * s, ax + 5 * s, ey + 3 * s);
      }
      d.drawFilledEllipse(rund(cx), rund(my + 2 * s), rund(5 * s), rund((5.5f + 1.5f * sinf(t * 18)) * s));
      break;

    case BREMSEN: {
      float zit = (zufall() - 0.5f) * 1.2f;   // zittert
      for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex + zit, spitze = ax - seite * 4 * s;
        linie(d, ax + seite * 5 * s, ey - 4 * s, spitze, ey);
        linie(d, spitze, ey, ax + seite * 5 * s, ey + 4 * s);
      }
      float zb = 20 * s, zh = 8 * s, zx0 = cx - zb / 2, zy0 = my - 1 * s;
      d.drawFrame(rund(zx0), rund(zy0), rund(zb), rund(zh));
      for (int i = 1; i < 4; i++) linie(d, zx0 + zb * i / 4, zy0, zx0 + zb * i / 4, zy0 + zh - 1);
      break;
    }

    case REKORD: {
      float r = (5.5f + 1.2f * sinf(t * 8)) * s;
      stern(d, cx - ex, ey, r, t * 2);
      stern(d, cx + ex, ey, r, -t * 2);
      d.drawDisc(rund(cx), rund(my - 1 * s), rund(7.5f * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;
    }

    case SCHWINDELIG: {
      spirale(d, cx - ex, ey, 6 * s, t * 9);
      spirale(d, cx + ex, ey, 6 * s, -t * 9);
      float lx = cx - 9 * s, ly = my + 3 * s;
      for (int i = 1; i <= 12; i++) {   // wackeliger Mund
        float nx = cx - 9 * s + i * 1.5f * s, ny = my + 3 * s + sinf(i * 0.9f + t * 10) * 2 * s;
        linie(d, lx, ly, nx, ny);
        lx = nx; ly = ny;
      }
      break;
    }

    case MUEDE: {
      // halb zu, ab und zu ganz zu
      bool schlaeft = fmodf(t, 7) > 3.5f;
      for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex;
        if (schlaeft || zu) d.drawCircle(rund(ax), rund(ey - 1 * s), rund(4 * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
        else { d.drawDisc(rund(ax), rund(ey), rund(4 * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT); linie(d, ax - 4 * s, ey, ax + 4 * s, ey); }
      }
      d.drawFilledEllipse(rund(cx), rund(my + 2 * s), rund(2.5f * s), rund((2 + fabsf(sinf(t * 1.3f))) * s));
      break;
    }

    case SCHLAEFT: {
      schlafAugen(d, cx, ey, ex, s);
      float atem = 0.5f + 0.5f * sinf(t * 0.9f);
      d.drawEllipse(rund(cx - 1 * s), rund(my + 2 * s), rund(2.5f * s), rund((1.2f + 1.5f * atem) * s));   // Mund leicht offen
      // Rotzblase: wächst mit dem Atem und platzt ab und zu
      float zyklus = fmodf(t / 7.0f, 1);
      if (zyklus < 0.9f) d.drawCircle(rund(cx + 5 * s), rund(my - 1 * s), rund((1 + 4.5f * atem * zyklus / 0.9f) * s));
      else for (int i = 0; i < 4; i++) {
        float w = i * 1.5708f + 0.78f;
        d.drawPixel(rund(cx + 5 * s + cosf(w) * 5 * s), rund(my - 1 * s + sinf(w) * 5 * s));
      }
      break;
    }

    case AUFWACHEN: {
      float p = (ms - wechsel) / 1000.0f;
      bool reiben = p > 0.25f && p < 1.75f;
      if (p < 0.25f) schlafAugen(d, cx, ey, ex, s);
      else if (reiben) {   // Augen zugekniffen
        linie(d, cx - ex - 4 * s, ey - 1 * s, cx - ex + 4 * s, ey + 1 * s);
        linie(d, cx + ex + 4 * s, ey - 1 * s, cx + ex - 4 * s, ey + 1 * s);
      } else if (zu) augenZu(d, cx, ey, ex, s);
      else { d.drawDisc(rund(cx - ex), rund(ey), rund(4 * s)); d.drawDisc(rund(cx + ex), rund(ey), rund(4 * s)); }
      // Mund: erst gähnen, dann lächeln
      if (p < 1.9f) {
        float auf = klemm(sinf(klemm(p / 1.9f, 0, 1) * 3.1416f) * 1.3f, 0, 1);
        d.drawFilledEllipse(rund(cx), rund(my + 2 * s), rund((2.5f + 2 * auf) * s), rund((1.5f + 4 * auf) * s));
      } else laecheln(d, cx, cy, s);
      // Fäuste kommen von unten hoch, reiben im Kreis und gehen wieder runter
      if (p > 0.2f && p < 1.95f) {
        float hoch = klemm((p - 0.2f) / 0.25f, 0, 1) * klemm((1.95f - p) / 0.25f, 0, 1);
        for (int seite = -1; seite <= 1; seite += 2) {
          float w = t * 16 * seite;
          float fx = cx + seite * ex + cosf(w) * 3 * s;
          float fy = ey + 3 * s + sinf(w) * 2.5f * s + (1 - hoch) * 22 * s;
          faust(d, fx, fy, cx + seite * 16 * s, cy + 20 * s, s);
        }
      }
      break;
    }

    case LACHEN:
      lachAugen(d, cx, ey, ex, s);
      d.drawDisc(rund(cx), rund(my - 1 * s), rund((7 + 1.5f * fabsf(sinf(t * 14))) * s), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;

    case SAUER:
    case TRAURIG: {
      bool sauer = stimmung == SAUER;
      for (int seite = -1; seite <= 1; seite += 2) {
        float ax = cx + seite * ex;
        if (zu) linie(d, ax - 4 * s, ey + 1 * s, ax + 4 * s, ey + 1 * s);
        else d.drawDisc(rund(ax), rund(ey + 1 * s), rund(3.5f * s));
        // Augenbrauen: sauer fallen sie zur Mitte ab, traurig steigen sie zur Mitte an
        float innen = sauer ? -3 : -9, aussen = sauer ? -9 : -4;
        for (int k = 0; k <= (s > 0.8f ? 1 : 0); k++)
          linie(d, ax - seite * 5 * s, ey + innen * s + k, ax + seite * 6 * s, ey + aussen * s + k);
      }
      // Mundwinkel nach unten
      d.drawEllipse(rund(cx), rund(my + 6 * s), rund(8 * s), rund(4.5f * s), U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
      if (!sauer) {   // eine Träne läuft herunter
        float p = fmodf(t * 0.7f, 1);
        d.drawDisc(rund(cx + ex + 3 * s), rund(ey + (6 + 10 * p) * s), rund(1.6f * s));
      }
      break;
    }
  }
}

// Helm mit WLAN: Kuppel mit Rippen, Krempe, darüber ein Stab mit zwei Bögen, der nachwippt.
static bool helmGross(float s) { return s > 0.7f; }
static int helmKuppel(float s) { return s > 1.1f ? 8 : rund(7 * s); }
static int helmStab(float s) { return s > 1.1f ? 0 : (helmGross(s) ? 2 : 0); }   // ganz nah am Display bleibt kein Platz für den Stab
static int helmHoehe(float s) { return helmKuppel(s) + helmStab(s) + 5; }   // so weit ragt er über den Kopf hinaus

// kante = Oberkante vom Kopf, hw = halbe Breite vom Kopf
template <class D> static void helm(D& d, float cx, float kante, float hw, float s) {
  bool gross = helmGross(s);
  int mx = rund(cx), breit = rund(hw + 0.5f), dick = gross ? 2 : 1, kuppel = helmKuppel(s), rx = rund(hw - 2.5f * s);
  int ky = rund(kante) + (gross ? 3 : 1);
  // Lücke unter und über der Krempe, damit man Kopf, Krempe und Kuppel unterscheiden kann
  d.setDrawColor(0); d.drawBox(mx - breit, rund(kante), 2 * breit + 1, ky - rund(kante) + dick + 1);
  d.setDrawColor(1); d.drawBox(mx - breit, ky, 2 * breit + 1, dick);
  int ku = ky - (gross ? 2 : 1);            // unterste Zeile der Kuppel
  for (int i = 0; i < kuppel; i++) {
    float h = (i + 0.5f) / kuppel;
    int b = rund(rx * powf(1 - h * h, 0.42f));
    d.drawBox(mx - b, ku - i, 2 * b + 1, 1);
  }
  if (gross) {                              // Rippen
    d.setDrawColor(0);
    for (int seite = -1; seite <= 1; seite++)
      linie(d, mx + seite * rx * 0.62f, ku, mx + seite * rx * 0.46f, ku - kuppel + 2);
    d.setDrawColor(1);
  }
  // Stab und Bögen, oben schwingen sie am weitesten aus
  int w = rund(sinf(ant) * 3), ay = ku - kuppel - helmStab(s);
  d.drawLine(mx, ku - kuppel, mx + w / 2, ay - 1);
  if (gross) {
    d.drawBox(mx + w / 2 - 1, ay - 2, 3, 1);        // kleiner Bogen
    d.drawPixel(mx + w / 2 - 2, ay - 1); d.drawPixel(mx + w / 2 + 2, ay - 1);
  }
  int r = gross ? 3 : 1, by = ay - (gross ? 4 : 3);   // großer Bogen
  d.drawBox(mx + w - r, by, 2 * r + 1, 1);
  for (int k = 1; k <= (gross ? 2 : 1); k++) { d.drawPixel(mx + w - r - k, by + k); d.drawPixel(mx + w + r + k, by + k); }
}

template <class D> static void zzz(D& d, uint32_t ms, float cx, float cy, bool fest = false) {
  // kleine z steigen rechts über dem Kopf auf, im Tiefschlaf mehr und größer
  int n = fest ? 3 : 2;
  for (int i = 0; i < n; i++) {
    float p = fmodf(ms / (fest ? 2400.0f : 1600.0f) + i / (float)n, 1);
    float zx = cx + 20 + p * 6, zy = cy - 24 - p * 12, g = (fest ? 2.5f : 2) + p * (fest ? 3 : 2);
    if (zy - g < 2 || zx + g > 64) continue;
    d.setDrawColor(0);                      // Rand, damit man sie auch vor dem Helm sieht
    d.drawBox(rund(zx - g) - 1, rund(zy - g) - 1, rund(2 * g) + 3, rund(2 * g) + 3);
    d.setDrawColor(1);
    linie(d, zx - g, zy - g, zx + g, zy - g);
    linie(d, zx + g, zy - g, zx - g, zy + g);
    linie(d, zx - g, zy + g, zx + g, zy + g);
  }
}
// ---------------------------------------------------------------- Der ganze Flitzi
template <class D> static void dick(D& d, float x0, float y0, float x1, float y1, float u) {
  // Linie für Arme und Beine, 2 Pixel breit (in der Nähe breiter)
  int n = rund(u * 1.6f);
  if (n < 2) n = 2;
  bool flach = fabsf(x1 - x0) > fabsf(y1 - y0);
  for (int k = 0; k < n; k++) linie(d, x0 + (flach ? 0 : k), y0 + (flach ? k : 0), x1 + (flach ? 0 : k), y1 + (flach ? k : 0));
}

// Rumpf: innen schwarz, mit Herzlicht und Lüftungsschlitzen
template <class D> static void rumpf(D& d, float t, float tx, float ty, float u) {
  int rx = rund(tx - 7 * u), ry = rund(ty), rb = rund(14 * u), rh = rund(11 * u), rr = rund(2 * u);
  d.setDrawColor(0);
  d.drawBox(rx, ry, rb, rh);
  d.setDrawColor(1);
  d.drawRFrame(rx, ry, rb, rh, rr);
  if (fmodf(t, 1.0f) < 0.6f) d.drawDisc(rund(tx - 3 * u), rund(ty + 4 * u), rund(1.6f * u));
  else d.drawCircle(rund(tx - 3 * u), rund(ty + 4 * u), rund(1.6f * u));
  linie(d, tx + 1 * u, ty + 3 * u, tx + 4.5f * u, ty + 3 * u);
  linie(d, tx + 1 * u, ty + 5 * u, tx + 4.5f * u, ty + 5 * u);
  linie(d, tx - 5 * u, ty + 8 * u, tx + 5 * u, ty + 8 * u);
}

// Rumpf, Beine, Füße, Boden und das Schlagzeug. (tx, ty) = Mitte oben am Rumpf, u = Größe (1 = ganz zu sehen)
template <class D> static void koerper(D& d, uint32_t ms, float tx, float ty, float ty0, float u) {
  float t = ms / 1000.0f;
  float gy = ty0 + 24 * u, boden = gy + 3 * u + 1;   // Fußhöhe und Bodenlinie

  // Boden: beim Laufen ziehen Striche nach hinten vorbei
  if (pose == LAUFEN) {
    int ab = (int)(t * 6 * laufTempo()) % 12;
    for (int bx = 64 - ab; bx > -8; bx -= 12) linie(d, bx < 0 ? 0 : bx, boden, bx + 7, boden);
    for (int i = 0; i < 3; i++) {   // Fahrtwind
      float ly = ty - 14 * u + i * 9 * u, lang = (6 + 4 * sinf(t * 13 + i * 2)) * u;
      linie(d, 1, ly, 1 + lang, ly);
    }
  } else if (pose == KARTE) {                               // die Spur am Boden führt zum Kreuz
    linie(d, 1, boden, 64, boden);
    float xx = 78 - fmodf(t * 14, 100);
    if (xx > 3 && xx < 61) for (int k = 0; k < 2; k++) { linie(d, xx - 3 + k, boden - 6, xx + 3 + k, boden - 1); linie(d, xx + 3 + k, boden - 6, xx - 3 + k, boden - 1); }
    for (float bx = xx - 7; bx > 2; bx -= 6) if (bx < 62) d.drawBox(rund(bx), rund(boden) + 2, 3, 1);
  } else linie(d, 3, boden, 62, boden);

  // Schlagzeug: zwei Trommeln und ein Becken, steht fest in der Bildmitte
  if (pose == SCHLAGZEUG) {
    for (int seite = -1; seite <= 1; seite += 2) {
      int n; float k = schlag(t, seite, n);
      bool becken = seite > 0 && n % 4 == 0;
      float ix = 32 + seite * 12 * u, ax = 32 + seite * 27 * u, oben = ty0 + 15 * u, unten = ty0 + 23 * u;
      float li = ix < ax ? ix : ax, re = ix < ax ? ax : ix;
      d.drawFrame(rund(li), rund(oben), rund(re - li) + 1, rund(unten - oben) + 1);
      linie(d, li, oben + 2 * u, re, oben + 2 * u);                           // Spannreifen
      for (int i = 1; i < 4; i++) linie(d, li + (re - li) * i / 4, oben + 2 * u, li + (re - li) * i / 4 + u, unten);   // Schnüre
      linie(d, li + 1, unten, li - 1 * u, boden); linie(d, re - 1, unten, re + 1 * u, boden);   // Beine
      if (k > 0.7f && !becken) {   // Treffer: Funken über dem Fell
        float fx = 32 + seite * 19.5f * u, fy = oben - 2 * u;
        linie(d, fx - 3 * u, fy - 1 * u, fx - 6 * u, fy - 4 * u);
        linie(d, fx, fy - 2 * u, fx, fy - 6 * u);
        linie(d, fx + 3 * u, fy - 1 * u, fx + 6 * u, fy - 4 * u);
      }
    }
    // Becken: scheppert nach jedem vierten Schlag der rechten Hand
    float pr = t * takt() + 0.5f, seit = (pr - floorf(pr / 4) * 4) / takt();
    float kipp = sinf(seit * 28) * expf(-seit * 3.5f) * 0.45f;
    float bx = 32 + 27 * u, by = ty0 + 1 * u;
    linie(d, bx, by, bx, ty0 + 15 * u);
    for (int k = 0; k < 2; k++) linie(d, bx - cosf(kipp) * 6 * u, by - sinf(kipp) * 6 * u + k, bx + cosf(kipp) * 6 * u, by + sinf(kipp) * 6 * u + k);
    d.drawPixel(rund(bx), rund(by) - 1);
    if (seit < 0.12f) for (int i = 0; i < 3; i++) {   // Krach!
      float w = -2.3f + i * 0.75f;
      linie(d, bx + cosf(w) * 8 * u, by + sinf(w) * 5 * u, bx + cosf(w) * 11 * u, by + sinf(w) * 8 * u);
    }
  }

  // Beine und Füße
  for (int seite = -1; seite <= 1; seite += 2) {
    float hx = tx + seite * 4 * u, hy = ty + 11 * u;
    float fx = tx + seite * 5 * u, fy = gy, knie = 0;
    int zeh = seite;                                     // Füße zeigen nach außen
    switch (pose) {
      case TANZEN: {
        float hoch = klemm(sinf(t * 6 + (seite > 0 ? 3.1416f : 0)), 0, 1);
        fy -= hoch * 4 * u; fx += seite * hoch * 2 * u; knie = seite * hoch * 2 * u;
        break;
      }
      case LAUFEN: {
        float ph = t * laufTempo() + (seite > 0 ? 3.1416f : 0);
        float hoch = klemm(-sinf(ph), 0, 1);             // vorne hoch, hinten am Boden
        hx = tx + seite * 1.5f * u;                      // von der Seite: beide Beine aus der Mitte
        fx = tx - 1 * u + cosf(ph) * 6 * u; fy -= hoch * 5 * u; knie = (1 + 3 * hoch) * u;
        zeh = 1;                                         // er läuft nach rechts, zum Tacho hin
        break;
      }
      case KARTE: {
        float ph = t * 5 + (seite > 0 ? 3.1416f : 0), hoch = klemm(-sinf(ph), 0, 1);
        hx = tx + seite * 1.5f * u; fx = tx - 1 * u + cosf(ph) * 4 * u; fy -= hoch * 3 * u; knie = (1 + 2 * hoch) * u;
        zeh = 1;
        break;
      }
      case SCHLAGZEUG:
        if (seite > 0) fy -= klemm(sinf(t * 6.2832f * takt() / 2), 0, 1) * 2 * u;   // der Fuß tippt mit
        break;
      default: break;
    }
    float kx = (hx + fx) / 2 + knie, ky = (hy + fy) / 2;
    dick(d, hx, hy, kx, ky, u);
    dick(d, kx, ky, fx, fy, u);
    int fb = rund(6 * u), fh = rund(3 * u);
    d.drawBox(rund(zeh > 0 ? fx - 1.5f * u : fx - 4.5f * u), rund(fy), fb, fh);
  }

  rumpf(d, t, tx, ty, u);
}

// ---------------------------------------------------------------- Flitzi fährt: Schlitten, Downhill, Pumptrack, Seifenkiste, Einrad, Ski, zu Fuß, Inliner
// Gerechnet wird im ganz herausgezoomten Bild (x 0 … 65, y 0 … 63), die Kamera rückt es zurecht.
struct Kamera {
  float u, yb;
  float X(float x) const { return 32 + (x - 32) * u; }
  float Y(float y) const { return yb + (y - 31) * u; }
};
// Wo steht das Fahrzeug? Hinterer und vorderer Auflagepunkt, Richtung (e) und nach oben (n), Rumpf
struct Lage {
  float rx, ry, fx, fy, ex, ey, nx, ny, tx, ty;
  float X(float a, float b) const { return rx + ex * a + nx * b; }
  float Y(float a, float b) const { return ry + ey * a + ny * b; }
};

// Der Boden zieht von rechts nach links vorbei
static float bodenY(float x) {
  float w = x + strecke;
  switch (pose) {
    case PUMPTRACK: return 58.5f + 3.2f * sinf(w / 8.5f);                               // Wellen
    case DOWNHILL: return 57.5f + (x - 32) * 0.2f + 1.3f * sinf(w / 4) * sinf(w / 11);    // steil und holprig
    case SEIFENKISTE: return 57.5f + (x - 32) * 0.17f;                                 // glatte Straße bergab
    case EINRAD: case RENNEN: case INLINER: case REITEN: case EISLAUFEN: return 59;
    case TRAMPOLIN: return 63;
    case SEGELN: return 56.5f + 1.3f * sinf(w / 6) + 0.6f * sinf(w / 2.7f);                 // kleine Wellen
    case SKI: return 56 + (x - 32) * 0.18f + 0.5f * sinf(w / 7);                        // Piste
    case ABENTEUER: return 58 + 1.8f * sinf(w / 10);                                   // Hügel
    case RCAUTO: return 58.5f + 0.8f * sinf(w / 5) * sinf(w / 13);                     // Hof mit kleinen Hubbeln
    case SCHNEESCHUH: return 58 - (x - 32) * 0.08f + 1.2f * sinf(w / 9);                 // verschneiter Hang
    case WANDERN: return 57.5f - (x - 32) * 0.12f + 0.8f * sinf(w / 7);                 // bergauf
    default: return 57 + (x - 32) * 0.13f + 0.5f * sinf(w / 6);                         // Rodelbahn
  }
}

// So weit sind die Beine beim Gehen, Laufen und Skaten
static float schritt() { return strecke / (pose == WANDERN || pose == SCHNEESCHUH || pose == ABENTEUER ? 6.5f : (pose == RENNEN ? 3.2f : 9)); }

// Trampolin: Wie hoch ist er gerade? Nach der Landung drückt er kurz das Tuch hinunter (unter 0), dann fliegt er (bis 1).
static float hopser() {
  uint32_t seit = letzte - huepfAb;
  if (huepfAb && seit < 3000 && seit > (uint32_t)huepfTakt * 5 / 4) return 0;             // der nächste Sprung bleibt aus: Er steht und wartet
  float p = huepfAb && seit < 3000 ? fminf(1, seit / (float)huepfTakt) : (letzte % 950) / 950.0f;
  if (p < 0.24f) return -0.35f * sinf(p / 0.24f * 3.1416f);
  p = (p - 0.24f) / 0.76f;
  return 4 * p * (1 - p);
}

static Lage lage() {
  Lage l;
  if (pose == TRAMPOLIN) {
    float h = hopser();
    l.rx = 6; l.fx = 58; l.ry = l.fy = 53;
    l.ex = 1; l.ey = 0; l.nx = 0; l.ny = -1; l.tx = 32; l.ty = 36 - h * (h > 0 ? 9 : 11);
    return l;
  }
  if (pose == REITEN) {   // sitzt im Sattel und geht mit dem Pferd auf und ab
    l.rx = 14; l.fx = 46;
    l.ry = l.fy = 40 - (gangart == 1 ? 0.7f * sinf(schritt() * 2) : (gangart == 3 ? 2.5f * sinf(schritt()) : 1.5f * sinf(schritt() * 2)));
    l.ex = 1; l.ey = 0; l.nx = 0; l.ny = -1; l.tx = 25; l.ty = l.ry - 11;
    return l;
  }
  if (pose == SEGELN) {   // sitzt in der Jolle, die Wellen heben sie
    l.rx = 8; l.fx = 58; l.ry = l.fy = 46 + 0.8f * (bodenY(30) - 56.5f);
    l.ex = 1; l.ey = 0; l.nx = 0; l.ny = -1; l.tx = 22; l.ty = l.ry - 10;
    return l;
  }
  if (pose > EINRAD && pose != RCAUTO) {   // steht auf eigenen Füßen
    l.rx = 20; l.fx = 44; l.ry = bodenY(20); l.fy = bodenY(44);
    float dy = l.fy - l.ry, len = sqrtf(576 + dy * dy);
    l.ex = 24 / len; l.ey = dy / len; l.nx = l.ey; l.ny = -l.ex;
    float hoch = pose == SKI ? 23 : (pose == INLINER || pose == EISLAUFEN ? 26.5f : 27);                    // auf Skiern geht er in die Knie
    l.tx = 32 + (pose == INLINER || pose == EISLAUFEN ? 1.5f * sinf(schritt()) : (pose == RENNEN ? 1.5f : 0));
    l.ty = bodenY(32) - hoch - (pose == RENNEN ? 1.8f : 0.8f) * fabsf(sinf(schritt())) * (pose == RENNEN || pose == WANDERN || pose == SCHNEESCHUH || pose == ABENTEUER);
    return l;
  }
  if (pose == EINRAD) {   // Nabe unter dem Sattel, oben wackelt er um sein Gleichgewicht
    float w = letzte / 1000.0f;
    l.rx = l.fx = 32; l.ry = l.fy = bodenY(32) - 8;
    l.ex = 1; l.ey = 0; l.nx = 0; l.ny = -1;
    l.tx = 32 + 2.2f * sinf(w * 2.6f) + 0.8f * sinf(w * 5.9f); l.ty = l.ry - 21;
    return l;
  }
  bool rc = pose == RCAUTO, kiste = pose == SEIFENKISTE || rc, rad = pose != RODELN && !kiste;
  float xr = rad || kiste ? 14 : 12, xf = rad || kiste ? 48 : 44;
  float hoch = rad ? 6.5f : (rc ? 6 : kiste ? 4.5f : 0);   // Radachsen liegen über dem Boden
  l.rx = xr; l.ry = bodenY(xr) - hoch; l.fx = xf; l.fy = bodenY(xf) - hoch;
  float dx = xf - xr, dy = l.fy - l.ry, len = sqrtf(dx * dx + dy * dy);
  l.ex = dx / len; l.ey = dy / len; l.nx = l.ey; l.ny = -l.ex;
  if (rad) {   // steht auf den Pedalen; geht es die Welle hoch, geht er in die Knie
    l.tx = l.X(13, 1) + 1;
    l.ty = l.Y(13, 1) - 21 + (pose == PUMPTRACK ? klemm((l.ry - l.fy) * 0.3f, -2, 3) : 0);
  } else if (rc) {      // sitzt oben auf dem Dach
    l.tx = l.X(13, 8); l.ty = l.Y(13, 8) - 9;
  } else if (kiste) {   // sitzt in der Kiste, nur der Oberkörper schaut heraus
    l.tx = l.X(12, 8); l.ty = l.Y(12, 8) - 8;
  } else {     // sitzt auf dem Schlitten
    l.tx = l.X(10, 7); l.ty = l.Y(10, 7) - 11;
  }
  return l;
}

template <class D> static void fahrt(D& d, uint32_t ms, const Kamera& K, const Lage& l) {
  float t = ms / 1000.0f, u = K.u;
  auto L = [&](float a0, float b0, float a1, float b1) {   // Linie am Fahrzeug
    linie(d, K.X(l.X(a0, b0)), K.Y(l.Y(a0, b0)), K.X(l.X(a1, b1)), K.Y(l.Y(a1, b1)));
  };
  auto B = [&](float x0, float y0, float x1, float y1) { linie(d, K.X(x0), K.Y(y0), K.X(x1), K.Y(y1)); };   // Linie im Bild

  if (pose == TRAMPOLIN) {
    float tx = K.X(l.tx), ty = K.Y(l.ty);
    float h = hopser(), oben = klemm(h, 0, 1), tief = h < 0 ? -h * 14 : 0;                  // tief: So weit hängt das Tuch durch
    B(2, 53, 62, 53); B(2, 54, 5, 54); B(59, 54, 62, 54);                                    // Rahmen
    d.setDrawColor(0); B(10, 53, 54, 53); d.setDrawColor(1);
    for (int k = 0; k < 2; k++) for (int i = 0; i < 8; i++) {                                 // Tuch
      auto y = [&](float x) { float a = (x - 32) / 25; return 53 + tief * (1 - a * a) + k; };
      B(8 + i * 6, y(8 + i * 6), 14 + i * 6, y(14 + i * 6));
    }
    for (int s = -1; s <= 1; s += 2) { B(32 + s * 25, 54, 32 + s * 28, 62); B(32 + s * 28, 62, 32 + s * 22, 62); B(32 + s * 29, 53, 32 + s * 29, 44); }   // Beine, Netzstangen
    for (int s = -1; s <= 1; s += 2) {
      float hx = tx + s * 4 * u, hy = ty + 11 * u, fx = tx + s * (5 + 3 * oben) * u, fy = K.Y(l.ty + 17 - 3 * oben + (h < 0 ? tief * 0.05f : 0));
      if (h <= 0) fy = K.Y(50 + tief);
      float kx = (hx + fx) / 2 + s * (2 + 2 * oben) * u, ky = (hy + fy) / 2;
      dick(d, hx, hy, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.drawBox(rund(fx - (s > 0 ? 1.5f : 3.5f) * u), rund(fy), rund(5 * u), rund(2.5f * u));
    }
    rumpf(d, t, tx, ty, u);
    for (int s = -1; s <= 1; s += 2) {                                                        // oben reißt er die Arme hoch
      float sx = tx + s * 7 * u, sy = ty + 2 * u, ex = tx + s * 12 * u, ey = ty + (4 - 5 * oben) * u, hx = tx + s * (15 + oben) * u, hy = ty + (8 - 17 * oben) * u;
      dick(d, sx, sy, ex, ey, u); dick(d, ex, ey, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    }
    if (oben > 0.75f) for (int s = -1; s <= 1; s += 2) { B(32 + s * 12, 47, 32 + s * 12, 50); B(32 + s * 16, 45, 32 + s * 16, 49); }   // Schwung
    return;
  }

  // Boden
  for (int bx = -9; bx < 72; bx += 3) B(bx, bodenY(bx), bx + 3, bodenY(bx + 3));

  float tx = K.X(l.tx), ty = K.Y(l.ty);
  if (pose == RODELN) {
    // Schnee: Flocken ziehen vorbei, hinter den Kufen stiebt es
    for (int i = 0; i < 6; i++) {
      float fx = 66 - fmodf(strecke * (0.5f + i * 0.07f) + i * 23, 70), fy = fmodf(i * 17 + t * 9, 50);
      d.drawPixel(rund(fx), rund(fy));
    }
    for (int i = 0; i < 5; i++) {
      float p = fmodf(t * 3 + i * 0.2f, 1);
      d.drawPixel(rund(K.X(l.X(-2 - p * 9, 0.5f + p * (2 + i)))), rund(K.Y(l.Y(-2 - p * 9, 0.5f + p * (2 + i)))));
    }
    // Schlitten: Kufen mit Horn, Streben, Sitzbrett
    L(-5, 0, 30, 0); L(30, 0, 34, 2); L(34, 2, 35, 6); L(35, 6, 32, 8);
    L(-2, 7, 32, 7); L(-2, 8, 32, 8);
    L(2, 0, 2, 7); L(24, 0, 24, 7);
    // ein Bein nach vorne, Fuß ans Horn
    float fx = K.X(l.X(28, 9)), fy = K.Y(l.Y(28, 9));
    float kx = tx + 12 * u, ky = ty + 6 * u;
    dick(d, tx + 5 * u, ty + 9 * u, kx, ky, u); dick(d, kx, ky, fx, fy, u);
    d.drawBox(rund(fx - 1 * u), rund(fy - 3 * u), rund(3 * u), rund(4 * u));
    // Schal flattert nach hinten
    float sx = tx - 3 * u, sy = ty - 1.5f * u;
    for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++)
      linie(d, sx - i * 3 * u, sy + k * 2 * u + sinf(t * 14 + i * 1.3f + k) * (i * 0.6f) * u,
               sx - (i + 1) * 3 * u, sy + k * 2 * u + sinf(t * 14 + (i + 1) * 1.3f + k) * ((i + 1) * 0.6f) * u);
    rumpf(d, t, tx, ty, u);
    // Arme: beide Hände an der Leine
    float hx = tx + 11 * u, hy = ty + (3 + sinf(t * 9) * 0.6f) * u;
    dick(d, tx + 6 * u, ty + 2 * u, tx + 9 * u, ty + 5 * u, u);
    dick(d, tx + 9 * u, ty + 5 * u, hx, hy, u);
    linie(d, hx, hy, K.X(l.X(35, 6)), K.Y(l.Y(35, 6)));
    d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    return;
  }

  if (pose == SEIFENKISTE) {
    // Bordstein: Striche ziehen unter der Straße vorbei
    for (float bx = -12 - fmodf(strecke, 12); bx < 66; bx += 12) B(bx, bodenY(bx) + 4, bx + 5, bodenY(bx + 5) + 4);
    // kleine Räder mit Speichen; die Kiste verdeckt sie oben
    float w = strecke / 4.5f;
    for (int i = 0; i < 2; i++) {
      float ax = K.X(i ? l.fx : l.rx), ay = K.Y(i ? l.fy : l.ry), r = 4.5f * u;
      if (ax - r >= 0) d.drawCircle(rund(ax), rund(ay), rund(r));
      else for (int k = 0; k < 16; k++)
        linie(d, ax + cosf(k * 0.3927f) * r, ay + sinf(k * 0.3927f) * r, ax + cosf((k + 1) * 0.3927f) * r, ay + sinf((k + 1) * 0.3927f) * r);
      for (int k = 0; k < 2; k++) {
        float c = cosf(w + k * 1.5708f) * (r - 1), sn = sinf(w + k * 1.5708f) * (r - 1);
        linie(d, ax - c, ay - sn, ax + c, ay + sn);
      }
    }
    // Fähnchen hinten an der Stange
    L(-3, 8, -4, 20);
    for (int k = 0; k < 2; k++) for (int i = 0; i < 3; i++)
      L(-4 - i * 2.5f, 20 - k * 3 + sinf(t * 12 + i * 1.2f) * i * 0.5f, -4 - (i + 1) * 2.5f, 20 - k * 3 + sinf(t * 12 + (i + 1) * 1.2f) * (i + 1) * 0.5f);
    rumpf(d, t, tx, ty, u);
    // Kiste: innen schwarz, damit sie Rumpf und Räder vorne verdeckt
    auto P = [&](float a, float b, int& x, int& y) { x = rund(K.X(l.X(a, b))); y = rund(K.Y(l.Y(a, b))); };
    int x0, y0, x1, y1, x2, y2, x3, y3, x4, y4;
    P(-5, 1, x0, y0); P(-5, 8, x1, y1); P(20, 8, x2, y2); P(38, 3.5f, x3, y3); P(38, 1, x4, y4);
    d.setDrawColor(0);
    d.drawTriangle(x0, y0, x1, y1, x2, y2); d.drawTriangle(x0, y0, x2, y2, x4, y4); d.drawTriangle(x2, y2, x3, y3, x4, y4);
    d.setDrawColor(1);
    L(-5, 1, -5, 8); L(-5, 8, 20, 8); L(20, 8, 38, 3.5f); L(38, 3.5f, 38, 1); L(38, 1, -5, 1);
    float nx = K.X(l.X(8, 4.5f)), ny = K.Y(l.Y(8, 4.5f));          // Startnummer an der Seite
    d.drawCircle(rund(nx), rund(ny), rund(2.2f * u));
    // Lenkrad an der Lenksäule, beide Hände dran
    L(24, 7, 20.5f, 11.5f); L(19, 10, 22, 13);
    float gx = K.X(l.X(20.5f, 11.5f)), gy = K.Y(l.Y(20.5f, 11.5f));
    for (int seite = -1; seite <= 1; seite += 2) {
      float sx = tx + (seite > 0 ? 6 : -1) * u, sy = ty + 3 * u;
      float ex = (sx + gx) / 2, ey = (sy + gy) / 2 + 1.5f * u;
      dick(d, sx, sy, ex, ey, u); dick(d, ex, ey, gx, gy, u);
    }
    d.drawDisc(rund(gx), rund(gy), rund(1.6f * u));
    return;
  }

  if (pose == RCAUTO) {
    for (float bx = -10 - fmodf(strecke, 10); bx < 66; bx += 10) B(bx, 62, bx + 4, 62);   // Hof
    for (int i = 0; i < 4; i++) {   // Steinchen fliegen nach hinten
      float p = fmodf(t * 4 + i * 0.25f, 1);
      d.drawPixel(rund(K.X(l.rx - 6 - p * 9)), rund(K.Y(l.ry + 6 - p * (3 + i * 1.5f))));
    }
    // Antenne hinten, sie federt nach, oben ein Fähnchen
    float wedel = 3 * sinf(t * 9), ax = -6 - 3 - wedel, ay = 30;
    L(-4, 6, -6 - wedel * 0.3f, 18); L(-6 - wedel * 0.3f, 18, ax, ay);
    L(ax, ay, ax - 7, ay - 2 + sinf(t * 13)); L(ax - 7, ay - 2 + sinf(t * 13), ax, ay - 5);
    // Beine baumeln vorne über die Haube
    for (int k = 0; k < 2; k++) {
      float kx = tx + (9 + k * 3) * u, ky = ty + (8 - k) * u, fx = kx + 6 * u, fy = ky + (3 + sinf(t * 8 + k * 3)) * u;
      dick(d, tx + 3 * u, ty + 9 * u, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.drawBox(rund(fx - 1 * u), rund(fy - 2 * u), rund(3 * u), rund(5 * u));
    }
    rumpf(d, t, tx, ty, u);
    // flache Karosserie mit Heckflügel, innen schwarz
    auto P = [&](float a, float b, int& x, int& y) { x = rund(K.X(l.X(a, b))); y = rund(K.Y(l.Y(a, b))); };
    int x0, y0, x1, y1, x2, y2, x3, y3;
    P(-6, 0, x0, y0); P(-6, 8, x1, y1); P(22, 8, x2, y2); P(41, 1, x3, y3);
    d.setDrawColor(0); d.drawTriangle(x0, y0, x1, y1, x2, y2); d.drawTriangle(x0, y0, x2, y2, x3, y3); d.setDrawColor(1);
    L(-6, 0, -6, 8); L(-6, 8, 22, 8); L(22, 8, 41, 1); L(41, 1, -6, 0); L(41, 1, 41, 4);
    L(-10, 12, -1, 12); L(-10, 13, -1, 13); L(-5, 8, -5, 12);
    linie(d, K.X(l.X(4, 4)), K.Y(l.Y(4, 4)), K.X(l.X(20, 4)), K.Y(l.Y(20, 4)));
    // dicke Reifen mit Stollen, sie stehen vor der Karosserie
    float w = strecke / 6;
    for (int i = 0; i < 2; i++) {
      float cx = K.X(i ? l.fx : l.rx), cy = K.Y(i ? l.fy : l.ry), r = 6 * u;
      if (cx - r - 1 < 0) continue;
      d.drawDisc(rund(cx), rund(cy), rund(r));
      d.setDrawColor(0); d.drawDisc(rund(cx), rund(cy), rund(3 * u)); d.setDrawColor(1);
      linie(d, cx - cosf(w) * 3 * u, cy - sinf(w) * 3 * u, cx + cosf(w) * 3 * u, cy + sinf(w) * 3 * u);
      for (int k = 0; k < 6; k++) { float c = cosf(w + k * 1.0472f), sn = sinf(w + k * 1.0472f); linie(d, cx + c * r, cy + sn * r, cx + c * (r + 1.2f * u), cy + sn * (r + 1.2f * u)); }
    }
    // Arme in die Luft, juhu!
    for (int seite = -1; seite <= 1; seite += 2) {
      float wink = 2 * sinf(t * 10 + seite), sx = tx + (seite > 0 ? 6 : -6) * u, ex = tx + seite * 13 * u, ey = ty - 1 * u;
      float hx = tx + seite * (16 + wink * 0.5f) * u, hy = ty - (10 + wink) * u;
      dick(d, sx, ty + 2 * u, ex, ey, u); dick(d, ex, ey, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    }
    return;
  }

  if (pose == REITEN) {
    for (float bx = 70 - fmodf(strecke, 23); bx > -4; bx -= 23) { B(bx, 59, bx - 2, 56); B(bx + 2, 59, bx + 2, 55); B(bx + 4, 59, bx + 6, 56); }   // Gras
    float ph = schritt(), h = l.ry, nick = 1.2f * sinf(ph * 2 + 1);                  // h: Höhe vom Pferderücken
    auto X = [&](float a) { return rund(K.X(a)); };
    auto Y = [&](float b) { return rund(K.Y(b)); };
    // Beine: immer zwei über Kreuz zugleich, wie im Trab
    for (int k = 0; k < 4; k++) {
      bool vorn = k > 1;
      static const float FOLGE[4][4] = {{0, 0.5f, 0.5f, 0}, {0, 0.5f, 0.25f, 0.75f}, {0, 0.5f, 0.5f, 0}, {0, 0.15f, 0.55f, 0.7f}};   // wann jedes Bein dran ist: Schritt vier Takte, Trab zwei, Galopp erst hinten, dann vorn
      float p = ph + 6.2832f * FOLGE[gangart][k], hx = (vorn ? 40 : 14) + (k & 1) * 4;
      float fx = hx + (gangart == 3 ? 8 : 5) * cosf(p), fy = 57.5f - 4 * klemm(-sinf(p), 0, 1), kx = (hx + fx) / 2 + (vorn ? 2 : -1.5f), ky = (h + 9 + fy) / 2;
      dick(d, K.X(hx), K.Y(h + 8), K.X(kx), K.Y(ky), 1.3f * u); dick(d, K.X(kx), K.Y(ky), K.X(fx), K.Y(fy), u);
      d.drawBox(X(fx - 1), Y(fy - 0.5f), rund(3.5f * u), rund(2 * u));
    }
    // Schweif weht nach hinten
    for (int k = 0; k < 3; k++) { float w = sinf(t * 7 + k * 0.5f); B(10, h + 2 + k, 5, h + 2 + k + w); B(5, h + 2 + k + w, 1, h + 8 + k * 1.5f + 2 * w); }
    // Rumpf, Hals und Kopf: ein Schimmel
    d.drawDisc(X(15), Y(h + 5), rund(5.5f * u)); d.drawDisc(X(42), Y(h + 5), rund(5.5f * u));
    d.drawBox(X(15), Y(h), rund(28 * u), rund(10 * u));
    d.drawTriangle(X(36), Y(h + 1), X(48), Y(h + 7), X(57), Y(h - 11 + nick)); d.drawTriangle(X(36), Y(h + 1), X(57), Y(h - 11 + nick), X(49), Y(h - 13 + nick));
    d.drawTriangle(X(49), Y(h - 14 + nick), X(52), Y(h - 5 + nick), X(63), Y(h - 5 + nick)); d.drawTriangle(X(49), Y(h - 14 + nick), X(64), Y(h - 9 + nick), X(63), Y(h - 5 + nick));
    d.drawTriangle(X(49), Y(h - 12 + nick), X(53), Y(h - 13 + nick), X(51), Y(h - 18 + nick));                                                   // Ohr
    for (int k = 0; k < 4; k++) B(47 - k * 3.2f, h - 12 + k * 3.3f + nick, 43 - k * 3.2f, h - 11 + k * 3.3f + sinf(t * 9 + k));                    // Mähne
    d.setDrawColor(0);
    d.drawBox(X(54), Y(h - 10 + nick), rund(1.6f * u), rund(1.6f * u)); d.drawPixel(X(62), Y(h - 7 + nick));                                    // Auge, Nüster
    B(57, h - 11 + nick, 56, h - 5 + nick);                                                                                                  // Halfter
    // Sattel und Bein mit Stiefel heben sich dunkel ab
    B(18, h + 1, 32, h + 1); B(18, h + 2, 32, h + 2);
    float kx = K.X(31), ky = K.Y(h + 4), fx = K.X(28), fy = K.Y(h + 10);
    dick(d, K.X(27), K.Y(h + 1), kx, ky, 2.6f * u); dick(d, kx, ky, fx, fy, 2.6f * u);
    d.drawBox(rund(fx - 2 * u), rund(fy - 1 * u), rund(8 * u), rund(5 * u));
    d.setDrawColor(1);
    d.drawBox(rund(fx - 1 * u), rund(fy), rund(6 * u), rund(3 * u));
    rumpf(d, t, tx, ty, u);
    // beide Hände an den Zügeln
    float gx = K.X(37), gy = K.Y(h - 5 + nick * 0.5f);
    dick(d, tx + 7 * u, ty + 3 * u, tx + 9 * u, ty + 7 * u, u); dick(d, tx + 9 * u, ty + 7 * u, gx, gy, u);
    d.setDrawColor(0); linie(d, gx, gy, K.X(56), K.Y(h - 6 + nick)); d.setDrawColor(1);
    d.drawDisc(rund(gx), rund(gy), rund(1.6f * u));
    return;
  }

  if (pose == SEGELN) {
    float h = l.ry;
    B(43, h, 43, 3); B(44, h, 44, 3);                                                 // Mast
    float bauch = 1.5f * sinf(t * 1.7f);                                              // das Segel zieht
    d.drawTriangle(rund(K.X(46)), rund(K.Y(5)), rund(K.X(46)), rund(K.Y(37)), rund(K.X(62 + bauch * 0.5f)), rund(K.Y(37)));
    d.setDrawColor(0); B(46, 16, 52, 16); B(46, 26, 57, 26); d.setDrawColor(1);
    d.drawTriangle(rund(K.X(43)), rund(K.Y(1)), rund(K.X(43)), rund(K.Y(6)), rund(K.X(36)), rund(K.Y(3 + sinf(t * 8))));   // Wimpel
    rumpf(d, t, tx, ty, u);
    // Rumpf der Jolle, davor die Wellen
    d.setDrawColor(1);
    for (int k = 0; k < rund(11 * u); k++) { float b = k / u; linie(d, K.X(5 + b * 0.35f), K.Y(h) + k, K.X(62 - b * 0.9f), K.Y(h) + k); }
    d.setDrawColor(0); B(8, h + 3, 57, h + 3);
    for (int bx = -3; bx < 72; bx += 2) { float y = bodenY(bx); for (int k = 0; k < 9; k++) linie(d, K.X(bx), K.Y(y) + k, K.X(bx + 2), K.Y(bodenY(bx + 2)) + k); }
    d.setDrawColor(1);
    for (int bx = -3; bx < 72; bx += 3) B(bx, bodenY(bx), bx + 3, bodenY(bx + 3));
    for (float bx = 74 - fmodf(strecke, 19); bx > -8; bx -= 19) B(bx, 61, bx + 6, 61);
    // eine Hand an der Pinne, eine an der Schot
    float px = K.X(7), py = K.Y(h - 4), sx = K.X(38), sy = K.Y(h - 8 + bauch * 0.4f);
    dick(d, tx - 7 * u, ty + 3 * u, tx - 10 * u, ty + 6 * u, u); dick(d, tx - 10 * u, ty + 6 * u, px, py, u);
    linie(d, px, py, K.X(3), K.Y(h + 1)); d.drawDisc(rund(px), rund(py), rund(1.6f * u));
    dick(d, tx + 7 * u, ty + 3 * u, tx + 10 * u, ty + 5 * u, u); dick(d, tx + 10 * u, ty + 5 * u, sx, sy, u);
    linie(d, sx, sy, K.X(46), K.Y(37)); d.drawDisc(rund(sx), rund(sy), rund(1.6f * u));
    return;
  }

  if (pose == EINRAD) {
    // Pflaster: Fugen ziehen vorbei
    for (float bx = -9 - fmodf(strecke, 9); bx < 66; bx += 9) B(bx, 60, bx - 2, 63);
    float ax = K.X(l.rx), ay = K.Y(l.ry), r = 8 * u, w = strecke / 8, sx = tx, sy = ty + 12.5f * u;
    d.drawCircle(rund(ax), rund(ay), rund(r)); d.drawCircle(rund(ax), rund(ay), rund(r) - 1);
    for (int k = 0; k < 2; k++) {
      float c = cosf(w + k * 1.5708f) * (r - 1), sn = sinf(w + k * 1.5708f) * (r - 1);
      linie(d, ax - c, ay - sn, ax + c, ay + sn);
    }
    linie(d, sx, sy, ax, ay); linie(d, sx + 1, sy, ax + 1, ay);                       // Gabel
    for (int k = 0; k < 2; k++) linie(d, sx - 4 * u, sy - k, sx + 5 * u, sy - k);      // Sattel
    // Beine treten: die Füße kreisen mit den Pedalen um die Nabe
    for (int seite = -1; seite <= 1; seite += 2) {
      float ph = w + (seite > 0 ? 0 : 3.1416f);
      float hx = tx + seite * 4 * u, hy = ty + 11 * u;
      float fx = ax + (seite * 3 + cosf(ph) * 4) * u, fy = ay + sinf(ph) * 4 * u;
      float kx = (hx + fx) / 2 + seite * 4 * u, ky = (hy + fy) / 2 - 1 * u;
      dick(d, hx, hy, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.setDrawColor(0); d.drawBox(rund(fx - 3 * u), rund(fy - 1 * u), rund(6 * u), rund(4 * u)); d.setDrawColor(1);
      d.drawBox(rund(fx - 2 * u), rund(fy), rund(5 * u), rund(2 * u));
    }
    rumpf(d, t, tx, ty, u);
    // Arme weit ausgestreckt: kippt er nach rechts, geht der rechte Arm hoch
    float kipp = klemm((l.tx - 32) * 1.6f, -5, 5);
    for (int seite = -1; seite <= 1; seite += 2) {
      float ex = tx + seite * 12 * u, ey = ty + (3 - seite * kipp * 0.4f) * u;
      float hx = tx + seite * 19 * u, hy = ty + (1 - seite * kipp) * u;
      dick(d, tx + seite * 7 * u, ty + 2 * u, ex, ey, u); dick(d, ex, ey, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    }
    return;
  }

  if (pose == SKI) {
    for (int i = 0; i < 6; i++) {   // Schneeflocken
      float fx = 66 - fmodf(strecke * (0.5f + i * 0.07f) + i * 23, 70), fy = fmodf(i * 17 + t * 9, 48);
      d.drawPixel(rund(fx), rund(fy));
    }
    for (int i = 0; i < 6; i++) {   // hinten stiebt es
      float p = fmodf(t * 3 + i * 0.17f, 1);
      d.drawPixel(rund(K.X(l.X(-6 - p * 11, 1 + p * (2 + i)))), rund(K.Y(l.Y(-6 - p * 11, 1 + p * (2 + i)))));
    }
    // zwei Ski, der hintere etwas versetzt, vorne hochgebogen
    L(-5, 0.5f, 29, 0.5f); L(-5, 1.5f, 29, 1.5f); L(29, 1, 33, 4);
    L(0, 4, 32, 4); L(32, 4, 36, 7);
    for (int seite = -1; seite <= 1; seite += 2) {   // gebeugte Knie
      float hx = tx + seite * 3 * u, hy = ty + 11 * u;
      float fx = K.X(l.X(12 + seite * 2, seite > 0 ? 5 : 2.5f)), fy = K.Y(l.Y(12 + seite * 2, seite > 0 ? 5 : 2.5f));
      float kx = (hx + fx) / 2 + 5 * u, ky = (hy + fy) / 2;
      dick(d, hx, hy, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.drawBox(rund(fx - 2 * u), rund(fy - 1 * u), rund(6 * u), rund(2 * u));
    }
    rumpf(d, t, tx, ty, u);
    for (int seite = -1; seite <= 1; seite += 2) {   // Stöcke zeigen nach hinten
      float hx = tx + (seite > 0 ? 13 : -11) * u, hy = ty + (7 + sinf(t * 5 + seite) * 0.8f) * u;
      dick(d, tx + seite * 7 * u, ty + 2 * u, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
      linie(d, hx + 1 * u, hy - 2 * u, hx - 15 * u, hy + 8 * u);
      linie(d, hx - 13 * u, hy + 4.5f * u, hx - 11 * u, hy + 8.5f * u);               // Teller
    }
    return;
  }

  if (pose == WANDERN || pose == RENNEN || pose == INLINER || pose == ABENTEUER || pose == SCHNEESCHUH || pose == EISLAUFEN) {
    float ph = schritt();
    if (pose == SCHNEESCHUH || pose == EISLAUFEN) for (int i = 0; i < 7; i++) {   // es schneit
      float fx = 66 - fmodf(strecke * (0.3f + i * 0.05f) + i * 23, 70), fy = fmodf(i * 17 + t * 7, 52);
      d.drawPixel(rund(fx), rund(fy));
    }
    if (pose == EISLAUFEN) {        // Kratzer im Eis ziehen vorbei, hinter der Kufe spritzt es
      for (float bx = -14 - fmodf(strecke, 28); bx < 66; bx += 28) { B(bx, 62, bx + 9, 61); B(bx + 14, 60.5f, bx + 18, 60.5f); }
      for (int i = 0; i < 4; i++) { float p = fmodf(t * 3 + i * 0.25f, 1); d.drawPixel(rund(K.X(20 - p * 12)), rund(K.Y(58 - p * (2 + i * 2)))); }
    } else if (pose == WANDERN || pose == SCHNEESCHUH) {          // Tannen ziehen vorbei
      float bx = 72 - fmodf(strecke * 0.5f, 84), by = bodenY(bx);
      B(bx, by, bx, by - 3); B(bx - 5, by - 3, bx + 5, by - 3); B(bx - 5, by - 3, bx, by - 13); B(bx + 5, by - 3, bx, by - 13);
    } else if (pose == ABENTEUER) {   // Wegweiser zeigen in alle Richtungen
      float bx = 74 - fmodf(strecke * 0.5f, 88), by = bodenY(bx);
      B(bx, by, bx, by - 17);
      for (int k = 0; k < 2; k++) {
        float r = k ? -1 : 1, y = by - 15 + k * 6;
        B(bx - 5 * r, y, bx + 5 * r, y); B(bx - 5 * r, y + 4, bx + 5 * r, y + 4); B(bx - 5 * r, y, bx - 5 * r, y + 4); B(bx + 5 * r, y, bx + 8 * r, y + 2); B(bx + 5 * r, y + 4, bx + 8 * r, y + 2);
      }
    } else for (float bx = -12 - fmodf(strecke, 12); bx < 66; bx += 12) B(bx, 62, bx + 6, 62);   // Weg
    if (pose != WANDERN && pose != SCHNEESCHUH && pose != ABENTEUER) for (int i = 0; i < 3; i++) {                                 // Fahrtwind
      float ly = ty - 14 * u + i * 9 * u;
      linie(d, 1, ly, 1 + (6 + 4 * sinf(t * 13 + i * 2)) * u, ly);
    }
    for (int seite = -1; seite <= 1; seite += 2) {
      float p = ph + (seite > 0 ? 3.1416f : 0), hx = tx + seite * 1.5f * u, hy = ty + 11 * u, fx, fy, knie;
      if (pose == INLINER || pose == EISLAUFEN) {   // ein Bein rollt, das andere stößt nach hinten ab
        float ab = klemm(sinf(p), 0, 1);
        fx = tx + (seite * 2.5f - 11 * ab) * u; fy = K.Y(55.5f - 4.5f * ab * ab); knie = 3 * u;
      } else {
        float weit = pose == RENNEN ? 7 : pose == SCHNEESCHUH ? 6.5f : 5, hoch = klemm(-sinf(p), 0, 1);
        fx = tx + (cosf(p) * weit - 1) * u;
        fy = K.Y(bodenY(32 + cosf(p) * weit) - (pose == SCHNEESCHUH ? 7 : 3)) - hoch * (pose == RENNEN ? 6 : pose == SCHNEESCHUH ? 5 : 3) * u;
        knie = (1 + 3 * hoch) * u;
      }
      float kx = (hx + fx) / 2 + knie, ky = (hy + fy) / 2;
      dick(d, hx, hy, kx, ky, u); dick(d, kx, ky, fx, fy, u);
      d.drawBox(rund(fx - 1.5f * u), rund(fy), rund(6 * u), rund(pose == INLINER || pose == EISLAUFEN ? 2 * u : 3 * u));
      if (pose == INLINER) for (int k = 0; k < 3; k++) d.drawBox(rund(fx + (k * 2.5f - 1.5f) * u), rund(fy + 2.5f * u), rund(1.4f * u), rund(1.4f * u));   // Rollen
      if (pose == EISLAUFEN) {      // Kufe, vorne hochgebogen
        linie(d, fx - 3 * u, fy + 3.5f * u, fx + 5 * u, fy + 3.5f * u); linie(d, fx + 5 * u, fy + 3.5f * u, fx + 6.5f * u, fy + 2 * u);
        linie(d, fx, fy + 2 * u, fx, fy + 3.5f * u); linie(d, fx + 3 * u, fy + 2 * u, fx + 3 * u, fy + 3.5f * u);
      }
      if (pose == SCHNEESCHUH) {    // großer Schuh unter dem Fuß, hinten hängt er durch
        float hebt = klemm(-sinf(p), 0, 1) * 3 * u, y = fy + 3 * u;
        for (int k = 0; k < 2; k++) linie(d, fx - 7 * u, y + k + hebt, fx + 9 * u, y + k);     // Rahmen, vorne hochgebogen
        for (int k = 0; k < 2; k++) linie(d, fx + 9 * u, y + k, fx + 12 * u, y + k - 2.5f * u);
        linie(d, fx - 7 * u, y - 1 + hebt, fx - 7 * u, y + 2 + hebt);
      }
    }
    if (pose == WANDERN || pose == SCHNEESCHUH) {   // Rucksack mit Schlafrolle
      d.setDrawColor(0); d.drawBox(rund(tx - 14 * u), rund(ty), rund(8 * u), rund(10 * u)); d.setDrawColor(1);
      d.drawRFrame(rund(tx - 14 * u), rund(ty), rund(8 * u), rund(10 * u), rund(2 * u));
      linie(d, tx - 13 * u, ty + 5 * u, tx - 8 * u, ty + 5 * u);
      d.drawDisc(rund(tx - 11 * u), rund(ty - 1.5f * u), rund(2 * u));
    }
    rumpf(d, t, tx, ty, u);
    for (int seite = -1; seite <= 1; seite += 2) {
      float a = cosf(ph + (seite > 0 ? 0 : 3.1416f)), sx = tx + seite * 7 * u, sy = ty + 2 * u, ex, ey, hx, hy;
      if (pose == SCHNEESCHUH) {    // zwei Stöcke mit Teller, einer vorne, einer hinten
        hx = tx + (seite * 12 + 2 * a) * u; hy = ty + (5 - a) * u; ex = (sx + hx) / 2; ey = hy + 1 * u;
        float bx = hx + (a * 2 - 2) * u, by = K.Y(bodenY(32 + seite * 12));
        linie(d, hx + 1 * u, hy - 3 * u, bx, by); linie(d, bx - 2 * u, by - 3 * u, bx + 2 * u, by - 3 * u);
      } else if (pose == WANDERN && seite > 0) {   // Wanderstock, setzt bei jedem zweiten Schritt auf
        hx = tx + (13 + 2 * a) * u; hy = ty + 5 * u; ex = (sx + hx) / 2; ey = hy + 1 * u;
        linie(d, hx + 1 * u, hy - 4 * u, hx + a * 2 * u, K.Y(bodenY(45)));
      } else if (pose == WANDERN) {
        ex = sx - 2 * u; ey = ty + 5 * u; hx = tx - (4 - 2 * a) * u; hy = ty + 7 * u;     // Daumen am Rucksackgurt
      } else if (pose == ABENTEUER && seite > 0) {   // schwenkt seine Fahne
        float s = sinf(t * 3) * 2;
        hx = tx + (13 + s * 0.5f) * u; hy = ty - 1 * u; ex = tx + 11 * u; ey = ty + 4 * u;
        linie(d, hx, hy + 3 * u, hx + s * u, hy - 19 * u);
        for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++)
          linie(d, hx + (s + i * 2.5f) * u, hy - (19 - k * 7) * u + sinf(t * 10 + i * 1.2f) * i * 0.5f * u, hx + (s + (i + 1) * 2.5f) * u, hy - (19 - k * 7) * u + sinf(t * 10 + (i + 1) * 1.2f) * (i + 1) * 0.5f * u);
        linie(d, hx + (s + 10) * u, hy - 19 * u + sinf(t * 10 + 4.8f) * 2 * u, hx + (s + 10) * u, hy - 12 * u + sinf(t * 10 + 4.8f) * 2 * u);
      } else if (pose == INLINER || pose == EISLAUFEN) {
        ex = sx + (seite * 3 + a * 2) * u; ey = ty + 5 * u; hx = ex + (seite * 2 + a * 5) * u; hy = ty + (7 - a * 2) * u;
      } else {                      // angewinkelt, pumpen vor und zurück
        ex = tx + (seite * 9.5f - a) * u; ey = ty + 7 * u; hx = ex + (2.5f + 3 * a) * u; hy = ey - (2 + 2.5f * a) * u;
      }
      dick(d, sx, sy, ex, ey, u); dick(d, ex, ey, hx, hy, u);
      d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
    }
    return;
  }

  // Fahrrad: Räder mit Speichen, Rahmen, Lenker, Sattel
  float w = strecke / 6.5f;
  for (int i = 0; i < 2; i++) {
    float ax = K.X(i ? l.fx : l.rx), ay = K.Y(i ? l.fy : l.ry), r = 6.5f * u;
    if (ax - r >= 0) d.drawCircle(rund(ax), rund(ay), rund(r));
    else for (int k = 0; k < 16; k++)   // Rad schaut links aus dem Bild: als Vieleck, das linie() abschneidet
      linie(d, ax + cosf(k * 0.3927f) * r, ay + sinf(k * 0.3927f) * r, ax + cosf((k + 1) * 0.3927f) * r, ay + sinf((k + 1) * 0.3927f) * r);
    for (int k = 0; k < 2; k++) {
      float c = cosf(w + k * 1.5708f) * (r - 1), sn = sinf(w + k * 1.5708f) * (r - 1);
      linie(d, ax - c, ay - sn, ax + c, ay + sn);
    }
  }
  L(0, 0, 13, 1); L(13, 1, 9, 8); L(9, 8, 26, 8); L(13, 1, 27, 5); L(0, 0, 9, 8);   // Rahmen
  L(26, 8, 34, 0);                                                                  // Gabel
  L(26, 8, 25, 11); L(23, 11, 27, 11);                                              // Vorbau und Lenker
  L(6, 9, 11, 9);                                                                   // Sattel
  L(10, 1, 16, 1);                                                                  // Pedale
  if (pose == DOWNHILL) for (int i = 0; i < 4; i++) {   // Staub und Steinchen hinter dem Hinterrad
    float p = fmodf(t * 4 + i * 0.25f, 1);
    d.drawPixel(rund(K.X(l.rx - 6 - p * 9)), rund(K.Y(l.ry + 6.5f - p * (3 + i * 1.5f))));
  }
  // Beine: steht auf den Pedalen
  for (int seite = -1; seite <= 1; seite += 2) {
    float hx = tx + seite * 3 * u, hy = ty + 11 * u;
    float fx = K.X(l.X(13 + seite * 3, 2)), fy = K.Y(l.Y(13 + seite * 3, 2));
    float kx = (hx + fx) / 2 + 2 * u, ky = (hy + fy) / 2;
    linie(d, hx, hy, kx, ky); linie(d, kx, ky, fx, fy);   // dünn, damit man den Rahmen noch sieht
    d.drawBox(rund(fx - 1.5f * u), rund(fy - 1 * u), rund(4 * u), rund(2 * u));
  }
  rumpf(d, t, tx, ty, u);
  // Arme zum Lenker
  float gx = K.X(l.X(25, 11.5f)), gy = K.Y(l.Y(25, 11.5f));
  for (int seite = -1; seite <= 1; seite += 2) {
    float sx = tx + (seite > 0 ? 6 : -1) * u, sy = ty + 3 * u;
    float ex = (sx + gx) / 2, ey = (sy + gy) / 2 + 2 * u;
    dick(d, sx, sy, ex, ey, u); dick(d, ex, ey, gx, gy, u);
  }
  d.drawDisc(rund(gx), rund(gy), rund(1.6f * u));
}

// Arme und Hände, am Schlagzeug mit Stöcken. Kommt nach dem Kopf, damit die Hände davor liegen.
template <class D> static void arme(D& d, uint32_t ms, float tx, float ty, float u) {
  float t = ms / 1000.0f;
  for (int seite = -1; seite <= 1; seite += 2) {
    float sx = tx + seite * 7 * u, sy = ty + 2 * u;         // Schulter
    float hx = tx + seite * 10 * u, hy = ty + 10 * u;       // Hand: hängt herunter
    float ex = (sx + hx) / 2 + seite * 1 * u, ey = (sy + hy) / 2;   // Ellbogen
    bool stock = false; float sw = 0;
    switch (pose) {
      case WINKEN:
        if (seite > 0) {
          float w = sinf(t * 10) * 0.5f;                   // Unterarm wedelt
          ex = tx + 11 * u; ey = ty + 1 * u;
          hx = ex + sinf(w + 0.25f) * 8 * u; hy = ey - cosf(w + 0.25f) * 8 * u;
        }
        break;
      case TANZEN: {
        float w = sinf(t * 6 + (seite > 0 ? 0 : 3.1416f));
        ex = tx + seite * 11 * u; ey = ty + 3 * u;
        hx = tx + seite * 13 * u; hy = ty + 3 * u - w * 7 * u;
        break;
      }
      case LAUFEN: {
        float ph = t * laufTempo() + (seite > 0 ? 0 : 3.1416f);
        float a = cosf(ph);                                // angewinkelt, pumpen vor und zurück
        ex = tx + seite * 9.5f * u - a * 1 * u; ey = ty + 7 * u;
        hx = ex + (2.5f + 3 * a) * u; hy = ey - (2 + 2.5f * a) * u;
        break;
      }
      case SCHLAGZEUG: {
        int n; float k = schlag(t, seite, n);
        bool becken = seite > 0 && n % 4 == 0;
        float zx = becken ? 15 : 12, zy = becken ? 3 : 9.5f, zw = becken ? -0.26f : 0.61f;   // Hand und Stock beim Treffer
        hx = tx + seite * (13 + (zx - 13) * k) * u; hy = ty + (2.5f + (zy - 2.5f) * k) * u;
        sw = -1.0f + (zw + 1.0f) * k;                      // ausgeholt zeigt der Stock nach oben
        ex = (sx + hx) / 2 + seite * 1.5f * u; ey = (sy + hy) / 2 + 2 * u;
        stock = true;
        break;
      }
      default: break;
    }
    if (pose == KARTE) {                                     // hält die Schatzkarte vor sich, die Arme sind dahinter
      float wipp = sinf(t * 5) * 0.8f;
      if (seite < 0) {
        int mx = rund(tx - 13 * u), my = rund(ty + (1 + wipp) * u), mb = rund(27 * u), mh = rund(15 * u);
        d.setDrawColor(0); d.drawBox(mx - 1, my - 1, mb + 2, mh + 2); d.setDrawColor(1);
        d.drawFrame(mx, my, mb, mh);
        for (int k = 1; k < 3; k++) { linie(d, mx + mb * k / 3, my, mx + mb * k / 3, my + 2); linie(d, mx + mb * k / 3, my + mh - 3, mx + mb * k / 3, my + mh - 1); }   // Falten
        static const uint8_t WEG[][2] = {{4, 11}, {7, 9}, {10, 9}, {13, 7}, {15, 5}};
        for (auto& w : WEG) d.drawBox(mx + rund(w[0] * u), my + rund(w[1] * u), 2, 1);
        linie(d, mx + 18 * u, my + 3 * u, mx + 22 * u, my + 7 * u); linie(d, mx + 22 * u, my + 3 * u, mx + 18 * u, my + 7 * u);
      }
      d.drawDisc(rund(tx + (seite < 0 ? -13 : 14) * u), rund(ty + (8 + wipp) * u), rund(2 * u));
      continue;
    }
    dick(d, sx, sy, ex, ey, u);
    dick(d, ex, ey, hx, hy, u);
    if (stock) {
      float px = hx + seite * cosf(sw) * 9 * u, py = hy + sinf(sw) * 9 * u;
      linie(d, hx, hy, px, py);
      d.drawDisc(rund(px), rund(py), u > 1.4f ? 2 : 1);
    }
    d.drawDisc(rund(hx), rund(hy), rund(1.6f * u));
  }
}

template <class D> static void achteck(D& d, int x0, int y0, int x1, int y1, int c) {
  d.drawLine(x0 + c, y0, x1 - c, y0); d.drawLine(x1 - c, y0, x1, y0 + c);
  d.drawLine(x1, y0 + c, x1, y1 - c); d.drawLine(x1, y1 - c, x1 - c, y1);
  d.drawLine(x1 - c, y1, x0 + c, y1); d.drawLine(x0 + c, y1, x0, y1 - c);
  d.drawLine(x0, y1 - c, x0, y0 + c); d.drawLine(x0, y0 + c, x0 + c, y0);
}
}  // namespace intern

// ---------------------------------------------------------------- Für den Sketch
inline void einbau(int querAchse, int laengsAchse) { intern::achseQuer = querAchse; intern::achseLaengs = laengsAchse; }

inline void fuehle(float ax, float ay, float az) { intern::hatSensor = true; intern::g = sqrtf(ax * ax + ay * ay + az * az); }

inline void schiebe(float lx, float ly, float lz) {
  intern::ruck = sqrtf(lx * lx + ly * ly + lz * lz);
  intern::quer = intern::achse(intern::achseQuer, lx, ly, lz);
  intern::laengs = intern::achse(intern::achseLaengs, lx, ly, lz);
  if (intern::fahrzeug == TRAMPOLIN) intern::quer = intern::laengs = 0;   // jede Landung wackelt, das ist keine Kurve und kein Bremsen
}

// Der Bewegungssensor schweigt: Die letzten Werte gelten nicht mehr, sonst hinge Flitzi zum Beispiel ewig beim Bremsen fest.
inline void ohneSensor() {
  using namespace intern;
  hatSensor = false; g = 9.8f; quer = laengs = ruck = dreh = 0;
  if (schlaeft) geweckt = true;             // Bewegen könnte ihn jetzt nicht wecken
}

inline void drehe(float gx, float gy, float gz) { intern::dreh = sqrtf(gx * gx + gy * gy + gz * gz); }

// Wackelt das GPS, gehört als zweiter Wert dazu, was sicher stimmt (FlitziSinne::sicher): Nur das hält ihn wach.
inline void tempo(float kmh, float sicher = -1) { intern::kmh = kmh; intern::echt = sicher < 0 ? kmh : sicher; }
// true, solange sein Lautsprecher zu hören ist: Das Brummen in der Dose ist keine Bewegung
inline void spricht(bool an) { intern::redet = an; }

inline void jubeln(uint32_t ms) { intern::jubelBis = intern::letzte + ms; }

// Zeigt eine Zeit lang genau diese Stimmung, egal was der Sensor sagt, z. B. zeige(LACHEN, 2000).
inline void zeige(Stimmung st, uint32_t ms) { intern::zeigWas = st; intern::zeigDauer = ms; }

inline Stimmung stimmung() { return intern::stimmung; }

// Was zeigt die Kamera gerade? NAH = nur das Gesicht.
inline Szene szene() { return intern::szene; }

// Womit ist Flitzi unterwegs? RODELN (Standard), DOWNHILL, PUMPTRACK, SEIFENKISTE, EINRAD, SKI, WANDERN, RENNEN, INLINER, ABENTEUER, RCAUTO, REITEN, SEGELN, SCHNEESCHUH, EISLAUFEN oder TRAMPOLIN.
// Das sieht man, wenn die Kamera während der Fahrt zurückfährt.
// Beim Reiten: welche Gangart? 0 unbekannt, 1 Schritt, 2 Trab, 3 Galopp (FlitziGangart.h). Dann läuft das Pferd passend.
inline void gangart(int a) { intern::gangart = a < 0 || a > 3 ? 0 : a; }
// Auf dem Trampolin: wann die letzte Landung war und wie lange ein Sprung dauert (ms). Dann hüpft er im selben Takt.
inline void huepfer(uint32_t ab, int takt) { intern::huepfAb = ab; intern::huepfTakt = takt < 400 ? 400 : takt > 2500 ? 2500 : takt; }
// KARTE ist die Schatzsuche: Dann läuft er im Stand und unterwegs mit der Schatzkarte.
inline void aktivitaet(Szene fahrzeug) { intern::sucht = fahrzeug == KARTE; if (intern::faehrt(fahrzeug)) intern::fahrzeug = fahrzeug; }

// Am Schlagzeug: Hat Flitzi seit dem letzten Aufruf etwas getroffen?
// 0 = nichts, 1 = linke Trommel, 2 = rechte Trommel, 3 = Becken. Damit kann der Sketch den Ton dazu spielen.
inline int treffer() { int tr = intern::trefferNeu; intern::trefferNeu = 0; return tr; }

// Startet selbst eine Szene mit dem ganzen Flitzi, z. B. spiele(TANZEN, 4000).
// Klappt nur, wenn Flitzi gerade BEREIT ist; Kurve, Bremsen usw. brechen sie ab.
inline void spiele(Szene sz, uint32_t ms) {
  intern::szene = sz; intern::szeneBis = intern::letzte + ms; intern::ersteSzene = false;
}

// So lange muss Flitzi ganz still liegen, bis er einschläft (Millisekunden).
inline void schlafNach(uint32_t ms) { intern::schlafDauer = ms; }

// Weckt ihn, zum Beispiel mit dem Startknopf. false: Er war schon wach.
inline bool wecken() { if (!intern::schlaeft) return false; intern::geweckt = true; return true; }

// Nicht einschlafen, solange zum Beispiel ein Spiel läuft: immer wieder aufrufen.
inline void wachbleiben() { intern::stillSeit = intern::letzte; if (intern::schlaeft) intern::geweckt = true; }

// So lange hat ihn niemand bewegt (Millisekunden), auch wenn er dabei redet oder Gesichter zieht.
inline uint32_t liegtStill() { return intern::letzte - intern::liegtSeit; }

// So lange schläft er schon (Millisekunden), 0 = wach.
inline uint32_t schlaeftSeit() { return intern::schlaeft ? intern::letzte - intern::eingeschlafen + 1 : 0; }

// Nach zeichne() aufrufen: 1 = jetzt schnarchen, 2 = gerade aufgewacht, 0 = nichts. Jeden Laut meldet er einmal.
// Er schnarcht zweimal, dann ist 30 bis 90 Sekunden Pause. Nach einer halben Stunde schläft er ganz leise weiter.
inline int schlaflaut() {
  using namespace intern;
  if (aufwachLaut) { aufwachLaut = false; return 2; }
  if (!schlaeft || letzte - eingeschlafen > SCHNARCH_ENDE || (int32_t)(letzte - schnarchAb) < 0) return 0;
  schnarchSeit = letzte;
  if (--schnarcher > 0) schnarchAb = letzte + 5500;
  else { schnarcher = 2; schnarchAb = letzte + 30000 + (uint32_t)(zufall() * 60000); }
  return 1;
}

// Zeichnet Flitzi links aufs Display. Etwa 30-mal pro Sekunde aufrufen.
template <class D> void zeichne(D& d, uint32_t ms) {
  using namespace intern;
  float dt = letzte ? klemm((ms - letzte) / 1000.0f, 0, 0.05f) : 0.03f;
  letzte = ms;
  denke(ms, dt);
  regie(ms, dt);
  bewege(ms, dt);

  // Kamera: nah ist der Kopf groß und der Rumpf unter dem Displayrand,
  // herausgezoomt ist der Kopf halb so groß und der ganze Flitzi im Bild
  float z = zoom, t = ms / 1000.0f;
  float eng = 1 - frei / 64.0f;             // steht unten etwas, wird der ganze Flitzi samt Fahrzeug so viel kleiner
  Kamera K = {(2 - z) * (1 - (1 - eng) * z), 66 - (66 - 31 * eng) * z};
  float u = K.u;
  bool unterwegs = faehrt(pose);
  Lage l = {};
  float txZ = 32, tyZ = 31;                 // Rumpf im herausgezoomten Bild: Mitte oben
  if (unterwegs) { l = lage(); txZ = l.tx; tyZ = l.ty; }

  float nah = s * (frei ? 0.82f : 1);       // steht unten etwas, rückt das nahe Gesicht darüber zusammen
  float sk = nah * (1 - z) + 0.5f * eng * (0.7f + 0.3f * s) * z;
  float hw = 23 * sk, hh = 21 * sk, ohr = 5 * sk;
  float cx = 32 + (txZ - 32) * eng * z + x * (1 - 0.5f * z), cy = 31 - (frei ? 1.5f : 0) * (1 - z) + ((tyZ - 14) * eng - 31) * z + y * (1 - 0.6f * z);
  // Koordinaten dürfen nicht negativ werden: Kopf bleibt im Bild
  float lo = hw + ohr + 1, hi = 65 - lo;
  cx = lo > hi ? 32.5f : klemm(cx, lo, hi);
  float oben = hh + helmHoehe(sk);
  if (frei) cy = fminf(cy, 60 - frei - hh);  // auch beim Schnarchen bleibt das Kinn über dem Text
  if (cy < oben) cy = oben;

  // Rumpf: hüpft beim Tanzen und Laufen, lehnt sich beim Laufen nach vorne
  float ty0 = K.Y(31), ty = K.Y(tyZ), tx = K.X(txZ);
  if (z > 0.03f) {
    if (pose == TANZEN) ty -= fabsf(sinf(t * 6)) * 2 * u * z;
    if (pose == LAUFEN) { ty -= fabsf(sinf(t * laufTempo())) * 1.5f * u * z; tx += 1.5f * z; }
  }

  // Schlagzeug: jeden Treffer merken, damit der Sketch den Ton dazu spielen kann
  if (intern::szene == SCHLAGZEUG && z > 0.6f) {
    for (int i = 0; i < 2; i++) {
      float p = t * takt() + (i ? 0.5f : 0);
      if (floorf(p) != floorf(schlagAlt[i]) && schlagAlt[i] > 0) trefferNeu = i ? ((int)floorf(p) % 4 == 0 ? 3 : 2) : 1;
      schlagAlt[i] = p;
    }
  } else schlagAlt[0] = schlagAlt[1] = 0;

  d.setClipWindow(0, 0, 66, 64 - frei);
  hals(d, cx, cy + hh, sk, tx, ty);
  if (z > 0.1f) {
    if (unterwegs) fahrt(d, ms, K, l);
    else koerper(d, ms, tx, ty, ty0, u);
  }

  // Kopf: innen schwarz (deckt den Hals ab), Rahmen weiß mit schrägen Ecken
  int kx0 = rund(cx - hw), ky0 = rund(cy - hh), kw = rund(2 * hw), kh = rund(2 * hh), kr = rund(5 * sk);
  d.setDrawColor(0);
  d.drawRBox(kx0, ky0, kw, kh, kr);
  d.setDrawColor(1);
  achteck(d, kx0, ky0, kx0 + kw - 1, ky0 + kh - 1, kr);
  if (sk > 1.12f) achteck(d, kx0 + 1, ky0 + 1, kx0 + kw - 2, ky0 + kh - 2, kr);
  // Ohren mit Schlitz
  for (int seite = -1; seite <= 1; seite += 2) {
    int ox = rund(seite < 0 ? cx - hw - ohr : cx + hw), ob = rund(ohr);
    d.drawFrame(ox, rund(cy - 7 * sk), ob, rund(14 * sk));
    if (ob >= 4) d.drawLine(ox + ob / 2, rund(cy - 3 * sk), ox + ob / 2, rund(cy + 2 * sk));
  }
  helm(d, cx, cy - hh, hw, sk);

  gesicht(d, ms, cx, cy, sk);
  if (z > 0.2f && !unterwegs) arme(d, ms, tx, ty, u);
  if (intern::stimmung == MUEDE || intern::stimmung == SCHLAEFT) zzz(d, ms, cx, cy, intern::stimmung == SCHLAEFT);
  d.setMaxClipWindow();
}

// Unten links Platz für eine Zeile Text lassen: So viele Zeilen zeichnet Flitzi nicht
inline void untenFrei(int zeilen) { intern::frei = zeilen; }

// Nur der Kopf, für die Spiele: Mitte bei cx/cy, s = 1 ist so groß wie im Tacho. mund: 0 lächelt, 1 singt, 2 staunt, 3 schläft.
// blick: so viele Punkte schauen die Augen zur Seite. Ohne Helm ist oben Platz für eine Mütze.
template <class D> void kopf(D& d, uint32_t ms, int cx, int cy, float s, int mund, int blick = 0, bool mitHelm = true) {
  using namespace intern;
  float hw = 23 * s, hh = 21 * s, ohr = 5 * s, ex = 10 * s, ey = cy - 5 * s;
  int x0 = rund(cx - hw), y0 = rund(cy - hh), b = rund(2 * hw), h = rund(2 * hh);
  d.setDrawColor(1);
  achteck(d, x0, y0, x0 + b - 1, y0 + h - 1, rund(5 * s));
  for (int seite = -1; seite <= 1; seite += 2) {
    int ox = rund(seite < 0 ? cx - hw - ohr : cx + hw), ob = rund(ohr);
    d.drawFrame(ox, rund(cy - 7 * s), ob, rund(14 * s));
    if (ob >= 4) d.drawLine(ox + ob / 2, rund(cy - 3 * s), ox + ob / 2, rund(cy + 2 * s));
  }
  if (mitHelm) { ant = 0.6f * sinf(ms / 420.0f); helm(d, cx, cy - hh, hw, s); }   // die Antenne wippt
  if (mund == 3) schlafAugen(d, cx, ey, ex, s);
  else if (mund != 2 && ms % 3700 < 130) augenZu(d, cx, ey, ex, s);
  else if (mund != 2 && s < 0.6f) lachAugen(d, cx, ey, ex, s);     // so klein wie der ganze Flitzi: dieselben Augen wie dort
  else for (int seite = -1; seite <= 1; seite += 2) {
    int ax = rund(cx + seite * ex) + blick, ay = rund(ey), glanz = mund == 2 ? 2 : 1;
    d.drawDisc(ax, ay, rund((mund == 2 ? 5 : 4) * s));
    d.setDrawColor(0); d.drawBox(ax - 2, ay - 2, glanz, glanz); d.setDrawColor(1);
  }
  if (mund == 1) d.drawFilledEllipse(cx, rund(cy + 8 * s), rund(5 * s), rund(4 * s));
  else if (mund == 2) d.drawCircle(cx, rund(cy + 9 * s), rund(3 * s));
  else if (mund == 3) d.drawCircle(cx, rund(cy + 9 * s), 2);
  else laecheln(d, cx, cy, s);
}

}  // namespace FlitziGesicht
