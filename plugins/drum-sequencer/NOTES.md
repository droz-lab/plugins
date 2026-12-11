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

0.3.0 (2026-12-10, Zomban : « coller au prototype au max ») : grille redessinée comme le prototype (couleurs de piste du prototype, cases arrondies, notes avec liseré, rolls en barres, moustache d'écart, calques en pointillés cyan/violet, tête de lecture lumineuse, cadenas = SVG du prototype, boutons M/cadenas dessinés dans la grille), voyants Vél / Prob, modes Glisser (Vél, Prob, Écart, Roll), 4 banques x 16 mémoires avec noms et couleurs (palette du prototype), onglets Mémoires / Jeu, bloc Mutation façon prototype (dose en cases, escalier d'intensité, ambre), pads XY Forme et Montée. Couleurs du prototype gardées dans `pal` (PluginEditor.cpp) : à proposer à droz::ui (PR commun:) avant la 1.0.

0.4.0 (2026-12-10) : arc porté du prototype (arcQ / arcGR / fill de fin d'arc), identique au prototype sur 24 réglages (6 styles x 4, empreintes dans moteur_tests). Motifs de l'arc calculés à la demande dans un cache fixe (CacheArc, 21 déplacements), sans allocation dans le fil audio. Les gestes passent en double dans Reglages (mêmes seuils que le prototype). Mémoires des versions 0.2-0.3 relues (lireInstantane : 3 valeurs de plus à la fin).

0.5.0 (2026-12-10) : export MIDI façon XO. coupsDuPas (PluginProcessor) sert à la lecture ET à l'export : même vélocité (énergie, écart), même placement (swing, humain, toucher), mêmes rolls, variations, fills, arc ; test « export = lecture » au sample près. Glisser = fichier temporaire (dossier temp/Droz Drum Sequencer) + performExternalDragDropOfFiles ; clic = enregistrer (FileChooser). Pas encore de courbes CC dans l'export (elles arrivent avec les courbes). Aussi : macros de jeu dans l'onglet Jeu (demande Zomban), tempo usuel par style (RNG du prototype), paramètre `vitesse` ×½/×1/×2, tempo du clip DAW ou style.

0.6.0 (2026-12-10, Zomban : « tous les paramètres de Jeu du prototype ») : Dialogue réglable (était fixé à 40 %), type de fill (fillTypeRaw : auto, type qui tourne trié par énergie FE, type fixe), break verrouillé (fd / S.flock : graine + type gardés dans les éditions) et historique ◀ (16 breaks, tenu par l'interface à partir de la mesure du dernier fill signalée par le fil audio), variations Changent / Fixes et cadenas (vsd : on garde le numéro de cycle), groove importé (grooveFrom : vélocité et écart moyens par double-croche, dose ; remplace le swing). Identique au prototype sur 36 réglages (6 styles x 6, `empreintesJeu`). Éditions et mémoires des versions 0.2-0.5 relues (champs ajoutés à la fin, valeurs par défaut). Canal et Écoute passent dans ⚙ Préférences. Pas encore : Évolution (par cycle, globale et par piste).

0.7.0 (2026-12-10, Zomban : « les mesures impaires globales et par piste ») : paramètre `mesure` (4/4, 12/8 et 6/8 ternaires, 5/4, 7/8, 9/8, 5/8 ; N du prototype 16/12/6/20/14/18/10), pas de 1/3 de noire en ternaire (pas de swing), longueur par piste 2-32 (l.len du prototype, engrenage) : lecture `(mesure*N+pas) % len`. Moteur porté tel quel (cch/PI pour lire les motifs 16 pas en N, W12, xover par blocs de 3, hat 2, contretemps…), identique au prototype sur 64 réglages (8 styles x 8 configurations, `empreintesMesures`). Éditions passent à 32 pas (maxPas) : ancien format converti (Editions06). Bascule en ppq (temps = 1, mesure = N pas, cycle = 4 mesures). Export avec signature rythmique. Calques var/fill dessinés seulement si la piste a la longueur de la mesure.

0.8.0 (2026-12-10, liste « tout le reste », point 3 + une partie du 4) : hauteur portée du prototype (pitchPass : PGL/PMEL par famille, gammes GAM, deg ; variation de hauteur dans caseJouee, hash 64/65), identique sur 64 réglages (`empreintesHauteur`). Pas gagne aPt / pt / gl / cd ; Editions passe aux dimensions finales (16 pistes réservées, 32 pas) + réglages de piste (note, sortiePitch, ccPitch, ampPitch, solo, evolue, réserve) + Courbes ; anciens formats 0.2-0.7 convertis (Pas07, Editions06, Editions07). Courbes CC (moteur/Courbes.h : CPAR, newCC, CCP, genCC, ccVal, pCurve), identiques sur 30 réglages (`empreintesCourbes`). caseJouee : origine = base quand rien avant ni après (k == '' du prototype), sinon « souffle » divergeait. Lecture : CC des courbes envoyés quand la valeur change (dernierCC remis à -1 après un saut) ; export : même calcul, test lecture = export. Mutation des courbes : graine tirée (le prototype utilise Math.random). Panneau Courbes limité à 4 cartes (le prototype en permet 6 ; la place manque).

0.9.0 (2026-12-10, point 2) : évolution portée (evolve du prototype), identique sur 12 réglages x 6 cycles (`empreintesEvolution`). Différence voulue avec le prototype : le prototype écrit l'évolution dans ses edits (elle dérive pour toujours) ; ici elle est une fonction du numéro de cycle (dds::Evolution, cumulée depuis le cycle 0, 128 cycles au plus, garde le cycle courant et le précédent), pour un rendu déterministe (export = lecture, test avec arc sur 4 cycles). Le dialogue du prototype tire sur S.seed même quand gen() reçoit une autre graine : Reglages.graineDialogue le reproduit (sinon l'évolution divergeait). Cadenas « garder » = fige l'état du cycle qui joue dans la partie A et remet l'évolution à 0. Les tests qui comptent la note 36 retirent les courbes (une courbe de pitch peut amener un hat sur 36).

0.10.0 (2026-12-10, points 5 et 7a) : style par groupe (G1) porté du prototype (gen avec groupes : chaque groupe à style propre regénéré avec ce style, applyPerc pour le kit des percus), identique sur 12 réglages (`empreintesGroupes`). Editions.styleGroupe, ajoutees, muetLibre pris dans la réserve (taille inchangée : anciens états relus). Pistes ajoutées 12-15 : Motif et Kit passent à 16 pistes, genererPartie n'y met que les pas écrits / figés, caseJouee les rend sans fill ni variation ; coupure dans les éditions (pas de nouveaux paramètres muet_13-16, pour ne pas changer le format des mémoires). Retirer une piste remonte les suivantes (courbes comprises). Bibliothèque : XML dans userApplicationData/Droz/Drum Sequencer, pattern = Instantane en base64. Correctif : appliquer() (mémoire, annuler, pattern) ne relance plus choisirStyle via le menu Style (enApplication).

0.11.0 (2026-12-10, points 6, 7b et visite) : conditions par pas portées (passe du prototype après extremes : coups doux, hash 751/752/753, CDW), identiques sur 12 réglages (`empreintesConditions`). Lecture : PRE est retrouvé en remontant la piste (au plus 4 mesures) au lieu d'un état « dernière condition » : même rendu à la lecture, après un saut et à l'export. FILL = fill allumé ET fills permis. Compléter = completeGrid (feat, FW, refs sur 3 graines par style de la même mesure) ; style posé sans effacer (enApplication). Mémoires : 26 banques, contenu alloué au premier rangement (unique_ptr, 31 Ko chacune), nombre de banques gardé dans l'état. Visite : fichier « visite-vue » dans le dossier de la bibliothèque ; pas lancée quand le plugin est créé hors DAW (wrapperType indéfini : tests, captures).

## Décisions

- Génération dans le fil audio quand un réglage change : le moteur n'alloue rien (tableaux fixes), quelques dizaines de µs. Pas de verrou.
- Mutation piste par piste : décalage de graine par piste, gardé dans l'état (`mutations`).
- Notes courtes (au plus 0,06 noire) : jamais deux notes tenues ensemble sur une même piste, même avec swing.
- Interface dessinée à la taille 1120 x 760 puis mise à l'échelle (ratio fixe), menu Taille 75 à 150 %.

## A faire (ordre proposé)

1. Fait en 0.2-0.3 : édition, verrous, mémoires (banques, noms, couleurs), bascule, pads XY. Reste : solo, dés par piste, réglages par piste (engrenage), conditions.
3. Fait en 0.5 : glisser un clip MIDI (cycle, partie, piste) vers le DAW.
4. Fait en 0.4 : arc.
5. Fait en 0.8 : courbes CC et pitch.
6. Fait en 0.7 : ternaire, mesures impaires, longueur par piste.
7. V2 : synthèse intégrée (boîte à rythme complète).

0.12 (en cours, 2026-12-11, pas encore livrée) : réglage Dialogue retiré de l'interface à la demande de Zomban (doublon avec le geste Forme) ; le paramètre `dialogue` reste (identifiant stable) mais n'agit plus, le moteur garde 0.4 comme le prototype. Essai abandonné : le renommer « Respiration » et lui faire creuser les courbes CC sous le kick et la caisse.
0.12 (suite) : courbes vivantes (Reglages.courbesVivantes, vrai dans le plugin, faux dans les tests d'identité au prototype, donc empreintesCourbes inchangées) ; Régénération des courbes selon la dose (Zomban 2026-12-11 : changer à partir de 4, adressage à 5).
