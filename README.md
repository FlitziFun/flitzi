# Flitzi

**Flitzi** ist ein selbst gebauter Tacho mit Gesicht für Schlitten, Rad, Ski, Seifenkiste und vieles mehr. Er misst Tempo, Buckel und Sprünge, spielt mit euch und merkt sich den Rekord. Ein Bastelprojekt für Kinder und Erwachsene.

Hier liegt seine Software. Bauanleitung, Einkaufsliste, Simulator und Hilfe gibt es auf **[flitzi.fun](https://flitzi.fun/)**.

*English: Flitzi is a DIY speedometer with a face, for kids, based on the XIAO ESP32-S3. This repository holds its firmware. Code comments are in German, the building guide on [flitzi.fun](https://flitzi.fun/en/) is also available in English and Spanish.*

## Fertige Dateien

Unter [Releases](../../releases/latest) liegt jede Version zum Laden. So kommt sie auf Flitzi: [Bauanleitung](https://flitzi.fun/bauanleitung.html#firmware-aufspielen). Was sich geändert hat, steht in [WAS-IST-NEU.md](WAS-IST-NEU.md).

## Was liegt wo

| Ordner | Inhalt |
|---|---|
| `firmware/flitzi` | Flitzi Box OS, die ganze Software für den fertigen Flitzi |
| `firmware/missions` | je Mission ein kleines Programm, zum Bauen Schritt für Schritt |
| `firmware/libraries` | Flitzis eigene Bibliotheken: Gesicht, Stimme, Handy-Seite |

Die Missionen sind eingefroren: Neues kommt nur ins Box OS. Ihre fertigen Dateien können deshalb aus einem etwas älteren Stand der gemeinsamen Bibliotheken gebaut sein als der Quellcode daneben.

## Selbst kompilieren

1. [Arduino IDE](https://www.arduino.cc/en/software) installieren und in den Einstellungen diese Boardverwalter-URL eintragen: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Im Boardverwalter „esp32“ von Espressif installieren (Version 4.0.0) und das Board **XIAO_ESP32S3** wählen.
3. Dieses Repo als ZIP laden und entpacken. In den Einstellungen als Sketchbook-Speicherort den Ordner `firmware` wählen.
4. In der Bibliotheksverwaltung `U8g2`, `Adafruit BNO08x` und `TinyGPSPlus` installieren.
5. `firmware/flitzi/flitzi.ino` öffnen und hochladen.

Das WLAN-Passwort `schlitten123` ist bei jedem Flitzi gleich und steht hier öffentlich. Wie ihr ein eigenes setzt, steht oben in `FlitziWeb.h`.

## Gut zu wissen

- Dieses Repo füllt sich von selbst: Kommt auf flitzi.fun eine neue Firmware online, landet sie hier. Entwickelt wird woanders, deshalb können wir Pull Requests nicht direkt übernehmen. Fehler und Ideen gern unter [Issues](../../issues).
- Neue Versionen sind oft nur am Computer geprüft, bevor ein echter Flitzi damit fährt.
- Fremde Bibliotheken und ihre Lizenzen: [FREMDE-LIZENZEN.md](FREMDE-LIZENZEN.md)

## Lizenz

Copyright 2026 Flitzi (flitzi.fun). Flitzis Code steht unter der [GNU General Public License, Version 3](LICENSE). Ihr dürft ihn nutzen, ändern, weitergeben und auch verkaufen. Gebt ihr eine geänderte Version weiter, müsst ihr euren Quellcode ebenfalls offenlegen, unter derselben Lizenz. Eine Garantie gibt es nicht.

Zusätzliche Erlaubnis nach Abschnitt 7 der GPL: Ihr dürft Flitzis Code mit den Bibliotheken von Espressif für den ESP32 verbinden und das Ergebnis weitergeben, auch wenn Teile davon nur als fertige Dateien vorliegen.
