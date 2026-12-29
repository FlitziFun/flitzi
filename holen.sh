#!/bin/bash
# Holt die Firmware, die gerade auf flitzi.fun online ist: Quellcode nach firmware/, fertige Dateien ins Release.
# bash holen.sh           läuft einmal am Tag über .github/workflows/neue-firmware.yml
# bash holen.sh --probe   legt nur die Dateien ab (Ordner fertig/), ohne Commit und Release
set -euo pipefail
cd "$(dirname "$0")"
SEITE="${SEITE:-https://flitzi.fun}"
MISSIONEN="flitzi-02-name flitzi-03-gesicht flitzi-04-kitzeln flitzi-05-orakel flitzi-06-eierlauf flitzi-07-landung flitzi-08-wettrennen flitzi-09-faehrt-mit"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
hol() { curl -fsS --retry 3 -m 120 -o "$T/$2" "$SEITE/$1"; }
wert() { python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))[sys.argv[2]])' "$T/neu.json" "$1"; }

hol firmware/neu.json neu.json
VERSION="$(wert version)"; BUILD="$(wert build)"; MARKE="v$VERSION-build$BUILD"
[[ "$MARKE" =~ ^v[0-9]+(\.[0-9]+)+-build[0-9]+$ ]] || { echo "::error::Unerwartete Versionsnummer"; exit 1; }
if [ "${1:-}" != --probe ] && gh release view "$MARKE" > /dev/null 2>&1; then echo "$MARKE ist schon da"; exit 0; fi
echo "Neu: $MARKE"

hol flitzi-quellcode.zip quellcode.zip
hol firmware/flitzi-box-os.bin flitzi-box-os.bin
[ "$(sha256sum < "$T/flitzi-box-os.bin" | cut -d' ' -f1)" = "$(wert sha256)" ] || { echo "::error::Die Prüfsumme passt nicht. Vielleicht wird die Seite gerade erneuert. Morgen versucht es der Automat noch einmal."; exit 1; }
hol firmware/flitzi-01-aufwachen-komplett.bin flitzi-01-aufwachen-komplett.bin
for m in $MISSIONEN; do hol "firmware/$m.bin" "$m.bin"; done

# Der Quellcode ersetzt den alten ganz, damit gelöschte Dateien verschwinden
unzip -q "$T/quellcode.zip" 'flitzi/*' -d "$T/aus"
[ -f "$T/aus/flitzi/firmware/flitzi/flitzi.ino" ] && [ -f "$T/aus/flitzi/WAS-IST-NEU.md" ] || { echo "::error::Im Quellcode fehlt etwas"; exit 1; }
rm -rf firmware fertig; mv "$T/aus/flitzi/firmware" firmware; mv "$T/aus/flitzi/WAS-IST-NEU.md" WAS-IST-NEU.md
mkdir fertig; mv "$T"/*.bin fertig/; (cd fertig; sha256sum -- *.bin > pruefsummen.txt)
if [ "${1:-}" = --probe ]; then ls -l fertig; exit 0; fi

git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
git add -A firmware WAS-IST-NEU.md
git diff --cached --quiet || git commit -qm "Firmware $VERSION, Build $BUILD"
git push -q origin HEAD
{
  # der oberste Abschnitt aus WAS-IST-NEU.md gehört zu dieser Version
  awk '/^## /{n++; next} n==1' WAS-IST-NEU.md
  printf '\n**Welche Datei?**\n- `flitzi-box-os.bin`: der ganze Flitzi, übers Zahnrad auf seiner Handy-Seite aufspielen.\n- `flitzi-02` bis `flitzi-09`: die kleinen Programme zu den Missionen. Sie sind eingefroren und behalten ihre Build-Nummer, auch wenn das Box OS neuer ist.\n- `flitzi-01-aufwachen-komplett.bin`: nur für das allererste Mal per USB. Löscht alles auf dem Board.\n\nNeue Versionen sind oft nur am Computer geprüft.\n'
} > fertig/notizen.md
gh release create "$MARKE" fertig/*.bin fertig/pruefsummen.txt --target "$(git rev-parse HEAD)" --title "Flitzi $VERSION (Build $BUILD)" --notes-file fertig/notizen.md --latest
