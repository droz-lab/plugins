# Droz Snare : mode d'emploi

Droz Snare fabrique des snares. Vous assemblez l'attaque d'un sample, le corps d'un autre et la queue d'un troisième
(« bout à bout »), ou vous empilez des snares entières (« superposé »), ou les deux. Un sinus (SYNTH) ajoute un corps
qui claque. Chaque note MIDI joue le coup.

## 1. Installer

1. Ouvrez le **Droz Software Center** et cliquez sur **Actualiser**.
2. Tant que le plugin est en chantier, il est dans **« En chantier, à l'essai »** : cliquez sur **Installer** à
   côté de **Droz Snare**. Il est posé dans votre dossier VST3.
3. Dans Ableton Live : **Options > Préférences > Plug-ins**, puis **Rescanner**.
4. Dans le navigateur d'Ableton, rubrique **Plug-ins** (VST3), glissez **Droz Snare** sur une piste MIDI. Jouez n'importe quelle note : c'est une snare.

## 2. L'écran, de haut en bas

- **La barre** : presets (un clic sur le nom ouvre l'explorateur, flèches pour passer au suivant), Annuler /
  Rétablir, A / B (deux versions à comparer), **Parts** (le bouton encadré : découpe attaque / corps / queue), le dé
  (tout tirer au hasard), Aligner, Écouter, **Écoute auto** (rejoue le coup après chaque réglage), et la tuile
  **EXPORT WAV**.
- **Le grand visuel** : onglet **Son** = la somme du coup (gris clair, derrière) et le contour de chaque layer (sa
  couleur). Le layer choisi est rempli et passe devant ; survolez une tuile pour faire ressortir son layer. Un layer
  coupé (M) ou éteint n'est pas tracé. Le trait orange qui passe à chaque coup, c'est la lecture. Onglets **Volume**,
  **Pitch**, **Filtre** : les courbes du layer choisi, à dessiner, avec les mêmes traces en fond. Onglet **FX** : les
  effets sur tout le coup (voir plus bas). Onglet **Master env** : le volume du coup entier (voir plus bas).
- **Le bandeau du haut du visuel** (la règle des ms) : glissez à gauche / à droite pour vous déplacer, en haut / en
  bas pour zoomer. **Lin / Log** (en haut à droite) : l'axe du temps linéaire, ou logarithmique (l'attaque prend plus
  de place). Juste à côté : une **petite forme d'onde par layer**, dans sa couleur (clic : montrer / cacher sa trace),
  et une blanche pour la **somme** (pour travailler seulement sur le total, ou sans lui). Le son ne change pas.
- **Les pages** : **Layer** (volume, pan, pitch, filtre, saturation, **Haas** et **Width** du layer choisi), **Jeu** (vélocité,
  micro-variations, hasard), **Bibliothèque** (vos samples).
