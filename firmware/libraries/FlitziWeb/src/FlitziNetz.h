// FlitziNetz: das Logbuch auf Flitzi selbst, auf Wunsch die Fahrten auf flitzi.fun und neue Firmware von dort
//
//   #include <FlitziNetz.h>
//   FlitziNetz::start(LittleFS, "/fahrten.txt");      // in setup(), vor FlitziWeb::start()
//   FlitziNetz::lage(stehtStill, groesseDerDatei);    // in loop()
//   if (FlitziNetz::wartet()) FlitziNetz::ja();       // wenn jemand den Startknopf drückt
//
// http://192.168.4.1/logbuch zeigt dasselbe Logbuch wie flitzi.fun, ganz ohne Internet.
//
// Von allein schickt Flitzi nichts. Erst wenn ihr auf http://192.168.4.1/netz euer WLAN zu Hause und auf /netz/fahrten ein
// Zahlenpasswort eintragt und am Startknopf bestätigt, bekommt er eine zufällige Flitzi-Nummer. Danach schickt
// er neue Fahrten selbst, wenn er zu Hause steht und gerade kein Handy verbunden ist. Kein Name, keine E-Mail.
// Die Gegenstelle ist server/flitzi_sammler.py.
//
// Neue Firmware: Kennt Flitzi euer WLAN, schaut er einmal nach dem Einschalten auf flitzi.fun/firmware/neu.json nach.
// Er sagt nur Bescheid. Aufgespielt wird erst, wenn ihr es auf /update antippt und am Startknopf bestätigt. Größe und
// Prüfsumme müssen stimmen. Startet die neue Firmware nicht richtig, soll nach dem nächsten Einschalten wieder die alte
// laufen. Selbst gebaute Firmware (Build 0) schaut nicht von allein nach. Solange laedt() nicht -1 ist, darf loop() nichts anderes tun.
//
// Im WLAN zu Hause wechselt Flitzis eigenes WLAN den Kanal, ein verbundenes Handy fliegt dann kurz raus.
// Darum verbindet er sich nur zum Schicken und trennt sich gleich wieder.
//
// Wer will, schaltet auf /netz „Handy-Seite im WLAN zu Hause“ ein: Dann bleibt er verbunden, solange er wach ist oder jemand die Seite
// offen hat, und ist dort unter http://flitzi.local erreichbar. Firmware-Dateien nimmt er so nicht an, und Befehle
// von fremden Webseiten lehnt er ab, siehe wache().
//
// Startbild: Uhrzeit und Wetter holt er im WLAN von flitzi.fun. Die Uhrzeit steht in jeder Antwort. Das Wetter gibt es nur, wenn ihr
// es auf /netz einschaltet: Dann schickt er seinen letzten Ort mit, auf etwa 10 km gerundet und ohne Flitzi-Nummer.
// Ein zweites WLAN, zum Beispiel der Hotspot vom Handy, nimmt er nur dafür und für alles, was ihr selbst antippt.
#pragma once
#include <FlitziStartbild.h>
#include <FlitziWetter.h>
#include <FlitziWeb.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <SHA2Builder.h>
#include <esp_ota_ops.h>
#include <vector>
#include "FlitziFahrten.h"

#ifndef FLITZI_SERVER
#define FLITZI_SERVER "https://flitzi.fun"
#endif

// Neue Firmware gilt erst als gut, wenn loop() ein paar Sekunden gelaufen ist, siehe lage()
extern "C" bool verifyRollbackLater() { return true; }

