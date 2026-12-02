#!/usr/bin/env python3
"""Tables de comptage tirees de ChoCo (Chord Corpus, version 1.0.0). Hors compilation, bibliotheque standard seulement.

  python choco.py essais          verifie le lecteur, les styles et le dedoublonnage sur des cas ecrits a la main
  python choco.py faire <cache>   ecrit savoir/tables/choco-*.json (six tables, une par style) et affiche le bilan

L'archive est attendue en <cache>/choco/choco-v1.0.0.zip ("python tables.py recuperer <cache>" la telecharge) ;
elle est lue sans rien decompresser, et refusee si son empreinte differe de sources.json.

ChoCo reunit 18 sous-corpus. On ne garde que ceux qu'on peut reprendre sans doute et qui ne sont pas deja comptes :
  pris     ireal-pro (forum et playlists publiques), jazz-corpus, nottingham, when-in-rome (sans les analyses
           reprises d'ABC, BPS et TAVERN : RE_HORS_LICENCE), schubert-winterreise (partie "score" seulement) ;
  exclus   chordify, mozart-piano-sonatas, jaah : CC BY-NC-SA 4.0 (LICENSE.md de ChoCo) ;
           biab-internet-corpus : son README interdit de le redistribuer ;
           real-book : tire de fichiers Band-in-a-Box (.MGU), meme doute ;
           weimar : licence d'origine ODbL (partage a l'identique) ; wikifonia : statut des partitions douteux ;
           billboard, rock-corpus : deja comptes a part (tables.py) ;
           isophonics, uspop2002, rwc-pop, robbie-williams : pop et rock enregistres, hors des six styles vises.

Les fichiers lus : les JAMS convertis ("jams-converted", accords en Harte, namespace chord_harte) ; pour
schubert-winterreise, "choco/score/jams" (son dossier "jams-converted" a deux annotations chord_harte). Le ton
vient de key_mode ; s'il y en a plusieurs (Schubert : tons locaux et ton global), on prend celle qui a le plus
d'observations (les tons locaux). Comme dans tables.py, seule la tonique compte : le mode n'est pas garde.
"""
import collections
import json
import pathlib
import re
import sys
import unicodedata
import zipfile

ICI = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(ICI))  # tables.py et billboard.py sont a cote, meme si Python est lance en mode isole (-I)

import billboard  # noqa: E402
import tables  # noqa: E402

CORPUS = 'choco'
CLE = 'archive'
SCRIPT = 'outils/donnees/choco.py'

# Dossiers lus dans l'archive (chemin sans le dossier de tete), et le sous-corpus de chacun.
DOSSIERS = {
    'partitions/ireal-pro/choco/forum/jams-converted': 'ireal-pro',
    'partitions/ireal-pro/choco/playlists/jams-converted': 'ireal-pro',
    'partitions/jazz-corpus/choco/jams-converted': 'jazz-corpus',
    'partitions/nottingham/choco/jams-converted': 'nottingham',
    'partitions/when-in-rome/choco/jams-converted': 'when-in-rome',
    'partitions/schubert-winterreise/choco/score/jams': 'schubert-winterreise',
}

# Ce que chaque sous-corpus apporte a la reference d'une table.
SOUS_CORPUS = {
    'ireal-pro': ('iReal Pro', 'grilles du forum et des playlists publiques iReal Pro (https://www.irealpro.com/main-playlists)'),
    'jazz-corpus': ('Jazz Corpus', 'Granroth-Wilding et Steedman 2014, A robust parser-interpreter for jazz chord sequences, '
                    'Journal of New Music Research 43(4), 355-374 (Jazz Corpus)'),
    'nottingham': ('Nottingham', 'Nottingham Music Database (Eric Foxley), version abc revue par Seymour Shlien, '
                   'https://ifdo.ca/~seymour/nottingham/nottingham.html'),
    'when-in-rome': ('When in Rome', 'Micchi, Gotham et Giraud 2020, Not all roads lead to Rome, TISMIR 3(1), 42-54 '
                     '(When in Rome, Mark Gotham et al.)'),
    'schubert-winterreise': ('Schubert Winterreise', 'Weiss, Zalkow, Arifi-Muller, Muller, Koops, Volk et Grohganz 2021, '
                             'Schubert Winterreise Dataset, ACM Journal on Computing and Cultural Heritage 14(2), 1-18 '
                             '(partie partition)'),
}

# Les six tables, dans l'ordre d'ecriture.
STYLES = ['jazz', 'blues', 'latin', 'folk', 'soul-funk', 'classique']

# Style fixe des sous-corpus autres qu'iReal Pro.
STYLE_FIXE = {'jazz-corpus': 'jazz', 'nottingham': 'folk', 'when-in-rome': 'classique', 'schubert-winterreise': 'classique'}

