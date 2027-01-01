// FlitziOben: Steht oben rechts die Statuszeile (GPS und WLAN), rückt alles rechts neben dem Gesicht darunter.
//
//   FlitziOben::belegt = true;   // einmal am Anfang. Ohne das bleibt alles wie in Mission 9 und auf der Webseite.
#pragma once

namespace FlitziOben {
static bool belegt = false;
static const int X = 75;                     // hier fängt die Statuszeile an
inline int rueck(int zeilen) { return belegt ? zeilen : 0; }
}  // namespace FlitziOben
