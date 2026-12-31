# Fiche : Canopee

Nom affiché : Canopée. Décidé par Fx le 31/12/2026 (`carnet/fx/2026-12-31-famille-vegetale.md`) : un seul plugin
d'effets, un arbre par effet, d'abord dans Humus (0.10.0), puis seul.

## Intention

Donner à n'importe quelle piste les effets de Humus : un son d'instrument, une voix, un autre synthé. On choisit un style
et la voix que joue la piste, et la saturation, le mouvement, le délai et la réverbe sont dosés d'un coup. Les queues
s'écartent du kick. Pour la compo et le live.

## References d'ecoute

- Les effets de Humus 0.10.0 : le même moteur, donc le même son à réglages égaux.
- Valhalla VintageVerb et Delay : peu de réglages, chacun s'entend. Pas leur variété d'algorithmes.
- Kickstart : la pompe en un geste. Pas de dessin de courbe.

## Signal

- Entrée stéréo ou mono -> chêne (saturation) -> tremble (chœur, trémolo ou phaser) -> son direct.
- Le son direct nourrit le saule (délai calé au tempo) et le séquoia (réverbe) ; le saule nourrit aussi un peu le séquoia.
- Pompe : baisse les queues, ou tout le son, à chaque kick reçu par Boson, ou à chaque temps.
- Espace : l'entrée du saule et du séquoia ensemble. Une montée de Cosmogony l'ouvre encore, jusqu'au double.
- Sortie : son et queues, ou queues seules (piste de retour) -> volume.
- Latence annoncée : zéro. Pas de MIDI, pas de sidechain audio.
- Moteur, doses et liste des presets : ceux de Humus, par leur chemin (`plugins/humus/src`).

## Reglages en facade

Tout sur un écran : un arbre par colonne, la pompe, l'espace et la sortie dessous. Vingt identifiants sont ceux de Humus.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| role | Rôle | 8 voix de Compost, Libre | Libre | ce qui entre dans les queues : une basse garde son grave sec ; et le dosage du style |
| chene_dose | Chêne | 0 à 100 % | 0 % | de propre à saturé, à niveau à peu près égal |
| tremble_dose | Tremble | 0 à 100 % | 0 % | la profondeur du mouvement |
| saule_dose | Saule | 0 à 100 % | 0 % | combien de son entre dans le délai |
| sequoia_dose | Séquoia | 0 à 100 % | 0 % | combien de son entre dans la réverbe |
| pompe_dose | Pompe | 0 à 100 % | 0 % | de combien le son baisse au kick |
| m_espace | Espace | 0 à 100 % | 50 % | les queues ensemble : rien, telles quelles, le double |
| volume | Volume | -60 à 6 dB | 0 dB | le niveau de sortie |

Autour de chaque dose, les réglages fins (identifiant, nom, plage, défaut entre parenthèses) :

- `chene_couleur`, Couleur : 0 à 100 % (50 %). La saturation porte sur le grave ou sur l'aigu.
- `chene_type`, Écorce : Chaude, Dure, Repliée (Chaude). Lampe, crêtes écrasées, onde repliée.
- `tremble_vitesse`, Vitesse : 0,05 à 10 Hz (0,6 Hz). Du flottement lent au tremblement.
- `tremble_pas`, Vitesse (trémolo) : 1 mesure à 1/32 (1/8). La durée d'un battement.
- `tremble_type`, Sorte : Chœur, Trémolo, Phaser (Chœur). Des copies autour du son, le volume qui bat, des creux qui passent.
- `saule_pas`, Temps : 1 mesure à 1/32 (1/8 pointée). L'écart entre deux répétitions.
- `saule_retours`, Retours : 0 à 100 % (40 %). D'une répétition à presque sans fin.
- `saule_couleur`, Couleur : 0 à 100 % (50 %). Répétitions sombres ou claires.
- `saule_type`, Sorte : Ping-pong, Stéréo, Bande (Ping-pong). D'un côté à l'autre, sur place, écho de dub.
- `sequoia_taille`, Taille : 0 à 100 % (50 %). De la petite pièce à l'immense.
- `sequoia_couleur`, Couleur : 0 à 100 % (50 %). Queue sombre ou claire.
- `sequoia_recul`, Recul : 0 à 200 ms (20 ms). Le silence avant la réverbe.
- `pompe_retour`, Retour : 0,125 à 2 temps (0,5 temps). Le temps que met le son à revenir.
- `pompe_sur`, Suit : Kick, Chaque temps (Kick). Ce qui déclenche la pompe.
- `pompe_cible`, Baisse : Queues, Tout (Queues). Le son direct reste entier, ou pompe aussi.
- `sortie`, Sortie : Son et queues, Queues seules (Son et queues). Sur la piste, ou sur un retour.

