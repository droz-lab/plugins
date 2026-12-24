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

Couleurs de pistes : `colours::track (i)`, 8 teintes (la 1 est l'orange). Seulement pour distinguer plusieurs courbes ou pistes superposees dans un meme visuel (ex. les courbes de Courbes) : un trait, un point, une pastille. Jamais en fond ni en decoration.

- Aucune autre couleur dans un plugin, aucune couleur ecrite en dur. Un besoin qui revient s'ajoute dans `ui.h` par une PR `commun:`.
- L'orange veut dire "ca joue" ou "c'est regle ici". Jamais en decoration, jamais en fond.
- Controle desactive : meme dessin a 35 % d'opacite.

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

## Composition d'une fenetre

De haut en bas :

1. En-tete : `drawHeader (g, zone, nom, version)`. Logo Droz a gauche, nom au centre sans le prefixe "Droz", version a droite.
2. Visuel anime, sur toute la largeur : c'est lui qui donne son caractere au plugin.
3. Une rangee de potards. 4 a 8 reglages en facade, pas plus. S'il faut d'autres jeux de controles : d'autres pages
   (onglets), de 8 reglages au plus chacune.
4. Reglages secondaires dans un cadre : `drawPanel (g, zone, titre)`.
5. Pied : `drawFooter (g, zone, texte)`. Une ligne : etat, aide ou tempo.

Conseil, pas une regle : regarder l'interface a 75, 100 et 150 % de sa taille de base avant de la livrer. Rien ne se
chevauche, pas de grand vide, et elle se lit de loin (ecran de scene, ordinateur pose a un metre).

Fenetre redimensionnable, taille gardee dans l'etat. Pour un ratio fixe : `scaleFor` et la lecon "ratio fixe" de `docs/PIEGES.md`.

## Controles

| Besoin | Brique |
|---|---|
| Reglage continu | `droz::ui::Knob` (libelle, valeur, info-bulle), a relier par un `SliderAttachment` sur `.slider` |
| Reglage continu en ligne | `juce::Slider` en `LinearHorizontal` ou `LinearVertical` |
| Choix dans une liste | `juce::ComboBox` |
| Oui / non | `juce::ToggleButton` |
| Action, ou choix A/B | `juce::TextButton` (allume = plein orange) |
| Visuel anime | deriver `droz::ui::Visual` et dessiner dans `draw()` |
| Lancer un drop | `droz::ui::BoutonDrop` (`droz/bouton_drop.h`) : meme bouton anime dans tous les plugins |
| Tirer au hasard (un pattern, une partie, un reglage) | `droz::ui::BoutonIcone` avec l'icone `de` (`droz/icones.h`) : le meme de partout, orange au survol |
| Choisir dans une bibliotheque (patterns, phrases, grilles, presets) | `droz::ui::BoutonIcone` avec l'icone `bibliotheque` (quatre petites cartes) |
| Freeze, geler | `droz::ui::BoutonIcone` avec l'icone `flocon` |
| Outils d'edition (selection, crayon, gomme, velocite, probabilite, ecart, roll, condition, pitch, copier, coller, effacer, annuler, retablir) | `droz::ui::BoutonIcone` avec l'icone de l'outil (`droz/icones.h`), raccourci clavier en petit dans le coin (`touche`) ; ou les fonctions `dessinerX` dans un bouton du plugin |
| Fenetres a onglets (bas et droite), repliables, ou l'on choisit la page montree | `droz::ui::EnteteOnglets` + `droz::ui::Disposition` (`droz/panneaux.h`) ; la disposition se garde dans l'etat ; chaque onglet peut porter un petit dessin anime devant son nom (`dessinerIcone` + `droz::ui::dessinerPage`, pages `jeu` a `avance` pour le DS et Orbiter, `preparer`, `bus`, `looper` en plus pour Cosmogony (sa page Jeu et sa page Memoires reprennent `jeu` et `memoires`) ; comme les tiroirs de Biocycles), anime seulement sur la page montree ou au survol. Placement (Zomban 24/12) : la fenetre de droite longe la zone de travail et s'arrete au-dessus de celle du bas, qui prend toute la largeur |
| Boutons de la ligne du haut (aide, journal, dossier de live, pistes, sortie MIDI) | `droz::ui::BoutonIcone` avec l'icone `aide`, `journal`, `live`, `pistes` ou `sortieMidi` (`droz/icones.h`), seule ou devant son texte, comme les boutons cle / ? / prise MIDI de Biocycles |
| Reglages du plugin (taille de la fenetre, preferences) | `droz::ui::BoutonIcone` avec l'icone `engrenage`, en haut a droite |

- De, bibliotheque et flocon sont les trois reperes de tous les plugins Droz (Zomban, 24/12) : un bouton qui tire au hasard, qui ouvre un choix ou qui gele porte ce dessin, quel que soit son texte (« RND », « Generer », « Choisir », « Freeze »).
- Un seul `droz::ui::LookAndFeel` par editeur, pose avec `setLookAndFeel` apres avoir ajoute les controles, retire dans le destructeur.
- Info-bulle sur chaque controle (un `juce::TooltipWindow` dans l'editeur), double-clic = valeur par defaut.
- `plugins/_modele` montre le montage minimal.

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
cmake --build build --target droz_ui_planche
xvfb-run -a <chemin>/droz_ui_planche docs/habillage.png
```

`xvfb-run` : Linux seulement. Sur Windows et Mac, lancer le programme directement.
