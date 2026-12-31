#!/usr/bin/env python3
"""Refait les cartes des plugins de Fx dans le Droz Software Center : plugins/<dossier>/carte.jpg, 1200 x 480.

  python apps/centre/cartes/fabrique.py [--roseau <scan NMNH-04360454.jpg>] [--compost <dossier images de Compost>]

Python 3.9+, Pillow et numpy. Rien n'est dessine ni genere : ce sont les planches deja dans les plugins (sources dans leurs
NOTES.md), teintes comme dans le plugin. Le milieu (864 x 480) doit se suffire : une carte etroite coupe les bords.
Le bas se fond dans une couleur unie : l'appli la lit sur la derniere ligne de l'image et en peint le reste de la carte.
"""
from __future__ import annotations

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

RACINE = Path(__file__).resolve().parents[3]
L, H = 1200, 480


def rvb(c: int) -> np.ndarray:
    return np.array([(c >> 16) & 255, (c >> 8) & 255, c & 255], float)


# Memes teintes que plugins/humus/src/Plante.cpp et plugins/canopee/src/Arbre.cpp.
SOMBRE, VIVE, CLAIRE, TERRE, BOIS = rvb(0x1E2A1E), rvb(0x688E52), rvb(0xDAE2B4), rvb(0x967854), rvb(0xB58C58)
VERT = rvb(0x0C110D)  # fond de l'habillage vegetal
BRUN = rvb(0x0F0C09)  # fond de l'habillage terre
# colours::role (libs/droz_ui), dans l'ordre des rangees de Compost : FX, Melodie, Contrechant, Arpege, Accords, Nappe, Basse, Batterie.
VOIX = [rvb(c) for c in (0xABB2B8, 0xE8C547, 0xD9B796, 0x45C9AD, 0x4FB8E8, 0x9CCF63, 0xB48CF2, 0xF27BA3)]


def feuille(clarte: np.ndarray, e: float) -> np.ndarray:
    """Une feuille plus ou moins eclairee (`e` de 0 a 1), comme Humus et Canopee la peignent quand elle sonne."""
    l = clarte[..., None]
    return np.clip((SOMBRE + (VIVE - SOMBRE) * e) * (0.45 + 0.95 * l) + (CLAIRE - VIVE) * max(0.0, e - 0.45) * 1.5 * l, 0, 255)


def poser(toile: np.ndarray, couleur: np.ndarray, alpha: np.ndarray, x: int, y: int) -> None:
    h, l = alpha.shape
    x0, y0, x1, y1 = max(0, x), max(0, y), min(L, x + l), min(H, y + h)
    if x0 >= x1 or y0 >= y1:
        return
    zone = np.s_[y0 - y:y1 - y, x0 - x:x1 - x]
    a = alpha[zone][..., None]
    c = couleur[zone] if couleur.ndim == 3 else couleur
    toile[y0:y1, x0:x1] = toile[y0:y1, x0:x1] * (1 - a) + c * a


def gris(chemin: Path, hauteur: int, tourner: int = 0) -> tuple[np.ndarray, np.ndarray]:
    im = Image.open(chemin).convert("LA")
    if tourner:
        im = im.rotate(tourner, expand=True)
    im = im.resize((round(im.width * hauteur / im.height), hauteur), Image.LANCZOS)
    a = np.array(im, float) / 255
    return a[..., 0], a[..., 1]


