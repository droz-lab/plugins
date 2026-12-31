"""Regle le kick de teuf de Humus (src/frappes/KickTek.h) sur des kicks de reference. Tout reste sur ce PC : on garde des reglages, pas de son.

    python outils/tailler_kick.py plier "<dossier ou morceau>" ... [--dans kicks]      le kick moyen de chaque morceau (.npz)
    python outils/tailler_kick.py regler kicks/a.npz kicks/b.npz [--moteur Humus_tailler_kick]   un reglage commun a tous
    python outils/tailler_kick.py poser reglages.json [--moteur Humus_tailler_kick]     les lignes de src/frappes/SaveursKick.h, toutes au meme niveau

Plier : un morceau de teuf rejoue le meme kick et la meme basse a chaque temps. On cherche le tempo, le passage le plus regulier sur 32 temps,
et on fait la moyenne des temps : ce qui ne se repete pas s'efface. Le kick et sa basse restent, sans separation de pistes.
Regler donne un kick commun a plusieurs morceaux d'une meme famille : le caractere, pas la copie d'un seul.
"""
import argparse, json, re, subprocess, sys
from functools import lru_cache
from multiprocessing import Pool, cpu_count
from pathlib import Path
import numpy as np

ICI = Path(__file__).resolve().parent
FE = 48000
BORNES = {  # nom : (bas, haut, echelle)
    "hertz": (36, 75, "log"), "plongeon": (4, 72, "lin"), "chute": (.002, .05, "log"), "pente": (0, 30, "lin"), "glisse": (.015, .16, "log"),
    "frappe": (.012, .25, "log"), "queue": (0, 1, "lin"), "entree": (0, .6, "lin"), "longueur": (.15, .98, "lin"), "rondeur": (0, 1, "lin"),
    "contre": (0, 1, "lin"), "contreNote": (-7, 7, "lin"), "contreOuvert": (150, 6000, "log"), "contreChute": (.01, .5, "log"),
    "forme": (0, 1, "lin"), "pousse": (0, 42, "lin"), "biais": (0, 1, "lin"), "bosse": (120, 4000, "log"),
    "bosseDb": (-14, 18, "lin"), "ouvert": (400, 16000, "log"), "ferme": (90, 9000, "log"), "fermeture": (.008, .25, "log"), "ecrase": (-6, 24, "lin"),
    "clic": (0, 1, "lin"), "clicHertz": (1500, 11000, "log"), "grain": (0, 1, "lin"), "sub": (0, 1, "lin"), "decalage": (-.008, .05, "lin"),
}
NOMS = [n for n in BORNES if n != "decalage"]
ici = {}


# --- plier
def filtre(x, bas, haut, fe):
    from scipy.signal import butter, sosfiltfilt
    return sosfiltfilt(butter(4, [bas, haut], "band", fs=fe, output="sos"), x)


def replier(x, t0, T, n):
    L = int(T)
    return np.stack([x[int(round(a)):int(round(a)) + L] for a in t0 + np.arange(n) * T])


def regularite(B):
    return float((B.mean(0) ** 2).mean() / ((B ** 2).mean() + 1e-12))


