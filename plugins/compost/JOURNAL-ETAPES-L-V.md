# Compost : journal des etapes L a V (chaines 3 et 4, 2026-12-03)

Deplace de NOTES.md le 2026-12-05 (etape AD : la Release reprend NOTES.md, limite de 125 000 caracteres).

## Etape L : cadrage du palier 3 (2026-12-03), document seul

- `paliers/PALIER-3.md` : basse, arpeges et melodie lies aux accords ; ordre choisi (basse et arpeges d'abord, puis
  melodie, qui reprend le module `lignes`) ; etapes M, N, O, P avec leurs criteres ; chaine 4 annoncee ; six questions
  pour Fx (recommandations suivies en SUPPOSE).
- Recherche sur sources ouvertes lues le 2026-12-03 par trois agents en parallele : `recherche/palier3-basse.md`,
  `recherche/palier3-arpeges.md`, `recherche/palier3-melodie.md` (un fait par ligne, adresse, niveau). Limites :
  en.wikipedia.org refuse a l'outil (miroirs lus), pages lues par un outil qui resume.
- Decisions de Fx du 2026-12-03 recopiees dans `DECISIONS.md` (section Palier 3).
- Relecture par un second agent : corrige le device Max (etendre `role` casserait les Sets 0.1.0 : nouveau reglage
  `partie` en SUPPOSE, question 6), le registre de la basse (cible transposee), les niveaux P, C, I de la base, la
  lecture temps reel (lignes dans la table de taille fixe), l'export sans doublon de basse, les criteres de P.
- Pas de changement de version ni de code. Suite : etape M (basse et arpeges dans le moteur).

## Etape M : basse et arpeges dans le moteur (2026-12-03), version 0.1.2, moteur 0.14.0

- Module `moteur/include/compost/lignes.h` (sans JUCE) : `ligneDeBasse`, `arpeger`, `ciblesBasse`, `ordreArpege`.
  Methode "cible puis chemin" (Dias et Guedes 2013). Chaque note porte sa raison (regle et decision), ecrite dans le
  rapport. Une case de basse ne depend que de sa cible, de la suivante et de ses tirages : test de decoupage.
- Basse : six jeux (`motif` par defaut = rythme de la ligne de basse du motif d'accords ; `tenue`, `pulsee`,
  `fondamentale-quinte`, `octaves`, `marchante`) ; approches `aucune`, `diatonique`, `quinte`, `chromatique`, `corpus`
  (poids de FiloBass, table 4) ; registre mi1 a sol3. La ligne posee est re-critiquee contre les voix d'accord
  (verdicts qui touchent la basse dans le rapport).
- Arpege : dix ordres definis par indices (montant, descendant, montant-descendant avec ou sans extremes repetes,
  convergent, divergent, pivot grave ou aigu, Alberti, melange seme), vitesse 1/4 a 1/32 (triolets, pointees),
  octaves 1 a 4, gate 0,05 a 2, redemarrage accord, mesure, continu ou proche ; sans la voix grave si une basse est
  posee.
- Recette : section facultative `roles` (FORMAT.md) ; `melodie` refusee jusqu'a l'etape O. Exports : une piste MIDI
  et une partie MusicXML par role (Basse canal 1, Accords canal 2, Arpege canal 3), accords sans la voix grave quand
  la basse est posee. Sans `roles`, fichiers d'avant a l'octet (seule la ligne de version des rapports monte).
  MusicXML des roles valide contre le schema 4.0 (22 fichiers, triolets, 3/4, deux accords par mesure, deux voix).
- Regles nouvelles (`savoir/regles/lignes.json`, test `lignes`) : `basse-cible` (I, signee Claude en attente),
  `basse-jeu`, `basse-approche`, `basse-chemin`, `basse-registre` (C), `basse-approche-corpus` (P),
  `basse-critique` (I), `arpege-ordre`, `arpege-alberti`, `arpege-parametres` (C), `arpege-enchainement` (I),
  `export-roles` (I). Hasard : usages 4 et 5, roles 1 (basse), 2 (arpege), 3 (melodie, reserve).
- Ligne de commande : la recette suffit. MCP : `generer_progression` prend `basse`, `approche`, `arpege`, `vitesse`,
  `motif` (essai `test_roles_basse_arpege`).
- Decide en route (SUPPOSE) : la cible reste au plus proche de la precedente, mais entre deux octaves a une quinte au
  plus, celle du cote du milieu du registre (sans cela un cycle de quintes monte au plafond : constate sur ii V I vi) ;
  le chemin ne repete ni la note d'avant ni l'approche qui suit ; l'approche choisit le cote le plus proche de la note
  d'avant (a egalite, un tirage) ; dans la partition, la duree ecrite va jusqu'a l'attaque suivante quand le silence
  est court (gate et swing non ecrits). La pedale n'est pas codee (pas dans les criteres de M).
- Rendus (synthese simple, sec, mono, 96 kb/s) : `recettes/ecoute/mp3/m-basse.mp3` et `m-arpege.mp3`, deux secondes de
  silence entre chaque recette ; recettes `recettes/ecoute/m-*.json`, fichiers dans `recettes/ecoute/reference/`.

