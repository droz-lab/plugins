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
