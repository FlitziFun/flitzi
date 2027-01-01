// Empfangs-Flitzi: erzählt, was die Flitzis ringsum funken. Auf seinem Display und über das USB-Kabel auf der Seite
// flitzi.fun/empfaenger.html. Rechner: Waveshare ESP32-S3-Touch-LCD-1.47.
// Tippt man auf dem Display auf einen Flitzi, macht der sich bemerkbar („Wo bist du?“, ab Flitzi 1.2). Sonst hört er nur zu.
// Unten steht sein Code. Wer ihn am Flitzi beim Klassen-Modus eintippt, dessen Messwerte kommen hier an und bei keinem anderen Empfänger.
//
// Zum Ausprobieren reicht ein Flitzi mit dem Box OS, wie es ist: Er ruft alle paar Sekunden nach Freunden, im Werkzeug „Funk“
// zehnmal in der Sekunde, und im Werkzeug „Geheimcode“ verschickt er Wörter.
//
// Je Ereignis geht eine Zeile JSON über das Kabel. Die Seite dazu: web/seite/empfaenger.html und empfaenger.js
//   {"art":"puls","sekunden":12,"fassung":10,"absturz":0,"code":"3C4D","zeigt":0,"stumm":0}   jede Sekunde, damit die Seite merkt, dass er noch da ist
//                                                             absturz 1: Er ist von selbst neu gestartet, weil etwas schiefging
//                                                             code: für die Flitzis, zeigt 1: Er steht gerade groß auf dem Display
//                                                             stumm 1: Die Töne sind bei allen Flitzis im Klassen-Modus aus
//   {"art":"wert","wer":"3c4d","team":3,"dbm":-60,"was":2,"fest":1,"nr":17,"werte":[24]}   ein Messwert, siehe FlitziMesspost.h. fest 1: Ergebnis
//                                                             Dasselbe Ergebnis kann zweimal kommen, dann mit derselben Nummer
//   {"art":"da","wer":"3c4d","kanal":6}                       keiner ruft, aber das WLAN dieses Flitzis ist zu sehen. kanal 0: keins
//   {"art":"freund","wer":"3c4d","dbm":-61}                   ein Flitzi ruft nach Freunden
//   {"art":"heisst","wer":"3c4d","text":"Blitz"}              diesen Namen schickt Flitzi selbst mit, leer: keinen
//   {"art":"klasse","wer":"3c4d","team":3,"dbm":-60}          ein Flitzi im Klassen-Modus ist da
//   {"art":"lage","wer":"3c4d","team":3,"dbm":-60,"werkzeug":2,"schritt":1}   das hat er offen, siehe Werkzeug und Schritt in FlitziForschen.h
//                                                             Nur von Flitzis mit seinem Code, sie hören auf „alle“
//   {"art":"mess","wer":"3c4d","team":3,"dbm":-58}            ein Messruf aus dem Werkzeug „Funk“, Team 0: zu Hause
//   {"art":"wort","wer":"3c4d","team":3,"dbm":-58,"text":"IOLWCL"}
//   {"art":"name","wer":"3c4d","text":"Blitz"}                so heißt er hier, leer: wieder ohne Namen
//   {"art":"suche","wer":"3c4d","wie":2}                      „Wo bist du?“, wie steht in Senderliste.h unter Suche
//   {"art":"voll"}                                            mehr Namen merkt er sich nicht
//   {"art":"stumm"}                                           der Funk startet nicht
// Die Seite schickt „?“ (alle Namen noch einmal), „name 3c4d Blitz“, „suche 3c4d 1“ (0: Schluss damit) und „code 1“ (0: wieder die Flitzis).
// Für alle Flitzis im Klassen-Modus mit seinem Code: „alle oeffne 2“, „alle starte 2“, „alle halte“ und „alle stumm 1“ (0: Töne an).
#include <WiFi.h>
#include <Preferences.h>
#include "Display.h"
#include "EmpfangsFunk.h"
#include "Kanalsuche.h"
#include "Tippen.h"

#define FASSUNG "10"                                      // als Text: tools/seite.py liest die Nummer aus der fertigen Datei
static const int KNOPF = 0;                               // BOOT, dreht das Bild um
static Preferences ablage;
static Senderliste liste;
static bool kopfueber = false;
static uint32_t codeSeit = 0;                             // der Code steht groß auf dem Display, 0: gerade nicht
static const int WERTE_TEXT = FlitziMesspost::WERTE * 12;   // eine Zahl hat höchstens elf Zeichen, dazu das Komma
static const uint32_t CODE_LANG = 180000;                 // dann kommen von selbst wieder die Flitzis

void melde(const char* format, ...) {
  char text[240];
  va_list werte;
  va_start(werte, format); vsnprintf(text, sizeof text, format, werte); va_end(werte);
  Serial.printf("%s\n", text);
}

