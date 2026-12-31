"""Regle un son de Humus pour s'approcher du caractere d'un son entendu dans un morceau. Tout se passe sur le PC, rien ne sort.

usage : python outils/tailler.py <morceau ou extrait> --role basse --a 3:20 [--duree 6] [--piste basse|batterie|autres|voix|tout]
                                 [--nom opalin-basse] [--sortie dossier] [--moteur Humus_tailler] [--coeurs 8] [--rapide]
Etapes : decouper l'extrait (ffmpeg), separer les pistes (Demucs), retrouver les notes, mesurer, puis chercher les reglages :
d'abord le son d'usine le plus proche, ensuite des essais autour de lui. Le moteur rejoue les memes notes et on compare.
Dans <sortie>/<nom> : fiche.json (notes, mesures, reglages, ecart), reglages.txt (la ligne a poser dans Sons.h), cible.wav et humus.wav.
Ces fichiers restent hors du depot : le depot est public, les morceaux ne sont pas a nous. On garde les reglages, jamais l'audio.
Demande numpy, scipy, soundfile, librosa ; demucs pour separer ; basic-pitch pour les accords. Mode d'emploi et limites : NOTES.md.
"""
import argparse, json, os, re, shutil, subprocess, sys, tempfile
from multiprocessing import Pool
from pathlib import Path
for _v in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):  # un calcul par coeur : c'est le bassin qui partage le travail
    os.environ.setdefault(_v, "1")
import numpy as np

FE = 48000
PAS = 480            # une image toutes les 10 ms
BANDES = 72
PLANCHER = 55.0      # dB sous le maximum : en dessous, on n'entend plus la difference et la separation laisse des restes
ROLES = {"basse": 0, "melodie": 2, "nappe": 3, "accords": 4, "arpege": 5, "contrechant": 6}  # humus::Role
UNE_NOTE = {"basse", "melodie", "contrechant"}
PISTE = {"basse": "bass"}  # les autres roles : ce que Demucs appelle « other »
STEMS = {"basse": "bass", "batterie": "drums", "autres": "other", "voix": "vocals"}

# nom : (min, max, echelle). `log` : une course en octaves.
CONTINUS = {
    "a_forme": (0, 1, "lin"), "a_epaisseur": (0, 1, "lin"), "a_niveau": (0.2, 1, "lin"), "a_fin": (-15, 15, "lin"),
    "b_forme": (0, 1, "lin"), "b_epaisseur": (0, 1, "lin"), "b_niveau": (0, 1, "lin"), "b_fin": (-15, 15, "lin"),
    "grave": (0, 1, "lin"), "bruit": (0, 0.6, "lin"), "bruit_couleur": (0, 1, "lin"),
    "f1_coupure": (60, 14000, "log"), "f1_resonance": (0, 0.9, "lin"), "f1_balayage": (0, 1, "lin"), "f1_suivi": (0, 1, "lin"),
    "f2_coupure": (60, 14000, "log"), "f2_resonance": (0, 0.8, "lin"), "f2_balayage": (0, 1, "lin"),
    "duree": (0, 1, "lin"), "saturation": (0, 1, "lin"), "baffle": (0, 1, "lin"), "espace": (0, 1, "lin"),
    "onde_dose": (-0.35, 0.35, "lin"), "vibrato_hertz": (3, 8, "lin"), "vibrato_dose": (0, 0.02, "lin"),
    "tremble_dose": (0, 0.8, "lin"), "tremble_hertz": (0.05, 6, "log"),
    "saule_dose": (0, 0.7, "lin"), "saule_retours": (0, 0.8, "lin"), "saule_couleur": (0, 1, "lin"),
    "sequoia_dose": (0, 0.8, "lin"), "sequoia_taille": (0, 1, "lin"), "sequoia_couleur": (0, 1, "lin"),
    # Pas des reglages de Humus : l'oreille se trompe un peu sur le debut (attaque douce) et la duree (queue) des notes.
    "decalage": (-0.06, 0.03, "lin"), "tenue": (0.4, 1.2, "lin"),
}
SANS_EFFET = ("tremble_dose", "saule_dose", "sequoia_dose")  # la basse reste au centre et sans queue (Dosages.h)
CHOIX = {
    "a_moteur": range(8), "b_moteur": range(8), "a_octave": range(-2, 3), "b_octave": range(-2, 3), "b_accord": (-12, -5, 0, 5, 7, 12),
    "f1_type": range(4), "f2_type": range(4), "routage": range(4), "geste": range(5), "grave_octaves": (1, 2), "grave_carre": (0, 1),
    "phase_zero": (0, 1), "onde_pas": range(15), "onde_forme": (0, 1, 2), "tremble_sorte": (0, 1, 2), "saule_sorte": (0, 1, 2), "saule_pas": range(11),
}


