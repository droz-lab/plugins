# Outils de donnees de Compost

Scripts Python de preparation et de verification. Jamais embarques, jamais lances par la compilation.

## tables.py : les tables de comptage

Compte les suites d'accords de deux corpus et ecrit `../../savoir/tables/*.json` (format : `savoir/FORMAT.md`,
"Tables"). Bibliotheque standard seulement, rien a installer (essaye avec Python 3.13). Les corpus restent hors
du depot, dans un dossier de cache au choix ; seuls les comptages entrent dans le depot.

```
python tables.py essais                       # les lecteurs et le comptage sur des cas ecrits a la main, sans corpus
python tables.py recuperer ~/cache-compost    # telecharge les fichiers de sources.json, verifie leur empreinte
python tables.py controler ~/cache-compost    # le lecteur du Rock Corpus contre les listes d'accords des auteurs
python tables.py faire ~/cache-compost        # ecrit les tables et les fichiers d'essai du moteur
```

- `sources.json` : chaque corpus avec sa page, sa licence, sa version, la date de recuperation, et chaque fichier
  avec son adresse et son empreinte SHA-256. Une empreinte differente fait refuser le fichier : le corpus a change,
  il faut relire sa page et sa licence avant de mettre `sources.json` a jour.
- `rock_corpus.py` : lecteur des analyses `.har` du Rock Corpus (regles imbriquees, tons, mesures). Reecrit d'apres
  la description des auteurs, sans reprendre leur code. `controler` verifie qu'il rend, pour les 400 analyses, la
  liste d'accords que les auteurs publient : memes debuts, memes symboles, memes fondamentales, memes tons.
- `billboard.py` : lecteur des annotations McGill Billboard et de la syntaxe d'accords de Harte.
- `essais` : une centaine de cas ecrits a la main (ce qui suit un chiffre romain, accords de Harte, une analyse
  et une annotation entieres, reduction au vocabulaire, un petit comptage), puis ceux de `choco.py`. `ctest` le
  lance sous le nom `compost_donnees` quand Python est installe ; la compilation n'en depend pas.
- `faire` ecrit aussi `../../moteur/tests/donnees/tables/declercq-temperley-2011.json` : le comptage des analyses
  d'origine de l'article de 2011. Le test `compost_moteur` y retrouve les tableaux 2, 3 et 7 de l'article, a
  chaque PR, sans Python.
- Meme cache, meme version de la base : memes fichiers, a l'octet. `faire` affiche le bilan de chaque corpus,
  dont ce que chaque vocabulaire n'a pas pu ecrire et pourquoi.

A relancer quand le vocabulaire d'accords du systeme change (`savoir/systemes/12-tet.json`) : les vocabulaires
`triades` et `accords` en dependent. Les reperes de `moteur/tests/tables_tests.cpp` changent alors, et c'est voulu.

Ce que les lecteurs ne devinent pas :

- Rock Corpus : les auteurs disent ne pas avoir entierement normalise ce qui suit le chiffre romain. On lit
  seulement ce que leur page documente (6, 64, 7, 65, 43, 42, o, a, d, h, x, s4, 7s4, V11). Le reste (`9`, `+11`,
  `d9`, `b5`, un `11` ailleurs que sur V...) reste compte comme fondamentale et sort des vocabulaires `triades` et
  `accords`.
