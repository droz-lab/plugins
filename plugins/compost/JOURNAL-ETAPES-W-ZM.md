# Compost : journal des etapes W a ZM (chaine 5, 2026-12-04)

Deplace de NOTES.md le 2026-12-05 (etape AK : la Release reprend NOTES.md, limite de 125 000 caracteres).

## Etape W : bandeau superieur et partition d'orchestre (2026-12-04), version 0.1.11

`paliers/CHAINE-5.md`, etape W ; retours de Fx sur la 0.1.10 (`DECISIONS.md`, 04/12). Avant de commencer : boucle lue
(rien depuis le 03/12), aucun commentaire sur l'artefact de la maquette ; main fusionnee en cours d'etape (gate
d'arpege a 10 % confirme par Fx, lectures de Claude confirmees : pour l'etape WB).
- Redemarrage (`redemarrage`, 49e reglage) : Instantane, Mesure, Cycle. Instantane = defaut d'une instance neuve ; un
  etat sans ce reglage (0.1.x) prend Mesure dans `setStateInformation` : il sonne pareil. Sur le fil audio : en
  Instantane, une table recue en lecture est prise au debut du bloc ; `memeJeu` compare ce que joue l'instance dans
  l'ancienne et la nouvelle (ligne du role, ou motif et hauteurs) : pareil, la table est prise sans rien couper (sinon
  chaque retouche d'un autre role ferait bafouiller toutes les pistes) ; different, note-off de tout puis la case en
  cours repart. Cycle : la table attend la fin du cycle de la table jouee.
- Muet par role (`muet_basse` ... `muet_batterie`, 50e a 54e) : lus par le fil audio (`muetsAudio`) ; un muet qui
  change sur un role que joue l'instance fait une reprise (tout coupe, la case repart sans le role muet). Publies par
  le chef avec les reglages des roles (`idsRoles` passe a 22, redemarrage compris) : les pupitres suivent, un
  changement sur un pupitre s'ecrit dans le chef. Pas ranges dans les emplacements (SUPPOSE).
- Portees posees : `PluginProcessor::portees` (bit par role, attribut `portees` de l'etat, pas un parametre),
  `poserPortee` retire (role muet) ou remet (il rejoue) ; le meneur les publie (`Partage::portees`) pour l'affichage
  des pupitres.
- Batterie dans l'Ecoute : `tambourOn` (canal 10) et huit voix `Tambour` rendues dans `rendreTemoin` : un sinus qui
  glisse et un bruit (xorshift seme par la note) passe-haut a un pole, chacun avec sa chute ; charley ferme qui coupe
  l'ouvert ; a l'arret tout s'eteint en 30 ms. Niveaux a l'oreille de Claude sur le rendu (kick le plus fort) : a
  regler avec Fx.
- Reglages de la batterie dans les emplacements (decision du 04/12) : `idsEmplacement` + 3. Un emplacement d'avant ne
  les a pas : il prend la valeur de l'etat (ils valaient pour tous les emplacements), pas le defaut ; regle generale
  dans la lecture des emplacements (un reglage absent de l'emplacement et present dans l'etat).
- Interface : `Cycle` devient la partition d'orchestre (`Portee.h`, `ligneJouee` : le modele de ce que joue un role,
  teste sans pixels ; `dessinerPorteeSeule`, `dessinerCleSeule`, `dessinerNoteJouee`). Lignes refaites seulement quand
  la table, les notes communes ou la mesure changent. `BoutonSon` (haut-parleur), "x", "+ Ajouter un role" sont des
  enfants de `Cycle`, places par `actualiser()`. Bandeau superieur : Mode, Sortie, Chiffrage, Port MIDI, Redemarrage,
  Ecoute (casque dessine), Taille (menu, 50 a 200 %, `echelleMin` 0,5), etat en deux lignes. Curseur Role retire
  (`choisirRole` au clic sur une portee).
- Ecarts a la consigne, voulus : le cadre du bas ne garde pas ses quatre rangees de la 0.1.10 : il montre les reglages
  du role choisi (comme le pupitre depuis 0.1.6), sinon cinq portees ne tenaient pas dans 780 points ; l'aide du clic
  au-dessus du cycle et le curseur Graine quittent la facade (info-bulles ; la graine reste un parametre). Durees en
  traits proportionnels, pas en figures de notes (question 13 de PALIER-4.md, avec 14 et 15).
- Device Max (`m4l/build.py`, regenere) : menu Role a cinq choix ; `t i i` puis `== 4` vers "48 x" (batterie) et
  `split 0 3` vers "33 k/3" (partie). Les rangs 33 et 48 sont verifies par un test. Pas essaye dans Live ni dans Max
  (pas d'acces ici) : a verifier par Fx, le .amxd est a recopier dans la User Library.
- Relecture par un second agent (lecture seule), corrections faites : device Max, le 48e reglage ne part plus au
  chargement du Set quand le menu n'est pas sur Batterie (objet `change` : une piste mise en Batterie dans la fenetre
  le restait-elle ? sinon un Set rouvert changeait de role) ; `portees` a 0 dans un etat retouche = toutes ; une frappe
  de batterie n'est plus reprise en route (changement de patron ou muet leve au milieu d'un pas : elle sonnait a cote
  du temps) ; niveaux de la batterie de l'Ecoute baisses de 3 dB (ecretage possible a 100 %) ; un role dont le muet
  est leve par un pupitre retrouve sa portee sur le chef. Trouve correct : pas d'allocation ni de verrou, pas de note
  pendue (Instantane, Cycle, muet, quatre voix), `memeJeu`, rangs des reglages, etat 0.1.10, synchro des pupitres.
  Laisse : l'Ecoute reste bornee par un ecretage dur (pas un limiteur) ; avec le device, sortir d'une Batterie choisie
  dans la fenetre demande de cliquer une portee (ou Batterie puis le role dans le menu du device).
