# Compost : palier 4 (refonte de l'interface, roles et voix elastiques, rythmique)

Cadrage ecrit par Claude le 03/12/2026 (etape Q de la chaine 4 revisee, tache planifiee, Fx pas derriere l'ecran),
d'apres les retours de Fx sur la 0.1.5 (`../DECISIONS.md`, section "Retours de Fx sur la 0.1.5"), la revision en tete
de `CHAINE-4.md`, `PALIER-3.md` (sections 8 a 10), `CADRAGE-CATALOGUE.md`, `CADRAGE-PARTITION.md` et le code de la
0.1.5 (`src/`, lu le 03/12). Ce document fait foi pour les etapes R a V : chaque etape fait ce que sa lettre dit ici.
Ce qui n'est pas tranche est marque SUPPOSE et repris en "Questions pour Fx" (section 12, option recommandee en
premier). Une reponse de Fx (boucle, conversation, commentaires de la maquette) se recopie dans DECISIONS.md et retire
le SUPPOSE qu'elle tranche.

Maquette cliquable de la nouvelle interface : artefact prive de Fx (canvas Design de claude.ai),
https://claude.ai/artifact/9gKbrwidX4Lq57eeiwr61a ; source copiee dans `../docs/maquette/` (voir son README). Elle sert a
valider la mise en page et le vocabulaire avant le code (retour 19). Section 11 : les 5 taches a y tester.

## 1. Intention

Un maximum de choix (Compost doit pouvoir sequencer quasi n'importe quoi de n'importe quel style), avec une interface
logique, compacte et simple, lisible par un.e compositeur.ice qui n'a jamais touche un VST ni un DAW (retour 19). Trois
idees tiennent toute la refonte :

1. Une seule vue : la partition. Une portee par role, empilees (Accords, Basse, Melodie, Arpege, Batterie...), "+" pour
   en ajouter, "x" pour en retirer (retour 8). Plus de "cadre secondaire", plus de "case n" a part des roles (retour 9).
2. Un panneau a droite qui montre les reglages complets de ce qu'on vient de cliquer : un role (son nom de portee), une
   case (un accord), une partie de la forme, la progression. Rien ne s'ouvre par-dessus, aucune autre fenetre (retour 9).
3. Le vocabulaire du musicien : portee, voix, mesure, forme, partie, motif, phrase, etendue. Pas de "graine", "rang",
   "gate", "texture", "temoin", "emplacement" en facade (retours 5, 6, 13, 14, 19).

## 2. Ce que fait la 0.1.5, lu dans le code (point 10 et chef / pupitre)

### 2.1 "Fixer" et double-clic (retour 10)

Lu dans `src/PluginEditor.cpp` (`Selecteur::ajouter`, `valider`, `choisir`, lignes 451 a 545 de la 0.1.5) : il n'y a
presque aucune difference d'effet. Dans le selecteur d'accords :
- un clic sur un accord le fait entendre et le preselectionne (rien n'est fixe) ;
- le double-clic fixe toujours l'accord double-clique ;
- "Fixer" et Entree (`valider`) fixent d'abord le texte tape dans la saisie s'il y en a un, sinon l'accord
  preselectionne, et sans l'un ni l'autre ils liberent la case ;
- un clic sur l'accord deja fixe (allume) libere la case (retour d'ecoute 10 du 02/12) ;
- un chiffrage tape dans la saisie se fixe par Entree ou "Fixer".
La liste des progressions suit le meme modele (clic : entendre ; double-clic, Entree ou "Choisir" : fixer). Trois
gestes pour une action, d'ou la confusion.

