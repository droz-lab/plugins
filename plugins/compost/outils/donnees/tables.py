#!/usr/bin/env python3
"""Tables de comptage de Compost (palier 1, etape 3). Hors compilation, bibliotheque standard seulement.

  python tables.py essais              verifie les lecteurs et le comptage sur des cas ecrits a la main (sans corpus)
  python tables.py recuperer <cache>   telecharge les corpus de sources.json dans <cache> et verifie leur empreinte
  python tables.py controler <cache>   compare le lecteur du Rock Corpus aux listes d'accords de ses auteurs
  python tables.py faire <cache>       ecrit savoir/tables/*.json et les fichiers d'essai du moteur

<cache> est un dossier hors du depot : les corpus n'y entrent jamais, seulement les comptages.

Ce qu'une table compte (savoir/FORMAT.md, "Tables") : des suites de un, deux et trois accords qui se
suivent, dans trois vocabulaires (fondamentales, triades, accords). Conventions de comptage : celles de
de Clercq et Temperley 2011, que le test compost_moteur verifie sur leurs tableaux publies.
"""
import collections
import csv
import hashlib
import json
import pathlib
import re
import sys
import tarfile
import time
import urllib.error
import urllib.request
import zipfile

ICI = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(ICI))  # les deux lecteurs sont a cote, meme si Python est lance en mode isole (-I)

import billboard  # noqa: E402
import rock_corpus  # noqa: E402

COMPOST = ICI.parent.parent
SAVOIR = COMPOST / 'savoir'
ESSAIS = COMPOST / 'moteur' / 'tests' / 'donnees' / 'tables'
SOURCES = json.loads((ICI / 'sources.json').read_text(encoding='utf-8'))
SCRIPT = 'outils/donnees/tables.py'
SYSTEME = '12-tet'

# Orthographe des douze fondamentales : celle de de Clercq et Temperley 2011 (tableau 2).
ORTHOGRAPHE = '1 b2 2 b3 3 4 #4 5 b6 6 b7 7'
# Longueur des plus longues suites comptees.
LONGUEUR = 3

HORS_SYSTEME = 'qualite hors du systeme'


# --------------------------------------------------------------------------------------------
# Le systeme de hauteurs, lu dans la base : les qualites d'accords et leur ecriture viennent de la.

class Systeme:
    def __init__(self, chemin, identifiant):
        donnees = json.loads(chemin.read_text(encoding='utf-8'))
        s = next(x for x in donnees['systemes'] if x['id'] == identifiant)
        self.id = identifiant
        self.periode = s['periode']
        self.naturels = s['naturels']
        self.saut = s['accords']['saut']
        self.qualites = s['accords']['qualites']
        self.figures = {len(f): f for f in s['accords']['figures']}
        self.degres = []  # par classe : (rang du nom, alteration, texte)
        for texte in ORTHOGRAPHE.split():
            m = re.fullmatch(r'([b#]*)(\d+)', texte)
            self.degres.append((int(m.group(2)) - 1, m.group(1).count('#') - m.group(1).count('b'), texte))
        classes = [(self.naturels[n] + a) % self.periode for n, a, _ in self.degres]
        if classes != list(range(self.periode)):
            raise SystemExit(f'ORTHOGRAPHE ne couvre pas les {self.periode} classes du systeme {identifiant}')
        # L'ossature de chaque qualite : {numero de degre: pas au-dessus de la fondamentale}. Une qualite
        # empilee prend un son tous les "saut" noms (tierce, quinte, septieme) ; une qualite qui dit ses
        # propres degres ("4 5" pour sus4) les donne tels quels.
        self.ossatures = []
        for q in self.qualites:
            if 'degres' in q:
                sons = {}
                for texte in q['degres'].split():
                    m = re.fullmatch(r'([b#]*)(\d+)', texte)
                    sons[int(m.group(2))] = self.pas(int(m.group(2)), m.group(1).count('#') - m.group(1).count('b'))
            else:
                sons = {1 + self.saut * (k + 1): p for k, p in enumerate(q['pas'])}
            self.ossatures.append(sons)
        # Les degres qui comptent pour reconnaitre une qualite : en 12-tet 2, 3, 4, 5 et 7.
        self.numeros = sorted({n for o in self.ossatures for n in o})
        # Nombre de sons des accords empiles : en 12-tet 3 (triades) et 4 (accords de septieme).
        self.sons = sorted({q['sons'] for q in self.qualites if 'degres' not in q})

    def pas(self, numero, alteration):
        """Pas, au-dessus de la fondamentale, du degre "numero" (3 = tierce) avec son alteration."""
        tours, rang = divmod(numero - 1, len(self.naturels))
        return self.naturels[rang] + self.periode * tours + alteration

    def qualite(self, sons, maximum):
        """Reduit un accord annote a une qualite du systeme d'au plus "maximum" sons : (rang, None) ou
        (None, raison). On garde, tels qu'annotes, les degres qui servent a reconnaitre une qualite (en
        12-tet : seconde ou quarte suspendue, tierce, quinte, et la septieme si "maximum" la prend) ;
        sixtes, neuviemes, onziemes, treiziemes et basse sont ignorees. La qualite est celle qui a
        exactement ces sons. Rien n'est devine : sans quinte, ou avec des sons qui ne font aucune
        qualite du systeme, pas de qualite."""
        plafond = 1 + self.saut * (maximum - 1)  # 5 pour trois sons, 7 pour quatre
        ossature = {n: self.pas(n, a) for n, a in sons.items() if n in self.numeros and n <= plafond}
        for rang, attendue in enumerate(self.ossatures):
            if attendue == ossature:
                return rang, None
        quinte = 1 + self.saut * 2
        return None, HORS_SYSTEME if quinte in ossature else f'sans degre {quinte}'

    def ecrire_degre(self, classe):
        return self.degres[classe][2]

    def ecrire_accord(self, classe, rang):
        """Ecriture de reference (savoir/FORMAT.md, "Chiffrage") : "bVII", "ii7", "IM7", "V7sus4", "I5"."""
        q = self.qualites[rang]
        nominal, alteration, _ = self.degres[classe]
        chiffre = romain(nominal + 1)
        if q['casse'] == 'minuscule':
            chiffre = chiffre.lower()
        return (('#' * alteration if alteration > 0 else 'b' * -alteration) + chiffre + q['marque']
                + self.figures[q['sons']][0] + q.get('suffixe', ''))


