# Fiche : CCB Granular

<!-- Plugin importe de la suite CCB (yoy). Reference complete : docs/CCB_GRANULAR.md (cahier des charges) et README.md.
Fiche ecrite a partir de ce que le plugin fait deja. -->

## Intention

Instrument MIDI polyphonique de synthese granulaire a trois lanes de samples, toujours visibles. Chaque grain peut passer par une couleur CCB (Tape, Crush, Drive, Filter), les loops se warpent comme dans un sequenceur, un filtre CCB avec pad XY termine la chaine. Pour les textures, l'ear candy, retexturer des synthes, les pads.

## References d'ecoute

- SUPPOSE : les granulaires du commerce a plusieurs couches (ex. Portal, Quanta) : on en prend la granulation jouee au clavier et le warp des loops ; pas de modulation ni d'effets embarques autres que le filtre (le reste se fait avec CCB Rack derriere).

## Signal

Note MIDI -> une voix par note -> 3 lanes (sample, warp, nuage de grains, grains colores) -> mixeur -> enveloppe AHDSR globale par voix -> filtre CCB (HP + LP, pad XY) -> Master -> sortie stereo.
Warp calcule hors du temps reel audio. Latence annoncee : celle du filtre (sur-echantillonnage). Grains et scan peuvent se caler au tempo (Sync).

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| gran_master | Master | dB | 0 dB | niveau general |
| gran_voices | Voices | 1 a 16 | 8 | polyphonie |
| gran_envAttack | Attack | ms | 0 ms | montee de chaque note |
| gran_envRelease | Release | s | 1,2 s | queue apres relachement |
| lane1_position | L1 Position | 0 a 100 % | 25 % | endroit du sample ou les grains sont pris |
| lane1_size | L1 Size | 1 ms a 2 s | 120 ms | duree d'un grain : du granuleux au continu |
| lane1_density | L1 Density | 0,5 a 200 /s | 15 /s | nombre de grains : de clairseme a dense |
| filt_lpFreq | LP Freq | 20 Hz a 20 kHz | 20 kHz | assombrit le son en fin de chaine |

Les memes reglages existent pour les lanes 2 et 3 (`lane2_...`, `lane3_...`), avec les autres (scan, spray, pitch, reverse, couleurs...) dans l'ecran de chaque lane.

## Cas limites

- Silence en entree, puis reprise du son : instrument, pas d'entree audio ; sans note, silence ; sans sample charge, silence.
- Niveau d'entree a 0 dBFS, reglages au maximum : 16 voix et densite maximale, le Master et le filtre gardent la sortie finie.
- Transport arrete, boucle, saut de position, changement de tempo : le warp se recalcule en arriere-plan, l'ancienne version joue en attendant.
- Automation rapide d'un reglage : parametres lisses.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : fonctionne (tests communs).

## Qualite attendue

Couleurs par grain en versions allegees (cout par grain). Filtre sur-echantillonne, latence annoncee. Rendu deterministe : aleatoire seme.

## Comment on verifie

Tests communs (`CCBGranular_outil test`) et tests CCB d'origine (`tests/`). Ecoute : un sample de nappe sur la lane 1, accord tenu, Size 120 ms, Density 15 /s, puis Scan et Spray.

## Hors perimetre

LFO, chaos, randomizer et effets autres que le filtre (voir CCB Rack). Habillage Droz : plugin importe, il garde l'habillage CCB.

## Questions ouvertes

- SUPPOSE : references d'ecoute ci-dessus, a confirmer par yoy.