# --- Ecouter ------------------------------------------------------------------------------------------------------------
def banc_de_bandes():
    f = np.fft.rfftfreq(2048, 1 / FE)
    centres = np.geomspace(20, 16000, BANDES + 2)  # des 20 Hz : sinon la recherche peut cacher un grave inaudible
    b = np.stack([np.clip(np.minimum((f - a) / (c - a), (d - f) / (d - c)), 0, None) for a, c, d in zip(centres, centres[1:], centres[2:])])
    for i, ligne in enumerate(b):  # dans le grave une bande est plus etroite qu'une case : elle prend la case la plus proche
        if ligne.sum() < 1:
            b[i] = 0
            b[i, np.argmin(np.abs(f - centres[i + 1]))] = 1
    return (b / b.sum(1, keepdims=True)).astype(np.float32), centres[1:-1]


BANC, CENTRES = banc_de_bandes()
FENETRE = np.hanning(2048).astype(np.float32)


def bandes(x):
    """Puissance par image et par bande. x : un canal."""
    x = np.pad(x.astype(np.float32), (1024, 1024))
    images = np.lib.stride_tricks.sliding_window_view(x, 2048)[::PAS]
    return (np.abs(np.fft.rfft(images * FENETRE, axis=1)).astype(np.float32) ** 2) @ BANC.T


def mesurer(g, d):
    m, c = bandes((g + d) / 2), bandes((g - d) / 2)
    db = 10 * np.log10(m + 1e-12)
    largeur = np.clip(10 * np.log10((c.sum(0) + 1e-9) / (m.sum(0) + 1e-9)), -30, 6)
    return {"db": db, "crete": np.percentile(db.max(1), 95), "largeur": largeur, "ltas": 10 * np.log10(m.mean(0) + 1e-12)}


def comparer(cible, essai, poids):
    """L'ecart en dB, le meme pour tous les essais d'un extrait. Le niveau ne compte pas : il se cale apres."""
    a = np.maximum(cible["db"] - cible["crete"], -PLANCHER)
    b = essai["db"][:len(a)]
    decalage = 0.0
    if essai["crete"] < -90:
        return 99.0
    for _ in range(2):
        e = np.maximum(b - essai["crete"] + decalage, -PLANCHER) - a
        decalage -= float((e * poids).sum() / poids.sum())
    e = np.maximum(b - essai["crete"] + decalage, -PLANCHER) - a
    # Le ou la piste est muette mais le melange fort, on ne sait pas : poids faible. Au-dessus du melange, on sait : le son n'y est pas.
    v = np.maximum(b - essai["crete"] + decalage, -PLANCHER)
    trop = np.maximum(v - np.maximum(cible.get("plafond", a), a) - 3, 0) * (1 + v / PLANCHER)
    p = poids.sum(0)
    lt = np.maximum(essai["ltas"] - essai["ltas"].max(), -PLANCHER) - np.maximum(cible["ltas"] - cible["ltas"].max(), -PLANCHER)
    return float((np.abs(e) * poids).sum() / poids.sum() + trop.mean() + 0.3 * (np.abs(lt) * p).sum() / p.sum()
                 + 0.15 * (np.abs(essai["largeur"] - cible["largeur"]) * p).sum() / p.sum())


def ponderer(cible, part):
    """Ce qui est fort compte plus ; ce qui n'appartient pas surement au son (part de la piste dans le melange) compte moins."""
    n = 1 + np.maximum(cible["db"] - cible["crete"], -PLANCHER) / PLANCHER
    return (0.15 + n) * part


