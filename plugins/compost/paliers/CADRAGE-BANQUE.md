# Compost : cadrage de la banque principale (etapes CE1 et CE2, chaine 8)

Ecrit le 2026-12-09 par Claude (tache planifiee "Compost chaine 8, etape", Fx absent). Repond au retour R4 de Fx
(CHAINE-8.md) et a sa reponse 3 : "priorite a la construction du repertoire et de la banque principale". Aucun code de
plugin : les donnees, leur verification et un MP3. La mecanique (titre qui ouvre le grand menu, curseur Morceau, cadenas)
est l'etape CE2, apres les reponses de Fx (section 6).

## 1. Ce qui est livre

| Fichier | Quoi |
|---|---|
| `recettes/banque/repertoire.json` | le repertoire : 22 presets principaux (15 esthetiques, 7 variantes), 5 familles, 15 sources, 94 liens sources |
| `outils/donnees/repertoire.py` | `verifier` (test ctest `compost_repertoire`) et `recettes <dossier>` (une recette par preset pour la ligne de commande) |
| `recettes/banque/mid/*.mid` | 8 mesures par preset, tous les roles non muets (canaux de l'export : basse 1, accords 2, arpege 3, melodie 4, nappe 5, contrechant 6, batterie 10) |
| `recettes/ecoute/mp3/ce1-repertoire.mp3` | les 22 extraits enchaines (7 min 40, rendu sec de `rendre_mp3.py`, 2 s entre deux) |

## 2. Format choisi et pourquoi

Un fichier JSON a part, `recettes/banque/repertoire.json`, et pas un fichier de `savoir/` :

- Tout fichier de `savoir/` est embarque dans le plugin (`plugin.cmake`) et lu par le chargeur de la base, qui refuse un
  champ inconnu : y mettre un format neuf demanderait de toucher au moteur, hors du perimetre de CE1.
- `recettes/` est ce qu'on demande au moteur, pas la base ; les tests qui parcourent `recettes/` sautent un fichier qui
  n'est pas une recette (`grille_tests.cpp`), et ceux du plugin ne lisent que `recettes/ecoute/`.
- Les reglages sont ecrits dans le vocabulaire du plugin (identifiant du reglage, texte du choix tel qu'il s'affiche,
  identifiant de motif et de patron de la base), comme les presets d'usine de l'etape BF (`src/Presets.cpp`) : CE2 les
  posera par le meme chemin (`valeurUsine`), sans table de conversion.
- Un preset nomme les 7 roles, meme muets (cadenas de CE2 : un role deverrouille doit recevoir un motif). Les roles
  coupes sont dans `muets`.
- Tempo et mesure sont des indications (l'hote les donne ; l'application autonome les pose). La forme est un identifiant
  de `savoir/formes/formes.json`.

CE2 peut garder ce fichier ou le deplacer dans `savoir/` en meme temps qu'il ajoute le format au chargeur : a decider
alors (question 5).

Champs d'un preset : `id` (stable, `banque-...`), `nom`, `famille`, `cran` (rang sur le curseur Morceau), `esthetique`,
`tempo`, `plage_tempo` (si une source la donne), `mesure`, `forme`, `grille` (grille texte en degres, etape BB),
`reglages`, `muets`, `fx` (idee pour la 8e voix, CF), `liens` (`quoi`, `niveau`, `source`).

## 3. Les presets

Niveaux : P prouve (mesure : tables de la base, Raveform, Agres), C convention (pages lues et datees), I imaginaire perso
(choix de Claude, a juger a l'oreille ; source `claude-ce1`, ou `usine` quand le choix vient des presets d'usine BF).
Sur 94 liens : 22 P, 46 C, 26 I ; un lien n'est jamais plus sur que sa source (le test le verifie). Detail et sources : `repertoire.json`.

| Cran | Preset | Famille | Tempo | Ton | Grille | Forme | Accords / duree | Basse | Arpege | Melodie | Contrechant | Nappe | Batterie |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Classique | savant | 100 | re mineur harm. | i iv i V | rondo | alberti / 1 | Tenue | - | Noires | Complementaire | - | - |
| 2 | Folk | guitares | 100 | sol ionien | I IV I V | strophique | folk / 1 | Fondamentale-quinte | - | Noires | Notes longues | - | rock simple |
| 3 | Country (train) | guitares | 120 | sol ionien | I V I IV | couplet-refrain | train / 1 | Fondamentale-quinte | - | Croches | Reponse | - | rock simple |
| 4 | Pop rock | guitares | 110 | do ionien | I I IV V | couplet-refrain | croches / 1 | Croches | - | Noires | Complementaire | Tenue | rock simple |
| 5 | Punk | guitares | 175 | mi ionien | I V I IV | couplet-refrain | croches rock / 1 | Croches | - | Croches | - | - | rock |
| 6 | Metal | guitares | 140 | mi phrygien | i i VI VI | couplet-refrain | galop / 2 | Galop | - | Croches | Notes longues | Tenue | rock |
| 7 | Blues | afro-americain | 90 | la mixolydien | 12 mesures : I7 IV I7 I7, IV IV I7 I7, V7 IV I7 V7 | blues | shuffle / 1 | Shuffle | - | Noires | Reponse | - | shuffle, ternaire |
| 8 | Jazz | afro-americain | 140 | fa ionien | I vi7 ii7 V7 | AABA | charleston / 1 | Marchante (corpus jazz) | - | Croches | Reponse | - | jazz, ternaire |
| 9 | Jazz valse | afro-americain | 150 (3/4) | si ionien | I vi7 ii7 V7 | theme-solos | valse jazz / 1 | Tenue | - | Croches | Notes longues | - | valse, ternaire |
| 10 | Bossa nova | caraibes-latin | 130 | re ionien | I vi7 ii7 V7 | AABA | bossa / 1 | Bossa | - | Croches | Complementaire | - | bossa |
| 11 | Son et salsa | caraibes-latin | 180 | re eolien | i7 v7 i7 v7 | couplet-refrain-pont | montuno / 1 | Tumbao | - | Croches | Complementaire | - | - |
| 12 | Soul et funk | afro-americain | 100 | mi dorien | i7 IV7 i7 IV7 | couplet-refrain-pont | funk / 1 | Funk | - | Croches | Complementaire | Tenue | funk, MPC 58 % |
| 13 | Hip-hop (boom bap) | afro-americain | 90 | fa eolien | i7 i7 VI7 VI7 | couplet-refrain | blanches / 2 | Hip-hop | - | Noires | - | Tenue | boom bap simple, MPC 62 % |
| 14 | Trap | afro-americain | 140 | do# eolien | i7 i7 iv7 iv7 | couplet-refrain | plaque / 2 | Hip-hop | Montant 1/16t | Noires | - | Tenue | trap simple |
| 15 | Reggae (one drop) | caraibes-latin | 75 | sol eolien | i i iv iv | couplet-refrain | skank / 2 | Reggae | - | Noires | Notes longues | - | one drop |
| 16 | Dub (steppers) | caraibes-latin | 80 | sol eolien | i i VI VI | boucle | bubble / 2 | Dub | - | Blanches | - | Tenue | steppers |
| 17 | Chillout et downtempo | electronique | 90 | la dorien | i i v7 v7 | boucle | - | Dub | Montant-descendant 1/8 | Blanches | Notes longues | Tenue | boom bap simple, MPC 58 % |
| 18 | Electro (house) | electronique | 124 | la eolien | i i VI VI III III VII VII | electro | house / 2 | Contretemps | Montant 1/16 | Croches | - | Tenue | house simple |
| 19 | Techno | electronique | 130 | la dorien | i i VII VII | electro | ghost / 2 | Roulante | Montant 1/16 | - | - | Tenue | techno simple |
| 20 | Techno roulante | electronique | 134 | fa phrygien | i i i i | boucle | - | Roulante | Pivot grave 1/16 | - | - | Tenue | techno roulante |
| 21 | Goa | electronique | 135 | mi phrygien dominant | I I II II | electro | - | Roulante | Montant-descendant 1/16 | Croches | Reponse | Tenue | techno simple |
| 22 | Psytrance | electronique | 145 | fa# phrygien | i i II II | electro | - | Psytrance | Montant 1/16 | Croches | - | Tenue | techno simple |

"-" : role coupe (le preset nomme quand meme son motif). Chaque preset pose le poids de son style a 100 % ; Chillout,
Electro, Techno, Goa et Psytrance pesent la table Electro (Chordonomicon, licence non commerciale), faute de table propre.

### D'ou viennent les liens

- Grilles : chacune est une des 4 premieres progressions du catalogue du moteur 0.36.0 (`compost catalogue`, cycle de 4
  cases en boucle, style seul), relevees le 2026-12-09, avec son rang et sa part (P). Exceptions : Goa (I II, derivee
  du phrygien, 11,2 bits apres I : rare dans la table, I), Techno roulante (un seul accord, I), Blues (les 12 mesures,
  I : IV en triade car le IV7 du mode serait une septieme majeure, V7 emprunte), House (rang 3, un accord par 2 mesures :
  Agres 2017, P).
- Motifs, jeux de basse, patrons : les sources de la base (`jeux.json`, `lignes.json`, `patrons.json`) disent deja a quel
  style chacun appartient (bossa avec bossa, skank avec one drop, tumbao avec montuno, KBBB avec le kick a chaque noire).
  Ce qui va ensemble y est une convention (C). Les associations sans source (arpege en triolets pour la trap, melodie en
  blanches pour le chillout, accords coupes en psytrance) sont I.
- Tempos : Orphiq (2026-07-23), Digital DJ Pool (2026-07-06), Ableton Learning Music, Wikipedia Downtempo, lus le
  2026-12-09 ; Goa et psytrance : de Ledesma 2011 et Charles (lus le 2026-12-01, `recherche/passe2-D`). Sans source lue :
  metal, blues, bossa, salsa, classique (tempo I).
- Formes : `formes.json` (styles de chaque forme, sources). Raveform 2026 (P) donne l'ordre des parties de l'EDM ; la
  forme electro de la base est, elle, I. Les formes sans style dans `formes.json` (bossa en AABA, salsa, punk, metal,
  country, hip-hop, trap, reggae) sont des choix de Claude, liens I.

## 4. Le grand menu et le curseur Morceau

Grand menu (clic sur le titre, CE2) : cinq familles, dans cet ordre, les presets dessous par cran.

1. Savant : Classique
2. Chanson et guitares : Folk, Country, Pop rock, Punk, Metal
3. Blues, jazz, soul, hip-hop : Blues, Jazz, Jazz valse, Soul et funk, Hip-hop, Trap
4. Caraibes et Amerique latine : Bossa nova, Son et salsa, Reggae, Dub
5. Electronique : Chillout, House, Techno, Techno roulante, Goa, Psytrance

Curseur Morceau (22 crans) : un parcours par parente, chaque cran change de style ou de forme (souvent les deux) et garde
un point commun avec le precedent (meme famille d'instruments, meme table, ou tempo voisin) : classique, folk, country, pop rock,
punk, metal (guitares qui durcissent), blues (retour au 4/4 lent, la basse shuffle), jazz, jazz valse, bossa (meme
turnaround I vi7 ii7 V7), salsa (meme famille latine), soul et funk (doubles croches syncopees), hip-hop, trap (meme
table), reggae, dub (basse au premier plan), chillout (le dub ralenti), house, techno, techno roulante, goa, psytrance
(le kick a chaque noire, le tempo qui monte). Les crans 1 et 22 sont aux deux bouts du spectre d'energie.

Ecart a la consigne ("chaque cran change de style et de forme") : des crans voisins gardent le meme style (variantes :
folk et country, jazz et jazz valse, hip-hop et trap, reggae et dub, les deux techno, goa et psytrance) ou la meme forme
(couplet-refrain de 13 a 15, electro de 18 a 19 et de 21 a 22). La variante change alors le motif, le tempo ou la
mesure. Si Fx veut un vrai changement a chaque cran : question 2, option c, ou moins de variantes (question 1, b).

## 5. FX / Transitions (8e voix, CF)

Ce que chaque preset attend de la voix FX est ecrit dans son champ `fx`. En resume : rien pour les styles acoustiques
(classique, folk, country, punk, blues, jazz, bossa, salsa) ; montee et impact autour du refrain pour pop rock, metal,
hip-hop et trap ; echos et envois pour reggae et dub ; montee de bruit avant chaque drop, impact, balayage au break pour
house, techno, goa et psytrance (Raveform, P pour la forme ; le son des FX est I). Rien n'est rendu : la voix n'existe pas.

## 6. Questions pour Fx

Recommandee en premier. Aussi posees dans la boucle (Telegram). Reponses de Fx du 09/12 : 1 c, 2 b, 3 b, 4 b, 5 a
(detail dans `CHAINE-8.md`, elles font foi pour CE2).

1. Combien de presets principaux ?
   a. les 22 (15 esthetiques et 7 variantes) (recommande)
   b. 15, un par esthetique
   c. trois par esthetique (environ 45), quitte a laisser des presets sans source
2. L'ordre du curseur Morceau :
   a. le parcours par parente de la section 4 (recommande)
   b. par tempo croissant
   c. famille par famille, dans l'ordre du grand menu
3. Son et salsa : aucun patron de batterie de salsa dans la base.
   a. batterie coupee pour ce preset jusqu'a un patron (recommande)
   b. le patron bossa en attendant
   c. ajouter un patron cascara et clave en CE2
4. Gamme de la psytrance :
   a. phrygien, et phrygien dominant pour la Goa (sources : Charles) (recommande)
   b. ton mineur+ (fx-mineur-plus, ton mode perso) pour les deux
   c. eolien
5. Ou range CE2 le repertoire ?
   a. le garder dans `recettes/banque/`, embarque a part par le plugin (recommande : rien a changer dans la base)
   b. le deplacer dans `savoir/` avec son format dans le chargeur

## 7. Ecouter

`recettes/ecoute/mp3/ce1-repertoire.mp3`, 8 mesures par preset (12 pour le blues) : 0:00 classique, 0:21 folk, 0:42
country, 1:00 pop rock, 1:19 punk, 1:32 metal, 1:48 blues, 2:22 jazz, 2:38 jazz valse, 2:49 bossa, 3:06 salsa, 3:19 soul
et funk, 3:40 hip-hop, 4:03 trap, 4:19 reggae, 4:47 dub, 5:13 chillout, 5:36 house, 5:53 techno, 6:10 techno roulante,
6:27 goa, 6:43 psytrance.
Ce qu'il faut juger : est-ce que les roles d'un preset sonnent comme un seul groupe (basse et batterie ensemble, accords
dans le style) ; le passage d'un cran au suivant est-il progressif. Rendu sec (synthese simple), sans la forme : une
seule grille repetee.

## 8. Limites et suppositions

- SUPPOSE (liens I, source `claude-ce1`) : tonalites des presets (sauf Goa et psytrance), tempo du metal, du blues, de
  la jazz valse, de la bossa, de la salsa, de la country et du classique ; formes sans style dans la base ; batterie
  techno simple pour la Goa et la psytrance ; roles coupes ; arpege en triolets de la trap.
- La table Electro (Chordonomicon, etiquette Spotify de l'artiste) sert pour cinq esthetiques electroniques : leurs
  grilles sont mesurees sur "electro" au sens large, pas sur la psytrance ni la techno.
- La forme n'est pas dans le rendu (une recette n'a pas les parties du plugin) ; seul le blues joue ses 12 mesures.
- Les accords coupes (chillout, techno roulante, goa, psytrance) sont retires du MIDI apres l'export (canal 2), le moteur
  les exportant toujours.
- Mesure du critique sur les 22 extraits : de 1 a 13 avertissements de conduite des voix (blues 13 sur 12 mesures,
  pop rock 6, soul et funk 6, salsa 6), aucune erreur.
- Le test ne verifie pas les grilles (syntaxe, accords du mode) : le rendu par la ligne de commande les a verifiees (les
  22 passent). Il verifie les reglages, les tempos dans leur plage, les poids, les niveaux des liens.

## 9. Etape CE2 (09/12) : les reponses de Fx appliquees, la banque dans le plugin

Reponses de Fx (section 6) : 1 c, 2 b, 3 b, 4 b, 5 a. Ce qui a change dans le repertoire (`outils/donnees/repertoire_ce2.py`,
relancable sans effet) :

- 45 presets, trois par esthetique : 23 ajoutes (liens I, source `claude-ce2`, sauf ce que la base dit deja : motifs,
  patrons, jeux de basse, tempos d'Orphiq, d'Ableton, de Digital DJ Pool). 152 liens : 24 P, 72 C, 56 I.
- Crans par tempo croissant ; a tempo egal, l'ordre du grand menu (famille, puis tempo, puis nom).
- Son et salsa : batterie jouee, patron bossa en attendant un patron de salsa (champ `note` du preset).
- Psytrance et Goa en mineur+ (`fx-mineur-plus`) : grilles i i VI VII (psytrance), i i V V (Goa : le V majeur du mineur+
  remplace la couleur du phrygien dominant), i i i VI (dark psy, ajoute). Le mineur+ n'a pas de II : les grilles i II
  de CE1 ne s'y ecrivent pas.
- Blues (les trois) en 7 accords : I7 (4 mesures) IV (2) I7 (2) V7 IV I7 V7. Le cycle du plugin tient 8 accords au plus :
  le IV de la mesure 2 (quick change) est retire.
- Familles accentuees pour le grand menu (Caraibes, Electronique). Mib et Sib majeurs refuses par le moteur (armature en
  dieses) : la ballade jazz est en do, le ska en sol.

Le plugin (0.1.46) : voir FICHE.md, "Banque principale". Rendu : les 45 passent par la ligne de commande (grilles,
modes) et se posent dans le plugin (test `etapeCE2`).

| Cran | Preset | Famille | Tempo | Ton | Grille | Voix coupees |
|---|---|---|---|---|---|---|
| 1 | Blues lent (12/8) | Blues, jazz, soul, hip-hop | 60 (12/8) | Mi mixolydien | I7 / . / . / . / IV / . / I7 / . / V7 / IV / I7 / V7 | arpege, nappe |
| 2 | Ballade jazz | Blues, jazz, soul, hip-hop | 66 | Do ionien | I / vi7 / ii7 / V7 | arpege |
| 3 | Soul (6/8) | Blues, jazz, soul, hip-hop | 66 (6/8) | Do ionien | I / vi7 / IV / V7 | arpege |
| 4 | Prélude (arpèges) | Savant | 70 | Do ionien | I / ii7 / V7 / I | batterie, nappe, arpege |
| 5 | Metal lent (doom) | Chanson et guitares | 70 | Ré mineur-harmonique | i / i / VI / V | arpege |
| 6 | Ambient | Électronique | 70 | Fa lydien | I / I / II / II | batterie, accords |
| 7 | Ballade pop | Chanson et guitares | 72 | Ré ionien | I / V / vi / IV | - |
| 8 | Reggae (one drop) | Caraïbes et Amérique latine | 75 | Sol eolien | i / i / iv / iv | arpege, nappe |
| 9 | Lo-fi hip-hop | Blues, jazz, soul, hip-hop | 80 | Ré ionien | ii7 / V7 / I / vi7 | arpege, contrechant |
| 10 | Dub (steppers) | Caraïbes et Amérique latine | 80 | Sol eolien | i / i / VI / VI | arpege, contrechant |
| 11 | Trip-hop | Électronique | 85 | Do eolien | i / i / VI / VII | arpege, contrechant |
| 12 | Blues | Blues, jazz, soul, hip-hop | 90 | La mixolydien | I7 / . / . / . / IV / . / I7 / . / V7 / IV / I7 / V7 | arpege, nappe |
| 13 | Hip-hop (boom bap) | Blues, jazz, soul, hip-hop | 90 | Fa eolien | i7 / i7 / VI7 / VI7 | arpege, contrechant |
| 14 | Chillout et downtempo | Électronique | 90 | La dorien | i / i / v7 / v7 | accords |
| 15 | Reggaeton | Caraïbes et Amérique latine | 95 | Do# eolien | i / VI / III / VII | contrechant |
| 16 | Classique | Savant | 100 | Ré mineur-harmonique | i / iv / i / V | batterie, nappe, arpege |
| 17 | Folk | Chanson et guitares | 100 | Sol ionien | I / IV / I / V | nappe, arpege |
| 18 | Metal (6/8) | Chanson et guitares | 100 (6/8) | Mi eolien | i / VII / VI / VII | arpege |
| 19 | Soul et funk | Blues, jazz, soul, hip-hop | 100 | Mi dorien | i7 / IV7 / i7 / IV7 | arpege |
| 20 | Country (boom-chicka) | Chanson et guitares | 110 | La ionien | I / IV / V / I | arpege, nappe |
| 21 | Pop rock | Chanson et guitares | 110 | Do ionien | I / I / IV / V | arpege |
| 22 | Afrobeat | Blues, jazz, soul, hip-hop | 110 | Mi dorien | i7 / i7 / IV7 / IV7 | arpege, nappe |
| 23 | Pop synthé | Chanson et guitares | 118 | La eolien | i / VI / III / VII | - |
| 24 | Country (train) | Chanson et guitares | 120 | Sol ionien | I / V / I / IV | nappe, arpege |
| 25 | Blues rock | Blues, jazz, soul, hip-hop | 120 | Mi mixolydien | I7 / . / . / . / IV / . / I7 / . / V7 / IV / I7 / V7 | arpege, nappe |
| 26 | Deep house | Électronique | 120 | Fa dorien | i7 / i7 / iv7 / iv7 | contrechant, arpege |
| 27 | Dub techno | Électronique | 122 | Do eolien | i7 / i7 / i7 / i7 | melodie, contrechant, arpege |
| 28 | Electro (house) | Électronique | 124 | La eolien | i / i / VI / VI / III / III / VII / VII | contrechant |
| 29 | Bossa nova | Caraïbes et Amérique latine | 130 | Ré ionien | I / vi7 / ii7 / V7 | arpege, nappe |
| 30 | Techno | Électronique | 130 | La dorien | i / i / VII / VII | melodie, contrechant |
| 31 | Techno roulante | Électronique | 134 | Fa phrygien | i / i / i / i | melodie, contrechant, accords |
| 32 | Goa | Électronique | 135 | Mi fx-mineur-plus | i / i / V / V | accords |
| 33 | Metal | Chanson et guitares | 140 | Mi phrygien | i / i / VI / VI | arpege |
| 34 | Jazz | Blues, jazz, soul, hip-hop | 140 | Fa ionien | I / vi7 / ii7 / V7 | arpege, nappe |
| 35 | Trap | Blues, jazz, soul, hip-hop | 140 | Do# eolien | i7 / i7 / iv7 / iv7 | contrechant |
| 36 | Ska | Caraïbes et Amérique latine | 140 | Sol ionien | I / vi / IV / V | arpege, nappe |
| 37 | Psytrance | Électronique | 145 | Fa# fx-mineur-plus | i / i / VI / VII | accords, contrechant |
| 38 | Jazz valse | Blues, jazz, soul, hip-hop | 150 (3/4) | Si ionien | I / vi7 / ii7 / V7 | arpege, nappe |
| 39 | Dark psy | Électronique | 150 | Do# fx-mineur-plus | i / i / i / VI | accords, contrechant, nappe, melodie |
| 40 | Valse | Savant | 160 (3/4) | Sol ionien | I / V7 / V7 / I | batterie, arpege, nappe |
| 41 | Drum and bass | Électronique | 174 | Ré eolien | i / i / VI / VII | contrechant, arpege |
| 42 | Punk | Chanson et guitares | 175 | Mi ionien | I / V / I / IV | arpege, nappe, contrechant |
| 43 | Pop punk | Chanson et guitares | 180 | Ré ionien | I / V / vi / IV | arpege, nappe |
| 44 | Son et salsa (montuno) | Caraïbes et Amérique latine | 180 | Ré eolien | i7 / v7 / i7 / v7 | arpege, nappe |
| 45 | Hardcore | Chanson et guitares | 200 | Mi eolien | i / VI / VII / i | arpege, nappe, contrechant |
