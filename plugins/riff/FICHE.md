# Fiche : Droz Riff

## Intention

Un double synthé de riffs pour le live : deux séquences pensées ensemble, chacune avec son motif et son son, vues comme un tout. Un noyau de quelques notes fait reconnaître le riff, des ornements bougent autour, et l'évolution écrit chaque changement en toutes lettres. Pour composer un riff vite, puis le faire vivre pendant un live mené par Cosmogony.

## References d'ecoute

- Acid V (Arturia) : la boucle d'accents d'une autre longueur que les notes, l'acid moderne qui sonne tout de suite. Pas la copie d'une TB-303.
- SebastiAn, Justice : la saturation large et lourde, la compression qui pompe. Pas leurs samples.
- Orbiter et la Drum Machine (Droz) : les motifs générés, motif et son changés séparément, les mémoires. Le son est ici dans le même plugin.

## Signal

- Motif : un générateur écrit une ou deux séquences (2 à 128 pas), en la mineur ; la tonalité et le mode les transposent à la lecture.
- Chaque séquence : source (analogique, FM, scies, corde, lame), saturation, filtre (échelle, diode, cri, double), chaleur, compression avec make-up et pompage, largeur, niveau. Éteinte, elle n'est pas calculée.
- Ensemble : corps par convolution (ampli, haut-parleur, tôle, tube, cymbale), écrasement, réverb à huit lignes (pièce, plaque, hall, tunnel), volume, sécurité transparente sous -2 dB.
- Entrée MIDI : les notes jouent le son 1, le son 2 ou transposent ; canal 16 : commandes. Sortie stéréo. Latence 0. Calé au tempo.

## Reglages en facade

Les autres réglages sont dans les onglets Motif, Son 1, Son 2, Effets et Live.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| evolution | Évolution | arrêtée, toutes les 1 à 16 mesures | 4 mesures | le riff change une chose à la fois, plus ou moins souvent |
| au_drop | Au drop | Continuer, Développer, Revenir | Continuer | après la montée : les mêmes notes, le riff rempli, ou le riff du départ |
| s1_cut | 1 Coupure | 1 à 9,4 octaves | selon le son | la séquence 1 s'ouvre |
| s1_res | 1 Résonance | 0 à 100 % | selon le son | le filtre chante |
| s1_drive | 1 Drive | 0 à 100 % | selon le son | la séquence 1 sature |
| ecrase | Écrasement | 0 à 100 % | 0 % | l'ensemble sature et se tasse d'un bloc |
| reverb | Réverb | 0 à 100 % | 12 % | l'espace autour du riff |
| volume | Volume | silence à +6 dB | 0 dB | le niveau général |

## Cas limites

- Silence en entree, puis reprise du son : c'est un instrument. À l'arrêt du transport les notes finissent, la réverb s'éteint, puis plus rien n'est calculé.
- Niveau d'entree a 0 dBFS, reglages au maximum : la sortie ne dépasse jamais 0 dBFS, sans valeur infinie, pour les 16 couples filtre et saturation.
- Transport arrete, boucle, saut de position, changement de tempo : la lecture se recale sur la position de l'hôte. Un saut coupe les notes tenues. Une boucle courte n'arrête ni l'évolution ni une montée en cours. Arrêté, « Écouter » joue au tempo de l'hôte.
- Automation rapide d'un reglage : tous les réglages continus sont lissés. Un changement de source ou de type se fait à la note suivante ou en fondu court.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : même son quelle que soit la taille de bloc, notes et clavier à l'échantillon près. En mono, la moyenne des deux côtés.

## Qualite attendue

Sources non linéaires : la voix et l'écrasement sont suréchantillonnés. Charge : moins de 10 % d'un cœur à 48 kHz avec tout allumé (mesuré sur une machine de test, pas encore sur le PC de Zomban). Latence 0. Pas de position neutre : c'est un instrument.

## Comment on verifie

- `DrozRiff_plugin_tests` : 378 motifs comparés note à note au banc d'essai que Zomban a joué, le noyau intact après 40 étapes, la lecture, le drop, les mémoires, Cosmogony, les effets, les extrêmes.
- `DrozRiff_plugin_tests rendus <dossier>` : les 14 idées en WAV, avec leurs niveaux.
- À l'oreille, dans Bitwig avec Cosmogony : l'idée « Deux séquences imbriquées », évolution toutes les 2 mesures, puis un drop avec chacune des trois arrivées ; ensuite « Acid chaud » en poussant drive et compression.

## Hors perimetre

- Mesures autres que 4/4, MPE, export MIDI, bibliothèque de l'utilisateur sur disque.
- Les courbes de Biocycles dans le plugin et la surface TouchOSC.
- Suivre la grille d'accords de Cosmogony : seuls la tonalité, le mode, la transposition, l'énergie, les drops et les mémoires sont suivis.

## Questions ouvertes

- SUPPOSE : les mémoires d'un snapshot de Cosmogony rappellent la même case quelle que soit la Galaxy.
- SUPPOSE : l'énergie de Cosmogony ouvre les filtres, sans toucher aux notes.
- SUPPOSE : pendant la montée la boucle se resserre (8, 4 puis 2 pas), avec un court silence de deux pas avant l'arrivée.
- SUPPOSE : l'évolution garde ce qu'elle a changé quand on relance la lecture ; un export part donc du riff affiché. Pour l'export identique à l'écoute : « Revenir », ou évolution arrêtée.
- SUPPOSE : changer d'idée laisse la tonalité, l'évolution et la durée de réverb telles quelles.
