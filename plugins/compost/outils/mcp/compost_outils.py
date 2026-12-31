"""Les outils du serveur MCP de Compost, sans le SDK (bibliotheque standard de Python seulement).

Paliers/PALIER-1.md, etape 7. Le serveur (serveur.py) ne fait que les exposer. Aucune theorie ici : chaque
outil ecrit une recette ou une demande, appelle la ligne de commande `compost` et rend ce qu'elle dit.

- generer_progression : une recette (savoir/FORMAT.md, "La recette"), puis `compost <recette>`. La recette est
  gardee a cote du MIDI, de la partition et du rapport : la refaire redonne les memes fichiers (regle mcp-generer).
- analyser_suite : la suite d'accords devient le cycle impose d'une section, sans boucle par defaut ; le modele
  du style donne le contenu d'information, la conduite des voix et le critique donnent les verdicts (mcp-analyser).
- expliquer_regle : `compost regle <id>`, la notice telle que la base la lit (mcp-expliquer).
- catalogue_progressions : une recette d'une section, puis `compost catalogue <recette> --k K` : les K progressions
  les plus probables du style, la masse couverte et un tirage dans la queue (mcp-catalogue).
- navigateur_progressions : la meme recette, puis `compost navigateur <recette> --etiquettes ...` : la liste du
  navigateur unifie, avec l'identifiant stable de chaque progression, ses etiquettes de style, le tirage pres d'une
  position (mcp-navigateur).
- formes_du_morceau : `compost formes [<profil>...]`, les formes de la plus courante a la plus rare (mcp-formes).

Ou trouver la ligne de commande : variable COMPOST_CLI, sinon les dossiers de compilation du depot
(build-moteur/, build/compost_moteur/), sinon `compost` dans le PATH. COMPOST_SAVOIR : une autre base que celle
compilee dans la ligne de commande. COMPOST_SORTIE : dossier des fichiers generes (defaut : ~/Compost).
"""

from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import subprocess
import tempfile
import unicodedata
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
        return str(Path(env).resolve())  # absolu : la ligne de commande tourne dans un dossier provisoire
    for dossier in ("build-moteur", "build-moteur/Release", "build-moteur/Debug", "build/compost_moteur",
                    "build/compost_moteur/Release", "build/compost_moteur/Debug"):
        for nom in ("compost", "compost.exe"):
            chemin = DEPOT / dossier / nom
            if chemin.is_file():
                return str(chemin)
    trouve = shutil.which("compost")
    if trouve:
        return str(Path(trouve).resolve())
    raise ErreurCompost(
        "ligne de commande compost introuvable. La compiler : cmake -S plugins/compost/moteur -B build-moteur "
        "&& cmake --build build-moteur (depuis la racine du depot), ou donner son chemin dans COMPOST_CLI")


def _lancer(arguments: list[str], dossier: Path | None = None) -> str:
    commande = [trouver_cli(), *arguments]
    savoir = os.environ.get("COMPOST_SAVOIR")
    if savoir:
        commande += ["--savoir", str(Path(savoir).expanduser().resolve())]
    try:
        r = subprocess.run(commande, capture_output=True, timeout=DELAI, stdin=subprocess.DEVNULL,
                           cwd=dossier)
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
    if isinstance(voix, str) and voix.strip().isdigit():
        voix = int(voix)  # "4" arrive souvent d'un modele : c'est un nombre de voix
    v: dict = {"nombre": voix, "texture": texture}
    if ecriture:
        v["ecriture"] = ecriture
    return v


def _dossier_sortie(dossier: str | None) -> Path:
    # Absolu : le dossier courant du serveur n'est pas celui de la personne (souvent / pour l'application de bureau).
    if dossier:
        return Path(dossier).expanduser().resolve()
    env = os.environ.get("COMPOST_SORTIE")
    return Path(env).expanduser().resolve() if env else Path.home() / "Compost"


_RESERVES = {"con", "prn", "aux", "nul", *(f"com{i}" for i in range(1, 10)), *(f"lpt{i}" for i in range(1, 10))}


