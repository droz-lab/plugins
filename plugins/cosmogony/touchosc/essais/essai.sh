#!/bin/bash
# essai.sh <build> [dossier de sortie] : charge les 7 VST dans le banc (sans DAW), joue scenario.lua avec une fausse
# tablette, et dessine les pages. Linux : lua5.1, lua-socket, xvfb, python3 avec Pillow.
set -e
cd "$(dirname "$0")/.."
B=$1; S=${2:-/tmp/touchosc}; mkdir -p "$S"
python3 generer.py "$S/Droz Live.tosc" --plan "$S/plan.json"
python3 essais/plan_lua.py "$S/plan.json" "$S/plan.lua"
V() { ls -d "$B/$1_artefacts/Release/VST3/"*.vst3; }
xvfb-run -a "$B/banc_artefacts/Release/banc" 170 "Chef=$(V DrozCosmogony)" "Batterie=$(V DrozDrumSequencer)" "Kit=$(V DrozDrumMachine)" \
  "Basse=$(V Orbiter)" "Lead=$(V Orbiter)" "Courbes=$(V DrozCourbes)" "Guitare=$(V DrozOreille)" > "$S/banc.log" 2>&1 &
banc=$!
for _ in $(seq 60); do grep -q pret "$S/banc.log" && break; sleep .5; done
r=0; SORTIE=$S lua5.1 essais/tablette.lua "$S/plan.lua" essais/scenario.lua || r=$?
for i in 1 2 3 4 5 6 7; do [ -f "$S/etat$i.tsv" ] && python3 essais/apercu.py "$S/plan.json" "$S/etat$i.tsv" $i "$S/page$i.png"; done
wait $banc || true
exit $r
