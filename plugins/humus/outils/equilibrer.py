"""Range l'equilibre des huit voix de chaque preset dans src/Equilibre.h.

usage : python outils/equilibrer.py <gains.json>
gains.json : {"tribe": {"batterie": 3, "nappe": -2}}, en dB, tels qu'essayes avec `tools/banc/mesurer.js --gains`. Ils s'ajoutent a
la table (le lancer deux fois ajoute deux fois : lire ce qu'il affiche) ; un preset ou une voix absents gardent leur valeur. calibrer.py met chaque son au meme niveau, seul ; ici, leur somme.
"""
import json, re, sys
from pathlib import Path

ICI = Path(__file__).resolve().parent.parent
TABLE = ICI / "src/Equilibre.h"
VOIX = ["basse", "accords", "arpege", "melodie", "nappe", "contrechant", "batterie", "fx"]
MINI, MAXI = -12.0, 6.0  # la course du reglage


def main():
    gains = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
    presets = re.findall(r'^        \{ "([a-z0-9-]+)", "', (ICI / "src/Presets.h").read_text(encoding="utf-8"), flags=re.M)
    texte = TABLE.read_text(encoding="utf-8")
    lignes = {p: [float(v) for v in re.findall(r"(-?[\d.]+)f", l)] for l, p in re.findall(r"\{ ([^{}]*) \},? // ([a-z0-9-]+)$", texte, flags=re.M)}
    inconnus = [p for p in gains if p not in presets] + [v for g in gains.values() for v in g if v not in VOIX]
    if inconnus:
        raise SystemExit(f"inconnu : {', '.join(inconnus)}")
    corps = []
    for p in presets:
        valeurs = [a + gains.get(p, {}).get(v, 0.0) for a, v in zip(lignes.get(p, [0.0] * len(VOIX)), VOIX)]
        for v, x in zip(VOIX, valeurs):
            if gains.get(p, {}).get(v):
                print(f"{p:22s}{v:12s}{x - gains[p][v]:5.1f} -> {x:5.1f}")
            if not MINI <= x <= MAXI:
                raise SystemExit(f"{p}, {v} : {x:.1f} dB, hors de la course du reglage")
        corps.append("    { " + ", ".join(f"{x + 0.0:.1f}f" for x in valeurs) + f" }}, // {p}")
    debut, fin = texte.index("= {\n") + 4, texte.index("\n};")
    TABLE.write_text(texte[:debut] + "\n".join(corps) + texte[fin:], encoding="utf-8")


if __name__ == "__main__":
    main()
