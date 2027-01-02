// FlitziWeb – Flitzis WLAN-Startseite mit Zahnrad für neue Firmware
//
// Jeder Missions-Sketch ruft in setup() einmal auf:
//
//   #include <FlitziWeb.h>
//   FlitziWeb::start(1, "Flitzi wacht auf");
//
// Dann öffnet Flitzi ein eigenes WLAN. Handy verbinden, im Browser
// http://192.168.4.1 öffnen: Dort ist Flitzis Startseite mit Gesicht,
// Uhrzeit, Werten und Nachrichten. Oben rechts (im Tacho unten bei „Einstellen“) führt das Zahnrad zur
// Werkstatt-Seite, auf der man die nächste Mission als .bin-Datei
// hochlädt. Flitzi flasht sich dann selbst und startet neu.
//
// Die Seite läuft in einer eigenen Aufgabe (Task) neben loop(), sie
// funktioniert also auch, wenn der Sketch delay() benutzt.
//
// Wichtig: Jede Mission muss FlitziWeb::start() aufrufen. Eine Firmware
// ohne FlitziWeb hat kein Zahnrad mehr, dann geht es nur noch per USB.
//
// WLAN-Name und Passwort lassen sich vor dem #include ändern:
//   #define FLITZI_WLAN_NAME     "Flitzi"
//   #define FLITZI_WLAN_PASSWORT "schlitten123"   // mindestens 8 Zeichen
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <FS.h>
#include <sys/time.h>
#include "FlitziQr.h"
#include "FlitziVersion.h"
#include "FlitziAbzeichen.h"
#include "FlitziIcon.h"            // Flitzis Kopf als PNG, für Tab und Homescreen

#ifndef FLITZI_WLAN_NAME
#define FLITZI_WLAN_NAME "Flitzi"
#endif
#ifndef FLITZI_WLAN_PASSWORT
#define FLITZI_WLAN_PASSWORT "schlitten123"
#endif

#include "WebZustand.h"         // Was die Handy-Seite weiß
#include "WebStil.h"            // Was jede Handy-Seite braucht
#include "WebStartseite.h"      // Die Startseite am Handy
#include "WebWerkstatt.h"       // Die Seite hinter dem Zahnrad
#include "WebAntworten.h"       // Was Flitzi dem Handy schickt
#include "WebHochladen.h"       // Neue Firmware vom Handy

