#!/usr/bin/env python3
"""Vitrine du Droz Lab : une page pour telephone avec l'interface de chaque plugin publie.

  python tools/vitrine/construire.py <sortie>

Lit les Releases du depot : la capture est celle que le Verdict a prise pour la derniere version de chaque plugin
(<dossier>.png). Un nouveau plugin apparait donc tout seul, a la suite de ceux de son auteur, avec la description
de son plugin.json. Ordre, noms accentues et phrases courtes : vitrine.json.
captures/<dossier>-<version>.webp, facultatif, passe devant la Release :
  - meme version que la derniere publiee : remplace sa capture (ex. un plugin capture derriere son tutoriel) ;
  - version plus recente : montree avec la mention "bientot" ;
  - version depassee : ignoree. Rien a nettoyer pour que la page reste juste.
Demande Pillow. GITHUB_TOKEN facultatif (limite d'appels plus haute).
"""
import argparse
import datetime
import html
import io
import json
import os
import re
import shutil
import urllib.request
from pathlib import Path

from PIL import Image

ICI = Path(__file__).resolve().parent
RACINE = ICI.parents[1]
DEPOT = "droz-lab/plugins"
MOIS = "janvier février mars avril mai juin juillet août septembre octobre novembre décembre".split()


def lire(url):
    entetes = {"User-Agent": "droz-vitrine"}
    if os.environ.get("GITHUB_TOKEN") and url.startswith("https://api.github.com/"):
        entetes["Authorization"] = "Bearer " + os.environ["GITHUB_TOKEN"]
    with urllib.request.urlopen(urllib.request.Request(url, headers=entetes), timeout=60) as r:
        return r.read()


def numero(version):
    return tuple(int(n) for n in re.findall(r"\d+", version))


def dernieres_captures():
    """dossier -> (version, adresse de la capture) de la version la plus haute publiee."""
    trouvees = {}
    page = 1
    while True:
        lot = json.loads(lire(f"https://api.github.com/repos/{DEPOT}/releases?per_page=100&page={page}"))
        for r in lot:
            m = re.fullmatch(r"(.+)-v(\d+\.\d+\.\d+)", r["tag_name"])
            if not m or r["draft"]:
                continue
            dossier, version = m.groups()
            image = next((a["browser_download_url"] for a in r["assets"] if a["name"] == dossier + ".png"), None)
            if image and (dossier not in trouvees or numero(version) > numero(trouvees[dossier][0])):
                trouvees[dossier] = (version, image)
        if len(lot) < 100:
            return trouvees
        page += 1


def rangees(tuiles):
    """Mosaique : 1 grande, 2 moyennes, puis des rangees de 4 (de 3 pour le reste), sans trou."""
    sortie, reste = [tuiles[:1], tuiles[1:3]], tuiles[3:]
    while reste:
        n = 3 if len(reste) % 4 else 4
        sortie.append(reste[:n])
        reste = reste[n:]
    return [r for r in sortie if r]