namespace FlitziNetz {
namespace intern {

static const size_t FAHRT_MAX = 1000000;               // größer nimmt der Server nicht
static const unsigned long MINUTE = 60000UL;

// Gemessen wird die vergangene Zeit, nicht ein Termin: Ein alter Termin gälte nach knapp 25 Tagen ohne Neustart wieder als Zukunft.
struct Wartezeit {
  unsigned long seit, dauer;
  void beginne(unsigned long d) { seit = millis(); dauer = d; }
  bool vorbei() const { return millis() - seit >= dauer; }
};

struct Auftrag { String art, wlan, wlanPw, pin, id; };

static SemaphoreHandle_t sperre = nullptr;             // für die Texte hier
static SemaphoreHandle_t dateiSperre = nullptr;        // solange eine Fahrt gelesen wird, darf niemand die Datei löschen
static Preferences ablage;
static fs::FS* dateien = nullptr;
static String pfad, wlan, wlanPw, id, schluessel, meldung;
static Auftrag wartend, auftrag;                       // wartend: noch nicht am Startknopf bestätigt
static volatile bool fragt = false, arbeitet = false, ruhig = false, sucht = false;
static volatile size_t ende = 0;                       // so weit ist die Datei fertig geschrieben
static size_t gesendetBis = 0;                         // bis hierher hat er alles angeboten
static int gesendet = 0;                               // so viele davon hat flitzi.fun angenommen
static std::vector<uint32_t> nurHier;                  // hier beginnen die Fahrten, die flitzi.fun nicht nimmt: Es gibt sie nur auf Flitzi
static unsigned long fragtSeit = 0;
static Wartezeit sendePause = {0, MINUTE};            // vorher schickt er nichts von allein
static String neu;                                     // „Version 1.0, Build 370 vom 26.12.2026“, wenn es auf flitzi.fun etwas Neueres gibt
static bool nachgesehen = false;                       // einmal nach jedem Einschalten
static volatile bool daheim = false, wach = true;      // daheim: auf Wunsch auch im WLAN zu Hause erreichbar
static volatile unsigned long besuch = 0;              // zuletzt hat jemand von dort die Seite geöffnet
static bool mdns = false;
static String wlan2, wlan2Pw;                          // der Hotspot vom Handy
static volatile bool amHotspot = false;                // fürs Zeichen oben auf dem Display
static volatile bool wetterAn = false;
static volatile int ortBreite = 9999, ortLaenge = 9999;   // letzter GPS-Ort in Zehntelgrad, 9999: noch keiner
static volatile int himmel = -1, grad = 0;
static FlitziWetter::Verlauf verlaeufe[2];             // zwei, damit die Aufgabe den einen füllt, während der andere gezeichnet wird
static volatile int verlaufNr = 0;
static uint32_t gemerktAb = 0;                         // die Vorhersage in der Ablage beginnt mit dieser Stunde
static volatile unsigned long wetterSeit = 0, wetterAb = 20000;   // seit wann das Wetter gilt, ab wann er wieder fragen darf
static unsigned long wetterPause = 10 * MINUTE;
static volatile FlitziWetter::Weg wetterWeg = FlitziWetter::KEINER;   // wo er beim Wetterholen gerade ist, für das Display
static volatile unsigned long wetterWegSeit = 0;
inline void wegIst(FlitziWetter::Weg w) { wetterWegSeit = millis(); wetterWeg = w; }
static volatile uint32_t zeitNeu = 0, zeitMs = 0;      // Uhrzeit aus dem Internet, noch nicht abgeholt
static volatile bool zeitDa = false;
static volatile int prozent = -1;                      // so weit ist die neue Firmware geladen

struct Halt {                                          // sperrt bis zum Ende des Blocks
  SemaphoreHandle_t s;
  Halt(SemaphoreHandle_t s) : s(s) { xSemaphoreTake(s, portMAX_DELAY); }
  ~Halt() { xSemaphoreGive(s); }
};

inline void sagen(const String& t) { Halt h(sperre); meldung = t; }

inline String feld(const String& json, const char* name) {   // "name": "wert" aus der Antwort des Servers
  int a = json.indexOf(String("\"") + name + "\"");
  if (a < 0) return "";
  a = json.indexOf('"', json.indexOf(':', a));
  int b = json.indexOf('"', a + 1);
  return a < 0 || b < 0 ? String() : json.substring(a + 1, b);
}

inline bool nurZiffern(const String& s) {
  for (size_t i = 0; i < s.length(); i++) if (s[i] < '0' || s[i] > '9') return false;
  return true;
}

inline bool verbinde(const String& name, const String& pw) {
  if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == name && name == wlan && pw == wlanPw) return true;   // ist noch da
  amHotspot = name == wlan2 && name != wlan;
  WiFi.persistent(false);                              // steht schon in der Ablage
  WiFi.setHostname("flitzi");
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(name.c_str(), pw.length() ? pw.c_str() : nullptr);
  for (int i = 0; i < 80 && WiFi.status() != WL_CONNECTED && !(i > 24 && WiFi.status() == WL_NO_SSID_AVAIL); i++) vTaskDelay(pdMS_TO_TICKS(250));
  return WiFi.status() == WL_CONNECTED;
}
inline void trenne() {
  if (mdns) { MDNS.end(); mdns = false; }
  WiFi.disconnect(); WiFi.mode(WIFI_AP);
}

// Darf er im WLAN zu Hause bleiben? Wer die Seite offen hat, dem läuft er nicht weg, auch wenn er einschläft.
// Im Klassen-Modus nie: Zu Hause funkt er auf einem anderen Kanal, und der Empfangs-Flitzi hört ihn nicht.
inline bool bleibt() { return FlitziWeb::intern::forschTeam <= 0 && daheim && wlan.length() && (wach || (besuch && millis() - besuch < MINUTE)); }
inline void bleibeDa() {
  if (!bleibt() || WiFi.status() != WL_CONNECTED || WiFi.SSID() != wlan) return trenne();   // am Hotspot bleibt er nie
  if (!mdns && (mdns = MDNS.begin("flitzi"))) MDNS.addService("http", "tcp", 80);
}

// Eine Leitung zum Server. Das Zertifikat wird geprüft, sonst könnte sich jemand dazwischensetzen.
struct Leitung {
  NetworkClientSecure sicher;
  HTTPClient http;
  String antwort;
  Leitung() { sicher.useBuiltinCACertBundle(); http.setReuse(true); http.setConnectTimeout(15000); http.setTimeout(30000); static const char* koepfe[] = {"Date"}; http.collectHeaders(koepfe, 1); }
  void uhrzeit() { uint32_t z = FlitziStartbild::ausKopf(http.header("Date").c_str()); if (z) { zeitMs = millis(); zeitNeu = z; zeitDa = true; } }
  int schicke(const char* weg, const String& text, File* datei = nullptr, size_t groesse = 0) {
    antwort = "";
    if (!http.begin(sicher, String(FLITZI_SERVER) + weg)) return -1;
    http.addHeader("X-Flitzi", id.length() ? id : String("neu"));
    if (schluessel.length()) http.addHeader("Authorization", "Bearer " + schluessel);
    http.addHeader("Content-Type", datei ? "text/plain" : "application/json");
    int code = datei ? http.sendRequest("POST", datei, groesse) : http.POST(text);
    if (code > 0) { antwort = http.getString(); uhrzeit(); }
    http.end();
    return code;
  }
  int wetter(const String& wo) {                       // ohne Nummer und Schlüssel: Der Server weiß nicht, welcher Flitzi fragt
    antwort = "";
    if (!http.begin(sicher, String(FLITZI_SERVER) + "/api/wetter")) return -1;
    http.addHeader("X-Flitzi", "wetter");
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(wo);
    if (code > 0) { antwort = http.getString(); uhrzeit(); }
    http.end();
    return code;
  }
  int hole(const char* weg) {                          // eine kleine Datei lesen, ohne Nummer und Schlüssel
    antwort = "";
    if (!http.begin(sicher, String(FLITZI_SERVER) + weg)) return -1;
    int code = http.GET();
    if (code == 200 && http.getSize() > 0 && http.getSize() < 2000) antwort = http.getString();
    if (code > 0) uhrzeit();
    http.end();
    return code;
  }
  String fehler(int code) {
    String t = code > 0 ? feld(antwort, "fehler") : String();
    return t.length() ? t : String("Flitzis Sammelstelle antwortet gerade nicht. Ich versuche es später noch einmal.");
  }
};

inline uint64_t gemeldet = 0;                          // diese Abzeichen kennt flitzi.fun schon
inline Wartezeit abzeichenPause = {0, 0};
inline bool abzeichenNeu() { return FlitziWeb::intern::abzeichenDa && (FlitziWeb::intern::abzeichenHat & ~gemeldet); }
inline bool abzeichenOffen() { return abzeichenNeu() && abzeichenPause.vorbei(); }
inline void vonVorn() { gesendetBis = 0; gesendet = 0; nurHier.clear(); }
inline void merkeStand() {
  ablage.putUInt("bis", gesendetBis); ablage.putInt("zahl", gesendet);
  if (!nurHier.empty()) ablage.putBytes("nurhier", nurHier.data(), nurHier.size() * sizeof nurHier[0]);
  else if (ablage.isKey("nurhier")) ablage.remove("nurhier");
}
inline void ladeStand() {
  gesendetBis = ablage.getUInt("bis", 0); gesendet = ablage.getInt("zahl", 0);
  if (!ablage.isKey("nurhier")) return;
  nurHier.resize(ablage.getBytesLength("nurhier") / sizeof nurHier[0]);
  ablage.getBytes("nurhier", nurHier.data(), nurHier.size() * sizeof nurHier[0]);
}

inline void sendeFahrten(Leitung& l) {
  int neu = 0;
  while (ruhig && !FlitziWeb::intern::fahrtenLoeschen) {
    int code = 0;
    bool lesefehler = false;
    {
      Halt h(dateiSperre);
      size_t bis = ende, a = 0, b = 0;
      if (gesendetBis > bis) { Halt h(sperre); vonVorn(); }
      File f = dateien->open(pfad, "r");
      if (!f) break;
      bool gefunden = FlitziFahrten::naechsteFahrt(f, gesendetBis, bis, a, b, &lesefehler);
      if (!gefunden && !lesefehler) { f.close(); break; }   // alles geschickt
      if (gefunden && b - a > FAHRT_MAX) code = 413;
      else if (gefunden && f.seek(a)) code = l.schicke("/api/fahrten", "", &f, b - a);
      else lesefehler = true;                          // der Stand bleibt, beim nächsten Mal noch einmal
      f.close();
      if (code == 200 || code == 201 || code == 400 || code == 413) {   // angekommen, oder der Server kann nichts damit anfangen
        Halt h(sperre);                                // stand() liest die Liste vielleicht gerade
        gesendetBis = b;
        if (code < 300) gesendet++; else nurHier.push_back(a);
        merkeStand();
      }
    }
    if (code == 200 || code == 201) { neu++; continue; }
    if (code == 400 || code == 413) { FlitziWeb::sage("Eine Fahrt konnte ich nicht ins Internet schicken, es gibt sie nur auf Flitzi."); continue; }
    if (code == 401) {                                 // auf flitzi.fun gelöscht oder mit einem anderen Flitzi verbunden
      { Halt h(sperre); id = ""; schluessel = ""; ablage.remove("id"); ablage.remove("key"); }
      sagen("Auf flitzi.fun gibt es diesen Flitzi nicht mehr. Richtet ihn neu ein, wenn ihr wollt.");
    } else sagen(lesefehler ? String("Ich kann eine Fahrt gerade nicht lesen. Ich versuche es später noch einmal.") : l.fehler(code));
    sendePause.beginne(30 * MINUTE);
    return;
  }
  if (abzeichenOffen()) {                              // auch die von gelöschten Fahrten; der Server behält jedes, das er einmal bekam
    uint64_t alle = FlitziWeb::intern::abzeichenHat;
    int code = l.schicke("/api/abzeichen", "{\"abzeichen\":" + String((unsigned long long)alle) + "}");
    if (code == 200) { gemeldet = alle; ablage.putULong64("abz64", alle); }
    else {                                             // nicht schlimm, später noch einmal
      abzeichenPause.beginne(60 * MINUTE);
      return sagen("Die Abzeichen kommen auf flitzi.fun gerade nicht an. Ich versuche es später noch einmal.");
    }
  }
  if (neu) FlitziWeb::sage(neu == 1 ? String("1 Fahrt nach flitzi.fun geschickt.") : String(neu) + " Fahrten nach flitzi.fun geschickt.");
  sagen(!ruhig ? String("Ihr fahrt gerade. Den Rest schicke ich später.") : nurHier.empty() ? String("Alles geschickt.") : String("Fertig."));
}

// Liegt auf flitzi.fun etwas Neueres? Die Antwort bleibt in l.antwort stehen.
inline bool siehNach(Leitung& l, bool leise) {
  int code = l.hole("/firmware/neu.json");
  String build = feld(l.antwort, "build"), text = "Version " + feld(l.antwort, "version") + ", Build " + build + " vom " + feld(l.antwort, "datum");
  bool gut = code == 200 && build.length() && build.length() < 7 && nurZiffern(build) && text.length() < 60;
  if (code == 200 || code == 404) nachgesehen = true;
  if (!gut) {
    if (!leise) sagen(code == 200 || code == 404 ? "Auf flitzi.fun liegt gerade keine neue Firmware." : "flitzi.fun antwortet gerade nicht. Versucht es später noch einmal.");
    return false;
  }
  bool neuer = build.toInt() > FLITZI_BUILD, erstesMal;
  { Halt h(sperre); erstesMal = neuer && !neu.length(); neu = neuer ? text : String(); }
  if (!leise) sagen(!neuer ? "Flitzi hat schon die neueste Firmware." : FLITZI_BUILD ? "Es gibt neue Firmware." : "Gerade läuft euer selbst gebautes Programm. Auf flitzi.fun liegt eine fertige Firmware.");
  if (erstesMal) FlitziWeb::sage("Es gibt neue Firmware für mich!");
  return neuer;
}

// Liest genau n Bytes. readBytes() bricht bei verschlüsselten Leitungen schon ab, wenn gerade nichts da ist. Kurze Lücken
// sind aber normal, darum wartet er bis zu 30 Sekunden auf mehr.
template <class C> size_t lies(C& von, uint8_t* wohin, size_t n) {
  size_t da = 0;
  for (unsigned long seit = millis(); da < n && millis() - seit < 30000;) {
    int r = von.available() > 0 ? von.read(wohin + da, n - da) : 0;
    if (r > 0) { da += r; seit = millis(); }
    else if (!von.connected()) break;
    else vTaskDelay(pdMS_TO_TICKS(5));
  }
  return da;
}

// Lädt die neue Firmware in den zweiten Speicherbereich. Die alte bleibt liegen und startet, bis alles geprüft ist.
inline void spieleAuf(Leitung& l) {
  if (!siehNach(l, false)) return;
  String datei = feld(l.antwort, "datei"), soll = feld(l.antwort, "sha256");
  size_t groesse = feld(l.antwort, "groesse").toInt(), da = 0;
  bool gut = datei.endsWith(".bin") && soll.length() == 64 && groesse > 100000;
  for (size_t i = 0; i < datei.length(); i++) gut &= isalnum((unsigned char)datei[i]) || datei[i] == '-' || (datei[i] == '.' && i);
  if (!gut || !l.http.begin(l.sicher, String(FLITZI_SERVER) + "/firmware/" + datei)) return sagen("Mit der neuen Firmware stimmt etwas nicht. Flitzi lässt sie lieber liegen.");
  gut = l.http.GET() == 200 && l.http.getSize() == (int)groesse;
  if (!gut || !Update.begin(groesse, U_FLASH)) { l.http.end(); return sagen("Die neue Firmware lässt sich gerade nicht laden. Versucht es später noch einmal."); }
  sagen("Ich lerne Neues! Bitte nicht ausschalten.");
  std::unique_ptr<uint8_t[]> stueck(new uint8_t[4096]);
  SHA256Builder summe;
  summe.begin();
  NetworkClient* von = l.http.getStreamPtr();
  while (gut && da < groesse) {
    size_t n = std::min((size_t)4096, groesse - da);
    gut = lies(*von, stueck.get(), n) == n && (da || FlitziWeb::intern::istFlitziFirmware(stueck.get(), n)) && Update.write(stueck.get(), n) == n;
    if (gut) { summe.add(stueck.get(), n); da += n; prozent = da * 100ULL / groesse; }
    vTaskDelay(1);
  }
  l.http.end();
  summe.calculate();
  if (gut && summe.toString().equalsIgnoreCase(soll) && Update.end()) {   // erst Update.end() stellt auf die neue um
    sagen("Fertig! Flitzi startet neu.");
    vTaskDelay(pdMS_TO_TICKS(1500));
    ESP.restart();
  }
  if (Update.isRunning()) Update.abort();
  sagen(gut ? "Die neue Firmware kam nicht heil an. Es läuft weiter die alte." : "Beim Laden ging bei " + String(da * 100ULL / groesse) + " % etwas schief. Es läuft weiter die alte Firmware. Stellt Flitzi näher ans WLAN und versucht es noch einmal.");
}

inline bool ortDa() { return ortBreite != 9999; }
inline String zehntel(int w) { return String(w / 10.0f, 1); }

// Wetter und Uhrzeit. Ohne Ort oder ohne euer Ja fragt er nur nach der Uhrzeit.
// Die Vorhersage übersteht einen Neustart: Unterwegs gibt es kein WLAN, um sie neu zu holen.
// Abgelegt wird nur, wenn sie mit einer neuen Stunde beginnt, das schont den Speicher.
inline void merkeVerlauf(const FlitziWetter::Verlauf& v) {
  if (!v.n || v.ab == gemerktAb) return;
  if (ablage.putBytes("verlauf", &v, sizeof v) == sizeof v) gemerktAb = v.ab;
}
inline void ladeVerlauf() {
  FlitziWetter::Verlauf& v = verlaeufe[verlaufNr];
  bool gut = ablage.getBytesLength("verlauf") == sizeof v && ablage.getBytes("verlauf", &v, sizeof v) == sizeof v
             && v.n >= 7 && v.n <= FlitziWetter::STUNDEN;
  if (gut) gemerktAb = v.ab; else v = FlitziWetter::Verlauf();
}
inline void vergissVerlauf() {
  if (ablage.isKey("verlauf")) ablage.remove("verlauf");
  gemerktAb = 0;
}
inline bool wetterFrisch() { return wetterAn && wetterSeit && millis() - wetterSeit < 240 * MINUTE; }

inline bool holeWetter(Leitung& l) {
  bool mit = wetterAn && ortDa();
  int code = l.wetter(mit ? "{\"lat\":" + zehntel(ortBreite) + ",\"lon\":" + zehntel(ortLaenge) + "}" : String("{}"));
  String h = feld(l.antwort, "himmel"), g = feld(l.antwort, "grad");
  bool gut = code == 200 && h.length() == 1 && nurZiffern(h) && g.length() && g.length() < 4;
  if (gut) {
    himmel = h.toInt(); grad = g.toInt(); wetterSeit = millis() | 1;
    int nr = 1 - verlaufNr;
    FlitziWetter::lies(verlaeufe[nr], feld(l.antwort, "ab").c_str(), feld(l.antwort, "grade").c_str(), feld(l.antwort, "bilder").c_str(), feld(l.antwort, "druck").c_str());
    verlaufNr = nr;                                    // ein alter Server schickt keinen Verlauf, dann ist n = 0
    merkeVerlauf(verlaeufe[nr]);
  }
  return mit ? gut : code > 0;
}

inline void mache(Auftrag t) {
  if (t.art == "vergiss2") {
    Halt h(sperre);
    ablage.remove("wlan2"); ablage.remove("wlan2pw");
    wlan2 = wlan2Pw = ""; meldung = "Flitzi hat das zweite WLAN vergessen.";
    return;
  }
  if (t.art == "wlan2") {                              // nicht gleich ausprobieren: Das Handy kann meist nicht beides, Hotspot sein und bei Flitzi
    Halt h(sperre);
    wlan2 = t.wlan; wlan2Pw = t.wlanPw;
    ablage.putString("wlan2", wlan2); ablage.putString("wlan2pw", wlan2Pw);
    wetterAb = millis() + MINUTE / 2; wetterPause = 10 * MINUTE;
    meldung = "Gemerkt. Schaltet jetzt den Hotspot ein. Findet Flitzi „" + wlan + "“ nicht, nimmt er „" + wlan2 + "“.";
    return;
  }
  if (t.art == "wetterAus") {
    wetterAn = false; ablage.putBool("wetter", false); himmel = -1; wetterSeit = 0; vergissVerlauf();
    return sagen("Ausgeschaltet. Flitzi zeigt nur noch Uhrzeit und Datum.");
  }
  if (t.art == "wetterAn") { wetterAn = true; ablage.putBool("wetter", true); }
  if (t.art == "vergiss") {                            // nur das WLAN, die Flitzi-Nummer bleibt
    Halt h(sperre);
    for (const char* k : {"wlan", "wlanpw", "wlan2", "wlan2pw", "daheim"}) ablage.remove(k);
    wlan = wlanPw = wlan2 = wlan2Pw = neu = ""; daheim = false;
    meldung = "Flitzi hat euer WLAN vergessen.";
    return;
  }
  if (t.art == "schluss") {                            // nur die Flitzi-Nummer, das WLAN bleibt
    Halt h(sperre);
    for (const char* k : {"id", "key", "bis", "zahl", "nurhier"}) ablage.remove(k);
    id = schluessel = ""; vonVorn();
    meldung = "Flitzi schickt nichts mehr. Eure Fahrten auf flitzi.fun könnt ihr dort löschen.";
    return;
  }
  if (t.art == "daheim") { daheim = true; ablage.putBool("daheim", true); besuch = millis() | 1; }
  bool neuesWlan = t.wlan.length(), leise = t.art == "nachsehen" || t.art == "besuch" || t.art == "senden0" || t.art == "wetter", laden = t.art == "laden";
  if (laden && !ruhig) return sagen("Flitzi hat gerade zu tun. Beendet Fahrt oder Spiel und versucht es noch einmal.");
  if (laden) prozent = 0;                              // ab jetzt wartet loop()
  String name = neuesWlan ? t.wlan : wlan, pw = neuesWlan ? t.wlanPw : wlanPw;
  if (!leise) sagen("Ich verbinde mich mit eurem WLAN …");
  const bool wetterHolen = t.art == "wetter" || t.art == "wetterAn";
  if (wetterHolen) wegIst(FlitziWetter::SUCHT);
  bool nurHeim = neuesWlan || t.art == "nachsehen" || t.art == "besuch" || t.art == "daheim" || t.art == "senden0" || !wlan2.length();
  if (!verbinde(name, pw) && (nurHeim || !verbinde(wlan2, wlan2Pw))) {
    trenne();
    if (t.art != "wetter") sendePause.beginne(10 * MINUTE);
    if (wetterHolen) wegIst(FlitziWetter::OHNE_WLAN);
    prozent = -1;
    if (t.art == "daheim") sagen("Eingeschaltet. Gerade komme ich nicht ins WLAN „" + name + "“, ich versuche es später noch einmal.");
    else if (t.art == "wetterAn") sagen("Eingeschaltet. Gerade komme ich nicht ins WLAN, ich versuche es später noch einmal.");
    else if (!leise) sagen("Ich komme nicht ins WLAN „" + name + "“. Stimmt das Passwort? Flitzi kann nur 2,4 GHz, kein 5 GHz.");
    return;
  }
  if (neuesWlan) {
    Halt h(sperre);
    wlan = name; wlanPw = pw;
    ablage.putString("wlan", wlan); ablage.putString("wlanpw", wlanPw);
  }
  if (t.art == "daheim" || t.art == "besuch") {
    bleibeDa();
    if (t.art == "daheim") sagen(mdns ? "Geschafft! In „" + name + "“ bin ich jetzt unter flitzi.local zu finden." : "Eingeschaltet.");
    return;
  }
  std::unique_ptr<Leitung> l(new Leitung());           // groß, gehört nicht auf den Stapel
  if (wetterHolen) {
    wegIst(FlitziWetter::HOLT);
    bool da = holeWetter(*l);
    wegIst(da ? FlitziWetter::KEINER : FlitziWetter::OHNE_ANTWORT);
    if (da) wetterPause = 10 * MINUTE;
    if (!leise) sagen(!ortDa() ? "Eingeschaltet. Geht einmal mit Flitzi nach draußen, dann weiß er, wo er ist." : da ? "Eingeschaltet. Das Wetter ist da!" : "Eingeschaltet. Das Wetter kommt gerade nicht an, ich versuche es später noch einmal.");
    l.reset();
    return bleibeDa();
  }
  bool gut = true;
  if (t.pin.length()) {
    sagen("Ich melde mich auf flitzi.fun …");
    String p = "{\"pin\":\"" + t.pin + "\"";
    bool neuDa = t.art == "neu";
    if (neuDa && t.id.length()) p += ",\"id\":\"" + t.id + "\"";
    int code = l->schicke(!neuDa ? "/api/pin" : t.id.length() ? "/api/verbinden" : "/api/neu", p + "}");
    gut = code == 200 || code == 201;
    if (!gut) sagen(l->fehler(code));
    else if (neuDa) {
      String i = feld(l->antwort, "id"), k = feld(l->antwort, "schluessel");
      gut = i.length() && k.length();
      if (!gut) sagen(l->fehler(0));
      else {
        Halt h(sperre);
        id = i; schluessel = k; vonVorn();
        ablage.putString("id", id); ablage.putString("key", schluessel); merkeStand();
        gemeldet = 0; ablage.putULong64("abz64", 0); ablage.putUInt("abz", 0);
        FlitziWeb::sage("Unsere Flitzi-Nummer ist " + id + ".");
      }
    }
  }
  if (t.art == "pruefen") siehNach(*l, false);
  else if (laden) { spieleAuf(*l); prozent = -1; }
  else {
    if (gut && id.length() && (!leise || t.art == "senden0")) { sagen("Ich schicke die Fahrten …"); sendeFahrten(*l); }
    if (gut && !id.length() && neuesWlan) siehNach(*l, false);
    else if (gut && FLITZI_BUILD && !nachgesehen) siehNach(*l, true);
  }
  if (gut && t.art == "pin") sagen("Das neue Zahlenpasswort gilt.");
  l.reset();
  bleibeDa();
}

inline bool etwasOffen() { return ende > gesendetBis; }

// Ein Durchgang der Aufgabe: eine offene Frage verfallen lassen, einen Auftrag erledigen oder von allein schicken
inline void schritt() {
  Auftrag t;
  {
    Halt h(sperre);
    if (fragt && millis() - fragtSeit > MINUTE) { fragt = false; wartend = Auftrag(); meldung = "Niemand hat den Startknopf gedrückt. Bitte noch einmal."; }
    t = auftrag; auftrag = Auftrag();
    if (!t.art.length() && id.length() && wlan.length() && (etwasOffen() || abzeichenOffen()) && ruhig && !WiFi.softAPgetStationNum()
        && sendePause.vorbei()) { t.art = "senden0"; sendePause.beginne(MINUTE); }
    static unsigned long schauAb = 2 * MINUTE;         // klappt es nicht, erst nach 6 Stunden wieder: draußen gibt es das WLAN nicht
    if (!t.art.length() && FLITZI_BUILD && !nachgesehen && wlan.length() && ruhig && !fragt && !WiFi.softAPgetStationNum()
        && (long)(millis() - schauAb) > 0) { t.art = "nachsehen"; schauAb = millis() + 360 * MINUTE; }
    bool alt = wetterAn && ortDa() && (!wetterSeit || millis() - wetterSeit > 45 * MINUTE);
    if (!t.art.length() && wlan.length() && (alt || !zeitDa) && wach && ruhig && !fragt && !WiFi.softAPgetStationNum()
        && (long)(millis() - wetterAb) > 0) { t.art = "wetter"; wetterAb = millis() + wetterPause; wetterPause = std::min(wetterPause * 2, 60 * MINUTE); }   // unterwegs immer seltener
    // Bleiben: nur im Stehen verbinden und nicht, wenn ein Handy in Flitzis WLAN ist, es flöge sonst kurz raus
    static unsigned long hinAb = MINUTE / 2;           // klappt es nicht, erst nach 5 Minuten wieder, nach dem Aufwachen sofort
    static bool schlief = false;
    if (!wach) schlief = true; else if (schlief) { schlief = false; hinAb = millis(); }
    if (!t.art.length() && WiFi.getMode() == WIFI_AP && bleibt() && ruhig && !fragt && !WiFi.softAPgetStationNum()
        && (long)(millis() - hinAb) > 0) { t.art = "besuch"; hinAb = millis() + 5 * MINUTE; }
    arbeitet = t.art.length();
  }
  if (arbeitet) { mache(t); arbeitet = false; }
  else if (WiFi.getMode() == WIFI_AP_STA && !sucht) bleibeDa();   // eingeschlafen, abgeschaltet oder weggefahren: Schluss
}

// Kommt die Anfrage aus dem WLAN zu Hause und nicht aus Flitzis eigenem?
inline bool vonDaheim(WebServer& s) { return WiFi.getMode() == WIFI_AP_STA && s.client().localIP() != WiFi.softAPIP(); }

// Dort surfen die Geräte auch im Internet. Eine fremde Webseite könnte versuchen, über so ein Gerät Flitzi etwas zu befehlen.
// Darum gilt nur, was an seine eigene Adresse geht und von seiner eigenen Seite kommt.
inline bool wache(WebServer& s, Middleware::Callback weiter) {
  if (!vonDaheim(s)) return weiter();
  String host = s.hostHeader(), nur = host, von = s.header("Origin");
  if (nur.endsWith(":80")) nur.remove(nur.length() - 3);
  nur.toLowerCase();
  if (!daheim || (nur != WiFi.localIP().toString() && !nur.endsWith(".local"))) {
    s.send(403, "text/plain; charset=utf-8", "Flitzi ist hier nur unter flitzi.local zu erreichen.");
    return true;
  }
  if (von.length() && !von.equalsIgnoreCase("http://" + host)) { s.send(403, "text/plain; charset=utf-8", "Das kam nicht von Flitzis Seite."); return true; }
  besuch = millis() | 1;
  return weiter();
}

inline void aufgabe(void*) { for (;;) { schritt(); vTaskDelay(pdMS_TO_TICKS(250)); } }

inline String stand() {                                // für /netz und die Startseite; Passwörter kommen hier nie vor
  Halt h(sperre);
  using FlitziWeb::intern::json;
  int alle = FlitziWeb::intern::fahrtenAnzahl, hier = std::min((int)nurHier.size(), alle);
  return "{\"orden\":" + String(abzeichenNeu() ? "true" : "false") + ",\"id\":" + json(id) + ",\"wlan\":" + json(wlan) + ",\"fahrten\":" + String(alle) + ",\"gesendet\":" + String(std::min(gesendet, alle - hier)) + ",\"nurHier\":" + String(hier)
       + ",\"fragt\":" + (fragt ? "true" : "false") + ",\"arbeitet\":" + (arbeitet || auftrag.art.length() ? "true" : "false") + ",\"meldung\":" + json(meldung)
       + ",\"daheim\":" + (daheim ? "true" : "false") + ",\"ip\":" + json(mdns ? WiFi.localIP().toString() : String())
       + ",\"wlan2\":" + json(wlan2) + ",\"wetter\":" + (wetterAn ? "true" : "false") + ",\"ort\":" + (ortDa() ? "true" : "false")
       + ",\"handy\":" + (WiFi.softAPgetStationNum() ? "true" : "false") + ",\"neu\":" + json(neu) + ",\"laedt\":" + String(prozent) + ",\"version\":" + json(FlitziWeb::intern::VERSION) + "}";
}
inline String fuerStatus() { return ",\"netz\":" + stand(); }

static const char NETZ_HTML[] PROGMEM = R"html(
<style>
label{display:block;font-weight:700;margin:12px 0 4px}input[type=password],select{width:100%;min-height:52px;border:3px solid #dbe6f2;border-radius:14px;padding:8px 14px;font-size:20px;font-weight:700;color:#1b2a4a;background:#fff}
input[type=text]{margin:0}.haken{display:flex;gap:12px;align-items:flex-start;font-weight:600;margin:18px 0}.haken input{width:28px;height:28px;flex:none;margin:0}
.zweit{background:#fff;color:#1b2a4a;border:3px solid #1b2a4a;margin-top:12px}#frage{background:#ffc24b;border-color:#ffc24b}#frage h2{font-size:24px}progress{width:100%;height:26px;accent-color:#ff7a2f}
</style>
<main>
<section class="karte" id="frage" hidden><h2>Jetzt am Flitzi bestätigen!</h2><p>Drückt einmal auf seinen Startknopf. So weiß Flitzi, dass ihr es seid.</p></section>
<section class="karte" id="meldungKarte" hidden aria-live="polite"><h2>Flitzi sagt</h2><p id="meldung"></p><p class="klein" id="weg" hidden>Das Handy verliert jetzt kurz die Verbindung. Wechselt es das WLAN, dann verbindet es wieder mit „Flitzi“ und öffnet diese Seite noch einmal.</p></section>
<section class="karte" id="kenntKarte" hidden><h2>Euer WLAN zu Hause</h2><p class="ok" style="margin:0 0 8px" id="kennt"></p>
<p class="klein">Darüber holt er die Uhrzeit und neue Firmware. Fahrten schickt er nur, wenn ihr das bei „Fahrten“ einrichtet.</p>
<details><summary>Anderes WLAN</summary><form data-art="wlan"><label for="wlan2">Name eures WLANs</label><input type="text" id="wlan2" name="wlan" maxlength="32" autocomplete="off" autocapitalize="none" required><label for="pw2">WLAN-Passwort</label><input type="password" id="pw2" name="wlanpw" maxlength="63" autocomplete="off"><button class="zweit">Speichern</button></form></details>
<details><summary>WLAN vergessen</summary><p class="klein">Dann holt Flitzi keine neue Firmware mehr und schickt nichts. Fahrten und Flitzi-Nummer bleiben.</p><form data-art="vergiss"><button class="zweit">Flitzi soll es vergessen</button></form></details></section>
<section class="karte" id="wlanKarte" hidden><h2>Euer WLAN zu Hause</h2><p>Damit holt sich Flitzi neue Firmware selbst. Fahrten schickt er so noch keine.</p><button type="button" class="zweit" id="suche">WLANs suchen</button>
<form data-art="wlan"><label for="wlan1">Name eures WLANs</label><input type="text" id="wlan1" name="wlan" maxlength="32" autocomplete="off" autocapitalize="none" required><select id="netze" aria-label="Gefundene WLANs" hidden style="margin-top:8px"></select><label for="pw1">WLAN-Passwort</label><input type="password" id="pw1" name="wlanpw" maxlength="63" autocomplete="off"><button style="margin-top:14px">Verbinden</button></form><p class="klein">Wenn ihr ein Gäste-WLAN habt, nehmt das. Flitzi kann nur 2,4 GHz.</p></section>
<section class="karte" id="daheim" hidden><details class="fach"><summary><span><h2>Handy-Seite im WLAN zu Hause</h2><span class="klein" id="daheimStand"></span></span></summary><p id="daheimText"></p>
<p class="klein" id="daheimTipp">Alle in diesem WLAN können Flitzis Seite dann öffnen, eure Fahrten sehen und sie löschen. In vielen Gäste-WLANs klappt es nicht.</p>
<button type="button" class="zweit" id="daheimAn">Einschalten</button></details></section>
<section class="karte" id="wetter" hidden><details class="fach"><summary><span><h2>Wetter</h2><span class="klein" id="wetterStand"></span></span></summary><p>Liegt Flitzi still, zeigt er Uhrzeit und Datum. Wenn ihr wollt, auch das Wetter. Mehr davon seht ihr in der Aktivität „Wetter“.</p>
<p class="klein" id="wetterTipp">Dafür schickt er seinen letzten GPS-Ort an flitzi.fun, auf etwa 10 km gerundet und ohne Flitzi-Nummer. Wir speichern den Ort nicht dauerhaft. Ob das Wetter an ist, entscheiden die Eltern.</p>
<p class="klein" id="wetterOrt">Flitzi weiß noch nicht, wo er ist. Geht einmal mit ihm nach draußen, bis er Satelliten findet.</p>
<button type="button" class="zweit" id="wetterKnopf">Einschalten</button><p class="klein">Wetterdaten: MET Norway, CC BY 4.0</p></details></section>
<section class="karte" id="zweites" hidden><details class="fach"><summary><span><h2>Zweites WLAN für unterwegs</h2><span class="klein" id="zweitesStand"></span></span></summary><p id="zweitesText"></p>
<details id="zweitesNeu"><summary>Hotspot eintragen</summary><form data-art="wlan2"><label for="wlan3">Name des Hotspots</label><input type="text" id="wlan3" name="wlan" maxlength="32" autocomplete="off" autocapitalize="none" required><label for="pw3">Passwort</label><input type="password" id="pw3" name="wlanpw" maxlength="63" autocomplete="off"><button class="zweit">Merken</button></form></details>
<p class="klein">Flitzi holt damit Uhrzeit und Wetter und lädt, was ihr selbst antippt. Er kann nur 2,4 GHz. Manche Handys brauchen dafür im Hotspot-Menü „Kompatibilität maximieren“, und dieses Menü muss beim Verbinden offen bleiben.</p>
<form data-art="vergiss2" id="zweitesWeg" hidden><button class="zweit">Hotspot vergessen</button></form></details></section>
<section class="karte" id="da" hidden><h2>Eure Flitzi-Nummer</h2><div class="nummer" id="id"></div>
<button type="button" class="zweit" id="kopieren">Nummer kopieren</button>
<p>Mit dieser Nummer und eurem Zahlenpasswort seht ihr eure Fahrten auf <b>flitzi.fun</b> unter „Mein Flitzi“.</p>
<p class="klein" id="gesendet"></p><button type="button" id="senden">Jetzt schicken</button>
<details><summary>Zahlenpasswort ändern</summary><form data-art="pin"><label for="pin2">Neues Zahlenpasswort, 6 bis 12 Ziffern</label><input type="text" id="pin2" name="pin" inputmode="numeric" pattern="[0-9]{6,12}" maxlength="12" autocomplete="off" required><button class="zweit">Ändern</button></form></details>
<details><summary>Nichts mehr schicken</summary><p class="klein">Flitzi vergisst seine Nummer und schickt nichts mehr. Euer WLAN kennt er weiter. Schreibt die Nummer auf, falls ihr ihn später wieder verbinden wollt. Eure Fahrten auf flitzi.fun löscht ihr dort.</p><form data-art="schluss"><button class="zweit">Nichts mehr schicken</button></form></details></section>
<section class="karte" id="neu" hidden><h2>Fahrten auf flitzi.fun ansehen</h2>
<p>Das Logbuch auf Flitzi geht immer, auch ohne Internet. Wenn ihr wollt, schickt Flitzi neue Fahrten zusätzlich selbst nach flitzi.fun. Er braucht dafür keinen Namen und keine E-Mail.</p>
<div id="erst" hidden><p><b>Dafür muss Flitzi zuerst euer WLAN zu Hause kennen.</b></p><a class="knopfLink" href="/netz">Internet verbinden</a></div>
<form data-art="neu" id="neuForm"><label for="pin">Denkt euch ein Zahlenpasswort aus, 6 bis 12 Ziffern</label><input type="text" id="pin" name="pin" inputmode="numeric" pattern="[0-9]{6,12}" maxlength="12" autocomplete="off" required>
<p class="klein">Schreibt es auf. Wer es kennt und eure Flitzi-Nummer weiß, sieht eure Fahrten.</p>
<details><summary>Flitzi hatte schon eine Nummer</summary><label for="alt">Alte Flitzi-Nummer</label><input type="text" id="alt" name="id" maxlength="12" placeholder="ABCD-2345" autocomplete="off"><p class="klein">Dann oben das alte Zahlenpasswort eintragen.</p></details>
<label class="haken"><input type="checkbox" name="ja" value="1" required><span>Ich bin ein Elternteil und einverstanden: Flitzi schickt unsere Fahrten mit Uhrzeit und genauem Weg und unsere Abzeichen an flitzi.fun. Dort sieht sie, wer Flitzi-Nummer und Zahlenpasswort kennt. Wir können jederzeit alles löschen und Flitzi wieder trennen.</span></label>
<p class="klein">Mehr dazu steht auf <b>flitzi.fun/datenschutz.html</b>. Zum Lesen braucht das Handy Internet, also am besten vorher anschauen.</p>
<button>Fahrten schicken</button></form></section>
</main>
<script>
const $=i=>document.getElementById(i);let vorher="",an=false,wt=false;const F=location.pathname=="/netz/fahrten";   // zwei Seiten aus einem Stück: das WLAN und die Fahrten
function zeig(s){$("da").hidden=!F||!s.id;$("neu").hidden=!F||!!s.id;$("erst").hidden=!!s.wlan;$("neuForm").hidden=!s.wlan;$("kenntKarte").hidden=F||!s.wlan;$("wlanKarte").hidden=F||!!s.wlan;$("kennt").textContent="Flitzi kennt „"+s.wlan+"“.";if($("id").textContent!==s.id)$("id").textContent=s.id;$("frage").hidden=!s.fragt;
$("meldungKarte").hidden=!s.meldung||s.fragt;$("meldung").textContent=s.meldung;$("weg").hidden=!s.arbeitet;
const h=s.nurHier||0,alle=s.gesendet+h>=s.fahrten;
$("gesendet").textContent=(!s.fahrten?"Noch keine Fahrt gespeichert.":alle&&h?s.gesendet+" von "+s.fahrten+" Fahrten geschickt."+(s.orden?" Neue Abzeichen warten noch.":""):alle?s.orden?"Alle Fahrten sind geschickt. Neue Abzeichen warten noch.":"Alle Fahrten sind geschickt.":!s.wlan?s.gesendet+" von "+s.fahrten+" Fahrten geschickt. Flitzi kennt gerade kein WLAN. Tragt es unter „Einstellen“ bei „Internet verbinden“ ein.":s.gesendet+" von "+s.fahrten+" Fahrten geschickt. "+(s.handy?"Trennt das Handy kurz von Flitzis WLAN: Dann schickt er den Rest von selbst, sobald er in „"+s.wlan+"“ steht. Oder tippt auf „Jetzt schicken“.":"Den Rest schickt Flitzi, sobald er in „"+s.wlan+"“ steht."))+(h?" "+(h==1?"Eine Fahrt nimmt flitzi.fun nicht an. Es gibt sie":h+" Fahrten nimmt flitzi.fun nicht an. Es gibt sie")+" nur auf Flitzi.":"");
$("wetter").hidden=$("zweites").hidden=F||!s.wlan;$("wetterKnopf").textContent=s.wetter?"Ausschalten":"Einschalten";wt=s.wetter;$("wetterStand").textContent=s.wetter?"An":"Aus";$("daheimStand").textContent=s.daheim?"An":"Aus";$("zweitesStand").textContent=s.wlan2?"Flitzi kennt „"+s.wlan2+"“":"Noch keins eingetragen";$("wetterTipp").hidden=s.wetter;$("wetterOrt").hidden=s.ort;$("zweitesWeg").hidden=!s.wlan2;$("zweitesText").textContent=s.wlan2?"Flitzi kennt auch „"+s.wlan2+"“.":"Merkt sich Flitzi den Hotspot eures Handys, holt er sich auch unterwegs Uhrzeit und Wetter.";
$("daheim").hidden=F||!s.wlan;$("daheimTipp").hidden=s.daheim;$("daheimAn").textContent=s.daheim?"Ausschalten":"Einschalten";an=s.daheim;
$("daheimText").textContent=!s.daheim?"Dann öffnet ihr Flitzis Seite auch in „"+s.wlan+"“ und müsst das WLAN nicht mehr wechseln. Das geht, solange Flitzi wach ist.":s.ip?"Hier ist Flitzi jetzt zu finden: http://flitzi.local. Klappt das nicht, nehmt http://"+s.ip+".":"Eingeschaltet. Flitzi geht in „"+s.wlan+"“, sobald er wach ist, still steht und kein Handy mit seinem eigenen WLAN verbunden ist. Dann findet ihr ihn unter http://flitzi.local.";
document.querySelectorAll("main button").forEach(b=>b.disabled=s.arbeitet||s.fragt);
if(s.fragt&&vorher!=="f")scrollTo({top:0,behavior:"smooth"});vorher=s.fragt?"f":""}
async function stand(){const ab=performance.now();try{const s=await(await fetch("/netz/stand",{cache:"no-store"})).json();if(!veraltet(ab))zeig(s)}catch(e){$("weg").hidden=false}}
async function tun(d){document.querySelectorAll("main button").forEach(b=>b.disabled=true);try{const r=await tipp(fetch("/netz/tun",{method:"POST",body:d}));if(!r.ok)alert(await r.text())}catch(e){}setTimeout(stand,260)}
document.querySelectorAll("form").forEach(f=>f.onsubmit=e=>{e.preventDefault();document.activeElement.blur();const d=new URLSearchParams(new FormData(f));d.set("art",f.dataset.art);tun(d)});
$("kopieren").onclick=e=>kopiere(e.currentTarget,$("id"));
$("senden").onclick=()=>tun(new URLSearchParams({art:"senden"}));
$("daheimAn").onclick=()=>tun(new URLSearchParams({art:an?"daheimAus":"daheim"}));
$("wetterKnopf").onclick=()=>tun(new URLSearchParams({art:wt?"wetterAus":"wetterAn"}));
$("suche").onclick=async()=>{const b=$("suche"),n=$("netze");b.disabled=true;b.textContent="Flitzi schaut sich um …";try{const l=await(await fetch("/netz/suche")).json();
n.replaceChildren(new Option(l.length?"Bitte wählen":"Keins gefunden",""),...l.map(w=>new Option(w,w)));n.hidden=false}catch(e){}b.disabled=false;b.textContent="WLANs suchen"};
$("netze").onchange=e=>{if(e.target.value)$("wlan1").value=e.target.value};
stand();setInterval(stand,1500);
</script>)html";

inline void tunSeite() {
  WebServer& s = FlitziWeb::intern::server;
  auto nein = [&](const char* t) { s.send(400, "text/plain; charset=utf-8", t); };
  Auftrag t;
  t.art = s.arg("art");
  bool neu = t.art == "neu", pin = t.art == "pin", w2 = t.art == "wlan2", w = t.art == "wlan" || w2;
  Halt h(sperre);
  if (arbeitet || auftrag.art.length()) return nein("Moment, Flitzi ist noch beschäftigt.");
  if (t.art == "senden") {
    if (!id.length()) return nein("Flitzi hat noch keine Nummer.");
    abzeichenPause.beginne(0);                         // von Hand: auch die Abzeichen sofort noch einmal
    auftrag = t;
    s.send(204);
    return;
  }
  bool laden = t.art == "laden";
  if (t.art == "pruefen" || laden) {
    if (!wlan.length()) return nein("Flitzi kennt euer WLAN noch nicht.");
    if (laden && !ruhig) return nein("Flitzi hat gerade zu tun. Beendet Fahrt oder Spiel und versucht es noch einmal.");
    if (!laden) { auftrag = t; s.send(204); return; }
  }
  if (t.art == "daheimAus") { daheim = false; ablage.putBool("daheim", false); meldung = "Ausgeschaltet. Flitzi ist nur noch in seinem eigenen WLAN zu erreichen."; s.send(204); return; }
  if (t.art == "daheim" && !wlan.length()) return nein("Flitzi kennt euer WLAN noch nicht.");
  if (t.art == "wetterAus") { auftrag = t; s.send(204); return; }   // Ausschalten geht ohne Knopf
  if ((w2 || t.art == "wetterAn") && !wlan.length()) return nein("Tragt zuerst euer WLAN zu Hause ein.");
  if (!neu && !pin && !w && !laden && t.art != "daheim" && t.art != "wetterAn" && t.art != "vergiss" && t.art != "vergiss2" && t.art != "schluss") return nein("Das kenne ich nicht.");
  if (pin && !id.length()) return nein("Flitzi hat noch keine Nummer.");
  if (neu && s.arg("ja") != "1") return nein("Erst muss ein Elternteil den Haken setzen.");
  if (neu && !wlan.length()) return nein("Flitzi kennt euer WLAN noch nicht.");
  if (neu) { t.wlan = wlan; t.wlanPw = wlanPw; }
  if (w) {
    t.wlan = s.arg("wlan"); t.wlanPw = s.arg("wlanpw");
    if (!t.wlanPw.length() && t.wlan == wlan) t.wlanPw = wlanPw;   // kennt er schon
    if (!t.wlan.length() || t.wlan.length() > 32 || t.wlanPw.length() > 63 || (t.wlanPw.length() && t.wlanPw.length() < 8)) return nein("WLAN-Name oder Passwort stimmt nicht. Das Passwort hat 8 bis 63 Zeichen.");
    if (w2 && t.wlan == wlan) return nein("Das ist schon euer WLAN zu Hause.");
  }
  if (neu || pin) {
    t.pin = s.arg("pin");
    if (t.pin.length() < 6 || t.pin.length() > 12 || !nurZiffern(t.pin)) return nein("Das Zahlenpasswort braucht 6 bis 12 Ziffern.");
  }
  if (neu) {
    String alt = s.arg("id");
    for (size_t i = 0; i < alt.length() && i < 20; i++) if (isalnum((unsigned char)alt[i])) t.id += (char)toupper(alt[i]);
  }
  wartend = t; fragt = true; fragtSeit = millis(); meldung = "";
  s.send(204);
}

inline void sucheSeite() {                             // Namen der WLANs in der Nähe, das stärkste zuerst
  String s = "[";
  if (!arbeitet) {
    sucht = true;
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n && i < 15; i++) {
      String w = FlitziWeb::intern::json(WiFi.SSID(i));
      if (w.length() > 2 && s.indexOf(w) < 0 && !WiFi.SSID(i).startsWith(FLITZI_WLAN_NAME)) { if (s.length() > 1) s += ","; s += w; }
    }
    WiFi.scanDelete();
    if (!arbeitet && WiFi.status() != WL_CONNECTED) WiFi.mode(WIFI_AP);
    sucht = false;
  }
  FlitziWeb::intern::server.send(200, "application/json", s + "]");
}

// Beim ersten Mal: Der letzte Ort steht vielleicht schon im Logbuch, dann muss er nicht erst nach draußen.
inline void merkeOrt(float b, float l) {
  if (fabsf(b) > 90 || fabsf(l) > 180 || (fabsf(b) < 0.1f && fabsf(l) < 0.1f)) return;
  if (ortDa() && fabsf(b * 10 - ortBreite) < 0.7f && fabsf(l * 10 - ortLaenge) < 0.7f) return;   // schont den Speicher
  ortBreite = lroundf(b * 10); ortLaenge = lroundf(l * 10);
  ablage.putInt("breite", ortBreite); ablage.putInt("laenge", ortLaenge);
}
inline void ausLogbuch() {
  File f = dateien->open(pfad, "r");
  if (!f) return;
  if (f.size() > 6000) f.seek(f.size() - 6000);
  float b = 0, l = 0, nb, nl; char zeile[80]; int n;
  while ((n = f.readBytesUntil('\n', zeile, sizeof zeile - 1)) > 0 || f.available()) {
    zeile[n] = 0;
    if (sscanf(zeile, "P,%*d,%f,%f,", &nb, &nl) == 2) { b = nb; l = nl; }
  }
  f.close();
  merkeOrt(b, l);
}

}  // namespace intern

