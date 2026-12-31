#!/usr/bin/env python3
"""Banc d'essai dans le navigateur : compile Compost et Humus d'une branche et range le resultat dans la page.

    python3 tools/banc/construire.py                     la branche ouverte ici, telle quelle (meme pas encore committee)
    python3 tools/banc/construire.py --ref origin/fx/x   une autre branche, sans toucher a celle-ci
    python3 tools/banc/construire.py --servir            puis ouvre la page sur http://localhost:8123

Sortie : build/banc/page/, prete a publier. Emscripten s'installe tout seul dans build/banc/emsdk la premiere fois.
"""
import argparse
import http.server
import json
import os
import re
import shutil
import subprocess
import sys
from functools import partial
from pathlib import Path

ICI = Path(__file__).resolve().parent
DEPOT = ICI.parents[1]
EMSDK_VERSION = "7.0.5"


def lancer(*commande, **options):
    subprocess.run([str(c) for c in commande], check=True, **options)


def git(*arguments):
    return subprocess.run(["git", "-C", str(DEPOT), *arguments], check=True, capture_output=True, text=True).stdout.strip()


def emscripten(travail):
    """Le dossier d'Emscripten : celui de la machine s'il est la, sinon une copie dans build/."""
    if shutil.which("emcmake"):
        return dict(os.environ)
    emsdk = Path(os.environ.get("EMSDK") or travail / "emsdk")
    if not (emsdk / "emsdk.py").exists():
        lancer("git", "clone", "--depth", "1", "https://github.com/emscripten-core/emsdk.git", emsdk)
    if not (emsdk / "upstream/emscripten/emcmake.py").exists():
        lancer(sys.executable, emsdk / "emsdk.py", "install", EMSDK_VERSION)
        lancer(sys.executable, emsdk / "emsdk.py", "activate", EMSDK_VERSION)
    env = dict(os.environ, EMSDK=str(emsdk), EM_CONFIG=str(emsdk / ".emscripten"))
    env["PATH"] = os.pathsep.join([str(emsdk / "upstream/emscripten"), env["PATH"]])
    return env


def sources(ref, travail):
    """Le depot a compiler. Avec --ref : une copie a part, ou le banc de la branche ouverte ici remplace le sien."""
    if not ref:
        return DEPOT
    copie = travail / "sources"
    git("worktree", "prune")  # build/ efface a la main
    if (copie / ".git").exists():
        lancer("git", "-C", copie, "checkout", "-q", "--force", "--detach", git("rev-parse", ref))
    else:
        # Un reste sans .git ferait agir git sur le depot de la personne : on repart de zero (ce dossier est a nous).
        shutil.rmtree(copie, ignore_errors=True)
        git("worktree", "prune")
        lancer("git", "-C", DEPOT, "worktree", "add", "-q", "--detach", copie, ref)
    shutil.rmtree(copie / "tools/banc", ignore_errors=True)
    shutil.copytree(ICI, copie / "tools/banc", ignore=shutil.ignore_patterns("__pycache__"))
    return copie


