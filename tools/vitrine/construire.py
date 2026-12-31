#!/usr/bin/env python3
"""Vitrine des plugins : un collage de leurs interfaces dans des feuilles d'herbier, pour telephone.

  python tools/vitrine/construire.py <sortie>      ecrit index.html, collage.webp et affiche.jpg (a envoyer)

Demandes de Fx (31/12/2026) : ses plugins seulement, a l'habillage vegetal ou terre ; pas de tableau, pas de mention du Droz, pas de
texte autour. Le collage va de la canopee au sol, dans l'ordre de vitrine.json.
Evolutif : la capture est celle que le Verdict a prise pour la derniere Release de chaque plugin (<dossier>.png). Un plugin
d'un des "auteurs" dont la version sortie porte l'un des "habillages" apparait tout seul, en haut s'il n'est pas dans la liste. Par plugin, vitrine.json
dit la part de la capture coupee en haut (en-tete, logo) et en bas, et la palette des feuilles posees au-dessus de lui.

captures/<dossier>-<version>.webp, facultatif, passe devant la Release tant qu'aucune version plus recente n'est sortie.

Feuilles : plugins/canopee/arbres/, herbier du Smithsonian, domaine public (sources dans plugins/canopee/NOTES.md).
Demande Pillow et numpy. GITHUB_TOKEN facultatif (limite d'appels plus haute).
"""
import argparse
import io
import json
import os
import re
import shutil
import urllib.request
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter, ImageOps

ICI = Path(__file__).resolve().parent
RACINE = ICI.parents[1]
DEPOT = "droz-lab/plugins"

LARGEUR, HAUTEUR = 1440, 2880  # un ecran de telephone (1 sur 2), quel que soit le nombre de plugins (demande de Fx)
CIME, JOINT, SOL = 130, 130, 150  # hauteur laissee aux feuilles : au-dessus, au moins entre deux plugins, en bas
FONDU = 45                        # bord de chaque capture fondu dans le fond
# Couleurs des feuilles (ombre, milieu, lumiere) et du fond derriere le plugin.
PALETTES = {
    "feuillage": {"feuille": ((12, 20, 12), (62, 98, 56), (176, 205, 146)), "fond": (11, 18, 12)},
    "litiere": {"feuille": ((22, 14, 8), (128, 84, 40), (226, 180, 112)), "fond": (17, 13, 9)},
}
# Bouquets : (arbre, taille, angle, miroir, lumiere, x, decalage en y). Places a la main, donc toujours les memes.
BOUQUET_CIME = [("chene", 540, 165, 0, .80, 110, -60), ("sequoia", 480, 200, 1, .62, 500, -110),
                ("tremble", 500, 170, 1, .72, 890, -110), ("chene", 560, -150, 1, .85, 1335, -60)]
BOUQUETS = {
    "feuillage": [("saule", 500, -96, 0, .75, 260, 0), ("sequoia", 330, 80, 1, .70, 1160, 15), ("tremble", 330, 90, 0, .62, 730, 0)],
    "litiere": [("chene", 500, 80, 0, .72, 210, -15), ("tremble", 480, -75, 1, .62, 640, -20),
                ("chene", 460, -60, 0, .66, 1240, -20), ("sequoia", 340, -100, 0, .50, 940, -10)],
}
BOUQUET_SOL = [("sequoia", 430, 75, 0, .50, 430, 70), ("chene", 500, 95, 0, .70, 120, 40), ("tremble", 480, -70, 1, .62, 1320, 40),
               ("chene", 470, -85, 1, .66, 860, 65)]

COTE = ("saule", .55)  # branche de part et d'autre de chaque interface : arbre, lumiere


def lire(url):
    entetes = {"User-Agent": "vitrine"}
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


