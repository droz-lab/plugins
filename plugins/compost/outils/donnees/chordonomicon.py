#!/usr/bin/env python3
"""Tables de comptage tirees de Chordonomicon (Kantarelis et al. 2024). Hors compilation, bibliotheque standard seulement.

  python chordonomicon.py essais             lecteur, estimation de tonalite et comptage sur des cas ecrits a la main
  python chordonomicon.py controler <cache>  fiabilite de l'estimation de tonalite sur des corpus ou le ton est annote
                                             (McGill Billboard ; ChoCo s'il est dans le cache)
  python chordonomicon.py faire <cache>      ecrit savoir/tables/chordonomicon-*.json (une table par style) et le bilan

Le fichier est attendu en <cache>/chordonomicon/chordonomicon_v2.csv ("python tables.py recuperer <cache>" le
telecharge) ; il est refuse si son empreinte differe de sources.json. Lancer Python avec -I sur ces donnees.

LICENCE : Chordonomicon est sous CC BY-NC 4.0 (pas d'usage commercial). Decision de Fx (plugins/compost/DECISIONS.md,
reponse 3 du cadrage du catalogue) : ces tables n'entrent dans Compost que sous forme de comptages agreges, et
seulement tant que Compost est gratuit. Compost devient payant : retirer ces tables (base.json, profils, plugin).

Ce que Chordonomicon donne et ne donne pas (article : https://arxiv.org/abs/2410.22046) :
  - 679 807 grilles d'Ultimate Guitar, tapees par des amateurs ; accords absolus, sections (<verse_1>...), deux
    accords identiques qui se suivent deja fusionnes par les auteurs ;
  - AUCUNE tonalite : "Each song's tonal key was excluded as its assignment is a globally interpretive judgment".
    Elle est estimee ici (section "Tonalite") ; les grilles ou l'estimation n'est pas nette sont ecartees ;
  - main_genre : un des 12 genres principaux des auteurs, tire des genres Spotify. L'API Spotify ne donne des genres
    qu'aux artistes : c'est le genre de l'artiste, pas celui du morceau.

Styles pris : ceux que ChoCo et les tables pop rock ne couvrent pas (GENRES). Les autres genres principaux (pop, rock,
pop rock, alternative, country, soul, jazz) ont deja une table dans la base.
"""
import collections
import csv
import json
import math
import re
import sys

import pathlib

ICI = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(ICI))  # tables.py, billboard.py et choco.py sont a cote, meme en mode isole (-I)

import billboard  # noqa: E402
import tables  # noqa: E402

CORPUS = 'chordonomicon'
CLE = 'csv'
SCRIPT = 'outils/donnees/chordonomicon.py'

# main_genre -> style (nom de fichier). Ordre d'ecriture des tables.
GENRES = {'electronic': 'electro', 'rap': 'hip-hop', 'reggae': 'reggae', 'metal': 'metal', 'punk': 'punk'}
STYLES = list(GENRES.values())
NOMS = {'electro': 'electro (EDM, house, trance, dubstep, drum and bass...)', 'hip-hop': 'hip-hop et rap',
        'reggae': 'reggae (roots, dancehall, reggae fusion, reggaeton...)', 'metal': 'metal',
        'punk': 'punk (punk rock, skate punk, ska punk, pop punk, folk punk...)'}
# Sous ce nombre de morceaux gardes, un style n'a pas de table (trop peu pour des suites de trois accords).
MINIMUM_MORCEAUX = 1000

# --------------------------------------------------------------------------------------------
# Lecture d'une grille. Un jeton : une section "<verse_1>", ou un accord. Ecriture des accords (lue dans le
# fichier, l'article ne la decrit pas) : fondamentale A a G, puis "s" pour diese ou "b" pour bemol ("Cs", "Bb"),
# puis la qualite ("min7", "sus4" : "Csus4" est do sus4, "Cssus4" do diese sus4), puis une basse en nom de note
# ("/Fs") que l'on ignore, comme dans les autres tables. 56 qualites dans le fichier ; chacune est traduite dans la
# syntaxe de Harte puis lue par billboard.lire_accord. Celles dont le sens n'est pas sur (rares : moins de 0,01 %
# des accords chacune) restent illisibles : elles coupent le passage, comptees dans "hors".

