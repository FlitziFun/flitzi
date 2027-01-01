// FlitziTest – Selbsttest am Handy: Sind alle Teile da, und sitzen die Kabel fest?
//
//   FlitziTest::start();                      // in setup(), vor FlitziWeb::start(): Seite /test
//   if (FlitziTest::an()) …                   // in loop(): Die Seite ist gerade offen
//   FlitziTest::Teil display;                 // merkt sich, ob ein Teil antwortet und wie oft es kurz weg war
//   display.sieht(antwortet);
//   FlitziTest::Knopf start;  start.sieht(digitalRead(D3) == LOW, millis());
//   FlitziTest::melde(json);                  // was die Seite zeigen soll
//   FlitziTest::wunsch()                      // 't' Ton, 'm' Motor, 'n' neu zählen, 'i' noch einmal rufen, 0: nichts
//
// Teile, die von selbst antworten, prüft Flitzi allein. Knöpfe, Lautsprecher und Motor können das nicht: Da helfen die Kinder mit.
#pragma once
#include <stdint.h>

namespace FlitziTest {

struct Teil {                                 // ein Teil, das von selbst antwortet
  bool da = false, fehlte = false;            // fehlte: war in diesem Test schon einmal weg
  int wackler = 0;                            // so oft war es kurz weg
  void sieht(bool antwortet) {
    if (da && !antwortet) wackler++;
    da = antwortet;
    if (!da) fehlte = true;
  }
};

struct Knopf {
  enum Stand { NIE, GEHT, GEDRUECKT, KLEMMT };
  uint32_t seit = 0;                          // seit wann gedrückt, 0: offen
  uint32_t wechsel = 0;
  bool unten = false, ging = false;
  void sieht(bool gedrueckt, uint32_t ms) {
    if (gedrueckt != unten && ms - wechsel > 40) {   // der Kontakt prellt
      if (unten && ms - seit < 8000) ging = true;
      unten = gedrueckt; wechsel = ms; seit = unten ? ms | 1 : 0;
    }
  }
  Stand stand(uint32_t ms) const { return unten ? (ms - seit > 8000 ? KLEMMT : GEDRUECKT) : ging ? GEHT : NIE; }
};

}  // namespace FlitziTest

#ifdef ARDUINO
#include <FlitziWeb.h>

