// FlitziVersion: welche Firmware gerade läuft. Steht beim Einschalten neben dem QR-Code, auf der Handy-Seite und auf
// flitzi.fun bei den Dateien (tools/seite.py liest sie aus der fertigen .bin).
// FLITZI_VERSION zählen wir von Hand hoch, bevor eine Firmware mit etwas Neuem für Kinder gebaut wird (1.1, 1.2, ...).
// Behebt sie nur Fehler, bleibt die Version stehen. FLITZI_BUILD setzt der Bauautomat und wird bei jedem Bauen größer.
// 0 heißt: selbst kompiliert.
#pragma once
#define FLITZI_VERSION "1.13"
#define FLITZI_BUILD 0

#define FLITZI_TEXT_(x) #x
#define FLITZI_TEXT(x) FLITZI_TEXT_(x)
