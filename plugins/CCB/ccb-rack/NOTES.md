# CCB Rack

Responsable : yoy. Plugin importe de la suite CCB : le depot CCB de yoy reste la reference (voir ../README.md).

## Etat

- v0.1.0 (Droz) : premier passage dans la chaine Droz. Code CCB compile tel quel avec JUCE 9.0.6 (CCB : JUCE 8.0.15).
  Habillage CCB garde ("importe_de": "CCB"). Codes VST3 d'origine gardes (fabricant Ccbx) : un projet qui utilise
  deja ce plugin le retrouve, et l'installeur Droz remplace le meme plugin.
- Tests communs : tous au vert. Tests CCB d'origine lances aussi par ctest (cible CCBRack_tests_ccb).

## Ecarts avec le depot CCB (a reporter la-bas avant la prochaine recopie)

- `plugins/CCBRack/src/PluginProcessor.cpp` : hauteur de fenetre relue telle quelle (test commun "interface").
- `shared/dsp/NoiseProcessor.*` : porte de silence optionnelle (`setSilenceGate`), activee par `shared/rack/RackEngine.cpp`
  seulement. Entree sous -80 dBFS pendant 0,3 s : le bruit (vinyle, hiss...) s'eteint en 0,6 s, et revient en 2 ms quand
  le son reprend. Pendant le jeu, rien ne change. Coupee par defaut : le module Noise seul garde son comportement
  (Env Amount -100 % remplit les silences), et ses tests CCB passent toujours.
- `shared/dsp/DelayProcessor.*` : le souffle (Age) est dose par le son qui circule dans le delay (plein au-dessus de
  -60 dBFS) : il s'eteint avec les echos.

## Decisions et lecons

- 07/12/2026 : le Rack ne revenait pas au silence (test commun "silence") : vinyle du module Noise a -30 dB et souffle
  du Delay tournaient sans fin, meme sans son. Decision de yoy : le bruit suit le son (porte de silence), plutot que
  le garder ou couper Noise par defaut.
- Compilation par `plugin.cmake` (pas le CMakeLists.txt de CCB) : voir ccb-granular/NOTES.md.
