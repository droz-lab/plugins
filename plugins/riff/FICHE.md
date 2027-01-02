# Fiche : Droz Riff

## Intention

Un double synthé de riffs pour le live : deux séquences pensées ensemble, chacune avec son motif et son son, vues comme un tout. Un noyau de quelques notes fait reconnaître le riff, des ornements bougent autour, des courbes font vivre le son, et l'évolution écrit chaque changement en toutes lettres. Pour composer un riff vite, puis le jouer pendant un live mené par Cosmogony.

## References d'ecoute

- Acid V (Arturia) : la boucle d'accents d'une autre longueur que les notes, l'acid moderne qui sonne tout de suite. Pas la copie d'une TB-303.
- SebastiAn, Justice : la saturation large et lourde, la compression qui pompe. Pas leurs samples.
- Droz CCB Rack : la saturation, l'EQ, la compression, le Delay, la Reverb et la bande viennent de lui, sans les modifier. Riff n'en reprend que ce qui lui sert.
- Biocycles, Orbiter et la Drum Machine (Droz) : les courbes, les motifs générés, motif et son changés séparément, les mémoires.

## Signal

- Motif : un générateur écrit une ou deux séquences (2 à 128 pas), en la mineur ; la tonalité et le mode les transposent à la lecture. Chaque grille s'écrit aussi à la main : flèche, crayon, gomme, force des notes, copier et coller.
- Joue avec : chaque séquence peut écouter une piste de la Drum Machine ou un autre synthé Droz et la suivre, l'éviter, jouer à l'unisson ou lui répondre. Elle se cale sur ce que l'autre a joué à la mesure d'avant. Le choix se règle des deux côtés : bouger l'un bouge l'autre, dès que l'autre plugin connaît ce lien. Les notes écrites ne changent pas.
- Chaque son : source (Analog, FM, Wavetable, String, Mallet), une enveloppe de volume (Attack, Decay, Sustain sur Analog et Wavetable, Release), un filtre par note (Ladder, Diode, Scream, Vowel) avec son Env Amount, EQ 1, saturation (Tube, Diode, Fuzz, Fold), EQ 2, compression et sidechain, niveau. Filtre, EQ, saturation et compression s'éteignent chacun. Une séquence éteinte n'est pas calculée.
- Effets : Convolution, Stereo et Lo-fi dans l'ordre choisi en glissant leur titre, sur un son ou les deux ; en mode Cross, les deux sons se croisent de gauche à droite, de plus en plus lentement jusqu'à rester fixes ; Delay et Reverb avec un envoi par son ; Limiter. Un effet éteint n'est pas calculé. Dry/Wet règle la part de tous les effets ensemble ; Bypass rend le son sans effets, Delta ne laisse entendre que ce qu'ils ajoutent. Volume, puis une sécurité transparente sous -2 dB.
- Jusqu'à huit courbes ; une courbe peut piloter plusieurs réglages, chacun avec sa course. Cette course est relative : elle part de la position du potard et le suit quand on le tourne. Une courbe peut aussi piloter les réglages d'une autre courbe (amplitude, vitesse et les autres), sans boucle. « Générer » tire une courbe sur la source, le filtre, l'enveloppe, la saturation, une cloche d'EQ ou un effet allumé, jamais sur un réglage qui ne s'entend pas.
- Entrée MIDI : les notes jouent le son 1, le son 2, transposent ou écrivent le noyau ; canal 16 : commandes. Sortie stéréo, plus une sortie « Son 1 » et une sortie « Son 2 » à activer dans l'hôte : avec « Sortie séparée », le son quitte la sortie principale, garde Convolution, Stereo et Lo-fi, et ses envois de Delay et de Reverb restent dans la principale. Le Limiter ne traite que la principale. Calé au tempo.

## Reglages en facade

Ceux qu'on tient pendant le live. Les autres sont dans les onglets Motifs, Son 1, Son 2, Effets, Courbes et Évolution.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| macro1 | Macro 1 (Ouverture) | 0 à 100 % | 50 % | les deux sons s'ouvrent ou se ferment ; au centre, rien ne change |
| macro2 | Macro 2 (Mordant) | 0 à 100 % | 50 % | plus doux, ou plus saturé et accentué |
| macro3 | Macro 3 (Espace) | 0 à 100 % | 50 % | le riff est près ou loin |
| macro4 | Macro 4 (Ornements) | 0 à 100 % | 50 % | le noyau seul, ou des notes en plus |
| macro5 | Macro 5 (Mouvement) | 0 à 100 % | 50 % | les courbes se calment ou s'amplifient |
| macro6 | Macro 6 (Évolution) | 0 à 100 % | 50 % | une chose change à la fois, ou plusieurs |
| au_drop | Au drop | Continuer, Développer, Revenir | Continuer | après la montée : les mêmes notes, le riff rempli, ou le riff du départ |
| volume | Volume | silence à +6 dB | 0 dB | le niveau général |