QUALITES = {
    '': 'maj', 'min': 'min', '7': '7', 'min7': 'min7', 'maj7': 'maj7', 'dim': 'dim', 'dim7': 'dim7', 'aug': 'aug',
    'minmaj7': 'minmaj7', 'augmaj7': 'aug(7)',
    'no3d': '5',                      # accord de puissance (quinte a vide), 1,4 % des accords
    'sus4': 'sus4', 'sus2': 'sus2', '7sus4': 'sus4(b7)', '7sus2': 'sus2(b7)', 'maj7sus2': 'sus2(7)',
    'maj7sus4': 'sus4(7)',
    'add9': 'maj(9)', 'minadd9': 'min(9)', 'add11': 'maj(11)', 'minadd11': 'min(11)',
    'add13': 'maj(13)', 'minadd13': 'min(13)',   # la sixte (C6) : ignoree par les vocabulaires
    '9': '9', 'min9': 'min9', 'maj9': 'maj9', '11': '11', 'min11': 'min11', 'maj11': 'maj11',
    '13': '13', 'min13': 'min13', 'maj13': 'maj13', '7b9': '7(b9)', 'minmaj9': 'minmaj7(9)', 'augmaj9': 'aug(7,9)',
}
# Laissees illisibles : majs9, maj911s, majs911s, 13b, dimb7, dim9, 13b9, 11s, minb9, maj1311s, 11b9, dimadd13,
# dim13b9, dimb9, minmaj11, minmaj13, min1113b, dimadd11, dim11b9, augmaj11, dim11 (moins de 0,03 % a elles toutes).

RE_ACCORD = re.compile(r'([A-G])(s(?!us)|b)?([a-z0-9]*)(?:/([A-G](?:s|b)?)?)?$')
RE_SECTION = re.compile(r'<([a-z_]+?)(?:_\d+)?>$')
ACCORD_ILLISIBLE = 'accord illisible'


def lire_accord(jeton):
    """"Csmin7/Gs" -> (classe de la fondamentale, {degre: alteration}, raison) comme billboard.lire_accord ;
    qualite inconnue : (classe, None, "accord illisible") ; jeton incompris : None."""
    m = RE_ACCORD.match(jeton)
    if not m:
        return None
    lettre, alteration, qualite, _basse = m.groups()
    racine = billboard.classe_note(lettre, '#' if alteration == 's' else (alteration or ''))
    harte = QUALITES.get(qualite)
    if harte is None:
        return racine, None, ACCORD_ILLISIBLE
    _, sons, raison = billboard.lire_accord('C:' + harte)
    return racine, sons, raison


def lire_grille(texte):
    """Les sections d'une grille : [(nom, [(racine, sons, raison, jeton)])]. Avant la premiere balise : section ""."""
    sections = [('', [])]
    for jeton in texte.split():
        s = RE_SECTION.match(jeton)
        if s:
            sections.append((s.group(1), []))
            continue
        a = lire_accord(jeton)
        if a is None:
            sections[-1][1].append((None, None, ACCORD_ILLISIBLE, jeton))
        else:
            sections[-1][1].append((a[0], a[1], a[2], jeton))
    return [(nom, accords) for nom, accords in sections if accords]


# --------------------------------------------------------------------------------------------
# Tonalite. Chordonomicon n'en donne pas ; les tables comptent des degres. On estime la tonique de chaque grille
# par deux methodes independantes et on ne garde la grille que si elles donnent la meme tonique, chacune nettement :
#
#  1. Krumhansl-Schmuckler (Krumhansl 1990, Cognitive Foundations of Musical Pitch, chap. 4) : correlation entre
#     la distribution des sons des accords (fondamentale, tierce ou seconde/quarte suspendue, quinte, septieme ;
#     chaque accord une fois, la grille n'a pas de durees) et les profils de Krumhansl et Kessler 1982 (Psychological
#     Review 89(4), 334-368), dans les 24 tons. Plus 0,1 si le premier accord, et 0,1 si le dernier, ont la tonique
#     pour fondamentale. Score d'une tonique : le meilleur de ses deux modes.
#  2. Vraisemblance de la grille dans un modele de transitions entre triades (le principe bayesien de Temperley 2007,
#     Music and Probability, chap. 4 : P(ton | grille) proportionnel a P(grille | ton), applique aux accords) appris
#     sur la table du Rock Corpus de la base (CC BY 4.0 ; de Clercq et Temperley 2011). Moyenne par accord du
#     logarithme de P(premier accord) puis P(accord | precedent), lissees (unigrammes + ALPHA, transitions melangees
#     aux unigrammes avec un poids BETA). Plus 0,2 pour un premier, et 0,2 pour un dernier accord sur la tonique.
#
# Seuils (MARGE_KS, MARGE_TRANSITIONS : ecart entre la meilleure tonique et la deuxieme) choisis sur la moitie paire
# des numeros de McGill Billboard (ton annote par des experts), verifies sur la moitie impaire et sur ChoCo :
# "python chordonomicon.py controler <cache>", resultats dans NOTICE.md et NOTES.md.
#
# Modulations : une section d'au moins 3 triades dont la meilleure tonique (methode 2 seule) n'est pas celle de la
# grille, avec un ecart de plus de ECART_SECTION, n'est pas comptee (coupure) : un dernier refrain un ton plus haut,
# un pont dans un autre ton. Rien n'est compte d'une section coupee a la suivante.
#
# Biais connu : le modele 2 vient du rock ; les KK viennent d'auditeurs de musique tonale occidentale. Une grille qui
# ne ressemble a aucun des deux (modale, sans tierce, un seul accord en boucle) est plus souvent ecartee : les tables
# sous-representent ces grilles-la.