def romain(n):
    texte = ''
    for valeur, signe in ((10, 'X'), (9, 'IX'), (5, 'V'), (4, 'IV'), (1, 'I')):
        while n >= valeur:
            texte += signe
            n -= valeur
    return texte


# --------------------------------------------------------------------------------------------
# Comptage. Un evenement (rock_corpus.py, billboard.py) :
#   ('accord', ton, fondamentale ou None, sons ou None, raison ou None, symbole)
#   ('silence',)   rien ne sonne : l'accord precedent est repute tenir
#   ('coupure',)   harmonie inconnue : on ne compte rien a travers

class Comptage:
    """Un vocabulaire et ses suites. "cle" rend, pour un accord, (cle, None) ou (None, raison)."""

    def __init__(self, nom, genre, cle, ecrire):
        self.nom, self.genre, self.cle, self.ecrire = nom, genre, cle, ecrire
        self.suites = [collections.Counter() for _ in range(LONGUEUR)]
        self.analyses = [collections.defaultdict(set) for _ in range(LONGUEUR)]
        self.passages = 0
        self.hors = collections.Counter()
        self.exemples = collections.defaultdict(collections.Counter)

    def _fermer(self, identifiant, passage):
        if not passage:
            return
        self.passages += 1
        for n in range(1, LONGUEUR + 1):
            for i in range(len(passage) - n + 1):
                suite = tuple(passage[i:i + n])
                self.suites[n - 1][suite] += 1
                self.analyses[n - 1][suite].add(identifiant)

    def ajouter(self, identifiant, evenements):
        """Compte une analyse. Un passage = des accords qui se suivent dans un meme ton, sans coupure.
        Deux accords identiques qui se suivent n'en font qu'un. D'un ton a l'autre, rien n'est compte."""
        passage, ton, brut = [], None, None
        for e in evenements:
            if e[0] == 'silence':
                continue
            if e[0] == 'coupure':
                self._fermer(identifiant, passage)
                passage, ton, brut = [], None, None
                continue
            _, ton_e, racine, sons, raison, symbole = e
            signature = (ton_e, racine, None if sons is None else tuple(sorted(sons.items())), raison, symbole if sons is None else None)
            if signature == brut:
                continue  # le meme accord, tenu
            brut = signature
            cle, pourquoi = self.cle(racine, sons, raison)
            if cle is None:
                self.hors[pourquoi] += 1
                self.exemples[pourquoi][symbole_nu(symbole)] += 1
                self._fermer(identifiant, passage)
                passage, ton = [], None
                continue
            if passage and ton_e == ton:
                if cle != passage[-1]:
                    passage.append(cle)
                continue
            self._fermer(identifiant, passage)
            passage, ton = [cle], ton_e
        self._fermer(identifiant, passage)

    def rendre(self):
        """Le comptage pret a ecrire : symboles tries, lignes [symboles..., occurrences, analyses] triees."""
        cles = sorted(k[0] for k in self.suites[0])
        rang = {k: i for i, k in enumerate(cles)}
        suites = []
        for n in range(LONGUEUR):
            lignes = [[rang[k] for k in suite] + [nombre, len(self.analyses[n][suite])]
                      for suite, nombre in self.suites[n].items()]
            suites.append(sorted(lignes))
        return {
            'nom': self.nom,
            'genre': self.genre,
            'symboles': [self.ecrire(k) for k in cles],
            'passages': self.passages,
            'hors': [[raison, nombre] for raison, nombre in sorted(self.hors.items())],
            'suites': suites,
        }


def symbole_nu(symbole):
    """Le symbole sans sa fondamentale, pour le bilan : "Vs4" -> "s4", "A:sus4(b7)/5" -> "sus4(b7)"."""
    if ':' in symbole:
        return symbole.split(':', 1)[1].split('/')[0]
    m = rock_corpus.RE_CHIFFRE.match(symbole.split('/')[0])
    return m.group(3) if m else symbole


def comptages(systeme, noms=('fondamentales', 'triades', 'accords')):
    def fondamentale(racine, sons, raison):
        return (racine, None) if racine is not None else (None, raison)

    def accord(maximum):
        def cle(racine, sons, raison):
            if racine is None or sons is None:
                return None, raison
            rang, pourquoi = systeme.qualite(sons, maximum)
            return ((racine, rang), None) if rang is not None else (None, pourquoi)
        return cle

    tous = {
        'fondamentales': lambda: Comptage('fondamentales', 'degres', fondamentale, systeme.ecrire_degre),
        'triades': lambda: Comptage('triades', 'accords', accord(systeme.sons[0]), lambda k: systeme.ecrire_accord(*k)),
        'accords': lambda: Comptage('accords', 'accords', accord(systeme.sons[-1]), lambda k: systeme.ecrire_accord(*k)),
    }
    return [tous[n]() for n in noms]


# --------------------------------------------------------------------------------------------
# Les corpus, lus dans leurs archives sans rien decompresser sur le disque.