namespace FlitziTest {
namespace intern {
static SemaphoreHandle_t sperre = nullptr;
static String daten = "{}";
static volatile uint32_t gefragt = 0;
static volatile char wunsch = 0;

static const char HTML[] PROGMEM = R"html(
<style>
#teile,#rufe{list-style:none;padding:0;margin:0}#teile li,#rufe li{display:grid;grid-template-columns:44px 1fr;gap:12px;padding:13px 0;border-top:2px solid #dbe6f2}#teile li[hidden]{display:none}#teile li:first-child,#rufe li:first-child{border:0;padding-top:0}#rufe code{font-size:15px;background:#eaf1f8;border-radius:6px;padding:1px 6px;margin-left:6px}
#teile b,#rufe b{font-size:19px}#teile p,#rufe p{margin:0;line-height:1.35}#teile .tu{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}#teile .tu button{width:auto;flex:1;padding:8px 10px}#teile .tu [aria-pressed=true]{background:#ff7a2f;color:#fff;border-color:#ff7a2f}#teile .tu [aria-pressed=true]::before{content:"✓ "}
.z{width:44px;height:44px;border-radius:22px;display:grid;place-items:center;background:#dbe6f2;color:#1b2a4a;font:800 24px/1 system-ui}.z.g{background:#23995a;color:#fff}.z.f{background:#c0392b;color:#fff}.z.w{background:#ffc24b}
#fazit{font-size:21px;font-weight:800;line-height:1.3;margin:0}#fazitKarte.g{background:#d9f2e2;border-color:#23995a}#fazitKarte.f{background:#fbe1dd;border-color:#c0392b}#fazitKarte.w{background:#fff1cc;border-color:#ffc24b}
</style>
<main>
<section class="karte" id="fazitKarte" role="status"><p id="fazit">Flitzi untersucht sich …</p><p class="klein" id="rat" style="margin:6px 0 0" hidden></p></section>
<section class="karte"><h2>Alle Teile</h2><ul id="teile"></ul></section>
<section class="karte" id="ruf" hidden><h2>Wer antwortet?</h2><p style="margin:0 0 12px">Display und Sensor hängen an denselben zwei Leitungen, D4 und D5. Flitzi ruft dort alle 112 Adressen und schaut, wer sich meldet. Fachleute nennen das einen I²C-Scan.</p><p id="rufText" role="status" style="font-weight:800;margin:0 0 6px"></p><ul id="rufe"></ul><button type="button" class="hell" id="nochmal" style="margin-top:12px">Noch einmal rufen</button></section>
<section class="karte" id="ruettel"><h2>Rüttelprobe</h2><p style="margin:0 0 10px">Sitzt ein Kabel locker? Rüttelt vorsichtig an der Box und klopft auf den Deckel. Ist ein Teil auch nur kurz weg, merkt Flitzi es und zeigt es oben gelb an.</p><button type="button" class="hell" id="neu">Von vorne zählen</button></section>
</main>
<script>
const $=i=>document.getElementById(i),ja={};let s=null,weg=0;
const post=t=>fetch("/test?tu="+t,{method:"POST"}).catch(()=>{});
const mal=n=>n==1?"einmal":n+"-mal";
function teile(){
const wackelt=(n,k)=>n?["w","War "+mal(n)+" kurz weg. "+k]:null;
const D="Seine Kabel: SDA an D4, SCL an D5, Plus an 3V3, Minus an GND.",G="Seine Kabel: T an D7, V an 3V3, G an GND.";
const knopf=(z,name,pin,extra)=>z==1?["g","Funktioniert."]:z==2?["g","Gedrückt!"]:z==3?["f","Ist dauernd gedrückt. Klemmt er, oder berühren sich die Kabel an "+pin+" und GND?"]:["","Drückt einmal auf den "+name+". Passiert hier nichts, prüft die Kabel an "+pin+" und GND."+(extra||"")];
const frage=(k,t,gut,schlecht)=>ja[k]==1?["g",gut]:ja[k]==2?["f",schlecht]:["",t];
return[
["Display",...(!s.d[0]?["f","Antwortet nicht. "+D]:wackelt(s.d[1],D)||["g","Antwortet. Auf dem Bild steht jetzt „Selbsttest“."])],
["Bewegungssensor",...(!s.s[0]?["f","Antwortet nicht. "+D]:s.s[0]==1?["f","Ist angeschlossen, schickt aber keine Werte. Flitzi startet ihn neu, das dauert ein paar Sekunden. Bleibt es so, zieht den Strom ab und steckt ihn wieder an."]:wackelt(s.s[1],D)||(s.g>8&&s.g<11.6?["g","Schickt Werte und spürt die Schwerkraft."]:["w","Schickt seltsame Werte. Stellt Flitzi kurz ganz ruhig hin."]))],
["Richtungen",...frage("r","Haltet Flitzi flach und tippt auf „Prüfen“. Kippt ihn dann zu euch, weg von euch, nach links und nach rechts.","Rechts ist rechts, und vorne ist vorne.","Dann sitzt der Sensor anders in der Box. Das lernt Flitzi in einer Minute."),"r","Prüfen","Flitzi merkt gerade: "+["Er liegt flach.","Ihr kippt ihn zu euch.","Ihr kippt ihn weg von euch.","Ihr kippt ihn nach links.","Ihr kippt ihn nach rechts."][s.n]+" Stimmt das immer?",s.n==null||s.s[0]<2],
["GPS",...(!s.p[0]?["f","Schickt nichts. "+G]:s.p[0]==1?["f","Kommt nur verstümmelt an. Sitzt das Kabel T fest an D7?"]:wackelt(s.p[1],G)||["g","Kabel in Ordnung. "+(s.ort?"Flitzi weiß, wo er ist.":s.sat?s.sat==1?"Er hört einen Satelliten.":"Er hört "+s.sat+" Satelliten.":"Satelliten hört er draußen besser.")])],
["Startknopf",...knopf(s.k[0],"Startknopf","D3")],
["Stoppknopf",...knopf(s.k[1],"Stoppknopf","D8"," Habt ihr keinen, ist das auch gut.")],
["Lautsprecher",...frage("t","Tippt auf „Piepsen“ und hört genau hin.","Ihr habt ihn gehört.","Nichts zu hören? Kabel am Verstärker: BCLK an D0, LRC an D1, DIN an D2, VIN an 5V, GND an GND. Schaut auch, ob der Lautsprecher fest angeschraubt ist."),"t","Piepsen","Gehört?"],
["Brumm-Motor",...(ja.m==3?["g","Habt ihr nicht eingebaut. Das ist in Ordnung."]:frage("m","Nur, wenn ihr einen eingebaut habt: Tippt auf „Brummen“ und haltet die Box fest.","Ihr habt ihn gespürt.","Nichts zu spüren? Prüft das Kabel an D9 und den Transistor.")),"m","Brummen","Gespürt?"],
["Speicher",...(!s.m[0]?["f","Lässt sich nicht öffnen. Fahrten kann Flitzi so nicht merken."]:s.m[1]<64?["w","Ist fast voll. Holt die Fahrten aufs Handy und löscht alte."]:["g","In Ordnung, noch "+s.m[1]+" KB frei."])],
["Strom",...(s.u?["f","Beim letzten Mal ist Flitzi neu gestartet, weil der Strom zu schwach war. Ist die Powerbank voll? Sitzt der USB-Stecker fest?"]:["g","Reicht. Kein Neustart wegen zu wenig Strom."])]
]}
const NAMEN={60:"Display",61:"Display",74:"Bewegungssensor",75:"Bewegungssensor",118:"Luftdruck-Sensor",119:"Luftdruck-Sensor",13:"Kompass",30:"Kompass",28:"Kompass",40:"Bewegungssensor",41:"Bewegungssensor",106:"Bewegungssensor",107:"Bewegungssensor"};
function rufe(){const r=s.i;$("ruf").hidden=!r;if(!r)return;
const da={};for(let i=0;i<r.a.length;i+=2)da[r.a[i]]=r.a[i+1];
const fehlt=(a,b,wo)=>da[b]?["w","Meldet sich unter einer anderen Adresse: 0x"+hex(b)+". So findet Flitzi es nicht. "+wo]:["f","Antwortet nicht."];
const wer=(a,b,wo)=>[a,...(da[a]==3?["g","Antwortet."]:da[a]?["w","Antwortet nur manchmal. Wahrscheinlich sitzt ein Kabel locker."]:fehlt(a,b,wo))];
const l=[wer(60,61,"Auf der Rückseite des Displays ist dafür eine kleine Lötstelle."),wer(74,75,"Am Sensor muss der Anschluss DI frei bleiben.")];
for(const a in da)if(a!=60&&a!=74&&!(a==61&&!da[60])&&!(a==75&&!da[74]))l.push([+a,da[a]==3?"g":"w",(da[a]==3?"Antwortet":"Antwortet nur manchmal")+(NAMEN[a]?", Flitzi braucht es aber nicht.":". Dieses Teil kennt Flitzi nicht.")]);
const fertig=r.z==1&&r.n<=12;$("nochmal").disabled=!r.z;
$("rufText").textContent=!r.z?"Flitzi ruft …":r.z==2?"Die Leitung SDA an D4 hängt fest. Berührt das Kabel GND, oder ist ein Teil verkehrt angeschlossen?":r.z==3?"Die Leitung SCL an D5 hängt fest. Berührt das Kabel GND, oder ist ein Teil verkehrt angeschlossen?":r.z==4?"Auf den Leitungen ist etwas durcheinander. Sind D4 und D5 vertauscht, oder berühren sich die Kabel?":r.n>12?"Es antworten viel zu viele. Da stimmt an D4 und D5 etwas nicht.":!r.n?"Niemand antwortet. Prüft D4, D5, 3V3 und GND.":r.n==1?"Ein Teil antwortet.":r.n+" Teile antworten.";
const h=fertig?l.map(x=>`<li><span class="z ${x[1]}" role="img" aria-label="${{g:"gut",f:"Fehler",w:"Achtung"}[x[1]]}">${{g:"✓",f:"✗",w:"!"}[x[1]]}</span><div><b>${NAMEN[x[0]]||"Unbekanntes Teil"}</b><code>0x${hex(x[0])}</code><p>${x[2]}</p></div></li>`).join(""):"";
if($("rufe").dataset.h!=h){$("rufe").innerHTML=h;$("rufe").dataset.h=h}}
const hex=a=>(+a).toString(16).toUpperCase().padStart(2,"0");
function zeig(){rufe();const alle=teile(),t=alle.filter(x=>!x[6]),f=t.filter(x=>x[1]=="f"),w=t.filter(x=>x[1]=="w"),o=t.filter(x=>x[1]==""),beide=!s.d[0]&&!s.s[0];
$("fazitKarte").className="karte "+(f.length?"f":w.length?"w":o.length?"":"g");
$("fazit").textContent=f.length?(f.length==1?"Hier stimmt etwas nicht: ":"Hier stimmen "+f.length+" Dinge nicht: ")+f.map(x=>x[0]).join(", "):w.length?"Schaut hier noch einmal nach: "+w.map(x=>x[0]).join(", "):o.length?"Bis jetzt ist alles gut. "+(o.length==1?"Eins müsst":o.length+" Dinge müsst")+" ihr noch ausprobieren.":"Alles in Ordnung! Flitzi ist gesund.";
$("rat").hidden=!f.length&&!w.length;$("rat").textContent=beide?"Display und Bewegungssensor teilen sich die Leitungen D4 und D5. Sind beide weg, liegt es fast immer an einem davon oder an 3V3 und GND.":"Vor dem Umstecken immer erst den Strom abziehen.";
if(!$("teile").children.length)$("teile").innerHTML=alle.map(x=>`<li><span class="z"></span><div><b>${x[0]}</b><p></p>${x[3]?`<div class="tu" data-k="${x[3]}"><button type="button" data-a="0">${x[4]}</button><button type="button" class="hell" data-a="1" hidden>Ja</button><button type="button" class="hell" data-a="2" hidden>Nein</button>${x[3]=="m"?'<button type="button" class="hell" data-a="3">Haben wir nicht</button>':""}</div>${x[3]=="r"?'<a class="knopfLink hell" id="einbau" href="/einbau" style="margin-top:8px" hidden>Sensor einrichten</a>':""}`:""}</div></li>`).join("");
alle.forEach((x,i)=>{const l=$("teile").children[i],z=l.querySelector(".z"),p=l.querySelector("p"),txt=x[2]+(ja["_"+x[3]]&&!ja[x[3]]?" "+x[5]:"");l.hidden=!!x[6];z.className="z "+x[1];z.textContent={g:"✓",f:"✗",w:"!"}[x[1]]||"?";z.setAttribute("aria-label",{g:"gut",f:"Fehler",w:"Achtung"}[x[1]]||"noch offen");if(p.textContent!=txt)p.textContent=txt;l.querySelectorAll("button").forEach(b=>{const a=+b.dataset.a,an=a>0&&ja[x[3]]==a;b.hidden=(a==1||a==2)&&!ja["_"+x[3]];if(a)b.setAttribute("aria-pressed",an);else b.className=ja[x[3]]?"hell":""})});if($("einbau"))$("einbau").hidden=ja.r!=2}
$("teile").onclick=e=>{const b=e.target.closest("button");if(!b)return;const k=b.parentNode.dataset.k,a=+b.dataset.a;if(!a){if(k!="r")post(k);ja["_"+k]=1;ja[k]=0}else ja[k]=a;if(s.d)zeig()};
$("neu").onclick=()=>post("n");$("nochmal").onclick=()=>{$("nochmal").disabled=true;post("i")};
async function stand(){try{const c=new AbortController(),u=setTimeout(()=>c.abort(),2500),r=await fetch("/test/stand",{cache:"no-store",signal:c.signal});s=await r.json();clearTimeout(u);weg=0;
if(s.halt){$("fazitKarte").className="karte w";$("fazit").textContent=s.halt;$("rat").hidden=true}else if(s.d)zeig()}
catch(e){if(++weg>3){$("fazitKarte").className="karte f";$("fazit").textContent="Flitzi antwortet nicht. Ist das Handy noch in seinem WLAN?";$("rat").hidden=true}}
setTimeout(stand,600)}
stand();
</script>)html";
}  // namespace intern

inline void start() {
  using namespace intern;
  if (sperre) return;
  sperre = xSemaphoreCreateMutex();
  WebServer& s = FlitziWeb::intern::server;
  s.on("/test", HTTP_GET, [] { FlitziWeb::intern::server.send(200, "text/html; charset=utf-8", FlitziWeb::intern::seite("Selbsttest", false, HTML)); });
  s.on("/test/stand", HTTP_GET, [] {
    WebServer& s = FlitziWeb::intern::server;
    if (!gefragt) daten = "{}";
    gefragt = millis() | 1;
    xSemaphoreTake(sperre, portMAX_DELAY);
    String t = daten;
    xSemaphoreGive(sperre);
    s.sendHeader("Cache-Control", "no-store");
    s.send(200, "application/json", t);
  });
  s.on("/test", HTTP_POST, [] {
    WebServer& s = FlitziWeb::intern::server;
    String tu = s.arg("tu");
    if (tu != "t" && tu != "m" && tu != "n" && tu != "i") { s.send(400); return; }
    wunsch = tu[0];
    s.send(204);
  });
}

inline bool an() { return intern::gefragt && (int32_t)(millis() - intern::gefragt) < 4000; }

inline char wunsch() { char w = intern::wunsch; intern::wunsch = 0; return w; }

inline void melde(const String& json) {
  xSemaphoreTake(intern::sperre, portMAX_DELAY);
  intern::daten = json;
  xSemaphoreGive(intern::sperre);
}
}  // namespace FlitziTest
#endif