def main():
    arg = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    arg.add_argument("--ref", help="branche ou commit a compiler (par defaut : les fichiers tels qu'ils sont ici)")
    arg.add_argument("--nom", help="ce que la page affiche dans le menu Version")
    arg.add_argument("--juce", help="copie de JUCE deja sur la machine")
    arg.add_argument("--versions", help="versions.json de la page deja en ligne, pour garder ses autres versions")
    arg.add_argument("--servir", action="store_true", help="ouvrir la page en local une fois compilee")
    a = arg.parse_args()
    if a.versions and not Path(a.versions).is_file():
        arg.error(f"{a.versions} introuvable : sans lui, la page en ligne perdrait ses autres versions")

    travail = DEPOT / "build/banc"
    travail.mkdir(parents=True, exist_ok=True)
    env = emscripten(travail)
    if a.ref and a.ref.startswith("origin/"):
        nom_distant = a.ref.removeprefix("origin/")
        git("fetch", "-q", "origin", f"+refs/heads/{nom_distant}:refs/remotes/{a.ref}")
    depot = sources(a.ref, travail)
    branche = (a.ref or git("rev-parse", "--abbrev-ref", "HEAD")).removeprefix("origin/")
    # Fichiers modifies ici et pas encore committes : une version a part, jamais confondue avec celle de la branche.
    modifie = not a.ref and bool(git("status", "--porcelain", "--", "plugins", "libs"))
    ident = re.sub(r"[^a-z0-9]+", "-", branche.lower()).strip("-") + ("-ici" if modifie else "")
    plugins = {p: json.loads((depot / f"plugins/{p}/plugin.json").read_text("utf-8"))["version"] for p in ("compost", "humus")}

    objets = travail / ("objets-ref" if a.ref else "objets")
    options = ["-DCMAKE_BUILD_TYPE=Release", f"-DPython3_EXECUTABLE={Path(sys.executable).as_posix()}"] + ([f"-DFETCHCONTENT_SOURCE_DIR_JUCE={Path(a.juce).resolve()}"] if a.juce else [])
    if shutil.which("ninja"):
        options += ["-G", "Ninja"]
    emcmake = shutil.which("emcmake", path=env["PATH"])
    lancer(emcmake, "cmake", "-S", depot / "tools/banc", "-B", objets, *options, env=env)
    lancer("cmake", "--build", objets, "--target", "banc", "-j", os.cpu_count() or 4, env=env)

    page = travail / "page"
    dossier = page / "versions" / ident
    dossier.mkdir(parents=True, exist_ok=True)
    for f in ("index.html", "ouvrier.js"):
        shutil.copyfile(ICI / "page" / f, page / f)
    for f in ("banc.js", "banc.wasm"):
        shutil.copyfile(objets / f, dossier / f)

    liste = page / "versions.json"
    source = Path(a.versions) if a.versions else liste
    versions = json.loads(source.read_text("utf-8")) if source.exists() else []
    chiffres = f"Compost {plugins['compost']}, Humus {plugins['humus']}"
    nom = a.nom or (f"Dernière : {chiffres}" if ident == "main" else f"En cours : {chiffres} ({branche})")
    commit = git("rev-parse", "--short", a.ref or "HEAD") + (" et des modifications" if modifie else "")
    if modifie:
        nom += ", pas encore committee"
    # Une branche venue du depot commun sort du menu quand elle y est supprimee (fusionnee le plus souvent).
    parties = []
    try:
        vivantes = {l.split("refs/heads/")[1] for l in git("ls-remote", "--heads", "origin").splitlines()}
        parties = [v["id"] for v in versions if v["id"] != ident and v.get("distante") and v["branche"] not in vivantes]
    except subprocess.CalledProcessError:
        print("Depot commun injoignable : le menu garde toutes ses versions")
    versions = [v for v in versions if v["id"] != ident and v["id"] not in parties]
    versions.append({"id": ident, "branche": branche, "distante": bool(a.ref and a.ref.startswith("origin/")), "nom": nom, "commit": commit, "plugins": plugins, "taille": (dossier / "banc.wasm").stat().st_size})
    versions.sort(key=lambda v: (v["id"] != "main", v["nom"]))
    liste.write_text(json.dumps(versions, ensure_ascii=False, indent=1) + "\n", "utf-8")
    print(f"\n{nom} : prete dans {page}")
    print(f"A publier : index.html, ouvrier.js, versions.json, versions/{ident}/banc.js, versions/{ident}/banc.wasm")
    if parties:
        print("A retirer de la page : " + ", ".join(f"versions/{i}/banc.js, versions/{i}/banc.wasm" for i in parties))

    if a.servir:
        print("http://localhost:8123 (Ctrl+C pour arreter)")
        http.server.ThreadingHTTPServer(("localhost", 8123), partial(http.server.SimpleHTTPRequestHandler, directory=page)).serve_forever()


if __name__ == "__main__":
    main()
