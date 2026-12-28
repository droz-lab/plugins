# Droz Drum Machine

Responsable : zomban

## But

La boite a rythme du live : 16 pistes de synthese (kick, snare, hats, cymbales, percussions) rangees en groupes, jouees par le Drum Sequencer ou par des pads, avec des kits mixes et prets a jouer. Signe Zomban & Opus.

## Etat

- v0.1.0 (24/12/2026) : premiere version. Moteur, 149 sons d'usine, 26 kits, quatre pages (Kit, Son, Mix, Bibliotheque), sorties separees, etat, presets dans la bibliotheque commune.
- v0.2.0 (162 sons) : retours de Zomban sur les kits de la 0.1. Treize recettes de snare (table `snares` dans `Voix.h`), trois hats fins (Soie, Plume, Givre), cinq kicks ronds, sons voisins ecartes. Avant le coup : presnare, prekick, preperc.
- v0.3.0 : le de (Varier : kit, groupe, piste, cadenas, ecart), annuler / retablir, sons proches, carte des sons, controles et notes de commande de la serie du live, reglages enregistrables par Cosmogony. Retour de Zomban avant sortie : Presence des elans (fins de phrase d'abord, `Devin::rang`, seme par la position), 250 sons (88 de plus, cinq recettes de snare et cinq formes de kick ajoutees en fin de table), 36 kits (dix de plus). Chaque nouveau son a ete ecarte de son plus proche voisin a la mesure ; les hats fins restent les plus proches entre eux (2 a 3 dB). Relecture par un second agent : quatre points sur la Presence (taille de bloc, sortie de boucle, derive, changement de signature), corriges et testes. Apres tout ajout de son : regenerer `CarteSons.inc` (`DrozDrumMachine_tests carte`).
- Dossiers de samples (0.3.0, demande de Zomban) : `src/Dossiers.h` (une instance par processus, fil a basse priorite). Donnees dans `<AppData>/Droz/Drum Machine/` : `dossiers.xml` (dossiers, caches) et `samples.idx` (empreintes, places, jamais d'audio). La place vient des six sons d'usine les plus proches, puis chaque point prend une case libre. Famille : nom du fichier, puis dossiers, puis oreille. Un sample choisi joue seul (`Modele::poserSample`), pese comme un son d'usine. Les tests posent `DROZ_DONNEES` pour ne pas toucher a la vraie bibliotheque. Relecture par un second agent : dix points (fantome muet derriere un kick en sample, deux processus qui s'effacent la liste, calage des anciens projets, gros dossiers), tous corriges ; a retenir : ne jamais tuer un fil de force (`stopThread (-1)`).
- v0.4.0 (retours de Zomban sur la 0.3) : page Kit en huit colonnes (`Modele::cases`, rangement automatique par paires, `places` quand on range a la main), bandes de pistes et derniers sons sous la bibliotheque (`ui/Bandes`, `Fil.h`), favoris (`dossiers.xml`, cles de `Passage` ; les presets gardent leurs etoiles de la bibliotheque commune), styles (`Styles`), retour d'un fantome vers son original, notes sur la courbe de hauteur.
- Fluidite de la carte (4 008 samples, mesure `DrozDrumMachine_tests mesures 24`) : 26 ms par image puis 4 ; un sample bloquait l'interface 7,6 ms, plus le disque, puis 0,04. Trois causes : toute la page se repeignait au moindre survol, le fond transparent se remelangeait a chaque image, et chaque sample etait lu et pese sur le fil de l'interface. Le fond est maintenant une image opaque (`ui/PageCarte.cpp`), le survol ne repeint que son etiquette, `Chargeur` lit et pese derriere (le dernier demande gagne, le point survole est lu d'avance, 48 Mo gardes).
- Porter un son hors de la carte : on emporte le dernier point ou la main est restee 180 ms, pas ceux traverses en sortant ; la piste choisie retrouve son son (`PluginProcessor::garder` / `rendre`).
- Relecture de la 0.4 par un second agent : dix points, tous corriges et les gestes testes a la souris simulee (`testPromenade`). A retenir : ce qui revient d'un fil d'arriere-plan verifie que rien n'a change depuis la demande (`Attente::revision`) ; un cache de fichiers compare aussi date et taille.
- Pas encore la, et l'interface ne le montre pas : moteur de snare de YoY (attend sa PR 258) ; effets par groupe, memoires de la serie (`GrilleMemoires`) liees a Cosmogony. Pas de "grand reglage" declare a Cosmogony : aucun role commun (style, energie...) ne correspond aux macros du kit.
- v0.7.0 (26/12, demande de Zomban : la tablette suit la page Live) : commandes 200 a 245 et etiquettes 129, 146 a 158 (`commanderTablette`, `etiqueterTablette`). Les gestes de la page Live (sans kick, avant, macro montree) sont passes dans `PluginProcessor` : la page et la tablette font la meme chose. Etiquette 129 = presence du sequenceur integre, pour que la tablette relie son rythme a ce kit. Le pad Rolls n'est pas propose sur la tablette, il a son bouton. Une macro de piste s'affiche comme dans la page Kit (« m7|Nom »).

- v0.8.2 (28/12, Zomban dans Bitwig : la fenetre disparait, l'interface de Bitwig se fige un instant, le son continue, le curseur manque sur un seul ecran) : la fenetre et ses menus sont dessines par le processeur au lieu de la carte graphique (`PluginEditor::accorderDessin`, Windows ; retour possible dans l'engrenage de Synthese, `dessin.txt`).
  - CAUSE NON PROUVEE, pas reproduit ici. Ecarte par la mesure (`DrozDrumMachine_tests fusion dessin`) : dessin trop lent (1 a 12 ms par image, 24 au plus a 200 %), geste long (46 ms au pire), forme infinie ou demesuree. Reste l'hypothese d'une carte graphique qui se reinitialise : Direct2D perd alors sa surface, la fenetre est vide jusqu'a ce qu'il la recree.
  - Si le defaut revient en 0.8.2, l'hypothese devient peu probable (reste un cas : JUCE cree chaque menu en Direct2D et il ne passe au processeur qu'au battement suivant, 33 ms) : demander l'Observateur d'evenements de Windows (Systeme, source Display, 4101) et regarder ce qui bloque le fil de l'interface.
- v0.8.1 (28/12) : la 0.8.0 n'est jamais sortie, un test echouait une fois sur quatre au moment de publier. Il avait raison : avec un petit Amount, Varier pouvait ne rien changer dans la grille. Il retire maintenant jusqu'a ce que la mesure A bouge (Drum Machine seule). Lecon : un test qui passe par un tirage au hasard se relance cinquante fois avant la PR.
- v0.8.0 (28/12, grosse liste de Zomban, maquettes validees) : page Live refaite, Base, bibliotheque en cartes, onglets avec interrupteur, onglet Roles, couleurs de sons (`droz::reperes::son`, Drum Machine seule), 32 macros ramenees a 22. A retenir :
  - Les identifiants des macros et pads retires (`live::retiree`, `live::padRetire`) restent des parametres et restent joues ; les menus ne les montrent plus. La tablette reste a refaire (`cosmogony/touchosc/generer.py` compte 32 macros et 17 pads).
  - Le Drum Sequencer publie seul ne change pas de comportement : tout ce qui est neuf passe par `integration`, `sons()` ou `leger`. Zomban : « on verra plus tard » pour lui et la tablette.
  - `ui/Cartes` : une idee du generateur n'est pas un fichier, sa cle dit tout (`pat:<style>:<graine>:<energie>`) et son nom en est calcule. Rangement dans `<AppData>/Droz/Drum Machine/patterns.xml` et `kits.xml`. Un pattern a soi est un preset commun du Drum Sequencer.
  - Swing et placement : par role dans la Drum Machine, par groupe dans le Drum Sequencer, memes champs.
  - Relecture par un second agent : Avant a l'arret, idee sur les sons seuls, piste coupee pendant l'attente, anciens projets (swing par groupe) corriges. Laisse : la dose du drop suit l'intensite du plugin, pas celle d'un drop lance par Cosmogony ; a essayer dans Bitwig avec l'automation en ecriture, une idee en lecture pose puis remet des reglages.
- v0.7.3 (27/12) : reprend le Drum Sequencer 0.40.2 (Evolution allumee : plus de pics de calcul quand un reglage bouge tard dans le morceau).
- v0.7.2 (27/12, relecture de solidite, aucune nouveaute) : reprend les corrections du Drum Sequencer 0.40.1 (menu ouvert quand la fenetre se ferme, ecriture hors tableau dans la grille). Un export audio en cours n'est plus coupe de force a la fermeture : un fil tue garde ses verrous et peut bloquer l'hote.
- v0.7.1 (27/12, plantages de Zomban dans Bitwig et de YoY dans Live) : le potard Clipper du kick avait son milieu pose sur son maximum (0 dB). JUCE en fait une courbe infinie : des que le Clipper n'est pas a 0 (kicks Tech, Hard, Indus, Punch, Riddim, Repli), la page Son dessine un arc sans fin, prend toute la memoire et l'hote tombe. Present depuis la 0.1. Au passage, le potard se regle enfin a la souris (il restait colle a 0). Test `potards`.

## Ou est quoi

- `src/moteur/` : sans JUCE d'interface. `Voix` (synthese d'un coup), `Usine` (sons et kits), `Moteur` (pistes, notes, macros du kit, sorties), `Espace.h` (delai, reverb).
- `src/Modele` : ce qui n'est pas un parametre (son, groupe, couches, courbes, sample) et son XML. `PluginProcessor::modifier(f)` change le modele et previent l'interface par `revision`.
- `src/De` : le de et les sons proches, sans etat. `src/moteur/Timbre` : empreinte d'un son, distance, carte livree.
- **Un son d'usine change ou s'ajoute : refaire la carte**, `DrozDrumMachine_tests carte src/moteur/CarteSons.inc`, puis recompiler. Le test `carte` le rappelle.
- `src/ui/` : une classe par page, `Outils.h` pour le commun.
- `DrozDrumMachine_tests` : sans argument, les tests ; `rendus <dossier> [kit]` ecrit un WAV par kit et mesure l'equilibre ; `captures <dossier> [kit]` ecrit une image de chaque page ; `variations <dossier> <kit>` ecrit le meme groove varie de plus en plus.

