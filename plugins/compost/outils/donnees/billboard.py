"""Lecture des annotations McGill Billboard (fichiers salami_chords.txt, version 2.0).

Format decrit par ses auteurs :
https://ddmal.ca/research/The_McGill_Billboard_Project_(Chord_Analysis_Dataset)/
Accords : syntaxe de Harte et al. (ISMIR 2005), plus les raccourcis ajoutes par le projet. Leurs
sons sont ceux du tableau 1 de de Haas et Burgoyne, "Parsing the Billboard Chord Transcriptions"
(rapport UU-CS-2012-018, Utrecht, 2012) : 5, sus2, 11, maj11, min11, 13, maj13, min13. Le "1"
(basse seule, sans accord) est decrit sur la page du projet.

Bibliotheque standard seulement.
"""
import re

NOTES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}

# Raccourcis de Harte : les degres au-dessus de la fondamentale. "b3" = tierce mineure.
RACCOURCIS = {
    'maj': '3 5', 'min': 'b3 5', 'dim': 'b3 b5', 'aug': '3 #5',
    'maj7': '3 5 7', 'min7': 'b3 5 b7', '7': '3 5 b7', 'dim7': 'b3 b5 bb7', 'hdim7': 'b3 b5 b7',
    'minmaj7': 'b3 5 7', 'maj6': '3 5 6', 'min6': 'b3 5 6',
    '9': '3 5 b7 9', 'maj9': '3 5 7 9', 'min9': 'b3 5 b7 9',
    'sus4': '4 5', 'sus2': '2 5',
    # Ajouts du projet Billboard (de Haas et Burgoyne 2012, tableau 1). Leur "11" a une tierce ; les
    # auteurs notent que les musiciens omettent souvent des sons des accords de onzieme et de treizieme.
    '11': '3 5 b7 9 11', 'maj11': '3 5 7 9 11', 'min11': 'b3 5 b7 9 11',
    '13': '3 5 b7 9 11 13', 'maj13': '3 5 7 9 11 13', 'min13': 'b3 5 b7 9 11 13',
    '1': '', '5': '5',
    '': '',  # "C:(3,5)" : pas de raccourci, les degres sont entre parentheses
}

RE_ACCORD = re.compile(r'^([A-G])([b#]*)(?::([a-z0-9]*)(?:\(([^)]*)\))?)?(?:/([b#]*\d+))?$')
RE_DEGRE = re.compile(r'^(\*?)([b#]*)(\d+)$')

DEGRE_EN_DOUBLE = 'degre en double'


class Erreur(ValueError):
    pass


def classe_note(lettre, alterations):
    return (NOTES[lettre] + alterations.count('#') - alterations.count('b')) % 12


def lire_accord(texte):
    """"Ab:min7(11)/b3" -> (classe de la fondamentale, {numero de degre: alteration}, raison).
    La basse est ignoree. Un degre de l'ossature (2, 3, 4, 5, 7) dit deux fois avec deux alterations
    ("maj7(b7)") : les sons valent None et la raison le dit. Texte incompris : Erreur."""
    m = RE_ACCORD.match(texte)
    if not m:
        raise Erreur(f'accord incompris : {texte}')
    lettre, alterations, raccourci, ajouts, _basse = m.groups()
    if raccourci is None:
        raccourci = 'maj'  # Harte : une note seule est un accord majeur
    if raccourci not in RACCOURCIS:
        raise Erreur(f'raccourci inconnu dans {texte}')
    degres = {}

    def poser(ecrit):
        d = RE_DEGRE.match(ecrit)
        if not d:
            raise Erreur(f'degre incompris dans {texte} : {ecrit}')
        retire, alt, numero = d.group(1) == '*', d.group(2), int(d.group(3))
        if retire:
            degres.pop(numero, None)
        else:
            degres.setdefault(numero, set()).add(alt.count('#') - alt.count('b'))

    for ecrit in RACCOURCIS[raccourci].split():
        poser(ecrit)
    for ecrit in (ajouts or '').split(','):
        if ecrit.strip():
            poser(ecrit.strip())

    racine = classe_note(lettre, alterations)
    if any(len(degres.get(n, ())) > 1 for n in (2, 3, 4, 5, 7)):
        return racine, None, DEGRE_EN_DOUBLE
    return racine, {n: min(a) for n, a in degres.items()}, None


def evenements(texte):
    """Les accords d'une annotation sous la forme commune aux corpus (voir tables.py) :
      ('accord', ton, fondamentale relative, sons ou None, raison ou None, symbole)
      ('silence',)   N ou &pause : rien ne sonne, l'accord precedent est repute tenir
      ('coupure',)   * : passage trop charge pour etre annote, ou ton inconnu ("?")
    Une phrase suivie de "x3" est comptee trois fois, comme elle est jouee.
    """
    sortie = []
    tonique = None
    for ligne in texte.splitlines():
        if not ligne.strip():
            continue
        if ligne.startswith('#'):
            m = re.match(r'#\s*tonic:\s*(\S+)', ligne)
            if m:
                note = re.fullmatch(r'([A-G])([b#]*)', m.group(1))
                tonique = classe_note(*note.groups()) if note else None  # "?" : pas de ton
            continue
        _, tabulation, contenu = ligne.partition('\t')
        premier, dernier = contenu.find('|'), contenu.rfind('|')
        if premier < 0 and tabulation:
            continue  # silence, end, ou une ligne sans accords
        if premier < 0 or premier == dernier:
            raise Erreur(f'ligne incomprise (pas de tabulation, ou une seule barre) : {ligne}')
        phrase = []
        for jeton in contenu[premier:dernier].replace('|', ' ').split():
            if jeton == '.' or re.fullmatch(r'\(\d+/\d+\)', jeton):
                continue  # repetition du meme accord, ou changement de mesure
            if jeton in ('N', '&pause'):
                phrase.append(('silence',))
            elif jeton == '*' or tonique is None:
                phrase.append(('coupure',))
            else:
                racine, sons, raison = lire_accord(jeton)
                phrase.append(('accord', tonique, (racine - tonique) % 12, sons, raison, jeton))
        fois = re.search(r'\bx(\d+)\b', contenu[dernier + 1:])
        sortie.extend(phrase * (int(fois.group(1)) if fois else 1))
    return sortie
