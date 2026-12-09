# Compost : historique des versions (deplace de FICHE.md)

Deplace de l'en-tete de FICHE.md le 2026-12-09 (etape CA de la chaine 8 : allegement). La fiche decrit le plugin tel
qu'il est ; ce fichier garde ce que chaque version a change, de la 0.0.3 a la 0.1.21 (la suite est dans NOTES.md et
les journaux `JOURNAL-ETAPES-*.md`).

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