def plier(tache):
    """Le temps moyen d'un morceau, en stereo, cale 5 ms avant l'attaque."""
    import librosa
    f, dans, tempos = (*tache, (132, 215))[:3]
    x2, fe = librosa.load(str(f), sr=FE, mono=False, offset=20, duration=330)
    x2 = np.atleast_2d(x2)
    x = x2.mean(0)
    g = filtre(x, 35, 180, fe)
    e = np.sqrt(np.convolve(g ** 2, np.ones(480) / 480, "same"))[::160]
    d = np.maximum(0, np.diff(e))
    d, cad = d - d.mean(), fe / 160
    ac = np.fft.irfft(np.abs(np.fft.rfft(d, 2 * len(d))) ** 2)[:int(cad * 16)]
    essais, k = np.arange(*tempos, .02), np.arange(1, 17)
    T = 60 * fe / essais[int(np.argmax([np.interp(60 * cad / b * k, np.arange(len(ac)), ac).mean() for b in essais]))]
    N, fort, petit = 32, np.sqrt((g ** 2).mean()), g[::10]
    mieux = (-1.0, 0.0, T)
    for t0 in np.arange(0, len(x) - (N + 2) * T, 16 * T):
        r, p = max((regularite(replier(petit, t0 / 10, T * (1 + p) / 10, N)), p) for p in np.linspace(-6e-4, 6e-4, 25))
        niveau = np.sqrt((g[int(t0):int(t0 + N * T)] ** 2).mean())
        mieux = max(mieux, (r * min(1, niveau / (.5 * fort)), t0, T * (1 + p)))
    _, t0, T = mieux
    T = max((regularite(replier(g, t0, T * (1 + p), N)), T * (1 + p)) for p in np.linspace(-6e-5, 6e-5, 41))[1]
    m = replier(x, t0, T, N).mean(0)
    L = len(m)
    env = np.sqrt(np.convolve(filtre(np.r_[m, m, m], 150, 2500, fe) ** 2, np.ones(240) / 240, "same"))
    apres, avant, sol = env[L + 360:2 * L + 360], env[L - 360:2 * L - 360], .03 * env.max()
    i0 = int(np.argmax(np.log((apres + sol) / (avant + sol)) * (apres > .4 * env.max()))) - 240
    t0 += i0 + (T if t0 + i0 < 0 else 0)
    S = np.stack([replier(c, t0, T, N - 1) for c in x2])
    sur = [round(regularite(np.stack([filtre(b, u, v, fe) for b in S.mean(0)])), 2) for u, v in ((30, 120), (120, 500), (500, 2000), (2000, 8000))]
    np.savez_compressed(Path(dans) / (re.sub(r"\W+", "-", f.stem.lower())[:70] + ".npz"), k=S.mean(1).astype("f4"), T=T, fe=fe)
    return f"{f.stem} : {60 * fe / T:.2f} BPM a {20 + t0 / fe:.0f} s, regularite du grave a l'aigu {sur}"


# --- regler
@lru_cache(None)
def banc(w, bas, haut, m, N):
    """Les bandes, en triangles, et la fenetre : calculees une fois."""
    f = np.fft.rfftfreq(N, 1 / FE)
    bords = np.geomspace(bas, haut, m + 1)
    B = np.stack([np.clip(np.minimum((f - a) / (c - a), (d - f) / (d - c)), 0, None) for a, c, d in zip(np.r_[bas * .94, bords[:-2]], bords[:-1], bords[1:])])
    return (B / (B.sum(1, keepdims=True) + 1e-9)).T.astype("f4"), np.hanning(w).astype("f4")


