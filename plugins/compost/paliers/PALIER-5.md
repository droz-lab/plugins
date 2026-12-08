# Compost : palier 5, epuration de l'interface (proposition de l'etape AB, 05/12/2026)

Ecrit par Claude le 05/12/2026 (chaine 6, etape AB, `paliers/CHAINE-6.md`), a la demande de Fx : "l'epurer, la rendre
plus belle, l'UX et l'ergonomie, la logique d'emplacement des fonctions" (DECISIONS.md, retours sur la 0.1.18).
Document et maquette seulement : aucun code du plugin ne change ici. C'est la base du retour detaille de Fx du dimanche
06/12 ; l'etape AB2 n'en prend que ce qui decoule de decisions deja prises (questions 1 et 2 du 05/12, regle 18).

Maquette cliquable (artefact prive, canvas Design) : https://claude.ai/artifact/CPAo5yVtzpdeW29pxGAAYK
Copie dans le depot : `docs/maquette-epuree/` (source des ecrans, format Design Component, et LISEZMOI).
Captures de la 0.1.19 : `docs/inventaire-0.1.19/`.

Comment annoter : un commentaire sur la maquette (bouton Commenter de l'artefact, pose sur un ecran ou un numero), ou
une reponse aux questions de la section 6 (lettre par question) dans la conversation DROZ LAB ou la boucle. Les reponses
se recopient dans DECISIONS.md.

## 1. Ce qui a ete regarde

- Compost 0.1.19 (main apres l'etape AA, version_etat 10), construit en local et capture par un petit programme qui
  ouvre l'interface comme l'hote : un chef avec les cinq portees posees (basse en Fondamentale-quinte pour voir une
  ligne), chaque role affiche tour a tour, a 100 % (1100 x 880) et 75 % (825 x 660) ; un pupitre de chaque role, 100 %
  et 75 %. Sept captures gardees dans `docs/inventaire-0.1.19/` (les autres se refont avec le meme programme, decrit
  dans NOTES.md, etape AB).
- Le code de l'interface (`src/PluginEditor.cpp` placer et peindre, `Cycle.cpp`, `Selecteur.cpp`, `BandeMacros.cpp`,
  `ListeProgressions.cpp`) pour les textes, les tailles et les info-bulles.
- Les decisions : DECISIONS.md (retours du 04/12 sur la 0.1.10, mise en page voulue de haut en bas ; reponses du 05/12),
  PALIER-4.md (4.1 a 4.11), la charte (`docs/HABILLAGE.md`).
- Des references, lues le 05/12/2026 (section 7).

## 2. Inventaire, ecran par ecran (0.1.19)

### 2.1 Chef a 100 % (`chef-100-accords.png`, `chef-100-melodie.png`, `chef-100-batterie.png`)

De haut en bas, sept bandes empilees sans hierarchie entre elles :

| Zone | Ce qu'on voit | Hauteur |
|---|---|---|
| Bandeau superieur | Mode (Chef/Pupitre), Sortie, Chiffrage, Port MIDI, Redemarrage, Ecoute, Taille, etat a droite | 50 |
| Macros | page (Jeu), 8 potards avec noms sur deux lignes, de, Annuler | 52 |
| Forme | Forme du morceau, 8 pads "Partie 1" a "Partie 8", Enchainer | 38 |
| Tonalite | Tonique, Mode | 38 |
| Partition + banque | 5 portees (haut-parleur, x par portee) ; a droite 12 etiquettes de style, recherche, famille, liste, Commune -> Rare, de (la banque monte jusqu'a la ligne Tonalite : 340) | 290 |
| Selecteur | "Accords a glisser", phrase d'aide permanente, 7 accords du mode, 10 emprunts | 102 |
| Motifs + reglages du role | 5 colonnes (nom, Clip, curseur, menu), puis les autres reglages du role affiche | 140 |

Compte : environ 95 controles cliquables visibles en meme temps (7 en haut, 11 dans les macros, 10 pour la forme, 2
pour la tonalite, 10 sur les portees, 17 dans la banque, 17 dans le selecteur, 15 dans les colonnes de motifs, 4 a 8
pour le role). La partition, qui est le coeur ("elle centralise les roles", retour 7 du 04/12), n'a que 290 points
sur 880, a peine plus que le bandeau des motifs et le selecteur reunis.

### 2.2 Chef a 75 % (`chef-75-accords.png`)

Meme page reduite d'un quart : les libelles en capitales de 11 points tombent a environ 8 points a l'ecran, les valeurs
des macros et des pads ("Partie 6", "Accords : notes com...") deviennent difficiles a lire. Rien ne se recouvre.

### 2.3 Pupitre (`pupitre-100-melodie.png`, `pupitre-100-batterie.png`, `pupitre-75-basse.png`)

- Le bandeau superieur et les macros restent identiques au chef (7 controles en haut, 11 dans les macros), alors qu'un
  pupitre ne compose pas.
- Une phrase d'en-tete longue ("Pupitre de la melodie : suit le chef. Tonalite : La eolien (mineur naturel). Clic sur
  le nom de la portee : le menu des roles ; ce qu'on regle ici s'ecrit dans le chef.").
- Une seule portee centree dans 500 points de haut : environ 60 % de la fenetre est vide.
- Les reglages du role sont tasses a droite de la colonne du motif : curseurs de 20 points de large (Ornements, Notes de
  passage, Silences), libelles coupes ("NOTES DE P...").

### 2.4 Ce qui encombre

1. Deux bandes pour le morceau (Forme, puis Tonique et Mode) alors qu'elles tiennent sur une ligne.
2. Les 8 pads "Partie 1" a "Partie 8" en forme Boucle : huit boutons pour une seule partie.
3. Le selecteur occupe 102 points en permanence, avec une phrase d'aide de deux lignes, meme quand aucune case n'est
   ouverte.
4. Dans la banque, 3 rangees d'etiquettes de style pour une liste qui ne montre que 3 progressions a la fois.
5. Tous les reglages de chaque role a plat, sur une rangee : 8 pour la melodie, 7 pour les accords.
6. Les curseurs a crans de deux ou trois valeurs (Mode, Sortie, Chiffrage, Notes repetees, Glide) prennent 100 a 180
   points chacun avec leurs trois libelles, pour un choix binaire.

### 2.5 Ce qui se repete

1. Le nom des roles trois fois : sur la portee, en tete de colonne ("ACCORDS : MOTIF"), puis "ACCORDS autres reglages".
2. L'etat deux fois : en haut a droite ("Lecture, 120,0 BPM / 0 pupitre vu") et dans le pied ("Chef : 0 pupitre(s)
   vu(s) - 120.0 BPM"), avec deux ecritures des nombres.
3. Deux des de meme dessin et de sens differents (macros, banque).
4. Deux "Mode" sur la meme page : Chef / Pupitre en haut, la gamme plus bas.
5. Deux "Gate", deux "Redemarrage", deux "Notes communes", deux "Vitesse" (arpege, batterie) : meme mot, reglages
   differents.
6. Les macros de la page Jeu doublent des reglages visibles plus bas (Sons, Duree, Tonique...) : c'est leur role, mais
   rien ne relie visuellement la macro et son reglage.

### 2.6 Ce qu'un compositeur sans culture DAW ne comprend pas (vocabulaire)

| Mot affiche | Ce qui gene | Piste |
|---|---|---|
| Mode (Chef / Pupitre) | meme mot que le mode musical, juste dessous | pas de libelle : un interrupteur "Chef / Pupitre" |
| Sortie : Son role / Tous | "sortie" de quoi ? | "Envoie : ce role / tous les roles" |
| Port MIDI | technique, utile une fois | petit menu compact dans le bandeau (question 1) |
| Redemarrage (instance) | evoque un redemarrage du plugin | "Changements : tout de suite / a la mesure / au cycle" |
| Redemarrage (arpege) | autre sens que le precedent | "Repart : a chaque accord / mesure / jamais / au plus proche" |
| Gate (accords, arpege) | jargon de synthe | "Longueur des notes" (detache -> lie) |
| Patron (batterie) | peu parlant | "Rythme" |
| Parties : clic, la partie jouee (un pad par partie) | une consigne a la place d'un nom | "Parties" (la consigne va dans l'aide) |
| Partie 1 ... Partie 8 (forme Boucle) | noms vides | "1" a "8", ou cacher la bande en Boucle |
| Clip | ne dit pas qu'il faut le tirer | une poignee "tirer vers Live" |
| 0.0 % (Ecoute), 120.0 BPM (pied) | point decimal, ailleurs virgule | virgule partout |

Info-bulles devenues fausses depuis l'etape AA (a corriger en AB2, sans attendre dimanche) : la partition et chaque
portee disent encore "clic : cette piste joue ce role" (Cycle.cpp, PluginEditor.cpp) ; Mode dit encore "montre les
autres en gris" ; Port MIDI parle de "Sortie sur 4 voix".

### 2.7 Lisibilite et alignements

- Libelles en capitales de 11 points (Lexend Exa), sous le minimum de 12 points fixe par PALIER-4.md 4.11 ; des noms
  coupes : "Accords : notes com...", "NOTES DE PASS...".
- Trois styles de libelles se cotoient : capitales au-dessus des controles, texte gris a droite des potards des macros
  (sur deux lignes, nom au-dessus de la valeur), texte blanc dans les pads.
- Les colonnes ne s'alignent pas d'une bande a l'autre : la forme, la tonalite, la partition et les motifs ont chacune
  leur propre decoupage horizontal ; seule la banque (360 points a droite) tient une ligne verticale.
- L'orange marque a la fois le role joue (barre), la case jouee (cadre), les valeurs des potards et le style allume :
  "ca joue" et "c'est regle ici" se melangent.

## 3. Principes de la proposition

1. Une zone principale : la partition prend la hauteur liberee (de 290 a environ 420 points sur un chef, toute la
   hauteur utile sur un pupitre). C'est elle qu'on regarde ; le reste l'entoure.
2. Divulgation progressive : par role, quatre reglages au plus en facade, les autres derriere "Plus" (un seul chemin
   vers chaque reglage, ouvert d'un clic, l'etat ouvert ou ferme garde par role). Les reglages utilises une fois
   (Sortie, Chiffrage, Port MIDI, Changements, Taille) restent en haut mais compacts.
3. Hierarchie en trois niveaux de texte, partout pareil : titre de zone en capitales Lexend Exa 12 gris ; libelle de
   reglage en Hanken Grotesk 12 gris, en minuscules ; valeur en Hanken Grotesk 14 blanc casse (chiffrages et notes 14 au
   moins). Plus aucune capitale de 11 points.
4. Une grille : marges de 16, gouttiere de 12, 12 colonnes de 78 points sur 1068. La partition sur 8 colonnes, la
   banque sur 4 ; les bandes du haut calees sur les memes lignes verticales ; les cinq colonnes des roles a parts
   egales, symetriques autour du centre (gout de Fx pour la symetrie).
5. Une seule couleur vive, un seul sens : l'orange pour ce qui joue (case et tete de lecture, role joue, style allume,
   valeur reglee). Le role affiche se signale par un cadre clair, pas par l'orange.
