// FlitziFreunde: Zwei Flitzis treffen sich, winken sich zu und tauschen ihre Avatare
//
//   #include <FlitziFreunde.h>
//   FlitziFreunde::start();                 // in setup(), vor FlitziWeb::start()
//   FlitziFreunde::Treffen t = FlitziFreunde::lauf();   // in loop(): NIEMAND, NEUER oder BEKANNTER
//   FlitziFreunde::zahl();                  // so viele verschiedene hat er schon getroffen
//
// Alle paar Sekunden ruft Flitzi per ESP-NOW (Funk ohne WLAN-Verbindung) seinen Avatar in die Runde: eine zufällige
// Nummer und elf Ziffern für Hut, Augen und so weiter. Dazu den Namen, wenn der Flitzi unter „Einstellen“ einen hat. Kein Ort. Auf http://192.168.4.1/freunde baut man
// seinen Avatar, sieht die Freunde und kann das Rufen ausschalten.
#pragma once
#include <FlitziWeb.h>
#include <Preferences.h>
#include <esp_mac.h>
#include "FlitziFunk.h"
#include "FlitziLogbuch.h"

namespace FlitziFreunde {

enum Treffen { NIEMAND, NEUER, BEKANNTER };

namespace intern {

static const int TEILE = 10, MAX = 50;
static const int NAH = -70;                             // dBm, schwächer heißt: weiter weg als ein paar Meter
static const unsigned long WIEDER = 600000UL;           // so lange weg, dann winkt er einem Bekannten noch einmal
static const uint8_t VIELE[TEILE] = {8, 8, 5, 8, 6, 6, 6, 8, 6, 100};   // wie in avatar.js, zuletzt die Startnummer
struct __attribute__((packed)) Flitzi { uint32_t id; uint8_t teil[TEILE]; };
struct __attribute__((packed)) Ruf { char marke[4]; Flitzi wer; };
static const char MARKE[] = "FLZ1";
// Der Name geht in einem eigenen Ruf hinaus: Ältere Flitzis nehmen FLZ1 nur in der alten Länge an und überhören FLZN
struct __attribute__((packed)) NamensRuf { char marke[4]; char name[25]; };
static const char NAMENSMARKE[] = "FLZN";

static Preferences ablage;
static SemaphoreHandle_t sperre = nullptr;              // liste und ich: loop() schreibt, die Handy-Seite liest
static QueueHandle_t post = nullptr;
static Flitzi ich, liste[MAX];
static unsigned long gesehen[MAX];
static int anzahl = 0;
static volatile bool an = true;
static NamensRuf heisst = {};                           // leerer Name: Die anderen zeigen seine Nummer

inline bool gueltig(const Flitzi& f) {
  for (int i = 0; i < TEILE; i++) if (f.teil[i] >= VIELE[i]) return false;
  return f.id != 0;
}

inline void gehoert(const uint8_t* d, int n, int dbm) {   // läuft in der WLAN-Aufgabe: nur einwerfen
  if (n != sizeof(Ruf) || dbm < NAH) return;
  Flitzi f;
  memcpy(&f, d + 4, sizeof f);
  if (gueltig(f)) xQueueSend(post, &f, 0);
}

inline String code(const Flitzi& f) {
  String s;
  for (int i = 0; i < TEILE - 1; i++) s += (char)('0' + f.teil[i]);
  if (f.teil[TEILE - 1] < 10) s += '0';
  return s + String(f.teil[TEILE - 1]);
}

inline bool ausCode(const String& s, Flitzi& f) {
  if (s.length() != TEILE + 1) return false;
  for (size_t i = 0; i < s.length(); i++) if (s[i] < '0' || s[i] > '9') return false;
  for (int i = 0; i < TEILE - 1; i++) f.teil[i] = s[i] - '0';
  f.teil[TEILE - 1] = s.substring(TEILE - 1).toInt();
  return gueltig(f);
}

inline void rufe() {
  Ruf r;
  memcpy(r.marke, MARKE, 4); r.wer = ich;
  FlitziFunk::sende(&r, sizeof r);
  NamensRuf n;
  xSemaphoreTake(sperre, portMAX_DELAY);
  n = heisst;
  xSemaphoreGive(sperre);
  FlitziFunk::sende(&n, sizeof n);
}

// Die letzten vier Stellen seiner Funkadresse. Daran erkennt ihn auch der Empfangs-Flitzi
inline uint16_t kennung() {
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
  return mac[4] << 8 | mac[5];
}
inline String nummer() {
  char text[16];
  snprintf(text, sizeof text, "Flitzi %04X", kennung());
  return text;
}

inline void merkeNamen(String name) {
  name.trim();
  size_t n = min(name.length(), sizeof heisst.name - 1);
  while (n && n < name.length() && (name[n] & 0xC0) == 0x80) n--;   // einen Umlaut nicht zerteilen
  xSemaphoreTake(sperre, portMAX_DELAY);
  memcpy(heisst.marke, NAMENSMARKE, 4);
  memset(heisst.name, 0, sizeof heisst.name);
  memcpy(heisst.name, name.c_str(), n);
  xSemaphoreGive(sperre);
  FlitziWeb::heisst(name.substring(0, n), nummer());
}

static const char HTML[] PROGMEM = R"html(
<style>
#ich svg{width:100%;max-width:230px;height:auto;display:block;margin:0 auto 12px;border-radius:24px}
.reihe{display:grid;grid-template-columns:56px 1fr 56px;gap:8px;align-items:center;margin-bottom:8px;text-align:center;font-weight:700;line-height:1.2}.reihe button{padding:0;font-size:24px;background:#1b2a4a}.reihe small{display:block;font-weight:600;color:#4a5a78}
#alle{list-style:none;padding:0;display:grid;grid-template-columns:repeat(auto-fill,minmax(96px,1fr));gap:10px}#alle svg{width:100%;height:auto;display:block;border-radius:14px}
.haken{display:flex;gap:12px;align-items:flex-start;font-weight:600}.haken input{width:28px;height:28px;flex:none;margin:0}.haken .klein{font-weight:400}
</style>
<main>
<section class="karte"><h2>Getroffene Flitzis</h2><p class="klein" id="text"></p><ul id="alle"></ul></section>
<section class="karte"><h2>Euer Flitzi</h2><p class="klein">So sehen ihn die anderen.</p><div id="ich"></div><div id="wahl"></div>
<p id="cm" class="fehler" role="status"></p><p class="klein">Habt ihr einen Flitzi-Code von flitzi.fun? Den tippt ihr unter <a href="/#ein">„Einstellen“</a> ein.</p></section>
<section class="karte"><label class="haken"><input type="checkbox" id="an"><span>Andere Flitzis finden<br><span class="klein">Flitzi funkt dafür nur sein Aussehen, eine Zufallsnummer und seinen Spitznamen, wenn er einen hat. Keinen Ort. Ist er abgeschlossen, funkt er nicht. Ein Empfangs-Flitzi am Laptop kann ihn damit kurz piepen lassen.</span></span></label></section>
</main>
<script>
const $=i=>document.getElementById(i),A=FlitziAvatar;let z=null,uhr=0;
const ART={hutfarbe:"Farbe oben",fahrfarbe:"Farbe unten",nummer:"Startnummer"},viele=k=>k=="nummer"?100:A.viele(k);
const REIHEN=["hut","hutfarbe","antenne","augen","mund","bauch","nummer","fahr","fahrfarbe","hinter"];
$("wahl").innerHTML=REIHEN.map(k=>{const t=ART[k]||A.LISTEN[k][0];return`<div class="reihe" data-k="${k}"><button type="button" data-d="-1" aria-label="${t}: zurück">&#8249;</button><span><small>${t}</small><b></b></span><button type="button" data-d="1" aria-label="${t}: weiter">&#8250;</button></div>`}).join("");
function zeig(){$("ich").innerHTML=A.svg(z,false);document.querySelectorAll(".reihe").forEach(r=>{const k=r.dataset.k;r.querySelector("b").textContent=k=="nummer"?z.nummer:k.endsWith("farbe")?A.FARBNAME[z[k]]:A.LISTEN[k][1][z[k]][0];if(k=="nummer")r.hidden=z.bauch!=1});
document.querySelector('[data-k=nummer]').style.display=z.bauch==1?"":"none"}
const schick=()=>fetch("/freunde/ich?code="+A.code(z),{method:"POST"}).then(r=>{if(!r.ok)throw 0;$("cm").textContent="";flitziCode=A.code(z);zeigeKopf()}).catch(()=>{$("cm").textContent="Flitzi hat es nicht gehört. Bitte noch einmal."});
$("wahl").onclick=e=>{const b=e.target.closest("button");if(!b||!z)return;const k=b.parentNode.dataset.k,n=viele(k);z[k]=(z[k]+ +b.dataset.d+n)%n;zeig();clearTimeout(uhr);uhr=setTimeout(schick,600)};
$("an").onchange=e=>fetch("/freunde/an?an="+(e.target.checked?1:0),{method:"POST"}).catch(()=>{});
let da="";
async function stand(){try{const s=await(await fetch("/freunde/stand",{cache:"no-store"})).json();if(!z){z=A.ausCode(s.ich);zeig();$("an").checked=s.an}
const n=s.freunde.length;$("text").textContent=n?n==1?"Einer. Wer kommt als Nächstes?":n+" verschiedene.":"Noch keiner. Haltet zwei Flitzis nah zusammen, dann winken sie sich zu.";
if(da!=s.freunde.join()){da=s.freunde.join();$("alle").innerHTML=s.freunde.map(c=>"<li>"+A.svg(A.ausCode(c),false)+"</li>").reverse().join("")}}catch(e){}}
stand();setInterval(stand,3000);
</script>)html";

inline void standSenden() {
  WebServer& s = FlitziWeb::intern::server;
  xSemaphoreTake(sperre, portMAX_DELAY);
  String t = "{\"an\":" + String(an ? "true" : "false") + ",\"ich\":\"" + code(ich) + "\",\"freunde\":[";
  for (int i = 0; i < anzahl; i++) { if (i) t += ","; t += "\"" + code(liste[i]) + "\""; }
  xSemaphoreGive(sperre);
  s.sendHeader("Cache-Control", "no-store");
  s.send(200, "application/json", t + "]}");
}

inline void ichSeite() {
  WebServer& s = FlitziWeb::intern::server;
  Flitzi neu = ich;
  if (!ausCode(s.arg("code"), neu)) { s.send(400, "text/plain; charset=utf-8", "Den Code kenne ich nicht."); return; }
  xSemaphoreTake(sperre, portMAX_DELAY);
  ich = neu;
  ablage.putBytes("ich", &ich, sizeof ich);
  xSemaphoreGive(sperre);
  FlitziWeb::siehtAus(code(ich));
  s.send(204);
}

}  // namespace intern

inline int zahl() { return intern::anzahl; }
inline bool findbar() { return intern::an; }             // „Andere Flitzis finden“ ist an
inline uint16_t kennung() { return intern::kennung(); }
inline String eigenerName() {                                // leer: Er hat keinen
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  String s = intern::heisst.name;
  xSemaphoreGive(intern::sperre);
  return s;
}

inline void start() {
  using namespace intern;
  if (sperre) return;
  sperre = xSemaphoreCreateMutex();
  post = xQueueCreate(8, sizeof(Flitzi));
  FlitziFunk::hoere(MARKE, gehoert);
  ablage.begin("freunde", false);
  if (ablage.getBytes("ich", &ich, sizeof ich) != sizeof ich || !gueltig(ich)) {   // beim ersten Mal: irgendein Flitzi
    ich.id = esp_random() | 1;
    for (int i = 0; i < TEILE; i++) ich.teil[i] = esp_random() % VIELE[i];
    ablage.putBytes("ich", &ich, sizeof ich);
  }
  FlitziWeb::siehtAus(code(ich));
  an = ablage.getBool("an", true);
  merkeNamen(ablage.getString("name", ""));
  anzahl = ablage.getBytesLength("liste") ? ablage.getBytes("liste", liste, sizeof liste) / sizeof(Flitzi) : 0;
  FlitziWeb::freunde(anzahl);
  WebServer& s = FlitziWeb::intern::server;
  s.on("/freunde", HTTP_GET, [] { FlitziWeb::intern::sendeSeite("Flitzi-Freunde", false, HTML); });
  s.on("/freunde/stand", HTTP_GET, standSenden);
  s.on("/freunde/ich", HTTP_POST, ichSeite);
  s.on("/freunde/an", HTTP_POST, [] { an = FlitziWeb::intern::server.arg("an") == "1"; ablage.putBool("an", an); FlitziWeb::intern::server.send(204); });
  s.on("/freunde/name", HTTP_POST, [] {
    merkeNamen(FlitziWeb::intern::server.arg("name"));
    ablage.putString("name", heisst.name);
    FlitziWeb::intern::server.send(204);
  });
  s.on("/avatar.js", HTTP_GET, [] {
    WebServer& s = FlitziWeb::intern::server;
    s.sendHeader("Content-Encoding", "gzip"); s.sendHeader("Cache-Control", "no-cache");
    s.send_P(200, "text/javascript; charset=utf-8", (PGM_P)FlitziLogbuch::AVATAR, sizeof FlitziLogbuch::AVATAR);
  });
}

// Klassen-Modus: nicht rufen, und wer trotzdem zu hören war, zählt nicht
inline void weghoeren() { if (intern::post) xQueueReset(intern::post); }

// In jedem loop(). Ruft und hört. Ein neuer Freund ist sofort gespeichert.
inline Treffen lauf() {
  using namespace intern;
  static unsigned long naechster = 3000;
  if ((long)(millis() - naechster) > 0) {
    naechster = millis() + 2000 + esp_random() % 1500;  // nicht im Takt, sonst rufen zwei immer gleichzeitig
    if (an) rufe();
  }
  Treffen t = NIEMAND;
  Flitzi f;
  while (post && xQueueReceive(post, &f, 0) == pdTRUE) {
    if (!an || f.id == ich.id) continue;
    int i = 0;
    while (i < anzahl && liste[i].id != f.id) i++;
    if (i == MAX) continue;                             // 50 Freunde, mehr merkt er sich nicht
    bool neu = i == anzahl, anders = neu || memcmp(&liste[i], &f, sizeof f);
    if (anders) {                                       // neu oder umgezogen
      xSemaphoreTake(sperre, portMAX_DELAY);
      liste[i] = f; if (neu) anzahl++;
      xSemaphoreGive(sperre);
      ablage.putBytes("liste", liste, anzahl * sizeof(Flitzi));
      FlitziWeb::freunde(anzahl);
    }
    if (neu) t = NEUER;
    else if (t == NIEMAND && (!gesehen[i] || millis() - gesehen[i] > WIEDER)) t = BEKANNTER;
    gesehen[i] = millis() | 1;
  }
  return t;
}

}  // namespace FlitziFreunde
