"""Cherche les gains par voix qui donnent a un preset l'equilibre basse / batterie / reste de son style.

usage : python outils/peser.py <references.json> <resume des presets (mesurer_presets, lire_mesures)> <gains.json> [style,...]
Le grave (basse, batterie) vise la mesure. Le reste n'y va qu'aux trois quarts : les morceaux ont des passages sans melodie, et ici les huit voix
jouent toujours. Rendu : ce qu'attendent `mesurer.js --gains` et equilibrer.py. Le niveau general se regle ensuite, au banc.
"""
import json, math, runpy, sys
from pathlib import Path

PRESET = runpy.run_path(str(Path(__file__).with_name("comparer.py")))["PRESET"]
RESTE = ["accords", "arpege", "melodie", "nappe", "contrechant", "fx"]


def main():
    R, P = (json.load(open(f, encoding="utf-8")) for f in sys.argv[1:3])
    P = {k: v for t in P.values() for k, v in t.items()}
    voulus, G = set(sys.argv[4].split(",")) if len(sys.argv) > 4 else None, {}
    for style, r in R.items():
        p = P.get(PRESET.get(style))
        if not p or r["n"] < 3 or (voulus and style not in voulus):
            continue
        ref = [x[1] if isinstance(x, list) else x for x in (r["equilibre"][1] if isinstance(r["equilibre"][0], list) else r["equilibre"])]
        ref = [ref[0], ref[1], round(10 * math.log10(10 ** (ref[2] / 10) + 10 ** (ref[3] / 10)), 1)]  # la voix chantee tient la place de notre melodie
        d = [a - b for a, b in zip(ref, p["equilibre"])]
        d[2] *= .75
        borne = lambda x: max(-9.0, min(9.0, x))
        g = {"basse": borne(d[0]), "batterie": borne(d[1]), **{v: borne(d[2]) for v in RESTE}}
        G[PRESET[style]] = {k: round(2 * v) / 2 for k, v in g.items()}
        print(f"{style:18} nous {p['equilibre'][:3]} ref {ref} -> basse {g['basse']:+.1f} batterie {g['batterie']:+.1f} reste {borne(d[2]):+.1f}")
    json.dump(G, open(sys.argv[3], "w"), indent=1)


if __name__ == "__main__":
    main()
