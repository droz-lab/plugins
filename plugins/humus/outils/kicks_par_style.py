"""Un kick commun par style, sur les pistes de batterie deja separees (mesurer_morceaux.py, MESURER_PISTES).

usage : python outils/kicks_par_style.py <dossier des pistes> <dossier des .npz> <styles.json> <dossier de travail> <moteur> <coeurs> <sortie.json> style[,style]:court|long ...
On plie la batterie de chaque morceau du style, on garde les quatre morceaux les plus reguliers, et on cherche un seul reglage pour les quatre.
"""
import json, os, sys
from multiprocessing import Pool
from pathlib import Path
import numpy as np
from tailler_kick import plier, regler, en_cpp


def main():
    pistes, npz, styles, travail, moteur, coeurs, sortie = sys.argv[1:8]
    styles, coeurs = json.load(open(styles, encoding="utf-8")), int(coeurs)
    faits = json.load(open(sortie, encoding="utf-8")) if os.path.exists(sortie) else {}
    os.makedirs(travail, exist_ok=True)
    for demande in sys.argv[8:]:
        noms, court = demande.rsplit(":", 1)
        if noms in faits:
            continue
        ns = [n for s in noms.split(",") for n in styles.get(s, []) if os.path.exists(f"{npz}/{n}.npz") and os.path.exists(f"{pistes}/{n}-drums.flac")]
        if not ns:
            continue
        taches = []
        for n in ns:
            bpm = 60 / np.median(np.diff(np.load(f"{npz}/{n}.npz")["t16"][::4]))
            bpm *= 2 if bpm < 90 else 1
            taches.append((Path(f"{pistes}/{n}-drums.flac"), travail, (bpm - 1.5, bpm + 1.5)))
        with Pool(min(coeurs, 6)) as p:
            lignes = p.map(plier, taches, 1)
        note = lambda l: float(np.mean(eval(l.rsplit("aigu ", 1)[1])[:3]))
        rang = sorted(zip(map(note, lignes), ns), reverse=True)
        print(noms, [(n, round(x, 2)) for x, n in rang], flush=True)
        choisis = [n for x, n in rang[:4] if x > .35] or [n for _, n in rang[:2]]
        r = regler([f"{travail}/{n}-drums.npz" for n in choisis], moteur, coeurs, court=court == "court")
        faits[noms] = {**r, "morceaux": len(ns), "choisis": len(choisis)}
        json.dump(faits, open(sortie, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
        print(noms, r["ecart"], r["detail"], r["notes"], en_cpp(r["reglages"]), flush=True)


if __name__ == "__main__":
    main()
