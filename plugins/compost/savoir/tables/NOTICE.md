# Tables de comptage : d'ou elles viennent

Les fichiers de ce dossier sont des comptages tires de deux corpus d'analyses harmoniques. Ils ne contiennent
aucune analyse d'origine, aucune partition, aucun texte : seulement des nombres de suites d'accords.
Ils sont ecrits par `../../outils/donnees/tables.py` (adresses et empreintes des fichiers comptes :
`../../outils/donnees/sources.json`). Lecture de licences faite le 2026-12-01 sur les pages des auteurs ; ce
n'est pas un avis juridique.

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

## Licence de ces tables

Decision de Fx notee dans `../../NOTES.md` : les donnees de Compost sont en CC BY (version non precisee ; la
licence du depot reste a trancher a trois). Quelle que soit la suite, qui reprend `rock-corpus.json` doit citer
le Rock Corpus comme ci-dessus.
