# Fiche : Compost

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

Cette fiche decrit Compost en chantier vers la 0.1 (`paliers/PALIER-2.md`, qui fait foi pour la cible, avec
`DECISIONS.md`). Etat a l'etape 5 du palier 2 : le chef compose avec le moteur et joue son role ; les pupitres du meme
processus jouent le leur dans la table du chef, accords tenus, cales sur la mesure de l'hote. Le cycle se tire en clip
MIDI par role ; 8 emplacements de presets ; cases du cycle imposees ou libres. Interface a la charte Droz : bande des
reglages, cycle au centre, cadre secondaire, et un selecteur d'accords qui s'ouvre au clic sur une case. Reste l'ecoute
dans Live (etape 6), puis la version 0.1.0. Version 0.0.3 (2026-12-02) : premieres retouches apres l'ecoute du 0.1 par
Fx (`DECISIONS.md`, "Retours d'ecoute du 0.1") : ordre du menu des gammes, chiffrage classique ou moderne, notes
communes tenues ou rejouees, case liberee en recliquant, texture expliquee, tonique a egalite de quintes en dieses.
Version 0.0.4 (2026-12-02, etape B des retours) : les voix du cycle sur un grand systeme (cles de sol et de fa, armature,
alterations, nom de chaque note), le selecteur d'accords dans la fenetre a la place du cadre secondaire, fenetre plus
grande. Version 0.0.5 (2026-12-02, retours de Fx sur le 0.0.4) : un clic sur une case ou sur un accord du selecteur le
fait entendre, l'octave est ecrite sur la portee, le reglage Chiffrage passe au-dessus du cycle, plus de clignotement
a l'ouverture du selecteur. Version 0.0.6 (2026-12-02, retours de Fx sur le 0.0.5) : clic sur une note pour l'entendre
seule, le selecteur attend "Fixer" au lieu de fixer et fermer au premier clic. Version 0.0.7 (2026-12-02, etape D, strumming) : le reglage Rythme est remplace par la
duree d'un accord (2 mesures, 1 mesure, 1/2 mesure) et un Motif de jeu d'accords (26 motifs sources : plaque,
blanches, noires, croches, doubles, valse, skank, gallop, ghost, funk, claves, tresillo, pompe, bossa, stride,
shuffle, arpeges, Alberti...), joues en lecture et dans les clips. Version 0.0.8 (2026-12-02, etape E) : 13 motifs de plus (39 :
folk, boom-chicka, train beat, stab house, dembow, cumbia, tumbao, montuno, rumba flamenca, cloche 12/8, ternaire
lent, valse jazz, polka), et le menu Motif range par groupes d'usage, du plus simple au plus dense dans chacun. Version 0.0.9
(2026-12-02, etape F) : rien ne change dans le plugin a l'ecoute ; le moteur embarque sait lister les progressions de
la plus commune a la plus rare (catalogue, 500 par defaut, avec la part de chacune et un tirage hors de la liste),
pour l'interface de l'etape G. Disponible des maintenant dans la ligne de commande (`compost catalogue`) et l'outil MCP
`catalogue_progressions`. Version 0.0.11 (2026-12-02, etape H, styles) : le menu Style a familles fermees est
remplace par des poids de style (Pop rock, Jazz, Blues, Latin et bresil, Folk et country, Soul et funk, Classique),
mesures dans ChoCo pour les six nouveaux ; un style principal et "un peu de" un autre se melangent ; chaque ligne de la
liste dit le style ou elle est la plus courante (score), et un filtre par style montre seulement celles-la. Version
0.0.12 (2026-12-02, etape I, familles de fonctions) : chaque ligne de la liste porte ses familles (cadence parfaite,
plagale, rompue, demi-cadence, andalouse, axe I V vi IV, annees 50, anatole, ii V I, double plagale, eolienne, navette,
marche, cycle des quintes, dominante secondaire, emprunt, sans dominante), et un second filtre ouvre la liste par une
famille. Rien ne change a l'ecoute. Version 0.1.0 (2026-12-03, etape K, palier 2 clos) : 18 familles, la cadence phrygienne (iv
vers V en mineur, la suite finit sur V) en plus, et l'andalouse reconnue aussi depuis le majeur relatif (vi V IV III). Version 0.1.1 (2026-12-03, etape K2) : cinq styles de plus dans les menus Style,
Un peu de et le filtre de la liste (Electro, Hip-hop, Reggae, Metal, Punk), mesures dans Chordonomicon (grilles
d'amateurs, genre de l'artiste, tonalite estimee ; licence non commerciale, seulement tant que Compost est gratuit).
Version 0.1.2 (2026-12-03, etape M du palier 3) : rien ne change a l'ecoute dans le plugin ; le moteur embarque sait
poser une ligne de basse (six jeux, de la tenue a la marchante, approches diatonique, quinte, chromatique ou poids du
corpus FiloBass) et un arpege (dix ordres, vitesse, octaves, gate, redemarrage) sur les accords, chaque note avec sa
regle. Disponible dans la ligne de commande (section `roles` de la recette) et l'outil MCP `generer_progression` ; le
plugin s'en servira a l'etape N (`paliers/PALIER-3.md`). Version 0.1.3 (2026-12-03, etape N du palier 3) : basse et
arpege dans le plugin. Le role d'une piste se choisit parmi Basse, Accords, Arpege et Melodie (reglage `partie` ; la
Melodie se tait jusqu'a l'etape P) ; une rangee "Roles" du cadre secondaire regle, sur le chef, le jeu de basse (de
"Suivre le motif", la basse du 0.1, a "Marchante") et son approche, l'ordre, la vitesse, les octaves, le gate et le
redemarrage de l'arpege ; les lignes sont calculees par le moteur sur le fil du chef et jouees par les pupitres (canal
1 pour la basse, 3 pour l'arpege) ; un troisieme clip, "Glisser l'arpege" ; le device Max for Live a quatre roles. Version 0.1.4
(2026-12-03, etape O du palier 3) : rien ne change a l'ecoute dans le plugin ; le moteur embarque sait poser une
melodie liee aux accords (squelette de sons de l'accord sur les temps forts tire sous contraintes, notes de passage et
broderies sur les temps faibles, appoggiatures et retards, phrases de 4 mesures par paires aa', cadences, arche),
chaque note avec sa regle, et compte les quintes et octaves entre basse et melodie. Disponible dans la ligne de
commande (`roles.melodie` de la recette) et l'outil MCP `generer_progression` (`melodie`) ; le plugin s'en servira a
l'etape P. Version 0.1.5 (2026-12-03, etape P du palier 3) : la melodie dans le plugin. Le role Melodie joue (canal 4)
la melodie que le chef compose avec le moteur sur la grille de la mesure de l'hote, jugee contre la basse jouee ; une
rangee "Melodie" du cadre secondaire regle, sur le chef, la densite, l'ambitus, la phrase et les ornements ; une piste
Melodie montre sa ligne sur la portee (les accords en gris) ; un quatrieme clip, "Glisser la melodie". Fenetre de 690
pixels de haut au moins (640 avant). Version 0.1.6 (2026-12-03, etape R du palier 4) : retouches de l'interface (retours de Fx sur
la 0.1.5) : taille par paliers 100 a 200 % et coin, textes plus grands, "Modes diatoniques" du plus sombre au plus
lumineux, pupitre qui n'affiche que sa voix et edite les reglages de son role (synchro avec le chef), "Conduite des
voix" et "Ecoute" (ex-Texture, ex-Temoin), un seul geste pour garder un accord, notes MIDI entrantes sur la portee, le
de a la place de "Nouvelle", curseurs a crans. Le son ne change pas. Version 0.1.11 (2026-12-04, etape W de la
chaine 5, retours de Fx sur la 0.1.10) : bandeau superieur des reglages essentiels (Chef / Pupitre, Sortie, Chiffrage,
Port MIDI, Redemarrage, Ecoute au casque, Taille de 50 a 200 %), partition d'orchestre (une portee par role, qui
montre ce que le role joue vraiment ; on choisit le role en cliquant sa portee, plus de curseur Role), muet par role,
portees qu'on retire et qu'on remet, batterie audible dans l'Ecoute, nouveau reglage Redemarrage (Instantane par
defaut sur une instance neuve ; un Set 0.1.x garde Mesure et sonne pareil), device Max avec le choix Batterie.
Version 0.1.12 (2026-12-04, etape WB de la chaine 5) : bandeau du bas reserve aux motifs (pour chaque role, au meme
niveau, un curseur qui passe d'un motif au suivant et un menu par categories), selecteur d'accords en bandeau sous la
partition, toujours la (on glisse un accord sur une case ; les suggestions se rafraichissent sans clignoter), plus de
double fenetre, "Conduite des voix" expliquee par une phrase, nouveaux reglages d'une instance neuve (arpege 1/4 et
gate 10 %, basse aux notes communes rejouees, melodie sans ornement et ambitus au plus bas ; un Set 0.1.x garde ses
reglages et sonne pareil).
Version 0.1.13 (2026-12-04, etape X de la chaine 5) : forme du morceau a la place des 8 emplacements (menu des formes,
bande des parties, Enchainer : les parties s'enchainent seules en lecture, chacune un tour de son cycle), tonalite et
mode sur leur ligne, banque de progressions a droite (12 etiquettes de style qui sont les poids, recherche rapide d'un
chiffrage, filtre par famille, Commune -> Rare et le de) ; la page passe a 1100 x 880. Un Set 0.1.x s'ouvre en forme
Boucle, ses emplacements, sa progression et son son inchanges.
Version 0.1.14 (2026-12-04, etape XM de la chaine 5) : bandeau des 8 macros sous le bandeau superieur (`macro_1` a
`macro_8`, automatisables et mappables dans Live), chacune pilote jusqu'a 6 reglages avec leur plage ; pages Jeu,
Rythme, Melodie, Libre ; "Assigner" puis toucher un controle ; un de seme qui tire les macros, annulable. Un Set 0.1.x
s'ouvre avec les pages par defaut et sonne pareil.
Version 0.1.18 (2026-12-04, etape ZM de la chaine 5, retour 15 de Fx) : la melodie. Densite jusqu'a la ronde (Rondes,
defaut des instances neuves, en tete du reglage), forme de la phrase (Egale, ab, aaba, abac, Periode, Sentence,
Melangee : les durees alternent dans la phrase), curseurs notes de passage et silences, notes repetees Liees (defaut) ou
Rejouees, glide (notes qui se chevauchent pour le portamento d'un synthe mono), etendue montree en notes ("Mi3 a Re#4" ; en intervalle depuis 0.1.21).
Version 0.1.19 (2026-12-05, etape AA de la chaine 6, audit du 05/12) : un clic affiche une portee, un double-clic sur
son nom la fait jouer ; un pupitre ne montre que sa portee ; Ecoute toujours a 0 % (question 8 b) ; sortie "Tous les roles" ; Duree, Duree de
cet accord et Phrase en crans ; macros en 12 points ; noms de l'hote alignes sur l'interface ; macros appliquees aussi
en export (rendu hors temps reel) ; interface plus legere (table en cache).
Version 0.1.20 (2026-12-05, etape AB2 de la chaine 6, premiere tranche de l'epuration, PALIER-5.md) : le role joue se
choisit dans l'en-tete ("joue", a droite du titre), un clic sur une portee l'affiche seulement, chef comme pupitre ; un
pupitre montre sa portee ouverte et les autres repliees en une ligne ; reglages avances de chaque role derriere "Plus" ;
libelles en minuscules 12, titres en capitales 12, reglages du role alignes sur la grille des colonnes.
Version 0.1.21 (2026-12-05, etape AC de la chaine 6, moteur 0.21.0) : la melodie chante au-dessus des accords. Sa
fenetre commence sur la tonique ou la dominante, juste au-dessus de la voix haute realisee des accords (registre do4 a
do6, avant do4 a sol5) ; chaque temps fort et chaque note d'au moins un temps reste au-dessus de cette voix, sans
octaves suivies ; un seul sommet par phrase, aux deux tiers des mesures qui chantent ; velocites qui suivent la phrase
(crescendo vers le sommet, plus fort dans l'aigu et sur les temps forts). L'etendue se dit en intervalle ("Octave").

## Intention

Un generateur MIDI harmonique multipistes pour Live : un chef compose la progression avec le moteur de Compost
(tonique, gamme, poids des styles, rang, graine), des pupitres, un par piste, en jouent chacun une partie (Basse, Accords,
Arpege, Melodie), la basse, l'arpege et la melodie lies aux accords,
cales sur le tempo de l'hote. Pour composer et jouer en live a partir de progressions qui tiennent la route.

## References d'ecoute

- Scaler 3 (synchro entre instances, une instance par instrument dans Live) : on prend la forme, pas le mini-DAW.
- Captain Plugins (etat partage entre plugins) : on prend l'idee du partage, pas les cinq plugins separes.
- Les dix progressions ecoutees dans Live au palier 1 (`recettes/ecoute/`) : ce que le moteur sait faire.

## Signal

- Pas d'entree audio. Entree MIDI ignoree.
- Chef : a chaque changement de reglage, une recette (une section, un cycle de N accords, quatre voix), composee par
  le moteur dans un fil hors temps reel. Le resultat (hauteurs par case et par voix, chiffrages) est copie dans une
  table de taille fixe publiee sous `juce::SpinLock` ; le fil audio fait seulement un `ScopedTryLock` et une copie,
  et garde l'ancienne table si le verrou est pris. Meme reglages = meme recette que `compost <recette.json>` (ligne
  de commande) = memes accords et memes voix (`tests/chef-defaut.json` pour les reglages par defaut).
- Composition impossible : la table d'avant reste, le message s'affiche au pied de l'interface.
- Progressions (etape AD, 0.1.22, moteur 0.22.0) : en fin de phrase (4 cases dans un cycle de 8, sinon tout le cycle),
  les accords que le style fait suivre de la tonique pesent plus (demi-cadence au milieu, retour a la tonique en fin de
  boucle ; regle `progression-cadence`) ; une case peut reprendre l'accord d'avant selon le Rythme harmonique (regle
  `progression-repetition`). La liste des progressions est le melange des motifs de reprises : sur 8 cases en quatre
  sons, les 500 premieres couvrent environ 16 % du style (52 % avant) ; au-dela, le curseur Commune -> Rare tire dans
  la queue.
- Tension et forme (etape AE, 0.1.23, moteur 0.23.0) : chaque case a une tension de 0 a 1 (energie de la partie,
  tension de l'accord d'apres Lerdahl, arche de la phrase, pente de la partie ; regles `tension-*`). Les velocites de
  tous les roles la suivent (accords par case, `Table::nuance` ; lignes note par note) ; la partie jouee (Intro,
  Couplet, Refrain... d'apres la forme) donne son profil : registre et densite de la melodie, ouverture de l'arpege,
  densite de la batterie et de l'arpege, cadence de fin de phrase (regle `forme-profil`). Reglage "Energie de cette
  partie" ; Sans : le calcul d'avant.
- Ornements d'accords (etape AF, 0.1.24, moteur 0.24.0 ; `compost::orner`, regle `accords-ornements`) : poses sur les
  notes des accords telles que la lecture les joue (motifs, durees par case, gate). Dans la table : `sansVoix` (par case,
  la voix du haut que les frappes ne jouent plus) et la ligne `ornements` (cette voix, ornement compris, et les notes
  ajoutees), jouee sur le canal des accords avec la nuance de sa case ; le clip et la portee font le meme calcul
  (`notesDuRole`). La ligne de commande les lit dans `harmonie.ornements` (type, quantite) et les pose sur son export ;
  elle fusionne les accords repetes d'un plaque (le plugin non) : memes regles, pas forcement les memes accords ornes.
- Pupitres : le premier chef declare dans le processus du DAW (le meneur) recopie sa table, depuis son fil, dans
  une diffusion commune (meme regle : SpinLock, `ScopedTryLock` cote audio). Un pupitre la lit et joue son role.
  Sans chef : il se tait et le dit.
- Lecture : position de l'hote en noires -> case du cycle (une case = deux mesures, une mesure ou une demi-mesure de
  l'hote, reglage Duree) -> frappes du motif dans la case (le motif repart au debut de chaque case, se repete s'il
  est plus court, est coupe s'il est plus long ; regle `motif-lecture`) -> notes du role : Basse = la voix grave (canal 1), Accords = les trois voix du haut (canal 2),
  Sortie "les quatre voix" = les deux. Basse posee (jeu autre que "Suivre le motif") et Arpege (canal 3) : une ligne
  de la table (etape N, ci-dessous), jouee note par note sur la grille de l'hote ; la ligne de basse remplace alors la
  voix grave, aussi dans "les quatre voix". Melodie (canal 4) : une ligne de la table (etape P), comme l'arpege. Le cycle est ancre au debut du morceau et boucle : partir de la mesure k donne
  ce que donne la lecture depuis zero a la mesure k.
- Accords tenus : au debut de chaque case, les notes qui partent recoivent leur note-off, les nouvelles leur
  note-on, au meme echantillon. Une note commune a deux accords voisins continue (notes communes "Tenues", par
  defaut) ou recoit note-off puis note-on au meme echantillon ("Rejouees"). Velocites fixes (basse 96, accords 80).
- Nouvelle table (reglage, graine, preset) : jouee a partir de la mesure suivante. Depart, arret, boucle, saut,
  contournement, changement de role, de sortie, de mesure ou de source : note-off de tout, puis l'accord de la case
  en cours attaque au debut du bloc (sauf a l'arret et en contournement).
- Lignes des roles (etape N, `paliers/PALIER-3.md` 4.5) : le chef les calcule avec le moteur (`compost::ligneDeBasse`,
  `compost::arpeger`, memes regles et memes notes que la recette avec `roles` en 4/4), sur un cycle, sur la grille de
  la mesure de l'hote (3/4 : trois noires par case en marchante ; deux mesures par accord : huit), et les copie dans la
  table, dates en cases (la lecture les remet sur la duree reelle de la case de l'hote : 7/8 compris), 1 024 notes au
  plus par ligne : au-dela, cette ligne se tait et le pied de la fenetre le dit, les accords jouent (l'arpege le plus
  dense en 4/4, 1/32 triolet sur 16 mesures, fait 768 notes). L'arpege joue les voix du haut (sans la voix grave). Le fil audio lit les notes
  et les joue a leur date ; une note en cours au depart ou apres un saut attaque au debut du bloc ; une nouvelle table
  entre a la mesure suivante. Velocites : basse 96, arpege 80, melodie 90 (force des notes du moteur ; melodie un peu
  au-dessus des accords, choix fait). Depuis 0.1.21 (etape AC, regle `melodie-dynamique`), la force des notes de la
  melodie suit la phrase (66 a 110 dans le moteur, soit environ 70 a 116 en sortie) : crescendo vers le sommet puis
  diminuendo, plus fort dans l'aigu (3 dB par octave) et sur les temps forts.
- Melodie (etape P) : le chef la compose avec `compost::composerMelodie` (regles `melodie-*`, etape O), sur un cycle,
  memes notes que la recette avec `roles.melodie` en 4/4 a une mesure par accord (test). Grille : la mesure de l'hote
  arrondie a la noire, composee sur 2, 3 ou 4 temps (le moteur ne sait que ceux-la : 6/4 = 3 temps de deux noires,
  5/4 et 7/4 = 4 temps etires, 3/4 a deux accords par mesure = 2 temps d'une noire et demie) ; a deux mesures par accord, chaque accord compte pour deux mesures (phrases, temps forts et
  cadences en vraies mesures). Elle est jugee contre la basse jouee : la ligne de basse posee, sinon la voix grave
  (regle `melodie-critique`). Le cycle est une piece entiere pour le moteur : une phrase de 4 mesures sur un cycle de 4
  accords finit sur sa cadence a chaque tour ; la reprise aa' demande au moins deux phrases (8 accords, ou phrase de 2).
  Chaque note porte son orthographe (le nom qu'elle a dans l'accord de sa case, sinon dans la gamme) pour la portee.
  Refusee par le moteur (registre trop etroit, mesure trop courte) : elle se tait, le pied le dit, le reste joue.
- Moteur seul (etape S, 0.1.7, pas encore en facade : le plugin compose comme en 0.1.6) : voix elastiques (recette
  `voix.elastiques` ; regles `voix-elastiques`, `voix-basse-libre`) : trois voix d'accord sous la fenetre de la melodie
  et au-dessus de do3 quand une basse est posee ; une basse qui ne suit pas le motif joue a part et libere la voix grave
  des accords (voicing sans fondamentale permis sur un accord de quatre sons). Critique "melodie contre accords"
  (regles `critique-doublure`, `critique-croisement`, `critique-seconde`, `critique-densite`) : il signale, propose
  (baisser les accords d'une octave, voix elastiques, laisser ; nombre d'avis avant et apres) et ne corrige rien.
  Sorties combinables (`export.sorties` : roles, un canal, voix separees sans le canal 10 ; regle `export-sorties`).
  Ligne de commande, serveur MCP (`elastiques`, `sorties`) et rapport ; le plugin les prendra a l'etape V.
- Moteur seul (etape T, 0.1.8, pas encore en facade) : batterie (recette `roles.batterie` ; regles `batterie-*`,
  patrons sources de `savoir/batterie/patrons.json`) : 20 patrons dans 12 styles (house, techno, rock, funk, boom bap,
  trap, drum and bass, reggae one drop et steppers, dembow, bossa, shuffle, jazz), du plus simple au plus dense ;
  remplissages en fin de phrase de 4 ou 8 mesures ou de section, crash et kick au temps qui suit ; canal 10 aux numeros
  General MIDI, dans tous les modes de sortie ; pas de partie de batterie dans la partition. Basse et kick : Suit (la
  basse attaque sur les kicks), Evite (entre les kicks, coupee au kick), Libre ; defaut du patron. 4/4 seulement.
  Ligne de commande, serveur MCP (`batterie`, `densite`, `basse_kick`, `remplissage`) et rapport ; le plugin la
  prendra a l'etape V (role Batterie).
- Moteur seul (etape U, 0.1.9, pas encore en facade) : navigateur de progressions unifie (`compost/navigateur.h` ;
  regles `navigateur-*`) : la liste du catalogue telle quelle, chaque ligne avec un identifiant stable (`p1:I V vi
  IV`, accords en ecriture de reference : ni le rang, ni les poids, ni la tonique ne le changent), son segment dans la
  masse du style, ses etiquettes de style (trois au plus, non hermetiques) et ses familles ; etiquettes de filtre
  allumees a 100 % chacune, aucune = tous les styles ; 🎲 = le tirage pres de la position (catalogue-rang) ; une
  progression gardee (etat 0.1.5, cases x0 a x7) se retrouve par son identifiant. Formes du morceau
  (`savoir/formes/formes.json`, `compost/formes.h` ; regles `forme-*`) : 11 formes de la boucle (defaut, comportement
  d'avant) au rondo, rangees de la plus courante a la plus rare d'apres Summach 2011, de Clercq 2017 et Hit Songs
  Deconstructed 2024-2025, les formes des etiquettes allumees en tete ; chaque partie distincte est un emplacement (8
  au plus, couplet 1 et 2 partagent leur progression), la boucle garde Partie 1 a Partie 8. Ligne de commande
  (`compost navigateur`, `compost formes`) et serveur MCP (`navigateur_progressions`, `formes_du_morceau`) ; le
  plugin les prendra avec la refonte de l'interface (etape V puis chaine 5).
- Role Batterie (etape V, 0.1.10, `paliers/PALIER-4.md` 7.2) : une piste dont le reglage `batterie` est allume joue la
  batterie que le chef calcule a chaque composition (`compost::jouerBatterie`, le patron choisi repete sur le cycle,
  remplissages comptes dans le cycle) : canal 10, numeros General MIDI, force du patron telle quelle (accent, normale,
  fantome). Elle joue seule, meme en sortie "Les quatre voix". Hors 4/4 (etape AL, 0.1.30, regle `batterie-mesures`) :
  elle lit la signature de l'hote (3/4 et 6/8 durent pareil, ils ne se jouent pas pareil) et joue dans la vraie mesure
  3/4, 5/4, 6/8, 7/8 ou 12/8 ; dix patrons y sont ecrits (Valse 3/4, Rock 3/4, Ballade 6/8, Ballade 6/8 balancee, Slow
  blues 12/8, Triolets 12/8, Rock 5/4, Jazz 5/4 en 3 + 2, Rock 7/8, Rock 7/8 en 3 + 2 + 2). Un patron choisi dans une
  autre mesure laisse la place a l'equivalent de la mesure de l'hote (meme style, puis meme debit ternaire ou droit, puis
  densite par noire la plus proche) et la portee de batterie le dit en petit ("Mesure 7/8 : joue "Rock 7/8""). Les
  lignes (basse, arpege, melodie) se composent sur la grille de l'hote : 6/8 en deux noires pointees, 12/8 en quatre,
  7/8 en quatre temps etires ; la basse en Suit attaque sur chaque kick de la vraie mesure. En 6/8, 12/8 et 7/8 : pas de
  swing, de Croches ternaires, de groove ni d'ouverture du charley (la grille n'est pas en noires ; le 6/8 et le 12/8
  sont deja ternaires). Autre mesure (2/4, 9/8...) : elle se tait et son pupitre le dit.
  L'Ecoute la joue depuis la 0.1.11 (etape W, retour 16) : une petite synthese par frappe du canal 10 (kick, caisse
  claire, clap, cercle, charleys ferme et ouvert, toms, crash, ride ; bruit seme par la note, aucune allocation ; le
  charley ferme coupe l'ouvert), pour entendre sans Drum Rack. Basse et kick : en Suit ou Evite, la basse posee (un jeu de basse
  choisi) prend le rythme du kick (`compost::basseSurKick`) ; Libre (defaut) : la basse d'avant, un Set 0.1.x sonne
  pareil.
- Redemarrage (0.1.11, etape W, retours 2 et 18 du 04/12) : quand une nouvelle table du chef s'entend. Instantane
  (defaut d'une instance neuve) : au bloc ou elle arrive ; si elle ne change rien a ce que joue la piste (son role, ou
  basse et accords en "4 voix"), elle est prise sans rien couper ; sinon les notes en cours recoivent leur note-off et
  la case en cours repart avec la nouvelle table, au meme echantillon. Mesure : au debut de la mesure suivante (ce que
  faisaient les 0.1.x). Cycle : au retour du cycle de la table jouee. Les pupitres suivent le reglage du chef.
- Muet par role (0.1.11, etape W) : `muet_basse`, `muet_accords`, `muet_arpege`, `muet_melodie`, `muet_batterie`. Un
  role muet ne joue plus sur aucune piste (ses notes en cours s'arretent, la lecture reprend la ou elle en est quand on
  le rallume) ; l'ecoute au clic reste audible. Regles sur le chef, suivis par les pupitres ; un pupitre qui en change
  un l'ecrit dans le chef. Une portee retiree ("x") rend son role muet et garde ses reglages.
- Messages de controle (etape AK, 0.1.29, moteur 0.29.0 ; regles `messages-courbes`, `messages-ducking`,
  `messages-sortie`) : chaque role ton (basse, accords, arpege, melodie) peut sortir un CC sur son canal (1, 11, 74, 7 ou
  71), de 0 a 127, qui suit une courbe (Tension, Arche, Montee, Vague ; Aucune : 127) et baisse a chaque coup de grosse
  caisse de la batterie (ducking : x (1 - profondeur), puis retour en (1 - t / L)^2, L = une croche ou l'ecart au kick
  suivant). Grille fixe d'un 32e de noire depuis l'origine des cases, plus la date de chaque kick (en ternaire ou avec un
  groove aussi) ; un message seulement quand la valeur change : memes messages aux memes echantillons quelle que soit la
  taille des blocs, au plus 32 par noire et par role (plus les kicks hors grille). Avant les notes a la meme date. Un
  role muet n'en sort pas ; batterie muette : plus de ducking. A l'arret, au saut, au changement de role ou de numero :
  chaque CC envoye revient a 127.
  "Tous les roles" : chaque role ton sur son canal. Le clip glisse les porte aussi (canal du clip). L'Ecoute suit les
  CC 7 et 11 (gain lisse en 3 ms) : la pompe s'entend sans synthe. Rien ne sort par defaut (comme la 0.1.28).
- Pitch bend de la melodie (etape AM, 0.1.31, moteur 0.31.0 ; regle `melodie-bend`) : molette sur le canal de la
  melodie (4), RPN 0 (etendue) avant la premiere valeur et quand l'etendue change, puis RPN nul. Quand deux notes
  differentes se touchent, la seconde attaque tournee de l'ecart (borne a l'etendue), puis la molette revient au centre
  en une double croche (la moitie de la note au plus), un message par 128e de noire au plus et seulement quand la valeur
  change ; au debut d'une glissade, la molette passe avant la note. Memes messages aux memes echantillons quelle que soit
  la taille des blocs ; aucune allocation. Centre (8192) a l'arret, au saut, au contournement, molette eteinte, melodie
  muette ou plus jouee ; la premiere note du cycle ne glisse pas. Export (ligne de commande, `"bend": { "etendue",
  "duree" }` dans `roles.melodie`) : sur la piste de la melodie, en vraies noires hors 4/4 ; rien en sortie un canal.
  L'Ecoute change la hauteur de ses notes a l'etendue reglee. Rien ne sort par defaut (comme la 0.1.30).
- Nappe (etape AN, 0.1.32, moteur 0.32.0 ; regles `nappe-disposition`, `nappe-conduite`, `nappe-motif`,
  `nappe-registre`) : sixieme role, canal 5. Les accords de la table tenus en notes longues : chaque accord pose en
  position serree (3 a 6 voix, tous ses sons, la fondamentale reprise a l'octave au-dela), puis ouvert (Ouverte : drop 2 ;
  Large : drop 2 + 4), au-dessus de sol2 ; d'un accord au suivant, la disposition qui bouge le moins (plus court chemin
  exact, retour au debut compris). Motif Tenue : une note commune n'est pas rejouee ; Par accord, Par mesure : toutes les
  voix repartent, une triple croche de silence avant. Force 72, nuancee par la courbe de tension. Toujours calculee
  (comme l'arpege) : elle sort sur une piste Nappe (reglage `nappe`, menu "joue" ou device Max) ou en "Tous les roles".
  Export (ligne de commande, `"nappe": { "voix", "ouverture", "motif", "place" }` dans `roles`) : une piste Nappe au
  canal 5, une piste par voix en sorties separees ; pas de partie MusicXML (choix fait). Mesures avant / apres :
  `recettes/ecoute/mesures-an.md`.
- Contrechant (etape AO, 0.1.33, moteur 0.33.0 ; regles `contrechant-rythme`, `contrechant-mouvement`,
  `contrechant-notes-guides`, `contrechant-registre`, `contrechant-critique`) : septieme role, canal 6. Une seconde ligne
  qui repond a la melodie jouee. Rythme (jeu) : Notes longues (une note par accord), Complementaire (une attaque a chaque
  temps ou la melodie n'attaque pas, et a chaque accord : il tient quand elle bouge, il bouge quand elle tient), Reponse
  (il ne joue que dans les silences et les notes longues de la melodie, apres leur premier temps ; sans place : notes
  longues, dit au rapport). Hauteurs : plus court chemin exact sur toutes ses attaques ; sur un temps fort un son de
  l'accord, la tierce ou la septieme de preference (notes guides) ; sur un temps faible une note de passage par degre ;
  mouvement contraire a la melodie de preference (reglage Contraire), jamais de quintes ni d'octaves paralleles ou
  directes contre la melodie et la basse, pas de croisement ni d'unisson avec la melodie, toujours au-dessus de la basse.
  Registre : Dessous, centre une octave sous la mediane de la melodie ; Dessus, une quinte au-dessus ; 18 demi-tons, pas
  sous sol2. Force 74 sur les temps forts, 66 ailleurs, nuancee par la courbe de tension. Le critique le juge contre la
  melodie et la basse : ses remarques s'affichent en voyants sur sa portee (role contrechant de `critiquerPiece`).
  Toujours calcule avec la melodie : il sort sur une piste Contrechant (reglage `contrechant`, menu "joue" ou device Max)
  ou en "Tous les roles". Export (ligne de commande, `"contrechant": { "jeu", "place", "contraire" }` dans `roles`) : une
  piste Contrechant au canal 6 ; pas de partie MusicXML ni de messages de controle (choix fait). Mesures avant / apres :
  `recettes/ecoute/mesures-ao.md`.
- Sortie audio stereo : un temoin, muet par defaut (Live demande une sortie audio a un VST3 qui sort du MIDI).
- Latence nulle. Rien ne joue a l'arret.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| mode | Instance (en-tete, 0.1.34 ; "Mode" avant) | Chef, Pupitre | Chef | Chef : compose et impose. Pupitre : suit le chef |
| partie | Role | Basse, Accords, Arpege, Melodie | Accords | La partie que joue la piste. Accords : les trois voix du haut (canal 2). Basse : la voix grave, ou la ligne du jeu de basse (canal 1). Arpege : les notes des voix du haut une a une (canal 3). Melodie : la ligne chantee composee sur les accords (canal 4, depuis 0.1.5). Depuis 0.1.3 (33e reglage, que vise le device Max). Batterie, Nappe et Contrechant se jouent par leurs reglages `batterie`, `nappe` et `contrechant` (hors de `partie`) |
| tonique | Tonique | Do a Si | La | Transpose la progression du chef (ecriture la plus simple : sib majeur, pas la# majeur ; a egalite, en dieses : fa# majeur, re# mineur) ; sans effet sur un pupitre |
| gamme | Gamme | les 25 modes de la base | Eolien | Change la couleur : les accords sont ceux du mode. Menu (0.1.6, retour 3) : "Modes diatoniques" du plus sombre au plus lumineux (Locrien, Phrygien, Eolien, Dorien, Mixolydien, Ionien, Lydien), puis Fx mineur+, pentatoniques, mineur harmonique et ses modes, mineur melodique et ses modes, chaque famille dans le meme sens (ecart au majeur, puis tierce mineure d'abord, PALIER-4.md section 5), sous des intitules (valeurs du reglage inchangees) |
| rang | Commune -> Rare | 0 a 100 % (pas de 0,001 %) | 50 % | Ou chercher la progression, en masse cumulee du style (regle `catalogue-rang`) : la liste des progressions mise bout a bout, chacune sur une longueur egale a sa part ; 0 : la plus commune, 50 % : la progression mediane du style mesure, au-dela de la liste : la queue (les rares). Remplace Surprise (0.0.10). Depuis 0.1.36 sans curseur en facade (le curseur Presets de la ligne Morceau le posait, un cran par progression, jusqu'a 0.1.45 ; depuis CE2 il parcourt la banque principale) |
| emplacement | Emplacement (la partie jouee) | 1 a 8 | 1 | La partie jouee de la forme : chaque partie est un emplacement (sa progression, ses reglages du chef, ses cases saisies) ; deux parties de meme nom partagent le leur. Choisie par un clic sur la bande des parties ou par pad (automatisable et mappable dans Live). Forme Boucle : les 8 emplacements, comme avant 0.1.13 |
| forme | Forme du morceau | numeros 0 a 31 (les 11 formes de `savoir/formes/formes.json`) | 0, Boucle | Les parties du morceau dans l'ordre (Intro, Couplet, Refrain...), qui nomment les emplacements. Le numero est celui de la forme dans la base, pas un rang de menu : une forme ajoutee ne decale rien. Menu classe de la plus courante a la plus rare, celles des styles allumes d'abord. Choisir une forme fait jouer sa premiere partie ; les emplacements gardent leur contenu. Un etat d'avant 0.1.13 : Boucle. Depuis 0.1.13 (56e reglage) |
| enchainer | Enchainer les parties | Eteint, Allume | Eteint | Allume, chef en lecture : chaque partie joue un tour de son cycle depuis sa premiere case, puis la suivante prend la main au retour du cycle (quel que soit le Redemarrage) ; a la fin de la forme, on repart du debut. Eteint : la partie se choisit a la main ou par pad (decision du 04/12, question 5). Depuis 0.1.13 (57e reglage) |

## Autres reglages (bandeau des motifs, bandeau superieur, et poids des styles derriere les etiquettes de la banque)

| id | Nom | Plage | Defaut | Effet |
|---|---|---|---|---|
| role | Role (ancien, alias) | Basse, Accords | Accords | Le role du 0.1, garde pour l'ancien device Max et les automations des Sets 0.1.x : le tourner met `partie` a la meme valeur ; `partie` mise a Basse ou Accords le met pareil. Plus automatisable depuis 0.1.19 (etape AA ; identifiant garde, l'etat le relit) |
| graine | Graine | 0 a 9999 | 0 | 0 : la progression visee par le rang. Autre valeur : une voisine tiree pres du rang (a plus ou moins 5 % de masse), toujours la meme pour une valeur ; automatisable et mappable dans Live. Le de de la banque (ex-"Nouvelle", 0.1.6) en tire une autre (1 a 9999) ; hors facade depuis 0.1.11 |
| accords | Accords | 2 a 8 | 4 | Longueur du cycle |
| sons | Sons | Triades, Quatre sons | Triades | Quatre sons : les accords de septieme entrent dans le choix |
| duree_accord | Duree (crans) | 1/2 mesure, 1 mesure, 2 mesures, 4 mesures (valeurs 0 a 3, du plus court au plus long depuis 0.1.19, etat 10) | 4 mesures (1 mesure avant 0.1.15) | Duree d'un accord (rythme harmonique), que prend chaque case "comme le cycle". 1/2 mesure et cycle impair : le cycle est joue deux fois. Curseur a crans (0.1.19, etape AA ; menu avant). Reordonne a la 0.1.19 : un etat d'avant est converti (meme duree) ; une automation enregistree en valeur de 0 a 1 avant la 0.1.19 echange 2 mesures et 1/2 mesure. Nom vu par l'hote : "Accords : duree" |
| rythme_harmonique | Rythme harmonique (crans, derriere "Plus" des Accords, chef seulement) | Style, Par case, Accelere | Style | Etape AD (0.1.22, question 3 de Fx du 05/12, reponse a). Style : une case peut reprendre l'accord de la case d'avant, avec la probabilite mesuree du style (pop rock 0,356 par case, Billboard et Rock Corpus ; les autres styles n'ont pas de durees dans leurs corpus : aucune reprise), un peu plus en debut de phrase (acceleration 0,15). Par case : un accord nouveau a chaque case (avant 0.1.22). Accelere : reprises en debut de phrase seulement (repetition 0,35, acceleration 1 : choix fait hors pop rock). Change la liste des progressions. Range dans les emplacements (absent d'un etat d'avant : Style). 73e reglage, en fin de liste. Nom vu par l'hote : "Accords : rythme harmonique" |
| energie_partie | Energie de cette partie (crans sur une rangee, dans la rangee de la forme, entre la bande des parties et Enchainer, chef seulement) | Auto, Sans, Nue, Calme, Moy., Haute, Pleine (0,15 / 0,35 / 0,5 / 0,7 / 0,9) | Auto | Etape AE (0.1.23). Auto : le profil de la partie jouee (refrain 0,8, plus haut de 2 demi-tons, plus dense ; couplet 0,45 ; intro et outro 0,3, plus nues ; montee qui monte ; cadence conclusive au refrain, a l'outro et a la coda, ouverte a l'intro, au pont, a la montee, au break et au solo ; Boucle : 0,5, neutre). Les velocites de tous les roles suivent la courbe de tension (0,7 + 0,6 x tension) ; une energie donnee remplace celle du profil (densite et registre suivent). Sans : ni courbe ni profil (le calcul d'avant ; un etat d'avant l'etape AE s'ouvre en Sans). La cadence de la partie change la liste des progressions. Range dans les emplacements. 74e reglage, en fin de liste. Nom vu par l'hote : "Partie : energie" |
| tonalite_partie | Tonalite de cette partie (menu sur la ligne Tonique et Mode, chef seulement ; le libelle dit le ton applique, Tonique et Mode grises quand un ton voisin decide) | Reglee, Ton principal, Dominante, Sous-dominante, Relatif, Relatif de la dominante, Relatif de la sous-dominante, Homonyme, Demi-ton au-dessus, Ton au-dessus | Reglee | Etape AI (0.1.27, regles `modulation-tons-voisins`, `modulation-retour`). Reglee : la Tonique et le Mode de la partie (comme avant). Ton principal : celui de la premiere partie de la forme (son emplacement, releve par la minuterie). Les autres : le ton voisin de ce ton principal (dominante, sous-dominante : meme mode, +7, +5 ; relatif : eolien a +9 d'un mode majeur, ionien a +3 d'un mode mineur ; relatifs de la dominante et de la sous-dominante ; homonyme : ionien <-> eolien ; demi-ton, ton : meme mode, +1, +2). La premiere partie de la forme donne le ton principal : sa tonalite reste Reglee (menu grise). La recette porte alors `"modulation"` (ton principal, passage, cases fixees a la main gardees ; demi-ton et ton sans retour). Range dans les emplacements. 84e reglage. Nom vu par l'hote : "Partie : tonalite" |
| passage_partie | Passage (menu a droite de la Tonalite, chef seulement, actif quand la partie module) | Pivot, Dominante secondaire, Directe | Pivot | Etape AI (0.1.27, regles `modulation-pivot`, `modulation-retour`, `modulation-directe`). Pivot : un accord commun aux deux tons (sous-dominante dans les deux, sinon l'ancienne tonique devenue sous-dominante ; jamais un accord de dominante), puis la dominante et la tonique du nouveau ton ; sans accord commun, la dominante seule. Dominante secondaire : la dominante du nouveau ton, puis sa tonique. Retour (pivot et dominante) : derniere case = dominante du ton principal ("V/IV" en sol depuis do), precedee d'un pivot de retour dans un cycle de 6 cases et plus. Directe : rien de prepare, pas de retour. Les cases de passage remplacent celles de la progression choisie ; une case fixee a la main garde son accord. Cycle de 2 : seulement V/I, I. Range dans les emplacements. 85e reglage. Nom vu par l'hote : "Partie : passage" |
| critique | Critique (crans, bandeau superieur, a cote de Chiffrage ; chef et pupitre) | Visible, Masquee | Visible | Etape AJ (0.1.28, regles `critique-piece`, `critique-voyants`). Visible : les voyants du critique sur la partition (un petit point orange en haut a droite de la case, sur la portee du role : plein = erreur, cercle = avertissement ; sur le filet d'une portee repliee) ; au survol, la remarque, sa regle, son niveau de savoir (prouve, convention, imaginaire perso) et sa source. Masquee : plus de voyant. Affichage seulement, rien n'est corrige d'office, le son ne change pas. Propre a l'instance (pas dans les emplacements), non automatisable. 86e reglage. Nom vu par l'hote : "Critique" |
| basse_cc_courbe, accords_cc_courbe, arpege_cc_courbe, melodie_cc_courbe | Courbe CC (menu, derriere "Plus" du role puis "Regler", chef et pupitre) | Aucune, Tension, Arche, Montee, Vague | Aucune | Etape AK (0.1.29, regle `messages-courbes`). La forme du CC du role : Tension (la courbe de tension de l'etape AE, en rampe d'une case a la suivante ; sans "tension" : 64), Arche (chaque phrase monte jusqu'aux deux tiers puis redescend, demi-cosinus), Montee (le cycle de 0 a 127, puis retour en bas), Vague (une mesure, en bas au temps fort, en haut au milieu). Aucune : 127 (seul le ducking bouge). Suivie par les pupitres ; pas rangee dans les emplacements (choix fait). Noms vus par l'hote : "Basse : courbe CC"... |
| basse_cc_numero, accords_cc_numero, arpege_cc_numero, melodie_cc_numero | CC (menu, a cote) | 1 Modulation, 11 Expression, 74 Brillance, 7 Volume, 71 Timbre | 1 Modulation | Etape AK. Le numero du message, sur le canal du role. Nom vu par l'hote : "Basse : CC"... |
| basse_ducking, accords_ducking, arpege_ducking, melodie_ducking | Ducking (curseur, a cote) | 0 a 100 % | 0 % | Etape AK (regle `messages-ducking`). Au coup de grosse caisse, le CC du role baisse de cette part (60 % : 127 -> 51), puis remonte en une croche (plus vite si le kick suivant vient avant) : la pompe du sidechain, en MIDI. Sans batterie jouee ou muette : rien. Rangs 86 a 97 (les 12 reglages AK). Nom vu par l'hote : "Basse : ducking"... |
| melodie_bend | Pitch bend (menu, derriere "Plus" de la Melodie puis "Regler", a cote du Ducking ; chef et pupitre) | Eteint, ±1, ±2, ±3, ±4, ±5, ±7, ±12, ±24, ±48 demi-tons | Eteint | Etape AM (0.1.31, regle `melodie-bend`). Glissade pour un synthe sans portamento : quand deux notes differentes de la melodie se touchent (ou se chevauchent avec le Glide), la seconde attaque la molette deja tournee de l'ecart (elle sonne a la hauteur de la premiere), puis la molette revient au centre en ligne droite (en demi-tons) en une double croche, la moitie de la note au plus, un message par 128e de noire au plus. L'etendue est celle de la molette du synthe : le RPN 0 l'annonce au depart (et quand elle change) ; un ecart plus grand part de l'etendue, la note arrive juste. La premiere note du cycle ne glisse pas. Remise a zero garantie : la molette revient au centre a l'arret, au saut, au contournement, molette eteinte, melodie muette ou plus jouee, et a la fin de chaque glissade. Pour un synthe mono (ou en legato) : la molette tourne tout le canal, une note encore tenue ou dans sa queue glisserait aussi (a l'arret d'une note qui finit au debut de la glissade : son note-off part avant la molette). Canal de la melodie (4) seulement ; aussi dans le clip glisse de la melodie (RPN au debut, fini au centre) ; l'Ecoute la fait entendre. Suivi par les pupitres, pas range dans les emplacements (choix fait). 99e reglage. Nom vu par l'hote : "Melodie : pitch bend" |
| nappe | Joue la nappe | Eteint, Allume | Eteint | Etape AN (0.1.32). Allume : la piste joue la nappe (canal 5), quel que soit `partie`, comme `batterie` ; les deux s'excluent (allumer l'une eteint l'autre), un changement de `partie` ou `role` l'eteint. Menu "joue" de l'en-tete, ou le choix Nappe du device Max (100e reglage) |
| muet_nappe | Muet nappe | Joue, Muet | Joue | Etape AN. La nappe se tait ; haut-parleur de sa portee. 101e reglage (en fin de liste, pas avec les autres muets : les rangs d'avant ne bougent pas) |
| nappe_motif | Nappe : motif (curseur et menu de la colonne Nappe du bandeau des motifs) | Tenue, Par accord, Par mesure | Tenue | Etape AN (regle `nappe-motif`). Tenue : chaque voix tient sa note, une note commune a deux accords voisins continue sans etre rejouee. Par accord : toutes les voix repartent a chaque accord. Par mesure : a chaque barre. En reattaque, une triple croche de silence avant (choix fait). Suivi par les pupitres, hors emplacements (choix fait) |
| nappe_voix | Voix (crans, en facade de la Nappe) | 3 a 6 | 4 | Etape AN (regle `nappe-disposition`). Tous les sons de l'accord sonnent (meme une quinte que les accords omettent) ; au-dela, repris a l'octave |
| nappe_ouverture | Ouverture (crans, en facade de la Nappe) | Serree, Ouverte, Large | Ouverte | Etape AN. Serree : les voix dans une octave. Ouverte : drop 2 (la deuxieme voix depuis le haut descend d'une octave). Large : drop 2 + 4 (a 3 voix : la triade etalee 1-5-10). Ecart moyen mesure : 11,7 / 15,8 / 23,7 demi-tons |
| nappe_place | Place (crans, en facade de la Nappe) | Autour, Au-dessus | Autour | Etape AN (regle `nappe-registre`). Autour : registre des accords, centre vers mi4, jamais sous sol2 (43). Au-dessus : une octave plus haut |
| contrechant | Joue le contrechant | Eteint, Allume | Eteint | Etape AO (0.1.33). Allume : la piste joue le contrechant (canal 6), quel que soit `partie` ; `batterie`, `nappe` et `contrechant` s'excluent (allumer l'un eteint les autres), un changement de `partie` ou `role` l'eteint. Menu "joue" de l'en-tete, ou le choix Contrechant du device Max (106e reglage) |
| muet_contrechant | Muet contrechant | Joue, Muet | Joue | Etape AO. Le contrechant se tait ; haut-parleur de sa portee. 107e reglage. Un etat d'avant le garde muet et sans portee |
| contrechant_jeu | Contrechant : jeu (curseur et menu de la colonne Contrechant du bandeau des motifs) | Notes longues, Complementaire, Reponse | Complementaire | Etape AO (regle `contrechant-rythme`). Notes longues : une note par accord (ligne de notes guides). Complementaire : il bouge quand la melodie tient ou se tait. Reponse : seulement dans ses silences et ses notes longues. Suivi par les pupitres, hors emplacements (choix fait) |
| contrechant_place | Place (crans, en facade du Contrechant) | Dessous, Dessus | Dessous | Etape AO (regle `contrechant-registre`). Dessous : vers une octave sous la melodie, en fond. Dessus : au-dessus d'elle (descant). Jamais de l'autre cote de la melodie a une attaque |
| contrechant_contraire | Contraire (curseur, en facade du Contrechant) | 0 a 100 % | 60 % | Etape AO (regle `contrechant-mouvement`). Poids du mouvement contraire face a la melodie (quand elle monte, il descend). Mesure : 83 % de mouvements contraires a 60 % (34 % pour la voix haute des accords) |
| accordage | Accordage (Preferences, chef) | Tempere, 19 pas egaux, 31 pas egaux, Juste | Tempere | Etape BH (0.1.44, regle `accordage-micro`). Les memes notes sonnent a la hauteur de l'accordage : 19 pas (do# sous reb, tierces mineures presque pures), 31 pas (tierces majeures presque pures), juste sur la tonique (tierces pures, quinte du ii courte). Suivi par les pupitres avec la table ; dans les presets ; pas range dans les emplacements. Avant-dernier reglage. Avec un synthe MPE, ou la molette par canal pour une ligne |
| micro_sortie | Sortie micro-tonale (Preferences, chef et pupitre) | MPE, Molette par canal | MPE | Etape BH. Sans effet en Tempere. MPE : une note par canal membre (2 a 16) et sa molette (+/-48). Molette par canal : canal du role, molette +/-2 ; juste pour une ligne, les notes tenues ensemble au plus pres. Propre a l'instance, jamais dans un preset. Dernier reglage |
| accords_gate | Gate des accords | 10 a 100 % | 100 % | La part de chaque frappe du motif d'accords qui sonne : 100 %, le motif tel qu'il est ecrit (un plaque tient tout l'accord, les notes communes peuvent se tenir) ; moins, plus detache. Range dans les emplacements, suivi par les pupitres. Depuis 0.1.15 (66e reglage, retour 14 du 04/12) ; un etat d'avant : 100 % |
| accords_ornement | Ornement (menu, derriere "Plus" des Accords, chef et pupitre) | Appoggiature, Note ajoutee, Anticipation, Les trois | Appoggiature | Etape AF (0.1.24, question 5 du 05/12, reponse b ; regle `accords-ornements`). Le type des ornements d'accords, sur la voix du haut : appoggiature (le degre de la gamme juste au-dessus attaque au changement d'accord, la moitie de la premiere frappe et une noire au plus, puis descend sur la note de l'accord) ; note ajoutee (add9 ou add6 d'une triade majeure ou mineure, dans la gamme, placee entre les voix, jamais doublee) ; anticipation (la note du haut de l'accord suivant une croche avant lui, rejouee au changement) ; Les trois : un type tire par accord orne. Range dans les emplacements, suivi par les pupitres. 75e reglage, en fin de liste. Nom vu par l'hote : "Accords : type d'ornement" |
| accords_ornements | Quantite (curseur, a cote du menu Ornement) | 0 a 100 % | 0 % | Etape AF (0.1.24). Chance qu'un accord porte un ornement, tiree par accord avec la graine (memes reglages, memes ornements ; plus de quantite garde ceux d'avant et en ajoute). 0 % : aucun, le son d'avant (un etat d'avant le prend). Range dans les emplacements, suivi par les pupitres. 76e reglage. Nom vu par l'hote : "Accords : ornements" |
| accords_accents | Accents (crans, derriere "Plus" des Accords, sur une rangee de plus chez le chef) | Motif, Batterie | Motif | Etape AH (0.1.26, regle `accents-grille-commune`). Batterie : le motif d'accords est remplace par les accents de la batterie (kick, caisse claire, clap, side stick hors notes fantomes, premiere mesure du patron) : une frappe de toutes les voix par accent, jusqu'au suivant, force d'accent sur le 1 et la caisse claire, gate des accords pose dessus. Un motif propre a une case garde la main. Sans batterie (mesure autre que 4/4) : le motif. Recette : `"harmonie": { "accents": "batterie" }`. Range, suivi par les pupitres. 82e reglage
| ternaire | Croches (crans dans le bandeau superieur, chef seulement) | Droites, Ternaires | Droites | Etape AG (0.1.25, question 25 a de Fx du 05/12 : "Ternaire pour toute la piste" ; regle `rythme-ternaire`). Ternaires : dans chaque temps, la seconde croche passe au tiers de temps qui suit (longue-courte 2:1), pour tous les roles (frappes du motif d'accords, basse, arpege, melodie, ornements, batterie), pose sur la table au dernier moment ; les doubles croches suivent (lineaire par morceaux), les valeurs d'un temps et plus et les triolets ne bougent pas ; le clip glisse et l'export de la ligne de commande (`"ternaire": true`) aussi, la partition reste ecrite droit. Range dans les emplacements. 77e reglage. Nom vu par l'hote : "Croches" |
| groove | Groove (menu dans le bandeau superieur, a cote des Croches, chef seulement) | Aucun, MPC 54 %, MPC 58 %, MPC 62 %, MPC 66 %, MPC 71 %, En arriere, En avant, Accents | Aucun | Etape AH (0.1.26, regle `groove-gabarits`). Un gabarit par pas de double croche d'une mesure de 4 temps (decalage et facteur de force), pose sur la table au dernier moment pour tous les roles (frappes des motifs d'accords, basse, arpege, melodie, ornements, batterie) et sur le clip glisse ; l'export de la ligne de commande aussi (`"groove": "mpc-58"`), la partition reste droite. MPC n % : la seconde double croche de chaque croche a n % de la croche (swing de la MPC de Roger Linn ; 66 % = triolet). En arriere / En avant : les temps 2 et 4 de 0,03 noire apres ou 0,02 avant (choix fait). Accents : force x 1,10 sur le 1, 1,05 sur le 3, 1 sur 2 et 4, 0,9 sur les contretemps, 0,8 sur les doubles (choix fait). Forces lues sur la date droite (avant le ternaire), decalages poses apres, sur les seules notes restees sur la grille des doubles croches : en Croches ternaires, le swing MPC n'ajoute rien. En arriere, En avant et Accents seulement en 4/4 (mesure de l'hote), le swing MPC en toute mesure. Range dans les emplacements. 81e reglage
| motif | Motif | les 39 motifs de `savoir/motifs/jeux.json` (valeur = rang dans `motifsDuPlugin`, ordre fige) ; menu par groupes d'usage de la base (`groupe-motif-...`), du plus simple au plus dense dans chaque groupe (`ordreDesMotifs`) | Plaque | Jeu d'accords pendant la duree de l'accord : seulement les notes de l'accord realise. Lignes par voix (A tout, B basse, H voix du haut, 1 a 4 index depuis la basse) ; un motif sans ligne de basse laisse la basse tenir l'accord |
| rythme | (muet) | Un, Deux accords par mesure | Un | Ancien reglage, garde pour son identifiant et les anciens etats ; n'agit plus depuis 0.0.7. Plus automatisable depuis 0.1.19 |
| style | (muet) | Classique, Rock/Pop/Folk, Jazz/Funk/Hip-hop, Electro, Perso | Rock/Pop/Folk | Ancien reglage, garde pour son identifiant ; n'agit plus depuis 0.0.11. Un etat d'avant : la famille devient des poids (Classique -> Classique ; Rock/Pop/Folk, Electro, Perso -> Pop rock ; Jazz/Funk/Hip-hop -> Jazz, un peu de Soul et funk), et sert a redonner la progression d'un etat d'avant 0.0.10. Plus automatisable depuis 0.1.19 |
| surprise | (muet) | 0 a 1 | 0,5 | Ancien reglage, garde pour son identifiant ; n'agit plus depuis 0.0.10, sauf pour redonner la progression d'un etat d'avant (relue une fois a l'ancienne, puis enregistree par ses accords). Plus automatisable depuis 0.1.19 |
| poids_pop_rock | Poids pop rock | 0 a 100 % | 100 % | Part du pop rock dans le melange des styles (regle `style-ponderation`) : le modele est la moyenne des styles peses, qui classe la liste et guide Nouvelle. Pop rock seul = le modele d'avant 0.0.11. Regle par l'etiquette Pop rock de la banque (allumee = 100 %, eteinte = 0 % ; un poids partiel d'un etat d'avant ou d'une automation l'allume et s'ecrit sur elle, "Latin 35 %"), ou par automation. Tous les poids a 0 (aucune etiquette allumee) : tous les styles a parts egales (0.1.13 ; avant : refuse) |
| poids_jazz | Poids jazz | 0 a 100 % | 0 % | Part du jazz (ChoCo : iReal Pro et Jazz Corpus), comme poids_pop_rock |
| poids_blues | Poids blues | 0 a 100 % | 0 % | Part du blues (ChoCo : iReal Pro), comme poids_pop_rock |
| poids_latin | Poids latin et bresil | 0 a 100 % | 0 % | Part du latin et bresil (ChoCo : iReal Pro), comme poids_pop_rock |
| poids_folk | Poids folk et country | 0 a 100 % | 0 % | Part du folk et country (ChoCo : Nottingham et iReal Pro), comme poids_pop_rock |
| poids_soul_funk | Poids soul et funk | 0 a 100 % | 0 % | Part de la soul et du funk (ChoCo : iReal Pro), comme poids_pop_rock |
| poids_classique | Poids classique | 0 a 100 % | 0 % | Part du classique (ChoCo : When in Rome et Winterreise ; etiquettes de fonction de Quinn quand il est le plus lourd), comme poids_pop_rock |
| poids_electro | Poids electro | 0 a 100 % | 0 % | Part de l'electro (Chordonomicon : 1 001 grilles d'artistes classes electronic, tonalite estimee), comme poids_pop_rock. Depuis 0.1.1 ; absent d'un etat d'avant : 0 % |
| poids_hip_hop | Poids hip-hop | 0 a 100 % | 0 % | Part du hip-hop (Chordonomicon : 4 174 grilles d'artistes classes rap), comme poids_electro |
| poids_reggae | Poids reggae | 0 a 100 % | 0 % | Part du reggae (Chordonomicon : 1 548 grilles), comme poids_electro |
| poids_metal | Poids metal | 0 a 100 % | 0 % | Part du metal (Chordonomicon : 4 328 grilles), comme poids_electro |
| poids_punk | Poids punk | 0 a 100 % | 0 % | Part du punk (Chordonomicon : 7 587 grilles), comme poids_electro |
| texture | Conduite des voix (Texture avant 0.1.6) | Classique, En bloc | Classique | Curseur a crans. Classique (ex-"voix independantes") : les voix s'entendent separees, quintes et octaves paralleles, unissons et directes evites, au moins 4 voix en automatique. En bloc (ex-"voix en fusion") : elles peuvent bouger ensemble (paralleles, unissons et directes permis), pads et power chords, une voix par son de l'accord. Identifiant et valeurs inchanges |
| sortie | "Tous les roles" dans le menu Joue (0.1.34 ; "Sortie" avant) | Son role, Tous les roles | Son role | Tous les roles (0.1.19, etape AA, question 9 du 05/12 : a, Fx ; "Les quatre voix" avant) : chaque role pose et non muet sur son canal, ensemble (basse 1, accords 2, arpege 3, melodie 4, batterie 10), pour une seule piste qui joue tout. Avant la 0.1.19 : seulement basse et accords. Une piste Batterie joue seule |
| basse_jeu | Basse : jeu | Suivre le motif, Tenue, Pulsee, Fondamentale-quinte, Octaves, Marchante, puis (0.1.16) Croches, Contretemps, Pedale, Fondamentale-quinte-octave, Arpege 1-3-5, Poussee, Reggae, Tumbao, Funk, Shuffle, puis (0.1.25) Roulante, Psytrance, Pointee, Galop, Slap, Dub, Drum and bass, Hip-hop, Bossa, Afrobeat | Suivre le motif | Suivre le motif : la basse du 0.1 (voix grave realisee, jouee avec le motif d'accords, a son octave). Les autres : une ligne du moteur (regles `basse-jeu`, `basse-jeu-dessins`), dans le registre mi1 a sol3, cible sur la voix grave de l'accord au premier temps (regle `basse-cible`) : tenue, la note a chaque temps, basse alternee, octaves en croches, walking bass (chemin et approche) ; depuis 0.1.16, dix jeux de plus au bout de la liste (les valeurs d'avant ne changent pas) : un dessin d'une mesure de 4 temps repete sur la case ; depuis 0.1.25 (etape AG, question 7 de Fx), dix de plus au bout (roulante et psytrance en doubles croches autour du kick, croches pointees, galop metal, slap, dub, drum and bass, hip-hop, bossa, afrobeat ; sources et choix faits dans la regle `basse-jeu-dessins`). Menu par familles, curseur du plus simple au plus dense. Range dans les emplacements |
| basse_approche | Basse : approche | Selon le jeu, Aucune, Diatonique, Par la quinte, Chromatique, Corpus jazz | Selon le jeu | La note juste avant l'accord suivant (regle `basse-approche`) ; selon le jeu : diatonique en marchante, aucune sinon ; corpus jazz : poids de FiloBass (`basse-approche-corpus`). Range dans les emplacements |
| arpege_ordre | Arpege : ordre | Montant, Descendant, Montant-descendant, Montant-descendant repete, Convergent, Divergent, Pivot grave, Pivot aigu, Alberti, Melange | Montant | L'ordre des notes de l'accord (sans la voix grave), par indices du grave a l'aigu (regles `arpege-ordre`, `arpege-alberti`) ; melange seme par la graine. Range dans les emplacements |
| arpege_vitesse | Vitesse | 1/4 a 1/32, pointees et triolets (pas de 1/32 pointee) | 1/4 (1/16 avant 0.1.12) | Duree d'un pas (regle `arpege-parametres`). Range dans les emplacements |
| arpege_octaves | Octaves | 1 a 4 | 1 | Nombre d'octaves parcourues avant de repartir (vers le bas en descendant). Range dans les emplacements |
| arpege_gate | Gate | 10 a 200 % | 10 % (80 % avant 0.1.12) | Duree de chaque note en part du pas : detache sous 100 %, lie au-dessus (coupe a la fin de l'accord). Range dans les emplacements |
| arpege_redemarrage | Redemarrage | A chaque accord, A chaque mesure, Continu, Au plus proche | A chaque accord | Ou l'arpege repart du debut ; au plus proche : a chaque accord, sur la note la plus proche de la derniere jouee (regle `arpege-enchainement`, choix fait). A deux mesures par accord, "a chaque mesure" repart toutes les deux mesures (le moteur compte la case comme une mesure). Range dans les emplacements |
| melodie_densite | Melodie : densite | Rondes, Blanches, Noires, Croches | Rondes (Croches avant 0.1.18) | Combien de notes chante la melodie (regle `melodie-rythme`) : une par mesure, une par temps fort, une par temps, ou une par temps et un temps coupe en deux croches par demi-mesure ; une note par changement d'accord ; fins de phrase longues. Rondes en tete depuis 0.1.18 (version d'etat 9 : un etat d'avant monte d'un cran, Croches reste Croches). Range dans les emplacements (0.1.5) |
| melodie_ambitus | Etendue (Ambitus avant 0.1.18) | 11 a 19 demi-tons, montres en intervalle depuis 0.1.21 : "Septieme majeure", "Octave"... "Douzieme" (en notes de 0.1.18 a 0.1.20) | 11, le plus bas (12 avant 0.1.12) | Ecart entre la note la plus grave et la plus aigue de la fenetre. Depuis 0.1.21 (etape AC, regle `melodie-registre`) la fenetre commence sur la tonique ou la dominante, juste au-dessus de la voix haute des accords, dans le registre do4 a do6 ; avant, au milieu de do4 a sol5. Range dans les emplacements (0.1.5) |
| melodie_phrase | Phrase (crans) | 1 a 16 mesures | 4 | Longueur d'une phrase : cadence a la fin de chacune (regles `melodie-phrase`, `melodie-cadence`), la deuxieme d'une paire reprend le debut de la premiere (`melodie-repetition`). Range dans les emplacements (0.1.5). Curseur a crans de 1 a 16 (0.1.19, menu avant) |
| melodie_ornements | Ornements | 0 a 100 % | 0 % (20 % avant 0.1.12) | Chance qu'un temps fort qui change d'accord porte une appoggiature ou un retard (regle `melodie-ornement`) ; 0 : que des sons de l'accord sur les temps forts. Range dans les emplacements (0.1.5) |
| melodie_forme | Forme | Egale, ab, aaba, abac, Periode, Sentence, Melangee | Egale | Forme rythmique de la phrase (regle `melodie-forme`) : la phrase coupee en parts, une par lettre ; b et c plus rapides ou plus lents que a ; Sentence : presentation un cran plus calme, continuation au moins deux crans plus vite ; Melangee : chaque mesure tiree a un cran pres, la meme d'une phrase a l'autre d'une paire ; les lettres se repartissent sur les mesures avant la derniere (fin longue), Sentence = Egale sous 3 mesures. Range, suivi par les pupitres. Depuis 0.1.18 (68e reglage) |
| melodie_passage | Notes de passage | 0 a 100 % | 0 % | Chance qu'une tierce ou une quarte entre deux notes qui se touchent se remplisse des notes du mode entre elles, a la fin de la premiere, jamais sur un temps fort ni vers une appoggiature (regle `melodie-passage`). Depuis 0.1.18 (69e) |
| melodie_silences | Silences | 0 a 100 % | 0 % | Chance qu'une note d'au moins un temps s'arrete a sa moitie ; jamais la derniere d'une phrase, ni un retard ou une appoggiature (regle `melodie-silences`). Depuis 0.1.18 (70e) |
| melodie_liees | Notes repetees | Rejouees, Liees | Liees | Deux memes notes qui se touchent : une seule note tenue (Liees, remplace "tenue" pour la melodie, retour 15) ou rejouee (regle `melodie-liees`). Un etat d'avant prend Liees. Depuis 0.1.18 (71e) |
| melodie_glide | Glide | Eteint, Allume | Eteint | Deux notes differentes qui se touchent se chevauchent d'une triple croche (au plus la moitie de la suivante) : un synthe mono en mode legato glisse (regle `melodie-glide`). L'Ecoute n'a pas de portamento : le glide s'entend sur le synthe. Pour un synthe sans portamento : Pitch bend (etape AM). Depuis 0.1.18 (72e) |
| melodie_accents | Accents (crans, en facade de la Melodie) | Libre, Batterie, Accords | Libre | Etape AH (0.1.26, regles `accents-grille-commune`, `melodie-caisse-claire`). Batterie : chaque attaque de la melodie hors des accents de la batterie va a l'accent le plus proche a une double croche au plus, sans sortir de sa case ni passer une autre note (la note d'avant suit, legato et glide gardes) ; Accords : la meme chose sur les attaques des accords (frappes du motif, ou de la batterie si les Accents des accords sont sur Batterie). Avec une caisse claire ou un clap sur 2 et 4 (backbeat), la melodie evite de la doubler et appuie 1, 3 ou les contretemps (au contretemps voisin, avant d'abord), sauf la derniere note de la phrase (Biamonte 2018). Libre : la melodie d'avant, a la note pres. Recette : `roles.melodie.accents`. Range, suivi. 83e reglage
| batterie | Joue la batterie | Eteint, Allume | Eteint | Allume : la piste joue la batterie (canal 10), quel que soit `partie`. Cliquer la portee Batterie l'allume, cliquer une autre portee l'eteint (0.1.11 ; avant : le curseur Role) ; le menu Role du device Max aussi (48e reglage) ; un changement de `partie` ou `role` (device Max, automation) l'eteint (dernier geste gagnant). Hors de `partie` pour que le device Max, qui regle `partie` en k / 3, et les Sets existants ne bougent pas. Depuis 0.1.10, declare en dernier |
| batterie_patron | Batterie : patron | les 30 patrons de `savoir/batterie/patrons.json` (dix hors 4/4 depuis 0.1.30, en fin de liste) (valeur = rang dans `patronsDuPlugin`, ordre fige) ; menu par style, du plus simple au plus dense (`ordreDesPatrons`) | Rock simple | Le rythme de la batterie (regles `batterie-lecture`, `batterie-densite`). Reglage du chef, edite aussi par un pupitre Batterie (synchro des roles). Pas range dans les emplacements (choix fait). Depuis 0.1.10 |
| batterie_basse_kick | Basse et kick | Libre, Suit, Evite | Libre | Suit : une note de basse sur chaque kick, plus une au changement d'accord sans kick ; Evite : une note entre deux kicks, coupee au kick suivant (regles `batterie-basse-suit`, `batterie-basse-evite`). Sans effet avec "Suivre le motif". Depuis 0.1.10 |
| batterie_remplissage | Remplissage | Aucun, Toutes les 4 mesures, Toutes les 8 mesures, Fin du cycle | Aucun | Une mesure (ou demi-mesure) de remplissage en fin de phrase, crash et kick au temps qui suit (regle `batterie-remplissage`) ; jazz et shuffle n'en ont pas. Depuis 0.1.10 |
| batterie_vitesse | Vitesse de batterie | /4, /2, x1, x2, x4 | x1 | Le patron lu plus vite ou plus lentement, cale sur la mesure : x2 deux fois par mesure, /2 une mesure du patron sur deux (regle `batterie-vitesse`, d'apres la macro Vitesse du rack FLX_MIDI de Fx) ; repart a chaque section ; le remplissage garde x1. Range dans les emplacements, suivi par les pupitres. Depuis 0.1.16 (67e reglage, retour 16 du 04/12) ; un etat d'avant : x1 |
| batterie_swing | Swing (curseur, en facade des reglages de la Batterie) | 0 a 100 % | 0 % | Etape AG (0.1.25, question 6 b). La seconde croche de chaque temps de la batterie retardee : 0 % droit, 100 % ternaire (2:1), 50 % : 7/12 du temps (regle `rythme-ternaire`). Une basse en Suit ou Evite prend le meme swing. Les patrons deja ternaires (shuffle, jazz) ne bougent pas. Avec les Croches ternaires : le plus grand des deux. Range dans les emplacements, suivi par les pupitres. 78e reglage |
| batterie_fantomes | Fantomes (curseur, derriere "Plus" de la Batterie) | 0 a 100 % | 35 % | Etape AG. Force des notes fantomes du patron, en part de la force d'une frappe : 35 % = 30, celle du patron (le son d'avant) ; 0 % : elles se taisent ; 100 % : aussi fortes qu'une frappe (regle `batterie-fantomes`). Apres la basse calee sur le kick (un kick fantome ne compte jamais) et avant la courbe de tension. Range, suivi. 79e reglage |
| batterie_ouverture | Charley ouvert (curseur, derriere "Plus" de la Batterie) | 0 a 100 % | 0 % | Etape AG. Sur les contretemps de croche, le charley ferme devient ouvert : 25 % le "et" du 4, 50 % et du 2, 75 % et du 3, 100 % tous (regle `batterie-ouverture`, ordre choix fait) ; un contretemps sans charley n'en gagne pas, jamais deux ouverts ensemble. Range, suivi. 80e reglage |
| temoin | Ecoute (Temoin avant 0.1.6) | 0 a 100 % | 0 % (question 8 du 05/12 : b, Fx) | Niveau du petit son interne, pour entendre sans synthe, batterie comprise (0.1.11) ; une pre-ecoute, marquee d'un casque dans le bandeau superieur. |
| redemarrage | Changements (en-tete, 0.1.34 ; "Redemarrage" avant) | Instantane, Mesure, Cycle (ecrits Direct, Mesure, Cycle) | Instantane | Quand un changement du chef s'entend : tout de suite (notes en cours coupees proprement), au debut de la mesure suivante, ou au retour du cycle. Un etat d'avant la 0.1.11 prend Mesure. Suivi par les pupitres. Depuis 0.1.11 |
| muet_basse | Muet basse | Joue, Muet | Joue | La basse se tait sur toutes les pistes ; haut-parleur de sa portee ; automatisable, mappable en pad. Depuis 0.1.11 |
| muet_accords | Muet accords | Joue, Muet | Joue | Les accords se taisent. Depuis 0.1.11 |
| muet_arpege | Muet arpege | Joue, Muet | Joue | L'arpege se tait. Depuis 0.1.11 |
| muet_melodie | Muet melodie | Joue, Muet | Joue | La melodie se tait. Depuis 0.1.11 |
| muet_batterie | Muet batterie | Joue, Muet | Joue | La batterie se tait. Depuis 0.1.11 |
| chiffrage | Chiffrage | Classique, Moderne | Classique | Affichage seulement. Classique : lu dans la gamme (VII en la mineur = sol majeur, V54). Moderne : rapporte a la gamme majeure de la tonique (bVII, IM7, Vsus4). Propre a l'instance |
| communes | Notes communes | Tenues, Rejouees | Tenues | Rejouees : une note commune a deux accords voisins repart a chaque accord (piano, guitare), en lecture et dans les clips. Vaut pour les accords de la piste (et pour sa basse avant 0.1.12). Propre a l'instance |
| communes_basse | Notes communes de la basse | Tenues, Rejouees | Rejouees | La meme note de basse sous deux accords voisins, quand la basse suit un motif plaque : rejouee a chaque accord, ou tenue. Propre a l'instance ; depuis 0.1.12 (55e reglage, retour 13 du 04/12) ; un etat d'avant prend la valeur de son `communes` |
| port_virtuel | Port MIDI (menu "Coupe" ou un port du systeme) | Coupe, Allume | Coupe | Envoie aussi la sortie de l'instance (basse canal 1, accords canal 2) sur un port MIDI du systeme, choisi par son nom (garde dans l'etat, `port_nom`) ; sous Windows, un bouclage de Windows MIDI Services cree avant. Dans Live, chaque piste de son ecoute ce port sur son canal. Envoi sur un fil a part (jamais le fil audio), retard non compense, pas d'export hors temps reel. Propre a l'instance, pas range dans les emplacements. Essai, en attente de l'essai dans Live (0.0.13) |
| macro_1 | Macro 1 | 0 a 100 % | 0 % (posee sur son reglage) | Bandeau des macros (0.1.14, retour 3 du 04/12) : pilote les reglages qu'on lui assigne dans la page courante, chacun de son min a son max (min au-dessus du max : sens inverse). Automatisable et mappable dans Live. Une instance neuve, un changement de page et un etat d'avant 0.1.14 la posent sur son premier reglage (rien ne saute). Depuis 0.1.14 (58e reglage) |
| macro_2 | Macro 2 | 0 a 100 % | 0 % | Comme macro_1 (59e) |
| macro_3 | Macro 3 | 0 a 100 % | 0 % | Comme macro_1 (60e) |
| macro_4 | Macro 4 | 0 a 100 % | 0 % | Comme macro_1 (61e) |
| macro_5 | Macro 5 | 0 a 100 % | 0 % | Comme macro_1 (62e) |
| macro_6 | Macro 6 | 0 a 100 % | 0 % | Comme macro_1 (63e) |
| macro_7 | Macro 7 | 0 a 100 % | 0 % | Comme macro_1 (64e) |
| macro_8 | Macro 8 | 0 a 100 % | 0 % | Comme macro_1 (65e) |

Les defauts de l'arpege, de la melodie et de `communes_basse` sont ceux d'une instance neuve depuis la 0.1.12 (retours
12, 13 et 15 de Fx du 04/12) ; le moteur, la recette et la ligne de commande gardent les leurs (1/16, gate 80 %,
ambitus 12, ornements 20 %). Un etat 0.1.3 et plus porte ses valeurs : il sonne pareil.

Hors facade : cinq boutons "Clip" a tirer vers une piste du DAW, un par role, a droite du nom du role dans le bandeau
des motifs (0.1.12 ; avant : "Glisser la basse", "Glisser les accords"... ; batterie sur le canal 10), qui deposent le cycle de ce role en fichier MIDI (joue avec le motif, comme la lecture : meme fonction
`compost::rythmer`, ou la ligne de la table pour une basse posee, l'arpege et la melodie ; nomme d'apres le role, la tonique, le
mode et les accords : `Compost-Accords-la-eolien-i-VI-III-VII.mid`), sur un chef comme sur un pupitre.

## Interface

Etat 0.1.43 (etapes BA1 a BA4, BB, BC, BD et BE de `paliers/CHAINE-7.md`, d'apres `paliers/PALIER-5.md` section 8). De haut en
bas, une seule fenetre : en-tete d'une ligne, macros (56 points), ligne Morceau et ligne Parties (chef), la partition sur
toute la largeur (la banque, la grille texte et les reglages d'une case flottent par-dessus), la palette d'accords (chef,
une rangee), le bandeau des voix et les reglages de la voix affichee. Etape BA4 (retour de Fx du 08/12 : plus dense,
lisible de loin, sans chevauchement) : la partition a environ 400 points a 100 % sur un chef (280 avant), interligne
jusqu'a 8 (12 pour une voix seule ou un pupitre).

- Retouches faites dans Live (etape BE, 0.1.40 ; regles retouche-clip, retouche-ligne, retouche-accords) : un clip MIDI
  (.mid) glisse sur la fenetre du chef (plugin ou application ; Ouvrir le prend aussi) est relu. Cadre orange au survol ;
  le clip que la fenetre vient d'exporter par Clip n'est pas repris. Ses notes vont a leur role : nom de la piste lu mot
  par mot ("Compost-Melodie-la-eolien-...", "Basse", "Voix 2"), sinon les canaux de la table des sorties (1 basse, 2
  accords, 3 arpege, 4 melodie, 5 nappe, 6 contrechant, 10 batterie) si le clip en joue plusieurs, sinon les Accords.
  Une ligne (basse, arpege, melodie, nappe, contrechant, batterie) joue les notes du premier tour du cycle telles
  quelles (ni calees, ni eclaircies, ni nuancees ; 512 notes au plus par role) ; les roles composes apres elle (le
  contrechant apres la melodie) et la critique se refont autour. Les accords : l'accord de chaque case du cycle est
  reconnu (sons ponderes par leur duree, basse de la piste Basse si elle est dans le clip, sinon etat fondamental),
  ecrit en chiffrage classique dans le mode et impose dans la case ; les sons de l'accord qui sonnent au debut de la
  case deviennent des notes imposees (voix 1 a 3, les plus hautes), sinon la note haute seule, sinon aucune. Le message
  dit ce qui a ete fait, dans la rangee des chiffrages ("Retouche : Melodie : 66 notes du clip"). Bouton "Annuler la
  retouche" en haut a gauche de la partition (revient a la piece d'avant : lignes, cases, notes imposees) ; plus tard il
  devient "Rendre les lignes" (les roles retouches rejouent les lignes composees). Une ligne ne vaut que pour un cycle de
  la meme longueur (un autre la laisse dormir). Gardees dans l'etat et dans chaque emplacement. Pupitre : le message
  renvoie au chef. Ligne de commande : `compost <recette.json> --retouche <clip.mid> [--role <role>]` ; recette : champ
  `retouches`.
- Application autonome (etape BC, 0.1.38) : `Compost` / `Compost.exe`, sans DAW. La meme fenetre, en chef seul (pas de
  Chef | Pupitre ni de bulle), et dessous une barre a la meme echelle : Transport (Lecture / Arret, barre d'espace ;
  l'arret revient au debut et coupe les notes), Position (mesure.temps), Tempo (30 a 300, defaut 120), Mesure (2/4,
  3/4, 4/4, 5/4, 6/8, 7/8, 12/8 ; defaut 4/4), Sortie MIDI (un port du systeme, chaque role sur son canal ; defaut
  Coupee), Carte son (pour l'Ecoute, le son interne), Exporter MIDI (le cycle, une piste par role pose et non muet,
  avec tempo et mesure). Premier lancement : Ecoute 80 % et "Tous les roles". Reglages, tempo, mesure et carte gardes
  dans `Droz/Compost.settings` (dossier de l'utilisateur), rien en ligne. Ligne de commande : `--exporter f.mid
  [--tempo n]`, `--capture f.png [--echelle e]`, `[--ouvrir] f.json | f.txt`.
- Fichiers de l'application (etape BD, 0.1.39) : intitule "Fichier" a droite de la barre, trois boutons. Ouvrir : une
  grille texte (.txt, une barre ou un retour a la ligne par mesure, comme le champ Grille) ou une recette (.json, format
  du moteur, `savoir/FORMAT.md`). Enregistrer : un menu, Recette (.json : les reglages du chef, le cycle, le tempo et la
  mesure du transport ; la ligne de commande la lit) ou Grille texte (.txt : le cycle joue). Exporter MIDI (BC). Glisser
  un .txt ou un .json sur la fenetre l'ouvre aussi (cadre orange pendant le survol) ; un .mid est relu (etape BE,
  ci-dessous). Les dialogues partent du dossier du dernier fichier. Une recette ouverte pose : tonique, mode, styles
  (poids ; l'etiquette seule a 100 %), sons, duree (demi-mesure ou non), rythme harmonique, motif, ornements, ternaire,
  groove, accents des accords, texture, energie (tension), graine, surprise, et le cycle de sa premiere section (accords
  imposes, "?" libre, ou "auto" et sa longueur) ; le transport prend son tempo et sa mesure. Ce que le chef ne porte pas
  (sections 2 et plus, modulation, emprunts, notes imposees, reglages des roles, partie de la forme, cadence, phrase,
  voix elastiques, autre nombre de voix, tempo hors de 30 a 300, mesure hors de la liste) est nomme dans un message, le
  reste s'applique ; une partie dont la Tonalite n'etait pas "Reglee" y revient (la recette donne le ton). Ses notes
  imposees reviennent sur les cases dont l'accord est ecrit. Refus (fichier illisible, champ faux, mode hors de la liste
  du plugin, accord illisible, cycle hors de 2 a 8) : rien ne change, le message nomme le champ ou le caractere.
  Enregistrer une recette : les durees et motifs propres a une case n'y sont pas (message ; la grille .txt garde les
  durees) ; une recette qui ne se relirait pas (2 accords par mesure en 3/4, ternaire en 6/8) n'est pas ecrite.
- Grille texte (etape BB, 0.1.37, regle `grille-texte`) : chef seulement. Etape CB (0.1.45, question 2 b de Fx) : le
  bouton "Grille" en haut a droite de la partition ouvre un panneau flottant dessous (titre, champ, une ligne d'aide ; le
  bouton devient "Fermer", Echap le referme aussi) ; les chiffrages restent visibles ; un refus remplace la ligne d'aide. Il montre le cycle joue en texte ("i VI | III VII | iv | V" : une barre par mesure, les accords d'une
  mesure se la partagent, "%" pour une mesure tenue ou rejouee), dans l'ecriture du reglage Chiffrage, et suit chaque
  changement (case, de, banque, duree) tant qu'on n'y tape pas. Entree : la grille devient le cycle (2 a 8 accords,
  chacun de 1/2, 1, 2 ou 4 mesures ; "." tient l'accord d'avant, "%" repete la mesure, "?" laisse la case libre ; chaque
  accord ecrit devient une case imposee, sa duree "comme la progression" quand c'est celle du reglage Duree, sinon la
  sienne ; le reglage Accords prend leur nombre). Refusee : rien ne change, le curseur va au caractere fautif et le
  message ("Grille refusee : caractere 5 (mesure 2) : ...") s'ecrit a droite du champ. Echap : revenir au cycle joue.
  Ecriture classique ou moderne lue toutes deux (celle du reglage d'abord). Pas un reglage : rien dans l'etat (les cases
  et durees qu'elle pose y sont deja). Entree sur la grille telle qu'elle joue ne pose rien (les cases libres le
  restent) ; quitter le champ sans Entree le ramene au cycle joue (sauf apres un refus) ; un retour a la ligne colle
  devient une barre. Limites : les retards ("V4-3") ne se posent pas en case (refuses avec le message, la recette et la
  ligne de commande les lisent) ; poser une grille efface les cases gardees au-dela du nouveau cycle ; un cycle d'un
  nombre impair de demi-mesures s'affiche avec sa derniere mesure completee par l'accord d'avant (le poser l'allonge
  d'une demi-mesure) ; dans une partie qui module, la grille montre et pose les accords de passage, lus dans le mode de
  la partie.

- Ligne MORCEAU (etape BA3, 0.1.36) : titre a gauche avec une fleche ; un clic le replie en une ligne (resume : tonalite,
  grille, forme, partie jouee ; garde dans l'etat, `morceau_replie`, absent = deplie). Deplie : Tonalite (tonique et mode
  sous un seul intitule), Progression (bouton a la largeur de la grille jouee, fleche vers le bas : ouvre la banque),
  Banque principale (etape CE2, 0.1.46 : le curseur Presets de BA3 change de role ; un cran par preset principal, "n / N
  nom" a cote, voir "Banque principale" plus bas ; la progression se choisit dans la banque des progressions, le reglage
  `rang` de l'hote reste, sans curseur), le de ; a droite, la tonalite de la partie et son Passage (etape AI). Chaque intitule au-dessus de son controle.
- Ligne PARTIES (BA3) : titre a gauche, la Forme juste a gauche des cases de parties, chaque case a la largeur de son nom
  (texte de 13 ; si toutes ne tiennent pas, elles se partagent la place au prorata et passent en 11), Energie de cette
  partie en cases, Enchainer a droite.
- Banque en panneau flottant (BA3) : a droite par-dessus la partition, sur toute sa hauteur, ouverte par Progression, un
  clic ailleurs la ferme (la partition ne bouge pas). Styles en pastilles a la largeur de leur nom (allumee : claire ;
  eteinte : grise et barree ; jamais d'orange), recherche, "Fonctions : toutes" (ex "Toutes les familles"), liste d'une
  ligne par grille : n, grille, fonctions, Part avec une barre relative a la plus courante.
- Reglages d'une case en panneau flottant (BA3) : sous le chiffrage de la case ouverte, par-dessus la partition (Duree de
  cet accord, Motif de cet accord, Ou taper, x) ; rien ne bouge dessous ; ferme avec la case.
- Palette d'accords toujours depliee (BA3) : "PALETTE D'ACCORDS" (ou "Case n" et ses suggestions), puis "Dans la gamme ·
  <tonique> <mode>" et "Hors gamme · dominantes secondaires et emprunts", chacun au-dessus de ses accords.
- Bandeau des voix (BA3) : titre "NOM · jeu" sur une ligne (le nom de la voix finit par "..." s'il manque de place) ;
  curseurs de motif crantes (un trait par choix) dans la couleur de la voix ; les sept menus a la meme largeur, valeur en
  12, terminee par "..." si elle ne tient pas (nom complet dans le menu et l'aide).
- Pupitre (BA3) : le cadre de la fenetre dans la couleur de sa voix ; "PUPITRE" puis "Pupitre de <voix> · suit le chef ·
  <tonalite>" (la voix dans sa couleur) a la place des lignes Morceau et Parties ; sa portee ouverte, sa colonne de motif
  et ses reglages ; ni banque ni palette.

- Partition classique (etape BA2, 0.1.35 ; `paliers/PALIER-5.md` section 8) : chaque note prend la figure de sa duree
  (ronde, blanche, noire, croche, double croche, pointees ; jusqu'a une noire d'une attaque a la suivante, l'ecart entre
  les deux, au-dela la duree qui sonne ; au-dela de la ronde, une ronde), hampes (en haut sous la ligne du milieu, une
  hampe par attaque), crochets, ligatures des croches et doubles d'un meme temps ; cle de sol ou de fa, armure du mode,
  chiffre de mesure de l'hote (4/4 sans hote) ; batterie : cle de batterie, une hampe par frappe, ligature par temps. La
  place garde la date (les notes restent a leur moment). Fond Noir par defaut, Papier en option (Preferences,
  "Partition" ; garde dans l'etat, `partition_papier`). Les notes de chaque voix restent dans sa rangee (decoupe).
- Voix (etape BA2) : ordre par registre, l'aigu en haut (Melodie, Contrechant, Arpege, Accords, Nappe, Basse, puis
  Batterie), le meme pour les portees, le bandeau des voix et le menu Joue. Une couleur par voix, la meme partout (point
  et nom de la portee, notes, titre de sa colonne de motif) : Accords bleu ciel, Basse violet, Arpege turquoise, Melodie
  jaune, Nappe vert, Contrechant lavande, Batterie rose (couleurs de pistes de droz::ui ; plus sombres sur papier).
  Devant chaque nom : la croix qui retire la voix (chef) ; apres : M (muet, plein orange quand muet) et S (solo : elle
  seule sonne, les autres voix posees passent en muet ; reclic : toutes rejouent). "+ Ajouter une voix" sous la derniere.
  Le bouton Clip au bout de chaque portee (ouverte ou repliee), plus dans le bandeau des voix. Sur un chef, clic sur le
  nom d'une voix (ou une voix repliee) : elle seule, en grand, les autres repliees ; une autre : y passer ; reclic : tout
  deplier (vue, pas gardee). Interligne de 6 points au plus : les signes ne grandissent pas avec la place.
- En-tete d'une ligne (etape BA1, 0.1.34 ; `paliers/PALIER-5.md` section 8, annotations de Fx) : le second bandeau
  disparait. Logo Droz a gauche et COMPOST au centre (charte, `drawHeader`, sans la version ; etape CE2 : le titre est le
  bouton de la banque principale, meme police) ; a gauche du titre
  "Instance" (Chef | Pupitre en cases, avec une bulle blanche du nombre de pupitres relies au chef, chef comme pupitre)
  et "Joue" (menu : les roles, puis "Tous les roles", qui est le reglage `sortie` : plus de controle Sortie a part) ; a
  droite "Changements" (Direct | Mesure | Cycle, le reglage `redemarrage`), "Taille %" (etape CB : un menu 50, 67, 75, 85,
  100, 125, 150, 200 % ; le coin regle entre les paliers, le menu montre alors le pourcentage), "Ecoute" (casque et petit curseur, la valeur en bulle),
  puis la roue crantee des Preferences (etape CB : pleine, 8 dents ; elle rappelait un soleil). Lecture, tempo et pupitres vus ne sont plus dans l'en-tete (Live les montre ; le pied
  garde l'etat). Intitules en Hanken 11, centres au-dessus de leur controle ; tous les controles de 24 points.
- Banque principale (etape CE2, 0.1.46 ; `paliers/CHAINE-8.md` R4, `paliers/CADRAGE-BANQUE.md`) : le titre au centre de
  l'en-tete (capitales 15, 200 points de large, une petite fleche ; il se resserre jusqu'a 70 % pour un nom long) nomme le
  preset principal pose ("COMPOST" sans preset, et toujours sur un pupitre, sans menu). Un clic ouvre le grand menu : une
  colonne par famille (Savant ; Chanson et guitares ; Blues, jazz, soul, hip-hop ; Caraibes et Amerique latine ;
  Electronique), les presets du plus lent au plus rapide avec leur tempo conseille (et la mesure si ce n'est pas 4/4), le
  preset pose coche. Le curseur "Banque principale" de la ligne Morceau les parcourt : 45 crans, par tempo croissant (a
  tempo egal : l'ordre du grand menu ; reponse 2 b de Fx), double-clic : le premier ; le cran se pose quand on lache le
  curseur (clavier, molette : tout de suite). Un preset principal (repertoire `recettes/banque/repertoire.json`, embarque
  a part de la base, reponse 5 a) pose sur le chef, comme des gestes : la forme (la premiere partie devient la partie
  jouee ; les autres parties sont videes et reprennent le preset a leur premiere visite), les poids (son style a 100 %,
  les autres a 0), tonique, mode, sons, duree d'un accord, motif des accords, jeu de basse, arpege (ordre, vitesse),
  densite de la melodie, jeu du contrechant, motif de la nappe, patron de batterie, ternaire et groove ; tout autre
  reglage du morceau (ceux que range une partie : graine, texture, octaves de l'arpege...) reprend son defaut ; cases,
  notes imposees et retouches sont oubliees ; les voix coupees (muets), puis sa grille, lue en classique quel que soit
  le Chiffrage affiche (cases imposees). Le meme preset donne donc le meme morceau, quoi qu'il y ait eu avant (teste). Pas
  d'annulation : reposer un preset efface les parties composees (cadenas en CD). Le curseur ne repose pas le preset deja
  pose (le grand menu le peut, pour revenir a son etat de depart) ; la molette ne le tourne pas. Le tempo et la
  mesure sont conseilles (l'hote garde les siens). Garde dans l'etat (`principal`, identifiant stable "banque-..." ;
  inconnu ou absent : aucun) ; un preset d'usine ou de l'utilisateur "tous les roles" l'efface (un preset sauve n'emporte
  pas le principal), un preset d'un role non ; poser un principal efface le nom du menu Preset. 45 presets, trois par esthetique (reponse
  1 c) ; salsa avec le patron bossa en attendant un patron de salsa (reponse 3 b, dit dans le repertoire) ; psytrance,
  Goa et dark psy en mineur+ (`fx-mineur-plus`, reponse 4 b). Blues en 7 accords (le cycle en tient 8 au plus : sans le
  IV de la mesure 2). Pas encore : cadenas par role (CD), "(modifie)" quand on touche un reglage apres (CD).
- Presets (etape BF, 0.1.41 ; palier 6, `paliers/CHAINE-7.md` question 4 a) : dans l'en-tete, entre "Joue" (150 points, 136 depuis CE2) et le titre,
  le menu "Preset" (bouton au nom du dernier preset rappele ou sauve, "Aucun" sinon ; le nom est garde avec le morceau).
  Le menu : "Usine" (sous-menu "Un par style" : Pop rock, Jazz, Blues, Latin et Bresil, Folk et country, Soul et funk,
  Classique, Electro, Hip-hop, Reggae, Metal, Punk, un par etiquette de style de la banque), "Mes presets" (les fichiers
  du dossier, tries par nom ; la portee entre parentheses si c'est un role), puis "Sauver...", "Renommer << nom >>..."
  (preset de l'utilisateur courant seulement) et "Ouvrir le dossier des presets". Sauver et Renommer ouvrent un panneau
  flottant sous le bouton : Nom (Entree : valider, Echap : fermer), "Garde" (Tous les roles | le role affiche ; un
  pupitre : le role seul), Sauver (ou Renommer) et Fermer, et le message d'un refus. Un nom qui existe : le bouton devient
  "Remplacer", un second clic ecrase. Preset "tous les roles" : le morceau entier (reglages, cases, notes imposees et
  retouches, parties et emplacements, macros), sans ce qui tient a l'instance (Chef ou Pupitre, role joue, Tous les roles,
  Ecoute, port MIDI, taille, vues). Preset d'un role : ses reglages (ceux que montre son pupitre), poses comme des gestes
  (un pupitre les renvoie au chef ; tonalite, cases et autres roles ne bougent pas). Fichiers : `<nom>.compost` (XML,
  `COMPOST_PRESET` version_preset 1, nom, portee "tous" ou "basse"... "contrechant", version du plugin) dans
  Documents/Droz/Compost/Presets ; partager = copier le fichier dans ce dossier. Preset d'usine : les reglages d'une
  instance neuve, le style seul allume (100 %, les autres 0), tonalite, motif, jeu de basse, patron de batterie et
  densite propres au style (Questions ouvertes, 16), cases libres, forme Boucle ; macros de l'instance gardees.
- Preferences (etape BA1) : la roue ouvre un panneau flottant sous elle, par-dessus la page (rien ne bouge) ; titre
  "Preferences · v<version>" ; dedans, chacun avec son intitule au-dessus : Assigner (mode Assigner), Port MIDI,
  OSC (VJ, lumiere) et Adresse OSC (etape BG), Chiffrage, Critique, et sur un chef Croches et Groove (toute la piste),
  puis Accordage (chef) et Sortie micro-tonale (etape BH). Un clic ailleurs dans la page le ferme.
- Micro-tonalite (etape BH, sortie 0.1.44 ; palier 6, regle `accordage-micro`) : "Accordage" (chef, toute la piste ; parametre
  `accordage`) = Tempere (defaut), 19 pas egaux, 31 pas egaux, Juste. La musique ne change pas (memes notes, memes
  accords) ; chaque note sonne a la hauteur que l'accordage donne a son degre au-dessus de la tonique de la partie (degre
  du mode, sinon 1 b2 2 b3 3 4 #4 5 b6 6 b7 7) : 19 pas (do# sous reb), 31 pas (proche du mesotonique), juste a 5
  limites (tierces 5/4 et 6/5 ; la quinte du ii est courte de 22 cents). Les pupitres suivent le chef (l'accordage et
  la table des ecarts voyagent avec la table). "Sortie micro-tonale" (chaque instance ; parametre `micro_sortie`, jamais
  dans un preset) = MPE (defaut : une note par canal membre 2 a 16, molette +/-48 avant le note-on, zone basse annoncee
  par RPN 6 = 15 et RPN 0 = 48 ; CC et programme sur le canal maitre 1 ; batterie inchangee sur 10) ou Molette par canal
  (la note garde le canal de son role, la molette +/-2 du canal prend son ecart ; juste pour une ligne, des notes tenues
  ensemble jouent au plus pres et la ligne d'etat les compte). Sous un accordage, la glissade de la melodie (AM) se coupe
  et la ligne d'etat le dit ("accordage juste en MPE ; glissade de la melodie coupee"). L'Ecoute joue accorde. Export
  du moteur : `export.accordage` de la recette, `--accordage` de la ligne de commande, messages MTS en tete du fichier
  MIDI. Le clip glisse reste tempere (Questions ouvertes, 18).
- Sortie OSC vers VJ et lumiere (etape BG, 0.1.42 ; palier 6, `paliers/CHAINE-7.md`) : dans les Preferences, "OSC (VJ,
  lumiere)" = menu Coupe / Allume (defaut Coupe) et bouton "Essai" (actif quand c'est allume : envoie `/compost/essai`
  "Compost") ; dessous, "Adresse OSC (hote:port)", champ de texte (defaut `127.0.0.1:9000` ; Entree ou sortie du champ :
  validee, une adresse illisible est refusee et l'ancienne revient ; Echap : l'ancienne ; double-clic : le defaut). Allume,
  la ligne d'etat dit "OSC vers <adresse>". Propre a l'instance, garde dans son etat (`osc_actif`, `osc_adresse`, pas des
  parametres de l'hote), jamais dans un preset. Messages OSC 1.0 en UDP, un paquet par message (`docs/OSC.md`) :
  `/compost/transport i` (1 depart, 0 arret), `/compost/position iif` (mesure, temps, BPM ; a chaque temps, unite du
  denominateur, mesures depuis le debut du morceau de l'hote), `/compost/accord ssfi` (chiffrage, fonction T S D Tx ou
  vide, tension 0 a 1, case du cycle ; a chaque accord qui commence), `/compost/<role>/note ii` (hauteur, velocite, 0 =
  fin ; roles basse, accords, arpege, melodie, nappe, contrechant, batterie, par le canal de sortie). Transport, temps et
  accords : le chef seul ; les notes : chaque instance, ce qu'elle joue. Fonction : theorie
  du style, sinon Quinn ; tension : la courbe de la piece (meme sans le reglage Tension). Recepteur de test :
  `outils/osc/recepteur.py`.
- Mode Assigner (etape BA1 ; point 15 des retours sur la 0.1.5 ; regle `assigner`, Questions ouvertes) : un bandeau sous
  l'en-tete, "ASSIGNER" en orange et la consigne ("1. Clique un reglage : il va a la Macro n, qui prend son nom. 2. Dans
  Live, MIDI Map (Ctrl+M) : clique Macro n du plugin, tourne un potard ou frappe un pad."), "Termine" a droite. Les
  macros passent sur la page Libre ; la premiere macro libre apprend (le prochain geste sur un reglage lui va, sur toute
  sa plage), puis la suivante ; plus de macro libre : la consigne le dit. Le controleur se relie a la macro dans l'hote
  (les reglages `macro_1` a `macro_8` sont stables), pas dans le plugin.
- Curseurs a cases (etape BA1) : un curseur a crans dont les options tiennent cote a cote dans sa place devient une
  rangee de cases jointives (la choisie sur fond de filet, texte clair, soulignee d'orange) ; sinon il garde son curseur
  et ses options dessous (reglages des roles trop etroits, repris en BA3). Les intitules sont centres au-dessus partout.
- Menus (etape BA1) : un menu de plus de 10 choix s'ouvre en colonnes (une par dizaine, 6 au plus, remplies colonne par
  colonne : motifs, jeux de basse, rythmes, modes, formes) ; chaque menu garde sa fleche (droz::ui).
- Contrechant (etape AO, 0.1.33) : sa portee juste sous celle de la Melodie (retiree par "x", remise par "+ Ajouter un
  role") ; sa colonne dans le bandeau des motifs (Contrechant : jeu, curseur et menu, et son Clip) ; ses reglages en
  facade : Place, Contraire ; ses voyants du critique sur sa portee. "Contrechant" dans le menu "joue" de l'en-tete. Les
  sept colonnes du bandeau des motifs sont plus etroites (six avant ; titres coupes, a reprendre avec l'epuration).
- Nappe (etape AN, 0.1.32) : sa portee juste sous celle des Accords (retiree par "x", remise par "+ Ajouter un role") ;
  sa colonne dans le bandeau des motifs (Nappe : motif, curseur et menu, et son Clip) ; ses reglages en facade : Voix,
  Ouverture, Place. "Nappe" dans le menu "joue" de l'en-tete. Les six colonnes du bandeau des motifs sont plus etroites
  (cinq avant).
- Lettres de la forme (etape AM, 0.1.31 ; regle `melodie-forme-lettres`) : au-dessus de la portee de la melodie (et de
  ses noms de notes), une bande de 14 points : au debut de chaque phrase un filet et A, ou A' pour la seconde phrase
  d'une paire de meme longueur (elle reprend la premiere) ; au debut de chaque part de la Forme (ab, aaba, abac,
  Periode, Sentence) sa lettre en minuscule italique (a, b, c ; la continuation d'une sentence : b). Egale et Melangee :
  les lettres des phrases seules. On ecrit ce qui s'entend : une part qui ne joue pas (phrase trop courte, aaba sur 4
  mesures donne a a b) n'est pas ecrite. Une lettre qui ne tient pas avant la suivante est sautee. Chef et pupitre.

- Critique visible (etape AJ, 0.1.28 ; regles `critique-piece`, `critique-voyants`) : le chef range dans la table, au
  plus 48, les remarques du critique sur ce qui joue : Accords (conduite des voix : quintes et octaves paralleles,
  croisements, ecarts...), Basse (la ligne posee contre les voix d'accord), Melodie (contre la basse ; contre les
  accords : doublure, croisement, seconde, densite). Une par regle, par case et par role. Sur la partition, un voyant
  discret en haut a droite de la case, sur la portee du role (plein : erreur ; cercle : avertissement ; sur le filet
  d'une portee repliee d'un pupitre). Au survol : la case et son accord, chaque remarque, sa regle, son niveau de savoir
  (prouve, convention, imaginaire perso, avec la lettre P, C, I) et sa source (coupee a 240 caracteres). Rien n'est
  corrige d'office : la reparation se demande a Claude (outil MCP `critiquer_composition`). Reglage Critique (bandeau
  superieur) : Masquee, plus rien.
- Messages de controle (etape AK, 0.1.29) : derriere "Plus" de chaque role ton, un bouton "Regler" (une demi-colonne, a
  la fin des reglages avances, libelle "Messages") ; un clic montre Courbe CC, CC et Ducking du role a la place des autres
  reglages avances, "Retour" les rend (la rangee ne grandit pas : Melodie et Arpege tiennent sur la leur). La basse a
  donc maintenant un "Plus". La batterie n'a pas ce bouton (elle est la source du ducking). Vue non gardee dans l'etat.
  Partition : quand deux rangees de reglages s'ouvrent sur un chef, la portee de batterie peut descendre a 56 points
  (68 avant), lignes a 10 points d'ecart au plus serre.
- Taille (retours 1 du 03/12 et du 04/12) : la page est dessinee a 1100 x 880 (780 avant 0.1.13 : la forme, la
  tonalite et la banque prennent leur place sans tasser la partition) et mise a l'echelle de la fenetre,
  rapport fixe. Taille dans l'en-tete (0.1.45, etape CB) : menu 50, 67, 75, 85, 100, 125, 150, 200 % ; coin en bas a droite
  entre 50 % et 200 % (le menu dit alors le pourcentage). Taille gardee dans l'etat ; une taille gardee par les 0.1.6 a 0.1.12 (1100 x 780)
  garde son echelle ; une taille d'avant 0.1.6 (autre rapport) s'ouvre a 100 %. Textes du plugin : 12 points au moins a 100 % (etiquettes en capitales 11, noms des notes
  13, noms des portees 15, chiffrages 17 ; le pied et les boutons viennent de droz::ui, 10 et 11 ; depuis 0.1.20 : libelles en Hanken 12, titres en capitales 12).
  Etape CB (0.1.45, P1 de Fx) : menus, cases et listes en Hanken 14, intitules en 13 (capitales 13), boutons en capitales 12
  (11 puis 10 si le texte ne tient pas, jamais coupe), chiffrages du haut en 21 gras sur une rangee de 36 ; plus aucun
  nom de note sur une portee (P3 : le survol et le selecteur les donnent).
- Zoom de la partition (etape CB, 0.1.45, R10 de Fx) : la partition seule, independant de la Taille. "-", "+" (x 1,25) et
  "Ajuster" en haut a gauche de la partition (chef et pupitre) ; Ctrl + molette zoome autour du pointeur (Ctrl + Maj : les
  mesures seules, Ctrl + Alt : la hauteur seule) ; de 100 % a 400 % dans chaque sens. Zoome, la molette fait defiler les
  portees (sous la rangee des chiffrages, qui reste) et Maj + molette les mesures (sous les cles, l'armure et le chiffre
  de mesure, qui restent) ; le defilement est borne ; une voix sortie de la vue cache ses boutons ; rien n'est cliquable
  hors de la vue. Garde dans l'etat (`zoom_partition_h`, `zoom_partition_v` ; absent ou illisible : 100 %), pas dans les
  presets (une vue de l'instance). Le defilement n'est pas garde.
- Hauteur des voix (etape CB, R9 de Fx) : toutes les voix ouvertes a la meme hauteur, batterie comprise ; un interligne
  commun, le plus grand qui laisse tenir chaque voix (plafond 8, 12 pour une voix seule) ; batterie : hampes des mains
  2 interlignes (2,5 avant), place reservee 3 au-dessus et 1,5 dessous (3,5 et 2 avant), ecart de 4 a 10 sans depasser
  2,5 interlignes des autres voix ; test : 0 chevauchement de tetes.
- Tonalite et Passage de la partie (etape CB, question de Fx du 09/12) : grises expres, et le controle le dit. Tonalite
  grisee sur la partie principale (intitule "Tonalite : partie principale, elle donne le ton", info-bulle : choisir une
  autre partie) ; Passage grise tant que la partie ne change pas de ton (intitule "Passage (sans)", info-bulle).
- Bandeau des macros (0.1.14, retour 3 du 04/12 ; `src/Macros.h` ; etape BA1, 0.1.34), sur un chef comme sur un
  pupitre, 76 points de haut, ouvert par defaut : a gauche "MACROS" avec sa fleche (clic : replie en une ligne de 30
  points, "nom valeur" de chaque macro ; reclic : deplie ; vue non gardee dans l'etat) et le menu des pages (Jeu, Rythme,
  Melodie, Libre ; dernier article : "Retablir la page ..."), puis huit potards (`macro_1` a `macro_8`) sur 8 colonnes
  egales, chacun avec dessous le nom d'une ligne (12, gris ; la macro prend le nom de ce qu'on lui assigne, "Nom +1" a
  deux reglages ; "Macro n" sans reglage ; orange pendant l'apprentissage) et la valeur (13, clair ; rien sans reglage),
  a droite le de (sans texte) et la fleche de retour (annule le dernier tirage). Une instance neuve ouvre la page Libre
  (0.1.34 ; un etat relu garde sa page, un etat d'avant XM reste sur Jeu). Clic sur
  le nom d'une macro : son detail a la place des potards, "Macro 8 / Mouvement", "Assigner" (allume : le prochain
  controle touche sur la page s'ajoute, sur toute sa plage), "Fini", et une colonne par reglage (6 au plus) : son nom
  ("(hote)" quand l'hote le tient), "x" pour le retirer, curseurs Min et Max (double-clic : 0 et 100 %). Pages par
  defaut : Jeu (Commune -> Rare, Accords, Sons, Conduite des voix, Motif, Duree d'un accord, Notes communes, Tonique),
  Rythme (patron, remplissage, basse et kick, jeu et approche de basse, vitesse et gate d'arpege, Redemarrage), Melodie
  (densite, etendue, phrase, ornements, forme, notes de passage, silences, "Mouvement" = densite de melodie et
  vitesse d'arpege ; avant 0.1.18 : ordre, octaves et redemarrage d'arpege a la place de forme, passage, silences),
  Libre (vide). Assignations, plages, page courante et numero du tirage gardes dans l'etat (`MACROS`).
  Regles : une macro ecrit sur le fil de message (minuterie, 20 fois par seconde), jamais dans processBlock, et
  seulement quand elle bouge ; un reglage change par l'hote hors geste (automation) dans les 2 dernieres secondes n'est
  pas touche (l'hote gagne), un reglage qu'on tire non plus ; changer de page ne change aucun reglage ; au rechargement
  d'un Set, rien ne s'applique. Le de est seme (le n-ieme tirage donne toujours les memes valeurs) ; Annuler remet les
  macros et leurs reglages exactement (16 tirages, sur la meme page).
- Sous le bandeau, chef (0.1.13, retours 4 et 6 du 04/12) : la forme du morceau. Le menu "Forme du morceau" (les formes
  de la plus courante a la plus rare, celles des styles allumes d'abord), la bande des parties (une case par partie
  dans l'ordre de la forme : Intro, Couplet, Refrain... ; la partie jouee pleine en orange, les autres passages du meme
  emplacement cernes d'orange ; clic = la partie jouee ; info-bulle : son emplacement, pour le pad ; Boucle : "Partie 1"
  a "Partie 8"), et "Enchainer" (une case : allumee, en lecture, un filet sous la partie jouee avance avec le cycle).
  Remplace les 8 boutons d'Emplacement. Pupitre : "Pupitre de la basse : suit le chef. Tonalite : ...".
- Dessous, a gauche (chef) : Tonique et Mode sur leur ligne (le reglage `gamme`, menu par familles), puis la partition.
- Au centre, la partition d'orchestre (retour 7 du 04/12) : une portee par voix, par registre depuis 0.1.35 (voir
  "Partition classique" et "Voix" plus haut). Chaque portee montre ce que le role joue vraiment sur le cycle : chaque
  note a sa date, avec la figure de sa duree depuis 0.1.35 (notation proportionnelle de 0.1.11 a 0.1.34).
  Accords : les trois voix du haut jouees avec le motif (plaque : une attaque par case ; un motif rythme : chaque
  frappe). Basse : la ligne du jeu de basse, ou la voix grave avec le motif. Arpege, Melodie : leur ligne. Batterie :
  portee de batterie en notation standard (etape BA4, comme la maquette) : cinq lignes, chaque instrument a sa place
  d'usage (kick au 1er interligne, caisse claire au 3e, toms selon leur hauteur, ride, charley et crash au-dessus, charley
  au pied sous la portee), mains hampes en haut, pieds hampes en bas, ligatures par temps et par voix ; croix pour
  cymbales et charley, rond pour le charley ouvert, tete pleine pour les peaux, fantome plus petit ; les tetes se
  reduisent pour ne jamais se toucher (au plus fin : 2,2 points de rayon). Cle de sol ou de fa selon le registre du role,
  armature, alterations par mesure, lignes supplementaires, barres de mesure. Les portees se partagent la hauteur selon
  les notes les plus hautes et les plus basses de chacune, au meme interligne. Une portee peu dense (une attaque par
  case au plus) ecrit le nom de ses notes au-dessus (octaves a la francaise, La3 = 440 Hz).
- Chiffrage de chaque case au-dessus de la premiere portee, un carre orange devant un accord garde ; la case jouee
  cerclee d'orange sur toutes les portees, un trait orange suit la lecture, les notes qui sonnent passent en orange.
- A gauche de chaque portee : son nom (le role de la piste a une barre orange), un haut-parleur (muet du role : barre
  et eteint quand il est muet, la portee s'efface a 35 %) et, sur un chef, "x" qui retire la portee (le role devient
  muet, ses reglages sont gardes ; pas la derniere). "+ Ajouter un role" sous la derniere portee remet une portee
  retiree. Portees posees gardees dans l'etat (`portees`), montrees aussi par les pupitres.
- Role joue et role affiche (0.1.20, etape AB2, question 1 du 05/12, reponse de Fx : a). Le role JOUE par la piste
  (`partie`, ou `batterie` pour la Batterie ; barre orange sur sa portee et sur son nom en bas) se choisit dans
  l'en-tete, a droite du titre : le menu "joue" (Accords, Basse, Arpege, Melodie, Batterie ; sur un chef, un role sans
  portee y est grise). C'est le seul geste qui le change. Cliquer une portee ou son nom l'AFFICHE seulement (nom en
  clair, ses reglages dans le bandeau du bas), sur un chef comme sur un pupitre : on regle les autres parties depuis
  n'importe quelle instance (un pupitre renvoie au chef ce qu'on y change). Le double-clic sur un nom (0.1.19,
  provisoire) et le menu des roles du pupitre ne changent plus rien. Clic dans une case : on entend son accord et, sur un
  chef, elle devient la case du selecteur ; clic sur un chiffrage : la meme chose ; clic sur une tete de note : on
  l'entend seule.
- Pupitre (0.1.20, etape AB2, question 2 du 05/12 : a, avec la nuance de Fx) : la portee affichee est ouverte (au debut,
  celle du role qu'il joue), les autres portees du chef sont repliees en une ligne fine (26 points) avec leur nom, leur
  haut-parleur et un filet ; un clic sur une portee repliee l'ouvre (et replie l'autre) et montre ses reglages. Ni "x"
  ni "+".
- Curseurs a crans (retour 7) : tout reglage de 5 options au plus (mode, role, sons, duree, conduite des voix, sortie,
  chiffrage, notes communes, octaves et redemarrage de l'arpege) : toutes les options ecrites
  sous le curseur, la courante en clair, un clic sur une option la choisit, double-clic = defaut. Au-dela (accords,
  motif, gamme, jeux de basse, ordre et vitesse d'arpege, ambitus, phrase) : menus.
- (Avant BA3 ; depuis 0.1.36 : banque flottante, Presets sur la ligne Morceau, voir plus haut.) A droite (chef seulement), de la forme jusqu'au selecteur : la banque "Progressions" (0.1.13, retours 4 et 5 du 03/12,
  6 du 04/12). En haut, les 12 etiquettes de style (Pop rock, Jazz, Blues, Latin, Folk, Soul funk, Classique, Electro,
  Hip-hop, Reggae, Metal, Punk) : chacune est un poids `poids_...` (allumee = 100 %, un clic l'eteint, 0 %) ; plusieurs
  se melangent a parts egales ; aucune = tous les styles. Elles remplacent "Style" et "Un peu de" et classent la liste ;
  ce ne sont pas des portes. Puis la liste : les 500 progressions les plus communes du melange pour les reglages du
  chef (la liste du navigateur du moteur, etape U), une ligne chacune (rang, chiffrage en grand, part du style,
  etiquette de style et score, familles de fonctions en petit), avec au-dessus la recherche rapide (taper des accords,
  "ii V" : les progressions qui les jouent a la suite, le dernier pouvant etre le debut d'un chiffrage, ecriture
  classique ou moderne, majuscules comptees ; Echap vide) et le filtre par famille (garde dans l'etat). Le filtre par
  style d'avant n'a plus de menu : un etat qui le porte le montre ("Style Jazz seulement x", un clic l'enleve). En bas,
  Commune -> Rare (`rang`, mappable) et le de (tire une autre graine de 1 a 9999 ; la graine reste un parametre de
  l'hote, hors facade). Glisser Commune -> Rare remet la graine a 0. La ligne
  jouee est en orange ; jouee hors de la liste : "Jouee : hors de la liste (plus rare)". Un seul geste (retour 10) :
  clic = on entend la progression (0,6 s par accord) et elle est a l'essai ; reclic sur la meme ligne (ou Entree) = elle
  est gardee (accords enregistres, Commune -> Rare pose sur elle). Plus de bouton "Choisir" ni de double-clic a part.
- Notes MIDI entrantes (retour 11, volet 2) : une note jouee au clavier vers le plugin s'affiche sur la portee, en gris
  clair, au bout de la case jouee (la premiere a l'arret), le temps qu'elle sonne, sur la portee du role de la piste
  (la premiere portee a hauteurs pour une piste Batterie) ; orthographe simple dans l'armature. Elle n'est pas renvoyee en sortie.
- Ecoute au clic : un clic sur une tete de note fait entendre cette note seule ; un clic ailleurs dans une case (chef
  comme pupitre) fait entendre son accord. Une seconde, sur la sortie MIDI et dans l'Ecoute, a l'arret comme en
  lecture, memes voix, canaux et velocites que la lecture ; une note deja jouee par la lecture n'est ni rejouee ni
  coupee ; un nouveau clic arrete l'ecoute precedente.
- Palette d'accords (etape BA4) : une rangee de 52 points sous la partition : "Palette d'accords" a gauche, les 7
  accords du mode puis les emprunts, chacun sous son intitule. Les suggestions d'une case (8 cartes au plus, chiffrage,
  pourcentage, filet) et son etat passent dans le panneau flottant de la case, au-dessus de la duree, du motif et de la
  saisie. Ce qui suit decrit l'etat d'avant pour le reste (gestes, glisser, essayer, garder) :
- Selecteur d'accords (0.1.12, retour 8 du 04/12) : un bandeau sous la partition et la liste, toujours la sur un chef,
  a hauteur fixe (102 points : rien ne saute quand on choisit une case). Trois rangees. La premiere : "Case n" et ses
  suggestions (8 cartes au plus, chiffrage, pourcentage et filet de probabilite), puis l'etat de la case ("Libre : VII.
  Clic : essayer ; reclic : garder.") et "x" qui la lache. La deuxieme : les 7 accords du mode a place fixe (grises si
  le moteur ne peut pas les poser la), puis les emprunts (16 au plus, sur deux rangees). La troisieme : "Ou taper", la
  saisie d'un chiffrage. Sans case choisie : "Accords a glisser", la palette du mode et des emprunts ; un clic fait
  entendre l'accord et ne pose rien. Glisser un accord (suggestion, mode ou emprunt) sur une case de la partition le
  pose : on l'entend au depart, une carte suit la souris, la case visee prend un cadre clair, et au lacher l'accord y
  est garde et la case devient la case choisie ; un accord illisible : la case reste libre, le bandeau le dit. Le geste
  unique reste (retour 10) : clic = on entend l'accord, il est a l'essai (cadre clair) ; reclic = il est garde (fixe a
  la case, allume) ; clic sur l'accord garde = la case est liberee. Un chiffrage tape s'impose par Entree (lu dans
  l'ecriture affichee, l'autre en repli) ; Entree sans texte garde l'accord a l'essai ; Echap lache la case.
  Rafraichissement sans clignotement : a un changement de case, de gamme, de sons, de longueur, de tonique,
  d'emplacement ou de chiffrage, les boutons du mode et des emprunts restent en place (seul leur etat change, ils ne
  sont refaits que si leur liste change) et les suggestions d'avant restent affichees, attenuees et pas cliquables,
  jusqu'a l'arrivee des nouvelles (calculees hors du fil de l'interface).
- Bandeau du bas, reserve aux motifs (0.1.12, retours 9 et 10 du 04/12). Chef, premiere rangee : une colonne par role,
  dans l'ordre des portees, toutes au meme niveau : le nom ("Accords : motif", "Basse : jeu", "Arpege : ordre",
  "Melodie : densite", "Batterie : patron" ; celui du role affiche en clair, celui du role joue avec sa barre orange ;
  un clic sur le nom l'affiche, comme sur sa portee), le bouton "Clip" du role, un curseur qui passe d'un motif au
  suivant, et dessous un menu qui dit le motif en clair et le range par categories. Curseur des accords et de la
  batterie : tous les motifs (tous les patrons) du plus simple au plus dense, familles confondues (attaques par mesure ;
  choix fait) ; le menu, lui, range par familles (par styles pour la batterie). Basse, arpege, melodie : les valeurs du
  reglage dans leur ordre ; menus a intitules (basse : avec les accords, notes longues, pulsation, ligne ; arpege : une
  direction, aller-retour, vers le centre ou les bords, autour d'une note, figures). Seconde rangee (0.1.20, etape AB2,
  PALIER-5.md 3.2 et 3.4) : les reglages du role affiche, sur la grille des cinq colonnes du dessus coupees en deux
  demi-colonnes. La premiere porte le nom du role (capitales 12) et le bouton "Plus" ; les reglages en facade suivent,
  quatre au plus ; "Plus" (devenu "Moins") ouvre une rangee dessous avec les reglages avances, sur les memes lignes
  verticales (le bandeau grandit de 58 points, pris a la partition et au selecteur). Ouvert ou ferme, c'est garde pour
  chaque role dans l'etat (`plus_ouverts`, bit r = role r ; absent ou illisible : tout replie). Rien ne disparait : un
  reglage replie garde sa valeur, ses automations et ses macros. En facade / derriere "Plus" : Accords : (chef) Accords,
  Duree, Sons, puis Conduite des voix et sa phrase ("Chaque voix a son chemin, comme un choeur." ou "Les voix bougent
  ensemble, comme un pad ou un power chord.", retour 11) / Gate, Notes communes, Rythme harmonique (chef, etape AD). Basse : Basse : approche, Notes
  communes de la basse / (rien, pas de bouton). Arpege : Vitesse, Octaves, Gate / Redemarrage. Melodie : Etendue (en
  notes), Phrase, Forme, Notes de passage / Ornements, Silences, Notes repetees, Glide. Batterie : Vitesse,
  Remplissage / Basse et kick. Pupitre : meme bandeau, la colonne du motif du role affiche seule au-dessus (le cycle,
  Accords, Duree et Sons, ne se regle que sur le chef). Plus de cadre "Cycle, roles et
  sortie" ni de panneau "Case n" a part. Les reglages des roles restent ceux du chef : le pupitre en garde un miroir, ce
  qu'on y change part au chef (comme un geste d'automation) et revient sur toutes les instances, dernier geste gagnant
  (`synchroniserRoles`, 20 fois par seconde ; muets et redemarrage compris ; choix fait : l'automation se fait sur le chef).
- Texte (0.1.20, etape AB2, PALIER-5.md 3.3, question 7 a appliquee avant la reponse) : titres de zone en capitales
  Lexend Exa 12 (noms des roles en bas, titres du selecteur) ; libelles des reglages en minuscules, Hanken Grotesk 12,
  gris ; plus de capitales de 11 points dans la fenetre (les pads des parties gardent les leurs, a trancher dimanche).
  Valeurs des menus : la taille de `droz::ui` (13), 14 demanderait une PR `commun:`.
- Info-bulle sur chaque controle ; double-clic sur un curseur = valeur par defaut. Couleurs, polices et controles de
  `droz::ui` seulement (le curseur a crans, le de, le haut-parleur des portees et le casque sont composes dans le plugin avec ses couleurs et polices :
  proposition de les verser a `droz::ui`, PR `commun:` a faire).

## Emplacements et saisie accord par accord

- Forme du morceau (0.1.13, PALIER-4.md 6) : `forme` nomme les 8 emplacements (planForme du moteur : une partie
  distincte par emplacement, dans l'ordre de premiere apparition ; Couplet-refrain avec pont : Intro 1, Couplet 2,
  Refrain 3, Pont 4, Outro 5) et donne la suite des parties. La partie jouee (rang dans la suite) suit l'emplacement :
  un pad qui choisit un emplacement joue la prochaine partie qui l'utilise. Enchainer : pendant la derniere case du
  cycle joue, le chef passe a l'emplacement de la partie suivante et compose ; ses tables portent "au cycle" : le fil
  audio (chef et pupitres) les prend au retour du cycle et les commence a leur premiere case (la grille des cases a
  alors son origine a cette date ; un depart ou un saut la remet au debut du morceau). choix fait : une partie dure un
  tour de son cycle.
- Emplacements : le parametre `emplacement` choisit une case parmi 8. Chacune range les reglages du chef (tonique,
  gamme, style, surprise, graine, accords, sons, duree, motif, texture, rang, et depuis 0.0.11 les poids des
  styles : sept, douze depuis 0.1.1 ; un emplacement d'avant met les cinq nouveaux a 0), les cases saisies du cycle et la
  progression choisie (ses accords). Changer
  d'emplacement remet ces reglages (vus par l'hote comme des gestes) ; tourner un reglage le range dans
  l'emplacement courant ; un emplacement jamais visite prend une copie des reglages du moment. Lu 20 fois par seconde
  sur le fil de message, jamais sur le fil audio ; la nouvelle table entre a la mesure suivante.
- Cases du cycle : chacune est imposee (un chiffrage classique lu dans la gamme, "V7") ou libre (donnee par la
  progression choisie). Une case au-dela de la longueur du cycle est gardee et revient si le cycle s'allonge.
- Duree et motif par case (0.1.15, etape Y ; PALIER-4.md 4.6) : chaque case a deux champs, rangés avec elle (etat et
  emplacements, `d0` a `d7` et `m0` a `m7`) : "Duree de cet accord" (comme le cycle, 1/2, 1, 2, 4 mesures) et "Motif de
  cet accord" (comme le role, ou un motif de la liste), dans le bandeau du selecteur quand une case est ouverte ; une
  case qui differe porte un coin creux en haut a droite de son chiffrage. Les accords ne changent pas (la progression
  est composee comme avant). Si les durees different, la table se decoupe en cases d'une unite, la plus petite duree du
  cycle : un accord en occupe plusieurs (sa boite sur la partition les couvre toutes), son motif se lit depuis son
  debut, sur toute sa duree, et il n'est pas rejoue au passage d'une case a la suivante ; basse, arpege, melodie et
  batterie se calculent sur cette grille (une basse tenue tient tout l'accord). Au plus 64 cases : au-dela (des
  demi-mesures et des accords de 4 mesures, total impair qui fait jouer le cycle deux fois), la composition est refusee
  avec un message et la table d'avant reste. Un etat d'avant 0.1.15 : tout "comme le cycle", "comme le role".
- Notes imposees (0.1.17, etape Z ; PALIER-4.md 4.7 volet 3 ; regle `voix-note-imposee`) : sur un chef, une tete de
  note de la portee Accords (les trois voix du haut) se glisse vers le haut ou le bas ; elle s'aimante sur le son de
  son accord le plus proche (on l'entend en passant, son nom s'ecrit a cote). Au lacher, la note est imposee a cette
  voix de cette case du cycle : le chef recompose, la conduite des voix se refait autour (seules les dispositions qui la
  portent restent candidates ; memes regles et meme cout pour le reste), a chaque passage de la case. Impossible (la
  basse, pas un son de l'accord, hors tessiture, aucune disposition sans croisement) : rien ne change et un message dit
  pourquoi, sous les chiffrages. Une note imposee est cerclee d'orange ; double-clic dessus : elle se libere ; "Annuler
  la note" (en haut a gauche de la partition) revient au changement d'avant (32 au plus, vide a un changement
  d'emplacement ou d'etat). Rangement par case avec l'accord sur lequel elle a ete posee (etat et emplacements, `n0` a
  `n7` et `ns0` a `ns7`) : un autre accord a cette case la laisse dormir (pas jouee, gardee), l'accord rendu la rend.
  Devenue impossible (un autre reglage), le chef compose sans les notes imposees et le pied le dit. Un pupitre n'impose
  rien (la portee Accords ne se glisse que sur un chef). Etat d'avant 0.1.17 : aucune note imposee.
- Progression choisie (0.0.10 ; DECISIONS.md, reponse 8) : son identite est la suite de ses accords. Elle est
  enregistree dans l'etat (enfant CHOIX) et dans chaque emplacement, et la recette les ecrit tous comme cases. Elle vaut
  pour ses reglages (gamme, poids des styles, sons, longueur, cases fixees, rang, graine) : l'un d'eux bouge, et le chef en
  choisit une autre au rang (dans la liste des cases fixees), qu'il enregistre. Fixer une case a l'accord qu'elle joue
  deja ne change rien d'autre. Un etat d'avant 0.0.10 redonne sa progression : le chef la recalcule une fois avec
  surprise, graine et le profil de son reglage "style" d'alors, puis l'enregistre par ses accords. Un etat 0.0.10 garde
  sa progression (ses accords) ; ses poids viennent de son ancien style. Sans liste (catalogue refuse : trop de
  combinaisons), le generateur au style mesure, avec la graine ; depuis 0.0.11 tous les styles ont une table et la
  liste se calcule dans tous les cas essayes.
- Suggestions (moteur, `compost::suggestions`) : pour une case, les accords de la gamme et les emprunts qu'on peut y
  poser, classes par probabilite dans le style, avec leur contenu d'information ; memes modele et contraintes que le
  generateur ; le selecteur d'accords les affiche en tete.

## Cas limites

- Reglage tourne vite ou automatise : une composition a la fois, la derniere demande gagne ; les reglages sont lus
  deux fois a 5 ms d'ecart avant de composer (un preset qui change tout ne donne pas un melange). Jamais de calcul
  sur le fil audio. Pire composition mesuree : environ 300 ms (8 accords, quatre sons).
- Micro-tonalite (etape BH) : la sortie accordee se fait en fin de bloc, dans un tampon reserve, sans allocation ni
  verrou (tables fixes de 64 notes). MPE : 15 canaux membres ; une 16e note tenue vole le canal de la plus ancienne (note
  coupee) ; note-off retrouve par canal et hauteur d'origine. Changement d'accordage ou de sortie, contournement, retour
  au tempere : ce qui sonne accorde s'arrete sur son canal de sortie et les molettes reviennent au centre. Etat d'avant
  0.1.44 : Tempere, MPE (rien ne change). Recette avec un accordage inconnu : refusee, le message nomme les connus.
- OSC (etape BG) : rien dans processBlock que des copies de taille fixe dans une file sans verrou (4095 evenements) ; un
  fil a part fait les paquets et les envoie a leur date ; file pleine : evenement perdu et compte. Adresse injoignable ou
  logiciel ferme : UDP, rien ne casse ni n'attend (la resolution d'un nom se fait sur le fil d'envoi). Export hors temps
  reel : aucun envoi. Etat d'avant 0.1.42 : coupe, adresse par defaut. Saut, boucle : le temps en cours repart au debut
  du bloc ; mesure et temps depuis le debut de la derniere mesure de l'hote s'il le donne. Messages envoyes par date
  croissante (dates d'un bloc jamais avant celles du bloc d'avant). Coupee en lecture : fin des notes allumees et arret
  partent ; allumee en lecture : depart puis accord en cours ; reprise sur place : l'accord n'est pas redit. Adresse en
  IPv4 (nom resolu au changement, puis toutes les 2 s s'il manque ; IPv6 refusee) ; introuvable : la ligne d'etat le
  dit. Pas de compensation de latence (comme le port MIDI).
- Preset (etape BF) : un preset d'une version d'avant se relit par la lecture tolerante de l'etat (conversions, reglage
  absent = son defaut) ; un reglage inconnu (version d'apres) est ignore ; un fichier qui n'est pas un preset, ou d'une
  portee inconnue, est refuse sans rien changer (et n'apparait pas dans la liste) ; plus de 4 Mo : ignore. Tous les roles
  sur un pupitre : refuse, nomme (le morceau vit dans le chef). Ecriture a cote puis a la place (jamais a moitie ecrit) ;
  nom vide ou deja pris : refus nomme ; point de tete retire, noms reserves de Windows (CON, NUL...) prefixes de "_".
  Un preset de role ecrit chaque choix aussi par son texte (une liste reordonnee plus tard le retrouve). Rappeler "tous
  les roles" passe par la lecture de l'etat : pas un geste pour l'hote (une automation armee peut l'enregistrer comme un
  saut), l'annulation des retouches et des notes est effacee. Rien dans processBlock ni sur le reseau.
- Composition impossible : pentatonique majeure ou mineure, triades, cycle impair (deux triades seulement, deux
  accords voisins doivent differer). La table d'avant reste ; sans table d'avant, rien a jouer (choix fait,
  `paliers/PALIER-2.md`).
- Langue de l'hote a virgule decimale : sans effet (lecture des nombres en "C" sur le fil du chef et au chargement
  de la base).
- Etat : `version_etat` 3 (cases saisies et 8 emplacements, en plus des parametres). Etat 2 : cases libres,
  emplacements vides. Etat 0.0.x : role Arpege ou Melodie devient Accords ; un reglage absent de l'etat prend sa
  valeur par defaut. Etat illisible : reglages courants gardes ; valeur d'emplacement hors bornes ou non finie :
  bornee ; chiffrage illisible : le chef garde la table d'avant et le dit. Les reglages et les cases suffisent a
  refaire la meme composition (meme graine, meme base) : aucune note n'est sauvee.
- Etat 6 (0.1.0 a 0.1.2) : `partie` prend la valeur de `role` ; les reglages des roles prennent leur defaut, la basse
  "Suivre le motif" : un Set 0.1.x rouvert sonne pareil (test : memes notes aux memes echantillons). Etat 7 depuis 0.1.3.
- Etat 7 sans les reglages de la melodie (0.1.3, 0.1.4) : ils prennent leur defaut, dans les parametres comme dans les
  emplacements, sans changer de version d'etat ; une piste Accords, Basse ou Arpege sonne pareil (test). Une piste
  qui etait en Melodie (muette jusqu'a 0.1.4) joue maintenant la melodie.
- Melodie impossible (mesure de l'hote plus courte que deux noires avec deux accords par mesure, ou refus du moteur) :
  elle se tait, le pied de la fenetre le dit ; accords, basse et arpege jouent.
- Ancien device Max for Live (Role sur le parametre 2, `role`) : `role` recopie dans `partie` (minuterie, 20 fois par
  seconde) ; le device regenere regle `partie` (parametre 33, valeur k / 3).
- Mesure de l'hote qui change : les lignes, en cases, suivent tout de suite la nouvelle duree de case ; le chef les
  recalcule sur la nouvelle grille (nombre de temps de la marchante). Mesure qui n'est pas un nombre entier de noires
  (7/8) : le moteur compte 4 temps, remis a l'echelle de la case de 3,5 noires.
- Automation de `role` (Set 0.1.x) : le fil audio la suit des le bloc suivant, aussi a l'export hors temps reel ; la
  minuterie recopie ensuite dans `partie`.
- Chiffrage saisi illisible dans la gamme : refuse a la saisie. Changer de gamme ensuite peut rendre un chiffrage
  hors du vocabulaire : le chef garde la table d'avant et affiche le message.
- Emplacement change pendant la lecture : nouvelle table a la mesure suivante, comme un reglage.
- Emplacement automatise et rendu hors ligne : lu 20 fois par seconde sur le fil de message, pas a l'echantillon ; un
  export plus rapide que le temps reel peut sauter un changement (comme les autres reglages du chef).
- Transport arrete, boucle, saut : note-off de tout ce qui sonne. Contournement : note-off de tout ; un chef
  contourne continue de diffuser sa table aux pupitres (seule sa propre sortie se tait).
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons : memes notes aux memes echantillons quelle que soit la taille de
  bloc (verifie a 32, 441 et 512).
- Mesure de l'hote : 2/4, 3/4, 4/4, 6/8... : une case par mesure de l'hote (4/4 si l'hote ne la donne pas). La
  signature compte aussi (etape AL) : un passage de 3/4 a 6/8 recompose sur l'autre grille et l'autre patron. Le cycle
  est compte depuis le debut du morceau avec la mesure courante : un changement de mesure en cours de morceau coupe
  tout et recale le cycle comme si toute la piste etait dans la nouvelle mesure (choix fait).
- Lecture lancee avant la premiere composition : silence jusqu'a la mesure qui suit l'arrivee de la table.
- Aucun chef dans le processus : un pupitre coupe ce qui sonne, se tait et l'affiche ("AUCUN chef vu").
- Plusieurs chefs : les pupitres suivent le premier declare (le pied l'affiche) ; s'il part ou passe pupitre, le
  suivant prend le relais en quelques dizaines de ms, sa table entre a la mesure suivante.

## Qualite attendue

Latence nulle, charge audio negligeable (une copie de table d'environ 1 ko au plus par bloc). Aucune allocation ni
verrou bloquant dans `processBlock`. Meme reglages, meme graine, meme base : meme table, quels que soient l'hote, la
langue ou la taille de bloc. La liste des progressions se calcule dans le fil du chef (jusqu'a 0,5 s), jamais sur le
fil audio ni sur celui de l'interface.

## Comment on verifie

Automatique (`tests/routage_tests.cpp`, `compost_routage`) : base embarquee = base du disque ; table du chef = ce que
donne la vraie ligne de commande pour la meme recette (six jeux de reglages) ; 700 combinaisons de mode, sons,
longueur et duree d'accord (refus attendus seulement la ou le moteur ne peut rien) ; refus qui garde la table d'avant ;
langue francaise ; aucune allocation dans `processBlock` pendant que de nouvelles tables arrivent ; conversion de
l'etat 0.0.x ; lecture : chaque case joue les voix du role dans la table, notes communes tenues, evenements aux
seuls debuts de case, aucune note pendue ni doublee, memes notes a 32, 441 et 512 echantillons, depart a la mesure k,
depart en cours de mesure, 3/4, deux accords par mesure, saut, arret, contournement, role et sortie changes en
lecture, graine changee en lecture (nouvelle table a la mesure suivante) ; pupitre qui joue la basse du chef et suit
sa graine, pupitre sans chef, deux chefs ; clips de la basse et des accords, nommes en ASCII ; suggestions = celles
du moteur ; case imposee jouee, cases libres qui suivent la graine, case liberee = table d'avant ; emplacements
ranges, rappeles, sauves et relus ; etat 2 et etat hostile ; selecteur : accords du mode, emprunts lisibles, hors du
mode, sans doublon, pour toutes les gammes, imposes ils se composent (ionien, eolien et dorien), suggestions ecrites
comme les accords du mode ; editeur ouvert, suggestions recues hors du fil de l'interface, editeur detruit en plein
calcul ; 0.0.3 : menu des gammes (chaque mode une fois, ordre de Fx), chiffrage moderne (aller-retour pour tous les
accords du mode de toutes les gammes, saisie tapee), notes communes rejouees (lecture et clip), case liberee en
recliquant (meme grisee, ou tapee hors des listes) ; 0.0.4 : orthographe de la table = celle de la ligne de commande,
chaque note dessinee redonne la note jouee (20 reglages : 5 modes, 4 toniques, sons et longueurs), pas des lignes des
deux cles, armature, secondes decalees, colonnes d'alterations, selecteur sous le cycle sans recouvrement a la taille
par defaut et a la taille minimale, tout le selecteur visible a la taille par defaut, cadre rendu a la fermeture,
taille de fenetre gardee et agrandie depuis celle du 0.0.3 ; etape N : `partie` 33e reglage (valeurs k / 3), `role` et
`partie` qui se suivent, etat 0.1.0 rouvert (Basse, Accords) = memes notes, lignes de la table = recette avec `roles`
(4/4), registre et cibles de la marchante, grille de l'hote (3/4, deux mesures par accord), tous les jeux et ordres,
arpege le plus dense (768 notes), chef Accords et pupitres Basse et Arpege a l'echantillon, memes notes a 32 et 512
echantillons, aucune allocation, changements de jeu, d'ordre, de vitesse et de graine en lecture puis arret sans note
pendue, depart en cours de note, ligne de basse dans "les quatre voix", clips par role ; etape P : reglages de la
melodie (defauts du moteur, emplacements, `partie` reste le 33e), melodie de la table dans le registre et l'ambitus,
triee, orthographiee, = recette avec `roles.melodie` et basse marchante posee (ligne de commande), trois densites x
quatre phrases x trois durees d'accord x trois mesures de l'hote, phrases comptees en mesures de l'hote a deux mesures
par accord, portee de la melodie (hauteurs ecrites justes, mi majeur sans alteration ajoutee), etat 0.1.3 rouvert
(Accords, Arpege) = memes notes, chef et pupitres Basse et Melodie a l'echantillon, memes notes a 32 et 512
echantillons, aucune allocation, densite, ambitus, phrase, ornements, graine et longueur du cycle changes en lecture
puis arret sans note pendue, depart au milieu d'une note, interface d'une piste Melodie ouverte et rouverte (taille
minimale et par defaut), partie passee de Arpege a Melodie en lecture. Moteur (`compost_moteur`), melodie (etape O, test
`melodie`) : sur une soixantaine de recettes (trois densites, 4/4, 3/4, 2/4, deux accords par mesure, avec et sans
basse), chaque note porte une regle, aucune note de temps fort hors de l'accord sauf appoggiature, chaque note
etrangere est une note de passage, une broderie ou un retard bien forme, aucun chromatisme, ambitus et registre
tenus, rien au-dela de l'octave, retour apres un saut, fin de section longue et sur la tonique (demi-cadence sur V),
meme graine meme melodie, reprise aa' du rythme et du squelette, quintes et octaves basse contre melodie comptees
(licence en fusion), piste MIDI canal 4 et partie P4. Suite du moteur : suggestions egales a
l'enumeration exacte des progressions, frequences du generateur sur 3000 graines, contraintes, refus, cout ;
orthographe du dessin = notes et armature du MusicXML de reference, pour les cinq recettes du depot ; catalogue
egal au tri de l'enumeration complete (4 cases en triades, en boucle et jouee une fois), meme demande meme liste,
tirage dans la queue hors de la liste, temps de 8 cases en quatre sons a K = 500 sous 2 secondes ; rang (0.0.10) :
sans tirage le segment qui contient la position, avec tirage toujours dans la fenetre (300 tirages, queue comprise).
Plugin, 0.0.10 : un etat 0.0.9 (et un emplacement 0.0.9, cycle libre) redonne la meme progression ; relu en 0.0.10,
la meme ; surprise muet ; graine 0 = la progression du curseur ; Nouvelle dans la fenetre du rang (24 tirages, queue
pres du bout Rare) ; meme rang et meme graine, meme progression ; fixer une case a l'accord joue ne change rien ;
jazz en quatre sons sur 8 cases compose sans liste ; liste = catalogue du moteur, ligne jouee reperee, ligne choisie
jouee et curseur pose sur elle, une progression par emplacement, rendue par l'etat, case fixee respectee ; ecoute
d'une ligne : quatre accords a 0,6 s, rien ne pend, aucune allocation.

Etape W (0.1.11) : rangs des reglages (partie 33e, batterie 48e, redemarrage 49e, muets 50e a 54e) et device Max ;
etat 0.1.10 rouvert (Mesure, rien de muet, toutes les portees, patron de batterie garde) et etat 0.1.11 relu ;
redemarrage Instantane, Mesure et Cycle dates a l'echantillon, sans note pendue ; table sans effet sur le role prise
sans couper ; muet en lecture (coupe, silence, reprise, aucune allocation), en "4 voix", suivi par un pupitre et renvoye
au chef ; batterie de l'Ecoute audible, bornee, deterministe, sans allocation, silencieuse a l'arret ; modele de la
partition (accords par case ou par frappe, lignes de basse, d'arpege, de melodie, frappes ; orthographe juste) ;
interface du chef et du pupitre (bandeau, cinq portees, clic = role, selecteur, haut-parleur, x et +, taille 50 %).

Etape WB (0.1.12) : reglages d'une instance neuve (arpege 1/4, 1 octave, gate 10 % ; basse rejouee ; melodie sans
ornement, ambitus au plus bas) et `communes_basse` 55e ; etat 0.1.11 rouvert (la basse prend la valeur de `communes`,
arpege et melodie gardes, memes notes) ; notes communes de la basse en lecture (Rejouees attaque a chaque case, Tenues
prolonge, les accords ne changent pas) ; echelles des curseurs (chaque motif et chaque patron une fois, du simple au
dense) ; interface du chef (cinq curseurs, menus et clips au meme niveau, curseur vers reglage et retour, clic sur un
nom = role sans que rien ne bouge, phrase de la conduite, palette, case choisie sans saut, suggestions attenuees puis
remplacees, cible du glisser, accord pose, accord refuse, case lachee) et du pupitre (son motif seul, pas de selecteur,
rien de grise). Les tests d'avant tournent avec les reglages des 0.1.x (le banc les remet).

Etape X (0.1.13) : `forme` 56e et `enchainer` 57e ; la banque est la liste du navigateur du moteur ligne a ligne (pop
rock, puis aucune etiquette = tous les styles) ; recherche (accords a la suite, debut de chiffrage, majuscules) ;
etiquettes (clic = 100 % ou 0 %, poids partiel montre) ; Boucle (8 parties, clic) ; forme couplet-refrain avec pont
(parties dans l'ordre, refrains partages, clic, pad) ; menu des formes classe par styles ; mise en page (forme, tonalite
et mode, banque au-dessus du selecteur, partition d'au moins 300 points) ; pupitre sans forme ni banque ; etat 0.1.12
rouvert (Boucle, progression, emplacements) ; Enchainer en lecture, redemarrage Instantane, cycles de 2, 3 et 4 cases :
la basse de chaque mesure est celle de la partie attendue, case par case, sur la forme entiere puis la reprise.

Etape XM (0.1.14) : `macro_1` a `macro_8` aux rangs 57 a 64 ; pages par defaut, macros posees sur leurs reglages ;
assignation (plage, sens inverse, deux reglages, 6 au plus, retrait) ; apprentissage par un geste (pas une macro) ;
l'hote gagne, un reglage tire reste au geste, les ecritures du plugin ne comptent pas ; changer de page ne change aucun
reglage ; etat (page et assignations gardees, rien ne s'applique au rechargement), etat d'avant XM, arbre abime ; de
seme (deux instances, memes valeurs), annulable exactement, rejouable, macro libre immobile ; interface (bandeau sous le
bandeau superieur, potards relies, detail, Assigner puis un geste, Min / Max, retrait, de et Annuler, pupitre).

Etape Y (0.1.15) : instance neuve a 4 mesures (melodie et batterie remplissent le cycle) ; lecture a 4 mesures sans
attaque hors des debuts de case ; gate a 50 % (memes attaques, notes de moitie) ; duree par case (memes accords et
memes voix, accord de 2 mesures pas rejoue, notes communes tenues au-dela) ; 1/2 et 4 mesures dans un cycle, refus
au-dela de 64 cases ; 4 mesures et une case de 2 (toutes les lignes jouent) ; motif par case ; lecture d'un chef avec
une case de 2 mesures et une case en croches (rien au milieu de l'accord long, rien ne pend) ; etat 8 relu, etat 7
comme avant ; interface (menus de la case relies). Les tests d'avant remettent 1 mesure (`reglagesDAvantY`).

Etape YB (0.1.16) : moteur, chaque jeu dessine (dates, notes de l'accord, forces, pedale liee, tumbao qui n'anticipe
qu'avant le changement, deux accords par mesure, MusicXML plein, deterministe) ; vitesse de la batterie (x1 = lecture
d'avant, x2 et x4, /2 et /4, reprise par section, remplissage a x1, refus d'une vitesse inconnue). Plugin
(`etapeYB`) : basse_jeu garde ses 6 premieres valeurs, batterie_vitesse 67e reglage, emplacements et pupitres, chaque
jeu dans la table et le registre, x2 / x4 / /2 dans la table, etat relu et etat sans vitesse en x1, menu par familles
et curseur relies.

Etape Z (0.1.17) : moteur (`voix`, notes imposees : voix du haut deplacee et portee sans erreur, meme critique, sans
voix, refus nommant la regle et la raison, accord tenu ; `recette`, champ `voix.imposees` lu, applique et refuse).
Plugin (`etapeZ`) : note jouee a chaque passage de sa case avec les memes accords, recette du chef, refus hors de
l'accord et pour la basse, etat relu et etat abime, note qui dort sous un autre accord et revient, Annuler et liberer,
pupitre, interface (aimantation, depot, cercle, refus dit) ; rendu `z-note-imposee`.

Etape ZM (0.1.18) : moteur (`melodie`, quatre densites x sept formes sur la recette pop et rondes, sur cinq recettes
x 4/4 et 3/4 avec et sans basse : toutes les proprietes de la melodie ; les defauts redonnent la melodie d'avant ;
rondes, une note par mesure ; chaque forme change le rythme, la sentence accelere et differe de aaba ; notes de
passage presentes, de leur type, jamais sur un temps fort, deterministes ; silences sans bouger les attaques ni les
fins de phrase ; liees sans perte de duree ; glide court entre notes differentes ; refus de recette). Plugin
(`etapeZM`) : cinq reglages apres tous les autres (72), defauts, emplacements et pupitres ; toutes densites et formes
dans la table ; rondes, liees et glide dans la table ; etat garde, etat 0.1.17 relu (Croches reste Croches) ; forme et
glide entre chef et pupitre ; interface (etendue en notes, rangee de la melodie dans la fenetre, curseur des rondes aux
croches) ; huit rendus `zm-*`. Etape AF : moteur (`compost_moteur`, test "ornements" : quantite 0 sans
effet, appoggiature d'un degre au-dessus resolue dans l'accord, note ajoutee neuvieme ou sixte dans la gamme jamais
doublee, anticipation une croche avant, une hauteur une note a la fois, deterministe, plus de quantite garde les
ornements d'avant, recette lue et refusee hors bornes, export d'avant a l'octet a 0 %) ; mesures
(`compost_moteur_ornements --verifier`, `recettes/ecoute/mesures-af.md`) ; plugin (`etapeAF` : deux reglages en fin
de liste, defauts, emplacements, pupitres ; recette ; table ; la lecture joue le clip pour les quatre types, plaque et
gallop, rien ne pend ; etat).

Etape AG (0.1.25) : moteur (`compost_moteur`, test "ternaire" : calcul commun (seconde croche a 2/3, doubles croches,
temps immobiles, swing a moitie, triolets et fins de shuffle immobiles, jamais deux fois) ; recette sans ternaire =
export d'avant a l'octet, partition ecrite droit ; swing de la batterie seule et basse calee sur le kick ; fantomes a
35 % = batterie d'avant, a 0 % seuls les fantomes se taisent, a 100 % force d'une frappe ; charley ouvert dans l'ordre
4, 2, 3, 1 sans doublon ; dates des nouveaux jeux ; chaque jeu exporte en MusicXML plein et deterministe) ; mesures
(`compost_moteur_rythme --verifier`, `recettes/ecoute/mesures-ag.md`) ; plugin (`etapeAG` : quatre reglages en fin de
liste (77 a 80), defauts, emplacements, pupitres, 26 jeux de basse au menu, etat ; table ternaire (basse, arpege,
batterie, motif au tiers de temps, lignes triees) ; swing de la batterie seule, basse en Suit avec lui ; fantomes et
charley dans la table ; dix jeux dans la table ; la lecture joue le clip en ternaire, rien ne pend).

Etape AH (0.1.26) : moteur (`compost_moteur`, test "groove" : gabarits (MPC 54 et 66 %, croches immobiles, temps 2 et 4
seuls en arriere / en avant, hierarchie des forces, ordre des doubles croches garde, aucun = notes identiques) ; calage
de la melodie (caisse claire quittee vers le contretemps d'avant, fenetre d'une double croche, fin de phrase gardee,
jamais dans la case suivante, raisons au meme rang) ; recette : groove aucun = export d'avant a l'octet, MPC 58 % change
l'export et pas la partition ; accords sur les accents de la batterie, refuses sans batterie ; melodie sur la batterie
rock : moins de caisse claire, aucune note perdue, libre = la melodie d'avant) ; mesures (`compost_moteur_accents
--verifier`, `recettes/ecoute/mesures-ah.md`) ; plugin (`etapeAH` : trois reglages en fin de liste (81 a 83), defauts,
emplacements, pupitres, etat ; table : groove aucun identique, MPC 66 % sur l'arpege, Accents plus forts et plus doux ;
accords sur les accents ; melodie qui quitte la caisse claire).

Etape AI (0.1.27) : moteur (`compost_moteur`, test "modulation" : tons voisins de do majeur et la mineur, armatures a une
alteration au plus, pivot do -> sol (IV) et retour (ii), cases de passage pour 2, 4 et 8 cases, homonyme sans pivot,
meme ton sans passage, partie en sol composee (premier accord commun, re majeur, derniere case sol majeur), garder,
directe, champs refuses, rapport) ; mesures (`compost_moteur_modulation --verifier`, `recettes/ecoute/mesures-ai.md`) ;
plugin (`etapeAI` : deux reglages en fin de liste (84, 85), defauts, emplacements, premiere partie toujours Reglee, ton
voisin applique, etat ; table IV V/I I V/IV en sol depuis do, premiere case commune, derniere case dominante de do ;
directe ; 7 modes x 10 tonalites x 3 passages x 4 longueurs, tout se compose).

Etape AJ (0.1.28) : moteur (`compost_moteur`, test "critique" : remarques de la conduite des voix, licences ecartees,
notices (P, C, I, absente), reparations (laisser en dernier, aucune qui ajoute une erreur, deterministes, la conseillee
tient son bilan), melodie (un avis = une remarque), composition echouee) ; mesures (`compost_moteur_critique --verifier`,
`recettes/ecoute/mesures-aj.md`) ; serveur MCP (`compost_mcp` et `compost_mcp_sdk` : `critiquer_composition`,
appliquer, recette donnee intacte, refus) ; plugin (`etapeAJ` : reglage Critique en fin de liste (86), non automatisable,
hors emplacements, etat ; remarques rangees dans la table (plafond 48, une par regle et par case, UTF-8 entier, licence
ignoree) ; 7 modes x 6 graines : regle connue, role a portee, case valide, deterministes ; voyants dessines, info-bulle
(remarque, regle, niveau, source), Masquee, pupitre).

Etape AO (0.1.33) : moteur (`compost_moteur`, test "contrechant" : regles dans la base ; recette (jeu inconnu,
contraire hors bornes, champ inconnu) ; sans melodie, ligne de notes guides ; 3 jeux x 2 places : une note a la fois,
au-dessus de la basse, jamais de l'autre cote de la melodie, raisons contrechant-*, aucune erreur du critique ; Longues :
attaques aux changements d'accord ; Complementaire : il ne bouge que quand la melodie tient ; Reponse : jamais sur une
attaque de la melodie ; notes guides ; contraire 1 contre 0 ; deterministe, canal 6 a l'export, table des sorties,
rapport ; une ligne posee a l'octave de la melodie : critique et critiquerPiece la signalent) ; mesures
(`compost_moteur_contrechant_mesures --verifier`, `recettes/ecoute/mesures-ao.md`) ; plugin (`etapeAO` : cinq reglages
en fin de liste (contrechant au 106e), defauts, suivis, hors emplacements, etat, device Max ; Batterie, Nappe et
Contrechant s'excluent, `partie` l'eteint ; table (une note a la fois, sous la melodie ; Notes longues ; Dessus) ; piste
sur le canal 6 seul, memes notes en blocs de 512 et 97, aucune note pendue, aucune allocation ; Tous les roles et muet ;
clip ; portee sous la Melodie et reglages visibles, captures). Essai dans Live : `ESSAI-LIVE.md`, "Etape AO".

Etape AN (0.1.32) : moteur (`compost_moteur`, test "nappe" : recette (bornes, champ inconnu), 3 a 6 voix x 3 ouvertures
x 2 places : sons de l'accord seulement, tous presents, aucun unisson, registre ; ecart croissant de Serree a Large ;
conduite (3 demi-tons au plus par voix en Serree) ; Tenue : notes liees, jamais rejouees a la suite ; Par accord, Par
mesure ; deterministe, canal 5 a l'export, rapport) ; mesures (`compost_moteur_nappe_mesures --verifier`,
`recettes/ecoute/mesures-an.md`) ; plugin (`etapeAN` : six reglages en fin de liste (nappe au 100e), defauts, suivis par
les pupitres, hors emplacements, etat ; Nappe et Batterie s'excluent, `partie` l'eteint ; table (4 voix, registre,
notes liees, Par accord 4 x 4) ; piste Nappe sur le canal 5 seul, memes notes en blocs de 512 et 97, aucune note pendue
a l'arret, aucune allocation ; Tous les roles et muet ; clip ; portee sous les Accords et reglages visibles, captures).
Essai dans Live : `ESSAI-LIVE.md`, "Etape AN".

Etape AK (0.1.29) : moteur (`compost_moteur`, test "messages" : noms et numeros, formes des courbes et bornes, ducking
(descente, retour quadratique, raccourci, tour suivant), grille et changements seulement, kicks d'une ligne, recette et
export (CC sur la piste du role, descente a chaque kick de l'export, deterministe, rien d'actif = export d'avant a
l'octet), refus) ; mesures (`compost_moteur_messages --verifier`, `recettes/ecoute/mesures-ak.md`) ; plugin (`etapeAK` :
12 reglages en fin de liste (86 a 97), defauts, suivis par role, hors emplacements, etat ; aucun message par defaut ;
ducking a chaque kick et retour, memes messages en blocs de 512 et de 97, au plus 32 par noire, 127 a l'arret, clip
glisse, batterie muette, Vague de 0 a 127, Tous les roles par canal, l'Ecoute suit le CC 11 ; bouton Regler de chaque
role ton, pupitre ; active en lecture sans rafale ; changement de numero). Essai dans Live : `ESSAI-LIVE.md`, section "Etape AK".

Etape BB (0.1.37, moteur 0.34.0) : moteur (`compost_moteur`, test "grille" : barres, retours a la ligne, sans barre ;
"." et "%" (tenu, rejoue) ; V7/V, V65, V4-3, o ; moderne et repli ; erreurs nommees (caractere en UTF-8, mesure, attendu) ;
ecriture au plus court, "%", une seule mesure ; ecrire puis relire, dans les deux ecritures ; recette avec "grille" = meme
MIDI qu'en "progression", mesures donnees, refus ; aller-retour sur toutes les recettes du depot et d'ecoute : la grille
de chaque section relue redonne ses accords, et chaque section ecrite en "progression" posee en grille redonne le meme
MIDI, a l'octet) ; ligne de commande (`compost grille`, `--grille`) ; plugin (`etapeBB` : grille -> cycle (nombre,
durees, "?" libre), refus nommes, moderne ; grille posee puis relue du cycle joue a l'identique ; une case changee la
reecrit ; refus sans rien changer ; le reglage Chiffrage ; champ sous la partition, Entree, message, Echap ; rien sur un
pupitre ; captures).

Dans Live, a l'etape 6 du palier 2 : deux pistes (chef Accords, pupitre Basse), graine mappee, Set rouvert.

Etape BC (0.1.38, `etapeBC`) : l'export du cycle se relit (tempo, mesure, chaque piste = le clip du role sur son
canal, meme fichier a l'octet ; tous muets : refus et message) ; le transport interne fait jouer le chef sans hote
(silence a l'arret, Ecoute audible et bornee, position au tempo, changement de tempo et de mesure, arret sans note
tenue) ; l'en-tete de l'application n'a pas Chef | Pupitre ; captures de l'application a 75, 100, 150 %.

Etape BA4 (0.1.43, `etapeBB`, `etapeBA2`, `etapeBA3`, `etapeBA1`) : grille fermee par defaut, son bouton au coin de la
partition, champ sur la rangee des chiffrages, Echap la referme ; palette d'une rangee (52), suggestions dans le panneau
de la case ; macros de 56, nom a droite du potard ; batterie en notation standard sans tete qui en touche une autre
(compteur `chevauchementsBatterie` a 0) ; mesure imprimee (hauteur de la partition, interligne, largeur d'une case).

Etape BG (0.1.42, `etapeBG`) : coupe par defaut, adresse lue (et fausses refusees) ; paquets OSC 1.0 relus octet par
octet ; un recepteur de test (prise UDP locale) pendant 4 s a 140 BPM en Tous les roles : depart puis arret, 10 temps
qui se suivent avec le tempo, accords avec chiffrage, fonction et tension, autant de notes OSC que de notes MIDI (basse,
accords, melodie, batterie), rien de perdu, aucune allocation dans processBlock ; Essai recu ; coupee en lecture : l'arret
en dernier et aucune note restee allumee, puis plus rien ; rallumee en lecture : depart et accord en cours ; 3/4 : trois
temps par mesure ; pupitre : ses notes seules ; export hors temps reel : rien ; etat garde, etat d'avant coupe, preset rappele sans effet ; fonction et tension de chaque case de la table
(i = T, V = D) ; Preferences : menu, adresse, refus, Essai actif seulement allume, chef et pupitre.

Etape BH (0.1.44, `etapeBH`, moteur `accordage` et `compost_moteur_accordage_mesures`) : accordages lus (et mal ecrits
refuses : classe en double, rapports decroissants, `tempere` reserve, naturel hors division) ; ecarts par degre (5/4 =
-13,69 cents, 19 pas : fa# 9 pas sous solb 10 pas) et par ton (orthographe du mode, tonique) ; MTS aller-retour a 0,007
cent pres sur 128 touches ; export tempere identique a l'octet, export juste = deux messages MTS de plus, relus egaux aux
ecarts. Plugin : reglages en fin de liste, sauves et relus, la sortie a l'instance ; table du chef accordee (la mineur
juste : do +15,64) ; tempere = sortie d'avant ; MPE : zone annoncee, chaque note sur un canal membre libre avec la molette
de son ecart, batterie sur 10, aucune allocation, rien de pendant a l'arret, au contournement ni au retour au tempere ;
molette par canal : melodie seule juste, glissade coupee, accords comptes "au plus pres" ; Preferences chef et pupitre.
Mesure (151 recettes d'ecoute, ecart moyen au pur des tierces majeures / mineures / quintes des accords) : tempere 13,7 /
15,6 / 2,0 cents ; 19 pas 7,6 / 0,2 / 7,2 ; 31 pas 1,0 / 6,0 / 5,2 ; juste 0,2 / 3,0 / 3,6 (16,6 % des quintes a plus de
10 cents : le ii). Ecoute : `recettes/ecoute/mp3/bh-accordages.mp3`.

Etape CE2 (0.1.46, `etapeCE2`, test moteur `compost_repertoire`) : 45 presets principaux embarques, 15 esthetiques
(trois au moins chacune), crans 1 a 45 par tempo croissant, identifiants uniques, 5 familles ; chacun se pose sur un chef
(reglages gouvernes, poids, muets, forme, grille relue) ; salsa avec le patron bossa et la batterie jouee ; psytrance,
Goa et dark psy en mineur+ ; garde dans l'etat (identifiant inconnu : aucun ; un preset d'usine l'efface) ; refuse sur un
pupitre ; grand menu (5 colonnes, 45 articles, le pose coche) ; le curseur pose le preset du cran ; titre au centre, sans
toucher le menu Preset ; pupitre : COMPOST sans menu. Mesure : 45 / 45 poses ; entre deux crans voisins (44 paires),
le style change 39 fois, la forme 40, le motif d'accords 43. Ecoute : `recettes/ecoute/mp3/ce2-banque-principale.mp3`.

Etape BF (0.1.41, `etapeBF`, regle 21) : douze presets d'usine aux identifiants stables, chaque reglage nomme se lit ;
preset de tous les roles sauve, reglages et cases changes, rappele : memes reglages, memes cases, meme table ; le fichier
ne garde ni Chef/Pupitre, ni la sortie, ni la taille, et le rappel ne les change pas ; texte sauve, relu, resauve :
identique ; preset de la basse : seuls ses reglages reviennent ; nom pris (refus, puis Remplacer), nom vide, renommer
(fichier et nom courant), renommer vers un nom pris, preset d'usine non renommable ; pupitre : tous les roles refuse,
un role rappele ; preset d'un etat 8 converti, reglage absent a son defaut, reglage inconnu ignore, textes faux refuses
sans rien changer ; nom du preset courant garde dans l'etat ; chaque preset d'usine n'allume que son style et change la
piece ; editeur : menu (usine, les miens, actions), rappel par le menu, panneau Sauver (nom propose, Remplacer, ferme
apres ecriture), Renommer, pupitre limite a son role.

Etape BE (0.1.40, `etapeBE`, moteur `retouche` et `compost_moteur_retouche_mesures`, regle 21) : chaque ligne exportee
par Clip puis relue redonne la meme ligne (basse, arpege, melodie, nappe, contrechant, batterie) ; les accords relus
redonnent les memes chiffrages et les memes voix ; une melodie changee est jouee telle quelle et le contrechant change ;
la retouche reste dans l'etat (une ligne illisible est oubliee) ; annuler revient a la piece d'avant ; clip abime,
pupitre, clip que la fenetre vient d'exporter : refus nommes. Moteur, sur les recettes d'ecoute exportees puis relues :
100 % des notes des lignes retrouvees et 100 % des pistes reexportees identiques, 98,5 % des accords reconnus (memes
sons ; ornements d'accords : 75 %), 98,5 % des notes d'accords rejouees apres la retouche.

Etape BD (0.1.39, `etapeBD`, regle 21) : grille .txt enregistree puis rouverte sur un autre chef (meme grille, memes
cases ; une mesure par ligne en CRLF ; grille fausse refusee, chef inchange) ; recette .json enregistree (lue par le
moteur, tempo et mesure du transport) puis rouverte (meme recette a l'octet, meme table composee) ; recette fausse et
clip .mid refuses avec un message ; recette de deux sections : la premiere devient le cycle, la seconde est nommee ;
note imposee rendue ; recette illisible en 3/4 non ecrite ; cycle de 9 refuse ; accents des accords gardes ;
toutes les recettes d'ecoute s'ouvrent (ou sont refusees avec un message) et la recette du chef est stable a
l'aller-retour.

## Hors perimetre

Interface definitive (vues geometriques et bande de tension : palier 4), ecoute d'un accord au survol, bibliotheque de presets par style, styles hors ChoCo (Chordonomicon), nuances, batterie (palier 3), melodie, plusieurs sections, ecriture de clips dans le
Set, repli par memoire partagee entre processus.

## Questions ouvertes

Tri du 08/12/2026 (`paliers/CHAINE-7.md`, reponse a de Fx) : les SUPPOSE notes etape apres etape depuis la 0.0.3 (une
soixantaine, jamais relus) sont ranges en trois. Restent ici les vrais choix (son, usage), chacun pose a Fx dans sa
boucle, option actuelle en premier ; les reglages fins sans enjeu passent dans "Choix faits" (section suivante) ; ceux que
des decisions ou des etapes suivantes ont remplaces sont retires (leur histoire est dans NOTES.md, les JOURNAL-* et
DECISIONS.md).

1. Glissade du pitch bend de la melodie (AM) : a) fixe, une double croche ; b) reglable. Posee dans la boucle (06/12).
2. Retour du ducking (AK) : a) fixe, une croche ; b) reglable. Posee dans la boucle (06/12).
3. Rythme harmonique par defaut (AD) : a) Style (le cycle par defaut devient i i i iv) ; b) Par case. Posee dans la boucle.
4. Nappe et Contrechant sur une instance neuve (AN, AO) : a) poses et sonores (actuel : en "Tous les roles", canaux 5 et
   6) ; b) poses mais muets ; c) retires (a ajouter par "+ Ajouter une voix").
5. Controleur et macros (BA1, regle `assigner`) : a) le controleur se relie aux macros dans Live (MIDI Map sur Macro 1 a
   8 ; actuel) ; b) apprentissage MIDI dans le plugin (il lit les CC de son entree : piste armee ou en monitoring).
6. Relacher S (solo, BA2) : a) toutes les voix posees rejouent (actuel) ; b) on revient aux muets d'avant le solo.
7. Couleur du Contrechant (BA2) : a) lavande, deja dans droz::ui (actuel) ; b) ajouter "sable" a droz::ui (PR `commun:`).
8. Fond Papier de la partition (BA2, ecart a la charte "fond presque noir") : a) le garder dans Compost (actuel) ; b) le
   verser a droz::ui (paire papier / encre, PR `commun:`) ; c) le retirer.
9. Titre de l'en-tete (BA1) : a) logo et COMPOST au centre (charte, `drawHeader` ; actuel) ; b) COMPOST a gauche comme la
   maquette (evolution de `drawHeader`, PR `commun:`).

10. Styles de la banque sur une instance neuve (BA3 ; annotation "tous allumes par defaut") : a) Pop rock seul allume
   (actuel : le son d'une instance neuve ne change pas) ; b) tous allumes (le dé et le classement melangent les douze).
11. Grille texte et cases libres (BB) : SUPPOSE : a) la grille montre les accords joues, tires compris, et la poser
   impose chaque accord ecrit (actuel ; "?" pour garder une case libre) ; b) la grille montre "?" pour les cases libres
   (on la relit telle quelle sans rien imposer, mais on ne voit plus l'accord tire).
12. Grille texte, une mesure de 3 ou 4 accords (BB) : SUPPOSE : a) refusee dans le plugin (la case la plus courte dure
   une demi-mesure) et dans une recette a deux cases par mesure (actuel) ; b) cases d'un temps (Duree 1/4, a ajouter).

13. Application autonome (BC) : SUPPOSE : a) une application JUCE propre a Compost, la meme fenetre plus une barre de
   transport, sans le format Standalone de JUCE (actuel : il demanderait de changer `DROZ_FORMATS` pour tous les
   plugins) ; b) le format Standalone de JUCE (PR `commun:`, fenetre d'options de JUCE, pas de transport). Pose dans la
   boucle.
14. Recette ouverte dans l'application (BD) : SUPPOSE : a) seule la premiere section devient le cycle, le reste est nomme
   (actuel : le chef joue un cycle, la forme vit sur la ligne Parties) ; b) chaque section devient une partie de la forme
   (emplacements A, B, C...). A trancher avec l'etape BE.

15. Retouches faites dans Live (BE) : SUPPOSE : a) relire un clip glisse sur la fenetre du chef (actuel) ; la capture
   d'un tour sur l'entree MIDI d'un pupitre reste a faire ; b) les deux. Un clip sans nom de role ni canaux de la table
   va aux Accords (SUPPOSE ; autre choix : le role de la portee seule). Une ligne retouchee joue telle quelle, sans
   swing ni nuance de la courbe de tension (SUPPOSE : ce qu'on a joue dans Live fait foi).

16. Presets (BF) : SUPPOSE : a) les douze presets d'usine tels qu'ecrits (tonalite, mode, motif, jeu de basse, patron et
   densite par style, `src/Presets.cpp`), a reprendre a l'oreille ; b) Fx donne les siens. Le mot "Preset" sert deja au
   curseur de la ligne Morceau (un cran par progression, annotation de Fx) : SUPPOSE : a) l'en-tete dit "Preset" (les
   jeux de reglages), le curseur garde "Presets" ; b) le curseur devient "Grilles". Les presets d'usine sont dans un
   sous-menu (12 articles) ; un preset ne s'efface pas depuis le menu (le dossier s'ouvre : on y jette le fichier).

17. OSC (BG) : SUPPOSE : a) adresses `/compost/...` en francais sans accent, un paquet par message, mesures comptees
   depuis le debut du morceau de l'hote, sans compensation de latence ; b) un prefixe reglable par instance (deux Compost
   vers le meme logiciel) et des bundles dates. Pas de reception OSC (piloter Compost depuis le VJ) : a demander si utile.

18. Micro-tonalite (BH) : SUPPOSE : a) accordage par degre sur la tonique de la partie, trois accordages (19, 31 pas,
   juste a 5 limites, gamme asymetrique), sortie MPE par defaut, clip glisse tempere ; b) aussi une juste intonation
   "adaptative" (chaque accord juste sur sa fondamentale : plus de quinte courte au ii, mais des notes communes qui
   bougent), des accordages de la base de Fx (fichiers Scala), ou le clip avec ses molettes MPE. Composer vraiment en
   19 ou 31 pas (tierces neutres, septiemes naturelles) demande un systeme a lui (format 2 : une alteration de 2 pas) :
   chaine 8 si Fx le veut.

19. Banque principale (CE1, CE2, R4) : tranchee par Fx le 09/12 (45 presets, crans par tempo, bossa pour la salsa,
   mineur+ pour psytrance et Goa, repertoire dans `recettes/banque/`) ; dans le plugin depuis 0.1.46. SUPPOSE (CE2) :
   a) un preset principal pose aussi la forme et la grille, et vide les autres parties (elles reprennent le preset) ;
   b) les 23 presets ajoutes en CE2 (liens I `claude-ce2` : tonalites, grilles, tempos sans source) a juger a l'oreille ;
   c) le blues en 7 accords, sans le IV de la mesure 2 (cycle de 8 cases au plus) ; d) afrobeat avec la batterie funk,
   ska avec la batterie rock simple (aucun patron propre dans la base).

A verifier (pas une question) : le partage d'etat entre instances, verifie dans Live 12.4.16 sous Windows le 01/12, l'est
aussi sur Mac (les tests Compost plantent sous Mac depuis le 07/12, "Bus error" : chantier a ouvrir).

## Choix faits (reglages fins, a reprendre seulement si l'oreille ou l'usage le demande)

- Partition (BA2) : pas de liaisons ni de silences graves (la place dit le silence) ; valeur ecrite = ecart jusqu'a
  l'attaque suivante jusqu'a une noire, sinon la duree qui sonne ; ligature par noire (en 6/8 aussi) ; une seconde a
  hampe en bas garde sa tete decalee a droite ; sur papier, les boutons x, S et "+" gardent leur dessin sombre ; S passe
  par les muets (pas de nouveau reglage, suivi par les pupitres).
- Panneaux (BA3) : noms longs des menus de voix termines par "..." sans table d'abreviations ("Fond.-quinte") ; Presets
  indexe toute la banque (pas les lignes filtrees) ; la banque ne se garde pas ouverte dans l'etat ; la palette garde sa
  seconde rangee (emprunts) meme vide.
- En-tete (BA1) : Croches, Groove et Critique dans les Preferences ; repli des macros non garde dans l'etat.
- Contrechant (AO) : trois jeux, Complementaire par defaut ; Reponse apres le premier temps d'une note de melodie d'au
  moins deux temps ; Dessous une octave sous la mediane de la melodie, Dessus une quinte au-dessus (18 demi-tons) ;
  Contraire 60 % ; forces 74 et 66 ; reglages communs a toutes les parties ; pas de CC ni de partie MusicXML.
- Nappe (AN) : motifs Tenue, Par accord, Par mesure ; respiration d'une triple croche ; force 72 ; registre Autour 43 a 88,
  Au-dessus +12 ; reglages communs a toutes les parties ; pas de CC ni de partie MusicXML.
- Pitch bend (AM) : en ligne droite en demi-tons, un message par 128e de noire ; etendue ±2 d'abord ; la premiere note du
  cycle ne glisse pas ; pas dans les emplacements ; pas de molette a l'export sur un seul canal.
- Messages et ducking (AK) : retour en (1 - t / L)^2 raccourci au kick suivant ; courbes de 0 a 127 ; reglages communs a
  toutes les parties ; la batterie ne sort pas de messages.
- Modulation (AI) : ton principal = la premiere partie de la forme ; relatifs et homonyme en ionien ou eolien ; ordre
  pivot, dominante, tonique a l'entree, pivot de retour a partir de 6 cases ; demi-ton et ton sans retour. Limites : une
  partie qui boucle sans Enchainer rejoue l'entree et le retour a chaque tour ; pentatoniques sans accord de passage ; la
  modulation vaut pour une partie entiere.
- Grooves et accents (AH) : En arriere 0,03 noire, En avant 0,02 ; backbeat reconnu sur la premiere mesure ; accords sur
  la batterie : la premiere mesure du patron, sans remplissages. Pas construit : grooves extraits d'enregistrements, un
  groove par role, swing 16 de la batterie seule.
- Ternaire et batterie (AG) : doubles croches en ternaire placees lineairement par morceaux ; swing sur toute la
  batterie ; ordre du charley ouvert ; forces de la roulante (55) et de la psytrance (65) ; dates des jeux pointee,
  slap, dub, drum and bass, hip-hop, afrobeat deduites des sources.
- Ornements d'accords (AF) : appoggiature a 0,8 de la force (par-dessus), note ajoutee a 0,85 (neuvieme deux fois sur
  trois) ; anticipation rejouee ; pas de note ajoutee sous sol 3.
- Tension et forme (AE) : valeurs des profils et poids de la courbe (seul le sens des ecarts est source) ; velocite
  0,7 + 0,6 t ; seuils de densite et d'ouverture ; Auto par defaut (Sans pour un Set d'avant).
- Cadences (AD) : "Accelere" = repetition 0,35 et acceleration 1 ; la reprise vaut quelle que soit la duree d'une case ;
  force de la cadence 1 sans reglage dans le plugin.
- Melodie (ZM, AC) : "Forme" a part de "Phrase" ; notes de passage sur une tierce ou une quarte ; silences = note coupee
  a sa moitie ; glide d'une triple croche ; etendue ecrite en notes, la plus resserree par defaut ; registre et dynamique
  depuis AC : `savoir/regles/lignes.json`.
- Duree par case (Y) : "4 mesures" dans Duree ; gate des accords 10 a 100 % ; le motif d'un accord de plusieurs cases se
  lit depuis son debut.
- Jeux de basse (YB) : rythmes reggae, tumbao, funk et ordre du shuffle deduits des sources ; dessins sur 4 temps.
- Notes imposees (Z) : une note glissee va sur un autre son de son accord ; seules les trois voix des Accords se
  glissent ; une note imposee vaut tant que sa case joue le meme accord ; Annuler sans Retablir.
- Macros (XM) : quatre pages fixes ; 6 reglages par macro ; l'hote gagne 2 s ; le de tire de 0 a 100 % par centiemes ;
  une macro automatisee suit l'automation a 20 Hz. A essayer dans Live : une macro qui bouge un reglage automatise peut
  desactiver cette automation.
- Forme et banque (X) : une partie dure un tour de son cycle ; aucune etiquette allumee = tous les styles ; la recherche
  prend le dernier accord tape comme debut de chiffrage ; choisir une forme fait jouer sa premiere partie.
- Motifs (WB) : `communes_basse` a part (Rejouees) ; curseurs du simple au dense toutes familles confondues.
- Portees (W) : une portee retiree = role muet ; muets hors des emplacements ; redemarrage et muets regles sur le chef ;
  en Instantane, une table qui ne change pas ce que joue la piste est prise sans couper.
- Batterie (T, V) : charley ouvert prioritaire ; Basse et kick du patron par defaut ; "Fin du cycle" pour le remplissage
  de section ; reglages hors des emplacements ; noms courts des patrons. Limite : "toutes les 4 / 8 mesures" sur un
  cycle qui n'en est pas un multiple compte depuis le debut du cycle.
- Navigateur et formes (U) : trois etiquettes de style par ligne au plus ; ordre et parties de certaines formes deduits.
- Voix et critique (S) : trois voix d'accord sous la melodie toujours ; plafond au bas de l'ambitus de la melodie ; seuils
  de densite sans source mesuree.
- Basse et arpege (M) : registre mi1 a sol3 ; arpege sans la voix grave quand une basse est posee ; redemarrage "au plus
  proche" sans source ouverte.
- Catalogue et styles (0.0.10 a 0.1.1) : fenetre de Nouvelle a 5 % de masse ; "un peu de" = 35 % ; seuil de 1 000 grilles
  par style ; punk ajoute ; familles : marche harmonique a partir de trois enonces, boucle comprise.
- Premiers choix (0.0.3 a 0.0.13) : pentatonique, triades et cycle impair refuses avec un message ; Chiffrage et Notes
  communes propres a chaque instance ; suggestions classees au style mesure ; un emplacement neuf copie les reglages du
  moment ; emprunts sans probabilite ; densite = attaques par mesure de 4/4 ; un motif sans ligne de basse laisse la
  basse tenir ; forces et gates des motifs a l'oreille. Nom de travail Compost (`code` et `cible` figes).