- Verifie : routage (nouvelle `etapeW`, 14 controles ; le banc des tests d'avant se met en Mesure, ce que ces tests
  decrivent), ctest 8/8, pluginval niveau 5, `droz.py fiche-params`. Captures chef et pupitre a 100 % et 150 %,
  selecteur ouvert, portee retiree, comparees a `docs/habillage.png` (couleurs, polices et controles de droz::ui ; les
  icones composees dans le plugin sont a verser a droz::ui) et a la maquette (portees par role, nom cliquable,
  haut-parleur, x, +).
- Ecoute : `recettes/ecoute/mp3/w-ecoute-batterie.mp3`, le son de l'Ecoute seule, sans synthe : un chef aux accords, un
  pupitre Basse pulsee (Suit le kick), un pupitre Batterie, 120 BPM, 4 mesures de rock simple, 4 de house, 4 de funk,
  remplissage toutes les 4 mesures. A ecouter : la batterie s'entend-elle bien a cote des accords, les charleys ne
  sont-ils pas trop presents.
- A regarder dans Live : un Set 0.1.10 rouvert (Redemarrage sur Mesure, tout joue comme avant) ; une piste neuve
  (Instantane : changer d'accord en lecture s'entend tout de suite) ; cliquer les portees pour changer de role ; le
  haut-parleur d'une portee sur le chef fait taire la piste du pupitre ; le nouveau device Max, choix Batterie.
- Prochaine etape : WB (bandeau des motifs, selecteur d'accords en bandeau, nouveaux defauts ; gate d'arpege 10 %).

## Etape WB : bandeau des motifs, selecteur en bandeau, nouveaux defauts (2026-12-04), version 0.1.12

`paliers/CHAINE-5.md`, etape WB ; retours 8 a 15 de Fx sur la 0.1.10 (`DECISIONS.md`, 04/12). Avant de commencer :
boucle lue (aucune reponse depuis le 03/12), aucun commentaire sur l'artefact de la maquette, pas de "Reste de l'etape
W".
- Nouveaux defauts (instance neuve seulement) : `arpege_vitesse` 1/4, `arpege_gate` 10 %, `melodie_ambitus` 11 (le plus
  bas), `melodie_ornements` 0 % ; constantes `...Neuf` de `Chef.h`, a part des defauts du moteur (la structure
  `Reglages`, la recette et la ligne de commande gardent 1/16, 80 %, 12, 20 %). Un etat 0.1.3 et plus porte ses valeurs.