def chemin_archive(cache, corpus, cle):
    archive = SOURCES['corpus'][corpus]['archives'][cle]
    nom = archive.get('fichier') or archive['url'].rsplit('/', 1)[1]
    return pathlib.Path(cache) / corpus / nom


def empreinte(chemin):
    return hashlib.sha256(chemin.read_bytes()).hexdigest()


def ouvrir(cache, corpus, cle):
    chemin = chemin_archive(cache, corpus, cle)
    attendu = SOURCES['corpus'][corpus]['archives'][cle]['sha256']
    if not chemin.is_file():
        raise SystemExit(f'{chemin} absent : lancer d\'abord "python tables.py recuperer {cache}"')
    if empreinte(chemin) != attendu:
        raise SystemExit(f'{chemin} : empreinte differente de celle de sources.json, fichier refuse')
    return chemin


def fichiers_zip(chemin):
    """(nom sans dossier, texte) des fichiers d'une archive zip, tries par nom."""
    with zipfile.ZipFile(chemin) as z:
        for info in sorted(z.infolist(), key=lambda i: i.filename):
            nom = info.filename.rsplit('/', 1)[-1]
            if info.is_dir() or '__MACOSX' in info.filename or nom.startswith('.') or not nom:
                continue
            yield info.filename, nom, z.read(info).decode('latin-1')


def analyses_rock(cache, corpus, cles, dossier=None):
    """(identifiant de l'analyse, morceau, texte) pour chaque analyse harmonique."""
    for cle in cles:
        for chemin, nom, texte in fichiers_zip(ouvrir(cache, corpus, cle)):
            if dossier is not None and f'/{dossier}/' not in '/' + chemin:
                continue
            identifiant = nom.rsplit('.', 1)[0]
            yield identifiant, re.sub(r'_(dt|tdc)$', '', identifiant), texte


def analyses_billboard(cache):
    """(identifiant, morceau, texte) pour chaque annotation ; le morceau est "titre | artiste" d'apres l'index."""
    index = {}
    with open(ouvrir(cache, 'billboard', 'index'), newline='', encoding='utf-8') as f:
        for ligne in csv.DictReader(f):
            index[int(ligne['id'])] = (ligne['title'].strip().lower(), ligne['artist'].strip().lower())
    with tarfile.open(ouvrir(cache, 'billboard', 'annotations'), 'r:gz') as t:
        membres = sorted((m for m in t.getmembers() if m.isfile() and m.name.endswith('/salami_chords.txt')),
                         key=lambda m: m.name)
        for m in membres:
            numero = int(m.name.split('/')[-2])
            titre = index.get(numero)
            if not titre or not titre[0]:
                raise SystemExit(f'annotation {numero} : absente de l\'index')
            yield f'{numero:04d}', ' | '.join(titre), t.extractfile(m).read().decode('utf-8')


def compter(systeme, analyses, lecteur, noms=('fondamentales', 'triades', 'accords')):
    liste = comptages(systeme, noms)
    identifiants, morceaux = set(), set()
    for identifiant, morceau, texte in analyses:
        if identifiant in identifiants:
            raise SystemExit(f'analyse en double : {identifiant}')
        identifiants.add(identifiant)
        morceaux.add(morceau)
        evenements = lecteur(texte)
        for c in liste:
            c.ajouter(identifiant, evenements)
    return liste, len(identifiants), len(morceaux)


# --------------------------------------------------------------------------------------------
# Ecriture : meme entree, meme fichier, a l'octet.

def texte_json(table):
    def j(v):
        return json.dumps(v, ensure_ascii=False)

    lignes = ['{', '  "format": 1,', '  "tables": [', '    {']
    for cle in ('id', 'titre', 'niveau'):
        lignes.append(f'      {j(cle)}: {j(table[cle])},')
    s = table['source']
    lignes.append(f'      "source": {{ "ref": {j(s["ref"])}, "url": {j(s["url"])}, "licence": {j(s["licence"])} }},')
    lignes.append(f'      "test": {j(table["test"])},')
    lignes.append(f'      "systeme": {j(table["systeme"])},')
    c = table['corpus']
    lignes.append('      "corpus": {')
    for cle in ('nom', 'version', 'recupere', 'analyses', 'morceaux', 'script'):
        lignes.append(f'        {j(cle)}: {j(c[cle])},')
    lignes.append('        "archives": [')
    lignes.append(',\n'.join(f'          {{ "url": {j(a["url"])}, "sha256": {j(a["sha256"])} }}' for a in c['archives']))
    lignes.append('        ]')
    lignes.append('      },')
    lignes.append('      "comptages": [')
    blocs = []
    for k in table['comptages']:
        b = ['        {']
        b.append(f'          "nom": {j(k["nom"])},')
        b.append(f'          "genre": {j(k["genre"])},')
        b.append(f'          "symboles": {j(k["symboles"])},')
        b.append(f'          "passages": {k["passages"]},')
        b.append(f'          "hors": {j(k["hors"])},')
        b.append('          "suites": [')
        parties = []
        for lignes_n in k['suites']:
            parties.append('            [\n' + ',\n'.join('              ' + j(l) for l in lignes_n) + '\n            ]')
        b.append(',\n'.join(parties))
        b.append('          ]')
        b.append('        }')
        blocs.append('\n'.join(b))
    lignes.append(',\n'.join(blocs))
    lignes += ['      ]', '    }', '  ]', '}']
    return '\n'.join(lignes) + '\n'


