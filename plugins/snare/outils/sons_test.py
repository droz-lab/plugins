#!/usr/bin/env python3
"""Fabrique les 8 sons de test de Droz Snare, par synthese pure (aucun sample venu d'ailleurs).

    python plugins/snare/outils/sons_test.py

Ecrit plugins/snare/sons-test/*.wav (48 kHz, 24 bits, mono ou stereo, moins d'une seconde). Le hasard est seme :
relancer le script redonne exactement les memes fichiers. Ces sons sont embarques dans le plugin (dossier
"Sons de test" de la Bibliotheque) en attendant la banque d'usine de yoy.
"""
import math
import random
import struct
import wave
from pathlib import Path

SR = 48000
SORTIE = Path(__file__).resolve().parent.parent / "sons-test"


def bruit_colore(rng, n, lp=0.0, hp=0.0):
    """Bruit blanc, passe-bas puis passe-haut a un pole (coefficients 0..1)."""
    out, z, zh, prev = [], 0.0, 0.0, 0.0
    for _ in range(n):
        x = rng.uniform(-1.0, 1.0)
        z = x + (z - x) * lp
        y = z
        zh = hp * (zh + y - prev)
        prev = y
        out.append(zh if hp > 0 else y)
    return out


def snare(nom, rng, duree, corps, chute, ton_decay, bruit_decay, bruit_niveau, lp, hp, claque=0.0, stereo=False):
    n = int(duree * SR)
    br = bruit_colore(rng, n, lp, hp)
    br2 = bruit_colore(rng, n, lp, hp) if stereo else br
    g, d = [], []
    phase = 0.0
    for i in range(n):
        t = i / SR
        f = corps * (1.0 + chute * math.exp(-t / 0.012))
        phase += 2 * math.pi * f / SR
        ton = math.sin(phase) * math.exp(-t / ton_decay) * 0.55
        ton += 0.18 * math.sin(2.3 * phase) * math.exp(-t / (ton_decay * 0.5))
        env_b = math.exp(-t / bruit_decay) * bruit_niveau
        clic = claque * math.exp(-t / 0.0015) * (1 if (i // 3) % 2 == 0 else -1)
        att = min(1.0, t / 0.0004)
        g.append(att * (ton + br[i] * env_b + clic))
        d.append(att * (ton + br2[i] * env_b + clic))
    return nom, (g, d) if stereo else (g,)


def ecrire(nom, canaux):
    pic = max(max(abs(x) for x in c) for c in canaux) or 1.0
    gain = 0.89 / pic  # crete a -1 dBFS
    SORTIE.mkdir(parents=True, exist_ok=True)
    with wave.open(str(SORTIE / nom), "wb") as w:
        w.setnchannels(len(canaux))
        w.setsampwidth(3)
        w.setframerate(SR)
        trames = bytearray()
        for i in range(len(canaux[0])):
            for c in canaux:
                v = int(round(max(-1.0, min(1.0, c[i] * gain)) * 8388607))
                trames += struct.pack("<i", v)[:3]
        w.writeframes(bytes(trames))


def main():
    rng = random.Random(20261215)
    sons = [
        snare("Test-1-Seche.wav", rng, 0.35, 190, 0.5, 0.05, 0.06, 0.7, 0.2, 0.0),
        snare("Test-2-Claquante.wav", rng, 0.45, 220, 0.8, 0.07, 0.09, 0.9, 0.05, 0.6, claque=0.6),
        snare("Test-3-Ronde.wav", rng, 0.6, 160, 0.4, 0.15, 0.12, 0.5, 0.5, 0.0),
        snare("Test-4-Brillante.wav", rng, 0.5, 240, 0.6, 0.06, 0.15, 1.0, 0.0, 0.85, stereo=True),
        snare("Test-5-Grave.wav", rng, 0.7, 130, 1.0, 0.22, 0.10, 0.45, 0.6, 0.0),
        snare("Test-6-Rimshot.wav", rng, 0.3, 420, 0.2, 0.03, 0.04, 0.5, 0.1, 0.4, claque=1.0),
        snare("Test-7-Large.wav", rng, 0.9, 200, 0.5, 0.1, 0.3, 0.8, 0.3, 0.3, stereo=True),
        snare("Test-8-Bruit.wav", rng, 0.5, 180, 0.3, 0.02, 0.18, 1.0, 0.1, 0.5),
    ]
    for nom, canaux in sons:
        ecrire(nom, canaux)
        print("ecrit :", SORTIE / nom)


if __name__ == "__main__":
    main()