## Reperes de reglage (mesures d'un pack de 1 153 coups, medianes)

- Kick : 212 ms utiles, 355 Hz a l'attaque, 101 a 30 ms, 57 a 80 ms, queue vers 46 Hz, stable a 94 ms, mono. Lourd : 527 ms. Trap : 612 ms.
- Snare : corps 312 Hz, 251 ms, centroide 1850 Hz. Clap : 158 ms, centroide 2400 Hz.
- Hats : 51 ms, centroide 8300 Hz, tres larges. Shaker : 375 ms, attaque 13 ms. Crash : 3,3 s, centroide 4650 Hz.
- Kits d'usine : -13 a -20 LUFS, crete sous -0,2 dB, 1,5 a 3,6 % d'un coeur.

## Decisions et lecons

- 24/12 Zomban : 16 pistes au plus, groupes variables (clap dans Snare, shaker dans Hats, crash dans Cymbales) ; macros propres a chaque son ; fantomes lies a leur son d'origine ; seule la queue du kick suit la tonalite.
- Modele pistes / sons / groupes commun avec le Drum Sequencer : `droz/kit.h`.
- Les six macros d'un son sont lues a chaque coup, pas en continu : un coup qui sonne ne bouge pas, et rien a lisser.
- Etat : ne jamais donner la meme cle XML a une couche et a son type (`click` et `type_click`) : le decalage du click se perdait au rechargement.
- Aucun sample dans le depot. Un sample ajoute reste sur le disque : le projet garde son chemin.
- Relecture du 24/12 par un second agent : douze points, tous corriges. A retenir : les attaches de parametres se declarent APRES les potards ; un `nan` dans un projet passe a travers `jlimit` et reste dans un lisseur ; un menu JUCE ne reprend pas l'habillage tout seul (`setLookAndFeel` avant `showMenuAsync`).
- Ressemblance des sons (distance entre spectrogrammes 24 bandes x 10 instants, moyenne au plus proche voisin), 0.1 puis 0.2 : snare 3,0 puis 5,5 dB, hat 1,9 puis 3,0, kick 3,8 puis 3,9.
- `moteur/Elan.h` : `VoixElan` joue l'elan dans le tampon de la piste, avant ses macros et ses envois. `Devin` annonce le coup : pas de latence ajoutee, donc rien a la premiere mesure. Une note MIDI choisie remplace l'annonce ; le Drum Sequencer, qui connait la suite, pourra l'envoyer.
- Relecture de la 0.2 par un second agent : quatorze points, tous traites. A retenir : ne jamais couper un son en deplacant son temps restant (il saute a sa fin) ; lancer un elan APRES les notes du meme echantillon. Assume : les hats Fin, Souffle, Papier et Anneau d'un projet 0.1 ont une attaque un peu plus douce.
- La periode se recalcule sur la grille des doubles croches, jamais a chaque bloc : sinon le son depend de la taille des blocs.
- Le delai ne vide pas son tampon en s'endormant : il retient combien d'echantillons comptent depuis le reveil.
- La carte : t-SNE sur les empreintes, depart grave > aigu et court > long. Les deux axes tiennent (0,98 et 0,85 de correlation), donc ils sont ecrits sur la carte ; 98 % des sons gardent leur plus proche voisin a cote d'eux.
- Annuler : une photo du kit (XML) apres chaque geste fini, 50 au plus. L'automation ne cree pas de pas : seuls les gestes et `modifier()` comptent. Les macros du kit, muet et solo n'y sont pas, expres : ils se jouent.
- Le de repese chaque son tire, l'origine avant ses fantomes : le kit reste mixe quel que soit le tirage.
- Relecture de la 0.3 par un second agent : onze points, tous traites. A retenir : mesurer un son hors du fil audio sans `ScopedNoDenormals` coute dix fois plus ; une annulation ne doit pas recharger un sample (le coup en cours se couperait) ni defaire l'automation ; finir les gestes (`finirGestes`) avant de detruire un potard, sinon le reglage reste tenu.
- 0.4, TouchOSC (25/12, Zomban) : pilotable par Cosmogony 0.11 (`droz/telecommande.h`). Pistes adressees par leur numero stable ; etiquettes : 0-15 pistes, 16-31 sons, 32-127 macros, 128 kit, 130-145 piste de chaque case de la page Kit. Notes propres : 100/101 kit, 110+ de, 130+/150+ son precedent / suivant, 170+ ecouter.
- 0.5, macros au choix (demande de Zomban du 25/12) : douze macros par machine (`nbBase` 6 + 6). Les six ajoutees passent dans un etage commun en fin de voix (`Voix::preparerEffets` / `passerEffets`), saute au neutre : les 250 sons d'usine rendent les memes echantillons qu'en 0.4 (compares un a un). Neutre identique partout par place (7 et 8 au milieu, 9 a 12 a zero) : un projet d'avant s'ouvre pareil quelle que soit la machine. Quelques-unes sont propres a la machine (kick : `kickJoue`, partage avec le dessin ; snare : Fils, Piece).
- 0.5 : le choix des macros montrees (`Affichage.h`) vaut par machine, pas par piste : il survit au changement de kit. Garde dans le projet (`macros_montrees`) et dans `macros.txt` pour les projets suivants. La tablette TouchOSC garde les six premieres.
- `Affichage::de()` rend une reference : ne jamais la prendre sur `affichage()`, qui rend une copie (plantage vu en capture).
- 0.5, relecture : les parametres m7 a m12 sont ranges APRES tous les autres (Cosmogony garde ses prises par numero). `peser` remesure tant que Drive ou Grain sont en jeu. Laisse tel quel : le fantome ne suit pas Couleur, Rondeur, Grain du kick (ni Glisse, Largeur, Tube, Grain de la snare), l'aide de Lien le dit ; a 192 kHz le tuyau ne descend pas sous 94 Hz.
- La pile de Windows fait 1 Mo : verifier les tests sous Linux avec `ulimit -s 1024` quand une voix grossit (plantage vu sur la 0.5).
- 0.5.1 (retour de Zomban du 26/12 : la presnare jouait au hasard en fin de phrase, sur des fills et des rolls). Cause : `Devin` ne connait que le passe et la Presence choisit d'abord les fins de phrase, la ou le Drum Sequencer change ses fills. Corrige des deux cotes : `Annonces.h` suit les coups de fond annonces par le Drum Sequencer (evenement Boson `annonce`, commune 370 ; force 0 = annule) ; une piste suit ses annonces des que les coups annonces arrivent vraiment en MIDI (un autre Drum Sequencer ne la trompe pas), 20 s au plus apres le dernier. Sans annonce, `Devin::sur` refuse les fills en cours, les rolls, un coup entendu une seule fois, et une fin de phrase que les 8 mesures d'avant n'ont pas confirmee. `testPresnareCalee` : 32 mesures avec fills toutes les 4 ou 8, zero elan hors d'une vraie snare.
- 0.6, fusion avec le Drum Sequencer (demande de Zomban du 26/12, maquette validee, « vasy envoi tout »). Decisions : trois pages, page Kit gardee, couleur du groupe de sons, export par une icone, nom garde, projets de test cassables (ils s'ouvrent quand meme, sequenceur eteint).
- `src/sequenceur/*.cpp` inclut les fichiers du Drum Sequencer sous d'autres noms de classe. Jamais de `COMPILE_DEFINITIONS` posees sur ses fichiers : la propriete vaut pour tout le dossier CMake et casse le Drum Sequencer seul.
- `dds::Integration` (cote DS) est le seul lien ; `Fusion.h` (`Pont`) le remplit. `Relais.h` : les reglages du sequenceur montres a l'hote (`seq_<id>`), ranges apres tous les autres pour que Cosmogony garde ses prises.
- Les deux gardent leur presence Boson : Cosmogony, Orbiter et la tablette les voient comme deux plugins separes. Le sequenceur eteint se tait aussi sur Boson.
- `Live.h` : la table des macros et des pads, sans JUCE. En ajouter : a la fin.
- Memoire rappelee : le kit est prepare d'avance (`Prets`) et l'audio change de motif et de sons dans le meme echantillon ; l'interface suit apres.
- Muet et Solo n'ont qu'une valeur, recopiee d'un cote a l'autre par `accorder()` (25 fois par seconde).
- Tests : `DrozDrumMachine_tests fusion [nom]`, et `fusion demo.wav` pour un morceau de demonstration.
- Mesures (machine cloud) : 4 % d'un coeur, pire bloc 0,5 ms pour 2,67.
- Reste : snare de YoY (PR 258), effets par groupe, macros Live sur la tablette.
- Relecture par un second agent (26/12), neuf defauts corriges avant la sortie : les `Relais` se detachent avant que le sequenceur disparaisse ; eteindre, contourner ou couper la sortie MIDI relache les notes ; une memoire apporte ses muets et solos au meme instant ; les reglages imposes a la bascule portent un numero, l'interface confirme celui-la ; un export ignore Cosmogony et continue fenetre fermee ; les courbes lachent les sons a l'arret.
- Tests des liens Boson : jamais en meme temps que d'autres tests de la Drum Machine (ils partagent la zone de la machine).
- Tests : une instance pese environ 340 Ko, toujours sur le tas (`std::make_unique`). Trois sur la pile depassaient le Mo de Windows (plantage vu seulement la-bas, 26/12) ; `ulimit -s 700` le montre sous Linux.
