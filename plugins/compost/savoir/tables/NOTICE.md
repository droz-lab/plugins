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
  programmes) peut etre utilise et adapte, y compris dans un projet commercial, a condition de citer.
- Ce que nous avons fait : lu les 400 analyses (deux par morceau), compte les suites de un, deux et trois accords
  dans trois vocabulaires. Les deux analyses de chaque morceau sont additionnees.
- A citer : Trevor de Clercq et David Temperley, "A corpus analysis of rock harmony", Popular Music 30(1), 2011,
  p. 47-70 ; David Temperley et Trevor de Clercq, "Statistical analysis of harmony and melody in rock music",
  Journal of New Music Research 42(3), 2013, p. 187-204.

## billboard.json

- Source : The McGill Billboard Project, annotations d'accords, version 2.0 (890 annotations).
- Auteurs : John Ashley Burgoyne, Jonathan Wild et Ichiro Fujinaga (DDMAL, Universite McGill).
- Adresse : https://ddmal.ca/research/The_McGill_Billboard_Project_(Chord_Analysis_Dataset)/
- Licence de la source : CC0 1.0, https://creativecommons.org/publicdomain/zero/1.0/ . Aucune condition ; les
  auteurs demandent seulement qu'on les cite, ce qu'on fait.
- Ce que nous avons fait : lu les 890 annotations, compte les suites de un, deux et trois accords dans trois
  vocabulaires. Un morceau tire plusieurs fois dans l'echantillon est compte autant de fois, comme le
  recommandent les auteurs.
- A citer : John Ashley Burgoyne, Jonathan Wild et Ichiro Fujinaga, "An Expert Ground Truth Set for Audio Chord
  Recognition and Music Analysis", ISMIR 2011, p. 633-638.

## Licence de ces tables

Donnees de Compost : CC BY 4.0 (`../../NOTES.md`, "Decisions"). Qui reprend `rock-corpus.json` doit citer le Rock
Corpus comme ci-dessus.
