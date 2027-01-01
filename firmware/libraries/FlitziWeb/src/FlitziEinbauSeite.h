// FlitziEinbauSeite: die Handy-Seite „Sensor einrichten“ unter „Einstellen“. Was dabei gerechnet wird, steht in FlitziEinbau.h.
//
//   FlitziEinbauSeite::start();                       // in setup(), vor FlitziWeb::start(): Seite /einbau
//   if (FlitziEinbauSeite::offen()) …                 // in loop(): Die Seite ist gerade zu sehen
//   if (FlitziEinbauSeite::losgedrueckt()) …          // jemand hat auf „Los geht’s“ getippt
//   FlitziEinbauSeite::zeige(FlitziEinbau::KIPPEN);   // das steht gleich am Handy
//   FlitziEinbauSeite::halt("Es läuft noch …");       // geht gerade nicht, nullptr: geht wieder
#pragma once
#include <FlitziWeb.h>

namespace FlitziEinbauSeite {
namespace intern {
static volatile uint32_t gefragt = 0;
static volatile bool los = false;
static volatile int schritt = 0;
static const char* volatile grund = nullptr;

static const char HTML[] PROGMEM = R"html(
<main><section class="karte" id="k" role="status"><h2 id="t">Rollt oder kippt etwas falsch herum?</h2><p id="p">Dann sitzt der Bewegungssensor in eurer Box anders als gedacht. Flitzi findet selbst heraus, wie. Stellt ihn so hin, wie ihr ihn beim Spielen haltet: Display nach oben, die untere Kante vom Bild zu euch.</p>
<button type="button" id="b">Los geht’s</button></section>
<section class="karte"><p style="margin:0">Ob alles stimmt, prüft ihr im <a href="/test">Selbsttest</a> bei „Richtungen“.</p></section></main>
<script>
const $=i=>document.getElementById(i);let war=-1,weg=0;
const TEXT={1:["1. Flach hinlegen","Legt Flitzi flach auf den Tisch und lasst ihn kurz los. Das Display schaut nach oben, die untere Kante vom Bild zeigt zu euch."],2:["2. Zu euch kippen","Kippt Flitzi jetzt langsam zu euch, bis ihr gut aufs Display schaut. So bleiben, bis er sich meldet."],3:["Fertig!","Flitzi weiß jetzt, wo rechts, links, vorne und hinten ist. Er merkt es sich auch, wenn er aus war."],4:["Das hat zu lange gedauert","Es hat sich nichts geändert. Versucht es einfach noch einmal."]};
$("b").onclick=()=>{$("b").disabled=true;fetch("/einbau",{method:"POST"}).catch(()=>{})};
async function stand(){try{const c=new AbortController(),u=setTimeout(()=>c.abort(),2500),r=await fetch("/einbau/stand",{cache:"no-store",signal:c.signal}),s=await r.json();clearTimeout(u);
if(weg>3)war=-1;weg=0;const jetzt=s.halt||s.s;if(jetzt!==war&&(jetzt||war!=-1)){war=jetzt;const x=s.halt?["Gerade geht es nicht",s.halt]:TEXT[s.s];if(x){$("t").textContent=x[0];$("p").textContent=x[1]}
$("b").textContent=s.s>2?"Noch einmal":"Los geht’s"}
const mitten=s.s==1||s.s==2;$("b").hidden=mitten||!!s.halt;if(mitten)$("b").disabled=false}
catch(e){if(++weg>3){$("t").textContent="Flitzi antwortet nicht";$("p").textContent="Ist das Handy noch in seinem WLAN?"}}
setTimeout(stand,400)}
stand();
</script>)html";
}  // namespace intern

inline void start() {
  using namespace intern;
  WebServer& s = FlitziWeb::intern::server;
  s.on("/einbau", HTTP_GET, [] { schritt = 0; FlitziWeb::intern::server.send(200, "text/html; charset=utf-8", FlitziWeb::intern::seite("Sensor einrichten", false, HTML)); });
  s.on("/einbau", HTTP_POST, [] { los = true; FlitziWeb::intern::server.send(204); });
  s.on("/einbau/stand", HTTP_GET, [] {
    WebServer& s = FlitziWeb::intern::server;
    gefragt = millis() | 1;
    const char* warum = grund;
    s.sendHeader("Cache-Control", "no-store");
    s.send(200, "application/json", warum ? String("{\"halt\":\"") + warum + "\"}" : "{\"s\":" + String(schritt) + "}");
  });
}
inline bool offen() { return intern::gefragt && (int32_t)(millis() - intern::gefragt) < 4000; }
inline bool losgedrueckt() { const bool ja = intern::los; intern::los = false; return ja; }
inline void zeige(int schritt) { intern::schritt = schritt; }
inline void halt(const char* warum) { intern::grund = warum; }
}  // namespace FlitziEinbauSeite