6. Un mot par idee : chaque reglage a un nom unique sur la page ; les consignes vont dans l'aide (info-bulle et pied de
   fenetre), pas dans les libelles.
7. Rien ne disparait : tous les reglages de la 0.1.19 restent, a un ou deux clics au plus. Identifiants, automations et
   macros inchanges (seuls les textes et la place changent).

## 4. La proposition, zone par zone (avant / apres)

| Zone | Avant (0.1.19) | Apres (maquette) |
|---|---|---|
| En-tete | logo, COMPOST, version | logo, COMPOST, puis a droite du titre "joue : Accords" (le role JOUE, menu ; question 1 du 05/12) ; version |
| Bandeau de l'instance | 7 controles, curseurs a crans de 100 a 180 points | une ligne : Chef / Pupitre (interrupteur), Envoie, Chiffrage, Changements, Port MIDI en petits menus valeur seule ; Ecoute (casque et volume) ; etat sur une ligne ; Taille au coin et dans un menu discret |
| Macros | 8 potards, noms sur deux lignes | 8 potards alignes sur la grille, nom d'une ligne (12) et valeur (14) sous le potard ; page, de et Annuler aux deux bouts ; la maquette montre aussi le repli en une ligne (option b de la question 3, a essayer) |
| Morceau | deux bandes (forme ; tonique et mode) | une ligne : Tonalite (La, Eolien), Forme, Parties (pads a la taille de leur nom ; en Boucle, emplacements 1 a 8), Enchainer. Ordre inverse du retour du 04/12 (forme puis tonalite) : la tonalite devant parce qu'elle vaut pour tout le morceau ; a trancher (question 4) |
| Partition | 290 points, portees serrees | 420 points ; nom de portee, muet et retirer au survol ; le role affiche encadre, le role joue marque d'un point orange |
| Banque | 12 etiquettes sur 3 rangees, 3 lignes de liste | etiquettes plus basses (22 points, texte 12), 8 lignes de liste, Commune -> Rare et de en bas |
| Selecteur | 100 points, phrase d'aide permanente | une rangee de 52 points : "Case 1 : i" (ou "Accords"), Du mode, Emprunts ; quand une case est ouverte, une seconde rangee avec sa duree, son motif et la saisie du chiffrage (comme dans le plugin, la saisie n'existe que case ouverte) ; l'aide passe dans le pied |
| Roles | 5 colonnes, puis tous les reglages du role affiche | 5 colonnes (nom, poignee du clip, curseur, menu) ; dessous "Reglages : Melodie" avec 4 reglages et "Plus" |
| Pied | etat (doublon) | aide du controle survole, comme la barre d'aide de ShaperBox |
| Pupitre | memes bandeaux que le chef, une portee perdue dans 500 points | memes en-tete et macros ; sa portee ouverte en grand, les autres repliees en lignes fines avec leur nom, un clic les deplie (question 2 du 05/12) ; ses reglages sur toute la largeur |

