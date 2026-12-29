# Fremde Software in den fertigen Dateien

In den `.bin`-Dateien stecken neben Flitzis eigenem Code diese Bibliotheken. Danke an alle, die sie geschrieben haben.

| Was | Lizenz |
|---|---|
| [Arduino-Kern für ESP32](https://github.com/espressif/arduino-esp32) 4.0.0 | LGPL 2.1 |
| [ESP-IDF](https://github.com/espressif/esp-idf), darin fertige WLAN-Teile von Espressif | Apache 2.0, Teile mit eigener Lizenz |
| [U8g2](https://github.com/olikraus/u8g2) | BSD (2 Klauseln), Schriften mit [eigenen Lizenzen](https://github.com/olikraus/u8g2/blob/master/LICENSE) |
| [Adafruit BNO08x](https://github.com/adafruit/Adafruit_BNO08x), darin der Treiber von Hillcrest | BSD (3 Klauseln), Treiber Apache 2.0 |
| [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO) | MIT |
| [Adafruit Unified Sensor](https://github.com/adafruit/Adafruit_Sensor) | Apache 2.0 |
| [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus) | LGPL 2.1 oder neuer |

Die LGPL erlaubt euch, diese Teile auszutauschen: Mit dem Quellcode hier und den Bibliotheken von dort könnt ihr jede Datei selbst neu bauen.
