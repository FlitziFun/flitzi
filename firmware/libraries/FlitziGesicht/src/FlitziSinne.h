// FlitziSinne: Bewegungssensor (BNO085) und GPS so lesen, dass ein lockeres Kabel oder ein
// schlechter Empfang Flitzi nicht aus dem Tritt bringt. Einbinden nach FlitziGesicht.h.
//
//   if (!FlitziSinne::start(bno)) …            // Sensor suchen; false: keiner da. start(bno, true): meldet auch die Drehung
//   while (FlitziSinne::fuehlt(bno, wert)) …   // statt bno.getSensorEvent(&wert)
//   FlitziSinne::schweigt()                    // true: Der Sensor meldet sich nicht mehr, FlitziSinne startet ihn von selbst neu
//   FlitziSinne::magnet(bno, true);            // misst auch Magnetkraft, für die Forscher-Werkzeuge
//   FlitziSinne::norden(bno, true);            // sucht mit dem Magnetsensor Norden, für das Werkzeug „Kompass“
//   FlitziSinne::merkeMagnet();                // speichert im Sensor, wie er dafür eingestellt ist
//   FlitziSinne::hoere(gps);                   // nach gps.encode(…), einmal pro loop()
//   FlitziSinne::tempo   // km/h, 0 ohne aktuellen Empfang oder wenn nur das GPS zappelt: für Nadel und Gesicht
//   FlitziSinne::sicher  // km/h, auf das man sich verlassen kann: für Top und Rekord
#pragma once
#include <Adafruit_BNO08x.h>
#include <Wire.h>
#include "FlitziEinbau.h"

