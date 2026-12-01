"""Les trois outils du serveur MCP de Compost, sans le SDK (bibliotheque standard de Python seulement).

Paliers/PALIER-1.md, etape 7. Le serveur (serveur.py) ne fait que les exposer. Aucune theorie ici : chaque
outil ecrit une recette ou une demande, appelle la ligne de commande `compost` et rend ce qu'elle dit.

- generer_progression : une recette (savoir/FORMAT.md, "La recette"), puis `compost <recette>`. La recette est
  gardee a cote du MIDI, de la partition et du rapport : la refaire redonne les memes fichiers (regle mcp-generer).
- analyser_suite : la suite d'accords devient le cycle impose d'une section, sans boucle par defaut ; le modele
  du style donne le contenu d'information, la conduite des voix et le critique donnent les verdicts (mcp-analyser).
- expliquer_regle : `compost regle <id>`, la notice telle que la base la lit (mcp-expliquer).

Ou trouver la ligne de commande : variable COMPOST_CLI, sinon les dossiers de compilation du depot
(build-moteur/, build/compost_moteur/), sinon `compost` dans le PATH. COMPOST_SAVOIR : une autre base que celle
compilee dans la ligne de commande. COMPOST_SORTIE : dossier des fichiers generes (defaut : ~/Compost).
"""

from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

ICI = Path(__file__).resolve().parent
DEPOT = ICI.parents[3]  # plugins/compost/outils/mcp -> racine du depot
DELAI = 120  # secondes : la garde de cout du moteur refuse bien avant (environ 2 s au pire, NOTES.md etape 6)

_IDENTIFIANT = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*$")
_NOM = re.compile(r"[^a-z0-9-]+")


class ErreurCompost(Exception):
    """Ce que la ligne de commande refuse, ou ce qui l'empeche de tourner. Le message est pour la personne."""


def trouver_cli() -> str:
    env = os.environ.get("COMPOST_CLI")
    if env:
        if not Path(env).is_file():
            raise ErreurCompost(f"COMPOST_CLI = {env} : fichier introuvable")
        return env
    for dossier in ("build-moteur", "build-moteur/Release", "build/compost_moteur", "build/compost_moteur/Release"):
        for nom in ("compost", "compost.exe"):
            chemin = DEPOT / dossier / nom
            if chemin.is_file():
                return str(chemin)
    trouve = shutil.which("compost")
    if trouve:
        return trouve
    raise ErreurCompost(
        "ligne de commande compost introuvable. La compiler : cmake -S plugins/compost/moteur -B build-moteur "
        "&& cmake --build build-moteur (depuis la racine du depot), ou donner son chemin dans COMPOST_CLI")


def _lancer(arguments: list[str]) -> str:
    commande = [trouver_cli(), *arguments]
    savoir = os.environ.get("COMPOST_SAVOIR")
    if savoir:
        commande += ["--savoir", savoir]
    try:
        r = subprocess.run(commande, capture_output=True, timeout=DELAI, stdin=subprocess.DEVNULL)
    except subprocess.TimeoutExpired:
        raise ErreurCompost(f"la ligne de commande n'a pas repondu en {DELAI} s") from None
    except OSError as e:
        raise ErreurCompost(f"ligne de commande impossible a lancer : {e}") from None
    sortie = r.stdout.decode("utf-8", errors="replace")
    erreur = r.stderr.decode("utf-8", errors="replace").strip()
    if r.returncode != 0:
        raise ErreurCompost(erreur or sortie.strip() or f"code de retour {r.returncode}")
    return sortie


def _chiffrages(accords) -> list[str]:
    if isinstance(accords, str):
        accords = accords.split()
    if not isinstance(accords, list) or not accords or not all(isinstance(a, str) and a.strip() for a in accords):
        raise ErreurCompost("accords : une liste de chiffrages classiques non vides, par exemple [\"i\", \"iv\", \"V7\", \"i\"]")
    return [a.strip() for a in accords]


def _voix(voix, texture: str, ecriture: str | None) -> dict:
    v: dict = {"nombre": voix, "texture": texture}
    if ecriture:
        v["ecriture"] = ecriture
    return v


def _dossier_sortie(dossier: str | None) -> Path:
    if dossier:
        return Path(dossier).expanduser()
    env = os.environ.get("COMPOST_SORTIE")
    return Path(env).expanduser() if env else Path.home() / "Compost"


