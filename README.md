# Flitzi

![Flitzi in der Box: ein Display mit lachendem Robotergesicht, links und rechts je ein Knopf](bilder/flitzi-in-der-box.webp)

**Flitzi ist ein Tacho mit Gesicht, den Kinder und Erwachsene zusammen selbst bauen.** Er fährt auf dem Schlitten, am Rad, auf der Seifenkiste oder im Rucksack mit, misst Tempo, Buckel und Sprünge und merkt sich euren Rekord. Dabei lebt er auf seinem kleinen Display: Er lacht, wird schwindelig, schläft ein und redet in seiner eigenen Pieps-Sprache.

Gebaut wird er in zehn Missionen, von „Flitzi wacht auf“ bis zur ersten Rekordjagd. Nach jeder gibt es ein Experiment oder ein Spiel. Im fertigen Flitzi stecken 17 Aktivitäten, elf Spiele und ein Forscher-Modus mit sieben Messwerkzeugen.

### ➜ Alles zum Nachbauen: [flitzi.fun](https://flitzi.fun/)

[Bauanleitung](https://flitzi.fun/bauanleitung.html) · [Einkaufsliste](https://flitzi.fun/einkaufen.html) · [Im Browser ausprobieren](https://flitzi.fun/simulator.html) · [Experimente](https://flitzi.fun/experimente.html) · [Hilfe](https://flitzi.fun/hilfe.html)

![Flitzi auf seinem Display bei einer Probefahrt](bilder/flitzi-lebt.gif)

Hier auf GitHub liegt seine Software: der ganze Quellcode und jede fertige Version zum Laden.

*English: Flitzi is a speedometer with a face that kids and grown-ups build together, based on the XIAO ESP32-S3. This repository holds its firmware. Code comments are in German. The building guide on [flitzi.fun](https://flitzi.fun/en/) is available in English and Spanish, too.*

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