def plugins_montres(reglages):
    """[(dossier, image)] de haut en bas."""
    posees = {}
    for f in (ICI / "captures").glob("*.webp"):
        d, v = f.stem.rsplit("-", 1)
        if d not in posees or numero(v) > numero(posees[d][0]):
            posees[d] = (v, f)
    captures = dernieres_captures()
    montres = []
    for meta in sorted([*RACINE.glob("plugins/*/plugin.json"), *RACINE.glob("plugins/*/*/plugin.json")]):
        d = meta.parent.name
        p = json.loads(meta.read_text(encoding="utf-8"))
        if p["auteur"].lower() not in [x.lower() for x in reglages["auteurs"]]:
            continue
        if d not in captures and d not in posees:
            print(d, ": aucune Release avec sa capture, absent de la vitrine")
            continue
        version, source = captures.get(d, ("0", None))
        if d in posees and numero(posees[d][0]) >= numero(version):
            version, source = posees[d]
        else:
            # L'habillage de la version sortie, celle de la capture : main peut etre en avance sur elle.
            p = json.loads(lire(f"https://raw.githubusercontent.com/{DEPOT}/{d}-v{version}/{meta.relative_to(RACINE).as_posix()}"))
            source = io.BytesIO(lire(source)) if p.get("habillage") in reglages["habillages"] else None
        if p.get("habillage") not in reglages["habillages"]:
            print(d, version, ": pas encore l'habillage, absent de la vitrine")
            continue
        montres.append((d, Image.open(source).convert("RGB")))
        print(d, version)
    ordre = list(reglages["plugins"])
    return sorted(montres, key=lambda m: ordre.index(m[0]) if m[0] in ordre else -1)


def feuille(arbre, taille, angle, miroir, lumiere, palette):
    im = Image.open(RACINE / f"plugins/canopee/arbres/{arbre}.png").convert("RGBA")
    im = im.crop(im.getchannel("A").getbbox())
    alpha = im.getchannel("A")
    ombre, milieu, clair = (tuple(int(v * lumiere) for v in c) for c in PALETTES[palette]["feuille"])
    im = ImageOps.colorize(ImageOps.autocontrast(im.convert("L"), mask=alpha), ombre, clair, mid=milieu).convert("RGBA")
    im.putalpha(alpha)
    if miroir:
        im = ImageOps.mirror(im)
    im = im.resize((round(im.width * taille / im.height), taille), Image.LANCZOS)
    return im.rotate(angle, Image.BICUBIC, expand=True)


