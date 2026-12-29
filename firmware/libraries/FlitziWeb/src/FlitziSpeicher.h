// FlitziSpeicher: öffnet den Fahrten-Speicher, ohne dabei etwas zu löschen.
//
//   speicher.begin("flitzi", false);
//   bool ok = FlitziSpeicher::oeffnen(speicher);   // einmal in setup(), bevor „rek0“ angelegt wird. false: Er lässt sich gerade nicht öffnen
//   if (!ok && gewollt) ok = FlitziSpeicher::neuEinrichten(speicher);   // löscht alles, nur wenn es jemand am Handy will
//
// LittleFS.begin(true) richtet einen Speicher, der sich nicht öffnen lässt, ohne Nachfrage neu ein. Dann wären alle Fahrten und
// „Unsere Lieder“ weg. Deshalb richtet Flitzi ihn nur ein, wenn er ganz leer ist oder hier noch nie etwas gespeichert wurde.
#pragma once
#include <LittleFS.h>
#include <Preferences.h>
#include <esp_partition.h>

namespace FlitziSpeicher {
namespace intern {
static const char* const EINGERICHTET = "fsDa";         // Merker: Der Speicher ließ sich schon einmal öffnen

// Diese Einträge gibt es nur, wenn hier schon ein Tacho lief, auch einer von früher, der den Merker noch nicht kannte.
inline bool liefSchon(Preferences& p) {
  for (const char* name : {EINGERICHTET, "rek0", "akt3", "akt2", "akt", "womit", "abz64", "abzeichen"}) if (p.isKey(name)) return true;
  return false;
}

// Auf einem neuen Board steht überall 0xFF. Das Lesen dauert einen Moment, passiert aber nur, wenn das Öffnen nicht geht.
inline bool leer() {
  const esp_partition_t* teil = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
  if (!teil) return false;
  static uint32_t stueck[256];
  for (size_t ab = 0; ab < teil->size; ab += sizeof stueck) {
    if (esp_partition_read(teil, ab, stueck, sizeof stueck) != ESP_OK) return false;
    for (uint32_t wort : stueck) if (wort != 0xFFFFFFFF) return false;
  }
  return true;
}
}  // namespace intern

inline bool neuEinrichten(Preferences& p) {
  if (!LittleFS.format() || !LittleFS.begin(false)) return false;
  p.putBool(intern::EINGERICHTET, true);
  return true;
}

inline bool oeffnen(Preferences& p) {
  for (int versuch = 0; versuch < 3; versuch++) {       // vielleicht war nur kurz der Strom zu schwach
    if (versuch) delay(200);
    if (!LittleFS.begin(false)) continue;
    if (!p.isKey(intern::EINGERICHTET)) p.putBool(intern::EINGERICHTET, true);
    return true;
  }
  return (!intern::liefSchon(p) || intern::leer()) && neuEinrichten(p);
}
}  // namespace FlitziSpeicher
