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

- **La barre** : presets (flèches pour passer au suivant), Annuler / Rétablir, A / B (deux versions à comparer),
  **Parts** (découpe attaque / corps / queue), le dé (tout tirer au hasard), Aligner, Écouter, Auto (rejoue le coup
  après chaque réglage), et la tuile **EXPORT WAV**.
- **Le grand visuel** : onglet **Son** = la forme d'onde du coup (blanche) et le trait de chaque layer (sa couleur).
  Le trait orange qui passe à chaque coup, c'est la lecture. Onglets **Volume**, **Pitch**, **Filtre** : les courbes
  du layer choisi, à dessiner. Onglet **FX** : les effets sur tout le coup (voir plus bas).
- **Le bandeau du haut du visuel** (la règle des ms) : glissez à gauche / à droite pour vous déplacer, en haut / en
  bas pour zoomer. **Lin / Log** (en haut à droite) : l'axe du temps linéaire, ou logarithmique (l'attaque prend plus
  de place). L'**icône forme d'onde** à côté cache ou montre toutes les traces ; celle de chaque tuile, la trace de ce
  layer seulement (le son ne change pas).
- **Les pages** : **Layer** (volume, pan, pitch, filtre, saturation du layer choisi), **Jeu** (vélocité,
  micro-variations, hasard), **Bibliothèque** (vos samples).
- **Les 7 tuiles en bas** : S1 à S6 (un sample chacun) et SYNTH. Clic = choisir. Chaque tuile a son volume, M (mute),
  S (solo), un cadenas (le hasard n'y touche pas) et un dé (tirer ce layer au hasard).

Laissez la souris une seconde sur n'importe quel bouton : une bulle explique ce qu'il fait.

## 3. Charger des samples

- **Glissez un fichier** (WAV, AIFF, FLAC ou MP3, 10 secondes au plus) depuis l'explorateur ou le navigateur d'Ableton :
  - sur une **tuile** : il va dans ce layer ;
  - sur le **visuel** : il va dans le premier layer vide (avec Parts allumé : celui du rôle de la zone où vous le lâchez).
- **Bibliothèque** : un clic écoute, un double-clic charge dans le layer choisi, et on peut glisser une ligne sur une
  tuile. L'étoile = favori. **Ajouter un dossier** pour vos dossiers de samples.
- **Usine Droz** : 19 snares et 2 bruits (rose, blanc) livrés avec le plugin, dans la Bibliothèque (dossiers Snares
  et Bruits). Le dé et le bouton Parts y piochent aussi.
- **Vos samples à vous** : mettez-les dans `Documents/Droz/Snare/Usine/` (sous-dossiers permis), puis **Relire**.
- Les flèches **< >** de la page Layer passent au sample voisin du même dossier.
- Le projet Ableton garde une copie des samples : il se rouvre même si vous avez effacé ou déplacé les fichiers.

## 4. Votre première snare, en bout à bout

1. Choisissez le preset **Exemple - Bout à bout**, jouez une note : écoutez.
2. Allumez **Parts** (déjà allumé dans cet exemple). Dans l'onglet Son, trois zones : ATTAQUE, CORPS, QUEUE.
   Partant de zéro, un clic sur **Parts** fait la découpe : S1 = Attaque, S2 = Corps, S3 = Queue (un layer vide est
   tiré au hasard dans la Bibliothèque).
3. Glissez un sample claquant sur la zone **Attaque**, un sample rond sur **Corps**, un sample long sur **Queue**.
4. Glissez les **traits verticaux** pour déplacer les frontières (15 et 90 ms au départ), et les **bords des bandes
   grises** pour allonger les fondus entre deux parties (en mode Parts, ce sont eux qu'on règle, pas les fondus de
   chaque sample). Clic droit sur une bande grise : sa courbe (Auto est bien
   dans la plupart des cas).
5. **Ctrl + Maj + glisser** dans le visuel fait défiler le contenu du sample choisi sans bouger la zone : pour choisir
   quel morceau du sample tombe dans sa partie. La valeur s'affiche en haut à droite ; double-clic dessus = retour.
6. **Aligner** cale la phase des layers entre eux (plus de grave, moins de son creux).
7. Le SYNTH (septième tuile) ajoute un sinus qui tombe de 400 à 180 Hz : montez son volume pour un corps qui claque.

En **superposé** (Parts éteint), tous les layers jouent en entier. Choisissez un layer **Libre** dans le visuel :
glissez son corps pour le décaler, son bord droit pour le raccourcir, les petits carrés en haut pour ses fondus
(ils ne se croisent jamais). Le **carré en bas à gauche** déplace le début du son en gardant le haut du fondu en
place (comme dans Ableton), celui **en bas à droite** la fin. Glissez la **pente** d'un fondu pour la courber ; clic
droit dessus : elle redevient droite.

## 5. Dessiner une enveloppe

Onglets Volume, Pitch ou Filtre :

- **double-clic** : ajouter un point (32 au plus) ; **glisser** un point : le déplacer ; **clic droit** : le supprimer ;
- **glisser dans le vide** : un rectangle choisit plusieurs points, qui bougent ensemble ; **Suppr** les retire ;
- glisser un **segment** vers le haut ou le bas : sa courbure (le segment survolé s'allume) ; **clic droit** sur un
  segment courbé : il redevient droit ;
- le pitch d'un sample va de -24 à +24 demi-tons ;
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

## 7. Exporter

Glissez la tuile **EXPORT WAV** dans une piste audio d'Ableton : le coup arrive en WAV 24 bits, effets et queue compris,
sans silence au début. Glissée sur une tuile, elle remet le coup entier dans ce layer (rééchantillonnage). Un clic :
enregistrer sous. L'export sonne exactement comme ce que vous entendez, sans les micro-variations.

## 8. Raccourcis

| Touche | Effet |
|---|---|
| 1 à 7 | choisir S1 à S6, ou SYNTH |
| Ctrl + Z | annuler (30 étapes et plus) |
| Ctrl + Maj + Z (ou Ctrl + Y) | rétablir |
| Suppr | vider le layer choisi (dans Volume / Pitch / Filtre : retirer les points choisis) |
| Ctrl + Maj + glisser | faire défiler le contenu du sample choisi |
| Double-clic sur un réglage | sa valeur par défaut |

Les autres touches (barre d'espace, etc.) restent à Ableton.

## 9. Bon à savoir

- **Vélocité** (page Jeu) : Sensibilité règle l'effet sur le volume. **Expressive** : frappé fort = plus d'attaque et
  plus ouvert, doux = plus sourd.
- **Micro-variations** (page Jeu) : chaque coup un peu différent (volume, pitch, filtre, départ), jamais deux fois
  presque pareil. Même passage du morceau = même son, donc l'export du morceau sonne comme l'écoute.
- **Hasard** : « samples seuls » tire des samples de la Bibliothèque ; « samples + réglages » bouge aussi quelques
  réglages selon la dose. Le volume de sortie et le limiteur ne sont jamais tirés. Tout s'annule avec Ctrl + Z.
- **Presets** : bouton Preset > Enregistrer sous. Un preset garde ses samples. Ils sont dans
  `Documents/Droz/Snare/Presets/`.
- Un limiteur de sécurité garde la sortie sous -0,3 dBFS : si le message « Crête au plafond » apparaît, baissez un peu.
