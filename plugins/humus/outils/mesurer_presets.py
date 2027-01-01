"""Mesure les presets d'usine (Compost et Humus ensemble) exactement comme des morceaux : memes nombres, donc comparables.

usage : node tools/banc/mesurer.js build/banc/page/versions/<version> --presets psytrance,tribe --secondes 34 --wav <wav> > banc.json
        python plugins/humus/outils/mesurer_presets.py banc.json <wav> <dossier des .npz>      (numpy, librosa, soundfile)
Groupes : basse seule ; batterie ; tout le reste. La voix chantee n'existe pas ici. Le FX va avec le reste.
"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.argv[1:], args = [], sys.argv[1:]
import numpy as np, librosa, soundfile
import mesurer_morceaux as mm

RESTE = ["melodie", "accords", "nappe", "arpege", "contrechant", "fx"]

if __name__ == "__main__":
    banc, wav, ou = args
    os.makedirs(ou, exist_ok=True)
    for p in json.load(open(banc, encoding="utf-8")):
        lire = lambda v: librosa.resample(soundfile.read(os.path.join(wav, f"{p['id']}-{v}.wav"), dtype="float32")[0].T, orig_sr=48000, target_sr=mm.FE)
        pistes = {v: lire(v) for v in p["voix"]}
        P = dict(bass=pistes["basse"], drums=pistes["batterie"], other=sum(v for k, v in pistes.items() if k not in ("basse", "batterie")))
        P["vocals"] = np.zeros_like(P["bass"])
        x = sum(P.values())
        T = np.arange(0, x.shape[1] / mm.FE, 60 / p["tempo"])
        np.savez_compressed(os.path.join(ou, p["id"] + ".npz"), **mm.noter(x, P, T, 1 + np.arange(len(T)) % 4))
        soundfile.write(os.path.join(wav, f"{p['id']}-other.flac"), np.clip(P["other"].T, -1, 1), mm.FE)
        print(p["id"], flush=True)
