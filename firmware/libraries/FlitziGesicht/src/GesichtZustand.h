// Was Flitzi gerade spürt und fühlt: Stimmungen, Szenen, Werte vom Sensor und die Federn für Kopf und Antenne.
// Gehört zu FlitziGesicht.h. Dort steht, wie man es benutzt.
#pragma once

namespace FlitziGesicht {

enum Stimmung { BEREIT, SCHNELL, SPRUNG, BREMSEN, REKORD, SCHWINDELIG, MUEDE, SCHLAEFT, AUFWACHEN, LACHEN, SAUER, TRAURIG };
// Was die Kamera zeigt: NAH = nur das Gesicht, sonst der ganze Flitzi
enum Szene { NAH, WINKEN, TANZEN, LAUFEN, SCHLAGZEUG, RODELN, DOWNHILL, PUMPTRACK, SEIFENKISTE, EINRAD, SKI, WANDERN, RENNEN, INLINER, ABENTEUER, RCAUTO, KARTE, REITEN, SEGELN, SCHNEESCHUH, EISLAUFEN, TRAMPOLIN, KLAVIER, SAXOPHON };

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
static const FlitziAmSaxophon::Lied* saxLied = &FlitziAmSaxophon::LIEDER[0];
static uint32_t saxAb = 0;                 // da beginnt das Lied auf dem Saxophon
static int saxAlt = -1, saxTon = 0, saxDauer = 0;   // zuletzt gespielter Schritt; neuer Ton für den Sketch, siehe blaest()
static const FlitziAmKlavier::Lied* klavierLied = &FlitziAmKlavier::LIEDER[0];
static bool kannMusik = false;             // siehe mitMusik()
static uint32_t klavierAb = 0;             // da beginnt das Lied
static int achtelAlt = -1;                 // zuletzt gespieltes Achtel
static int tasteRechts = 0, tasteLinks = 0;   // neue Töne für den Sketch, siehe tasten()
static bool faehrt(Szene sz) { return sz == RODELN || sz == DOWNHILL || sz == PUMPTRACK || sz == SEIFENKISTE || (sz >= EINRAD && sz != KARTE && sz != KLAVIER && sz != SAXOPHON); }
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

}  // namespace intern
}  // namespace FlitziGesicht