# --------------------------------------------------------------------------------------------
# Le style d'une grille iReal Pro, d'apres son genre (champ sandbox.genre, ecrit par celui qui a tape la grille).
#
# Le genre est mis en minuscules, sans accents, chaque signe qui n'est ni lettre ni chiffre devient un espace
# ("R'n'B" -> "r n b", "Baiao" -> "baiao"). Puis, dans cet ordre, le premier qui repond donne le style :
#   1. EXCEPTIONS : genres entiers decides a la main (voir plus bas pourquoi) ;
#   2. latin      : un mot latin ou bresilien. Avant jazz ("latin jazz", "jazz bossa" -> latin) et avant soul-funk
#                   ("samba funk" -> latin) : le mot du rythme est le plus precis ;
#   3. soul-funk  : funk, soul, r'n'b, disco, gospel, motown. Avant jazz ("soul jazz", "funk jazz") et avant blues
#                   ("rhythm and blues") ;
#   4. blues      : blues, boogie. Avant folk ("country blues" -> blues) ;
#   5. folk       : bluegrass, country, fiddle, folk, celtic, old-time, western... ("pop - bluegrass" -> folk) ;
#   6. jazz       : jazz, swing, bop, dixieland, gypsy, fusion, ragtime... ;
#   7. JAZZ_SEULS : quelques genres entiers sans mot de style, qui sont dans iReal Pro des styles de jazz et
#                   dont les grilles sont, a l'examen, des standards ("ballad" : Rodgers, Van Heusen, Arlen,
#                   Ellington ; "waltz" : Shorter, Evans ; "even 8ths" : Metheny, Hancock, Jarrett) ;
#   8. sinon None : pop, rock, ballades d'autres styles ("pop ballad", "slow ballad"), reggae, chanson, worship,
#                   tempo seul ("medium", "moderately"), consignes ("zz choose a style")... ne vont dans aucune table.
# "pop" et "rock" ne sont pas des mots de style : "pop rock" -> None (les tables pop rock existent deja), mais
# "pop - bluegrass", "funk rock", "blues rock", "latin pop" vont au style que nomme l'autre mot.

MOTS = [
    ('latin', ['latin', 'latino', 'bossa', 'samba', 'choro', 'bolero', 'salsa', 'mambo', 'cha cha', 'rumba', 'rhumba',
               'tango', 'milonga', 'son', 'montuno', 'guaracha', 'pachanga', 'cumbia', 'merengue', 'bachata', 'afro',
               'afoxe', 'baiao', 'frevo', 'maxixe', 'mpb', 'brazil', 'brazilian', 'brasil', 'cuba', 'cuban', 'cubano',
               'zamba', 'chacarera', 'bailecito', 'vals', 'valsa', 'guajira', 'danzon', 'habanera', 'joropo', 'songo',
               'xote', 'forro']),
    ('soul-funk', ['funk', 'funky', 'soul', 'r n b', 'rnb', 'r and b', 'rhythm and blues', 'disco', 'gospel', 'gospell',
                   'motown']),
    ('blues', ['blues', 'boogie']),
    ('folk', ['bluegrass', 'new grass', 'newgrass', 'country', 'fiddle', 'folk', 'celtic', 'irish', 'old time',
              'clawhammer', 'reel', 'jig', 'hornpipe', 'western', 'cowboy']),
    ('jazz', ['jazz', 'swing', 'bop', 'bebop', 'be bop', 'dixie', 'dixieland', 'gypsy', 'gipsy', 'manouche', 'fusion',
              'ragtime', 'stride']),
]

# Genres entiers. "gospel ballad" et "ballad even" : a l'examen, surtout des chants d'eglise hispanophones
# (Miel San Marcos, Marcos Witt, Hillsong), comme "worship" et "balada" : pas du gospel au sens soul.
EXCEPTIONS = {'gospel ballad': None, 'ballad even': None}
JAZZ_SEULS = {'ballad', 'ballad double time feel', 'waltz', 'medium waltz', 'slow waltz', 'even 8ths', 'even 8th s',
              'even 8 s', 'even 8s', 'even eighths'}

# Grilles d'exercice (gammes, ii-V dans les douze tons) : ce ne sont pas des morceaux, on les ecarte.
# When in Rome reprend des analyses d'autres projets, sous leur licence d'origine (champ "annotator" de chaque JAMS) :
# ABC (Neuwirth et al., DCMLab) est en CC BY-NC-SA ; BPS (Chen et Su) et TAVERN (Devaney et al.) n'ont pas de
# licence de redistribution relue. On les ecarte par prudence, comme les sonates de Mozart.
RE_HORS_LICENCE = re.compile(r'Neuwirth|BPS dataset|TAVERN')


