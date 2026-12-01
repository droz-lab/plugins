#!/usr/bin/env python3
"""Oracle music21 du moteur de Compost (palier 1, etape 2). Hors compilation.

  python oracle_music21.py generer  <fichier.json>   ecrit le fichier de reference que relit le test
                                                     compost_moteur (moteur/tests/donnees/oracle/music21.json)
  python oracle_music21.py verifier <releve.json>    compare a music21 le releve du moteur
                                                     (sortie de compost_moteur_releve <dossier savoir>)

Besoin : music21 (voir requirements.txt). L'oracle donne des hauteurs et des noms de notes, il n'explique rien.

Le chiffrage de Compost n'est pas celui de music21 (savoir/FORMAT.md, "Chiffrage") :
- Compost ecrit la fondamentale par rapport a la gamme majeure, dans tous les modes. On interroge donc
  music21 dans le ton majeur de la tonique, ou sa lecture des fondamentales est la meme.
- Compost met la qualite entiere dans le symbole (7 = septieme mineure). music21 lit les septiemes dans
  la gamme. Pour un accord de quatre sons, on prend donc la fondamentale chez music21 (module roman) et
  la qualite dans son module harmony. Les septiemes ou les deux lectures coincident (V7, ii7, viiø7...)
  sont en plus comparees directement.
"""
import json
import re
import sys

import music21
from music21 import harmony, interval, key, pitch, roman, scale

TONIQUES = ["C", "Eb", "F#", "A"]
ROMAINS = ["I", "II", "III", "IV", "V", "VI", "VII"]
# (majuscule, marque) -> suffixe d'un symbole d'accord de music21
SEPTIEMES = {(True, ""): "7", (True, "M"): "maj7", (False, ""): "m7", (False, "M"): "mM7",
             (False, "ø"): "m7b5", (False, "°"): "dim7", (True, "+"): "7+", (True, "+M"): "M7#5"}
FIGURES = {"": 0, "6": 1, "64": 2, "7": 0, "65": 1, "43": 2, "42": 3}
CHIFFRAGE = re.compile(r"^(b*|#*)([IViv]+)(\+M|\+|°|ø|M)?(64|65|43|42|6|7)?(?:/((?:b*|#*)[IViv]+))?$")


def nom(p):
    """Nom de note a la maniere de Compost : Bb, F##."""
    return p.name.replace("-", "b")


def ton(tonique):
    return key.Key(tonique.replace("b", "-"))


def notes_music21(tonique, chiffrage):
    """Les notes d'un chiffrage de Compost, de la basse vers le haut, calculees par music21."""
    m = CHIFFRAGE.match(chiffrage)
    if not m:
        raise ValueError("chiffrage non compris par l'oracle : " + chiffrage)
    alt, romain, marque, figure, cible = m.group(1), m.group(2), m.group(3) or "", m.group(4) or "", m.group(5)
    majuscule = romain.isupper()
    suffixe = ("/" + cible) if cible else ""
    if figure in ("", "6", "64"):
        if marque not in ("", "°", "+"):
            raise ValueError("triade inattendue : " + chiffrage)
        rn = roman.RomanNumeral(alt + romain + marque.replace("°", "o") + figure + suffixe, ton(tonique))
        return [nom(p) for p in rn.pitches]
    else:
        racine = roman.RomanNumeral(alt + romain + suffixe, ton(tonique)).root()
        symbole = harmony.ChordSymbol(racine.name + SEPTIEMES[(majuscule, marque)])
        sons = [nom(p) for p in symbole.pitches]
    r = FIGURES[figure]
    return sons[r:] + sons[:r]


def notes_directes(tonique, figure_music21):
    return [nom(p) for p in roman.RomanNumeral(figure_music21, ton(tonique)).pitches]


DIATONIQUES = {"ionien": scale.MajorScale, "dorien": scale.DorianScale, "phrygien": scale.PhrygianScale,
               "lydien": scale.LydianScale, "mixolydien": scale.MixolydianScale, "eolien": scale.MinorScale,
               "locrien": scale.LocrianScale}
# Modes obtenus chez music21 en lisant la gamme mere a partir de son k-ieme degre.
ROTATIONS = {
    "mineur-harmonique": (scale.HarmonicMinorScale, 0), "locrien-becarre-6": (scale.HarmonicMinorScale, 1),
    "ionien-diese-5": (scale.HarmonicMinorScale, 2), "dorien-diese-4": (scale.HarmonicMinorScale, 3),
    "phrygien-dominant": (scale.HarmonicMinorScale, 4), "lydien-diese-2": (scale.HarmonicMinorScale, 5),
    "superlocrien-double-bemol-7": (scale.HarmonicMinorScale, 6),
    "mineur-melodique": (scale.MelodicMinorScale, 0), "dorien-bemol-2": (scale.MelodicMinorScale, 1),
    "lydien-augmente": (scale.MelodicMinorScale, 2), "lydien-dominant": (scale.MelodicMinorScale, 3),
    "mixolydien-bemol-6": (scale.MelodicMinorScale, 4), "locrien-becarre-2": (scale.MelodicMinorScale, 5),
    "altere": (scale.MelodicMinorScale, 6),
}


def gamme_mere(classe, tonique):
    p = pitch.Pitch(tonique.replace("b", "-") + "4")
    return [nom(x) for x in classe(p).getPitches(p, p.transpose("P8"))][:7]


