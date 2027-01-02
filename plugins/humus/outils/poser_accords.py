"""Ecrit src/Accordage.h : les reglages de basse et de batterie trouves par accorder.js, par preset.

usage : python outils/poser_accords.py [--tout] <essais.json> [essais.json ...]
Les valeurs sont gardees dans outils/accords.json ; une ligne reposee remplace l'ancienne. Un essai qui ne rapproche pas d'au moins
0,3 dB des morceaux, ou qui en reste loin (plus de 3,6 dB et de la moitie de l'ecart), est laisse de cote. `python outils/poser_accords.py` seul reecrit le fichier C++ depuis accords.json.
"""
import json, re, sys
from pathlib import Path

ICI = Path(__file__).resolve().parent.parent
GARDE = ICI / "outils/accords.json"
PIECES = ["kick", "caisse", "clap", "rim", "charleys", "toms", "ride", "crash"]


def nombre(t):
    t = t.strip().replace(",", ".").replace("−", "-")
    return float(t[:-1]) * 1000 if t.endswith("k") else float(re.match(r"-?[\d.]+", t)[0]) if t[0] in "-0123456789" else -40.0


def main():
    tout = json.loads(GARDE.read_text()) if GARDE.exists() else {"basse": {}, "batterie": {}}
    force = "--tout" in sys.argv  # le son vient de changer d'octave : toute approche vaut mieux que l'ancien reglage
    for f in [a for a in sys.argv[1:] if a != "--tout"]:
        for preset, e in json.loads(Path(f).read_text()).items():
            quoi = "basse" if "f1_coupure" in e["texte"] else "batterie"
            if e["ecart"][0] - e["ecart"][1] < .3 or (not force and e["ecart"][1] > max(3.6, e["ecart"][0] / 2)):  # rien a gagner, ou un style dont ce son ne s'approche pas : on n'y touche pas
                print(f"{preset}, {quoi} : garde ({e['ecart'][0]} -> {e['ecart'][1]})"); continue
            tout[quoi][preset] = {"ecart": e["ecart"], **{k: nombre(v) for k, v in e["texte"].items()}}
    GARDE.write_text(json.dumps(tout, indent=1, sort_keys=True) + "\n")
    f = lambda v, d=3: (lambda t: (t.rstrip("0") + "0f" if t.rstrip("0").endswith(".") else t.rstrip("0") + "f") if "." in t else t + ".0f")(f"{v:.{d}f}")
    b = [f'    {{ "{p}", {f(r["f1_coupure"], 0)}, {f(r["f1_resonance"] / 100)}, {f(r["f1_env"] / 100)}, {f(r["duree"] / 100)}, {f(r["saturation"] / 100)}, {f(r["grave"] / 100)} }}' for p, r in sorted(tout["basse"].items())]
    d = [f'    {{ "{p}", {f(r["saturation"] / 100)}, {f(r.get("p1_hauteur", 0.0), 1)}, {f(r["p1_couleur"] / 100)}, {f(r["p1_niveau"], 1)}, {f(r["p2_couleur"] / 100)}, {f(r["p2_niveau"], 1)}, {f(r["p3_niveau"], 1)}, {f(r["p5_couleur"] / 100)}, {f(r["p5_niveau"], 1)} }}' for p, r in sorted(tout["batterie"].items())]
    (ICI / "src/Accordage.h").write_text(f"""// La basse et la batterie de chaque preset, rapprochees des morceaux de reference de leur style (NOTES.md, « Le top 200 »).
// Ces valeurs remplacent celles de Sons.h et SonsVoix.h. Ecrit par outils/poser_accords.py : ne pas modifier a la main.
#pragma once

namespace humus::detail
{{
struct AccordBasse {{ const char* preset; float coupure, resonance, balayage, duree, saturation, grave; }};
constexpr AccordBasse accordsBasse[] = {{
{("," + chr(10)).join(b)} }};

// Le kit : saturation, puis hauteur du kick (demi-tons), couleur et niveau (dB) du kick et de la caisse, niveau du clap, couleur et niveau des charleys.
struct AccordBatterie {{ const char* preset; float saturation, kickHauteur, kickCouleur, kick, caisseCouleur, caisse, clap, charleysCouleur, charleys; }};
constexpr AccordBatterie accordsBatterie[] = {{
{("," + chr(10)).join(d)} }};
}} // namespace humus::detail
""", encoding="utf-8")
    print(len(b), "basses,", len(d), "batteries")


if __name__ == "__main__":
    main()