Reglages en facade par role (le reste derriere "Plus") :

| Role | En facade | Derriere "Plus" |
|---|---|---|
| Accords | Accords (nombre), Duree, Sons, Conduite des voix (et sa phrase) | Longueur des notes (gate), Notes communes |
| Basse | Approche, Notes communes | (rien) |
| Arpege | Vitesse, Octaves, Longueur des notes | Repart (redemarrage) |
| Melodie | Etendue, Phrase, Forme, Notes de passage | Ornements, Silences, Notes repetees, Glide |
| Batterie | Vitesse, Remplissage | Basse et kick |

## 5. Ce que l'etape AB2 en prend sans attendre dimanche

Decoule des decisions deja prises (regle 18, CHAINE-6.md) : le role joue en haut a droite du titre ; un clic sur une
portee l'affiche seulement, et les deux gestes qui changent encore le role joue disparaissent (double-clic sur le nom
de portee, Cycle.cpp ; menu des roles du pupitre, Cycle.cpp et phrase d'en-tete du pupitre) ; les portees repliees du pupitre ; les reglages avances repliables par role ("Plus") ; la
hierarchie de texte (section 3, point 3) et les alignements sur la grille ; les info-bulles fausses (2.6, plus celle des colonnes de motifs : "Double-clic : cette piste joue ce role",
PluginEditor.cpp). Le reste
(compactage du bandeau, macros repliables, ligne Morceau, selecteur d'une rangee, banque, vocabulaire, pied d'aide)
attend les reponses de Fx.

