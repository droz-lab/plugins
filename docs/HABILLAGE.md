# Habillage des plugins Droz

Tous les plugins Droz se ressemblent : meme fond, memes polices, memes controles, meme en-tete. Ce qui distingue un plugin, c'est son nom et son visuel anime, pas ses couleurs.

Tout est dans `libs/droz_ui/include/droz/ui.h` (`droz::ui`). La planche ci-dessous montre chaque brique.

![Planche de l'habillage](habillage.png)

## La regle

L'habillage Droz est obligatoire pour tous les plugins du depot, quel que soit l'auteur : a la creation, et a chaque mise a jour.

- Un plugin se monte avec `droz::ui`. Pas de couleur, de police ni de controle dessine en dehors.
- Un plugin plus ancien, pas encore a la charte, y passe a sa prochaine mise a jour.
- Une envie differente (autre couleur, autre police, nouveau controle) se propose pour tout le monde dans une PR `commun:`. Pas d'exception dans un seul plugin.
- `python tools/droz.py verifier` liste les plugins qui s'en ecartent.

### Seule exception : les plugins importes

Un plugin ne ailleurs et importe dans le Droz Lab (ex. la suite CCB de yoy, dans `plugins/CCB/`) garde son habillage d'origine : il est aussi partage hors du collectif, et doit y rester le meme.

- Son `plugin.json` le dit : `"importe_de": "<d'ou il vient>"` (ex. `"CCB"`). `verifier` ne le signale plus comme un ecart.
- L'exception ne vaut que pour l'habillage. Fiche, tests communs, pluginval et regles de code s'appliquent comme a tout plugin du depot.
- Un plugin cree dans le Droz Lab n'est pas un plugin importe, meme s'il en reprend du code.

## D'ou ca vient

Du site [drozrecordz.com](https://drozrecordz.com) : memes couleurs, memes polices, meme logo. Un plugin Droz se reconnait comme une page du site.

Donc : fond presque noir, texte blanc casse, traits fins, et l'orange du site comme seule couleur vive.

## Couleurs

| Nom | Valeur | Usage |
|---|---|---|
| `background` | #0E0F11 | fond de la fenetre (fond du site) |
| `panel` | #22262B | cadres, menus, fond du visuel |
| `line` | #3A4047 | filets, pistes des potards et curseurs, etat eteint |
| `dim` | #8E979F | libelles, texte secondaire |
| `text` | #ECEFF1 | texte, reperes, matiere du visuel |
| `accent` | #FF5B1F | valeur d'un controle, etat allume, tete de lecture |
| `ok` | #9CCF63 | etat "en place" (installe, a jour) : un texte ou un filet, jamais en fond. Ajoute pour le Droz Software Center (11/12/2026, Zomban) |

Ces couleurs suffisent a un effet simple. Un plugin qui montre beaucoup de choses a la fois (les generateurs du live) a en
plus des couleurs **par sens**, voir « La serie du live » : Zomban, 24/12, « ne met pas tout en orange, on a fait des
changements de couleurs car c'etait necessaire ».

Couleurs de pistes : `colours::track (i)`, 8 teintes (la 1 est l'orange). Seulement pour distinguer plusieurs courbes ou pistes superposees dans un meme visuel (ex. les courbes de Courbes) : un trait, un point, une pastille. Jamais en fond ni en decoration.

- Aucune autre couleur dans un plugin, aucune couleur ecrite en dur. Un besoin qui revient s'ajoute dans `ui.h` par une PR `commun:`.
- L'orange veut dire "ca joue" ou "c'est regle ici". Jamais en decoration ; en fond, seulement un choix ou un bouton allume.
- Controle desactive : meme dessin a 35 % d'opacite.

### Habillage vegetal (Humus)

Demande par Fx le 30/12/2026 : Humus et Compost vont ensemble, avec le meme code couleur (Compost a pris sa variante, « terre », ci-dessous). C'est
une variante de cette charte, dans `droz::ui`, qu'un plugin active dans son `plugin.json` : `"habillage": "vegetal"`.
Sans cette ligne, un plugin garde l'habillage de base et rien ne change pour lui.

![Planche de l'habillage vegetal](habillage-vegetal.png)

| Nom | Base | Vegetal | Usage |
|---|---|---|---|
| `background` | #0E0F11 | #0C110D | fond |
| `panel` | #22262B | #151C15 | cadres, menus, boutons eteints |
| `line` | #3A4047 | #33402F | filets, pistes |
| `dim` | #8E979F | #95A28B | libelles |
| `text` | #ECEFF1 | #E9EEE0 | texte, reperes |
| `valeur` | orange | #A9BD94 | arc d'un potard, course d'un curseur |
| `choix`, texte `surChoix` | orange, texte sombre | #3C5433, texte clair | bouton choisi, case cochee |
| `accent` | #FF5B1F | #FF5B1F | dans le vegetal : seulement ce qui joue (tete de lecture, note, frappe) |

- `colours::role (Role::basse)` donne la couleur d'une voix : Basse violet, Accords bleu ciel, Arpege turquoise, Melodie
  jaune, Batterie rose, Nappe vert, Contrechant sable, FX gris clair. Meme voix, meme couleur partout. Une pastille, un nom,
  un trait, des notes : jamais en fond, jamais pour autre chose qu'une voix dans un plugin qui montre des roles.
- Libelles, boutons et titres de cadre en Hanken Grotesk, avec une seule majuscule (`libelle`, `policeLibelle`). Lexend Exa
  reste au nom du plugin.
- Pas encore adaptes, ils gardent l'orange et les capitales : `Curseur`, `PadXY`, `BoutonIcone`, `EnteteOnglets`. A adapter le
  jour ou un plugin vegetal s'en sert.
- A plat : pas de contour autour d'un bouton, pas de lueur, pas de degrade, pas de texture ajoutee. Une image de plante vient
  d'une vraie planche (herbier, libre de droits, source notee dans le plugin), jamais d'une image generee.

### Habillage terre (Compost)

Demande par Fx le 31/12/2026 : Compost vient avant la plante, son imaginaire est le sol. `"habillage": "terre"` dans
`plugin.json` reprend tout l'habillage vegetal (formes, libelles, couleurs de role, l'orange garde pour ce qui joue) et
change seulement les fonds : un brun de terre a la place du vert.

![Planche de l'habillage terre](habillage-terre.png)

| Nom | Terre | Usage |
|---|---|---|
| `background` | #0F0C09 | fond |
| `panel` | #1B150F | menus, boutons eteints, rangee choisie |
| `line` | #5A4938 | filets, pistes, lignes d'une portee |
| `dim`, `text` | #C4B6A2, #F0E8DA | libelles, texte |
| `valeur`, `choix` | #CFB083, #74542F | ce qui est regle, ce qui est choisi |
| `contour` | `text` a 16 % | bord d'un bouton ou d'un menu : il le detache d'une image de sol (`line` ailleurs) |

- Des filets plutot que des cadres : une zone se separe de la suivante par un trait `line` d'un point. Un cadre plein reste
  pour ce qui flotte (menu, panneau).
- L'image (une vraie planche, comme dans le vegetal) reste sur les cotes. Jamais derriere une portee, une grille ou un texte.
- Une rangee de macros peut descendre a des potards de 34 points, nom et valeur a leur droite.

### Les tableaux

La charte part des tableaux de Clara, l'artiste du Droz (Fx, 30/12/2026) : fond noir peint, reseaux de fils blancs, quelques
coulees de couleur, un trait orange. Elle est d'accord pour qu'on s'en serve ici, dans ce depot public.

![Fond tire d'un tableau, sable, papier](habillage-fond.png)

| Brique | Ou | Usage |
|---|---|---|
| `Fond` | `droz/fond.h` | le tableau en fond de fenetre, a la place de `fillAll (colours::background)`. En option : `Fond fond;` dans l'editeur, `fond.dessiner (g, getLocalBounds())` dans `paint` |
| `sable` #D9B796 | `ui.h` | une voix ou une piste de plus, quand les 8 de `track()` ont deja un sens (prevu pour le Contrechant de Compost). Tire des ocres du tableau, eclairci a la clarte des pistes |
| `papier` #ECEFF1, `encre` #0E0F11 | `ui.h` | fond clair d'une partition ou d'un document, au choix de la personne, jamais la fenetre entiere. `surPapier (couleur)` assombrit une couleur de piste pour s'y lire |

- Le visuel, les cadres (`panel`) et les panneaux flottants restent unis. Un potard ou un libelle isole peut se poser sur le
  fond ; une zone dense (rangees, grille, curseurs fins) va dans un cadre : les filets `line` s'y perdraient.
- L'image est deja assombrie : son noir est `background`, et `dim` y garde un contraste de 4,7 sur 1 ou plus (99,9 % des
  points). Ne pas l'eclaircir, ne pas l'animer. Elle ajoute 160 Ko a chaque plugin.
- Un autre tableau s'ajoute par une PR `commun:`, avec le meme traitement, dans `libs/droz_ui/images/`.

## Polices et logo

Les deux polices du site, libres (SIL OFL), embarquees dans chaque plugin : le rendu est le meme sur Windows, Mac et Linux.

| Fonction | Police | Tailles | Usage |
|---|---|---|---|
| `caps(taille)` | Lexend Exa | 15 nom du plugin, 10 boutons, 9 libelles | titres et libelles courts, en capitales avec `upper()` |
| `body(taille)` | Hanken Grotesk | 13 valeurs et menus, 11 pied et version | valeurs, menus, textes |

- Le logo Droz est dans l'en-tete de chaque plugin (`drawHeader`), jamais redessine ni remplace par du texte.
- Libelle d'un controle : un mot, deux au plus.
- Texte accentue : `juce::String::fromUTF8`, et `droz::ui::upper` pour les capitales.

## Mesures

Grille de 4 pixels. Les valeurs sont dans `droz::ui::metrics`.

| Nom | Valeur | |
|---|---|---|
| `header` | 44 | en-tete |
| `footer` | 24 | pied |
| `margin` | 16 | bord de la fenetre |
| `gap` | 12 | entre deux controles |
| `knobWidth` x `knobHeight` | 84 x 108 | un potard avec libelle et valeur |
| `row` | 24 | bouton, menu, curseur horizontal |
| `stroke` | 2 | arcs, pistes, courbes |
| `corner` | 3 | arrondi des cadres |

## La fenetre chez l'hote

`droz/fenetre.h` (Fx, 02/01/2027 : a 85 % Compost remplissait deja un ecran de 1366 x 768). Dans l'editeur, en dernier
membre : `droz::ui::FenetreHote hote { *this };`, et dans `resized()` ne garder la taille que si `! hote.ajuste()`. Elle fait deux choses :

- a l'ouverture, une fenetre plus grande que l'ecran est ramenee a sa taille, barre des taches, barre de titre et bords
  comptes. Le minimum de `setResizeLimits` doit etre assez bas (la moitie de la page) : l'hote y remonterait la fenetre. Pour calculer une taille : `droz::ui::echelleQuiTient (droz::ui::ecranDe (*this), largeur, hauteur)`, jamais
  `userBounds` seul, qui ne compte pas la barre de titre ;
- la barre d'espace lance ou arrete la lecture de Live (Windows), sans sortir du plugin. Un champ de texte garde ses
  espaces. Dans un autre hote, la touche lui repart comme avant. Apres un clic dans la page, Tab reste
  au plugin (JUCE s'en sert pour passer d'un controle a l'autre).

## Composition d'une fenetre

De haut en bas :

1. En-tete : `drawHeader (g, zone, nom, version)`. Logo Droz a gauche, nom au centre sans le prefixe "Droz", version a droite.
2. Visuel anime, sur toute la largeur : c'est lui qui donne son caractere au plugin.
3. Une rangee de potards. 4 a 8 reglages en facade pour un effet simple. Un plugin qui en a plus : voir « Tout sur un
   ecran », juste dessous.
4. Reglages secondaires dans un cadre : `drawPanel (g, zone, titre)`.
5. Pied : `drawFooter (g, zone, texte)`. Une ligne : etat, aide ou tempo.

### Tout sur un ecran

Demande par Fx le 30/12/2026 pour Humus et Compost : le moins possible de changements de page et de listes deroulantes.
Ce qui se regle se voit. Exemple : `plugins/humus` (46 reglages, un ecran).

- Un plugin qui a plus de huit reglages les montre tous sur un seul ecran, en cadres (`drawPanel`), plutot qu'en pages
  ou en onglets. Un cadre par etape du signal ou par fonction, dans l'ordre ou le son les traverse ; huit reglages au
  plus par cadre.
- Un reglage qui part du milieu (filtre, panoramique) : `slider.getProperties().set ("drozMilieu", true)`. L'arc part alors du
  centre, et un reglage au repos n'a pas l'air a moitie ouvert.
- Les reglages qu'on joue (macros, facade) sont en haut, a la taille normale. Dans les cadres, un potard peut se
  resserrer jusqu'a 68 x 96.
- Un choix entre 2 et 5 valeurs : une rangee de boutons, `droz::ui::Boutons` (`droz/boutons.h`), pas une liste. Plus de
  5 valeurs : les grouper en familles sur deux rangees (le moteur de Humus : famille, puis variante). Une liste
  (`juce::ComboBox`) reste permise pour ce qui est long ou ouvert : presets, fichiers, peripheriques.
- Un reglage qui ne sert pas dans l'etat en cours reste visible, estompe a 35 % (le filtre 2 de Humus tant que le
  routage ne s'en sert pas).
- Une page ou un onglet reste permis pour ce qui n'est pas le son : preferences, bibliotheque, aide. La serie du live
  garde ses fenetres a onglets.
- Les plugins deja sortis n'ont rien a changer ; ils y passent s'ils refont leur interface.

Conseil, pas une regle : regarder l'interface a 75, 100 et 150 % de sa taille de base avant de la livrer. Rien ne se
chevauche, pas de grand vide, et elle se lit de loin (ecran de scene, ordinateur pose a un metre).

Fenetre redimensionnable, taille gardee dans l'etat. Pour un ratio fixe : `scaleFor` et la lecon "ratio fixe" de `docs/PIEGES.md`.

## Controles

| Besoin | Brique |
|---|---|
| Reglage continu | `droz::ui::Knob` (libelle, valeur, info-bulle), a relier par un `SliderAttachment` sur `.slider` |
| Reglage continu en ligne | `juce::Slider` en `LinearHorizontal` ou `LinearVertical` ; dans la serie du live, `droz::ui::Curseur` (point lumineux, petit dessin) |
| Choix entre 2 et 5 valeurs | `droz::ui::Boutons` (`droz/boutons.h`) : des boutons cote a cote relies au parametre |
| Choix dans une liste longue ou ouverte | `juce::ComboBox` |
| Oui / non | `juce::ToggleButton` |
| Action, ou choix A/B | `juce::TextButton` (allume = plein orange) |
| Visuel anime | deriver `droz::ui::Visual` et dessiner dans `draw()` |
| Lancer un drop | `droz::ui::BoutonDrop` (`droz/bouton_drop.h`) : meme bouton anime dans tous les plugins |
| Tirer au hasard (un pattern, une partie, un reglage) | `droz::ui::BoutonIcone` avec l'icone `de` (`droz/icones.h`) : le meme de partout, orange au survol |
| Choisir dans une bibliotheque (patterns, phrases, grilles, presets) | `droz::ui::BoutonIcone` avec l'icone `bibliotheque` (quatre petites cartes) |
| Ouvrir une bibliotheque de samples | `droz::ui::BoutonIcone` avec l'icone `samples` (la forme d'onde d'un whoosh : elle monte puis redescend) |
| Freeze, geler | `droz::ui::BoutonIcone` avec l'icone `flocon` |
| Outils d'edition (selection, crayon, gomme, velocite, probabilite, ecart, roll, condition, pitch, copier, coller, effacer, annuler, retablir) | `droz::ui::BoutonIcone` avec l'icone de l'outil (`droz/icones.h`), raccourci clavier en petit dans le coin (`touche`) ; ou les fonctions `dessinerX` dans un bouton du plugin |
| Fenetres a onglets (bas et droite), repliables, ou l'on choisit la page montree | `droz::ui::EnteteOnglets` + `droz::ui::Disposition` (`droz/panneaux.h`) ; la disposition se garde dans l'etat ; chaque onglet peut porter un petit dessin anime devant son nom (`dessinerIcone` + `droz::ui::dessinerPage`, pages `jeu` a `avance` pour le DS et Orbiter, `preparer`, `bus`, `looper` en plus pour Cosmogony (sa page Jeu et sa page Memoires reprennent `jeu` et `memoires`) ; comme les tiroirs de Biocycles), anime seulement sur la page montree ou au survol. Placement (Zomban 24/12) : la fenetre de droite longe la zone de travail et s'arrete au-dessus de celle du bas, qui prend toute la largeur |
| Boutons de la ligne du haut (aide, journal, dossier de live, pistes, sortie MIDI) | `droz::ui::BoutonIcone` avec l'icone `aide`, `journal`, `live`, `pistes` ou `sortieMidi` (`droz/icones.h`), seule ou devant son texte, comme les boutons cle / ? / prise MIDI de Biocycles |
| Reglages du plugin (taille de la fenetre, preferences) | `droz::ui::BoutonIcone` avec l'icone `engrenage`, en haut a droite |

- De, bibliotheque et flocon sont les trois reperes de tous les plugins Droz (Zomban, 24/12) : un bouton qui tire au hasard, qui ouvre un choix ou qui gele porte ce dessin, quel que soit son texte (« RND », « Generer », « Choisir », « Freeze »).
- Un seul `droz::ui::LookAndFeel` par editeur, pose avec `setLookAndFeel` apres avoir ajoute les controles, retire dans le destructeur.
- Info-bulle sur chaque controle (un `juce::TooltipWindow` dans l'editeur), double-clic = valeur par defaut.
- `plugins/_modele` montre le montage minimal.

## La serie du live

Cosmogony, Drum Sequencer, Orbiter, Biocycles (et FX), Oreille, la boite a rythme, et les prochains plugins qui se jouent
avec eux. Ils s'ouvrent cote a cote sur scene : ce qu'on apprend dans l'un doit marcher dans les autres. Decide par Zomban
le 24/12/2026. Controles : `libs/droz_ui/include/droz/controles.h`. Notes MIDI et regles de jeu, sans JUCE :
`libs/droz_live/include/droz/gestes.h`.

![Controles de la serie du live](habillage-serie.png)

### Une couleur, un sens

| Couleur | Nom | Ce qu'elle veut dire |
|---|---|---|
| orange | `accent` | ca joue, c'est regle ici, c'est allume |
| cyan | `variation` | ce qui varie ou ornemente ; ce qui vient d'ailleurs (valeur entendue, autre plugin) |
| ambre | `evolution` | ce qui change avec le temps : vie, evolution, cycle, arc |
| violet | `fill` | fills, drops en preparation, ruptures |
| vert d'eau | `hauteur` | hauteurs, registre, courbes |
| rouge | `enregistre` | une prise s'enregistre, ou une erreur. Rien d'autre |
| vert | `ok` | lie, en place |

- Un reglage garde sa couleur partout : curseur, dessin, voyant, trait dans la grille.
- Roles, pistes et groupes ont leurs propres couleurs (`track`, ou la palette du plugin si le sens est musical). Memes groupes, memes couleurs entre le Drum Sequencer et la boite a rythme.
- Memoires : `colours::memoire (i)`, 8 couleurs, dans le meme ordre partout.
- Texte sur un fond de couleur vive : `surAccent`, jamais du blanc.
- Pas plus de trois couleurs vives dans une meme zone, en dehors des roles et des pistes.

### Controles

| Besoin | Brique | Regle |
|---|---|---|
| Curseur | `Curseur (couleur, Reglage::x)`, ou `look.curseursPoint = true` puis `colorerCurseur` pour les `juce::Slider` du plugin | le point un peu lumineux, jamais le trait blanc ; un petit dessin a gauche des que le reglage en a un |
| Potard avec un corps | `look.potardsCorps = true` | un corps sombre, des graduations et un arc lumineux, d'apres le CCB Rack ; eteint par defaut (arc et trait blanc). Sous 44 points, sans graduations |
| Petit dessin d'un reglage | `dessinerReglage` | le dessin suit la valeur, et s'anime seulement au survol ou quand ca joue |
| Choix entre 2 a 5 valeurs | des `juce::TextButton` cote a cote | l'allume est plein orange, texte sombre (comme Biocycles). Au-dela de 5 : un menu |
| Allume, dans une zone deja pleine d'orange | contour clair ou couleur du role | le contexte prime : une grille doit rester lisible |
| Pad XY | `PadXY` | nom et valeur ecrits sur chaque axe ; ce que le plugin ajoute passe dessous |
| Memoires | `GrilleMemoires` | 16 cases, grandes ou reduites selon la place ; bande de couleur, cadre orange = active, clignotant = attend |
| Aide d'un panneau | `PointInfo` | un « i » par panneau, au bout de son titre |
| De, bibliotheque, samples, flocon, annuler, retablir, engrenage, aide | `BoutonIcone` (`droz/icones.h`) | jamais redessines dans un plugin |

### Place des choses

1. En-tete Droz, avec le voyant Boson (lie ou non a Cosmogony).
2. Premiere ligne : ce qu'on joue. Bibliotheque et Varier, les gestes, Drop, Freeze. A droite, toujours dans cet ordre : annuler, retablir, `?`, engrenage.
3. La zone de travail (grille, courbes, deroule), la plus grande.
4. Les fenetres a onglets, repliables : celle du bas sur toute la largeur, celle de droite au-dessus. Ordre des pages : Jeu, Structure, Interactions, Courbes, Memoires, Avance. Une page absente se saute, l'ordre ne change pas.
5. « Avant » (revenir a l'idee precedente) est dans la page Memoires.

Fenetre a 100 % : tout tient sans defilement. Un reglage dont on se sert en jouant est visible ; un reglage que l'on regle une fois va dans Avance ou derriere l'engrenage.

### Memes gestes

| Geste | Effet |
|---|---|
| Case de memoire vide | ranger ce qui joue |
| Case pleine | la rappeler, a la quantification choisie |
| Maj + clic / Alt + clic | ecraser / vider |
| Double-clic / clic droit sur une memoire | renommer / menu |
| Double-clic sur un reglage | valeur par defaut |
| Second appui sur Drop | annuler la montee (le bouton Annuler et Echap le font aussi) |

Clavier, par `lireTouche` : `1` `2` `3` (ou `V` `B` `E`) selection, crayon, gomme, puis les outils du plugin dans l'ordre ; `D` drop, `Echap` annule le drop, `?` aide, Ctrl+Z, Ctrl+Maj+Z ou Ctrl+Y, Ctrl+C, Ctrl+V, Suppr. Espace reste a l'hote.

Notes MIDI, canal 16 par defaut, reglable, « aucun » possible (`droz::gestes::lireNote`, do central = 60). Un plugin ignore une note qui n'a pas de sens pour lui, il ne lui en donne jamais un autre :

| Note | Effet | Note | Effet |
|---|---|---|---|
| 36 a 51 | memoires 1 a 16 | 59, 60, 61 | Developper, Contraster, Depouiller |
| 52 | Varier | 62 | Avant (revenir) |
| 53 | Drop, second appui = annuler | 63 | annuler le drop |
| 54 | Freeze | 64, 65 | octave plus bas, plus haut |
| 55, 56, 57 | varier une partie | | |
| 58 | Garder | 66 | Muter (Orbiter) ; 67 et plus : gestes propres a un plugin |

Quand tombe un changement (`Quand`, toujours dans cet ordre) : Suit Cosmogony, Immediat, Temps, Mesure, Fin de grille, Cycle. Les gestes (Developper, Contraster, Depouiller) le respectent aussi. Freeze : sa longueur est ecrite a cote du flocon (`nomLongueurFreeze`, 1 mesure par defaut). Drop : montee de 2 mesures par defaut.

### Memes mots

| On ecrit | Pas |
|---|---|
| Varier (avec le de) | Regenerer, RND, Generer |
| Bibliotheque | Choisir, Presets, Mes idees |
| Garder | Sauver, Stocker |
| Memoire (une case), Galaxy (les 16) | Snapshot, Banque |
| Energie (ce qui joue), Intensite (d'un drop) | l'un pour l'autre |
| Avant | Retour, Precedent |
| Suit, Evite, Unisson, Reponse, Ignore | d'autres noms pour les memes relations |

### Reliure avec Cosmogony

- Les grands reglages se declarent (`Mappeur::declarerGrands`) : Cosmogony les montre et les bouge.
- Le nom de piste vient de l'hote et se publie (`droz/pistes.h`).
- Un generateur lit son rang, sa facon et sa fin de phrase (`droz/boson2.h`, `relationDe`).

### Avant de sortir un nouveau plugin de la serie

- [ ] `curseursPoint` allume, aucun curseur, pad, de ou engrenage dessine dans le plugin
- [ ] chaque couleur vive a un sens de la table, un role ou une piste
- [ ] premiere ligne, fenetres et ordre des pages comme ci-dessus
- [ ] memoires, clavier et notes MIDI communs
- [ ] mots de la table
- [ ] « i » par panneau, info-bulle par controle, `?` en haut
- [ ] grands reglages declares a Cosmogony
- [ ] animations : temps ramene par `fmod`, a l'arret quand la fenetre est cachee ou que rien ne bouge
- [ ] capture regardee a cote de celle des autres plugins de la serie, a 75, 100 et 150 %

## Visuel anime

- 30 images par seconde, a l'arret quand la fenetre est cachee : `Visual` s'en charge.
- Matiere en blanc et gris (courbe, grille, pas). Orange pour ce qui bouge ou joue.
- Traits de 2 pixels, pas de degrade, pas d'ombre, pas d'image.
- Le visuel montre ce que fait le son (le rythme, la forme, le niveau), pas une decoration.
- Il lit ses valeurs par `std::atomic`, jamais de verrou ni d'attente cote audio.

## Pad Derive

`droz::ui::PadDerive` (`libs/droz_ui/include/droz/pad_derive.h`) : la surface de jeu de Derive (yoy), un grand pad XY
partage en zones d'effets. Ajoute a l'habillage commun a la demande de yoy (2026-12-10) plutot qu'en exception dans son
plugin. Il ecarte trois regles du visuel anime, et seulement pour lui :

- des degrades (le trou noir du centre, l'ombre du bord) et des images (l'image du pad est retravaillee a chaque image) ;
- des traits de 1 pixel en fond (les geometries des zones) ;
- l'image subit les effets du son : elle peut saturer, s'inverser, se pixeliser, se flouter.

Il garde le reste : fond `background`, matiere en `text` a faible opacite, orange `accent` pour ce qui joue (l'onde,
le point, la zone active), polices `caps`, 30 images par seconde par `Visual`, valeurs lues sans verrou.

Le plugin lui donne ses zones (nom, motif de fond, effet sur l'image, angle, rang dans la chaine) et, a chaque image,
l'etat (point, dosages, reglages, position en noires, forme d'onde). Le pad renvoie les gestes (appui, point, lacher,
double-clic). Exemple : `plugins/derive/src/PluginEditor.cpp`.

![Pad Derive](pad-derive.png)

## Bouton Drop

`droz::ui::BoutonDrop` (`libs/droz_ui/include/droz/bouton_drop.h`), demande par zomban (2026-12-18) pour Cosmogony et
le Drum Sequencer : le meme bouton, la meme animation partout ou on lance un drop. Le plugin lui donne a chaque tic de
l'interface la phase (`droz::boson::PhaseDrop`, plus « arme » : attend la prochaine mesure) et l'avancement de la
montee (0..1). Repos : contour orange. Arme : contour qui clignote. Montee : remplissage orange de gauche a droite,
chevrons et battement de plus en plus rapides. Respiration : tout s'eteint, fin contour blanc qui tremble. Impact :
eclair orange plein et onde depuis le centre, qui retombe en 0,7 s. Il ecarte une regle du visuel anime, et seulement
lui : des traits de 1 a 1,5 pixel (chevrons, onde). Minuterie a l'arret au repos.

## Changer l'habillage

PR `commun:` (relecture bienvenue, pas obligatoire), avec la planche refaite :

```
cmake -S . -B build -DDROZ_PLANCHE=ON
cmake --build build --target droz_ui_planche droz_ui_planche_vegetal
xvfb-run -a <chemin>/droz_ui_planche docs/habillage.png
xvfb-run -a <chemin>/droz_ui_planche docs/habillage-serie.png --serie
xvfb-run -a <chemin>/droz_ui_planche_vegetal docs/habillage-vegetal.png
xvfb-run -a <chemin>/droz_ui_planche docs/habillage-fond.png --fond --echelle 1.5
```

`xvfb-run` : Linux seulement. Sur Windows et Mac, lancer le programme directement.
