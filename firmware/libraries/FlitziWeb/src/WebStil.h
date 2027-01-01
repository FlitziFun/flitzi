// Was jede Handy-Seite braucht: Aussehen, Flitzis Kopf und das Menü unten.
// Gehört zu FlitziWeb.h. Dort steht, wie man es benutzt.
#pragma once
#include "WebZustand.h"

namespace FlitziWeb {
namespace intern {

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
[hidden]{display:none!important}
/* Alles zum Antippen sieht gleich aus: orange tut etwas, weiß mit dunklem Rand ist die zweite Wahl, ein heller Kasten mit orangem Pfeil öffnet etwas */
.zeile,summary{display:flex;align-items:center;justify-content:space-between;gap:12px;min-height:56px;padding:8px 16px;margin:10px 0 0;background:#eef5fb;border:3px solid #dbe6f2;border-radius:14px;color:#1b2a4a;font-weight:800;text-decoration:none;cursor:pointer;list-style:none}.zeile:first-child{margin-top:0}.zeile b{font-size:18px}.zeile .klein{font-weight:400}
summary::-webkit-details-marker{display:none}.zeile i,summary::after{content:"\203A";color:#ff7a2f;font:800 34px/1 system-ui}summary::after{transform:rotate(90deg)}details[open]>summary::after{transform:rotate(-90deg)}details[open]>summary{margin-bottom:12px}
.nummer{font-size:40px;font-weight:800;letter-spacing:2px;line-height:1.2;white-space:nowrap;-webkit-user-select:all;user-select:all}

.uhr{font-size:56px;font-weight:800;line-height:1;letter-spacing:1px}.klein{color:#4a5a78;font-size:15px}
.werte{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:10px}
.wert{background:#eef5fb;border-radius:12px;padding:10px 12px}.wert b{display:block;font-size:26px}
ul{margin:0;padding-left:20px}
button,input{font:inherit}input[type=file]{max-width:100%}::file-selector-button{font:inherit;font-weight:800;min-height:48px;margin-right:10px;padding:8px 16px;background:#fff;color:#1b2a4a;border:3px solid #1b2a4a;border-radius:14px}a:not([class]){color:#1b2a4a;font-weight:800}
input[type=text]{width:100%;min-height:52px;border:3px solid #dbe6f2;border-radius:14px;padding:8px 14px;margin-bottom:10px;font-size:22px;font-weight:700;color:#1b2a4a}
button{background:#ff7a2f;color:#fff;border:0;border-radius:14px;padding:12px 20px;font-weight:800;min-height:48px;width:100%}
button:disabled{background:#9aa3b5}button,a,summary,label{touch-action:manipulation}button:not(:disabled):active,.zeile:active{filter:brightness(.8);transform:scale(.97)}
.knopfLink{display:block;text-align:center;background:#ff7a2f;color:#fff;border-radius:14px;padding:12px 20px;font-weight:800;text-decoration:none}.hell{background:#fff;color:#1b2a4a;border:3px solid #1b2a4a}
.balken{height:16px;border-radius:8px;background:#dbe6f2;overflow:hidden;margin:12px 0}.balken i{display:block;height:100%;width:0;background:#23995a}
.ok{color:#1d7a3f;font-weight:800}.fehler{color:#c0392b;font-weight:800}
.wahl{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.wahl button{background:#eef5fb;color:#1b2a4a;border:4px solid #dbe6f2;padding:0;overflow:hidden;font-size:18px;hyphens:auto;-webkit-hyphens:auto;overflow-wrap:anywhere}.wahl svg{display:block;width:100%;height:auto}.wahl span{display:block;padding:9px 4px}
.wahl button[aria-pressed=true],.chips button[aria-pressed=true]{background:#ff7a2f;color:#fff;border-color:#ff7a2f}.chips button[aria-pressed=true]::before,.wahl:not(.sterne) button[aria-pressed=true] span::before,.wahl button[aria-pressed=true]:not(:has(span))::before{content:"✓ "}
.wahl [hidden]{display:none!important}.wahl button{position:relative}#regel{margin:12px 0 0}.sterne button[aria-pressed=true]::after{content:"★";position:absolute;right:6px;top:6px;width:36px;height:36px;border-radius:50%;background:#ffc24b;color:#1b2a4a;font-size:24px;line-height:36px}.paar{display:grid;gap:10px;margin:14px 0 0}
.wahl h3{grid-column:1/-1;margin:12px 0 0}.wahl .breit{grid-column:1/-1}.wahl .breit:has(svg){display:grid;grid-template-columns:1fr 1fr;align-items:center}
#reiter{position:fixed;left:0;right:0;bottom:0;background:#fff;border-top:3px solid #1b2a4a;padding-bottom:env(safe-area-inset-bottom);z-index:5}
#reiter:not([hidden]){display:grid;grid-template-columns:repeat(4,1fr)}#reiter button{background:none;color:#1b2a4a;border-radius:0;padding:8px 2px 7px;font-size:14px;min-height:58px}#reiter svg{display:block;margin:0 auto 2px;width:26px;height:26px;fill:none;stroke:currentColor;stroke-width:2.2;stroke-linecap:round;stroke-linejoin:round}
#reiter button[aria-current=page]{background:#ff7a2f;color:#fff}.nurReiter{display:none}.einfach .nurBoxOs{display:none}.einfach .nurBoxOs+.zeile{margin-top:0}.einfach #reiter:not([hidden]){grid-template-columns:repeat(3,1fr)}
#band{display:flex;justify-content:space-between;align-items:center;gap:12px;background:#1b2a4a;color:#fff;font-weight:800;padding:4px 8px 4px 20px}#band button{width:auto;background:none;padding:6px 12px;text-decoration:underline}.klasse .nichtKlasse,.klasse #wahlKarte,.klasse #werteKarte,.klasse #sagtKarte{display:none!important}
body[data-r]{padding-bottom:80px}body[data-r] .nurReiter{display:block}body[data-r] .r-uhr,body[data-r=los] .karte:not(.r-los),body[data-r=fahrten] .karte:not(.r-fahrten),body[data-r=freunde] .karte:not(.r-freunde),body[data-r=ein] .karte:not(.r-ein){display:none}
.dreher{display:grid;grid-template-columns:64px 1fr 64px;gap:10px;align-items:center;margin-top:14px;text-align:center;font-size:22px}.dreher[hidden]{display:none}.dreher button{font-size:28px;padding:0;background:#1b2a4a}
.chips{display:flex;flex-wrap:wrap;gap:8px}.chips button{width:auto;min-height:46px;padding:6px 14px;background:#eef5fb;color:#1b2a4a;border:3px solid #dbe6f2}
#felder{margin-top:10px}
#felder h3,#allein h3,#sitz h3{font-size:17px;margin:16px 0 8px}#schirm{display:block;width:100%;aspect-ratio:2;background:#05070c;border:6px solid #1b2a4a;border-radius:16px;image-rendering:pixelated}
#fahrtenListe{list-style:none;padding:0}#fahrtenListe li{display:flex;align-items:center;gap:10px;border-top:2px solid #dbe6f2;padding:8px 0}#fahrtenListe span{flex:1;min-width:0;line-height:1.3}#fahrtenListe b{display:block}
#fahrtenListe button{width:auto;padding:6px 12px;font-size:15px}.weg{background:#fff;color:#c0392b;border:3px solid #c0392b}
#amKnopf{position:fixed;left:12px;right:12px;top:12px;z-index:9;max-width:520px;margin:0 auto;padding:16px;border-radius:16px;background:#ffc24b;color:#1d2433;font-size:17px;text-align:center;box-shadow:0 6px 20px #0005}#amKnopf b{font-size:21px}
code{background:#eef5fb;border-radius:6px;padding:1px 5px}
.fach{margin:0}.karte:has(>.fach:not([open])){padding:0;border:0;background:none}.fach>summary{margin:0}.fach:not([open])>summary{background:#fff}summary h2{margin:0!important}summary .klein{display:block;font-weight:400}#dateiFach:not(.fach)>summary{pointer-events:none;background:none;border:0;padding:0;min-height:0;margin:0 0 8px}#dateiFach:not(.fach)>summary::after{content:none}
#wahlKarte.zu>:not(#anderes){display:none}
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
// Ohne https gibt es keine Zwischenablage, darum der alte Weg über ein Textfeld
function kopiere(b,quelle){const t=document.createElement("textarea");t.value=quelle.textContent;t.readOnly=true;t.style.cssText="position:fixed;top:0;left:0;opacity:0;font-size:16px";document.body.append(t);t.select();t.setSelectionRange(0,99);
let ok=false;try{ok=document.execCommand("copy")}catch(e){}t.remove();if(!ok)getSelection().selectAllChildren(quelle);b.textContent=ok?"Kopiert!":"Markiert. Jetzt „Kopieren“ antippen";setTimeout(()=>b.textContent="Nummer kopieren",4000)}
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

}  // namespace intern
}  // namespace FlitziWeb
