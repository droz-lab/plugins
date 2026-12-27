# Droz Orbiter

Responsable : zomban

## But

Générateur MIDI du live à rôles, une instance par piste, qui suit Cosmogony (Boson) et écrit ses parties avec le
moteur de Compost (lié, pas copié ; accord de Fx). Proposition complète : https://claude.ai/artifact/LiuKM5oH8zruuzWYFKH5jc

## Etat

- 27/12, 0.23.1 (relecture de solidite, aucune nouveaute) : a la fermeture, l'atelier finit son calcul au lieu d'etre coupe de force apres 2 s.
- 26/12, 0.23.0 (Zomban) : tablette, notes propres 102 / 103 = idée précédente / suivante du jeu (96 premières cartes), étiquette 1 = son numéro.
- 25/12, 0.17.0 (Zomban) : pilotable depuis TouchOSC par Cosmogony 0.11 (`droz/telecommande.h`). Étiquette 0 = nom du jeu ; notes propres 100 / 101 = jeu précédent / suivant. `instance` se tire avant `telecommander`.
- 24/12, 0.13.0 (retours de l'agent qui a joué le live, « reprend toutes les propositions » de Zomban) :
  - Ear candy : `placesPrises` ; à partir de 12 doubles croches occupées sur 16, seuls le kick et la snare gardent leur place.
  - Nappe : `nappe_evite`. Le fil audio note les attaques des Orbiter mélodiques (`melodie`, 1024 cases atomiques),
    l'atelier déplace d'une octave les notes à un demi-ton (`eviterMelodie`) et relit pendant la dernière mesure du tour.
    Hors de la clé de table, sinon la nappe basculerait sans arrêt. Mesuré sur deux sets du live : 9 % et 6 % du temps en
    frottement avant, 0 % après. La nappe suit ce que le lead a joué au tour d'avant : un lead tout neuf peut frotter un tour.
  - Réponse : phrases de 4 mesures au plus (une réponse sur 8 mesures avant). `reponse_8` dans l'état garde les anciens projets.
  - Boson v2 : `inscrireLive`, `SuiviPilotage` (couper, solo, figer, régénérer). Pas encore lus : valeurs propres (V), rang,
    façon, fin de phrase.
  - Laissé : `cycleCourant` et `positionVue` sont lus séparément par l'atelier, la relecture de la nappe peut sauter un tour (rare).
- 22/12 (0.12.0) : le test instable « sub : 0 notes » était un vrai bug : les silences de la Vie pouvaient vider
  une idée de 1 à 3 notes (environ une graine sur 30). Les notes de structure d'une idée de 3 notes ou moins ne
  tombent plus aux silences. Test : 60 graines, aucun sub muet.
- 22/12, 0.12.0 (Zomban : « lance tout et je teste demain ») : courbe de phrase (PR commune 321
  droz/courbe_phrase.h, même brique que le DS). jouerPhrase() après jouerCourbes (évènements recalculés seulement quand
  la table ou le rôle change, tableau sur le tas), dessin sous les notes (VuePartie, 256 points pour le trait, 64 pour
  la courbe dessinée), phraseMain en atomics. Choix par défaut (Zomban n'a pas répondu, pris par le coordinateur) :
  allumée sur CC 74, joue avec Biocycles lié, visible et redessinable sous la grille.
- 22/12, 0.11.0 (Zomban : « fais toutes les modifs d'Orbiter pour demain ») : touches 1, 2, 3 pour les outils, force
  écrite dans chaque note, pads XY (Facade.h PadXY : Énergie/Vie, Registre/Clave ; les potards restent cachés pour
  garder leurs attaches), Vie en entier dans la page Jeu (cellulesVie enfants de l'éditeur, tiroirVie plus ouvert),
  doses des Interactions retirées (doses fixes : Évite 100 %, Suit 60 %).
- 22/12, 0.10.0 (go de Zomban, « envoi direct SC ») : nouvelle façade d'après la maquette
  /mnt/project-files/orbiter/maquette-0.10/ (tuiles des rôles, vignettes des jeux, Varier + cible, bande Avant,
  4 potards + tiroir Avancé, onglets en colonne), onglet Interactions (Kick, Snare, Hats, Clave, Orbiter A/B ; moteur
  appliquerSource dans PluginProcessor.cpp), outils Sélection / Crayon / Gomme, force à la souris, copier/coller de
  mesure par le presse-papiers. Correction du décalage son / image : lireVue montre la table dont la version = celle
  qui joue (anneau des 3 dernières tables publiées). Vignettes : l'atelier compose 3 jeux par tour (graine fixe), pas
  de travail dans le fil audio. Hats : le DS les publie en note 42 à partir de sa 0.21.1 (fil DS). Décision : le kick à
  100 % sur sub/basse/percs garde l'ancien chemin (kick posé dans l'idée) pour ne pas changer les projets existants.

- 12/12 : plugin créé, renommé Droz Orbiter (choix de Zomban ; dossier orbiter, code Orb1). Sortie visée : 0.3
  complète avec 8 rôles (carte de décision du 12/12).
- Fait (12/12) : socle (moteur de Compost lié, harmonie Boson, idée en fonctions, 8 rôles, Vie, 5 paliers, drops,
  gestes, Freeze), mémoires 16 x 16 avec snapshots de Cosmogony, Program Change / CC de sélecteur, 4 à 8 courbes CC
  (droz::courbes), dés par groupe, kick du DS (Suit / Évite), interface à 4 onglets.
- Fait aussi : Source::orbiter, Mappeur (looper de Cosmogony en mode mapping), style général du live traduit
  (styles du DS vers les 6 d'Orbiter), arc de Cosmogony (déjà dans l'énergie publiée, affiché dans le pied).
- 0.3.0 publiée le 12/12 (go de Zomban : « on finit orbiter »), collection JAM.
- Après la 0.3 : cadenas des dés, plages des dés par style, ducking CC, zone pistes Boson, Capture.

- 20/12 (carte, Zomban : « Les 4 nouveaux rôles ») : Acid, Percs synthé, Ear candy FX, Transitions (index 8 à 11 du
  paramètre `role`, même ordre que les rôles de Boson v2). Moteurs dans libs/droz_gen (PR commun 276) : euclide.h,
  percs.h, acid.h (corpus de 24 motifs, statistiques seulement), rare.h. Transitions : compost::composerFx tel quel (pas
  de modification du moteur de Compost). Nouveau dans la table : CC par attaque (ccA/ccB), hauteur fixe, notes sans
  hauteur (rafale de CC), groupe (objet d'ear candy) ; drop joué à part (tableDrop, date de l'impact de Boson).
  Sortie en 0.6.0 (0.5.0 = lien Biocycles, 0.5.1 = presets). Go de Zomban le 21/12.

- 21/12 (Zomban : « fais les motifs maison, en prenant en compte la théorie des bons patterns acid ») : corpus acid de
  188 motifs, 11 familles, règles de ligne (reglesAcid dans libs/droz_gen/acid.h). Monthly Acid Pattern : feuilles en
  images seulement (groupe Facebook), Bandcamp « all rights reserved », non repris. Sortie 0.6.1.
- 21/12 (retours de Zomban, fil « Faire évoluer Orbiter ») : mode Gamme = seulement les notes de la gamme
  (gen::rangerDansLaGamme apres l'interpretation) ; menu par case au-dessus du rouleau (accord, emprunts, couleur, 7e,
  demi-mesures, joindre) qui passe par chargerGrille, grille gardee dans l'etat (`grille_main`) ; Capturer dans le menu
  Bibliotheque ; engrenage = taille + page Sortie (onglet Sortie cache) ; Ctrl+Z/Ctrl+Y (photos de l'apvts prises par
  l'editeur quand aucun bouton de souris n'est tenu, 64 au plus ; la grille a la main et la graine n'y sont pas) ;
  icones communes (PR commun : droz/icones.h) ; tiroir Vie en 3 groupes avec une ligne sous chaque reglage, fond opaque.

- 21/12 (après-midi) : 0.8.0. Zomban : « édition complète dans la grille, onglets en bas avec la grille qui se resize
  mais reste visible, choix des idées trop fouillis, fais un retour et des propositions, lance directement ». Édition :
  VuePartie copie la table jouée, l'édite (geste deplacer / longueur), puis PluginProcessor::imposerNotes (octave du
  réglage retirée, gen::enFonctions sur l'harmonie affichée, ideeFixe) ; la copie reste dessinée jusqu'à la nouvelle
  version de la table. Phrase imposée gardée dans l'état (`phrase_jouee` via presetPhrase/chargerPresetPhrase).
  Ctrl+Z : ordre commun entre l'historique des réglages et les éditions de notes. Retour et propositions (cadenas de
  la partie éditée, vélocité à la souris, copier/coller une mesure, écoute au clic, familles d'autres rôles, zoom) :
  https://claude.ai/artifact/5sn7HbDkjHEUtDKzxg7kYL

### 0.8.1 (21/12)
- Sortie 0.8.0 rouge sous Windows : le test « la partie editee revient avec le projet » suivait la grille de Cosmogony, qu'un autre test lance en parallele publiait. Le test regle maintenant la grille en Autonome. Rien ne change dans le plugin.

### 0.8.2 (21/12)
- La sortie 0.8.0/0.8.1 etait rouge sous Windows (test « la partie editee revient avec le projet »). Cause : la cle des reglages du role hachait la structure `ReglagesRole` entiere, octets de bourrage compris (apres les bool), et ces octets sont indetermines sous MSVC. La cle changeait d'un appel a l'autre. L'idee pouvait se recomposer sans raison, et la partie imposee (bibliotheque, edition a la main, rechargement du projet) se perdait. La cle se fait maintenant champ par champ (`cleReglages`). Nouveau champ dans `ReglagesRole` = l'ajouter a `cleReglages`.
- Au passage, la partie editee se recharge apres `apvts.replaceState` (l'atelier la prend avec les reglages du projet). Le test affiche un diagnostic s'il echoue.

### 0.9.0 (21/12)
- Clave du morceau (choix de Zomban « Tout : rôles, clave, swing, Boson », fil du DS ; PR commun 306 `droz/clave.h`). Réglage `clave` (50 %) pour sub, basse, arpège, acid et percs : la vélocité suit les accents, et au-delà de 50 % la basse se pose sur les accents libres voisins. Lu dans l'atelier (`claveDuMorceau`) ; le numéro de la clave et la dose entrent dans la clé de la table. Test : écart de vélocité accents/autres de 4 sans à 46 avec.

## Decisions et lecons

- L'idée est gardée en fonctions (degré d'accord / de gamme, octave, approche) pour survivre aux changements de grille.
- Le générateur écrit l'idée, les variations et les drops ; Zomban active et dose (commentaire du 12/12).
- Courbes CC : 4 en façade (macros), bouton + jusqu'à 8.
- Dés par groupe (Rythme, Hauteurs, Timbre, Vie, Tout), cadenas par réglage.
- Zone pistes de Boson (annuaire, parties, commandes par piste) : dans une 3e zone partagée ou à la suite de
  libs/droz_live/include/droz/jeu.h, jamais dans le segment Boson v1 (accord avec le fil Cosmogony).

## 2026-12-12 : Cosmogony invisible (corrige)
- maintenantMs utilisait currentTimeMillis (date) alors que le pouls du meneur Boson est en getMillisecondCounter()+1 : meneurVivant toujours faux. Meme horloge que Cosmogony desormais, test ajoute.

## 2026-12-12 : choix et vérifications
- Program Change : Analog Lab V les suit depuis un clip ou un plugin (Bank MSB playlist, LSB song, Program preset ;
  pas Analog Lab Play). Vital les ignore volontairement (forum Vital) : CC vers un sélecteur d'instruments Bitwig.
- Graine tirée au hasard par instance (deux basses sur deux pistes ne jouent pas pareil) ; gardée dans l'état.
- Sortie MIDI écrite dans un tampon préparé puis échangée (comme le DS) : aucune allocation dans processBlock.
- Le PC d'une mémoire part à sa bascule, pas avant (drapeau rappelEnCours pendant que l'atelier applique la case).

## 2026-12-12 : sortie 0.3.0 bloquee par pluginval (corrige)
- Le run Sortie a plante (code 139) dans pluginval Linux, « Open plugin (cold) », environ 1 fois sur 5 : le
  constructeur chargeait la base de Compost et composait sur le fil des messages. Composer seulement dans l'atelier :
  0 plantage sur 20 essais en local.

## 2026-12-18 : notes et nom de piste pour Cosmogony
- Chaque note jouee (et son relache) part aussi en evenement Boson `note` (publierNote, a cote d'ecouteNote) : Cosmogony
  les montre dans sa grille vivante, une couleur par Orbiter.
- updateTrackProperties pose le nom de la piste dans la zone Pistes (Qui ecoute de Cosmogony), quitter au destructeur.

## 2026-12-18 : 0.4.0
- Retours de Zomban du 18/12, propositions validées (fiche https://claude.ai/artifact/5NtkXWmSYECGqXwcnog7ZV).
- Fait : grille autonome (moteur/Grille.cpp, generateur de progressions de Compost ; case « Reçoit les macros » qui
  ignore aussi les snapshots), réglages propres à chaque rôle (repris de Compost, aucune modification de son moteur),
  Subdivision + 3 jeux de basse 16e écrits par Orbiter, Vie en détail (9 doses, évolution, mémoire), glide, Kick montré
  pour sub/basse, rouleau de piano Gamme/Chromatique avec les notes de l'accord teintées, tiroirs Vie et Grille.
- maxNotes passe à 2048 (doubles croches + ornements). Le paramètre `jeu` va de 0 à 27.
- Pas fait ici : lien Biocycles (0.5, il faut que Biocycles lise les Pistes), 16 patterns (fil Presets), Choisir.
- Lecon : un chiffrage de Compost se lit relatif au mode (bVI en mineur = VI bémol, pas V) : garder le degré écrit.

## 0.5.0 (2026-12-21) : lien Biocycles
- Demande de Zomban du 18/12, point 1 du récap du 20/12 (go). PR commun : zone partagée `DrozBosonLiens1`
  (libs/droz_live liens.h) + `Pistes::chercher`. Orbiter est le meneur : l'atelier (`entretenirLien`, toutes les
  20 ms) tient sa case (énergie jouée, `harmonie.cycle`, phase du drop, `etat.mesureImpact` numéroté). Biocycles
  retrouve l'Orbiter de sa piste par le nom de piste et signe dans la case ; signe de moins de 2 s = `biocyclesLie`.
- Lié : `jouerCourbes` n'envoie rien (sauf `garder_courbes`), onglet Courbes caché, bouton « Biocycles lié » (menu :
  Garder les courbes d'Orbiter). Tests : 7 vérifications « lien » dans plugin_tests (l'atelier entretient aussi le lien
  en parallèle : le test attend que l'état se pose).
- Vu en passant : « sub : 0 notes » échoue environ 1 fois sur 25 dans plugin_tests (déjà là, graine tirée au hasard).
- Pas fait : inscription dans Boson v2 (PR commun #280 du fil Cosmogony, à brancher après sa fusion).

## 0.4.1 (2026-12-18, fil presets)

- Bibliothèque de presets commune (libs/droz_live bibliotheque.h, navigateur droz::ui::FenetreBibliotheque). src/Presets.h (ce
  qu'Orbiter écrit et lit) et src/Presets.cpp (phrase = idée en fonctions sérialisée + réglages du rôle + graine).
- Point d'entrée unique dans l'atelier : `ideeFixe` (travailler). Une phrase chargée remplace l'idée composée tant que
  `cleIdeeFixe()` (rôle, graine, mutation, réglages du rôle) ne change pas ; le style du live peut changer sans la perdre.
- Banque de 16 patterns dans l'état (PATTERNS), cadenas dans `cadenas_bibliotheque`.
- Pas fait : charger une grille de la bibliothèque (Motifs › Harmonie) dans la grille autonome ; une mémoire ne garde
  pas la phrase chargée (seulement sa graine) : passer par la banque de patterns.

## 0.5.1 (2026-12-21, fil presets)

- phraseNeutre() remplit le contexte (tonique transposée, masque, grille) ; contexteActuel() pour Client::contexte.
- chargerPresetPhrase : sans fonctions, ou lecture gamme/fixe, rend la phrase (biblio::rendre) puis gen::enFonctions sur
  l'harmonie qui joue. Une phrase sans fonctions n'est plus refusée (test mis à jour).
- publierScenes() : appelée par l'atelier (1 fois par seconde), écrit les mémoires dans droz/scenes.h (PR commun #288).
- Étiquettes : autoDe() (rôle, style, énergie si source Fixe, longueur, ton) remplace les étiquettes libres.

## 0.4.2 (2026-12-20, fil presets)

- Memoire::phrase (texte du preset Phrase) remplie par capturer() quand ideeFixeActive ; appliquerMemoire la recharge
  (chargerPresetPhrase) si le cadenas M est ouvert ; gardée dans l'état (propriété "phrase" des M).
- Grille imposée (Presets.cpp chargerGrille) : grilleImposee sous verrouIdee, appliquée dans travailler() à la place du
  générateur tant que graineGrille ne change pas (Générer) ; harmonieDe sur un Etat construit (tonique, gamme du tiroir).
- Pré-écoute : presets::preecoute (commun #273).

## 2026-12-22 : 0.11.0 (repris de la PR 311), silence du drop au bon endroit (Zomban)
- Bug : Orbiter se taisait une mesure APRES l'impact. La respiration vidait la table, qui basculait a la quantif (mesure
  suivante = celle de l'impact), et la table de l'impact, publiee quelques ms apres l'impact, attendait la mesure d'apres.
- Correction : fenetre respirationDebut/Fin jouee dans processBlock (notes coupees, attaques sautees) ; pendant la
  respiration et la derniere mesure de montee, la table est interpretee comme a l'impact et publiee avec bord = mesureImpact.
- Test « drop » : Cosmogony simule qui annonce l'impact 1/4 de temps en retard (echouait avant, passe maintenant).

## 2026-12-24 : 0.14.0, sélecteur d'idées et force de toutes les notes (retours Zomban du 24/12)
- Cartes calculées par l'atelier (calculerCartes, 4 par tour) : graine = hacher(0xC4A7 + 7919 i + 131 jeu), mutation
  0 pour la première carte puis 1 + i % 3 (markov comme Muter, monophonique seulement ; sans mutation, les cartes d'un
  jeu comme Croches se ressemblaient toutes). Lues par l'interface sous verrouApercus.
- choisirCarte : le paramètre `jeu` posé depuis l'interface, graine et mutation par l'atelier (pousserHistorique).
- Mes phrases : aperçu fait depuis les notes neutres du preset (pas besoin du compositeur), chargé par orbiter_presets::charger.
- Force : forceSortie() appliquée à l'attaque (sortie, écoute, noteJouee Boson) et à l'affichage de la grille. Les forces
  écrites (édition, mémoires, presets) ne changent pas.
- Reste des retours du 24/12 : panneaux droite/bas repliables avec onglets au choix (pièce commune `droz/panneaux.h`,
  PR 332 du fil DS) ; lien des grands paramètres avec Cosmogony (fil Cosmogony).
- Relecture par un second agent : corrigés le double geste du double-clic sur FORCE, la carte posée deux fois au
  double-clic, l'ordre graine puis jeu dans choisirCarte, les cartes d'une demande passée (champ version). Laissé :
  « Avant » ne garde que graine et mutation (pas le jeu), comme avant la 0.14.

## 2026-12-24 : 0.15.0, façade pour Cosmogony (PR commune 333 du fil Cosmogony)
- mappeur.declarerGrands dans le constructeur (style, role, jeu, vie, clave), mappeur.nommer dans updateTrackProperties.
  Le Mappeur publie (toutes les 250 ms) et applique les lignes Reglages tout seul. Test : 5 grands, rôle lu « Basse ».

## 2026-12-24 : 0.16.0, fenêtres bas et droite (droz/panneaux.h, PR commune 332)
- majPages() : Disposition (ids de page 0, 2, 3, 4 ; Sortie = 1 hors onglets, sortieOuverte), en-têtes, visibilité
  (affichee(p)), puis resized. resized : bas pleine largeur d'abord, puis la colonne de droite, puis Décider et la grille.
  placerPage / peindrePage par page ; etroit = largeur < 600.
- Débordement : composantsPage(p) ; ce qui dépasse est caché (cachesParDebord, rendus visibles au resized suivant),
  pagesTronquees affiche le mot d'aide. Piège : le premier resized arrive avant setSize (fenêtre minuscule), d'où
  cachesParDebord (sinon tout restait caché).
- processor.disposition (int, -1 = défaut) : bas | droite << 4 | 256 bas replié | 512 droite repliée, propriété « disposition ».
- Corrigé au passage : le texte « Patterns » descendait à chaque repeint (paint modifiait zonePatterns).
- Retour Zomban sur la première capture : la force « c'est juste de la vélocité » et doit être près de la grille ;
  les outils n'ont rien à faire en haut. Fait : BoutonOutil (Facade.h, dessins Sélection/Crayon/Gomme/Annuler/
  Rétablir/Copier/Coller), barre d'édition = première ligne du cadre de la grille (zoneGrille, barreEdition peints par
  l'éditeur), Gamme dans la barre, Varier/Muter/Garder/Freeze/quantification sur la ligne de la Bibliothèque.
  Copier/Coller par bouton : la mesure survolée en dernier (VuePartie::derniereMesure).
- Second retour : « vélocité de l'édition comme dans DS », « affichage comme dans DS », « icônes comme Biocycles »,
  « tous les modes comme dans Cosmogony ». Fait : Outil::velocite (touche 4), velNouvelle + VoyantVel (Facade),
  notes en barres de hauteur ; BoutonIcone et dessinerPage de la PR commune 339 (fil DS, mêmes dessins partout ;
  le BoutonOutil local est retiré) ; gesteDeveloppement (1, 2, 3) dans le processeur, param energie_decalage.
  force_globale reste (identifiant gardé), rangé dans Avancé.
- Réponse de Zomban au doc d'homogénéisation (24/12, « fonce et publie », projets tests seulement) : notes de commande
  à la carte commune (ancienne carte : 48 Régénérer, 49 Muter, 50 Revenir, 51 Freeze, 53 Garder, 54/55 octave,
  56-60 dés) ; quantif à 5 choix et freeze_longueur, état version 2 converti (test « etat 0.15 ») ; clics des mémoires
  (CaseMemoire pour le clic droit) ; gestes dans l'ordre de Cosmogony puis Muter ; voyant de liaison dans l'en-tête.
  Pas fait : « Suit Cosmogony » dans la quantif (Cosmogony ne publie pas la sienne dans Boson), Ctrl+Z après Alt+clic
  sur une mémoire, page de droite qui défile, les contrôles communs (curseur, pad, case, aide) : ils viennent de la
  pièce commune du fil d'homogénéisation.
- Pièce commune PR 343 (droz/gestes.h, droz/controles.h, contient la 340) fusionnée dans la branche. Carte corrigée
  par `lireNote` (59-61 gestes, 62 Avant, 66 Muter, 55-57 dés de partie ; 67 / 68 dés Vie / Tout ; 53 et 63 ignorées).
  Quantif : « Suit Cosmogony » en tête (Etat::quantif de Boson, `quandEffectif`, Mesure sans Cosmogony), par défaut.
  Freeze : liste commune à 7 longueurs (½ mesure ajoutée). version_etat 3 : conversion des états 2 (0.16 en chantier)
  et 1. Contrôles : curseursPoint + colorerCurseur dans Cellule, PadXY commun (le local est retiré de Facade),
  GrilleMemoires (garderIci / effacer ne sont plus montrés ; caseEnAttente atomique pour le clignotement),
  PointInfo par fenêtre (en haut à droite de la page ; Avancé décalé de 26 px), bouton `?` (montrerAide) et touche ?,
  lireTouche dans VuePartie::touche et keyPressed. Ligne du haut : cible de Varier 76, Muter / Garder 60, quantif 116
  pour que « Contraster » et « Suit Cosmogony » tiennent à 100 %.
- 0.18.0 (retours Zomban 25/12) : param `courbes_muettes` (coupe jouerCourbes et jouerPhrase), VuePartie::transposer
  (pas de gamme selon pianoGamme + masque, octaves), boutons octaveB, flèches dans touche (seulement avec une sélection),
  grilleSource dans la page Sortie (« Réglages généraux »). La quantif quitte aussi la ligne du haut pour les réglages
  généraux (Zomban 25/12 18h41 : « suit cosmogony dans les réglages généraux »). Bibliothèque façon DS : proposition à part (gros chantier, coordination fil DS).
- Relu par un second agent (25/12) : flèches gardées même pendant une recomposition, accord au bord du clavier non tassé (rien ne bouge). Reste à vérifier à l'usage : la sélection retrouvée par (début, hauteur) après imposerNotes.
- 0.19.0 (Zomban 25/12 19h12 : styles choisis) : enum Style étendu à la fin (21 valeurs, « Suit Cosmogony » compris),
  table ProfilStyle (Styles.h) qui remplace le switch de l'Interprète et profilDe ; retardSwing (doubles-croches de
  contretemps) ; subdivisionBasse appliquée APRÈS `d.reglages = rg` (sinon écrasée). styleDuLive mis à jour.
  Rendus : /mnt/project-files/orbiter/0.19/ (basse jeu Croches par style). À faire : presets d'usine (0.20) sur ces
  20 styles ; « Trip-hop », « Deep dubstep », « Électro » à ajouter à la traduction quand le DS les aura.
- Relu par un second agent (25/12) : rien de bloquant. À savoir : l'automation DAW du paramètre « style » (valeur 0-1) se décale avec les 21 choix (projets de test seulement).
- 0.20.0 (bibliothèque façon DS, 25/12) : demanderCartes(jeu, page, role, style, intensite), Carte porte role/style/intensite,
  choisirCarte(Carte) règle role (si autre), style, energie_fixe ; apercuCarte = interpreter() à l'intensité (vie 0).
  Vignette limitée à 48 notes : le test d'intensité utilise downtempo (psytrance remplit les 48 aux deux intensités).
  Cartes d'un autre rôle : ReglagesRole par défaut (ceux de la piste sont ceux de son rôle). biblioPreecoute dans l'état.
  styleDuLive : 43 rangs (DS 0.34) ; StylesDS.h de Cosmogony pas touché (fil Cosmogony). Params c1..c8_muette et
  phrase_muette ajoutés en fin de liste. SUPPOSÉ : l'intensité règle energie_fixe sans forcer la source en Fixe (le live suit le bus).
- Relu par un second agent (25/12) : corrigés = « Tous les rôles » (Mes phrases filtrait tout sans étiquette), graine posée avant les réglages dans choisirCarte, code mort de garder, largeur des filtres, voile « muette » par-dessus les contrôles. Laissés : Entrée sans effet quand Chercher a le focus ; cartes d'un autre rôle aux réglages par défaut jusqu'à la demande suivante ; poser une carte remplace « Suit Cosmogony » par le style de la carte (voulu).
- 0.21.0 (phrases, 25-26/12) : src/moteur/Phrase.h (appliquerPhrase après enFonctions dans Compositeur.cpp, gardé dans
  Orbiter et pas dans libs/ pour éviter une PR commune dépendante ; à sortir quand le DS en aura besoin). Frappé = jeu 13
  des accords (motif plaqué, fin ≤ début + 0,5). Interprete.h ajoute 12 × Accord::octave (lu en plus de l'octave la
  plus proche, donc relatif à la place habituelle, pas la convention « 0 = au-dessus de la tonique » de Cosmogony).
  Mes−/Mes+ = grille_mesures ± 1. Tests de force et d'interactions : phrase_plan et liaisons à 0 (les variations
  changent d'une instance à l'autre quand l'harmonie diffère, ce qui rendait la comparaison instable).
  À faire : courbes partagées avec Biocycles (zone Boson commune + Biocycles).

- Relu par un second agent (26/12) : corrigés = copies de la cellule coupées à leur barre (pad tenu recollé sur le même
  accord), notes liées marquées `liee` pour que l'interprète ne les coupe pas à la case (trou au premier temps en basse
  et arpège), C compare à la façon vraiment jouée par B, Frappé n'a jamais la variation « frappe tenue ». Laissé : un
  projet d'avant la 0.21 passe en AAAB à l'ouverture (Zomban : compatibilité pas requise, projets de test).
- 0.22.0 (26/12) : courbes partagées (PR commune courbes_partagees.h ; Biocycles 0.17.0 fait l'autre côté). Minuteur du
  processeur (5 Hz) : synchroniserCourbes quand biocyclesLie. Points repris sous `verrouReprises` (SpinLock), le fil audio
  les prend par try-lock quand `versionRecue` change ; courbeAffichee() pour l'interface. Le canal MIDI n'est pas
  partagé. phrase_mesures : gen::etendrePhrase (Harmonie.h) donne `harmonieCompo` (composer, aperçus, nombre de mesures
  du plan) et `harmonie` (interpréter, table, vue) ; cycleLien garde la grille (Biocycles). L'idée se répète dans la
  table par la boucle de l'Interprète (base += idee.cycle), réalisée sur les accords de chaque passage.
- Relu par un second agent (26/12) : corrigés = publication effacée quand Biocycles part (sinon un nouveau Biocycles
  reprenait un jeu périmé), projet rechargé (ouverts à moins de 5 s : Biocycles publie, ses courbes dessinées sont
  gardées), courbes cachées non écrasées, décision sur l'auteur rendu sous verrou, case réservée avant remise à zéro,
  horloge repassée à 0, courbe dessinée qui reste « dessinée » (membre -1). Laissé : une plage inversée de Biocycles
  (minimum > maximum) revient à l'endroit après un passage par Orbiter.