Proposition (un seul geste, question 1) : clic = entendre et essayer (l'accord apparait sur la portee en gris, "a
l'essai") ; reclic sur le meme accord = le garder (il passe en noir, un cadenas sur la case) ; clic sur l'accord garde
= le liberer. Le bouton "Fixer" disparait ; Entree reste pour la saisie au clavier. Meme geste dans la liste des
progressions. C'est le geste de la maquette.

### 2.2 Chef et pupitre : pourquoi "ca semble aleatoire" (retour 2)

Lu dans `PluginEditor::griser()` : sur un pupitre, 24 controles et les 8 emplacements sont grises (tonique, gamme, style, "un peu de",
Commune -> Rare, graine, Nouvelle, accords, sons, duree, motif, texture, la liste, les 7 reglages basse et arpege, les 4
de la melodie, les 8 emplacements), mais pas Chiffrage, Notes communes, Sortie, Temoin, Port, les clips ni le role. Le
partage suit une regle de code (ce qui est range dans le chef contre ce qui est propre a la piste), invisible pour qui
joue : d'ou l'impression d'aleatoire.

Nouveau partage (choix de Fx) :
- Le chef voit et pilote tout : toutes les portees, la forme, le navigateur ; un clic sur une portee passe a cette voix.
- Un pupitre n'affiche que sa voix : sa portee, et dans le panneau les reglages de son role, tous editables, rien de
  grise. Ce qu'il change s'ecrit dans le chef (une seule source de verite, l'etat reste dans le chef) et se voit tout
  de suite sur le chef et sur les autres instances. La bande du haut d'un pupitre dit seulement "Pupitre de la Basse,
  suit le chef" et la tonalite, en lecture.
- Technique (etape R) : le pupitre envoie ses changements au chef par la diffusion existante (`Diffusion`, deja utilisee
  pour la table) ; un nouveau message "reglage de role" porte l'identifiant du reglage et sa valeur, le chef l'applique
  comme une automation (geste complet ; annulable dans l'hote : SUPPOSE, a verifier dans Live). Les reglages restent des parametres du chef ; sur le
  pupitre, les memes identifiants deviennent des miroirs (ecrits par le chef, jamais lus pour composer). SUPPOSE :
  l'automation d'un reglage de role se fait sur le chef (un miroir de pupitre automatise renvoie sa valeur au chef,
  dernier geste gagnant).

## 3. Inventaire des controles de la 0.1.5 et leur sort

44 parametres (ordre de declaration dans `createLayout`, l'identifiant ne change jamais) et 8 controles sans parametre.
"Reserve" : l'identifiant reste declare (un Set ancien se relit), muet ou masque, jamais reutilise pour autre chose.

| # | Identifiant | Nom 0.1.5 | Sort | Ou dans la nouvelle interface |
|---|---|---|---|---|
| 1 | `mode` | Mode (Chef, Pupitre) | Garde, curseur a 2 crans | Bande du haut, a gauche |
| 2 | `role` | Role (ancien, alias) | Reserve (deja alias de `partie`) | Masque |
| 3 | `tonique` | Tonique | Garde | Bande du haut, "Tonalite : La" ; clic = 12 notes visibles en ligne |
| 4 | `sortie` | Sortie (Son role, Les quatre voix) | Fusionne dans "Sorties" (section 8.4) | Panneau du role, rubrique Sortie |
| 5 | `temoin` | Temoin | Renomme "Ecoute" (retour 14) | Bande du haut, icone haut-parleur et curseur de volume |
| 6 | `gamme` | Gamme | Garde ; menu "Modes diatoniques", ordre sombre -> lumineux (section 5) | Bande du haut |
| 7 | `style` | Style (ancien, muet) | Reserve | Masque |
| 8 | `surprise` | Surprise (ancien, muet) | Reserve | Masque |
| 9 | `graine` | Graine | Sort de la facade, reste automatisable (retour 5) | Le de 🎲 la change ; mappable |
| 10 | `accords` | Accords (2 a 8) | Garde, renomme "Accords par tour", rangee de 7 valeurs visibles (plus de 5 options : pas un curseur, section 4.5) | Panneau de la progression |
| 11 | `sons` | Sons (Triades, Quatre sons) | Garde, curseur a 2 crans | Panneau de la progression |
| 12 | `rythme` | Rythme (ancien, muet) | Reserve | Masque |
| 13 | `texture` | Texture | Renomme "Conduite des voix : Classique / En bloc", curseur (retour 13) | Panneau du role Accords |
| 14 | `emplacement` | Emplacement (1 a 8) | Change de sens : "partie jouee" de la forme (1 a 8) (retour 6, section 6) | Bande de la forme ; mappable en pads |
| 15 | `chiffrage` | Chiffrage | Garde, curseur a 2 crans | Au-dessus des portees (la ou se voit son effet) |
| 16 | `communes` | Notes communes | Garde, curseur a 2 crans | Panneau du role Accords |
| 17 | `duree_accord` | Duree d'un accord | Garde comme duree par defaut ; plus une duree par case (retour 12) | Panneau de la progression ; panneau de la case |
| 18 | `motif` | Motif | Garde comme motif du role Accords ; plus un motif par case (retour 12) | Panneau du role ; panneau de la case |
| 19 | `rang` | Commune -> Rare | Fusionne dans le navigateur : la position dans la liste (retour 5) | Navigateur, mappable |
| 20-26, 28-32 | `poids_...` (12) | Poids par style | Gardes ; reglees par les etiquettes de filtre du navigateur (retour 4) | Navigateur (etiquettes) |
| 27 | `port_virtuel` | Port MIDI virtuel | Garde | Panneau "Sorties" |
| 33 | `partie` | Role | Garde : le role de la portee de cette instance | Nom de la portee (clic = changer de role) |
| 34 | `basse_jeu` | Jeu de basse | Garde | Panneau du role Basse, rubrique Jeu |
| 35 | `basse_approche` | Approche de basse | Garde | Panneau du role Basse |
| 36 | `arpege_ordre` | Ordre d'arpege | Garde | Panneau du role Arpege (motif du role) |
| 37 | `arpege_vitesse` | Vitesse d'arpege | Garde | Panneau du role Arpege |
| 38 | `arpege_octaves` | Octaves d'arpege | Garde, curseur a 4 crans | Panneau du role Arpege |
| 39 | `arpege_gate` | Gate d'arpege | Renomme "Notes : detachees <-> liees" | Panneau du role Arpege |
| 40 | `arpege_redemarrage` | Redemarrage d'arpege | Garde, curseur a 4 crans | Panneau du role Arpege |
| 41 | `melodie_densite` | Densité de mélodie | Garde, curseur a 3 crans (Blanches, Noires, Croches) | Panneau du role Melodie |
| 42 | `melodie_ambitus` | Ambitus de mélodie | Renomme "Etendue", montre en notes (section 4.9) | Panneau du role Melodie |
| 43 | `melodie_phrase` | Phrase de mélodie | Garde ; crans 1, 2, 4, 8, 16 mesures, une valeur ancienne hors cran gardee telle quelle et montree entre deux crans (section 4.9) | Panneau du role Melodie |
| 44 | `melodie_ornements` | Ornements de mélodie | Garde | Panneau du role Melodie |

Sans parametre :
- Les 8 boutons d'emplacement : retires ; remplaces par la bande des parties de la forme (section 6).
- "Nouvelle" : devient 🎲 (retour 5), a cote du navigateur.
- Menus "Style" et "Un peu de" : retires (retour 4) ; leurs poids passent par les etiquettes du navigateur.
- Liste des progressions et curseur Commune -> Rare : fusionnes dans le navigateur (section 4.4).
- Selecteur d'accords : devient le panneau de la case (meme contenu : suggestions, accords du mode, emprunts, saisie).
- Clips a tirer (un par role) : gardes, une poignee "glisser vers le DAW" au bout de chaque portee.
- Menu des ports : dans le panneau "Sorties".
- Ligne d'etat : gardee en bas, en phrases courtes.

Nouveaux parametres prevus (declares apres `melodie_ornements`, par l'etape qui les cree) : `sorties` (etape S,
section 8.4), `rythmique_style`, `rythmique_densite`, `basse_kick`, `remplissage` (etape T), `forme` (etape U), un
parametre "muet" par role si Fx le veut (question 7). La taille de fenetre n'est pas un parametre : elle est dans
l'etat (regle du depot). La duree et le motif par case vivent
dans l'etat de la progression (comme les accords fixes), pas en parametres.

## 4. La nouvelle interface (ce que montre la maquette)

### 4.1 Mise en page

De haut en bas, a 100 % dans 1100 x 720 points :
- Bande du haut : Chef / Pupitre ; Tonalite ; Mode (gamme) ; Forme ; Ecoute (volume du son interne) ; taille (100 %,
  125 %, 150 %, 200 %) ; etat (lecture, BPM, pupitres vus).
- A gauche, le navigateur de progressions (section 4.4), repliable.
- Au centre : la bande de la forme (Intro, Couplet, Refrain...), puis les portees empilees, une par role, avec le
  chiffrage au-dessus de la premiere. La partie jouee et la case jouee sont surlignees.
- A droite : le panneau de ce qui est selectionne.
- En bas : la ligne d'etat.

### 4.2 Portees par role (retour 8)

Chaque role a sa portee (cle de sol ou de fa selon le registre du role, une portee de percussion a lignes pour la
Batterie) ; le nom du role est a gauche de la portee, cliquable : il ouvre le panneau du role, ou un double-clic change
de role. "+" sous la derniere portee ajoute un role (menu : Accords, Basse, Melodie, Arpege, Batterie, et plus tard
Nappe, Contrechant) ; "x" sur une portee la retire (le role ne joue plus, ses reglages sont gardes). Un role peut etre
pose et muet (bouton haut-parleur de la portee) : "un role ne s'applique pas forcement". Sur un pupitre : sa seule
portee.

### 4.3 Panneau lateral (retour 9)

Il change selon le clic :
- nom de portee : les reglages complets du role (motif du role par familles, jeu, registre, sortie) ;
- case (un accord sur n'importe quelle portee) : l'accord de cette case (suggestions, accords du mode, emprunts,
  saisie), sa duree et son motif (retour 12), le geste unique "garder / liberer" ;
- partie de la forme : ses mesures, sa progression, ses repetitions ;
- progression (dans le navigateur) : accords par tour, sons, duree par defaut.
Le panneau a un titre en clair ("Basse : comment elle joue", "Case 3 : IV, fa majeur"), et chaque reglage une phrase
d'aide en dessous, sans jargon.

### 4.4 Navigateur de progressions unifie (retours 4 et 5)

Une seule liste remplace "Commune -> Rare", "Graine", "Nouvelle", "Style", "Un peu de" et le tableau Progressions :
- les progressions classees de la plus commune a la plus rare pour les reglages courants (comme la liste de l'etape G),
  une ligne chacune : chiffrage en grand, familles en petit, petites etiquettes de style en gris ;
- en haut, des etiquettes de filtre (Pop rock, Jazz, Blues, Latin, Folk, Soul funk, Classique, Electro, Hip-hop,
  Reggae, Metal, Punk) : une etiquette allumee oriente le classement (poids 100 %), plusieurs se melangent ; aucune
  allumee = tous les styles. Ce sont les 12 parametres `poids_...`, rien d'autre ;
- 🎲 tire une progression pres de la position courante (ce que faisait "Nouvelle" via la graine) ;
- la position dans la liste est le parametre `rang` (automatisable, mappable : un bouton du controleur parcourt la liste
  de la plus commune a la plus rare) ; la graine reste un parametre automatisable, hors facade.
Le moteur du navigateur (rang commun -> rare, etiquettes ponderees, identifiant stable d'une progression) est l'etape U.

### 4.5 Curseurs cranes (retour 7)

Partout ou il y a 5 options au plus : un curseur a crans dont toutes les options sont ecrites sous lui (Chef / Pupitre,
Triades / Quatre sons, Classique / En bloc, Tenues / Rejouees, Classique / Moderne, 1/2 / 1 / 2 mesures, Blanches /
Noires / Croches, Octaves 1 a 4, les 4 redemarrages). Au-dela (motifs, modes, formes, vitesses) : une liste en grille
dans le panneau, groupee, ou l'option courante est visible sans ouvrir de menu. L'etape R fait les curseurs a 5
options au plus dans l'interface actuelle (droz::ui, a ajouter a l'habillage commun si le composant manque : PR
`commun:`).

### 4.6 Duree et motif par case (retour 12)

Le panneau de la case porte "Duree de cet accord" (crans : comme la progression, 1/2, 1, 2 mesures) et "Motif de cet
accord" (comme le role, ou un motif de la liste). Une case qui differe porte une marque discrete sur la portee. Etat :
deux champs par case dans la progression (version_etat montee, un etat ancien les lit "comme la progression").
Construction : chaine 5 (l'interface d'abord, V), sauf si Fx le met plus tot (question 6).

Fait a l'etape Y de la chaine 5 (0.1.15) : durees comme la progression, 1/2, 1, 2, 4 mesures ; motif comme le role ou
un motif de la liste ; marque discrete (coin creux) ; les deux menus sont dans le bandeau du selecteur. Plus 4 mesures
pour le reglage Duree (defaut neuf) et un gate des accords (retour 14 du 04/12).

Ornements d'accords (retour 14 du 04/12), cadres a l'etape Y, a construire. Sources lues le 04/12 : Wikipedia
"Nonchord tone" et "Added tone chord". Proposition : un curseur "Ornements" des accords, 0 a 100 % (0 par defaut), la
chance qu'un accord porte un ornement, tire avec la graine (deterministe), parmi :
- appoggiature : la voix du haut attaque un degre au-dessus (ou au-dessous) de sa note et la rejoint au premier
  temps suivant (accentuee, resolue par degre) ;
- note ajoutee : une note de plus dans l'accord, add9 (seconde au-dessus de la fondamentale) ou add6, sans septieme ;
- anticipation : la voix du haut de l'accord suivant jouee une croche avant le changement.
Mise en oeuvre proposee : une ligne d'ornements calculee par le chef (comme l'arpege), jouee sur le canal des accords
avec eux ; les notes de la table ne changent pas.

### 4.7 Notes jouables (retour 11)

Trois volets, dans cet ordre : (1) clic sur une tete de note = on l'entend seule, clic ailleurs dans la case = l'accord
(deja en 0.0.6, garde sur toutes les portees) ; (2) les notes MIDI qui entrent dans le plugin s'affichent sur la portee
du role, en couleur de survol, le temps qu'elles sonnent (etape R) ; (3) edition des notes dans la portee (glisser une
tete de note d'un degre, la note devient une contrainte et la conduite se refait autour, decision du 02/12 sur la
Partition) : chaine 5.

Volet 3 fait a l'etape Z de la chaine 5 (0.1.17) : sur un chef, une tete de note de la portee Accords se glisse ; elle
s'aimante sur le son de son accord le plus proche, et au lacher elle devient une note imposee (regle
`voix-note-imposee` : seules les dispositions qui la portent restent candidates, la conduite se refait autour, une
note impossible est refusee avec la regle et la raison). Cerclee d'orange ; double-clic : liberee ; "Annuler la note".
SUPPOSE (question 28) : on glisse vers un autre son de l'accord, pas d'un degre de la gamme.

### 4.8 Renommages (retours 3, 13, 14)

- "Modes d'eglise" -> "Modes diatoniques" (section 5).
- "Texture : Voix independantes / Voix en fusion" -> "Conduite des voix : Classique / En bloc". Verifie contre le code
  (`moteur/include/compost/voix.h`, enum `Texture`, et `moteur/src/voix.cpp`) : "independantes" applique les regles de
  Huron 2001 comme des fautes (les voix s'entendent separees : unissons, mouvements directs, quintes et octaves
  paralleles evites) ; "fusion" rend licites seulement l'unisson, les mouvements directs et les paralleles (pads, power
  chords), le croisement, l'espacement et la tessiture restent des fautes. En automatique, le mode change aussi le
  nombre de voix : une voix par son de l'accord en fusion, au moins 4 en voix independantes. Le nom propose est fidele
  pour l'essentiel ; l'aide du curseur dira ces deux effets.
- "Temoin" -> "Ecoute" (icone haut-parleur et volume, dans la bande du haut : c'est le son interne pour entendre sans
  synthe). SUPPOSE, question 4.

### 4.9 Melodie (retour 16)

Ce qui n'est pas intuitif aujourd'hui : l'ambitus est un nombre de demi-tons ("12 dt") et la phrase un nombre de
mesures sans lien visible avec la forme. Proposition :
- "Etendue" montree en notes : deux poignees sur un petit clavier ou une portee, "de Mi4 a Mi5", avec l'octave par
  defaut ; la valeur stockee reste le nombre de demi-tons (11 a 19), le registre bas suit le role ;
- "Phrase" en crans 1, 2, 4, 8, 16 mesures, et "Forme de la phrase" (question 9 de PALIER-3.md tranchee le 03/12 :
  aa' d'abord, puis aa', ab, aaba, abac, periode, phrase-sentence en reglages, d'apres les formes documentees) : un
  dessin de lettres (a a') au-dessus de la portee de la melodie montre ou commence chaque phrase ;
- "Densite" en curseur a 3 crans, "Ornements" en curseur 0 a 100 %.
Moteur de la forme de phrase : chaine 5 (la recherche "regarder ce qui existe" se fait avant, sources lues).
[04/12, etape ZM, 0.1.18 : fait. "Etendue" en notes (menu "Mi3 a Re#4"...), "Forme" a part de "Phrase", Densite en
4 crans (Rondes a Croches), plus Notes de passage, Silences, Notes repetees (Liees), Glide. Sources lues le 04/12 : Open
Music Theory (The sentence ; Phrase archetypes), Berklee Online (Mastering Melody), Attack Magazine (Legato synths).
Pas de dessin de lettres au-dessus de la portee : a la chaine 6.]

### 4.10 Mappage live (retour 15)

Les reglages utiles en jeu sont des parametres de l'hote (mappables dans Live en curseur ou en pads) et la maquette les
marque d'un petit point : partie jouee de la forme (`emplacement`, pads : une partie par pad), position dans le
navigateur (`rang`), 🎲 (`graine`), tonique, mode, motif, conduite des voix, densite de la melodie, ornements, et pour
la rythmique densite et remplissage. Un role muet ou actif par pad : SUPPOSE, parametre par role a ajouter (question 7).

### 4.11 Taille (retour 1)

Paliers 100 %, 125 %, 150 %, 200 % (boutons dans la bande du haut) et coin redimensionnable entre les paliers. Taille de
texte minimale : 12 points a 100 % pour toute etiquette, 14 pour les noms de notes et les chiffrages (aujourd'hui 10 a
11 par endroits). La taille choisie est gardee dans l'etat (regle du depot). Mise en oeuvre : `setResizable` avec
`ComponentBoundsConstrainer` a rapport fixe, et une transformation d'echelle de l'editeur (`setTransform` sur un
composant contenu, SUPPOSE : `setScaleFactor` est prevu pour l'echelle fixee par l'hote) pour les paliers, la mise en
page restant calculee a 100 %. Etape R.

## 5. Modes diatoniques, du plus sombre au plus lumineux (retour 3)

Ordre des modes diatoniques, sourcé : "From darkest (with the most diminished, or lowered, notes) to lightest (with the
most augmented, or raised, notes), the modern modes are Locrian, Phrygian, Aeolian (minor), Dorian, Mixolydian, Ionian
(major), and Lydian" (Penn State, Bad Music Math, "The modes", 01/10/2023, [M1]) ; meme ordre en sens inverse chez Open
Music Theory, "ordered from brightest to darkest (lydian to locrian)" [M2]. Chaque pas abaisse une note d'un demi-ton
(John Baez, journal d'aout 2023 [M3] ; Anton Schwartz [M4]).

Critere calcule pour les autres gammes : l'ecart au majeur, somme en demi-tons des degres altérés par rapport au majeur
du meme numero (b = -1, # = +1, bb = -2), calcule sur les degres de `savoir/modes/` (calcul de Claude, 03/12). Pour une
gamme de 7 notes, c'est la "sum brightness" de Paul Sherrill (Modal Color Theory, Journal of Music Theory 2025, paquet R
musicMCT [M5]) moins 38 ; sur les diatoniques il redonne exactement l'ordre cite (Locrien -5 ... Lydien +1). A egalite :
tierce mineure avant tierce majeure (critere tire de [M2]), puis l'ordre de la base. Sherrill departage les egalites par
une seconde mesure (voice-leading brightness) : pas reprise, SUPPOSE.

Menu Gamme propose (affichage seulement : la valeur stockee reste le rang dans `modesDuPlugin`, un Set ancien sonne
pareil). Groupes gardes, chacun trie du plus sombre au plus lumineux (ecart entre crochets) :
- Modes diatoniques : Locrien [-5], Phrygien [-4], Eolien [-3], Dorien [-2], Mixolydien [-1], Ionien [0], Lydien [+1]
- Fx : Fx mineur+ [-3]
- Pentatoniques : Pentatonique mineure [-2], Union pentatonique [-2, tierces mineure et majeure], Pentatonique majeure [0]
- Mineur harmonique et ses modes : Superlocrien bb7 [-7], Locrien becarre 6 [-4], Phrygien dominant [-3], Mineur
  harmonique [-2], Dorien #4 [-1], Ionien #5 [+1], Lydien #2 [+2]
- Mineur melodique et ses modes : Altere [-6], Locrien becarre 2 [-4], Dorien b2 [-3], Mixolydien b6 [-2], Mineur
  melodique [-1], Lydien dominant [0], Lydien augmente [+2]
Question 3 : garder les familles, ou une seule liste de 25 triee par ecart.

## 6. Forme du morceau (retour 6)

### 6.1 Ce que disent les sources (lues le 03/12/2026)

- Summach (MTO 17.3, 2011 [F1]) : Top 20 annuels Billboard 1955 a 1989, 700 morceaux : 202 AABA (29 %), 93 strophiques
  (13 %), le reste couplet-refrain et autres ; pre-refrain dans 60 % des couplets-refrains a la fin des annees 1980.
- Reprise de Summach (NYT, republie par HNN [F2]) : 42 % des tubes en couplet-refrain fin des annees 1960, 84 % fin
  des annees 1980.
- de Clercq 2017 (corpus RS 200, JMT 61:2 [F3]) : couplet dans 90 a 99 % des morceaux, refrain 59 a 68 %, pont 31 a
  38 %, pre-refrain environ 6 % (selon l'analyste).
- Hit Songs Deconstructed : pont dans 44 % du Top 10 du Hot 100 au 1er semestre 2024 [F4] ; le post-refrain est le lieu
  du crochet dans 63 % en 2025 [F5] (relu par l'etape U : ce n'est pas la simple presence d'un post-refrain).
- Covach, "Form in Rock Music: A Primer" [F6] : recul de l'AABA dans les annees 1960, blues 12 mesures modele du rock
  des annees 1950, formes composees (AABA dont chaque A est couplet-refrain) dans les annees 1970 ; sans chiffres.
- EDM-98 (arXiv 2603.08759, 2026 [F7]) : sections Intro, Build-up, Drop, Breakdown, Outro definies, sans ordre type ni
  frequence. Jazz : theme-solos-theme (OpenLearn [F8]). Rondo : ABACA et rondo-sonate ABACABA, "les plus courantes"
  (Open Music Theory, Rondo [F15], lu par l'etape U) ; le chapitre [F9] ne nomme que AABA, strophique et
  couplet-refrain (relu par l'etape U).
- Rien de lisible dans McGill Billboard, SALAMI, Harmonix, Hooktheory, Chordify ou Moises sur la frequence des formes ;
  la these UNT "Form in Popular Song, 1990-2009" n'etait pas lisible.
- Concurrents lus : Captain Chords (sections couplet, pre-refrain, refrain, drop [F10]), Hookpad (sections nommees
  libres [F11]), Scaler 3 (pas de sections en juillet 2025 [F12]), Cthulhu (aucune forme [F13]), Live 12 (generateurs
  MIDI sans sections [F14]). Aucun ne propose de formes toutes faites classees par frequence.

### 6.2 Liste des formes (de la plus courante a la moins courante)

Classement : chiffres ci-dessus pour les 5 premieres (pop et rock anglophones, hits Billboard, epoques melangees : 1955-1989 pour AABA et strophique, 2024-2025 pour pont et post-refrain), puis ordre de Claude
pour les formes propres a un style (SUPPOSE, faute de donnees comparables). Le filtre de style du navigateur met en
tete les formes de ses styles. [Etape U : la colonne # est le numero stable de la forme (reglage `forme`), pas son
rang ; le couplet-refrain sans pont passe avant la forme avec pont, le pont manquant dans 56 a 69 % des morceaux ; le
pre-refrain reste devant l'AABA pour les tubes depuis les annees 1980 (de Clercq 2017 n'en voit qu'environ 6 % dans le
corpus Rolling Stone, toutes epoques).]

| # | Forme | Parties | Styles | Donnee |
|---|---|---|---|---|
| 0 | Boucle (une seule partie) | Boucle | tous (comportement actuel) | defaut, un Set 0.1.x s'ouvre ainsi |
| 2 | Couplet-refrain | Intro, Couplet, Refrain, Couplet, Refrain, Refrain, Outro | pop, rock, hip-hop chante | deduit (pont absent dans 56 a 69 %) |
| 1 | Couplet-refrain avec pont | Intro, Couplet, Refrain, Couplet, Refrain, Pont, Refrain, Outro | pop, rock, R&B, country | 84 % couplet-refrain fin 1980 ; pont 31 a 44 % |
| 3 | Couplet, pre-refrain, refrain | Intro, Couplet, Pre-refrain, Refrain, Post-refrain, Couplet, Pre-refrain, Refrain, Post-refrain, Pont, Refrain, Outro | pop actuelle | pre-refrain dans 60 % des couplets-refrains fin 1980 ; le post-refrain porte le crochet dans 63 % du Top 10 2025 |
| 4 | AABA (32 mesures) | Intro, A, A, B, A, Outro | standards, jazz, pop 1950-1960 | 29 % (1955-1989) |
| 5 | Strophique (AAA) | Intro, Couplet, Couplet, Couplet, Couplet, Outro | folk, blues, chanson | 13 % (1955-1989) |
| 6 | Blues 12 mesures | Intro, Chorus x n, Outro | blues, rock'n'roll | sans chiffre |
| 7 | AABA composee | Intro, (Couplet, Refrain) x 2, Pont, Couplet, Refrain, Outro | rock 1970 | sans chiffre |
| 8 | Electro : montee et drop | Intro, Montee, Drop, Break, Montee, Drop, Outro | house, EDM, techno | sections sourcees, ordre SUPPOSE |
| 9 | Theme, solos, theme | Intro, Theme, Solo x n, Theme, Coda | jazz | sans chiffre |
| 10 | Rondo | A, B, A, C, A | classique | sans chiffre |

### 6.3 Comment ca marche

"Emplacement" (8 cases) devient "partie jouee" : chaque partie de la forme est un emplacement (sa progression, ses
reglages), la bande de la forme montre les parties dans l'ordre, un clic en fait la partie jouee (ou la prochaine, au
debut de la mesure suivante en lecture : SUPPOSE). Deux parties de meme nom partagent leur progression (couplet 1 et
couplet 2), d'ou 8 parties distinctes au plus. Le parametre `emplacement` (1 a 8) garde son sens pour l'hote : une
automation ancienne change toujours de case. Un Set 0.1.x s'ouvre en forme "Boucle" avec ses 8 emplacements nommes
"Partie 1" a "Partie 8". Lecture enchainee de la forme entiere (le morceau qui avance tout seul) : question 5. Moteur et
donnees : etape U ; interface : etape V puis chaine 5.

## 7. Rythmique (retour 17)

### 7.1 Ce que disent les sources (lues le 03/12/2026)

- Carte General MIDI des percussions [R1] : 36 grosse caisse, 38 / 40 caisse claire, 39 clap, 37 side stick, 42
  charley ferme, 44 charley au pied, 46 charley ouvert, 49 / 57 crash, 51 ride, toms 41 a 50, 54 tambourin, 56 cloche,
  75 claves. Le Groove MIDI Dataset (Magenta, CC BY 4.0 [R2]) range ses notes sur le canal 10 et regroupe en 9 classes
  (kick, snare, 3 toms, charley ferme et ouvert, crash, ride) : la reduction retenue pour Compost.
- Patrons sur 16 pas (une mesure 4/4) relevés : house four-on-the-floor (kick sur les 4 temps, clap 2 et 4, charley
  ouvert sur les contretemps [R3][R4][R5]), rock (kick 1 et 3, snare 2 et 4, charley en croches [R3]), boom bap et
  hip-hop [R3][R6], trap en demi-tempo avec roulements de charley [R3][R7][R8], reggae one drop (rien sur le 1, kick et
  rim sur le 3 [R9][R10]), steppers [R11], drum and bass two-step [R3][R12], dembow [R13][R14], funk [R3], shuffle en
  triolets [R15], jazz (ride, charley au pied sur 2 et 4, grosse caisse "feathered" [R16]), bossa (E(5,16) [R17][R18]).
  Grilles detaillees : a recopier par l'etape T dans `savoir/` avec leurs sources, apres ecoute de controle (certaines
  sont converties de temps en pas). Sans grille sourcee : techno, afrobeat (a extraire du Groove MIDI Dataset, qui a un
  style afrobeat etiquete), spang-a-lang exact.
- Kick et basse [R19][R20][R21] : "the bass should follow the kick", note pour note ou en tissant autour ; en
  four-on-the-floor (house, trance) la basse se place sur les contretemps entre les kicks ; en trap la 808 et le kick
  forment presque un seul son ; en DnB une note de basse sur chaque kick ; ducking : la basse baisse a chaque kick
  (environ 3 dB naturel, plus = pompage voulu) ; kick et basse doivent avoir des frequences dominantes differentes.
- Remplissages [R22][R4][R10][R8][R14] : toutes les 4, 8 ou 16 mesures, aux transitions de section ; crash avec kick au
  debut de la section suivante ; roulement de snare en doubles en tech-house ; roulement de charley en trap.
- Groove : syncope moyenne = envie de bouger maximale (Witek et al., PLoS ONE 2014 [R23]) ; rythmes euclidiens
  (Toussaint 2005 [R24]) : E(3,8) tresillo, E(5,16) bossa, E(7,12) cloche.

### 7.2 Ce que fait la voix Batterie

Un role de plus (portee de percussion a lignes : kick, snare, charley, crash/ride), sorti sur le canal 10 aux numeros GM
ci-dessus. Reglages (panneau du role) : style du patron (liste groupee par style, du plus simple au plus dense, comme
les motifs) ; densite (curseur) ; "Basse et kick" en curseur a 3 crans : Suit (basse posee sur les kicks : rock, funk,
DnB, trap), Evite (basse sur les contretemps : house, techno, trance), Libre (deduction de Claude, pas une source ;
defaut d'apres le style du patron, SUPPOSE) ; remplissage (aucun, toutes les 4, 8 mesures, a chaque fin de partie de la
forme). Grille commune : la basse et le motif d'accords lisent les accents du patron (critere de Fx : coherence
rythmee entre les voix). Distincte du strumming (decision du 02/12). Ducking MIDI (retour 18) : plus tard.

### 7.3 Etape YB (chaine 5) : jeux de basse, vitesse, reglages pratiques, ternaire (04/12/2026)

Sources lues le 04/12 : LANDR, "10 bassline styles every producer should know" ; Yamaha, "What to do when there's no bass
player" et "How to play shuffles on bass" ; Wikipedia, "Tumbao" et "Boogie" ; Guitar World, "A crash course in reggae
bass" ; Dummies, "Reggae-style grooves on the bass guitar" ; Puget Sound, "Pedal point" ; Attack Magazine, "Low end
theory" (4, bass as lead) ; Open Music Theory, "Swing rhythms" ; Drive DROZ de Fx, "FLX_MIDI v1 - spec et montage"
(macro Vitesse : ClipRate, /4 a x4). Le patch Max "cliprate" lui-meme n'est ni dans le depot ni dans le Drive (seule sa
spec) : la vitesse suit le principe ecrit (lecture du patron multipliee, calee sur la mesure).

Inventaire des motifs de basse classiques et leur sort (regles `basse-jeu`, `basse-jeu-dessins`) :

| Motif (source) | Dans Compost |
|---|---|
| Tenue, 808 tenue (LANDR : "808", son tenu, trap) | Tenue (depuis 0.1.2) ; le 808 = Tenue + "Basse et kick" Suit sur un patron trap |
| Pedale (Puget Sound : note tenue a travers les harmonies) | Pedale (0.1.16) : la tonique, une seule attaque |
| Pulsee, croches (LANDR "heavy eighths", Yamaha fig. 2) | Pulsee (0.1.2), Croches (0.1.16) |
| Contretemps (basse entre les kicks du four-on-the-floor, section 7.1) | Contretemps (0.1.16) ; aussi "Basse et kick" Evite |
| Octaves disco (LANDR "octaves", Attack Magazine "I Feel Love") | Octaves (0.1.2) |
| Fondamentale-quinte (LANDR, Yamaha fig. 4) | Fondamentale-quinte (0.1.2) |
| 1-5-8 (Yamaha, Lynda "root-fifth-octave") | Fondamentale-quinte-octave (0.1.16) |
| Arpege 1-3-5 (Yamaha : les trois sons de l'accord, montant et descendant) | Arpege 1-3-5 (0.1.16) |
| 1 et 3, et le "et" du 4 (Yamaha fig. 1, ex. 2) | Poussee (0.1.16) |
| Reggae, drop one (Guitar World, Dummies) | Reggae (0.1.16 ; rythme deduit, SUPPOSE) |
| Tumbao (Wikipedia : les deux contretemps du tresillo) | Tumbao (0.1.16 ; l'accord suivant anticipe au 4, SUPPOSE) |
| Funk, "on the one" (LANDR "Bootsy", Yamaha fig. 3) | Funk (0.1.16 ; un dessin parmi d'autres, SUPPOSE) |
| Shuffle, boogie (Wikipedia, Yamaha fig. 6) | Shuffle (0.1.16 ; 1 3 5 6 7 6 5 3, SUPPOSE) |
| Walking bass | Marchante (0.1.2) |
| Suivre le kick (LANDR "follow the bass drum") | "Basse et kick" Suit (0.1.10) |
| Doubles croches roulantes (LANDR "trance"), croches pointees (LANDR "dotted eighths") | pas encore : candidats (question 26) |
| Basse melodique (LANDR "the melodic") | hors perimetre : c'est un role melodique |

Vitesse de la batterie (regle `batterie-vitesse`) : /4, /2, x1, x2, x4, reglage `batterie_vitesse`. x2 : le patron joue
deux fois par mesure, chaque pas deux fois plus court ; /2 : une mesure du patron sur deux mesures. Le patron repart a
chaque section ; un remplissage garde x1 (une transition doit rester lisible). La basse qui suit le kick (Suit, Evite)
suit le kick lu a la vitesse choisie.

Reglages pratiques de la batterie, candidats lus dans les sources (a trancher, question 24) :
- Swing : la seconde croche (ou double croche) retardee, de 50 % (droit) a environ 67 % (ternaire, rapport 2:1) ; "le
  rapport varie selon le morceau et l'interprete, plus egal aux tempos rapides" (Open Music Theory).
- Force des fantomes : 0 a 100 % de la force des notes fantomes (Yamaha : le shuffle Purdie tient a ses "notes
  fantomes syncopees sur la caisse claire" ; LANDR : "Bootsy", notes fantomes entre les appuis).
- Ouverture du charley : remplacer une part des charleys fermes des contretemps par des ouverts (section 7.1 : house,
  charley ouvert sur les contretemps).
- Variation toutes les n mesures : deja couverte par le Remplissage (4, 8, fin du cycle) ; une variation plus legere
  (un kick deplace) serait un autre reglage.
- Densite : deja couverte par le curseur du patron (du plus simple au plus dense).

Ternaire (retour 19 de Fx : un bouton qui fait passer le morceau en triolets, "repartition intelligente du 3") :
proposition, pas construite a l'etape YB (elle touche les cinq roles : etape a part, en tete de la chaine 6).
- Principe (Open Music Theory, Yamaha) : en ternaire, la croche se joue en "quasi-triolet", la premiere environ deux
  fois plus longue que la seconde ; un shuffle est "tout en triolets". Les valeurs longues (noire et plus) ne bougent
  pas : seules les subdivisions du temps changent.
- Repartition proposee : batterie, le patron shuffle ou un patron a douze pas du meme style s'il existe, sinon les
  doubles croches ramenees aux croches ternaires ; basse, les croches en longue-courte (le jeu Shuffle l'est deja), les
  noires inchangees ; arpege, vitesse 1/8 devient 1/8t (les vitesses en triolets existent deja) ; accords, les motifs a
  croches passent en longue-courte ; melodie, garde ses durees longues, ses croches en longue-courte.
- Mise en oeuvre proposee : un reglage "ternaire" (Droit / Ternaire), et un seul calcul commun dans le moteur qui
  deplace toute attaque tombant sur la seconde croche d'un temps (ou la deuxieme et la quatrieme double croche) vers
  le tiers de temps qui suit ; chaque role garde son jeu. Questions 25 et 27.

## 8. Roles et voix elastiques, critique, pupitre qui force, sorties (ancien contenu, garde)

### 8.1 Voix elastiques (etape S)

Le nombre de voix de la conduite suit les roles poses : une melodie posee, les accords passent a trois voix sous elle
(SUPPOSE : trois, deux si la melodie descend sous sol4) ; une basse posee qui ne suit pas le motif, la voix grave des
accords se libere (les accords gardent au moins 3 sons, decision du 03/12, reponse 2). Le critique et la conduite
s'adaptent au nombre de voix ; un Set 0.1.x sans melodie ni basse independante sonne pareil (test d'etat).

### 8.2 Critique "melodie contre accords" (etape S)

Valide par Fx le 03/12 : il signale et propose, ne corrige rien d'office. Regles (identifiant, source, niveau a fixer
par S sur sources lues) : doublure de la note de melodie par une voix d'accord a l'unisson ou a l'octave proche
(`critique-doublure`), croisement d'une voix d'accord au-dessus de la melodie (`critique-croisement`), seconde mineure
ou neuvieme mineure entre melodie et accord sur un temps fort (`critique-seconde`), densite (trop de notes attaquees
ensemble, `critique-densite`). Affichage : une ligne d'avis sous la portee de la melodie, les notes en cause marquees,
et la proposition (monter ou baisser la voix d'accord, laisser) en un clic dans le panneau.

### 8.3 Pupitre qui force (reponse 1 c du 03/12, revue par le retour 2)

Avec le nouveau partage (section 2.2), "forcer" ne demande plus de mode a part : un pupitre edite les reglages de son
role, ils s'ecrivent dans le chef. Reste pour plus tard : un pupitre qui garde un reglage different du chef (couche
locale) ; pas prevu dans cette chaine (SUPPOSE, question 8).

### 8.4 Sorties combinables (reponse 7 du 03/12)

Panneau "Sorties" (sur le chef) : tout dans un canal ; par role (Basse 1, Accords 2 avec 2 a 4 voix, Arpege 3,
Melodie 4, Batterie 10) ; tout separe en voix monophoniques (canaux 1 a 16). Remplace `sortie` (2 valeurs) par un
nouveau parametre `sorties` (3 valeurs) ; `sortie` reserve, un Set ancien converti ("Son role" -> "par role", "Les
quatre voix" -> "par role" avec la meme table). Etape S (moteur) puis V.

### 8.5 Dette laissee par P

- La recherche des temps faibles de la melodie reste exponentielle dans le moteur (le plugin borne la grille a 4
  temps) : etape S, si la forme de phrase l'exige ; sinon chaine 5.
- A deux mesures par accord, la deuxieme mesure compte comme un changement pour les ornements : etape S.
  [Essaye a l'etape S puis retire : compter seulement les vrais changements d'accord change la melodie de recettes
  sans nouveau reglage (6 variantes sur 270 avec des accords repetes, relecture du 03/12), contre la regle "meme
  recette, meme fichier". A refaire derriere une version de recette ou un reglage, chaine 5. La recherche des temps
  faibles reste exponentielle : la forme de phrase ne l'exige pas encore, chaine 5.]

## 9. Etapes et "c'est fait quand"

- R (fx/compost-retouches-016, version 0.1.6) : taille par paliers et coin (4.11) ; menu "Modes diatoniques" dans
  l'ordre de la section 5 ; chef / pupitre (2.2 : le pupitre n'affiche que les reglages de son role, rien de grise,
  edition renvoyee au chef) ; "Conduite des voix" en curseur ; "Ecoute" (ex-Temoin) ; geste unique garder / liberer
  (2.1) ; notes MIDI entrantes sur la portee (4.7, volet 2) ; 🎲 ; curseurs cranes a 5 options au plus. Fait quand :
  tests verts, pluginval 5, un Set 0.1.5 rouvert sonne pareil, capture a 100 % et 150 % comparee a docs/habillage.png
  et envoyee, Release verifiee.
  [Fait le 03/12 en 0.1.6 (PR de fx/compost-retouches-016) : detail dans NOTES.md, "Etape R". Ecarts : la synchro du
  pupitre passe par des atomiques de `Partage` plutot que par `Diffusion` ; "Ecoute" sans icone ; le pied et les
  boutons de droz::ui restent a 10-11 points (PR `commun:` a faire).]
- S (fx/compost-voix-elastiques-moteur) : 8.1, 8.2, 8.4 dans le moteur, regles sourcees et testees, ligne de commande
  et MCP. Fait quand : tests du moteur verts, recettes existantes identiques au bit pres, rendu MP3 d'une recette avec
  melodie avant / apres.
  [Fait le 03/12 en 0.1.7 (moteur 0.16.0, PR de fx/compost-voix-elastiques-moteur) : detail dans NOTES.md, "Etape S".
  MIDI et MusicXML des recettes existantes identiques a l'octet ; les rapports des recettes avec melodie gagnent la
  section "Melodie contre accords" (ajout seul). Ecarts : 8.1 "deux voix si la melodie descend sous sol4" non fait
  (accords d'au moins 3 sons, decision du 03/12) ; 8.5 non fait (voir 8.5).]
- T (fx/compost-rythmique-moteur) : section 7 dans le moteur, patrons dans `savoir/` avec sources, relation kick /
  basse, export canal 10, rendu MP3 par style. Fait quand : chaque patron a une source et un test, rendu ecoute par
  Claude (verification des grilles converties).
  [Fait le 03/12 en 0.1.8 (moteur 0.17.0, PR de fx/compost-rythmique-moteur) : detail dans NOTES.md, "Etape T". 20
  patrons dans 12 styles et 2 remplissages, chacun avec sa source et un test ; grilles relues dans le MIDI et rendu
  verifie (kicks a l'intervalle attendu). Ecarts : la grille commune ne touche que la basse (les accords ne lisent pas
  encore les accents) ; pas de partie de batterie dans la partition MusicXML (etape V) ; afrobeat et spang-a-lang
  exact sans grille sourcee ; 4/4 seulement.]
- U (fx/compost-catalogue-formes-moteur) : navigateur unifie (4.4) et formes (section 6) dans le moteur, identifiant
  stable d'une progression, compatibilite des etats. Fait quand : liste classee identique a celle de la 0.1.5 pour les
  memes reglages, formes dans `savoir/` avec leurs sources, un etat 0.1.5 relu.
  [Fait le 03/12 en 0.1.9 (moteur 0.18.0, PR de fx/compost-catalogue-formes-moteur) : detail dans NOTES.md, "Etape U".
  Liste du navigateur = catalogue de la 0.1.5 ligne a ligne (test `navigateur`, quatre reglages dont jazz et un peu de
  latin) ; identifiant `p1:` + accords en ecriture de reference ; un etat 0.1.5 (cases x0 a x7 dans le mode) retrouve
  sa progression sous d'autres poids ; 11 formes dans `savoir/formes/formes.json`, sources relues le 03/12. Ecarts :
  pas de parametre `forme` ni d'emplacements renommes dans le plugin (etape V) ; la boucle ne change rien au son.]
- V (fx/compost-interface-1) : si Fx a annote la maquette, premiere tranche de la refonte (portees par role, + / x,
  panneau lateral, role Batterie) ; sinon role Batterie dans l'interface actuelle. Puis CHAINE-5.md.
  [Fait le 03/12 en 0.1.10 (PR de fx/compost-interface-1) : Fx a valide la direction de la maquette sans annotation
  detaillee (DECISIONS.md, "Maquette du palier 4") ; la premiere tranche retenue est le role Batterie avec sa portee de
  percussion (le premier element de la maquette qui n'existait pas), dans la mise en page actuelle. Portees empilees, + /
  x et panneau lateral : chaine 5, premiere etape (CHAINE-5.md). Detail dans NOTES.md, "Etape V".]

## 10. Hors perimetre de cette chaine

Duree et motif par case dans le moteur (sauf question 6), edition des notes dans la portee, forme de phrase de la
melodie au-dela de aa', sidechain / ducking MIDI, courbes de messages MIDI, grooves (retour 18), Nappe et Contrechant,
lecture enchainee de la forme entiere (question 5).

## 11. Maquette : quoi tester (5 taches de compo)

La maquette (l'artefact, source dans `docs/maquette/`) est une page sans moteur : donnees d'exemple, sons de controle
simples (clic = on entend). Les 5 taches, a faire sans lire d'aide, puis noter ce qui a bloque :
1. Choisir une progression pop un peu moins commune que la premiere, l'ecouter, la garder.
2. Remplacer le 3e accord par un autre, puis le rendre a la progression.
3. Ajouter une basse, lui donner un jeu "Fondamentale-quinte", puis la retirer.
4. Choisir la forme "Couplet-refrain avec pont" et passer au refrain.
5. Passer en pupitre Melodie, changer l'etendue et la phrase, revenir au chef et verifier que ca a suivi.
Annoter : commentaires de l'artefact, ou reponse dans la conversation DROZ LAB ; Claude recopie dans DECISIONS.md.

## 12. Questions pour Fx

A choix, option recommandee en premier, suivie en SUPPOSE jusqu'a la reponse.
[04/12 : questions 1 a 9 et 12 tranchees par Fx (DECISIONS.md, "Questions de PALIER-4.md tranchees avant la chaine 5") :
1 a, 2 a, 3 a, 4 a, 5 c (les deux, interrupteur "enchainer"), 6 a, 7 a, 8 a, 9 a, 12 a. Restent 10 et 11.]

1. Geste pour garder un accord (retour 10) : a) clic = entendre et essayer, reclic = garder, clic sur l'accord garde =
   liberer (recommande, un seul geste) ; b) clic = garder tout de suite (annulable) ; c) garder la 0.1.5.
2. Pupitre (retour 2) : a) ses changements s'ecrivent dans le chef, tous les pupitres du meme role suivent (recommande) ;
   b) un pupitre peut garder sa propre valeur (couche locale, plus tard).
3. Menu des modes : a) familles gardees, chacune du plus sombre au plus lumineux (recommande, section 5) ; b) une seule
   liste de 25 triee par ecart au majeur.
4. Nom de "Temoin" : a) "Ecoute" avec un haut-parleur, en haut (recommande) ; b) "Son interne" ; c) "Pre-ecoute".
5. Forme : a) on choisit la partie jouee a la main ou par pad (recommande pour la chaine 4) ; b) le morceau enchaine
   tout seul les parties de la forme en lecture ; c) les deux, avec un interrupteur.
