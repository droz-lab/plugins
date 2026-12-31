# Droz Riff

Responsable : zomban

## But

Double synthé de riffs : deux séquences pensées ensemble, chacune avec son motif et son son, un noyau qui reste, des ornements qui bougent, une évolution écrite pas à pas. Suit Cosmogony.

## Etat

- v0.1.0 (31/12/2026) : première version jouable. Neuf façons d'écrire un motif, 14 sons, corps, écrasement, réverb, 16 mémoires, drop, Cosmogony. Pas encore essayée dans Bitwig ni jugée à l'oreille : seuls les niveaux et les règles sont mesurés.

## Decisions et lecons

- Le riff est écrit en la mineur et transposé à la lecture : changer de tonalité ou de mode ne réécrit rien.
- `src/moteur` ne dépend pas de l'interface. `Algos` n'alloue rien : l'évolution tourne sur le fil audio.
- `tests/reference.txt` vient du banc d'essai JavaScript que Zomban a validé (31/12/2026). Changer un algorithme voulu = refaire ce fichier et le dire ici.
- L'interface prend le verrou de `Partage`, l'audio l'essaie seulement : s'il est pris, l'étape, l'arrivée du drop ou la mémoire tombe au pas suivant, ou à la mesure pour la mémoire.
- Une mémoire rappelée force ses réglages dans l'audio tout de suite ; l'interface les écrit ensuite dans les paramètres.
- Réverb : un réseau de lignes plutôt qu'une convolution, pour régler durée, aigus et largeur en continu. La convolution sert au corps.
- Présence dans Boson : `Source::inconnue`, il n'y a pas encore de valeur « riff » dans la pièce commune.

- Relecture par un second agent le 31/12/2026 : 15 points, tous corrigés sauf l'évolution qui ne revient pas au départ à la relance (choix écrit dans FICHE.md). Chaque cas de lecture a son test (`relecture`).

### Pièges

- Vider un effet remet aussi ses index à zéro : un second `prepareToPlay` à une fréquence plus basse raccourcit les tampons, et la réverb lisait alors hors du sien. Les tests du plugin passaient, `DrozRiff_outil test` tombait. L'outil remplace malloc : pour chercher avec `-fsanitize=address`, compiler aussi `tools/outil/outil.cpp` avec.
- Lancer les parties `drop` et `cosmogony` des tests l'une après l'autre : la seconde joue un faux Cosmogony.