## 6. Questions pour Fx

Option recommandee en premier. Questions 2 et 7 : AB2 applique deja l'option a avant dimanche (elle decoule de la
consigne d'AB2) ; une reponse b ou c la fait defaire. Les autres attendent la reponse de Fx.

1. Bandeau de l'instance (ton retour 2 du 04/12 voulait ces reglages en haut, "discrets et larges") : a) une ligne
   compacte, valeurs seules dans de petits menus, Taille au coin (discret, moins large) ; b) Envoie, Chiffrage, Port MIDI,
   Changements et Taille dans un tiroir (roue dentee ; contraire au retour 2) ; c) garder les curseurs a crans actuels.
2. Reglages de chaque role : a) quatre en facade, les autres derriere "Plus" (replie par defaut, garde par role) ;
   b) tout visible ; c) un mode Simple / Avance pour toute la fenetre.
3. Macros : a) toujours visibles, noms d'une ligne ; b) repliables en une ligne fine (valeurs seules) ; c) comme
   aujourd'hui.
4. Morceau : a) une seule ligne, tonalite puis forme et parties ; b) une seule ligne, forme puis tonalite (l'ordre de
   ton retour du 04/12) ; c) deux lignes comme aujourd'hui.
5. Selecteur d'accords : a) une rangee compacte sous la partition, une seconde rangee (duree, motif, saisie) quand une
   case est ouverte ; b) dans la colonne de droite, un onglet "Accord" a cote de "Progressions" (la partition gagne encore 48
   points ; contraire a ton retour 8 du 04/12, "un bandeau sous la partition") ; c) comme aujourd'hui.