def table(identifiant, titre, corpus, cles, liste, analyses, morceaux):
    source = SOURCES['corpus'][corpus]
    return {
        'id': identifiant,
        'titre': titre,
        'niveau': 'P',
        'source': {'ref': source['reference'], 'url': source['page'], 'licence': source['licence']},
        'test': 'tables',
        'systeme': SYSTEME,
        'corpus': {
            'nom': source['nom'],
            'version': source['version'],
            'recupere': SOURCES['recupere'],
            'analyses': analyses,
            'morceaux': morceaux,
            'script': SCRIPT,
            'archives': [{'url': source['archives'][c]['url'], 'sha256': source['archives'][c]['sha256']} for c in cles],
        },
        'comptages': [c.rendre() for c in liste],
    }


def ecrire(chemin, contenu):
    chemin.parent.mkdir(parents=True, exist_ok=True)
    with open(chemin, 'w', encoding='utf-8', newline='\n') as f:
        f.write(contenu)
    print(f'  ecrit : {chemin.relative_to(COMPOST)} ({len(contenu.encode("utf-8")) // 1024} ko)')


def bilan(nom, liste, analyses, morceaux):
    print(f'{nom} : {analyses} analyses, {morceaux} morceaux')
    for c in liste:
        accords = sum(c.suites[0].values())
        hors = sum(c.hors.values())
        print(f'  {c.nom:14} {len(c.suites[0]):4} symboles, {accords:6} accords, {c.passages:5} passages, '
              f'{len(c.suites[1]):5} paires, {len(c.suites[2]):6} triplets, hors vocabulaire {hors} '
              f'({100 * hors / max(1, accords + hors):.1f} %)')
        for raison, nombre in sorted(c.hors.items()):
            exemples = ', '.join(f'{s or "(rien)"} x{n}' for s, n in c.exemples[raison].most_common())
            print(f'      {raison} : {nombre}  ({exemples})')


# --------------------------------------------------------------------------------------------
# Essais : des cas ecrits a la main, sans corpus. Lances par ctest quand Python est la.

