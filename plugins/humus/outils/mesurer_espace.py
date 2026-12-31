"""Mesure l'espace d'une piste separee (<n>-other.flac de mesurer_morceaux.py) : longueur des queues, echos cales au tempo, pompe, largeur.

usage : python outils/mesurer_espace.py <dossier des pistes> <dossier des .npz> <sortie.json> [piste]      (numpy, scipy, soundfile ; piste : other par defaut)
- Queue : les chutes libres (le niveau ne fait que descendre, d'au moins 12 dB) donnent un temps de chute de 60 dB par bande. Une note qu'on
  relache chute aussi : on garde la mediane et le quart le plus long, c'est la reverbe et le relachement ensemble.
- Echo : la ressemblance des attaques avec elles-memes, decalees de 1 a 8 doubles croches (-1 a 1). Un motif qui se repete compte aussi : ce
  chiffre ne se lit pas seul, il se compare a un rendu du preset. Une croche pointee (3) au-dessus de ses voisines (2 et 4) trahit un delai.
- Pompe : le niveau replie sur le temps, dans les mesures avec grosse caisse. Rendu : la profondeur en dB et le retour en temps.
"""
import glob, json, os, sys
import numpy as np, soundfile
from scipy.signal import butter, sosfiltfilt

BANDES = {"grave": (150, 500), "medium": (500, 2500), "aigu": (2500, 9000)}
ECARTS = [1, 1.5, 2, 3, 4, 6, 8]
FT = 200                                                                # trames par seconde


def niveau(m, fe, a, b):
    y = sosfiltfilt(butter(2, [a, b], "band", fs=fe, output="sos"), m) ** 2
    p = fe // FT
    return y[:len(y) // p * p].reshape(-1, p).mean(1)


def chutes(L, mini=12, rebond=4):
    """Les suites ou le niveau (dB) descend, avec des rebonds permis ; rendues en (debut, fin)."""
    out, i, n = [], 0, len(L)
    while i < n - 1:
        if L[i + 1] >= L[i]:
            i += 1; continue
        j, bas = i + 1, L[i + 1]
        while j < n - 1 and L[j + 1] < bas + rebond:
            j += 1; bas = min(bas, L[j])
        if L[i] - L[j] >= mini and j - i >= FT // 10:
            out.append((i, j))
        i = max(j, i + 1)
    return out


def espace(f, d):
    x, fe = soundfile.read(f, dtype="float32", always_2d=True)
    x = x[:, :2] if x.shape[1] > 1 else np.repeat(x, 2, 1)
    m, c = x.mean(1), (x[:, 0] - x[:, 1]) / 2
    t16 = d["t16"]; dc = float(np.median(np.diff(t16)))
    r = {}
    for nom, (a, b) in BANDES.items():
        L = 10 * np.log10(niveau(m, fe, a, b) + 1e-11)
        L = np.convolve(L, np.ones(12) / 12, "same")
        plancher = np.percentile(L, 95) - 55
        T = []
        for i, j in chutes(L):
            v = L[i:j]; v = v[v > plancher]
            if len(v) < FT // 10: continue
            t = np.arange(len(v)) / FT
            pente = np.polyfit(t, v, 1)[0]
            if pente < -5: T.append((-60 / pente, len(v)))
        w = np.maximum(np.diff(np.maximum(L, plancher)), 0); w = np.convolve(w, np.hanning(9), "same"); w -= w.mean()
        E = [float((w[k:] * w[:-k]).sum() / ((w ** 2).sum() + 1e-9)) for k in (int(round(e * dc * FT)) for e in ECARTS)]
        r[nom] = dict(n=len(T), rt=[round(float(np.percentile([t for t, _ in T], p)), 2) for p in (50, 75)] if T else None,
                      echo=np.round(E, 2).tolist())
    e = niveau(m, fe, 300, 9000); ec = niveau(c, fe, 300, 9000)
    r["cote_db"] = round(float(10 * np.log10((ec.mean() + 1e-12) / (e.mean() + 1e-12))), 1)
    ok = [k for k in range(len(t16) // 4 - 1)]
    kick = d["drums"][:, :2].sum(1); s = .2 * np.percentile(kick[::4], 85)
    P = []
    for k in ok:
        if kick[4 * k] > s:
            a, b = int(t16[4 * k] * FT), int(t16[4 * k + 4] * FT)
            if b < len(e) and e[a:b].mean() > .05 * np.percentile(e, 90): P.append(np.interp(np.linspace(0, b - a - 1, 32), np.arange(b - a), e[a:b]) / e[a:b].mean())
    if len(P) > 32:
        q = 10 * np.log10(np.mean(P, 0) + 1e-6)
        r["temps32"] = q.round(1).tolist(); r["pompe_db"] = round(float(np.percentile(q[12:], 80) - q[:6].min()), 1)
    return r


if __name__ == "__main__":
    pistes, ou, sortie = sys.argv[1:4]; piste = sys.argv[4] if len(sys.argv) > 4 else "other"
    R = json.load(open(sortie, encoding="utf-8")) if os.path.exists(sortie) else {}
    for f in glob.glob(os.path.join(pistes, f"*-{piste}.flac")):
        n = os.path.basename(f).split("-")[0]
        if n in R or not os.path.exists(os.path.join(ou, n + ".npz")): continue
        try: R[n] = espace(f, np.load(os.path.join(ou, n + ".npz")))
        except Exception as x: print(n, repr(x), flush=True); continue
        json.dump(R, open(sortie, "w", encoding="utf-8"), ensure_ascii=False); print(n, R[n], flush=True)
