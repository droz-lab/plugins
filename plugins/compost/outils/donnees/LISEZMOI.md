# Outils de donnees de Compost

Scripts Python de preparation et de verification. Jamais embarques, jamais lances par la compilation.

## tables.py : les tables de comptage

Compte les suites d'accords de deux corpus et ecrit `../../savoir/tables/*.json` (format : `savoir/FORMAT.md`,
"Tables"). Bibliotheque standard seulement, rien a installer (essaye avec Python 3.13). Les corpus restent hors
du depot, dans un dossier de cache au choix ; seuls les comptages entrent dans le depot.

```
python tables.py essais                       # les lecteurs et le comptage sur des cas ecrits a la main, sans corpus
python tables.py recuperer ~/cache-compost    # telecharge les six fichiers de sources.json, verifie leur empreinte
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
  et une annotation entieres, reduction au vocabulaire, un petit comptage). `ctest` le lance sous le nom
  `compost_donnees` quand Python est installe ; la compilation n'en depend pas.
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
