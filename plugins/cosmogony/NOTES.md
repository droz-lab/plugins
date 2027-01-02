# Notes : Droz Cosmogony

- 11/12/2026 : creation (fiche seule). Cadrage avec Zomban : carte du live https://claude.ai/artifact/NS8d5dMzd4FdSA5KqX24cH ,
  fiche longue https://claude.ai/artifact/StMwfD1monomGo9uTDHZMp , branchement des plugins existants
  https://claude.ai/artifact/19VjC2CqD2WCcFta2dL9KF .
- Vocabulaire : noms techniques dans le code et la fiche (partie, montee, impact, snapshot) ; noms de l'univers pour
  l'interface (Era, Inflation, Nova, Constellation, Universe). Fixes : Cosmogony, Boson, Galaxy.
- A faire : briques communes (Boson, dossier de live, courbes de Biocycles, harmonie de Compost si Fx accepte) dans une
  PR `commun:`, puis le plugin, puis les mises a jour du Drum Sequencer, de Biocycles et de Compost.

## 2026-12-11 (2) : les 8 reglages de la fiche
- Le modele (gain) est remplace : instrument sans entree audio, sortie muette, MIDI accepte et produit.
- Les 8 reglages en facade existent (energie, tonique, mode, transposition, quantification, montee, respiration, intensite), interface droz::ui en deux rangees de quatre potards.
- Ils n'agissent encore sur rien : la publication par Boson arrive quand la PR commun droz_live (#234) est fusionnee.
- Tests communs locaux : 0 echec, 0 alerte.

## 2026-12-11 (3) : moteur, Boson, drops, snapshots
- `src/Moteur.h` (C++ pur, teste par `tests/moteur_tests.cpp`, ctest `cosmogony_moteur`) : tonalite armee qui tombe a la quantification (immediat, temps, mesure, fin de grille = 4 mesures sans grille, cycle = 8 mesures) ; transport arrete = tout de suite.
- Drop : la montee part a la mesure suivante, dure `montee` mesures, respiration avant l'impact (energie a moitie), impact pile sur la mesure, une mesure d'impact. Energie poussee de 4 % par point d'intensite. Evenement `impact` envoye par Boson.
- Snapshots : 16 cases (energie, energie et verrous par bus, tonalite en option, bascule ou glisse 1-8 mesures). Rappel a la quantification, ou a l'impact si un drop est en cours. Un geste sur le potard Energie reprend la main. Gardes dans l'etat du plugin (SNAPSHOTS).
- Commandes MIDI : 36 drop, 37 annuler, 48 a 63 snapshots 1 a 16.
- Boson : un seul Cosmogony publie (le premier ; un second reprend si le premier se tait 2 s). Horloge propre quand l'hote ne joue pas.
- Interface : 8 potards, Drop / Annuler, Avec tonalite, Fondu, 16 cases (clic = rappel, case vide ou Maj+clic = garder). Pied = ce que les autres plugins entendent.
- Reste : grilles (moteur de Compost, attend Fx), parties et journal, energie par bus a l'ecran, gestes (Pulsar), OSC TouchOSC, extension Bitwig pour le tempo.

