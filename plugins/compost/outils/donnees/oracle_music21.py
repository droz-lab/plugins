#!/usr/bin/env python3
"""Oracle music21 du moteur de Compost (palier 1, etape 2). Hors compilation.

  python oracle_music21.py generer  <fichier.json>   ecrit le fichier de reference que relit le test
                                                     compost_moteur (moteur/tests/donnees/oracle/music21.json)
  python oracle_music21.py verifier <releve.json>    compare a music21 le releve du moteur
                                                     (sortie de compost_moteur_releve <dossier savoir>)
  python oracle_music21.py voix <fichier.json>       ecrit les detections de music21 (paralleles, directes,
                                                     chevauchement, croisement) sur des quatuors tires au hasard
                                                     (moteur/tests/donnees/oracle/music21-voix.json, etape 5)

Besoin : music21 (voir requirements.txt). L'oracle donne des hauteurs et des noms de notes, il n'explique rien.

Deux ecritures (savoir/FORMAT.md, "Chiffrage") :
- Le chiffrage classique, lu dans un mode : c'est le format de music21. On lui passe le meme texte dans la
  meme tonalite ou le meme mode, sauf la ou il suit une autre regle que Compost (fonction comparable).
- L'ecriture de reference, sans mode : fondamentale comptee sur la gamme majeure, qualite entiere dans le
  symbole (7 = septieme mineure). On interroge music21 dans le ton majeur de la tonique, ou sa lecture des
  fondamentales est la meme ; pour un accord de quatre sons, on prend la fondamentale dans son module roman
  et la qualite dans son module harmony.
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


# --- Chiffrage classique : lu dans un mode, comme music21 le lit dans une tonalite ou un mode.
CLES = {"ionien": "major", "dorien": "dorian", "phrygien": "phrygian", "lydien": "lydian",
        "mixolydien": "mixolydian", "eolien": "minor", "locrien": "locrian"}
VOCABULAIRE = {(0, 4, 7, 10), (0, 4, 7, 11), (0, 3, 7, 10), (0, 3, 7, 11), (0, 3, 6, 10), (0, 3, 6, 9), (0, 4, 8, 10), (0, 4, 8, 11)}
CLASSIQUE = re.compile(r"^(b*|#*)([IViv]+)(\+|°|ø)?(64|65|43|42|6|7)?(\[[b#]*7\])?(?:/((?:b*|#*)[IViv]+))?$")


def cle(tonique, mode):
    return key.Key(tonique.replace("b", "-"), CLES[mode])


def comparable(tonique, mode, chiffrage):
    """Vrai si Compost et music21 lisent ce chiffrage de la meme facon (voir FILTRE dans LISEZMOI.md)."""
    m = CLASSIQUE.match(chiffrage)
    if not m:
        raise ValueError("chiffrage classique non compris par l'oracle : " + chiffrage)
    alt, romain, marque, figure, crochet, cible = m.groups()
    k = cle(tonique, mode)
    # 1. En mineur, music21 hausse le sixieme et le septieme degre quand le chiffre est en minuscules
    #    ("vii°" = sol# si re en la mineur). Compost lit le degre du mode : pour sol#, on ecrit "#vii°"
    #    en eolien, ou "vii°" dans un mode qui a la sensible (mineur harmonique, fx-mineur-plus).
    if mode == "eolien" and (romain in ("vi", "vii") or (cible or "").lstrip("b#") in ("vi", "vii")):
        return False
    if figure in ("7", "65", "43", "42") and marque not in ("ø", "°"):
        # 2. Sur une triade etrangere au mode, music21 ne prend pas la septieme dans le mode ("i7" en do
        #    majeur = do mib sol sib). Compost la prend toujours dans le mode. On ne compare que les
        #    triades faites de sons du mode.
        if cible:
            return True  # V7, V65... d'un degre : la septieme est la meme dans les deux lectures
        gamme = {p.pitchClass for p in k.pitches}
        triade = roman.RomanNumeral(alt + romain + (marque or "").replace("°", "o"), k)
        if not {p.pitchClass for p in triade.pitches} <= gamme:
            return False
        # 3. La septieme du mode, ou un crochet, peut mener a un accord hors du vocabulaire du systeme
        #    (surtout sur un degre altere dont la triade retombe sur des sons du mode par enharmonie) :
        #    Compost le refuse avec un message.
        rn = roman.RomanNumeral(alt + romain + (marque or "") + "7" + (crochet or ""), k)
        forme = tuple((p.pitchClass - rn.root().pitchClass) % 12 for p in rn.pitches)
        if forme not in VOCABULAIRE:
            return False
    return True


def notes_classiques(tonique, mode, chiffrage):
    return [nom(p) for p in roman.RomanNumeral(chiffrage.replace("°", "o"), cle(tonique, mode)).pitches]


def grille_classique():
    cas = []
    for alt in ("", "b", "#"):
        for romain in ROMAINS:
            for marque, casse in (("", str.upper), ("", str.lower), ("°", str.lower), ("+", str.upper)):
                for figure in ("", "6", "64"):
                    cas.append(alt + casse(romain) + marque + figure)
            for marque, casse in (("", str.upper), ("", str.lower), ("+", str.upper), ("ø", str.lower), ("°", str.lower)):
                for figure in ("7", "65", "43", "42"):
                    cas.append(alt + casse(romain) + marque + figure)
            for casse in (str.upper, str.lower):
                for suite in ("7[b7]", "7[#7]", "65[b7]"):
                    cas.append(alt + casse(romain) + suite)
    for x in ("V", "V6", "V7", "V65", "V43", "V42", "vii°", "vii°6", "vii°7", "viiø7"):
        for y in ("ii", "iii", "III", "IV", "iv", "V", "v", "vi", "VI", "VII"):
            cas.append(x + "/" + y)
    return cas


def classiques_music21():
    cas = []
    for mode in CLES:
        for t in ("C", "F#"):
            for c in grille_classique():
                if comparable(t, mode, c):
                    cas.append({"mode": mode, "tonique": t, "chiffrage": c, "notes": notes_classiques(t, mode, c)})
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
        f.write('\n],\n"classique": [\n')
        classiques = classiques_music21()
        f.write(",\n".join("  " + json.dumps(a, ensure_ascii=False) for a in classiques))
        f.write("\n]\n}\n")
    print(f"{chemin} : {len(modes)} modes, {len(accords)} accords de reference, {len(classiques)} chiffrages classiques, "
          f"music21 {music21.__version__}")


def verifier(chemin):
    with open(chemin, encoding="utf-8") as f:
        releve = json.load(f)
    connus = {(i, t): n for (i, t, n) in modes_music21()}
    ecarts, modes_vus, classiques, sans_oracle = [], 0, 0, set()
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
        # Le meme accord, tel que le moteur l'ecrit en chiffrage classique dans son mode.
        if a["mode"] in CLES and comparable(a["tonique"], a["mode"], a["classique"]):
            classiques += 1
            attendu = notes_classiques(a["tonique"], a["mode"], a["classique"])
            if attendu != a["notes"]:
                ecarts.append(f"classique {a['classique']} en {a['tonique']} {a['mode']} : moteur {a['notes']}, music21 {attendu}")
    for e in ecarts[:40]:
        print("ECART :", e)
    print(f"music21 {music21.__version__} : {modes_vus} modes, {len(releve['accords'])} accords en reference et {classiques} en "
          f"chiffrage classique compares, {len(ecarts)} ecart(s)")
    if sans_oracle:
        print("modes que music21 ne connait pas (verifies par les tests du moteur seulement) :", ", ".join(sorted(sans_oracle)))
    return 1 if ecarts else 0


def voix(chemin):
    """Quatuors (deux voix, deux accords) et ce qu'en dit music21.voiceLeading.VoiceLeadingQuartet.

    Hauteurs MIDI, orthographiees par music21 (pitch.Pitch(midi=...)). Le moteur ne lit que des pas : un
    intervalle de 7 ou 0 pas (modulo 12) que music21 orthographie autrement que quinte, octave ou unisson
    (sixte diminuee, seconde diminuee...) ne serait pas compare a la meme chose. Ces quatuors sont ecartes
    et comptes. Ecartes aussi, et comptes a part : le mouvement semblable d'un intervalle non juste vers le
    juste de meme nom (quinte diminuee vers quinte juste, unisson augmente vers unisson). music21 l'appelle
    parallele (meme intervalle generique) sans le compter comme quintes paralleles ; Compost, qui lit des pas,
    y voit une quinte approchee par mouvement semblable, donc une directe (Huron 2001, D22)."""
    import random
    from music21 import voiceLeading

    hasard = random.Random(20261201)
    ecarts_orthographe = 0
    ecarts_definition = 0
    quatuors = []
    ecarts = [0, 7, 12, 19, 24, 31, 3, 4, 5, 8, 9, 2, 1, 6, -3, -5]
    while len(quatuors) < 4000:
        bas1 = hasard.randint(36, 72)
        haut1 = bas1 + hasard.choice(ecarts)
        bas2 = bas1 + hasard.randint(-7, 7)
        haut2 = haut1 + hasard.choice([hasard.randint(-7, 7), bas2 - bas1, -(bas2 - bas1)])
        if hasard.random() < 0.3:  # viser une categorie fusionnee a l'arrivee
            haut2 = bas2 + hasard.choice([0, 7, 12, 19, 24])
        p = [pitch.Pitch(midi=x) for x in (bas1, bas2, haut1, haut2)]
        douteux = False
        for a, b in ((p[0], p[2]), (p[1], p[3])):
            i = interval.Interval(a, b) if b.midi >= a.midi else interval.Interval(b, a)
            if i.semitones % 12 in (0, 7) and i.generic.simpleUndirected not in (1, 5):
                douteux = True
        if douteux:
            ecarts_orthographe += 1
            continue
        q = voiceLeading.VoiceLeadingQuartet(p[2], p[3], p[0], p[1])
        if q.parallelMotion(allowOctaveDisplacement=True) and q.vIntervals[0].semiSimpleName != q.vIntervals[1].semiSimpleName:
            ecarts_definition += 1
            continue
        # music21 lit unisson et octave sous le meme nom simple (P1) : par mouvement contraire, ils se confondent
        # (parallelUnison et parallelOctave repondent ensemble), et hiddenOctave vise aussi l'unisson. On compare
        # donc l'union "octaves ou unissons".
        quatuors.append([bas1, bas2, haut1, haut2, bool(q.parallelFifth()), bool(q.parallelUnisonOrOctave()),
                         bool(q.hiddenFifth()), bool(q.hiddenOctave()), bool(q.voiceOverlap()), bool(q.voiceCrossing())])
    comptes = [sum(1 for q in quatuors if q[4 + k]) for k in range(6)]
    with open(chemin, "w", encoding="utf-8") as f:
        f.write('{\n"music21": "%s",\n"colonnes": ["basAvant", "basApres", "hautAvant", "hautApres", "quintes paralleles", '
                '"octaves ou unissons paralleles", "quinte directe", "octave ou unisson direct", "chevauchement", '
                '"croisement"],\n"ecartes": {"orthographe": %d, "definition": %d},\n"quatuors": [\n'
                % (music21.__version__, ecarts_orthographe, ecarts_definition))
        f.write(",\n".join("  " + json.dumps(q) for q in quatuors))
        f.write("\n]\n}\n")
    print(f"{chemin} : {len(quatuors)} quatuors, detections par colonne {comptes}, {ecarts_orthographe} ecartes "
          f"(orthographe), {ecarts_definition} ecartes (definition), music21 {music21.__version__}")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "generer":
        generer(sys.argv[2])
    elif len(sys.argv) == 3 and sys.argv[1] == "verifier":
        sys.exit(verifier(sys.argv[2]))
    elif len(sys.argv) == 3 and sys.argv[1] == "voix":
        voix(sys.argv[2])
    else:
        sys.exit(__doc__)