6. Banque : a) etiquettes plus basses, 8 lignes de liste ; b) styles dans un menu a cocher, liste
   plus haute encore ; c) comme aujourd'hui.
7. Libelles : a) minuscules en police de texte (12), capitales seulement pour les titres de zone ; b) tout en capitales
   (actuel, porte a 12 points).
8. Vocabulaire : a) les renommages de 2.6 (Chef / Pupitre sans "Mode", Envoie, Changements, Repart, Longueur des notes,
   Rythme, Parties) ; b) au cas par cas dans tes annotations ; c) garder les noms actuels.
9. Pied de fenetre : a) l'aide du controle survole ; b) l'etat (actuel, deja en haut a droite).
10. Role affiche et role joue : a) joue = point orange (et le menu en haut), affiche = cadre clair ; b) comme aujourd'hui
    (barre orange = joue, nom en blanc = affiche).

## 8. Annotations de Fx sur la maquette (07-08/12/2026, conv. et commentaires de l'artefact)

Retour detaille de Fx, donne dans la conversation DROZ LAB et sur la maquette (commentaires), applique au fur et a mesure
dans la maquette (meme lien, version du 08/12 vers 0 h 40, copie dans `docs/maquette-epuree/`). Il remplace les
questions de la section 6 partout ou il tranche. Fait foi pour les etapes BA1 a BA3 de `CHAINE-7.md`.

En-tete (une seule ligne, le second bandeau disparait)
- A gauche : COMPOST, puis Chef | Pupitre (curseur a cases) avec une bulle du nombre de pupitres en haut a droite de
  "Pupitre", puis le role joue. "DROZ" retire du titre ; Lecture et BPM retires (Live les montre).
- "Envoie" fusionne dans le menu du role joue : les roles, puis "Tous les roles".
- A droite : Changements (Direct | Mesure | Cycle), Taille % (100 | 125 | 150 | 200), Ecoute (casque, curseur, tout a
  droite), puis un menu Preferences (roue) : Port MIDI, Chiffrage (Classique | Moderne), fond de partition (Noir |
  Papier) et le mode Assigner MIDI.
- Tous les choix en curseurs a cases (rendu de Chef | Pupitre), tous les boutons a la meme hauteur, l'intitule de
  chaque choix centre AU-DESSUS du bouton, jamais a gauche (regle generale, lignes Morceau et Parties comprises).

Macros
- Ouvertes par defaut, les 8 potards visibles meme non assignes. Page "Libre" par defaut : Macro 1 a 8, sans texte
  "libre" ; une macro prend le nom de ce qu'on lui assigne, plusieurs assignations par macro possibles.
- De sans texte ; "Annuler" devient une fleche retour a cote du de (annule le dernier tirage).
- Mode Assigner (point 15 des retours sur la 0.1.5, propose par Claude et retenu) : bandeau "clique un reglage, puis un
  potard ou un pad du controleur", la macro prend le nom du reglage. A cadrer dans BA1 (MIDI learn de l'hote ou du plugin).

Morceau et parties
- Ligne MORCEAU (repliable, fleche comme MACROS) : Tonalite (tonique + mode) et Progression (grille en cours dans un
  bouton qui ouvre la banque en panneau flottant, curseur Presets crante "5 / 20", de).
- Ligne PARTIES : le menu Forme juste a gauche des cases de parties ; les cases a la largeur de leur nom (aucune
  troncature), Enchainer a droite.
- Boutons a la largeur de leur texte (mode, forme), jamais tronques.

