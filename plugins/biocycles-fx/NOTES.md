# Droz Biocycles FX

Responsable : zomban

## But

Biocycles en effet, pour l'utiliser sur n'importe quelle piste : le son de la piste traverse une chaine d'effets VST3
chargee dedans, pilotee par les courbes de Biocycles.

## Etat

- 27/12, 0.18.1 : suit Biocycles 0.18.1 (plugins a sorties separees dans la chaine).
- 25/12, 0.16.0 (Zomban) : pilotable depuis TouchOSC par Cosmogony 0.11 (`droz/telecommande.h`). Mêmes sources que Biocycles ; les deux partagent les places bio1 à bio8 de la tablette.
- v0.9.1 (2026-12-11) : premiere version. Aucune source propre : `plugin.cmake` compile `plugins/courbes/src` avec
  `BIOCYCLES_FX=1` (voir `Variante.h`). Entree audio, sortie de la chaine a la place du son d'origine, son tel quel sans
  chaine. Meme numero de version que Biocycles pour dire qu'ils vont ensemble.

- v0.9.2 (2026-12-11) : suit Biocycles 0.9.2 (memes sources).
- v0.11.0 (2026-12-12) : suit Biocycles 0.11.0 (16 memoires par Galaxie, snapshots de Cosmogony).
- v0.12.0 (2026-12-12) : comme Biocycles 0.12 (looper de Cosmogony), se présente comme « Biocycles FX ».
  Potard par courbe (bouclable dans Cosmogony) inclus.

- 0.14.0 (2026-12-21) : suit l'Orbiter de la même piste (code commun avec Biocycles, voir plugins/courbes/NOTES.md).

- 0.15.0 (2026-12-24) : suit Biocycles 0.15.0 (interface de la série du live, notes de commande, grands réglages vus par Cosmogony).

## Decisions et lecons

- 2026-12-09/11 : Zomban choisit un deuxieme plugin plutot que de transformer Biocycles en effet : l'instrument garde
  la Sortie CC pour Ableton (un effet audio ne sort pas de MIDI dans Ableton).
- Une correction de Biocycles se fait dans `plugins/courbes/src` et vaut pour les deux. Tester les deux avant de fusionner.
- 0.17.0 (26/12) : même code que Biocycles 0.17.0 (courbes partagées avec l'Orbiter de la piste, case « Courbes d'Orbiter »).
- 0.19.0 (02/01/2027) : même code que Biocycles 0.19.0 (courbes relatives au potard, courbes qui pilotent une autre courbe).
