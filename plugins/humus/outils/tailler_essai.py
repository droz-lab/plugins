"""Aller-retour : des sons d'usine retouches jouent des notes connues ; tailler.py ne recoit que l'audio. Puis le meme son noye dans un melange, separe par Demucs."""
import sys, time, json
sys.path.insert(0, sys.argv[1])
from pathlib import Path
import numpy as np, tailler as T
from functools import partial
print = partial(print, flush=True)
if __name__ == "__main__":
    M, S, quoi = sys.argv[2], Path(sys.argv[3]), sys.argv[4]
    m = T.Moteur(M); u = m.usine(); bpm = 145; pas = 60 / bpm / 4; D = 8.0
    N = int(D / pas)
    basse = [(i * pas, pas * .62, 42 if i % 16 < 12 else 45, .7) for i in range(N) if i % 4]
    melo = [(i * 2 * pas, pas * 1.7, n, .7) for i, n in enumerate(([69, 72, 76, 74, 72, 69, 67, 69, 81, 79, 76, 72] * 5)[:N // 2])]
    nappe = [(k * 16 * pas, 15.5 * pas, n, .6) for k in range(int(D / pas / 16) + 1) for n in ((57, 60, 64), (55, 59, 62))[k % 2]]
    def joue(role, r, notes):
        m.jeu(role, bpm, 0, D, notes); x = m.joue(r).copy(); return x * (0.1 / np.sqrt((x ** 2).mean()))
    rb = {**u["humus-psychill-basse"], "a_octave": -1, "grave": 0.0, "f1_coupure": 420, "saturation": .6, "f1_balayage": .5, "geste": 0, "a_forme": .3}
    rm = {**u["humus-psychill-melodie"], "f1_coupure": 1200, "a_forme": .5, "a_epaisseur": .3}
    rn = u["humus-psychill-nappe"]
    b, l, n = joue("basse", rb, basse), joue("melodie", rm, melo), joue("nappe", rn, nappe)
    t = np.arange(int(.22 * T.FE)) / T.FE
    k = np.sin(2 * np.pi * np.cumsum(48 + 190 * np.exp(-t / .022)) / T.FE) * np.exp(-t / .085) * .5
    kick = np.zeros(b.shape)
    for i in range(0, N, 4):
        a = int(i * pas * T.FE); e = min(len(k), kick.shape[1] - a); kick[:, a:a + e] += k[:e]
    mix = (kick + b + .6 * l + (.5 * n if "dense" in sys.argv else 0)).astype(np.float32)
    role, vrai, seul = {"basse": ("basse", rb, b), "melodie": ("melodie", rm, l)}[quoi]
    x, melange = seul, None
    if "melange" in sys.argv:
        t0 = time.time(); p = T.separer(mix); x = p[T.PISTE.get(role, "other")]; melange = mix
        g = (x * seul).sum() / (seul ** 2).sum()
        print("separation %.0f s, SDR %.1f dB" % (time.time() - t0, 10 * np.log10(((g * seul) ** 2).sum() / ((x - g * seul) ** 2).sum())))
    c = slice(int(1.6 * T.FE) if quoi == "basse" else 0, int(4.8 * T.FE))
    t0 = time.time()
    f = T.tailler(x[:, c], None if melange is None else melange[:, c], role, bpm, 0., M, 8, "rapide" in sys.argv, S / (quoi + ("-melange" if melange is not None else "")), {})
    print("%.0f s" % (time.time() - t0)); print("--- vrai\n" + T.en_cpp(vrai))
    # l'ecart a la verite, pas a la piste separee
    v = T.mesurer(*seul[:, c]); m.jeu(role, bpm, 0, (c.stop - c.start) / T.FE, f["notes"])
    print("ecart au son d'origine : %.2f dB ; son d'usine le plus proche %s" % (T.comparer(v, T.mesurer(*m.joue(f["reglages"])), T.ponderer(v, 1.0)), f["usine"][0]))
