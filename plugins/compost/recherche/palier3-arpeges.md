# Recherche : role ARPEGE pour Compost (sources ouvertes)

Lu le 2026-12-03. Chaque point : statut, URL ouverte, niveau (A = empirique/corpus, B = convention largement enseignee, C = page isolee / manuel / theorie).
Deja dans le depot (non refait) : motifs "motif-arpege-montant" / "motif-arpege-descendant" (savoir/motifs/jeux.json, index de voix 1-4) ; regles d'espacement Huron (savoir/regles/voix.json).

## 1. Ordres et modes d'arpegiateur

- CONFIRMED (C) - Ableton Live 11, Arpeggiator : liste de styles Up, Down, UpDown, DownUp, Up & Down, Down & Up, Converge, Diverge, Con & Diverge, Pinky Up, Pinky UpDown, Thumb Up, Thumb UpDown, Play Order, Chord Trigger, Random, Random Other, Random Once. La page NOMME ces styles mais ne decrit pas Up..Thumb UpDown. https://www.ableton.com/en/live-manual/11/live-midi-effect-reference/
- CONFIRMED (C) - Ableton : "Play Order" place les notes dans l'ordre ou elles ont ete jouees ; "Chord Trigger" repete les notes entrantes en accord plaque ; "Random" = sequence aleatoire continue ; "Random Other" ne repete pas une note avant d'avoir utilise toutes les autres ; "Random Once" cree un motif aleatoire et le repete jusqu'a ce que l'entree MIDI change. Meme URL.
- CONFIRMED (C) - Ableton Live 12 : Up, Down, Converge, Diverge cites comme motifs standard, non definis. https://ableton.com/en/manual/live-midi-effect-reference
- NOT VERIFIED - definitions exactes de Pinky Up / Thumb Up (aucune page ouverte ne les definit ; Omnisphere et SqHarmony n'ont pas ces modes).
- CONFIRMED (C) - Logic Pro Arpeggiator : Up = grave vers aigu ; Down = aigu vers grave ; Up/Down = monte puis redescend, "les notes la plus haute et la plus basse sont repetees" (chacune deux fois au retournement) ; Outside-In = la plus haute, la plus basse, 2e plus haute, 2e plus basse... chaque note une fois ; Random ; As Played = ordre de declenchement (Lock pour figer). https://help.apple.com/logicpro-effects/mac/10.2/en.lproj/lgce129c3fbe.html
- CONFIRMED (C) - Logic, variations d'ordre : Up var.2 "joue le 2e pas d'abord", var.3 "le 3e pas d'abord" (groupes de 4) ; var.4 groupes de 3 qui montent en se chevauchant ; Up/Down var.2 : apres la montee, redescend de l'avant-derniere a la 2e note (pas de repetition des extremes) ; var.3 paires inversees "2,1,4,3" ; var.4 trios "1,3,2" ; Outside-in var.2 = plus basse puis plus haute... ; var.3 (6 notes) "4,3,5,2,6,1" (centre vers l'exterieur) ; var.4 "3,4,2,5,1,6". https://help.apple.com/logicpro-effects/mac/10.2/en.lproj/lgce2a5ad7b7.html
- CONFIRMED (C) - Omnisphere : Up/Down = monte puis descend ; "Up/Down+ repete la note haute et la note basse au lieu de les jouer une fois" ; Down/Up et Down/Up+ symetriques ; As Played ; Chord ; Random ; Repeat X2 / X4 = chaque note repetee 2 ou 4 fois en montant. https://support.spectrasonics.net/manual/Omnisphere/arpeggiator/page03.html
- CONFIRMED (C) - SqHarmony (module libre) : Up+Down sans repetition des extremes, "Up and Down" avec repetition ; Inside Out = plus haute, plus basse, vers le milieu ; Outside In = depart au milieu puis vers l'exterieur en alternant ; Repeat Low = la note la plus grave sur chaque pas impair, les autres entre, de bas en haut ; Repeat High idem avec la plus aigue ; Shuffle = chaque note une fois par cycle, ordre rebattu a chaque cycle. https://github.com/squinkylabs/SqHarmony/blob/main/docs/arpeggiator.md
- ATTENTION (C) - les noms divergent : "Outside-In" de Logic = "Inside Out" de SqHarmony (aigu, grave, vers le centre). Ableton dit Converge/Diverge sans definir. Un algorithme doit definir ses ordres par la sequence d'indices, pas par le nom. Sources ci-dessus.
- CONFIRMED (C) - Sound On Sound : Direction "generalement up, down, up/down ou random" ; Range "une, deux ou trois octaves". https://www.soundonsound.com/techniques/making-most-arpeggiators
- CONFIRMED (C) - EDMProd : modes courants "UP, DOWN, ORDER et RANDOM" ; demo de Converge et Pinky Up chez Ableton. https://www.edmprod.com/arpeggiators/

## 2. Extension d'octaves

- CONFIRMED (C) - Logic Octave Range : position 1 sans transposition ; 2 = la repetition passe une octave plus haut puis l'arpege repart a l'octave d'origine ; 3 = +1 puis +2 octaves ; 4 = +1, +2, +3. https://help.apple.com/logicpro-effects/mac/10.2/en.lproj/lgce129c3fbe.html
- CONFIRMED (C) - Logic mode Inversions (alternative a Octave Range) : position N = l'accord est renverse une fois de plus a chaque repetition (1 a 3 renversements). Meme URL.
- CONFIRMED (C) - Ableton Steps/Distance : Distance = intervalle de transposition (demi-tons ou degres de gamme, positif monte, negatif descend) ; Steps = nombre de transpositions du motif. https://www.ableton.com/en/live-manual/11/live-midi-effect-reference/
- CONFIRMED (C) - Native Instruments blog : Octave 0 = seulement les hauteurs d'entree, +1 = memes hauteurs une octave plus haut. https://blog.native-instruments.com/arpeggiators/
- CONFIRMED (C) - Attack Magazine : une octave = seulement l'octave jouee ; deux octaves ajoute l'octave au-dessus ; exemple de base en 1/16, Up, une octave. https://attackmagazine.com/technique/tutorials/an-introduction-to-arpeggiators/2
- CONFIRMED (C) - MusicRadar (Komplete Kontrol) : en mode Down, les notes se repetent dans des octaves de plus en plus graves (la direction des octaves suit le mode). https://musicradar.com/news/producers-guide-arps-riffs-sequences
- CONFIRMED (B) - Wikipedia Arpeggio : un arpege peut rester dans une octave ou "couvrir plusieurs octaves" (exemple do majeur sur deux octaves). https://en.wikipedia.org/wiki/Arpeggio

## 3. Vitesse (rate) et longueur (gate)

- CONFIRMED (C) - Ableton : Gate = longueur des notes en pourcentage de Rate ; au-dessus de 100 % les notes se chevauchent (legato). Rate synchronise au tempo ou libre en ms. Retrigger Off / Note / Beat (redemarre le motif a une position de mesure). Offset decale le point de depart de la sequence. Velocity : decroissance vers une cible. https://www.ableton.com/en/live-manual/11/live-midi-effect-reference/
- CONFIRMED (C) - Logic : Rate 1/4, 1/8, 1/16 (pointees et triolets inclus), 1/32. https://help.apple.com/logicpro-effects/mac/10.2/en.lproj/lgce129c3fbe.html
- CONFIRMED (C) - Sound On Sound : gate tres court = glissandos rapides "comme une harpe" ; gate long = notes qui se chevauchent ; deux notes de basse a l'octave = pulsation disco fin des annees 70 ; arpege en 7/4 sur 4/4 pour du mouvement. https://www.soundonsound.com/techniques/making-most-arpeggiators
- CONFIRMED (C) - EDMProd : divisions courantes 1/4, 1/8, 1/16 ; exemples Ableton 1/8 avec gate 156 %, 1/16 avec gate 22 % ; swing 50 % vs 63 % ; etaler un arpege aleatoire sur 2-3 octaves pour un hook. https://www.edmprod.com/arpeggiators/
- CONFIRMED (C) - NI blog : plus la note est courte plus l'arpege va vite ; 1/32 = scintillant, 1/4 = mesure. https://blog.native-instruments.com/arpeggiators/
- CONFIRMED (C) - MusicRadar : TAL-U-No-LX synchronise 1/8, 1/16, 1/32, 1/64. https://musicradar.com/news/producers-guide-arps-riffs-sequences
- NOT VERIFIED - reglages "trance" specifiques (aucune page ouverte ne donne de reglages trance ; EDMProd cite seulement "motifs iconiques en trance et techno" dans l'historique).

## 4. Figurations classiques et guitare

- CONFIRMED (B) - Wikipedia Alberti bass : accord brise joue bas, haut, milieu, haut, repete ; surtout a la main gauche ; epoque classique (Mozart K. 545, Beethoven) ; remplace la basse continue baroque comme moteur rythmique. https://en.wikipedia.org/wiki/Alberti_bass
- CONFIRMED (B) - Music Theory for the 21st-Century Classroom (Hutchinson, ouvert) : Alberti = "low-high-middle-high", pas un simple mouvement montant/descendant ; autre texture = arpeges dans une partie au-dessus d'une basse en octaves (Moonlight) ; arpeges descendants (Keys), montant-descendant (Colour My World) ; double-croches en 4/4 (No Scrubs) ; dixieme entre basse et soprano dans les exemples Beethoven et Keys ; "Pipeline" = Alberti plus grave. https://musictheory.pugetsound.edu/mt21c/ArpeggiatedAccompaniments.html
- CONFIRMED (C) - Harmony and Musicianship with Solfege (Pressbooks, ouvert) : Alberti "souvent dans un registre autour du do central" ; "la note la plus grave fonctionne comme la basse" ; en Alberti a trois parties, le soprano fournit la 4e note manquante ; deux voix peuvent impliquer quatre voix par arpegiation ; arpegiation rapide d'accords a 4 voix sur pedale en octaves. https://pressbooks.pub/harmonyandmusicianshipwithsolfege/?p=546
- CONFIRMED (C) - MyMusicTheory : dans un accord brise, c'est en general la note la plus grave de chaque groupe qui definit le renversement ; le "6/4 d'arpege" est d'usage courant dans les accords brises ; en motif descendant, la premiere note de chaque groupe peut former une partie de tenor. https://mymusictheory.com/harmony/keyboard-accompaniment-styles/
- CONFIRMED (C) - Dummies, Travis : pouce alterne 4e et 3e corde en noires regulieres (chaque temps) ; index 2e corde sur le contretemps apres le temps 2 ; majeur 1re corde sur le contretemps apres le temps 3 ; "pinch" au temps 1 (pouce + 1re corde ensemble). https://www.dummies.com/article/academics-the-arts/music/instruments/guitar/how-to-create-a-travis-guitar-picking-pattern-197970/
- CONFIRMED (C) - Fender : basse alternee au pouce pour le temps regulier, index/majeur sur les aigus souvent syncopes ; do majeur : pouce alterne 5e (la) et 4e (re) corde. https://fender.com/articles/how-to/travis-picking-on-guitar
- CONFIRMED (B) - Wikipedia Arpeggio : notes d'un accord jouees une a une en ordre montant ou descendant ; accord roule (ligne ondulee) lu en general du grave a l'aigu ; "arpeggiare" = jouer de la harpe ; role rythmique ou ornemental, en melodie ou en accompagnement. https://en.wikipedia.org/wiki/Arpeggio

## 5. Renversements, registre, enchainement

- CONFIRMED (C) - Logic : mode Inversions = renversement a chaque repetition au lieu d'une octave (voir 2). https://help.apple.com/logicpro-effects/mac/10.2/en.lproj/lgce129c3fbe.html
- CONFIRMED (C) - MyMusicTheory : la note grave du groupe fixe le renversement (voir 4).
- CONFIRMED (C) - Pressbooks Solfege : Alberti autour du do central, au-dessus d'une basse distincte possible (voir 4).
- NOT VERIFIED - regle explicite "continuer l'arpege vers la note la plus proche de l'accord suivant" : Peghead Nation (https://pegheadnation.com/string-school/courses/improvising-for-mandolin-and-fiddle/session-5-voice-leading-with-arpeggios) cite les "voice-led arpeggios" mais le detail est reserve aux abonnes ; Guitar World (https://www.guitarworld.com/lessons/sweeping-arpeggio-workout-navigating-chord-changes) ne traite pas du point. Pas de source ouverte trouvee.
- Deja couvert dans le depot (non refait) : espacement (octave max entre voix superieures, Huron D4/D5), proximite (D11, D13).

## 6. Generation automatique (articles)

- CONFIRMED (C) - Wang, Wang, Zhang, Xia 2020, arXiv 2008.07122 : VAE qui separe deux facteurs latents "chord" et "texture" pour du piano polyphonique, segments de 8 temps ; applications : transfert de style, variation de texture, arrangement d'accompagnement. Le resume ne definit pas la texture et ne parle pas d'arpege. https://arxiv.org/abs/2008.07122?context=cs
- CONFIRMED (C) - Zhao, Xia 2021, AccoMontage, arXiv 2108.11213 : accompagnement piano a partir d'une grille (melodie + accords) par selection de phrases dans une base, recombinaison par programmation dynamique, puis transfert de style pour coller aux accords. Hybride regles + apprentissage. https://arxiv.org/abs/2108.11213
- Lecture pour Compost : les deux separent "quels accords" de "quelle texture" ; c'est le decoupage deja retenu (accords puis role). Aucun ne donne de regle d'arpege reutilisable.

## Sources bloquees / non ouvertes

- NOT VERIFIED - https://www.ableton.com/en/manual/live-midi-effect-reference/ (premiere tentative, permission non accordee ; contenu lu via les URL Live 11 et Live 12 ci-dessus).
- NOT VERIFIED - Wikipedia "Arpeggiator" : pas d'article ouvert (premiere tentative bloquee).
- NOT VERIFIED - Wikipedia "Broken chord" : non ouverte.
- NOT VERIFIED - https://docs.native-instruments.com/online-guides/kontrol-s-mk3-manual/en/arpeggiator (bloquee).
- NOT VERIFIED - Open Music Theory "Rules of Spacing" (https://musictheory.pugetsound.edu/mt21c/RulesOfSpacing.html) : trouvee, non ouverte (espacement deja couvert par Huron).

## Ce qu'un algorithme peut en tirer

Regles (chacune liee a une source ci-dessus) :

1. Definir l'ordre par une suite d'indices sur les notes de l'accord triees du grave a l'aigu (0..n-1), jamais par un nom seul : les noms varient d'un fabricant a l'autre (Logic Outside-In = SqHarmony Inside Out). [1 : Logic, SqHarmony]
2. Ordres de base, n notes triees :
   - montant : 0,1,...,n-1 ; descendant : n-1,...,0 [Logic, Omnisphere]
   - montant-descendant SANS extremes repetes : 0..n-1, n-2..1 (periode 2n-2) [Logic var.2, SqHarmony Up+Down, Omnisphere Up/Down]
   - montant-descendant AVEC extremes repetes : 0..n-1, n-1..0 (periode 2n) [Logic Up/Down var.1, Omnisphere Up/Down+, SqHarmony Up and Down]
   - convergent (exterieur vers centre) : n-1,0,n-2,1,... [Logic Outside-In] ; divergent (centre vers exterieur) [Logic var.3/4, SqHarmony Outside In]
   - note pivot : grave sur chaque pas impair, les autres entre (0,1,0,2,0,3...) ; idem avec l'aigu [SqHarmony Repeat Low/High]. C'est la logique d'une basse alternee.
   - ordre de jeu (as played) : pour Compost, l'ordre des voix realisees (basse, tenor, alto, soprano) ou l'ordre de construction de l'accord [Ableton Play Order, Logic As Played]
   - aleatoire : preferer "chaque note une fois par cycle, rebattu" (Shuffle / Random Other) a un tirage libre, et SEME pour rester deterministe (regle du depot) [SqHarmony, Ableton]
3. Alberti = indices 0,2,1,2 sur trois notes (bas, haut, milieu, haut), la note 0 sert de basse. Registre autour de do4. [Wikipedia Alberti, Hutchinson, Pressbooks]
4. Travis / basse alternee = pouce sur chaque noire en alternant fondamentale et une autre note grave (quinte ou autre corde), aigus sur les contretemps, aigu + basse ensemble au temps 1. [Dummies, Fender]
5. Octaves : parametre 1 a 4 ; au cycle k (0-based, modulo octaves) transposer le motif de +12*k ; en ordre descendant, transposer vers le bas. Variante : renverser l'accord a chaque cycle au lieu d'ajouter une octave. [Logic Octave Range / Inversions, MusicRadar, NI]
6. Gate en pourcentage du pas : < 100 % detache, > 100 % chevauchement legato ; tres court = effet harpe. [Ableton, Sound On Sound]
7. Redemarrage : a chaque changement d'accord (Retrigger Note) ou a chaque mesure (Retrigger Beat). Pour un role lie aux accords, redemarrer au changement d'accord est le cas naturel ; option "continuer" (garder la position dans le cycle) pour un flux continu. [Ableton]
8. Basse : la note la plus grave du groupe porte le renversement ; si l'arpege joue en meme temps qu'une basse separee, le placer au-dessus (exemples : arpege au-dessus d'une basse en octaves, Alberti autour de do4). [MyMusicTheory, Hutchinson, Pressbooks]
9. Enchainement entre accords au plus proche : aucune source ouverte trouvee -> a traiter comme SUPPOSE ; la regle de proximite deja dans le depot (Huron D13 via voix.json) peut servir : choisir la disposition de l'accord suivant qui minimise l'ecart avec la derniere note jouee.

Jeu minimal de parametres propose pour le role arpege :

| Parametre | Valeurs | Soutien |
|---|---|---|
| ordre | montant, descendant, montant-descendant (extremes simples), montant-descendant (extremes repetes), convergent, divergent, pivot-grave, ordre-des-voix, melange-seme, alberti | Logic, Omnisphere, SqHarmony, Ableton, Wikipedia Alberti |
| vitesse | 1/4, 1/8, 1/16, 1/32 (+ triolet) ; defaut 1/16 | Logic, EDMProd, Attack, NI |
| octaves | 1 a 4 (defaut 1), sens selon l'ordre ; option renversements | Logic, Sound On Sound, MusicRadar |
| gate | 10 a 200 % du pas (defaut ~80 %, SUPPOSE) | Ableton, Sound On Sound, EDMProd |
| redemarrage | au changement d'accord / a la mesure / continu | Ableton Retrigger |
| source des notes | les 4 voix realisees, ou l'accord sans la basse, registre plancher autour de do3-do4 (SUPPOSE) | MyMusicTheory, Pressbooks |

Valeurs par defaut marquees SUPPOSE : non chiffrees par une source ouverte.