- Notes communes de la basse : `communes_basse` (55e reglage, propre a l'instance, Rejouees par defaut). Le fil audio
  choisit par canal (basse canal 1 : `communes_basse`, sinon `communes`) ; `tenirCommunes (role)` pour la partition et
  le clip. Un etat sans ce reglage prend la valeur de son `communes` (`setStateInformation`). `version_etat` reste 7.
  Lecture du retour 13 ("Basse : rejouer les notes tenues par defaut"), SUPPOSE, question 19 de PALIER-4.md. N'a
  d'effet que si la basse suit un motif plaque (les jeux de basse ont leur ligne).
- Bandeau des motifs : `glisses[role]` (un `juce::Slider` par role), `menuDuRole`, `clipDuRole`. Basse, arpege, melodie :
  `SliderAttachment` sur le reglage. Accords et batterie : `echelleDesMotifs` / `echelleDesPatrons` (`Chef.cpp`, tous
  du simple au dense par attaques par mesure, a egalite l'ordre du menu) et une `ParameterAttachment` qui traduit
  position <-> rang (le reglage garde le rang du motif : rien ne change pour l'etat ni l'automation). Menus de la
  basse, de l'arpege et de la melodie avec intitules : l'attache de JUCE compte les options sans les intitules (lu
  dans `juce_ComboBox.cpp`), donc l'ordre des valeurs suffit. La densite de la melodie passe du curseur a crans au
  couple curseur + menu, comme les autres roles. `Contenu::clic` : un clic sur le nom d'un role le choisit.
- Mise en page (1100 x 780 inchange) : bandeau des motifs 138 points (chef : cinq colonnes de 64, puis les autres
  reglages du role, 50), 80 sur un pupitre ; selecteur 102, fixe. La partition d'un chef passe d'environ 390 a 290
  points : cinq portees tiennent a interligne reduit (5 a 6 au lieu de 8). Les noms des lignes de la batterie gardent
  46 points de large meme a petit interligne. A revoir a l'etape X, qui refait le haut de la page.
- Ecarts a la consigne, voulus : Accords (longueur du cycle), Sons et Duree ne sont visibles que quand la portee
  Accords est choisie (seconde rangee du bandeau), plus de place ailleurs avant l'etape X (question 17) ; "Notes
  communes" n'est plus montre pour l'arpege, la melodie ni la batterie (sans effet sur leurs lignes) ; les cinq clips
  deviennent de petits boutons "Clip" pres du nom de chaque role (tirables sans changer de role).
- Selecteur (`Selecteur`) : toujours visible sur un chef ; `ouvrir (-1)` = la palette. `reconstruire` ne refait les
  boutons du mode et des emprunts que si leur liste ou l'ecriture change ; les cartes de suggestions d'avant restent,
  desactivees (35 %), jusqu'a `relever`. `BoutonTirable` (l'ancien `BoutonClip`, generalise) : au-dela de 6 points,
  `Selecteur::glisser` lance le glisser de JUCE (`DragAndDropContainer` = l'editeur, description "compost-accord:" +
  chiffrage classique, carte dessinee a l'echelle de la fenetre). `Cycle` est la cible (`DragAndDropTarget`) : `visee`
  (cadre clair epais), `depot` -> `PluginEditor::poserAccord` (plus tard sur le fil de message : garde l'accord,
  choisit la case, dit l'erreur). Un lacher ne libere jamais une case.
- "Conduite des voix" : nom garde ; la phrase du choix courant est ecrite a cote du curseur (`phraseConduite`),
  l'info-bulle dit les deux. Autres noms proposes a Fx : question 20.
- Tests : `etapeWB` (voir VERIFICATIONS.md (ex FICHE.md, "Comment on verifie")) ; le banc remet les reglages des 0.1.x
  (`reglagesDAvantWB`), les tests d'avant decrivent ces versions. Le glisser a la souris lui-meme n'est pas teste (pas
  de souris sous xvfb) : la cible, le depot et la pose le sont. A essayer par Fx dans Live : glisser un accord du
  bandeau sur une case, a 100 % et a une autre taille (la carte suit-elle bien la souris ?).
- Verifie : ctest 8/8 (routage : 0 echec), pluginval niveau 5, `droz.py fiche-params`. Captures regardees
  (`compost-wb-chef-palette`, `-chef-100` case choisie, `-chef-attente` suggestions attenuees, `-chef-150`,
  `-pupitre-100`) et comparees a `docs/habillage.png` : fond, cadres, polices, curseurs, menus et boutons de droz::ui,
  orange seulement pour ce qui joue ou ce qui est regle (case jouee, role de la piste, valeur des curseurs, filet de
  probabilite).
- Ecoute : `recettes/ecoute/mp3/wb-defauts.mp3`, le son de l'Ecoute seule : chef aux accords, pupitres Basse, Arpege et
  Melodie, 120 BPM, case 2 imposee (VI6, meme basse que la case 1). Quatre mesures avec les reglages d'une instance
  0.1.11 (arpege en doubles croches liees, basse tenue sur deux mesures, ornements 20 %), puis quatre avec ceux d'une
  instance neuve 0.1.12 (arpege en noires tres detachees, basse rejouee a chaque accord, melodie sans ornement).
- Relecture par un second agent (lecture seule), corrections faites : les rappels des curseurs de motif sont vides
  dans le destructeur de l'editeur (fenetre fermee en plein glisser : `onDragEnd` appelait une attache deja detruite) ;
  un accord tire puis lache sur son propre bouton n'est plus un clic (il gardait ou liberait la case) ; un bouton
  grise ne se tire pas ; l'etat allume des suggestions attenuees suit la case ; info-bulle et curseur main sur le nom
  des roles ; la carte du glisser prend l'echelle de la page seule ; le test de l'etat 0.1.11 fait jouer la basse (4
  voix, note commune imposee) et compte les boutons crees. Trouve correct : pas d'allocation ni de verrou ajoutes,
  canal de la basse, rangs des reglages, emplacements et pupitres inchanges, pas de boucle entre curseur, attache et
  menu, generations des suggestions, mise en page a 1100 x 780 sans chevauchement.
  Laisse, a savoir : dans un Set 0.1.x ou "Notes communes" est automatise, l'automation ne touche plus la basse (elle
  garde la valeur du chargement, `communes_basse`) ; au clavier, un curseur de motif change le reglage sans geste
  d'automation (comme l'attache de JUCE).
- NOTES.md approche la limite de la Release (125 000 caracteres, docs/PIEGES.md) : a la prochaine etape, sortir les
  etapes A a K dans un journal a part, comme `JOURNAL-PALIER-1.md`.
- Prochaine etape : X (banque de progressions, formes du morceau, tonalite et mode).

## Etape X : banque de progressions, formes du morceau, tonalite et mode (2026-12-04), version 0.1.13

- Avant tout : boucle lue (aucune reponse depuis le 03/12), aucun commentaire sur l'artefact de la maquette, pas de
  "Reste de l'etape WB". Garde d'ordre : PR 125 (WB) fusionnee a 12:18 UTC ; verrou pose a 12:19.
- Banque (retours 4 et 5 du 03/12, 6 du 04/12 ; PALIER-4.md 4.4) : 12 etiquettes (`etiquettes`, TextButton de droz::ui)
  qui ne sont que les poids `poids_...` : clic = 100 % ou 0 % (`basculerStyle`), un poids partiel (etat d'avant, "un
  peu de" 35 %) allume et s'ecrit ("Latin 35 %"). "Style" et "Un peu de" retires. Aucune allumee : tous les styles a
  parts egales (`compost_plugin::poidsEffectifs`, applique a la lecture des parametres et des emplacements ; le moteur
  et `recetteDe` refusent toujours des poids tous nuls). Noms courts sur les etiquettes (`nomEtiquette`), complets dans
  l'info-bulle. La liste est inchangee (ListeVue du chef) : le test la compare ligne a ligne a `compost::navigateur`.
  Recherche rapide (`ListeProgressions::chercher`, `contient`) : accords a la suite, le dernier en debut de chiffrage,
  ecriture affichee ou classique, majuscules comptees. Le menu de filtre par style disparait ; `filtreStyle` reste dans
  l'etat (les tests d'avant le reglent) et un etat qui le porte montre "Style X seulement x" pour l'enlever. Commune ->
  Rare et le de en bas de la banque.
- Formes (PALIER-4.md 6, decision du 04/12 question 5) : `forme` (56e, entier 0 a 31 = numero de la forme dans la base,
  pas un rang de menu ; nom par `withStringFromValueFunction`) et `enchainer` (57e). `planDeForme` (cache par numero,
  forme inconnue = Boucle), `choisirPartie`, `choisirForme` (geste, puis premiere partie), `synchroniserForme`
  (minuterie, apres `synchroniserEmplacement`). `BandeParties` : composant dessine avec les couleurs et polices de
  droz::ui (comme Crans), une case par partie, pleine pour la partie jouee, cernee pour les autres passages du meme
  emplacement, corps 8,5 si le nom ne tient pas. Menu des formes classe par `formesClassees` avec les poids (refait
  seulement quand les poids changent). Accents ajoutes a l'affichage (`accentuer` : Pre-refrain, Montee, Theme,
  composee) : la base les ecrit sans accents.
