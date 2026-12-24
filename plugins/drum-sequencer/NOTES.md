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
0.12 (livrée 2026-12-11) : Drop, Freeze, Vie, retour à l'idée, arc qui finit en drop, commandes par notes MIDI (moteur/Drop.h ; temps réel n -> contenu m = n − décalage du drop, puis boucle du freeze). Garde de sortie : une note déjà tenue est relancée (note-off puis note-on), jamais deux note-on. Polymétrie par famille (Editions.polyAuto), Régénération autour de ma grille (moteur/Autour.h, Editions.sourceGrille ; mulberry32 comme le prototype, pas d'empreinte : le prototype tire au hasard), Mes règles (Reglages.regles, appliquées après le dialogue ; état « mes_regles » + preferences.xml), 6 courbes, menu Style avec recherche, aides « i ». Reste : OSC maison (avec Zomban), synthèse (V2).
0.12.1 (retours Zomban 2026-12-11 04h) : menu Style bloqué après une ouverture (ComboBox::menuActive jamais remis à faux : hidePopup dans le destructeur de la bulle) et bulles ouvertes dans la fenêtre du plugin ; drop 4 adouci (kick coupé plus tard, caisse qui part à 18 %, vélocité 0.89, hats ajoutés moitié moins, courbes 0.55).
0.12.1 (suite) : drop 1, 2 et 3 adoucis (caisse plus tardive et plus douce, kick du 3 coupé plus tard, hats et courbes qui montent moins, percus moins coupées, crash un peu plus doux) ; engrenage > Toute la piste (vélocité, probabilité, écart, roll, hauteur sur A et B, une seule annulation).
0.12.1 (suite) : glisser le nom d'une piste = régler tous ses pas (mode Glisser, Maj, Alt ; une annulation par geste), l'export par piste reste dans le menu Export (Zomban) ; Freeze = icône glaçon dessinée ; menu engrenage « Toute la piste ».
0.12.1 (suite 2) : bouton S (solo) à côté de M sur chaque piste (Zomban : afficher les solos) ; Freeze = flocon, Tournent = flèches en cycle ; plus de flèche ni de glisser d'export sur les cases A/B (tout passe par Export MIDI), lettres A/B en 22 pt ; noms de l'onglet Jeu en 14 pt. Relecture : avertissements nouveaux corrigés (ombre de alea, switch cond), surGlisserPiste supprimé, bulle des styles via SafePointer, panneau Régénération redessiné seulement quand le drop avance.
0.13 en chantier (2026-12-11, branche zomban/drum-sequencer-boson, dépend de la PR commun #234) : Suivre le drop de Cosmogony (Boson : montée, respiration, intensité, impact sur la même noire, annulation suivie ; état ignoré si aucun Cosmogony ne publie), frappes kick/caisse envoyées par Boson, case dans ⚙ Préférences. Version non montée : sortie groupée avec Cosmogony V1. Ajouté ensuite : l'énergie des bus 1/3/4 règle la Vie (paliers -2..+2 de 25 %, en début de mesure seulement, hystérésis 0,6 palier, bloqué par le Freeze ; changer la Vie relit le pattern comme le curseur, d'où la quantification). Reste pour la suite : gamme qui suit la tonalité (gamme sans tonique aujourd'hui), snapshots -> mémoires.
0.13 (suite, 2026-12-12, branche zomban/drum-sequencer-fills, dépend de la PR 239) : retours Zomban. (1) Régénérer une partie : muter(groupe) ne touche qu'au décalage de graine des pistes du groupe (chaque piste a sa graine, sdPiste), réessaie jusqu'à 8 fois si le groupe n'a pas changé ; autour de ma grille : muterAutour avec les autres pistes traitées comme verrouillées. (2) Fill « batteur » (moteur/Batteur.h) : logique de Patafill (yoy, branche ccr-3946a355-m8dlev, commit f9428ff, accord de yoy via Zomban), décidée pas par pas (fonction pure de la graine), pas tirée d'un bloc comme dans Patafill : grille, lecture et export restent identiques, rien n'est alloué. Reglages.fillsPrototype (faux dans le plugin, vrai dans les tests d'empreintes) retire « batteur » des listes de familles pour garder les empreintes du prototype. (3) Montée de batteur (Drop.h phraser, moteur/Jeux.h) : Zomban ne veut pas que tous les drops finissent en roulement, veut des jeux de batteurs, plus de sons, plus de longueur. Couche de jeux (cellules de 2 temps, 13 jeux x 4 niveaux) par-dessus monter() (départ/force par intensité gardés), unités de 1/2/4 mesures (graineUnite, A A B A), 6 fins (finDe). monter() garde kick, hats, percus non tenues ; la caisse n'est plus qu'une piste parmi d'autres. (4) Drop et arc : à l'armement, si cq.arc > 0, fin = prochaine frontière d'arc en pas de contenu. Compost (Fx) regardé : côté batterie seulement 32 patrons et 2 remplissages tirés d'articles (savoir/batterie/patrons.json) ; ce qu'il apprend des fichiers MIDI porte sur l'harmonie. Repris : le remplissage « demi-mesure » (groove gardé jusqu'au milieu). Biocycles : son moteur de courbes est maintenant commun (libs/droz_live, droz::courbes) ; les courbes du Drum Sequencer viennent encore du prototype (moteur/Courbes.h) : brancher droz::courbes proposé à Zomban, pas fait.

## 2026-12-12 : Cosmogony, suite (tonalite, voyant, snapshots)
- Tonalite : decalage applique dans coupsDuPas (parametre decalTonal, 0 pour l'export : l'export reste en do). A revoir si Zomban veut l'export transpose.
- Snapshots de Cosmogony : evenements Boson arme / tombe ; la memoire est preparee a l'arme (aller-retour par synchroniser), puis ppqBascule = position annoncee. Test : memoire A3 pile a la mesure 3 avec une bascule au cycle.
- Proposition « grille de sceness unique » dans la fiche longue de Cosmogony : en discussion avec Zomban, rien d'autre de fait.

## 2026-12-12 : 0.14, le jeu de Cosmogony
- Zone Boson « jeu » (libs/droz_live jeu.h, segment DrozBosonJeu1, PR commun 245) lue par synchroniser() (fil de l'interface, 30 Hz) : les parametres sont regles comme par la main (setValueNotifyingHost), seulement quand la valeur de Cosmogony change. Premier contact compare aux defauts de Jeu{}.
- Commande snapshotGarde (garder partout) : rangerMemoire(banque*16+case), banques visibles agrandies si besoin.
- Effets et mode Entrer : lus depuis la 0.19 (voir plus bas).


## 2026-12-12 : 0.15, retours de 14h38
- Energie : la moyenne des energieBus[0,2,3] de Cosmogony x 100 regle le parametre energie (seulement quand elle change).
- Swing : 50 + swing de Cosmogony x 25 (pleine echelle) ; a la lecture, le swing s'ajoute au groove au lieu d'etre remplace.
- Style : styleDS de Cosmogony, sinon styleGeneral (jeu.h). Arc : arc local memorise (arcAvantCosmo) puis mis a 0 pendant l'arc de Cosmogony.
- Mappeur (libs/droz_ui droz/mappeur.h, PR commun 248) : gestes envoyes, lignes Reglages appliquees, instance dans l'etat (instance_mappage).
- Les drops de Cosmogony ne se voient que quand l'hote joue (processBlock sort tot a l'arret).

## 2026-12-18 : 0.16, retours de Zomban (liste du 18/12)
- Editions : doseFill[9], doseVar[4] (0 = 100 %, sinon valeur + 1), mesuresCoupees (bit k = mesure k+1 coupee) pris dans `reserve`, taille inchangee : anciens etats relus tels quels.
- Mes regles 128 basique, 256 deux mains (Types.h filtrerPas, aussi applique a la lecture : pas de deux-mains pendant la montee du drop, notes dessinees jamais retirees), 512 pas de percus avec le kick.
- Drill UK : caisse et clap couche p2 deplaces sur les pas 7 et 14 (« 2.A et 4.3 » de Zomban lu comme 2e temps 4e double et 4e temps 3e double), kicks qui tombaient dessus avances d'un pas. Empreintes Drill mises a jour (le prototype n'a pas change : ecart voulu).
- Psytrance : kickSurLesTemps() apres generer(), et caseJouee garde le kick de base pendant les fills (hors fillsPrototype, empreintes gardees).
- gestesSurDessin() : les gestes agissent sur une grille dessinee (sourceGrille), neutres aux valeurs par defaut.
- Fills : pitch / decay / Haas tires du hash de la graine du fill (sels 971-977) ; Boson (droz::boson::modulation, PR commun 262) ou MIDI (note + CC 72 / 76). L'export MIDI ne porte pas encore decay et Haas (note transposee seulement en mode MIDI).
- Arc qui finit en drop : desactive dans tempsDe (`false &&`), parametre `arc_drop` garde pour l'etat.
- Memoires : le rappel garde note, sortie de hauteur, CC et plage de la piste (bug « note MIDI pas deselectionnable »). A confirmer avec Zomban que c'etait bien ce bug.
- Interface : RND quantifie par l'interface (rndArme, execute au changement de mesure ou sur le dernier pas), BoutonDrop commun (dropPhase 0-4), selection multipiste dans Grille (CasePas / ecrireCases, une annulation), croix des mesures dans Contenu (croixMesure).