6. Duree et motif par case : a) chaine 5, apres la refonte (recommande) ; b) des l'etape U.
7. Mappage des roles : a) un parametre "muet" par role, mappable en pad (recommande) ; b) pas de mappage des roles.
8. Pupitre qui force (reponse 1 c) : a) inutile avec le retour 2, on l'abandonne (recommande) ; b) on garde l'idee pour
   la chaine 5.
9. (etape T) Accords et batterie : a) les accords gardent leur motif, seule la basse se cale sur le kick (recommande
   pour l'instant : le motif d'accords est deja sur la meme grille de doubles croches) ; b) le motif d'accords prend
   les accents de la caisse claire ou du clap ; c) une option par style.
10. (etape T) Charley ouvert et ferme au meme pas : a) l'ouvert seul (recommande, fait) ; b) les deux.
11. (etape T) Basse et kick quand le jeu de basse est choisi a la main : a) le jeu garde la main, Libre (recommande,
   fait) ; b) le style decide toujours.

12. (etape V) Device Max et Batterie : le menu Role du device ne regle que `partie` ; une piste mise en Batterie dans
   la fenetre de Compost n'en sort par le device qu'en choisissant un autre role que celui d'avant (meme valeur = rien
   n'est envoye). a) refaire le device avec un choix Batterie relie au reglage `batterie` (recommande, avec la refonte
   de la chaine 5) ; b) un reglage "piste" a 16 valeurs qui remplace `partie` et `batterie`, et un nouveau device ;
   c) laisser ainsi (le role se choisit dans la fenetre de Compost).