def essais():
    echecs = []

    def egal(quoi, obtenu, attendu):
        if obtenu != attendu:
            echecs.append(f'{quoi} : obtenu {obtenu!r}, attendu {attendu!r}')

    def leve(quoi, fonction, erreur):
        try:
            fonction()
        except erreur:
            return
        echecs.append(f'{quoi} : aurait du etre refuse')

    majeur, mineur = {3: 0, 5: 0}, {3: -1, 5: 0}
    rc, bb = rock_corpus, billboard

    # Rock Corpus : ce qui suit le chiffre (page des auteurs, "Chord Symbols").
    for symbole, attendu in [
        ('I', (majeur, None)), ('i', (mineur, None)), ('bVII', (majeur, None)), ('I64', (majeur, None)), ('vi6', (mineur, None)),
        ('viio', ({3: -1, 5: -1}, None)), ('iio6', ({3: -1, 5: -1}, None)), ('Va', ({3: 0, 5: 1}, None)),
        ('V7', ({3: 0, 5: 0, 7: -1}, None)),      # l'exception : V7 est une septieme de dominante
        ('V65/IV', ({3: 0, 5: 0, 7: -1}, None)),  # et ses renversements, y compris en accord applique
        ('IV7', ({3: 0, 5: 0, 7: 0}, None)),      # majuscule + 7 : septieme majeure
        ('bV7', ({3: 0, 5: 0, 7: 0}, None)),      # bV n'est pas V
        ('ii7', ({3: -1, 5: 0, 7: -1}, None)), ('ii65', ({3: -1, 5: 0, 7: -1}, None)),
        ('Id7', ({3: 0, 5: 0, 7: -1}, None)), ('bVIId43', ({3: 0, 5: 0, 7: -1}, None)),
        ('iih7', ({3: -1, 5: -1, 7: -1}, None)), ('iih43', ({3: -1, 5: -1, 7: -1}, None)),
        ('viix7', ({3: -1, 5: -1, 7: -2}, None)), ('viix42/V', ({3: -1, 5: -1, 7: -2}, None)),
        ('Vs4', ({4: 0, 5: 0}, None)), ('iis4', ({4: 0, 5: 0}, None)),                              # la quarte remplace la tierce
        ('V7s4', ({4: 0, 5: 0, 7: -1}, None)), ('v7s4', ({4: 0, 5: 0, 7: -1}, None)), ('I7s4', ({4: 0, 5: 0, 7: 0}, None)),
        ('V11', ({7: -1, 9: 0, 11: 0}, None)),    # IV sur basse de V : ni tierce ni quinte de V
        ('ii11', (None, rc.NON_DOCUMENTE)), ('bV11', (None, rc.NON_DOCUMENTE)), ('Vs2', (None, rc.NON_DOCUMENTE)),
        ('IV9', (None, rc.NON_DOCUMENTE)), ('V+11', (None, rc.NON_DOCUMENTE)), ('Id9', (None, rc.NON_DOCUMENTE)),
        ('Id7#9', (None, rc.NON_DOCUMENTE)), ('bVIb5', (None, rc.NON_DOCUMENTE)), ('Va7', (None, rc.NON_DOCUMENTE)),
        ('Io', (None, rc.NON_DOCUMENTE)), ('ia', (None, rc.NON_DOCUMENTE)), ('id7', (None, rc.NON_DOCUMENTE)),
        ('Ih7', (None, rc.NON_DOCUMENTE)), ('Ix7', (None, rc.NON_DOCUMENTE)), ('Id', (None, rc.NON_DOCUMENTE)),
        ('X', (None, rc.ILLISIBLE)),
    ]:
        egal(f'Rock Corpus, sons de {symbole}', rc.tons(symbole), attendu)
    for symbole, attendu in [('I', 0), ('bII', 1), ('#IV', 6), ('bVII', 10), ('vii', 11), ('V/ii', 9), ('viix42/V', 6),
                             ('V7/vi', 4), ('IV/IV', 10), ('iv6', 5), ('Vs4', 7), ('X', None), ('V/x', None)]:
        egal(f'Rock Corpus, fondamentale de {symbole}', rc.classe(symbole), attendu)

    # Rock Corpus : regles imbriquees, repetitions, tons et leur portee, mesures, points, silences.
    analyse = """
        % un exemple
        A: I IV | V |         % deux mesures
        B: [D] $A I . . ii |
        C: R | I |*3 [3/4] IV | [0] | V [E] I |
        S: [C] $A*2 $B $A $C
    """
    do, re_, mi = 0, 2, 4
    F = rc.Fraction
    egal('Rock Corpus, analyse developpee', rc.accords(analyse), [
        (F(0), 'I', do), (F(1, 2), 'IV', do), (F(1), 'V', do),
        (F(2), 'I', do), (F(5, 2), 'IV', do), (F(3), 'V', do),
        (F(4), 'I', re_), (F(9, 2), 'IV', re_), (F(5), 'V', re_),                                 # B impose son ton a A
        (F(6), 'I', re_), (F(25, 4), 'I', re_), (F(13, 2), 'I', re_), (F(27, 4), 'ii', re_),
        (F(7), 'I', do), (F(15, 2), 'IV', do), (F(8), 'V', do),                                   # au retour, le ton de S
        (F(10), 'I', do), (F(11), 'I', do), (F(12), 'I', do),                                     # R ne donne rien ; |*3 = trois barres
        (F(13), 'IV', do), (F(14), 'IV', do), (F(15), 'V', do), (F(31, 2), 'I', mi),              # mesure vide ; ton en milieu de mesure
    ])
    egal('Rock Corpus, fusion des auteurs', [(float(d), s, r, t) for d, s, r, t in rc.fusionner(rc.accords('S: [G] I I6 | i IV | [A] IV | X |'))],
         [(0.0, 'I', 0, 7), (1.5, 'IV', 5, 7), (2.0, 'IV', 5, 9), (3.0, 'X', -1, 9)])
    leve('Rock Corpus, regle inconnue', lambda: rc.accords('S: [C] $A'), rc.Erreur)
    leve('Rock Corpus, regle qui s\'appelle', lambda: rc.accords('A: $S\nS: [C] $A'), rc.Erreur)
    leve('Rock Corpus, regle en double', lambda: rc.accords('A: I |\nA: V |\nS: [C] $A'), rc.Erreur)
    leve('Rock Corpus, mesure non fermee', lambda: rc.accords('S: [C] I | V'), rc.Erreur)
    leve('Rock Corpus, crochet incompris', lambda: rc.accords('S: [Am] I |'), rc.Erreur)

    # Billboard : syntaxe de Harte, raccourcis, degres ajoutes et retires, basse ignoree.
    for texte, attendu in [
        ('C:maj', (0, majeur, None)), ('A:min', (9, mineur, None)), ('C', (0, majeur, None)), ('C:(3,5)', (0, majeur, None)),
        ('F#:dim', (6, {3: -1, 5: -1}, None)), ('Gb:aug', (6, {3: 0, 5: 1}, None)), ('Cb:maj', (11, majeur, None)), ('B#:min', (0, mineur, None)),
        ('G:7', (7, {3: 0, 5: 0, 7: -1}, None)), ('C:maj7', (0, {3: 0, 5: 0, 7: 0}, None)), ('D:min7', (2, {3: -1, 5: 0, 7: -1}, None)),
        ('B:hdim7', (11, {3: -1, 5: -1, 7: -1}, None)), ('B:dim7', (11, {3: -1, 5: -1, 7: -2}, None)), ('A:minmaj7', (9, {3: -1, 5: 0, 7: 0}, None)),
        ('C:maj6', (0, {3: 0, 5: 0, 6: 0}, None)), ('C:min6', (0, {3: -1, 5: 0, 6: 0}, None)),
        ('C:9', (0, {3: 0, 5: 0, 7: -1, 9: 0}, None)), ('C:maj9', (0, {3: 0, 5: 0, 7: 0, 9: 0}, None)), ('C:min9', (0, {3: -1, 5: 0, 7: -1, 9: 0}, None)),
        ('C:11', (0, {3: 0, 5: 0, 7: -1, 9: 0, 11: 0}, None)), ('C:min11', (0, {3: -1, 5: 0, 7: -1, 9: 0, 11: 0}, None)),
        ('C:13', (0, {3: 0, 5: 0, 7: -1, 9: 0, 11: 0, 13: 0}, None)), ('C:maj13', (0, {3: 0, 5: 0, 7: 0, 9: 0, 11: 0, 13: 0}, None)),
        ('C:sus4', (0, {4: 0, 5: 0}, None)), ('C:sus2', (0, {2: 0, 5: 0}, None)), ('C:sus4(b7,9)', (0, {4: 0, 5: 0, 7: -1, 9: 0}, None)),
        ('C:1', (0, {}, None)), ('C:5', (0, {5: 0}, None)), ('E:1(b3,b7)/b7', (4, {3: -1, 7: -1}, None)),
        ('Ab:min7(11)/b3', (8, {3: -1, 5: 0, 7: -1, 11: 0}, None)), ('C:7(#9)', (0, {3: 0, 5: 0, 7: -1, 9: 1}, None)),
        ('C:aug(b7)', (0, {3: 0, 5: 1, 7: -1}, None)), ('C:maj/5', (0, majeur, None)), ('C:maj(*5)', (0, {3: 0}, None)),
        ('C:maj7(b7)', (0, None, bb.DEGRE_EN_DOUBLE)), ('C:maj7(#5)', (0, None, bb.DEGRE_EN_DOUBLE)), ('C:7(b9,#9)', (0, {3: 0, 5: 0, 7: -1, 9: -1}, None)),
        ('C:sus4(#4)', (0, None, bb.DEGRE_EN_DOUBLE)),
    ]:
        egal(f'Billboard, accord {texte}', bb.lire_accord(texte), attendu)
    leve('Billboard, raccourci inconnu', lambda: bb.lire_accord('C:majeur'), bb.Erreur)
    leve('Billboard, accord incompris', lambda: bb.lire_accord('H:maj'), bb.Erreur)
    leve('Billboard, degre incompris', lambda: bb.lire_accord('C:maj(neuf)'), bb.Erreur)

    # Billboard : une annotation entiere. Phrase repetee, silences, passage non annote, ton qui change, ton inconnu.
    annotation = '\n'.join([
        '# title: exemple', '# artist: personne', '# metre: 4/4', '# tonic: C', '',
        '0.0\tsilence',
        '1.0\tA, intro, | C:maj | F:maj . G:7 . |, (guitar)',
        '2.0\tB, verse, | A:min | (3/4) G:sus4 G:maj | x2, (voice',
        '3.0\t| N | C:maj | &pause | * | C:maj | ->',
        '# tonic: D',
        '4.0\t| D:maj | A:maj/3 |',
        '# tonic: ?',
        '5.0\t| D:maj | N |',
        '6.0\tend',
    ])
    acc = lambda ton, racine, sons, symbole, raison=None: ('accord', ton, racine, sons, raison, symbole)
    S, X = ('silence',), ('coupure',)
    sus4 = {4: 0, 5: 0}
    phrase = [acc(0, 9, mineur, 'A:min'), acc(0, 7, sus4, 'G:sus4'), acc(0, 7, majeur, 'G:maj')]
    egal('Billboard, annotation', bb.evenements(annotation), [
        acc(0, 0, majeur, 'C:maj'), acc(0, 5, majeur, 'F:maj'), acc(0, 7, {3: 0, 5: 0, 7: -1}, 'G:7'),
        *phrase, *phrase,
        S, acc(0, 0, majeur, 'C:maj'), S, X, acc(0, 0, majeur, 'C:maj'),
        acc(2, 0, majeur, 'D:maj'), acc(2, 7, majeur, 'A:maj/3'),
        X, S,
    ])
    leve('Billboard, une seule barre', lambda: bb.evenements('# tonic: C\n1.0\t| C:maj'), bb.Erreur)
    leve('Billboard, pas de tabulation', lambda: bb.evenements('# tonic: C\n1.0 | C:maj |'), bb.Erreur)
    leve('Billboard, jeton incompris', lambda: bb.evenements('# tonic: C\n1.0\t| C:maj | x2, | D:maj |'), bb.Erreur)

    # Reduction au vocabulaire du systeme.
    systeme = Systeme(SAVOIR / 'systemes' / f'{SYSTEME}.json', SYSTEME)

    def reduit(classe, sons, maximum):
        rang, raison = systeme.qualite(sons, maximum)
        return systeme.ecrire_accord(classe, rang) if rang is not None else raison

    trois, quatre = systeme.sons[0], systeme.sons[-1]
    for classe, sons, maximum, attendu in [
        (0, majeur, trois, 'I'), (0, majeur, quatre, 'I'), (9, mineur, quatre, 'vi'), (10, majeur, trois, 'bVII'), (6, {3: -1, 5: -1}, trois, '#iv°'),
        (7, {3: 0, 5: 0, 7: -1}, trois, 'V'), (7, {3: 0, 5: 0, 7: -1}, quatre, 'V7'), (0, {3: 0, 5: 0, 7: 0}, quatre, 'IM7'),
        (2, {3: -1, 5: 0, 7: -1}, quatre, 'ii7'), (0, {3: -1, 5: 0, 7: 0}, quatre, 'iM7'), (11, {3: -1, 5: -1, 7: -1}, quatre, 'viiø7'),
        (11, {3: -1, 5: -1, 7: -2}, quatre, 'vii°7'), (4, {3: 0, 5: 1}, quatre, 'III+'), (0, {3: 0, 5: 1, 7: -1}, quatre, 'I+7'),
        (0, {3: 0, 5: 0, 6: 0}, quatre, 'I'), (0, {3: 0, 5: 0, 7: -1, 9: 1, 13: 0}, quatre, 'I7'),   # sixte, neuvieme, treizieme ignorees
        (1, majeur, trois, 'bII'), (3, majeur, trois, 'bIII'), (8, majeur, trois, 'bVI'),
        # Accords sans tierce : quinte a vide, quarte ou seconde suspendue, septieme de dominante suspendue.
        (0, {5: 0}, trois, 'I5'), (10, {5: 0}, quatre, 'bVII5'), (0, sus4, trois, 'Isus4'), (0, sus4, quatre, 'Isus4'),
        (5, {2: 0, 5: 0}, quatre, 'IVsus2'), (7, {4: 0, 5: 0, 7: -1}, quatre, 'V7sus4'), (7, {4: 0, 5: 0, 7: -1}, trois, 'Vsus4'),
        (0, {4: 0, 5: 0, 9: 0, 13: 0}, quatre, 'Isus4'), (0, {5: 0, 7: -1}, trois, 'I5'),
        (0, {5: 0, 7: -1}, quatre, HORS_SYSTEME), (0, {4: 0, 5: 0, 7: 0}, quatre, HORS_SYSTEME), (0, {2: 0, 5: 0, 7: -1}, quatre, HORS_SYSTEME),
        (0, {3: 0, 4: 0, 5: 0}, trois, HORS_SYSTEME), (0, {2: 0, 4: 0, 5: 0}, trois, HORS_SYSTEME), (0, {4: 1, 5: 0}, trois, HORS_SYSTEME),
        (0, {}, trois, 'sans degre 5'), (0, {7: -1, 9: 0, 11: 0}, quatre, 'sans degre 5'), (0, {4: 0}, trois, 'sans degre 5'),
        (0, {3: 0}, trois, 'sans degre 5'), (0, {3: -1, 7: -1}, quatre, 'sans degre 5'),
        (0, {3: 0, 5: -1}, trois, HORS_SYSTEME), (0, {3: 0, 5: -1, 7: -1}, quatre, HORS_SYSTEME), (0, {3: 0, 5: 0, 7: -2}, quatre, HORS_SYSTEME),
    ]:
        egal(f'reduction de {sons} a {maximum} sons sur la classe {classe}', reduit(classe, sons, maximum), attendu)
    egal('fondamentales ecrites', [systeme.ecrire_degre(c) for c in range(systeme.periode)], ORTHOGRAPHE.split())

    # Comptage : deux analyses ecrites a la main.
    un = [acc(0, 0, majeur, 'I'), acc(0, 0, majeur, 'I6'), acc(0, 0, {3: 0, 5: 0, 7: 0}, 'I7'), acc(0, 5, majeur, 'IV'), S, acc(0, 5, majeur, 'IV'),
          acc(0, 7, sus4, 'Vs4'), acc(0, 7, sus4, 'Vs4'), acc(0, 7, majeur, 'V'), acc(0, 7, {}, 'G:1'), acc(0, 7, majeur, 'V'),
          X, acc(0, 0, majeur, 'I'),
          acc(2, 0, majeur, 'I'), acc(2, None, None, 'X', 'fondamentale illisible'), acc(2, 5, majeur, 'IV')]
    deux = [acc(0, 0, majeur, 'I'), acc(0, 5, majeur, 'IV'), acc(0, 7, majeur, 'V'), acc(0, 0, majeur, 'I'), acc(0, 5, majeur, 'IV')]
    liste = comptages(systeme)
    for c in liste:
        c.ajouter('un', un)
        c.ajouter('deux', deux)
    f, t, a = [c.rendre() for c in liste]
    egal('comptage, fondamentales', f, {
        'nom': 'fondamentales', 'genre': 'degres', 'symboles': ['1', '4', '5'], 'passages': 5, 'hors': [['fondamentale illisible', 1]],
        'suites': [[[0, 5, 2], [1, 4, 2], [2, 2, 2]],
                   [[0, 1, 3, 2], [1, 2, 2, 2], [2, 0, 1, 1]],
                   [[0, 1, 2, 2, 2], [1, 2, 0, 1, 1], [2, 0, 1, 1, 1]]],
    })
    # La basse seule entre deux V coupe le passage dans triades et accords ; dans fondamentales les quatre ne font qu'un.
    egal('comptage, triades', t, {
        'nom': 'triades', 'genre': 'accords', 'symboles': ['I', 'IV', 'V', 'Vsus4'], 'passages': 6,
        'hors': [['fondamentale illisible', 1], ['sans degre 5', 1]],
        'suites': [[[0, 5, 2], [1, 4, 2], [2, 3, 2], [3, 1, 1]],
                   [[0, 1, 3, 2], [1, 2, 1, 1], [1, 3, 1, 1], [2, 0, 1, 1], [3, 2, 1, 1]],
                   [[0, 1, 2, 1, 1], [0, 1, 3, 1, 1], [1, 2, 0, 1, 1], [1, 3, 2, 1, 1], [2, 0, 1, 1, 1]]],
    })
    egal('comptage, accords', a, {
        'nom': 'accords', 'genre': 'accords', 'symboles': ['I', 'IM7', 'IV', 'V', 'Vsus4'], 'passages': 6,
        'hors': [['fondamentale illisible', 1], ['sans degre 5', 1]],
        'suites': [[[0, 5, 2], [1, 1, 1], [2, 4, 2], [3, 3, 2], [4, 1, 1]],
                   [[0, 1, 1, 1], [0, 2, 2, 1], [1, 2, 1, 1], [2, 3, 1, 1], [2, 4, 1, 1], [3, 0, 1, 1], [4, 3, 1, 1]],
                   [[0, 1, 2, 1, 1], [0, 2, 3, 1, 1], [1, 2, 4, 1, 1], [2, 3, 0, 1, 1], [2, 4, 3, 1, 1], [3, 0, 2, 1, 1]]],
    })

    for e in echecs:
        print('ECHEC : ' + e)
    print('essais des lecteurs et du comptage : ' + ('tout passe' if not echecs else f'{len(echecs)} echec(s)'))
    import choco  # ses essais passent aussi par ctest ; importe ici, car choco.py importe tables.py
    import chordonomicon  # idem
    bons = choco.essais()
    return chordonomicon.essais() and bons and not echecs