- Enchainer : pendant la derniere case du cycle joue (`vuCase`, `vuCases`), le chef passe a l'emplacement de la partie
  suivante et `Chef::auCycle` passe a vrai : les tables publiees portent `Table::auCycle` (diffusees aux pupitres). Le
  fil audio ne prend une table `auCycle` qu'au retour du cycle (ni en Instantane, ni en Mesure avant), et pose alors
  `origine` (debut de la grille des cases, en noires) a cette date : la partie commence a sa premiere case meme si le
  cycle d'avant avait une autre longueur. Un depart ou un saut remet `origine` a 0 (comme avant). Le drapeau tombe
  quand le fil audio a pris une table `auCycle` (`vuAdoptionsAuCycle`) ou si on arrete ; un nouveau passage attend une
  case autre que la derniere (arret puis reprise dans la derniere case : la partie n'est pas sautee). Meme emplacement
  (Refrain, Refrain) : rien a recomposer. SUPPOSE : une partie dure un tour de son cycle.
- Mise en page : page de 1100 x 880 (780 avant) ; forme sous le bandeau ; a gauche Tonique et Mode (libelle "Mode",
  reglage `gamme`) puis la partition (354 points de haut contre environ 290 en 0.1.12) ; a droite la banque (360 de
  large, de la forme au selecteur). `tailleDepart` : une taille au rapport 1100/780 garde son echelle ; tolerance du
  rapport portee a 0,02 (le test commun agrandit de 60 x 40 et attend la meme taille au rechargement).
- Tests : `etapeX` (voir VERIFICATIONS.md (ex FICHE.md, "Comment on verifie")). Mis a jour : tailles (880), nombre de reglages (`>= 55` dans W
  et WB, 57 dans X). Le rendu MP3 de l'Ecoute vient du test d'Enchainer (`COMPOST_CAPTURE`).
- Relecture par un second agent (lecture seule), corrections faites : une partie commence a sa premiere case quand les
  cycles n'ont pas la meme longueur (`origine` ; le test essaie 2, 3 et 4 cases) ; drapeau baisse a l'adoption et pas a
  la premiere case vue (chef lent) ; pas de passage repete apres un arret dans la derniere case ; plan de forme copie
  dans `synchroniserForme` et `choisirPartie` (une automation de `forme` ne le change plus en route) ; menu des formes
  pas reclasse a chaque tic.
- Verifie : ctest 8/8, pluginval niveau 5 (SUCCESS), `droz.py fiche-params`. Captures regardees (`compost-x-chef-100`,
  `-chef-150`, `-pupitre-100`, `-recherche`) et comparees a `docs/habillage.png` : fond, cadres, polices, menus,
  boutons et cases de droz::ui, orange seulement pour ce qui joue ou ce qui est regle (partie jouee, etiquettes
  allumees, case jouee).
- Ecoute : `recettes/ecoute/mp3/x-enchainer.mp3`, l'Ecoute d'un chef en 4 voix (basse et accords), forme
  couplet-refrain enchainee : intro (do, 2 accords), couplet (re, 4), refrain (mi, 4), couplet, refrain, refrain, outro
  (sol, 3), puis l'intro et le couplet qui reviennent. A ecouter : chaque partie entre sur sa premiere case, au retour
  du cycle, sans note coupee ni trou.
- A essayer par Fx dans Live : Enchainer sur un Set avec pupitres (les pupitres suivent-ils la partie au bon moment ?),
  un pad par partie (reglage Emplacement), la recherche au clavier dans la banque.
- Petit defaut vu, pas touche : la phrase d'un pupitre dit "Pupitre de les accords" (nomDuRole avec article).
- Prochaine etape : XM (bandeau des 8 macros) ; la page aura besoin d'environ 50 points de plus ou d'une partition plus
  basse.

## Etape XM : bandeau des 8 macros (2026-12-04), version 0.1.14

- Avant tout : boucle lue (aucune reponse depuis le 04/12 10:00), aucun commentaire sur l'artefact de la maquette, pas
  de "Reste de l'etape X". Garde d'ordre : PR 128 (X) fusionnee a 13:13 UTC ; verrou pose a 13:2x UTC.
- Sources lues le 04/12 : Live 12, manuel, chapitre 24 "Instrument, Drum and Effect Racks" (Macro Controls : Map, une
  macro sur plusieurs reglages, Min / Max par assignation, Min au-dessus de Max = inverse, Rand qui tire les macros
  assignees, variations) ; Bitwig Studio, guide, "MIDI Controllers" (Remote Controls : 8 controles par page, pages de
  preset, assigner = cliquer le controle puis le reglage). Repris : Map par un geste, plages, inversion, de sur les
  seules macros assignees, pages de 8. Pas repris : nom et couleur propres a la macro, variations (le de et les
  emplacements en tiennent lieu), Live grise le reglage pilote (ici il reste reglable : dernier geste gagnant).
- `src/Macros.h/.cpp` (`compost_plugin::Macros`, cree a la fin du constructeur du processeur) : 4 pages de 8 macros,
  cibles (id, min, max normalises), 6 par macro. Ecoute tous les parametres (`AudioProcessorParameter::Listener`) :
  `parameterValueChanged` (fil audio possible, atomiques seulement) note la date d'un changement hors geste, hors
  ecriture d'une macro et hors ecriture du plugin (`Macros::Interne`, pose autour des synchronisations de la minuterie
  et de setStateInformation) : c'est l'hote ; `tenuParHote` = moins de 2 s. `parameterGestureChanged` compte les gestes
  et note le reglage touche pendant l'apprentissage ; l'assignation se fait dans `suivre()` (pas sous le verrou des
  rappels de JUCE). `suivre()` (minuterie du processeur, avant les synchronisations, pas pendant un chargement) : une
  macro qui a bouge ecrit ses cibles (geste complet, au pas du reglage), sauf celles que l'hote tient ou qu'on tire.
  `recaler` pose une macro sur son premier reglage (instance neuve, page, premiere cible, etat d'avant XM), sauf si
  l'hote l'automatise. De : SplitMix64 du numero du tirage et de la macro, au centieme ; Annuler remet les reglages
  (sauf ceux de l'hote) puis les macros sans effet ; l'historique se vide au changement de page.
- Etat : enfant `MACROS` (page, tirage, PAGE > MACRO > CIBLE), retire de l'arbre avant replaceState, relu avec
  tolerance (page hors bornes, reglage inconnu ou macro ignores, valeurs non finies) ; `apresChargement` : les macros
  relues ne s'appliquent pas. Pas de changement de `version_etat`.
- Interface : `BandeMacros` (PluginEditor.h), sous le bandeau superieur, chef et pupitre (voir FICHE.md, Interface). La
  page reste a 1100 x 880 : la partition passe de 354 a 290 points (le test de l'etape X demande 280 au lieu de 300).
- Corrige au passage : un clic sur une option d'un curseur a crans (`Crans::mouseUp`) n'etait pas un geste pour l'hote
  (l'attache de JUCE ne fait begin / end qu'au glisser) : il passe par `ScopedDragNotification`.
- Relecture par un second agent (lecture seule), corrections faites : l'apprentissage ignorait les ecritures de la
  minuterie mais pas celles du plugin (Enchainer, demandes des pupitres) ; une macro n'ecrit plus un reglage qu'on tire
  (gestes comptes) ; assignation sortie du rappel de geste ; une macro automatisee ne se recale pas ; un
  reapprentissage garde la plage reglee ; Annuler laisse les reglages de l'hote. Laisse, a savoir : si un hote charge
  l'etat hors du fil de message pendant que la minuterie lit les pages, une course reste possible (Live charge sur le
  fil de message) ; apres un rappel d'emplacement, les macros ne sont pas recalees (le premier mouvement fait sauter le
  reglage vers la plage).
- Echec en CI (Linux) corrige : la date d'un changement de l'hote etait notee `compteur | 1`, donc parfois une
  milliseconde dans le futur, et l'ecart non signe debordait (le reglage n'etait pas tenu). Ecart signe (`recent`).