namespace FlitziWeb {

// Im Klassen-Modus heißt Flitzis WLAN nach dem Team, zum Beispiel „Flitzi Team 3“: In einer Klasse funken viele Flitzis,
// und jedes Handy soll seinen finden. Zu Hause bleibt es bei „Flitzi“. Das Passwort ist immer dasselbe.
inline String wlanName(int team) { return team > 0 ? String(FLITZI_WLAN_NAME " Team ") + team : String(FLITZI_WLAN_NAME); }
namespace intern { static int wlanTeam = 0; }         // nach welchem Team das WLAN gerade heißt, 0: „Flitzi“
// Oft aufrufen. Ist noch ein Handy da, wartet er zwei Sekunden: Es soll die Antwort auf sein Antippen noch bekommen.
inline void wlanNach(int team) {
  static int soll = 0;
  static unsigned long seit = 0;
  team = team > 0 ? team : 0;
  if (team != soll) { soll = team; seit = millis(); }
  if (soll == intern::wlanTeam || (WiFi.softAPgetStationNum() && millis() - seit < 2000)) return;
  WiFi.softAP(wlanName(soll).c_str(), FLITZI_WLAN_PASSWORT);
  intern::wlanTeam = soll;
}

// Mission 9: die Handy-Seite vom Tacho, aber ohne Internet, Freunde und Online-Update. Vor start() aufrufen.
inline void einfach() { intern::einfacheSeite = true; }

// Startet Flitzis WLAN und die Startseite. Einmal in setup() aufrufen.
inline void start(int nr, const char* titel) {
  using namespace intern;
  if (sperre) return;
  sperre = xSemaphoreCreateMutex();
  missionNr = nr;
  missionTitel = titel;
  gebaut = __DATE__ " " __TIME__;

  WiFi.mode(WIFI_AP);
  WiFi.softAP(FLITZI_WLAN_NAME, FLITZI_WLAN_PASSWORT);

  server.on("/", HTTP_GET, [] { seiteOffen = true; sendeSeite("Flitzi", true, START_HTML); });
  server.on("/update", HTTP_GET, [] { sendeSeite(missionNr < 9 ? "Flitzis Werkstatt" : "Neue Firmware", false, WERKSTATT_HTML); });
  server.on("/satelliten", HTTP_GET, [] { sendeSeite("Satelliten und Empfang", false, WERKSTATT_HTML); });
  server.on("/update", HTTP_POST, hochladenFertig, hochladenStueck);
  server.on("/knopf", HTTP_POST, knopfFragen);
  server.on("/knopf", HTTP_GET, [] { server.send(200, "text/plain", erlaubtArt ? "ja" : knopfWartet() ? "wartet" : "nein"); });
  server.on("/status", HTTP_GET, statusSenden);
  for (const char* pfad : {"/icon.png", "/favicon.ico", "/apple-touch-icon.png", "/apple-touch-icon-precomposed.png"})   // Flitzis Kopf für Tab und Homescreen
    server.on(pfad, HTTP_GET, [] {
      server.sendHeader("Cache-Control", "max-age=86400");
      server.send_P(200, "image/png", (const char*)FlitziIcon::PNG, sizeof(FlitziIcon::PNG));
    });
  server.on("/fahrten", HTTP_GET, [] {
    if (!fahrtenFs || !fahrtenFs->exists(fahrtenPfad)) { server.send(404, "text/plain; charset=utf-8", "Noch keine Fahrten."); return; }
    File f = fahrtenFs->open(fahrtenPfad, "r");
    server.sendHeader("Content-Disposition", "attachment; filename=\"flitzi-fahrten.txt\"");
    server.sendHeader("Cache-Control", "no-store");
    server.streamFile(f, "text/plain; charset=utf-8");
    f.close();
  });
  server.on("/fahrten/loeschen", HTTP_POST, [] {
    if (!amKnopfErlaubt(server.hasArg("nr") ? K_FAHRT : K_FAHRTEN)) return;
    if (server.hasArg("nr")) {                // nur eine: auf den Sketch warten, dann weiß die Logbuch-Seite Bescheid
      wegAntwort = nullptr; wegZeit = strtoul(server.arg("zeit").c_str(), nullptr, 10); wegNr = server.arg("nr").toInt();
      for (int i = 0; i < 600 && !wegAntwort; i++) vTaskDelay(pdMS_TO_TICKS(50));
      const char* a = wegAntwort ? wegAntwort : "Flitzi ist gerade beschäftigt. Versucht es gleich noch einmal.";
      wegNr = -1;
      server.send(*a ? 409 : 200, "text/plain; charset=utf-8", *a ? a : "OK");
      return;
    }
    fahrtenLoeschen = true;   // löscht der Sketch in loop(), damit nicht gleichzeitig geschrieben wird
    server.send(204);
  });
  server.on("/rekorde/loeschen", HTTP_POST, [] {
    if (!amKnopfErlaubt(K_REKORDE)) return;
    rekordeLoeschen = true;
    server.send(204);
  });
  server.on("/felder", HTTP_POST, [] {        // Werte fürs Display, geprüft werden sie im Sketch
    xSemaphoreTake(sperre, portMAX_DELAY);
    felderWunsch[0] = server.arg("art").toInt(); felderWunsch[1] = server.arg("haupt").toInt();
    String n = server.arg("neben");
    for (int i = 0; i < 3; i++) {
      int k = n.indexOf(',');
      felderWunsch[2 + i] = n.length() ? constrain((int)n.toInt(), 0, 255) : 255;
      n = k < 0 ? String() : n.substring(k + 1);
    }
    felderNeu = true;
    xSemaphoreGive(sperre);
    server.send(204);
  });
  server.on("/allein", HTTP_POST, [] { alleinAn = server.arg("an").toInt(); alleinArt = server.arg("art").toInt(); server.send(204); });
  server.addMiddleware(nurForschen);
  server.on("/forschen", HTTP_POST, [] {
    if (server.hasArg("team")) teamWunsch = server.arg("team").toInt();
    if (server.hasArg("nr")) werkzeugWunsch = server.arg("nr").toInt();
    if (server.hasArg("ohne")) ohneWunsch = server.arg("ohne").toInt() & 0xFFFF;
    if (server.hasArg("code")) empfaengerWunsch = strtoul(server.arg("code").c_str(), nullptr, 16) & 0xFFFF;
    if (server.hasArg("dreh")) drehWunsch = drehWunsch + (server.arg("dreh").toInt() < 0 ? -1 : 1);
    if (server.hasArg("wort")) { xSemaphoreTake(sperre, portMAX_DELAY); wortWunsch = server.arg("wort").substring(0, 48); xSemaphoreGive(sperre); }
    server.send(204);
  });
  server.on("/sitz", HTTP_POST, [] { sitzWunsch = server.arg("an") == "1"; server.send(204); });
  server.on("/ich", HTTP_POST, [] {
    xSemaphoreTake(sperre, portMAX_DELAY);
    ichWunsch = forschTeam > 0 ? String() : server.arg("name").substring(0, 24); tonWunsch = server.hasArg("ton") ? server.arg("ton").toInt() : -1;
    ichNeu = true;
    xSemaphoreGive(sperre);
    server.send(204);
  });
  server.on("/schirm", HTTP_GET, [] {
    static uint8_t bild[sizeof schirmBild];
    xSemaphoreTake(sperre, portMAX_DELAY);
    memcpy(bild, schirmBild, sizeof bild);
    xSemaphoreGive(sperre);
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "application/octet-stream", (const char*)bild, sizeof bild);
  });
  server.on("/abzeichen", HTTP_GET, [] {      // Bilder und Texte, holt die Startseite nur einmal
    server.send_P(200, "text/html; charset=utf-8", FlitziAbzeichen::LISTE);
  });
  server.on("/bilder", HTTP_GET, [] {         // Bilder für die Auswahl „Was machen wir heute?“
    server.send_P(200, "text/html; charset=utf-8", FlitziAbzeichen::AKTIVITAETEN);
  });
  server.on("/eingabe", HTTP_POST, [] {
    String t = server.arg("text");
    t.trim();
    unsigned int n = t.length() > 24 ? 24 : t.length();        // höchstens 24 Bytes, aber kein Umlaut halb
    while (n > 0 && n < t.length() && ((uint8_t)t[n] & 0xC0) == 0x80) n--;
    t = t.substring(0, n);
    xSemaphoreTake(sperre, portMAX_DELAY);
    eingabeText = t;
    eingabeNeu = true;
    xSemaphoreGive(sperre);
    server.send(204);
  });
  server.on("/wahl", HTTP_POST, [] {
    int nr = server.arg("nr").toInt();
    if (nr >= 0 && nr < wahlAnzahl()) { wahlNr = nr; wahlGetippt = true; }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", wahlJson());
  });
  server.on("/liebling", HTTP_POST, [] {      // Stern an oder aus. Einer muss bleiben, sonst gibt es am Gerät nichts zu blättern
    int nr = server.arg("nr").toInt();
    if (!lieb || nr < 0 || nr >= wahlAnzahl()) { server.send(400); return; }
    uint64_t neu = server.arg("an") == "1" ? lieb | 1ULL << nr : lieb & ~(1ULL << nr);
    if (!neu) { server.send(409, "text/plain; charset=utf-8", "Einer muss bleiben."); return; }
    xSemaphoreTake(sperre, portMAX_DELAY);    // 64 Bits schreibt er in zwei Schritten, loop() soll nie nur die Hälfte sehen
    lieb = neu; liebNeu = true;
    xSemaphoreGive(sperre);
    server.send(204);
  });
  server.on("/suchen", HTTP_POST, [] {        // piepsen und brummen macht der Sketch, siehe gesucht()
    sucheAn = suchbar && server.arg("an") == "1";
    server.send(204);
  });
  server.on("/schatz", HTTP_POST, [] {        // Koordinate vom Handy, der Sketch holt sie mit neuerSchatz() ab
    double lat = atof(server.arg("lat").c_str()), lon = atof(server.arg("lon").c_str());
    if (schatzDa < 0 || !(fabs(lat) <= 90 && fabs(lon) <= 180) || (lat == 0 && lon == 0)) { server.send(400); return; }
    xSemaphoreTake(sperre, portMAX_DELAY);
    wunschLat = lat; wunschLon = lon; schatzNeu = true;
    xSemaphoreGive(sperre);
    server.send(204);
  });
  server.on("/zeit", HTTP_POST, [] {
    // Das Handy schickt seine Uhrzeit, damit Flitzi sie für spätere Fahrten-Logs kennt.
    if (server.hasArg("ms")) {
      long long ms = atoll(server.arg("ms").c_str());
      struct timeval tv = { (time_t)(ms / 1000), (suseconds_t)((ms % 1000) * 1000) };
      settimeofday(&tv, nullptr);
    }
    server.send(204);
  });
  server.onNotFound([] { server.sendHeader("Location", "/"); server.send(302); });
  server.begin();