# --------------------------------------------------------------------------------------------
# Commandes

def recuperer(cache):
    dernier = {}
    for corpus, source in SOURCES['corpus'].items():
        for cle, archive in source['archives'].items():
            chemin = chemin_archive(cache, corpus, cle)
            if chemin.is_file() and empreinte(chemin) == archive['sha256']:
                print(f'deja la : {chemin}')
                continue
            chemin.parent.mkdir(parents=True, exist_ok=True)
            hote = archive['url'].split('/')[2]
            for essai in range(3):
                # Le site du Rock Corpus refuse les demandes rapprochees (erreur 429) : on espace.
                attente = 12 * (essai + 1) - (time.monotonic() - dernier.get(hote, -1000))
                if attente > 0:
                    time.sleep(attente)
                dernier[hote] = time.monotonic()
                try:
                    requete = urllib.request.Request(archive['url'], headers={'User-Agent': 'compost-tables/1'})
                    with urllib.request.urlopen(requete, timeout=120) as reponse:
                        chemin.write_bytes(reponse.read())
                    break
                except urllib.error.HTTPError as e:
                    if e.code != 429 or essai == 2:
                        raise SystemExit(f'{archive["url"]} : erreur {e.code}')
            if empreinte(chemin) != archive['sha256']:
                chemin.unlink()
                raise SystemExit(f'{archive["url"]} : empreinte differente de celle de sources.json. Le corpus a change : '
                                 'relire sa page et sa licence avant de mettre sources.json a jour')
            print(f'recupere : {chemin}')