inline void start(fs::FS& dateisystem, const char* pfad) {
  using namespace intern;
  if (sperre) return;
  sperre = xSemaphoreCreateMutex();
  dateiSperre = xSemaphoreCreateMutex();
  dateien = &dateisystem; intern::pfad = pfad;
  ablage.begin("netz", false);
  wlan = ablage.getString("wlan", ""); wlanPw = ablage.getString("wlanpw", "");
  id = ablage.getString("id", ""); schluessel = ablage.getString("key", "");
  ladeStand(); gemeldet = ablage.getULong64("abz64", ablage.getUInt("abz", 0));
  daheim = ablage.getBool("daheim", false);
  wlan2 = ablage.getString("wlan2", ""); wlan2Pw = ablage.getString("wlan2pw", "");
  wetterAn = ablage.getBool("wetter", false);
  if (wetterAn) ladeVerlauf();
  ortBreite = ablage.getInt("breite", 9999); ortLaenge = ablage.getInt("laenge", 9999);
  if (!ortDa()) ausLogbuch();
  WebServer& s = FlitziWeb::intern::server;
  static const char* koepfe[] = {"Origin"};
  s.collectHeaders(koepfe, 1);
  s.addMiddleware(wache);
  s.on("/update", HTTP_POST, [] { FlitziWeb::intern::server.send(403, "text/plain; charset=utf-8", "Das geht nur in Flitzis eigenem WLAN. Verbindet das Handy mit „Flitzi“."); }, [] {}).setFilter(vonDaheim);
  FlitziFahrten::seiten();
  s.on("/netz", HTTP_GET, [] { FlitziWeb::intern::sendeSeite("Internet verbinden", false, NETZ_HTML); });
  s.on("/netz/fahrten", HTTP_GET, [] { FlitziWeb::intern::sendeSeite("Fahrten auf flitzi.fun", false, NETZ_HTML); });
  s.on("/netz/stand", HTTP_GET, [] { FlitziWeb::intern::server.sendHeader("Cache-Control", "no-store"); FlitziWeb::intern::server.send(200, "application/json", stand()); });
  s.on("/netz/tun", HTTP_POST, tunSeite);
  s.on("/netz/suche", HTTP_GET, sucheSeite);
  FlitziWeb::intern::mehrStatus = fuerStatus;
  xTaskCreatePinnedToCore(aufgabe, "FlitziNetz", 12288, nullptr, 1, nullptr, 0);
}