KK_MAJEUR = [6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88]
KK_MINEUR = [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17]
BONUS_KS = 0.1
BONUS_TRANSITIONS = 0.2
ALPHA, BETA = 0.5, 20.0
MARGE_KS = 0.15
MARGE_TRANSITIONS = 0.2
ECART_SECTION = 0.5
MINIMUM_TRIADES = 6         # triades (apres fusion des repetitions) pour estimer un ton
MINIMUM_SECTION = 3
TABLE_MODELE = 'rock-corpus.json'
PAS = {2: 2, 3: 4, 4: 5, 5: 7, 7: 11}


def correlation(x, y):
    mx, my = sum(x) / len(x), sum(y) / len(y)
    num = sum((a - mx) * (b - my) for a, b in zip(x, y))
    den = math.sqrt(sum((a - mx) ** 2 for a in x) * sum((b - my) ** 2 for b in y))
    return num / den if den else 0.0


class Estimateur:
    def __init__(self, systeme):
        self.systeme = systeme
        ecritures = {systeme.ecrire_accord(c, r): (c, r) for c in range(12) for r in range(len(systeme.qualites))}
        donnees = json.loads((tables.SAVOIR / 'tables' / TABLE_MODELE).read_text(encoding='utf-8'))['tables'][0]
        triades = next(c for c in donnees['comptages'] if c['nom'] == 'triades')
        symboles = [ecritures[s] for s in triades['symboles']]
        uni = collections.Counter()
        for ligne in triades['suites'][0]:
            uni[symboles[ligne[0]]] += ligne[1]
        self.bi = collections.Counter()
        self.sortants = collections.Counter()
        for ligne in triades['suites'][1]:
            self.bi[(symboles[ligne[0]], symboles[ligne[1]])] += ligne[2]
            self.sortants[symboles[ligne[0]]] += ligne[2]
        univers = [(c, r) for c in range(12) for r in range(len(systeme.qualites))]
        total = sum(uni.values()) + ALPHA * len(univers)
        self.pu = {k: (uni[k] + ALPHA) / total for k in univers}
        self.lu = {k: math.log(p) for k, p in self.pu.items()}
        self.cache = {}

    def triade(self, sons):
        if sons is None:
            return None
        return self.systeme.qualite(sons, self.systeme.sons[0])[0]

    def l2(self, a, b):
        cle = (a, b)
        if cle not in self.cache:
            self.cache[cle] = math.log((self.bi.get(cle, 0) + BETA * self.pu[b]) / (self.sortants[a] + BETA))
        return self.cache[cle]

    def transitions(self, suite, tonique):
        """Score de la methode 2 pour une suite [(racine, rang)] et une tonique (sans les bonus)."""
        rel = [((r - tonique) % 12, q) for r, q in suite]
        return (self.lu[rel[0]] + sum(self.l2(a, b) for a, b in zip(rel, rel[1:]))) / len(rel)

    def scores_transitions(self, suite):
        sortie = []
        for t in range(12):
            s = self.transitions(suite, t)
            s += BONUS_TRANSITIONS * ((suite[0][0] == t) + (suite[-1][0] == t))
            sortie.append(s)
        return sortie

    @staticmethod
    def scores_ks(accords):
        """accords : [(racine, sons)]. Score par tonique (le meilleur des deux modes) et mode retenu par tonique."""
        h = [0.0] * 12
        for r, sons in accords:
            h[r] += 1
            for n, a in sons.items():
                if n in PAS:
                    h[(r + PAS[n] + a) % 12] += 1
        scores, modes = [], []
        for t in range(12):
            ma = correlation(h, [KK_MAJEUR[(i - t) % 12] for i in range(12)])
            mi = correlation(h, [KK_MINEUR[(i - t) % 12] for i in range(12)])
            bonus = BONUS_KS * ((accords[0][0] == t) + (accords[-1][0] == t))
            scores.append(max(ma, mi) + bonus)
            modes.append('majeur' if ma >= mi else 'mineur')
        return scores, modes

    @staticmethod
    def suite(accords):
        """Les triades d'une liste [(racine, rang)], sans deux fois de suite la meme."""
        sortie = []
        for x in accords:
            if x[1] is not None and (not sortie or sortie[-1] != x):
                sortie.append(x)
        return sortie

    def estimer(self, sections):
        """sections : [[(racine, sons)]] (sons None : accord illisible). Rend (tonique, mode, sections coupees) ou
        (None, raison, None) si la tonique n'est pas nette."""
        lues = [[(r, s) for r, s in sec if r is not None and s is not None] for sec in sections]
        toutes = [x for sec in lues for x in sec]
        suite = self.suite([(r, self.triade(s)) for r, s in toutes])
        if len(suite) < MINIMUM_TRIADES:
            return None, 'trop peu d\'accords', None
        st = self.scores_transitions(suite)
        sk, modes = self.scores_ks([(r, s) for r, s in toutes if self.triade(s) is not None])
        ordre_t = sorted(range(12), key=lambda t: (-st[t], t))
        ordre_k = sorted(range(12), key=lambda t: (-sk[t], t))
        if ordre_t[0] != ordre_k[0]:
            return None, 'methodes en desaccord', None
        if st[ordre_t[0]] - st[ordre_t[1]] < MARGE_TRANSITIONS or sk[ordre_k[0]] - sk[ordre_k[1]] < MARGE_KS:
            return None, 'ecart trop faible', None
        tonique = ordre_t[0]
        coupees = set()
        for i, sec in enumerate(lues):
            s = self.suite([(r, self.triade(x)) for r, x in sec])
            if len(s) < MINIMUM_SECTION:
                continue
            locaux = [self.transitions(s, t) for t in range(12)]
            meilleur = max(range(12), key=lambda t: (locaux[t], -t))
            if meilleur != tonique and locaux[meilleur] - locaux[tonique] > ECART_SECTION:
                coupees.add(i)
        return tonique, modes[tonique], coupees