  xTaskCreatePinnedToCore(webAufgabe, "FlitziWeb", 8192, nullptr, 1, nullptr, 0);
}

inline String qrText(const char* t) {                    // \ ; , : " brauchen im WLAN-Code einen Schrägstrich davor
  String s;
  for (; *t; t++) { if (strchr("\\;,:\"", *t)) s += '\\'; s += *t; }
  return s;
}

// Zeigt beim Einschalten QR-Codes: erst fürs WLAN, dann für die Startseite. Am Ende von setup() aufrufen.
// Ein Druck auf BOOT oder auf den angegebenen Knopf überspringt sie:  FlitziWeb::qrCode(oled, D3);
template <class OLED> void qrCode(OLED& oled, int knopf = 0) {
  String wlan = "WIFI:T:WPA;S:" + qrText(wlanName(intern::wlanTeam).c_str()) + ";P:" + qrText(FLITZI_WLAN_PASSWORT) + ";;";
  FlitziQr::begruesse(oled, knopf, wlan.c_str(), "http://192.168.4.1/",
                      [] { return WiFi.softAPgetStationNum() > 0; }, [] { return (bool)intern::seiteOffen; });
}

// Zeigt einen Wert auf der Startseite, z. B. FlitziWeb::wert("Tempo", "23 km/h").
inline void wert(const char* name, const String& text) {
  using namespace intern;
  if (!sperre) return;
  xSemaphoreTake(sperre, portMAX_DELAY);
  int i = 0;
  while (i < werteAnzahl && werteName[i] != name) i++;
  if (i < MAX_WERTE) {
    if (i == werteAnzahl) { werteName[i] = name; werteAnzahl++; }
    werteText[i] = text;
  }
  xSemaphoreGive(sperre);
}

