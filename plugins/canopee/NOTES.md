# Canopee

Responsable : fx

## But

Huit effets sur n'importe quelle piste, ou sur un morceau entier : un arbre par effet, dosés par style et par voix, avec une pompe qui suit
le kick du live. Fiche : `FICHE.md`.

## Etat

- v0.3.2 (02/01/2027) : le style « Psy groovy (offbeat) » s'appelle « Psy groovy », comme dans Compost et Humus. Aucun son changé.
- v0.3.1 (02/01/2027) : la fenêtre tient dans l'écran, barre des tâches et barre de titre comptées (une fenêtre trop grande est ramenée à l'ouverture, minimum à la
  moitié de la page), et la barre d'espace lance ou arrête la lecture de Live (`droz/fenetre.h`, PR `commun:` 482). Même son. L'espace n'est pas encore essayé dans Live.
- v0.3.0 (01/01/2027) : doses par preset recalées sur 278 morceaux de Fx : queues plus courtes en Psychill, Chillgressive, Psybient, Ambient,
  Post-rock et Dub techno (Chillout suit ses voisins, sans morceau mesuré), un peu plus de séquoia sur les solos en Forest et Dark psy, échos à la noire en Acidcore et à la croche en Deep house. Mêmes réglages, même fenêtre.
  Doses partagées avec Humus 0.14.0 (`plugins/humus/src/canopee/Dosages.h`). Pas encore écouté par Fx.
- v0.2.1 (31/12/2026) : corrigé : après la fermeture, Live pouvait rester en mémoire et occuper un cœur (logo de l'en-tête, PR `commun:` 468, docs/PIEGES.md).
  Même son, même fenêtre. Pas encore essayé dans Live.
- v0.2.0 (31/12/2026) : huit effets et deux modes, Piste et Mix. Maquette acceptée par Fx avant le code. Pas encore essayé
  dans Live.
- v0.1.0 (31/12/2026) : première version. Moteur, doses et presets de Humus 0.10.0, rôle deviné au nom de la piste, piste
  de retour, écran à quatre branches d'herbier. Pas encore essayé dans Live.

## Decisions et lecons

- Rien n'est copié de Humus : `plugin.cmake` ajoute `plugins/humus/src` aux chemins. Partagés : `canopee/` (moteur,
  `Dosages.h`, `Live.h` pour Boson), `EffetsParametres.h` (les vingt réglages), `Presets.h` (la liste des presets). Une
  retouche là change les deux plugins et relance leurs tests ; une correction n'arrive chez les gens qu'à la version
  suivante de chacun.
- `Reglages::direct` et `Prises` sont nés ici. Humus ne s'en sert pas : son rendu n'a pas changé.
- Preset neutre au départ : poser un effet sur une piste ne doit pas changer un mix sans qu'on l'ait demandé.
- L'écran montre ce que chaque arbre AJOUTE (sortie moins entrée pour le chêne et le tremble, la queue pour les deux
  autres) : une dose à zéro laisse la branche sombre. Le son complet aurait éclairé les quatre pareil.
- « Queues seules » coupe le son direct à la sortie : le chêne et le tremble colorent encore ce qui entre dans les queues.
- Relecture par un second agent avant la PR : rien de bloquant. Corrigé : un rôle posé par l'hôte pouvait être écrasé par le
  nom de la piste ; « Avant » survivait au chargement d'un autre état ; les queues figées ressortaient après une
  désactivation. Laissé, écrit dans la fiche : un rôle automatisé ne redose pas le preset.
- 0 dB peut arriver du réglage à un millionième près selon le compilateur : le gain se calcule au centième de dB, sinon le
  son ne ressort plus au bit près (vu sur le Linux du dépôt, pas en local).
- 31/12/2026 : compilé avec `-ffp-contract=off`, comme Snare et Drum Sequencer. Sur la machine Linux des contrôles, le
  compilateur fusionnait multiplications et additions : un potard à -100/+100 posé au milieu se lisait 0,0000015 au lieu
  de 0, et les effets à zéro n'étaient plus muets au bit près. Windows n'est pas concerné.

## Les jeunes arbres et le mode Mix

- `plugins/humus/src/canopee/JeunesArbres.h` : érable, hêtre, bouleau, ginkgo, le grave protégé, le volume compensé. `Canopee`
  les prend par `greffer` ; Humus ne le fait pas, et son son n'a pas bougé d'un bit (test `canopee_arbres`).
- `src/Huit.h` : leurs paramètres, leurs doses par preset, et `Mix::reglages`, qui traduit un geste en réglages complets. Pour
  changer la couleur d'un effet en Mix, c'est là.
- Grave protégé : essayé d'abord en retirant au grave ce que l'effet avait changé (un seul filtre) ; à 50 Hz il restait des
  écarts de 4 dB pendant une boucle courte. Un vrai partage Linkwitz-Riley tient à 0,2 dB, pour un peu plus de calcul.
- Ginkgo écoute toujours, même éteint : « Tenir » attrape ce qui a DÉJÀ sonné. La prise est copiée au moment du clic (au
  moins un temps, trois secondes au plus). Une prise muette ne se tient pas : le son passe et il réessaie.
- En Piste, une boucle tenue sans fin n'aurait aucun sens : elle revient au dernier quart de chaque mesure.
- Le hêtre et le bouleau enlèvent du son : leur branche montre ce qui PASSE, pas la différence. Le filtre fermé ne laisse
  donc que le bas de la branche éclairé.
- Relecture par un second agent avant la PR. Corrigé : la boucle tenue pouvait se prendre sur du silence et remplacer le
  morceau ; un clic à chaque tour quand on tenait le ginkgo juste après un autre effet (sa mémoire passait du son brut à la
  bande haute) ; elle sautait à chaque tremblement du tempo ; le volume compensé baissait les queues et gardait le gain de
  l'effet d'avant ; « Tout relâcher » pouvait rester enfoncé ; la prise coûtait trop d'un coup à 192 kHz. Laissé : un appui
  venu de l'hôte prévient l'interface par un message JUCE depuis le fil audio, comme les liens de paramètres de JUCE.
- Les seize pas tiennent dans un seul paramètre entier : seize interrupteurs auraient noyé la liste d'automation.
- Chaque branche analyse son son quinze fois par seconde au lieu de trente, la moitié des arbres à la fois.

## Les arbres

- Herbier du Smithsonian (National Museum of Natural History), domaine public (CC0) : chêne *Quercus alba* NMNH-03403121,
  tremble *Populus tremuloides* NMNH-03422481, saule pleureur *Salix babylonica* NMNH-00868217, séquoia *Sequoia
  sempervirens* NMNH-02068684, érable *Acer circinatum* NMNH-01302913, hêtre *Fagus grandifolia* NMNH-03399960, bouleau
  *Betula nigra* NMNH-03396155, ginkgo *Ginkgo biloba* NMNH-00057356.
- Retouches : détourage par la clarté, bandes de papier effacées, étiquettes et tampons retirés, saule redressé de
  20 degrés. Aucune feuille dessinée ni générée.
- `arbres/*.png` (600 x 720) : gris = clarté de la planche, transparence = forme. `Arbre` les met à la taille des points de
  l'écran une fois par taille de fenêtre, puis colore chaque ligne selon sa bande (grave en bas, aigu en haut) et chaque
  moitié selon sa voie.
- Les trois teintes viennent de la plante de Humus : même écart à la charte, à écrire dans `docs/HABILLAGE.md` avec elle.

## Captures

`Canopee_plugin_tests captures <dossier>` : l'écran au repos, en train de jouer, la grille ouverte, le bouleau choisi, le mode Mix.
