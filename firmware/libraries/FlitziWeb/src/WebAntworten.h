// Was Flitzi dem Handy schickt: die fertige Seite und jede Sekunde den Stand.
// Gehört zu FlitziWeb.h. Dort steht, wie man es benutzt.
#pragma once
#include "WebStartseite.h"
#include "WebWerkstatt.h"

namespace FlitziWeb {
namespace intern {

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

// Zu welchem Reiter eine Unterseite gehört
inline const char* reiterVon(const char* titel) { return strstr(titel, "Fahrten") ? "fahrten" : strstr(titel, "Lieder") || strstr(titel, "Freunde") ? "freunde" : "ein"; }

inline String seitenAnfang(const char* titel) {
  String s = F("<!DOCTYPE html><html lang=\"de\"><head><meta charset=\"utf-8\">"
               "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
               "<link rel=\"icon\" type=\"image/png\" href=\"/icon.png\"><link rel=\"apple-touch-icon\" href=\"/icon.png\">"
               "<meta name=\"apple-mobile-web-app-title\" content=\"Flitzi\"><title>");
  s += titel;
  s += F("</title>");
  return s;
}

// Vom Ende des Stils bis zum Inhalt: der blaue Kopf mit Flitzi, Titel und Zahnrad oder Pfeil
inline String seitenKopf(const char* titel, bool start) {
  const char* reiter = reiterVon(titel);
  String s;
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
  return s;
}

inline String seitenEnde(const char* titel, bool start) {
  const char* reiter = reiterVon(titel);
  String s;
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

// Die Seite geht in Stücken aufs Handy. Bis 1.11 entstand sie erst als ein einziger Text von bis zu 60 KB. Fand Flitzi
// dafür keinen freien Speicher am Stück, etwa mitten in einer Aktivität, fehlte ohne Meldung alles nach dem Kopf.
// platz und einsatz: Wo im Inhalt dieser Platzhalter steht, bekommt das Handy den Einsatz (siehe FlitziListe.h).
inline void sendeSeite(const char* titel, bool start, const char* inhalt, const char* platz = nullptr, const char* einsatz = nullptr) {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent(seitenAnfang(titel));
  server.sendContent_P(STIL);
  server.sendContent(seitenKopf(titel, start));
  const char* stelle = platz ? strstr(inhalt, platz) : nullptr;
  if (stelle) {
    server.sendContent_P(inhalt, stelle - inhalt);
    server.sendContent_P(einsatz);
    inhalt = stelle + strlen(platz);
  }
  server.sendContent_P(inhalt);
  server.sendContent(seitenEnde(titel, start));
  server.sendContent("");                           // leeres Stück: fertig
}

inline int wahlAnzahl() {
  if (wahlTexte.isEmpty()) return 0;
  int n = 1;
  for (size_t i = 0; i < wahlTexte.length(); i++) if (wahlTexte[i] == '|') n++;
  return n;
}

inline String wahlJson() {
  String s = "{\"frage\":" + json(wahlFrage) + ",\"bilder\":" + String(wahlBilder ? 1 : 0) + ",\"nr\":" + String(wahlNr) + (lieb ? ",\"lieb\":" + String((unsigned long long)lieb) : String()) + ",\"texte\":[";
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
  if (forschAn >= 0) s += ",\"forschen\":{\"an\":" + String((int)forschAn) + ",\"team\":" + String((int)forschTeam) + ",\"nr\":" + String((int)forschNr) + ",\"ohne\":" + String((int)forschOhne) + ",\"wert\":" + String((int)forschWert) + ",\"code\":" + String((int)empfaengerCode) + ",\"da\":" + String((int)empfaengerDa) + ",\"kompass\":" + String((int)kompassGut) + "}";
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

}  // namespace intern
}  // namespace FlitziWeb
