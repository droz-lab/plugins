"""Accords repetes, rythme harmonique et fins de phrase, mesures dans les corpus qui donnent les durees.

Etape AD de la chaine 6 (paliers/CHAINE-6.md, question 3 de Fx : "un meme accord deux cases de suite est permis,
avec sa probabilite mesuree par style"). Les tables de comptage fusionnent les accords qui se repetent (elles comptent
des suites d'accords differents) ; ce script mesure ce qu'elles ne disent pas, dans les deux corpus qui donnent la
duree des accords : Rock Corpus (RS 200, version 2.1) et McGill Billboard (version 2.0). Memes archives, memes
empreintes que tables.py (sources.json). Bibliotheque standard seulement.

Mesures :
1. Repetition. Dans chaque morceau, l'unite de rythme harmonique est la duree d'accord la plus frequente (a egalite,
   la plus courte). Un accord qui dure d fait round(d / unite) cases (au moins une) : une case de plus est une
   repetition. Taux = repetitions / frontieres entre deux cases voisines du meme morceau. C'est la probabilite qu'une
   case reprenne l'accord de la case d'avant, quand la case vaut l'unite du morceau.
2. Acceleration (Billboard seulement : une ligne d'annotation est une phrase, d'apres ses auteurs). Le meme taux,
   separe selon la place de la frontiere dans la ligne : premiere moitie, seconde moitie.
3. Fins de phrase (Billboard) : fondamentale du dernier accord de chaque ligne, relative a la tonique, et des deux
   derniers ; "conclusive" = derniere sur I apres V, IV ou bVII ; "demi-cadence" = derniere sur V ; "retour" =
   derniere sur IV ou bVII et la ligne suivante commence sur I. "cadence" = l'une des trois (la definition que
   compost_moteur_cadences applique aux progressions de Compost). Separe : lignes qui
   finissent une section (la suivante porte une lettre de section ou la fin), et lignes au milieu d'une section.

Usage : python repetitions.py --billboard billboard-2.0-salami_chords.tar.gz --rock rock_corpus_v2-1.zip
"""
import argparse
import json
import re
import sys
import tarfile
import zipfile
from collections import Counter
from fractions import Fraction

import billboard
import rock_corpus


def unite(durees):
    compte = Counter(durees)
    plus = max(compte.values())
    return min(d for d, n in compte.items() if n == plus)


def cases(d, u):
    return max(1, int(d / u + Fraction(1, 2)))  # arrondi au plus proche, 2,5 -> 3 (round() de Python arrondit au pair)


# ---------------------------------------------------------------------------------------------------------------
# Billboard : une ligne = une phrase ; ses mesures entre barres, partagees en parts egales par leurs jetons.

def lignes_billboard(texte):
    """Rend [(section_commence, tonique, [(identite, fondamentale relative, duree en mesures), ...]), ...].
    Une ligne coupee par un silence ou un passage non annote n'est gardee que jusqu'a la coupure."""
    sortie = []
    tonique = None
    for ligne in texte.splitlines():
        if not ligne.strip():
            continue
        if ligne.startswith('#'):
            m = re.match(r'#\s*tonic:\s*(\S+)', ligne)
            if m:
                note = re.fullmatch(r'([A-G])([b#]*)', m.group(1))
                tonique = billboard.classe_note(*note.groups()) if note else None
            continue
        _, _, contenu = ligne.partition('\t')
        premier, dernier = contenu.find('|'), contenu.rfind('|')
        if premier < 0 or premier == dernier:
            if contenu.strip() == 'end':
                sortie.append((True, None, []))
            continue
        section = bool(re.match(r'\s*[A-Z]\'*\s*,', contenu[:premier]))
        accords = []
        coupe = False
        for mesure in contenu[premier + 1:dernier].split('|'):
            jetons = [j for j in mesure.split() if not re.fullmatch(r'\(\d+/\d+\)', j)]
            if not jetons or coupe:
                continue
            part = Fraction(1, len(jetons))
            for j in jetons:
                if j == '.':
                    if accords:
                        identite, racine, d = accords[-1]
                        accords[-1] = (identite, racine, d + part)
                    continue
                if j in ('N', '&pause', '*') or tonique is None:
                    coupe = True
                    break
                symbole = j.split('/')[0]
                try:
                    racine, _, _ = billboard.lire_accord(symbole)
                except billboard.Erreur:
                    coupe = True
                    break
                relative = (racine - tonique) % 12
                if accords and accords[-1][0] == symbole:
                    identite, r, d = accords[-1]
                    accords[-1] = (identite, r, d + part)
                else:
                    accords.append((symbole, relative, part))
        sortie.append((section, tonique, accords))
    return sortie