def evenements(sections, tonique, coupees):
    """Les evenements de tables.Comptage : tonique estimee, sections coupees remplacees par une coupure."""
    sortie = []
    for i, (_, accords) in enumerate(sections):
        if i in coupees:
            sortie.append(('coupure',))
            continue
        for racine, sons, raison, jeton in accords:
            if racine is None:
                sortie.append(('accord', tonique, None, None, ACCORD_ILLISIBLE, jeton))
            else:
                sortie.append(('accord', tonique, (racine - tonique) % 12, sons, raison, jeton))
    return sortie


# --------------------------------------------------------------------------------------------
# Lecture du fichier.

def lignes_csv(chemin):
    csv.field_size_limit(1 << 30)
    with open(chemin, newline='', encoding='utf-8') as f:
        yield from csv.DictReader(f)


class Releve:
    def __init__(self):
        self.lus = collections.Counter()           # main_genre -> lignes
        self.doublons = collections.Counter()      # style -> lignes sautees (meme morceau Spotify ou meme grille)
        self.ecartes = collections.defaultdict(collections.Counter)  # style -> raison -> grilles
        self.gardes = collections.Counter()
        self.modes = collections.defaultdict(collections.Counter)
        self.coupees = collections.Counter()       # style -> sections coupees
        self.sections = collections.Counter()      # style -> sections