def _composer(recette: dict, dossier: Path, nom: str) -> str:
    """Ecrit la recette sous <nom>.json dans un dossier provisoire, lance la ligne de commande vers `dossier`.
    Rend le rapport. Rien n'est ecrit dans `dossier` si la ligne de commande refuse."""
    with tempfile.TemporaryDirectory(prefix="compost-") as provisoire:
        chemin = Path(provisoire) / f"{nom}.json"
        chemin.write_text(json.dumps(recette, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        try:
            rapport = _lancer([str(chemin), "--sortie", str(dossier)])
        except ErreurCompost as e:
            raise ErreurCompost(str(e).replace(f"{chemin} : ", "")) from None
        if dossier != Path(provisoire):
            shutil.copyfile(chemin, dossier / f"{nom}.json")
    return rapport


def generer_progression(tonique: str = "", mode: str = "", style: str = "", graine: int = 0, mesures: int = 8,
                        accords: int = 4, surprise: float = 0.5, sons: int = 3, tempo: int = 120,
                        mesure: str = "4/4", progression: list[str] | None = None,
                        emprunts: list[str] | None = None, voix: int | str = "auto",
                        texture: str = "independantes", ecriture: str | None = None, pistes: str = "une",
                        titre: str | None = None, recette: dict | None = None, dossier: str | None = None,
                        nom: str | None = None) -> str:
    """Compose une recette et ecrit <nom>.json, .mid, .musicxml et .rapport.txt dans le dossier. Rend le rapport
    et les chemins. `recette` : une recette complete, qui remplace tous les autres reglages (sauf dossier, nom)."""
    if recette is None:
        if not (tonique and mode and style):
            raise ErreurCompost("tonique, mode et style sont necessaires (ou une recette complete)")
        section: dict = {"nom": "A", "mesures": mesures, "surprise": surprise}
        if progression:
            section["progression"] = _chiffrages(progression)
        else:
            section["progression"] = "auto"
            section["accords"] = accords
        if emprunts:
            section["emprunts"] = _chiffrages(emprunts)
        recette = {"recette": 1, "tonique": tonique, "mode": mode, "style": style, "tempo": tempo,
                   "graine": graine, "mesure": mesure, "harmonie": {"sons": sons},
                   "sections": [section], "voix": _voix(voix, texture, ecriture), "export": {"pistes": pistes}}
        if titre:
            recette["titre"] = titre
    elif not isinstance(recette, dict):
        raise ErreurCompost("recette : un objet JSON au format de savoir/FORMAT.md, \"La recette\"")
    if not nom:
        nom = "-".join(str(recette.get(c, "")) for c in ("tonique", "mode", "style")) + f"-g{recette.get('graine', '')}"
    nom = _NOM.sub("-", nom.lower().replace("#", "d")).strip("-")[:80] or "compost"
    cible = _dossier_sortie(dossier)
    rapport = _composer(recette, cible, nom)
    fichiers = "\n".join(f"  {cible / (nom + ext)}" for ext in (".json", ".mid", ".musicxml", ".rapport.txt"))
    return f"{rapport}\nFichiers ecrits (la recette .json refait les memes fichiers) :\n{fichiers}\n"


def analyser_suite(accords, tonique: str, mode: str, style: str, sons: int = 3, boucle: bool = False,
                   mesure: str = "4/4", voix: int | str = "auto", texture: str = "independantes",
                   ecriture: str | None = None, dossier: str | None = None) -> str:
    """Analyse une suite d'accords ecrite en chiffrage classique, lue dans le mode : contenu d'information de
    chaque accord dans le style, realisation a plusieurs voix et verdicts du critique. Un accord par mesure."""
    suite = _chiffrages(accords)
    recette = {"recette": 1, "titre": "Analyse", "tonique": tonique, "mode": mode, "style": style, "tempo": 120,
               "graine": 0, "mesure": mesure, "harmonie": {"sons": sons, "boucle": boucle},
               "sections": [{"nom": "A", "mesures": len(suite), "progression": suite}],
               "voix": _voix(voix, texture, ecriture)}
    try:
        if dossier:
            cible = _dossier_sortie(dossier)
            return _composer(recette, cible, "analyse") + f"\nFichiers ecrits dans {cible} (analyse.*)\n"
        with tempfile.TemporaryDirectory(prefix="compost-") as provisoire:
            return _composer(recette, Path(provisoire), "analyse")
    except ErreurCompost as e:
        # Les champs de la recette ecrite ici, traduits dans les termes de la demande.
        texte = re.sub(r"sections\[0\]\.progression\[(\d+)\]", lambda m: f"accord {int(m.group(1)) + 1} de la suite",
                       str(e)).replace('section "A" (sections[0]) : ', "")
        raise ErreurCompost(texte) from None


def expliquer_regle(identifiant: str = "") -> str:
    """Notice d'une regle de la base : identifiant, titre, niveau (P, C, I), source, licence, test, fichier.
    Identifiant vide : la liste des identifiants. Identifiant inconnu : les identifiants voisins."""
    identifiant = identifiant.strip()
    if not identifiant:
        return _lancer(["regles"])
    if not _IDENTIFIANT.match(identifiant) or len(identifiant) > 80:
        raise ErreurCompost(f"identifiant \"{identifiant}\" : minuscules, chiffres et tirets seulement")
    return _lancer(["regle", identifiant])
