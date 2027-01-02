# Fiche : Canopee

Nom affiché : Canopée. Décidé par Fx le 31/12/2026 (`carnet/fx/2026-12-31-famille-vegetale.md`) : un seul plugin
d'effets, un arbre par effet, d'abord dans Humus (0.10.0), puis seul.

## Intention

Donner à n'importe quelle piste huit effets dosés d'un coup : on choisit un style et la voix que joue la piste. Les queues
s'écartent du kick. Et, depuis la 0.2.0, jouer avec un morceau entier : en DJ dans Ableton ou un autre logiciel qui accueille
des VST, un geste par effet, rien au repos, tout se relâche d'un coup.

Deux modes, demandés par Fx le 31/12/2026 (maquette acceptée le même jour) :

- **Piste** : le rôle, les presets, les huit doses, les réglages fins de l'arbre choisi.
- **Mix** : un gros potard par effet, « Tenir » pour un coup bref, « Tout relâcher ». Les réglages fins sont déjà choisis.

## References d'ecoute

- Les effets de Humus 0.10.0 : le même moteur, donc le même son à réglages égaux.
- Valhalla VintageVerb et Delay : peu de réglages, chacun s'entend. Pas leur variété d'algorithmes.
- Kickstart : la pompe en un geste. Pas de dessin de courbe.
- Les effets d'une table de DJ : le filtre à un seul potard, la boucle qui raccourcit. Pas d'écran de choix en jouant.

## Signal

- Entrée stéréo ou mono -> chêne (saturation) -> érable (bitcrush) -> hêtre (filtre) -> tremble (chœur, trémolo ou phaser)
  -> bouleau (découpe) -> ginkgo (répétition) -> son direct.
- Le son direct nourrit le saule (délai calé au tempo) et le séquoia (réverbe) ; le saule nourrit aussi un peu le séquoia.
- Mix, « Grave protégé » : le son est coupé en deux à 160 Hz (24 dB par octave). Le grave passe à côté des arbres et de la
  pompe ; seul le hêtre le traite aussi, puisqu'il sert à l'enlever.
- Mix, « Volume compensé » : le morceau garde la force qu'il avait en entrant (de -6 à +3 dB, en une demi-seconde environ).
- Pompe : baisse les queues, ou tout le son, à chaque kick reçu par Boson, ou à chaque temps.
- Espace : l'entrée du saule et du séquoia ensemble. Une montée de Cosmogony l'ouvre encore, jusqu'au double.
- Sortie : son et queues, ou queues seules (piste de retour) -> volume.
- Latence annoncée : zéro. Pas de MIDI, pas de sidechain audio.
- Moteur, doses et liste des presets : ceux de Humus, par leur chemin (`plugins/humus/src`).

## Reglages en facade

Tout sur un écran : huit branches, une dose sous chacune ; dessous, l'arbre choisi, la pompe, l'espace et la sortie. Vingt
identifiants sont ceux de Humus. Le tableau donne les huit doses du mode Piste.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| chene_dose | Chêne | 0 à 100 % | 0 % | de propre à saturé, à niveau à peu près égal |
| erable_dose | Érable | 0 à 100 % | 0 % | combien du son broyé remplace le son |
| hetre_dose | Hêtre | -100 à 100 % | 0 % | à gauche les aigus partent, à droite le grave part, au milieu rien |
| tremble_dose | Tremble | 0 à 100 % | 0 % | la profondeur du mouvement |
| bouleau_dose | Bouleau | 0 à 100 % | 0 % | la profondeur des creux |
| ginkgo_dose | Ginkgo | 0 à 100 % | 0 % | combien de la répétition remplace le son |
| saule_dose | Saule | 0 à 100 % | 0 % | combien de son entre dans le délai |
| sequoia_dose | Séquoia | 0 à 100 % | 0 % | combien de son entre dans la réverbe |

Ce qui touche tout :

- `mode`, Mode : Piste, Mix (Piste).
- `role`, Rôle : les 8 voix de Compost, Libre (Libre). Ce qui entre dans les queues (une basse garde son grave sec) et le
  dosage du style. Mode Piste.
- `pompe_dose`, Pompe : 0 à 100 % (0 %). De combien le son baisse au kick.
- `m_espace`, Espace : 0 à 100 % (50 %). Les queues ensemble : rien, telles quelles, le double.
- `volume`, Volume : -60 à 6 dB (0 dB). Le niveau de sortie.