def bandes(x, w, h, n, bas, haut, m, N):
    from scipy.fft import rfft
    B, fenetre = banc(w, bas, haut, m, N)
    y = np.lib.stride_tricks.sliding_window_view(np.r_[np.zeros(w // 2), x, np.zeros(w)].astype("f4"), w)[:n * h:h]
    Z = rfft(y * fenetre, N)
    return 10 * np.log10((Z.real ** 2 + Z.imag ** 2) @ B / w + 1e-12)


def dessin(x):
    """Deux regards : lent et fin en hauteur sur tout le temps, rapide sur les 90 premieres millisecondes."""
    n = len(x) // 480
    return bandes(x, 2048, 480, n, 32, 12000, 56, 4096), bandes(x, 384, 96, 45, 180, 12000, 22, 2048)


def comparer(cible, essai):
    note = 0.0
    for (a, b, part) in ((cible[0], essai[0], .7), (cible[1], essai[1], .3)):
        haut, m = a.max(), a.shape[1]
        poids = np.clip((a - haut + 50) / 25, .12, 1) * np.where(np.arange(m) > .8 * m, .5, 1)
        if a is cible[0]:
            poids[int(.35 * len(a)):, int(.7 * m):] *= .25  # passe le premier tiers, l'aigu est surtout celui des charleys
        d = np.maximum(a, haut - 45) - np.maximum(b - b.max() + haut, haut - 45)
        d -= np.clip((d * poids).sum() / poids.sum(), -6, 6)
        note += part * np.sqrt((d ** 2 * poids).sum() / poids.sum())
    return float(note)


def vers(n, v):
    a, b, e = BORNES[n]
    return (np.log(v / a) / np.log(b / a)) if e == "log" else (v - a) / (b - a)


def depuis(n, u):
    a, b, e = BORNES[n]
    u = float(np.clip(u, 0, 1))
    return a * (b / a) ** u if e == "log" else a + (b - a) * u


def depart(moteur, cibles):
    ici["m"] = subprocess.Popen([moteur], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    ici["noms"] = noms_du_moteur(ici["m"])
    ici["cibles"] = cibles


def noms_du_moteur(m):
    m.stdin.write(b"noms\n"); m.stdin.flush()
    return m.stdout.readline().split()


def rendre(r, bpm, n):
    ligne = f"kick {bpm} {n} " + " ".join(f"{r.get(k.decode(), 0.0):.6g}" for k in ici["noms"]) + "\n"
    ici["m"].stdin.write(ligne.encode()); ici["m"].stdin.flush()
    return np.frombuffer(ici["m"].stdout.read(4 * n), "f4").astype(float)


def ecart(r, propres):
    """La moyenne des ecarts ; `propres` : par morceau, la note et le decalage, qui ne sont pas du caractere."""
    notes = []
    for (bpm, n, cible), (hz, dec) in zip(ici["cibles"], propres):
        y = rendre({**r, "hertz": r["hertz"] * hz}, bpm, n)
        i = int(round((.005 + dec) * FE))
        y = np.roll(y, i)  # en boucle : la fin d'un temps deborde sur le suivant, comme dans le morceau
        notes.append(comparer(cible, dessin(y)) if np.abs(y).max() > 1e-4 else 60.0)
    return float(np.mean(notes)), notes


def chercher(tache):
    """CMA-ES depuis un point au hasard. Pour chaque morceau : la note de sa queue et son calage sont libres."""
    graine, generations, population, depart_ = tache
    alea, q = np.random.default_rng(graine), len(ici["cibles"])
    n = len(NOMS) - 1 + 2 * q
    libres = [k for k in NOMS if k != "hertz"]
    moy = alea.uniform(.15, .85, n)
    if depart_:
        moy[:len(libres)] = [vers(k, depart_["r"][k]) for k in libres]
    moy[len(libres):] = [x for (_, _, _), h in zip(ici["cibles"], ici["hz"]) for x in (np.log2(h / 50) / 1.2 + .5, .18)]
    def lire(u):
        r = {k: depuis(k, x) for k, x in zip(libres, u)}
        r["hertz"] = 50.0
        return r, [(2 ** ((float(np.clip(a, 0, 1)) - .5) * 1.2), depuis("decalage", b)) for a, b in u[len(libres):].reshape(-1, 2)]
    mu = population // 2
    w = np.log(mu + .5) - np.log(np.arange(1, mu + 1)); w /= w.sum()
    me = 1 / (w ** 2).sum()
    cs, cc = (me + 2) / (n + me + 5), (4 + me / n) / (n + 4 + 2 * me / n)
    c1 = 2 / ((n + 1.3) ** 2 + me); cmu = min(1 - c1, 2 * (me - 2 + 1 / me) / ((n + 2) ** 2 + me))
    amorti, attendu = 1 + cs, np.sqrt(n) * (1 - 1 / (4 * n))
    C, ps, pc, s = np.eye(n), np.zeros(n), np.zeros(n), .12 if depart_ else .25
    mieux = (99.0, None, None, None)
    for g in range(generations):
        val, vec = np.linalg.eigh(C)
        rac = np.sqrt(np.maximum(val, 1e-12))
        y = (alea.standard_normal((population, n)) * rac) @ vec.T
        notes = []
        for u in moy + s * y:
            r, propres = lire(u)
            e, detail = ecart(r, propres)
            if e < mieux[0]:
                mieux = (e, r, propres, detail)
            notes.append(e + 20 * float(((u - np.clip(u, 0, 1)) ** 2).sum()))
        o = np.argsort(notes)[:mu]
        p = w @ y[o]
        moy = moy + s * p
        ps = (1 - cs) * ps + np.sqrt(cs * (2 - cs) * me) * (vec @ ((vec.T @ p) / rac))
        h = np.linalg.norm(ps) / np.sqrt(1 - (1 - cs) ** (2 * (g + 1))) < (1.4 + 2 / (n + 1)) * attendu
        pc = (1 - cc) * pc + h * np.sqrt(cc * (2 - cc) * me) * p
        C = (1 - c1 - cmu) * C + c1 * np.outer(pc, pc) + cmu * (y[o].T * w) @ y[o]
        s *= float(np.exp((cs / amorti) * (np.linalg.norm(ps) / attendu - 1)))
    return mieux


def lire_cible(f, court=False):
    from scipy.signal import resample_poly
    z = np.load(f)
    fe = int(z["fe"]) if "fe" in z else 44100
    k = z["k"].mean(0).astype(float)
    if fe != FE:
        k = resample_poly(k, FE // 300, fe // 300)
    n, bpm = len(k), 60 * fe / float(z["T"])
    if court:  # un kick de psytrance ou de house : passe le premier tiers du temps, la piste ne porte plus que des charleys et un reste de basse
        k = k * np.clip((.42 - np.arange(n) / n) / .1, 0, 1)
    fin = np.abs(np.fft.rfft(k[int((.06 if court else .3) * n):int((.4 if court else .95) * n)] * np.hanning(int((.4 if court else .95) * n) - int((.06 if court else .3) * n)), 65536))
    f0 = np.fft.rfftfreq(65536, 1 / FE)
    z0 = (f0 > 34) & (f0 < 76)
    return bpm, n, dessin(k), float(f0[z0][int(np.argmax(fin[z0]))])


def regler(fichiers, moteur, coeurs, generations=140, departs=0, court=False):
    lus = [lire_cible(f, court) for f in fichiers]
    cibles = [x[:3] for x in lus]
    with Pool(coeurs, preparer, (moteur, cibles, [x[3] for x in lus])) as p:
        tours = p.map(chercher, [(i, generations // 2, 20, None) for i in range(departs or 2 * coeurs)], 1)
        tours.sort(key=lambda x: x[0])
        fins = p.map(chercher, [(100 + i, generations, 26, {"r": t[1]}) for i, t in enumerate(tours[:coeurs])], 1)
    e, r, propres, detail = min(fins + tours[:1], key=lambda x: x[0])
    r["hertz"] = float(np.exp(np.mean([np.log(50 * h) for h, _ in propres])))
    return dict(ecart=round(e, 2), detail=[round(x, 2) for x in detail], notes=[round(50 * h, 1) for h, _ in propres], reglages={k: float(f"{v:.4g}") for k, v in r.items()})


def preparer(moteur, cibles, hz):
    depart(moteur, cibles)
    ici["hz"] = hz


def niveau(y):
    """Le niveau percu (ponderation K) d'un kick joue en boucle, et sa crete."""
    from scipy.signal import lfilter
    z = np.tile(y, 4)
    z = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, .73248077421585], z)
    z = lfilter([1, -2, 1], [1, -1.99004745483398, .99007225036621], z)[-len(y):]
    return 10 * np.log10((z ** 2).mean() + 1e-12) - .69, 20 * np.log10(np.abs(y).max() + 1e-9)


def egaliser(tous, moteur, cible=-14.5, plafond=-1.0, bpm=165):
    """Le gain de chaque saveur : meme niveau percu, sans que la crete passe le plafond (le niveau de toutes baisse s'il le faut)."""
    depart(moteur, [])
    mesures = [niveau(rendre({**r, "gain": 0.0}, bpm, int(60 / bpm * FE))) for r in tous]
    cible = min([cible] + [plafond - c + n for n, c in mesures])
    for r, (n, c) in zip(tous, mesures):
        r["gain"] = round(cible - n, 1)
    return cible, mesures


def en_cpp(r):
    f = lambda v: (lambda t: t + ("f" if "." in t else ".0f"))(np.format_float_positional(float(f"{v:.3g}"), trim="-"))
    return "{ " + ", ".join(f(r.get(k, 0.0)) for k in NOMS + ["gain"]) + " }"


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("quoi", choices=["plier", "regler", "poser"]); p.add_argument("fichiers", nargs="+", type=Path)
    p.add_argument("--dans", type=Path, default=Path("kicks")); p.add_argument("--moteur", default="Humus_tailler_kick")
    p.add_argument("--coeurs", type=int, default=max(1, cpu_count() - 4))
    a = p.parse_args()
    if a.quoi == "plier":
        a.dans.mkdir(parents=True, exist_ok=True)
        tous = [f for d in a.fichiers for f in (sorted(d.rglob("*")) if d.is_dir() else [d]) if f.suffix.lower() in (".wav", ".flac", ".mp3", ".aif", ".aiff")]
        with Pool(min(a.coeurs, len(tous))) as q:
            for ligne in q.imap_unordered(plier, [(f, a.dans) for f in tous]):
                print(ligne, flush=True)
    elif a.quoi == "poser":
        tous = [x["reglages"] for x in json.loads(a.fichiers[0].read_text()).values()]
        for r in tous:
            r["grain"] = min(.35, r["grain"])  # un kick moyen garde un reste des autres sons : le calcul le prend pour du souffle
        egaliser(tous, a.moteur)
        print("\n".join(map(en_cpp, tous)))
    else:
        r = regler(a.fichiers, a.moteur, a.coeurs)
        print(json.dumps(r, ensure_ascii=False, indent=1)); print(en_cpp(r["reglages"]))


if __name__ == "__main__":
    main()