// Übersicht der Satelliten auf der Seite hinter dem Zahnrad. Den Text macht FlitziEmpfang::alsJson().
inline void satelliten(const char* json) {
  if (!intern::sperre) return;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::satText = json;
  xSemaphoreGive(intern::sperre);
}

// Alle Werte wegnehmen, zum Beispiel wenn Flitzi jetzt etwas anderes macht.
inline void werteLeeren() {
  if (!intern::sperre) return;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::werteAnzahl = 0;
  xSemaphoreGive(intern::sperre);
}

// Zeigt oben auf der Startseite eine Auswahl mit Bildern, die Texte mit | getrennt:
//   FlitziWeb::auswahl("Was machen wir heute?", "Schlitten|Downhill|Pumptrack|Seifenkiste|Schatzsuche|Einrad|Skifahren", 0);
// Eine Zwischenüberschrift steht vor dem ersten Text danach: "…|Abenteuer|=Spiele=Heiße Kartoffel|Song-Quiz"
// Die Bilder kommen in dieser Reihenfolge aus tools/abzeichen.py. Ohne Bilder: bilder = false.
// Vor oder nach start() einmal in setup() aufrufen. Was gerade gewählt ist, sagt gewaehlt().
inline void auswahl(const char* frage, const char* texte, int nr = 0, bool bilder = true) {
  if (intern::sperre) xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::wahlFrage = frage;
  intern::wahlTexte = texte;
  intern::wahlNr = nr;
  intern::wahlBilder = bilder;
  if (intern::sperre) xSemaphoreGive(intern::sperre);
}