- Verifie : ctest, pluginval niveau 5 (SUCCESS), `droz.py fiche-params`. Captures regardees (`compost-xm-chef-100`,
  `-detail`, `-assigner`, `-de`, `-chef-150`, `-pupitre-100`) et comparees a `docs/habillage.png`.
- Pas de rendu MP3 : le son ne change pas (les macros ecrivent dans les reglages existants).
- A essayer par Fx dans Live : mapper Macro 1 a un bouton du controleur, Assigner sur un curseur, le de ; une macro
  automatisee dans l'arrangement ; ce que fait Live quand une macro bouge un reglage qui a sa propre automation.
- Prochaine etape : Y (duree et motif par case).

## Etape Y : duree et motif par case, 4 mesures, gate des accords (2026-12-04), version 0.1.15

- Avant tout : boucle lue (aucune reponse depuis le 04/12 10:00), aucun commentaire sur l'artefact de la maquette, pas
  de "Reste de l'etape XM". Garde d'ordre : PR 130 (XM) fusionnee a 15:58 UTC. Le relais XM -> Y avait ete refuse
  (bloc retire du haut de ce fichier) ; Y a demarre a 17:02 UTC (verrou).
- Sources lues le 04/12 (cadrage des ornements) : Wikipedia, "Nonchord tone" (appoggiature : approchee par saut,
  resolue par degre, accentuee ; anticipation : "une note du second accord jouee tot" ; retard, broderie, echappee) ;
  Wikipedia, "Added tone chord" (add2/add9, add4, add6, 6/9 : une note ajoutee sans la septieme).