def annotateur(texte):
    """Le nom de l'annotateur de l'annotation chord_harte d'un JAMS, '' s'il manque ou si le fichier est illisible."""
    try:
        for a in json.loads(texte).get('annotations', []):
            if a.get('namespace') == 'chord_harte':
                return str(((a.get('annotation_metadata') or {}).get('annotator') or {}).get('name') or '')
    except (ValueError, AttributeError, TypeError):
        pass
    return ''


RE_EXERCICE = re.compile(r'\b(exercises?|practice|patterns for jazz|scales?|method|chord scale theory)\b')


def normaliser(genre):
    texte = unicodedata.normalize('NFKD', str(genre or '')).lower()
    texte = ''.join(c for c in texte if not unicodedata.combining(c))
    return ' '.join(re.sub(r'[^a-z0-9]+', ' ', texte).split())


def style_ireal(genre):
    """Le style (une cle de STYLES) d'une grille iReal Pro d'apres son genre, ou None. Regle en tete de section."""
    g = normaliser(genre)
    if g in EXCEPTIONS:
        return EXCEPTIONS[g]
    entoure = f' {g} '
    for style, mots in MOTS:
        if any(f' {m} ' in entoure for m in mots):
            return style
    return 'jazz' if g in JAZZ_SEULS else None


# --------------------------------------------------------------------------------------------
# Lecture d'un JAMS de ChoCo.

class Illisible(ValueError):
    pass


ACCORD_ILLISIBLE = 'accord illisible'

# Au-dela, la grille est sautee : ses repetitions ont ete mal developpees a la conversion. Une grille a en
# mediane 51 accords, 814 au 99,9e centile ; au-dessus de 1000 il y a 22 fichiers, dont une grille iReal Pro de
# 82 496 accords sur 46 035 mesures ("Angel Anita", Medium Swing) qui faisait a elle seule 12 % de la table jazz,
# des airs de Nottingham de 2000 mesures et une grille d'exercice de 604 332 accords.
MAXIMUM_ACCORDS = 1000
TROP_LONG = f'plus de {MAXIMUM_ACCORDS} accords'


def tonique(valeur):
    """"Bb:major", "C:majoror", "A:min" -> classe de la tonique ; tout autre texte ("n:major") -> None."""
    m = re.fullmatch(r'([A-G])([b#]*)(?::.*)?', valeur) if isinstance(valeur, str) else None
    return billboard.classe_note(*m.groups()) if m else None


def nombre(x):
    if isinstance(x, bool) or not isinstance(x, (int, float)):
        raise Illisible('temps qui n\'est pas un nombre')
    return x


def lire_jams(texte):
    """(titre, artiste, genre, evenements) d'un fichier JAMS. Evenements comme dans tables.py :
      ('accord', ton, fondamentale relative, sons, raison, symbole)   sons None et raison "accord illisible"
                                                                      si billboard.lire_accord le refuse
      ('silence',)   N
      ('coupure',)   X, ou ton illisible
    Les accords sont pris dans l'ordre du fichier. Le ton d'un accord : l'observation key_mode qui commence au
    plus tard a son temps (la derniere a commencer) ; avant la premiere, la premiere. Une basse ecrite en nom de
    note ("/F#") est retiree avant la lecture ; une basse en degre ("/b3") est laissee a lire_accord, qui l'ignore.
    Fichier illisible, sans exactement une annotation chord_harte, sans key_mode ou de plus de MAXIMUM_ACCORDS
    accords : Illisible."""
    try:
        j = json.loads(texte)
        annotations = j['annotations']
        accords = [a for a in annotations if a.get('namespace') == 'chord_harte']
        tons = [a for a in annotations if a.get('namespace') == 'key_mode']
    except (ValueError, KeyError, TypeError, AttributeError):
        raise Illisible('JSON illisible')
    if len(accords) != 1:
        raise Illisible(f'{len(accords)} annotations chord_harte')
    if not tons or not any(t.get('data') for t in tons):
        raise Illisible('sans key_mode')
    # Plusieurs key_mode : celle qui a le plus d'observations (tons locaux) ; a egalite, la premiere.
    ton_choisi = max(tons, key=lambda a: len(a.get('data') or []))
    try:
        reperes = [(nombre(o['time']), tonique(o['value'])) for o in ton_choisi['data']]
        observations = [(nombre(o['time']), o['value']) for o in accords[0]['data']]
        meta = j.get('file_metadata') or {}
        bac = j.get('sandbox') or {}
        titre, artiste, genre = str(meta.get('title') or ''), str(meta.get('artist') or ''), bac.get('genre')
    except (KeyError, TypeError, AttributeError):
        raise Illisible('observation incomplete')
    if len(observations) > MAXIMUM_ACCORDS:
        raise Illisible(TROP_LONG)
    premier = min(range(len(reperes)), key=lambda i: (reperes[i][0], i))

    def ton_a(temps):
        avant = [i for i, (t, _) in enumerate(reperes) if t <= temps]
        if not avant:
            return reperes[premier][1]
        return reperes[max(avant, key=lambda i: (reperes[i][0], i))][1]

    evenements = []
    for temps, valeur in observations:
        if valeur == 'N':
            evenements.append(('silence',))
            continue
        ton = ton_a(temps)
        if valeur == 'X' or ton is None or not isinstance(valeur, str):
            evenements.append(('coupure',))
            continue
        try:
            racine, sons, raison = billboard.lire_accord(re.sub(r'/[A-G][b#]*$', '', valeur))
        except billboard.Erreur:
            evenements.append(('accord', ton, None, None, ACCORD_ILLISIBLE, valeur))
            continue
        evenements.append(('accord', ton, (racine - ton) % 12, sons, raison, valeur))
    return titre, artiste, genre, evenements