namespace FlitziSinne {

static bool sensorDa = false, mitDrehung = false, mitMagnet = false, mitNorden = false;
static float tempo = 0, sicher = 0;
static float wackeln = 0;                             // so stark wird er gerade bewegt, m/s² im Schnitt der letzten 2 Sekunden
static uint32_t wackelZeit = 0;                       // letzte Messung davon, 0: noch keine
static const uint32_t STILL = 1000;                   // so lange darf ein Messwert ausbleiben, normal kommt er alle 10 ms
static uint32_t gemessen[3] = {0, 0, 0};              // wann zuletzt: Beschleunigung, Bewegung, Drehung
static uint32_t gefragt = 0, versucht = 0;            // letzter Aufruf von fuehlt(), letzter Versuch ihn zu wecken
static int versuche = 0;
static bool stumm = false;
static int neustarts = 0;                             // so oft fing der Sensor von vorne an. Danach zählt auch die Drehung neu
static long schrittStand = -1;                        // Zählerstand im Sensor, -1: noch keiner

// Kommt Flitzi gerade nicht zum Lesen, packt der Sensor mehrere Messwerte in ein Paket, und die Bibliothek behält davon nur den letzten.
// Die Lage ging so manchmal sekundenlang unter, und der Kompass verschwand vom Display. Darum hat sie hier eigene Fächer.
static const int FAECHER = 4;
static sh2_SensorValue_t fach[FAECHER];               // Lage ohne Magnet, Lage mit Magnet, Magnetkraft, alles andere
static bool voll[FAECHER] = {false, false, false, false};

inline void sortiere(void*, sh2_SensorEvent_t* meldung) {
  sh2_SensorValue_t wert;
  if (sh2_decodeSensorEvent(&wert, meldung) != SH2_OK) return;
  const int f = wert.sensorId == SH2_GAME_ROTATION_VECTOR ? 0 : wert.sensorId == SH2_ROTATION_VECTOR ? 1 : wert.sensorId == SH2_MAGNETIC_FIELD_UNCALIBRATED ? 2 : 3;
  fach[f] = wert; voll[f] = true;
}
inline bool leere(sh2_SensorValue_t& wert) {
  for (int f = 0; f < FAECHER; f++) if (voll[f]) { wert = fach[f]; voll[f] = false; return true; }
  return false;
}
inline bool hole(sh2_SensorValue_t& wert) {
  if (leere(wert)) return true;
  sh2_service();                                      // liest ein Paket und ruft für jeden Messwert darin sortiere()
  return leere(wert);
}

inline void einschalten(Adafruit_BNO08x& bno) {
  bno.enableReport(SH2_ACCELEROMETER, 10000);         // mit Schwerkraft: Sprung, Buckel, Neigung
  bno.enableReport(SH2_LINEAR_ACCELERATION, 10000);   // ohne Schwerkraft: Kurve, Bremsen, Rütteln
  bno.enableReport(SH2_GYROSCOPE_CALIBRATED, 10000);  // Drehung: schwindelig
  bno.enableReport(SH2_STEP_COUNTER, 500000);         // Schritte zählt der Sensor selbst
  schrittStand = -1;
  if (mitDrehung) bno.enableReport(SH2_GAME_ROTATION_VECTOR, 20000);   // Lage im Raum ohne Magnet: Schatz-Kompass
  if (mitMagnet) bno.enableReport(SH2_MAGNETIC_FIELD_UNCALIBRATED, 20000);
  if (mitNorden) bno.enableReport(SH2_ROTATION_VECTOR, 20000);
}

inline bool frisch() { return sensorDa && millis() - gemessen[0] < 400; }   // eben kam noch ein Wert
// Ist er am Kabel überhaupt zu hören? Sonst wartet die Bibliothek beim Einschalten und Umbestellen für immer.
inline bool antwortet() { Wire.beginTransmission(0x4A); return Wire.endTransmission() == 0; }
inline bool bereit() { return frisch() && antwortet(); }             // sonst später noch einmal versuchen

// Magnetkraft nur, solange sie jemand braucht. Unbereinigt: Sonst lernt der Sensor den Magneten nach einer Weile und zeigt ihn nicht mehr.
inline void magnet(Adafruit_BNO08x& bno, bool an) {
  if (an == mitMagnet || !bereit()) return;
  mitMagnet = an;
  bno.enableReport(SH2_MAGNETIC_FIELD_UNCALIBRATED, an ? 20000 : 0);   // 0 schaltet ihn ab
}

// Lage im Raum mit Magnet, null ist magnetisch Norden. Der Sensor misst sich dabei selbst ein, wenn man ihn dreht
inline void norden(Adafruit_BNO08x& bno, bool an) {
  if (an == mitNorden || !bereit()) return;
  mitNorden = an;
  bno.enableReport(SH2_ROTATION_VECTOR, an ? 20000 : 0);
}

// Ohne Sensor darf man die Bibliothek nichts weiter fragen, sonst stürzt sie ab.
inline bool start(Adafruit_BNO08x& bno, bool drehung = false) {
  mitDrehung = drehung;
  for (int i = 0; i < 3 && !sensorDa; i++) {          // nach einem Neustart hat er noch Strom und steckt manchmal mitten in einer Meldung
    if (i) delay(100);
    if (!antwortet()) continue;
    sensorDa = bno.begin_I2C();
    if (!sensorDa && antwortet()) sh2_close();        // halb offen: erst schließen, sonst klappt der nächste Versuch nie
  }
  if (sensorDa) { sh2_setSensorCallback(sortiere, nullptr); einschalten(bno); }
  return sensorDa;
}

inline bool schweigt() { return stumm; }

// Was der Magnetsensor beim Einstellen gelernt hat, vergisst der Chip ohne Strom. So behält er es.
// Nicht mit sh2_saveDcdNow(): Das wartet ohne Ende auf die Antwort. Geht sie verloren, steht Flitzi still, bis man ihn ausschaltet.
// Darum geht derselbe Befehl hier von Hand auf die Reise, und die Antwort übergeht die Bibliothek.
inline void merkeMagnet() {
  static uint8_t nummer = 0;
  if (!frisch()) return;
  const uint8_t SICHERN[16] = {sizeof SICHERN, 0, 2, nummer, 0xF2, nummer, 6};   // Länge, Kanal für Befehle, Zähler, dann „Befehl 6: Einstellung sichern“
  nummer++;
  Wire.beginTransmission(0x4A);
  Wire.write(SICHERN, sizeof SICHERN);
  Wire.endTransmission();
}

// Schweigt einer der drei Messwerte, wird er noch einmal bestellt. Hilft das nicht, startet der Sensor neu.
// Danach meldet er sich mit wasReset(), und fuehlt() schaltet alles wieder ein.
inline void wache(Adafruit_BNO08x& bno) {
  uint32_t jetzt = millis();
  if (!gefragt || jetzt - gefragt > 500) { for (auto& m : gemessen) m = jetzt; versucht = jetzt; }   // die loop() war selbst weg, etwa beim Laden
  gefragt = jetzt | 1;
  bool fehlt = false;
  for (auto m : gemessen) if (jetzt - m > STILL) fehlt = true;
  if (!fehlt) { stumm = false; versuche = 0; return; }
  if (!stumm) { stumm = true; FlitziGesicht::ohneSensor(); }
  if (jetzt - versucht < 2000) return;
  versucht = jetzt;
  if (!antwortet()) return;                           // Kabel ab: in 2 Sekunden wieder fragen
  if (versuche++ % 3 == 0) { einschalten(bno); return; }
  static const uint8_t NEUSTART[] = {5, 0, 1, 0, 1};
  Wire.beginTransmission(0x4A);
  Wire.write(NEUSTART, sizeof NEUSTART);
  Wire.endTransmission();
}

// Sitzt der Sensor verdreht in der Box, stimmt die Richtung ab hier für alle, die etwas damit rechnen
inline void richte(sh2_SensorValue_t& wert) {
  if (!FlitziEinbau::viertel) return;
  auto& u = wert.un;
  if (wert.sensorId == SH2_ACCELEROMETER) FlitziEinbau::richte(u.accelerometer.x, u.accelerometer.y);
  else if (wert.sensorId == SH2_LINEAR_ACCELERATION) FlitziEinbau::richte(u.linearAcceleration.x, u.linearAcceleration.y);
  else if (wert.sensorId == SH2_GYROSCOPE_CALIBRATED) FlitziEinbau::richte(u.gyroscope.x, u.gyroscope.y);
  else if (wert.sensorId == SH2_GAME_ROTATION_VECTOR) FlitziEinbau::richteLage(u.gameRotationVector.real, u.gameRotationVector.i, u.gameRotationVector.j, u.gameRotationVector.k);
  else if (wert.sensorId == SH2_ROTATION_VECTOR) FlitziEinbau::richteLage(u.rotationVector.real, u.rotationVector.i, u.rotationVector.j, u.rotationVector.k);
}

inline bool fuehlt(Adafruit_BNO08x& bno, sh2_SensorValue_t& wert) {
  if (!sensorDa) return false;
  if (bno.wasReset()) { neustarts++; einschalten(bno); }               // nach einem Neustart schweigt der Sensor sonst
  if (!hole(wert)) { wache(bno); return false; }
  richte(wert);
  if (wert.sensorId == SH2_ACCELEROMETER) gemessen[0] = millis();
  else if (wert.sensorId == SH2_LINEAR_ACCELERATION) gemessen[1] = millis();
  else if (wert.sensorId == SH2_GYROSCOPE_CALIBRATED) gemessen[2] = millis();
  if (wert.sensorId == SH2_LINEAR_ACCELERATION) {
    const auto& a = wert.un.linearAcceleration;
    wackeln += (sqrtf(a.x * a.x + a.y * a.y + a.z * a.z) - wackeln) * 0.005f;   // 100 Messungen pro Sekunde
    wackelZeit = millis() | 1;
  }
  return true;
}

// Schritte seit dem letzten Mal. Der Zähler im Sensor läuft bis 65535 und beginnt nach einem Neustart bei null.
inline int neueSchritte(const sh2_SensorValue_t& wert) {
  uint16_t jetzt = wert.un.stepCounter.steps;
  int n = schrittStand < 0 ? 0 : (uint16_t)(jetzt - (uint16_t)schrittStand);
  schrittStand = jetzt;
  return n < 100 ? n : 0;                             // so viele auf einmal schafft niemand
}

// Bei schlechtem Empfang springt der Ort hin und her, das GPS meldet dann Tempo im Stehen. Der Bewegungssensor weiß es besser:
// Bis zu diesem Tempo ist es nur Zappeln. Liegt er still (unter 0,2) oder nur in der Hand (unter 0,8)? Gehen und Fahren rütteln mehr.
inline float zappelt(bool gut) {
  if (!wackelZeit || millis() - wackelZeit > 1000) return 0;   // kein Sensor: dem GPS glauben
  return wackeln < 0.2f ? (gut ? 4 : 15) : wackeln < 0.8f && !gut ? 6 : 0;
}

// Das GPS behält das letzte Tempo, auch wenn es nichts mehr empfängt: Nach 3 Sekunden gilt es nicht mehr.
// Einzelne Ausreißer zählen nicht als sicher: Zwei Messungen nacheinander müssen gut sein, die kleinere gilt.
template <class GPS> void hoere(GPS& gps) {
  static float vorher = 0;                            // letzte gute Messung
  if (gps.speed.isUpdated()) {
    bool gut = gps.hdop.isValid() && gps.hdop.hdop() < 3 && gps.satellites.value() >= 5;
    tempo = gps.speed.kmph();
    if (tempo < zappelt(gut)) tempo = 0;
    sicher = gut ? (tempo < vorher ? tempo : vorher) : 0;
    vorher = gut ? tempo : 0;
  }
  if (!gps.speed.isValid() || gps.speed.age() > 3000) tempo = sicher = vorher = 0;
}

template <class GPS> bool ortBekannt(GPS& gps) { return gps.location.isValid() && gps.location.age() < 3000; }

}  // namespace FlitziSinne
