# Patafill

Générateur de fills de batterie (VST3, instrument). Une note MIDI lance un fill calé sur le tempo de Live,
joué à partir des sons que tu glisses dans le plugin, puis passé dans une chaîne master. Le bouton DRAG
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

1. Glisse Patafill sur une piste MIDI. Le pool contient déjà le kit d'usine : 18 sons tirés des boucles de yoy.
2. Clique **Generate** : un fill apparaît dans la grille et tu l'entends (prévisualisation).
3. Dans un clip, pose une note (n'importe laquelle) là où le fill doit partir. Lance la lecture.
4. Tourne **Densité** et **Complexité**, reclique Generate jusqu'à ce que ça te plaise, puis **Lock**.

## 3. La fenêtre

Deux pages, au choix en haut à droite : **Fill** (le fill et les sons) et **Effets** (la chaîne master).
La barre d'outils reste visible sur les deux pages.

**Barre d'outils**
- **Generate** : nouveau fill (nouvelle seed). **Écouter** : rejoue le fill.
- **Mutate** : change une partie du fill, selon le réglage Mutation.
- **Lock** : fige le fill. Generate et la grille sont bloqués.
- **Seed** : le numéro du fill. Tape un numéro et Entrée pour retrouver exactement le même fill.
- **< >** : historique des 50 derniers fills (annuler, refaire).
- **Mode** :
  - « Nouveau fill à chaque note » : chaque note MIDI joue un fill neuf ;
  - « Rejouer le fill courant » : chaque note rejoue le même fill.
- **DRAG** : maintiens et glisse vers l'arrangement. Le WAV est rendu au tempo du projet, chaîne master comprise.
  - Case « Queue » : garde la fin de la reverb.
  - Nom du fichier : `Patafill_<longueur>_<bpm>bpm_seed<n>.wav`, rangé dans le dossier temporaire de Windows,
    sous-dossier Patafill.
- **Sauver / Charger** : presets `.patafill`. La case « Avec le pool » range aussi les sons.

### Page Fill

**Grille** (en haut à gauche)
- Une ligne par type de son. Clic dans une case vide : ajoute un coup.
- Clic sur un coup : le choisit (sa ligne s'éclaire dans le tableau des sons). Glisser vers le haut ou le bas : vélocité.
- Double-clic : supprime le coup. Clic droit : changer de son, ratchet, écouter, retirer.
- La ligne Accents en bas se redessine à la souris.

**Génération** (en haut à droite) : Densité, Complexité, Swing, Ratchets (probabilité), Vélocité (0 % = la
vélocité de la note est ignorée), Mutation, Grille, Longueur, Ratchets max.

**Sons** (en bas) : une ligne par son, comme une boîte à rythmes. De gauche à droite :
- le triangle fait écouter le son ; la miniature montre sa forme ; puis son nom ;
- **Tag** (Kick, Snare, Tom, Hat, Cymbale, Perc, trouvé tout seul, modifiable) et **Type** (One-shot ou Boucle) ;
- **Poids** : probabilité d'être tiré (0 % = jamais) ;
- **Enveloppe** : la forme du volume. Glisse ses points (attaque, maintien, fin) ;
- **Pitch**, **Filtre** (LP / HP / BP, coupure, résonance), **Transient** (attaque, corps),
  **Env. de pitch** (quantité, durée), **Volume** ;
- **Exclu** : le son reste mais n'est jamais tiré ; les ciseaux (boucles) ; **X** retire le son.

Chaque réglage a une valeur de base **et une plage de hasard**, tirée à chaque génération :
- glisser : la valeur ;
- clic droit glissé (ou Alt + glisser) : la plage de hasard, dessinée en anneau autour du potard ;
- double-clic : valeur par défaut ; Alt + double-clic : plus de hasard ;
- survoler un potard affiche sa valeur.

Ajouter des sons : glisse des WAV, AIFF, FLAC ou MP3 sur le tableau (ou bouton Ajouter). Une boucle est
découpée sur ses attaques, chaque tranche devient une ligne. Les ciseaux (ou un clic sur sa miniature)
ouvrent la boucle : glisser une coupe la déplace, double-clic en ajoute une, clic droit la retire,
« Redécouper » recommence avec la sensibilité choisie. Le compteur montre la place prise : 64 sons et
60 secondes d'audio au plus (30 s par fichier). Le pool est rangé dans le projet Live.

### Page Effets

La chaîne master, dans l'ordre du signal (les flèches le montrent), chaque module avec son interrupteur :
1. Transient
2. EQ (Graves, deux cloches, Aigus)
3. Compresseur
4. OTT (Mix, Force)
5. Saturation
6. Reverb
7. Clipper
8. Limiteur

Le plafond du limiteur ne dépasse jamais 0 dBFS. Mix (sec / traité) et Sortie à droite.

Tous les réglages de Génération et des Effets sont automatisables dans Live.

## 4. Choix faits sans consigne (à valider)

- **Look « Patafora »** (demandé par yoy) : fond bleu nuit étoilé, titre en lettres or creuses (police Cinzel
  Decorative), textes en Federo, spirale cyan. Les deux polices sont libres (SIL OFL, dans `polices/`). Le cyan
  marque ce qui joue (tête de lecture, coup joué), l'or ce qu'on règle. C'est une exception à l'habillage Droz
  commun : l'outil du dépôt la signale, elle devra être admise par l'équipe avant la version 1.0.0.
- **Limites du pool** : 64 sons, 60 s d'audio en tout, 30 s par fichier. Audio rangé en FLAC 24 bits dans l'état
  (environ moitié moins lourd qu'un WAV).
- **Kit usine** : 18 one-shots extraits des 5 boucles de yoy (faites maison), choisis parmi les tranches de la
  découpe automatique : 3 kicks, 4 snares, 5 toms, 2 hats, 2 cymbales, 2 percs. Début et fin adoucis, crête à
  −1 dBFS, rangés en FLAC dans `kit/` (liste et origine : `kit/LISEZMOI.md`). Les sons du kit ne comptent pas dans
  la limite de 60 s. Les tranches sont courtes (0,1 à 0,3 s) car les boucles sont denses : un coup est coupé par le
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
  - l'état du projet (pool et fill retrouvés).
- `Patafill_outil test` lance les tests communs du dépôt : silence, état, clics, interface, temps réel,
  transport, reprise.