def poser(image, bouquet, palette, y):
    for arbre, taille, angle, miroir, lumiere, x, dy in bouquet:
        f = feuille(arbre, taille, angle, miroir, lumiere, palette)
        coin = (int(x - f.width / 2), int(y + dy - f.height / 2))
        ombre = Image.new("L", image.size, 0)
        ombre.paste(f.getchannel("A").point(lambda v: v * 7 // 10), (coin[0] + 8, coin[1] + 16))
        image.paste((0, 0, 0), (0, 0), ombre.filter(ImageFilter.GaussianBlur(14)))
        image.paste(f, coin, f)


def rangees(images, dispo):
    """[[numeros]] de haut en bas et leur echelle : les plus grandes interfaces qui tiennent dans la hauteur disponible.
    Une par rangee tant qu'elles restent assez larges ; au-dela, certaines vont par deux."""
    n = len(images)
    choix = [(0, [])]
    finis = []
    while choix:
        pris, lot = choix.pop()
        if pris == n:
            place = dispo - JOINT * (len(lot) - 1)
            largeurs = [[(1 / (images[k].height / images[k].width)) for k in r] for r in lot]
            total = sum(LARGEUR / sum(r) for r in largeurs)
            echelle = min(.9, place / total)  # toujours une marge sur les cotes : un ecran etroit la rogne
            finis.append((min(LARGEUR * echelle * min(r) / sum(r) for r in largeurs), -len(finis), lot, echelle))
            continue
        for k in (1, 2):
            if pris + k <= n:
                choix.append((pris + k, lot + [list(range(pris, pris + k))]))
    _, _, lot, echelle = max(finis)
    return lot, echelle


def fondu(taille, cote):
    """Masque : les bords d'une capture se perdent dans le fond."""
    h, v = (np.clip(np.minimum(np.arange(n), np.arange(n)[::-1]) / f, 0, 1) for n, f in zip(taille, (cote, FONDU)))
    return Image.fromarray((v[:, None] * h[None] * 255).astype("uint8"))


def collage(montres, reglages):
    images, palettes, cotes = [], [], []
    for d, im in montres:
        r = reglages["plugins"].get(d, {})
        images.append(im.crop((0, int(im.height * r.get("haut", .06)), im.width, int(im.height * (1 - r.get("bas", .04))))))
        palettes.append(r.get("palette", "feuillage"))
        cotes.append(r.get("cote", 12))
    lot, echelle = rangees(images, HAUTEUR - CIME - SOL)
    hauteurs = [LARGEUR * echelle / sum(images[k].width / images[k].height for k in r) for r in lot]
    joint = (HAUTEUR - CIME - SOL - sum(hauteurs)) / max(1, len(lot) - 1)  # peu de plugins : la place en trop va aux feuilles
    y = CIME if len(lot) > 1 else (HAUTEUR - hauteurs[0]) / 2
    tranches = []
    for r, h in zip(lot, hauteurs):
        tranches.append((r, y, h, palettes[r[0]]))
        y += h + joint

    reperes = [(ty + h * p, PALETTES[pal]["fond"]) for _, ty, h, pal in tranches for p in (0, .85)]
    reperes.append((HAUTEUR, tuple(int(v * 1.7) for v in PALETTES[tranches[-1][3]]["fond"])))
    lignes = np.stack([np.interp(np.arange(HAUTEUR), [r[0] for r in reperes], [r[1][k] for r in reperes]) for k in range(3)], 1)
    image = Image.fromarray(np.repeat(lignes[:, None], LARGEUR, 1).astype("uint8"))

    marge = LARGEUR * (1 - echelle) / 2
    for r, ty, h, palette in tranches:
        if marge > 60:  # de part et d'autre des interfaces, une branche qui monte
            arbre, lumiere = COTE
            x = marge - feuille(arbre, int(h), 0, 0, lumiere, palette).width / 2  # touche l'interface, deborde de l'image
            poser(image, [(arbre, int(h), 0, 0, lumiere, x, 0), (arbre, int(h), 0, 1, lumiere, LARGEUR - x, 0)], palette, ty + h / 2)
        x = marge
        for k in r:
            l = h * images[k].width / images[k].height
            im = images[k].resize((round(l), round(h)), Image.LANCZOS)
            image.paste(im, (round(x), round(ty)), fondu(im.size, cotes[k]))
            x += l
    poser(image, BOUQUET_CIME, tranches[0][3], CIME / 2)
    for i, (_, ty, _, palette) in enumerate(tranches[1:]):
        bouquet = BOUQUETS[palette]
        if i % 2 and tranches[i][3] == palette:  # la meme palette de suite : un bouquet sur deux en miroir
            bouquet = [(a, t, -angle, 1 - m, l, LARGEUR - x, dy) for a, t, angle, m, l, x, dy in bouquet]
        part = min(1, .3 + joint / 300)  # moins de place : des feuilles plus petites, pour ne pas couvrir les reglages
        poser(image, [(a, int(t * part), *reste) for a, t, *reste in bouquet], palette, ty - joint / 2)
    poser(image, BOUQUET_SOL, tranches[-1][3], HAUTEUR - SOL / 2)
    return image


def main():
    a = argparse.ArgumentParser()
    a.add_argument("sortie", type=Path)
    sortie = a.parse_args().sortie
    reglages = json.loads((ICI / "vitrine.json").read_text(encoding="utf-8"))
    montres = plugins_montres(reglages)
    if not montres:
        raise SystemExit("aucun plugin a montrer")
    image = collage(montres, reglages)
    sortie.mkdir(parents=True, exist_ok=True)
    image.save(sortie / "collage.webp", quality=86, method=6)
    image.save(sortie / "affiche.jpg", quality=90)
    shutil.copy(ICI / "page.html", sortie / "index.html")
    print(len(montres), "plugins,", image.size, round((sortie / "collage.webp").stat().st_size / 1e6, 1), "Mo")


main()