# --- Le moteur ----------------------------------------------------------------------------------------------------------
class Moteur:
    def __init__(self, chemin, jeu=None):
        self.p = subprocess.Popen([str(chemin)], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.noms = self.demander("reglages").split()
        if jeu:
            self.jeu(**jeu)

    def demander(self, ligne):
        self.p.stdin.write((ligne + "\n").encode())
        self.p.stdin.flush()
        return self.p.stdout.readline().decode()

    def usine(self):
        sons, ligne = {}, self.demander("usine")
        while ligne.strip() != "fin":
            id_, *v = ligne.split()
            sons[id_] = dict(zip(self.noms, map(float, v)))
            ligne = self.p.stdout.readline().decode()
        return sons

    def jeu(self, role, bpm, noires, secondes, notes):
        self.n = round(secondes * FE)
        self.p.stdin.write((f"jeu {ROLES[role]} {bpm} {noires} {secondes} {len(notes)} " + " ".join(f"{a} {b} {c} {v}" for a, b, c, v in notes) + "\n").encode())

    def joue(self, r):
        self.p.stdin.write(("joue " + " ".join(f"{r[n]:.6g}" for n in self.noms) + "\n").encode())
        self.p.stdin.flush()
        x = np.frombuffer(self.p.stdout.read(8 * self.n), np.float32).reshape(2, -1)
        return np.nan_to_num(x)


# --- Chercher -----------------------------------------------------------------------------------------------------------
def elaguer(tache):
    """Retire ce qui ne s'entend pas : une source, un filtre ou un effet dont l'absence coute moins de 0,06 dB."""
    e, r = tache
    limite = e + 0.15  # en tout
    for vide in ({"b_niveau": 0.0}, {"grave": 0.0}, {"bruit": 0.0}, {"routage": 0.0}, {"baffle": 0.0}, {"onde_dose": 0.0}, {"vibrato_dose": 0.0},
                 {"tremble_dose": 0.0}, {"saule_dose": 0.0}, {"sequoia_dose": 0.0}, {"a_epaisseur": 0.0}, {"b_epaisseur": 0.0}):
        if any(r[k] != v for k, v in vide.items()):
            n = ecart({**r, **vide})
            if n < min(e + 0.06, limite):
                e, r = n, {**r, **vide}
    return e, r


def vers_unite(nom, v):
    a, b, e = CONTINUS[nom]
    return float(np.clip(np.log(max(v, a) / a) / np.log(b / a) if e == "log" else (v - a) / (b - a), 0, 1))


def depuis_unite(nom, u):
    a, b, e = CONTINUS[nom]
    return float(a * (b / a) ** u if e == "log" else a + u * (b - a))


ici = {}


def ouvrier(moteur, jeu, cible, poids, libres):
    ici.update(m=Moteur(moteur), jeu=jeu, cible=cible, poids=poids, libres=libres)


def deplacer(notes, r):
    return [(max(0.0, a + r["decalage"]), max(0.02, d * r["tenue"]), n, v) for a, d, n, v in notes]


def ecart(r):
    cle = (r["decalage"], r["tenue"])
    if ici.get("cle") != cle:
        ici["m"].jeu(**{**ici["jeu"], "notes": deplacer(ici["jeu"]["notes"], r)})
        ici["cle"] = cle
    return comparer(ici["cible"], mesurer(*ici["m"].joue(r)), ici["poids"])


def essayer(tache):
    """Une recherche locale (CMA-ES) sur les reglages continus, a partir de `r`. generations = 0 : une simple mesure."""
    r, generations, population, sigma, graine = tache
    noms = ici["libres"]
    if generations == 0:
        return ecart(r), r
    n, alea = len(noms), np.random.default_rng(graine)
    moyenne = np.array([vers_unite(k, r[k]) for k in noms])
    mu = population // 2
    w = np.log(mu + 0.5) - np.log(np.arange(1, mu + 1))
    w /= w.sum()
    mueff = 1 / (w**2).sum()
    cs, cc = (mueff + 2) / (n + mueff + 5), (4 + mueff / n) / (n + 4 + 2 * mueff / n)
    c1 = 2 / ((n + 1.3) ** 2 + mueff)
    cmu = min(1 - c1, 2 * (mueff - 2 + 1 / mueff) / ((n + 2) ** 2 + mueff))
    damps, attendu = 1 + cs + 2 * max(0, np.sqrt((mueff - 1) / (n + 1)) - 1), np.sqrt(n) * (1 - 1 / (4 * n) + 1 / (21 * n * n))
    C, ps, pc = np.eye(n), np.zeros(n), np.zeros(n)
    complet = lambda u: {**r, **{k: depuis_unite(k, x) for k, x in zip(noms, np.clip(u, 0, 1))}}
    meilleur = (ecart(r), r)
    for g in range(generations):
        val, vec = np.linalg.eigh(C)
        racine = np.sqrt(np.maximum(val, 1e-12))
        y = (alea.standard_normal((population, n)) * racine) @ vec.T
        u = moyenne + sigma * y
        notes = []
        for v in u:
            p = complet(v)
            e = ecart(p)
            if e < meilleur[0]:
                meilleur = (e, p)
            notes.append(e + 20 * float(((v - np.clip(v, 0, 1)) ** 2).sum()))
        ordre = np.argsort(notes)[:mu]
        pas = w @ y[ordre]
        moyenne = moyenne + sigma * pas
        ps = (1 - cs) * ps + np.sqrt(cs * (2 - cs) * mueff) * (vec @ ((vec.T @ pas) / racine))
        h = np.linalg.norm(ps) / np.sqrt(1 - (1 - cs) ** (2 * (g + 1))) < (1.4 + 2 / (n + 1)) * attendu
        pc = (1 - cc) * pc + h * np.sqrt(cc * (2 - cc) * mueff) * pas
        C = (1 - c1 - cmu) * C + c1 * np.outer(pc, pc) + cmu * (y[ordre].T * w) @ y[ordre]
        sigma *= float(np.exp((cs / damps) * (np.linalg.norm(ps) / attendu - 1)))
    return meilleur


def distincts(resultats, nombre, cles=("a_moteur", "b_moteur", "geste", "f1_type")):
    vus, garde = set(), []
    for e, r in sorted(resultats, key=lambda x: x[0]):
        c = tuple(int(r[k]) for k in cles)
        if c not in vus:
            vus.add(c)
            garde.append((e, r))
    return garde[:nombre]


def chercher(moteur, jeu, cible, poids, coeurs, rapide=False, dire=print):
    role = jeu["role"]
    m = Moteur(moteur)
    usine = m.usine()
    m.p.stdin.close()
    libres = [k for k in CONTINUS if not (role == "basse" and k in SANS_EFFET + ("tremble_hertz", "saule_retours", "saule_couleur", "sequoia_taille", "sequoia_couleur"))]
    for r in usine.values():
        r.update(decalage=0.0, tenue=1.0)
    if role == "basse":
        for r in usine.values():
            r.update({k: 0.0 for k in SANS_EFFET})
    with Pool(coeurs, ouvrier, (moteur, jeu, cible, poids, libres)) as bassin:
        lancer = lambda taches: sorted(bassin.imap_unordered(essayer, taches, chunksize=1), key=lambda x: x[0])
        # 1. Les sons d'usine, a l'octave ecrite et a ses voisines.
        noms, taches = [], []
        for id_, r in usine.items():
            for o in (-1, 0, 1):
                if all(-2 <= r[k] + o <= 2 for k in ("a_octave", "b_octave")):
                    taches.append(({**r, "a_octave": r["a_octave"] + o, "b_octave": r["b_octave"] + o}, 0, 0, 0, 0))
                    noms.append(id_)
        mesures = bassin.map(essayer, taches, chunksize=8)
        classe = sorted(zip([x[0] for x in mesures], noms))
        proches = list(dict.fromkeys((n, round(e, 2)) for e, n in classe[:8]))
        dire(f"son d'usine le plus proche : {classe[0][1]}, ecart {classe[0][0]:.2f} dB")
        meilleurs = distincts(mesures, 4 if rapide else 12)
        # 2. Affiner chacun un peu, 3. changer les choix un par un autour des meilleurs, 4. finir.
        meilleurs = lancer([(r, 10 if rapide else 22, 14, 0.15, i) for i, (_, r) in enumerate(meilleurs)])
        dire(f"apres reglage des {len(meilleurs)} plus proches : {meilleurs[0][0]:.2f} dB")
        for tour in range(1 if rapide else 3):
            taches = [{**r, k: float(v)} for _, r in meilleurs[:3] for k, valeurs in CHOIX.items() for v in valeurs
                      if v != r[k] and not (role == "basse" and k.startswith(("tremble", "saule")))]
            essais = distincts(bassin.map(essayer, [(r, 0, 0, 0, 0) for r in taches], chunksize=8), 8 if rapide else 18, tuple(CHOIX))
            essais = lancer([(r, 8, 12, 0.08, i) for i, (_, r) in enumerate(essais)]) + meilleurs[:3]
            meilleurs = distincts(essais, 6, ("a_moteur", "b_moteur", "geste", "f1_type", "routage", "a_octave", "b_octave"))
            meilleurs = lancer([(r, 12, 14, 0.08, i) for i, (_, r) in enumerate(meilleurs)])
            dire(f"tour {tour + 1} : {meilleurs[0][0]:.2f} dB")
        meilleurs = lancer([(meilleurs[i % 3][1], 15 if rapide else 45, 16, 0.06, 100 + i) for i in range(3 if rapide else 6)])
        meilleurs = sorted(bassin.map(elaguer, meilleurs[:4], chunksize=1), key=lambda x: x[0])
        dire(f"fin : {meilleurs[0][0]:.2f} dB")
    return {"ecart": meilleurs[0][0], "reglages": meilleurs[0][1], "usine": proches}


# --- L'extrait et ses notes ---------------------------------------------------------------------------------------------
def secondes(t):
    v = 0.0
    for p in str(t).split(":"):
        v = 60 * v + float(p)
    return v


def lire(chemin, debut=None, duree=None):
    import soundfile as sf
    with tempfile.TemporaryDirectory() as d:
        w = Path(d) / "x.wav"
        coupe = (["-ss", str(debut)] if debut is not None else []) + (["-t", str(duree)] if duree else [])
        subprocess.run(["ffmpeg", "-v", "error", "-y", *coupe, "-i", str(chemin), "-ac", "2", "-ar", str(FE), "-c:a", "pcm_f32le", str(w)], check=True)
        return sf.read(w, dtype="float32", always_2d=True)[0].T


def separer(x):
    """Les quatre pistes de Demucs, a 48 kHz. Le premier appel telecharge le modele."""
    import torch
    from demucs.apply import apply_model
    from demucs.pretrained import get_model
    from scipy.signal import resample_poly
    coeurs = max(1, (os.cpu_count() or 2) // 2)
    torch.set_num_threads(2)  # Demucs coupe le morceau en bouts de 8 s : un bout par paire de coeurs va plus vite que tous sur le meme
    modele = get_model("htdemucs").eval()
    y = torch.tensor(resample_poly(x, 147, 160, axis=1).astype(np.float32))
    moyenne, force = y.mean(), y.std() + 1e-9
    with torch.no_grad():
        s = apply_model(modele, ((y - moyenne) / force)[None], device="cpu", shifts=1, overlap=0.25, split=True, num_workers=coeurs // 2)[0] * force + moyenne
    return {n: resample_poly(p.numpy(), 160, 147, axis=1)[:, :x.shape[1]].astype(np.float32) for n, p in zip(modele.sources, s)}


def hauteur(y, sr, bas, haut):
    """Hauteur d'un bout de son par YIN sur le bout entier : (midi, defaut), defaut 0 = parfaitement periodique. Tient sur trois periodes."""
    n, tmax = len(y), min(int(sr / bas) + 2, len(y) // 2)
    tmin = max(2, int(sr / haut))
    if tmax <= tmin + 2:
        return np.nan, 1.0
    y = y - y.mean()
    w = n - tmax
    f = np.fft.rfft(y[:w], 2 * n), np.fft.rfft(y, 2 * n)
    croise = np.fft.irfft(np.conj(f[0]) * f[1])[:tmax + 1]
    e = np.concatenate([[0], np.cumsum(y**2)])
    d = e[w] + (e[np.arange(tmax + 1) + w] - e[np.arange(tmax + 1)]) - 2 * croise
    d[0] = 0
    c = np.ones(tmax + 1)
    c[1:] = d[1:] * np.arange(1, tmax + 1) / (np.cumsum(d[1:]) + 1e-12)
    z = c[tmin:tmax]
    creux = np.flatnonzero((z[1:-1] < z[:-2]) & (z[1:-1] <= z[2:])) + 1
    if not len(creux):
        return np.nan, 1.0
    bons = creux[z[creux] < z[creux].min() + 0.1]  # le premier bon creux : sinon on tombe une octave trop bas
    t = tmin + bons[0]
    g, m, h = c[t - 1], c[t], c[t + 1] if t < tmax else c[t]
    t = t + 0.5 * (g - h) / (g - 2 * m + h + 1e-12)
    return 69 + 12 * np.log2(sr / t / 440), float(max(m, 0))


def notes_seules(x, grave):
    """Une note a la fois : les attaques, la hauteur entre deux attaques, la duree par la chute du niveau."""
    import librosa
    sr, pas = 24000, 120  # une image toutes les 5 ms
    m = librosa.resample(x.mean(0), orig_sr=FE, target_sr=sr)
    bas, haut = (27, 330) if grave else (65, 2100)
    e = librosa.feature.rms(y=m, frame_length=480, hop_length=pas)[0]
    db = 20 * np.log10(e + 1e-9)
    db -= np.percentile(db, 98)
    force = librosa.onset.onset_strength(y=m, sr=sr, hop_length=pas, n_fft=512, n_mels=40, fmax=6000)
    attaques = librosa.onset.onset_detect(onset_envelope=force, sr=sr, hop_length=pas, units="frames", delta=0.08, wait=10, pre_max=6, post_max=6)
    bouts = []
    for a, b in zip(attaques, list(attaques[1:]) + [len(db)]):
        # Une note liee change de hauteur sans attaque : on relit les bouts longs par fenetres de 60 ms.
        coupes, avant = [a], None
        if (b - a) * pas > 0.25 * sr:
            h = [hauteur(m[i * pas:i * pas + int((0.1 if grave else 0.06) * sr)], sr, bas, haut) for i in range(a, b - 12, 6)]
            for k in range(2, len(h) - 2):
                p, q = h[k - 2], h[k + 2]
                if max(p[1], q[1], h[k + 1][1]) < 0.15 and abs(q[0] - p[0]) > 0.8 and abs(h[k + 1][0] - q[0]) < 0.4 and a + 6 * k - coupes[-1] > 16:
                    coupes.append(a + 6 * k)
        bouts += list(zip(coupes, coupes[1:] + [b]))
    notes, defauts, faux = [], [], []
    for a, b in bouts:
        niveau = db[a:b].max() if b > a else -99
        if niveau < -18:  # un echo ou un reste de la separation
            continue
        sous = np.flatnonzero(db[a:b] < niveau - 14)
        sous = sous[sous > np.argmax(db[a:b])]
        fin = a + (sous[0] if len(sous) else b - a)
        h, defaut = hauteur(m[a * pas:min(fin + 2, a + 100) * pas], sr, bas, haut)
        if not np.isfinite(h) or defaut > 0.5:
            continue
        defauts.append(defaut)
        faux.append(h)
        # Une attaque douce est detectee en retard : la note part ou le niveau commence a monter.
        tot = max(0, a - 16)
        creux = tot + int(np.argmin(db[tot:a + 3]))
        depart = creux + int(np.argmax(db[creux:a + 6] > db[creux] + 3)) if not grave and (db[creux:a + 6] > db[creux] + 3).any() else a
        monte = db[a:min(b, a + 8)].max() - db[max(0, a - 8):a + 1].min()
        if notes and monte < (3 if grave else 5) and abs(notes[-1][2] - h) < 0.5 and a * pas / sr - notes[-1][0] - notes[-1][1] < 0.03:
            notes[-1][1] = fin * pas / sr - notes[-1][0]  # le meme son qui continue : pas une nouvelle note
            continue
        notes.append([depart * pas / sr, max(0.03, (fin - depart) * pas / sr), h, niveau])
    if not notes:
        return [], 0.0, 1.0
    # Le morceau n'est pas toujours accorde a 440 : l'ecart commun a toutes les notes est retire avant d'arrondir.
    tour = np.angle(np.mean(np.exp(2j * np.pi * np.array(faux)))) / (2 * np.pi)
    for n in notes:
        n[2] = int(round(n[2] - tour))
    return notes, 1.0 - float(np.median(defauts)), float(tour)


def pistes_du_morceau(morceau, large, dossier):
    """Le morceau entier separe une fois pour toutes : les roles suivants repartent de ces fichiers."""
    import soundfile as sf
    ou = dossier / "_pistes" / re.sub(r"[^a-z0-9]+", "-", morceau.stem.lower()).strip("-")
    if not all((ou / f"{n}.flac").exists() for n in STEMS.values()):
        ou.mkdir(parents=True, exist_ok=True)
        for n, x in separer(large).items():
            sf.write(ou / f"{n}.tmp.flac", np.clip(x.T, -1, 1), FE, subtype="PCM_24", format="FLAC")
            (ou / f"{n}.tmp.flac").replace(ou / f"{n}.flac")
    return {n: sf.read(ou / f"{n}.flac", dtype="float32", always_2d=True)[0].T for n in STEMS.values()}


def notes_en_accord(x):
    import soundfile as sf
    from basic_pitch import ICASSP_2022_MODEL_PATH
    from basic_pitch.inference import predict
    with tempfile.TemporaryDirectory() as d:
        sf.write(Path(d) / "x.wav", x.T, FE)
        _, _, ev = predict(str(Path(d) / "x.wav"), ICASSP_2022_MODEL_PATH, onset_threshold=0.5, frame_threshold=0.3, minimum_note_length=80)
    return sorted([float(a), float(b - a), int(n), 20 * np.log10(float(v) + 1e-6)] for a, b, n, v, *_ in ev if v > 0.2)


def trouver_les_notes(x, role):
    if role in UNE_NOTE or role == "arpege":
        notes, surete, faux = notes_seules(x, role == "basse")
    else:
        notes, surete, faux = notes_en_accord(x), 1.0, 0.0
    fort = max((n[3] for n in notes), default=0)
    # Velocite : 0,75 pour la note la plus forte, sous le seuil d'accent de Humus.
    return [(round(a, 4), round(round(a + d, 4) - round(a, 4), 4), n, round(float(np.clip(0.75 * 10 ** ((v - fort) / 40), 0.2, 0.75)), 3)) for a, d, n, v in notes], surete, faux


# --- Ecrire -------------------------------------------------------------------------------------------------------------
MOTEURS = "analogique harmoniques voyelles resonance creuse fmDouce fmCreuse fmCloche".split()
TYPES = "echelle passeBas passeBande passeHaut".split()
GESTES = "frappe pince souffle frotte tenu".split()
ROUTAGES = "seul serie parallele separes".split()
PAS_ONDE = "p8mes p4mes p2mes p1mes p2 p4p p4 p8p p4t p8 p16p p8t p16 p16t p32".split()
FORMES = "sinus rampe carre hasard derive".split()
SORTES_T, SORTES_S = "choeur tremolo phaser".split(), "pingPong stereo bande".split()
PAS_S = "pMesure pBlanche pNoirePointee pNoire pCrochePointee pNoireTriolet pCroche pDoublePointee pCrocheTriolet pDouble pTriple".split()


def en_cpp(r):
    """Le corps d'un son dans Sons.h, puis ses effets pour Dosages.h."""
    f = lambda v, n=2: f"{v:.{n}f}f" if round(v, n) else "0.0f"
    i = lambda k: int(round(r[k]))
    couche = lambda c: f"{{ {MOTEURS[i(c + '_moteur')]}, {f(r[c + '_forme'])}, {f(r[c + '_epaisseur'])}, {f(r[c + '_niveau'])}, {i(c + '_octave')}, {f(r[c + '_accord'], 1)}, {f(r[c + '_fin'], 1)} }}"
    filtre = lambda c: f"{{ {TYPES[i(c + '_type')]}, {r[c + '_coupure']:.0f}.0f, {f(r[c + '_resonance'])}, {f(r[c + '_balayage'])}, {f(r[c + '_suivi'])} }}"
    s = [f"r.a = {couche('a')};"]
    if r["b_niveau"] > 0.02:
        s.append(f"r.b = {couche('b')};")
    if r["grave"] > 0.02:
        s.append(f"r.grave = {f(r['grave'])};" + (" r.graveOctaves = 2;" if i("grave_octaves") == 2 else "") + (" r.graveCarre = true;" if i("grave_carre") else ""))
    if r["bruit"] > 0.01:
        s.append(f"r.bruit = {f(r['bruit'])}; r.bruitCouleur = {f(r['bruit_couleur'])};")
    s.append(f"r.f1 = {filtre('f1')};")
    if i("routage"):
        s.append(f"r.f2 = {filtre('f2')}; r.routage = Routage::{ROUTAGES[i('routage')]};")
    s.append(f"r.geste = {GESTES[i('geste')]}; r.duree = {f(r['duree'])}; r.saturation = {f(r['saturation'])}; r.baffle = {f(r['baffle'])}; r.accent = {f(r['accent'])}; r.espace = {f(r['espace'])};")
    s.append(f"r.glisse = {f(r['glisse'], 3)}; {'r.modeGlisse = ModeGlisse::toujours; ' if i('mode_glisse') else ''}r.phaseZero = {'true' if i('phase_zero') else 'false'};")
    if abs(r["onde_dose"]) > 0.015:
        s.append(f"r.ondes[0] = {{ FormeOnde::{FORMES[i('onde_forme')]}, true, {PAS_ONDE[i('onde_pas')]}, 1.0f, false }}; lier (r, sOnde1, cCoupure1, {f(r['onde_dose'])});")
    if r["vibrato_dose"] > 0.001:
        s.append(f"vibrato (r, {f(r['vibrato_hertz'], 1)}, {f(r['vibrato_dose'], 3)});")
    e = "d"
    if r["tremble_dose"] > 0.03:
        e += f".tremble (T::{SORTES_T[i('tremble_sorte')]}, {f(r['tremble_dose'])}, {f(r['tremble_hertz'])})"
    if r["saule_dose"] > 0.03:
        e += f".saule (S::{SORTES_S[i('saule_sorte')]}, {PAS_S[i('saule_pas')]}, {f(r['saule_dose'])}, {f(r['saule_retours'])}, {f(r['saule_couleur'])})"
    if r["sequoia_dose"] > 0.03:
        e += f".sequoia ({f(r['sequoia_dose'])}, {f(r['sequoia_taille'])}, {f(r['sequoia_couleur'])}, {1000 * r['sequoia_recul']:.0f}.0f)"
    return "\n".join(s) + ("\n// effets (Dosages.h) : " + e + ";" if e != "d" else "") + "\n"


def resume(m, notes):
    """Ce qu'on entend, en chiffres : pour relire une fiche sans l'audio."""
    p = 10 ** (m["db"] / 10)
    centre = (p * CENTRES).sum(1) / (p.sum(1) + 1e-12)
    niveau = m["db"].max(1)
    actif = niveau > m["crete"] - 25
    forme = []
    for a, d, *_ in notes:
        i = int(a * 100)
        s = niveau[i:i + max(4, int(d * 100) + 4)]
        c = centre[i:i + len(s)]
        if len(s) > 3:
            k = int(np.argmax(s))
            forme.append((k * 10, c[k], c[-1]))
    part = lambda bas, haut: float(10 * np.log10(p[:, (CENTRES >= bas) & (CENTRES < haut)].sum() / p.sum() + 1e-9))
    med = lambda k: float(np.median([x[k] for x in forme])) if forme else None
    return {"centre_hz": float(np.median(centre[actif])), "attaque_ms": med(0), "centre_attaque_hz": med(1), "centre_fin_hz": med(2),
            "part_db": {"sous_120": part(0, 120), "120_500": part(120, 500), "500_2k": part(500, 2000), "2k_8k": part(2000, 8000), "sur_8k": part(8000, 30000)},
            "largeur_db": float((m["largeur"] * p.sum(0)).sum() / p.sum())}


def reperer(pistes, melange, piste, role, duree, dire=print):
    """Les passages ou le son est le plus seul dans sa piste et ou ses notes se lisent le mieux. Rend le debut du meilleur, en secondes."""
    x, n, pas = pistes[piste], int(duree * FE), int(4 * FE)
    force = lambda y: float((y**2).mean()) + 1e-12
    fond, essais = force(x), []
    for i in range(0, x.shape[1] - n, pas):
        y = x[:, i:i + n]
        if force(y) > 0.3 * fond:
            essais.append((10 * np.log10(force(y) / force(melange[:, i:i + n])), i))
    essais.sort(reverse=True)
    choix = []
    for part, i in essais[:24]:
        notes, surete, _ = trouver_les_notes(x[:, i:i + n], role)
        if len(notes) >= 3:
            choix.append((part / 6 + 4 * surete, i / FE, part, surete, len(notes)))
    choix.sort(reverse=True)
    for _, t, part, surete, nombre in choix[:5]:
        dire(f"passage a {int(t // 60)}:{t % 60:04.1f} : {part:.1f} dB du melange, surete {surete:.2f}, {nombre} notes")
    if not choix:
        raise SystemExit("aucun passage clair pour ce role dans ce morceau")
    return choix[0][1]


def tailler(x, melange, role, bpm, noires, moteur, coeurs, rapide, dossier, infos):
    """x : le son vise, isole, stereo a 48 kHz. melange : le morceau entier au meme endroit, ou None."""
    import soundfile as sf
    notes, surete, faux = infos.pop("notes", None) or trouver_les_notes(x, role)
    if not notes:
        raise SystemExit("aucune note trouvee : choisir un passage ou le son est plus seul")
    print(f"{len(notes)} notes, de {min(n[2] for n in notes)} a {max(n[2] for n in notes)}, surete {surete:.2f}, accord decale de {faux:+.2f} demi-ton, {bpm:.1f} BPM", flush=True)
    cible = mesurer(*x)
    part = np.ones_like(cible["db"])
    if melange is not None:
        m = mesurer(*melange)["db"]
        cible["plafond"] = m - cible["crete"]
        part = np.clip(10 ** ((cible["db"] - m) / 10), 0.02, 1.0)
    debut = max(0, int(notes[0][0] * 100) - 2)
    part[:debut] = 0  # avant la premiere note : la queue de la precedente, que le moteur ne joue pas
    jeu = dict(role=role, bpm=bpm, noires=noires, secondes=x.shape[1] / FE, notes=notes)
    resultat = chercher(moteur, jeu, cible, ponderer(cible, part), coeurs, rapide, lambda t: print(t, flush=True))
    dossier.mkdir(parents=True, exist_ok=True)
    notes = jeu["notes"] = deplacer(notes, resultat["reglages"])
    y = Moteur(moteur, jeu).joue(resultat["reglages"])
    y = y * min(0.9 / (np.abs(y).max() + 1e-9), np.sqrt((x**2).mean() / ((y**2).mean() + 1e-12)))
    sf.write(dossier / "cible.wav", x.T, FE)
    sf.write(dossier / "humus.wav", y.T, FE)
    fiche = {**infos, "role": role, "bpm": bpm, "surete_des_notes": surete, "accord_demi_ton": faux, "notes": notes, "mesures_cible": resume(cible, notes),
             "mesures_humus": resume(mesurer(*y), notes), **resultat}
    (dossier / "fiche.json").write_text(json.dumps(fiche, indent=1, ensure_ascii=False), encoding="utf-8")
    (dossier / "reglages.txt").write_text(en_cpp(resultat["reglages"]), encoding="utf-8")
    print(en_cpp(resultat["reglages"]))
    return fiche


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("morceau", type=Path)
    p.add_argument("--role", choices=list(ROLES), required=True)
    p.add_argument("--a", default="auto", help="ou commence le son, en minutes:secondes ; auto : le passage ou il est le plus seul")
    p.add_argument("--duree", type=float, default=4.0)
    p.add_argument("--piste", choices=[*STEMS, "tout"], help="tout : ne pas separer, le son est deja seul")
    p.add_argument("--bpm", type=float)
    p.add_argument("--nom")
    p.add_argument("--sortie", type=Path, default=Path.home() / "humus-tailler")
    p.add_argument("--moteur", type=Path, default=Path(__file__).with_name("Humus_tailler" + (".exe" if os.name == "nt" else "")))
    p.add_argument("--coeurs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    p.add_argument("--rapide", action="store_true")
    o = p.parse_args()
    if not o.moteur.exists():
        raise SystemExit(f"moteur introuvable : {o.moteur} (cible Humus_tailler du CMake)")
    import librosa
    piste = STEMS.get(o.piste, PISTE.get(o.role, "other"))
    debut = None if o.a == "auto" else secondes(o.a)
    marge = 0.0 if debut is None else min(debut, 8.0)  # Demucs et le tempo ont besoin d'entendre autour
    large = lire(o.morceau) if debut is None else lire(o.morceau, debut - marge, marge + o.duree + 12.0)
    pistes = {piste: large} if o.piste == "tout" else pistes_du_morceau(o.morceau, large, o.sortie) if debut is None else separer(large)
    if debut is None:
        debut = marge = reperer(pistes, large, piste, o.role, o.duree, lambda t: print(t, flush=True))
    bpm = o.bpm or float(np.atleast_1d(librosa.feature.tempo(y=librosa.resample(large[:, :90 * FE].mean(0), orig_sr=FE, target_sr=22050), sr=22050, start_bpm=120))[0])
    a, b = int(marge * FE), int((marge + o.duree) * FE)
    melange = None if o.piste == "tout" else large[:, a:b]
    x = pistes[piste]
    nom = o.nom or re.sub(r"[^a-z0-9]+", "-", o.morceau.stem.lower()).strip("-")[:40] + f"-{o.role}-{int(debut)}"
    tailler(x[:, a:b], melange, o.role, bpm, 0.0, o.moteur, o.coeurs, o.rapide, o.sortie / nom, {"morceau": o.morceau.name, "a": debut})


if __name__ == "__main__":
    main()
