// Was die Handy-Seite weiß: Werte, Nachrichten und Wünsche vom Handy, dazu der Server selbst.
// Gehört zu FlitziWeb.h. Dort steht, wie man es benutzt.
#pragma once

namespace FlitziWeb {
namespace intern {

static const int MAX_WERTE = 8;
static const int MAX_NACHRICHTEN = 6;

// Handys öffnen gern Verbindungen auf Vorrat und schicken erst einmal nichts. Der Server kann nur eine zur Zeit bedienen
// und würde bis zu 5 Sekunden auf sie warten: Dann tut sich beim Tippen nichts. Darum warten sie hier, bis sie etwas sagen.
class Server : public WebServer {
 public:
  using WebServer::WebServer;
 protected:
  NetworkClient& acceptClient() override {
    for (int i = 0; i < 4; i++) {
      if (!_server.hasClient()) break;
      int frei = 0;
      for (int k = 0; k < PLAETZE; k++) {
        if (!gast[k]) { frei = k; break; }
        if (millis() - seit[k] > millis() - seit[frei]) frei = k;     // alles voll: Wer am längsten schweigt, geht
      }
      gast[frei] = _server.accept(); seit[frei] = millis();
    }
    int dran = -1;
    for (int k = 0; k < PLAETZE; k++) {
      if (!gast[k]) { gast[k] = NetworkClient(); continue; }          // hat aufgelegt: Platz und Verbindung freigeben
      if (gast[k].available()) { if (dran < 0 || millis() - seit[k] > millis() - seit[dran]) dran = k; }
      else if (millis() - seit[k] > 20000 || !gast[k].connected()) gast[k] = NetworkClient();
    }
    _currentClient = dran < 0 ? NetworkClient() : gast[dran];
    if (dran >= 0) gast[dran] = NetworkClient();
    return _currentClient;
  }
 private:
  static const int PLAETZE = 5;
  NetworkClient gast[PLAETZE];
  unsigned long seit[PLAETZE] = {};
};
static Server server(80);
static volatile bool seiteOffen = false;   // hat schon ein Handy die Startseite geladen?
static SemaphoreHandle_t sperre = nullptr;
static int missionNr = 0;
static String missionTitel;
static bool einfacheSeite = false;       // Mission 9: Tacho ohne Internet und Freunde, siehe einfach()
static String gebaut;
static const char VERSION[] = "Flitzi " FLITZI_VERSION " (Build " FLITZI_TEXT(FLITZI_BUILD) ")";   // so findet sie tools/seite.py in der .bin
static String werteName[MAX_WERTE], werteText[MAX_WERTE];
static int werteAnzahl = 0;
static String nachrichten[MAX_NACHRICHTEN];
static int nachrichtenAnzahl = 0;
static String wahlFrage, wahlTexte;      // Auswahl auf der Startseite, Texte mit | getrennt
static volatile int wahlNr = 0;
static volatile bool wahlGetippt = false;    // am Handy angetippt, auch wenn es dasselbe Bild war
static bool wahlBilder = true;
static uint64_t lieb = 0;                // Lieblinge, ein Bit pro Text. 0: gibt es hier nicht, dann stehen immer alle da
static volatile bool liebNeu = false;
static fs::FS* fahrtenFs = nullptr;      // Fahrten-Logbuch, siehe fahrten()
static String fahrtenPfad;
static int fahrtenAnzahl = 0, fahrtenKB = 0;
static volatile bool fahrtenZu = false;  // der Speicher lässt sich nicht öffnen, siehe fahrtenVerschlossen()
static volatile bool fahrtenLoeschen = false, rekordeLoeschen = false;
static String felderText;                // Werte fürs Display, siehe felder()
static volatile bool felderNeu = false, ichNeu = false;
static volatile int alleinArt = -1, alleinAn = 0;   // Flitzi verstecken, siehe neuesAllein()
static volatile int sitzWunsch = -1;     // Trampolin: 0 außen am Rahmen, 1 am Kind, siehe neuerSitz()
static int felderWunsch[5];              // Aktivität, großer Wert, drei kleine
static String ichName, ichWunsch;        // Name und Ton, siehe ich()
static int ichTon = -1, tonWunsch = -1;
static String flitziName, flitziNummer;  // wie der Flitzi selbst heißt, siehe heisst()
static uint8_t schirmBild[1024];         // was gerade auf dem Display steht, siehe schirm()
static volatile int wegNr = -1;          // diese eine Fahrt löschen, siehe wegGewuenscht()
static volatile uint32_t wegZeit = 0;
static const char* volatile wegAntwort = nullptr;   // "": gelöscht, sonst warum nicht
static volatile bool suchbar = false, sucheAn = false;   // „Flitzi suchen“, siehe suchen()
static volatile int schatzDa = -1;           // Schatzsuche: 0 = noch keiner, 1 = Ort bekannt, -1: keine Karte zeigen, siehe schatz()
static volatile bool schatzNeu = false;      // am Handy eingegeben, siehe neuerSchatz()
static double schatzLat = 0, schatzLon = 0, wunschLat = 0, wunschLon = 0;
static const char *verweisText = nullptr, *verweisPfad = nullptr, *verweisInfo = nullptr;   // Knopf zu einer eigenen Seite, siehe verweis()
static String aussehen;                      // Flitzi-Code mit 11 Ziffern, leer: Standard-Kopf oben auf den Seiten, siehe siehtAus()
static volatile int freundeZahl = -1;        // getroffene Flitzis, -1: keine Karte zeigen, siehe freunde()
static volatile uint64_t abzeichenHat = 0;   // ein Bit je Abzeichen; es kommen nur welche dazu
static volatile bool abzeichenDa = false;    // sonst keine Karte zeigen, siehe abzeichen()
static String eingabeFrage, eingabeText;   // Textfeld auf der Startseite, siehe eingabe()
static volatile bool eingabeNeu = false;
static volatile bool fahrtOffen = false;     // solange nimmt Flitzi keine neue Firmware an, siehe fahrtLaeuft()
static bool updatePruefungOk = false;
// Bestätigen am Startknopf, siehe amKnopfErlaubt(). Die Frage steht am Display, solange Flitzi auf den Knopf wartet.
enum KnopfArt : uint8_t { K_NICHTS, K_FIRMWARE, K_FAHRTEN, K_FAHRT, K_REKORDE, K_ARTEN };
static const char* const KNOPF_FRAGE[K_ARTEN] = {nullptr, "Neue Firmware?", "Fahrten weg?", "Fahrt weg?", "Rekorde weg?"};
static volatile bool knopfPflicht = false;
static volatile uint8_t knopfArt = K_NICHTS, erlaubtArt = K_NICHTS;   // danach ist gefragt, das hat der Knopf erlaubt
static volatile unsigned long knopfAb = 0, erlaubtAb = 0;
static const char* const KEIN_KNOPF = "Niemand hat den Startknopf gedrückt. Es ist nichts passiert.";
static String updateFehler;
static String satText;                       // Satelliten für die Werkstatt, siehe satelliten()
static volatile bool kompassGut = false;             // der Magnetsensor ist eingestellt
static volatile int forschAn = -1, forschTeam = 0, forschNr = -1, forschOhne = 0, forschWert = 0;    // Forscher-Werkzeuge, siehe forschen(). -1: gibt es hier nicht
static volatile int teamWunsch = -1, werkzeugWunsch = -1, ohneWunsch = -1, empfaengerWunsch = -1, drehWunsch = 0;
static volatile int empfaengerCode = 0;      // dorthin gehen die Messwerte, 0: nirgendwohin
static volatile bool empfaengerDa = false;
static String wortWunsch;                    // für den Geheimcode, siehe neuesWort()
static String (*mehrStatus)() = nullptr;     // FlitziNetz hängt hier seinen Stand an, siehe FlitziNetz.h

}  // namespace intern
}  // namespace FlitziWeb
