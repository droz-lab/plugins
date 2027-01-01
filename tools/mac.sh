#!/bin/bash
# Emballe pour Mac ce que mac.yml a compile. A lancer sur un Mac, depuis la racine du depot.
#   tools/mac.sh paquet <Nom.vst3> <version> <build> <sortie.zip> [dossier m4l]
#       Le zip que lit le Droz Software Center : <Nom>.vst3, et Live/ avec les Sets (.als) et devices (.amxd).
#   tools/mac.sh appli <DrozSoftwareCenter.app> <sortie.dmg>
#       L'image disque du Droz Software Center : on glisse l'appli dans Applications.
# Signature ad hoc ("-s -") : gratuite, obligatoire sur puce Apple, mais l'editeur reste inconnu de macOS.
set -euo pipefail
quoi="${1:?paquet ou appli}"; shift
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

signer() {
  xattr -cr "$1"
  codesign --force --deep --timestamp=none -s - "$1"
  codesign --verify --deep --strict "$1"
}

universel() { # les deux puces, sinon la moitie des Mac ne charge pas le fichier
  lipo "$1" -verify_arch arm64 x86_64 || { echo "pas universel : $1 ($(lipo -archs "$1"))"; exit 1; }
}

absolu() { mkdir -p "$(dirname "$1")"; echo "$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; }

case "$quoi" in
  paquet)
    vst="$1"; version="$2"; build="$3"; sortie=$(absolu "$4"); m4l="${5:-}"
    nom=$(basename "$vst" .vst3)
    mkdir "$tmp/zip"
    ditto "$vst" "$tmp/zip/$nom.vst3"
    universel "$tmp/zip/$nom.vst3/Contents/MacOS/$nom"
    # Avant la signature : un fichier ajoute apres la casserait.
    mkdir -p "$tmp/zip/$nom.vst3/Contents/Resources"
    printf '[droz]\nversion=%s\nbuild=%s\n' "$version" "$build" > "$tmp/zip/$nom.vst3/Contents/Resources/droz.ini"
    signer "$tmp/zip/$nom.vst3"
    if [ -n "$m4l" ] && [ -d "$m4l" ]; then
      mkdir "$tmp/zip/Live"
      find "$m4l" -maxdepth 1 -type f \( -name '*.als' -o -name '*.amxd' \) -exec cp {} "$tmp/zip/Live/" \;
      rmdir "$tmp/zip/Live" 2> /dev/null || true # vide : rien pour Live
    fi
    rm -f "$sortie"
    ditto -c -k --norsrc "$tmp/zip" "$sortie"
    ;;
  appli)
    appli="$1"; sortie=$(absolu "$2")
    mkdir "$tmp/dmg"
    ditto "$appli" "$tmp/dmg/Droz Software Center.app"
    universel "$tmp/dmg/Droz Software Center.app/Contents/MacOS/DrozSoftwareCenter"
    signer "$tmp/dmg/Droz Software Center.app"
    ln -s /Applications "$tmp/dmg/Applications"
    cat > "$tmp/dmg/Lisez-moi.txt" << 'FIN'
DROZ SOFTWARE CENTER

1. Glisse "Droz Software Center" sur le dossier Applications, à côté.
2. Ouvre-la depuis Applications. La première fois, macOS la bloque (éditeur inconnu).
3. Va dans Réglages Système > Confidentialité et sécurité, descends, clique "Ouvrir quand même".
   Sur un Mac plus ancien : clic droit sur l'appli, puis Ouvrir.

Une seule fois suffit. Après une installation de plugin, relance ton DAW ou son scan des VST3.
FIN
    rm -f "$sortie"
    hdiutil create -quiet -volname "Droz Software Center" -srcfolder "$tmp/dmg" -fs HFS+ -format UDZO "$sortie"
    ;;
  *) echo "inconnu : $quoi"; exit 1 ;;
esac
echo "ecrit : $sortie"
