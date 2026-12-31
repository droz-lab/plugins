"""Resume les mesures de mesurer_morceaux.py : un tableau par style, en nombres, sans titre ni artiste.

usage : python outils/lire_mesures.py <liste.json> <dossier des .npz> <styles.json> [resume.json]      (numpy)
styles.json : {"Hitech": [2, 5, 8], ...} (numeros de la liste). Un tempo note a moitie dans la grille (90 pour 180) est double : voir `double`.
Rendu par morceau : tempo, tonique (note de basse la plus jouee), degres entendus, part du temps sur la tonique, basse et batterie
par double croche, equilibre basse / batterie / reste / voix, largeur, forme (mesures sans grosse caisse, longueur des breaks).
"""
import json, os, sys
import numpy as np

NOMS = ["Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si"]
RAPIDES = {"Hitech", "Dark psy", "Forest", "Mentalcore", "Acidcore", "Tribe", "Tekno", "Drum and bass", "Psytrance", "Full-on"}
GAMMES = {"ionien": [0, 2, 4, 5, 7, 9, 11], "dorien": [0, 2, 3, 5, 7, 9, 10], "phrygien": [0, 1, 3, 5, 7, 8, 10], "lydien": [0, 2, 4, 6, 7, 9, 11],
          "mixolydien": [0, 2, 4, 5, 7, 9, 10], "eolien": [0, 2, 3, 5, 7, 8, 10], "mineur harmonique": [0, 2, 3, 5, 7, 8, 11], "phrygien majeur": [0, 1, 4, 5, 7, 8, 10]}
db = lambda v: 10 * np.log10(np.maximum(v, 1e-12))


def lire(d, style):
    t16, rang = d["t16"], d["rang"]
    n = len(d["mix"])
    bpm = 60 / np.median(np.diff(t16[::4]))
    double = style in RAPIDES and bpm < 115
    debut = int(np.argmax(rang == 1)) * 4 if (rang == 1).any() else 0
    pas = 16
    M = (n - debut) // pas
    r = lambda k: d[k][debut:debut + M * pas].reshape(M, pas, -1).astype("f8")
    mix, bas, bat, reste, voix = (r(k) for k in ("mix", "bass", "drums", "other", "vocals"))
    # une mesure "pleine" : grosse caisse et basse presentes
    kick, sub = bat[:, :, 0:2].sum((1, 2)), bas[:, :, 0:3].sum((1, 2))
    a_kick, a_basse = kick > .12 * np.percentile(kick, 85), sub > .12 * np.percentile(sub, 85)
    plein = a_kick & a_basse
    if plein.sum() < 8:
        plein = mix.sum((1, 2)) >= np.median(mix.sum((1, 2)))
    # hauteurs
    N = r("bass_notes")
    # Une basse rapide repart a chaque double : son fondamental est flou a l'oreille comme a la mesure. Ses harmoniques disent la note.
    if N.shape[2] > 40:
        N = np.sqrt(N); m = N.shape[2] - 31
        N = sum(w * N[:, :, h:h + m] for h, w in ((0, .5), (12, 1), (19, .8), (24, 1), (28, .5), (31, .5)))[:, :, :24]
    haut, fort = N.argmax(2) + 24, N.max(2)
    joue = (fort > .3 * np.percentile(fort[plein], 80)) & plein[:, None]
    pc = np.bincount(haut[joue] % 12, weights=fort[joue], minlength=12)
    pc /= pc.sum() + 1e-9
    ton = int(pc.argmax())
    O = r("other_notes")
    O = np.maximum(O - np.median(O, 2, keepdims=True), 0)                 # le fond bruite n'est pas une note
    ch = np.array([O[:, :, np.arange(O.shape[2]) % 12 == (k - 40) % 12].sum((1, 2)) for k in range(12)]).T
    ch = (ch / (ch.sum(1, keepdims=True) + 1e-9))[mix.sum((1, 2)) > np.median(mix.sum((1, 2))) * .2].mean(0)
    rel = np.roll(ch, -ton)
    tout = .6 * rel + .4 * np.roll(pc, -ton)
    scores = {g: float(tout[np.array(s)].sum()) for g, s in GAMMES.items()}
    # fondamentale par mesure (la note de basse la plus jouee) et changements
    rac = np.array([np.bincount(haut[m] % 12, weights=fort[m] * joue[m], minlength=12).argmax() for m in np.flatnonzero(plein)])
    rac = (rac - ton) % 12
    # forme
    trous, lg = [], 0
    for i, k in enumerate(np.append(a_kick, True)):
        if not k:
            lg += 1
        elif lg:
            trous.append((i - lg, lg)); lg = 0
    mil = [(i, l) for i, l in trous if l >= 4 and i > 4 and i + l < M - 4]
    tot = lambda x: x[plein].mean((0, 1)).sum()
    p = lambda x, a, b: (x[plein][:, :, a:b].sum(2).mean(0))
    norme = lambda v: (v / (v.max() + 1e-12)).round(2).tolist()
    aigu = O[plein][:, :, 20:]                                            # au dessus de la 440 environ : le lead et l'arpege
    flux = np.maximum(np.diff(aigu.reshape(-1, aigu.shape[2]), axis=0), 0).sum(1)
    att = flux > .35 * np.percentile(flux, 95)
    return dict(bpm=round(float(bpm * (2 if double else 1)), 1), double=bool(double), mesures=int(M), pleines=int(plein.sum()), tonique=NOMS[ton], part_tonique=round(float(pc.max()), 2),
                basse_degres=np.roll(pc, -ton).round(2).tolist(), reste_degres=rel.round(3).tolist(), gammes={k: round(v, 3) for k, v in scores.items()},
                bouge=round(float((rac != 0).mean()), 2), racines=np.bincount(rac, minlength=12).tolist(),
                basse16=norme(p(bas, 0, 5)), basse16_medium=norme(p(bas, 3, 5)), kick16=norme(p(bat, 0, 2)), caisse16=norme(p(bat, 4, 6)), charley16=norme(p(bat, 6, 7)), reste16=norme(p(reste, 3, 7)),
                equilibre=[round(float(db(tot(x) / tot(mix))), 1) for x in (bas, bat, reste, voix)],
                mix_bandes=(db(mix[plein].mean((0, 1)) / tot(mix))).round(1).tolist(), basse_bandes=(db(bas[plein].mean((0, 1)) / tot(bas))).round(1).tolist(),
                batterie_bandes=(db(bat[plein].mean((0, 1)) / tot(bat))).round(1).tolist(), reste_bandes=(db(reste[plein].mean((0, 1)) / tot(reste))).round(1).tolist(),
                reste_cote=round(float(db(tot(r("other_cote")) / tot(reste))), 1), attaques=round(float(att.mean() * 16), 1),
                intro=int(np.argmax(plein)), breaks=[int(l) for _, l in mil], break_place=[round(i / M, 2) for i, _ in mil],
                basse_timbre=db(d["bass_timbre"] / d["bass_timbre"].max()).round(1).tolist(), reste_timbre=db(d["other_timbre"] / d["other_timbre"].max()).round(1).tolist())


