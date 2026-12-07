# CCB Granular : cahier des charges

Statut : **v1 codée** (voir « 9. Ce que contient la v1 »). Ce document reste la référence de ce qu'on construit.

**Projet à part dans l'écosystème CCB** : CCB Granular n'est pas une brique du Rack. Il a sa propre compilation
(`.github/workflows/granular.yml`, lançable à la main avec « Windows seul ») et son propre zip
(`CCB-Granular-Windows.zip`, `CCB-Granular-macOS.zip`, release `granular-derniere-version`). La suite se compile sans lui
(`-DCCB_BUILD_GRANULAR=OFF`). Seul lien de code : il réutilise le DSP et l'écran de CCB Filter.

---

## 1. En une phrase

Un **instrument MIDI polyphonique** de synthèse granulaire à **trois lanes** de samples, toujours visibles,
chacune avec sa couleur néon. Chaque grain peut passer par une "couleur" CCB, les loops se warpent comme
dans un séquenceur, et un filtre CCB avec un pad XY termine la chaîne.

Usages visés : textures, ear candy, retexturer des synthés, pads.

C'est le premier **instrument** de la suite : les autres briques CCB sont des effets.

---

## 2. Architecture du son

```
                 ┌── Lane 1 (sample + warp + moteur de grains + couleurs) ──┐
Note MIDI ──────►├── Lane 2 (idem)                                           ├──► Mixer ──► Env. ──► Filtre CCB ──► Sortie
                 └── Lane 3 (idem)                                           ┘          (globale)   (HP + LP, pad XY)
```

- Une note jouée déclenche une **voix**. Chaque voix fait tourner un nuage de grains dans **chacune des trois lanes**.
- Polyphonie : nombre de voix réglable (valeur par défaut proposée : 8, max 16).
- Une seule enveloppe **AHDSR** globale (à points, façon Vital), appliquée au mix des trois lanes, par voix.
- Pas de feedback, pas de modulation (LFO, chaos), pas de Randomizer, pas d'effets embarqués autres que le filtre.
  Le reste se fera avec CCB Rack derrière.

---

## 3. Une lane (×3, réglages identiques)

### 3.1 Source

| Réglage | Détail |
|---|---|
| Chargement | Glisser-déposer d'un fichier audio (WAV, AIFF, FLAC et MP3) ou bouton "charger". Le sample est enregistré avec le preset. |
| Accordage | **Demi-tons** (-24 à +24) et **centièmes** (-100 à +100), pour remettre le sample dans la bonne tonalité. |
| Détection de note | Bonus : propose automatiquement l'accordage à partir de la note détectée dans le sample. |
| Suivi du clavier | Interrupteur **Key**. Activé par défaut : la note jouée transpose les grains, une voix par note. Désactivé : la lane joue à hauteur fixe (texture qui ne suit pas la mélodie) et ne fait tourner **qu'un seul nuage**, tant qu'au moins une touche est tenue : un accord de 4 notes ne multiplie pas la texture par 4. Ce nuage suit l'enveloppe (attaque à la première touche, release quand la dernière est relâchée). |

### 3.2 Warp (loops)

Quand on importe une loop, on peut la **caler au tempo** du projet comme dans un séquenceur :

- **Bouton Warp** on / off. Off : le sample est lu tel quel.
- **Tempo d'origine** détecté automatiquement et modifiable à la main.
- **Marqueurs de warp** posés sur la forme d'onde : double-clic pour en ajouter, glisser pour déplacer, clic droit pour supprimer.
  Des marqueurs proposés automatiquement sur les transitoires servent de points d'accroche.
- **Aimant** : en maintenant **Alt** (Option sur Mac) pendant qu'on tire un marqueur, il se cale sur la grille.
  La sous-division se choisit **en bas à droite de l'écran de la lane** : 1 mesure, 1/2, 1/4, 1/8, 1/16, 1/32, 1/8 T, 1/16 T.
  La grille (mesures, temps, sous-divisions) est dessinée sur la forme d'onde.
