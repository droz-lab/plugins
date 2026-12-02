# Tables de comptage : d'ou elles viennent

Les fichiers de ce dossier sont des comptages tires de trois corpus d'analyses harmoniques. Ils ne contiennent
aucune analyse d'origine, aucune partition, aucun texte : seulement des nombres de suites d'accords.
Ils sont ecrits par `../../outils/donnees/tables.py` et, pour `choco-*.json`, par `../../outils/donnees/choco.py`
(adresses et empreintes des fichiers comptes : `../../outils/donnees/sources.json`). Lecture de licences faite le
2026-12-01 sur les pages des auteurs, le 2026-12-02 dans l'archive de ChoCo ; ce n'est pas un avis juridique.

## rock-corpus.json

- Source : A Corpus Study of Rock Music (Rock Corpus), analyses harmoniques des 200 morceaux "RS 200", version 2.1.
- Auteurs : David Temperley et Trevor de Clercq.
- Adresse : https://rockcorpus.midside.com/
- Licence de la source : CC BY 4.0, https://creativecommons.org/licenses/by/4.0/ . La page d'accueil du corpus le
  dit a la fin de la section "The Corpus" : tout ce que le site publie (donnees, transcriptions, scripts,
  programmes) peut etre utilise et adapte, y compris dans un projet commercial, a condition de citer. La phrase
  nomme le site par son ancienne adresse (theory.esm.rochester.edu/rock_corpus/) ; elle est affichee sur
  rockcorpus.midside.com, d'ou viennent les fichiers.
- Ce que nous avons fait : lu les 400 analyses (deux par morceau), compte les suites de un, deux et trois accords
  dans trois vocabulaires. Les deux analyses de chaque morceau sont additionnees.
