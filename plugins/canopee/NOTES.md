# Canopee

Responsable : fx

## But

Les effets de Humus sur n'importe quelle piste : un arbre par effet, dosés par style et par voix, avec une pompe qui suit
le kick du live. Fiche : `FICHE.md`.

## Etat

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

## Les arbres

- Herbier du Smithsonian (National Museum of Natural History), domaine public (CC0) : chêne *Quercus alba* NMNH-03403121,
  tremble *Populus tremuloides* NMNH-03422481, saule pleureur *Salix babylonica* NMNH-00868217, séquoia *Sequoia
  sempervirens* NMNH-02068684.
- Retouches : détourage par la clarté, bandes de papier effacées, étiquettes et tampons retirés, saule redressé de
  20 degrés. Aucune feuille dessinée ni générée.
- `arbres/*.png` (600 x 720) : gris = clarté de la planche, transparence = forme. `Arbre` les met à la taille des points de
  l'écran une fois par taille de fenêtre, puis colore chaque ligne selon sa bande (grave en bas, aigu en haut) et chaque
  moitié selon sa voie.
- Les trois teintes viennent de la plante de Humus : même écart à la charte, à écrire dans `docs/HABILLAGE.md` avec elle.

## Captures

`Canopee_plugin_tests captures <dossier>` : l'écran au repos, en train de jouer, et la grille ouverte.