- **Quatre algorithmes** :

| Mode | Pour quoi | Principe |
|---|---|---|
| **Beats** | Batteries, loops rythmiques | Découpe aux transitoires, chaque tranche est replacée sur la grille sans être étirée |
| **Tones** | Sons mélodiques monophoniques (voix, basse, lead) | Étirement synchronisé sur la période (garde le timbre et la hauteur nets) |
| **Texture** | Nappes, sons bruités, sons sans hauteur nette | Étirement granulaire, avec un réglage de "flou" (aléa des grains d'étirement) |
| **Complex** | Morceaux complets, mixes, sons riches | Vocodeur de phase, le plus fidèle et le plus gourmand |

**Choix technique proposé** : le warp est **calculé en arrière-plan** (pas dans le temps réel audio). Dès qu'on bouge un
marqueur, qu'on change d'algorithme ou que le tempo de l'hôte change, la lane recalcule une version "warpée" de la loop ;
le moteur de grains lit ensuite cette version. Avantages : le warp ne coûte rien pendant le jeu, et les quatre algorithmes
peuvent être aussi lourds que nécessaire. Inconvénient : un court délai (fraction de seconde) après chaque changement,
pendant lequel on garde l'ancienne version.

Conséquence intéressante : une loop warpée + **Scan synchronisé** (voir 3.3) fait défiler la loop en rythme avec le projet,
tout en restant granulée.

### 3.3 Granulation

| Réglage | Plage | Détail |
|---|---|---|
| **Position** | 0 à 100 % | Où les grains sont pris dans le sample |
| **Scan** | bipolaire | Défilement automatique de la position. À midi : **Arrêt** (zone morte). À droite : à l'endroit, à gauche : à l'envers. Libre : jusqu'à ×4 la vitesse normale. **Sync** : ×1/8, ×1/4, ×1/2, ×1, ×2, ×4 calés sur le tempo (×1 = la loop warpée défile exactement au tempo) |
| **Spray** | 0 à 100 % | Aléa sur la position de chaque grain |
| **Taille** | 1 ms à 2 s | Durée d'un grain. **Sync** : en divisions de temps (1/64 à 1 mesure, pointé, triolet) |
| **Densité** | 0,5 à 200 grains / s | **Sync** : en divisions de temps |
| **Mode de densité** | Synchrone / Nuage | Synchrone : grains réguliers (son plus tonal). Nuage : grains à des instants aléatoires |
| **Pitch** | -24 à +24 demi-tons | Transposition des grains (en plus de l'accordage et du clavier) |
| **Aléa de pitch** | 0 à 1200 centièmes | Désaccord aléatoire de chaque grain, en **centièmes** (courbe progressive : très fin sur la première moitié de la course) |
| **Q** (quantifier) | on / off, par lane | Off : l'aléa est libre, en centièmes. On : chaque grain est arrondi sur la note la plus proche de la **gamme globale** (voir 4), l'aléa s'affiche alors en demi-tons (± 0 à 12) |
| **Octave** | bipolaire | À midi : rien. À gauche : probabilité qu'un grain sorte **une octave plus bas**. À droite : probabilité qu'il sorte **une octave plus haut** (100 % en butée) |
| **Reverse** | 0 à 100 % | Probabilité qu'un grain soit lu à l'envers |
| **Fenêtre** | Hann, Gauss, Triangle, Trapèze, Percussive | Forme du grain, plus un réglage continu de **forme** (douceur / attaque) |
| **Spread** | 0 à 100 % | Panoramique aléatoire de chaque grain |
| **Freeze** | on / off | Fige la tête de lecture **sans toucher au réglage de Scan** : une pause instantanée sur un endroit qui sonne bien. Relâché, le Scan reprend comme avant. (Scan sur Arrêt = réglage permanent) |

### 3.4 Grains colorés

Chaque grain peut, au hasard, passer par une couleur CCB avant d'être mélangé.

| Réglage | Détail |
|---|---|
| **Dose** | 0 à 100 % : probabilité qu'un grain soit coloré |
| **Couleurs actives** | Cases à cocher : **Tape** (saturation douce + pleurage), **Crush** (bits / fréquence d'échantillonnage), **Drive** (saturation), **Filter** (filtre résonant aléatoire) |
| **Intensité** | 0 à 100 % : force de l'effet sur les grains colorés |

Les traitements par grain sont des **versions allégées** des briques existantes (`shared/dsp`) : un traitement par grain
coûte cher quand il y a des centaines de grains par seconde.

### 3.5 Écran interactif

- Forme d'onde en grand, sur toute la largeur de la lane.
- Les grains apparaissent en **lueurs néon vaporeuses** à l'endroit où ils sont lus : taille de la lueur = taille du grain,
  intensité = volume, teinte légèrement décalée pour les grains colorés, trainée inversée pour les grains à l'envers.
- **Zone de grains dessinable** : on trace à la souris la région où les grains ont le droit de tomber (une ou plusieurs plages).
  La Position et le Spray travaillent à l'intérieur de cette zone.
- Les marqueurs de warp et la grille de temps s'affichent sur la même forme d'onde quand le warp est actif.
- **Point de lecture à la main** : on attrape à la souris la tête de lecture (la ligne de Position) et on la déplace en direct.
  - Pendant qu'on la tient, les grains suivent la souris : le Scan est suspendu, et la vitesse du geste s'entend (on "frotte" le sample).
  - Au relâchement, le Scan reprend depuis le nouvel endroit (avec Freeze, la tête reste où on l'a posée).
  - Clic n'importe où sur la forme d'onde : la tête saute à cet endroit et peut être tirée aussitôt.
  - Le déplacement met à jour le paramètre **Position**, donc il s'enregistre en automation dans le séquenceur.

### 3.6 Mixage de la lane

Volume, pan, **mute**, **solo**.

---

## 4. Section globale

| Élément | Détail |
|---|---|
| **Enveloppe** | Une seule, sur le mix des lanes. **AHDSR** : Attaque, Hold, Decay, Sustain, Release (pas de Delay). Réglable **à la main sur un écran, façon Vital** : on tire les points (temps, et niveau de sustain), on tire la poignée au milieu de chaque segment pour le **courber** (exponentiel / logarithmique ; la poignée suit exactement la souris et se cache sur un segment trop court ou plat), double-clic sur une poignée = droite. Zoom automatique de l'écran. Potards en dessous pour le réglage précis |
| **Jeu** | Poly / Mono / Legato, nombre de voix (1 à 16), Glide |
| **Gamme** | Une seule pour tout l'instrument (les trois lanes jouent dans la même tonalité), dans la barre du haut : **tonique** (Do à Si) + **gamme** dans une liste (Chromatique, Majeure, Mineure, Dorien, Phrygien, Lydien, Mixolydien, Mineure harmonique, Penta majeure, Penta mineure, Blues, Par tons, Accord majeur, Accord mineur, Quintes, Octaves) + un **mini clavier de 12 notes** qui montre les notes retenues : un clic ajoute ou retire une note, la gamme passe alors en **Perso**. Gamme **absolue** : les grains tombent sur les notes de la tonalité quelle que soit la note jouée, ce qui reste juste quand on joue des accords. Suppose que le sample est bien accordé (réglage Accord de la lane) |
| **Volumes** | Le volume de chaque lane est dans l'en-tête de la lane (fader horizontal à sa couleur), à côté de M / S |
| **Filtre CCB** | **Le module CCB Filter complet**, mêmes options (`FilterProcessor` et `FilterScreen` réutilisés) : HP et LP colorés (on / off, fréquence, résonance, pente continue 6 à 72 dB/oct), modes **Ladder / Diode / Clean**, Drive, Drift, Spread, Mix ; réglages fins : Res Comp, Auto Gain, Oversampling 1x / 2x / 4x, Analyseur, Output, Bypass. Le pad XY, c'est l'écran du filtre : chaque nœud HP / LP se tire (horizontal = fréquence, vertical = résonance, molette = pente, clic droit = on / off) |
| **Master** | Volume de sortie |

---

## 5. Interface

### Orchestration de l'écran

Avec 14 potards par lane, l'enveloppe et le filtre complet, l'interface est la plus dense de la suite. Organisation retenue :

```
┌ Barre : logo · preset · Jeu (Poly/Mono/Legato, voix, Glide) · tempo · Master ─────────────────────────┐
├ LANE 1 : en-tête (sample, accord, Key, Warp, Sync, Nuage, Freeze, Vol, M, S) ┬ ENVELOPPE              │
│          forme d'onde + pied d'écran (état, aimant, grille)                  │ écran à points + 5      │
│          Lecture · Grain · Hauteur · Espace · Grains colorés                 │ potards                 │
├ LANE 2 (idem)                                                                ├ FILTRE (CCB Filter)     │
├ LANE 3 (idem)                                                                │ modes, écran, 4 potards │
└──────────────────────────────────────────────────────────────────────────────┴ tiroir réglages fins ────┘
```

- Les volumes des lanes passent dans leurs en-têtes et le Master dans la barre du haut : plus de mixer séparé,
  ce qui libère la colonne de droite pour l'enveloppe et le filtre.
- Les réglages peu utilisés vont dans des **tiroirs** (`CCBDrawer`) : réglages fins du filtre, et plus tard détails du warp.
- **Taille** : les autres CCB ont une base de 1000 × 600 ; CCB Granular a sa propre base, environ **1480 × 1000**,
  avec le même zoom mémorisé que le reste de la suite (`WindowSize`, de 60 % à 250 %), pour tenir sur un écran
  de portable à 75 %.

### Rendu

- Direction artistique CCB (polices, `CCBLookAndFeel`), poussée vers le **liminal / vaporwave** : fond sombre, lueurs néon, légère brume.
- Couleurs des lanes : **1 cyan**, **2 rose / magenta**, **3 ambre**. Section globale en blanc givré, filtre en **violet** (comme CCB Filter).
- Grains : lueur dont la taille suit la taille du grain ; teinte décalée pour les grains colorés ; trainée pour les grains à l'envers ;
  petit anneau pour les grains transposés à l'octave.

Maquette interactive : https://claude.ai/artifact/F1q5EL5CPZ81rQewVrWaPR

## 6. Découpage en versions

### v1 : l'instrument jouable
- Trois lanes : chargement, accordage, Key, mixage
- Moteur de grains complet (3.3), polyphonie, enveloppe AHDSR à points
- Écran : forme d'onde et grains néon, point de lecture attrapable à la souris
- Filtre global et pad XY
- Sauvegarde des presets avec les samples

### v2 : la signature
- Grains colorés
- Zone de grains dessinable
- Synchro au tempo (Scan, Taille, Densité)

### v3 : le warp
- Marqueurs, détection du tempo et des transitoires
- Beats et Texture d'abord, puis Tones et Complex (les plus durs à bien faire)

### Plus tard (si besoin)
- Détection automatique de la note pour l'accordage
- Séquenceur de probabilité pour des grains rythmiques

---

## 7. Hors périmètre (décidé)

Grains guidés par l'analyse, feedback, LFO / modulation, Randomizer et Mutate, effets embarqués autres que le filtre
(reverb, delay : ce sera CCB Rack).

---

## 8. Décisions prises

- Lane 3 : **ambre** (d'abord violet, échangé avec le filtre). Filtre : **violet**.
- Key désactivé : **un seul nuage** tant qu'une touche est tenue.
- Pas de bouton "Play" de lecture normale de la loop warpée.
- **MP3** accepté en plus de WAV, AIFF et FLAC.
- Point de lecture déplaçable à la souris (voir 3.5).
- Aimant des marqueurs de warp avec Alt, sous-division en bas à droite de l'écran.
- Aléa de pitch en centièmes + potard Octave bipolaire. Quantification gardée : bouton Q par lane, gamme globale (tonique + liste + mini clavier perso) dans la barre du haut.
- Scan bipolaire avec Arrêt au centre, en libre comme en Sync.
- Enveloppe AHDSR à points façon Vital.
- Filtre : module CCB Filter complet, mêmes options.

---

## 9. Ce qui est codé (v1 + v2 + v3)

Fichiers : `shared/dsp/granular/` (moteur, paramètres, samples, warp), `plugins/CCBGranular/` (plugin et interface),
`tests/GranularTests.cpp` (tests DSP) et `tests/GranularSnapshot.cpp` (captures et vérifications de l'interface).

**v1 :**
- Instrument VST3 / AU (type instrument), stéréo, 1 à 16 voix, Poly / Mono / Legato, Glide (Mono et Legato), pédale de sustain.
- Trois lanes : chargement par bouton ou glisser-déposer (WAV, AIFF, FLAC, Ogg, MP3), décodage en arrière-plan,
  accord (demi-tons + centièmes), Key (un seul nuage partagé quand Key est coupé), Nuage / Synchrone, Freeze, volume, pan, mute, solo.
- Granulation : Position, Scan (bipolaire, Arrêt au centre), Spray, Taille, Densité, Fenêtre (5 formes) + Forme,
  Pitch, Aléa en centièmes + Q sur la gamme, Octave bipolaire, Reverse, Spread.
- Gamme globale : tonique, liste de gammes, mini clavier pour une gamme Perso.
- Enveloppe AHDSR à points façon Vital, module CCB Filter complet, Master.
- Écran : forme d'onde, grains néon, tête de lecture attrapable (écrit Position, donc automatisable).
- Projet : samples embarqués (FLAC) jusqu'à 90 s par lane ; au-delà, seul le chemin est gardé.

**v2 :**
- **Grains colorés** par lane : Dose, Intensité, couleurs Tape (pleurage, saturation douce, aigus émoussés),
  Crush (bits + fréquence réduits), Drive (saturation), Filter (passe-bas résonant tiré au sort). Teinte décalée à l'écran.
- **Zone de grains** : crochets en bas de l'écran (double-clic = tout le sample) ; la tête, le Scan et le Spray restent dedans.
  Une seule plage par lane (paramètres Zone Start / Zone End, automatisables).
- **Sync** (pied de l'écran) : Taille et Densité en divisions (1/64 à 1 mesure, triolets), Scan en multiples du tempo
  (×1/8 à ×4, Arrêt au centre). En mode Synchrone et transport en marche, les grains tombent sur la grille de l'hôte.

**v3 : warp**
- Bouton **Warp**, algorithme (**Beats**, **Tones**, **Texture**, **Complex**), **BPM** d'origine (détecté au chargement ;
  une boucle est calée sur un nombre entier de temps), **Grille** (1 mesure à 1/32, triolets).
- Écran en warp : grille des temps, numéros de mesure, attaques détectées (petits traits), marqueurs (triangles du haut).
  Glisser un marqueur ; **Alt** = aimant sur la grille ; double-clic = nouveau marqueur (calé sur l'attaque la plus proche) ;
  clic droit = retirer. Changer le BPM d'origine déplace les marqueurs avec lui.
- La version warpée est calculée en arrière-plan (au tempo du projet), recalculée quand on bouge un marqueur, change
  d'algorithme ou de tempo. Les marqueurs sont sauvegardés avec le projet.
- Algorithmes : Beats = tranches aux attaques jouées à vitesse normale ; Tones = WSOLA ; Texture = grains superposés
  un peu flous ; Complex = vocodeur de phase.

**Limites connues :**
- 40 grains simultanés au plus par lane et par voix (au-delà, des grains sont sautés).
- Un sample est tronqué à 10 minutes.
- Complex adoucit les attaques (pas encore de verrouillage de phase) ; Texture et Complex sortent un peu moins fort que l'original.
- Pas de presets nommés, pas de séquenceur de probabilité (prévu « plus tard »).

---

## 10. Retours du premier essai dans Ableton (faits)

Premier essai : « ça sonne bien ». À faire :

1. **Pan par lane** : un tout petit potard à côté du volume, dans l'en-tête. Le potard Pan sort de la rangée « Espace ».
2. **Filtre par lane** : miniature (écran écrasé, sans spectre) à côté du volume, en plus du filtre master. Seulement
   **coupe-bas et coupe-haut** : pas de résonance, pas de Drive / Drift / Mix.
3. **Accord plus compact** : les cases demi-tons / centièmes prennent moins de place.
4. **Pitch en double** : on garde seulement l'Accord (en haut) ; le potard Pitch de la rangée « Hauteur » disparaît.
5. **Spray à 0 par défaut** sur les lanes.
6. **Plafond de grains** : au-delà d'une certaine densité, on n'entend plus de différence (40 grains au plus par lane et
   par voix). Remonter vers 128, avec une limite globale pour protéger le processeur.
7. **Multibande du CCB Rack** : l'ajouter dans la colonne de droite, sous le filtre master. Code à reprendre de la branche
   `claude/sharp-cerf-0wawb0` : `shared/dsp/MultibandProcessor.*` (3 bandes fixes 120 Hz / 2.5 kHz, compression vers le bas
   et vers le haut ; Amount, Style classique ↔ OTT, Time, Input, Output) et sa dépendance `EqProcessor`. Copier les fichiers
   à l'identique pour que la future fusion avec le Rack ne fasse pas de conflit.
8. **Filtre master plus petit**, **enveloppe un peu plus petite**.
9. **Replier une lane** qu'on n'utilise pas : elle se réduit à son en-tête, les lanes restantes s'agrandissent
   (la fenêtre garde sa taille).
10. **Gestionnaire de presets** (précédent / suivant, menu, Sauver, Sauver sous ; dossier `Documents/CCB Granular/Presets`,
    samples embarqués comme dans les projets) ; pas de presets d'usine, l'utilisateur les fera.
11. **Enveloppe par défaut** : attaque 0 ms, sustain 100 %.

**Fait :** pan et filtre de lane (coupe-bas / coupe-haut 24 dB/oct, sans résonance) en miniature dans l'en-tête ;
accord compact ; potard Pitch retiré de « Hauteur » (le paramètre reste, à 0) ; Spray à 0 ; plafond de grains 128 par lane
et par voix, 1536 au total ; multibande du Rack sous le filtre (désactivé par défaut) ; filtre et enveloppe plus petits ;
bouton ▾ / ▸ pour replier une lane ; barre de presets (◂ nom ▸, Sauver, Sauver sous, dossier
`Documents/CCB Granular/Presets`, extension `.ccbgran`, samples embarqués) ; enveloppe par défaut attaque 0 ms, sustain 100 %.
La barre du haut passe sur deux lignes (presets et Master en haut, Jeu et Gamme en dessous).

## 11. Tonal et Trim (deuxième essai)

- **Tonal** (par lane, potard mis en avant à droite des couleurs de grains) : à droite, il ne reste que la partie tonale du
  sample ; tout ce qui ressemble à une transitoire (attaques, clics, souffle, bruits) part. À gauche, il ne reste que les
  transitoires. Au centre : l'original. Séparation spectrale (médianes temps / fréquence, masque sévère, marge ×2) calculée
  en arrière-plan sur le sample joué (version warpée comprise) ; tonal + transitoires = original. La forme d'onde suit.
  Mesure de test : clics −25 dB dans la couche tonale, son tenu intact.
- **Trim** (par lane, petit potard sous la forme d'onde, à côté de Freeze) : −12 à +24 dB sur le volume du sample ;
  la forme d'onde grossit d'autant.
- Plus tard si besoin : éviter que les grains démarrent sur une attaque.
