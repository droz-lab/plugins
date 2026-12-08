# Patafill

Générateur de fills de batterie (VST3, instrument). Une note MIDI lance un fill calé sur le tempo de Live,
joué à partir des sons que tu glisses dans le plugin, puis passé dans une chaîne master. Le bouton BOUNCE · DRAG
sort le fill en fichier WAV à glisser dans l'arrangement.

## 1. L'installer

**Le plus simple (après la première sortie)** : ouvre le Droz Software Center, Patafill y apparaît.
Installe-le, relance Live.

**À la main, depuis le dépôt (Windows)** :

1. Installe une fois : Visual Studio 2022 Community (case « Développement Desktop en C++ »), CMake et Git.
2. Ouvre « x64 Native Tools Command Prompt for VS 2022 » et tape, ligne par ligne :
   ```
   git clone https://github.com/droz-lab/plugins.git
   cd plugins
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release --target Patafill_VST3
   ```
   La première fois, compte 10 à 20 minutes (JUCE se télécharge).
3. Copie le dossier `build\Patafill_artefacts\Release\VST3\Patafill.vst3` dans
   `C:\Program Files\Common Files\VST3\`.
4. Dans Live : Préférences > Plug-Ins > « Re-scanner ». Patafill est dans Plug-ins > VST3 > Droz.

## 2. Premier fill en une minute

1. Glisse Patafill sur une piste MIDI. Le pool contient déjà le kit d'usine : 101 sons de yoy (tirés de ses boucles et glitch fills, ou enregistrés un par un).
2. Clique **Generate** : un fill apparaît dans le break et tu l'entends (prévisualisation).
3. Dans un clip, pose une note (n'importe laquelle) là où le fill doit partir. Lance la lecture.
4. Tourne **Densité** et **Complexité**, reclique Generate jusqu'à ce que ça te plaise, puis **Lock**.

## 3. La fenêtre

Trois pages, au choix en haut à droite : **Fill** (le break et ses sons), **Pool** (tous tes sons) et
**Effets** (la chaîne master). La barre d'outils reste visible sur les trois. La fenêtre s'agrandit en gardant
ses proportions (coin en bas à droite).

**Barre d'outils**
- **Generate** : nouveau fill (nouvelle seed). **Écouter** : rejoue le fill.
- **Mutate** : change une partie du fill, selon le réglage Mutation.
- **Lock** : fige le fill. Generate et l'édition du break sont bloqués.
- **Seed** : le numéro du fill. Tape un numéro et Entrée pour retrouver exactement le même fill.
- **< >** : historique des 50 derniers fills (annuler, refaire).
- **Mode** :
  - « Nouveau fill à chaque note » : chaque note MIDI joue un fill neuf ;
  - « Rejouer le fill courant » : chaque note rejoue le même fill.
- **Sauver / Charger** : presets `.patafill`. La case « Avec le pool » range aussi les sons.
- **Animations** : confettis aux couleurs des lanes à chaque coup, Generate qui brille (et explose au clic),
  break vivant (la pastille jouée saute, traînée derrière la tête de lecture). Allumées par défaut ; le choix
  est gardé avec le projet.

### Page Pool

En haut, une case par type (Kick, Snare, Tom, Hat, Cymbale, Perc, Glitch) : décoche pour masquer ces cartes
(les sons restent dans le pool). Une carte par son, avec sa vraie forme d'onde :
- clic sur la forme d'onde (ou le triangle) : écouter ; **X** : supprimer ;
- **Tag** (Kick, Snare, Tom, Hat, Cymbale, Perc, trouvé tout seul, modifiable ; Glitch se choisit à la main et sort surtout quand la complexité monte) et **Type** (One-shot ou Boucle) ;
- **Poids** : la barre se glisse, probabilité d'être tiré (0 % = jamais, 50 % par défaut) ; **Exclu** : jamais tiré ;
- one-shot : glisse les bords de sa forme d'onde pour le raccourcir ; les deux petites poignées en haut règlent
  les fondus d'entrée et de sortie (double-clic : remise à zéro) ;
- boucle : les ciseaux (ou double-clic sur sa forme d'onde) ouvrent l'éditeur de coupes : glisser une coupe la
  déplace, double-clic en ajoute une, clic droit la retire, « Redécouper » recommence.
- pastille cyan : le son joue dans le fill en cours.

Ajouter des sons : glisse des WAV, AIFF, FLAC ou MP3 n'importe où sur la page (ou **Ajouter**). Une boucle est
découpée sur ses attaques. **Vider** retire tout. **Kit usine…** ouvre l'explorateur du kit : une colonne par
catégorie, triangle = écouter sans ajouter, + = remettre ce son dans le pool (coché s'il y est déjà), « Tout
ajouter » remet tout le kit. Limites : 128 sons et 120 secondes d'audio (30 s par fichier ; les sons du kit ne
comptent pas). Le pool est rangé dans le projet Live.

### Page Fill

**Break** (en haut) : le fill en forme d'onde, tel qu'il sonne (chaîne master comprise). Il se redessine à
chaque réglage : tu vois l'effet d'un filtre, d'une enveloppe ou du compresseur. Au-dessus, une pastille par
coup, dans la couleur de son son. À la souris :
- glisser une pastille à gauche ou à droite : déplace le coup (calé sur la grille) ;
- la lâcher sur un autre coup : les deux s'intervertissent ;
- glisser vers le haut ou le bas : nombre de ratchets (1 à 4) ; **Alt + glisser** : vélocité ;
- **Ctrl** pendant le glisser (même appuyé en cours de route, un « + » apparaît) : copie le coup, l'original reste ;
- **Ctrl + D** : copie le coup choisi sur le pas libre suivant ;
- **Shift + clic** : un ratchet de plus (2, 3, 4 puis retour à 1) ;
- jamais deux coups sur le même pas : un ajout, une copie ou un dépôt sur un pas déjà pris est refusé ;
- double-clic sur un coup : le retire ; double-clic dans le vide : ajoute un coup du son choisi ;
- clic droit : changer de son, ratchet, ghost note, écouter, retirer ;
- glisser une lane (sa pastille ou son nom) sur le break : y pose un coup de ce son.

Sous l'onde, quatre courbes, une valeur par pas de la grille, à redessiner à la souris :
- **Accents** : la force de chaque pas ;
- **Pitch** : -12 à +12 demi-tons (plus fin autour de 0 ; Shift = au dixième) ;
- **Tightness** : en haut, coups épais (attaque douce, queue qui remonte) ; en bas, coups serrés (attaque qui
  claque, queue courte). Plate (0) par défaut ;
- **Haas** : en escalier, -20 à +20 ms par pas : un côté part plus tard, le coup s'ouvre à gauche ou à droite.
Un pas qui porte un ratchet se divise : une valeur par répétition. Le dé à droite de chaque courbe en tire une
au hasard ; double-clic sur une courbe : remise à zéro.

**BOUNCE · DRAG** (dans le cadre du break) : maintiens et glisse vers l'arrangement. Le WAV est rendu au tempo
du projet, chaîne master comprise. Case « Queue » : garde la fin de la reverb. Fichier
`Patafill_<longueur>_<bpm>bpm_seed<n>.wav`, dans le dossier temporaire de Windows, sous-dossier Patafill.

**Génération** (en haut à droite) :
- le carré : Densité (gauche-droite) et Complexité (bas-haut), à glisser ensemble ; le break suit tout de suite
  (même seed : monter la densité ajoute des coups sans changer ceux déjà là ; les courbes restent) ;
- les arcs : Ratchets (probabilité), Vélocité (0 % = la vélocité de la note est ignorée), Mutation ;
- le rail : Swing ; les cases : Grille, Longueur, Ratchet max, **Sons max** (2 à 8 sons différents par fill) ;
- **Courbes** : cases Pitch, Tightness, Haas : Generate dessine aussi ces courbes (éteintes par défaut : courbes plates).

**Sons du fill** (en bas) : seulement les sons joués par ce fill, 8 au plus. Par son :
- triangle : écouter ; miniature de sa forme ; **Poids** ;
- flèches ◀ ▶ : remplace le son par le précédent / suivant du même tag ; dé : par un autre son du pool au hasard,
  jamais un son déjà dans le fill ;
- **Enveloppe** : glisse ses points (attaque, decay, fin) ; le 2e point descend aussi : niveau de maintien
  (tout en bas = forme pointue) ;
- **Filtre** : deux points à glisser, coupe-bas et coupe-haut ;
- **Pitch**, **Haas** (-20 à +20 ms, comme la courbe mais pour tous les coups du son), **Volume**.

Sous les lanes, **+** : ajoute un son au fill. Choisis une catégorie puis « Au hasard » (selon les poids, pris
hors du fill) ou un son précis ; son coup va sur le premier pas libre. Rien ne se passe si le fill a déjà
« Sons max » sons ou plus de pas libre.

Chaque réglage a une valeur de base **et une plage de hasard**, tirée à chaque génération :
- glisser : la valeur ;
- clic droit glissé (ou Alt + glisser) : la plage de hasard ;
- double-clic : valeur par défaut ; Alt + double-clic : plus de hasard ;
- survoler affiche la valeur.

### Page Effets

La chaîne master, dans l'ordre du signal. Tout est allumé au départ mais neutre (rien ne change le son tant
que tu ne touches à rien). Chaque module a son interrupteur, son écran et une poignée (☰) : glisse-la sur un
autre module pour changer l'ordre (le module suit la souris ; le limiteur reste toujours le dernier). Sur un écran : glisser une poignée,
Shift pour aller fin, molette (ou Alt + glisser) pour le troisième réglage, double-clic pour revenir au défaut.
- **Pitch** (en tête au départ) : clic sur le nom du mode pour passer de **Frequency shifter** (décale toutes
  les fréquences de -500 à +500 Hz : métallique, inharmonique) à **Pitch shifter** (transpose de -12 à +12
  demi-tons). Arcs Décalage, Demi-tons, Mix. À 0, le son passe sans changement.
- **Transient** : un point (attaque, maintien) sur la forme d'un coup.
- **EQ** : quatre points sur le spectre (coupe-bas, deux cloches, coupe-haut) ; molette = largeur ou pente.
- **Compresseur** : la courbe ; le point du seuil (molette = genou) et celui du ratio (1:1 au départ).
- **OTT** : mêmes réglages que dans le CCB Rack (Amount à 0 au départ) ; barres par bande.
- **Saturation** : la courbe de transfert, le point du niveau qui entre, vu-mètres IN / OUT ; le point règle le
  drive (molette = mix, 50 % au départ).
- **Reverb** : courte, 0,2 à 1 s ; un point durée / taille ; molette = pré-délai ; arcs Largeur et Amorti.
- **Haas** : retarde un côté de 0 à 20 ms (à gauche : la gauche est retardée) pour élargir.
- **Clipper** : Entrée (pousse le signal), Seuil, Genou (0 = coupe nette, plus = arrondi) ; l'écran montre le
  niveau face au seuil.
- **Limiteur** : vue-mètre vertical ; descends le seuil pour pousser le niveau ; molette = plafond.

À droite, **Sortie** : en haut, **Entrée** (gain avant toute la chaîne), puis un fader vertical avec le niveau de sortie dedans. Le plafond du limiteur ne dépasse
jamais 0 dBFS. En bas, **Chaos**, **Random** et **Reset** :
- **Random** tire de nouveaux réglages autour du départ (courbe en cloche) ; **Chaos** règle l'écart (40 % au
  départ). Jamais le limiteur, le clipper ni l'EQ ; Haas un peu ; Pitch large ; reverb discrète (mix 20 % au
  plus, taille 50 %, 0,5 s) ; saturation : drive libre, mix 50 % ; OTT : surtout style et temps ; compresseur
  jamais sous -15 dB, ratio 1 à 3 ;
- **Reset** remet toute la page Effets au départ, ordre des modules compris.

Tous les réglages de Génération et des Effets sont automatisables dans Live.

## 4. Choix faits sans consigne (à valider)

- **Look « Patafora »** (demandé par yoy) : fond bleu nuit étoilé, titre en lettres or creuses (police Cinzel
  Decorative), Federo pour les grands boutons et les titres de panneaux, polices de la charte Droz (Lexend Exa,
  Hanken Grotesk) pour le reste, logo Droz à gauche, spirale cyan. Polices libres (SIL OFL). Le cyan
  marque ce qui joue (tête de lecture, coup joué), l'or ce qu'on règle. C'est une exception à l'habillage Droz
  commun : l'outil du dépôt la signale, elle devra être admise par l'équipe avant la version 1.0.0.
- **Limites du pool** : 128 sons, 120 s d'audio en tout, 30 s par fichier. Audio rangé en FLAC 24 bits dans l'état
  (environ moitié moins lourd qu'un WAV).
- **Kit usine** : 101 one-shots de yoy (dont 61 ajoutés en vague 2 : kicks, hats, snares, toms, djembés, bongos, percs) ;
  les 40 premiers : 12 faits un par un (3 toms, kick, snare, hat, 6 snares industrielles), 10 glitchs tirés de ses glitch fills et 18 extraits des 5 boucles de yoy (faites maison), choisis parmi les tranches de la
  découpe automatique : 3 kicks, 4 snares, 5 toms, 2 hats, 2 cymbales, 2 percs. Début et fin adoucis, crête à
  −1 dBFS, rangés en FLAC dans `kit/` (liste et origine : `kit/LISEZMOI.md`). Les sons du kit ne comptent pas dans
  la limite de 120 s. Les tranches sont courtes (0,1 à 0,3 s) car les boucles sont denses : un coup est coupé par le
  suivant.
- **EQ, OTT et reverb** : ce sont les modules de CCB Rack (`plugins/CCB/ccb-rack/shared`), compilés tels quels,
  pas copiés.
- **Saturation et clipper** : courbes douces avec anti-repliement (ADAA), pour éviter les aigus métalliques.
- **Limiteur** : 1,5 ms d'anticipation, annoncée à Live (latence compensée). Une sécurité finale empêche tout
  dépassement de 0 dBFS et toute valeur non finie.
- **Decay** de l'enveloppe = durée de maintien avant le release (pour un son de batterie c'est le plus lisible).
- **Swing** appliqué à la lecture : le tourner ne change pas le fill, seulement son placement.
- **Mutate** garde la seed et ajoute un numéro de mutation (affiché `seed-m2`) : on retrouve toujours le résultat.
- **Mode « nouveau fill à chaque note »** : la seed suivante se déduit de la précédente, l'export rejoue donc
  la même suite de fills.
- **Grille interne** : 24 pas par noire (assez pour 1/32 et les triolets).
- **48 voix** (le cahier des charges demandait au moins 32).
- **Hors du MIDI** : sans tempo de l'hôte (Live à l'arrêt), 120 BPM en 4/4.

## 5. Tests

- `Patafill_tests` vérifie :
  - même seed = même fill ;
  - le découpage d'une boucle tombe sur les attaques (à 2 ms près) ;
  - les tags automatiques ;
  - le rendu hors ligne (fini, sous le plafond, identique d'un rendu à l'autre, longueur exacte sans queue) ;
  - l'état du projet (pool et fill retrouvés) ;
  - vague 2 : Haas par coup, maintien d'enveloppe, un seul coup par pas, options de courbes, module Pitch
    (neutre à 0, décale bien), ordre des effets à 9 modules (anciens projets convertis), Random et Reset.
- `Patafill_outil test` lance les tests communs du dépôt : silence, état, clics, interface, temps réel,
  transport, reprise.