def controler(cache):
    """Le lecteur du Rock Corpus contre les listes d'accords publiees par les auteurs."""
    listes = {}
    for _, nom, texte in fichiers_zip(ouvrir(cache, 'rock-corpus', 'listes')):
        lignes = [l.split() for l in texte.splitlines()]
        listes[nom.rsplit('.', 1)[0]] = [(float(l[1]), l[2], int(l[3]), int(l[5])) for l in lignes if len(l) >= 7]
    pareils, ecarts = 0, []
    for identifiant, _, texte in analyses_rock(cache, 'rock-corpus', ['analyses'], 'rs200_harmony'):
        miens = [(float(d), s, r, t) for d, s, r, t in rock_corpus.fusionner(rock_corpus.accords(texte))]
        leurs = listes.get(identifiant)
        if leurs is not None and len(leurs) == len(miens) and all(
                abs(a[0] - b[0]) < 0.006 and a[1:] == b[1:] for a, b in zip(leurs, miens)):
            pareils += 1
        else:
            ecarts.append(identifiant)
    print(f'Rock Corpus : {pareils} analyses sur {pareils + len(ecarts)} donnent la liste d\'accords des auteurs '
          '(debut, symbole, fondamentale, ton)')
    for e in ecarts:
        print(f'  ecart : {e}')
    return not ecarts and pareils == len(listes)


