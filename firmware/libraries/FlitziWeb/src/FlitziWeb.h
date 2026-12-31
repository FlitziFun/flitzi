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

namespace FlitziWeb {

namespace intern {

static const int MAX_WERTE = 8;
static const int MAX_NACHRICHTEN = 6;

// Handys öffnen gern Verbindungen auf Vorrat und schicken erst einmal nichts. Der Server kann nur eine zur Zeit bedienen
// und würde bis zu 5 Sekunden auf sie warten: Dann tut sich beim Tippen nichts. Darum warten sie hier, bis sie etwas sagen.
class Server : public WebServer {
 public:
  using WebServer::WebServer;
 protected:
  NetworkClient& acceptClient() override {
    for (int i = 0; i < 4; i++) {
      if (!_server.hasClient()) break;
      int frei = 0;
      for (int k = 0; k < PLAETZE; k++) {
        if (!gast[k]) { frei = k; break; }
        if (millis() - seit[k] > millis() - seit[frei]) frei = k;     // alles voll: Wer am längsten schweigt, geht
      }
      gast[frei] = _server.accept(); seit[frei] = millis();
    }
    int dran = -1;
    for (int k = 0; k < PLAETZE; k++) {
      if (!gast[k]) { gast[k] = NetworkClient(); continue; }          // hat aufgelegt: Platz und Verbindung freigeben
      if (gast[k].available()) { if (dran < 0 || millis() - seit[k] > millis() - seit[dran]) dran = k; }
      else if (millis() - seit[k] > 20000 || !gast[k].connected()) gast[k] = NetworkClient();
    }
    _currentClient = dran < 0 ? NetworkClient() : gast[dran];
    if (dran >= 0) gast[dran] = NetworkClient();
    return _currentClient;
  }
 private:
  static const int PLAETZE = 5;
  NetworkClient gast[PLAETZE];
  unsigned long seit[PLAETZE] = {};
};
static Server server(80);
static volatile bool seiteOffen = false;   // hat schon ein Handy die Startseite geladen?
static SemaphoreHandle_t sperre = nullptr;
static int missionNr = 0;
static String missionTitel;
static bool einfacheSeite = false;       // Mission 9: Tacho ohne Internet und Freunde, siehe einfach()
static String gebaut;
static const char VERSION[] = "Flitzi " FLITZI_VERSION " (Build " FLITZI_TEXT(FLITZI_BUILD) ")";   // so findet sie tools/seite.py in der .bin
static String werteName[MAX_WERTE], werteText[MAX_WERTE];
static int werteAnzahl = 0;
static String nachrichten[MAX_NACHRICHTEN];
static int nachrichtenAnzahl = 0;
static String wahlFrage, wahlTexte;      // Auswahl auf der Startseite, Texte mit | getrennt
static volatile int wahlNr = 0;
static bool wahlBilder = true;
static volatile uint32_t lieb = 0;       // Lieblinge, ein Bit pro Text. 0: gibt es hier nicht, dann stehen immer alle da
static volatile bool liebNeu = false;
static fs::FS* fahrtenFs = nullptr;      // Fahrten-Logbuch, siehe fahrten()
static String fahrtenPfad;
static int fahrtenAnzahl = 0, fahrtenKB = 0;
static volatile bool fahrtenZu = false;  // der Speicher lässt sich nicht öffnen, siehe fahrtenVerschlossen()
static volatile bool fahrtenLoeschen = false, rekordeLoeschen = false;
static String felderText;                // Werte fürs Display, siehe felder()
static volatile bool felderNeu = false, ichNeu = false;
static volatile int alleinArt = -1, alleinAn = 0;   // Flitzi verstecken, siehe neuesAllein()
static volatile int sitzWunsch = -1;     // Trampolin: 0 außen am Rahmen, 1 am Kind, siehe neuerSitz()
static int felderWunsch[5];              // Aktivität, großer Wert, drei kleine
static String ichName, ichWunsch;        // Name und Ton, siehe ich()
static int ichTon = -1, tonWunsch = -1;
static String flitziName, flitziNummer;  // wie der Flitzi selbst heißt, siehe heisst()
static uint8_t schirmBild[1024];         // was gerade auf dem Display steht, siehe schirm()
static volatile int wegNr = -1;          // diese eine Fahrt löschen, siehe wegGewuenscht()
static volatile uint32_t wegZeit = 0;
static const char* volatile wegAntwort = nullptr;   // "": gelöscht, sonst warum nicht
static volatile bool suchbar = false, sucheAn = false;   // „Flitzi suchen“, siehe suchen()
static volatile int schatzDa = -1;           // Schatzsuche: 0 = noch keiner, 1 = Ort bekannt, -1: keine Karte zeigen, siehe schatz()
static volatile bool schatzNeu = false;      // am Handy eingegeben, siehe neuerSchatz()
static double schatzLat = 0, schatzLon = 0, wunschLat = 0, wunschLon = 0;
static const char *verweisText = nullptr, *verweisPfad = nullptr, *verweisInfo = nullptr;   // Knopf zu einer eigenen Seite, siehe verweis()
static String aussehen;                      // Flitzi-Code mit 11 Ziffern, leer: Standard-Kopf oben auf den Seiten, siehe siehtAus()
static volatile int freundeZahl = -1;        // getroffene Flitzis, -1: keine Karte zeigen, siehe freunde()
static volatile uint64_t abzeichenHat = 0;   // ein Bit je Abzeichen; es kommen nur welche dazu
static volatile bool abzeichenDa = false;    // sonst keine Karte zeigen, siehe abzeichen()
static String eingabeFrage, eingabeText;   // Textfeld auf der Startseite, siehe eingabe()
static volatile bool eingabeNeu = false;
static volatile bool fahrtOffen = false;     // solange nimmt Flitzi keine neue Firmware an, siehe fahrtLaeuft()
static bool updatePruefungOk = false;
// Bestätigen am Startknopf, siehe amKnopfErlaubt(). Die Frage steht am Display, solange Flitzi auf den Knopf wartet.
enum KnopfArt : uint8_t { K_NICHTS, K_FIRMWARE, K_FAHRTEN, K_FAHRT, K_REKORDE, K_ARTEN };
static const char* const KNOPF_FRAGE[K_ARTEN] = {nullptr, "Neue Firmware?", "Fahrten weg?", "Fahrt weg?", "Rekorde weg?"};
static volatile bool knopfPflicht = false;
static volatile uint8_t knopfArt = K_NICHTS, erlaubtArt = K_NICHTS;   // danach ist gefragt, das hat der Knopf erlaubt
static volatile unsigned long knopfAb = 0, erlaubtAb = 0;
static const char* const KEIN_KNOPF = "Niemand hat den Startknopf gedrückt. Es ist nichts passiert.";
static String updateFehler;
static String satText;                       // Satelliten für die Werkstatt, siehe satelliten()
static volatile int forschAn = -1, forschTeam = 0, forschNr = -1, forschOhne = 0, forschWert = 0;    // Forscher-Werkzeuge, siehe forschen(). -1: gibt es hier nicht
static volatile int teamWunsch = -1, werkzeugWunsch = -1, ohneWunsch = -1, empfaengerWunsch = -1, drehWunsch = 0;
static volatile int empfaengerCode = 0;      // dorthin gehen die Messwerte, 0: nirgendwohin
static volatile bool empfaengerDa = false;
static String wortWunsch;                    // für den Geheimcode, siehe neuesWort()
static String (*mehrStatus)() = nullptr;     // FlitziNetz hängt hier seinen Stand an, siehe FlitziNetz.h

// Kopf der Startseite und der Werkstatt: Flitzis Kopf, gezeichnet von tools/figur/figur.py (bastler)
static const char FLITZI_SVG[] PROGMEM = R"svg(<svg viewBox="54 14 292 290" width="92" height="92" aria-hidden="true"><rect x="88" y="122" width="224" height="174" rx="26" fill="#eceff4" stroke="#b9c2d2" stroke-width="4"/><circle cx="106" cy="140" r="8" fill="#cbd2de"/><path d="M101 137l10 6" stroke="#7d88a0" stroke-width="3"/><circle cx="106" cy="278" r="8" fill="#cbd2de"/><path d="M101 275l10 6" stroke="#7d88a0" stroke-width="3"/><circle cx="294" cy="140" r="8" fill="#cbd2de"/><path d="M289 137l10 6" stroke="#7d88a0" stroke-width="3"/><circle cx="294" cy="278" r="8" fill="#cbd2de"/><path d="M289 275l10 6" stroke="#7d88a0" stroke-width="3"/><rect x="110" y="150" width="180" height="118" rx="23.6" fill="#05070c"/><path d="M124 185.4q2-18.88 28.8-21.24" stroke="#fff" opacity=".22" stroke-width="5" fill="none" stroke-linecap="round"/><circle cx="164.0" cy="197.2" r="11.8" fill="#fff"/><rect x="156.92" y="190.11999999999998" width="5.31" height="5.31" fill="#05070c"/><circle cx="236.0" cy="197.2" r="11.8" fill="#fff"/><rect x="228.92" y="190.11999999999998" width="5.31" height="5.31" fill="#05070c"/><path d="M165.8 223.16q34.2 37.620000000000005 68.4 0" stroke="#fff" stroke-width="6" fill="none" stroke-linecap="round"/><rect x="60" y="180" width="28" height="54" rx="8" fill="#5b6478"/><path d="M68 192v30M80 192v30" stroke="#8b93a5" stroke-width="4"/><rect x="312" y="180" width="28" height="54" rx="8" fill="#5b6478"/><path d="M320 192v30M332 192v30" stroke="#8b93a5" stroke-width="4"/><path d="M96 126q4-66 104-66t104 66z" fill="#ff7a2f"/><path d="M150 72q-14 22-16 54M200 60v66M250 72q14 22 16 54" stroke="#c9541a" stroke-width="7" fill="none"/><rect x="84" y="118" width="232" height="14" rx="7" fill="#1b2a4a"/><path d="M200 60V38" stroke="#8b93a5" stroke-width="6"/><path d="M176 36a34 34 0 0 1 48 0M186 45a20 20 0 0 1 28 0" stroke="#2f6fd6" stroke-width="5" fill="none" stroke-linecap="round"/><circle cx="200" cy="36" r="0" fill="#ffc24b"/></svg>)svg";

// Oben auf jeder Seite schaut der Flitzi heraus, den sich die Kinder ausgesucht haben. Fehlt avatar.js, bleibt der Standard-Kopf
static const char KOPF_JS[] PROGMEM = R"js(function zeigeKopf(){if(typeof FlitziAvatar=="undefined")return;const z=FlitziAvatar.ausCode(flitziCode),k=document.querySelector("header svg");if(z){k.setAttribute("viewBox","46 -8 308 308");k.innerHTML=FlitziAvatar.kopf(z)}}
zeigeKopf();)js";

static const char STIL[] PROGMEM = R"css(<style>
*{box-sizing:border-box}body{margin:0;font:17px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:#eef5fb;color:#1b2a4a}
header{background:#8ec9f0;padding:16px 80px 16px 20px;display:flex;align-items:center;gap:14px;position:relative}
header h1{margin:0;font-size:28px;line-height:1.1}header p{margin:2px 0 0;font-size:15px;color:#2b3d66}
.zahnrad,.zurueck{position:absolute;top:14px;right:14px;width:52px;height:52px;border-radius:26px;background:#1b2a4a;display:flex;align-items:center;justify-content:center;text-decoration:none;color:#fff;font-size:26px}
main{max-width:640px;margin:auto;padding:18px}
.karte{background:#fff;border:2px solid #dbe6f2;border-radius:18px;padding:16px 18px;margin-bottom:16px}
.karte h2{margin:0 0 8px;font-size:19px}
body[data-r] .zahnrad,body[data-s=gps] .karte:not(#gpsKarte),body[data-s=fw] #gpsKarte{display:none}
[hidden]{display:none!important}.zeile{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:13px 0;border-top:2px solid #dbe6f2;color:#1b2a4a;text-decoration:none}.zeile:first-child{border:0;padding-top:0}.zeile:last-child{padding-bottom:0}.zeile b{font-size:19px}.zeile i{color:#ff7a2f;font:800 34px/1 system-ui}
.uhr{font-size:56px;font-weight:800;line-height:1;letter-spacing:1px}.klein{color:#4a5a78;font-size:15px}
.werte{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:10px}
.wert{background:#eef5fb;border-radius:12px;padding:10px 12px}.wert b{display:block;font-size:26px}
ul{margin:0;padding-left:20px}
button,input{font:inherit}input[type=file]{max-width:100%}
input[type=text]{width:100%;min-height:52px;border:3px solid #dbe6f2;border-radius:14px;padding:8px 14px;margin-bottom:10px;font-size:22px;font-weight:700;color:#1b2a4a}
button{background:#ff7a2f;color:#fff;border:0;border-radius:14px;padding:12px 20px;font-weight:800;min-height:48px;width:100%}
button:disabled{background:#9aa3b5}button,a,summary,label{touch-action:manipulation}button:not(:disabled):active,.zeile:active{filter:brightness(.8);transform:scale(.97)}
.knopfLink{display:block;text-align:center;background:#ff7a2f;color:#fff;border-radius:14px;padding:12px 20px;font-weight:800;text-decoration:none}.hell{background:#fff;color:#1b2a4a;border:3px solid #1b2a4a}
.balken{height:16px;border-radius:8px;background:#dbe6f2;overflow:hidden;margin:12px 0}.balken i{display:block;height:100%;width:0;background:#23995a}
.ok{color:#1d7a3f;font-weight:800}.fehler{color:#c0392b;font-weight:800}
.wahl{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.wahl button{background:#eef5fb;color:#1b2a4a;border:4px solid #dbe6f2;padding:0;overflow:hidden;font-size:18px;hyphens:auto;-webkit-hyphens:auto;overflow-wrap:anywhere}.wahl svg{display:block;width:100%;height:auto}.wahl span{display:block;padding:9px 4px}
.wahl button[aria-pressed=true]{background:#1b2a4a;color:#fff;border-color:#ff7a2f}
.wahl [hidden]{display:none!important}.wahl button{position:relative}#regel{margin:12px 0 0}.sterne button[aria-pressed=true]::after{content:"★";position:absolute;right:6px;top:6px;width:36px;height:36px;border-radius:50%;background:#ffc24b;color:#1b2a4a;font-size:24px;line-height:36px}.paar{display:grid;gap:10px;margin:14px 0 0}
.wahl h3{grid-column:1/-1;margin:12px 0 0}.wahl .breit{grid-column:1/-1}.wahl .breit:has(svg){display:grid;grid-template-columns:1fr 1fr;align-items:center}
#reiter{position:fixed;left:0;right:0;bottom:0;background:#fff;border-top:3px solid #1b2a4a;padding-bottom:env(safe-area-inset-bottom);z-index:5}
#reiter:not([hidden]){display:grid;grid-template-columns:repeat(4,1fr)}#reiter button{background:none;color:#1b2a4a;border-radius:0;padding:8px 2px 7px;font-size:14px;min-height:58px}#reiter svg{display:block;margin:0 auto 2px;width:26px;height:26px;fill:none;stroke:currentColor;stroke-width:2.2;stroke-linecap:round;stroke-linejoin:round}
#reiter button[aria-current=page]{background:#ff7a2f;color:#fff}.nurReiter{display:none}.einfach .nurBoxOs{display:none}.einfach .nurBoxOs+.zeile{border:0;padding-top:0}.einfach #reiter:not([hidden]){grid-template-columns:repeat(3,1fr)}
#band{display:flex;justify-content:space-between;align-items:center;gap:12px;background:#1b2a4a;color:#fff;font-weight:800;padding:4px 8px 4px 20px}#band button{width:auto;background:none;padding:6px 12px;text-decoration:underline}.klasse .nichtKlasse,.klasse #wahlKarte,.klasse #werteKarte,.klasse #sagtKarte{display:none!important}
body[data-r]{padding-bottom:80px}body[data-r] .nurReiter{display:block}body[data-r] .r-uhr,body[data-r=los] .karte:not(.r-los),body[data-r=fahrten] .karte:not(.r-fahrten),body[data-r=freunde] .karte:not(.r-freunde),body[data-r=ein] .karte:not(.r-ein){display:none}
.dreher{display:grid;grid-template-columns:64px 1fr 64px;gap:10px;align-items:center;margin-top:14px;text-align:center;font-size:22px}.dreher[hidden]{display:none}.dreher button{font-size:28px;padding:0;background:#1b2a4a}
.chips{display:flex;flex-wrap:wrap;gap:8px}.chips button{width:auto;min-height:46px;padding:6px 14px;background:#eef5fb;color:#1b2a4a;border:3px solid #dbe6f2}.chips button[aria-pressed=true]{background:#1b2a4a;color:#fff;border-color:#ff7a2f}
#felder{margin-top:10px}#felder summary{font-weight:800;min-height:44px;display:flex;align-items:center;cursor:pointer}#felder summary::before{content:"\25B8";margin-right:10px;color:#ff7a2f;font-size:24px}#felder[open] summary::before{content:"\25BE"}#felder summary::-webkit-details-marker{display:none}
#felder h3,#allein h3,#sitz h3{font-size:17px;margin:16px 0 8px}#schirm{display:block;width:100%;aspect-ratio:2;background:#05070c;border:6px solid #1b2a4a;border-radius:16px;image-rendering:pixelated}
#fahrtenListe{list-style:none;padding:0}#fahrtenListe li{display:flex;align-items:center;gap:10px;border-top:2px solid #dbe6f2;padding:8px 0}#fahrtenListe span{flex:1;min-width:0;line-height:1.3}#fahrtenListe b{display:block}
#fahrtenListe button{width:auto;padding:6px 12px;font-size:15px}.weg{background:#fff;color:#c0392b;border:3px solid #c0392b}
#amKnopf{position:fixed;left:12px;right:12px;top:12px;z-index:9;max-width:520px;margin:0 auto;padding:16px;border-radius:16px;background:#ffc24b;color:#1d2433;font-size:17px;text-align:center;box-shadow:0 6px 20px #0005}#amKnopf b{font-size:21px}
code{background:#eef5fb;border-radius:6px;padding:1px 5px}
.fach{margin:0}.fach>summary{display:flex;align-items:center;min-height:44px;cursor:pointer;list-style:none}.fach>summary::-webkit-details-marker,#dateiFach>summary::-webkit-details-marker{display:none}.fach>summary::before{content:"\25B8";margin-right:10px;color:#ff7a2f;font-size:24px}.fach[open]>summary::before{content:"\25BE"}.fach[open]>summary{margin-bottom:8px}summary h2{margin:0!important}summary .klein{display:block;font-weight:400}#dateiFach:not(.fach)>summary{list-style:none;pointer-events:none}
.leise{background:none;color:#4a5a78;text-decoration:underline;font-weight:700}#wahlKarte.zu>:not(#anderes){display:none}
.wahl.alle{grid-template-columns:repeat(3,1fr);gap:8px}.wahl.alle button{font-size:15px;border-width:3px}.wahl.alle span{padding:6px 2px}.wahl.alle .breit,.wahl.alle .breit:has(svg){grid-column:auto;display:block}
@media (min-width:760px){main:has(.karte:not([hidden])~.karte:not([hidden])){max-width:1100px;columns:2;column-gap:16px}body[data-r] main{max-width:1100px}body[data-r] main,main.zwei{display:grid;grid-template-columns:1fr 1fr;gap:0 16px;align-items:start;max-width:1100px}body[data-r] main>*,main.zwei>*{grid-column:2}body[data-r] #schirmKarte,#live{display:block;grid-column:1;grid-row:1/span 30;position:sticky;top:16px}
.karte{break-inside:avoid}}
@media (min-width:1000px){.paar{grid-template-columns:1fr 1fr}body[data-r=los] .wahl{grid-template-columns:repeat(4,1fr)}body[data-r=los] .wahl button{font-size:15px}body[data-r=los] .wahl .breit,body[data-r=los] .wahl .breit:has(svg){grid-column:auto;display:block}}
#orden{list-style:none;padding:0;margin-top:14px;display:grid;grid-template-columns:repeat(auto-fill,minmax(130px,1fr));gap:18px 10px;text-align:center}
#bild svg{width:100%;max-width:150px;height:auto;display:block;margin:0 auto 10px;border-radius:18px}
#orden svg{width:104px;height:104px;display:block;margin:0 auto 6px}#orden b{display:block;line-height:1.2}#orden span{font-size:14px;line-height:1.3;color:#4a5a78;display:block;margin-top:3px}
#orden li:not(.da) svg{filter:grayscale(1);opacity:.3}#orden li:not(.da) b{color:#4a5a78}
#gpsWerte{grid-template-columns:repeat(3,1fr)}#gpsWerte[hidden]{display:none}#gpsWerte .wert{padding:8px 10px;font-size:15px}
#sats{display:flex;gap:14px;align-items:flex-end;justify-content:center;margin:14px 0 4px}#sats div{flex:1 1 0;min-width:0}#sats p{margin:4px 0 0;text-align:center;font-size:14px;font-weight:800;color:#4a5a78}
#sats svg{display:block;width:100%;height:auto}#sats text{font:700 11px system-ui,sans-serif;fill:#1b2a4a;text-anchor:middle}
#mampf svg{display:block;width:100%;max-width:230px;height:auto;margin:6px auto 0}
.auge{transform-origin:0 197px;animation:blinzeln 4.3s infinite}#kopf{transform-origin:200px 296px}#mund{transform-origin:200px 236px}
#lecker,#baeh,.kr{display:none}.laeuft .kr{display:inline;animation:kruemel 1.2s ease-in infinite}
.laeuft #kopf{animation:kauen .6s ease-in-out infinite}.laeuft #mund{animation:kiefer .6s ease-in-out infinite}
.fertig #mund,.fertig #essen,.fehler #mund{display:none}.fertig #lecker,.fehler #baeh{display:inline}
.fertig svg{animation:huepf .5s ease-out 3}.fehler #kopf{animation:nein .3s 3}
@keyframes blinzeln{0%,94%,100%{transform:scaleY(1)}97%{transform:scaleY(.08)}}
@keyframes kauen{50%{transform:translateY(4px)}}
@keyframes kiefer{50%{transform:scaleY(.45)}}
@keyframes kruemel{0%{opacity:1;transform:none}80%{opacity:1}100%{opacity:0;transform:translate(var(--x),var(--y)) rotate(200deg)}}
@keyframes huepf{50%{transform:translateY(-10px)}}@keyframes nein{25%{transform:rotate(-5deg)}75%{transform:rotate(5deg)}}
@media (prefers-reduced-motion:reduce){#mampf *,#mampf svg{animation:none!important}.laeuft .kr{display:none}}
</style>
<script>
// Ein Tipp zählt sofort: Der Knopf zeigt, dass er gedrückt ist, und ein zweiter Tipp gleich danach macht nichts rückgängig.
(()=>{let alt,ab=0;document.addEventListener("touchstart",()=>{},{passive:true});
document.addEventListener("click",e=>{const b=e.target.closest("button");if(!b||b.closest(".dreher"))return;const t=performance.now();if(b==alt&&t-ab<450){e.preventDefault();e.stopPropagation();return}alt=b;ab=t},true)})();
// Antworten, die Flitzi noch vor dem Tipp losgeschickt hat, zeigen den alten Stand. Die lassen wir weg.
let gilt=0,offen=0;
async function tipp(p){offen++;try{return await p}finally{offen--;gilt=performance.now()+240}}
// Im Box OS gelten Löschen und neue Firmware erst nach einem Druck am Flitzi. Solange steht das groß über der Seite.
async function amKnopf(art,tu){if(!document.body.classList.contains("knopf"))return tu();const k=document.createElement("p"),weg=t=>({text:async()=>t});k.id="amKnopf";k.innerHTML="<b>Jetzt am Flitzi den Startknopf ▶ drücken!</b><br>Er piept und brummt, bis ihr drückt. So weiß Flitzi, dass ihr es seid.";document.body.append(k);
try{const r=await fetch("/knopf",{method:"POST",body:new URLSearchParams({art})});if(!r.ok)throw r;for(;;){await new Promise(f=>setTimeout(f,500));const s=await(await fetch("/knopf",{cache:"no-store"})).text();if(s=="ja")break;if(s!="wartet")throw weg("Niemand hat den Startknopf gedrückt. Es ist nichts passiert.")}}finally{k.remove()}return tu()}
function veraltet(ab){return offen>0||ab<gilt}
// Flitzis Display als Bild: /schirm liefert 128 × 64 Punkte, gepackt wie im Display selbst
async function maleSchirm(leinwand){const r=await fetch("/schirm",{cache:"no-store"});if(!r.ok)throw 0;const p=new Uint8Array(await r.arrayBuffer()),x=leinwand.getContext("2d"),b=x.createImageData(128,64);
for(let i=0;i<8192;i++){const an=p[(i>>10)*128+i%128]>>(i>>7&7)&1;b.data.set(an?[255,255,255,255]:[5,7,12,255],i*4)}x.putImageData(b,0,0)}
const BREIT=matchMedia("(min-width:760px)");   // iPad und größer: Das Display ist immer zu sehen
let liveAus=false;                             // beim Aufspielen neuer Firmware fragt die Seite Flitzi nichts
</script>
)css";

// Das Menü unten im Tacho-Programm. Auf der Startseite schaltet es um, von den Unterseiten führt es dorthin zurück.
static const char REITER_JS[] PROGMEM = R"js(const REITER=[["los","Los","M5 3v18M5 4h13l-3 4 3 4H5"],["fahrten","Fahrten","M12 6c-2-2-5-2-9-2v14c4 0 7 0 9 2 2-2 5-2 9-2V4c-4 0-7 0-9 2zM12 6v14"],["freunde","Freunde","M8 11a3 3 0 1 0 0-6 3 3 0 0 0 0 6zM16 11a3 3 0 1 0 0-6 3 3 0 0 0 0 6zM2 20c0-4 3-6 6-6s6 2 6 6M15 14c4 0 7 2 7 6"],["ein","Einstellen","M19.4 13a7.5 7.5 0 0 0 0-2l2.1-1.6-2-3.5-2.5 1a7.3 7.3 0 0 0-1.7-1L15 3.3h-4l-.4 2.6a7.3 7.3 0 0 0-1.7 1l-2.5-1-2 3.5L6.5 11a7.5 7.5 0 0 0 0 2l-2.1 1.6 2 3.5 2.5-1a7.3 7.3 0 0 0 1.7 1l.4 2.6h4l.4-2.6a7.3 7.3 0 0 0 1.7-1l2.5 1 2-3.5zM13 15.5a3.5 3.5 0 1 1 0-7 3.5 3.5 0 0 1 0 7z"]];if(EINFACH)REITER.splice(2,1);
function reiterKnoepfe(tu){return REITER.map(([r,t,d])=>{const b=document.createElement("button");b.type="button";b.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+d+'"/></svg>'+t;b.onclick=()=>tu(r);return b})})js";
static const char REITER_UNTER[] PROGMEM = R"js(
const reiterLeiste=document.getElementById("reiter");reiterLeiste.append(...reiterKnoepfe(r=>location.href="/#"+r));
reiterLeiste.children[REITER.findIndex(x=>x[0]==reiterLeiste.dataset.an)].setAttribute("aria-current","page");document.body.style.paddingBottom="80px";
// Auf breiten Schirmen steht Flitzis Display auch neben jeder Unterseite
if(BREIT.matches){const m=document.querySelector("main"),k=document.createElement("section");k.className="karte";k.id="live";k.innerHTML='<h2>Das zeigt Flitzi gerade</h2><canvas id="schirm" width="128" height="64" role="img" aria-label="Flitzis Display"></canvas>';m.prepend(k);m.classList.add("zwei");
let holt=false;const male=async()=>{if(holt||liveAus||document.hidden)return;holt=true;try{await maleSchirm(k.lastChild)}catch(e){}holt=false};male();setInterval(male,1000)}
)js";

static const char START_HTML[] PROGMEM = R"html(
<div id="band" role="status" hidden><span id="bandText"></span><button type="button" id="bandAus">ausschalten</button></div>
<main>
<section class="karte r-los" id="neuKarte" hidden style="background:#ffc24b;border-color:#ffc24b"><h2>Es gibt neue Firmware</h2><p id="neuText"></p><a class="knopfLink" style="background:#1b2a4a" href="/update">Ansehen</a></section>
<section class="karte r-los" id="eingabeKarte" hidden><form id="eingabeForm"><h2><label for="eingabe" id="eingabeFrage"></label></h2>
<input type="text" id="eingabe" maxlength="12" autocomplete="off"><button>Flitzi sagen</button></form></section>
<section class="karte r-los nurReiter" id="schirmKarte"><h2>Das zeigt Flitzi gerade</h2><canvas id="schirm" width="128" height="64" role="img" aria-label="Flitzis Display"></canvas>
<div id="allein" hidden><h3>Auf dem Display</h3><div class="chips" id="alleinWahl"></div></div>
<div id="sitz" hidden><h3>Wo sitzt Flitzi?</h3><div class="chips" id="sitzWahl"></div><p class="klein" id="sitzTipp"></p></div>
<details id="felder" hidden><summary>Andere Werte zeigen</summary><h3>Ganz groß</h3><div class="chips" id="haupt"></div><h3>Darunter im Wechsel, bis zu drei</h3><div class="chips" id="neben"></div><button type="button" class="hell" id="felderAlt" style="margin-top:14px">Wie am Anfang</button></details></section>
<section class="karte r-los" id="messKarte" hidden><h2>Was messen wir?</h2><div class="wahl" id="messWahl"></div><p class="klein" id="messText" style="margin:12px 0 0"></p>
<div id="dreher" class="dreher" hidden><button type="button" aria-label="weniger">−</button><b role="status"></b><button type="button" aria-label="mehr">+</button></div>
<form id="wortForm" style="margin-top:14px" hidden><label for="wort" class="klein">Euer geheimes Wort, schon verschoben:</label><input type="text" id="wort" maxlength="24" autocomplete="off" autocapitalize="characters" spellcheck="false" style="margin-top:6px"><button>Losschicken</button><p class="klein" id="wortText" role="status"></p></form></section>
<section class="karte r-los" id="wahlKarte" hidden><button type="button" class="hell" id="anderes" hidden>Etwas anderes machen</button><h2 id="wahlFrage"></h2><p id="liebText" hidden></p><div class="wahl" id="wahl"></div><p class="klein" id="regel" hidden></p><p id="liebKnoepfe" class="paar" hidden><button type="button" class="hell" id="alleZeigen"></button><button type="button" class="hell" id="liebWahl"></button></p></section>
<section class="karte r-freunde" id="verweisKarte" hidden><h2 id="verweisText"></h2><p class="klein" id="verweisInfo"></p><a class="knopfLink" id="verweisLink">Öffnen</a></section>
<section class="karte r-los" id="schatzKarte" hidden><h2>Wo liegt der Schatz?</h2><p class="klein" id="schatzText"></p>
<div id="schatzDa" hidden><button type="button" id="schatzZeig" class="hell">Ort zeigen (nicht spicken!)</button>
<div id="schatzOrt" style="margin-top:10px" hidden><input type="text" id="schatzHat" readonly aria-label="Koordinate vom Schatz"><a class="knopfLink hell" id="schatzMaps" target="_blank" rel="noopener">In Google Maps öffnen</a><p class="klein">Dafür braucht das Handy Internet.</p></div></div>
<form id="schatzForm" style="margin-top:14px"><label for="schatzEin"><b>Koordinate eingeben</b></label>
<input type="text" id="schatzEin" placeholder="48.13743, 11.57549" autocomplete="off" style="font-size:18px;margin-top:6px"><button>Als Schatz merken</button><p id="schatzSagt" class="klein" role="status"></p></form>
<details class="klein"><summary>So geht es mit Google Maps</summary>Lange auf den Ort tippen, bis die rote Nadel erscheint. Die zwei Zahlen antippen oder kopieren und hier einfügen. Macht das, bevor ihr das Handy mit Flitzi verbindet.</details>
<p class="klein">Der Pfeil zeigt immer geradeaus zum Ziel. Straßen, Zäune und Wasser kennt Flitzi nicht: Geht bei neuen Orten mit einem Erwachsenen.</p></section>
<section class="karte r-freunde" id="freundeKarte" hidden><h2>Flitzi-Freunde</h2><p class="klein" id="freundeText"></p><a class="knopfLink hell" href="/freunde">Freunde ansehen</a></section>
<section class="karte r-uhr"><h2>Uhrzeit</h2><div class="uhr" id="uhr">--:--</div>
<p class="klein">Flitzi ist wach seit <b id="wach">0:00</b> Minuten.</p></section>
<section class="karte r-los" id="werteKarte" hidden><h2>Flitzis Werte</h2><div class="werte" id="werte"></div></section>
<section class="karte r-los" id="sagtKarte"><h2>Flitzi sagt</h2><ul id="sagt"><li class="klein">Noch nichts.</li></ul></section>
<section class="karte r-fahrten" id="fahrtenKarte" hidden><h2>Flitzis Fahrten</h2>
<p id="fahrtenText" class="klein"></p>
<p id="buchLink"><a class="knopfLink" href="/logbuch">Logbuch ansehen</a></p>
<ul id="fahrtenListe"></ul><button type="button" id="mehrFahrten" class="hell" style="margin-top:12px" hidden>Ältere zeigen</button>
<p><a class="knopfLink hell" id="fahrtenLaden" href="/fahrten" download="flitzi-fahrten.txt">Fahrten herunterladen</a></p>
<button type="button" class="leise" id="raeumen" hidden>Einzelne Fahrten löschen</button>
<div id="netzKarte" hidden><h3 style="margin:22px 0 4px">flitzi.fun</h3><p id="netzText" class="klein" aria-live="polite"></p>
<button type="button" id="abgleich" hidden>Jetzt mit flitzi.fun abgleichen</button>
<p id="netzLink"><a class="knopfLink hell" href="/netz/fahrten">Fahrten auf flitzi.fun</a></p></div></section>
<section class="karte r-fahrten" id="ordenKarte" hidden><h2>Eure Abzeichen</h2><p class="klein" id="ordenText"></p><ul id="orden"></ul></section>
<section class="karte r-los" id="sucheKarte" hidden><button type="button" id="suche" class="hell">Flitzi suchen</button><p class="klein" id="sucheText" style="margin:8px 0 0" hidden>Hört ihr ihn? Er piept eine Minute lang.</p></section>
<section class="karte r-ein nurReiter" id="ichKarte"><h2 class="nichtKlasse"><label for="ichName">Wer fährt mit Flitzi?</label></h2><form id="ichForm" class="nichtKlasse" style="margin-bottom:20px"><input type="text" id="ichName" maxlength="12" autocomplete="off"><button>Merken</button></form>
<div id="heisstTeil" class="nichtKlasse" style="margin-bottom:20px" hidden><h2><label for="heisstName">Wie heißt euer Flitzi?</label></h2><form id="heisstForm"><input type="text" id="heisstName" maxlength="12" autocomplete="off" aria-describedby="heisstTipp"><button>Merken</button></form><p class="klein" id="heisstTipp"></p></div>
<div id="bildTeil" class="nichtKlasse" style="margin-bottom:20px" hidden><h2><label for="bildCode">Wie sieht euer Flitzi aus?</label></h2><div id="bild"></div><form id="bildForm"><input type="text" id="bildCode" inputmode="numeric" maxlength="16" autocomplete="off" placeholder="Flitzi-Code, 11 Ziffern" aria-describedby="bildTipp"><button>Merken</button></form><p id="bildSagt" role="status" style="margin:6px 0 0"></p><p class="klein" id="bildTipp">Den Code bekommt ihr auf flitzi.fun unter „Kreativ“. So sieht er auf allen Handy-Seiten aus, bei euch und bei anderen Flitzis. Auf dem Display behält er sein Gesicht.</p><p style="margin:6px 0 0"><a href="/freunde">Lieber selbst zusammenstellen</a></p></div>
<h2>Wie laut ist Flitzi?</h2><div class="chips" id="ton"></div></section>
<section class="karte r-ein nurReiter nichtKlasse" id="technik"><a class="zeile nurBoxOs" href="/netz"><span><b>Internet verbinden</b><br><span class="klein" id="wNetz"></span></span><i>&#8250;</i></a><a class="zeile" href="/update"><span><b>Neue Firmware</b><br><span class="klein" id="wFirmware"></span></span><i>&#8250;</i></a><a class="zeile" href="/satelliten"><span><b>Satelliten und Empfang</b><br><span class="klein" id="wOrt"></span></span><i>&#8250;</i></a><a class="zeile" href="/test"><span><b>Selbsttest</b><br><span class="klein">Sind alle Teile da, sitzen die Kabel fest?</span></span><i>&#8250;</i></a></section>
<section class="karte r-ein nurReiter" id="klasseKarte" hidden><details class="fach" id="klasseFach"><summary><span><h2>Klassen-Modus</h2><span class="klein" id="klasseStand"></span></span></summary><p id="klasseText" style="margin:0 0 10px"></p><div class="chips" id="klasseWahl"></div><div id="teams" hidden><h2 style="margin:18px 0 8px">Welches Team?</h2><div class="chips" id="teamWahl"></div></div>
<div id="empfTeil"><h2 style="margin:18px 0 8px"><label for="empfCode">Code vom Empfangs-Flitzi</label></h2><form id="empfForm"><input type="text" id="empfCode" maxlength="8" autocomplete="off" autocapitalize="characters" spellcheck="false" placeholder="Zum Beispiel 3C4D" aria-describedby="empfText"><button>Merken</button></form><p class="klein" id="empfText" role="status"></p><button type="button" class="hell" id="empfWeg" hidden>Nichts mehr schicken</button></div></details></section>
<section class="karte r-ein nurReiter nichtKlasse"><h2>Aufräumen</h2><p><button type="button" class="weg" id="rekordeWeg">Alle Rekorde löschen</button></p><p><button type="button" class="weg" id="fahrtenWeg">Alle Fahrten löschen</button></p><p class="klein">Abzeichen bleiben immer da.</p></section>
</main>
<nav id="reiter" hidden></nav>
<script>
function zwei(n){return String(n).padStart(2,"0")}
function uhr(){const d=new Date();document.getElementById("uhr").textContent=zwei(d.getHours())+":"+zwei(d.getMinutes())+":"+zwei(d.getSeconds())}
function esc(s){return String(s).replace(/[&<>"]/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]))}
let ordenDa=-1,ordenHolt=false;
async function orden(hat){const u=document.getElementById("orden");
if(!u.children.length){if(ordenHolt)return;ordenHolt=true;try{const r=await fetch("/abzeichen");if(r.ok)u.innerHTML=await r.text()}catch(e){}ordenHolt=false}
if(!u.children.length||hat===ordenDa)return;ordenDa=hat;let n=0;[...u.children].forEach((li,i)=>{const d=Math.floor(hat/2**i)%2;n+=d;li.className=d?"da":""});
[...u.children].sort((a,b)=>(b.className=="da")-(a.className=="da")).forEach((li,i)=>li.style.order=i);
document.getElementById("ordenText").textContent=n?n+" von "+u.children.length+" gesammelt. Die blassen fehlen noch.":"Noch keins. Das erste bekommt ihr, wenn alle Teile funktionieren: einmal nach draußen gehen und den Startknopf drücken.";
document.getElementById("ordenKarte").hidden=false}
// ---- Tacho-Programm: vier Reiter. Die anderen Missionen haben wenige Karten und brauchen keine.
const $=i=>document.getElementById(i),post=(weg,d)=>tipp(fetch(weg,{method:"POST",body:new URLSearchParams(d||{})}).then(r=>{if(!r.ok)throw r;return r}));
function reiter(r){if(!REITER.some(x=>x[0]==r))r="los";document.body.dataset.r=r;[...$("reiter").children].forEach((b,i)=>REITER[i][0]==r?b.setAttribute("aria-current","page"):b.removeAttribute("aria-current"));
if(location.hash.slice(1)!=r)history.replaceState(null,"","#"+r);if(r=="fahrten")holeFahrten();if(r=="los")schirm()}
let lage={},geholt=-1,liste=[],zeigt=12,raeumt=false;
function chips(k,alle,an,tu){const t=JSON.stringify([alle,an]);if(k.dataset.t==t)return;k.dataset.t=t;k.replaceChildren(...alle.map(([nr,name])=>{const b=document.createElement("button");b.type="button";b.textContent=name;b.setAttribute("aria-pressed",an.includes(nr));b.onclick=()=>{k.dataset.t="";const ja=k.id=="neben"&&b.getAttribute("aria-pressed")=="true";if(k.id!="neben")[...k.children].forEach(x=>x.setAttribute("aria-pressed",false));b.setAttribute("aria-pressed",!ja);tu(nr)};return b}))}
function felder(haupt,neben){post("/felder",{art:lage.wahl.nr,haupt,neben:neben.join()}).then(()=>setTimeout(status,260)).catch(()=>{})}
function tacho(s){lage=s;const v=/ (.+) \(Build (\d+)\)/.exec(s.version);const t=s.netz,o=s.gps;$("wFirmware").textContent=EINFACH?"Alles eingebaut? Hier kommt das Flitzi Box OS drauf.":(t&&t.neu?"Es gibt etwas Neues. ":"")+(v?+v[2]?"Build "+v[2]+" läuft":"Selbst gebaut":"");$("wNetz").textContent=!t?"":t.wlan?"Flitzi kennt „"+t.wlan+"“":"Noch kein WLAN eingetragen";$("wOrt").textContent=!o?"":o.stumm?"Vom GPS kommt nichts an":o.ort?"Flitzi weiß, wo er ist":"Flitzi sucht noch";$("netzKarte").hidden=!t;const n=$("reiter");
if(n.hidden){n.hidden=false;n.append(...reiterKnoepfe(r=>{reiter(r);scrollTo(0,0)}));reiter(location.hash.slice(1));setInterval(schirm,1000)}
const g=s.felder;$("felder").hidden=$("allein").hidden=!g;$("sitz").hidden=!(g&&g.sitz);if(g){if(g.sitz){chips($("sitzWahl"),[[0,"Außen am Trampolin"],[1,"Am Kind"]],g.sitz,an=>post("/sitz",{an}).then(()=>setTimeout(status,260)).catch(()=>{}));$("sitzTipp").textContent=g.sitz[0]?"Nur weich verpackt in einer engen Bauchtasche und ohne Saltos: Die Dose ist hart. Dafür sagt Flitzi, wie lange ihr in der Luft seid.":"Fest an eine Netzstange oder ein Bein vom Trampolin gurten, nicht dorthin, wo jemand landen kann."}chips($("alleinWahl"),[[0,"Flitzi und Zahlen"],[1,"Nur Zahlen, riesig"]],[g.allein],an=>post("/allein",{art:s.wahl.nr,an}).then(()=>setTimeout(status,260)).catch(()=>{}));chips($("haupt"),g.darf,[g.haupt],h=>felder(h,g.neben.filter(x=>x!=h)));
chips($("neben"),g.darf.filter(x=>x[0]!=g.haupt),g.neben,x=>felder(g.haupt,g.neben.includes(x)?g.neben.filter(y=>y!=x):[...g.neben.slice(-2),x]))}
if(s.forschen)forschen(s.forschen);
$("verweisKarte").classList.toggle("r-los",!!s.wahl&&/Quiz/.test(s.wahl.texte[s.wahl.nr]));
if(s.ich){const i=$("ichName");if(i!==document.activeElement&&i.dataset.alt!==s.ich.name)i.value=i.dataset.alt=s.ich.name;chips($("ton"),[[0,"aus"],[1,"leise"],[2,"normal"],[3,"laut"]],[s.ich.ton],ton=>post("/ich",{ton}).then(()=>setTimeout(status,260)).catch(()=>{}))}
$("heisstTeil").hidden=!s.heisst;if(s.heisst){const[name,nummer]=s.heisst,i=$("heisstName");i.placeholder=nummer;if(i!==document.activeElement&&i.dataset.alt!==name)i.value=i.dataset.alt=name;$("heisstTipp").textContent="Ohne Namen heißt er „"+nummer+"“. Nehmt einen Spitznamen für Flitzi, nicht euren eigenen Namen: Andere Flitzis in der Nähe können ihn hören."}
const a=s.fahrten.anzahl,z=s.netz;$("fahrtenKarte").hidden=false;$("fahrtenLaden").hidden=!a;$("fahrtenWeg").disabled=!a&&!s.fahrten.zu;$("buchLink").hidden=!!s.fahrten.zu;
$("fahrtenText").textContent=s.fahrten.zu?"Flitzi kann seinen Fahrten-Speicher gerade nicht öffnen. Gelöscht hat er nichts. Schaltet ihn aus und wieder ein. Hilft das auch beim dritten Mal nicht, richtet „Alle Fahrten löschen“ unter „Einstellen“ den Speicher neu ein. Dann sind die Fahrten und „Unsere Lieder“ auf Flitzi weg.":!a?"Noch keine Fahrt gespeichert. Startknopf drücken und losfahren!":(a==1?"1 Fahrt":a+" Fahrten")+" gespeichert ("+s.fahrten.kb+" KB).";
$("neuKarte").hidden=!z||!z.neu;$("neuText").textContent=z?z.neu:"";
if(z){const w=Math.max(0,z.fahrten-z.gesendet),k=$("abgleich");$("netzLink").firstChild.textContent=z.id?"Nummer und Zahlenpasswort":"Fahrten auf flitzi.fun";k.hidden=!z.id||!z.wlan;k.disabled=z.arbeitet||z.fragt;
$("netzText").textContent=!z.id?"Flitzi kann eure Fahrten auch nach flitzi.fun schicken.":z.arbeitet?"Flitzi schickt gerade …":!z.wlan?"Flitzi kennt gerade kein WLAN zu Hause.":(gleicht&&z.meldung&&z.meldung!="Alles geschickt."?z.meldung+" ":"")+(w||z.orden?(w?w==1?"1 Fahrt wartet noch":w+" Fahrten warten noch":"Neue Abzeichen warten noch")+".":"Alles geschickt.")}
if(document.body.dataset.r=="fahrten"&&geholt!=a)holeFahrten()}
// Forscher-Werkzeuge. an: Sie sind gewählt, team: 0 zu Hause, sonst Klassen-Modus, nr: dieses Werkzeug misst, ohne: ein Bit je Werkzeug ohne Flitzi, wert: Hertz oder Schlüssel
const WERKZEUG=[["Kurve","Der Startknopf hält die Kurve an und zeigt den höchsten und den tiefsten Wert. 1 heißt ganz ruhig."],["Stoppuhr","Startknopf drücken und schaukeln. Nach zehnmal hin und her bleibt sie stehen."],["Winkel","Flitzi flach aufs Brett legen und den Startknopf drücken, dann das Brett heben. Noch ein Druck hält den Winkel fest."],
["Ton","Der Startknopf macht den Ton an. Danach wird er mit dem Startknopf um 1 Hertz höher und mit dem Stoppknopf tiefer. Aus geht er, wenn ihr den Startknopf 3 Sekunden haltet. Hört ihr nichts? Dann steht Flitzi unter Einstellen auf „aus“, oder es ist kein Lautsprecher eingebaut."],
["Magnet","Der Startknopf stellt auf null. Danach zeigt Flitzi, wie viel Magnetkraft dazukommt, und piepst schneller, je mehr es wird. Dreht ihn dabei nicht: Die Erde ist auch ein Magnet."],
["Funk","Beide Flitzis auf „Funk“ stellen, in der Schule mit derselben Teamnummer. Mehr Balken heißt: Es kommt mehr an. Bleibt beim Ablesen stehen."],
["Geheimcode","Das Wort geht an alle Flitzis in der Nähe, die auch den Geheimcode offen haben. Zum Lesen dreht jede Gruppe selbst am Schlüssel."]];
const dreher=$("dreher");[...dreher.querySelectorAll("button")].forEach((b,i)=>b.onclick=()=>forsche({dreh:i?1:-1}));
$("wortForm").onsubmit=e=>{e.preventDefault();const w=$("wort").value.trim();if(!/[a-zäöüß]/i.test(w)){$("wortText").textContent="Bitte Buchstaben von A bis Z.";return}
post("/forschen",{wort:w}).then(()=>{$("wort").value="";$("wortText").textContent="Losgeschickt."}).catch(()=>{$("wortText").textContent="Flitzi hat es nicht gehört. Bitte noch einmal."})};
let wahlAuf=false;   // beim Forschen ist die Auswahl der Aktivitäten zugeklappt, bis jemand sie haben will
$("anderes").onclick=()=>{wahlAuf=true;forschen(lage.forschen)};
const forsche=d=>post("/forschen",d).then(()=>setTimeout(status,260)).catch(()=>{});
function forschen(f){const k=f.team>0,w=WERKZEUG[f.nr];document.body.classList.toggle("klasse",k);$("band").hidden=!k;$("bandText").textContent="Klassen-Modus, Team "+f.team;
const n=$("reiter");n.children[1].hidden=n.children[2].hidden=k;n.style.gridTemplateColumns=k?"1fr 1fr":"";if(k&&/fahrten|freunde/.test(document.body.dataset.r))reiter("los");
$("messKarte").hidden=!f.an;const zu=f.an&&!k;if(!zu)wahlAuf=false;$("anderes").hidden=!zu||wahlAuf;$("wahlKarte").classList.toggle("zu",zu&&!wahlAuf);const m=$("messWahl");if(!m.children.length)m.append(...WERKZEUG.map((x,i)=>{const b=document.createElement("button"),t=document.createElement("span");b.type="button";t.style.padding="16px 4px";t.textContent=x[0];b.append(t);b.onclick=()=>forsche({nr:i});return b}));
[...m.children].forEach((b,i)=>b.setAttribute("aria-pressed",i==f.nr));$("messText").textContent=w?w[1]:"Tippt ein Werkzeug an, oder sucht es am Flitzi aus.";
const ton=f.nr==3,code=f.nr==6;dreher.hidden=!ton&&!code;dreher.children[1].textContent=code?"Schlüssel "+f.wert:f.wert+" Hz";if($("wortForm").hidden==code){$("wortForm").hidden=!code;$("wortText").textContent=""}
if(f.an){$("allein").hidden=!w;if(w)chips($("alleinWahl"),[[0,"Flitzi und Messung"],[1,"Nur die Messung"]],[f.ohne>>f.nr&1],an=>forsche({ohne:an?f.ohne|1<<f.nr:f.ohne&~(1<<f.nr)}))}
$("klasseKarte").hidden=false;$("klasseKarte").style.borderColor=k?"#ff7a2f":"";$("klasseStand").textContent=k?"An, Team "+f.team:"Für die Schule. Jetzt aus.";if(k)$("klasseFach").open=true;$("klasseText").textContent=k?"An. Alles andere ist versteckt, nichts geht verloren.":"Für die Schule: Flitzi zeigt nur noch das Forschen. Spiele, Fahrten, Rekorde, Konten und Namen sind solange versteckt. Es geht nichts verloren.";
chips($("klasseWahl"),[[0,"aus"],[1,"an"]],[+k],an=>{if(an!=k)forsche({team:an})});$("teams").hidden=!k;if(k)chips($("teamWahl"),[1,2,3,4,5,6,7,8,9,10].map(i=>[i,i]),[f.team],team=>forsche({team}));empfaenger(f)}
// Der Code vom Empfangs-Flitzi: vier Zeichen, 0 bis 9 und A bis F. Wer O oder I tippt, meint 0 oder 1
$("empfForm").onsubmit=e=>{e.preventDefault();const c=$("empfCode").value.trim().toUpperCase().replace(/O/g,"0").replace(/[IL]/g,"1");if(!/^[0-9A-F]{4}$/.test(c)||c=="0000"){$("empfText").textContent="Der Code hat vier Zeichen: Ziffern und die Buchstaben A bis F. Er steht auf dem Empfänger und oben auf der Seite am Laptop.";return}
$("empfCode").blur();forsche({code:c})};
$("empfWeg").onclick=()=>{$("empfCode").value="";forsche({code:0})};
function empfaenger(f){const c=f.code?f.code.toString(16).toUpperCase().padStart(4,"0"):"",t=c+f.da,feld=$("empfCode"),k=$("empfTeil");if(k.dataset.t===t)return;k.dataset.t=t;if(document.activeElement!=feld)feld.value=c;$("empfWeg").hidden=!c;
$("empfText").textContent=!c?"Tippt den Code ein, dann schickt Flitzi seine Messwerte an den Laptop, nur an diesen einen Empfänger.":f.da?"Gefunden! Die Messwerte gehen nur an "+c+".":"Flitzi sucht "+c+" noch. Ist der Empfänger am Laptop angesteckt und in der Nähe?"}
$("bandAus").onclick=()=>{if(confirm("Klassen-Modus ausschalten? Dann sind Spiele, Fahrten und Namen wieder da."))forsche({team:0})};
let gleicht=false;   // von Hand abgeglichen, dann auch zeigen, was schiefging
$("abgleich").onclick=()=>{gleicht=true;$("abgleich").disabled=true;$("netzText").textContent="Flitzi schickt gerade … Das Handy verliert dabei vielleicht kurz die Verbindung.";post("/netz/tun",{art:"senden"}).then(()=>setTimeout(status,900)).catch(async r=>{alert(r.text?await r.text():"Flitzi antwortet nicht. Ist das Handy noch in seinem WLAN?");status()})};
let holtBild=false;
async function schirm(){if(holtBild||document.hidden||(document.body.dataset.r!="los"&&!BREIT.matches))return;holtBild=true;try{await maleSchirm($("schirm"))}catch(e){}holtBild=false}
// Liest die Datei nur so weit, wie es für die Liste nötig ist. Weg und Zeit wie im Logbuch.
let holt=false;
async function holeFahrten(){if(holt||!lage.fahrten)return;const a=lage.fahrten.anzahl;if(!a){liste=[];geholt=0;return zeigeListe()}
holt=true;try{const r=await fetch("/fahrten",{cache:"no-store"});if(!r.ok)throw 0;const neu=[];let f=null;
for(const z of(await r.text()).split("\n")){const t=z.split(",");if(t[0]=="F"){f={zeit:+t[1]||0,art:+t[2]||0,weg:0,von:-1,bis:0,p:null};neu.push(f)}
else if(t[0]=="P"&&f){if(f.von<0)f.von=+t[1];f.bis=+t[1];if(t[2]&&t[3]){const q=[+t[2],+t[3]];if(!f.p)f.p=q;else{const m=Math.hypot((q[1]-f.p[1])*111320*Math.cos(q[0]*Math.PI/180),(q[0]-f.p[0])*110540);if(f.art<7||m>=5){f.weg+=m;f.p=q}}}}}
liste=neu;geholt=a}catch(e){}holt=false;zeigeListe()}
function zeigeListe(){const u=$("fahrtenListe"),name=lage.wahl?lage.wahl.texte.map(t=>t.replace(/^=.+?=/,"")):[];
u.replaceChildren(...liste.map((f,nr)=>({f,nr})).reverse().slice(0,zeigt).map(({f,nr})=>{const li=document.createElement("li"),s=document.createElement("span"),n=document.createElement("b"),b=document.createElement("button"),d=f.von<0?0:f.bis-f.von,w=new Date(f.zeit*1000);
n.textContent=name[f.art]||"Fahrt";s.append(n,[f.zeit?w.toLocaleDateString("de-DE",{day:"numeric",month:"numeric"})+", "+w.toLocaleTimeString("de-DE",{hour:"2-digit",minute:"2-digit"}):"ohne Datum",d<3600?Math.floor(d/60)+":"+zwei(d%60)+" min":Math.floor(d/3600)+":"+zwei(Math.floor(d/60)%60)+" h",f.weg<1000?Math.round(f.weg)+" m":(f.weg/1000).toFixed(1).replace(".",",")+" km"].join(" · "));
b.type="button";b.className="weg";b.textContent="Löschen";b.hidden=!raeumt;b.setAttribute("aria-label",n.textContent+" löschen");
b.onclick=async()=>{if(!confirm(s.innerText.replace("\n",", ")+": löschen? Rekord und Abzeichen bleiben. Was schon auf flitzi.fun ist, bleibt auch dort."))return;u.querySelectorAll("button").forEach(k=>k.disabled=true);
try{await amKnopf(3,()=>post("/fahrten/loeschen?nr="+nr+"&zeit="+f.zeit));liste.splice(nr,1);geholt=liste.length}catch(e){alert(e.text?await e.text():"Flitzi antwortet nicht. Ist das Handy noch im WLAN „Flitzi“?");geholt=-1}zeigeListe();status()};
li.append(s,b);return li}));$("mehrFahrten").hidden=liste.length<=zeigt;if(!liste.length)raeumt=false;$("raeumen").hidden=!liste.length;$("raeumen").textContent=raeumt?"Fertig mit Löschen":"Einzelne Fahrten löschen"}
$("raeumen").onclick=()=>{raeumt=!raeumt;zeigeListe()};
$("mehrFahrten").onclick=()=>{zeigt+=30;zeigeListe()};
$("felderAlt").onclick=()=>felder(-1,[]);
$("ichForm").onsubmit=e=>{e.preventDefault();$("ichName").blur();post("/ich",{name:$("ichName").value}).then(()=>setTimeout(status,260)).catch(()=>{})};
// ---- Flitzis Aussehen: Beim Tippen zeigt das Bild schon den neuen Flitzi. avatar.js und flitziCode kommen aus dem Seitenkopf
function zeigeBild(z){$("bild").innerHTML=FlitziAvatar.svg(z,false)}
if(typeof FlitziAvatar!="undefined"){zeigeBild(FlitziAvatar.ausCode(flitziCode));$("bildTeil").hidden=false}
function bildSagt(text,gut){$("bildSagt").textContent=text;$("bildSagt").className=gut?"ok":"fehler"}
$("bildCode").oninput=()=>{const z=FlitziAvatar.ausCode($("bildCode").value);bildSagt(z?"So sieht er dann aus. Jetzt noch auf „Merken“ tippen.":"",true);if(z)zeigeBild(z)};
$("bildForm").onsubmit=e=>{e.preventDefault();const z=FlitziAvatar.ausCode($("bildCode").value);if(!z)return bildSagt("Der Code hat 11 Ziffern. Bitte noch einmal schauen.");
$("bildCode").blur();post("/freunde/ich?code="+FlitziAvatar.code(z)).then(()=>{$("bildCode").value="";flitziCode=FlitziAvatar.code(z);zeigeKopf();zeigeBild(z);bildSagt("Gemerkt.",true)}).catch(()=>bildSagt("Flitzi hat es nicht gehört. Bitte noch einmal."))};
$("heisstForm").onsubmit=e=>{e.preventDefault();$("heisstName").blur();post("/freunde/name",{name:$("heisstName").value}).then(()=>setTimeout(status,260)).catch(()=>{})};
const nichtGeloescht=async r=>alert(r.text?await r.text():"Flitzi antwortet nicht. Ist das Handy noch im WLAN „Flitzi“?");
$("rekordeWeg").onclick=()=>{if(confirm("Wirklich die Rekorde von allen Aktivitäten löschen?"))amKnopf(4,()=>post("/rekorde/loeschen")).then(()=>setTimeout(status,260)).catch(nichtGeloescht)};
$("fahrtenWeg").onclick=()=>{if(confirm(lage.fahrten.zu?"Den Speicher neu einrichten? Alle Fahrten und „Unsere Lieder“ auf Flitzi sind dann weg. Danach startet er neu.":"Wirklich alle Fahrten löschen? Vorher herunterladen, sonst sind sie weg."))amKnopf(2,()=>post("/fahrten/loeschen")).then(()=>{geholt=-1;setTimeout(status,320)}).catch(nichtGeloescht)};
let sucht=false;
function suche(an){sucht=an;document.getElementById("sucheKarte").hidden=false;document.getElementById("sucheText").hidden=!an;const b=document.getElementById("suche");b.textContent=an?"Gefunden!":"Flitzi suchen";b.classList.toggle("hell",!an)}
const REGEL={"17":"Setzt euch in einen Kreis, drückt den Startknopf und gebt Flitzi schnell weiter. Nicht werfen!","18":"Flitzi piept eure Lieder. Wer eins erkennt, drückt den Startknopf.","19":"Der Startknopf startet das Ticken, noch einmal drücken stoppt es.","20":"Startknopf drücken, wenn das Auto über die Startlinie fährt, und noch einmal im Ziel.","21":"Haltet Flitzi flach wie einen Löffel und geht los. Schafft das Ei 30 Schritte?","22":"Startknopf drücken und tanzen. Ist die Musik aus, haltet ganz still.","23":"Ein Kind nimmt den Stoppknopf, eins den Startknopf. Nach dem Piep schnell drücken!","24":"Schaut euch die Bewegungen an und macht sie in derselben Reihenfolge nach.","25":"Merkt euch auf einer Wiese vier Ecken. Flitzi ruft eine, ihr rennt hin.","26":"Kippt Flitzi, bis die Kugel bei der Fahne ist.","27":"Der Startknopf zeigt das nächste Bild. Das Wetter schaltet ihr unter „Internet verbinden“ ein."};   // ein Satz zum gewählten Spiel, die ganzen Regeln stehen auf flitzi.fun
let bilderDa=false,alleDa=false,sterne=false;
const ganzHinten=t=>t=="Forscher-Werkzeuge"?3:t.endsWith("=Wetter")?2:t=="Schatzsuche"?1:0;
function wahl(w){if(!w)return;const k=document.getElementById("wahl");
if(!k.children.length){document.getElementById("wahlFrage").textContent=w.frage;const folge=w.texte.map((t,i)=>[t,i]).sort((a,b)=>ganzHinten(a[0])-ganzHinten(b[0]));   // die Schatzsuche steht hinter den Spielen, behält aber ihre Nummer
folge.forEach(([t,i])=>{const g=/^=(.+?)=(.+)/.exec(t);if(g){const h=document.createElement("h3");h.textContent=g[1];k.append(h);t=g[2]}const b=document.createElement("button"),s=document.createElement("span");b.type="button";b.dataset.nr=i;s.textContent=t;b.append(s);
b.onclick=()=>{if(sterne){const an=b.getAttribute("aria-pressed")!="true",um=()=>{lage.wahl.lieb^=1<<i;wahl(lage.wahl)};um();post("/liebling",{nr:i,an:+an}).then(()=>setTimeout(status,260)).catch(async r=>{um();alert(r.text?await r.text():"Flitzi antwortet nicht. Ist das Handy noch in seinem WLAN?")});return}
k.querySelectorAll("button").forEach(x=>x.setAttribute("aria-pressed",x==b));post("/wahl?nr="+i).then(()=>setTimeout(status,260)).catch(()=>{})};k.append(b)});document.getElementById("wahlKarte").hidden=false;
$("alleZeigen").onclick=()=>{alleDa=!alleDa;wahl(lage.wahl)};$("liebWahl").onclick=()=>{sterne=!sterne;alleDa=false;wahl(lage.wahl);$("wahlKarte").scrollIntoView()}}
const kn=[...k.querySelectorAll("button")].sort((a,b)=>a.dataset.nr-b.dataset.nr),mag=i=>w.lieb>>i&1,offen=!w.lieb||alleDa||sterne;kn.forEach((b,i)=>{b.setAttribute("aria-pressed",sterne?!!mag(i):i==w.nr);b.hidden=!w.texte[i]||!offen&&!mag(i)&&i!=w.nr});   // ohne Text: gibt es in dieser Firmware nicht
k.classList.toggle("sterne",sterne);k.classList.toggle("alle",offen);let reihe=0,letzte;const breit=()=>{if(reihe%2)letzte.classList.add("breit");reihe=0};for(const e of k.children){if(e.tagName=="H3"){e.hidden=!offen;if(offen)breit()}else{e.classList.remove("breit");if(!e.hidden){reihe++;letzte=e}}}breit();
const r=REGEL[w.nr];$("regel").hidden=!r||sterne;$("regel").textContent=r?w.texte[w.nr].replace(/^=.+?=/,"")+": "+r+(w.nr<27?" Alle Regeln: flitzi.fun, Anleitung, Spiele.":""):"";
if(w.lieb){$("liebKnoepfe").hidden=false;$("liebText").hidden=!sterne;$("liebText").textContent="Durch die mit Stern blättert ihr am Flitzi. Sechs bis neun sind gut, jetzt sind es "+kn.filter((b,i)=>mag(i)).length+".";$("alleZeigen").hidden=sterne;$("alleZeigen").textContent=alleDa?"Nur Lieblinge zeigen":"Alle zeigen";$("liebWahl").textContent=sterne?"Fertig":"Lieblinge aussuchen"}
if(w.bilder&&!bilderDa){bilderDa=true;fetch("/bilder").then(r=>r.ok?r.text():Promise.reject()).then(t=>{const d=document.createElement("div");d.innerHTML=t;[...d.children].forEach((g,i)=>kn[i]&&kn[i].prepend(g))}).catch(()=>{bilderDa=false})}}
// Versteht „48.13743, 11.57549“, Kommas statt Punkten, Grad mit Minuten und Sekunden und lange Links aus Google Maps
function koordinate(t){t=t.trim();let m=/!3d(-?\d+\.\d+)!4d(-?\d+\.\d+)/.exec(t)||/[@=\/](-?\d+\.\d+)(?:,|%2C)\+?(-?\d+\.\d+)/i.exec(t)||/^\(?(-?\d+(?:\.\d+)?)°?\s*[,;\s]\s*(-?\d+(?:\.\d+)?)°?\)?$/.exec(t)||/^(-?\d+,\d+)°?\s*[,;\s]\s*(-?\d+,\d+)°?$/.exec(t);
let a,o;if(m){a=+m[1].replace(",",".");o=+m[2].replace(",",".")}
else{const g=[...t.matchAll(/(\d+)\s*°\s*(\d+)\s*['′’]\s*(\d+(?:[.,]\d+)?)\s*(?:["″”]|'')\s*([NSEWO])/gi)];if(g.length!=2)return null;
[a,o]=g.map(x=>(+x[1]+x[2]/60+x[3].replace(",",".")/3600)*(/[SW]/i.test(x[4])?-1:1))}
return Math.abs(a)<=90&&Math.abs(o)<=180&&(a||o)?[a.toFixed(6),o.toFixed(6)]:null}
function schatz(z){document.getElementById("schatzKarte").hidden=!z;if(!z)return;const da=z.length==2;
document.getElementById("schatzText").textContent=da?"Flitzi weiß, wo er liegt.":"Noch kein Schatz. Bringt Flitzi hin und drückt den Startknopf, oder gebt hier einen Ort ein.";
document.getElementById("schatzDa").hidden=!da;if(da){const t=z[0]+", "+z[1],h=document.getElementById("schatzHat");if(h.value!=t)h.value=t;document.getElementById("schatzMaps").href="https://www.google.com/maps?q="+z[0]+","+z[1]}}
async function status(){const ab=performance.now();try{const r=await fetch("/status");const s=await r.json();if(veraltet(ab))return;
const sek=Math.floor(s.wach/1000);document.getElementById("wach").textContent=Math.floor(sek/60)+":"+zwei(sek%60);
document.getElementById("werteKarte").hidden=!s.werte.length;
document.getElementById("werte").innerHTML=s.werte.map(w=>'<div class="wert">'+esc(w[0])+'<b>'+esc(w[1])+'</b></div>').join("");
wahl(s.wahl);
if("suche" in s)suche(s.suche);
schatz(s.schatz);
if(s.verweis){document.getElementById("verweisKarte").hidden=false;["Text","Info"].forEach((t,i)=>document.getElementById("verweis"+t).textContent=s.verweis[i]);document.getElementById("verweisLink").href=s.verweis[2]}
if("freunde" in s){document.getElementById("freundeKarte").hidden=false;document.getElementById("freundeText").textContent=s.freunde?s.freunde==1?"1 anderen Flitzi getroffen.":s.freunde+" andere Flitzis getroffen.":"Noch keinen getroffen. Haltet zwei Flitzis nah zusammen, dann winken sie sich zu."}
if("abzeichen" in s)orden(s.abzeichen);
if(s.fahrten)tacho(s);
const ek=document.getElementById("eingabeKarte"),ef=document.getElementById("eingabe");
ek.hidden=!s.eingabe;if(s.eingabe&&ef.dataset.alt!==s.eingabe.text){document.getElementById("eingabeFrage").textContent=s.eingabe.frage;ef.value=ef.dataset.alt=s.eingabe.text}
document.getElementById("sagtKarte").hidden=!!s.fahrten&&!s.sagt.length;if(s.sagt.length)document.getElementById("sagt").innerHTML=s.sagt.map(t=>"<li>"+esc(t)+"</li>").join("")}catch(e){}}
document.getElementById("eingabeForm").onsubmit=e=>{e.preventDefault();document.getElementById("eingabe").blur();fetch("/eingabe",{method:"POST",body:new URLSearchParams({text:document.getElementById("eingabe").value})}).then(status).catch(()=>{})};
document.getElementById("schatzZeig").onclick=()=>{const o=document.getElementById("schatzOrt");o.hidden=!o.hidden;document.getElementById("schatzZeig").textContent=o.hidden?"Ort zeigen (nicht spicken!)":"Ort wieder verstecken"};
document.getElementById("schatzHat").onclick=e=>e.target.select();
document.getElementById("schatzForm").onsubmit=e=>{e.preventDefault();const f=document.getElementById("schatzEin"),k=koordinate(f.value),m=(t,c)=>{const s=document.getElementById("schatzSagt");s.textContent=t;s.className=c};
if(!k)return m(/goo\.gl/.test(f.value)?"Kurze Links kann Flitzi nicht öffnen. Kopiert die zwei Zahlen.":"Das verstehe ich nicht. So sieht es richtig aus: 48.13743, 11.57549","fehler");f.blur();
fetch("/schatz",{method:"POST",body:new URLSearchParams({lat:k[0],lon:k[1]})}).then(r=>{if(!r.ok)throw 0;f.value="";m("Gemerkt! Startknopf drücken, dann geht die Suche los.","ok");setTimeout(status,320)}).catch(()=>m("Das hat nicht geklappt. Ist das Handy noch im WLAN „Flitzi“?","fehler"))};
document.getElementById("suche").onclick=()=>{suche(!sucht);post("/suchen?an="+(sucht?1:0)).then(()=>setTimeout(status,260)).catch(()=>{})};
uhr();setInterval(uhr,1000);status();setInterval(status,1000);
fetch("/zeit?ms="+Date.now(),{method:"POST"}).catch(()=>{});
</script>)html";

static const char WERKSTATT_HTML[] PROGMEM = R"html(
<main>
<section class="karte" id="frage" hidden style="background:#ffc24b;border-color:#ffc24b"><h2 style="font-size:24px">Jetzt am Flitzi bestätigen!</h2><p>Drückt einmal auf seinen Startknopf. So weiß Flitzi, dass ihr es seid.</p></section>
<section class="karte" id="online" hidden><h2>Aus dem Internet holen</h2><p id="onlineText"></p><progress id="onlineBalken" max="100" style="width:100%;height:26px;accent-color:#ff7a2f" hidden></progress>
<button type="button" id="suchen">Im Internet suchen</button><button type="button" id="aufspielen" hidden>Aufspielen</button><a class="knopfLink" id="verbinden" href="/netz" hidden>Internet verbinden</a>
<p id="onlineSagt" class="ok" aria-live="polite" style="margin-bottom:0" hidden></p><p class="klein" id="onlineTipp" style="margin-bottom:0"></p></section>
<section class="karte"><details id="dateiFach" open><summary><h2 id="dateiTitel">Neue Firmware aufspielen</h2></summary>
<ol>
<li>Vorher, mit Internet: <span id="welche">die Datei der nächsten Mission aufs Handy laden, zum Beispiel <code>flitzi-02-name.bin</code></span> von <b>flitzi.fun</b>. Nicht die Datei mit <code>-komplett</code> im Namen, die ist nur für USB.</li>
<li>Wieder mit dem WLAN „Flitzi“ verbinden und diese Seite öffnen.</li>
<li>Datei auswählen und auf „Hochladen“ tippen. Flitzi nicht vom Strom nehmen, bis er neu gestartet ist.</li>
</ol>
<p><input type="file" id="datei" accept=".bin,application/octet-stream"></p>
<button id="los" disabled>Hochladen</button>
<div id="mampf" hidden><svg viewBox="0 10 400 510" role="img" aria-label="Flitzi isst die neue Firmware"><defs><clipPath id="schluck"><path d="M150 238h100v300H150z"/></clipPath></defs><ellipse cx="200" cy="500" rx="118" ry="13" fill="#1b2a4a" opacity=".13"/><path d="M164 418v50M236 418v50" stroke="#aab3c4" stroke-width="16"/><path d="M164 428h0M156 434h16M156 446h16M156 458h16M228 434h16M228 446h16M228 458h16" stroke="#6f7a90" stroke-width="4"/><circle cx="158" cy="480" r="21" fill="#1b2a4a"/><circle cx="158" cy="480" r="9" fill="#ffc24b"/><circle cx="242" cy="480" r="21" fill="#1b2a4a"/><circle cx="242" cy="480" r="9" fill="#ffc24b"/><path d="M186 296h28M182 304h36M186 312h28" stroke="#8b93a5" stroke-width="6" stroke-linecap="round"/><rect x="122" y="314" width="156" height="110" rx="16" fill="#eceff4" stroke="#b9c2d2" stroke-width="4"/><rect x="138" y="332" width="84" height="74" rx="5" fill="#fff" stroke="#c9cfda" stroke-width="2"/><path d="M144 340h72" stroke="#2f6fd6" stroke-width="3"/><path d="M144 398h72" stroke="#d7372f" stroke-width="3"/><path d="M148 350h64M148 358h64M148 366h64M148 376h64M148 384h64M148 391h64" stroke="#8b93a5" stroke-width="4" stroke-linecap="round" stroke-dasharray="0 9"/><path d="M157 358q14 26 36 8M175 350q24 0 27 34" fill="none" stroke="#23995a" stroke-width="4"/><circle cx="250" cy="368" r="17" fill="#d63384" stroke="#fff" stroke-width="4"/>
<g id="arme"><path class="kabel" data-s="-1" data-d="0" fill="none" stroke="#d7372f" stroke-width="7" stroke-linecap="round"/><path class="kabel" data-s="-1" data-d="8" fill="none" stroke="#30343f" stroke-width="7" stroke-linecap="round"/><path class="kabel" data-s="-1" data-d="16" fill="none" stroke="#f2c200" stroke-width="7" stroke-linecap="round"/><path class="kabel" data-s="1" data-d="0" fill="none" stroke="#d7372f" stroke-width="7" stroke-linecap="round"/><path class="kabel" data-s="1" data-d="8" fill="none" stroke="#30343f" stroke-width="7" stroke-linecap="round"/><path class="kabel" data-s="1" data-d="16" fill="none" stroke="#f2c200" stroke-width="7" stroke-linecap="round"/></g>
<g id="kopf"><g><rect x="88" y="122" width="224" height="174" rx="26" fill="#eceff4" stroke="#b9c2d2" stroke-width="4"/><circle cx="106" cy="140" r="8" fill="#cbd2de"/><path d="M101 137l10 6" stroke="#7d88a0" stroke-width="3"/><circle cx="106" cy="278" r="8" fill="#cbd2de"/><path d="M101 275l10 6" stroke="#7d88a0" stroke-width="3"/><circle cx="294" cy="140" r="8" fill="#cbd2de"/><path d="M289 137l10 6" stroke="#7d88a0" stroke-width="3"/><circle cx="294" cy="278" r="8" fill="#cbd2de"/><path d="M289 275l10 6" stroke="#7d88a0" stroke-width="3"/><rect x="110" y="150" width="180" height="118" rx="23.6" fill="#05070c"/><path d="M124 185.4q2-18.88 28.8-21.24" stroke="#fff" opacity=".22" stroke-width="5" fill="none" stroke-linecap="round"/><g class="auge"><circle cx="164.0" cy="197.2" r="11.8" fill="#fff"/><rect x="156.92" y="190.1" width="5.31" height="5.31" fill="#05070c"/></g><g class="auge"><circle cx="236.0" cy="197.2" r="11.8" fill="#fff"/><rect x="228.92" y="190.1" width="5.31" height="5.31" fill="#05070c"/></g><g id="lecker"><path d="M165.8 223.16q34.2 37.6 68.4 0" stroke="#fff" stroke-width="6" fill="none" stroke-linecap="round"/></g><path id="baeh" d="M166 238q11-14 22 0t22 0 24 0" stroke="#fff" stroke-width="6" fill="none" stroke-linecap="round"/><ellipse id="mund" cx="200" cy="236" rx="33" ry="20" fill="#7c1f16" stroke="#fff" stroke-width="5"/><rect x="60" y="180" width="28" height="54" rx="8" fill="#5b6478"/><path d="M68 192v30M80 192v30" stroke="#8b93a5" stroke-width="4"/><rect x="312" y="180" width="28" height="54" rx="8" fill="#5b6478"/><path d="M320 192v30M332 192v30" stroke="#8b93a5" stroke-width="4"/><path d="M96 126q4-66 104-66t104 66z" fill="#ff7a2f"/><path d="M150 72q-14 22-16 54M200 60v66M250 72q14 22 16 54" stroke="#c9541a" stroke-width="7" fill="none"/><rect x="84" y="118" width="232" height="14" rx="7" fill="#1b2a4a"/><path d="M200 60V38" stroke="#8b93a5" stroke-width="6"/><path d="M176 36a34 34 0 0 1 48 0M186 45a20 20 0 0 1 28 0" stroke="#2f6fd6" stroke-width="5" fill="none" stroke-linecap="round"/><circle cx="200" cy="36" r="0" fill="#ffc24b"/></g></g>
<g id="essen"><g clip-path="url(#schluck)"><g id="blatt"><path d="M174 240h52v150h-52z" fill="#fff" stroke="#8b98b3" stroke-width="3"/><path d="M182 256h36M182 268h36M182 280h28M182 292h36M182 304h32M182 316h36M182 328h24" stroke="#9aa7c2" stroke-width="4" stroke-linecap="round"/><text x="200" y="372" text-anchor="middle" font-family="system-ui,sans-serif" font-size="22" font-weight="800" fill="#f2762e">.bin</text></g></g><path class="kr" style="--x:-46px;--y:40px;animation-delay:0s" d="M200 246l7 2-3 6-6-2z" fill="#fff" stroke="#8b98b3" stroke-width="1.5"/><path class="kr" style="--x:44px;--y:46px;animation-delay:0.12s" d="M200 246l7 2-3 6-6-2z" fill="#fff" stroke="#8b98b3" stroke-width="1.5"/><path class="kr" style="--x:-30px;--y:62px;animation-delay:0.24s" d="M200 246l7 2-3 6-6-2z" fill="#fff" stroke="#8b98b3" stroke-width="1.5"/><path class="kr" style="--x:34px;--y:30px;animation-delay:0.3s" d="M200 246l7 2-3 6-6-2z" fill="#fff" stroke="#8b98b3" stroke-width="1.5"/></g>
<g id="haende"><g><path d="M158 350h20M158 361h24M158 372h20" stroke="#d9c27a" stroke-width="8" stroke-linecap="round"/><rect x="126" y="340" width="34" height="44" rx="8" fill="#1b2a4a"/></g><g transform="translate(400 0) scale(-1 1)"><path d="M158 350h20M158 361h24M158 372h20" stroke="#d9c27a" stroke-width="8" stroke-linecap="round"/><rect x="126" y="340" width="34" height="44" rx="8" fill="#1b2a4a"/></g></g></svg></div>
<div class="balken"><i id="balken"></i></div>
<p id="meldung" class="klein">Noch keine Datei ausgewählt.</p></details>
</section>
<section class="karte" id="gpsKarte" hidden><h2>Satelliten und Empfang</h2>
<p id="gpsSagt" class="ok" style="margin:0 0 10px"></p><div class="werte" id="gpsWerte"></div><div id="sats"></div>
<p id="gpsHilfe" class="klein" style="margin:8px 0 0">Jeder Balken ist ein Satellit. Je höher, desto lauter hört Flitzi ihn. Über der gestrichelten Linie ist das Signal stark genug.</p></section>
<section class="karte"><h2>Diese Firmware läuft</h2><p id="jetzt" style="margin:0"></p></section>
</main>
<script>
const datei=document.getElementById("datei"),los=document.getElementById("los"),meldung=document.getElementById("meldung"),balken=document.getElementById("balken");
function sag(t,k){meldung.textContent=t;meldung.className=k||"klein"}
datei.onchange=()=>{const f=datei.files[0];los.disabled=!f;if(!f)return;
if(!/\.bin$/i.test(f.name)){sag("Das ist keine .bin-Datei.","fehler");los.disabled=true;return}
if(/komplett/i.test(f.name)){sag("Die -komplett.bin ist nur für USB. Bitte die Datei ohne -komplett nehmen.","fehler");los.disabled=true;return}
sag(f.name+" ("+Math.round(f.size/1024)+" KB) ist bereit.")};
const mampf=document.getElementById("mampf");
// Flitzi schiebt sich das Blatt in den Mund: was über der Mundlinie ist, ist gegessen. Bei einem Fehler spuckt er es wieder aus.
function flitzi(z,p){mampf.hidden=false;if(mampf.className!=z)mampf.className=z;
const spuckt=z=="fehler",weg=spuckt?52:-(p||0)*1.55,h=spuckt?30:z=="fertig"?20:Math.max(weg,-78),blatt=document.getElementById("blatt");
blatt.style.transform="translateY("+weg+"px)";blatt.parentNode.setAttribute("clip-path",spuckt?"none":"url(#schluck)");document.getElementById("haende").style.transform="translateY("+h+"px)";
document.querySelectorAll(".kabel").forEach(k=>{const d=+k.dataset.d,x=v=>k.dataset.s<0?v:400-v,y=353+d+h;k.setAttribute("d",`M${x(126)} ${330+d}C${x(78-d)} ${336+d} ${x(70-d)} ${y+16} ${x(130)} ${y}`)})}
function menu(da){const n=document.getElementById("reiter");if(n)n.hidden=!da;liveAus=!da}   // beim Hochladen weg, sonst bricht ein Tipper es ab
los.onclick=()=>{const f=datei.files[0];if(!f)return;menu(false);los.disabled=true;datei.disabled=true;flitzi("laeuft");
const fd=new FormData();fd.append("firmware",f,f.name);const x=new XMLHttpRequest();
x.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);balken.style.width=p+"%";flitzi("laeuft",p);sag("Flitzi lernt die neue Mission … "+p+" %")}};
x.onload=()=>{if(x.status==200){balken.style.width="100%";flitzi("fertig");sag("Mmmh, lecker! Flitzi startet neu. Gleich wieder mit dem WLAN „Flitzi“ verbinden.","ok");setTimeout(warte,4000)}
else{menu(true);flitzi("fehler");sag(x.responseText||"Bäh, das hat nicht geklappt.","fehler");los.disabled=false;datei.disabled=false}};
x.onerror=()=>{menu(true);flitzi("fehler");sag("Verbindung abgebrochen. Ist das Handy noch im WLAN „Flitzi“?","fehler");los.disabled=false;datei.disabled=false};
x.open("POST","/update");
amKnopf(1,()=>x.send(fd)).catch(async r=>{menu(true);flitzi("fehler");sag(r.text?await r.text():"Flitzi antwortet nicht. Ist das Handy noch im WLAN „Flitzi“?","fehler");los.disabled=false;datei.disabled=false})};
async function warte(){try{await fetch("/status",{cache:"no-store"});location.href="/"}catch(e){setTimeout(warte,2000)}}
function empfang(g){const $=i=>document.getElementById(i);$("gpsKarte").hidden=!g;if(!g)return;
const n=g.sat.length,stark=g.sat.filter(s=>s[2]>=g.gut).length;
$("gpsSagt").className=g.stumm?"fehler":g.ort?"ok":"klein";
$("gpsSagt").textContent=g.stumm?"Vom GPS kommt nichts an. Steckt das Kabel T an D7?":g.ort?"Flitzi weiß, wo er ist"+(g.hdop<1.5?", sehr genau.":g.hdop<3?", genau.":g.hdop<6?", aber nur ungefähr.":", aber ziemlich ungenau."):stark>=g.genug?"Genug starke Satelliten! Gleich weiß Flitzi, wo er ist.":n?"Flitzi sucht noch. Er braucht mindestens "+g.genug+" starke Satelliten.":"Noch kein Satellit zu hören. Geht nach draußen unter den freien Himmel.";
$("gpsWerte").innerHTML=[["gehört",n],["davon stark",stark],["helfen mit",g.hilft]].map(w=>`<div class="wert">${w[0]}<b>${w[1]}</b></div>`).join("");$("gpsWerte").hidden=g.stumm;$("gpsHilfe").hidden=!n;
$("sats").innerHTML=[["P","GPS"],["L","GLONASS"],["A","Galileo"],["B","BeiDou"],["","andere"]].map(([k,name])=>{
const l=g.sat.filter(s=>k?s[0]==k:!"PLAB".includes(s[0])).sort((a,b)=>b[2]-a[2]);if(!l.length)return"";const b=Math.max(l.length*20,60),x0=(b-l.length*20)/2,y=v=>104-Math.min(v,50)*1.8;
return`<div style="flex-grow:${b};max-width:${b*1.7}px"><svg viewBox="0 0 ${b} 120" role="img" aria-label="${name}: ${l.length} Satelliten">${l.map((s,i)=>{const x=x0+i*20+3,f=s[2]>=g.gut;return`<rect x="${x}" y="${y(s[2])}" width="14" height="${104-y(s[2])}" rx="3" fill="${f?"#23995a":"#fff"}" stroke="${f?"#23995a":"#9aa3b5"}" stroke-width="2"/><text x="${x+7}" y="117">${s[1]}</text>`}).join("")}<path d="M0 ${y(g.gut)}H${b}" stroke="#ff7a2f" stroke-width="2" stroke-dasharray="4 4"/></svg><p>${name}</p></div>`}).join("")}
// „Version 1.0, Build 363“ und das Datum auf Deutsch
function laeuft(s){const v=/ (.+) \(Build (\d+)\)/.exec(s.version)||["","?","0"],d=new Date(s.gebaut);return"Version "+v[1]+", "+(+v[2]?"Build "+v[2]:"selbst gebaut")+"</b><br>"+(s.nr<9||EINFACH?"Mission "+s.nr+": ":"")+s.titel.replace(/</g,"&lt;")+(isNaN(d)?"":"<br>Gebaut am "+d.toLocaleDateString("de-DE"))+"<b>"}
// Nur im Flitzi Box OS: Flitzi holt sich neue Firmware selbst. tat: Auf dieser Seite hat jemand etwas angetippt.
let tat=false,netz=null;
function online(n){const $=i=>document.getElementById(i),l=n.laedt>=0,zu=n.arbeitet||n.fragt||l;if(!netz){$("dateiTitel").textContent="Oder eine Datei hochladen";$("welche").innerHTML="<code>flitzi-box-os.bin</code> aufs Handy laden,";$("dateiFach").className="fach";$("dateiFach").open=false;$("frage").after($("jetzt").parentNode)}netz=n;
$("online").hidden=false;if(n.fragt&&$("frage").hidden)scrollTo({top:0,behavior:"smooth"});$("frage").hidden=!n.fragt;
$("onlineText").textContent=l?"Flitzi lernt gerade Neues: "+n.laedt+" %. Bitte nicht ausschalten.":n.neu?"Auf flitzi.fun liegt "+n.neu+".":n.wlan?"Flitzi schaut über „"+n.wlan+"“ auf flitzi.fun nach.":"Dafür muss Flitzi euer WLAN zu Hause kennen.";
$("onlineBalken").hidden=!l;$("onlineBalken").value=l?n.laedt:0;$("suchen").hidden=!n.wlan||!!n.neu||l;$("aufspielen").hidden=!n.wlan||!n.neu||l;$("verbinden").hidden=!!n.wlan;$("suchen").disabled=$("aufspielen").disabled=zu;if(!datei.disabled)los.disabled=!datei.files[0]||zu;menu(!l);
$("onlineSagt").hidden=!tat||!n.meldung||n.fragt||l;$("onlineSagt").textContent=n.meldung;
$("onlineTipp").textContent=l||!n.wlan?"":n.arbeitet?"Das Handy verliert jetzt kurz die Verbindung. Wechselt es das WLAN, dann verbindet es wieder mit „Flitzi“ und öffnet diese Seite noch einmal.":n.neu?"Steckt Flitzi vorher ans Ladekabel. Danach einmal den Startknopf drücken, dann dauert es ein paar Minuten. Fahrten, Rekorde und Abzeichen bleiben.":"Das macht er auch von allein: einmal nach jedem Einschalten, wenn er zu Hause steht und kein Handy verbunden ist."}
function tun(art){tat=true;fetch("/netz/tun",{method:"POST",body:new URLSearchParams({art})}).then(async r=>{if(!r.ok)alert(await r.text());lage()}).catch(()=>{})}
document.getElementById("suchen").onclick=()=>tun("pruefen");document.getElementById("aufspielen").onclick=()=>tun("laden");
if(location.pathname=="/satelliten")document.body.dataset.s="gps";
function lage(){if(!datei.disabled&&!document.hidden)fetch("/status").then(r=>r.json()).then(s=>{if(s.netz&&document.body.dataset.s!="gps"){document.body.dataset.s="fw";online(s.netz)}document.getElementById("jetzt").innerHTML="<b>"+laeuft(s)+"</b>";empfang(s.gps)}).catch(()=>{})}
if(EINFACH)document.getElementById("welche").innerHTML="das <b>Flitzi Box OS</b> aufs Handy laden, die Datei <code>flitzi-box-os.bin</code>,";
lage();setInterval(lage,2000);
</script>)html";

inline String json(const String& s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o + "\"";
}

inline String html(const String& s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '&') o += "&amp;"; else o += c;
  }
  return o;
}

inline String seite(const char* titel, bool start, const char* inhalt) {
  const char* reiter = strstr(titel, "Fahrten") ? "fahrten" : strstr(titel, "Lieder") || strstr(titel, "Freunde") ? "freunde" : "ein";   // dorthin gehört die Unterseite
  String s = F("<!DOCTYPE html><html lang=\"de\"><head><meta charset=\"utf-8\">"
               "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
               "<link rel=\"icon\" type=\"image/png\" href=\"/icon.png\"><link rel=\"apple-touch-icon\" href=\"/icon.png\">"
               "<meta name=\"apple-mobile-web-app-title\" content=\"Flitzi\"><title>");
  s += titel;
  s += F("</title>");
  s += FPSTR(STIL);
  s += F("</head><body class=\"");
  if (einfacheSeite) s += F("einfach ");
  if (knopfPflicht) s += F("knopf");                // die Seite sagt dann dazu: „Jetzt am Flitzi den Startknopf drücken“
  s += F("\">");
  s += F("<script>const EINFACH=document.body.classList.contains(\"einfach\")</script><header>");
  s += FPSTR(FLITZI_SVG);
  if (!aussehen.isEmpty()) {
    s += F("<script src=\"/avatar.js\"></script><script>let flitziCode=\"");
    s += aussehen;
    s += F("\";");
    s += FPSTR(KOPF_JS);
    s += F("</script>");
  }
  s += F("<div><h1>");
  s += start ? "Flitzi" : titel;
  s += F("</h1><p>");
  if (missionNr < 9 || einfacheSeite) s += "Mission " + String(missionNr) + ": ";     // sonst ist 9 das Flitzi Box OS
  s += html(missionTitel);
  s += F("</p></div>");
  if (start) s += F("<a class=\"zahnrad\" href=\"/update\" aria-label=\"Werkstatt: neue Firmware aufspielen\" title=\"Neue Firmware\"><svg viewBox=\"0 0 24 24\" width=\"30\" height=\"30\" aria-hidden=\"true\"><path fill=\"#fff\" d=\"M19.4 13a7.5 7.5 0 0 0 0-2l2.1-1.6-2-3.5-2.5 1a7.3 7.3 0 0 0-1.7-1L15 3.3h-4l-.4 2.6a7.3 7.3 0 0 0-1.7 1l-2.5-1-2 3.5L6.5 11a7.5 7.5 0 0 0 0 2l-2.1 1.6 2 3.5 2.5-1a7.3 7.3 0 0 0 1.7 1l.4 2.6h4l.4-2.6a7.3 7.3 0 0 0 1.7-1l2.5 1 2-3.5zM13 15.5a3.5 3.5 0 1 1 0-7 3.5 3.5 0 0 1 0 7z\" transform=\"translate(-1 0)\"/></svg></a>");
  else {
    s += F("<a class=\"zurueck\" href=\"/#");              // im Tacho zurück zu dem Reiter, von dem man kam
    s += reiter;
    s += F("\" aria-label=\"Zurück zur Startseite\" title=\"Zurück\">&#8592;</a>");
  }
  s += F("</header>");
  if (start) {
    s += F("<script>");
    s += FPSTR(REITER_JS);
    s += F("</script>");
  }
  s += FPSTR(inhalt);
  if (!start && missionNr >= 9) {
    s += F("<nav id=\"reiter\" data-an=\"");
    s += reiter;
    s += F("\"></nav><script>");
    s += FPSTR(REITER_JS);
    s += FPSTR(REITER_UNTER);
    s += F("</script>");
  }
  s += F("</body></html>");
  return s;
}

inline int wahlAnzahl() {
  if (wahlTexte.isEmpty()) return 0;
  int n = 1;
  for (size_t i = 0; i < wahlTexte.length(); i++) if (wahlTexte[i] == '|') n++;
  return n;
}

inline String wahlJson() {
  String s = "{\"frage\":" + json(wahlFrage) + ",\"bilder\":" + String(wahlBilder ? 1 : 0) + ",\"nr\":" + String(wahlNr) + (lieb ? ",\"lieb\":" + String((unsigned long)lieb) : String()) + ",\"texte\":[";
  int von = 0;
  for (int i = 0, n = wahlAnzahl(); i < n; i++) {
    int bis = wahlTexte.indexOf('|', von);
    if (bis < 0) bis = wahlTexte.length();
    if (i) s += ",";
    s += json(wahlTexte.substring(von, bis));
    von = bis + 1;
  }
  return s + "]}";
}

inline void statusSenden() {
  String s = "{\"nr\":" + String(missionNr) + ",\"titel\":" + json(missionTitel) +
             ",\"version\":" + json(VERSION) + ",\"gebaut\":" + json(gebaut) + ",\"wach\":" + String(millis()) + ",\"werte\":[";
  xSemaphoreTake(sperre, portMAX_DELAY);
  for (int i = 0; i < werteAnzahl; i++) {
    if (i) s += ",";
    s += "[" + json(werteName[i]) + "," + json(werteText[i]) + "]";
  }
  const bool klasse = forschTeam > 0;                    // im Klassen-Modus geht nichts Privates hinaus: keine Namen, Fahrten und Konten
  s += "],\"sagt\":[";
  for (int i = 0; i < nachrichtenAnzahl && !klasse; i++) {
    if (i) s += ",";
    s += json(nachrichten[i]);
  }
  xSemaphoreGive(sperre);
  s += "]";
  if (fahrtenFs) s += ",\"fahrten\":{\"anzahl\":" + String(klasse ? 0 : fahrtenAnzahl) + ",\"kb\":" + String(klasse ? 0 : fahrtenKB) + (fahrtenZu ? ",\"zu\":1}" : "}");
  if (forschAn >= 0) s += ",\"forschen\":{\"an\":" + String((int)forschAn) + ",\"team\":" + String((int)forschTeam) + ",\"nr\":" + String((int)forschNr) + ",\"ohne\":" + String((int)forschOhne) + ",\"wert\":" + String((int)forschWert) + ",\"code\":" + String((int)empfaengerCode) + ",\"da\":" + String((int)empfaengerDa) + "}";
  if (suchbar) s += sucheAn ? ",\"suche\":true" : ",\"suche\":false";
  if (verweisPfad) s += ",\"verweis\":[" + json(verweisText) + "," + json(verweisInfo) + "," + json(verweisPfad) + "]";
  if (schatzDa >= 0) {
    xSemaphoreTake(sperre, portMAX_DELAY);
    s += schatzDa ? ",\"schatz\":[\"" + String(schatzLat, 6) + "\",\"" + String(schatzLon, 6) + "\"]" : String(",\"schatz\":[]");
    xSemaphoreGive(sperre);
  }
  if (freundeZahl >= 0 && !klasse) s += ",\"freunde\":" + String((int)freundeZahl);
  if (abzeichenDa && !klasse) s += ",\"abzeichen\":" + String((unsigned long long)abzeichenHat);
  xSemaphoreTake(sperre, portMAX_DELAY);
  if (!eingabeFrage.isEmpty())
    s += ",\"eingabe\":{\"frage\":" + json(eingabeFrage) + ",\"text\":" + json(eingabeText) + "}";
  if (wahlAnzahl() && !klasse) s += ",\"wahl\":" + wahlJson();
  xSemaphoreGive(sperre);
  if (mehrStatus && !klasse) s += mehrStatus();
  xSemaphoreTake(sperre, portMAX_DELAY);
  if (!felderText.isEmpty()) s += ",\"felder\":" + felderText;
  if (!flitziNummer.isEmpty() && !klasse) s += ",\"heisst\":[" + json(flitziName) + "," + json(flitziNummer) + "]";
  if (ichTon >= 0) s += ",\"ich\":{\"name\":" + json(klasse ? String() : ichName) + ",\"ton\":" + String(ichTon) + "}";
  xSemaphoreGive(sperre);
  xSemaphoreTake(sperre, portMAX_DELAY);
  if (!satText.isEmpty()) s += ",\"gps\":" + satText;
  xSemaphoreGive(sperre);
  s += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

// Prüft den Anfang der hochgeladenen Datei: Ist das eine App für den ESP32-S3?
// Eine -komplett.bin (mit Bootloader) oder eine Firmware für einen anderen
// Chip würde Flitzi sonst unbrauchbar machen, bis er wieder per USB geflasht wird.
inline bool istFlitziFirmware(const uint8_t* b, size_t n) {
  if (n < 36) return false;
  if (b[0] != 0xE9) return false;                         // ESP-Image
  if ((b[12] | (b[13] << 8)) != 9) return false;          // Chip-ID 9 = ESP32-S3
  return b[32] == 0x32 && b[33] == 0x54 && b[34] == 0xCD && b[35] == 0xAB;  // App-Beschreibung
}

// Das WLAN-Passwort steht in der Anleitung, also kennt es jeder. Darum gelten neue Firmware und Löschen erst, wenn
// jemand am Flitzi den Startknopf drückt: Die Seite fragt mit POST /knopf, Flitzi wartet 30 Sekunden auf den Druck,
// danach gilt das Ja 20 Sekunden lang für genau eine Sache. Ohne knopfPflicht() (Missionen) ist alles erlaubt.
inline bool knopfWartet() { return knopfArt && millis() - knopfAb < 30000; }
inline bool amKnopfErlaubt(uint8_t art) {
  if (!knopfPflicht) return true;
  bool ja = erlaubtArt == art && millis() - erlaubtAb < 20000;
  erlaubtArt = K_NICHTS;
  if (!ja) server.send(409, "text/plain; charset=utf-8", KEIN_KNOPF);
  return ja;
}
inline void knopfFragen() {
  int art = server.arg("art").toInt();
  if (art <= K_NICHTS || art >= K_ARTEN) { server.send(400); return; }
  if (art == K_FIRMWARE && fahrtOffen) { server.send(409, "text/plain; charset=utf-8", "Flitzi schreibt gerade eine Fahrt auf. Beendet sie zuerst und versucht es dann noch einmal."); return; }
  erlaubtArt = K_NICHTS; knopfArt = art; knopfAb = millis();
  server.send(204);
}

inline void hochladenStueck() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    updatePruefungOk = false;
    updateFehler = fahrtOffen ? "Flitzi schreibt gerade eine Fahrt auf. Beendet sie zuerst und versucht es dann noch einmal." : "";
    if (updateFehler.isEmpty() && knopfPflicht && !(erlaubtArt == K_FIRMWARE && millis() - erlaubtAb < 20000)) updateFehler = KEIN_KNOPF;
    erlaubtArt = K_NICHTS;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (!updateFehler.isEmpty()) return;
    if (u.totalSize == 0) {  // erstes Stück
      if (!istFlitziFirmware(u.buf, u.currentSize)) {
        updateFehler = "Das ist keine Firmware für Flitzis Zahnrad. Bitte die .bin ohne -komplett nehmen.";
        return;
      }
      updatePruefungOk = true;
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
        updateFehler = String("Update startet nicht: ") + Update.errorString();
        updatePruefungOk = false;
        return;
      }
    }
    if (updatePruefungOk && updateFehler.isEmpty() && Update.write(u.buf, u.currentSize) != u.currentSize)
      updateFehler = String("Schreiben fehlgeschlagen: ") + Update.errorString();
  } else if (u.status == UPLOAD_FILE_END) {
    if (updatePruefungOk && updateFehler.isEmpty() && !Update.end(true))
      updateFehler = String("Abschluss fehlgeschlagen: ") + Update.errorString();
    if (!updatePruefungOk && updateFehler.isEmpty()) updateFehler = "Die Datei war leer.";
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    if (updatePruefungOk) Update.abort();
    updateFehler = "Hochladen abgebrochen.";
  }
}

inline void hochladenFertig() {
  server.sendHeader("Connection", "close");
  if (updateFehler.isEmpty() && !updatePruefungOk) updateFehler = "Es kam keine Datei an.";
  if (!updateFehler.isEmpty()) {
    if (updatePruefungOk && Update.isRunning()) Update.abort();
    server.send(400, "text/plain; charset=utf-8", updateFehler);
    return;
  }
  server.send(200, "text/plain; charset=utf-8", "OK");
  delay(800);
  ESP.restart();
}

// Im Klassen-Modus antwortet Flitzi nur auf das, was man zum Forschen braucht. Logbuch, Konto und Freunde lassen sich auch nicht direkt aufrufen.
inline bool nurForschen(WebServer& s, Middleware::Callback weiter) {
  static const char* const ERLAUBT[] = {"/", "/status", "/schirm", "/forschen", "/zeit", "/ich", "/suchen", "/icon.png", "/favicon.ico", "/apple-touch-icon.png", "/apple-touch-icon-precomposed.png"};
  if (forschTeam <= 0) return weiter();
  for (const char* pfad : ERLAUBT) if (s.uri() == pfad) return weiter();
  if (s.method() == HTTP_GET) { s.sendHeader("Location", "/"); s.send(302); }
  else s.send(403, "text/plain; charset=utf-8", "Im Klassen-Modus geht das nicht.");
  return true;
}

inline void webAufgabe(void*) {
  for (;;) {
    server.handleClient();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

}  // namespace intern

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

  server.on("/", HTTP_GET, [] { seiteOffen = true; server.send(200, "text/html; charset=utf-8", seite("Flitzi", true, START_HTML)); });
  server.on("/update", HTTP_GET, [] { server.send(200, "text/html; charset=utf-8", seite(missionNr < 9 ? "Flitzis Werkstatt" : "Neue Firmware", false, WERKSTATT_HTML)); });
  server.on("/satelliten", HTTP_GET, [] { server.send(200, "text/html; charset=utf-8", seite("Satelliten und Empfang", false, WERKSTATT_HTML)); });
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
    if (server.hasArg("ohne")) ohneWunsch = server.arg("ohne").toInt() & 255;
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
    if (nr >= 0 && nr < wahlAnzahl()) wahlNr = nr;
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", wahlJson());
  });
  server.on("/liebling", HTTP_POST, [] {      // Stern an oder aus. Einer muss bleiben, sonst gibt es am Gerät nichts zu blättern
    int nr = server.arg("nr").toInt();
    if (!lieb || nr < 0 || nr >= wahlAnzahl()) { server.send(400); return; }
    uint32_t neu = server.arg("an") == "1" ? lieb | 1UL << nr : lieb & ~(1UL << nr);
    if (!neu) { server.send(409, "text/plain; charset=utf-8", "Einer muss bleiben."); return; }
    lieb = neu; liebNeu = true;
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
  String wlan = "WIFI:T:WPA;S:" + qrText(FLITZI_WLAN_NAME) + ";P:" + qrText(FLITZI_WLAN_PASSWORT) + ";;";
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
// Lieblinge: Nur die stehen gleich da, der Rest hinter „Alle zeigen“. Ein Bit pro Text, nie 0. neueLieblinge(): true, wenn jemand sie geändert hat.
inline void lieblinge(uint32_t bits) { intern::lieb = bits; }
inline bool neueLieblinge(uint32_t& bits) { if (!intern::liebNeu) return false; intern::liebNeu = false; bits = intern::lieb; return true; }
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
