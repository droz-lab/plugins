#!/usr/bin/env python3
"""Fabrique de quoi essayer le Droz Software Center sans rien publier. Python 3.9+, aucune dependance.

  python apps/centre/essai/fabriquer.py <sortie> --v1 <Setup.exe> --v2 <Setup.exe> [--nom "Droz Modele"]
      Ecrit <sortie>/a.json (version 0.0.1) et <sortie>/b.json (version 0.0.2), deux catalogues qui pointent
      vers deux vrais installeurs. C'est ce que lance le controle Verdict sous Windows avec --essai.

      Sur Mac, les memes options prennent deux zips (tools/mac.sh paquet).

  python apps/centre/essai/fabriquer.py <sortie> --faux
      Sans Windows : memes catalogues avec de faux zips Mac (un paquet vide et un Set vide),
      plus un catalogue d'exemple et un dossier VST3 d'exemple pour les captures de l'interface.

Ensuite :
  DrozSoftwareCenter --essai --catalogue <sortie>/a.json --suite <sortie>/b.json --dossier <sortie>/vst3 --donnees <sortie>/donnees --live <sortie>/live
  DrozSoftwareCenter --capture <sortie>/captures --catalogue <sortie>/exemple.json --dossier <sortie>/vst3-exemple
"""
from __future__ import annotations

import argparse
import json
import os
import shutil
import zipfile
from pathlib import Path

SET = "Set d'essai"


def catalogue(plugins: list[dict], atelier: dict | None = None, centre: str = "0.1.0") -> dict:
    return {"format": 1, "genere": "essai", "centre": {**(c := {"version": centre, "installeur": "https://github.com/droz-lab/plugins/releases/tag/dernier"}), "mac": c},
            "plugins": plugins, "atelier": atelier or {"pr": [], "fiches_a_ecrire": [], "message": "", "liens": []}}


def plugin(nom: str, version: str, build: str, installeur: str, **plus) -> dict:
    base = {"dossier": nom.lower().replace("droz ", "").replace(" ", "-"), "nom": nom, "auteur": "equipe",
            "description": "Plugin d'essai du Droz Software Center.", "version": version, "build": build, "etat": "publie",
            "installeur": installeur, "page": "", "mac": {"installeur": installeur, "version": version, "build": build}}
    base.update(plus)
    return base


def set_live(nom: str, avec: list[str], carte: str = "", description: str = "Set d'essai.") -> dict:
    return {"nom": nom, "description": description, "avec": avec, "carte": carte}