def faire(cache):
    systeme = Systeme(SAVOIR / 'systemes' / f'{SYSTEME}.json', SYSTEME)

    liste, analyses, morceaux = compter(
        systeme, analyses_rock(cache, 'rock-corpus', ['analyses'], 'rs200_harmony'), rock_corpus.evenements)
    bilan('Rock Corpus', liste, analyses, morceaux)
    ecrire(SAVOIR / 'tables' / 'rock-corpus.json', texte_json(table(
        'table-rock-corpus',
        'Suites d\'accords du Rock Corpus : 200 morceaux pris dans la liste des 500 plus grandes chansons du magazine '
        'Rolling Stone (2004), analyses chacun par deux auteurs. Les deux analyses de chaque morceau sont comptees : '
        'diviser par deux pour comparer aux moyennes publiees',
        'rock-corpus', ['analyses'], liste, analyses, morceaux)))

    liste, analyses, morceaux = compter(systeme, analyses_billboard(cache), billboard.evenements)
    bilan('McGill Billboard', liste, analyses, morceaux)
    ecrire(SAVOIR / 'tables' / 'billboard.json', texte_json(table(
        'table-billboard',
        'Suites d\'accords de McGill Billboard : 890 annotations tirees au hasard des classements Billboard Hot 100 '
        '(1958-1991). Un morceau tire plusieurs fois est compte autant de fois, comme le recommandent les auteurs. '
        'Morceaux : couples titre et artiste tels qu\'ecrits dans l\'index (les auteurs annoncent 740 morceaux)',
        'billboard', ['annotations', 'index'], liste, analyses, morceaux)))

    # Fichier d'essai du moteur : les analyses d'origine de l'article de 2011. Le test compost_moteur
    # y retrouve les tableaux publies (fondamentales, transitions, triplets).
    liste, analyses, morceaux = compter(
        systeme, analyses_rock(cache, 'rock-corpus-2011', ['tdc', 'dt']), rock_corpus.evenements, ('fondamentales',))
    bilan('Rock Corpus, analyses de 2011', liste, analyses, morceaux)
    ecrire(ESSAIS / 'declercq-temperley-2011.json', texte_json(table(
        'table-declercq-temperley-2011',
        'Fondamentales des 99 morceaux de l\'article de 2011, analyses d\'origine des deux auteurs. Sert au test '
        'qui retrouve les tableaux publies ; ne fait pas partie de la base',
        'rock-corpus-2011', ['tdc', 'dt'], liste, analyses, morceaux)))
    # Les bases d'essai lisent le meme systeme que la vraie : copies a l'identique, que le test compare.
    systeme_ecrit = (SAVOIR / 'systemes' / f'{SYSTEME}.json').read_text(encoding='utf-8')
    for dossier in (ESSAIS, ESSAIS.parent / 'invalide-tables'):
        ecrire(dossier / 'systemes' / f'{SYSTEME}.json', systeme_ecrit)

def main():
    if sys.argv[1:] == ['essais']:
        return 0 if essais() else 1
    if len(sys.argv) != 3 or sys.argv[1] not in ('recuperer', 'controler', 'faire'):
        print(__doc__)
        return 2
    commande, cache = sys.argv[1], sys.argv[2]
    if commande == 'recuperer':
        recuperer(cache)
    elif commande == 'controler':
        return 0 if controler(cache) else 1
    else:
        faire(cache)
    return 0


if __name__ == '__main__':
    sys.exit(main())