def repartir(lignes, estimateur, releve):
    """(style, identifiant, evenements) pour chaque grille gardee, dans l'ordre du fichier. Doublons : une ligne dont
    le morceau Spotify (spotify_song_id) ou la grille exacte a deja ete vu dans le meme style est sautee."""
    vus = collections.defaultdict(set)
    for ligne in lignes:
        genre = ligne.get('main_genre') or ''
        releve.lus[genre] += 1
        style = GENRES.get(genre)
        if style is None:
            continue
        cles = [('grille', ligne['chords'])]
        if ligne.get('spotify_song_id'):
            cles.append(('spotify', ligne['spotify_song_id']))
        if any(c in vus[style] for c in cles):
            releve.doublons[style] += 1
            continue
        vus[style].update(cles)
        sections = lire_grille(ligne['chords'])
        tonique, mode, coupees = estimateur.estimer([[(r, s) for r, s, _, _ in a] for _, a in sections])
        if tonique is None:
            releve.ecartes[style][mode] += 1
            continue
        releve.gardes[style] += 1
        releve.modes[style][mode] += 1
        releve.sections[style] += len(sections)
        releve.coupees[style] += len(coupees)
        yield style, ligne['id'], evenements(sections, tonique, coupees)


# --------------------------------------------------------------------------------------------
# Les tables.

def table_style(style, liste, morceaux, releve):
    source = tables.SOURCES['corpus'][CORPUS]
    ecartes = sum(releve.ecartes[style].values())
    titre = (f'Suites d\'accords {NOMS[style]} tirees de Chordonomicon : {morceaux} grilles d\'Ultimate Guitar tapees '
             f'par des amateurs, dont l\'artiste est classe "{[g for g, s in GENRES.items() if s == style][0]}" par '
             'Chordonomicon d\'apres ses genres Spotify (genre de l\'artiste, pas du morceau). Tonalite absente de la '
             f'source, estimee (deux methodes d\'accord) ; {ecartes} grilles ambigues ecartees, sections modulantes '
             'non comptees. Licence non commerciale : seulement tant que Compost est gratuit')
    return {
        'id': f'table-chordonomicon-{style}',
        'titre': titre,
        'niveau': 'P',
        'source': {'ref': source['reference'], 'url': source['page'], 'licence': source['licence']},
        'test': 'tables',
        'systeme': tables.SYSTEME,
        'corpus': {
            'nom': source['nom'],
            'version': source['version'],
            'recupere': source['recupere'],
            'analyses': morceaux,
            'morceaux': morceaux,
            'script': SCRIPT,
            'archives': [{'url': a['url'], 'sha256': a['sha256']} for a in source['archives'].values()],
        },
        'comptages': [c.rendre() for c in liste],
    }


def faire(cache):
    systeme = tables.Systeme(tables.SAVOIR / 'systemes' / f'{tables.SYSTEME}.json', tables.SYSTEME)
    estimateur = Estimateur(systeme)
    chemin = tables.ouvrir(cache, CORPUS, CLE)
    releve = Releve()
    comptes = {s: tables.comptages(systeme) for s in STYLES}
    identifiants = {s: set() for s in STYLES}
    for style, identifiant, ev in repartir(lignes_csv(chemin), estimateur, releve):
        if identifiant in identifiants[style]:
            raise SystemExit(f'grille en double : {identifiant}')
        identifiants[style].add(identifiant)
        for c in comptes[style]:
            c.ajouter(identifiant, ev)
    print('Chordonomicon, lignes lues par genre principal : '
          + ', '.join(f'{g or "(aucun)"} {n}' for g, n in releve.lus.most_common()))
    for style in STYLES:
        ecartes = releve.ecartes[style]
        lus = releve.gardes[style] + sum(ecartes.values())
        print(f'{style} : {lus} grilles (apres {releve.doublons[style]} doublons), gardees {releve.gardes[style]} '
              f'({100 * releve.gardes[style] / max(1, lus):.0f} %), ecartees : '
              + ', '.join(f'{r} {n}' for r, n in ecartes.most_common())
              + f' ; modes (Krumhansl-Kessler) : ' + ', '.join(f'{m} {n}' for m, n in releve.modes[style].most_common())
              + f' ; sections coupees (modulation) : {releve.coupees[style]} sur {releve.sections[style]}')
        n = len(identifiants[style])
        if n < MINIMUM_MORCEAUX:
            print(f'  pas de table : {n} grilles gardees, moins de {MINIMUM_MORCEAUX}')
            continue
        tables.bilan(f'table-chordonomicon-{style}', comptes[style], n, n)
        tables.ecrire(tables.SAVOIR / 'tables' / f'chordonomicon-{style}.json',
                      tables.texte_json(table_style(style, comptes[style], n, releve)))


