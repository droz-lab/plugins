# CCB Shaper

Responsable : yoy. Plugin importe de la suite CCB : le depot CCB de yoy reste la reference (voir ../README.md).

## Etat

- v0.1.0 (Droz) : premier passage dans la chaine Droz. Code CCB compile tel quel avec JUCE 9.0.6 (CCB : JUCE 8.0.15).
  Habillage CCB garde ("importe_de": "CCB"). Codes VST3 d'origine gardes (fabricant Ccbx) : un projet qui utilise
  deja ce plugin le retrouve, et l'installeur Droz remplace le meme plugin.
- Tests communs : tous au vert. Tests CCB d'origine lances aussi par ctest (cible CCBShaper_tests_ccb).

## Ecarts avec le depot CCB (a reporter la-bas avant la prochaine recopie)

- `shared/util/WindowSize.h` : la hauteur de fenetre sauvegardee avec le gabarit actuel est relue telle quelle
  (test commun "interface").

## Decisions et lecons

- Compilation par `plugin.cmake` (pas le CMakeLists.txt de CCB) : voir ccb-granular/NOTES.md.
