"""Lecture des analyses harmoniques du Rock Corpus (Temperley et de Clercq), fichiers .har.

Le format est decrit par ses auteurs : https://rockcorpus.midside.com/harmonic_analyses.html
Ce lecteur est une reecriture : il ne reprend aucun code des auteurs. `tables.py controler` le compare
aux listes d'accords qu'ils publient (rs200_harmony_clt.zip) : memes debuts, memes symboles, memes
fondamentales et memes tons.

Bibliotheque standard seulement.
"""
import re
from fractions import Fraction

NOTES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
ALTERATIONS = {'': 0, 'b': -1, '#': 1}
CHIFFRES = {'I': 0, 'II': 2, 'III': 4, 'IV': 5, 'V': 7, 'VI': 9, 'VII': 11}
# Les chiffres les plus longs d'abord : "VII" avant "VI" avant "V", "IV" et "II" avant "I".
RE_CHIFFRE = re.compile(r'^([b#]?)(VII|III|IV|VI|II|V|I|vii|iii|iv|vi|ii|v|i)(.*)$')

# Ce que les auteurs documentent apres le chiffre (page ci-dessus, "Chord Symbols") : une lettre
# de qualite facultative, puis une figure de renversement facultative. Rien d'autre.
RE_SUFFIXE = re.compile(r'^(o|a|d|h|x)?(64|65|43|42|6|7)?$')
FIGURES_DE_SEPTIEME = ('7', '65', '43', '42')

NON_DOCUMENTE = 'ecriture non documentee'
ILLISIBLE = 'fondamentale illisible'


class Erreur(ValueError):
    pass


def lire_regles(texte):
    """Une regle par ligne : "Nom: suite de jetons". Tout ce qui suit % est un commentaire."""
    regles = {}
    for numero, ligne in enumerate(texte.splitlines(), 1):
        ligne = ligne.split('%', 1)[0].strip()
        if not ligne:
            continue
        if ':' not in ligne:
            raise Erreur(f'ligne {numero} : pas de deux-points')
        gauche, droite = ligne.split(':', 1)
        if gauche.strip() in regles:
            raise Erreur(f'ligne {numero} : la regle {gauche.strip()} est definie deux fois')
        regles[gauche.strip()] = droite.split()
    return regles


ENTRE, SORT = ('entre',), ('sort',)


def developper(regles, nom='S', pile=()):
    """Remplace chaque $Nom par sa definition. Rend les jetons a plat ; ENTRE et SORT encadrent
    chaque regle appelee, pour que le ton revienne a celui de la regle appelante a la sortie."""
    if nom in pile:
        raise Erreur(f'la regle {nom} s\'appelle elle-meme')
    if nom not in regles:
        raise Erreur(f'regle {nom} non definie')
    sortie = []
    for jeton in regles[nom]:
        appel = re.fullmatch(r'\$(.+?)(?:\*(\d+))?', jeton)
        if appel:
            contenu = developper(regles, appel.group(1), pile + (nom,))
            for _ in range(int(appel.group(2) or 1)):
                sortie.append(ENTRE)
                sortie.extend(contenu)
                sortie.append(SORT)
            continue
        barres = re.fullmatch(r'\|\*(\d+)', jeton)
        if barres:
            sortie.extend(['|'] * int(barres.group(1)))
            continue
        crochet = re.fullmatch(r'\[(.+)\]', jeton)
        if crochet:
            sortie.append(('crochet', crochet.group(1)))
            continue
        sortie.append(jeton)
    return sortie


def ton(texte):
    """Classe de hauteur d'un ton ecrit "C", "F#" ou "Bb" ; None pour une mesure ("3/4", ou "0" : sans mesure).
    Tout autre crochet est une Erreur : on ne prend pas un ton mal ecrit pour une mesure."""
    m = re.fullmatch(r'([A-G])([b#]?)', texte)
    if m:
        return (NOTES[m.group(1)] + ALTERATIONS[m.group(2)]) % 12
    if texte == '0' or re.fullmatch(r'\d+/\d+', texte):
        return None
    raise Erreur(f'crochet incompris : [{texte}]')


def classe(symbole):
    """Fondamentale relative a la tonique, de 0 a 11. Accord applique : "V/ii" = 9. None si illisible."""
    total = 0
    for partie in symbole.split('/'):
        m = RE_CHIFFRE.match(partie)
        if not m:
            return None
        total += CHIFFRES[m.group(2).upper()] + ALTERATIONS[m.group(1)]
    return total % 12