# --------------------------------------------------------------------------------------------
# Controle : l'estimation sur des corpus ou le ton est annote.

def sections_billboard(texte):
    """Une annotation McGill Billboard en sections [[(racine, sons, ton annote)]], comme une grille de Chordonomicon :
    sans durees, repetitions "x3" developpees, deux accords identiques qui se suivent fusionnes. Une section commence a
    chaque ligne qui porte une lettre de section ("A, verse,")."""
    tonique, sections = None, []
    for ligne in texte.splitlines():
        if ligne.startswith('#'):
            m = re.match(r'#\s*tonic:\s*(\S+)', ligne)
            if m:
                n = re.fullmatch(r'([A-G])([b#]*)', m.group(1))
                tonique = billboard.classe_note(*n.groups()) if n else None
            continue
        contenu = ligne.partition('\t')[2]
        p, d = contenu.find('|'), contenu.rfind('|')
        if p < 0 or p == d:
            continue
        if re.match(r"\s*[A-Z]'*,", contenu[:p]) or not sections:
            sections.append([])
        phrase = []
        for j in contenu[p:d].replace('|', ' ').split():
            if j in ('.', 'N', '&pause', '*') or re.fullmatch(r'\(\d+/\d+\)', j):
                continue
            try:
                r, s, _ = billboard.lire_accord(j)
            except billboard.Erreur:
                continue
            if s is not None and tonique is not None:
                phrase.append((r, s, tonique))
        f = re.search(r'\bx(\d+)\b', contenu[d + 1:])
        sections[-1].extend(phrase * (int(f.group(1)) if f else 1))
    sortie = []
    for sec in sections:
        fusion = []
        for x in sec:
            if not fusion or fusion[-1][:2] != x[:2]:
                fusion.append(x)
        if fusion:
            sortie.append(fusion)
    return sortie


def mesurer(nom, grilles, estimateur):
    """grilles : (identifiant, [[(racine, sons, ton annote)]]). Affiche et rend (grilles, gardees, exactes, accords
    comptes bien places en %)."""
    n = gardees = exactes = places = comptes = 0
    erreurs = collections.Counter()
    for _, sections in grilles:
        annotes = [t for sec in sections for _, _, t in sec]
        if not annotes:
            continue
        n += 1
        vrai = collections.Counter(annotes).most_common(1)[0][0]
        tonique, _, coupees = estimateur.estimer([[(r, s) for r, s, _ in sec] for sec in sections])
        if tonique is None:
            continue
        gardees += 1
        exactes += tonique == vrai
        if tonique != vrai:
            erreurs[(tonique - vrai) % 12] += 1
        for i, sec in enumerate(sections):
            if i not in coupees:
                comptes += len(sec)
                places += sum(1 for _, _, t in sec if t == tonique)
    noms = ['tonique', 'b2', '2', 'b3', '3', '4', '#4', '5', 'b6', '6', 'b7', '7']
    print(f'{nom} : {n} grilles, gardees {gardees} ({100 * gardees / max(1, n):.0f} %), tonique exacte '
          f'{exactes} ({100 * exactes / max(1, gardees):.1f} % des gardees), accords comptes dans le bon ton '
          f'{100 * places / max(1, comptes):.1f} %' + (' ; erreurs (tonique estimee = degre de la vraie) : '
                                                       + ', '.join(f'{noms[k]} {v}' for k, v in sorted(erreurs.items()))
                                                       if erreurs else ''))
    return n, gardees, exactes, 100 * places / max(1, comptes)