## Cas limites

- Silence en entree, puis reprise du son : c'est un instrument. À l'arrêt du transport les notes finissent, les queues s'éteignent, puis plus rien n'est calculé.
- Niveau d'entree a 0 dBFS, reglages au maximum : la sortie ne dépasse jamais 0 dBFS, sans valeur infinie, même avec tous les réglages continus à un bout de leur course.
- Transport arrete, boucle, saut de position, changement de tempo : la lecture se recale sur la position de l'hôte. Un saut coupe les notes tenues. Une boucle courte n'arrête ni l'évolution ni une montée en cours. Arrêté, « Écouter » joue au tempo de l'hôte.
- Automation rapide d'un reglage : tous les réglages continus sont lissés. Un changement de source ou de type se fait à la note suivante ou en fondu court.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : même son quelle que soit la taille de bloc, notes et clavier à l'échantillon près. En mono, la moyenne des deux côtés.

## Qualite attendue

La saturation est suréchantillonnée quatre fois ; sa latence, courte et constante, est annoncée à l'hôte. Charge mesurée à 48 kHz sur une machine de test (pas encore sur le PC de Zomban) : environ 8 % d'un cœur pour un son, 14 % pour deux, environ 30 % avec les six effets. Pousser la saturation, la compression ou la convolution ne fait pas sauter le volume. Pas de position neutre : c'est un instrument.

## Comment on verifie

- `DrozRiff_plugin_tests` : les motifs comparés note à note au banc d'essai que Zomban a joué, le noyau intact pendant l'évolution, les droits de l'évolution, les courbes, les presets, la lecture, le drop, les mémoires, Cosmogony, chaque effet sur chaque source, l'enveloppe et les interrupteurs, le jeu avec les autres plugins, les sorties séparées, Bypass et Delta, chaque point des dessins, les extrêmes.
- `DrozRiff_plugin_tests niveaux` : le volume perçu de chaque son et de chaque preset. `mesures` : la charge. `rendus <dossier>` : les 27 presets en WAV.
- À l'oreille, dans Bitwig avec Cosmogony : « Deux horloges », puis « Acid velours » en bougeant Ouverture et Mordant ; « Pizz imbriqué » pour juger le cello et le violon ; « Lourd et saturé » avec le kick de la Drum Machine ; puis un drop avec chacune des trois arrivées.

## Hors perimetre

- Mesures autres que 4/4, MPE, export MIDI, surface TouchOSC.
- Le CCB Rack entier : son filtre, son bruit, ses LFO et son pad restent chez lui.
- Suivre la grille d'accords de Cosmogony : seuls la tonalité, le mode, la transposition, l'énergie, les drops et les mémoires sont suivis.

## Questions ouvertes

- SUPPOSE : Bypass, Delta et les sorties séparées ne sont ni dans les presets, ni dans les mémoires, ni dans Annuler : ils dépendent du projet.
- SUPPOSE : si la sortie séparée n'est pas activée dans l'hôte, le son reste dans la principale au lieu de disparaître.
- SUPPOSE : les projets faits avec la 0.1 repartent sur les réglages de la 0.2, les deux synthèses n'ayant presque rien en commun.
- SUPPOSE : les projets et mémoires de la 0.2 gardent leur son : la course de chaque courbe est convertie autour du potard. Exception : avec Mouvement ou la macro 5 loin de leur départ, la courbe revient vers le potard et non plus vers le milieu de sa course.
- SUPPOSE : Stereo a un quatrième mode, Cross. Une automation de ce choix écrite avec la 0.2 est à refaire ; les projets, eux, gardent leur mode.
- SUPPOSE : « Joue avec » n'est ni dans les presets ni dans les mémoires, car il dépend du projet ouvert.
- SUPPOSE : « Réglages seuls » garde la source, le type et les interrupteurs, et ne tire que les potards.
- SUPPOSE : les mémoires d'un snapshot de Cosmogony rappellent la même case quelle que soit la Galaxy.
- SUPPOSE : l'énergie de Cosmogony ouvre les filtres, sans toucher aux notes.
- SUPPOSE : pendant la montée la boucle se resserre (8, 4 puis 2 pas), avec un court silence de deux pas avant l'arrivée.
- SUPPOSE : l'évolution garde ce qu'elle a changé quand on relance la lecture. Pour un export identique à l'écoute : « Revenir », ou évolution arrêtée.
- SUPPOSE : changer de preset laisse la tonalité telle quelle.
- SUPPOSE : une courbe ou une évolution n'est dans un preset que si elle le sert.