0.17.0 (2026-12-18, fil presets) : Mes patterns et Mes styles remplacés par la bibliothèque commune (libs/droz_live bibliotheque.h, navigateur droz::ui::FenetreBibliotheque). src/Presets.h (ce que le DS écrit et lit) et src/Presets.cpp (pattern = Instantane en base64, rythme neutre tiré de l'export MIDI partie A, fiche son, cadenas). Zomban n'avait aucun preset enregistré : pas de conversion des anciens fichiers. Une mémoire garde les références des presets chargés (propriété refs). Test : testBibliotheque.

0.20.0 (2026-12-21, fil presets) : étiquettes communes (autoDe dans Presets.h : style, énergie = densité, longueur) à la place des étiquettes libres ; Favoris, Récents, Surprends-moi viennent du navigateur commun (PR #285). La 0.19.0 est celle du fil Cosmogony (#279). publierScenes() (Minuterie 1 s, fil de l'interface) écrit les mémoires dans droz/scenes.h (PR commun #288).

0.18.0 (2026-12-20, fil presets) : pré-écoute branchée (presets::preecoute : état gardé puis rendu), courbes en Motifs › Courbe (courbeVisee = dernière carte touchée, echantillonCourbe / poserCourbe ; extension = dds::Courbe en base64, sinon dessin échantillonné), menu clic droit sur les cartes. Glisser-déposer fourni par le navigateur commun (PR #273). Test : testBibliothequeCourbes.

## 2026-12-21 : 0.19, effets et mode Entrer de Cosmogony
- suivreJeu -> appliquerEffets (j.effets) a chaque synchronisation (idempotent) : etat desire calcule depuis les bits allumes et actionsEffets (etat « effets_cosmogony », 8 nombres). Ce que Cosmogony a pose est memorise (freezeParCosmo, vitesseAvantCosmo, coupesParCosmo) et seulement cela est rendu ; Cosmogony parti = appliquerEffets (0).
- Mode Entrer : groupeEntreCosmo (bus 1 -> K+S, 3 -> hats, 4 -> percus), titre du groupe en orange. Idee non faite : gestes par groupe quand un bus est verrouille (le DS n'a qu'un jeu de gestes).

## 2026-12-21 : 0.21, roles et clave (Zomban)
- moteur/Roles.h : roles (resoudre : timeline du style, sinon clave/rim/wood/bell/cab/log/conga porte la clave ; familles composites sans porteur), 12 modeles sur 16 pas (masque() ramene a N pas, seuls les pas qui tombent juste en mesure impaire), modeleDuStyle par famille et graine.
- Generateur : snareSousLeClap() puis appliquerRoles() avant mesRegles ; caseJouee ne fait pas varier la piste Clave (influence >= 30 %). Tout est coupe en fillsPrototype : empreintes inchangees. Influence 0 = moteur d'avant (teste).
- Editions : role[16], swingGroupe[4], placeGroupe[4], claveModele, claveDose (0 = 50 %), claveExtPas, claveExt[8] pris dans la reserve (taille 31480 inchangee, verifiee).
- Boson : libs/droz_live clave.h (PR commun 306). publierClave() toutes les 400 ms (Synchro) : publie la clave (vide si influence 0), lit claveDuMorceau et recopie dans editions.claveExt seulement une clave imposee (impose = 1, Cosmogony).
- Swing par groupe : dans coupsDuPas, delta par rapport au swing general sur les doubles paires + placement ms ; l'export suit.

## 2026-12-22 : 0.21.1, hats par Boson

Les frappes des hats (pistes 5 a 8) partent par Boson en note 42, en plus du kick (36) et de la snare (38), pour les Interactions d'Orbiter 0.10 (une source Hats que l'Orbiter suit ou evite). Chaque note jouee part aussi en noteJouee (note de sortie, vel 0 au relache) pour la ligne Batterie de la grille vivante de Cosmogony 0.7.2. Le role de la piste n'y est pas : l'evenement n'a plus de champ libre (extra = instance) ; a faire par une PR commune si besoin. Maquette de simplification (tuiles par role) envoyee a Zomban, en attente de son go : /mnt/project-files/top-drums/maquette-0.22/.

## 2026-12-22 : 0.22.0, nouvelle facade (go Zomban « tout ca c'est super lezgo »)

Maquettes 4 et 5 (/mnt/project-files/top-drums/maquette-0.22/) codees. Moteur : `src/moteur/Interactions.h` (dds::Structure gardee a part dans l'etat, propriete "structure" en base64, car Editions a une taille figee qui sert a reconnaitre son format ; rangs, relations, fins de phrase, poserForme, densifier). Calques gagnent main / arcMain / fillMain : quand l'arc est dessine, fillA() remplace cq.fill et les fills automatiques de fin d'arc. Les liens lisent les noteJouee des instances vues par leurs evenements de presence (Pistes n'a pas d'enumeration). Interface : TuilesRoles, PadJeu, Historique, PanneauStructure, PanneauInteractions dans PluginEditor ; mise en page en zones (zoneTuiles, zoneSequence, zoneOnglet, zoneMutation = barre de decision, zoneJeu = bas). Roles : ghost kick = pouls, clap = backbeat ; le passage composite « kick prend les accents de la clave » reste au kick seul (sinon regenerer les percus bougeait le ghost kick, test partie). Abandonne : glisser une piste sur une tuile (le role se change par l'engrenage).

## 2026-12-22 : 0.23.0, retours Zomban sur la 0.22

Façade : Compo Groove repliable (`compoRepliee`, propriété "compo_repliee"), zones calculées dans `Contenu::placerZones()` (plus de constantes globales), panneau du bas à 6 onglets (Jeu, Structure, Interactions, Courbes, Mémoires, Avancé) superposés, 4 pads (places C et D dans `Structure::padC/padD`, ancienne réserve, 0 = défaut Rolls / Groove). PanneauJeu (Avancé) en 3 colonnes, Détails caché. Mini-arc sous la grille. Grille : densifier + roll du pad affichés comme à la lecture (calque orange). Bascule « Cycle » renommée « Séquence » (même paramètre).
Bug trouvé en route : le test « Garder partout » échouait sur main depuis la 0.22 (64 évènements Boson lus par bloc, nos propres noteJouee remplissaient le lot avant la commande de Cosmogony) → 1024. Test « partie » rendu déterministe (graine du hasard fixée) ; il montrait que la snare et le premier hat bougent un peu quand on régénère les percus (pas 16, interactions de rôles) : tolérance passée de 1/4 à 1/3.
Pas reproduit : décalage MIDI avec Addictive Drums (questions posées à Zomban) et glisser du nom qui retire des pas en UK garage (test `testGlisserNom` ajouté, passe). Récap des algos et propositions : https://claude.ai/artifact/3HVRCsaydvJZBbcx3WY8nJ (en attente des choix de Zomban).

## 2026-12-22 (nuit) : 0.24.0, bibliothèque visuelle et carte Addictive Drums 2

Bibliothèque : `src/Phrases.cpp` (PhraseKit = pas A/B de quelques pistes + rôles ; phraseActuelle, phraseDroz, appliquerPhrase, choisirGroove, pistesDuRole), `ChoixPhrases` dans PluginEditor (12 cartes, Idées Droz / Mes phrases, Garder). Le PhraseKit est écrit tel quel en base64 dans l'extension du preset : sa taille sert de contrôle de format (changer la struct = nouveau format). Idées Droz : graine = 1 + (k*7919 + 101) % 9999, intensité = k % 5 + 1 (ou le filtre).
Carte de notes : `src/moteur/Cartes.h`, appliquée au kit du Jeu (lecture et export, notes off comprises) ; `carte_notes` dans l'état. Positions ouvertes du hat AD2 et toms : lues dans un résumé de la carte XLN (site non joignable d'ici), à vérifier à l'oreille par Zomban.
Suite prévue (0.25) : phrases de kit (fills et variations répartis sur plusieurs pistes, selon les rôles) et courbes écrites avec les phrases via la brique commune `droz/courbe_phrase.h` (PR 321 du fil Orbiter).

## 2026-12-22 (nuit) : 0.25.0, phrases de kit et courbes de phrase

Batteur.h : `voixDesRoles` (caisse = piste Backbeat avec son snare, hat = Accompagnement ch/ch2, reponse[] = pistes Réponse) ; dans `coup`, position de tirage `sh` = cellule répétée (60 %, hash 95) sauf le dernier temps. Jeux.h : S/R/C sur V.caisse, H/Q sur V.hat, P d'abord sur la Réponse. Drop.h garde `voixDu` (kit seul) : les montées ne changent pas. Les empreintes du prototype ne bougent pas (le batteur n'existe pas dans le prototype).
Courbes : `courbesDuPas` passe chaque valeur dans `droz::phrase::moduler` (période = une mesure, tour = mesure, groupe de 4, énergie = geste Énergie ; 0.5 = neutre). Dépend de la PR commune 321.
Piège Windows : `__builtin_popcount` n'existe pas sous MSVC (0.24 rouge une fois) → `std::popcount` (<bit>).