// Zeigt auf der Startseite ein Textfeld, z. B. eingabe("Wie heißt du?", "Erfinder").
// Sobald jemand etwas abgeschickt hat, liefert neueEingabe() einmal true, der Text steht in eingegeben().
inline void eingabe(const char* frage, const String& text = "") {
  if (intern::sperre) xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::eingabeFrage = frage;
  intern::eingabeText = text;
  if (intern::sperre) xSemaphoreGive(intern::sperre);
}
inline bool neueEingabe() { bool n = intern::eingabeNeu; intern::eingabeNeu = false; return n; }
inline String eingegeben() {
  if (!intern::sperre) return intern::eingabeText;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  String t = intern::eingabeText;
  xSemaphoreGive(intern::sperre);
  return t;
}

// Fahrten-Logbuch: Zeigt auf der Startseite „Flitzis Fahrten“ mit Herunterladen und Löschen.
//   FlitziWeb::fahrten(LittleFS, "/fahrten.txt");   // einmal in setup(), nach LittleFS.begin()
// Wie viele Fahrten drin sind, sagt der Sketch mit fahrtenStand(). Löschen will der Nutzer, wenn
// loeschenGewuenscht() true liefert; dann löscht der Sketch die Datei selbst (er schreibt ja hinein).
inline void fahrten(fs::FS& dateisystem, const char* pfad) { intern::fahrtenFs = &dateisystem; intern::fahrtenPfad = pfad; }
// Eine Fahrt ist offen, auch in der Pause: Neue Firmware wartet, sonst fehlt der Fahrt das Ende.
inline void fahrtLaeuft(bool offen) { intern::fahrtOffen = offen; }
// Der Fahrten-Speicher lässt sich nicht öffnen: Die Seite sagt es, und „Alle Fahrten löschen“ richtet ihn auf Wunsch neu ein.
inline void fahrtenVerschlossen() { intern::fahrtenZu = true; }
inline void fahrtenStand(int anzahl, int kb) { intern::fahrtenAnzahl = anzahl; intern::fahrtenKB = kb; }
// Eine einzelne Fahrt löschen: nr zählt ab 0, zeit steht in ihrer F-Zeile. Danach wegFertig(""), oder mit einem Grund, warum nicht.
inline bool wegGewuenscht(int& nr, uint32_t& zeit) { if (intern::wegNr < 0) return false; nr = intern::wegNr; zeit = intern::wegZeit; intern::wegNr = -1; return true; }
inline void wegFertig(const char* grund) { intern::wegAntwort = grund; }
inline bool loeschenGewuenscht() { bool w = intern::fahrtenLoeschen; intern::fahrtenLoeschen = false; return w; }