13. (etape W, chaine 5) Durees sur les portees : a) notation proportionnelle, une tete a la date de la note et un
   trait pour sa duree, comme un piano roll pose sur la portee (recommande, fait en 0.1.11 : lisible meme avec un
   arpege en doubles croches) ; b) de vraies figures de notes (hampes, ligatures, silences), plus proche d'une partition
   imprimee, a graver dans une etape a part ; c) les deux, au choix dans le bandeau.
14. (etape W) Clic dans une case d'une portee : a) il choisit aussi le role de la piste, le chiffrage se clique pour
   changer d'accord sans changer de role (recommande, fait) ; b) seul le nom de la portee change le role.
15. (etape W) Portees d'une instance neuve : a) les cinq (recommande, fait : on voit tout ce que Compost joue) ;
   b) Accords, Basse et Melodie seulement, les autres par "+".
16. (etape WB) Curseur de motif des accords et de la batterie : a) du plus simple au plus dense toutes familles
   confondues (attaques par mesure), le menu dessous range par familles (recommande, fait en 0.1.12) ; b) le curseur
   suit l'ordre du menu, famille apres famille.
17. (etape WB) Nombre d'accords, Sons et Duree du cycle : a) avec les autres reglages des Accords, visibles quand la
   portee Accords est choisie (fait en 0.1.12, faute de place ailleurs avant l'etape X) ; b) toujours visibles, sur la
   ligne de la tonalite, quand l'etape X l'aura refaite (recommande a terme).
18. (etape WB) Selecteur d'accords sans case choisie : a) le bandeau reste, en palette a ecouter et a glisser
   (recommande, fait : rien ne saute, on glisse sans cliquer d'abord) ; b) le bandeau disparait et la partition prend
   sa place.
19. (etape WB) Notes communes de la basse : a) un reglage a part pour la basse, Rejouees par defaut, les accords
   restent Tenues (lecture du retour 13, fait) ; b) un seul reglage pour la piste, Rejouees par defaut partout.