def mode_par_rotation(ident, tonique):
    """Un mode de ROTATIONS sur la tonique voulue : music21 construit la gamme mere qui passe par cette tonique."""
    classe, k = ROTATIONS[ident]
    do = pitch.Pitch("C4")
    modele = classe(do).getPitches(do, do.transpose("P8"))
    mere = pitch.Pitch(tonique.replace("b", "-") + "4").transpose(interval.Interval(modele[k], modele[0]))
    notes = gamme_mere(classe, mere.name.replace("-", "b"))
    return notes[k:] + notes[:k]


def modes_music21():
    """(mode, tonique, notes) pour tous les modes que music21 sait donner."""
    cas = []
    for ident, classe in DIATONIQUES.items():
        for t in TONIQUES:
            cas.append((ident, t, gamme_mere(classe, t)))
    for ident, (classe, k) in ROTATIONS.items():
        for t in TONIQUES:
            mere = gamme_mere(classe, t)
            cas.append((ident, mere[k], mere[k:] + mere[:k]))
    return cas


def generer(chemin):
    accords = []
    for t in TONIQUES:
        for alt in ("", "b", "#"):
            for romain in ROMAINS:
                for marque, casse in (("", str.upper), ("", str.lower), ("°", str.lower), ("+", str.upper)):
                    for figure in ("", "6", "64"):
                        c = alt + casse(romain) + marque + figure
                        accords.append({"tonique": t, "chiffrage": c, "notes": notes_music21(t, c)})
                for (majuscule, marque) in SEPTIEMES:
                    for figure in ("7", "65", "43", "42"):
                        c = alt + (romain if majuscule else romain.lower()) + marque + figure
                        accords.append({"tonique": t, "chiffrage": c, "notes": notes_music21(t, c)})
        # Lecture directe par music21, sans passer par son module harmony : la ou les deux chiffrages coincident.
        directs = ["V7", "V65", "V43", "V42", "ii7", "ii65", "iii7", "vi7", "vi42", "viiø7", "viiø65", "vii°7", "vii°43",
                   "bII6", "#iv°", "#iv°7", "bVI", "bIII+"]
        directs += [x + "/" + y for x in ("V", "V6", "V7", "V65", "V43", "V42", "vii°", "vii°6", "vii°7", "viiø7")
                    for y in ("ii", "iii", "IV", "V", "vi", "bVII", "bIII")]
        for c in directs:
            accords.append({"tonique": t, "chiffrage": c, "notes": notes_directes(t, c.replace("°", "o")), "direct": True})
            indirect = notes_music21(t, c)
            if indirect != accords[-1]["notes"]:
                raise SystemExit(f"les deux routes de l'oracle divergent sur {c} en {t} : {indirect} / {accords[-1]['notes']}")

    modes = [{"mode": i, "tonique": t, "notes": n} for (i, t, n) in modes_music21()]
    with open(chemin, "w", encoding="utf-8") as f:
        f.write('{\n"music21": "%s",\n"modes": [\n' % music21.__version__)
        f.write(",\n".join("  " + json.dumps(m, ensure_ascii=False) for m in modes))
        f.write('\n],\n"accords": [\n')
        f.write(",\n".join("  " + json.dumps(a, ensure_ascii=False) for a in accords))
        f.write("\n]\n}\n")
    print(f"{chemin} : {len(modes)} modes, {len(accords)} accords, music21 {music21.__version__}")


def verifier(chemin):
    with open(chemin, encoding="utf-8") as f:
        releve = json.load(f)
    connus = {(i, t): n for (i, t, n) in modes_music21()}
    ecarts, modes_vus, sans_oracle = [], 0, set()
    for m in releve["modes"]:
        attendu = connus.get((m["mode"], m["tonique"]))
        if attendu is None:
            if m["mode"] not in DIATONIQUES and m["mode"] not in ROTATIONS:
                sans_oracle.add(m["mode"])
                continue
            # tonique absente de la table : on la calcule
            if m["mode"] in DIATONIQUES:
                attendu = gamme_mere(DIATONIQUES[m["mode"]], m["tonique"])
            else:
                attendu = mode_par_rotation(m["mode"], m["tonique"])
        modes_vus += 1
        if attendu != m["notes"]:
            ecarts.append(f"mode {m['mode']} sur {m['tonique']} : moteur {m['notes']}, music21 {attendu}")
    for a in releve["accords"]:
        attendu = notes_music21(a["tonique"], a["chiffrage"])
        if attendu != a["notes"]:
            ecarts.append(f"{a['chiffrage']} en {a['tonique']} ({a['mode']}) : moteur {a['notes']}, music21 {attendu}")
    for e in ecarts[:40]:
        print("ECART :", e)
    print(f"music21 {music21.__version__} : {modes_vus} modes et {len(releve['accords'])} accords compares, {len(ecarts)} ecart(s)")
    if sans_oracle:
        print("modes que music21 ne connait pas (verifies par les tests du moteur seulement) :", ", ".join(sorted(sans_oracle)))
    return 1 if ecarts else 0


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "generer":
        generer(sys.argv[2])
    elif len(sys.argv) == 3 and sys.argv[1] == "verifier":
        sys.exit(verifier(sys.argv[2]))
    else:
        sys.exit(__doc__)
