"""Mesure une liste de morceaux de reference sur la grille des doubles croches : pistes separees, notes, equilibre. Tout reste sur ce PC.

usage : python outils/mesurer_morceaux.py <liste.json> <dossier de sortie> [fils coeurs]      (numpy, librosa, torch, demucs, psutil)
liste.json : [{"n": 1, "titre": "...", "f": "<fichier>", "temps": [secondes de chaque temps], "rang": [1, 2, 3, 4, ...]}]
`temps` et `rang` (la place du temps dans la mesure) viennent d'une grille Rekordbox ; sans eux, le tempo est cherche ici
(autour de `bpm` s'il est donne) et le premier temps de la mesure reste inconnu.
On garde des nombres (<n>.npz) : par double croche, l'energie de chaque piste en sept bandes et celle de ses notes ;
par morceau, le timbre moyen de la basse et du reste. MESURER_PISTES=<dossier> garde aussi les pistes (<n>-bass.flac, ...),
pour d'autres mesures sans refaire la separation : une centaine de Mo par morceau, a effacer apres. Relance, il reprend ou il s'est arrete.
Plusieurs a la fois : chacun reserve son morceau par un fichier <n>.pris (a effacer avant de relancer apres un arret brutal).
`fils` et `coeurs` (0,2,4) : sur un processeur a coeurs inegaux, un calcul par sorte de coeur va plus vite qu'un seul sur tous.
"""
import json, os, sys, time, traceback
FILS = int(sys.argv[3]) if len(sys.argv) > 3 else 6
for v in ("OMP_NUM_THREADS", "MKL_NUM_THREADS", "OPENBLAS_NUM_THREADS"):
    os.environ[v] = str(FILS)
import numpy as np, librosa, soundfile

FE = 44100
LIM = [20, 60, 120, 250, 500, 2000, 6000, 16000]


def grille(e, x, bat):
    if e.get("temps") and len(e["temps"]) > 32:
        return np.array(e["temps"]), np.array(e["rang"]), "rekordbox"
    y = librosa.resample(x.mean(0), orig_sr=FE, target_sr=22050)
    tempo, b = librosa.beat.beat_track(y=y, sr=22050, units="time", tightness=400)
    # Tempo fixe ? On cherche le battement regulier qui suit le mieux les coups du grave ; sa phase donne le temps.
    b0 = librosa.resample(bat.mean(0), orig_sr=FE, target_sr=22050)
    g = librosa.feature.melspectrogram(y=b0, sr=22050, n_fft=1024, hop_length=128, n_mels=8, fmax=140).sum(0)
    g = np.maximum(np.diff(np.log(g + 1e-3 * g.max()), prepend=0), 0)
    g[:2] = 0
    t, base = np.arange(len(g)) * 128 / 22050, float(e.get("bpm") or np.atleast_1d(tempo)[0])
    force = lambda q: abs((g * np.exp(-2j * np.pi * t * q / 60)).sum()) / (g.sum() + 1e-9)
    Q = np.arange(base * .97, base * 1.03, 2.0 / t[-1])
    q = max(Q, key=force)
    q = max(np.linspace(q - 3 / t[-1], q + 3 / t[-1], 41), key=force)
    if force(q) < .1:
        return np.asarray(b), 1 + np.arange(len(b)) % 4, "librosa"
    phase = -np.angle((g * np.exp(-2j * np.pi * t * q / 60)).sum()) / (2 * np.pi) * 60 / q
    T = np.arange(phase % (60 / q), t[-1], 60 / q)
    return T, 1 + np.arange(len(T)) % 4, "tempo fixe"