// Einstellungen des Tachos. felder(): als JSON, was auf dem Display steht und was man wählen kann, "" für keine Auswahl.
inline void felder(const String& json) { if (!intern::sperre) return; xSemaphoreTake(intern::sperre, portMAX_DELAY); intern::felderText = json; xSemaphoreGive(intern::sperre); }
inline bool neueFelder(int& art, int& haupt, int* neben) {
  if (!intern::felderNeu) return false;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  art = intern::felderWunsch[0]; haupt = intern::felderWunsch[1];
  for (int i = 0; i < 3; i++) neben[i] = intern::felderWunsch[2 + i];
  intern::felderNeu = false;
  xSemaphoreGive(intern::sperre);
  return true;
}
inline bool neuesAllein(int& art, int& an) {
  if (intern::alleinArt < 0) return false;
  an = intern::alleinAn; art = intern::alleinArt; intern::alleinArt = -1;
  return true;
}
inline bool neuerSitz(int& an) { if (intern::sitzWunsch < 0) return false; an = intern::sitzWunsch; intern::sitzWunsch = -1; return true; }
// Forscher-Werkzeuge. an: Sie sind gewählt, team: 0 zu Hause, sonst Klassen-Modus, nr: das Werkzeug, -1: noch keins, ohne: ein Bit je Werkzeug ohne Flitzi, wert: Hertz oder Schlüssel
inline void forschen(bool an, int team, int nr, int ohne, int wert) { intern::forschWert = wert; intern::forschTeam = team; intern::forschNr = nr; intern::forschOhne = ohne; intern::forschAn = an; }
inline void kompass(bool eingestellt) { intern::kompassGut = eingestellt; }   // steht unter „Einstellen“ bei „Kompass einrichten“
inline bool wunschDa(volatile int& wunsch, int& wert) { if (wunsch < 0) return false; wert = wunsch; wunsch = -1; return true; }
inline bool neueKlasse(int& team) { return wunschDa(intern::teamWunsch, team); }
inline bool neuesWerkzeug(int& nr) { return wunschDa(intern::werkzeugWunsch, nr); }
inline bool neuesOhneFlitzi(int& bits) { return wunschDa(intern::ohneWunsch, bits); }
inline bool neuerEmpfaenger(int& code) { return wunschDa(intern::empfaengerWunsch, code); }
inline void empfaenger(int code, bool da) { intern::empfaengerCode = code; intern::empfaengerDa = da; }   // steht am Handy beim Klassen-Modus
inline bool gedreht(int& um) { um = intern::drehWunsch; intern::drehWunsch = 0; return um; }
inline bool neuesWort(String& wort) {
  if (!intern::sperre) return false;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  wort = intern::wortWunsch; intern::wortWunsch = "";
  xSemaphoreGive(intern::sperre);
  return wort.length();
}
inline void ich(const String& name, int ton) { if (!intern::sperre) return; xSemaphoreTake(intern::sperre, portMAX_DELAY); intern::ichName = name; intern::ichTon = ton; xSemaphoreGive(intern::sperre); }
inline bool neuesIch(String& name, int& ton) {
  if (!intern::ichNeu) return false;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  name = intern::ichWunsch; ton = intern::tonWunsch; intern::ichNeu = false;
  xSemaphoreGive(intern::sperre);
  return true;
}
inline bool rekordeGewuenscht() { bool w = intern::rekordeLoeschen; intern::rekordeLoeschen = false; return w; }
// Das fertige Bild vom Display (oled.getBufferPtr()), damit die Handy-Seite es zeigen kann. nullptr: aus. Darf ständig aufgerufen werden.
inline void schirm(const uint8_t* puffer) {
  static unsigned long zuletzt = 0;
  if (!intern::sperre || millis() - zuletzt < 300) return;
  zuletzt = millis();
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  if (puffer) memcpy(intern::schirmBild, puffer, sizeof intern::schirmBild); else memset(intern::schirmBild, 0, sizeof intern::schirmBild);
  xSemaphoreGive(intern::sperre);
}

// Zeigt auf der Startseite den Knopf „Flitzi suchen“. Einmal in setup() aufrufen. Solange gesucht() true liefert,
// soll Flitzi auf sich aufmerksam machen. Gefunden (oder zu lange gesucht): gefunden() aufrufen.
// Neue Firmware und Löschen vom Handy gelten erst nach einem Druck auf den Startknopf. Einmal in setup() aufrufen.
// Solange wartetAufKnopf() einen Text liefert, zeigt ihn der Sketch und macht auf sich aufmerksam; beim Druck: knopfGedrueckt().
inline void knopfPflicht() { intern::knopfPflicht = true; }
inline const char* wartetAufKnopf() { return intern::knopfWartet() ? intern::KNOPF_FRAGE[intern::knopfArt] : nullptr; }
inline void knopfGedrueckt() { intern::erlaubtArt = intern::knopfArt; intern::erlaubtAb = millis(); intern::knopfArt = intern::K_NICHTS; }

inline void suchen() { intern::suchbar = true; }
inline bool gesucht() { return intern::sucheAn; }
inline void gefunden() { intern::sucheAn = false; }
inline void rufen() { intern::sucheAn = intern::suchbar; }     // jemand sucht ihn über Funk, siehe FlitziSuchruf.h