- Accords sans tierce : depuis le 2026-12-01 le systeme a une quinte a vide, `sus4`, `sus2` et `7sus4`. Billboard :
  `5`, `sus4`, `sus2`, `sus4(b7)` y entrent ; `1` (basse seule) reste dehors, comme `5(b7)` et `sus2(b7)` dans
  `accords` (aucune qualite du systeme n'a ces sons). Rock Corpus : `s4` et `7s4` entrent.
- Chaque corpus garde ses conventions. Billboard : un `11` a une tierce (de Haas et Burgoyne 2012, tableau 1), il
  entre donc comme accord de septieme de dominante. Rock Corpus : `V11` est une triade de IV sur une basse de V,
  sans tierce ni quinte de V, il reste dehors. Le meme chiffre ne dit pas la meme chose dans les deux.
- Un fichier que le lecteur ne comprend pas arrete tout avec un message (regle definie deux fois, crochet qui
  n'est ni un ton ni une mesure, ligne d'annotation a une seule barre) : rien n'est saute en silence.
- Les deux corpus donnent la tonique, pas le mode : une table melange les morceaux majeurs et mineurs. C'est
  l'accord precedent qui porte le contexte (`i` est suivi de `bVII`, `I` de `IV`).

Le site du Rock Corpus refuse les demandes rapprochees (erreur 429) : `recuperer` attend douze secondes entre deux
fichiers du meme site.

## choco.py : six tables par style tirees de ChoCo

Compte les suites d'accords de cinq sous-corpus de ChoCo 1.0.0 (Chord Corpus, 20 000 grilles converties en
accords de Harte) et ecrit une table par style : `../../savoir/tables/choco-jazz.json`, `-blues`, `-latin`,
`-folk`, `-soul-funk`, `-classique`. Meme format, meme comptage et meme bilan que `tables.py`, dont il reprend le
code (et le lecteur d'accords de `billboard.py`).

```
python tables.py recuperer ~/cache-compost    # telecharge aussi l'archive de ChoCo (467 Mo), verifie son empreinte
python choco.py essais                        # lecteur JAMS, styles iReal Pro, dedoublonnage, sans corpus
python choco.py faire ~/cache-compost         # lit ~/cache-compost/choco/choco-v1.0.0.zip sans le decompresser
```

`python tables.py essais` lance aussi les essais de `choco.py` : `ctest` (`compost_donnees`) les couvre.

| Table | Sous-corpus |
|---|---|
| `choco-jazz` | iReal Pro classe jazz, et le Jazz Corpus de Granroth-Wilding |
| `choco-blues` | iReal Pro classe blues |
| `choco-latin` | iReal Pro classe latin ou bresilien |
| `choco-folk` | Nottingham Music Database, et iReal Pro classe bluegrass, country, fiddle tune, folk, celtique |
| `choco-soul-funk` | iReal Pro classe funk, soul, r'n'b, disco, gospel |
| `choco-classique` | When in Rome (sans les analyses reprises d'ABC, BPS et TAVERN : licence d'origine non commerciale ou non relue, reconnues au champ "annotator" de chaque fichier), et Schubert Winterreise (analyse de la partition) |

Sous-corpus exclus, et pourquoi :

- `chordify`, `mozart-piano-sonatas`, `jaah` : CC BY-NC-SA 4.0 (`LICENSE.md` de ChoCo), pas d'usage commercial.
- `biab-internet-corpus` : son README interdit de le redistribuer. `real-book` : tire de fichiers Band-in-a-Box
  (`.MGU`), meme doute. `weimar` : licence d'origine ODbL (partage a l'identique). `wikifonia` : statut des
  partitions d'origine douteux.
- `billboard`, `rock-corpus` : deja comptes par `tables.py`. `isophonics`, `uspop2002`, `rwc-pop`,
  `robbie-williams` : pop et rock, hors des six styles.

Ce que le lecteur ne devine pas :

- Fichiers lus : `jams-converted/*.jams` (annotation `chord_harte`) ; pour Schubert, `choco/score/jams/*.jams`
  (son `jams-converted` a deux annotations `chord_harte`). Le ton vient de `key_mode`. Plusieurs `key_mode`
  (Schubert : tons locaux puis ton global) : celle qui a le plus d'observations, donc les tons locaux.
- Les temps des partitions sont des mesures et temps codes en nombre (`2.1`, `2.3`) : seul l'ordre compte. Les
  accords sont pris dans l'ordre du fichier ; le ton d'un accord est la derniere observation `key_mode` commencee
  a son temps (avant la premiere : la premiere). Seule la tonique est gardee, comme pour les deux autres corpus.
- Une basse en nom de note (`D:min/A`) est retiree avant la lecture ; `N` est un silence, `X` et un ton illisible
  (`n:major`) coupent. Un accord que `billboard.lire_accord` refuse (`B:9(#1b13)`) n'arrete pas tout : il est
  compte dans `hors` sous `accord illisible`, avec ses exemples au bilan. Un fichier illisible est saute et compte.
- Une grille de plus de 1000 accords est sautee : ses repetitions ont ete mal developpees a la conversion (une
  grille iReal Pro de 82 496 accords sur 46 035 mesures faisait a elle seule 12 % de la table jazz). Mediane : 51
  accords, 99,9e centile : 814. 22 fichiers sautes.