def spectre(m, n=4096, h=1024):
    y = np.pad(m, (n // 2, n))
    N, w = 1 + len(m) // h, np.hanning(n).astype("f4")
    S = np.empty((N, n // 2 + 1), "f4")
    for i in range(0, N, 512):
        S[i:i + 512] = np.abs(np.fft.rfft(np.stack([y[j * h:j * h + n] for j in range(i, min(N, i + 512))]) * w)) ** 2 / n
    return S


def cases(v, t16, h, fe=FE):
    """La moyenne des trames de v dans chaque double croche."""
    b = np.clip(np.round(t16 * fe / h).astype(int), 0, len(v) - 1)
    d = np.maximum(b[1:], b[:-1] + 1)
    c = np.cumsum(np.vstack([np.zeros_like(v[:1]), v]).astype("f8"), 0)
    return ((c[d] - c[b[:-1]]) / (d - b[:-1])[:, None]).astype("f4")


def recaler(T, bat):
    """Deplace la grille d'un bloc (un quart de double croche a une double croche) pour que les temps tombent sur l'attaque de la grosse caisse."""
    g = librosa.feature.melspectrogram(y=bat.mean(0), sr=FE, n_fft=1024, hop_length=128, n_mels=8, fmax=140).sum(0)
    g = np.maximum(np.diff(np.log(g + 1e-3 * g.max()), prepend=0), 0)
    g[:2] = 0
    t = np.arange(len(g)) * 128 / FE
    k = np.clip(np.searchsorted(T, t, "right") - 1, 0, len(T) - 2)
    ph = (t - T[k]) / np.diff(T)[k]
    h = np.bincount((ph % 1 * 96).astype(int) % 96, weights=g * ((ph >= 0) & (ph < 1)), minlength=96)
    h = h + np.roll(h, 1) + np.roll(h, -1)
    pres = np.arange(-20, 21)
    m = pres[np.argmax(h[pres] * (1 - np.abs(pres) / 60))]
    return (T + m / 96 * np.median(np.diff(T)), m / 96) if h[m] > 2.5 * np.median(h) else (T, 0.)


def mesurer(e, modele, ou):
    import torch
    from demucs.apply import apply_model
    garde = os.environ.get("MESURER_PISTES")
    fichiers = [os.path.join(garde, f"{e['n']}-{nom}.flac") for nom in modele.sources] if garde else []
    if fichiers and all(map(os.path.exists, fichiers)):                    # deja separe : on ne refait que les mesures
        S = np.stack([soundfile.read(f, dtype="float32")[0].T for f in fichiers])
        x = S.sum(0)
    else:
        x, _ = librosa.load(e["f"], sr=FE, mono=False, duration=600)
        x = np.atleast_2d(x)
        x = np.vstack([x, x]) if len(x) == 1 else x
        X = torch.tensor(x, dtype=torch.float32)
        mo, ec = X.mean(), X.std()
        with torch.inference_mode():
            S = apply_model(modele, ((X - mo) / ec)[None], split=True, overlap=.1, shifts=0, device="cpu")[0].numpy() * float(ec)
        for f, p in zip(fichiers, S):
            soundfile.write(f, np.clip(p.T, -1, 1), FE, subtype="PCM_16")
    T, rang, source = grille(e, x, S[modele.sources.index("drums")])
    T, decale = recaler(T, S[modele.sources.index("drums")])
    r = noter(x, dict(zip(modele.sources, S)), T, rang)
    np.savez_compressed(os.path.join(ou, f"{e['n']}.npz"), source=source, decale=decale, **r)
    return f"{source} {decale:+.2f}"


def noter(x, P, T, rang):
    """x : le melange ; P : les pistes bass, drums, other, vocals ; T : les temps. Tout en (2, n) a FE."""
    t16 = np.append((T[:-1, None] + np.diff(T)[:, None] * np.arange(4) / 4).ravel(), T[-1])
    t16 = t16[t16 < x.shape[1] / FE]
    r = dict(t16=t16, rang=rang)
    f = np.fft.rfftfreq(4096, 1 / FE)
    B7 = np.stack([(f >= a) & (f < b) for a, b in zip(LIM, LIM[1:])]).astype("f4").T
    o = np.geomspace(30, 16000, 49)
    B48 = np.stack([(f >= a) & (f < max(b, a + 11)) for a, b in zip(o, o[1:])]).astype("f4").T
    for nom, p in [("mix", x), *P.items()]:
        milieu, cote = spectre(p.mean(0)), spectre((p[0] - p[1]) / 2)
        r[nom], r[nom + "_cote"] = cases(milieu @ B7, t16, 1024), cases(cote @ B7, t16, 1024)
        if nom in ("bass", "other", "vocals"):
            bas, haut = (24, 84) if nom == "bass" else (40, 100)
            C = np.abs(librosa.cqt(librosa.resample(p.mean(0), orig_sr=FE, target_sr=11025), sr=11025, hop_length=256, fmin=librosa.midi_to_hz(bas),
                                   n_bins=haut - bas, bins_per_octave=12, filter_scale=.7 if nom == "bass" else 1)).T
            r[nom + "_notes"] = cases(C, t16, 256, 11025)
        if nom in ("bass", "other"):
            niveau = milieu.sum(1)
            r[nom + "_timbre"] = (milieu[niveau > np.percentile(niveau, 60)] @ B48).mean(0)
    return r


if __name__ == "__main__":
    liste, ou = json.load(open(sys.argv[1], encoding="utf-8")), sys.argv[2]
    if len(sys.argv) > 4:
        import psutil
        psutil.Process().cpu_affinity([int(c) for c in sys.argv[4].split(",")])
    import torch
    from demucs.pretrained import get_model
    torch.set_num_threads(FILS)
    os.makedirs(ou, exist_ok=True)
    m = get_model("htdemucs")
    m.eval()
    for e in liste:
        pris = os.path.join(ou, f"{e['n']}.pris")
        if os.path.exists(os.path.join(ou, f"{e['n']}.npz")):
            continue
        try:
            os.close(os.open(pris, os.O_CREAT | os.O_EXCL))
        except FileExistsError:
            continue
        d = time.time()
        try:
            print(e["n"], e["titre"], mesurer(e, m, ou), f"{time.time() - d:.0f} s", flush=True)
        except Exception as x:
            print(e["n"], "ECHEC", repr(x), flush=True)
            traceback.print_exc()
    print("FINI", flush=True)