// Zeigt auf der Startseite eine Karte mit Knopf zu einer eigenen Seite, zum Beispiel aus FlitziListe.h
inline void verweis(const char* text, const char* pfad, const char* info) { intern::verweisText = text; intern::verweisInfo = info; intern::verweisPfad = pfad; }

// Schatzsuche: Karte „Wo liegt der Schatz?“ mit dem Ort und einem Feld für eine Koordinate. Ruft FlitziSchatz.h auf.
// da: 1 = Ort bekannt, 0 = noch keiner, -1 = Karte weg. neuerSchatz() ist einmal true, wenn jemand einen Ort eingegeben hat.
inline void schatz(int da, double lat = 0, double lon = 0) {
  if (!intern::sperre) return;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::schatzLat = lat; intern::schatzLon = lon; intern::schatzDa = da;
  if (da < 0) intern::schatzNeu = false;
  xSemaphoreGive(intern::sperre);
}
inline bool neuerSchatz(double& lat, double& lon) {
  if (!intern::schatzNeu) return false;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  lat = intern::wunschLat; lon = intern::wunschLon; intern::schatzNeu = false;
  xSemaphoreGive(intern::sperre);
  return true;
}

// Zeigt auf der Startseite „Flitzi-Freunde“ mit der Zahl der getroffenen Flitzis. Ruft FlitziFreunde.h auf.
inline void freunde(int zahl) { intern::freundeZahl = zahl; }

// Zeigt unter „Einstellen“ das Feld für den Namen vom Flitzi. nummer steht da, solange er keinen hat. Ruft FlitziFreunde.h auf, auch schon vor start().
inline void heisst(const String& name, const String& nummer) {
  if (intern::sperre) xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::flitziName = name; intern::flitziNummer = nummer;
  if (intern::sperre) xSemaphoreGive(intern::sperre);
}

// Der Flitzi-Code für den Kopf oben auf den Seiten. Ruft FlitziFreunde.h auf, auch schon vor start(). Danach nur aus der Handy-Seite heraus
inline void siehtAus(const String& code) { intern::aussehen = code; }

// Zeigt auf der Startseite „Eure Abzeichen“. hat: ein Bit für jedes Abzeichen aus FlitziAbzeichen.h.
inline void abzeichen(uint64_t hat) { intern::abzeichenHat = hat; intern::abzeichenDa = true; }

// Nummer des gewählten Knopfs, von 0 an gezählt.
inline int gewaehlt() { return intern::wahlNr; }
inline bool getippt() { bool war = intern::wahlGetippt; intern::wahlGetippt = false; return war; }
// Lieblinge: Nur die stehen gleich da, der Rest hinter „Alle zeigen“. Ein Bit pro Text, nie 0. neueLieblinge(): true, wenn jemand sie geändert hat.
inline void lieblinge(uint64_t bits) {
  if (!intern::sperre) return;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::lieb = bits;
  xSemaphoreGive(intern::sperre);
}
inline bool neueLieblinge(uint64_t& bits) {
  if (!intern::liebNeu) return false;
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::liebNeu = false; bits = intern::lieb;
  xSemaphoreGive(intern::sperre);
  return true;
}
inline void waehle(int nr) { intern::wahlNr = nr; }   // am Startknopf umgeschaltet: die Seite zeigt es mit

// Schreibt eine Nachricht unter „Flitzi sagt“ (die neueste steht oben).
inline void sage(const String& text) {
  using namespace intern;
  if (!sperre) return;
  xSemaphoreTake(sperre, portMAX_DELAY);
  int weg = 0;                                         // steht der Satz schon da, rückt er nur nach oben
  while (weg < nachrichtenAnzahl && nachrichten[weg] != text) weg++;
  bool neu = weg == nachrichtenAnzahl;
  for (int i = weg < MAX_NACHRICHTEN ? weg : MAX_NACHRICHTEN - 1; i > 0; i--) nachrichten[i] = nachrichten[i - 1];
  nachrichten[0] = text;
  if (neu && nachrichtenAnzahl < MAX_NACHRICHTEN) nachrichtenAnzahl++;
  xSemaphoreGive(sperre);
}

}  // namespace FlitziWeb
