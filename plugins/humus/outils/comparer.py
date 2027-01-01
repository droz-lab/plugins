"""Compare les presets d'usine aux morceaux de reference, style par style.

usage : python outils/comparer.py medianes <resume.json> <espace.json> <sortie.json>      (chez Fx : la mediane et les quartiles de chaque style, sans titre)
        python outils/comparer.py ecarts <references.json> <resume des presets.json> <espace des presets.json> [style,...]
resume.json : rendu par lire_mesures.py ; espace.json : par mesurer_espace.py.
"""
import json, sys
import numpy as np

PRESET = {"Psybient": "psybient", "Psychill": "psychill", "Chillgressive": "chillgressive", "Goa": "goa", "Full-on": "full-on", "Psytrance": "psytrance", "Psy groovy": "psy-groovy",
          "Psy progressive": "psy-progressive", "Forest": "forest", "Dark psy": "dark-psy", "Hitech": "hitech", "Acidcore": "acidcore", "Tribe": "tribe", "Mentalcore": "mentalcore",
          "Techno": "techno", "Dub techno": "dub-techno", "House et disco house": "house", "Deep house": "deep-house", "Disco": "disco", "Soul et funk": "soul-funk", "Synthwave": "synthwave",
          "Trip-hop": "trip-hop", "Hip-hop": "hip-hop", "Cloud rap": "cloud", "Lo-fi hip-hop": "lofi", "Drum and bass": "drum-and-bass", "Ambient": "ambient", "Reggae": "reggae", "Dub": "dub",
          "Ska": "ska", "Post-rock": "post-rock", "Rock psyché": "rock-psyche", "Classique": "classique"}
VECTEURS = ["basse_degres", "reste_degres", "basse16", "basse16_medium", "kick16", "caisse16", "charley16", "reste16", "equilibre", "mix_bandes", "basse_bandes", "batterie_bandes", "reste_bandes", "basse_timbre", "reste_timbre"]
SCALAIRES = ["bpm", "part_tonique", "bouge", "reste_cote", "attaques", "mesures", "intro"]


def plier(V, E):
    q = lambda L: np.percentile(np.array(L, float), [25, 50, 75], axis=0).round(3).tolist()
    r = {k: q([v[k] for v in V]) for k in SCALAIRES + VECTEURS}
    r["n"], r["toniques"] = len(V), [v["tonique"] for v in V]
    r["gammes"] = {}
    for v in V:
        g = max(v["gammes"], key=v["gammes"].get); r["gammes"][g] = r["gammes"].get(g, 0) + 1
    r["breaks"], r["phrases"] = sorted(b for v in V for b in v["breaks"]), None
    r["break_place"] = sorted(b for v in V for b in v["break_place"])
    for b in ("grave", "medium", "aigu"):
        L = [e[b] for e in E if e]
        rt = [x["rt"] for x in L if x["rt"] and x["n"] >= 3]
        r["rt_" + b], r["echo_" + b] = q(rt) if rt else None, q([x["echo"] for x in L]) if L else None
    r["cote_haut"] = q([e["cote_db"] for e in E if e]) if any(E) else None
    P = [e["pompe_db"] for e in E if e and "pompe_db" in e]
    r["pompe"] = q(P) if P else None
    T = [e["temps32"] for e in E if e and "temps32" in e]
    r["temps32"] = q(T) if T else None
    return r


if __name__ == "__main__":
    lire = lambda f: json.load(open(f, encoding="utf-8"))
    if sys.argv[1] == "medianes":
        R, E = lire(sys.argv[2]), lire(sys.argv[3])
        json.dump({s: plier(list(T.values()), [E.get(k) for k in T]) for s, T in R.items()}, open(sys.argv[4], "w", encoding="utf-8"), ensure_ascii=False)
        sys.exit()
    R, P, E = map(lire, sys.argv[2:5])
    P = {k: v for t in P.values() for k, v in t.items()}
    f = lambda v: " ".join(f"{x:6.2f}" if abs(x) < 10 else f"{x:6.1f}" for x in v)
    for s in sys.argv[5].split(",") if len(sys.argv) > 5 else R:
        r, p = R[s], P[PRESET[s]]; e = E.get(PRESET[s]) or {}
        print(f"\n=== {s} ({r['n']}) : tempo {r['bpm'][0]:.0f} {r['bpm'][1]:.0f} {r['bpm'][2]:.0f}, nous {p['bpm']} | toniques {' '.join(r['toniques'])}, nous {p['tonique']} | gammes {r['gammes']}, nous {max(p['gammes'], key=p['gammes'].get)}")
        print(f"  tonique {r['part_tonique']} nous {p['part_tonique']} | ailleurs {r['bouge']} nous {p['bouge']} | attaques {r['attaques']} nous {p['attaques']} | mesures {r['mesures'][1]} intro {r['intro'][1]} breaks {r['breaks']}")
        for k in VECTEURS[:-2]:
            print(f"  {k:15} {f(r[k][1])}\n  {'  nous':15} {f(p[k])}")
            if "bandes" in k or k == "equilibre": print(f"  {'  ecart':15} {f(np.array(p[k]) - r[k][1])}")
        for b in ("medium", "aigu"):
            print(f"  queue {b} {r['rt_' + b] and r['rt_' + b][1]} nous {e.get(b, {}).get('rt')} | echo {r['echo_' + b] and r['echo_' + b][1]} nous {e.get(b, {}).get('echo')}")
        print(f"  largeur {r['cote_haut'] and r['cote_haut'][1]} nous {e.get('cote_db')} | pompe {r['pompe'] and r['pompe'][1]} nous {e.get('pompe_db')}")