## 2026-12-11 (4) : geste sur l'energie (Pulsar)
- Brique commune `droz/pulsar.h` (PR #238). Rec geste : l'enregistrement part a la mesure suivante, cellule 2 mesures par defaut (1 a 16), puis boucle. Rappuyer pendant l'enregistrement = boucler tout de suite en mesures entieres.
- La main qui bouge le potard Energie a la priorite sur la boucle (pendant le geste et 0,3 s apres). Le geste est garde dans l'etat (GESTE).
- Energie par bus a l'ecran : verrou + curseur par bus, aligne sur les colonnes des snapshots ; garde dans l'etat (bus, bus_verrous).

## 2026-12-11 (5) : OSC
- `src/Recepteur.h` : fil a part qui ecoute UDP 9100, adresses /cosmo/... (liste dans la fiche). Les reglages passent par le fil de l'interface (l'hote voit l'automation) ; les commandes par la file du processeur (ecrivains proteges par un SpinLock, le fil audio lit sans verrou).
- Port pris (deuxieme Cosmogony) : pas d'OSC pour celui-la, rien ne casse. Pied de l'interface : port et nombre de messages recus.
- `tests/plugin_tests.cpp` (ctest cosmogony_plugin) : notes MIDI, OSC en local, etat (snapshots, bus) retrouve.
- Retours vers la tablette (port 9101 de la derniere machine qui a parle, ~15 par seconde) : /cosmo/etat/... (energie, drop, snapshot, arme, geste, tonique, mode, bus, verrous, pleins).
- A faire : fichier TouchOSC a onglets.
- Code plugin change Dro5 -> Dro6 (2026-12-11) : Dro5 pris par biocycles-fx entre-temps. Pas encore sorti, donc sans consequence.

## 2026-12-11 (6) : Launchpad Mini, page master
- `src/Launchpad.h` (pur) : correspondance pads -> actions et voyants. Mode Programmer par SysEx au premier bloc, puis seulement les voyants qui changent (64 au plus par bloc). Canal 1 fixe, 2 clignote, 3 pulse.
- Garder = bouton de cote du bas (CC 19) tenu. Pas encore : page « instruments » (memoires du Drum Sequencer), a faire avec Zomban.
- Dans Bitwig : la piste de Cosmogony recoit le Launchpad en entree MIDI, et sa sortie MIDI part vers le Launchpad (Bitwig ne doit pas avoir son propre script Launchpad sur ce port).

## 2026-12-11 (7) : parties, journal, habillage du Drum Sequencer
- Demande Zomban : reprendre la DA du Drum Sequencer (couleurs, formes, types de controles) + points info. Fait : contenu dessine a 1000 x 700 puis mis a l'echelle (comme le DS), cases au lieu de potards (tonique, quantification, intensite), curseurs du DS (energie, 8 bus aux couleurs des pistes), cadenas du DS, snapshots en 4 x 4 comme les memoires, un « i » par panneau. Composants copies du DS dans `cosmoui` (a proposer ensemble dans droz::ui par une PR commun:).
- Zomban n'a pas de Launchpad Mini pour l'instant : tout marche a la souris et par TouchOSC, le Launchpad reste une option.
- Parties : type (8) + nom libre ; armee puis tombe a la quantification, ou sur l'impact pendant un drop ; Renommer = tout de suite. Le nom passe de l'interface au fil audio par un tampon fixe sous verrouSnapshots (essai de verrou cote audio).
- Journal : anneau de 128 entrees dans le moteur (partie, tonalite, montee, impact, annule, snapshot, avec la mesure), copie pour l'interface et l'etat (JOURNAL), bouton Journal (Copier, Vider).
- Grilles d'accords : pas encore. Plan explique a Zomban (degres, clavier / pas a pas, moteur de Compost apres accord de Fx).

## 2026-12-11 (8) : grilles d'accords
- `src/Harmonie.h` (pur) : gammes des 8 modes, accord en degres -> notes, notes jouees -> degres (fondamentale cherchee depuis la basse, triade complete et rien d'inexplique preferes ; emprunts en bemol d'abord), noms en chiffres romains.
- Moteur : 8 grilles, pas courant calcule depuis le depart de la grille (meme rendu quelle que soit la taille des blocs), grille armee qui tombe a la fin de la grille en cours, quantification « fin de grille » = longueur reelle. Journal : changement de grille.
- Saisie clavier (fil audio) : classes de hauteur du geste, au relache de toutes les notes -> un pas. Sortie MIDI canal 16 (option).
- Interface : panneau du bas, menu par pas. Etat : GRILLES (pas en texte : degre,alteration,qualite,ajouts,duree,tenu).
- Pas encore : generation par le moteur de Compost (accord de Fx), grilles dans les snapshots / Galaxies.

## 2026-12-12 : grilles generees par le moteur de Compost
- Accord de Fx (transmis par Zomban le 2026-12-11) : Cosmogony lie `compost::moteur` et embarque `plugins/compost/savoir/*.json` (environ 10 Mo, surtout les tables de styles) depuis le dossier de Compost, sans rien y modifier. plugin.cmake ajoute la bibliotheque seulement si Compost ne l'a pas deja fait (dossiers parcourus dans l'ordre alphabetique).
- Pas de deplacement vers libs/ pour l'instant : Fx travaille encore dans plugins/compost, un deplacement ferait des conflits. A proposer avec lui en PR commun: quand il le voudra.
- `src/LienCompost.cpp` : Demande (profil = style, mode Compost, cases "?", sons, surprise, graine, cadence 1, repetition du style), chiffrages relus en degres par `harmonie::depuisChiffrage` (secondaires V7/ii compris), accords tenus fusionnes.
- Teste : les 12 styles dans les 8 modes donnent une grille lisible ; meme graine, memes accords.

