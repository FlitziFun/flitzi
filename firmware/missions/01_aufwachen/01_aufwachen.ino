// Mission 1: Flitzi wacht auf. Das Licht blinkt, und der BOOT-Knopf startet ein Reaktionsspiel.
#include <FlitziWeb.h>   // Flitzis WLAN-Seite mit Zahnrad für neue Firmware
const int KNOPF = 0;     // BOOT-Knopf auf dem Board
unsigned long bestzeit = 0;

void licht(bool an) { digitalWrite(LED_BUILTIN, an ? LOW : HIGH); }   // LOW = Licht an
bool gedrueckt() { return digitalRead(KNOPF) == LOW; }

void setup() {
  FlitziWeb::start(1, "Flitzi wacht auf");   // immer als Erstes, sonst fehlt das Zahnrad
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(KNOPF, INPUT_PULLUP);
  Serial.begin(115200);
  FlitziWeb::sage("Hallo! Drück den BOOT-Knopf, dann spielen wir.");
}

void spiel() {
  licht(false);
  while (gedrueckt()) delay(1);                         // erst loslassen
  delay(50);
  unsigned long los = millis() + random(1500, 5000);    // jetzt gut aufpassen …
  while (millis() < los) {
    if (gedrueckt()) { FlitziWeb::sage("Zu früh! Erst drücken, wenn das Licht angeht."); while (gedrueckt()) delay(1); delay(500); return; }
    delay(1);
  }
  licht(true);                                          // … Licht an: drücken!
  unsigned long start = millis();
  while (!gedrueckt() && millis() - start < 3000) delay(1);
  unsigned long zeit = millis() - start;
  licht(false);
  if (zeit >= 3000) { FlitziWeb::sage("Eingeschlafen? Nochmal!"); return; }
  if (bestzeit == 0 || zeit < bestzeit) { bestzeit = zeit; FlitziWeb::sage("Neue Bestzeit!"); }
  FlitziWeb::wert("Reaktion", String(zeit) + " ms");
  FlitziWeb::wert("Bestzeit", String(bestzeit) + " ms");
  Serial.println("Reaktion: " + String(zeit) + " ms");
  while (gedrueckt()) delay(1);
  delay(1000);
}

void loop() {
  licht((millis() / 500) % 2);      // blinken: halbe Sekunde an, halbe Sekunde aus
  if (gedrueckt()) spiel();
  delay(5);
}
