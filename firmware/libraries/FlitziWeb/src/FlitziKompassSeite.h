// FlitziKompassSeite: die Handy-Seite „Kompass einrichten“ unter „Einstellen“. Die Acht dazu steht auf Flitzis Display, siehe FlitziAcht.h.
//
//   FlitziKompassSeite::start();                      // in setup(), vor FlitziWeb::start(): Seite /kompass
//   if (FlitziKompassSeite::offen()) …                // in loop(): Die Seite ist gerade zu sehen
//   if (FlitziKompassSeite::losgedrueckt()) …         // jemand hat auf „Los geht’s“ oder „Abbrechen“ getippt
//   FlitziKompassSeite::zeige(FlitziKompassSeite::LAEUFT, 40);   // das steht gleich am Handy, geschafft sind 40 Prozent der Acht
//   FlitziKompassSeite::halt("Es läuft noch …");      // geht gerade nicht, nullptr: geht wieder
#pragma once
#include <FlitziWeb.h>

namespace FlitziKompassSeite {
enum Stand : uint8_t { NOCH_NIE, EINGESTELLT, UNGEFAEHR, LAEUFT, FERTIG, ZU_LANGE, SIEHT_NACH };
namespace intern {
static volatile uint32_t gefragt = 0;
static volatile bool los = false;
static volatile int stand = SIEHT_NACH, prozent = 0;
static const char* volatile grund = nullptr;

static const char HTML[] PROGMEM = R"html(
<main><section class="karte"><div role="status"><h2 id="t">Kompass</h2><p id="p">Flitzi sieht nach …</p></div><progress id="w" max="100" value="0" aria-label="So viel von der Acht ist geschafft" style="width:100%;height:18px;accent-color:#ff7a2f" hidden></progress>
<button type="button" id="b" hidden>Los geht’s</button></section>
<section class="karte"><p style="margin:0">Haltet beim Einstellen Abstand zu Eisen, Lautsprechern und Autos. Das Handy legt ihr am besten weg, es hat auch Magnete. Den Kompass findet ihr bei den Forscher-Werkzeugen.</p></section></main>
<script>
const $=i=>document.getElementById(i);let weg=0;
const TEXT=[["Noch nicht eingestellt","Tippt auf den Knopf und legt das Handy weg. Dann malt ihr mit Flitzi Achten in die Luft."],["Der Kompass ist eingestellt","Flitzi merkt es sich, auch wenn er aus war. Zeigt er trotzdem falsch, stellt ihn neu ein."],["Der Kompass ist ungefähr eingestellt","Er ist sich gerade nicht ganz sicher. Ein paar Achten machen ihn genauer."],["Malt Achten in die Luft!","Kippt Flitzi dabei kräftig. Auf seinem Display rollt ein Ball mit, bis „Geschafft!“ dasteht."],["Geschafft!","Der Kompass ist eingestellt. Flitzi merkt es sich, auch wenn er aus war."],["Das hat zu lange gedauert","Flitzi wurde eine Minute lang nicht gekippt. Versucht es einfach noch einmal."],["Kompass","Flitzi sieht nach …"]];
const setze=(i,t)=>{if($(i).textContent!==t)$(i).textContent=t};
$("b").onclick=()=>{$("b").disabled=true;fetch("/kompass",{method:"POST"}).catch(()=>{}).finally(()=>setTimeout(()=>{$("b").disabled=false},800))};
async function stand(){try{const c=new AbortController(),u=setTimeout(()=>c.abort(),2500),r=await fetch("/kompass/stand",{cache:"no-store",signal:c.signal}),s=await r.json();clearTimeout(u);weg=0;
const x=s.halt?["Gerade geht es nicht",s.halt]:TEXT[s.s];setze("t",x[0]);setze("p",x[1]);setze("b",s.s==3?"Abbrechen":s.s?"Neu einstellen":"Los geht’s");
$("b").hidden=!!s.halt||s.s==6;$("w").hidden=!!s.halt||s.s!=3;$("w").value=s.p||0}
catch(e){if(++weg>3){setze("t","Flitzi antwortet nicht");setze("p","Ist das Handy noch in seinem WLAN?");$("b").hidden=$("w").hidden=true}}
setTimeout(stand,400)}
stand();
</script>)html";
}  // namespace intern

inline void start() {
  using namespace intern;
  WebServer& s = FlitziWeb::intern::server;
  s.on("/kompass", HTTP_GET, [] { FlitziWeb::intern::sendeSeite("Kompass einrichten", false, HTML); });
  s.on("/kompass", HTTP_POST, [] { los = true; FlitziWeb::intern::server.send(204); });
  s.on("/kompass/stand", HTTP_GET, [] {
    WebServer& s = FlitziWeb::intern::server;
    if (!gefragt || (int32_t)(millis() - gefragt) > 4000) stand = SIEHT_NACH;   // loop() antwortet gleich. Bis dahin nichts Altes behaupten
    gefragt = millis() | 1;
    const char* warum = grund;
    s.sendHeader("Cache-Control", "no-store");
    s.send(200, "application/json", warum ? String("{\"halt\":\"") + warum + "\"}" : "{\"s\":" + String((int)stand) + ",\"p\":" + String((int)prozent) + "}");
  });
}
inline bool offen() { return intern::gefragt && (int32_t)(millis() - intern::gefragt) < 4000; }
inline bool losgedrueckt() { const bool ja = intern::los; intern::los = false; return ja; }
inline void zeige(Stand stand, int prozent = 0) { intern::stand = stand; intern::prozent = prozent; }
inline void halt(const char* warum) { intern::grund = warum; }
}  // namespace FlitziKompassSeite