- iReal Pro : le style vient du genre ecrit dans la grille par celui qui l'a tapee (`style_ireal`, regle et
  ordre de priorite en tete de section dans `choco.py`). Genres sans style reconnu (pop, rock, worship, chanson,
  consignes "zz choose a style"...) : dans aucune table, listes au bilan avec leurs effectifs.
- iReal Pro : le forum et les playlists se recoupent. Une grille dont le titre et l'artiste (minuscules, espaces
  reduits) ont deja ete vus est sautee ; on garde la premiere par ordre de chemin dans l'archive (forum d'abord).
  Les grilles d'exercice (artiste "Exercise", "Charts Practice", "Patterns For Jazz"...) sont ecartees.
- `morceaux` = `analyses` dans ces tables : une grille par morceau apres dedoublonnage. Le Jazz Corpus n'a pas de
  titres : un standard present aussi dans iReal Pro y est compte deux fois.
- `choco.py` ne touche pas `savoir/base.json` : ajouter une table a la base est un choix a part.

## chordonomicon.py : cinq tables par style tirees de Chordonomicon

LICENCE NON COMMERCIALE (CC BY-NC 4.0). Decision de Fx : comptages agreges seulement, et seulement tant que Compost
est gratuit (`../../DECISIONS.md`, reponses au cadrage du catalogue, 3). Notice : `../../savoir/tables/NOTICE.md`.

Compte les grilles de Chordonomicon (Kantarelis et al. 2024, 679 807 grilles d'Ultimate Guitar, accords absolus, sans
tonalite) dont l'artiste est classe `electronic`, `rap`, `reggae`, `metal` ou `punk`, et ecrit
`../../savoir/tables/chordonomicon-electro.json`, `-hip-hop`, `-reggae`, `-metal`, `-punk`. Meme format, meme
comptage, meme bilan que `tables.py`.

```
python tables.py recuperer ~/cache-compost              # telecharge aussi chordonomicon_v2.csv (264 Mo), verifie son empreinte
python -I chordonomicon.py essais                       # lecteur, tonalite, comptage, sans corpus (aussi dans "tables.py essais")
python -I chordonomicon.py controler ~/cache-compost    # fiabilite de la tonalite sur Billboard (et ChoCo s'il est la)
python -I chordonomicon.py faire ~/cache-compost        # lit ~/cache-compost/chordonomicon/chordonomicon_v2.csv (45 s)
```

Lecture des grilles (ecriture lue dans le fichier, l'article ne la decrit pas) :

- Un jeton `<verse_1>` ouvre une section ; sinon c'est un accord : fondamentale, `s` pour diese ou `b` pour bemol, la
  qualite, une basse `/Fs` ignoree. `Csus4` est do sus4, `Cssus4` do diese sus4. `no3d` est une quinte a vide (`I5`),
  `add13` une sixte (ignoree par les vocabulaires). 56 qualites dans le fichier ; 35 sont traduites en Harte et lues
  par `billboard.lire_accord` ; les 21 autres (`maj911s`, `13b`, `dimb7`...) ont un sens incertain et restent
  illisibles (moins de 0,03 % des accords) : elles coupent le passage et sont comptees dans `hors`.
- Doublons : une ligne dont le morceau Spotify ou la grille exacte a deja ete vu dans le meme style est sautee.

Tonalite (le coeur du script, detail et sources en tete de section "Tonalite" de `chordonomicon.py`) :

- Deux methodes, la meme tonique exigee : Krumhansl-Schmuckler (profils de Krumhansl et Kessler 1982, sur les sons
  des accords, sans durees) et la vraisemblance de la grille dans un modele de transitions entre triades appris sur
  `../../savoir/tables/rock-corpus.json` (principe de Temperley 2007). Chacune doit departager la meilleure tonique de
  la deuxieme d'un ecart minimal (`MARGE_KS` 0,15, `MARGE_TRANSITIONS` 0,2), sinon la grille est ecartee.
- Seuils choisis sur les numeros pairs de McGill Billboard, controles sur les impairs et sur ChoCo (Isophonics, Robbie
  Williams, iReal Pro par style). Resultats du 2026-12-03 :

| Corpus de controle | Gardees | Tonique exacte (des gardees) |
|---|---|---|
| Billboard, numeros pairs (reglage) | 52 % | 96,9 % |
| Billboard, numeros impairs | 53 % | 97,5 % |
| ChoCo, Isophonics | 55 % | 96,7 % |
| ChoCo, Robbie Williams | 60 % | 97,3 % |
| ChoCo, iReal Pro folk / blues | 70 / 71 % | 93,2 / 92,3 % |
| ChoCo, iReal Pro jazz / latin / soul et funk | 42 / 38 / 36 % | 86,8 / 86,9 / 88,7 % |

- Modulations : une section d'au moins 3 triades qui sonne nettement mieux dans une autre tonique (ecart de plus de
  0,5 dans le modele de transitions) n'est pas comptee. Sur Billboard, les accords comptes sont dans le bon ton a
  94,6 % (pairs) et 97,7 % (impairs).