if __name__ == "__main__":
    ou, S = sys.argv[2], json.load(open(sys.argv[3], encoding="utf-8"))
    R = {}
    for s, L in S.items():
        for k in L:
            f = os.path.join(ou, f"{k}.npz")
            if os.path.exists(f):
                try: R.setdefault(s, {})[k] = lire(np.load(f), s)
                except Exception as e: print(k, repr(e))
    if len(sys.argv) > 4: json.dump(R, open(sys.argv[4], "w", encoding="utf-8"), ensure_ascii=False)
    md = lambda L: np.median(np.array(L, float), 0)
    for s, T in R.items():
        V = list(T.values()); g = lambda k: [v[k] for v in V]
        b = [l for v in V for l in v["breaks"]]
        print(f"\n== {s} ({len(V)}) tempo {np.min(g('bpm')):.0f} {np.median(g('bpm')):.0f} {np.max(g('bpm')):.0f} | toniques", " ".join(g("tonique")))
        print("  basse sur la tonique", md(g("part_tonique")), "| mesures ailleurs", md(g("bouge")), "| degres basse", md(g("basse_degres")).round(2).tolist())
        print("  degres du reste", md(g("reste_degres")).round(3).tolist(), "| gammes", {k: sum(max(v["gammes"], key=v["gammes"].get) == k for v in V) for k in GAMMES})
        for k in ("basse16", "basse16_medium", "kick16", "caisse16", "charley16", "reste16"): print(f"  {k:15}", " ".join(f"{x:.2f}" for x in md(g(k))))
        print("  equilibre basse batterie reste voix", md(g("equilibre")).round(1).tolist(), "| cote", md(g("reste_cote")), "| attaques par mesure", md(g("attaques")))
        for k in ("mix_bandes", "basse_bandes", "batterie_bandes", "reste_bandes"): print(f"  {k:15}", md(g(k)).round(1).tolist())
        print("  mesures", md(g("mesures")), "intro", md(g("intro")), "breaks par morceau", round(len(b) / len(V), 1), "longueurs", sorted(b))