def mesurer_billboard(chemin):
    rep = Counter()
    fins = {'section': Counter(), 'milieu': Counter()}
    paires = {'section': Counter(), 'milieu': Counter()}
    retours = {'section': Counter(), 'milieu': Counter()}  # (derniere, premiere de la ligne suivante)
    morceaux = 0
    with tarfile.open(chemin, 'r:gz') as t:
        membres = sorted((m for m in t.getmembers() if m.isfile() and m.name.endswith('/salami_chords.txt')),
                         key=lambda m: m.name)
        for m in membres:
            lignes = lignes_billboard(t.extractfile(m).read().decode('utf-8'))
            durees = [d for _, _, a in lignes for _, _, d in a]
            if not durees:
                continue
            morceaux += 1
            u = unite(durees)
            for i, (_, _, accords) in enumerate(lignes):
                if not accords:
                    continue
                suite = []  # une entree par case : rang de l'accord dans la ligne
                for k, (_, _, d) in enumerate(accords):
                    suite.extend([k] * cases(d, u))
                frontieres = len(suite) - 1
                for f in range(frontieres):
                    place = 'debut' if (f + 0.5) / frontieres < 0.5 else 'fin'
                    meme = suite[f + 1] == suite[f]
                    rep['frontieres'] += 1
                    rep['repetitions'] += meme
                    rep['frontieres_' + place] += 1
                    rep['repetitions_' + place] += meme
                if len(accords) < 2:
                    continue
                suivante = next((l for l in lignes[i + 1:] if l[2] or l[0]), None)
                genre = 'section' if suivante is None or suivante[0] else 'milieu'
                derniere, avant = accords[-1][1], accords[-2][1]
                fins[genre][derniere] += 1
                paires[genre][(avant, derniere)] += 1
                if suivante is not None and suivante[2]:
                    retours[genre][(derniere, suivante[2][0][1])] += 1
    return morceaux, rep, fins, paires, retours


# ---------------------------------------------------------------------------------------------------------------
# Rock Corpus : les deux analyses de chaque morceau, comme tables.py ; pas de phrases marquees.

def mesurer_rock(chemin):
    rep = Counter()
    morceaux = 0
    with zipfile.ZipFile(chemin) as z:
        for nom in sorted(z.namelist()):
            if '/rs200_harmony/' not in nom or not nom.endswith('.har') or '__MACOSX' in nom:
                continue
            texte = z.read(nom).decode('utf-8', errors='replace')
            try:
                liste = rock_corpus.accords(texte)
            except Exception:  # analyse que le lecteur de tables.py refuse aussi : sautee
                continue
            fusion = []  # (identite, debut)
            for debut, symbole, ton_ in liste:
                identite = (rock_corpus.classe(symbole), str(rock_corpus.tons(symbole)[0]), ton_)
                if fusion and fusion[-1][0] == identite:
                    continue
                fusion.append((identite, Fraction(debut)))
            durees = [fusion[k + 1][1] - fusion[k][1] for k in range(len(fusion) - 1)]
            durees = [d for d in durees if d > 0]
            if not durees:
                continue
            morceaux += 1
            u = unite(durees)
            total = sum(cases(d, u) for d in durees)
            rep['frontieres'] += total - 1
            rep['repetitions'] += total - len(durees)
    return morceaux, rep


DEGRES = {0: 'I', 1: 'bII', 2: 'II', 3: 'bIII', 4: 'III', 5: 'IV', 6: '#IV', 7: 'V', 8: 'bVI', 9: 'VI', 10: 'bVII',
          11: 'VII'}


def taux(n, d):
    return round(n / d, 3) if d else None


def main():
    a = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    a.add_argument('--billboard', required=True)
    a.add_argument('--rock', required=True)
    args = a.parse_args()

    nb, rb, fins, paires, retours = mesurer_billboard(args.billboard)
    nr, rr = mesurer_rock(args.rock)
    sortie = {
        'billboard': {
            'morceaux': nb,
            'repetition': taux(rb['repetitions'], rb['frontieres']),
            'repetition_debut': taux(rb['repetitions_debut'], rb['frontieres_debut']),
            'repetition_fin': taux(rb['repetitions_fin'], rb['frontieres_fin']),
            'frontieres': rb['frontieres'],
        },
        'rock-corpus': {
            'analyses': nr,
            'repetition': taux(rr['repetitions'], rr['frontieres']),
            'frontieres': rr['frontieres'],
        },
        'ensemble': {
            'repetition': taux(rb['repetitions'] + rr['repetitions'], rb['frontieres'] + rr['frontieres']),
        },
        'fins': {},
    }
    for genre in ('section', 'milieu'):
        total = sum(fins[genre].values())
        conclusives = sum(n for (av, de), n in paires[genre].items() if de == 0 and av in (7, 5, 10))
        sortie['fins'][genre] = {
            'lignes': total,
            'derniere': {DEGRES[k]: taux(n, total) for k, n in fins[genre].most_common(6)},
            'conclusive': taux(conclusives, total),
            'demi_cadence': taux(fins[genre][7], total),
            'V-I': taux(paires[genre][(7, 0)], total),
            'IV-I': taux(paires[genre][(5, 0)], total),
            'bVII-I': taux(paires[genre][(10, 0)], total),
            'IV_ou_bVII_puis_I': taux(retours[genre][(5, 0)] + retours[genre][(10, 0)], total),
            'V_puis_I': taux(retours[genre][(7, 0)], total),
            'cadence': taux(conclusives + fins[genre][7] + retours[genre][(5, 0)] + retours[genre][(10, 0)], total),
        }
    json.dump(sortie, sys.stdout, indent=2, ensure_ascii=False)
    print()


if __name__ == '__main__':
    main()
