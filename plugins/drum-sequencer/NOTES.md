# Notes : Droz Drum Sequencer

Signé Zomban & Opus.

## Etat (0.1.0)

- Premier portage du prototype web (`prototype-grille.html`, 0.0.63) : moteur de génération (grooves écrits par style, cellules des styles légers, recombinaison par temps, gestes, hat 2 à modes, contretemps, anticipations, euclidien, respiration, extrêmes, accents des hats, dialogue), forme A/B, calques variation et fill (fills par règles et fills écrits du style, nouveau break à chaque fill), mutation (dose 1 à 5).
- Données : `donnees/styles.json` (extrait du prototype par `window.DDSX`), converti en `src/moteur/Donnees.h` par `outils/donnees_cpp.py`. Ne pas modifier Donnees.h à la main.
- Le moteur est identique au prototype : `tests/moteur_tests.cpp` garde une empreinte de 8 mesures jouées par style (graine 77, AABA). Si le prototype change sa génération, regénérer les données et les empreintes.
- Catalogue V1 : 34 styles en 4/4 avec grooves complets. Les styles ternaires et aksak (Maqsum, Karşılama, Shuffle, Bembé, Blues 12/8) restent pour plus tard.
- Sortie MIDI sur un canal, une note par piste ; écoute = batterie d'esquisse.

Verifie le 2026-12-09 : tests communs 0 echec 0 alerte, tests moteur et plugin OK (identique au prototype 0.0.62), pluginval niveau 5 et 10 OK sous Linux.

0.1.1 (2026-12-10, retours Zomban sur la 0.1.0) : Energie plus ample (vélocités x0.35 à x1.2, écoute plus sourde en bas), hats et cymbales de l'écoute en carrés métalliques façon 808 au lieu du bruit blanc (souffle signalé), queues plus courtes ; 5 styles ajoutés (Organic house, Industrial, Mid-tempo, Downtempo, Folktronica ; famille Downtempo), 39 styles, toujours identiques au prototype 0.0.68.

0.2.0 (2026-12-10, « aussi bien que le prototype », bloc 1) : édition à la souris sur la grille (pas écrits respectés par le générateur comme les edits du prototype, petit point orange), cadenas par piste (copie figée A et B, ni variation ni fill), annuler/rétablir (notes, verrous, mutations, style, mémoires), copier A↔B, effacer mes notes, 16 mémoires avec bascule quantisée Temps/Mesure/Cycle (paramètre `bascule`), états gardés (éditions et mémoires dans l'état du plugin). Tests ajoutés : édition + annuler, verrou contre mutation, bascule pile à la mesure suivante. Fenêtre 1120 x 900.

## Décisions

- Génération dans le fil audio quand un réglage change : le moteur n'alloue rien (tableaux fixes), quelques dizaines de µs. Pas de verrou.
- Mutation piste par piste : décalage de graine par piste, gardé dans l'état (`mutations`).
- Notes courtes (au plus 0,06 noire) : jamais deux notes tenues ensemble sur une même piste, même avec swing.
- Interface dessinée à la taille 1120 x 760 puis mise à l'échelle (ratio fixe), menu Taille 75 à 150 %.

## A faire (ordre proposé)

1. Fait en 0.2 : édition, verrous, 16 mémoires et bascule. Reste : banques A-D, noms et couleurs des mémoires, pads XY.
3. Glisser un clip MIDI (cycle, partie, piste) vers le DAW, façon XO.
4. Arc (montée, vague, chute, montée sur la 2e moitié) avec fill de fin d'arc deux fois plus long.
5. Courbes CC et pitch (hats trap, percus mélodiques).
6. Ternaire et mesures impaires.
7. V2 : synthèse intégrée (boîte à rythme complète).