def ecrire(chemin: Path, contenu: dict) -> None:
    chemin.write_text(json.dumps(contenu, indent=1, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")


def faux_zip(chemin: Path, nom: str, version: str, build: str) -> str:
    """Un zip Mac d'essai, avec la forme de ceux de tools/mac.sh : <Nom>.vst3 et Live/."""
    chemin.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(chemin, "w") as z:
        for binaire in (f"x86_64-linux/{nom}.so", f"MacOS/{nom}"):
            z.writestr(f"{nom}.vst3/Contents/{binaire}", "essai")
        z.writestr(f"{nom}.vst3/Contents/Resources/droz.ini", f"[droz]\nversion={version}\nbuild={build}\n")
        z.writestr(f"Live/{SET}.als", "")
    return str(chemin.resolve())


def paquet_exemple(dossier: Path, nom: str, version: str, build: str = "") -> None:
    ressources = dossier / f"{nom}.vst3" / "Contents" / "Resources"
    ressources.mkdir(parents=True, exist_ok=True)
    (ressources / "droz.ini").write_text(f"[droz]\nversion={version}\nbuild={build}\n", encoding="utf-8", newline="\n")


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("sortie")
    p.add_argument("--v1", default="")
    p.add_argument("--v2", default="")
    p.add_argument("--nom", default="Droz Modele")
    p.add_argument("--faux", action="store_true")
    a = p.parse_args()
    sortie = Path(a.sortie)
    sortie.mkdir(parents=True, exist_ok=True)

    # Les illustrations viennent du depot : l'essai lit une vraie carte.jpg, et les captures montrent les vraies cartes.
    depot_local = Path(__file__).resolve().parents[3]
    cartes = {}
    for d in ("compost", "humus", "canopee", "roseau"):
        if (depot_local / "plugins" / d / "carte.jpg").exists():
            shutil.copy(depot_local / "plugins" / d / "carte.jpg", sortie / f"carte-{d}.jpg")
            cartes[d] = f"carte-{d}.jpg"
    carte = cartes.get("compost", "")

    v1, v2 = a.v1, a.v2
    (sortie / "live").mkdir(exist_ok=True)  # une fausse User Library de Live
    if a.faux and os.name != "nt" and not v1:
        v1 = faux_zip(sortie / "v1" / "essai-Mac.zip", a.nom, "0.0.1", "essai01")
        v2 = faux_zip(sortie / "v2" / "essai-Mac.zip", a.nom, "0.0.2", "essai02")
    if v1 and v2:
        ecrire(sortie / "a.json", catalogue([plugin(a.nom, "0.0.1", "essai01", str(Path(v1).resolve()), carte=carte, set_live=set_live(SET, []))]))
        ecrire(sortie / "b.json", catalogue([plugin(a.nom, "0.0.2", "essai02", str(Path(v2).resolve()), carte=carte, set_live=set_live(SET, []))]))
        print(f"ecrit : {sortie / 'a.json'} et {sortie / 'b.json'}")
    elif not a.faux:
        p.error("donner --v1 et --v2, ou --faux")

    if a.faux:
        # Catalogue et dossier VST3 d'exemple : tous les etats d'une ligne sur une seule capture.
        depot = "https://github.com/droz-lab/plugins"
        exemple = catalogue(
            [plugin("Droz Exemple Un", "1.2.0", "", "absent.exe", auteur="Fx", famille="effet audio", collections=["Live"], description="Exemple.",
                    description_complete="Exemple : la description entière du plugin.json, montrée en bulle au survol de la carte, même quand elle est trop longue pour la carte.",
                    fiche="Exemple : plugin publié, installé et à jour. La fiche dit en deux phrases ce que fait le plugin et à quel moment il sert.",
                    reglages=["Temps", "Forme", "Profondeur", "Mélange"]),
             plugin("Droz Exemple Deux", "0.4.0", "", "absent.exe", auteur="Zomban", famille="instrument", collections=["Live"], chantier=True, description="Exemple.",
                    fiche="Exemple : plugin publié, une version plus récente existe. Un clic sur Mettre à jour suffit.",
                    reglages=["Seuil", "Relâchement", "Sortie"]),
             plugin("Droz Exemple Trois", "0.2.0", "", "absent.exe", auteur="YoY", famille="effet audio", collections=["CCB"], description="Exemple : plugin publié, pas encore installé, sans fiche : sa description courte s'affiche."),
             plugin("Droz Exemple Quatre", "0.1.0", "a1b2c3d", "absent.exe", auteur="YoY", famille="effet audio", etat="essai", description="Exemple.",
                    fiche="Exemple : chantier à l'essai, installé, et une compilation plus récente existe.", reglages=["Grain", "Taille"]),
             plugin("Droz Exemple Cinq", "0.1.0", "e4f5a6b", "absent.exe", auteur="Zomban", famille="generateur MIDI", etat="essai", mac={}, description="Exemple : chantier à l'essai, pas encore installé, et pas encore sur Mac.")],
            centre="9.9.9")
        # Les vrais plugins illustres, avec leur description : ce que voit quelqu'un qui ouvre l'appli.
        for d, image in cartes.items():
            m = json.loads((depot_local / "plugins" / d / "plugin.json").read_text(encoding="utf-8"))
            exemple["plugins"].append(plugin(m["nom"], m["version"], "", "absent.exe", dossier=d, auteur="Fx", description=m["description"], carte=image,
                                             famille="effet audio" if m["type"] == "effet" else "instrument"))
            if "set_live" in m:
                image_set = depot_local / "plugins" / d / "carte-set.jpg"
                if image_set.exists():
                    shutil.copy(image_set, sortie / f"carte-set-{d}.jpg")
                exemple["plugins"][-1]["set_live"] = {**m["set_live"], "carte": f"carte-set-{d}.jpg" if image_set.exists() else ""}
        ecrire(sortie / "exemple.json", exemple)
        vst3 = sortie / "vst3-exemple"
        paquet_exemple(vst3, "Droz Exemple Un", "1.2.0")
        paquet_exemple(vst3, "Droz Exemple Deux", "0.3.1")
        paquet_exemple(vst3, "Droz Exemple Quatre", "0.1.0", "0000000")
        paquet_exemple(vst3, "Droz Ancien Plugin", "0.1.4")
        paquet_exemple(vst3, "Humus", "0.0.1")
        paquet_exemple(vst3, "Canopee", "9.0.0")
        print(f"ecrit : {sortie / 'exemple.json'} et {vst3}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