# --------------------------------------------------------------------------------------------
# Repartition des fichiers entre les styles.

class Releve:
    """Ce que la repartition a lu, saute ou ecarte, pour le bilan."""

    def __init__(self):
        self.lus = collections.Counter()               # sous-corpus -> fichiers lus
        self.illisibles = collections.Counter()        # (sous-corpus, raison) -> fichiers
        self.doublons = 0                              # grilles iReal Pro deja vues (meme titre, meme artiste)
        self.exercices = 0
        self.hors_licence = collections.Counter()      # annotateur -> analyses When in Rome ecartees (RE_HORS_LICENCE)
        self.genres = collections.defaultdict(collections.Counter)  # style ou None -> genre normalise -> grilles
        self.pris = collections.defaultdict(collections.Counter)    # style -> sous-corpus -> fichiers


def cle_morceau(titre, artiste):
    return (' '.join(titre.lower().split()), ' '.join(artiste.lower().split()))


def repartir(membres, releve):
    """(style, identifiant, morceau, evenements) pour chaque fichier garde. "membres" : (chemin dans l'archive
    sans le dossier de tete, texte), tries par chemin. iReal Pro : forum et playlists se recoupent ; une grille
    dont le couple (titre, artiste), en minuscules et espaces reduits, a deja ete vu est sautee : on garde la
    premiere dans l'ordre des chemins (donc le forum avant les playlists)."""
    vus = set()
    for chemin, texte in membres:
        dossier, _, nom = chemin.rpartition('/')
        sous = DOSSIERS.get(dossier)
        if sous is None or not nom.endswith('.jams'):
            continue
        identifiant = nom[:-len('.jams')]
        releve.lus[sous] += 1
        if sous == 'when-in-rome':
            qui = annotateur(texte)
            if RE_HORS_LICENCE.search(qui):
                releve.hors_licence[qui] += 1
                continue
        try:
            titre, artiste, genre, evenements = lire_jams(texte)
        except Illisible as e:
            releve.illisibles[(sous, str(e))] += 1
            continue
        if sous == 'ireal-pro':
            morceau = cle_morceau(titre, artiste)
            if morceau in vus:
                releve.doublons += 1
                continue
            vus.add(morceau)
            if RE_EXERCICE.search(artiste.lower()):
                releve.exercices += 1
                continue
            style = style_ireal(genre)
            releve.genres[style][normaliser(genre)] += 1
            morceau = ' | '.join(morceau)
        else:
            style, morceau = STYLE_FIXE[sous], identifiant
        if style is None:
            continue
        releve.pris[style][sous] += 1
        yield style, identifiant, morceau, evenements


def membres_zip(chemin):
    """(chemin sans le dossier de tete, texte) des fichiers JAMS lus, tries par nom de membre."""
    with zipfile.ZipFile(chemin) as z:
        for info in sorted(z.infolist(), key=lambda i: i.filename):
            if info.is_dir():
                continue
            relatif = info.filename.split('/', 1)[1] if '/' in info.filename else info.filename
            if relatif.rpartition('/')[0] in DOSSIERS and relatif.endswith('.jams'):
                yield relatif, z.read(info).decode('utf-8')


# --------------------------------------------------------------------------------------------
# Les tables.