20. (etape WB) "Conduite des voix" : a) garder le nom, avec la phrase qui dit l'effet du choix (fait) ; b) "Mouvement
   des voix : Separees / Ensemble" ; c) "Voix : Choeur / Bloc".

21. (etape Y) Ornements d'accords, lesquels : a) les trois (appoggiature, note ajoutee, anticipation), tires au hasard
   seme (recommande) ; b) un menu pour choisir le type, le curseur pour la quantite ; c) seulement les notes ajoutees.
22. (etape Y) Gate des accords au-dela de 100 % (notes liees qui se chevauchent) : a) non, 10 a 100 % (recommande,
   fait) ; b) jusqu'a 200 % comme l'arpege.
23. (etape Y) Un accord de plusieurs cases avec un jeu de basse (pulsee, marchante) ou un arpege "a chaque accord" :
   a) ils repartent a chaque case de la grille (fait, simple) ; b) ils suivent l'accord entier (a construire).

24. (etape YB) Reglages pratiques de la batterie (section 7.3) : a) Swing et Force des fantomes (recommande : les deux
   qu'on regle le plus souvent sur une boite a rythmes) ; b) a, plus l'Ouverture du charley ; c) seulement le Swing.
25. (etape YB) Ternaire : a) un reglage pour toute la piste, qui deplace les secondes croches au tiers de temps dans
   tous les roles (recommande, section 7.3) ; b) un reglage par role ; c) seulement batterie et basse.