// Er ist in keinem WLAN und macht auch keins auf. So darf er auf jeden Kanal umziehen.
void funkAn() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                                    // sonst verschläft er Rufe
  Kanalsuche::wechsle(FlitziFunk::KANAL);
  if (!EmpfangsFunk::start()) melde("{\"art\":\"stumm\"}");
}

void meldeName(uint16_t wer, const char* name) { melde("{\"art\":\"name\",\"wer\":\"%04x\",\"text\":\"%s\"}", wer, name); }

void meldeSuche(uint16_t wer, Suche wie) {
  liste.sucht(wer, wie, millis());
  melde("{\"art\":\"suche\",\"wer\":\"%04x\",\"wie\":%d}", wer, wie);
}
static uint16_t gesuchter = 0;
void suche(uint16_t wer, bool an) {
  gesuchter = wer;
  EmpfangsFunk::frage(wer, an);
  meldeSuche(wer, an ? FRAGT : GEFUNDEN);
}
void suchen() {
  if (!EmpfangsFunk::lauf(millis())) meldeSuche(gesuchter, KEINE_ANTWORT);
}
void echo(const EmpfangsFunk::Ruf& r) {
  static const Suche HEISST[] = {RUFT, SPAETER, GEFUNDEN};  // in der Reihenfolge von FlitziSuchruf::Antwort
  if (EmpfangsFunk::beantwortet(r.wer) || r.nr == FlitziSuchruf::GEFUNDEN) meldeSuche(r.wer, HEISST[r.nr]);
}
void zeigeCode(bool an) { codeSeit = an ? millis() | 1 : 0; puls(); }
// Unten steht der Code, ein Tipp darauf macht ihn groß. Noch einmal auf einen Flitzi tippen heißt: gefunden
void antippen() {
  int y;
  if (!Tippen::getippt(kopfueber, y, millis())) return;
  if (codeSeit) { zeigeCode(false); return; }
  if (Bild::istUnten(y)) { zeigeCode(true); return; }
  const int i = Bild::zeileBei(liste, y);
  if (i >= 0) suche(liste.liste[i].wer, Senderliste::sucheJetzt(liste.liste[i], millis()) != RUFT);
}

// „alle oeffne 2“, „alle starte 2“, „alle halte“ oder „alle stumm 1“, siehe FlitziKlassenruf.h
void fuerAlle(const char* was) {
  unsigned nr;
  if (sscanf(was, "oeffne %1u", &nr) == 1) EmpfangsFunk::anAlle(FlitziKlassenruf::OEFFNE, nr);
  else if (sscanf(was, "starte %1u", &nr) == 1) EmpfangsFunk::anAlle(FlitziKlassenruf::STARTE, nr);
  else if (sscanf(was, "stumm %1u", &nr) == 1) { EmpfangsFunk::stumm(nr); puls(); }
  else if (!strncmp(was, "halte", 5)) EmpfangsFunk::anAlle(FlitziKlassenruf::HALTE, 0);
}
// „?“, „name 3c4d Blitz“, „suche 3c4d 1“, „code 1“ oder etwas für alle
void erledige(const char* was) {
  if (*was == '?') { for (int i = 0; i < Namen::anzahl; i++) meldeName(Namen::liste[i].wer, Namen::liste[i].name); return; }
  if (!strncmp(was, "alle ", 5)) return fuerAlle(was + 5);
  unsigned wer, an; int bis = 0;
  if (sscanf(was, "suche %4x %1u", &wer, &an) == 2) return suche(wer, an);
  if (sscanf(was, "code %1u", &an) == 1) return zeigeCode(an);
  if (sscanf(was, "name %4x%n", &wer, &bis) != 1 || !bis) return;
  if (!Namen::setze(wer, was + bis + (was[bis] == ' '))) return melde("{\"art\":\"voll\"}");
  if (Namen::anzahl) ablage.putBytes("namen", Namen::liste, Namen::anzahl * sizeof(Namen::Eintrag)); else ablage.remove("namen");
  const char* name = Namen::von(wer);
  meldeName(wer, name ? name : "");
}
void bittenLesen() {
  static char zeile[64];
  static size_t n = 0;
  while (Serial.available()) {
    const char z = Serial.read();
    if (z == '\n') { zeile[n] = 0; n = 0; erledige(zeile); }
    else if (n < sizeof zeile - 1) zeile[n++] = z;
  }
}

// Ein Wort kommt über Funk von irgendwem: Nur Buchstaben, Ziffern und Leerzeichen dürfen weiter
void nurHarmloses(char* text) {
  for (char* z = text; *z; z++) if (!isalnum((unsigned char)*z)) *z = ' ';
}

