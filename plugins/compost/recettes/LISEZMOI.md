# Recettes de Compost

Une recette par famille de style (palier 1, etape 6). Format : `../savoir/FORMAT.md`, "La recette".

| Recette | Ce qu'elle montre |
|---|---|
| `classique-savante.json` | re majeur, quatre voix d'apres Open Music Theory, accords de quatre sons, deux accords par mesure, une section ecrite a la main |
| `rock-pop-folk.json` | sol majeur, tables du Rock Corpus et de Billboard, deux sections a Surprise 0,5 et 0,7, voix "auto" |
| `jazz-funk-hiphop.json` | re dorien, accords de quatre sons, une piste MIDI par voix |
| `electro.json` | la fx-mineur-plus, texture fusion (paralleles permises), tessiture resserree |
| `perso.json` | mi eolien, mesure a 3/4, une case imposee, un emprunt (`V`), trois voix |

Les profils classique, jazz, electro et perso n'ont pas encore de table : leurs accords sont tires a egalite parmi
ceux du mode, et le rapport le dit.

## Ecoute du palier 1

`ecoute/` : une seconde recette par famille (etape 8), et ce qu'elles donnent dans `ecoute/reference/` (pas compare
par les tests). Pour tout poser dans Live, Set ouvert et script de controle AbletonLiveMCP actif :
`python outils/live/preparer_ecoute.py recettes/reference/electro.mid recettes/ecoute/reference/electro-2.mid ...`

Etape K2 : `ecoute/k2-electro.json`, `k2-hip-hop`, `k2-reggae`, `k2-metal`, `k2-punk`, une recette par style tire
de Chordonomicon (`"styles"` : ce style seul), et ce qu'elles donnent dans `ecoute/reference/`.

Etape M (palier 3) : `ecoute/m-basse-*.json` (un jeu de basse chacune) et `ecoute/m-arpege-*.json` (un ordre d'arpege
chacune), avec une section `roles` ; fichiers dans `ecoute/reference/`, rendus enchaines dans `ecoute/mp3/m-basse.mp3`
et `ecoute/mp3/m-arpege.mp3` (ordre d'ecoute : `../NOTES.md`, "Etape M").

Etape DB (chaine 9, suite des FX) : `ecoute/db-fx/`, huit recettes par paires sans / avec une option de la voix FX
(`roles.fx.echo`, `coupure`, `descente`, `balayage`) : 01 et 02 reggae (echo), 03 et 04 pop (coupure avant le refrain),
05 et 06 trap (descente de 808), 07 et 08 electro en parties de 16 mesures (balayage). Rendu enchaine :
`ecoute/mp3/db-fx-suite.mp3` (minutages dans `../NOTES.md`, "Etape DB") ; mesures : `ecoute/mesures-db.md`.

## Banque principale (etape CE1)

`banque/repertoire.json` : le repertoire des presets principaux (pas une recette : les tests qui lisent `recettes/` le
sautent). `python3 -I -X utf8 ../outils/donnees/repertoire.py recettes <dossier>` en tire une recette par preset ;
`banque/mid/` garde ce qu'elles donnent (8 mesures), `ecoute/mp3/ce1-repertoire.mp3` les enchaine. Voir
`../paliers/CADRAGE-BANQUE.md`.

## Ecouter et lire

`reference/` garde ce que le moteur en tire : `<nom>.mid`, `<nom>.musicxml` et `<nom>.rapport.txt`. Les tests les
comparent a l'octet a chaque PR.

- Dans Live : glisser le `.mid` sur une piste MIDI (en Arrangement, il se place au marqueur ; en Session, dans la case
  choisie). Avec `"pistes": "voix"`, chaque voix arrive sur sa piste.
- Partition : ouvrir le `.musicxml` dans MuseScore.
- Rapport : accords, contenu d'information en bits, voix, verdicts du critique.

## Fabriquer

```
cmake -S plugins/compost/moteur -B build-moteur && cmake --build build-moteur
build-moteur/compost plugins/compost/recettes/electro.json --sortie mes-essais
```

Si un changement du moteur est voulu et change ces fichiers : refaire `reference/` avec `--sortie
plugins/compost/recettes/reference`, et reecouter avant de fusionner.

## Temoins musicaux

`temoins/` garde, pour chaque recette de ce dossier et de `ecoute/` (173), ce qu'elle joue, en clair : la grille de
chaque section, les accords case par case, les notes de chaque role (debut et fin en milliemes de noire, hauteur,
force, voix) et la courbe des FX, puis une empreinte des notes de chaque piste du fichier MIDI (rythme et ornements
des accords, ternaire, swing, groove). Pas dans le temoin : pitch bend, messages de controle, accordage. Le test `compost_moteur_temoins` les compare ligne a ligne a chaque PR, y compris
celles d'Orbiter et de Cosmogony, qui utilisent ce moteur : il dit quelle recette, quelle ligne, ce qui etait attendu
et ce qui sort.

Si le changement de musique est voulu : `build-moteur/compost_moteur_temoins plugins/compost/savoir
plugins/compost/recettes --refaire` dans la meme PR, le dire dans sa description, prevenir les responsables des
plugins qui utilisent le moteur (`docs/METHODE.md`, 4.1), et reecouter avant de fusionner. Une recette ajoutee,
retiree ou renommee demande aussi `--refaire`.