// In jedem loop(): Steht Flitzi still (keine Fahrt, keine Suche)? Und wie groß ist die fertige Datei?
inline void lage(bool still, size_t groesse, bool wach = true) {
  intern::ende = groesse; intern::ruhig = still; intern::wach = wach;
  static unsigned long seit = millis() | 1;            // loop() läuft seit 5 Sekunden: Diese Firmware darf bleiben
  if (seit && (long)(millis() - seit) > 5000L) { seit = 0; esp_ota_mark_app_valid_cancel_rollback(); }
}

// Wo sind wir? Er merkt sich nur den Ort auf etwa 10 km genau, für das Wetter.
inline void ort(float breite, float laenge) { intern::merkeOrt(breite, laenge); }
// Uhrzeit aus dem Internet (UTC), einmal nach jeder Antwort, sonst 0. ms: wann sie ankam
inline uint32_t zeit(uint32_t& ms) { uint32_t z = intern::zeitNeu; ms = intern::zeitMs; intern::zeitNeu = 0; return z; }
inline void zeitBekannt() { intern::zeitDa = true; }   // das GPS weiß sie schon
// Das Wetter: bis 4 Stunden nach dem Holen das geholte, danach die Vorhersage für diese Stunde, solange sie reicht.
// utc: die Uhrzeit, 0 heißt unbekannt. So bleibt es auch ohne WLAN und nach einem Neustart zu sehen.
inline FlitziStartbild::Wetter wetter(uint32_t utc) {
  if (intern::wetterFrisch()) return {(int)intern::himmel, (int)intern::grad};
  const FlitziWetter::Verlauf& v = intern::verlaeufe[intern::verlaufNr];
  const uint32_t stunde = utc >= v.ab ? (utc - v.ab) / 3600 : v.n;
  if (!intern::wetterAn || !utc || stunde >= (uint32_t)v.n) return {(int)FlitziStartbild::KEINS, 0};
  return {(int)v.bild[stunde], (int)v.grad[stunde]};
}
// Für die Aktivität „Wetter“: die nächsten Stunden, n = 0 heißt keine. Ob sie noch reichen, sagt FlitziWetter::fehlt.
inline const FlitziWetter::Verlauf& verlauf() {
  static const FlitziWetter::Verlauf keiner = {};
  return intern::wetterAn ? intern::verlaeufe[intern::verlaufNr] : keiner;
}
// Ist das Wetter nicht mehr frisch, fragt er bald nach.
inline void wetterBald() {
  static unsigned long zuletzt = 0;
  if (intern::wetterFrisch() || (zuletzt && millis() - zuletzt < 2 * intern::MINUTE)) return;
  zuletzt = millis() | 1; intern::wetterAb = millis(); intern::wetterPause = 10 * intern::MINUTE;
}
// Was zeigt das Display beim Wetterholen? Solange ein Handy in Flitzis WLAN ist, fragt er nicht, es flöge sonst raus.
// Ist es weg, fragt er von selbst: wetterAb ist dann schon vorbei.
inline FlitziWetter::Weg wetterWeg() {
  const FlitziWetter::Weg w = intern::wetterWeg;
  if (w == FlitziWetter::SUCHT || w == FlitziWetter::HOLT) return w;
  return WiFi.softAPgetStationNum() ? FlitziWetter::HANDY : w;
}
inline int wetterWegSekunden() { return (millis() - intern::wetterWegSeit) / 1000; }
inline void wetterNochmal() { intern::wegIst(FlitziWetter::KEINER); intern::wetterPause = 10 * intern::MINUTE; intern::wetterAb = millis(); }
inline bool wetterAn() { return intern::wetterAn; }
// Es warten Fahrten, aber ein Handy in Flitzis WLAN hält ihn auf
inline bool handyHaeltAuf() { return intern::id.length() && intern::wlan.length() && intern::etwasOffen() && WiFi.softAPgetStationNum(); }
inline bool hatWlan() { return intern::wlan.length(); }
inline bool ortDa() { return intern::ortDa(); }
inline float breite() { return intern::ortBreite / 10.0f; }
inline float laenge() { return intern::ortLaenge / 10.0f; }