void rufeLesen() {
  EmpfangsFunk::Ruf r;
  while (EmpfangsFunk::da(r)) {
    Kanalsuche::gehoert(millis());
    if (r.art == EmpfangsFunk::ECHO) { echo(r); continue; }
    liste.gehoert(r.wer, r.dbm, r.art >= EmpfangsFunk::KLASSE, r.team, millis());
    if (r.art == EmpfangsFunk::FREUND) melde("{\"art\":\"freund\",\"wer\":\"%04x\",\"dbm\":%d}", r.wer, r.dbm);
    else if (r.art == EmpfangsFunk::NAME) {
      char name[Namen::LANG];
      Namen::uebernimm(name, r.text); liste.heisst(r.wer, name);
      melde("{\"art\":\"heisst\",\"wer\":\"%04x\",\"text\":\"%s\"}", r.wer, name);
    } else if (r.art == EmpfangsFunk::KLASSE) melde("{\"art\":\"klasse\",\"wer\":\"%04x\",\"team\":%d,\"dbm\":%d}", r.wer, r.team, r.dbm);
    else if (r.art == EmpfangsFunk::LAGE) melde("{\"art\":\"lage\",\"wer\":\"%04x\",\"team\":%d,\"dbm\":%d,\"werkzeug\":%d,\"schritt\":%d}", r.wer, r.team, r.dbm, r.werkzeug, r.schritt);
    else if (r.art == EmpfangsFunk::MESS) melde("{\"art\":\"mess\",\"wer\":\"%04x\",\"team\":%d,\"dbm\":%d}", r.wer, r.team, r.dbm);
    else { nurHarmloses(r.text); melde("{\"art\":\"wort\",\"wer\":\"%04x\",\"team\":%d,\"dbm\":%d,\"text\":\"%s\"}", r.wer, r.team, r.dbm, r.text); }
  }
}

void werteLesen() {
  EmpfangsFunk::Wert w;
  while (EmpfangsFunk::wertDa(w)) {
    Kanalsuche::gehoert(millis());
    liste.gehoert(w.wer, w.dbm, true, w.m.team, millis());
    char zahlen[WERTE_TEXT]; int n = 0;
    zahlen[0] = 0;
    for (int i = 0; i < w.m.anzahl; i++) n += snprintf(zahlen + n, sizeof zahlen - n, i ? ",%ld" : "%ld", (long)w.m.wert[i]);
    melde("{\"art\":\"wert\",\"wer\":\"%04x\",\"team\":%d,\"dbm\":%d,\"was\":%d,\"fest\":%d,\"nr\":%d,\"werte\":[%s]}", w.wer, w.m.team, w.dbm, w.m.was, w.m.fest, w.m.nr, zahlen);
  }
}

void sucheWennStill() {
  Kanalsuche::Fund f;
  if (Kanalsuche::lauf(millis(), f)) melde("{\"art\":\"da\",\"wer\":\"%04x\",\"kanal\":%d}", f.wer, f.kanal);
}

bool abgestuerzt() {
  static const esp_reset_reason_t grund = esp_reset_reason();
  return grund == ESP_RST_PANIC || grund == ESP_RST_INT_WDT || grund == ESP_RST_TASK_WDT || grund == ESP_RST_WDT || grund == ESP_RST_BROWNOUT;
}

void puls() {
  if (codeSeit && millis() - codeSeit > CODE_LANG) codeSeit = 0;
  melde("{\"art\":\"puls\",\"sekunden\":%lu,\"fassung\":" FASSUNG ",\"absturz\":%d,\"code\":\"%04X\",\"zeigt\":%d,\"stumm\":%d}", (unsigned long)(millis() / 1000), abgestuerzt(), EmpfangsFunk::code(), codeSeit != 0, EmpfangsFunk::istStumm());
}
void pulsJedeSekunde() {
  static uint32_t letzter = 0;
  if (millis() - letzter < 1000) return;
  letzter = millis();
  puls();
}

void anzeige() {
  static uint32_t letzte = 0;
  static bool gedrueckt = false;
  const bool jetzt = digitalRead(KNOPF) == LOW;
  if (jetzt && !gedrueckt) { kopfueber = !kopfueber; ablage.putBool("kopf", kopfueber); letzte = 0; }
  gedrueckt = jetzt;
  if (letzte && millis() - letzte < 500) return;
  letzte = millis() | 1;
  liste.raeumeAuf(millis());
  if (codeSeit) Bild::zeichneCode(EmpfangsFunk::code());
  else Bild::zeichne(liste, millis(), FASSUNG, Kanalsuche::kanal(), EmpfangsFunk::code());
  Display::zeige(kopfueber);
}

void setup() {
  Serial.setTxBufferSize(4096);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);                                // hört am Laptop niemand zu, wartet er nicht
  pinMode(KNOPF, INPUT_PULLUP);
  ablage.begin("empfaenger", false);
  Namen::anzahl = ablage.getBytesLength("namen") ? ablage.getBytes("namen", Namen::liste, sizeof Namen::liste) / sizeof(Namen::Eintrag) : 0;
  kopfueber = ablage.getBool("kopf");
  Display::start();
  Tippen::start();
  funkAn();
}

void loop() {
  bittenLesen();
  rufeLesen();
  werteLesen();
  EmpfangsFunk::melden();
  EmpfangsFunk::rufeAlle(millis());
  suchen();
  antippen();
  sucheWennStill();
  pulsJedeSekunde();
  anzeige();
  delay(2);
}