Mode Mix, tout à zéro au repos :

- `mix_chene`, `mix_erable`, `mix_tremble`, `mix_bouleau`, `mix_ginkgo`, `mix_saule`, `mix_sequoia`, `mix_pompe` : 0 à 100 %
  (0 %) ; `mix_hetre` : -100 à 100 % (0 %). Un geste par effet. Ginkgo : la boucle passe de la noire à la triple croche.
- `tenir_chene` et les sept autres `tenir_...` : l'effet à fond tant qu'on appuie. S'assignent à des pads qui envoient un CC momentané ; dans
  Live, un pad en mode note tient au premier appui et relâche au suivant (à vérifier dans Live).
- `relacher`, Tout relâcher : le morceau est rendu aussitôt, les potards reviennent à zéro et le bouton remonte seul. Les
  queues finissent seules.
- `grave_protege`, Grave protégé (allumé) ; `volume_compense`, Volume compensé (allumé).

Autour de chaque dose, les réglages fins (identifiant, nom, plage, défaut entre parenthèses) :

- `chene_couleur`, Couleur : 0 à 100 % (50 %). La saturation porte sur le grave ou sur l'aigu.
- `chene_type`, Écorce : Chaude, Dure, Repliée (Chaude). Lampe, crêtes écrasées, onde repliée.
- `erable_type`, Sorte : Bits, Cadence, Radio (Bits). Le volume par marches, le temps par marches, une petite enceinte.
- `erable_finesse`, Finesse : 0 à 100 % (60 %). De grosses marches à fines.
- `erable_couleur`, Couleur : 0 à 100 % (50 %). Sombre ou clair.
- `hetre_type`, Sorte : Doux, Résonant, Voyelle (Doux). 12 ou 24 dB par octave, ou une bouche de « ou » à « i ».
- `hetre_resonance`, Résonance : 0 à 100 % (30 %). Ce qui ressort à l'endroit de la coupure.
- `hetre_balayage`, Balayage : 0 à 100 % (0 %). Le filtre va et vient tout seul.
- `hetre_pas`, Vitesse : 1 mesure à 1/32 (1 mesure). La durée d'un aller-retour.
- `tremble_vitesse`, Vitesse : 0,05 à 10 Hz (0,6 Hz). Du flottement lent au tremblement.
- `tremble_pas`, Vitesse (trémolo) : 1 mesure à 1/32 (1/8). La durée d'un battement.
- `tremble_type`, Sorte : Chœur, Trémolo, Phaser (Chœur). Des copies autour du son, le volume qui bat, des creux qui passent.
- `bouleau_type`, Motif : Droit, Galop, Libre (Droit). Un pas sur deux, trois sur quatre, ou ses seize pas.
- `bouleau_motif`, Seize pas : le motif Libre, en un nombre (le bit 0 est le premier pas). Un clic sur un pas passe en Libre.
- `bouleau_longueur`, Longueur : 5 à 100 % (55 %). La part ouverte de chaque pas.
- `bouleau_pente`, Pente : 0 à 100 % (20 %). Des bords nets ou arrondis.
- `bouleau_pas`, Pas : 1 mesure à 1/32 (1/16). La durée d'un pas.
- `ginkgo_type`, Sorte : Boucle, Grains, Gel (Boucle). Le dernier quart de chaque mesure répète ce qui précède ; des éclats
  dispersés ; un instant figé en nappe, renouvelé à chaque durée.
- `ginkgo_pas`, Durée : 1 mesure à 1/32 (1/8). La longueur de ce qui se répète.
- `ginkgo_chute`, Chute : 0 à 100 % (30 %). Les répétitions faiblissent plus ou moins vite.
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

Presets : les 61 de Compost et Acid, dosés pour chaque rôle. Un preset pose les réglages des huit arbres et de la
pompe ; il laisse le rôle, Espace, Sortie, Volume et tout le mode Mix. Les quatre premiers arbres ont les doses de Humus ; les
quatre autres ne servent que là où le style les appelle, jamais sur la basse. « Avant » rend les réglages précédents, retouches comprises. Un preset non
retouché suit le rôle quand on en choisit un autre dans la fenêtre ; un rôle automatisé dans Live ne touche pas aux doses.
Rôle Libre : le dosage des voix solistes.