26. (etape YB) Jeux de basse candidats : a) ajouter doubles croches roulantes (trance) et croches pointees, sources
   LANDR (recommande) ; b) assez de jeux pour l'instant ; c) d'autres a nommer.
27. (etape YB) Les rythmes deduits (reggae, tumbao, funk, ordre du shuffle) : a) garder et ecouter (recommande) ;
   b) en proposer deux variantes par style, au menu.

28. (etape Z) Glisser une tete de note dans la portee : a) elle va sur un autre son de son accord, l'accord reste le
   meme et la conduite se refait autour (recommande, fait en 0.1.17) ; b) elle va d'un degre de la gamme, quitte a
   devenir une note etrangere (l'accord change : il faudrait le rechiffrer, add9, sus4...) ; c) les deux, b avec une
   touche (Alt).
29. (etape Z) La basse dans la portee : a) elle ne se glisse pas, elle porte le renversement choisi par l'accord
   (recommande, fait) ; b) la glisser change le renversement de l'accord (I -> I6).

30. (etape ZM) Forme de la phrase : a) un reglage a part, "Forme" (Egale, ab, aaba, abac, Periode, Sentence,
   Melangee), Egale par defaut (recommande, fait en 0.1.18 : on garde la Phrase pour la longueur) ; b) Sentence par
   defaut (la melodie accelere vers chaque cadence) ; c) fondre longueur et forme dans un seul menu.