def main():
    a = argparse.ArgumentParser()
    a.add_argument("sortie", type=Path)
    o = a.parse_args()
    reglages = json.loads((ICI / "vitrine.json").read_text(encoding="utf-8"))
    posees = {}
    for f in (ICI / "captures").glob("*.webp"):
        d, v = f.stem.rsplit("-", 1)
        if d not in posees or numero(v) > numero(posees[d][0]):
            posees[d] = (v, f)
    images = o.sortie / "img"
    shutil.rmtree(images, ignore_errors=True)
    images.mkdir(parents=True)

    captures = dernieres_captures()
    fiches = []
    for meta in [*RACINE.glob("plugins/*/plugin.json"), *RACINE.glob("plugins/*/*/plugin.json")]:
        d = meta.parent.name
        if d.startswith("_"):
            continue
        if d not in captures:
            print(d, ": aucune Release avec sa capture, absent de la vitrine")
            continue
        p = json.loads(meta.read_text(encoding="utf-8"))
        version, adresse = captures[d]
        posee, source = posees.get(d, (version, None))
        bientot = numero(posee) > numero(version)
        if numero(posee) < numero(version):
            source = None
        elif bientot:
            version = posee
        im = Image.open(source if source else io.BytesIO(lire(adresse))).convert("RGB")
        for suffixe, largeur in (("", 1800), ("-p", 760)):
            petite = im.copy()
            petite.thumbnail((largeur, largeur), Image.LANCZOS)
            petite.save(images / f"{d}{suffixe}.webp", quality=82, method=6)
        r = reglages["plugins"].get(d, {})
        auteur = next((x for x in reglages["auteurs"] if x.lower() == p["auteur"].lower()), p["auteur"])
        fiches.append({
            "d": d, "auteur": auteur, "version": version, "bientot": bientot, "w": im.width, "h": im.height,
            "nom": r.get("nom") or re.sub(r"^Droz ", "", p["nom"]),
            "phrase": r.get("phrase") or re.split(r"(?<=[.])\s", p["description"])[0],
        })
        print(d, version, "(bientot)" if bientot else "")

    ordre = list(reglages["plugins"])
    fiches.sort(key=lambda f: ordre.index(f["d"]) if f["d"] in ordre else len(ordre))
    e = html.escape

    une = [f for d in reglages["une"] for f in fiches if f["d"] == d]
    mosaique = ""
    for rangee in rangees(une + [f for f in fiches if f not in une]):
        mosaique += '<div class="rang">' + "".join(
            f'<a href="#{f["d"]}" style="--r:{f["w"] / f["h"]:.4f}"><img src="img/{f["d"]}-p.webp" alt="{e(f["nom"])}"></a>'
            for f in rangee) + "</div>\n"

    auteurs = reglages["auteurs"] + sorted({f["auteur"] for f in fiches} - set(reglages["auteurs"]))
    sections = ""
    for i, auteur in enumerate(auteurs):
        siens = [f for f in fiches if f["auteur"] == auteur]
        if not siens:
            continue
        sections += f'<section><h2 class="b{i % 3}"><span>{e(auteur)}</span></h2><div class="liste">\n'
        for f in siens:
            etat = f'{e(f["version"])}, bientôt' if f["bientot"] else e(f["version"])
            sections += (
                f'<figure id="{f["d"]}"><button aria-label="Agrandir {e(f["nom"])}"><img loading="lazy" src="img/{f["d"]}.webp" '
                f'width="{f["w"]}" height="{f["h"]}" alt="Interface de {e(f["nom"])}"></button>'
                f'<figcaption><h3>{e(f["nom"])}</h3><small>{etat}</small><p>{e(f["phrase"])}</p></figcaption></figure>\n')
        sections += "</div></section>\n"

    if not fiches:
        raise SystemExit("aucun plugin a montrer")
    j = datetime.date.today()
    noms = [x for x in auteurs if any(f["auteur"] == x for f in fiches)]
    page = (ICI / "page.html").read_text(encoding="utf-8")
    for cle, valeur in {
        "{{NOMBRE}}": str(len(fiches)), "{{MOSAIQUE}}": mosaique, "{{SECTIONS}}": sections,
        "{{AUTEURS}}": e(" et ".join(x for x in (", ".join(noms[:-1]), noms[-1]) if x)),
        "{{DATE}}": f"{'1er' if j.day == 1 else j.day} {MOIS[j.month - 1]} {j.year}",
    }.items():
        page = page.replace(cle, valeur)
    (o.sortie / "index.html").write_text(page, encoding="utf-8")
    fond = Image.open(RACINE / "apps/centre/fond.jpg").convert("RGB")
    fond.thumbnail((1800, 1800), Image.LANCZOS)
    fond.save(images / "fond.webp", quality=82, method=6)
    shutil.copy(RACINE / "libs/droz_ui/images/droz-logo.png", images / "logo.png")
    print(len(fiches), "plugins,", round(sum(f.stat().st_size for f in images.iterdir()) / 1e6, 1), "Mo")


main()