Rôle au départ : lu dans le nom de la piste (« Basse acide », « Pad », « Drums »), tant qu'il est sur Libre. Le premier nom reconnu
compte, renommer ensuite la piste ne change plus rien.

## Cas limites

- Fenêtre : ramenée à l'ouverture si elle dépasse l'écran, barre des tâches et barre de titre comptées ; le projet garde sa taille pour un écran plus grand. Barre d'espace : lance ou arrête la lecture de Live (Windows).
- Silence en entree, puis reprise du son : les queues finissent, puis silence exact et presque plus de calcul.
- Niveau d'entree a 0 dBFS, reglages au maximum : la sortie des effets s'arrondit à 0 dBFS, à partir de -2 dB en Piste et de
  -0,5 dB en Mix (un morceau masterisé est déjà fort). Volume au-dessus de 0 dB : à
  la charge de la personne. Toutes les doses à zéro : le son n'est pas touché, même au-dessus de 0 dBFS.
- Transport arrete, boucle, saut de position, changement de tempo : le délai suit le tempo sans claquer. Au saut, les
  kicks notés sont oubliés. À l'arrêt, « Chaque temps » ne pompe pas.
- Automation rapide d'un reglage : lissée ; un changement de sorte fond en quelques millisecondes.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : même rendu quelle que soit la taille de bloc. En mono, les deux
  voies du moteur se moyennent : le ping-pong devient un délai simple.
- Boson absent, ou aucun kick : tout marche, la pompe sur « Kick » ne fait rien et l'écran dit « pas de kick ».
- Compost et Cosmogony ensemble : Compost passe devant. Un kick de Compost fait taire les autres pendant 8 secondes.
- Plugin désactivé : le son passe tel quel, les queues finissent en silence et ne ressortent pas au réveil.
- Projet de la 0.1.0 : il se rouvre avec le même son, les nouveaux effets à zéro. Reposer le preset les apporte.
- Mode Mix : le rôle, « Queues seules » et les doses du mode Piste ne comptent pas. Passer d'un mode à l'autre fond.
- Boucle tenue et plus rien à l'entrée : elle continue huit secondes, puis se tait. Tenue avant le premier son, ou
  pendant un silence : le son passe, et elle l'attrape une fois qu'il a joué une durée entière. Un tempo qui tremble ne la
  bouge pas. Au-delà de trois secondes, la durée se divise par deux.
- Entrée non finie : remplacée par du silence.

## Qualite attendue

- Repliement : la saturation est suréchantillonnée dans le moteur (moins de -45 dB sous la note, test `humus_canopee`).
- Charge : environ 3 % d'un cœur les huit allumés, contre 2,4 % pour les quatre premiers ; presque rien au repos
  (`canopee_arbres_tests charge`). Un effet à zéro ne calcule pas. Latence nulle.
- Grave protégé : 50 Hz à moins de 1 dB de son niveau, chaque effet à fond (sauf le hêtre).
- Position neutre : le signal ressort identique au bit près (test `canopee_plugin`).

## Comment on verifie

- `humus_canopee` : les quatre premiers effets. `canopee_arbres` : les quatre autres et le mode Mix. `canopee_plugin` : rôle deviné, presets, « Avant », état, piste de retour, kick
  par Boson, priorité de Compost, écran.
- Dans Live, par Fx : sur une piste audio nommée « Nappe », style Techno, avec un Humus Batterie dans le projet : la nappe
  se creuse au kick. Sur un retour, « Queues seules », style Dub : seules les répétitions sortent.

## Hors perimetre

- Les huit effets dans Humus : il garde les siens, pour rester léger sur huit pistes.
- Rekordbox : il n'accueille pas de VST. Fx mixe dans Ableton ou un autre hôte.
- Suivre tout seul le preset de Compost : un effet posé après un instrument ne reçoit pas son MIDI. À faire ensuite, avec
  un cadenas.
- Les Ondes et les liens de Humus, un sidechain audio, Floraison (l'ouverture au drop).

## Questions ouvertes

- SUPPOSE : Compost passe devant Cosmogony quand les deux sont là.
- SUPPOSE : posé sur une piste, Canopée ne change rien tant qu'aucun style n'est choisi.
- SUPPOSE : en Mix, les réglages fins sont fixes ; on verra à l'usage si l'un d'eux manque.
- SUPPOSE : quand il suivra Compost, le preset passera par Humus et Boson.