def grilles_choco(chemin):
    """(sous-corpus ou style, identifiant, sections) des JAMS de ChoCo qui ont un ton : une section par grille."""
    import zipfile
    import choco
    dossiers = {
        'partitions/ireal-pro/choco/forum/jams-converted': 'ireal-pro',
        'partitions/ireal-pro/choco/playlists/jams-converted': 'ireal-pro',
        'partitions/isophonics/choco/jams': 'pop rock (Isophonics : Beatles, Queen, Carole King, Michael Jackson, Zweieck)',
        'partitions/robbie-williams/choco/jams-converted': 'pop (Robbie Williams)',
    }
    # USPop 2002 et RWC-Pop n'ont pas de ton annote dans ChoCo ; Isophonics n'a pas de "jams-converted" : ses accords
    # sont deja en Harte (namespace "chord"), renomme ici pour choco.lire_jams.
    with zipfile.ZipFile(chemin) as z:
        for info in sorted(z.infolist(), key=lambda i: i.filename):
            relatif = info.filename.split('/', 1)[1] if '/' in info.filename else info.filename
            dossier = relatif.rpartition('/')[0]
            if dossier not in dossiers or not relatif.endswith('.jams'):
                continue
            texte = z.read(info).decode('utf-8')
            if 'isophonics' in dossier:
                j = json.loads(texte)
                for a in j.get('annotations', []):
                    if a.get('namespace') == 'chord':
                        a['namespace'] = 'chord_harte'
                texte = json.dumps(j)
            try:
                _, _, genre, ev = choco.lire_jams(texte)
            except choco.Illisible:
                continue
            groupe = dossiers[dossier]
            if groupe == 'ireal-pro':
                style = choco.style_ireal(genre)
                if style is None:
                    continue
                groupe = f'iReal Pro, {style}'
            sec = []
            for e in ev:
                if e[0] != 'accord' or e[3] is None:
                    continue
                x = ((e[2] + e[1]) % 12, e[3], e[1])
                if not sec or sec[-1][:2] != x[:2]:
                    sec.append(x)
            if sec:
                yield groupe, relatif, [sec]


def controler(cache):
    systeme = tables.Systeme(tables.SAVOIR / 'systemes' / f'{tables.SYSTEME}.json', tables.SYSTEME)
    estimateur = Estimateur(systeme)
    paires, impaires = [], []
    for identifiant, morceau, texte in tables.analyses_billboard(cache):
        (paires if int(identifiant) % 2 == 0 else impaires).append((identifiant, sections_billboard(texte)))
    print('Estimation de tonalite : tonique de la grille contre le ton annote le plus frequent.')
    mesurer('McGill Billboard, numeros pairs (seuils choisis ici)', paires, estimateur)
    mesurer('McGill Billboard, numeros impairs (controle)', impaires, estimateur)
    archive = pathlib.Path(cache) / 'choco' / 'choco-v1.0.0.zip'
    if archive.is_file():
        tables.ouvrir(cache, 'choco', 'archive')
        groupes = collections.defaultdict(list)
        for groupe, identifiant, sections in grilles_choco(archive):
            groupes[groupe].append((identifiant, sections))
        for groupe in sorted(groupes):
            mesurer(f'ChoCo, {groupe} (une section par grille : pas de coupure)', groupes[groupe], estimateur)
    else:
        print(f'(ChoCo absent de {archive} : controle sur Billboard seulement)')
    return True


# --------------------------------------------------------------------------------------------
# Essais : des cas ecrits a la main, sans corpus.

def transposer(texte, k):
    noms = ['C', 'Cs', 'D', 'Eb', 'E', 'F', 'Fs', 'G', 'Ab', 'A', 'Bb', 'B']
    sortie = []
    for jeton in texte.split():
        m = RE_ACCORD.match(jeton)
        if jeton.startswith('<') or not m:
            sortie.append(jeton)
            continue
        lettre, alt, qualite, _ = m.groups()
        r = billboard.classe_note(lettre, '#' if alt == 's' else (alt or ''))
        sortie.append(noms[(r + k) % 12] + qualite)
    return ' '.join(sortie)