Menus
- Tout ce qui ouvre un menu porte une petite fleche vers le bas ; un clic ouvre un vrai menu (plus de "valeur suivante au
  clic"). Au-dela d'environ 10 choix, le menu passe en colonnes (remplies colonne par colonne).

Banque de progressions (panneau flottant)
- Pleine largeur pour la partition ; la banque s'ouvre depuis la ligne Morceau.
- Styles = filtres en petites pastilles, tous allumes par defaut, eteints barres (pas d'orange).
- "Fonctions : toutes" (ex "Toutes familles") : ce que fait la grille ; les styles disent ou elle se joue.
- Liste compacte, une ligne par grille : n, grille, familles, Part (probabilite donnee par le moteur, pas une part de
  morceaux : verifie sur `compost catalogue` le 08/12), avec une barre relative a la plus courante.
- "Commune -> Rare" devient "Presets" (defilement de presets, sans le dire), en crans, valeur "n / N", jamais en %.

Partition
- Rendu de partition classique : figures de notes (rondes, blanches, noires, croches, pointees), hampes et ligatures,
  cle (sol, fa, batterie), armure du mode, 4/4, barres de mesure ; fond noir par defaut, papier en option.
- Code couleur par voix, le meme partout (portee, notes, case de motif, nom sous REGLAGES, menu Joue, cadre de la fenetre
  d'un pupitre) : Accords bleu, Basse violet, Arpege vert d'eau, Melodie or, Nappe vert, Contrechant sable, Batterie
  rose. L'orange est reserve a ce qui est choisi ou joue maintenant.
- Ordre des voix (portees, bandeau des voix, menu Joue) par registre, aigu en haut : Melodie, Contrechant, Arpege,
  Accords, Nappe, Basse, puis Batterie tout en bas.
- Clic sur une voix : elle seule, en grand, les autres repliees ; clic sur une autre : y passer ; reclic : tout deplier.
  Portee de hauteur fixe (pas d'agrandissement des signes).
- Croix de suppression a gauche du nom ; M et S (muet, solo) a droite ; "Ajouter une voix" sous la derniere voix, au
  meme endroit que les noms ; bouton Clip au bout de la portee (plus sur les cases de motif).
- Les notes de chaque voix restent dans sa portee (la batterie debordait).
- Reglages d'une case (duree, motif, saisie) en panneau flottant sous la case : rien ne bouge en dessous.

Palette d'accords
- Toujours depliee. "PALETTE D'ACCORDS" ; "Dans la gamme - La eolien" et "Hors gamme - dominantes secondaires et
  emprunts" (ex "Du mode" et "Emprunts").

Bandeau des voix et reglages
- Sept colonnes (Nappe et Contrechant compris), curseurs de motif crantes (un cran par choix) dans la couleur de la voix.
- Les sept cases de motif a la meme largeur (texte 12, flèche toujours visible) : noms longs abreges ("Fond.-quinte",
  "Fond.-5te-8ve", "Arp. montant"), sinon termines par "..." ; le nom complet dans le menu et l'aide. Titre de colonne et
  "· jeu / densite / ordre / motif / rythme" sur la meme ligne, le nom de la voix abrege par "..." s'il manque de place
  (commentaires de Fx du 07/12 vers 23 h 45, maquette mise a jour ; copie du depot rafraichie le 08/12 a l'etape BA1).
- RÉGLAGES suit la voix affichee (choix confirme par Fx apres discussion) ; repliable ; "Plus (n)" ouvre les reglages
  avances.

Pupitre (aligne sur le chef)
- Meme en-tete et memes macros, cadre de la couleur de sa voix ; "Pupitre de <voix> - suit le chef" a la place de Morceau
  et de la palette ; sa portee en grand, les autres repliees ; sa case de motif et ses reglages.

Lisibilite
- Intitules au-dessus des boutons en 11 points au moins, rien sous 12 pour ce qui se lit en jouant (premier retour sur la
  0.1.5).

Test des 5 taches (methode du point 19, avant le code de BA2)
Avec une personne qui compose mais n'a jamais touche un VST ni un DAW, sur la maquette en mode Play, sans aide orale.
Noter pour chaque tache : reussie seule / avec un indice / echec, le temps, la premiere chose cliquee, les mots qui l'ont
arretee.
1. Fais jouer une suite d'accords en sol majeur, puis change-la pour une autre plus rare.
2. Remplace le deuxieme accord par un accord de la palette, et fais-le durer deux fois plus longtemps.
3. Coupe la batterie, puis ecoute la melodie seule.
4. Change la forme du morceau en couplet-refrain avec pont, et passe au refrain.
5. Mets la basse en jeu "Marchante" et regarde sa partition seule, en grand.
Fin : "Qu'est-ce qui t'a surpris ?" et "Quel mot n'etait pas clair ?". Resultats a recopier ici.
Etat au 08/12 (BA2) : pas encore fait, personne de disponible pendant la chaine de nuit ; BA2 est passee sans lui
(regle de CHAINE-7.md : "sinon noter qu'il reste a faire").

## 7. References (lues le 05/12/2026)

- Sound On Sound, test de Scaler 3 : https://www.soundonsound.com/reviews/scaler-music-scaler-3 . Trois pages par etape
  de travail (Browse, Create, Arrange) ; la grille d'accords reste visible partout ; en Arrange une piste par partie et
  les reglages de la piste choisie dans une colonne ; une note retouchee en rouge "ne suit plus les accords".
- Xfer Records, manuel de Cthulhu (PDF, copie Audiofanzine) : https://medias.audiofanzine.com/files/cthulhu-manual-475318.pdf .
  Deux modules empiles (Arp, Chords) chacun ses presets ; une seule zone de dessin et des onglets pour dire ce qu'on y
  dessine. Contre-exemple de vocabulaire : "Pasta", "WTF", "Rand Sel".
- Mixed In Key, guide de Captain Chords : https://mixedinkey.com/?p=13298 . Mots simples (Complexity, Humanize, Key and
  Scale) ; trois onglets (Chords, Rhythm, Velocity) sur une seule grille ; Humanize n'apparait qu'a la selection d'un
  accord ; les parties sont des plugins relies, les sections (couplet, refrain) changent partout a la fois.
- Ableton, manuel de Live 12, Racks : https://www.ableton.com/en/live-manual/12/instrument-drum-and-effect-racks/ .
  16 macros, 8 visibles par defaut ; une macro peut porter un nom et une aide ; la liste des chaines choisit ce qu'on
  edite, la zone "Chain select" ce qu'on entend ; un Rack se replie en sa barre de titre.
- Ableton, manuel de Live 12, instruments et effets : https://www.ableton.com/en/live-manual/12/working-with-instruments-and-effects/ .
  Appareils repliables par double-clic sur le titre, vues etendues derriere une fleche.
- iZotope, documentation d'Ozone 9, Master Assistant : https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/master-assistant/index.html .
  Trois choix en mots simples avant de tout regler (Modules, Intensity, Destination), puis accepter ou annuler.
- Sound On Sound, test d'Ozone 11 Advanced : https://www.soundonsound.com/reviews/izotope-ozone-11-advanced . La chaine
  des modules en bande, un temoin d'activite et un interrupteur par module ; Elements ne montre que quelques macros.
- Cableguys, manuel de ShaperBox 3 (PDF) : https://www.cableguys.com/downloads/Cableguys-ShaperBox-3-Manual.pdf?v=3.3.1 .
  Une barre d'icones, un module ouvert a la fois dans le grand panneau ; marche et suppression au survol ; reglages fins
  dans un panneau ouvert par une fleche ; une barre d'aide en bas decrit le controle survole.
- Nielsen Norman Group, video "Progressive Disclosure" : https://www.nngroup.com/videos/progressive-disclosure/ .
  Montrer d'abord l'essentiel, reporter le secondaire : on apprend plus vite, on se trompe moins.
- Interaction Design Foundation, "Progressive Disclosure" (resume de Nielsen 2006) :
  https://ixdf.org/encyclopedia/progressive_disclosure.html . Un seul chemin vers chaque option, l'acces au second
  niveau evident ; peu de mesures publiees de l'effet.
- Apple, Human Interface Guidelines, Layout : https://developer.apple.com/design/human-interface-guidelines/layout .
  Ordonner par importance (le plus important en haut a gauche), aligner, grouper par espace ou separateur, divulgation
  progressive ; pas de commande critique en bas de fenetre.

Non lus (page refusee ou illisible le 05/12) : l'article NN/g "Progressive Disclosure" (texte), Material Design 3
typographie (page sans texte sans JavaScript), le manuel officiel de Scaler, Neutron, HalfTime, PanCake. Rien n'en est
tire.
