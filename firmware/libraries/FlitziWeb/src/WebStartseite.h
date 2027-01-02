// Die Startseite am Handy: Los, Fahrten, Freunde und Einstellen.
// Gehört zu FlitziWeb.h. Dort steht, wie man es benutzt.
#pragma once
#include "WebStil.h"

namespace FlitziWeb {
namespace intern {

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
<form id="wortForm" style="margin-top:14px" hidden><b>So geht es</b><ol class="klein" style="margin:6px 0 12px;padding-left:22px"><li>Denkt euch ein Wort und einen Schlüssel aus, zum Beispiel 3.</li><li>Verschlüsselt das Wort <b>selbst auf Papier</b>: Rückt jeden Buchstaben im Alphabet 3 Plätze weiter, nach Z kommt wieder A. Aus FLITZI wird IOLWCL.</li><li>Tippt das verschlüsselte Wort hier ein.</li><li>Wer es knacken will, drückt am Flitzi so oft den Startknopf ▶, bis unten ein richtiges Wort steht.</li></ol><label for="wort" class="klein">Euer verschlüsseltes Wort:</label><input type="text" id="wort" maxlength="24" autocomplete="off" autocapitalize="characters" spellcheck="false" style="margin-top:6px"><button>Losschicken</button><p class="klein" id="wortText" role="status"></p></form></section>
<section class="karte r-los" id="wahlKarte" hidden><button type="button" class="hell" id="anderes" hidden>Etwas anderes machen</button><h2 id="wahlFrage"></h2><p id="liebText" hidden></p><div class="wahl" id="wahl"></div><p class="klein" id="regel" hidden></p><p id="liebKnoepfe" class="paar" hidden><button type="button" class="hell" id="alleZeigen"></button><button type="button" class="hell" id="liebWahl"></button></p></section>
<section class="karte r-freunde" id="verweisKarte" hidden><h2 id="verweisText"></h2><p class="klein" id="verweisInfo"></p><a class="knopfLink" id="verweisLink">Öffnen</a></section>
<section class="karte r-los" id="schatzKarte" hidden><h2>Wo liegt der Schatz?</h2><p class="klein" id="schatzText"></p>
<div id="schatzDa" hidden><button type="button" id="schatzZeig" class="hell">Ort zeigen (nicht spicken!)</button>
<div id="schatzOrt" style="margin-top:10px" hidden><input type="text" id="schatzHat" readonly aria-label="Koordinate vom Schatz"><a class="knopfLink hell" id="schatzMaps" target="_blank" rel="noopener">In Google Maps öffnen</a><p class="klein">Dafür braucht das Handy Internet.</p></div></div>
<form id="schatzForm" style="margin-top:14px"><label for="schatzEin"><b>Koordinate eingeben</b></label>
<input type="text" id="schatzEin" placeholder="48.13743, 11.57549" autocomplete="off" style="font-size:18px;margin-top:6px"><button>Als Schatz merken</button><p id="schatzSagt" class="klein" role="status"></p></form>
<details class="klein"><summary>So geht es mit Google Maps</summary>Lange auf den Ort tippen, bis die rote Nadel erscheint. Die zwei Zahlen antippen oder kopieren und hier einfügen. Macht das, bevor ihr das Handy mit Flitzi verbindet.</details>
<p class="klein">Der Pfeil zeigt immer geradeaus zum Ziel. Straßen, Zäune und Wasser kennt Flitzi nicht: Geht bei neuen Orten mit einem Erwachsenen.</p></section>
<section class="karte r-freunde" id="freundeKarte" hidden><h2>Flitzi-Freunde</h2><p class="klein" id="freundeText"></p><a class="zeile" href="/freunde"><b>Freunde ansehen</b><i>&#8250;</i></a></section>
<section class="karte r-uhr"><h2>Uhrzeit</h2><div class="uhr" id="uhr">--:--</div>
<p class="klein">Flitzi ist wach seit <b id="wach">0:00</b> Minuten.</p></section>
<section class="karte r-los" id="werteKarte" hidden><h2>Flitzis Werte</h2><div class="werte" id="werte"></div></section>
<section class="karte r-los" id="sagtKarte"><h2>Flitzi sagt</h2><ul id="sagt"><li class="klein">Noch nichts.</li></ul></section>
<section class="karte r-fahrten" id="fahrtenKarte" hidden><h2>Flitzis Fahrten</h2>
<p id="fahrtenText" class="klein"></p>
<p id="buchLink"><a class="knopfLink" href="/logbuch">Logbuch ansehen</a></p>
<ul id="fahrtenListe"></ul><button type="button" id="mehrFahrten" class="hell" style="margin-top:12px" hidden>Ältere zeigen</button>
<p><a class="knopfLink hell" id="fahrtenLaden" href="/fahrten" download="flitzi-fahrten.txt">Fahrten herunterladen</a></p>
<button type="button" class="hell" id="raeumen" style="margin-top:12px" hidden>Einzelne Fahrten löschen</button>
<div id="netzKarte" class="nichtKlasse" hidden><h3 style="margin:22px 0 4px">flitzi.fun</h3>
<div id="nummerTeil" hidden><p style="margin:0">Zum Anmelden auf flitzi.fun braucht ihr diese Nummer und euer Zahlenpasswort:</p><div class="nummer" id="nummer"></div><button type="button" class="hell" id="nummerKopieren" style="margin-top:8px">Nummer kopieren</button></div>
<p id="netzText" class="klein" aria-live="polite"></p>
<button type="button" id="abgleich" hidden>Jetzt mit flitzi.fun abgleichen</button>
<p id="netzLink"><a class="zeile" href="/netz/fahrten"><b>Fahrten auf flitzi.fun</b><i>&#8250;</i></a></p></div></section>
<section class="karte r-fahrten" id="ordenKarte" hidden><h2>Eure Abzeichen</h2><p class="klein" id="ordenText"></p><ul id="orden"></ul></section>
<section class="karte r-los" id="sucheKarte" hidden><button type="button" id="suche" class="hell">Flitzi suchen</button><p class="klein" id="sucheText" style="margin:8px 0 0" hidden>Hört ihr ihn? Er piept eine Minute lang.</p></section>
<section class="karte r-ein nurReiter" id="ichKarte"><h2 class="nichtKlasse"><label for="ichName">Wer fährt mit Flitzi?</label></h2><form id="ichForm" class="nichtKlasse" style="margin-bottom:20px"><input type="text" id="ichName" maxlength="12" autocomplete="off"><button>Merken</button></form>
<div id="heisstTeil" class="nichtKlasse" style="margin-bottom:20px" hidden><h2><label for="heisstName">Wie heißt euer Flitzi?</label></h2><form id="heisstForm"><input type="text" id="heisstName" maxlength="12" autocomplete="off" aria-describedby="heisstTipp"><button>Merken</button></form><p class="klein" id="heisstTipp"></p></div>
<div id="bildTeil" class="nichtKlasse" style="margin-bottom:20px" hidden><h2><label for="bildCode">Wie sieht euer Flitzi aus?</label></h2><div id="bild"></div><form id="bildForm"><input type="text" id="bildCode" inputmode="numeric" maxlength="16" autocomplete="off" placeholder="11 Ziffern" aria-describedby="bildTipp"><button>Merken</button></form><p id="bildSagt" role="status" style="margin:6px 0 0"></p><p class="klein" id="bildTipp">Den Code bekommt ihr auf flitzi.fun unter „Mitmachen“ bei „Flitzi gestalten“. So sieht er auf allen Handy-Seiten aus, bei euch und bei anderen Flitzis. Auf dem Display behält er sein Gesicht.</p><p style="margin:6px 0 0"><a href="/freunde">Lieber selbst zusammenstellen</a></p></div>
<h2>Wie laut ist Flitzi?</h2><div class="chips" id="ton"></div></section>
<section class="karte r-ein nurReiter nichtKlasse" id="technik"><a class="zeile nurBoxOs" id="wNummerZeile" href="/netz/fahrten" hidden><span><b>Flitzi-Nummer <span id="wNummer"></span></b><br><span class="klein">Damit meldet ihr euch auf flitzi.fun an</span></span><i>&#8250;</i></a><a class="zeile nurBoxOs" href="/netz"><span><b>Internet verbinden</b><br><span class="klein" id="wNetz"></span></span><i>&#8250;</i></a><a class="zeile" href="/update"><span><b>Neue Firmware</b><br><span class="klein" id="wFirmware"></span></span><i>&#8250;</i></a><a class="zeile" href="/satelliten"><span><b>Satelliten und Empfang</b><br><span class="klein" id="wOrt"></span></span><i>&#8250;</i></a><a class="zeile nurBoxOs" href="/einbau"><span><b>Sensor einrichten</b><br><span class="klein">Kippt oder rollt etwas falsch herum?</span></span><i>&#8250;</i></a><a class="zeile nurBoxOs" href="/kompass"><span><b>Kompass einrichten</b><br><span class="klein" id="wKompass"></span></span><i>&#8250;</i></a><a class="zeile" href="/test"><span><b>Selbsttest</b><br><span class="klein">Sind alle Teile da, sitzen die Kabel fest?</span></span><i>&#8250;</i></a></section>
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
function tacho(s){lage=s;const v=/ (.+) \(Build (\d+)\)/.exec(s.version);const t=s.netz,o=s.gps;$("wFirmware").textContent=EINFACH?"Alles eingebaut? Hier kommt das Flitzi Box OS drauf.":(t&&t.neu?"Es gibt etwas Neues. ":"")+(v?+v[2]?"Build "+v[2]+" läuft":"Selbst gebaut":"");$("wNetz").textContent=!t?"":t.wlan?"Flitzi kennt „"+t.wlan+"“":"Noch kein WLAN eingetragen";$("wKompass").textContent=s.forschen&&s.forschen.kompass?"Eingestellt":"Noch nicht eingestellt";$("wOrt").textContent=!o?"":o.stumm?"Vom GPS kommt nichts an":o.ort?"Flitzi weiß, wo er ist":"Flitzi sucht noch";$("netzKarte").hidden=!t;const n=$("reiter");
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
if(z){const h=z.nurHier||0,w=Math.max(0,z.fahrten-z.gesendet-h),k=$("abgleich");$("netzLink").querySelector("b").textContent=z.id?"Zahlenpasswort ändern und mehr":"Fahrten auf flitzi.fun einrichten";$("nummerTeil").hidden=$("wNummerZeile").hidden=!z.id;if($("nummer").textContent!==z.id)$("nummer").textContent=$("wNummer").textContent=z.id;k.hidden=!z.id||!z.wlan;k.disabled=z.arbeitet||z.fragt;
$("netzText").textContent=!z.id?"Flitzi kann eure Fahrten auch nach flitzi.fun schicken.":z.arbeitet?"Flitzi schickt gerade …":!z.wlan?"Flitzi kennt gerade kein WLAN zu Hause.":(gleicht&&z.meldung&&z.meldung!="Alles geschickt."?z.meldung+" ":"")+(w||z.orden?(w?w==1?"1 Fahrt wartet noch":w+" Fahrten warten noch":"Neue Abzeichen warten noch")+"."+(z.handy?" Trennt das Handy kurz von Flitzis WLAN, dann schickt er sie zu Hause von selbst. Oder tippt auf den Knopf.":""):h?"":"Alles geschickt.")+(h?(h==1?" 1 Fahrt gibt":" "+h+" Fahrten gibt")+" es nur auf Flitzi, flitzi.fun nimmt sie nicht an.":"")}
if(document.body.dataset.r=="fahrten"&&geholt!=a)holeFahrten()}
// Forscher-Werkzeuge. an: Sie sind gewählt, team: 0 zu Hause, sonst Klassen-Modus, nr: dieses Werkzeug misst, ohne: ein Bit je Werkzeug ohne Flitzi, wert: Hertz oder Schlüssel
const WERKZEUG=[["Kurve","Der Startknopf hält die Kurve an und zeigt den höchsten und den tiefsten Wert. 1 heißt ganz ruhig."],["Schaukeluhr","Startknopf drücken und schaukeln. Flitzi zählt mit hellen Tönen mit. Nach zehnmal hin und her bleibt sie stehen."],["Winkel","Flitzi flach aufs Brett legen und den Startknopf drücken, dann das Brett heben. Noch ein Druck hält den Winkel fest."],
["Ton","Der Startknopf macht den Ton an. Danach wird er mit dem Startknopf um 1 Hertz höher und mit dem Stoppknopf tiefer. Aus geht er, wenn ihr den Startknopf 3 Sekunden haltet. Hört ihr nichts? Dann steht Flitzi unter Einstellen auf „aus“, oder es ist kein Lautsprecher eingebaut."],
["Magnet","Der Startknopf stellt auf null. Danach zeigt Flitzi, wie viel Magnetkraft dazukommt, und piepst schneller, je mehr es wird. Dreht ihn dabei nicht: Die Erde ist auch ein Magnet."],
["Funk","Dafür braucht ihr zwei Flitzis. Beide auf „Funk“ stellen, in der Schule mit derselben Teamnummer. Habt ihr einen Empfangs-Flitzi am Laptop und seinen Code eingetippt, reicht einer. Oben steht, wen er gerade misst, der Startknopf wechselt zum nächsten. Mehr Balken heißt: Es kommt mehr an. Bleibt beim Ablesen stehen."],
["Geheimcode","Ein Kind verschickt ein geheimes Wort, ein anderes knackt es. Das geht mit einem Flitzi oder mit mehreren in der Nähe, die auch den Geheimcode offen haben."],
["Kompass","Die Nadel zeigt nach Norden. Geht draußen ein Stück geradeaus, dann kennt Flitzi die Richtung vom GPS. Der kleine Ring zeigt, wo sein Magnetsensor Norden sieht. Der Startknopf wechselt zum Ort."],
["Schall","Erst sieht man es, dann hört man es. Gewitter: Startknopf beim Blitz und noch einmal beim Donner, dann zeigt Flitzi die Kilometer. Nur von drinnen! Schalltempo: dasselbe mit zwei Topfdeckeln auf einem langen, freien Weg."],
["Stoppuhr","Der Startknopf startet, der Stoppknopf stoppt. Startknopf, während sie läuft: eine Runde merken. Stoppknopf, wenn sie steht: auf null."]];
const dreher=$("dreher");[...dreher.querySelectorAll("button")].forEach((b,i)=>b.onclick=()=>forsche({dreh:i?1:-1}));
$("wortForm").onsubmit=e=>{e.preventDefault();const w=$("wort").value.trim();if(!/[a-zäöüß]/i.test(w)){$("wortText").textContent="Bitte Buchstaben von A bis Z.";return}
post("/forschen",{wort:w}).then(()=>{$("wort").value="";$("wortText").textContent="Losgeschickt."}).catch(()=>{$("wortText").textContent="Flitzi hat es nicht gehört. Bitte noch einmal."})};
let wahlAuf=false;   // beim Forschen ist die Auswahl der Aktivitäten zugeklappt, bis jemand sie haben will
$("anderes").onclick=()=>{wahlAuf=true;forschen(lage.forschen)};
const forsche=d=>post("/forschen",d).then(()=>setTimeout(status,260)).catch(()=>{});
// Mit dem Klassen-Modus wechselt Flitzis WLAN den Namen, das Handy fliegt dabei raus. Das muss vorher dastehen.
let wlanNeu="";const wlanWechsel=team=>{wlanNeu="Flitzis WLAN heißt gleich „Flitzi"+(team?" Team "+team:"")+"“. Verbinde dein Handy neu damit. Das Passwort bleibt gleich.";$("klasseText").textContent=wlanNeu;$("klasseText").style.fontWeight="800";forsche({team})};
function forschen(f){const k=f.team>0,w=WERKZEUG[f.nr];document.body.classList.toggle("klasse",k);$("band").hidden=!k;$("bandText").textContent="Klassen-Modus, Team "+f.team;
const n=$("reiter");n.children[1].hidden=n.children[2].hidden=k;n.style.gridTemplateColumns=k?"1fr 1fr":"";if(k&&/fahrten|freunde/.test(document.body.dataset.r))reiter("los");
$("messKarte").hidden=!f.an;const zu=f.an&&!k;if(!zu)wahlAuf=false;$("anderes").hidden=!zu||wahlAuf;$("wahlKarte").classList.toggle("zu",zu&&!wahlAuf);const m=$("messWahl");if(!m.children.length)m.append(...WERKZEUG.map((x,i)=>{const b=document.createElement("button"),t=document.createElement("span");b.type="button";t.style.padding="16px 4px";t.textContent=x[0];b.append(t);b.onclick=()=>forsche({nr:i});return b}));
[...m.children].forEach((b,i)=>b.setAttribute("aria-pressed",i==f.nr));$("messText").textContent=w?w[1]:"Tippt ein Werkzeug an, oder sucht es am Flitzi aus.";
const ton=f.nr==3,code=f.nr==6;dreher.hidden=!ton&&!code;dreher.children[1].textContent=code?"Schlüssel "+f.wert:f.wert+" Hz";if($("wortForm").hidden==code){$("wortForm").hidden=!code;$("wortText").textContent=""}
if(f.an){$("allein").hidden=!w;if(w)chips($("alleinWahl"),[[0,"Flitzi und Messung"],[1,"Nur die Messung"]],[f.ohne>>f.nr&1],an=>forsche({ohne:an?f.ohne|1<<f.nr:f.ohne&~(1<<f.nr)}))}
$("klasseKarte").hidden=false;$("klasseKarte").style.borderColor=k?"#ff7a2f":"";$("klasseStand").textContent=k?"An, Team "+f.team:"Für die Schule. Jetzt aus.";if(k)$("klasseFach").open=true;$("klasseText").textContent=wlanNeu||(k?"An. Flitzis WLAN heißt jetzt „Flitzi Team "+f.team+"“. Alles andere ist versteckt, nichts geht verloren.":"Für die Schule: Flitzi zeigt nur noch das Forschen. Spiele, Fahrten, Rekorde, Konten und Namen sind solange versteckt. Es geht nichts verloren.");
chips($("klasseWahl"),[[0,"aus"],[1,"an"]],[+k],an=>{if(an!=k)wlanWechsel(an)});$("teams").hidden=!k;if(k)chips($("teamWahl"),[1,2,3,4,5,6,7,8,9,10].map(i=>[i,i]),[f.team],team=>{if(team!=f.team)wlanWechsel(team)});empfaenger(f)}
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
else if(t[0]=="P"&&f){if(f.von<0)f.von=+t[1];f.bis=+t[1];if(t[2]&&t[3]){const q=[+t[2],+t[3]];if(!f.p)f.p=q;else{const m=Math.hypot((q[1]-f.p[1])*111320*Math.cos(q[0]*Math.PI/180),(q[0]-f.p[0])*110540);if(f.art<7||m>=5){f.weg+=m;f.p=q}}}else if(t[5]=="0")f.p=null}}   // Pause: was dazwischen liegt, zählt nicht (wie in lesen.js)
liste=neu;geholt=a}catch(e){}holt=false;zeigeListe()}
function zeigeListe(){const u=$("fahrtenListe"),name=lage.wahl?lage.wahl.texte.map(t=>t.replace(/^=.+?=/,"")):[];
u.replaceChildren(...liste.map((f,nr)=>({f,nr})).reverse().slice(0,zeigt).map(({f,nr})=>{const li=document.createElement("li"),s=document.createElement("span"),n=document.createElement("b"),b=document.createElement("button"),d=f.von<0?0:f.bis-f.von,w=new Date(f.zeit*1000);
n.textContent=name[f.art]||"Fahrt";s.append(n,[f.zeit?w.toLocaleDateString("de-DE",{day:"numeric",month:"numeric"})+", "+w.toLocaleTimeString("de-DE",{hour:"2-digit",minute:"2-digit"}):"ohne Datum",d<3600?Math.floor(d/60)+":"+zwei(d%60)+" Minuten":Math.floor(d/3600)+":"+zwei(Math.floor(d/60)%60)+" Stunden",f.weg<1000?Math.round(f.weg)+" m":(f.weg/1000).toFixed(1).replace(".",",")+" km"].join(" · "));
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
if(typeof FlitziAvatar!="undefined"){zeigeBild(FlitziAvatar.ausCode(flitziCode));$("bildCode").value=flitziCode;$("bildTeil").hidden=false}   // der gemerkte Code steht im Feld, zum Nachsehen und Ändern
function bildSagt(text,gut){$("bildSagt").textContent=text;$("bildSagt").className=gut?"ok":"fehler"}
$("bildCode").oninput=()=>{const z=FlitziAvatar.ausCode($("bildCode").value);bildSagt(z?"So sieht er dann aus. Jetzt noch auf „Merken“ tippen.":"",true);if(z)zeigeBild(z)};
$("bildForm").onsubmit=e=>{e.preventDefault();const z=FlitziAvatar.ausCode($("bildCode").value);if(!z)return bildSagt("Der Code hat 11 Ziffern. Bitte noch einmal schauen.");
$("bildCode").blur();post("/freunde/ich?code="+FlitziAvatar.code(z)).then(()=>{flitziCode=$("bildCode").value=FlitziAvatar.code(z);zeigeKopf();zeigeBild(z);bildSagt("Gemerkt.",true)}).catch(()=>bildSagt("Flitzi hat es nicht gehört. Bitte noch einmal."))};
$("heisstForm").onsubmit=e=>{e.preventDefault();$("heisstName").blur();post("/freunde/name",{name:$("heisstName").value}).then(()=>setTimeout(status,260)).catch(()=>{})};
const nichtGeloescht=async r=>alert(r.text?await r.text():"Flitzi antwortet nicht. Ist das Handy noch im WLAN „Flitzi“?");
$("rekordeWeg").onclick=()=>{if(confirm("Wirklich die Rekorde von allen Aktivitäten löschen?"))amKnopf(4,()=>post("/rekorde/loeschen")).then(()=>setTimeout(status,260)).catch(nichtGeloescht)};
$("fahrtenWeg").onclick=()=>{if(confirm(lage.fahrten.zu?"Den Speicher neu einrichten? Alle Fahrten und „Unsere Lieder“ auf Flitzi sind dann weg. Danach startet er neu.":"Wirklich alle Fahrten löschen? Vorher herunterladen, sonst sind sie weg."))amKnopf(2,()=>post("/fahrten/loeschen")).then(()=>{geholt=-1;setTimeout(status,320)}).catch(nichtGeloescht)};
let sucht=false;
function suche(an){sucht=an;document.getElementById("sucheKarte").hidden=false;document.getElementById("sucheText").hidden=!an;const b=document.getElementById("suche");b.textContent=an?"Gefunden!":"Flitzi suchen";b.classList.toggle("hell",!an)}
const REGEL={"17":"Setzt euch in einen Kreis, drückt den Startknopf und gebt Flitzi schnell weiter. Nicht werfen!","18":"Flitzi piept eure Lieder. Wer eins erkennt, drückt den Startknopf.","19":"Der Startknopf startet das Ticken, noch einmal drücken stoppt es.","20":"Startknopf drücken, wenn das Auto über die Startlinie fährt, und noch einmal im Ziel.","21":"Haltet Flitzi flach wie einen Löffel und geht los. Schafft das Ei 30 Schritte?","22":"Startknopf drücken und tanzen, das bringt Punkte. Ist die Musik aus, haltet ganz still.","23":"Ein Kind nimmt den Stoppknopf, eins den Startknopf. Nach dem Piep schnell drücken!","24":"Schaut euch die Bewegungen an und macht sie in derselben Reihenfolge nach.","25":"Merkt euch auf einer Wiese vier Ecken. Flitzi ruft eine, ihr rennt hin.","26":"Kippt Flitzi, bis die Kugel bei der Fahne ist.","27":"Der Startknopf zeigt das nächste Bild. Das Wetter schaltet ihr unter „Internet verbinden“ ein.","29":"Kippt Flitzi durchs Labyrinth und fresst alle Krümel. Eine Batterie verscheucht die Gespenster.","30":"Setzt euch hin und kippt Flitzi nach links und rechts. Weicht aus, und nehmt die Schanzen mit!","31":"Startknopf: hüpfen, länger drücken geht höher und weiter. Stoppknopf: kurz ducken. 3 Sekunden halten hört auf."};   // ein Satz zum gewählten Spiel, die ganzen Regeln stehen auf flitzi.fun
let bilderDa=false,alleDa=false,sterne=false;
const istLiebling=(lieb,i)=>Math.floor(lieb/2**i)%2==1;   // >> und ^ rechnen im Browser nur mit 32 Bits
const ganzHinten=t=>t=="Forscher-Werkzeuge"?3:t.endsWith("=Wetter")?2:t=="Schatzsuche"?1:0;
function wahl(w){if(!w)return;const k=document.getElementById("wahl");
if(!k.children.length){document.getElementById("wahlFrage").textContent=w.frage;const folge=w.texte.map((t,i)=>[t,i]).sort((a,b)=>ganzHinten(a[0])-ganzHinten(b[0]));   // die Schatzsuche steht hinter den Spielen, behält aber ihre Nummer
folge.forEach(([t,i])=>{const g=/^=(.+?)=(.+)/.exec(t);if(g){const h=document.createElement("h3");h.textContent=g[1];k.append(h);t=g[2]}const b=document.createElement("button"),s=document.createElement("span");b.type="button";b.dataset.nr=i;s.textContent=t;b.append(s);
b.onclick=()=>{if(sterne){const an=b.getAttribute("aria-pressed")!="true",um=()=>{const w=lage.wahl;w.lieb+=istLiebling(w.lieb,i)?-(2**i):2**i;wahl(w)};um();post("/liebling",{nr:i,an:+an}).then(()=>setTimeout(status,260)).catch(async r=>{um();alert(r.text?await r.text():"Flitzi antwortet nicht. Ist das Handy noch in seinem WLAN?")});return}
k.querySelectorAll("button").forEach(x=>x.setAttribute("aria-pressed",x==b));post("/wahl?nr="+i).then(()=>setTimeout(status,260)).catch(()=>{})};k.append(b)});document.getElementById("wahlKarte").hidden=false;
$("alleZeigen").onclick=()=>{alleDa=!alleDa;wahl(lage.wahl)};$("liebWahl").onclick=()=>{sterne=!sterne;alleDa=false;wahl(lage.wahl);$("wahlKarte").scrollIntoView()}}
const kn=[...k.querySelectorAll("button")].sort((a,b)=>a.dataset.nr-b.dataset.nr),mag=i=>istLiebling(w.lieb,i),offen=!w.lieb||alleDa||sterne;kn.forEach((b,i)=>{b.setAttribute("aria-pressed",sterne?mag(i):i==w.nr);b.hidden=!w.texte[i]||!offen&&!mag(i)&&i!=w.nr});   // ohne Text: gibt es in dieser Firmware nicht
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
$("nummerKopieren").onclick=e=>kopiere(e.currentTarget,$("nummer"));
document.getElementById("schatzHat").onclick=e=>e.target.select();
document.getElementById("schatzForm").onsubmit=e=>{e.preventDefault();const f=document.getElementById("schatzEin"),k=koordinate(f.value),m=(t,c)=>{const s=document.getElementById("schatzSagt");s.textContent=t;s.className=c};
if(!k)return m(/goo\.gl/.test(f.value)?"Kurze Links kann Flitzi nicht öffnen. Kopiert die zwei Zahlen.":"Das verstehe ich nicht. So sieht es richtig aus: 48.13743, 11.57549","fehler");f.blur();
fetch("/schatz",{method:"POST",body:new URLSearchParams({lat:k[0],lon:k[1]})}).then(r=>{if(!r.ok)throw 0;f.value="";m("Gemerkt! Startknopf drücken, dann geht die Suche los.","ok");setTimeout(status,320)}).catch(()=>m("Das hat nicht geklappt. Ist das Handy noch im WLAN „Flitzi“?","fehler"))};
document.getElementById("suche").onclick=()=>{suche(!sucht);post("/suchen?an="+(sucht?1:0)).then(()=>setTimeout(status,260)).catch(()=>{})};
uhr();setInterval(uhr,1000);status();setInterval(status,1000);
fetch("/zeit?ms="+Date.now(),{method:"POST"}).catch(()=>{});
</script>)html";

}  // namespace intern
}  // namespace FlitziWeb
