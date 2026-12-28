#!/bin/bash
# essai.sh <build> [dossier de sortie] [pages] : charge les VST dans le banc (sans DAW), joue scenario.lua avec une fausse
# tablette, et dessine les pages. pages : comme generer.py --pages (toutes si absent). Linux : lua5.1, lua-socket, xvfb,
# python3 avec Pillow.
set -e
cd "$(dirname "$0")/.."
B=$1; S=${2:-/tmp/touchosc}; P=${3:-live,pistes,machine,kit,orbiter,biocycles,oreille}; mkdir -p "$S"; rm -f "$S"/etat_*.tsv
python3 generer.py "$S/essai.tosc" --pages "$P" --plan "$S/plan.json"
python3 essais/plan_lua.py "$S/plan.json" "$S/plan.lua"
V() { ls -d "$B/$1_artefacts/Release/VST3/"*.vst3; }
VST=("Chef=$(V DrozCosmogony)" "Batterie=$(V DrozDrumSequencer)" "Kit=$(V DrozDrumMachine)")
[[ $P == *orbiter* ]] && VST+=("Basse=$(V Orbiter)" "Lead=$(V Orbiter)")
[[ $P == *biocycles* ]] && VST+=("Courbes=$(V DrozCourbes)")
[[ $P == *oreille* ]] && VST+=("Guitare=$(V DrozOreille)")
xvfb-run -a "$B/banc_artefacts/Release/banc" 260 "${VST[@]}" > "$S/banc.log" 2>&1 &
banc=$!
for _ in $(seq 60); do grep -q pret "$S/banc.log" && break; sleep .5; done
r=0; SORTIE=$S lua5.1 essais/tablette.lua "$S/plan.lua" essais/scenario.lua || r=$?
for i in ${P//,/ } ; do [ -f "$S/etat_$i.tsv" ] && python3 essais/apercu.py "$S/plan.json" "$S/etat_$i.tsv" "$i" "$S/page_$i.png"; done
[ -n "$ESSAI_COURT" ] && kill $banc
wait $banc || true
exit $r