## 2026-12-12 (2) : grilles au temps
- Demande de Zomban : la grille suit le temps, un accord de 2 mesures prend 2 cases, different d'un accord rejoue a
  chaque mesure, case divisible en 2/3/4, 4 accords de base puis « a l'infini ».
- Modele : `GrilleEdition.h` (C++ pur, teste) : poser, tenir, rejouer, diviser, inserer/supprimer une mesure ; Grille
  passe a 256 pas, duree en ticks (48/mesure, divisible par 2, 3, 4). Les anciens etats (en doubles croches, sans
  attribut `unite`) sont multiplies par 3 au chargement.
- Decision : une grille neuve = 4 mesures vides (pas 0 pas). La saisie clavier remplit la premiere case vide.
- Boson garde ses 32 accords (fenetre depuis l'accord qui joue) : pas de changement du commun.

## 2026-12-12 (3) : qui ecoute, Launchpad mis de cote
- Brique commune (PR 243) : evenement Boson `presence` + `Presences` + voyant `droz::ui::VoyantBoson` (orbites liees, idee de
  Zomban). Cosmogony lit les presences dans l'interface (son propre Lien et curseur), jamais dans processBlock.
- Launchpad : bouton retire, etat ignore ; Launchpad.h et ses tests restent pour plus tard.
- Bilan du projet et corrections de la fiche longue : section « Avancement » dans le Claude Doc.

## 2026-12-12 (4) : Galaxies et dossier de live
- Galaxies tenues par le processeur sur le fil de l'interface (CriticalSection), pas par le moteur : le moteur ne voit
  que les snapshots et grilles de la Galaxy active (poserSnapshots, poserGrilles). Changer de Galaxy en jouant remplace
  la grille tout de suite (elle reprend a la position en cours) ; a revoir si Zomban veut un changement quantifie.
- Serialisation des snapshots et grilles sortie en fonctions (etat, Galaxies, fichier du live : un seul format).
- Dossier de live : XML et non JSON (meme format que l'etat, lisible) ; journal.txt en clair.


## 2026-12-12 : V2, « la partition vivante » (0.2.0)
- Go de Zomban 10h58 : nouvelle Cosmogony + MAJ DS et Biocycles, puis publication groupee.
- Zone de jeu Boson separee (segment DrozBosonJeu1, PR commun 245) : les plugins deja publies sur Boson v1 restent compatibles.
- Gamme : 25 gammes de Compost (rang publie en zone de jeu, parente a 7 notes dans l'Etat v1 et pour Harmonie).
- Looper (src/Looper.h) : 8 prises, automation par Pulsar, MIDI en BoucleMidi (512 notes, tableaux fixes, rien d'alloue dans processBlock). Copie vers l'interface quand sa version change.
- Scenes : Snapshot.jeu ; « garder » envoie Commande::snapshotGarde (DS 0.14 range sa memoire, Biocycles 0.11 aussi).
- Fenetre 1280 x 860 refaite : VueLive (6 lignes) au centre, ListePrises. Capture : /mnt/project-files/cosmogony/cosmogony-v2.png (hors depot).
- Tempo : script Bitwig bitwig/DrozCosmogony.control.js (addDatagramPacketObserver port 9102, setRaw sur transport.tempo().value()), parsing OSC teste sous node ; pas encore essaye dans Bitwig.
- Pas encore : pistes au-dela des 8 bus (Boson v2, fil des generateurs), looper audio, Oreille.

## 2026-12-12 (retours de 14h38) : 0.3.0
- Arc repris du Drum Sequencer (meme formule, `PluginProcessor::arcA`, origine mesure 1 du morceau), applique a
  l'energie publiee (et aux bus non verrouilles) et a la densite, en option a la forme. Publie dans la zone de jeu
  (arcMesures, arcPhase, arcValeur) : le DS met son propre arc en pause quand celui de Cosmogony tourne.
- Style du live (`style_general`) publie dans la zone de jeu (styleGeneral1) ; sans style Compost choisi, il donne
  le style Compost le plus proche (`compostDuStyleDS`).
- Pads XY Energie / Forme a la place des 4 curseurs (les identifiants de parametres ne changent pas).
- Looper en mode mapping (voir fiche) : PR commun #248 (droz/mappage.h, droz/mappeur.h). Les autres plugins doivent
  integrer le Mappeur pour etre enregistrables (DS fait dans la 0.15 ; Biocycles et Orbiter dans leurs fils).
- Ctrl+Z / Ctrl+Maj+Z : historique d'etats sur le fil de l'interface, boutons Defaire / Refaire (certains hotes
  mangent les raccourcis).
- Tests : arc, style general, prise d'un reglage exterieur nommee par l'annuaire puis rejouee, Ctrl+Z.

## 2026-12-18 : retours de Zomban sur l'interface (0.4.0)
- PR commun (bouton Drop anime droz::ui::BoutonDrop, evenements Boson `note` et `modulation`, zone DrozBosonPistes1
  pour le nom de piste). Le DS prend le meme bouton (fil du DS).
- Fondamentale en menu, en-tete repliable (etat : generaux_ouverts, ignore par Ctrl+Z), deroule dans le Journal
  (vues Deroule / Tout), partie sous les scenes, grille vivante sur toute la largeur.
- Notes des Orbiters dans la grille vivante : Orbiter doit envoyer `noteJouee` (PR Orbiter a part) ; nom de piste dans
  Qui ecoute : chaque plugin pose son nom de piste dans Pistes (Orbiter, Biocycles, DS).
- Choisir : `compostlien::bibliotheque` lit compost::catalogue et compost::famillesDe sans rien changer au moteur de
  Compost ; un seul calcul a la fois avec Generer (meme verrou).
- Fin en drop : bouton retire, le parametre arc_drop n'agit plus (un vieux projet allume ne lance plus de drops).
- Tests : bibliotheque triee avec familles, en-tete replie garde, drop en montee ; captures si COSMO_CAPTURES=<dossier>.
- 0.4.1 (2026-12-18) : bibliotheque de presets commune (PR commun #265). Menu du live : Bibliotheque de presets
  (Harmonie = grille affichee, Trajectoire, Jeu) et Emporter (lit tous les fichiers du live, cherche les @id, copie).
  Pas de bouton en facade ; plus tard, « mes presets » dans Choisir.
- 0.5.0 (2026-12-21, point 4 du recap du 20/12) : Choisir lit Mes grilles (droz::biblio::chercher Motifs > Harmonie,
  inclureATrier) + Garder (cosmo_presets::fabriquer + enregistrer) ; etiquette « aucun » retiree. Boson v2 (PR commun
  #280, droz/boson2.h) : panneau Pistes (editeur, v2::Live, relu 2 fois/s) et publierParties (fil audio, seulement quand
  le tableau change). Le DS lit effets et mode Entrer : PR 279 (DS 0.19.0). Looper audio et Oreille : proposition a
  Zomban avant le code. Pre-ecoute des presets (fil Presets, #273) branchee dans client().

## 2026-12-21 : 0.5.1 grille des scenes (fil presets)
- PanneauScenes (PluginEditor) : lit Presences + droz::boson::Scenes (PR commun #288) ; clic = Ordre::armerSnapshot.
- Program Change : CC 0 -> galaxiePC ; PC dans la meme Galaxy = armerSnapshot direct ; autre Galaxy = galaxieDemandee +
  caseDemandee, traitees par le Timer du processeur (changerGalaxie puis Ordre::armerSnapshot).
- La 0.5.0 est celle du fil Cosmogony (#281) : cette branche part de main, a fusionner apres.

## 2026-12-21 : 0.6.0 Oreilles (musiciens)
- Go Zomban (« Tout ok puis 0.1 et 0.2 direct ») : Oreille 0.2 (plugin a part, PR #293) + zone commune ecoute (#291).
- src/Musiciens.h : logique pure (moyennes ~4 s, propositions apres 8 s, ignorer 60 s, apres validation 20 s), testee dans moteur_tests.
- Processeur : la minuterie (50 ms) appelle suivreMusiciens toutes les 200 ms ; validations armees a la mesure suivante via
  reglerParametre (tonique - transposition ; gamme passee en ionien/eolien seulement si sa couleur ne va pas).
- Mix subtil : decalage atomique, SmoothedValue 2 s dans processBlock, ajoute comme l'arc (energie generale + bus libres).
- Percussifs ignores pour la tonalite, comptes pour la densite.

## 2026-12-21 : 0.6.1 retouches (Zomban)
- Verrou de piste : Ordre::verrouBus avec valeur < 0 = garder l'etat entendu (energie, densite, complexite, symetrie).
  Les curseurs du bus le font cote interface (seuls les autres reglages sont copies, le touche prend sa valeur).
- En-tete : fleches Defaire / Refaire (Bouton::Icone), engrenage (taille 75-150 %, grille seule, generaux, mix subtil).
- Grille seule (etat "grille_seule") : scenes + cadres du bas caches, la grille vivante prend 1248 x tout.
- Menu Style de la grille retire : styleGrille() = style_compost force, sinon style_general traduit (compostDuStyleDS), sinon electro.
- Retour complet et propositions de simplification : https://claude.ai/artifact/AUxm7NzpCpjd4ckCnPDtqB

## 2026-12-21 : 0.7.0, les 15 simplifications (go Zomban)
- Detail dans la fiche (« Interface 0.7 »). Rien de retire du moteur : les anciens menus (arc, arc_forme, styles forces, bus, filtres du looper) sont caches et pilotes par les nouveaux controles, les identifiants de parametres ne changent pas.
- Espace NON utilise pour le Drop (il appartient a l'hote : lecture/arret) : D a la place.
- Noms des effets : locaux a Cosmogony (pas encore envoyes au DS, il faudrait un champ dans Boson = PR commun).
- Historique : decrire(avant, apres) nomme le premier parametre change, sinon grilles / scenes / prises.
- Musiciens exclus : liste d'identifiants, ils comptent comme silence pour les propositions et le mix.

## 2026-12-21 : 0.7.1, clave du morceau (go Zomban « Tout : roles, clave, swing, Boson », fil DS)
- Zone commune DrozBosonClave1 = PR 306 (fil DS). Cosmogony ecrit sa case seulement quand un modele est choisi ; « Suivre le DS » = rien n'est ecrit, la case expire (2 s).
- Modeles copies du DS (src/Clave.h, memes noms et ordre que plugins/drum-sequencer/src/moteur/Roles.h) : a deplacer dans libs/ si un 3e plugin en a besoin.
- Scene : JeuSnap.clave (-1 = scene d'avant 0.7.1, ne change pas la clave), 7e valeur du champ « jeu ». Tient comme les effets : un geste sur le menu reprend la main.

## 2026-12-22 : 0.7.2, batterie, zoom, fenetre de nom (Zomban)
- Bug fenetre de nom : AlertWindow en enterModalState sans auto-suppression reste visible apres OK ; on la cache dans le rappel et on la detruit en async.
- Batterie : le DS 0.21.1 (fil DS, branche zomban/drum-sequencer-hats-boson) envoie noteJouee pour toutes ses pistes ; Cosmogony les range a part (coups[]), pas dans le piano roll.
- lignes_repliees : etat 0.7 a 6 lignes converti (bits >= 3 decales d'un cran), cle « lignes_vue » = 7.
- Role des pistes du DS (pouls, backbeat, clave) pas encore transmis : il faudra un champ Boson (PR commun) si on veut l'afficher.

## 2026-12-22 : 0.8.0, flow creatif (go Zomban « tu peux tout coder »)
- Depend de la PR commune 315 (Jeu.preparer, rang/facon/finPhrase dans Pilotage v2, zone DrozBosonConduite1, Mappeur qui envoie le debut des gestes et l'automation pendant Preparer) et contient la 0.7.2 (PR 312).
- Moteur : src/Preparer.h. Le moteur lit joue[k] (atomiques) ; pendant la capture ils restent figes et les valeurs APVTS bougent ; la difference = pastilles. Plugins distants : ligne Reglages 224+i remet la valeur de depart, la cible est imposee a la bascule, ligne liberee 2 s apres.
- Idee = scene enrichie (grille, conduite, rangs) : les cartes remplacent les pads de scenes, identifiants et format des scenes inchanges (champs ajoutes, lecture tolerante).
- Revenir retire (Zomban) ; Recit remplace par Preparer la suite ; respiration/coupure retires des passages.
- L'arc passe dans l'engrenage ; type/nom/lancer de partie caches (la partie suit le nom de l'idee).
- A faire : noms accentues des facons/fins de phrase dans « Qui mene » ; Orbiter et DS doivent lire rang/facon/finPhrase et Conduite (fils Orbiter et DS).

## 2026-12-24 : 0.9.0, retours de l'agent qui a joue le live (go Zomban « reprend toutes les propositions »)
- Presets de grille : les durees etaient ecrites en ticks (48 par mesure) dans un format en doubles croches (16) : une grille gardee ici jouait trois fois trop lentement dans Orbiter, et une grille d'Orbiter trois fois trop vite ici. Corrige dans la brique commune (`lireHarmoniePreset`), les grilles deja gardees sont converties a la lecture.
- OSC : partie/suivante (partie/nom renomme tout de suite, elle attend), grille, piste/coupe, solo, fige, regenerer par nom de piste ou par ligne. Le pilotage passe par le fil de l'interface, comme le panneau Pistes.
- Constat : avant Orbiter 0.13 et le Drum Sequencer 0.26, aucun generateur ne lisait le panneau Pistes (M, S, F, R sans effet).
- Reste : valeurs propres (V) et rangs, a lire par les generateurs.

## 2026-12-24 : 0.10.0, fenetres a onglets, generateurs, journal des actions (retours Zomban du 24/12)
- Depend de #332 (panneaux.h, fil DS) et #333 (facade.h : zone DrozBosonFacade1, Mappeur::declarerGrands / nommer).
- Ecriture vers les generateurs : lignes Reglages 192 a 223 (fil de l'interface), une par (instance, reglage), liberees 3 s apres (sinon un generateur rouvert les rejouerait). Le looper garde 0-127, Preparer 224-247.
- Lien style/clave : suivreGenerateurs() toutes les 250 ms (minuterie). Un etat « vu » par generateur evite le ping-pong ; un nouveau venu prend le style de Cosmogony s'il en a un.
- « Replier a gauche » (Zomban) : lu comme « tout peut se replier » (chevron de chaque fenetre) ; a confirmer.
- Le DS et Orbiter doivent appeler declarerGrands / nommer (fils DS et Orbiter prevenus) ; avant ca, le menu Generateurs est vide.
- Relecture du diff par un second agent : voir la PR.
- 0.10.0 : logos communs Droz (droz/icones.h) : de devant Générer, bibliothèque devant Choisir (demande Zomban 24/12 : mêmes logos dans tous les VST).
- 0.10.0 : placement des fenetres = regle commune DS/Cosmogony/Orbiter (Zomban 24/12) : bas pleine largeur, droite jusqu'a 8 px au-dessus du bas ; repliees 24 px en bas, 28 px a droite.
- 0.10.0 (24/12 suite) : Choisir/Generer/mesures/7e/surprise a gauche de la ligne du haut (comme le DS) ; Quantification = menu dans les parametres generaux ; icones des menus (live, pistes, journal, aide) et pages animees des onglets via droz/icones.h (PR commune icones des menus).
- 0.10.0 homogeneisation (doc https://claude.ai/artifact/SWGmNJdpU3Wog3EVMQWK7o, go Zomban 24/12) : notes de commande communes sur le canal 16 (engrenage), 36-51 scenes, 52 Varier, 53 Drop (2e appui annule), 58 Garder, 59-61 gestes, 62 annuler ; Drop du bouton et de D : 2e appui annule ; montee 2 mesures par defaut ; onglets dans l'ordre commun Jeu, Preparer, Bus, Looper, Memoires (ex-Idees, avec Avant) ; Varier avec le de ; Choisir devient Bibliotheque ; fenetre du bas au-dessus du pied ; textes du journal coupes avant le point suivant. Attend les controles communs (curseur, choix allume, case memoire) du fil homogeneisation.
- 0.10.0 controles communs (PR 343, droz/controles.h) : curseurs (point lumineux + dessin du reglage), PadXY commun (arc et point entendu par dessinerDessous), GrilleMemoires pour les 16 idees (menu complete : preparer, avec tonalite, avec partie, arrivee ; pas de « Vider » faute d'ordre), PointInfo commun, fleches Annuler / Retablir communes, choix allume orange plein. Quantification publiee dans Boson (Etat::quantif = parametre + 1). Reste : axe du pad Forme (asymetrie) ecrit la valeur de symetrie (PadXY commun n'inverse pas le texte).

## 2026-12-25 : 0.11, TouchOSC pilote tous les VST (Zomban)
- Son ancien fichier est abandonne. Demande : tous les VST faits jusqu'ici ; les VST peuvent changer pour ca.
- Cosmogony reste le seul a parler au reseau. Une adresse par reglage (pas de CC), retour des valeurs et de leur texte.
- `touchosc/` : `generer.py` fabrique `Droz Live.tosc`, toute la logique est dans `racine.lua` (aucun message OSC natif : pas de boucle), chaque controle dit ce qu'il fait dans son tag. `essais/` : hote sans DAW + fausse tablette + apercus. Pas encore ouvert dans le vrai TouchOSC.
- Identite de tablette = adresse IP : deux tablettes derriere la meme IP n'en feraient qu'une.
- Relecture (second agent) : memoires d'Orbiter jamais affichees (instance tiree trop tard), Tempo qui sautait de 10 BPM, places prises trop vite a l'ouverture d'un projet, retours trop rares pour les anciens fichiers : corriges. Laisse : deux pistes dupliquees dans l'hote peuvent echanger leurs places a la reouverture.

## 2026-12-25 : 0.12, octave par accord et grille publiee depuis le pas 1
- Zomban : « des fois on veut l'accord de quinte au dessus, mais des fois en dessous ». Accord::octave (PR commun #365,
  ex-octet reserve, -2..+2) ; harmonie::notes compte la fondamentale depuis la tonique (avant : depuis do, le V sautait
  d'octave selon la tonalite) ; menu « Octave de l'accord » ; 8vb / 8va / 15mb / 15ma dans le nom (les polices Droz n'ont pas de fleches), relus par depuisChiffrage ; grilles
  du projet : 7e champ facultatif.
- Bug signale par Zomban dans Orbiter (degres qui sautent a chaque mesure) : remplir() publiait la grille tournee depuis
  le pas qui joue (pasCourant = 0) ; Orbiter la pose sur son propre cycle, donc l'harmonie changeait a chaque pas.
  Maintenant : depuis le pas 1 avec le vrai pasCourant ; fenetre tournee seulement au-dela de 32 pas.

## 2026-12-26 : 0.12.1, annonces Boson ignorees
- Le DS 0.38 envoie des evenements `annonce` (coups prevus, pour la boite a rythme). La grille vivante les ignore
  comme `presence` : sinon un point parasite par annonce. Visuel seulement.

## 2026-12-26 : 0.13.0, looper sur la tablette (demande de Zomban)
- `Tablette::looper` > `commanderLooper` ; retours `retoursLooper` (/droz/live/looper, /droz/live/prise/N). Une case de la tablette
  garde la prise et son heure : si la case a change de prise entre-temps, le bouton ne touche a rien.
- `sansPrises` : ce que la tablette change par menu, pas ou commande est ecarte de REC pendant 0,6 s (sinon la boucle remettait
  le meme preset sans fin).
- Vrai defaut trouve par l'essai : un geste plus long que la boucle relancait une prise, qui coupait la bonne et gardait la
  main immobile. `Looper::dejaPris`, teste. Reste connu : une main
  immobile plus de 0,3 s compte comme lachee, la rebouger refait une prise.
- TouchOSC ne dit pas si le y d'un pad monte ou descend : `racine.lua` le mesure au premier contact (`yBas`). L'essai de bout en
  bout passe dans les deux sens (`Y_EN_HAUT=1`). Pas essaye sur une vraie tablette avant la sortie.

## 2026-12-27 : 0.13.1, relecture de solidite (Zomban, aucune nouveaute)
- Plantage de l'hote reproduit (`DrozCosmogony_outil acharnement`) et corrige : fenetre fermee avec un menu ou la fenetre de nom
  ouverts (live, filtres, nom, Qui mene). JUCE appelle le rappel avec le choix 0 apres la fermeture : `SafePointer` en premier.
  Les menus sans composant rattache (musiciens, grilles) restaient ouverts apres la fenetre : ils y sont rattaches.
- Les calculs de Compost (Choisir, Generer) partaient sur des fils detaches, encore en route si le plugin se fermait.
  `src/Taches.h` : le plugin les attend. Le moteur de Compost n'est pas touche.
- Recepteur OSC : plus d'arret de force. Dossier de live avec un accent : lu en UTF-8 sous Windows.
- Reste retire : la fin d'arc en drop, jamais executee. Le parametre `arc_drop` reste, sans effet.
- Looper : doigt leve puis repose pendant l'enregistrement, geste plus long que la boucle : une autre prise partait a la fin de la
  boucle, coupait la bonne et gardait la main immobile. Trouve par `touchosc/essais/essai.sh`, teste dans `plugin_tests`.

## 2026-12-28 : tablette, un petit fichier par VST (demande de Zomban)
- `generer.py --pages machine` : seulement cette page. Fait : `Droz Drum Machine.tosc`, la page Live seule (Zomban : les autres
  pages de la Drum Machine ne servent pas sur la tablette). Les autres VST attendent son accord, et
  « Droz Live.tosc » n'a pas ete refait (il date de la Drum Machine 0.7).
- Bandeau : le looper seul, sur une ligne (Zomban). Drop, partie, energie, varier et freeze de Cosmogony n'y sont plus : a remettre
  sur la page de Cosmogony quand elle sera refaite.
- Pour assembler : chaque page porte ses places dans son tag (`vue`), les noms des controles sont uniques d'un fichier a l'autre
  (page + rang) et le script de la racine est le meme partout. Une page copiee doit garder ces trois choses.

## 2026-12-31 : tablette, la page de la Drum Machine 0.9
- `Droz Drum Machine.tosc` suit la 0.9 : Build a la place de Base, son chemin (254, 255) et son etape (250, 251), les macros et les
  pads de la 0.9. Les noms des chemins et des etapes sont lus dans `drum-machine/src/Fusion.cpp` par `generer.py`, comme ceux des macros.
- Pas sur la tablette : la piste que Roll fait rouler (aucune commande pour elle dans la Drum Machine).

## 2027-01-02 : 0.13.2, le pad Rolls de la tablette
- Les notes 300 a 404 (pad Rolls de la Drum Machine, tenu et repete) ne coupent pas l'enregistrement du looper, comme 230 a 233. Sans cela, un roll tenu empechait une macro bougee en meme temps de devenir une boucle.