def finir(toile: np.ndarray, fond: np.ndarray, dossier: str, debut: float, fichier: str = "carte.jpg") -> None:
    """Fond le bas dans la couleur du plugin, puis ecrit la carte."""
    t = np.clip((np.arange(H) / (H - 1) - debut) / (0.97 - debut), 0, 1)
    t = (t * t * (3 - 2 * t))[:, None, None]
    toile = toile * (1 - t) + fond * t
    sortie = RACINE / "plugins" / dossier / fichier
    Image.fromarray(np.clip(toile + 0.5, 0, 255).astype("uint8")).save(sortie, quality=88, optimize=True, subsampling=0)
    print(sortie.relative_to(RACINE), sortie.stat().st_size // 1024, "Ko")


def humus() -> None:
    """Les huit plantes de Humus, une par voix, cote a cote comme un sous-bois."""
    toile = np.tile(VERT, (H, L, 1))
    noms = ["prele", "trefle", "sceau", "polypode", "capillaire", "vesce", "rhinanthe", "pissenlit"]
    ordre = [("pissenlit", 60, .55), ("rhinanthe", 1140, .55), ("vesce", 210, .6), ("trefle", 990, .6),
             ("prele", 345, .72), ("capillaire", 855, .72), ("sceau", 730, .9), ("polypode", 485, .9)]
    assert len(noms) == len(ordre)
    for nom, cx, e in ordre:
        im = Image.open(RACINE / f"plugins/humus/plantes/{nom}.png").convert("RGB")
        a = np.array(im, float)
        partie = a[..., 1]
        garde = (partie < 240) | (partie == 240)  # sans le collet, les racines ni la graine : ils sont sous le bord
        alpha = Image.fromarray((a[..., 2] * garde).astype("uint8"))
        clarte = Image.fromarray(a[..., 0].astype("uint8"))
        k = 0.52
        taille = (round(640 * k), round(1536 * k))
        al = np.array(alpha.resize(taille, Image.LANCZOS), float) / 255
        cl = np.array(clarte.resize(taille, Image.LANCZOS), float) / 255
        haut = int(np.argmax(al.max(1) > 0.3))
        poser(toile, feuille(cl, e), al, cx - taille[0] // 2, 26 - haut)
    finir(toile, VERT, "humus", 0.62)


def canopee() -> None:
    """Les quatre arbres de Canopee, dans l'ordre du signal."""
    toile = np.tile(VERT, (H, L, 1))
    for nom, cx, e in (("chene", 195, .7), ("sequoia", 1005, .7), ("tremble", 455, .85), ("saule", 735, .85)):
        cl, al = gris(RACINE / f"plugins/canopee/arbres/{nom}.png", 470)
        haut = int(np.argmax(al.max(1) > 0.3))
        poser(toile, feuille(cl, e), al, cx - al.shape[1] // 2, 24 - haut)
    finir(toile, VERT, "canopee", 0.6)


def compost(images: Path) -> None:
    """La gaine de champignon couchee, ses huit spores aux couleurs des voix, sur la coupe de sol."""
    sol = Image.open(images / "sol.jpg").convert("RGB")
    sol = sol.resize((L, H), Image.LANCZOS)
    toile = BRUN + (np.array(sol, float) - BRUN) * 0.30
    k = 0.76  # la gaine fait 480 x 1760 debout
    # Debout, FX est en haut ; couchee, FX est a gauche.
    cl, al = gris(images / "asque.png", round(480 * k), 90)
    l, h = al.shape[1], al.shape[0]
    x0, y0 = (L - l) // 2 + DECALE[0], DECALE[1]
    poser(toile, 60 + 195 * cl[..., None] * np.array([1.0, .97, .9]), al * 0.9, x0, y0)
    bande = Image.open(images / "spores.png").convert("LA")
    pas = bande.width // 8
    for i, (px, py) in enumerate(SPORES):
        sp = bande.crop((i * pas, 0, (i + 1) * pas, bande.height))
        toile_sp = Image.new("LA", (480, 1760))
        toile_sp.paste(sp, (round(px * 2), round(py * 2)))
        t = toile_sp.rotate(90, expand=True).resize((l, h), Image.LANCZOS)
        a = np.array(t, float) / 255
        g = a[..., 0][..., None]
        poser(toile, np.clip(VOIX[i] * (0.35 + 0.85 * g), 0, 255), a[..., 1], x0, y0)
    finir(toile, BRUN, "compost", 0.66)


def set_de_compost() -> None:
    """La carte du Set Live « Compost 8 voix » : les cartes de ce qu'il contient, Compost, Humus, Canopee, fondues cote a cote."""
    total, poids = np.zeros((H, L, 3)), np.zeros((1, L, 1))
    x = np.arange(L)
    for i, dossier in enumerate(("compost", "humus", "canopee")):
        a = np.array(Image.open(RACINE / f"plugins/{dossier}/carte.jpg").convert("RGB"), float)
        centre = 200 + 400 * i
        p = np.clip((260 - np.abs(x - centre)) / 120, 0, 1)[None, :, None]
        total += np.roll(a, centre - L // 2, axis=1) * p
        poids += p
    finir(total / np.maximum(poids, 1e-6), VERT, "compost", 0.62, "carte-set.jpg")


# Place des spores sur la gaine, en demi-points (la meme que dans Compost, src/Sol.cpp).
SPORES = [(10.1, 214.1), (1.0, 290.7), (0.0, 342.0), (0.0, 391.2), (0.0, 441.9), (11.2, 491.2), (26.4, 541.9), (55.8, 608.9)]
DECALE = (0, 0)


def roseau(planche: Path) -> None:
    """Le haut de la planche de roseau, au-dessus des bandes de papier : le plugin du souffle. Fond du site, comme sa fenetre."""
    fond = rvb(0x0E0F11)
    Image.MAX_IMAGE_PIXELS = None  # le scan fait 63 millions de points
    im = Image.open(planche)
    im.draft("RGB", (im.width // 4, im.height // 4))
    im = im.convert("RGB")
    l = im.width * 0.7069
    x, y = im.width * 0.1131, im.height * 0.0236
    a = np.array(im.crop((round(x), round(y), round(x + l), round(y + l * H / L))).resize((L, H), Image.LANCZOS), float)
    # Le papier : sa teinte la plus courante. Ce qui s'en ecarte est la plante.
    papier = np.percentile(a.reshape(-1, 3), 90, axis=0)
    ecart = np.sqrt((((papier - a) * [0.6, 1.0, 1.5]) ** 2).sum(2))
    # Une ombre est du papier plus sombre, de la meme teinte : elle ne compte pas.
    part = a / papier
    ombre = np.clip(1 - (part[..., 0] - part[..., 2] - 0.03) / 0.05, 0, 1) * np.clip((part.mean(2) - 0.5) / 0.12, 0, 1)
    al = np.clip((ecart - 26) / 60, 0, 1) * (1 - ombre)
    # Les poussieres du papier : des points isoles, presque rien autour.
    voisins = np.array(Image.fromarray((al * 255).astype("uint8")).filter(ImageFilter.BoxBlur(9)), float) / 255
    al *= np.clip((voisins - 0.03) / 0.03, 0, 1)
    # On retire la part de papier des points a moitie couverts : pas de lisere clair autour des plumets.
    c = (a - (1 - al[..., None]) * papier) / np.maximum(al[..., None], 0.08)
    c = np.clip((c - 40) * 1.12, 0, 255)
    finir(fond * (1 - al[..., None]) + c * al[..., None], fond, "roseau", 0.6)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--roseau", type=Path)
    p.add_argument("--compost", type=Path, default=RACINE / "plugins/compost/images")
    a = p.parse_args()
    humus()
    canopee()
    if (a.compost / "asque.png").exists():
        compost(a.compost)
    set_de_compost()
    if a.roseau:
        roseau(a.roseau)