def essais():
    echecs = []

    def egal(quoi, obtenu, attendu):
        if obtenu != attendu:
            echecs.append(f'{quoi} : obtenu {obtenu!r}, attendu {attendu!r}')

    majeur, mineur = {3: 0, 5: 0}, {3: -1, 5: 0}
    egal('accord, do', lire_accord('C'), (0, majeur, None))
    egal('accord, do diese mineur', lire_accord('Csmin'), (1, mineur, None))
    egal('accord, si bemol 7', lire_accord('Bb7'), (10, {3: 0, 5: 0, 7: -1}, None))
    egal('accord, mi sus4 (pas mi diese)', lire_accord('Esus4'), (4, {4: 0, 5: 0}, None))
    egal('accord, mi diese sus4', lire_accord('Essus4'), (5, {4: 0, 5: 0}, None))
    egal('accord, basse ignoree', lire_accord('Amin/G'), (9, mineur, None))
    egal('accord, barre sans basse', lire_accord('Ab/'), (8, majeur, None))
    egal('accord, quinte a vide', lire_accord('Gno3d'), (7, {5: 0}, None))
    egal('accord, sixte', lire_accord('Dadd13'), (2, {3: 0, 5: 0, 13: 0}, None))
    egal('accord, qualite non lue', lire_accord('Cmaj911s'), (0, None, ACCORD_ILLISIBLE))
    egal('accord, jeton incompris', lire_accord('H7'), None)
    egal('grille, sections', [(n, [j for _, _, _, j in a]) for n, a in lire_grille('G <verse_1> C D <chorus_12> Emin')],
         [('', ['G']), ('verse', ['C', 'D']), ('chorus', ['Emin'])])

    systeme = tables.Systeme(tables.SAVOIR / 'systemes' / f'{tables.SYSTEME}.json', tables.SYSTEME)
    e = Estimateur(systeme)

    def ton(texte):
        sections = lire_grille(texte)
        t, m, c = e.estimer([[(r, s) for r, s, _, _ in a] for _, a in sections])
        return t, m, sorted(c) if c is not None else c

    sol = '<verse_1> G C G D G C D G <chorus_1> C G D Emin C G D G'
    egal('ton, sol majeur', ton(sol), (7, 'majeur', []))
    for k in range(12):
        egal(f'ton, transpose de {k}', ton(transposer(sol, k))[0], (7 + k) % 12)
    la_mineur = '<verse_1> Amin Dmin E7 Amin Dmin G C E7 Amin <chorus_1> F G Amin Dmin E7 Amin'
    egal('ton, la mineur', ton(la_mineur), (9, 'mineur', []))
    egal('ton, relatifs en va-et-vient (la mineur ou do majeur) : ecarte', ton('Amin C Amin C Amin C Amin C'),
         (None, 'ecart trop faible', None))
    egal('ton, accords de puissance en mi', ton('Eno3d Gno3d Ano3d Cno3d Dno3d Eno3d Gno3d Ano3d Eno3d')[0], 4)
    egal('ton, trop court : ecarte', ton('C F G C')[1], 'trop peu d\'accords')
    # Dernier refrain un ton plus haut : la section est coupee, le reste garde son ton.
    module = sol + ' <verse_2> G C G D G C D G <chorus_2> ' + transposer('C G D Emin C G D G', 2)
    egal('ton, modulation', ton(module), (7, 'majeur', [3]))
    ev = evenements(lire_grille(module), 7, {3})
    egal('evenements, coupure', [x[0] for x in ev].count('coupure'), 1)
    egal('evenements, degres', [x[2] for x in ev[:4]], [0, 5, 0, 7])
    egal('evenements, accord illisible', evenements(lire_grille('Cmaj911s'), 0, set()),
         [('accord', 0, 0, None, ACCORD_ILLISIBLE, 'Cmaj911s')])

    # Comptage : une grille entiere, comme dans faire.
    (c,) = tables.comptages(systeme, ('triades',))
    c.ajouter('1', evenements(lire_grille(module), 7, {3}))
    r = c.rendre()
    egal('comptage, symboles', r['symboles'], ['I', 'IV', 'V', 'vi'])
    egal('comptage, passages', r['passages'], 1)

    # Billboard, comme le lit le controle.
    texte = ('# tonic: C\n\n0.0\tsilence\n0.1\tA, intro, | C:maj | C:maj G:maj | x2\n'
             '1.0\tB, verse, | A:min | F:maj . |\n# tonic: D\n2.0\tC, chorus, | D:maj | G:maj |\n')
    egal('Billboard en sections', sections_billboard(texte),
         [[(0, majeur, 0), (7, majeur, 0), (0, majeur, 0), (7, majeur, 0)], [(9, mineur, 0), (5, majeur, 0)],
          [(2, majeur, 2), (7, majeur, 2)]])

    for x in echecs:
        print('ECHEC : ' + x)
    print('essais de chordonomicon.py : ' + ('tout passe' if not echecs else f'{len(echecs)} echec(s)'))
    return not echecs


def main():
    if sys.argv[1:] == ['essais']:
        return 0 if essais() else 1
    if len(sys.argv) != 3 or sys.argv[1] not in ('controler', 'faire'):
        print(__doc__)
        return 2
    if sys.argv[1] == 'controler':
        return 0 if controler(sys.argv[2]) else 1
    faire(sys.argv[2])
    return 0


if __name__ == '__main__':
    sys.exit(main())