def tons(symbole):
    """Les sons de l'accord au-dessus de sa fondamentale : ({3: alteration, 5: ..., 7: ...}, None),
    ou (None, raison) quand l'ecriture ne les donne pas.

    Conventions des auteurs : majuscule = triade majeure, minuscule = mineure, "o" diminuee, "a"
    augmentee ; majuscule + 7 = septieme majeure, sauf V7 qui est une septieme de dominante ;
    minuscule + 7 = septieme mineure ; d7 dominante, h7 demi-diminuee, x7 diminuee ; "s4" = quarte
    suspendue, sans tierce : la quarte (degre 4) remplace la tierce, seule ou sous un 7 qui suit la
    regle des septiemes ; V11 = triade de IV sur une basse de V : au-dessus de V, cela fait une
    septieme mineure, une neuvieme et une onzieme, sans tierce ni quinte de V.
    Les auteurs previennent qu'ils n'ont pas entierement normalise ce qui suit le chiffre : tout ce
    qui sort de cette liste est rendu comme non documente, sans rien deviner. "ii11" en fait partie :
    les auteurs ne definissent le 11 que sur V.
    """
    m = RE_CHIFFRE.match(symbole.split('/')[0])
    if not m:
        return None, ILLISIBLE
    alteration, chiffre, suffixe = m.groups()
    majuscule = chiffre.isupper()
    dominante = chiffre == 'V' and alteration == ''
    if suffixe == 's4':
        return {4: 0, 5: 0}, None
    if suffixe == '7s4':
        return {4: 0, 5: 0, 7: -1 if (dominante or not majuscule) else 0}, None
    if suffixe == '11' and dominante:
        return {7: -1, 9: 0, 11: 0}, None
    s = RE_SUFFIXE.match(suffixe)
    if not s:
        return None, NON_DOCUMENTE
    lettre, figure = s.group(1), s.group(2) or ''
    septieme = figure in FIGURES_DE_SEPTIEME

    if lettre is None:
        if not septieme:
            return {3: 0 if majuscule else -1, 5: 0}, None
        if not majuscule:
            return {3: -1, 5: 0, 7: -1}, None
        return {3: 0, 5: 0, 7: -1 if dominante else 0}, None
    if lettre == 'o' and not majuscule and not septieme:
        return {3: -1, 5: -1}, None
    if lettre == 'a' and majuscule and not septieme:
        return {3: 0, 5: 1}, None
    if lettre == 'd' and majuscule and septieme:
        return {3: 0, 5: 0, 7: -1}, None
    if lettre == 'h' and not majuscule and septieme:
        return {3: -1, 5: -1, 7: -1}, None
    if lettre == 'x' and not majuscule and septieme:
        return {3: -1, 5: -1, 7: -2}, None
    return None, NON_DOCUMENTE


def accords(texte):
    """Developpe une analyse. Rend la liste des accords dans l'ordre, sans fusion :
    (debut en mesures, symbole, ton). Le ton est une classe de hauteur, ou None s'il n'est pas dit.

    Regles des auteurs : les jetons d'une mesure la partagent en parts egales ; "." repete l'accord
    precedent ; une mesure vide le prolonge ; "R" est un silence, l'accord precedent est repute tenir.
    """
    jetons = developper(lire_regles(texte))
    pile = []
    courant = None
    resultat = []
    mesure = []
    temps = 0
    dernier = None
    for jeton in jetons:
        if jeton is ENTRE:
            pile.append(courant)
        elif jeton is SORT:
            courant = pile.pop()
        elif isinstance(jeton, tuple):
            nouveau = ton(jeton[1])
            if nouveau is not None:  # sinon c'est une mesure ("3/4", "0") : sans effet sur les accords
                courant = nouveau
        elif jeton == '|':
            if not mesure:
                mesure = [('.', courant)]
            parts = len(mesure)
            for rang, (symbole, ton_du_jeton) in enumerate(mesure):
                if symbole == '.':
                    symbole = dernier
                if symbole is None or symbole == 'R':
                    continue
                resultat.append((Fraction(temps) + Fraction(rang, parts), symbole, ton_du_jeton))
                dernier = symbole
            temps += 1
            mesure = []
        else:
            mesure.append((jeton, courant))  # un ton peut changer au milieu d'une mesure
    if mesure:
        raise Erreur('derniere mesure non fermee : ' + ' '.join(s for s, _ in mesure))
    return resultat


def fusionner(liste):
    """La liste d'accords des auteurs : deux accords qui se suivent avec la meme fondamentale et le
    meme ton n'en font qu'un. Rend (debut, symbole, fondamentale ou -1, ton)."""
    sortie = []
    for debut, symbole, ton_ in liste:
        racine = classe(symbole)
        racine = -1 if racine is None else racine
        if sortie and sortie[-1][2] == racine and sortie[-1][3] == ton_:
            continue
        sortie.append((debut, symbole, racine, ton_))
    return sortie


def evenements(texte):
    """Les accords d'une analyse sous la forme commune aux corpus (voir tables.py) :
    ('accord', ton, fondamentale ou None, sons ou None, raison ou None, symbole)."""
    sortie = []
    for _, symbole, ton_ in accords(texte):
        racine = classe(symbole)
        if racine is None:
            sortie.append(('accord', ton_, None, None, ILLISIBLE, symbole))
            continue
        sons, raison = tons(symbole)
        sortie.append(('accord', ton_, racine, sons, raison, symbole))
    return sortie
