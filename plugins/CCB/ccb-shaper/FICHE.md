# Fiche : CCB Shaper

<!-- Plugin importe de la suite CCB (yoy). Reference complete : standalone/CCBShaper/SPEC.md et README.md.
Fiche ecrite a partir de ce que le plugin fait deja (v0.2 du depot CCB). -->

## Intention

Shaper de volume rythmique, cale au tempo : on dessine une courbe de volume sur une grille a pas (pompe, gate, pluck, stutter...) et le son la suit. Un generateur de patterns propose des rythmes musicaux par style. Pour la compo et le mix : donner du mouvement a une nappe, faire pomper une basse, hacher un pad.

## References d'ecoute

- SUPPOSE : les shapers de volume a grille du commerce (ex. LFOTool, ShaperBox) : on en prend la grille dessinee et la synchro au tempo, pas leurs multiples cibles de modulation.

## Signal

Entree stereo -> gain module par la courbe du pattern (lisse par Smooth, swing applique) -> Trim -> sortie stereo.
Cale sur la position de lecture de l'hote ; a l'arret, horloge interne au tempo. Latence annoncee : 0. Pas de MIDI.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| shp_mix | Mix | 0 a 100 % | 100 % | profondeur : a 100 %, silence total dans les creux de la courbe |
| shp_smooth | Smooth | ms | 2 ms | adoucit les fronts de la courbe, retire les clics |
| shp_swing | Swing | 0 a 100 % | 0 % | decale les pas pairs, groove |
| shp_slot | Pattern | Edition, 1 a 8 | Edition | change de pattern parmi les 8 slots (automatisable) |
| shp_style | Style | Pompe, Gate, Pluck, Broken, Stutter, Glitch, Euclide | Pompe | famille de rythmes du generateur |
| shp_chaos | Chaos | 0 a 100 % | 100 % | liberte du generateur par rapport au style |
| shp_density | Densite | 0 a 100 % | 50 % | nombre d'evenements generes par mesure |
| shp_output | Trim | -12 a +24 dB | 0 dB | niveau de sortie |

## Cas limites

- Silence en entree, puis reprise du son : sortie silencieuse, reprise sans clic.
- Niveau d'entree a 0 dBFS, reglages au maximum : le gain ne depasse jamais 1, seul le Trim (+24 dB) peut monter le niveau.
- Transport arrete, boucle, saut de position, changement de tempo : la courbe suit la position de l'hote ; a l'arret, horloge interne.
- Automation rapide d'un reglage : parametres lisses, changement de Pattern sans clic grace a Smooth.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : fonctionne (tests communs).

## Qualite attendue

Pas de non-linearite (gain seulement) : pas de repliement. Charge tres faible. Latence nulle. Mix a 0 % : signal identique a l'entree.

## Comment on verifie

Tests communs (`CCBShaper_outil test`) et tests CCB d'origine (`standalone/CCBShaper/tests`). Ecoute sur une nappe tenue, style Pompe puis Gate, Mix 100 %, Smooth 2 ms : rythme net, aucun clic.

## Hors perimetre

Modulation d'autre chose que le volume (c'est le role des LFO de CCB Rack). Habillage Droz : plugin importe, il garde l'habillage CCB.

## Questions ouvertes

- SUPPOSE : references d'ecoute ci-dessus, a confirmer par yoy.
