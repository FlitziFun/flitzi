// Die Seite hinter dem Zahnrad: neue Firmware und GPS-Empfang.
// Gehört zu FlitziWeb.h. Dort steht, wie man es benutzt.
#pragma once
#include "WebStil.h"

namespace FlitziWeb {
namespace intern {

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
$("gpsSagt").textContent=g.stumm?"Vom GPS kommt nichts an. Steckt das Kabel T an D7?":g.ort?"Flitzi weiß, wo er ist"+(g.hdop<1.5?", sehr genau.":g.hdop<3?", genau.":g.hdop<6?", aber nur ungefähr.":", aber ziemlich ungenau."):stark>=g.genug?"Genug starke Satelliten! Jetzt rechnet das GPS seinen Ort aus. Das kann ein paar Minuten dauern. Am besten liegt Flitzi dabei still unter freiem Himmel.":n?"Flitzi sucht noch. Er braucht mindestens "+g.genug+" starke Satelliten.":"Noch kein Satellit zu hören. Geht nach draußen unter den freien Himmel.";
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

}  // namespace intern
}  // namespace FlitziWeb