def titre_table(style, pris, analyses):
    ir, jc = pris.get('ireal-pro', 0), pris.get('jazz-corpus', 0)
    amateurs = (f'{ir} grilles iReal Pro (forum et playlists publiques : grilles tapees par des amateurs, style tire '
                'du genre donne par la grille, doublons titre et artiste comptes une fois, exercices ecartes)')
    if style == 'jazz':
        return (f'Suites d\'accords de jazz tirees de ChoCo : {amateurs} et {jc} grilles du Jazz Corpus de '
                'Granroth-Wilding. Un standard present dans les deux sources est compte deux fois')
    if style == 'blues':
        return f'Suites d\'accords de blues tirees de ChoCo : {amateurs}'
    if style == 'latin':
        return (f'Suites d\'accords latines et bresiliennes (bossa, samba, choro, bolero, salsa, tango...) tirees de '
                f'ChoCo : {amateurs}')
    if style == 'folk':
        return (f'Suites d\'accords folk tirees de ChoCo : {pris.get("nottingham", 0)} airs traditionnels anglais du '
                f'Nottingham Music Database (gigues, reels, valses, accords d\'accompagnement) et {amateurs} '
                '(bluegrass, country, fiddle tunes, celtique)')
    if style == 'soul-funk':
        return f'Suites d\'accords soul, funk, r\'n\'b, disco et gospel tirees de ChoCo : {amateurs}'
    return (f'Suites d\'accords de musique savante tirees de ChoCo : {pris.get("when-in-rome", 0)} analyses en chiffres '
            f'romains de When in Rome (de Monteverdi au debut du XXe siecle : chorals de Bach, preludes, sonates et quatuors de Beethoven et Haydn, variations, lieder) et '
            f'{pris.get("schubert-winterreise", 0)} lieder du Voyage d\'hiver de Schubert (analyse de la partition), '
            'convertis en accords par ChoCo. Tons locaux : rien n\'est compte d\'une modulation a l\'autre')


def table_choco(style, liste, analyses, morceaux, pris):
    source = tables.SOURCES['corpus'][CORPUS]
    sous = [s for s in SOUS_CORPUS if pris.get(s)]
    return {
        'id': f'table-choco-{style}',
        'titre': titre_table(style, pris, analyses),
        'niveau': 'P',
        'source': {'ref': source['reference'] + ' ; sous-corpus : ' + ' ; '.join(SOUS_CORPUS[s][1] for s in sous),
                   'url': source['page'], 'licence': source['licence']},
        'test': 'tables',
        'systeme': tables.SYSTEME,
        'corpus': {
            'nom': 'ChoCo, ' + ' et '.join(SOUS_CORPUS[s][0] for s in sous),
            'version': source['version'],
            'recupere': source['recupere'],
            'analyses': analyses,
            'morceaux': morceaux,
            'script': SCRIPT,
            'archives': [{'url': a['url'], 'sha256': a['sha256']} for a in source['archives'].values()],
        },
        'comptages': [c.rendre() for c in liste],
    }


def faire(cache):
    systeme = tables.Systeme(tables.SAVOIR / 'systemes' / f'{tables.SYSTEME}.json', tables.SYSTEME)
    archive = tables.ouvrir(cache, CORPUS, CLE)
    releve = Releve()
    comptes = {s: tables.comptages(systeme) for s in STYLES}
    identifiants = {s: set() for s in STYLES}
    morceaux = {s: set() for s in STYLES}
    for style, identifiant, morceau, evenements in repartir(membres_zip(archive), releve):
        if identifiant in identifiants[style]:
            raise SystemExit(f'analyse en double : {identifiant}')
        identifiants[style].add(identifiant)
        morceaux[style].add(morceau)
        for c in comptes[style]:
            c.ajouter(identifiant, evenements)

    print('ChoCo 1.0.0, sous-corpus lus : ' + ', '.join(f'{s} {n}' for s, n in sorted(releve.lus.items())))
    print('  pris : ireal-pro, jazz-corpus, nottingham, when-in-rome, schubert-winterreise (score) ; exclus : chordify, '
          'mozart-piano-sonatas, jaah (NC-SA), biab-internet-corpus, real-book (Band-in-a-Box), weimar (ODbL), '
          'wikifonia, billboard et rock-corpus (deja comptes), isophonics, uspop2002, rwc-pop, robbie-williams (pop rock)')
    print(f'  fichiers sautes : {sum(releve.illisibles.values())}'
          + ''.join(f' ; {s} {r} x{n}' for (s, r), n in sorted(releve.illisibles.items())))
    print(f'  When in Rome : {sum(releve.hors_licence.values())} analyses ecartees (licence d\'origine NC ou non relue) : '
          + ', '.join(f'{q} x{n}' for q, n in sorted(releve.hors_licence.items())))
    print(f'  iReal Pro : {releve.doublons} doublons (titre et artiste deja vus), {releve.exercices} grilles d\'exercice')
    for style in STYLES:
        liste, a, m = comptes[style], len(identifiants[style]), len(morceaux[style])
        tables.bilan(f'table-choco-{style} (' + ', '.join(f'{s} {n}' for s, n in sorted(releve.pris[style].items())) + ')',
                     liste, a, m)
        tables.ecrire(tables.SAVOIR / 'tables' / f'choco-{style}.json',
                      tables.texte_json(table_choco(style, liste, a, m, releve.pris[style])))
    for style in STYLES:
        if releve.genres.get(style):
            print(f'  genres iReal Pro -> {style} : '
                  + ', '.join(f'{g or "(vide)"} {n}' for g, n in releve.genres[style].most_common()))
    restes = releve.genres.get(None, collections.Counter())
    rares = [(g, n) for g, n in restes.items() if n < 3]
    print(f'  genres iReal Pro non classes : {len(restes)} genres, {sum(restes.values())} grilles. Au moins 3 grilles : '
          + ', '.join(f'{g or "(vide)"} {n}' for g, n in restes.most_common() if n >= 3)
          + f' ; et {len(rares)} genres a une ou deux grilles ({sum(n for _, n in rares)} grilles)')