- Gardees dans Chordonomicon : electro 37 %, hip-hop 38 %, reggae 41 %, metal 39 %, punk 48 %. Un style sous 1 000
  grilles gardees (`MINIMUM_MORCEAUX`) n'aurait pas de table ; electro en a 1 001.
- Le modele de transitions est lu dans `savoir/tables/rock-corpus.json` : si cette table change (`tables.py faire`),
  relancer `chordonomicon.py faire`, les tables de Chordonomicon peuvent changer aussi.
- `chordonomicon.py` ne touche pas `savoir/base.json` ; les tables y ont ete ajoutees a la main (etape K2), avec un
  profil de style chacune (`savoir/profils/familles.json`).

## repetitions.py : reprises d'accord et fins de phrase (etape AD)

`python repetitions.py --billboard billboard-2.0-salami_chords.tar.gz --rock rock_corpus_v2-1.zip` (memes archives que
tables.py, bibliotheque standard) rend en JSON : le taux de reprise (dans chaque morceau, l'unite est la duree d'accord
la plus frequente ; un accord qui dure d fait d / unite cases, arrondi au plus proche, au moins une ; une case de plus
est une reprise), le meme par moitie de ligne Billboard (une ligne = une phrase), et les fins de ligne Billboard (dernier
accord, cadence conclusive, demi-cadence, retour IV ou bVII puis I). Limites : un "." en tete de ligne (accord tenu
depuis la ligne d'avant) est perdu ; une ligne coupee par un silence compte sa derniere case avant la coupure comme fin.

## oracle_music21.py

Compare le moteur a music21 : memes notes pour les modes et pour les accords chiffres.

```
python -m venv venv && venv/bin/pip install -r requirements.txt
```

- `python oracle_music21.py generer ../../moteur/tests/donnees/oracle/music21.json` : reecrit le fichier de reference.
  Le test `compost_moteur` le relit a chaque passage, sans Python. A relancer quand la grille change ou quand on
  monte music21 (version dans `requirements.txt` et en tete du fichier).
- `python oracle_music21.py verifier releve.json` : sens inverse. `releve.json` est la sortie de
  `compost_moteur_releve <dossier savoir>` : tous les modes de la base et tous leurs accords.

Deux ecritures sont comparees : l'ecriture de reference (sans mode, music21 interroge en ton majeur) et le
chiffrage classique, lu dans sept modes que music21 connait (majeur, mineur, dorien, phrygien, lydien, mixolydien,
locrien).

Ce que l'oracle ne couvre pas :

- les modes absents de music21 (pentatoniques, union pentatonique, `fx-mineur-plus`), verifies par les tests du moteur ;
- les accords sans tierce (`V5`, `Vsus4`, `Vsus2`, `V7sus4`) : music21 lit ces textes autrement (`Vsus4` = sol do,
  `V5` = sol si re). Verifies par les tests du moteur ;
- les chiffrages classiques ou music21 suit une autre regle que Compost. Trois filtres, dans `comparable()` : `vi` et
  `vii` en minuscules en mineur (music21 les hausse), septieme sur une triade etrangere au mode (music21 ne la prend
  pas dans le mode), accord hors du vocabulaire du systeme (Compost le refuse).

music21 : licence BSD-3. Rien de music21 n'est copie dans le depot, seulement les noms de notes qu'il calcule.