- A citer : Trevor de Clercq et David Temperley, "A corpus analysis of rock harmony", Popular Music 30(1), 2011,
  p. 47-70 (https://rockcorpus.midside.com/2011_paper/declercq_temperley_2011.pdf) ; David Temperley et Trevor de
  Clercq, "Statistical Analysis of Harmony and Melody in Rock Music", Journal of New Music Research 42(3), 2013,
  p. 187-204 (https://www.midside.com/publications/temperley_declercq_2013.pdf).

Le fichier d'essai du moteur `../../moteur/tests/donnees/tables/declercq-temperley-2011.json` vient de la meme
source, sous la meme licence : c'est le comptage des 99 analyses d'origine de chaque auteur, publiees avec
l'article de 2011 (https://rockcorpus.midside.com/2011_paper.html).

## billboard.json

- Source : The McGill Billboard Project, annotations d'accords, version 2.0 (890 annotations).
- Auteurs : John Ashley Burgoyne, Jonathan Wild et Ichiro Fujinaga (DDMAL, Universite McGill).
- Adresse : https://ddmal.ca/research/The_McGill_Billboard_Project_(Chord_Analysis_Dataset)/
- Licence de la source : CC0. La page dit que les annotations sont publiees sous "CC0 license" et que le laboratoire
  renonce a ses droits autant que la loi le permet ; elle ne donne ni numero de version ni lien. CC0 n'existe qu'en
  version 1.0 : https://creativecommons.org/publicdomain/zero/1.0/ . Aucune condition ; les auteurs demandent
  seulement qu'on les cite, ce qu'on fait.
- Ce que nous avons fait : lu les 890 annotations, compte les suites de un, deux et trois accords dans trois
  vocabulaires. Un morceau tire plusieurs fois dans l'echantillon est compte autant de fois, comme le
  recommandent les auteurs. Le champ `morceaux` (742) compte les couples titre et artiste tels qu'ils sont ecrits
  dans l'index ; les auteurs annoncent 740 morceaux, et l'index ecrit trois morceaux de deux facons.
- A citer : John Ashley Burgoyne, Jonathan Wild et Ichiro Fujinaga, "An Expert Ground Truth Set for Audio Chord
  Recognition and Music Analysis", ISMIR 2011, p. 633-638.
- Sons des raccourcis d'accords ajoutes par le projet (11, 13, sus2...) : W. Bas de Haas et John Ashley Burgoyne,
  "Parsing the Billboard Chord Transcriptions", rapport UU-CS-2012-018, Universite d'Utrecht, 2012, tableau 1.

## choco-*.json (six tables, une par style)

- Source : ChoCo, a Chord Corpus, version 1.0.0 (20 080 fichiers JAMS reunis depuis 18 collections et convertis
  en accords de Harte).
- Auteurs : Jacopo de Berardinis, Albert Merono-Penuela, Andrea Poltronieri et Valentina Presutti (noms lus dans
  le README de l'archive, section "Authors and attribution").
- Adresse : https://zenodo.org/records/7706751 (archive `choco-v1.0.0.zip`) ; depot https://github.com/smashub/choco
- Licence de la source : CC BY 4.0, https://creativecommons.org/licenses/by/4.0/ . `LICENSE.md` de l'archive :
  "Data and code are released under the Attribution 4.0 International (CC BY 4.0), with the exception of data
  derived from Chordify Annotator Subjectivity Dataset, Mozart Piano Sonata, and Jazz Audio-Aligned Harmony data.
  The latter are released under the Attribution-NonCommercial-ShareAlike 4.0 International (CC BY-NC-SA 4.0)."
- Sous-corpus pris : iReal Pro (forum et playlists publiques), Jazz Corpus, Nottingham, When in Rome, Schubert
  Winterreise (analyse de la partition). Dans When in Rome, les analyses reprises d'autres projets sous leur licence
  d'origine sont ecartees (champ "annotator" de chaque fichier) : 70 du corpus ABC des quatuors de Beethoven
  (Neuwirth et al., DCMLab, CC BY-NC-SA), 36 de BPS (Chen et Su) et 54 de TAVERN (Devaney et al.), dont la licence
  de redistribution n'a pas ete relue. Exclus aussi : Chordify, Mozart Piano Sonatas et JAAH (CC BY-NC-SA) ;
  Band-in-a-Box (son README interdit la redistribution) ; Real Book (tire de fichiers Band-in-a-Box) ; Weimar Jazz
  Database (licence d'origine ODbL, partage a l'identique) ; Wikifonia (statut des partitions d'origine douteux) ;
  Billboard et Rock Corpus (deja comptes ci-dessus) ; Isophonics, USPop 2002, RWC-Pop, Robbie Williams (pop rock,
  hors des styles vises).
- Ce que nous avons fait : lu les JAMS de ces cinq sous-corpus, reparti les grilles iReal Pro entre les styles
  d'apres le genre ecrit dans chaque grille, dedoublonne iReal Pro (meme titre, meme artiste), ecarte les grilles
  d'exercice et les 22 fichiers de plus de 1000 accords (repetitions mal developpees), compte les suites de un,
  deux et trois accords dans trois vocabulaires. Detail : `../../outils/donnees/LISEZMOI.md`, "choco.py".
- A verifier avant la 1.0.0 : ChoCo met ces cinq sous-corpus sous CC BY 4.0 ; la licence d'origine de chacun
  n'a pas ete relue a sa source (When in Rome : CC BY-SA annoncee pour ses analyses propres ; Nottingham ; grilles
  du forum iReal Pro ; Jazz Corpus ; Schubert Winterreise Dataset). Lecture de Claude, pas d'un juriste.

| Fichier | Sous-corpus | A citer en plus de ChoCo |
|---|---|---|
| `choco-jazz.json` | iReal Pro (jazz), Jazz Corpus | iReal Pro, playlists publiques (https://www.irealpro.com/main-playlists) ; Mark Granroth-Wilding et Mark Steedman, "A robust parser-interpreter for jazz chord sequences", Journal of New Music Research 43(4), 2014, p. 355-374 |
| `choco-blues.json` | iReal Pro (blues) | iReal Pro, playlists publiques |
| `choco-latin.json` | iReal Pro (latin, bresilien) | iReal Pro, playlists publiques |
| `choco-folk.json` | Nottingham, iReal Pro (bluegrass, country, folk) | Nottingham Music Database, Eric Foxley, version abc revue par Seymour Shlien (https://ifdo.ca/~seymour/nottingham/nottingham.html) ; iReal Pro, playlists publiques |
| `choco-soul-funk.json` | iReal Pro (funk, soul, r'n'b, disco, gospel) | iReal Pro, playlists publiques |
| `choco-classique.json` | When in Rome, Schubert Winterreise (partition) | Gianluca Micchi, Mark Gotham et Mathieu Giraud, "Not All Roads Lead to Rome: Pitch Representation and Model Architecture for Automatic Harmonic Analysis", TISMIR 3(1), 2020, p. 42-54 ; Christof Weiss, Frank Zalkow, Vlora Arifi-Muller, Meinard Muller, Hendrik Vincent Koops, Anja Volk et Harald G. Grohganz, "Schubert Winterreise Dataset: A Multimodal Scenario for Music Analysis", ACM Journal on Computing and Cultural Heritage 14(2), 2021, p. 1-18 |

A citer pour toutes : Jacopo de Berardinis, Albert Merono-Penuela, Andrea Poltronieri et Valentina Presutti,
"ChoCo: a Chord Corpus and a Data Transformation Workflow for Musical Harmony Knowledge Graphs", Scientific Data
10, 2023 (https://www.nature.com/articles/s41597-023-02410-w). References des sous-corpus : celles que donne le
README de ChoCo (section "References").

## Licence de ces tables

Decision de Fx notee dans `../../NOTES.md` : les donnees de Compost sont en CC BY (version non precisee ; la
licence du depot reste a trancher a trois). Quelle que soit la suite, qui reprend `rock-corpus.json` doit citer
le Rock Corpus comme ci-dessus.
