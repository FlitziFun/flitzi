// FlitziListe – „Unsere Lieder“: eine Seite auf Flitzis WLAN, auf der ihr Lieder einfügt, einspielt und anhört.
//
//   FlitziListe::start(LittleFS);            // einmal in setup(), nach FlitziWeb::start() und LittleFS.begin(true)
//   FlitziListe::start(LittleFS, true);      // nur einfügen, hochladen, speichern: ohne Klavier und Vorspielen
//   if (FlitziListe::neu()) …                // einmal true, wenn jemand gespeichert hat
//   String lieder = FlitziListe::alle();
//
// Eine Zeile pro Lied, siehe FlitziMelodie.h. Die Liste liegt in /lieder.txt und bleibt bei neuer Firmware erhalten.
#pragma once

#include <FS.h>
#include "FlitziWeb.h"

namespace FlitziListe {
static const size_t MAX_BYTES = 40000;       // reicht für mehr als 100 Lieder

namespace intern {
static fs::FS* dateien = nullptr;
static SemaphoreHandle_t sperre = nullptr;
static volatile bool geaendert = false;
static bool kurz = false;

static const char LIES[] PROGMEM = R"js(// Liest eine Zeile wie FlitziMelodie.h: {titel,wer,noten:[[Ton oder 0, Viertel]],b,fehler}
function lies(z){z=z.trim();const t=z.split(":"),n=t.length,vor=n>2?t[n-2]:null;
const gut=vor!==null&&vor.split(",").every(x=>/^\s*([dobsl]\s*=.*)?$/i.test(x)),kopf=gut?t.slice(0,-2).join(":"):n>1&&!t[n-1].trim()?t.slice(0,-1).join(":"):z;
const m=/^(.*?) [-–] (.*)$/.exec(kopf),r={titel:(m?m[1]:kopf).trim(),wer:m?m[2].trim():"",noten:[],b:63,fehler:""};
if(!r.titel)r.fehler="Der Titel fehlt.";
if(!gut){if(/:\s*(\d*[a-hp]#?\d?\.?\s*,\s*){2}/i.test(z))r.fehler="Zwischen Titel und Noten fehlt der Teil wie d=4,o=5,b=120.";return r}
let d=4,o=6;vor.split(",").forEach(x=>{const k=x.trim()[0],w=parseInt(x.split("=")[1]);if(!w)return;if(/d/i.test(k))d=w;if(/o/i.test(k))o=w;if(/b/i.test(k))r.b=Math.min(900,Math.max(20,w))});
for(const x of t[n-1].split(",")){if(!x.trim())continue;const q=/^\s*(\d*)([a-hp])([#_]?)(\.?)(\d?)(\.?)\s*$/i.exec(x);if(!q){r.fehler="Die Note „"+x.trim().slice(0,12)+"“ kenne ich nicht.";r.noten=[];return r}
const k=q[2].toLowerCase().replace("h","b");r.noten.push([k=="p"?0:12*(Math.min(7,Math.max(3,+q[5]||o))+1)+{c:0,d:2,e:4,f:5,g:7,a:9,b:11}[k]+(q[3]?1:0),4/(+q[1]||d)*(q[4]||q[6]?1.5:1)])}
return r}
)js";

static const char HTML[] PROGMEM = R"html(
<style>
textarea{width:100%;min-height:220px;border:3px solid #dbe6f2;border-radius:14px;padding:10px 12px;font:15px/1.45 ui-monospace,Menlo,Consolas,monospace;color:#1b2a4a;white-space:pre;overflow:auto}
input[type=text]{font-size:18px}.zwei{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:10px}
#liste{list-style:none;padding:0;max-height:380px;overflow:auto}#liste li{display:flex;align-items:center;gap:10px;padding:6px 0;border-top:1px solid #dbe6f2}
#liste button{width:48px;min-width:48px;padding:0;background:#1b2a4a}#liste span{min-width:0;overflow-wrap:anywhere}#liste small{display:block;color:#4a5a78}#liste .fehler small{color:#c0392b}
#tasten{position:relative;height:150px;margin:10px 0;touch-action:none;user-select:none;-webkit-user-select:none}
#tasten button{position:absolute;top:0;height:100%;min-height:0;padding:0;background:#fff;border:2px solid #1b2a4a;border-radius:0 0 8px 8px}#tasten .s{height:60%;background:#1b2a4a;z-index:1}#tasten .an{background:#ffc24b}
</style>
<main>
<section class="karte"><h2>Lieder einfügen</h2>
<p class="klein">Eine Zeile pro Lied: <b>Titel - Sänger:</b> und dahinter die Melodie als Klingelton-Text (RTTTL). Ohne Melodie kann Flitzi das Lied nicht spielen.</p>
<label for="text" class="klein"><b>Eure Liste</b></label>
<textarea id="text" autocapitalize="off" autocorrect="off" autocomplete="off" spellcheck="false" placeholder="Bruder Jakob - Kinderlied:d=4,o=5,b=160:c,d,e,c,c,d,e,c"></textarea>
<p><label class="klein" for="datei"><b>Oder eine Textdatei dazuladen</b></label><br><input type="file" id="datei" accept=".txt,.rtttl,text/plain"></p>
<button type="button" id="speichern">Speichern</button>
<div class="zwei"><button type="button" class="hell" id="kopieren">Alle kopieren</button><button type="button" class="hell" id="leeren">Alles leeren</button></div>
<p id="sagt" class="klein" role="status"></p></section>
<section class="karte"><h2>Selbst einspielen</h2>
<p class="klein">Tippt die Melodie auf den Tasten. Flitzi merkt sich Töne und Pausen.</p>
<div id="tasten"></div>
<div class="zwei"><button type="button" class="hell" id="hoeren">Anhören</button><button type="button" class="hell" id="nochmal">Von vorn</button></div>
<p style="margin-bottom:0"><label class="klein" for="titel">Titel</label><input type="text" id="titel" maxlength="60" autocomplete="off"><label class="klein" for="wer">Sänger oder Band</label><input type="text" id="wer" maxlength="60" autocomplete="off"></p>
<button type="button" id="dazu">Zur Liste dazu</button><p id="klavierSagt" class="klein" role="status"></p></section>
<section class="karte"><h2 id="listeTitel">Alle Lieder</h2><p class="klein">Nicht spicken, wenn ihr mitratet! Auf ▶ tippen spielt das Lied auf dem Handy.</p><ul id="liste"></ul></section>
</main>
<script>
const $=i=>document.getElementById(i),MAX=40000;
/*LIES*/
let ac,laut=[];
function still(){laut.forEach(o=>{try{o.stop()}catch(e){}});laut=[]}
function ton(m,wann,lang){ac=ac||new(window.AudioContext||webkitAudioContext)();ac.resume();const o=ac.createOscillator(),g=ac.createGain(),t=ac.currentTime+wann;o.type="triangle";o.frequency.value=440*2**((m-69)/12);
g.gain.setValueAtTime(.35,t);g.gain.exponentialRampToValueAtTime(.001,t+Math.max(.09,lang));o.connect(g).connect(ac.destination);o.start(t);o.stop(t+Math.max(.1,lang));laut.push(o)}
function spiel(r){still();let t=.05;r.noten.forEach(([m,l])=>{const s=l*60/r.b;if(m)ton(m,t,s*.95);t+=s})}
function zeilen(){return $("text").value.split(/\r?\n/).map((z,i)=>[z.trim(),i+1]).filter(z=>z[0])}
function zeige(){const l=zeilen().map(([z,i])=>[lies(z),i]),mit=l.filter(x=>x[0].noten.length&&!x[0].fehler).length;
$("listeTitel").textContent=l.length==1?"1 Lied":l.length+" Lieder"+(l.length?", "+mit+" mit Melodie":"");
$("liste").replaceChildren(...l.map(([r,i])=>{const li=document.createElement("li"),b=document.createElement("button"),s=document.createElement("span"),k=document.createElement("small");
b.type="button";b.textContent="▶";b.setAttribute("aria-label",r.titel+" anhören");b.disabled=!r.noten.length;b.onclick=()=>spiel(r);li.className=r.fehler?"fehler":"";
s.textContent=r.titel;k.textContent=r.fehler?"Zeile "+i+": "+r.fehler:(r.wer||"Sänger fehlt")+(r.noten.length?"":" · Melodie fehlt");s.append(k);li.append(b,s);return li}))}
function sag(t,k){$("sagt").textContent=t;$("sagt").className=k||"klein"}
let warte;$("text").oninput=()=>{clearTimeout(warte);warte=setTimeout(zeige,400);sag("Noch nicht gespeichert.")};
$("datei").onchange=async()=>{const f=$("datei").files[0];if(!f)return;if(f.size>MAX)return sag("Die Datei ist zu groß.","fehler");const alt=$("text").value.trim(),t=(await f.text()).replace(/^\uFEFF/,"").trim();
const da=new Set(alt.split(/\r?\n/).map(z=>z.trim())),neu=t.split(/\r?\n/).filter(z=>z.trim()&&!da.has(z.trim()));$("text").value=[alt,...neu].filter(Boolean).join("\n");$("datei").value="";zeige();sag(neu.length+" Zeilen dazugeladen. Jetzt noch speichern.")};
$("speichern").onclick=async()=>{const alle=zeilen(),gut=alle.filter(z=>!lies(z[0]).fehler),schlecht=alle.length-gut.length,t=gut.map(z=>z[0]).join("\n");
if(new Blob([t]).size>MAX)return sag("Das sind zu viele Lieder. Löscht ein paar Zeilen.","fehler");
$("speichern").disabled=true;try{const r=await fetch("/lieder",{method:"POST",headers:{"Content-Type":"text/plain"},body:t+"\n"});if(!r.ok)throw 0;
sag((gut.length==1?"1 Lied":gut.length+" Lieder")+" gespeichert."+(schlecht?" "+schlecht+(schlecht==1?" Zeile hat einen Fehler und fehlt":" Zeilen haben einen Fehler und fehlen")+" noch, siehe unten.":""),schlecht?"fehler":"ok")}catch(e){sag("Das hat nicht geklappt. Ist das Handy noch im WLAN „Flitzi“?","fehler")}$("speichern").disabled=false;zeige()};
$("kopieren").onclick=()=>{$("text").select();sag(document.execCommand("copy")?"Kopiert. Hebt die Liste zum Beispiel in einer Notiz auf.":"Bitte von Hand markieren und kopieren.")};
$("leeren").onclick=()=>{if(confirm("Die ganze Liste leeren? Erst mit „Speichern“ ist sie wirklich weg.")){$("text").value="";zeige();sag("Leer. Noch nicht gespeichert.")}};
// Klavier: jede Taste merkt sich, wann sie kam; die Zeit bis zur nächsten wird zur Notenlänge
let spur=[];const NAMEN=["c","c#","d","d#","e","f","f#","g","g#","a","a#","b"];
{let w=0;const W=100/10;for(let i=0;i<17;i++){const s=NAMEN[i%12].length>1,b=document.createElement("button");b.type="button";b.className=s?"s":"";b.setAttribute("aria-label",NAMEN[i%12].toUpperCase()+(i>11?" hoch":""));
b.style.left=(s?w*W-W*.3:w*W)+"%";b.style.width=(s?W*.6:W)+"%";if(!s)w++;
b.onpointerdown=e=>{e.preventDefault();still();ton(72+i,0,.5);spur.push([i,performance.now()]);b.classList.add("an");setTimeout(()=>b.classList.remove("an"),150);$("klavierSagt").textContent=spur.length==1?"1 Ton":spur.length+" Töne"};$("tasten").append(b)}}
function gespielt(){const L=[["16",125],["8",250],["8.",375],["4",500],["4.",750],["2",1000],["2.",1500],["1",2000]];
return "d=4,o=5,b=120:"+spur.map(([i,t],k)=>{const ms=k+1<spur.length?spur[k+1][1]-t:600,l=L.reduce((a,b)=>Math.abs(Math.log(b[1]/ms))<Math.abs(Math.log(a[1]/ms))?b:a)[0];return l.replace(".","")+NAMEN[i%12]+(i>11?"6":"")+(l.includes(".")?".":"")}).join(",")}
$("hoeren").onclick=()=>{if(spur.length)spiel(lies("x:"+gespielt()))};
$("nochmal").onclick=()=>{still();spur=[];$("klavierSagt").textContent="Los geht's, von vorn."};
$("dazu").onclick=()=>{const t=$("titel").value.replace(/:/g," ").trim(),w=$("wer").value.replace(/:/g," ").trim(),m=$("klavierSagt");if(!t)return m.textContent="Wie heißt das Lied? Der Titel fehlt noch.";if(spur.length<3)return m.textContent="Spielt erst ein paar Töne.";
$("text").value=[$("text").value.trim(),t+" - "+(w||"?")+":"+gespielt()].filter(Boolean).join("\n");spur=[];$("titel").value=$("wer").value="";m.textContent="Dazu damit!";zeige();$("speichern").click()};
fetch("/lieder.txt",{cache:"no-store"}).then(r=>r.ok?r.text():"").then(t=>{if(!$("text").value)$("text").value=t.trim();zeige()}).catch(zeige);
</script>)html";

// Kurze Seite für das Song-Quiz im Tacho-Programm: nur einfügen, hochladen, speichern
static const char KURZ[] PROGMEM = R"kurz(
<style>
textarea{width:100%;min-height:300px;border:3px solid #dbe6f2;border-radius:14px;padding:10px 12px;font:15px/1.45 ui-monospace,Menlo,Consolas,monospace;color:#1b2a4a;white-space:pre;overflow:auto}
</style>
<main><section class="karte"><h2>Lieder für das Song-Quiz</h2>
<p class="klein">Eine Zeile pro Lied: <b>Titel - Sänger:</b> und dahinter die Melodie als Klingelton-Text (RTTTL).</p>
<label for="text" class="klein"><b>Eure Liste</b></label>
<textarea id="text" autocapitalize="off" autocorrect="off" autocomplete="off" spellcheck="false" placeholder="Bruder Jakob - Kinderlied:d=4,o=5,b=160:c,d,e,c,c,d,e,c"></textarea>
<p><label class="klein" for="datei"><b>Oder eine Textdatei dazuladen</b></label><br><input type="file" id="datei" accept=".txt,.rtttl,text/plain"></p>
<button type="button" id="speichern" disabled>Speichern</button>
<p id="sagt" class="klein" role="status" style="white-space:pre-line">Eure Liste wird geladen …</p></section></main>
<script>
const $=i=>document.getElementById(i),MAX=40000;
/*LIES*/
function zeilen(){return $("text").value.split(/\r?\n/).map((z,i)=>[z.trim(),i+1]).filter(z=>z[0])}
function sag(t,k){$("sagt").textContent=t;$("sagt").className=k||"klein"}
$("text").oninput=()=>sag("Noch nicht gespeichert.");
$("datei").onchange=async()=>{const f=$("datei").files[0];if(!f)return;if(f.size>MAX)return sag("Die Datei ist zu groß.","fehler");const alt=$("text").value.trim(),t=(await f.text()).replace(/^\uFEFF/,"").trim();
const da=new Set(alt.split(/\r?\n/).map(z=>z.trim())),neu=t.split(/\r?\n/).filter(z=>z.trim()&&!da.has(z.trim()));$("text").value=[alt,...neu].filter(Boolean).join("\n");$("datei").value="";sag(neu.length+" Zeilen dazugeladen. Jetzt noch speichern.")};
$("speichern").onclick=async()=>{const alle=zeilen().map(([z,i])=>{const r=lies(z);return[z,i,r.fehler||(r.noten.length?"":"Die Melodie fehlt.")]}),gut=alle.filter(z=>!z[2]),schlecht=alle.filter(z=>z[2]),t=gut.map(z=>z[0]).join("\n");
if(!alle.length&&!confirm("Die Liste ist leer. Wirklich alle Lieder auf Flitzi löschen?"))return;
if(alle.length&&!gut.length)return sag("Nichts gespeichert.\nZeile "+schlecht[0][1]+": "+schlecht[0][2],"fehler");
if(new Blob([t]).size>MAX)return sag("Das sind zu viele Lieder. Löscht ein paar Zeilen.","fehler");
$("speichern").disabled=true;try{const r=await fetch("/lieder",{method:"POST",headers:{"Content-Type":"text/plain"},body:t+"\n"});if(!r.ok)throw 0;
sag((gut.length==1?"1 Lied":gut.length+" Lieder")+" gespeichert."+(schlecht.length?"\nDiese Zeilen fehlen noch:\n"+schlecht.slice(0,8).map(z=>"Zeile "+z[1]+": "+z[2]).join("\n")+(schlecht.length>8?"\nund "+(schlecht.length-8)+" weitere":""):""),schlecht.length?"fehler":"ok")}catch(e){sag("Das hat nicht geklappt. Ist das Handy noch im WLAN „Flitzi“?","fehler")}$("speichern").disabled=false};
fetch("/lieder.txt",{cache:"no-store"}).then(r=>{if(!r.ok)throw 0;return r.text()}).then(t=>{const da=t.trim();$("text").value=[da,$("text").value.trim()].filter(Boolean).join("\n");const n=zeilen().length;sag(n==1?"1 Lied ist auf Flitzi.":n+" Lieder sind auf Flitzi.");$("speichern").disabled=false}).catch(()=>sag("Die Liste ließ sich nicht laden. Bitte die Seite neu öffnen.","fehler"));
</script>)kurz";

inline void speichern() {
  WebServer& s = FlitziWeb::intern::server;
  String t = s.arg("plain");
  if (t.length() > MAX_BYTES) { s.send(413); return; }
  if (!t.isEmpty() && !t.endsWith("\n")) t += "\n";
  xSemaphoreTake(sperre, portMAX_DELAY);
  File f = dateien->open("/lieder.neu", "w");       // erst daneben schreiben: Geht der Strom aus, bleibt die alte Liste ganz
  bool ok = f && f.print(t) == t.length();
  if (f) f.close();
  if (ok) { dateien->remove("/lieder.txt"); ok = dateien->rename("/lieder.neu", "/lieder.txt"); }
  if (!ok) dateien->remove("/lieder.neu");
  xSemaphoreGive(sperre);
  if (ok) geaendert = true;
  s.send(ok ? 204 : 507);
}
}  // namespace intern

inline String alle();
inline void start(fs::FS& dateisystem, bool kurz = false) {
  using namespace intern;
  if (sperre) return;
  dateien = &dateisystem;
  sperre = xSemaphoreCreateMutex();
  if (!dateien->exists("/lieder.txt") && dateien->exists("/lieder.neu")) dateien->rename("/lieder.neu", "/lieder.txt");
  intern::kurz = kurz;
  WebServer& s = FlitziWeb::intern::server;
  s.on("/lieder", HTTP_GET, [] {
    String h = FlitziWeb::intern::seite("Unsere Lieder", false, intern::kurz ? KURZ : HTML);
    h.replace("/*LIES*/", LIES);
    FlitziWeb::intern::server.send(200, "text/html; charset=utf-8", h);
  });
  s.on("/lieder", HTTP_POST, speichern);
  s.on("/lieder.txt", HTTP_GET, [] {
    FlitziWeb::intern::server.sendHeader("Cache-Control", "no-store");
    FlitziWeb::intern::server.send(200, "text/plain; charset=utf-8", alle());
  });
  FlitziWeb::verweis("Unsere Lieder", "/lieder", kurz ? "Lieder für das Song-Quiz einfügen und speichern." : "Lieder einfügen, selbst einspielen und anhören.");
}

inline bool neu() { bool n = intern::geaendert; intern::geaendert = false; return n; }

// Alle Lieder, frisch aus der Datei, eine Zeile pro Lied
inline String alle() {
  if (!intern::sperre) return "";
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  String t;
  File f = intern::dateien->open("/lieder.txt");
  if (f) { t = f.readString(); f.close(); }
  xSemaphoreGive(intern::sperre);
  return t;
}
}  // namespace FlitziListe