def _nom_de_fichier(nom: str) -> str:
    """Lettres sans accent, chiffres et tirets ; # devient d (fa# : fad). Pas de nom reserve de Windows."""
    nom = unicodedata.normalize("NFKD", nom.replace("#", "d"))
    nom = "".join(c for c in nom if not unicodedata.combining(c)).lower()
    nom = _NOM.sub("-", nom).strip("-")[:80].strip("-") or "compost"
    return nom + "-" if nom in _RESERVES else nom


def _composer(recette: dict, dossier: Path | None, nom: str) -> str:
    """Ecrit la recette sous <nom>.json dans un dossier provisoire, lance la ligne de commande vers `dossier`
    (None : le dossier provisoire, efface ensuite). Rend le rapport. Rien n'est ecrit dans `dossier` si la ligne de
    commande refuse. La recette est passee par un chemin relatif au dossier provisoire : aucun nom de compte (accents,
    page de code de Windows) dans l'argument ni dans les messages."""
    with tempfile.TemporaryDirectory(prefix="compost-") as provisoire:
        ici = Path(provisoire)
        (ici / f"{nom}.json").write_text(json.dumps(recette, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        try:
            rapport = _lancer([f"{nom}.json", "--sortie", str(dossier or ici)], ici)
        except ErreurCompost as e:
            texte = str(e)
            raise ErreurCompost(texte[len(f"{nom}.json : "):] if texte.startswith(f"{nom}.json : ") else texte) from None
        if dossier is not None:
            shutil.copyfile(ici / f"{nom}.json", dossier / f"{nom}.json")
    return rapport


def generer_progression(tonique: str = "", mode: str = "", style: str = "", graine: int = 0, mesures: int = 8,
                        accords: int = 4, surprise: float = 0.5, sons: int = 3, tempo: int = 120,
                        mesure: str = "4/4", progression: list[str] | None = None,
                        emprunts: list[str] | None = None, voix: int | str = "auto",
                        texture: str = "independantes", ecriture: str | None = None, pistes: str = "une",
                        titre: str | None = None, recette: dict | None = None, dossier: str | None = None,
                        nom: str | None = None, basse: str | None = None, approche: str | None = None,
                        arpege: str | None = None, vitesse: str | None = None, motif: str | None = None,
                        melodie: str | None = None, elastiques: bool = False,
                        sorties: str | None = None, batterie: str | None = None, densite: int | None = None,
                        basse_kick: str | None = None, remplissage: str | None = None) -> str:
    """Compose une recette et ecrit <nom>.json, .mid, .musicxml et .rapport.txt dans le dossier. Rend le rapport
    et les chemins. `recette` : une recette complete, qui remplace tous les autres reglages (sauf dossier, nom).
    `basse` (jeu : motif, tenue, pulsee, fondamentale-quinte, octaves, marchante, croches, contretemps, pedale,
    fondamentale-quinte-octave, arpege-1-3-5, poussee, reggae, tumbao, funk, shuffle, roulante, psytrance, pointee, galop,
    slap, dub, drum-and-bass, hip-hop, bossa, afrobeat, deux-doubles), `approche`, `arpege` (ordre) et
    `vitesse` posent la section "roles" (palier 3, etape M) ; `melodie` (densite : blanches, noires, croches) pose une
    melodie liee aux accords (etape O) ; `motif` : le jeu d'accords (harmonie.motif). `elastiques` : voix elastiques
    (voix.elastiques, palier 4, etape S : le nombre de voix suit les roles poses) ; `sorties` : roles, un-canal ou
    voix-separees (export.sorties, avec des roles). `batterie` : un style de batterie (house, techno, rock, funk,
    boom-bap, trap, drum-and-bass, reggae, dembow, bossa, shuffle, jazz) ou un identifiant de patron (batterie-...),
    canal 10 (palier 4, etape T) ; `densite` (1 = le plus simple du style), `basse_kick` (suit, evite, libre),
    `remplissage` (aucun, 4, 8, section)."""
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
        if motif:
            recette["harmonie"]["motif"] = motif
        roles: dict = {}
        if basse or approche:
            roles["basse"] = {"jeu": basse or "motif"}
            if approche:
                roles["basse"]["approche"] = approche
        if arpege or vitesse:
            roles["arpege"] = {"ordre": arpege or "montant"}
            if vitesse:
                roles["arpege"]["vitesse"] = vitesse
        if melodie:
            roles["melodie"] = {"densite": melodie}
        if batterie:
            b: dict = {"patron": batterie} if batterie.startswith("batterie-") else {"style": batterie}
            if densite is not None:
                b["densite"] = densite
            if basse_kick:
                b["basse_kick"] = basse_kick
            if remplissage:
                b["remplissage"] = str(remplissage)
            roles["batterie"] = b
        if roles:
            recette["roles"] = roles
        if elastiques:
            recette["voix"]["elastiques"] = True
        if sorties:
            recette["export"]["sorties"] = sorties
    elif not isinstance(recette, dict):
        raise ErreurCompost("recette : un objet JSON au format de savoir/FORMAT.md, \"La recette\"")
    if not nom:
        # Deux recettes differentes n'ont jamais le meme nom par defaut : empreinte courte de la recette.
        empreinte = hashlib.sha1(json.dumps(recette, sort_keys=True, ensure_ascii=False).encode("utf-8")).hexdigest()
        nom = "-".join(str(recette.get(c, "")) for c in ("tonique", "mode", "style"))
        nom += f"-g{recette.get('graine', '')}-{empreinte[:6]}"
    nom = _nom_de_fichier(nom)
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
        return _composer(recette, None, "analyse")
    except ErreurCompost as e:
        # Les champs de la recette ecrite ici, traduits dans les termes de la demande.
        texte = re.sub(r"sections\[0\]\.progression\[(\d+)\]", lambda m: f"accord {int(m.group(1)) + 1} de la suite",
                       str(e)).replace('section "A" (sections[0]) : ', "")
        raise ErreurCompost(texte) from None


def catalogue_progressions(mode: str, style: str, accords: int = 4, sons: int = 3, k: int = 50,
                           progression: list[str] | None = None, emprunts: list[str] | None = None,
                           boucle: bool = True, depart_tonique: bool = True, graine: int = 0,
                           tonique: str = "do", famille: str = "") -> str:
    """Les k progressions les plus probables du style pour un cycle de `accords` cases (ou le cycle `progression`, "?"
    pour une case libre), de la plus probable a la moins, avec leur part du style, leur contenu d'information et, en fin
    de ligne, les deux styles ou chacune est la plus courante avec leur score (1 = aussi courante qu'en moyenne), puis
    entre crochets ses familles de fonctions (cadence andalouse, axe, plagale...) ; le nombre de progressions
    permises, la masse couverte, et un tirage dans la queue avec la graine. `famille` (par exemple "andalouse") :
    seulement les lignes de cette famille, numerotees comme dans la liste entiere. N'ecrit rien."""
    if isinstance(k, bool) or not isinstance(k, int) or not 1 <= k <= 500:
        raise ErreurCompost("k : un entier de 1 a 500 (la liste du plugin ; la ligne de commande va jusqu'a 10 000)")
    section: dict = {"nom": "A"}
    if progression:
        cycle = _chiffrages(progression)
        section.update({"mesures": len(cycle), "progression": cycle})
    else:
        if isinstance(accords, bool) or not isinstance(accords, int) or not 1 <= accords <= 256:
            raise ErreurCompost("accords : un entier de 1 a 256 (longueur du cycle)")
        section.update({"mesures": accords, "progression": "auto", "accords": accords})
    if emprunts:
        section["emprunts"] = _chiffrages(emprunts)
    recette = {"recette": 1, "titre": "Catalogue", "tonique": tonique or "do", "mode": mode, "style": style,
               "tempo": 120, "graine": graine,
               "harmonie": {"sons": sons, "boucle": boucle, "depart_tonique": depart_tonique},
               "sections": [section]}
    with tempfile.TemporaryDirectory(prefix="compost-") as provisoire:
        ici = Path(provisoire)
        (ici / "catalogue.json").write_text(json.dumps(recette, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        try:
            return _lancer(["catalogue", "catalogue.json", "--k", str(k)]
                           + (["--famille", famille.strip()] if famille and famille.strip() else []), ici)
        except ErreurCompost as e:
            texte = str(e)
            for debut in ("catalogue.json : ", 'section "A" (sections[0]) : '):
                if texte.startswith(debut):
                    texte = texte[len(debut):]
            texte = re.sub(r"(?:sections\[0\]\.progression|cases)\[(\d+)\]",
                           lambda m: f"case {int(m.group(1)) + 1} de la progression", texte)
            raise ErreurCompost(texte) from None


_STYLE = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*$")


def _etiquettes(etiquettes) -> list[str]:
    if etiquettes is None:
        return []
    if isinstance(etiquettes, str) or not all(isinstance(e, str) for e in etiquettes):
        raise ErreurCompost("etiquettes : une liste de profils de style (style-jazz, rock-pop-folk...)")
    propres = list(dict.fromkeys(e.strip() for e in etiquettes if e.strip()))  # sans doublon : parts egales
    for e in propres:
        if not _STYLE.match(e) or len(e) > 60:
            raise ErreurCompost(f"etiquette \"{e}\" : minuscules, chiffres et tirets seulement")
    return propres


def navigateur_progressions(mode: str, etiquettes: list[str] | None = None, accords: int = 4, sons: int = 3,
                            k: int = 50, progression: list[str] | None = None,
                            emprunts: list[str] | None = None, boucle: bool = True, depart_tonique: bool = True,
                            graine: int = 0, rang: float | None = None, identifiant: str = "") -> str:
    """Le navigateur de progressions unifie : la liste du catalogue pour les etiquettes de style allumees (aucune :
    tous les styles a parts egales), de la plus commune a la plus rare, chaque ligne avec son segment dans la masse du
    style, son identifiant stable ("p1:I V vi IV"), ses etiquettes de style et ses familles. `rang` (0 a 1) : la
    progression a cette position et un tirage pres d'elle (le bouton de). `identifiant` : son rang et sa position.
    N'ecrit rien."""
    if isinstance(k, bool) or not isinstance(k, int) or not 1 <= k <= 500:
        raise ErreurCompost("k : un entier de 1 a 500 (la liste du plugin ; la ligne de commande va jusqu'a 10 000)")
    if rang is not None and (isinstance(rang, bool) or not isinstance(rang, (int, float)) or not 0 <= rang <= 1):
        raise ErreurCompost("rang : un nombre de 0 (la plus commune) a 1 (la plus rare)")
    if not isinstance(identifiant, str) or len(identifiant) > 400 or "\n" in identifiant:
        raise ErreurCompost("identifiant : un texte d'une ligne (\"p1:I V vi IV\")")
    styles = _etiquettes(etiquettes)
    section: dict = {"nom": "A"}
    if progression:
        cycle = _chiffrages(progression)
        section.update({"mesures": len(cycle), "progression": cycle})
    else:
        if isinstance(accords, bool) or not isinstance(accords, int) or not 1 <= accords <= 256:
            raise ErreurCompost("accords : un entier de 1 a 256 (longueur du cycle)")
        section.update({"mesures": accords, "progression": "auto", "accords": accords})
    if emprunts:
        section["emprunts"] = _chiffrages(emprunts)
    recette = {"recette": 1, "titre": "Navigateur", "tonique": "do", "mode": mode, "style": "rock-pop-folk",
               "tempo": 120, "graine": graine,
               "harmonie": {"sons": sons, "boucle": boucle, "depart_tonique": depart_tonique},
               "sections": [section]}
    arguments = ["navigateur", "navigateur.json", "--k", str(k), "--etiquettes", ",".join(styles) or "tous"]
    if rang is not None:
        arguments += ["--rang", repr(float(rang))]
    if identifiant.strip():
        # ASCII seulement sur la ligne de commande (Windows ne la passe pas en UTF-8) : les alias du systeme.
        ident = identifiant.strip().replace("ø", "/o").replace("°", "o")
        if not ident.isascii() or ident.startswith("-"):
            raise ErreurCompost(f"identifiant \"{identifiant}\" : attendu \"p1:\" puis des chiffrages (\"p1:I V vi IV\")")
        arguments += ["--id", ident]
    with tempfile.TemporaryDirectory(prefix="compost-") as provisoire:
        ici = Path(provisoire)
        (ici / "navigateur.json").write_text(json.dumps(recette, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        try:
            return _lancer(arguments, ici)
        except ErreurCompost as e:
            texte = str(e)
            for debut in ("navigateur.json : ", 'section "A" (sections[0]) : '):
                if texte.startswith(debut):
                    texte = texte[len(debut):]
            texte = re.sub(r"(?:sections\[0\]\.progression|cases)\[(\d+)\]",
                           lambda m: f"case {int(m.group(1)) + 1} de la progression", texte)
            raise ErreurCompost(texte) from None


def formes_du_morceau(etiquettes: list[str] | None = None) -> str:
    """Les formes du morceau (intro, couplet, refrain, pont...), de la plus courante a la plus rare d'apres les
    sources lues ; avec des etiquettes de style, d'abord les formes de ces styles. Chaque forme : numero, parties,
    emplacements (deux parties de meme nom partagent leur progression), styles, niveau et source."""
    return _lancer(["formes", *_etiquettes(etiquettes)])


def expliquer_regle(identifiant: str = "") -> str:
    """Notice d'une regle de la base : identifiant, titre, niveau (P, C, I), source, licence, test, fichier.
    Identifiant vide : la liste des identifiants. Identifiant inconnu : les identifiants voisins."""
    identifiant = identifiant.strip()
    if not identifiant:
        return _lancer(["regles"])
    if not _IDENTIFIANT.match(identifiant) or len(identifiant) > 80:
        raise ErreurCompost(f"identifiant \"{identifiant}\" : minuscules, chiffres et tirets seulement")
    return _lancer(["regle", identifiant])


_ROLES = {"accords": "Accords", "basse": "Basse", "melodie": "Melodie"}


def _critique_brute(recette: dict) -> dict:
    """`compost critique` sur la recette, ecrite dans un dossier provisoire. Rend le JSON de la ligne de commande."""
    with tempfile.TemporaryDirectory(prefix="compost-") as provisoire:
        ici = Path(provisoire)
        (ici / "critique.json").write_text(json.dumps(recette, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        try:
            sortie = _lancer(["critique", "critique.json"], ici)
        except ErreurCompost as e:
            texte = str(e)
            raise ErreurCompost(texte[len("critique.json : "):] if texte.startswith("critique.json : ") else texte) from None
    try:
        return json.loads(sortie)
    except json.JSONDecodeError:
        raise ErreurCompost("la ligne de commande n'a pas rendu de JSON lisible (compost critique)") from None


def _appliquer(recette: dict, changements: dict) -> dict:
    """Copie de la recette avec les champs poses (chemin pointe -> valeur ; None : le champ est retire)."""
    nouvelle = json.loads(json.dumps(recette))
    for chemin, valeur in changements.items():
        cles = chemin.split(".")
        noeud = nouvelle
        for c in cles[:-1]:
            if not isinstance(noeud.get(c), dict):
                noeud[c] = {}
            noeud = noeud[c]
        if valeur is None:
            noeud.pop(cles[-1], None)
        else:
            noeud[cles[-1]] = valeur
    return nouvelle


def _bilan(b: dict) -> str:
    return f"{b['erreurs']} erreur(s), {b['avertissements']} avertissement(s)"


def critiquer_composition(recette: dict | None = None, chemin: str | None = None, appliquer: bool = False,
                          reparation: str | None = None, dossier: str | None = None, nom: str | None = None) -> str:
    """Critique une composition entiere (regle mcp-critiquer) : la recette (objet, ou fichier .json par `chemin`) est
    composee puis critiquee role par role (critique-piece) ; chaque remarque dit sa case, son accord, sa regle, son
    niveau de savoir (P prouve, C convention, I imaginaire perso) et sa source. Puis les reparations (critique-reparation),
    chacune avec le compte avant et apres et les champs de la recette qu'elle change ; la conseillee est marquee.
    `appliquer` : la reparation conseillee (ou `reparation`, son identifiant) est posee dans une NOUVELLE recette, composee
    et rangee comme generer_progression (nom par defaut : celui de la recette suivi de -reparee) ; la recette donnee n'est
    jamais modifiee."""
    if (recette is None) == (not chemin):
        raise ErreurCompost("donner soit une recette (objet JSON), soit le chemin d'un fichier .json, pas les deux")
    if chemin:
        fichier = Path(chemin).expanduser()
        if not fichier.is_file():
            raise ErreurCompost(f"{chemin} : fichier introuvable")
        try:
            recette = json.loads(fichier.read_text(encoding="utf-8"))
        except (OSError, UnicodeDecodeError, json.JSONDecodeError) as e:
            raise ErreurCompost(f"{chemin} : recette illisible ({e})") from None
    if not isinstance(recette, dict):
        raise ErreurCompost("recette : un objet JSON au format de savoir/FORMAT.md, \"La recette\"")
    d = _critique_brute(recette)
    lignes = [f"Critique de la piece ({' '.join(d['accords'][:16])}{' ...' if len(d['accords']) > 16 else ''}) : "
              f"{_bilan(d['bilan'])}, moteur {d['moteur']}."]
    if not d["remarques"]:
        lignes.append("Aucune remarque : la conduite des voix, la basse et la melodie respectent les regles actives.")
    for role in ("accords", "basse", "melodie"):
        r = [x for x in d["remarques"] if x["role"] == role]
        if not r:
            continue
        lignes.append(f"\n{_ROLES[role]} ({len(r)}) :")
        for x in r:
            lieu = f"case {x['case']} ({x['accord']})"
            if x.get("voix"):
                lieu += f", voix {x['voix']}"
            lignes.append(f"  - {lieu} : {x['gravite']} {x['regle']} [{x['lettre'] or '?'} {x['niveau']}] : {x['texte']}")
            if x.get("source"):
                lignes.append(f"      source : {x['source']}")
    lignes.append("\nReparations (de la plus douce a la plus forte, chacune mesuree en refaisant la piece) :")
    conseillee = None
    for x in d["reparations"]:
        marque = " <- conseillee" if x["conseillee"] else ""
        if x["conseillee"]:
            conseillee = x
        champs = ", ".join(f"{k} = {json.dumps(v, ensure_ascii=False)}" for k, v in x["changements"].items())
        lignes.append(f"  - {x['id']}{marque} : {x['texte']} ; avant {_bilan(x['avant'])}, apres {_bilan(x['apres'])}"
                      + (f" ; recette : {champs}" if champs else ""))
    if not appliquer:
        return "\n".join(lignes) + "\n"
    choisie = conseillee if not reparation else next((x for x in d["reparations"] if x["id"] == reparation), None)
    if choisie is None:
        ids = ", ".join(x["id"] for x in d["reparations"])
        raise ErreurCompost(f"reparation \"{reparation}\" : pas proposee pour cette piece (proposees : {ids})")
    if not choisie["changements"]:
        lignes.append(f"\nRien d'ecrit : \"{choisie['id']}\" ne change aucun champ de la recette"
                      + (" (un geste dans le DAW)." if choisie["id"] != "laisser" else "."))
        return "\n".join(lignes) + "\n"
    nouvelle = _appliquer(recette, choisie["changements"])
    if not nom:
        base = Path(chemin).stem if chemin else "-".join(str(recette.get(c, "")) for c in ("tonique", "mode", "style"))
        nom = f"{base}-reparee"
    rendu = generer_progression(recette=nouvelle, dossier=dossier, nom=nom)
    apres = _critique_brute(nouvelle)
    lignes.append(f"\nReparation \"{choisie['id']}\" appliquee : nouvelle recette, {_bilan(apres['bilan'])} "
                  f"(annonce : {_bilan(choisie['apres'])}).")
    lignes.append(rendu.split("Fichiers ecrits", 1)[-1].join(["Fichiers ecrits", ""]) if "Fichiers ecrits" in rendu else rendu)
    return "\n".join(lignes) + "\n"