- Moteur : `compost::rythmerAccords` (motifs.h) joue chaque accord avec sa date, sa duree et son motif ; `rythmer` en
  est le cas uniforme (memes notes qu'avant, tests du moteur verts).
- Plugin, `Chef` : `ParCase` (duree et motif de chaque case, dans `Reglages`) ; `decouper` repete chaque accord de la
  composition en cases d'une unite (pgcd des durees en demi-mesures) quand les durees different ; sections comptees
  comme le moteur (cases / accords par mesure) ; table : `decoupee`, `suite`, `longueur`, `caseDe`, `motifDe`, motifs
  `autres` (un par motif different) ; `casesMax` 16 -> 64 ; `appliquerGate` raccourcit les frappes. 4 mesures : la
  repetition de la melodie et de la batterie (`mpa` fois), `noiresParCase`, la portee (alterations par mesure) vont
  jusqu'a 4. Une basse tenue fusionne ses notes sur les cases d'un meme accord.
- Lecture : `bornesAccord` ; le motif d'une case se lit depuis le debut de son accord, jusqu'a sa fin ; `entrerCase`
  avec `continuer` ne rejoue pas ce qui sonne dans la suite d'un accord (un saut ou un depart, si). Une nouvelle table
  prise au milieu d'un accord coupe ce que l'ancienne tenait au-dela (relecture). `memeJeu` compare les champs par case.
- Etat 8 : `d0` a `d7`, `m0` a `m7` dans CASES et chaque emplacement (absents : 0) ; `accords_gate` (66e reglage, dans
  les emplacements et la synchro des pupitres, absent : 100 %). `duree_accord` : "4 mesures" en fin de liste, defaut
  neuf. A savoir : une automation ou un mappage de `duree_accord` enregistre en valeur normalisee se decale (3 -> 4
  valeurs), de meme les plages des macros posees sur lui ; l'etat garde la valeur.
- Interface : menus "Duree" et "Motif" de cet accord dans le bandeau du selecteur (sous les accords du mode, a cote de
  la saisie) ; coin creux sur le chiffrage d'une case qui differe ; boite d'un accord sur toutes ses cases ; Duree des
  accords en menu, curseur Gate dans les autres reglages des Accords.
- Tests : `etapeY` (VERIFICATIONS.md (ex FICHE.md, "Comment on verifie")) ; les tests d'avant remettent 1 mesure (`reglagesDAvantY`).
- Relecture par un second agent (lecture seule), corrections faites : sections de la grille decoupee (la melodie se
  taisait a 4 mesures avec une case de 2), table prise au milieu d'un accord (l'ancien accord sonnait sous le nouveau),
  portee bornee a 2 mesures, boite recalculee sur une copie de table a chaque case. Laisse : a 4 mesures dans une mesure
  de plus de 8 noires, la grille des lignes plafonne a 32 noires (comme avant au-dela de 16 noires a 2 mesures).
- Verifie : ctest, pluginval niveau 5 (SUCCESS), `droz.py fiche-params`. Captures regardees (`compost-y-chef-100`,
  `-chef-150`) et comparees a `docs/habillage.png` : couleurs, polices et menus de droz::ui, l'orange seulement pour ce
  qui joue ou ce qui est regle.
- Ecoute : `recettes/ecoute/mp3/y-avant-apres.mp3`, l'Ecoute d'un chef en 4 voix a 110 BPM, accords d'une mesure :
  8 mesures comme avant, puis la case 2 sur 2 mesures (un seul accord, pas rejoue), la case 1 en croches (son motif),
  gate 60 % (plus detache). A ecouter : la case longue tient sans attaque au milieu, rien ne pend a l'arret.
- A essayer par Fx dans Live : une instance neuve (4 mesures), Duree et Motif d'un accord depuis le bandeau, le Gate.
- Prochaine etape : YB (basse et batterie) ; les ornements d'accords restent (en tete de ce fichier).

## Etape YB : jeux de basse, vitesse de la batterie (2026-12-04), version 0.1.16

- Avant tout : boucle lue (aucune reponse depuis le 04/12), aucun commentaire sur l'artefact de la maquette. Garde
  d'ordre : PR 135 (Y) fusionnee a 18:01 UTC ; verrou pose a la suite. Le "Reste de l'etape Y" (ornements d'accords)
  touche aux accords : il reste en tete pour l'etape qui les reprendra.
- Sources lues le 04/12 (liste dans PALIER-4.md 7.3) : LANDR, Yamaha (deux pages), Wikipedia Tumbao et Boogie, Guitar
  World, Dummies, Puget Sound, Attack Magazine, Open Music Theory ; Drive DROZ, "FLX_MIDI v1 - spec et montage" (macro
  Vitesse : ClipRate, /4 a x4). Le patch Max "cliprate" n'a ete trouve ni dans le depot ni dans le Drive (seule sa spec).
- Moteur : `JeuBasse` gagne au bout croches, contretemps, pedale, fondamentale-quinte-octave, arpege-1-3-5, poussee,
  reggae, tumbao, funk, shuffle (regle `basse-jeu-dessins`) : un dessin d'une mesure de 4 temps cale sur la mesure,
  coupe a la fin de la case ; pedale liee sur tout le cycle ; le tumbao n'anticipe l'accord suivant qu'a la fin de
  l'accord, et l'approche ne remplace pas son anticipation. `ReglagesBatterie::vitesse` (regle `batterie-vitesse`) :
  la boucle par mesure de `jouerBatterie` passe a une table (date en tics, instrument) ; x1 = l'ancien code frappe pour
  frappe (verifie par le relecteur sur les 20 patrons, 4 remplissages, 5 decoupages ; seules 40 dates du shuffle
  changent au dernier chiffre du flottant). Recette : `roles.batterie.vitesse` ("/4" a "x4"), le rapport la dit.