- **Les 7 tuiles en bas** : S1 à S6 (un sample chacun) et SYNTH. Clic = choisir. Le **rond de couleur** allume ou
  éteint le layer (gris = éteint). Clic sur le **nom du son** : menu de la Bibliothèque ; flèches **< >** : le son
  voisin. Chaque tuile a son volume, un petit **pan** (S1 à S6, double-clic = centre), M (mute), S (solo), un cadenas
  (le hasard n'y touche pas) et un dé (tirer ce layer au hasard). SYNTH est coupé (M) au départ. Survolez le volume
  ou le pan : sa valeur s'affiche (« -3,2 dB », « G 30 % »). **Clic sur la petite forme d'onde** : vous entendez ce
  layer seul, avec ses réglages, sans les effets (même SYNTH coupé). **Clic droit** sur une tuile : **Vider** (son et
  réglages, un seul Ctrl + Z) ou **Réglages par défaut** (le son reste).

Laissez la souris une seconde sur n'importe quel bouton : une bulle explique ce qu'il fait.

## 3. Charger des samples

- **Glissez un fichier** (WAV, AIFF, FLAC ou MP3, 10 secondes au plus) depuis l'explorateur ou le navigateur d'Ableton :
  - sur une **tuile** : il va dans ce layer ;
  - sur le **visuel** : il va dans le premier layer vide (avec Parts allumé : celui du rôle de la zone où vous le lâchez).
- **Bibliothèque** : un clic écoute, un double-clic charge dans le layer choisi, et on peut glisser une ligne sur une
  tuile. L'étoile = favori. **Ajouter un dossier** pour vos dossiers de samples.
- **Usine Droz** : 19 snares, 6 claps et 2 bruits (rose, blanc) livrés avec le plugin, dans la Bibliothèque
  (dossiers Snares, Claps et Bruits). Le dé et le bouton Parts y piochent aussi. Un bruit chargé est raccourci à
  300 ms avec un fondu de sortie de 250 ms (sinon il dure et s'arrête net).
- **Vos samples à vous** : mettez-les dans `Documents/Droz/Snare/Usine/` (sous-dossiers permis), puis **Relire**.
- Les flèches **< >** (tuile ou page Layer) passent au sample voisin du même dossier.
- Le projet Ableton garde une copie des samples : il se rouvre même si vous avez effacé ou déplacé les fichiers.

## 4. Votre première snare, en bout à bout

1. Choisissez le preset **Snare - Bout à bout**, jouez une note : écoutez.
2. Allumez **Parts** (déjà allumé dans cet exemple). Dans l'onglet Son, trois zones : ATTAQUE, CORPS, QUEUE.
   Partant de zéro, un clic sur **Parts** fait la découpe : S1 = Attaque, S2 = Corps, S3 = Queue (un layer vide est
   tiré au hasard dans la Bibliothèque).
3. Glissez un sample claquant sur la zone **Attaque**, un sample rond sur **Corps**, un sample long sur **Queue**.
4. Glissez les **traits verticaux** de côté pour déplacer les frontières (15 et 90 ms au départ), ou en haut / en bas
   pour épaissir / affiner le fondu entre les deux parties ; les **bords des bandes grises** allongent aussi ces fondus (en mode Parts, ce sont eux qu'on règle, pas les fondus de
   chaque sample). Clic droit sur une bande grise : sa courbe (Auto est bien
   dans la plupart des cas).
5. **Ctrl + Maj + glisser** dans le visuel fait défiler le contenu du sample choisi sans bouger la zone : pour choisir
   quel morceau du sample tombe dans sa partie. La valeur s'affiche en haut à droite ; double-clic dessus = retour.
6. **Aligner** cale la phase des layers entre eux (plus de grave, moins de son creux).
7. Le SYNTH (septième tuile) ajoute un sinus qui tombe de 400 à 180 Hz : montez son volume pour un corps qui claque.

En **superposé** (Parts éteint), tous les layers jouent en entier et partent du début du coup (collés à gauche).
Choisissez un layer dans le visuel : son bord gauche le rogne, son **bord droit** le raccourcit et emmène le fondu de
sortie avec lui (continuez à pousser : le fondu de sortie raccourcit, puis celui d'entrée ; revenez : ils reviennent), les petits carrés en haut règlent ses fondus (ils ne se croisent jamais). Le **carré en bas à
gauche** déplace le début du son en gardant le haut du fondu en place (comme dans Ableton), celui **en bas à
droite** la fin en gardant le haut du fondu. Décaler un layer (glisser son corps) se fait en mode Parts. Glissez la **pente** d'un fondu pour la courber ; clic
droit dessus : elle redevient droite.

## 5. Dessiner une enveloppe

Onglets Volume, Pitch, Filtre ou Master env :

- **double-clic** : ajouter un point (32 au plus) ; **glisser** un point : le déplacer ; **clic droit** : le supprimer ;
- un point poussé contre son voisin s'arrête ; **forcez un peu** (une douzaine de pixels) : il passe et écrase les
  points dépassés (gris pendant le geste ; revenez en arrière : ils reviennent ; Ctrl + Z annule) ;
- **glisser dans le vide** : un rectangle choisit plusieurs points, qui bougent ensemble ; **Suppr** les retire ;
- glisser un **segment** vers le haut ou le bas : sa courbure (le segment survolé s'allume) ; **clic droit** sur un
  segment courbé : il redevient droit ;
- le pitch d'un sample va de -24 à +24 demi-tons ;
- touche **B** : le **crayon** (ou le bouton Crayon ; la souris devient un crayon) ; dessinez la courbe à main levée, ce que vous repassez
  remplace ce qui y était ; **B** encore pour revenir aux points ;
- **molette** : zoom ; **Maj + molette** : se déplacer ; **bandeau du haut** : glisser pour se déplacer et zoomer ;
  **double-clic sur la règle** : tout voir ;
- **Formes** : des départs tout faits ; **Copier / Coller** ; **Longueur** : étirer dans le temps (avec **Lier** : les
  trois courbes ensemble) ; **Aimant** : le pitch tombe sur les demi-tons.
- Pour SYNTH, la courbe de pitch est en Hz et en notes. **Phase ici** fixe la phase du sinus sur le point choisi ;
  **Suit la note** : ce point suit la note jouée quand **Key** est allumé.

## 6. Les effets (onglet FX)

La chaîne d'effets de Patafill, sur tout le coup : Transient, EQ, Compresseur, OTT, Saturation, Reverb, Haas,
Clipper, Tilt, puis le Limiteur (toujours en dernier). Chaque module a son écran. Cliquez sur son **nom** pour
l'allumer ou l'éteindre ; tourner un de ses réglages l'allume aussi. Glissez la **poignée** d'un module pour changer
l'ordre (saturation avant ou après la reverb : ce n'est pas le même son). À droite : volume d'**Entrée**, fader de
**Sortie** et **Reset** (tout à zéro).

- **Pitch master** (tout à gauche) : monte ou descend tous les layers ensemble, SYNTH compris (±24 demi-tons). Ce
  n'est pas un effet : chaque layer est joué plus aigu (plus court) ou plus grave (plus long).
- **EQ de la reverb** : le bouton **EQ** à côté de REVERB montre son égaliseur (coupe-bas, deux cloches, coupe-haut)
  à la place de l'écran de la reverb. Il ne touche que la queue. Le bouton est orange quand l'EQ agit.

## 6 bis. Master env

Une courbe de volume sur **tout le coup**, tous layers ensemble, avant les effets. Elle se dessine comme Volume
(points, rectangle, crayon, Formes, Longueur). Pratique pour une snare d'une longueur précise : le dé ne la touche
jamais, le coup reste tight même en tirant au hasard. Bouton **On** : l'allumer / l'éteindre. À plat au départ.

## 7. Exporter

Glissez la tuile **EXPORT WAV** dans une piste audio d'Ableton : le coup arrive en WAV 24 bits, effets et queue compris,
sans silence au début. Chaque export est un **nouveau fichier** (`Documents/Droz/Snare/Exports/`, numérotés 001,
002...) : on peut en glisser autant qu'on veut, un clip déjà posé ne change pas. Glissée sur une tuile, elle remet le coup entier dans ce layer (rééchantillonnage). Un clic :
enregistrer sous. L'export sonne exactement comme ce que vous entendez, sans les micro-variations.

## 8. Raccourcis

| Touche | Effet |
|---|---|
| 1 à 7 | choisir S1 à S6, ou SYNTH |
| Ctrl + Z | annuler (30 étapes et plus) |
| Ctrl + Maj + Z (ou Ctrl + Y) | rétablir |
| B | crayon dans Volume / Pitch / Filtre |
| Suppr | vider le layer choisi (dans Volume / Pitch / Filtre : retirer les points choisis) |
| Ctrl + Maj + glisser | faire défiler le contenu du sample choisi |
| Double-clic sur un réglage | sa valeur par défaut |
| Ctrl en glissant une tuile sur une autre | dupliquer au lieu d'échanger (un + orange s'affiche) |

Les autres touches (barre d'espace, etc.) restent à Ableton.

## 9. Bon à savoir

- **Vélocité** (page Jeu) : Sensibilité règle l'effet sur le volume. **Expressive** : frappé fort = plus d'attaque et
  plus ouvert, doux = plus sourd.
- **Micro-variations** (page Jeu) : chaque coup un peu différent (volume, pitch, filtre, départ), jamais deux fois
  presque pareil. Même passage du morceau = même son, donc l'export du morceau sonne comme l'écoute.
- **Hasard** : « samples seuls » tire des samples de la Bibliothèque ; « samples + réglages » bouge aussi quelques
  réglages selon la dose. Le volume de sortie et le limiteur ne sont jamais tirés. Tout s'annule avec Ctrl + Z.
- **Presets** : un clic sur le nom du preset ouvre l'**explorateur** : catégories Snare, Heavy snare, Clap, Rim et
  Mes presets ; 12 presets d'usine, un clic charge (l'explorateur reste ouvert pour comparer). Bouton Preset >
  Enregistrer sous : on choisit la catégorie. Un preset garde ses samples. Ils sont dans
  `Documents/Droz/Snare/Presets/<catégorie>/`.
- Un limiteur de sécurité garde la sortie sous -0,3 dBFS : si le message « Crête au plafond » apparaît, baissez un peu.
