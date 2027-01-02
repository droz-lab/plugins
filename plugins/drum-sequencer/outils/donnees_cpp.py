"""Convertit donnees/styles.json (tables du prototype web) en src/moteur/Donnees.h.

Le prototype (page web jouable) reste la reference musicale : ses tables de styles, grooves et cellules
sont exportees en JSON (donnees/styles.json), puis traduites ici en tableaux C++ constants.
Lancer apres chaque mise a jour du JSON :  python plugins/drum-sequencer/outils/donnees_cpp.py
"""
import json
from pathlib import Path

ICI = Path(__file__).resolve().parent.parent
D = json.loads((ICI / "donnees" / "styles.json").read_text(encoding="utf-8"))

VOIES = ["k", "gk", "s", "g", "h", "h2", "o", "r", "p1", "p2", "p3", "p4"]  # index = piste 0..11
CLE_PISTE = {"gk": 1, "g": 3, "h": 4, "h2": 5, "o": 6, "r": 7, "p1": 8, "p2": 9, "p3": 10, "p4": 11}


def c(s):
    if s is None:
        return "nullptr"
    return '"' + str(s).replace("\\", "\\\\").replace('"', '\\"') + '"'


def ident(n, i):
    return f"s{i}"


out = []
w = out.append
w("// Fichier genere par outils/donnees_cpp.py a partir de donnees/styles.json : ne pas modifier a la main.")
w("#pragma once")
w('#include "Types.h"')
w("")
w("namespace dds::donnees")
w("{")

# Pistes de base
w("inline constexpr PisteBase pistesBase[12] = {")
for b in D["BASE"]:
    w(f"    {{ {c(b['n'])}, {c(b['s'])}, {b['note']}, {b['v']}, '{b['g']}' }},")
w("};")
w("")

styles = D["ST"]
grv = D["GRV"]
grv4 = D.get("GRV4", {})  # grooves a kick sur chaque temps, en plus : la Drum Machine seule les tire
cel = D["CEL"]
perc = D["PERC"]
hid = set(D["HID"])
four = set(D["FOUR"])
bbf = set(D["BBF"])
rollf = set(D["ROLLF"])
humf = D["HUMF"]
tch = D["TCH"]

for i, st in enumerate(styles):
    n = st["n"]
    sid = ident(n, i)
    G = grv.get(n, []) + grv4.get(n, {}).get("g", [])
    if G:
        w(f"inline constexpr Groove {sid}_grooves[] = {{")
        for g in G:
            voies = ", ".join(c(g.get(k)) for k in VOIES)
            w(f"    {{ {c(g['n'])}, {g['i']}, {{ {voies} }} }},")
        w("};")
    C = cel.get(n, {})
    for k in VOIES:
        L = C.get(k)
        if isinstance(L, list) and L and all(isinstance(x, str) for x in L):
            w(f"inline constexpr const char* {sid}_c_{k}[] = {{ {', '.join(c(x) for x in L)} }};")
    ks = list(st.get("ks") or []) + list(C.get("ks") or [])
    w(f"inline constexpr KickSnare {sid}_ks[] = {{ {', '.join('{ ' + c(a) + ', ' + c(b) + ' }' for a, b in ks)} }};")

w("")
w("inline constexpr Style styles[] = {")
for i, st in enumerate(styles):
    n = st["n"]
    sid = ident(n, i)
    G = grv.get(n, [])
    C = cel.get(n, {})
    pr = C.get("pr") or perc.get(st["f"]) or perc["def"]
    cells = []
    for k in VOIES:
        L = C.get(k)
        if isinstance(L, list) and L and all(isinstance(x, str) for x in L):
            cells.append(f"{{ {sid}_c_{k}, {len(L)} }}")
        else:
            cells.append("{ nullptr, 0 }")
    orn = C.get("orn") or {}
    orns = ", ".join(c(orn.get(k)) for k in VOIES)
    tl = set(C.get("tl") or [])
    tls = ", ".join("true" if k in tl else "false" for k in VOIES)
    t = tch.get(n, {})
    tchs = ", ".join(str(int(t.get(str(v), 0))) for v in range(12))
    percs = ", ".join(f"{{ {c(p[0])}, {c(p[1])}, {int(p[2])} }}" for p in pr[:4])
    ks = list(st.get("ks") or []) + list(C.get("ks") or [])
    w("    {")
    w(f"        {c(n)}, {c(st['f'])}, {st['bpm']}, {st['sw']}, {st.get('m') or 16},")
    w(f"        {'true' if n in hid else 'false'}, {'true' if n in four else 'false'}, {'true' if n in bbf else 'false'}, {'true' if st['f'] in rollf else 'false'}, {'true' if C.get('fixk') else 'false'},")
    w(f"        {float(humf.get(st['f'], 1))}f,")
    w(f"        {{ {tchs} }},")
    w(f"        {sid + '_grooves' if G else 'nullptr'}, {len(G)}, {len(grv4.get(n, {}).get('g', []))}, {grv4.get(n, {}).get('part', 0.0)},")
    w(f"        {sid}_ks, {len(ks)},")
    w(f"        {{ {', '.join(cells)} }},")
    w(f"        {{ {orns} }},")
    w(f"        {{ {tls} }},")
    w(f"        {{ {percs} }},")
    fl = C.get("fill") or {}
    w(f"        {{ {', '.join(c(fl.get(k)) for k in VOIES)} }},")
    w("    },")
w("};")
w(f"inline constexpr int nbStyles = {len(styles)};")
w("} // namespace dds::donnees")
w("")

(ICI / "src" / "moteur" / "Donnees.h").write_text("\n".join(out), encoding="utf-8")
print("ecrit :", ICI / "src" / "moteur" / "Donnees.h", len(styles), "styles")