- Plugin : "basse_jeu" a 16 valeurs (les 6 d'avant inchangees) ; menu par familles (`ordreDesJeuxBasse`) et curseur
  du plus simple au plus dense (`echelleDesJeuxBasse`). "batterie_vitesse" (67e reglage, /4 a x4, x1), dans les
  emplacements et la synchro des pupitres, en crans dans les autres reglages de la Batterie. La ligne de batterie de la
  table passe a 4096 notes (`notesBatterieMax`) : 8 accords de 4 mesures du patron le plus dense a x4 tiennent.
  Pas de changement de `version_etat` : un etat d'avant n'a pas la vitesse et joue x1.
- A savoir : une automation ou un mappage de "basse_jeu" enregistre en valeur normalisee se decale (6 -> 16 valeurs),
  comme "duree_accord" a l'etape Y ; l'etat garde la valeur. La macro "Jeu de basse" (page Rythme) balaie l'ordre des
  valeurs, pas l'echelle du curseur. En "Basse et kick" Suit ou Evite, la basse prend le rythme du kick sur les cibles :
  la pedale et les dessins se perdent (voulu, mais sans remarque).
- Tests : moteur (`basse-jeu-dessins`, `batterie-vitesse`), plugin (`etapeYB`) ; le test du curseur de basse de l'etape
  WB suit l'echelle ; le test d'etat de l'etape V compte 5 reglages "batterie..." retires.
- Relecture par un second agent (lecture seule, banc comparant l'ancien et le nouveau `batterie.cpp`), corrections
  faites : dessins cales sur la mesure (avec deux accords par mesure, la seconde moitie perdait le "et" du 4, la quinte
  du reggae, l'anticipation du tumbao), anticipation du tumbao seulement a la fin d'un accord long, approche qui
  effacait l'anticipation, capacite de la batterie (2048 -> 4096).
- Verifie : ctest, pluginval niveau 5 (SUCCESS), `droz.py fiche-params`. Captures regardees (`compost-yb-basse`,
  `-batterie`, `-batterie-150`) et comparees a `docs/habillage.png` : crans et menus de droz::ui, la Vitesse a cote de
  Basse et kick.
- Ecoute : `recettes/ecoute/mp3/yb-basse-jeux.mp3` (les dix jeux dans l'ordre croches, contretemps, pedale, 1-5-8,
  1-3-5, poussee, reggae, tumbao, funk, shuffle ; 8 mesures chacun en la eolien, i VI III VII, avec une batterie du
  style) et `yb-batterie-vitesses.mp3` (rock simple /4, /2, x1, x2, x4, basse qui suit le kick). A juger : les rythmes
  deduits (reggae, tumbao, funk, shuffle), et si x4 reste utile ou devient du bruit.
- Cadre sans construire (PALIER-4.md 7.3, questions 24 a 27) : reglages pratiques de la batterie (Swing et Force des
  fantomes recommandes), bouton Ternaire (un reglage de piste qui deplace les secondes croches au tiers de temps dans
  tous les roles) : a mettre en tete de CHAINE-6.md (il touche les cinq roles).
- A essayer par Fx dans Live : les jeux Tumbao et Shuffle sous une batterie bossa et shuffle, la Vitesse x2 sur un
  patron trap ou house.
- Prochaine etape : Z (edition des notes dans la portee).

## Etape Z : edition des notes dans la portee (2026-12-04), version 0.1.17

- Avant tout : boucle lue (aucune reponse depuis le 04/12 18:00), aucun commentaire sur l'artefact de la maquette, aucune
  note non lue sur la fiche Regis "generateur-harmonique". Garde d'ordre : PR 138 (YB) fusionnee a 19:23 UTC ; verrou
  pose a la suite. Le "Reste de l'etape Y" (ornements d'accords) reste en tete : Z ne touche pas a la lecture des accords.
- Sources : DECISIONS.md, Partition (2026-12-02 : "une note deplacee devient une contrainte et la conduite se refait
  autour") ; paliers/CADRAGE-PARTITION.md, etape 3 (une note imposee impossible est refusee avec la regle en cause) et
  SUPPOSE (contrainte de la conduite, pas ecriture directe dans la table) ; PALIER-4.md 4.7 volet 3.
- Moteur : `NoteImposee` (accord, voix ou -1, hauteur) dans `DemandeVoix::imposees` ; `realiser` ne garde que les
  dispositions candidates qui la portent (dans la couche de l'accord : un accord tenu la partage), le plus court chemin
  fait le reste. Refus (regle `voix-note-imposee`, ajoutee a savoir/regles/voix.json, niveau I) : pas d'accord ou de voix
  a ce rang, pas un son de l'accord, hors tessiture, aucune disposition qui la porte. Recette : `voix.imposees`
  (FORMAT.md). Liste vide : rien ne change (recettes de reference identiques ; version du moteur pas montee, comme aux
  etapes d'avant : elle est dans les rapports de reference).
- Plugin : `ParCase::note` (hauteur par case et par voix, 0 = libre) et `noteSur` (cle "accord@tonique.gamme") ;
  `notesQuiValent` ne passe a la recette que les notes dont la case joue la meme cle (sinon elles dorment) ; `recetteDe`
  les ecrit a chaque passage du cycle dans la section. `composerTable` : une composition refusee a cause d'elles est
  refaite sans, l'alerte le dit ; `Table::imposees` marque les voix jouees telles quelles. Processeur : `imposerNote`
  (verifie d'abord la conduite par `conduitePossible`, sur le fil de message, puis ecrit sous `verrouCases` si rien n'a
  bouge entre-temps), `libererNote`, `annulerNote` (32 au plus, vide au changement d'emplacement ou d'etat). Etat :
  `n0` a `n7`, `ns0` a `ns7` dans CASES et les emplacements, lecture tolerante ; pas de changement de `version_etat`.
- Interface (`Cycle`) : prise d'une tete de la portee Accords (de la derniere dessinee a la premiere ; a l'unisson, la
  voix la plus haute), glisser = aimantation sur le son de l'accord le plus proche (`cibleSous`, on l'entend, son nom
  s'ecrit), lacher = `deposerNote` ; table changee pendant le glisser : refus dit. Note imposee cerclee d'orange (aussi
  quand la portee fusionne une note commune tenue ou un unisson : `imposeesSous` regarde toutes les cases de la note) ;
  double-clic : liberee ; bouton "Annuler la note" en haut a gauche ; message sous les chiffrages (refus 9 s).
- Relecture par un second agent (lecture seule), corrections faites : notes communes tenues et unissons (cercle,
  double-clic et prise sur la bonne voix), une autre tonique ne fait plus ignorer toutes les notes (cle avec tonique et
  mode), course avec un etat recharge pendant la verification, table changee pendant le glisser, Annuler sans rien a
  annuler, alerte ajoutee a celle d'une ligne refusee, message de refus raccourci a sa raison. Laisse, a savoir : la
  verification compose sur le fil de message (quelques millisecondes pour 4 a 8 accords, pas mesure dans Live) ; une note
  tenue d'un accord au suivant n'a qu'une tete, on ne peut prendre que celle de la premiere case.

## Etape ZM : melodie, phrase, fin de la chaine 5 (2026-12-04), version 0.1.18

- AVANT TOUT : aucune reponse de Fx depuis midi (lire_reponses, vrac compris), aucun commentaire sur la maquette, aucune
  note non lue sur "generateur-harmonique". Garde d'ordre : PR 141 (Z) fusionnee a 20:58 UTC ; verrou pose a la suite.
  Le "Reste de l'etape Y" (ornements d'accords) reste en tete : ZM ne touche pas aux accords ; il passe en tete de
  CHAINE-6.md.
- Sources lues le 2026-12-04 : Open Music Theory, The sentence (fragmentation, "accelerated melodic rhythm" dans la
  continuation) et Phrase archetypes (periode : idee de base et idee contrastante ; "Increased rhythmic activity") ;
  Berklee Online, Mastering Melody (repetition, contraste de longueurs de notes, "rest space") ; Attack Magazine,
  Legato synths (un synthe mono ne glisse que si les notes se chevauchent). Liens dans savoir/regles/lignes.json.
- Moteur (`ReglagesMelodie`) : `DensiteMelodie::rondes` au bout de l'enum (noms de recette inchanges) ; `FormePhrase`
  (egale, ab, aaba, abac, periode, sentence, melangee) : la densite de chaque mesure vient de sa lettre ; `passage`,
  `silences` (chances), `liees`, `glide`. Ordre apres les ornements : passage, silences, liees, glide. Trois usages de
  hasard nouveaux (10 forme, 11 passage, 12 silence). Defauts = la melodie d'avant a la note pres (recettes de reference
  inchangees). Cinq regles ajoutees (melodie-forme, -passage, -silences, -liees, -glide), FORMAT.md, rapport (seulement
  ce qui differe des defauts).
- Ce qui a ete essaye et change : notes de passage d'abord sur la seconde moitie de la note (sur une ronde, le 3e temps :
  un temps fort, refuse par le test des types) -> la fin de la note, un temps au plus chacune ; elles comblaient aussi le
  saut avant une appoggiature (qui doit s'aborder par saut) -> jamais vers une appoggiature ; les silences coupaient un
  retard avant le temps fort -> jamais un retard ni une appoggiature ; la Sentence donnait la meme melodie que aaba sur
  une phrase de 4 mesures -> presentation un cran plus calme, continuation au moins deux crans plus vite.
- Plugin : `melodie_densite` passe a Rondes, Blanches, Noires, Croches (Rondes pour une instance neuve), version d'etat 9
  (un etat 8 et moins monte d'un cran, dans l'etat et chaque emplacement). Cinq reglages declares apres tous les autres
  (rangs 67 a 71), ranges dans les emplacements et suivis par les pupitres. Page de macros "Melodie" : forme, passage et
  silences a la place de trois reglages d'arpege. Interface : rangee Melodie (Etendue en notes, Phrase, Forme,
  Ornements, Notes de passage, Silences, Notes repetees, Glide), colonnes resserrees pour tenir dans 1100 points.
- Rendus (recettes/ecoute/mp3, 100 BPM, chef aux accords + pupitre Melodie, Ecoute, 8 mesures) : zm-rondes,
  zm-croches-rejouees et zm-croches-liees (comparer), zm-forme-aaba, zm-forme-sentence, zm-forme-melangee, zm-passage,
  zm-silences. Le glide ne s'entend pas dans l'Ecoute (pas de portamento) : a essayer sur un synthe mono en legato.
- Relecture par un second agent (lecture seule), corrections faites : en pupitre, la rangee de la melodie debordait (le
  Glide sans place) -> colonnes resserrees, test du pupitre ; notes de passage sur le 3e temps d'une ronde ou en doubles
  croches pointees en 3/4 -> une croche ou un temps, jamais sur un temps fort ni un debut de case (test rondes 4/4 et
  3/4) ; elles mangeaient la fin longue d'une phrase -> jamais la derniere note d'une phrase ; notes liees par-dessus la
  fin d'une phrase, ou d'un temps faible vers le squelette (le critique jugeait a la mauvaise date) -> pas liees ; silence
  sur la preparation d'un retard -> non ; formes muettes sur les phrases courtes -> lettres reparties sur les mesures
  avant la derniere, Sentence = Egale sous 3 mesures. Laisse : `reglagesDuRole` (jamais appele) ne connait pas les cinq
  reglages ; en pupitre le libelle "Notes de passage" s'abrege.
- Tests : compost_moteur, compost_routage (etapeZM), communs, pluginval niveau 5 : verts en local.
- Fin de la chaine 5 : fiche d'essai imprimable des 5 taches de compo (`docs/FICHE-ESSAI.md`, adaptee au plugin, avec
  les reperes de l'observateur) ; `paliers/CHAINE-6.md` (AA ornements d'accords, AB ternaire et swing, AC batterie hors
  4/4, AD grooves et accents, AE messages MIDI et ducking, AF pitch bend, AG Nappe, AH Contrechant), ses taches a creer
  par Fx dans la conversation DROZ LAB ; le veilleur de la chaine 5 est a couper.
