"""Met les sons d'usine au meme niveau percu, role par role, et ecrit src/Niveaux.h, NiveauxVoix.h et NiveauxFrappes.h.

usage : python outils/calibrer.py <outil Humus_demo> [--voir] [--roles accords,fx] [--presets psychill,tribe]     (numpy et scipy)
Chaque son joue un vrai motif de Compost (recettes/banque/mid). Une nappe ou un accord est aussi mesure en accord tenu. Le niveau est mesure avec la ponderation K sur les 20 % les
plus forts, puis corrige tout au bout de la chaine : le timbre ne bouge pas. La crete reste sous -6 dB. Recompiler l'outil et relancer une fois.
"""
import json, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter

ICI = Path(__file__).resolve().parent.parent
MID = ICI.parent / "compost/recettes/banque/mid"
CIBLE = {"basse": -24.0, "melodie": -19.5, "nappe": -20.5, "accords": -21.0, "arpege": -21.5, "contrechant": -21.0,
         "batterie": -21.0, "fx": -20.0}
PLAFOND = {"batterie": 7.0}  # la crete a ne pas depasser, en dB sous le maximum (6 pour les autres)
FICHIER = {  # le motif le plus proche, quand le preset n'a pas le sien
    "01-classique": "classique classique-prelude classique-valse", "02-folk": "folk", "03-country": "country country-boom-chicka",
    "04-pop-rock": "pop-rock pop-ballade pop-synthe post-rock rock-psyche", "05-punk": "punk pop-punk punk-hardcore", "06-metal": "metal metal-lent metal-six-huit",
    "07-blues": "blues blues-lent blues-rock", "08-jazz": "jazz jazz-ballade", "09-jazz-valse": "jazz-valse", "10-bossa": "bossa",
    "11-salsa": "salsa reggaeton", "12-soul-funk": "soul-funk soul-ballade afrobeat disco", "13-hip-hop": "hip-hop lofi trip-hop", "14-trap": "trap cloud",
    "15-reggae": "reggae ska", "16-dub": "dub", "17-chillout": "chillout ambient psychill psybient", "18-house": "house deep-house drum-and-bass synthwave",
    "19-techno": "techno dub-techno tribe mentalcore", "20-techno-roulante": "techno-roulante acid acidcore", "21-goa": "goa", "22-psytrance": "psytrance dark-psy chillgressive psy-progressive psy-groovy full-on forest hitech"}
MOTIF = {p: f for f, ps in FICHIER.items() for p in ps.split()}
PISTES = {"basse": ["Basse"], "melodie": ["Melodie", "Arpege"], "nappe": ["Nappe", "Accords"],
          "accords": ["Accords"], "arpege": ["Arpege"], "contrechant": ["Contrechant"],
          "batterie": ["Batterie"], "fx": ["FX"]}  # pas de piste FX : Humus_demo joue sa propre phrase


def rendre(demo, id_, sortie, tenu=False):
    preset, role = id_[len("humus-"):].rsplit("-", 1)
    for fichier in ("04-pop-rock",) if tenu else (MOTIF[preset], "04-pop-rock", "17-chillout"):
        for piste in PISTES[role]:
            r = subprocess.run([demo, "son", id_, str(MID / f"{fichier}.mid"), piste, str(sortie)], capture_output=True)
            if r.returncode == 0:
                return sortie
    raise SystemExit(f"aucun motif pour {id_}")


def niveau(chemin):
    fs, x = wavfile.read(chemin)
    x = x.astype(float) / 2**31
    x = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, 0.73248077421585], x, axis=0)
    x = lfilter([1, -2, 1], [1, -1.99004745483398, 0.99007225036621], x, axis=0)
    e = np.concatenate([[0], np.cumsum((x**2).sum(1))])
    m = np.sort([(e[i + 19200] - e[i]) / 19200 for i in range(0, len(x) - 19200, 4800)])
    return -0.691 + 10 * np.log10(np.mean(m[int(len(m) * 0.8):]) + 1e-12)


def timbre(chemin):
    fs, x = wavfile.read(chemin)
    m = x.astype(float).mean(1) / 2**31
    p = np.abs(np.fft.rfft(m * np.hanning(len(m))))**2
    f = np.fft.rfftfreq(len(m), 1 / fs)
    return 20 * np.log10(np.abs(x).max() / 2**31 + 1e-9), np.sum(f * p) / p.sum(), 10 * np.log10(p[f > 2000].sum() / p.sum() + 1e-9)


def main():
    demo, voir = sys.argv[1], "--voir" in sys.argv
    roles = sys.argv[sys.argv.index("--roles") + 1].split(",") if "--roles" in sys.argv else list(CIBLE)
    presets = sys.argv[sys.argv.index("--presets") + 1].split(",") if "--presets" in sys.argv else list(MOTIF)  # les autres gardent leur niveau
    sons = [l.split("|") for l in subprocess.check_output([demo, "sons"], text=True, encoding="utf-8").splitlines()]
    entetes = [ICI / "src/Niveaux.h", ICI / "src/NiveauxVoix.h", ICI / "src/NiveauxFrappes.h"]  # dans l'ordre de `sons`
    parties = [[float(v) for v in re.findall(r"(-?[\d.]+)f,", e.read_text(encoding="utf-8"))] for e in entetes]
    avant = sum(parties, [])
    assert len(avant) == len(sons), (len(avant), len(sons))
    with tempfile.TemporaryDirectory() as d:
        def un(i):
            if sons[i][0].rsplit("-", 1)[1] not in roles or sons[i][0][6:].rsplit("-", 1)[0] not in presets:
                return None
            w = rendre(demo, sons[i][0], Path(os.environ.get("WAV", d)) / f"{sons[i][0]}.wav")
            l, t = niveau(w), timbre(w)
            if sons[i][0].endswith(("-nappe", "-accords")):  # un son lent est faible sur des notes courtes et fort en accord tenu : le plus fort compte
                w = rendre(demo, sons[i][0], Path(os.environ.get("WAV", d)) / f"{sons[i][0]}-tenu.wav", True)
                l, t = max(l, niveau(w)), (max(t[0], timbre(w)[0]), *t[1:])
            return l, t
        with ThreadPoolExecutor() as ex:
            mesures = list(ex.map(un, range(len(sons))))
    apres = []
    for s, a, mesure in zip(sons, avant, mesures):
        if mesure is None:
            apres.append(a)
            continue
        l, (crete, centre, haut) = mesure
        role = s[0].rsplit("-", 1)[1]
        cible = CIBLE[role]
        apres.append(round(min(6.0, a - PLAFOND.get(role, 6.0) - crete, max(-24.0, a + cible - l)), 1))
        print(f"{s[0][6:]:28s}{s[3]:24s}{l:6.1f} (vise {cible}) sortie {a:5.1f} -> {apres[-1]:5.1f}  crete {crete:5.1f}  centre {centre:5.0f}  >2k {haut:5.1f}")
    if not voir:
        debut = 0
        for entete, partie in zip(entetes, parties):
            pas = 1 if entete.name == "NiveauxFrappes.h" else 3
            lignes = "\n".join("    " + " ".join(f"{v:.1f}f," for v in apres[i:i + pas]) + f" // {sons[i][2]}"
                              for i in range(debut, debut + len(partie), pas))
            debut += len(partie)
            entete.write_text(re.sub(r"= \{\n.*?\n\};", lambda m: "= {\n" + lignes + "\n};", entete.read_text(encoding="utf-8"), flags=re.S), encoding="utf-8")


if __name__ == "__main__":
    main()