Presets : les 61 de Compost et Acid, dosés pour chaque rôle. Un preset pose les vingt réglages des arbres et de la pompe ;
il laisse le rôle, Espace, Sortie et Volume. « Avant » rend les réglages précédents, retouches comprises. Un preset non
retouché suit le rôle quand on en choisit un autre dans la fenêtre ; un rôle automatisé dans Live ne touche pas aux doses.
Rôle Libre : le dosage des voix solistes.

Rôle au départ : lu dans le nom de la piste (« Basse acide », « Pad », « Drums »), tant qu'il est sur Libre. Le premier nom reconnu
compte, renommer ensuite la piste ne change plus rien.

## Cas limites

- Silence en entree, puis reprise du son : les queues finissent, puis silence exact et presque plus de calcul.
- Niveau d'entree a 0 dBFS, reglages au maximum : la sortie des effets s'arrondit à 0 dBFS. Volume au-dessus de 0 dB : à
  la charge de la personne. Toutes les doses à zéro : le son n'est pas touché, même au-dessus de 0 dBFS.
- Transport arrete, boucle, saut de position, changement de tempo : le délai suit le tempo sans claquer. Au saut, les
  kicks notés sont oubliés. À l'arrêt, « Chaque temps » ne pompe pas.
- Automation rapide d'un reglage : lissée ; un changement de sorte fond en quelques millisecondes.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : même rendu quelle que soit la taille de bloc. En mono, les deux
  voies du moteur se moyennent : le ping-pong devient un délai simple.
- Boson absent, ou aucun kick : tout marche, la pompe sur « Kick » ne fait rien et l'écran dit « pas de kick ».
- Compost et Cosmogony ensemble : Compost passe devant. Un kick de Compost fait taire les autres pendant 8 secondes.
- Plugin désactivé : le son passe tel quel, les queues finissent en silence et ne ressortent pas au réveil.
- Entrée non finie : remplacée par du silence.

## Qualite attendue

- Repliement : la saturation est suréchantillonnée dans le moteur (moins de -45 dB sous la note, test `humus_canopee`).
- Charge : environ 2 % d'un cœur tout allumé. Latence nulle.
- Position neutre : le signal ressort identique au bit près (test `canopee_plugin`).

## Comment on verifie

- `humus_canopee` : les effets eux-mêmes. `canopee_plugin` : rôle deviné, presets, « Avant », état, piste de retour, kick
  par Boson, priorité de Compost, écran.
- Dans Live, par Fx : sur une piste audio nommée « Nappe », style Techno, avec un Humus Batterie dans le projet : la nappe
  se creuse au kick. Sur un retour, « Queues seules », style Dub : seules les répétitions sortent.

## Hors perimetre

- Suivre tout seul le preset de Compost : un effet posé après un instrument ne reçoit pas son MIDI. À faire ensuite, avec
  un cadenas.
- Les Ondes et les liens de Humus, un sidechain audio, d'autres arbres, Floraison (l'ouverture au drop).

## Questions ouvertes

- SUPPOSE : Compost passe devant Cosmogony quand les deux sont là.
- SUPPOSE : posé sur une piste, Canopée ne change rien tant qu'aucun style n'est choisi.
- SUPPOSE : quand il suivra Compost, le preset passera par Humus et Boson.