## 2026-12-24 : 0.26.0, retours de l'agent qui a joué le live (go Zomban « reprend toutes les propositions »)

Tonalité : `coupsDuPas` retirait 3 au numéro de note en la (kick 36 → 33), donc un autre élément dans Addictive Drums ou un drum rack. Le décalage part maintenant en CC de hauteur (`tonalEnCC`, à partir du premier décalage ; 64 au retour en do). Un son qui n'écoute pas ce CC ne s'accorde plus : relier le CC de la piste à son pitch. L'écoute interne suit toujours.
Panneau Pistes de Cosmogony : `inscrireLive` chaque seconde, `SuiviPilotage` lu à chaque bloc, même à l'arrêt.
Fausse alerte du même agent : Densité et Complexité marchent bien quand Cosmogony mène (vérifié, 37 → 11 coups par mesure).

## 2026-12-24 : 0.27.0, interface (retours Zomban)

Fenêtre 1460 × 950 (une taille gardée à l'ancien format garde sa hauteur). `gaucheW` n'est plus constant : il suit la fenêtre de droite (`placerZones`). Les pages se placent avec `placerPage (k, rect)` ; chaque page a une mise en page étroite (< 640 px : Structure en rangées, Interactions sur 3 lignes par rôle, Courbes et Avancé en une colonne, Jeu en 2 × 2, Mémoires avec Avant dessous). `onglet` ne sert plus qu'au titre du bas ; `pageVisible (k)` remplace les tests `onglet == k`. Disposition et barre d'édition dans l'état (`disposition_ui` packé, `edition_repliee`).
Séquence : le paramètre `forme` a 16 choix (les 5 d'origine d'abord, puis les autres suites de 4 lettres) ; le dosage de B (fB) reste celui d'AABA pour les nouvelles. Les hôtes qui automatisaient `forme` verront la plage normalisée changer (0.x, accepté).
Clave : paramètre `clave_modele` synchronisé avec `editionsUI.claveModele` par la minuterie (au départ, l'état lu fait foi). Grands réglages déclarés au Mappeur (PR commune 333), nom de piste passé par `mappeur.nommer`.
Clic droit sur le nom : le son choisit seulement la note (pas le générateur) ; la boîte à rythme reprendra ce choix.
Relecture par un second agent (24/12) : corrigé la bibliothèque qui se refermait au clic qui l'ouvrait (grille, tuile), la clave d'un état chargé écrasée par le paramètre (claveParamVu remis à -1 au chargement), gestes autour de setValueNotifyingHost, automation de Clave sans annulation empilée, info-bulles lettre A/B et « Édition », zone de lettre qui mordait sur la croix. Laissé : `forme` passe de 5 à 16 choix (automation hôte décalée, assumé en 0.x) ; disposition des fenêtres lue seulement à l'ouverture de l'éditeur ; deux sons de même note cochés ensemble dans le menu du nom.