31. (etape ZM) Glide : a) un interrupteur, chevauchement fixe d'une triple croche (recommande, fait : le temps de
   glissement se regle sur le synthe) ; b) un curseur de chevauchement ; c) en plus, un pitch bend (chaine 6).
32. (etape ZM) "Etendue du bas vers le haut" : a) l'etendue ecrite en notes, de la plus grave a la plus aigue ("Mi3 a
   Re#4"), la plus resserree par defaut, toujours au milieu du registre (recommande, fait) ; b) un second reglage qui
   monte ou descend la fenetre dans le registre (la melodie plus grave ou plus aigue), bas par defaut.

## 13. Suppositions (SUPPOSE)

- Etape ZM : questions 30 a 32, choix a ; b = un cran plus rapide que a (plus lent en croches), c = deux crans ;
  Sentence : presentation un cran sous la densite, continuation deux crans au-dessus d'elle ; notes de passage sur une
  tierce ou une quarte seulement ; silence = la note coupee a sa moitie ; notes repetees Liees par defaut pour tous
  (instance neuve et Set d'avant : decision "Continuite des Sets").

- Etape Z : questions 28 et 29, choix a ; une note imposee vaut tant que sa case joue l'accord sur lequel elle a ete
  posee (sinon elle dort) ; Annuler sans Retablir (32 changements), pas de raccourci clavier (le clavier sert au
  selecteur) ; le message d'un refus reste 9 secondes sous les chiffrages.

- Etape YB : questions 24 a 27 en attente (rien de construit qui en depende) ; rythmes deduits des jeux reggae, tumbao,
  funk et ordre du shuffle (regle basse-jeu-dessins) ; menu des jeux de basse par familles et echelle du curseur.
- Etape WB : questions 16 a 20, choix a ; hauteur du selecteur 102 points et du bandeau des motifs 138 (la partition
  garde environ 290 points sur un chef a 100 %, cinq portees a interligne reduit : a revoir quand l'etape X range le
  haut de la page).
- Automation d'un reglage de role faite sur le chef ; miroir du pupitre renvoye au chef, dernier geste gagnant (2.2).
- Ordre des formes 6 a 10 et ordre des sections de la forme electro (6.2).
- Changement de partie au debut de la mesure suivante en lecture (6.3).
- "Basse et kick" par defaut d'apres le style du patron ; le mode "Libre" (7.2).
- Trois voix d'accord sous une melodie (8.1) ; "deux si la melodie descend sous sol4" abandonne a l'etape S (au moins
  3 sons, decision du 03/12) : le plafond reste do4 et le critique signale les croisements.
- Etape S : avis du critique sur les notes de temps fort ou d'au moins un temps ; doublure = voix haute a l'unisson, ou
  a l'octave d'une note a la suivante ; seuils de densite (plus de 5 notes dans moins de 18 demi-tons) sans source.
- Egalites d'ecart au majeur departagees par la tierce puis l'ordre de la base (section 5).
- Tailles de texte minimales 12 et 14 points a 100 % (4.11).
- Etape T : accords hors de la grille commune (question 9) ; charley ouvert prioritaire (question 10) ; jeu de basse
  ecrit = Libre (question 11) ; en Suit, une attaque gardee au changement d'accord sans kick ; en Evite, la basse au
  milieu entre deux kicks ; remplissage house (kick et charleys gardes, paliers de force deduits) ; techno roulante
  (positions lues dans un texte sans grille).

## Sources (toutes lues le 2026-12-03)

Modes :
- [M1] Penn State, Bad Music Math, "The modes" (01/10/2023) : https://sites.psu.edu/badmusicmath/2023/10/01/the-modes
- [M2] Open Music Theory, "Intro to Diatonic Modes" : https://viva.pressbooks.pub/openmusictheory/chapter/intro-to-diatonic-modes-and-the-chromatic-scale/
- [M3] John Baez, journal d'aout 2023 : https://math.ucr.edu/home/baez/diary/august_2023.html
- [M4] Anton Schwartz, "Harmonic Brightness & Darkness" : https://antonjazz.com/brightness-darkness/
- [M5] musicMCT (Sherrill), brightness_comparisons : https://rdrr.io/cran/musicMCT/man/brightness_comparisons.html ;
  Sherrill, Modal color theory : https://collections.lib.utah.edu/details?id=2717465

Formes :
- [F1] Summach, "The Structure, Function, and Genesis of the Prechorus", MTO 17.3 (2011) : https://www.mtosmt.org/issues/mto.11.17.3/mto.11.17.3.summach.php
- [F2] HNN (article du NYT republie) : https://hnn.us/article/179560
- [F3] de Clercq, "Interactions between Harmony and Form in a Corpus of Rock Music", JMT 61:2 (2017) : https://www.midside.com/publications/declercq_2017_jmt.pdf
- [F4] Hit Songs Deconstructed, Hot 100 Top 10 2024 Mid Year : https://hitsongsdeconstructed.com/wp-content/uploads/2024/08/Hot-100-Top-10-2024-Mid-Year-Trend-Highlights.pdf
- [F5] Hit Songs Deconstructed, State of the Hot 100 Top 10 2025 : https://www.hitsongsdeconstructed.com/wp-content/uploads/2026/01/The-State-of-the-Hot-100-Top-10-2025-Year-End-Report-Highlights.pdf
- [F6] Covach, "Form in Rock Music: A Primer" : https://www.personal.kent.edu/~sbirch/Theory/21341%20CMT/Form%20in%20Rock%20Music.pdf
- [F7] EDMFormer / EDM-98, arXiv 2603.08759 : https://arxiv.org/html/2603.08759v1
- [F8] OpenLearn, "Form in instrumental jazz" : https://www.open.edu/openlearn/history-the-arts/introduction-music-theory-1-form/content-section-9 (adresse corrigee par l'etape U)
- [F9] Open Music Theory, "Intro to Form in Popular Music" : https://viva.pressbooks.pub/openmusictheory/chapter/intro-to-form-in-popular-music/
- [F10] Captain Chords : https://mixedinkey.com/captain-plugins/how-to-guide/captain-chords/
- [F11] Hookpad 3 : https://www.hooktheory.com/hookpad-3-user-guide
- [F12] Forum Scaler : https://forum.scalermusic.com/t/tutorials-for-traditional-song-structures/23244
- [F13] Manuel Cthulhu : https://medias.audiofanzine.com/files/cthulhu-manual-475318.pdf
- [F14] Manuel Ableton Live 12, MIDI Tools : https://www.ableton.com/live-manual/12/midi-tools
- [F15] Open Music Theory, "Rondo" (lu le 2026-12-03 par l'etape U) : https://viva.pressbooks.pub/openmusictheory/chapter/rondo/

Rythmique :
- [R1] Carte GM des percussions : https://notebook.zoeblade.com/General_MIDI_Percussion_Map.html
- [R2] Groove MIDI Dataset : https://magenta.tensorflow.org/datasets/groove
- [R3] Native Instruments, drum patterns : https://www.native-instruments.com/blogs/blog/drum-patterns
- [R4] MusicRadar, four-to-the-floor : https://www.musicradar.com/how-to/how-to-program-6-different-four-to-the-floor-grooves
- [R5] Wikipedia, Four on the floor : https://en.wikipedia.org/wiki/Four_on_the_floor_(music)
- [R6] Wikipedia, Boom bap : https://en.wikipedia.org/wiki/Boom_bap
- [R7] Tidal, What makes trap trap : https://tidal.com/magazine/article/what-makes-trap-trap/1-72722
- [R8] LANDR, trap hats : https://blog.landr.com/trap-hats
- [R9] One drop rhythm : https://www.wikiwand.com/en/articles/One_drop_rhythm
- [R10] MusicRadar, one drop : https://www.musicradar.com/how-to/how-to-program-a-typical-one-drop-reggae-beat-and-add-fills
- [R11] Soundbrenner, steppers : https://www.soundbrenner.com/blogs/articles/steppers-rhythm
- [R12] MusicRadar, jungle et DnB : https://www.musicradar.com/how-to/how-to-program-6-different-jungle-and-drum-n-bass-grooves
- [R13] Wikipedia, Dembow : https://en.wikipedia.org/wiki/Dembow_beat
- [R14] MusicRadar, reggaeton : https://www.musicradar.com/news/beat-building-how-to-produce-a-reggaeton-beat
- [R15] Soundbrenner, blues shuffle : https://www.soundbrenner.com/blogs/articles/blues-shuffle
- [R16] Marshall University, rhythm section roles : https://www.marshall.edu/music/files/Rhythm-Section-Roles-in-standard-swing.pdf
- [R17] MusicRadar, bossa nova : https://www.musicradar.com/how-to/how-to-program-and-transfer-authentic-bossa-nova-beats
- [R18] Toussaint, Banff 2005 : https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf
- [R19] MusicRadar, drums and bass : https://www.musicradar.com/how-to/how-to-program-drums-and-bass-to-work-well-together
- [R20] Sound on Sound, mix tips kick and bass (P. White, 2011) : https://www.soundonsound.com/techniques/mix-tips-kick-bass
- [R21] Ableton, sidechain compression part 1 (2018) : https://www.ableton.com/en/blog/sidechain-compression-part-1/
- [R22] MusicRadar, drum fills : https://www.musicradar.com/tuition/tech/learn-how-drum-fills-work-in-5-easy-steps-639154
- [R23] Witek et al., PLoS ONE 9(4) e94446, 2014 : https://doaj.org/article/743d9013fbde436999b78a244c718d37
- [R24] Toussaint, Bridges 2005 : https://archive.bridgesmathart.org/2005/bridges2005-47.html