// Neue Firmware kommt gerade: Prozent, sonst -1
// welches WLAN oben auf dem Display steht: F Flitzis eigenes, H zu Hause, HS Hotspot
inline const char* zeichen() { return WiFi.status() != WL_CONNECTED ? "F" : intern::amHotspot ? "HS" : "H"; }
inline int laedt() { return intern::prozent; }

inline bool beschaeftigt() { return intern::arbeitet; }  // er ist gerade im WLAN zu Hause
inline bool wartet() { return intern::fragt; }          // Flitzi wartet auf den Startknopf
inline void ja() {
  intern::Halt h(intern::sperre);
  if (!intern::fragt) return;
  intern::auftrag = intern::wartend; intern::wartend = intern::Auftrag(); intern::fragt = false;
}

// Zum Löschen der Fahrten: nur wenn dateiFrei() true liefert, danach geloescht() und dateiFertig().
inline bool dateiFrei() { return xSemaphoreTake(intern::dateiSperre, 0) == pdTRUE; }
inline void dateiFertig() { xSemaphoreGive(intern::dateiSperre); }
inline void geloescht() { intern::Halt h(intern::sperre); intern::ende = 0; intern::vonVorn(); intern::merkeStand(); }
// Eine einzelne Fahrt von a bis b ist aus der Datei verschwunden: Alles dahinter rutscht nach vorn.
inline void geloescht(size_t a, size_t b) {
  using namespace intern;
  Halt h(sperre);
  ende = ende - (b - a);
  if (a >= gesendetBis) return;
  gesendetBis -= b - a;
  auto hier = std::find(nurHier.begin(), nurHier.end(), a);
  if (hier != nurHier.end()) nurHier.erase(hier); else if (gesendet > 0) gesendet--;
  for (uint32_t& anfang : nurHier) if (anfang > a) anfang -= b - a;
  merkeStand();
}

}  // namespace FlitziNetz
