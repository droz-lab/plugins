# Fiche : CCB Rack

<!-- Plugin importe de la suite CCB (yoy). Reference complete : docs/RACK.md et README.md.
Fiche ecrite a partir de ce que le plugin fait deja. -->

## Intention

Toute la suite d'effets CCB dans un seul plugin, en console : 8 modules (Filter, Distortion, Tape, Comp, Crush, Noise, Delay, Reverb) a reordonner, des EQ et un multibande, un pad XY de couleur finale et trois LFO dessines (CCB Shaper). Pour colorer un son en quelques gestes : environ 20 % de coloration des l'insertion, un RND global pour chercher.

## References d'ecoute

- Console Lifeline, RC-20, Ozone (cites dans docs/RACK.md) : on en prend l'ergonomie (tranches, couleur par dosage, vue d'ensemble puis detail), pas leurs sons.

## Signal

Entree stereo -> Input -> 8 modules dans l'ordre choisi (par defaut Filter, Distortion, Tape, Comp, Crush, Noise, Delay, Reverb), EQ 1, EQ 2 et Multiband entre eux -> pad XY (Warm, Vintage, Thin, Clean) -> Tilt, Width, Mono Bass -> Mix general (sec compense en latence) -> Output.
Latence annoncee (sur-echantillonnage), mise a jour quand elle change ; Zero Latency la retire. Delay et LFO cales au tempo. Pas de MIDI.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| rack_input | Rack Input | dB | 0 dB | attaque plus ou moins fort toute la chaine (plus de saturation) |
| rack_output | Rack Output | dB | 0 dB | niveau de sortie |
| rack_amount | Rack Amount | 0 a 100 % | 100 % | dosage general sec / traite |
| rack_tilt | Rack Tilt | dB | 0 dB | bascule l'equilibre graves / aigus |
| rack_width | Rack Width | % | 100 % | largeur stereo |
| rack_monoBass | Rack Mono Bass | Off, Hz | Off | met les graves en mono sous la frequence choisie |
| rack_rndAmount | Rack RND Amount | 0 a 100 % | 40 % | ampleur des tirages du RND global |
| rack_bypass | Rack Bypass | Off / On | Off | contourne tout le rack |

Les reglages de chaque module, des EQ, du multibande, du pad XY et des LFO sont dans la vue detaillee de chaque tranche.

## Cas limites

- Silence en entree, puis reprise du son : queues de delay et reverb qui s'eteignent, puis retour au silence ; Noise n'ajoute du bruit que selon son Mix.
- Niveau d'entree a 0 dBFS, reglages au maximum : saturations et compression limitent ; aucune valeur non finie ne sort.
- Transport arrete, boucle, saut de position, changement de tempo : LFO et Delay suivent l'hote ; a l'arret, horloge interne.
- Automation rapide d'un reglage : parametres lisses.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : fonctionne (tests communs).

## Qualite attendue

Sources non lineaires (Distortion, Tape, Filter avec Drive) sur-echantillonnees (2x a 4x, reglable). Latence annoncee. Amount a 0 % : signal sec, compense en latence.

## Comment on verifie

Tests communs (`CCBRack_outil test`) et tests CCB d'origine (`tests/`). Ecoute : boucle de batterie et nappe, reglages par defaut, puis RND global plusieurs fois et pad XY dans chaque coin.

## Hors perimetre

Les 8 plugins CCB separes (Tape, Distortion... : pas importes dans le Droz Lab). Habillage Droz : plugin importe, il garde l'habillage CCB.

## Questions ouvertes

- Aucune