# --------------------------------------------------------------------------------------------
# Essais : des cas ecrits a la main, sans corpus.

def jams(accords, tons, titre='t', artiste='a', genre=None, autres=()):
    """Un JAMS minimal en texte. accords : [(temps, valeur)] ; tons : une liste [(temps, valeur)] par key_mode."""
    def observations(liste):
        return [{'time': t, 'duration': 1.0, 'value': v, 'confidence': 1.0} for t, v in liste]
    annotations = [{'namespace': 'chord_harte', 'data': observations(accords)}]
    annotations += [{'namespace': 'key_mode', 'data': observations(t)} for t in tons]
    annotations += list(autres)
    return json.dumps({'annotations': annotations, 'file_metadata': {'title': titre, 'artist': artiste},
                       'sandbox': {'genre': genre}})


def essais():
    echecs = []

    def egal(quoi, obtenu, attendu):
        if obtenu != attendu:
            echecs.append(f'{quoi} : obtenu {obtenu!r}, attendu {attendu!r}')

    majeur, mineur = {3: 0, 5: 0}, {3: -1, 5: 0}
    sept = {3: 0, 5: 0, 7: -1}
    acc = lambda ton, racine, sons, symbole, raison=None: ('accord', ton, racine, sons, raison, symbole)
    S, X = ('silence',), ('coupure',)

    # Un JAMS : premier accord avant le premier ton, basse en nom de note, N, X, modulation, accord illisible,
    # ton dans le desordre et observation de ton commencee plus tot qui se prolonge (seul le debut compte).
    texte = jams(
        [(0.5, 'C:maj'), (1.1, 'F:maj/A'), (1.3, 'N'), (2.1, 'G:7'), (3.1, 'G:min'), (3.3, 'X'), (4.1, 'D:7/F#'),
         (4.3, 'C:9(#1b13)/b1'), (5.1, 'A:min/b3'), (6.1, 'C:maj')],
        [[(3.1, 'G:minor'), (1.0, 'C:majoror'), (6.0, 'n:major')]], titre='Un  Titre', artiste='Quelqu\'un', genre='Bossa Nova')
    egal('JAMS, lecture', lire_jams(texte), ('Un  Titre', 'Quelqu\'un', 'Bossa Nova', [
        acc(0, 0, majeur, 'C:maj'), acc(0, 5, majeur, 'F:maj/A'), S, acc(0, 7, sept, 'G:7'),
        acc(7, 0, mineur, 'G:min'), X, acc(7, 7, sept, 'D:7/F#'),
        acc(7, None, None, 'C:9(#1b13)/b1', ACCORD_ILLISIBLE), acc(7, 2, mineur, 'A:min/b3'),
        X,                                              # ton "n:major" : illisible
    ]))
    # Deux key_mode (Schubert : tons locaux, puis ton global) : celle qui a le plus d'observations.
    texte = jams([(1.1, 'A:min'), (2.1, 'C:maj'), (3.1, 'E:min')],
                 [[(0.0, 'A:min')], [(1.0, 'A:min'), (2.0, 'C:maj'), (3.0, 'E:min')]])
    egal('JAMS, tons locaux', [e[1] for e in lire_jams(texte)[3]], [9, 0, 4])
    egal('JAMS, ton "Eb:maj"', tonique('Eb:maj'), 3)
    egal('JAMS, ton "F#"', tonique('F#'), 6)
    for quoi, mauvais, raison in [
        ('JSON casse', '{"annotations": [', 'JSON illisible'),
        ('pas de chord_harte', jams([], [[(0, 'C:major')]]).replace('chord_harte', 'chord'), '0 annotations chord_harte'),
        ('deux chord_harte', jams([(0, 'C:maj')], [[(0, 'C:major')]], autres=[{'namespace': 'chord_harte', 'data': []}]),
         '2 annotations chord_harte'),
        ('pas de key_mode', jams([(0, 'C:maj')], []), 'sans key_mode'),
        ('temps en texte', jams([('1', 'C:maj')], [[(0, 'C:major')]]), 'temps qui n\'est pas un nombre'),
        ('trop long', jams([(t, 'C:maj') for t in range(MAXIMUM_ACCORDS + 1)], [[(0, 'C:major')]]), TROP_LONG),
    ]:
        try:
            lire_jams(mauvais)
            echecs.append(f'JAMS, {quoi} : aurait du etre refuse')
        except Illisible as e:
            egal(f'JAMS, {quoi}', str(e), raison)

    # Styles iReal Pro.
    for genre, attendu in [
        ('Medium Swing', 'jazz'), ('Ballad', 'jazz'), ('Ballad Double-Time Feel', 'jazz'), ('Waltz', 'jazz'), ('Even 8ths', 'jazz'), ("Even 8th's", 'jazz'),
        ('Up Tempo Swing', 'jazz'), ('Gypsy Jazz', 'jazz'), ('Fusion', 'jazz'), ('Jazz - Swing Two-Four', 'jazz'),
        ('Bossa Nova', 'latin'), ('Latin Jazz', 'latin'), ('Latin-Swing', 'latin'), ('Samba Funk', 'latin'),
        ('Bai\u00e3o', 'latin'), ('Son', 'latin'), ('Cha Cha Cha', 'latin'), ('Afro', 'latin'),
        ('Funk', 'soul-funk'), ("R'n'B", 'soul-funk'), ('RnB', 'soul-funk'), ('Soul Jazz', 'soul-funk'),
        ('Funk Rock', 'soul-funk'), ('Disco', 'soul-funk'), ('Traditional Gospel', 'soul-funk'), ('Gospel Ballad', None),
        ('Blues', 'blues'), ('Medium Blues', 'blues'), ('Country Blues', 'blues'), ('Blues Rock', 'blues'),
        ('Pop - Bluegrass', 'folk'), ('Bluegrass', 'folk'), ('Fiddle Tune', 'folk'), ('Old-Time', 'folk'),
        ('Celtic', 'folk'), ('Western Swing', 'folk'), ('Folk Rock', 'folk'), ('Country Waltz', 'folk'),
        ('Pop', None), ('Rock', None), ('Pop Rock', None), ('Pop Ballad', None), ('Rock Ballad', None),
        ('Slow Ballad', None), ('Ballad Even', None), ('Balada', None), ('Rock Waltz', None), ('Shuffle', None),
        ('Reggae', None), ('Worship', None), ('Medium', None), ('Zz Choose A Style', None), ('', None), (None, None),
        ('Sonata', None), ('Personne', None),
    ]:
        egal(f'style de "{genre}"', style_ireal(genre), attendu)

    # Repartition : dedoublonnage iReal Pro (forum avant playlists), exercice, fichier illisible, styles fixes,
    # dossier qui n'est pas lu.
    un = jams([(1.1, 'C:maj'), (2.1, 'G:7')], [[(1.0, 'C:major')]], titre='Autumn Leaves', artiste='Kosma Joseph', genre='Medium Swing')
    meme = jams([(1.1, 'D:maj')], [[(1.0, 'D:major')]], titre=' autumn  leaves', artiste='KOSMA JOSEPH ', genre='Bossa Nova')
    exercice = jams([(1.1, 'C:maj')], [[(1.0, 'C:major')]], titre='ii V I', artiste='Exercise', genre='Medium Swing')
    pop = jams([(1.1, 'C:maj')], [[(1.0, 'C:major')]], titre='Chanson', artiste='X', genre='Pop')
    classique = jams([(1.1, 'C:maj')], [[(1.0, 'C:major')]])
    releve = Releve()
    sortie = list(repartir([
        ('partitions/ireal-pro/choco/forum/jams-converted/ireal-pro-forum_1.jams', un),
        ('partitions/ireal-pro/choco/forum/jams-converted/ireal-pro-forum_2.jams', exercice),
        ('partitions/ireal-pro/choco/forum/jams-converted/ireal-pro-forum_3.jams', pop),
        ('partitions/ireal-pro/choco/forum/jams-converted/ireal-pro-forum_4.jams', '{'),
        ('partitions/ireal-pro/choco/forum/jams/ireal-pro-forum_1.jams', un),
        ('partitions/ireal-pro/choco/playlists/jams-converted/ireal-pro_1.jams', meme),
        ('partitions/schubert-winterreise/choco/audio/jams/schubert-winterreise-audio_1.jams', classique),
        ('partitions/schubert-winterreise/choco/score/jams/schubert-winterreise-score_1.jams', classique),
        ('partitions/weimar/choco/jams-converted/weimar_1.jams', classique),
    ], releve))
    egal('repartition, fichiers gardes', [(s, i, m) for s, i, m, _ in sortie], [
        ('jazz', 'ireal-pro-forum_1', 'autumn leaves | kosma joseph'),
        ('classique', 'schubert-winterreise-score_1', 'schubert-winterreise-score_1')])
    egal('repartition, releve', (dict(releve.lus), dict(releve.illisibles), releve.doublons, releve.exercices,
                                 {k: dict(v) for k, v in releve.genres.items()}),
         ({'ireal-pro': 5, 'schubert-winterreise': 1}, {('ireal-pro', 'JSON illisible'): 1}, 1, 1,
          {'jazz': {'medium swing': 1}, None: {'pop': 1}}))

    # When in Rome : les analyses reprises d'ABC, BPS ou TAVERN (licence d'origine) sont ecartees, les autres gardees.
    def rome(qui):
        return jams([(1.1, 'C:maj')], [[(1.0, 'C:major')]], autres=()).replace(
            '"namespace": "chord_harte"', '"annotation_metadata": {"annotator": {"name": ' + json.dumps(qui) + '}}, "namespace": "chord_harte"')
    egal('annotateur lu', annotateur(rome('Neuwirth et al.')), 'Neuwirth et al.')
    releve = Releve()
    sortie = list(repartir([
        ('partitions/when-in-rome/choco/jams-converted/when-in-rome_1.jams', rome('Neuwirth et al.')),
        ('partitions/when-in-rome/choco/jams-converted/when-in-rome_2.jams', rome('Tsung-Ping Chen, Li Su, BPS dataset (ISMIR 2018)')),
        ('partitions/when-in-rome/choco/jams-converted/when-in-rome_3.jams', rome('Devaney et al. 2015 "TAVERN" project')),
        ('partitions/when-in-rome/choco/jams-converted/when-in-rome_4.jams', rome('Mark Gotham')),
    ], releve))
    egal('When in Rome, licences', ([i for _, i, _, _ in sortie], sum(releve.hors_licence.values())), (['when-in-rome_4'], 3))

    # Le comptage d'un JAMS : la modulation coupe, l'accord illisible coupe et va dans "hors" de chaque vocabulaire.
    systeme = tables.Systeme(tables.SAVOIR / 'systemes' / f'{tables.SYSTEME}.json', tables.SYSTEME)
    liste = tables.comptages(systeme)
    evenements = lire_jams(jams(
        [(1.1, 'C:maj'), (1.3, 'F:maj/A'), (2.1, 'G:7'), (2.3, 'C:maj'), (3.1, 'C:9(#1b13)'), (3.3, 'G:7'),
         (4.1, 'A:min'), (4.3, 'D:7')], [[(1.0, 'C:major'), (4.0, 'A:minor')]]))[3]
    for c in liste:
        c.ajouter('un', evenements)
    f, t, a = [c.rendre() for c in liste]
    # Passages : (I IV V7 I) en do, (V7) en do apres l'accord illisible, (i IV7) en la. "1 4" se voit deux fois.
    egal('comptage, fondamentales', (f['symboles'], f['passages'], f['hors'], f['suites'][1]),
         (['1', '4', '5'], 3, [[ACCORD_ILLISIBLE, 1]], [[0, 1, 2, 1], [1, 2, 1, 1], [2, 0, 1, 1]]))
    egal('comptage, accords', (a['symboles'], a['passages'], a['hors']),
         (['I', 'i', 'IV', 'IV7', 'V7'], 3, [[ACCORD_ILLISIBLE, 1]]))
    egal('comptage, triades, symboles', t['symboles'], ['I', 'i', 'IV', 'V'])

    for e in echecs:
        print('ECHEC : ' + e)
    print('essais de choco.py (JAMS, styles iReal Pro, dedoublonnage) : '
          + ('tout passe' if not echecs else f'{len(echecs)} echec(s)'))
    return not echecs


def main():
    if sys.argv[1:] == ['essais']:
        return 0 if essais() else 1
    if len(sys.argv) != 3 or sys.argv[1] != 'faire':
        print(__doc__)
        return 2
    faire(sys.argv[2])
    return 0


if __name__ == '__main__':
    sys.exit(main())