- Relecture par un second agent (150 recettes sans `roles` comparees a main a l'octet, 224 recettes au hasard avec
  `roles` : aucune note nulle, pendue ou hors bornes, mesures MusicXML pleines). Corrige : en marchante, l'approche ne
  repete plus la cible quand l'accord dure deux temps, et le chemin ne finit plus sur la cible suivante sans approche ;
  approches hors du mode nommees avec la lettre voisine de leur cible (mib vers fa, pas re#) ; 1/32 pointee refusee ;
  tests renforces (pas de repetition sur toute la ligne, canaux lus piste par piste, redemarrages continu, mesure et
  proche verifies) ; titres de `basse-registre` et `basse-critique` alignes sur la source et sur le code (la critique
  porte sur la cible, pas sur les notes du chemin ni l'octave jouee en jeu octaves).

Ordre d'ecoute (recap du matin) :

1. `m-basse.mp3` : sol majeur pop, meme progression, motif croches pour les accords ; dans l'ordre tenue, pulsee,
   fondamentale-quinte, octaves, motif (bossa), puis marchante sur ii V I vi en fa (style jazz, approches du corpus).
   A juger : la marchante (chemin et approches), la quinte dessous en fondamentale-quinte, le registre.
2. `m-arpege.mp3` : la eolien, style electro, quatre sons, basse tenue, arpege 1/16 sur deux octaves, gate 0,6 ; dans
   l'ordre montant, descendant, montant-descendant, montant-descendant-repete, convergent, divergent, pivot-grave,
   pivot-aigu, alberti, melange. A juger : quels ordres garder en tete du menu de l'etape N.
3. Les `.mid` de `recettes/ecoute/reference/m-*.mid` dans Live : pistes Basse, Accords, Arpege separees.


## Etape N : basse et arpeges dans le plugin (2026-12-03), version 0.1.3

- Reglage `partie` (Basse, Accords, Arpege, Melodie ; 33e reglage, valeur k / 3), declare apres tous les autres ;
  `role` garde (libelle "Role (ancien, alias)") : la minuterie recopie un changement de `role` dans `partie`, et
  `partie` mise a Basse ou Accords dans `role` (`synchroniserPartie`). Etat 7 : un etat 6 prend `partie` = `role`.
  Melodie : la piste se tait et le dit au pied de la fenetre (etape P).
- Reglages des roles sur le chef (question 1, SUPPOSE a), ranges dans les emplacements : `basse_jeu` (Suivre le motif,
  Tenue, Pulsee, Fondamentale-quinte, Octaves, Marchante), `basse_approche` (Selon le jeu, Aucune, Diatonique, Par la
  quinte, Chromatique, Corpus jazz), `arpege_ordre` (les dix ordres), `arpege_vitesse` (1/4 a 1/32, pointees et
  triolets, sans 1/32 pointee), `arpege_octaves` (1 a 4), `arpege_gate` (10 a 200 %), `arpege_redemarrage`.
  "Suivre le motif" = la basse du 0.1 telle quelle (defaut : question 3, SUPPOSE a) : un Set 0.1.x sonne pareil.
- Le chef calcule les lignes sur son fil (`compost_plugin::ecrireLignes` : `compost::ligneDeBasse` et
  `compost::arpeger` sur la composition, la mesure comptee comme celle de l'hote), copiees dans la table (1 024 notes
  par ligne au plus, dates en cases ; au-dela, la ligne se tait avec un message). Le fil audio lit les notes a leur date (curseur
  tour du cycle et rang ; `placerLigne`, `prochaineNoteLigne`, `jouerNoteLigne`, `reprendreLigne`), sans calcul ni
  allocation. Canaux : basse 1, accords 2, arpege 3. Une basse posee remplace la voix grave, aussi dans "Les quatre
  voix" ; l'arpege n'est pas dans "Les quatre voix" (question 7, SUPPOSE a).
- Interface : une rangee "Roles" dans le cadre secondaire (titre "Cycle, roles et sortie"), grisee sur un pupitre ;
  menu Role a quatre valeurs ; clip "Glisser l'arpege" ; ecoute au clic sur un pupitre Arpege : les voix du haut sur
  le canal 3. Capture regardee et comparee a `docs/habillage.png` (memes couleurs, polices, menus et panneaux).
- Device Max for Live (`m4l/build.py`, regenere) : menu Role a quatre valeurs, divise par 3, envoye au parametre 33
  (`partie`). Un Set qui garde l'ancien device (parametre 2, `role`) joue pareil.
- Modele de Set "Compost quatre roles" (groupes replies, sans Max for Live), a monter avec Fx quand le M2 est allume :
  quatre groupes replies, chacun une piste MIDI avec Compost et une piste de son en "MIDI From" sur la premiere.
  Groupe "Accords" : Compost en Chef, Role Accords. Groupe "Basse" : Pupitre, Role Basse, un synthe de basse. Groupe
  "Arpege" : Pupitre, Role Arpege, un synthe pince ou un piano electrique. Groupe "Melodie" : Pupitre, Role Melodie
  (muet jusqu'a l'etape P). Le jeu de basse et l'arpege se reglent sur le chef (rangee Roles). Avec le device Max : une
  piste par role, le device puis le synthe, menus Mode et Role du device.
- Relecture par un second agent : corrige, les dates des lignes en cases (7/8 et changement de mesure justes) ; une
  ligne refusee (trop dense) se tait avec un message, les accords sont publies quand meme (avant : toute la table
  refusee) ; `role` lu sur le fil audio (automation d'un Set 0.1.x juste a l'export hors temps reel) ; note d'ecoute
  reprise seulement s'il reste une place. Laisse : "a chaque mesure" avec deux mesures par accord repart toutes les
  deux mesures (le moteur compte la case comme une mesure, ecrit dans FICHE.md) ; le menu Role du device regenere est
  a verifier dans Live (une valeur Accords enregistree en normalise 1,0 par l'ancien device deviendrait Melodie : a
  regarder au montage du modele) ; la minuterie ecrit `role` quand `partie` passe a Basse ou Accords (une automation
  enregistree peut doubler).
- Tests (`etapeN` dans `tests/routage_tests.cpp`) : voir FICHE.md, "Comment on verifie". pluginval niveau 5 : passe
  (Linux, en local). ctest : 8 sur 8.
- Rendu (synthese simple, sec, mono, 96 kb/s ; `outils/rendu/rendre_mp3.py`, MIDI de la ligne de commande, memes
  notes que le plugin en 4/4 : test) : `recettes/ecoute/mp3/n-trois-roles.mp3`, recettes `recettes/ecoute/n-*.json`,
  fichiers dans `recettes/ecoute/reference/`.

Ordre d'ecoute (recap du matin) :

1. `n-trois-roles.mp3` : la eolien, i VI III VII, 110 BPM, accords plaques (nappe), basse et arpege comme trois
   pupitres du plugin ; dans l'ordre : basse marchante et arpege montant 1/16 (les reglages du plugin, sauf le jeu) ;
   fondamentale-quinte et Alberti 1/8 ; octaves et pivot grave 1/16 sur deux octaves, redemarrage au plus proche.
   A juger : l'equilibre des trois roles, la marchante sous un arpege, quel jeu et quel ordre mettre par defaut.
2. Dans Live (M2) : le modele "Compost quatre roles" ou le device Max regenere, un Set 0.1.x rouvert (il doit sonner
   pareil).


## Etape O : melodie liee aux accords dans le moteur (2026-12-03), version 0.1.4, moteur 0.15.0

- `compost::composerMelodie` (`moteur/src/lignes.cpp`, sans JUCE) et `critiquerMelodie`. Recette : `roles.melodie`
  (`densite` blanches, noires ou croches ; `ambitus` 11 a 24, defaut 12 ; `phrase` en mesures, defaut 4 ; `registre`
  do4 a sol5 ; `ornements` 0 a 1, defaut 0,2). Exports : piste MIDI "Melodie" canal 4, partie MusicXML P4 en cle de
  sol ; rapport : chaque note avec sa regle ("mesure 1, temps 1  melodie-squelette : si4, tierce de l'accord"), la
  part des sons de l'accord, les remarques et les verdicts basse contre melodie. Sans `roles.melodie`, fichiers
  d'avant a l'octet (seule la ligne de version des rapports monte).
- Algorithme : (1) squelette, un son de l'accord par temps fort et par changement d'accord, tire phrase par phrase
  par une chaine de Markov du second ordre sous contraintes (Pachet, Roy et Barbieri 2011) : poids = attraction de
  Lerdahl x biais d'arche x notes guides ; interdits : plus d'une octave, continuer apres un saut d'une quarte ou plus,
  quintes et octaves avec la basse d'un temps fort au suivant ; notes imposees : cadences (tonique en fin de section,
  2 ou 7 sur V, cadence parfaite) et reprise aa' (tete de la phrase 2 = tete de la phrase 1). (2) Temps faibles :
  toutes les suites possibles de sons de l'accord, notes de passage et broderies (notes du mode seulement), tirees
  selon l'attraction. (3) Temps forts de changement d'accord : appoggiature ou retard, avec la chance `ornements`,
  refuses s'ils creent une faute avec la basse. Debut de phrase : poids a la racine carree (surprise placee).
- Regles nouvelles (`savoir/regles/lignes.json`, test `melodie`, `moteur/tests/melodie_tests.cpp`) :
  `melodie-squelette` (I, signee Claude en attente), `melodie-notes-guides`, `melodie-ornement`, `melodie-cadence`,
  `melodie-repetition`, `melodie-contour`, `melodie-recherche`, `melodie-critique` (C), `melodie-intervalles`,
  `melodie-phrase`, `melodie-surprise` (P), `melodie-rythme`, `melodie-registre` (I). Source lue pour la critique :
  Open Music Theory, Second-species counterpoint, 2026-12-03. Hasard : usages 6 a 9.
- MCP : `generer_progression(..., melodie="croches")` (essai `test_role_melodie`). Ligne de commande : la recette
  suffit.
- Decide en route (SUPPOSE, PALIER-3.md section 10) : note repetee 1/16 (a 1/4, la ligne pietinait sur une note) ;
  la reprise se raccourcit par la fin avant de tomber (avec une basse marchante, les quintes et octaves bloquent
  souvent la reprise entiere : o-jazz) ; pas d'echappee ni d'anticipation.
- Relecture par un second agent (fuzz de 550 recettes au hasard : modes, styles, 2/4 3/4 4/4, un ou deux accords par
  mesure, densites, ambitus, phrases, ornements, basse, texture ; MusicXML plein, MIDI relu, chaque ornement verifie
  contre ses voisines ; references sans melodie identiques a l'octet). Corrige : une note de cadence n'est plus
  reprise (phrase d'une mesure : la reprise passait devant la cadence) ; un ornement qui deplace la note du squelette
  ne cree plus de quinte ou d'octave avec une basse qui bouge ; bonus du degre 3 apres la racine ; titres des regles
  alignes sur le code. Note : dix rapports de `recettes/ecoute/reference` (k2-*, *-2) datent d'avant 0.14.0, laisses
  tels quels (non compares par les tests).

Ordre d'ecoute (recap du matin), rendus secs `recettes/ecoute/mp3/` (synthese simple, melodie en voix claire) :

1. `o-pop.mp3` : sol majeur, I V vi IV puis vi IV I V, 100 BPM, basse fondamentale-quinte, melodie en croches. A
   juger : le naturel du squelette (beaucoup de broderies), la reprise aa' (mesures 5 a 6 = 1 a 2), la fin du A sur sol
   et du B en demi-cadence sur V.
2. `o-jazz.mp3` : fa majeur, ii V I vi puis ii V iii vi ii V I I, basse marchante (corpus), motif charleston. A juger :
   la melodie contre la marchante ; aucune note guide conjointe n'est tiree ici (le poids x4 ne suffit pas toujours :
   dire s'il faut les imposer en jazz).
3. `o-fx-mineur-plus.mp3` : la fx-mineur-plus, A tire au hasard puis i iv V7 i, basse tenue, noires. A juger : la
   sensible sol# sur V7 (cadence parfaite sol#4 la4 a la fin), le retard la4 sol#4 des mesures 1 a 2.
4. Les `.mid` de `recettes/ecoute/reference/o-*.mid` dans Live : pistes Basse, Accords, Melodie separees.


## Etape P : melodie dans le plugin (2026-12-03), version 0.1.5

- La valeur Melodie de `partie` joue : canal 4, velocite 90 (SUPPOSE). Le chef compose la melodie sur son fil
  (`compost_plugin::ecrireMelodie`, appelee par `ecrireLignes`) avec `compost::composerMelodie`, la copie dans la table
  (`Table::melodie`, 1 024 notes au plus, dates en cases) avec l'orthographe de chaque note (lettre et alteration
  rangees dans le bourrage de `NoteLigne`, qui reste sur 12 octets) ; le fil audio la lit comme l'arpege
  (`ligneDe` remplace les choix basse ou arpege repetes). Grille : la mesure de l'hote arrondie a la noire ; a deux
  mesures par accord, la composition est doublee case par case pour le moteur (phrases et temps forts en vraies
  mesures). La melodie est jugee contre la basse jouee (la ligne posee, remise sur la grille, sinon la voix grave).
- Reglages (chef, ranges dans les emplacements, declares apres `partie` qui reste le 33e) : `melodie_densite`
  (Blanches, Noires, Croches ; defaut Croches), `melodie_ambitus` (11 a 19 demi-tons ; 19 = registre do4 a sol5 entier),
  `melodie_phrase` (1 a 16 mesures, defaut 4), `melodie_ornements` (0 a 100 %, defaut 20 %). Defauts = ceux du moteur
  (test). Pas de nouvelle version d'etat : absents d'un etat 7, ils prennent leur defaut.
- Interface : rangee "Melodie" sous celle des roles (densite, ambitus, phrase, ornements, un filet, notes communes et
  port), quatrieme clip "Glisser la melodie" (les quatre clips sur la derniere rangee). Une piste Melodie montre sa
  ligne sur la portee du haut (tete noire a sa date dans la case, alterations par mesure ; accords en gris sans noms ;
  case jouee en orange) : `portee::modeleMelodie` et `dessinerNoteMelodie` (glyphe noteheadBlack de Leland, boite
  mesuree avec fontTools). Hauteur minimale de la fenetre 690 (640 avant : la liste des progressions ne montrait plus
  qu'une ligne et demie). Capture regardee a 760 x 690 et 960 x 720, comparee a `docs/habillage.png` : memes couleurs
  (jetons droz::ui), polices, menus, panneaux et filets ; rien ne se recouvre.
- Device Max for Live : rien a changer (menu Role a quatre valeurs depuis 0.1.3, Melodie = 1,0 sur `partie`).
- Tests (`etapeP` dans `tests/routage_tests.cpp`, et deux tests de `etapeN` mis a jour : la piste passee en Melodie
  joue, clip de la melodie) : voir FICHE.md, "Comment on verifie". ctest 8 sur 8, tests communs de l'outil (0 echec, 0
  alerte), pluginval niveau 5 : passe (Linux, en local).
- Relecture par un second agent. Corrige : une mesure de l'hote longue (8/4, 16/8) faisait exploser la recherche des
  temps faibles du moteur (70 s pour 8 temps, jamais fini a 16 ; le fil du chef restait bloque) : la melodie se
  compose maintenant sur une grille de 2, 3 ou 4 temps (`grilleMelodie` : le plus grand qui divise la mesure, sinon 4
  etires ; pair avec deux accords par mesure, 3/4 compte 2 temps d'une noire et demie) ; avec deux accords par mesure
  et un nombre de temps impair, des notes passaient par-dessus le changement d'accord (corrige, test sur 3 a 16
  noires) ; basse triee avant la critique ; alterations de la portee remises a chaque vraie mesure ; le test de l'etat
  0.1.3 part de reglages de melodie loin du defaut. Laisse (moteur, a reprendre avec la chaine 4) : la recherche des
  temps faibles reste exponentielle dans le moteur ; a deux mesures par accord, la deuxieme mesure du meme accord
  compte comme un changement pour les ornements.
- Rendu (synthese simple, sec, mono, 96 kb/s ; `outils/rendu/rendre_mp3.py`, nouvelle option `--tours 2` : le cycle
  joue deux fois comme dans le plugin, ou la melodie d'un cycle revient telle quelle) : `recettes/ecoute/mp3/p-melodie-plugin.mp3`,
  recettes `recettes/ecoute/p-*.json`, fichiers dans `recettes/ecoute/reference/`.

Ordre d'ecoute (recap du matin) :

1. `p-melodie-plugin.mp3`, premier tiers : `p-eolien-quatre-roles`, la eolien i VI III VII, 110 BPM, les quatre
   roles comme quatre pistes du plugin (accords plaques, basse fondamentale-quinte, arpege montant 1/16, melodie en
   croches), deux tours. A juger : l'equilibre des quatre, et surtout la melodie d'un cycle de 4 accords : une seule
   phrase, qui tourne autour de do5 et si4 (beaucoup de broderies, rapport `reference/p-eolien-quatre-roles.rapport.txt`) ;
   dire si elle doit bouger davantage (ambitus plus large, poids de la note repetee, notes guides).
2. Deuxieme tiers : `p-ionien-deux-phrases`, do ionien, huit accords, basse marchante, melodie en noires : deux
   phrases, la deuxieme reprend le debut de la premiere (aa'), cadence sur do. A juger : la reprise et la cadence.
3. Dernier tiers : `p-dorien-blanches`, re dorien i IV, basse tenue, Alberti 1/8, melodie en blanches, ambitus 15,
   ornements 50 %. A juger : une melodie lente au-dessus d'un arpege, les retards et appoggiatures.
4. Dans Live (M2) : le modele "Compost quatre roles" (NOTES.md, etape N), la piste Melodie sur un synthe de lead ; la
   portee d'une piste Melodie ; un Set 0.1.x rouvert (il doit sonner pareil).

## Fin de la chaine 3 (2026-12-03)

- P fusionnee (PR 103, 0.1.5). Consigne de la chaine 4 ecrite (`paliers/CHAINE-4.md`).
- REFUS : la session planifiee de P n'a pas pu creer les taches de la chaine 4 (la creation d'une tache planifiee
  depuis une tache planifiee demande l'accord de Fx dans un message direct). Rien n'a ete contourne. A faire avec
  Fx : creer les cinq taches listees a la fin de `paliers/CHAINE-4.md`, ou les lancer a la main.


## Etape Q : cadrage du palier 4 et maquette (2026-12-03), document seul

- Chaine 4 revisee apres les retours de Fx sur la 0.1.5 : revision en tete de `paliers/CHAINE-4.md` (ancien decoupage
  barre), les 19 retours dans `DECISIONS.md`, cadrage dans `paliers/PALIER-4.md` (inventaire des 44 parametres et leur
  sort, refonte de l'interface, modes du plus sombre au plus lumineux, formes du morceau et rythmique sourcees, etapes
  R a V, 8 questions pour Fx).
- Point 10 lu dans le code : "Fixer", Entree et double-clic font la meme chose (fixer l'accord preselectionne) ;
  proposition d'un seul geste (clic = essayer, reclic = garder, clic sur l'accord garde = liberer).
- Maquette cliquable : artefact prive de Fx (canvas Design), https://claude.ai/artifact/9gKbrwidX4Lq57eeiwr61a ;
  source dans `docs/maquette/`. Les 5 taches a tester : `paliers/PALIER-4.md`, section 11.
- La branche part de `fx/compost-session-test-q9` (PR 107, decision de Fx sur la question 9 et Set de test unique),
  verte mais pas fusionnee : la fusion de la PR 107 par cette tache planifiee a ete refusee par la session (pas
  contournee). Cette PR la contient ; la PR 107 devient sans objet une fois celle-ci fusionnee.
- Prochaine etape : R (retouches 0.1.6). Fx : tester la maquette et l'annoter.
- Verdict vert le 03/12 (PR 108), mais la fusion par la tache planifiee a ete refusee par la session (pas contournee) :
  a fusionner par Fx ou depuis la conversation DROZ LAB. Le declenchement de l'etape R a aussi ete refuse : elle part a
  son heure de secours (03/12, 21 h 13) et doit partir de cette branche si la PR n'est pas fusionnee.

## Etape R : retouches de l'interface (2026-12-03), version 0.1.6

Retouches de `paliers/PALIER-4.md` qui ne dependent pas de la maquette (section 9, R). Le son ne change pas : memes
identifiants, memes valeurs, memes tables (tests d'etat et de lecture inchanges et verts) ; pas de rendu MP3.
- Taille (retour 1) : page dessinee a 1100 x 780 dans un composant `Contenu`, mise a l'echelle par une transformation
  (`setTransform`), rapport fixe (`setFixedAspectRatio`). Paliers 100/125/150/200 % (boutons au-dessus du cycle), coin
  de 80 a 200 %. `tailleDepart` : une taille gardee au bon rapport revient au pixel pres (test commun), une taille
  d'avant 0.1.6 s'ouvre a 100 %. Textes du plugin relevés (etiquettes 11 en capitales, texte 12-13, chiffrages 14).
  Reste en dessous : le pied (11) et les boutons (10) de `droz::ui` : a relever par une PR `commun:` (pas faite ici).
- Modes (retour 3) : "Modes diatoniques", chaque famille du plus sombre au plus lumineux (`ordreDesModes`), verifie par
  un test qui recalcule l'ecart au majeur depuis la base. Valeurs du reglage inchangees.
- Chef / pupitre (retour 2) : `griser()` retire. Un pupitre ne montre que sa voix sur la portee et les reglages de son
  role (`PluginEditor::placer`), rien de grise. Synchro par `PluginProcessor::synchroniserRoles` (minuterie, 20 Hz) et
  des atomiques de `Partage` (et non par `Diffusion`, prevue au cadrage : plus simple, meme processus) : le meneur
  publie les 13 reglages des roles et applique les demandes des pupitres comme un geste ; un pupitre garde un miroir,
  envoie ce qu'on y change et attend que le chef l'ait applique avant de se resynchroniser. Teste dans les deux sens.
- Conduite des voix (retour 13) : le reglage `texture` s'appelle "Conduite des voix", options Classique / En bloc, en
  curseur a crans. Temoin (retour 14) : "Ecoute", deplace dans la bande du haut (SUPPOSE question 4 : nom "Ecoute" ;
  l'icone haut-parleur de la maquette n'est pas faite, le mot suffit pour l'instant).
- Un seul geste (retour 10) : selecteur et liste des progressions, clic = entendre et essayer, reclic = garder, clic sur
  l'accord garde = liberer (selecteur). Boutons "Fixer" et "Choisir" retires ; Entree reste.
- Notes MIDI entrantes (retour 11, volet 2) : relevees sur le fil audio (`releverEntrees`, deux `std::atomic<uint64_t>`,
  aucune allocation), dessinees en gris au bout de la case jouee (`portee::dessinerNoteEntrante`).
- Nouvelle -> de (retour 5) : `juce::ShapeButton` aux couleurs droz::ui, face de cinq.
- Curseurs a crans (retour 7) : classe `Crans` (curseur droz::ui + options ecrites dessous, clic sur une option).
  Mode, role, sons, duree, conduite, sortie, chiffrage, notes communes, octaves, redemarrage, densite de la melodie.
  Proposition : verser `Crans` et le de a `droz::ui` (PR `commun:`, relue par un autre membre).
- Verifie : ctest (8/8), pluginval niveau 5 en local, captures `compost-interface.png` (chef, 100 %),
  `compost-pupitre.png` (pupitre Basse, deux notes MIDI entrantes), `compost-interface-150.png`, comparees a
  `docs/habillage.png` (memes couleurs, polices, cadres).
- A regarder dans Live (Set de test) : rien a changer dans le Set ; ouvrir un pupitre Basse et un chef, changer le jeu
  de basse sur le pupitre (le chef suit), jouer quelques notes au clavier sur une piste Compost (elles s'affichent),
  essayer 125 % et 150 %.
- Prochaine etape : S (voix elastiques et critique "melodie contre accords" dans le moteur).
- Relecture par un second agent avant fusion, corrections faites : un rappel d'emplacement ou un etat relu sur un
  pupitre ne part plus au chef (le pupitre se recale) ; `releverEntrees` lit les octets MIDI sans construire de
  `MidiMessage` (un sysex aurait alloue sur le fil audio) ; notes entrantes effacees a `prepareToPlay` ; info-bulle
  aussi sur les options des crans. Laisse en l'etat (mineur, note ici) : une demande d'un pupitre perdue si le meneur
  change avant de l'appliquer ; le chef ouvre son propre geste s'il applique une demande pendant qu'on tire le meme
  reglage sur lui ; les info-bulles restent a 100 % quand la page est a 200 %.

## Etape S : voix elastiques et critique "melodie contre accords" dans le moteur (2026-12-03), version 0.1.7

`paliers/PALIER-4.md` 8.1, 8.2 et 8.4, moteur seul (0.16.0) : le plugin compose comme en 0.1.6. Aucune reponse
nouvelle de Fx dans la boucle (lue le 03/12 vers 18 h).
- Voix elastiques (recette `voix.elastiques: true`, nombre de voix auto ; regles `voix-elastiques`, `voix-basse-libre`) :
  trois voix d'accord, une de plus tant qu'un accord n'y tient pas. Melodie posee : plafond = bas de sa fenetre
  d'ambitus (mib4 par defaut), jamais sous do4 ni au-dessus de l'aigu du profil. Basse posee : voix d'accord au-dessus
  de do3 (Kovarsky 2021, Yamaha : avec un bassiste, la main gauche tient dans l'octave sous le do central). Une basse qui
  ne suit pas le motif joue a part (basse libre) : la realisation ne garde que des voix d'accord, `voix-basse` eteinte,
  la fondamentale d'un accord de quatre sons en etat fondamental peut manquer (Open Music Theory 2e, Jazz Voicings :
  "you may deliberately omit the root"), la cible de la basse prend la basse de l'accord, la ligne est critiquee sous
  les voix d'accord, l'arpege et l'export prennent toutes les voix, le motif d'accords lit une basse muette en tete.
  Nombre de voix, tessitures ou profil imposes : rien ne change, une remarque le dit ; aucune disposition possible :
  la conduite d'avant, une remarque le dit.
- Critique "melodie contre accords" (`critiquerMelodieAccords`, dans `Composition::avis`) : notes de temps fort ou d'au
  moins un temps, contre les voix d'accord de la case. `critique-croisement` (melodie sous la voix haute),
  `critique-doublure` (voix haute a l'unisson, ou a l'octave d'une note a la suivante : Kovarsky "Don't play the
  melody!"), `critique-seconde` (melodie un demi-ton ou une neuvieme mineure au-dessus d'une voix : "avoid note",
  Wikipedia d'apres Terefenko, Nettles, Haerle), `critique-densite` (plus de 5 notes attaquees ensemble dans moins de
  18 demi-tons, seuils sans source). Avertissements seulement. `proposer` : baisser les accords d'une octave (pas
  sous do3 avec une basse), voix elastiques (la piece est refaite), laisser ; chacune avec le nombre d'avis avant et
  apres. Sur les recettes d'ecoute : o-pop 55 avis -> 4 en voix elastiques, o-jazz 53 -> 5, o-fx-mineur-plus 55 -> 2.
- Sorties combinables (`export.sorties`, avec des roles ; regle `export-sorties`, `tableSorties`) : roles (la table
  d'avant, a l'octet), un-canal (une piste, canal 1, deux notes de meme hauteur jamais superposees), voix-separees (une
  piste et un canal par voix, chaque piste monophonique, le canal 10 saute ; plus de 15 canaux : refus qui nomme le
  champ). Le parametre `sortie` du plugin passe a `sorties` a l'etape V (PALIER-4.md 8.4).
- Ligne de commande : le rapport donne les avis, les propositions et la table des sorties. Serveur MCP :
  `generer_progression` prend `elastiques` et `sorties`.
- Verifie : MIDI et MusicXML de toutes les recettes de reference et d'ecoute identiques a l'octet ; rapports : la ligne
  de version, et la section "Melodie contre accords" ajoutee pour o-pop, o-jazz, o-fx-mineur-plus, p-eolien,
  p-ionien. Tests du moteur (nouveau `elastiques_tests.cpp`), proprietes, MCP : verts.
- Relecture par un second agent, corrections faites : la voix d'accord la plus grave etait jouee comme la basse du
  motif en basse libre (basse muette en tete pour `rythmer`) ; la dette 8.5 (ornements a deux mesures par accord),
  tentee, changeait la melodie de 6 variantes sur 270 sans nouveau reglage : retiree, a refaire derriere un reglage ;
  voix separees : legato coupe (pistes monophoniques), refus au-dela de 15 canaux ; plafond borne par l'aigu du profil,
  remarque quand la basse peut monter au-dessus des accords ; rapport des sorties juste avec `pistes: voix` ; retour a
  la conduite d'avant si les voix elastiques n'ont aucune disposition.

Ordre d'ecoute (recap du matin), rendus secs `recettes/ecoute/mp3/` (synthese simple) :
1. `s-pop-avant-apres.mp3` : o-pop tel quel (4 voix jusqu'a re5, la melodie se perd dedans), puis en voix elastiques
   (3 voix entre do3 et mib4, la melodie au-dessus, basse fondamentale-quinte a part). Ecouter si la melodie ressort.
2. `s-jazz-avant-apres.mp3` : o-jazz tel quel, puis en voix elastiques (basse marchante a part, trois voix d'accord
   entre do3 et mib4 au rythme charleston, la melodie au-dessus).
Set de test dans Live : rien a changer (le plugin ne change pas de son). Les recettes `s-*.json` s'ouvrent avec la
ligne de commande ou le serveur MCP.
- Prochaine etape : T (rythmique dans le moteur).

## Etape T : la batterie dans le moteur (2026-12-03), version 0.1.8, moteur 0.17.0

`paliers/PALIER-4.md` 7, moteur seul : le plugin compose comme en 0.1.7. Aucune reponse nouvelle de Fx dans la boucle
(lue le 03/12 vers 20 h 30).
- Patrons (`savoir/batterie/patrons.json`, section `batterie` du manifeste, `compost/batterie.h`) : 20 patrons dans 12
  styles, chacun avec sa notice (source lue le 03/12 par deux agents, adresse, niveau, test `batterie`) : house (2),
  techno (2), rock (2), funk, boom bap (2), trap (2), drum and bass (2), reggae (one drop, steppers x2), dembow, bossa,
  shuffle et jazz en douze pas (triolets). Sources : Native Instruments "Drum patterns", MusicRadar (four-to-the-floor,
  jungle et DnB, bossa), Attack Magazine (techno roulante), Wikipedia (boom bap, one drop), Tidal (trap), Soundbrenner
  et Modern Drummer (steppers), NI et zZounds (reggaeton), Cursa (shuffle), Marshall University et Vic Firth (jazz),
  Toussaint (clave de bossa). Toutes les grilles des pages sont des images : elles sont converties du texte (temps n =
  pas 4n-3) ; la conversion est dite dans chaque titre ou notice. Non trouve : afrobeat (aucune grille ouverte en
  texte), spang-a-lang exact (aucune source lue ne l'ecrit : ride en noires).
- Regles (`savoir/regles/batterie.json`) : `batterie-gm` (carte GM lue dans le manuel Finale, zoeblade refuse),
  `batterie-lecture`, `batterie-charley` (I : ouvert prioritaire), `batterie-densite` (I), `batterie-basse-suit`,
  `batterie-basse-evite` (MusicRadar beat programming, Ableton sidechain), `batterie-basse-defaut` (I),
  `batterie-remplissage` (NI Drum fills : demi-mesure facon Motown, mesure de caisse claire en house), `batterie-export`.
- Recette `roles.batterie` : `style` et `densite` (1 = le plus simple) ou `patron`, `basse_kick` (suit, evite, libre),
  `remplissage` (aucun, 4, 8, section). 4/4 seulement, refus qui nomme le champ sinon. Rien de tire au hasard.
- Basse et kick : la basse posee garde ses cibles et prend le rythme du kick. Suit : une note par kick (fantomes
  exclus), plus une au changement d'accord sans kick. Evite : une note au milieu entre deux kicks, coupee au kick
  suivant (l'effet d'un sidechain, en MIDI). Defaut : celui du patron ; un jeu de basse ecrit garde la main.
- Export : piste "Batterie" au canal 10 dans tous les modes de sortie (roles, un canal, voix separees) ; rien dans la
  partition MusicXML (portee de percussion a l'etape V). Rapport : patron, source, grille, relation basse et kick.
- Ligne de commande : la recette suffit. MCP : `generer_progression` prend `batterie`, `densite`, `basse_kick`,
  `remplissage` (essai `test_batterie`). Rendu : `outils/rendu/rendre_mp3.py` synthetise le canal 10 (kick, caisse
  claire, clap, cercle, charleys, ride, crash, toms ; bruit seme).
- Verifie : MIDI et MusicXML de toutes les recettes de reference et d'ecoute identiques a l'octet (rapports : la ligne
  de version) ; tests du moteur (nouveau `batterie_tests.cpp`), proprietes, MCP verts ; grilles relues dans les MIDI
  rendus (house, one drop, jazz, trap conformes aux sources) ; dans le MP3, kicks de la house a 0,488 s d'intervalle
  (123 BPM attendu).
- Relecture par un second agent, corrections faites : en Evite, une case sans place entre deux kicks faisait attaquer
  la basse avec le kick (trap, deux accords par mesure) ; deux remplissages colles quand une section n'est pas un
  multiple de 4 ou 8 (jamais deux de suite maintenant) ; le remplissage d'une demi-mesure coupait le groove des le pas
  9 alors qu'il commence au pas 11 (debut 11 : le kick du temps 3 reste) ; charley du DnB de NI en notes douces (g) sur
  les pas 8 et 10 ; titres trap simple et funk alignes sur leurs grilles ; sans kick entendu (jazz : kicks fantomes),
  la basse garde son jeu et le rapport le dit ; pas de grille de 1/3 pour les patrons a douze pas.
- Pas fait : les accords ne lisent pas les accents de la batterie (question 9 de PALIER-4.md) ; afrobeat ; ducking ;
  crash au retour du debut quand la piece boucle apres un remplissage.
- Refus de la session : la tache planifiee T (trig_01YU4ZjqkBNmvNDjVyfCprbr) n'a pas pu etre desactivee au debut (le
  verrou a ete pose par la branche) ; a desactiver a la main si elle reste active.

Ordre d'ecoute (recap du matin), rendus secs `recettes/ecoute/mp3/` (synthese simple, mono) :
1. `t-batterie.mp3` : 8 mesures par style avec accords et basse calee, remplissage toutes les 4 mesures, dans l'ordre
   house (123), techno roulante (131), rock (80), funk (100), boom bap (87), trap (130), drum and bass (174), one drop
   (75), dembow (95), bossa (120), shuffle (100), jazz (130). Tempos des cinq derniers sans source. A juger : chaque
   groove, les remplissages, la techno roulante (deduite d'un texte).
2. `t-basse-kick.mp3` : house puis rock, basse pulsee, chacun en Libre, Suit, Evite. A juger : si Evite (house) et
   Suit (rock) collent mieux que Libre.
3. Les `.mid` de `recettes/ecoute/reference/t-*.mid` dans Live : piste Batterie au canal 10, un kit GM (Drum Rack).
Set de test dans Live : rien a changer (le plugin ne change pas de son).
- Prochaine etape : U (navigateur unifie et formes dans le moteur).

## Etape U : navigateur de progressions unifie et formes du morceau dans le moteur (2026-12-03), version 0.1.9, moteur 0.18.0

`paliers/PALIER-4.md` 4.4 et 6, moteur seul : le plugin compose comme en 0.1.8 (il embarque seulement les nouveaux
fichiers de `savoir/`). Aucune reponse nouvelle de Fx dans la boucle (lue le 03/12 vers 22 h 30).
- Navigateur (`compost/navigateur.h`, regles `navigateur-*` dans `savoir/regles/navigateur-formes.json`) : rien de
  neuf dans le calcul, le catalogue (catalogue-k-meilleures), le rang (catalogue-rang), les scores (style-score) et les
  familles reunis par ligne. Identifiant stable `p1:` + accords en ecriture de reference separes par un espace
  (`p1:I V vi IV`, `p1:i bVI bIII bVII` en eolien) : relu en accords, independant du rang, des poids, de la tonique ;
  les alias du systeme (`viio`) sont reecrits (`vii°`) avant la recherche. Segment de chaque ligne (debut, fin) avec la
  meme somme que `choisirAuRang` ; `retrouver` rend le rang et le milieu du segment (le rang sans tirage y rend la meme
  progression) ; `tirerPres` = 🎲 (rang avec tirage). Etiquettes : styles de score >= 1, trois au plus. Etiquettes de
  filtre : 100 % chacune, aucune = les 12 styles a parts egales (`stylesDesEtiquettes`). Un etat 0.1.5 garde ses cases
  x0 a x7 en chiffrage du mode : `identifiantDesCases` les convertit, la progression se retrouve sous d'autres poids.
- Verifie : la liste de la 0.1.5 (moteur 0.15.0, commit 2325a9f, compile a part) et celle du navigateur 0.18.0 sont
  identiques (rang et part, 500 lignes) sur cinq reglages : ionien pop rock, jazz + un peu de latin en quatre sons,
  eolien 8 cases quatre sons, fx-mineur-plus electro + metal avec emprunts, dorien reggae + punk ; les quatre premieres
  lignes de pop rock sont figees dans le test `navigateur`.
- Formes (`savoir/formes/formes.json`, section `formes` du manifeste, `compost/formes.h`, regles `forme-*`) : 11
  formes, numero stable (0 = boucle, defaut) distinct du rang. Ordre : boucle, couplet-refrain, couplet-refrain avec
  pont, pre-refrain, AABA, strophique, blues, AABA composee, electro, theme-solos, rondo. Sources relues le 03/12 par un
  agent (Summach MTO 17.3 : 202 AABA et 93 strophiques sur 700 ; HNN/NYT 42 puis 84 % ; de Clercq 2017 tableau 2 ;
  HSD 2024 pont 44 %, HSD 2025 post-refrain lieu du crochet 63 % ; Covach ; EDM-98 ; OpenLearn) et Open Music Theory
  "Rondo" (ABACA). Corrections de PALIER-4.md 6 : adresse OpenLearn, [F5] (crochet, pas presence), [F9] ne nomme pas le
  rondo, [F15] ajoutee. Emplacements : une partie distincte = un emplacement (8 au plus), la boucle garde Partie 1 a 8.
  Filtre : formes des etiquettes allumees en tete, boucle premiere.
- Ligne de commande : `compost navigateur <recette> [--k] [--section] [--rang x] [--id "..."] [--etiquettes a,b|tous]`
  et `compost formes [<profil>...]`. Un argument inconnu rend maintenant le code 2 tout de suite. MCP :
  `navigateur_progressions` et `formes_du_morceau` (regles `mcp-navigateur`, `mcp-formes`), identifiant passe en ASCII
  (alias) pour Windows.
- Relecture par un second agent, corrections faites : alias non retrouves (`viio`), formes 1 et 2 dans un ordre
  contraire a leurs chiffres (le pont manque plus souvent qu'il n'est la : sans pont d'abord), notice du pre-refrain
  sans le 6 % de de Clercq, styles electro (pre-refrain) et metal (AABA composee) sans source retires, forme sans
  styles releguee par un filtre, `--id` qui avalait l'option suivante, etiquettes en double qui pesaient double,
  numero de forme invalide qui ajoutait des erreurs parasites et boucle possible hors du numero 0 ; tests figes sur la
  0.1.5, alias, emprunts appliques, un seul accord.
- Pas fait : parametre `forme` et emplacements renommes dans le plugin (etape V puis chaine 5) ; lecture enchainee de
  la forme (question 5) ; style rattache a chaque forme sans chiffre par style (SUPPOSE).
- Refus de la session : la tache planifiee U (trig_01Y5pPrE343G4Bi7j1vJNZeg) n'a pas pu etre desactivee au debut (le
  verrou a ete pose par la branche) ; a desactiver a la main si elle reste active.

Ordre d'ecoute (recap du matin) : rien de neuf a ecouter, le son ne change pas. A lire si Fx veut : `compost formes`
(ou l'outil MCP `formes_du_morceau`) et `compost navigateur` sur une recette, pour juger l'ordre des formes et les
etiquettes de style. Set de test dans Live : rien a changer.
- Prochaine etape : V (premiere tranche de la refonte si la maquette est annotee, sinon role Batterie), puis CHAINE-5.md.

## Etape V : role Batterie dans le plugin (2026-12-03), version 0.1.10

`paliers/PALIER-4.md` 7.2 et 9. Fx a valide la direction de la maquette ("on peut partir la dessus", DECISIONS.md) sans
annotation detaillee ; boucle lue le 03/12 vers 23 h : rien de nouveau ; aucun commentaire sur l'artefact de la
maquette. Premiere tranche retenue : le role Batterie, finie, plutot que la refonte de la mise en page a moitie (elle
touche les 2 200 lignes de l'editeur) ; la refonte devient la premiere etape de la chaine 5.
- Moteur inchange (0.18.0). Le chef calcule la batterie a chaque composition (`composerBatterie` dans `src/Chef.cpp` :
  composition en 4/4, cases doublees a deux mesures par accord comme pour la melodie) et la range dans la table
  (`Table::batterie`, 1 024 frappes au plus, dates en cases ; `alerteBatterie` hors 4/4). Basse et kick : Suit ou Evite
  recalent la basse posee avant la melodie (la melodie est jugee contre la basse jouee). Libre par defaut : la table
  d'un Set 0.1.x est la meme a l'octet (test).
- Reglages (declares apres tous les autres, `partie` reste le 33e) : `batterie_patron` (20 patrons, ordre fige
  `patronsDuPlugin`, menu par style `ordreDesPatrons`), `batterie_basse_kick` (Libre, Suit, Evite),
  `batterie_remplissage` (Aucun, 4, 8, Fin du cycle), `batterie` (la piste joue la batterie). Les trois premiers suivent
  la synchro des roles (pupitre <-> chef, `idsRoles` passe a 16). Pas dans les emplacements (SUPPOSE).
- Pourquoi `batterie` et pas une cinquieme valeur de `partie` : le device Max regle `partie` en k / 3 ; passer a 5
  valeurs aurait fait d'un pupitre Arpege (2/3) un pupitre Melodie dans le Set de test. Un geste sur `partie` ou `role`
  eteint `batterie` (dernier geste gagnant). La chaine 5 pourra remplacer les deux par un reglage "piste" a 16 valeurs
  (place pour Nappe, Contrechant) avec un nouveau device.
- Lecture : canal 10, force du patron telle quelle ; la piste Batterie joue seule meme en "Les quatre voix" ; le petit
  son interne ne la joue pas (accorde, il jouerait des hauteurs). Clip "Glisser la batterie" (canal 10).
- Interface : curseur Role a 5 crans (non attache, `PluginProcessor::choisirRole`), portee de percussion du pupitre
  Batterie (`Cycle::dessinerBatterie`), rangee Batterie du chef, cinq boutons de clip. Capture a 100 % et 200 % comparee
  a `docs/habillage.png` : couleurs, polices et controles de droz::ui, rien en dur.
- Verifie : routage (nouvelle `etapeV` : patrons, table, Libre a l'octet, Suit sur les kicks, 3/4, deux mesures par
  accord, reglage batterie et partie, pupitre Batterie a l'echantillon en blocs de 32 et 512, aucune allocation,
  changement de patron en lecture puis arret, clip, interface), ctest, pluginval niveau 5.
- Relecture par un second agent, corrections faites : "batterie" s'eteignait seulement par la minuterie quand
  `partie` bouge (l'export hors temps reel pouvait differer de l'ecoute) : suivi sur le fil audio, comme "role" (etat
  relu : "batterie" fait foi) ; glisser le curseur Role faisait passer `partie` par les roles intermediaires (applique au
  relache) ; info-bulles (Basse et kick sans effet avec "Suivre le motif" ou hors 4/4, defaut Rock simple) ; tests
  ajoutes (bascule sur le fil audio, etat d'avant 0.1.10). Laisse : le device Max ne sort pas de la Batterie en
  rechoisissant le role d'avant (question 12 de PALIER-4.md) ; remplissages sur un cycle qui n'est pas multiple de 4 ou
  8 (FICHE.md) ; reglages de la batterie hors des emplacements (SUPPOSE).
- Pas fait : portees empilees, + / x, panneau lateral (chaine 5) ; les accords ne lisent pas les accents (question 9) ;
  le device Max n'a pas de choix Batterie (ouvrir la fenetre de Compost) ; la batterie hors 4/4.
- Refus de la session : la tache planifiee V (trig_01Xpq2EgPWKgh7dori25KCzk) n'a pas pu etre desactivee au debut (le
  verrou a ete pose par la branche) ; a desactiver a la main si elle reste active.

Ordre d'ecoute (recap du matin), `recettes/ecoute/mp3/v-plugin-batterie.mp3` (sortie reelle du plugin : un chef aux
accords, un pupitre Basse pulsee, un pupitre Batterie, 8 mesures a 140 BPM chacun, synthese simple) :
1. Rock simple, Basse et kick Libre (la basse a chaque temps).
2. Rock simple, Suit, remplissage toutes les 4 mesures (la basse sur les kicks 1 et 3).
3. House, Evite, remplissage toutes les 4 mesures (la basse sur les contretemps entre les kicks).
Set de test dans Live : ajouter une piste MIDI avec Compost (Pupitre, Role Batterie dans la fenetre de Compost, le device
Max n'a pas ce choix) suivie d'un Drum Rack ; sur le chef, choisir un patron.
- Prochaine etape : chaine 5 (`paliers/CHAINE-5.md`), a lancer depuis la conversation DROZ LAB.
