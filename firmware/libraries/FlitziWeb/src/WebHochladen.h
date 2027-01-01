// Neue Firmware vom Handy: annehmen, prüfen und vorher nach dem Druck auf den Startknopf fragen. Dazu die Aufgabe, in der der Server läuft.
// Gehört zu FlitziWeb.h. Dort steht, wie man es benutzt.
#pragma once
#include "WebAntworten.h"

namespace FlitziWeb {
namespace intern {

// Prüft den Anfang der hochgeladenen Datei: Ist das eine App für den ESP32-S3?
// Eine -komplett.bin (mit Bootloader) oder eine Firmware für einen anderen
// Chip würde Flitzi sonst unbrauchbar machen, bis er wieder per USB geflasht wird.
inline bool istFlitziFirmware(const uint8_t* b, size_t n) {
  if (n < 36) return false;
  if (b[0] != 0xE9) return false;                         // ESP-Image
  if ((b[12] | (b[13] << 8)) != 9) return false;          // Chip-ID 9 = ESP32-S3
  return b[32] == 0x32 && b[33] == 0x54 && b[34] == 0xCD && b[35] == 0xAB;  // App-Beschreibung
}

// Das WLAN-Passwort steht in der Anleitung, also kennt es jeder. Darum gelten neue Firmware und Löschen erst, wenn
// jemand am Flitzi den Startknopf drückt: Die Seite fragt mit POST /knopf, Flitzi wartet 30 Sekunden auf den Druck,
// danach gilt das Ja 20 Sekunden lang für genau eine Sache. Ohne knopfPflicht() (Missionen) ist alles erlaubt.
inline bool knopfWartet() { return knopfArt && millis() - knopfAb < 30000; }
inline bool amKnopfErlaubt(uint8_t art) {
  if (!knopfPflicht) return true;
  bool ja = erlaubtArt == art && millis() - erlaubtAb < 20000;
  erlaubtArt = K_NICHTS;
  if (!ja) server.send(409, "text/plain; charset=utf-8", KEIN_KNOPF);
  return ja;
}
inline void knopfFragen() {
  int art = server.arg("art").toInt();
  if (art <= K_NICHTS || art >= K_ARTEN) { server.send(400); return; }
  if (art == K_FIRMWARE && fahrtOffen) { server.send(409, "text/plain; charset=utf-8", "Flitzi schreibt gerade eine Fahrt auf. Beendet sie zuerst und versucht es dann noch einmal."); return; }
  erlaubtArt = K_NICHTS; knopfArt = art; knopfAb = millis();
  server.send(204);
}

inline void hochladenStueck() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    updatePruefungOk = false;
    updateFehler = fahrtOffen ? "Flitzi schreibt gerade eine Fahrt auf. Beendet sie zuerst und versucht es dann noch einmal." : "";
    if (updateFehler.isEmpty() && knopfPflicht && !(erlaubtArt == K_FIRMWARE && millis() - erlaubtAb < 20000)) updateFehler = KEIN_KNOPF;
    erlaubtArt = K_NICHTS;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (!updateFehler.isEmpty()) return;
    if (u.totalSize == 0) {  // erstes Stück
      if (!istFlitziFirmware(u.buf, u.currentSize)) {
        updateFehler = "Das ist keine Firmware für Flitzis Zahnrad. Bitte die .bin ohne -komplett nehmen.";
        return;
      }
      updatePruefungOk = true;
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
        updateFehler = String("Update startet nicht: ") + Update.errorString();
        updatePruefungOk = false;
        return;
      }
    }
    if (updatePruefungOk && updateFehler.isEmpty() && Update.write(u.buf, u.currentSize) != u.currentSize)
      updateFehler = String("Schreiben fehlgeschlagen: ") + Update.errorString();
  } else if (u.status == UPLOAD_FILE_END) {
    if (updatePruefungOk && updateFehler.isEmpty() && !Update.end(true))
      updateFehler = String("Abschluss fehlgeschlagen: ") + Update.errorString();
    if (!updatePruefungOk && updateFehler.isEmpty()) updateFehler = "Die Datei war leer.";
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    if (updatePruefungOk) Update.abort();
    updateFehler = "Hochladen abgebrochen.";
  }
}

inline void hochladenFertig() {
  server.sendHeader("Connection", "close");
  if (updateFehler.isEmpty() && !updatePruefungOk) updateFehler = "Es kam keine Datei an.";
  if (!updateFehler.isEmpty()) {
    if (updatePruefungOk && Update.isRunning()) Update.abort();
    server.send(400, "text/plain; charset=utf-8", updateFehler);
    return;
  }
  server.send(200, "text/plain; charset=utf-8", "OK");
  delay(800);
  ESP.restart();
}

// Im Klassen-Modus antwortet Flitzi nur auf das, was man zum Forschen braucht. Logbuch, Konto und Freunde lassen sich auch nicht direkt aufrufen.
inline bool nurForschen(WebServer& s, Middleware::Callback weiter) {
  static const char* const ERLAUBT[] = {"/", "/status", "/schirm", "/forschen", "/zeit", "/ich", "/suchen", "/icon.png", "/favicon.ico", "/apple-touch-icon.png", "/apple-touch-icon-precomposed.png"};
  if (forschTeam <= 0) return weiter();
  for (const char* pfad : ERLAUBT) if (s.uri() == pfad) return weiter();
  if (s.method() == HTTP_GET) { s.sendHeader("Location", "/"); s.send(302); }
  else s.send(403, "text/plain; charset=utf-8", "Im Klassen-Modus geht das nicht.");
  return true;
}

inline void webAufgabe(void*) {
  for (;;) {
    server.handleClient();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

}  // namespace intern
}  // namespace FlitziWeb
