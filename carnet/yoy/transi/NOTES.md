# Droz Transi : notes

Responsable : yoy.

## Etat

- 29/12/2026 : fiche et maquette. Pas de code de plugin.

## Decisions (yoy, 29/12/2026)

- Outil de sound design, bounce puis replace a la main. N'importe quelle note lance.
- Fenetre de 1 a 16 mesures, avant et apres separes par la ligne centrale. 3 lanes au depart, 10 au plus.
- Synthe = un wavetable d'IDGems Synth + un module Noise. yoy donne son accord pour copier ce code dans le depot Droz.
- Fit et Fit 1/2 (jusqu'a la ligne centrale). Etirer ne change pas la hauteur, bouton Tape pour l'effet bande.
- Effets de lane reordonnables, avec distorsion et multibande en plus. Master reordonnable et automatisable.
- Liens : une courbe maitresse, minimum, maximum et sens par reglage lie.
- Random du preset en cours, avec une jauge, qui garde la coherence de la transition.
- Retenu en plus : lanes repliables, formes pretes, WAV a glisser, Passage (Doppler). Le reste est refuse (voir la fiche).

## Ou sont les moteurs

- Wavetable et bruits : depot `YoY-coder/IDGems-Synth-Plugin`, branche `claude/new-session-e4hvrf` (pas sur `main`),
  `Source/Synth/Wavetable.*`, `Oscillator.h`, `NoiseGen.h`.
- Granulaire : `plugins/CCB/ccb-granular/shared/dsp/granular`. Attention, le moteur est ecrit pour 3 lanes et 16 voix.
- Effets : `plugins/CCB/ccb-rack/shared/dsp`, a utiliser par leur chemin (comme `plugins/snare/plugin.cmake`).

## Pourquoi ici et pas dans plugins/

Un dossier avec le squelette (un gain) serait compile et propose en essai sous le nom Droz Transi. On le cree quand le son
commence.

## Maquette

`maquette/index.html`, a ouvrir dans un navigateur (double-clic, Internet seulement pour les polices). Elle joue un son
d'esquisse (`transi-dsp.js`, ecrit pour la maquette) : il sert a juger les courbes, pas la qualite des modules CCB.
Controles : `node maquette/test.js` (son, random, Fit). L'interface a ete essayee geste par geste dans un navigateur, et
regardee en capture, telephone compris. Le son n'a ete juge que par mesures face aux references de yoy, pas a l'oreille.
Un sample charge dans la maquette est a recharger a la prochaine ouverture.
