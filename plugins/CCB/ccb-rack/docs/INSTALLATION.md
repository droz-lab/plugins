# Installer les plugins CCB et les utiliser dans Ableton Live

Il y a deux chemins :

- **Chemin A, le plus simple** : télécharger les plugins déjà compilés par GitHub. Rien à installer à part les plugins.
- **Chemin B** : compiler toi-même sur ton ordinateur (Visual Studio 2022 sur Windows, Xcode sur Mac). Utile pour modifier le code.

Dans les deux cas, on finit par « Installer » puis « Ableton ».

Formats :
- **Windows** : VST3.
- **Mac** : VST3 **et** AU (Audio Unit). Ableton Live sait lire les deux ; un seul suffit. Logic Pro et GarageBand n'utilisent que l'AU.

---

## Chemin A : télécharger les plugins compilés

**Tous les plugins sont dans un seul zip, toujours au même endroit.** Ces deux liens ne changent jamais
et donnent toujours la dernière version qui compile et passe les tests :

- Windows : https://github.com/YoY-coder/CCB/releases/download/derniere-version/CCB-Windows.zip
- Mac (Intel et Apple Silicon) : https://github.com/YoY-coder/CCB/releases/download/derniere-version/CCB-macOS.zip

(Page de la release : https://github.com/YoY-coder/CCB/releases/tag/derniere-version)

Double-clique sur le zip pour le décompresser. Tu obtiens toujours le même dossier **`CCB`** :

```
CCB/
  LISEZMOI.txt
  VST3/   CCB Tape.vst3, CCB Distortion.vst3, CCB Filter.vst3, CCB Comp.vst3,
          CCB Noise.vst3, CCB Delay.vst3, CCB Crush.vst3, CCB Reverb.vst3
  AU/     les mêmes en .component (Mac seulement)
```

Un plugin = un fichier, jamais de doublon. Pour mettre à jour, il suffit de recopier par-dessus.

*Version en cours de test (avant qu'elle arrive sur `main`)* : https://github.com/YoY-coder/CCB/actions > la ligne la plus
haute avec une **coche verte** > tout en bas, rubrique **Artifacts** > `CCB-Windows` ou `CCB-macOS`. Même dossier `CCB` à l'intérieur.

Passe ensuite à « Installer les plugins ».

---

## Chemin B : compiler soi-même

La compilation produit **tous** les plugins d'un coup.

### Windows (Visual Studio 2022)

**À installer une seule fois :**

1. **Visual Studio 2022 Community** (gratuit) : https://visualstudio.microsoft.com/fr/vs/community/
   Pendant l'installation, coche la case **« Développement Desktop en C++ »**. C'est elle qui apporte le compilateur et CMake. Laisse le reste par défaut.
2. **Git pour Windows** : https://git-scm.com/download/win (installation par défaut, « Next » partout).

**Compiler :**

1. Ouvre le menu Démarrer, tape **« Developer PowerShell for VS 2022 »** et lance-le.
2. Copie-colle ces commandes, une par une (Entrée après chacune) :

```bash
cd $HOME\Documents
```

```bash
git clone https://github.com/YoY-coder/CCB.git
```

```bash
cd CCB
```

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
```

La première fois, cette étape télécharge JUCE : compte 2 à 5 minutes.

```bash
cmake --build build --config Release
```

La compilation prend 5 à 15 minutes la première fois.

3. Les plugins sont ici (un dossier par plugin, même modèle pour les huit) :
   - `Documents\CCB\build\plugins\CCBTape\CCBTape_artefacts\Release\VST3\CCB Tape.vst3`
   - `Documents\CCB\build\plugins\CCBDistortion\CCBDistortion_artefacts\Release\VST3\CCB Distortion.vst3`
   - `Documents\CCB\build\plugins\CCBComp\CCBComp_artefacts\Release\VST3\CCB Comp.vst3`
   - `Documents\CCB\build\plugins\CCBNoise\CCBNoise_artefacts\Release\VST3\CCB Noise.vst3`
   - `Documents\CCB\build\plugins\CCBCrush\CCBCrush_artefacts\Release\VST3\CCB Crush.vst3`
   - `Documents\CCB\build\plugins\CCBReverb\CCBReverb_artefacts\Release\VST3\CCB Reverb.vst3`
   - et de même pour `CCBFilter` et `CCBDelay`.

4. Facultatif, vérifier que tout va bien (doit finir par `100% tests passed`) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

*Variante avec l'interface de Visual Studio* : après la commande `cmake -S . -B build ...`, double-clique sur `build\CCB.sln`. En haut, choisis **Release**, puis menu **Générer > Générer la solution**.

**Mettre à jour plus tard** (quand le code a changé sur GitHub), dans le dossier `CCB` :

```bash
git pull
```

```bash
cmake --build build --config Release
```

### macOS (Xcode)

**À installer une seule fois :**

1. **Xcode** depuis l'App Store (gratuit, gros téléchargement). Lance-le une fois et accepte la licence.
2. Ouvre l'app **Terminal** (Applications > Utilitaires) et installe les outils en ligne de commande :

```bash
xcode-select --install
```

3. **CMake** : télécharge la version « macOS 10.13 or later » (`.dmg`) sur https://cmake.org/download/, glisse CMake dans Applications, puis dans le Terminal :

```bash
sudo "/Applications/CMake.app/Contents/bin/cmake-gui" --install
```

(Il demande ton mot de passe de session Mac : c'est normal, il ajoute la commande `cmake`.)

**Compiler**, dans le Terminal :

```bash
cd ~/Documents
```

```bash
git clone https://github.com/YoY-coder/CCB.git
```

```bash
cd CCB
```

```bash
cmake -S . -B build -G Xcode
```

```bash
cmake --build build --config Release
```

Les plugins sont ici (binaire universel Intel + Apple Silicon), en VST3 et en Audio Unit (AU) :
- `~/Documents/CCB/build/plugins/CCBTape/CCBTape_artefacts/Release/VST3/CCB Tape.vst3`
- `~/Documents/CCB/build/plugins/CCBTape/CCBTape_artefacts/Release/AU/CCB Tape.component`
- `~/Documents/CCB/build/plugins/CCBDistortion/CCBDistortion_artefacts/Release/VST3/CCB Distortion.vst3`
- `~/Documents/CCB/build/plugins/CCBDistortion/CCBDistortion_artefacts/Release/AU/CCB Distortion.component`
- `~/Documents/CCB/build/plugins/CCBReverb/CCBReverb_artefacts/Release/VST3/CCB Reverb.vst3`
- `~/Documents/CCB/build/plugins/CCBReverb/CCBReverb_artefacts/Release/AU/CCB Reverb.component`
- et de même pour `CCBComp`, `CCBNoise`, `CCBFilter`, `CCBDelay` et `CCBCrush`, par exemple
  `~/Documents/CCB/build/plugins/CCBCrush/CCBCrush_artefacts/Release/VST3/CCB Crush.vst3` et
  `~/Documents/CCB/build/plugins/CCBCrush/CCBCrush_artefacts/Release/AU/CCB Crush.component`

Facultatif, vérifier que tout va bien (doit finir par `100% tests passed`) :

```bash
ctest --test-dir build -C Release --output-on-failure
```

*Variante avec l'interface d'Xcode* : après `cmake -S . -B build -G Xcode`, ouvre `build/CCB.xcodeproj`, choisis la cible **CCBReverb_VST3** (ou **CCBReverb_AU**, **CCBTape_VST3**...), puis menu **Product > Build For > Running**.

**Mettre à jour plus tard** :

```bash
git pull
```

```bash
cmake --build build --config Release
```

---

## Installer les plugins

Ferme Ableton Live avant de copier.

### Windows

1. Ouvre l'Explorateur et va dans `C:\Program Files\Common Files\VST3`
   (colle ce chemin dans la barre d'adresse de l'Explorateur).
2. Copie-y **tout le contenu** du dossier `CCB\VST3` du zip (les huit dossiers `CCB … .vst3`). Si Windows demande de remplacer, réponds **Remplacer** (c'est la mise à jour). Windows demande une autorisation d'administrateur : accepte.

### macOS

1. Dans le Finder, menu **Aller > Aller au dossier…** et colle : `~/Library/Audio/Plug-Ins/VST3`
   (si le dossier `VST3` n'existe pas, crée-le).
2. Copie-y **tout le contenu** du dossier `CCB/VST3` du zip (les huit `CCB … .vst3`). Si le Finder demande, choisis **Remplacer**.
3. Pour les versions Audio Unit : **Aller > Aller au dossier…** `~/Library/Audio/Plug-Ins/Components` et copie-y le contenu du dossier `CCB/AU`.
   (VST3 ou AU, c'est le même son : l'un des deux suffit.)
4. **Seulement si tu les as téléchargés depuis GitHub (chemin A)** : macOS bloque les fichiers téléchargés qui ne viennent pas d'un développeur payant. Ouvre le Terminal et colle :

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CCB*.vst3 ~/Library/Audio/Plug-Ins/Components/CCB*.component
```

Sans ces commandes, Ableton dira que le plugin « n'a pas pu être chargé ».

---

## Faire apparaître les plugins CCB dans Ableton Live

1. Lance Ableton Live.
2. Ouvre les réglages :
   - Windows : **Options > Préférences** ;
   - Mac : **Live > Réglages** (ou **Préférences** selon la version).
3. Onglet **Plug-ins** (ou « Plug-Ins »).
4. Active **« Utiliser les dossiers système des plug-ins VST3 »** (Use VST3 Plug-in System Folders).
   Sur Mac, pour les versions AU, active aussi **« Utiliser les Audio Units »** (Use Audio Units).
5. Clique sur **Rescanner** (Rescan) et attends la fin du scan.
6. Dans le navigateur à gauche, catégorie **Plug-ins** : ouvre le dossier **CCB**. les huit plugins (**Tape**, **Distortion**, **Filter**, **Comp**, **Noise**, **Delay**, **Crush**, **Reverb**) sont dedans
   (sur Mac, ils apparaissent sous VST3 et sous Audio Units).
7. Glisse le plugin sur une piste de synthé (ou double-clique dessus avec la piste sélectionnée).
8. Clique sur la petite clé à molette dans la barre de l'appareil pour ouvrir la fenêtre du plugin.

Si un plugin n'apparaît pas :
- vérifie que le dossier copié s'appelle bien `CCB Crush.vst3` (ou `CCB Tape.vst3`…) et qu'il est directement dans le dossier `VST3` (pas dans un sous-dossier `CCB` ou `VST3` issu du zip) ;
- sur Mac, relance la commande `xattr` ci-dessus, puis **Rescanner** ;
- en dernier recours, maintiens **Alt** (Windows) ou **Option** (Mac) en cliquant sur **Rescanner** : Ableton refait un scan complet.

---

## Premier essai avec CCB Tape : quoi écouter

1. Mets un synthé bien propre (une nappe en dents de scie, par exemple) et ajoute CCB Tape.
2. **Drive** de 0 à 80 % : le son s'épaissit et s'arrondit, le volume reste à peu près le même grâce à **Auto Gain**.
3. **Speed** : 7.5 = sombre, grave gonflé ; 15 = neutre ; 30 = ouvert.
4. **Wow** à 40 %, **Rate** entre 0.4 et 0.8 Hz : la hauteur ondule lentement, de façon irrégulière.
5. **Drift** : l'image stéréo devient plus large et plus floue.
6. **Hiss** : souffle de bande, à doser très bas.
7. **RND** avec **Amount** à 30 % : petites variations autour du réglage. À 100 % : tirage complet.

Bon à savoir :
- **Oversampling** 1x = aucun délai. 2x / 4x = environ 1 ms de délai, compensé automatiquement par Ableton, et une saturation plus propre dans les aigus. Change-le à l'arrêt : un petit clic est possible au moment du changement.
- La taille de la fenêtre (coin en bas à droite) et tous les réglages sont enregistrés avec le projet.

---

## Premier essai avec CCB Distortion : quoi écouter

1. Mets un synthé bien propre (nappe ou basse) et ajoute CCB Distortion. Lance une boucle.
2. **Drive** de 0 à 60 % : le son gagne du grain sans devenir plus fort (**Auto Gain**). Coupe **AUTO GAIN** : là, le volume monte avec le drive.
3. Change de **Mode** pendant la lecture : **Soft** (rond), **Tube** (chaud), **Diode** (pédale d'overdrive), **Fuzz** (gros grain), **Fold** (métallique). Aucun clic. L'écran au centre montre la forme de la courbe ; les deux points suivent ton signal.
4. **Character** : à gauche la courbe est plus ronde, à droite plus franche.
5. **Tight** vers 150 Hz sur une basse : le bas reste net, seul le médium sature.
6. **Bias** vers +50 en mode Soft : plus de chaleur (harmoniques paires).
7. **Mix** à 50 % : mélange propre, sans son « creux ».
8. **Downsample** vers 40 % : le haut du spectre se salit. **Tone** et **Lowpass** pour adoucir.
9. **RND** avec **Amount** à 30 %, puis à 100 % (à 100 %, le drive peut aller à fond).
10. Automatise **Drive** dans Ableton : aucun clic.

Bon à savoir :
- Écoute à volume modéré : Fuzz et Fold poussés, Auto Gain coupé, peuvent être agressifs.
- **Oversampling** : 4x par défaut. 1x = aucun délai ; 2x à 8x = 1 à 1,5 ms de délai, compensé par Ableton. Change-le à l'arrêt.
- La taille de la fenêtre et tous les réglages sont enregistrés avec le projet.

---

## Premier essai avec CCB Comp : quoi écouter

Prends une nappe de synthé ou une boucle avec du grave et des attaques.

1. **Le vu-mètre** (au centre) montre par défaut la réduction de gain (**GR**) : au repos l'aiguille est sur 0, plus elle part à gauche, plus ça compresse. Les boutons **IN** / **OUT** affichent les niveaux d'entrée / sortie. À droite, l'**historique** montre la compression « respirer » sur ~4 secondes.
2. **VCA** (par défaut) : baisse **Threshold** jusqu'à voir 3 à 6 dB de réduction. **Ratio** 2:1 à 4:1, **Attack** ~10 ms, **Release** ~100–300 ms ou **AUTO REL** : c'est la « colle » de bus. Monte **SC HPF** vers 100 Hz si la basse fait tout pomper.
3. **OPTO** : même réglage de Threshold. Le son devient plus lent et plus doux ; après une longue phrase très compressée, remarque que l'aiguille revient en deux temps (vite, puis lentement).
4. **FET** : choisis le ratio avec les boutons **4 / 8 / 12 / 20**. Attack très rapide : le grain et la présence arrivent. Essaie **ALL BUTTONS** avec **Mix** vers 40–60 % : compression parallèle agressive, pompage et distorsion.
5. **Color** : la saturation propre à chaque modèle (tube pour Opto, transformateur pour VCA, grain impair pour FET). 0 = presque propre.
6. **AUTO MAKEUP** : compense le volume perdu (estimation). Compare avec **BYPASS** pour juger à volume égal ; ajuste avec **Makeup** ou **Output**.
7. **RND** avec **Amount** à 30 % : petites variations. À 100 % : tirage complet, le modèle peut changer. All Buttons ne peut s'allumer qu'au-delà de 70 %.

Bon à savoir :
- Survole un potard pour voir sa valeur ; double-clic = valeur par défaut. Les temps d'Attack / Release s'affichent en ms selon le modèle choisi.
- Les réglages grisés ne servent pas dans le modèle actuel, mais gardent leur valeur pour quand tu reviens.
- CCB Comp a une latence fixe de ~1 ms (49 échantillons), compensée automatiquement par Ableton.
- Changer de modèle pendant la lecture ne fait pas de clic (fondu de 30 ms).
- La taille de la fenêtre (coin en bas à droite) et tous les réglages sont enregistrés avec le projet.

---

---

## Premier essai avec CCB Noise : quoi écouter

CCB Noise ajoute une couche de bruit « vivant » (vinyle, bande, secteur, radio…) qui respire avec ton synthé.

**Préparer**

1. Mets un synthé bien propre qui joue des notes courtes avec des silences entre elles (un arpège ou des accords piqués).
2. Ajoute **CCB Noise** sur la piste et ouvre sa fenêtre. Par défaut : slot A en **Vinyl** à -30 dB, slot B coupé.
3. **Lance la lecture dans Ableton** (barre d'espace). Important : avec le réglage par défaut **STOP W/ TRANSPORT** allumé, le bruit est coupé tant qu'Ableton est à l'arrêt. C'est voulu : pas de crépitement permanent quand tu ne joues pas. L'écran l'indique en rose (« transport à l'arrêt »).

**Écouter**

1. **NOISE ONLY** (allumé) : tu n'entends que le bruit, pour bien le régler. Rééteins-le ensuite.
2. Slot A, **Level** : de -45 dB (grain à peine perceptible) à -20 dB (texture bien présente).
3. **Texture** : plus de crackles. **Age** : disque plus usé (plus sombre, plus de pops).
4. Change le **Type** avec les flèches (ou clique sur le nom pour la liste) : Tape Hiss, Cassette, Hum, Radio, Digital, White, Pink, Brown. Le changement se fait sans clic.

**Faire respirer le bruit avec le synthé** (section Follower)

Regarde l'écran du haut : la courbe cyan est le volume de ton synthé, la courbe verte celle du bruit, la ligne rose pointillée le seuil (**Threshold**).

1. **Env Amount à +100 %** : le bruit n'existe que quand le synthé joue et colle à son volume, dB pour dB (une note qui s'éteint emporte le bruit avec elle). Dans les silences, il disparaît. À +50 % (défaut), la moitié du bruit reste constante.
2. **Env Amount à -100 %** : l'inverse. Le bruit remplit les silences (comme un vieux disque entre deux morceaux) et s'efface quand le synthé joue.
3. **Env Amount à 0 %** : bruit constant.
4. **Floor** : remonte-le (par exemple -20 dB) pour que le bruit ne disparaisse jamais complètement.
5. Si le bruit ne réagit pas assez, descends la ligne rose du seuil avec la souris (ou monte **Sensitivity**). S'il réagit trop, monte-la.
6. **Attack** / **Release** : par défaut 2 ms / 80 ms, le bruit colle au synthé. **Release** = temps que met le bruit à s'éteindre (ou à revenir) après une note : 300 ms = plus lâche, 1 à 3 s = très lent.
7. **Env > Tone** à +60 % : le bruit s'éclaircit quand le synthé joue et s'assombrit dans les silences.

**Superposer deux bruits**

Allume le slot B (petit interrupteur en haut à droite de la carte), choisis **Hum** à -40 dB, puis ouvre ses **RÉGLAGES** et éteins **ENV FOLLOW** : le ronflement reste constant pendant que le vinyle du slot A suit le synthé.

**Bon à savoir**

- **Mix** : quantité de bruit ajoutée. Le son d'origine garde toujours son niveau. **Dry** permet de baisser le son d'origine.
- **Hum 50 Hz / 60 Hz** : 50 Hz pour un secteur européen, 60 Hz pour un son « américain » ou japonais.
- **RND** avec **Amount** à 30 % : petites variations autour du réglage. Au-delà de 70 %, les niveaux peuvent devenir plus extrêmes. Output, Dry, Bypass, Noise Only et Stop w/ Transport ne bougent jamais.
- Survole un potard pour voir sa valeur, double-clique pour revenir à la valeur par défaut. Le coin en bas à droite agrandit la fenêtre ; la taille et tous les réglages sont enregistrés avec le projet.
- Aucun délai ajouté, et très peu de calcul (moins de 1 % d'un cœur de processeur).

---

## Premier essai avec CCB Crush : quoi écouter

CCB Crush est un bitcrusher qui se règle presque entièrement à la souris, dans le grand écran du milieu.

**Le pad**

1. Mets un synthé bien propre (nappe, basse ou arpège) et ajoute **CCB Crush**. Lance une boucle.
2. Dans l'écran, la ligne pâle est ton son d'origine, la ligne néon blanche le son crushé.
3. Attrape le **point lumineux** :
   - vers la **gauche** = moins d'échantillons par seconde (**Rate**, de 200 Hz à la fréquence d'Ableton) : le son devient métallique, « vieux numérique » ;
   - vers le **bas** = moins de bits (**Bits**, de 24 à 1) : le son devient granuleux, puis cassé.
   La ligne néon devient un escalier, et l'écran lui-même se dégrade (gros pixels, paliers de couleur, lignes de balayage).
4. **Shift + glisser** : réglage fin. **Double-clic** dans l'écran : retour au réglage par défaut (12 bits, 22 kHz).
5. Les valeurs sont écrites en grand sous l'écran (« 12.0 BIT · 22.0 kHz »). **Clique sur une valeur** pour la taper au clavier
   (ex. `8`, ou `8k` / `8000` pour le rate), puis Entrée.

**Trois réglages types**

- **Patine vintage** : mode **SAMPLER**, ~12 bits, ~26 kHz, Alias 20 %, Drive +4 dB. Le son reste propre mais prend la couleur d'un vieux sampler.
- **Téléphone / vieux numérique** : mode **µ-LAW**, ~8 bits, ~8 kHz.
- **Destruction** : ~2 à 3 bits, ~1 kHz, Alias 100 %, Drive +12 dB, et un peu de **Gate** (dans le tiroir) pour couper le grésillement dans les silences.

**Les cinq potards**

- **Drive** : pousse l'entrée (0 à +24 dB) avec une saturation douce, pour attaquer le crush plus fort.
- **Alias** : 0 % = crush « lisse », filtré comme un vieux convertisseur ; 100 % = escaliers et repliement métallique bruts.
- **Jitter** : l'horloge devient instable, le numérique devient sale et organique. Le point tremble et l'écran « glitche ».
- **Wander** : le point dérive lentement tout seul autour de ton réglage (on voit un point fantôme relié par un fil). Le crush respire.
- **Mix** : dosage entre le son d'origine et le son crushé.

**Le tiroir « ⋯ »** (en haut à droite) : **Spread** (crush stéréo large), **Dither** (grain plus « bruit » que « distorsion »),
**Gate**, **Output**, **Bypass**, et **RND** avec son **Amount** (RND est aussi en petit dans le coin de l'écran).

**Bon à savoir**

- Le volume est compensé automatiquement : baisser les bits ou monter le Drive change le caractère, pas le niveau.
- **RND** : à Amount moyen, Bits restent entre 6 et 14 et Rate entre 4 et 22 kHz ; à Amount élevé, jusqu'à 2 bits et 500 Hz. Output, Bypass et Gate ne bougent jamais.
- Les trois modes (icônes au-dessus de l'écran) changent sans clic, en fondu. Bouger le point ou automatiser Bits / Rate ne fait pas de clic non plus.
- Le réglage en Hz et en bits donne le même son que le projet soit à 44,1, 48, 96 ou 192 kHz.
- Aucun délai ajouté, très peu de calcul. La taille de la fenêtre, l'ouverture du tiroir et tous les réglages sont enregistrés avec le projet.
- Dans l'automation d'Ableton, Rate va de 200 Hz à 192 kHz : tout ce qui dépasse la fréquence du projet revient à « pas de réduction de rate ».

---

## Premier essai avec CCB Filter : quoi écouter

Par défaut, le filtre est presque neutre (coupe-bas à 20 Hz, coupe-haut à 20 kHz, mode Ladder).

1. Mets un synthé riche (dents de scie) ou une boucle de batterie, ajoute CCB Filter.
2. Dans le grand écran, attrape le nœud **LP** (rose) et glisse-le vers la gauche jusqu'à ~1 kHz : le son s'assombrit.
3. Glisse-le **vers le haut** : la résonance monte, un pic chante sur la coupure. Fais des allers-retours gauche-droite : c'est le balayage classique.
4. **Molette** sur le nœud : la pente change en continu (6 à 72 dB/oct). 6-12 = doux et musical, 48-72 = mur net.
5. **Drive** à 50 % : le filtre sature, la résonance devient plus ronde et plus vivante. Change de **Mode** : Diode = acide, nasillard ; Clean = découpe propre sans couleur.
6. **Res Comp** : à 100 %, le grave reste quand la résonance monte. Baisse-le pour le côté « ladder brut » où tout s'efface sous le pic.
7. **Spread** et **Drift** : élargissent et font vivre l'image stéréo (les courbes gauche et droite apparaissent en trait fin).
8. **RND** avec **Amount** à 30 % : petites variations. À 100 % : tirage complet (le HP peut alors monter très haut et le LP descendre très bas).

Raccourcis sur les nœuds : double-clic = valeurs par défaut, clic droit = allumer / éteindre le filtre, Maj + glisser = réglage fin. Sur chaque potard : survol = valeur affichée, double-clic = valeur par défaut. Le bouton **FFT** cache ou montre l'analyseur.

Bon à savoir :
- **Oversampling** 1x = aucun délai. 2x (par défaut) et 4x = environ 1 ms de délai, compensé automatiquement par Ableton, et une saturation plus propre dans les aigus. Change-le plutôt à l'arrêt : un petit clic est possible au moment du changement.
- Résonance à 100 % avec Drive au maximum : ça peut devenir fort. Un limiteur de sécurité évite les explosions, mais baisse **Output** si besoin.
- La taille de la fenêtre (coin en bas à droite) et tous les réglages sont enregistrés avec le projet.

---

## Premier essai avec CCB Reverb : quoi écouter

CCB Reverb est une grande salle douce et brumeuse, faite pour donner de l'espace à un synthé sans le noyer.
Ouvre-la de préférence **sur la piste du synthé** (en insert, Mix à 30 % par défaut) ; en piste de retour, mets **Mix à 100 %**.

**Préparer**

1. Mets un synthé avec des notes et des silences (nappe qui respire, accords, arpège lent), ajoute **CCB Reverb**, lance la lecture.
2. Par défaut : Decay 2,5 s, Size 60 %, Mix 30 %, caractère **Modern**.

**Le grand écran : choisir la partie du son qui part dans la reverb**

- La bande éclairée en bleu, de 20 Hz à 20 kHz, est la partie du spectre qui **alimente** la reverb. Le reste reste sec.
- Glisse la poignée **LOW** vers la droite jusqu'à ~400 Hz : le grave ne réverbère plus, il reste net et le mix respire.
- Glisse la poignée **HIGH** vers la gauche jusqu'à ~5 kHz : une reverb « médiums seulement », plus feutrée.
- Glisse **à l'intérieur** de la bande pour la déplacer entière. **Maj** = réglage fin, **double-clic** = valeurs par défaut.
- Derrière, la **brume** est la queue de la reverb : elle s'allume quand la reverb sonne, monte plus haut quand Decay est long, s'élargit avec Size, et **s'arrête net** en Freeze.

**Les sections, de gauche à droite**

1. **ESPACE** : **Decay** (durée de la queue, 0,2 à 20 s), **Size** (taille de la salle), **Pre-delay** (silence avant la reverb ; bouton **SYNC** = en divisions de tempo, 1/64 à 1/2), **Diffusion** (0 % = échos distincts, 100 % = brume immédiate), **ER Level** (premières réflexions de la salle).
2. **TONALITÉ** : **Focus Lo / Hi** (les mêmes que les poignées de l'écran), **Damping** (au-dessus de cette fréquence, les aigus s'éteignent plus vite : baisse-le vers 3-4 kHz pour une salle plus douce), **Bass Mult** (durée du grave : 0,5x = propre, 2x = grave qui gronde), **Character** :
   - **Modern** : pleine bande, propre et lisse ;
   - **Vintage** : l'esprit des premières réverbs numériques des années 80 (bande limitée, léger grain, modulation plus marquée). Au changement, la queue repart à zéro en fondu.
3. **MOUVEMENT** : **Depth** et **Rate** font onduler doucement la queue (un léger chorus qui enlève le côté métallique). **Width** : 0 % = mono, 150 % = très large.
4. **DYNAMIQUE** : **Duck** baisse la reverb pendant que le synthé joue, elle s'épanouit dans les silences ; **Release** règle la vitesse à laquelle elle revient. Essaie Duck 60 %, Release 500 ms. **FREEZE** fige la queue : elle tient indéfiniment, les nouvelles notes jouent par-dessus, à sec. Reclique pour relâcher (fondu doux).
5. **SORTIE** : **Mix** (0 % = son sec exact), **Output**, **BYPASS**, **RND** et son **Amount** (30 % = petites variations, 100 % = tirage complet ; Output, Bypass et Freeze ne bougent jamais).

Sur chaque potard : survol = valeur affichée, double-clic = valeur par défaut, Maj + glisser = réglage fin.

Bon à savoir :
- Aucune latence ajoutée, environ 2 % d'un cœur de processeur. Même son à 44,1, 48, 96 ou 192 kHz.
- Decay très long + Mix élevé sur un son tenu : ça s'accumule vite. Un limiteur doux protège la sortie, mais baisse **Output** ou **Mix** si besoin.
- La taille de la fenêtre (coin en bas à droite) et tous les réglages sont enregistrés avec le projet.

---

## Premier essai avec CCB Delay : quoi écouter

![CCB Delay](ccb_delay.png)

CCB Delay est un écho « à bande » usé : chaque répétition est un peu plus sombre (ou plus fine), plus saturée, plus tremblante que la précédente. Presque tout se règle **directement sur l'écran**.

**Préparer**

1. Mets un synthé qui joue des notes courtes avec des silences (arpège, accords piqués), ajoute **CCB Delay** et lance la lecture.
2. Par défaut : temps **1/8 D** (croche pointée) synchronisé au tempo d'Ableton, Feedback 35 %, Age 25 %, Mix 25 %.

**Lire l'écran**

- La barre blanche à gauche, **DRY**, c'est ton son. Chaque barre rose à droite est une **répétition** : sa hauteur est son volume réel, et elles s'estompent vers la droite.
- Les traits fins verticaux sont la **grille de tempo** (temps et mesures d'Ableton).
- Les barres bougent avec la musique : elles pulsent quand les répétitions sonnent.

**Régler à la souris**

1. Attrape la **poignée ronde** (sur la première répétition) :
   - glisse **à gauche / à droite** : le temps change, et il **s'aimante sur la grille** (l'étiquette affiche la division, par ex. « 1/8 D », « 1/4 T ») ;
   - glisse **vers le haut / le bas** : le **feedback** (le nombre de répétitions). La ligne pointillée montre la hauteur de la répétition suivante.
   - maintiens **Maj (Shift)** en glissant pour un réglage fin ; **double-clic** sur la poignée = valeurs par défaut.
2. Clique sur l'étiquette **SYNC 1/8 D** en haut à gauche de l'écran : le temps passe en **millisecondes** (FREE), et inversement.
3. Les 6 potards du bas font la même chose que l'écran (ils restent synchronisés) : **Time**, **Feedback**, **Tone**, **Age**, **Width**, **Mix**.

**Écouter**

1. **Tone** à gauche : les répétitions deviennent de plus en plus sombres (les barres virent à l'orange). À droite : de plus en plus fines, jusqu'au son de téléphone (barres plus minces, plus pâles).
2. **Age** de 0 à 100 % : la bande s'use. Les répétitions pleurent (wow & flutter), saturent, perdent leurs aigus, un léger souffle apparaît. À l'écran, les barres deviennent floues et tremblantes.
3. **Feedback** au-delà de 100 % (« SELF-OSC » s'affiche) : l'écho s'entretient tout seul et part en auto-oscillation, mais le niveau reste toujours contenu. Redescends sous 100 % pour le laisser s'éteindre.
4. Les **trois icônes** au-dessus de l'écran choisissent le mode :
   - **STEREO** : gauche et droite répètent ensemble ;
   - **PING-PONG** : les répétitions rebondissent de gauche à droite (barres au-dessus = gauche, en dessous = droite) ;
   - **M-S** : le centre (Mid, rose) et les côtés (Side, cyan) ont leurs propres échos. Le potard **Width** devient **M/S Focus** : à -100 seuls les échos du centre, à +100 seuls ceux des côtés (très larges, ils disparaissent si on écoute en mono).
5. **Mix** : jusqu'à 50 %, le son sec reste à plein volume et on ajoute de l'écho ; au-delà, le sec baisse.

**Le tiroir « ⋯ »** (en haut à droite) contient les réglages secondaires :

- **Offset** : décale la droite par rapport à la gauche (ou le Side par rapport au Mid) pour élargir et faire swinguer les échos. Une petite poignée en losange apparaît alors sur l'écran.
- **Ducking** : les répétitions se font discrètes pendant que tu joues et remontent dans les silences. Idéal sur un lead.
- **Time change** : **Tape** (par défaut) = quand tu changes le temps, la bande glisse et le pitch varie (« piou »), comme un vrai écho à bande. **Jump** = passage propre au nouveau temps, sans effet de pitch.
- **Ping-pong start** : côté de la première répétition en Ping-Pong.
- **Output**, **Bypass**, et **RND** avec **Amount** : tirage de réglages musicaux (feedback 15–75 %, au-delà seulement avec un Amount élevé ; mix 10–40 % ; en Sync seulement des divisions musicales). Output et Bypass ne bougent jamais.

**Bon à savoir**

- Aucun délai ajouté (latence 0). Le tempo est lu dans Ableton à chaque instant : si le tempo change, l'écho suit (en glissant en mode Tape).
- Si Ableton ne transmet pas de tempo (rare), le plugin utilise 120 BPM ; le pied de page de la fenêtre indique « tempo … (hôte) » ou « (défaut) ».
- Les répétitions continuent après l'arrêt de ton son : c'est normal, Ableton laisse la « queue » de l'écho se terminer.
- La taille de la fenêtre (coin en bas à droite), l'état du tiroir et tous les réglages sont enregistrés avec le projet.

## Premier essai avec CCB Rack : quoi écouter

CCB Rack regroupe les huit modules dans une seule console. Dès que tu l'insères, tout est allumé avec environ 20 % de coloration : il y a déjà une ambiance.

**La console**

1. Chaque tranche verticale est un module : interrupteur **ON / OFF**, **cadenas**, 3 ou 4 potards, un seul réglage de dosage et un niveau en bas. Ce réglage est le même dans la vue détaillée :
   - **Filter** et **Tape** : **Amount** (intensité des réglages, sans mélange sec / traité, qui phaserait) ;
   - **Distortion**, **Comp**, **Crush**, **Delay**, **Reverb** : **Mix** ;
   - **Noise** : **Mix** = quantité de bruit ajoutée, le son d'origine ne baisse pas.
2. Filter, Comp, Crush, Delay et Reverb ont un écran qu'on règle à la souris : les points HP / LP du Filter, les deux points du Comp (le coude : gauche / droite = Threshold ; le bout de la courbe : haut / bas = Ratio ; le point blanc glisse sur la courbe au niveau du signal), le pad Bits / Rate du Crush, le premier écho du Delay (temps / feedback), la fin de la queue de la Reverb (Decay / Size).
3. **Clic sur le nom d'une tranche** : vue détaillée, avec le panneau complet du module (écran, tiroir « ... », RND du module). La barre du haut permet de passer d'un module à l'autre ; « ◀ OVERVIEW » revient à la console.
4. **Glisser le nom d'une tranche** (les petits points à gauche du nom) : déplace le module dans la chaîne. Le son passe de gauche à droite.

**Les utilitaires**

- **EQ 1**, **EQ 2** et **MULTIBAND** sont les pastilles fines entre les tranches. Clic = déplier, glisser = déplacer dans la chaîne. Toucher un réglage les allume.
- EQ : coupe-bas, deux cloches, coupe-haut, sur une courbe qu'on attrape. Pentes 12 ou 24 dB/oct.
- Multiband : **Amount** dose la compression, **Style** va d'une compression multibande classique (à gauche) à un écrasement façon OTT (à droite). Il est en fin de chaîne et coupé au départ.

**Le pad XY**

À droite de la console : la couche finale. Coin bas gauche = Clean (aucun effet). Plus le point s'éloigne de ce coin, plus l'effet est fort : Warm (chaud, saturé, adouci), Vintage (bande qui ondule, vinyle, petite reverb), Thin (fin, serré). La flèche « ▴ XY » l'ouvre en grand.

**Global**

- **Input**, **Output**, **Mix** (sec aligné sur la latence) et **BYPASS** pour tout le rack.
- **RND** : nouveaux réglages et nouvel ordre pour tous les modules sans cadenas. Ne touche jamais aux EQ, au Multiband, au pad XY ni aux ON / OFF. **Amount** : faible = petites variations.
- **Presets** : ◀ ▶ ou clic sur le nom pour la liste (Pad, Keys, Drums, Percussion, Basse, 10 chacun). **SAVE** enregistre tes réglages, l'ordre et les cadenas (dans `Documents`/`AppData` > `CCB/Rack Presets`).

**Les LFO (colonne de droite)**

- Trois LFO, chacun est un CCB Shaper complet. Clic sur sa forme = l'éditeur complet, à la couleur du LFO (grille, styles du générateur, Chaos, Densité, verrous, 8 slots, Smooth, Swing).
- Au départ : LFO 1 = un Pluck, LFO 2 = un Euclide, LFO 3 = un sinus.
- Le petit **dé** tire une nouvelle forme sans ouvrir l'éditeur (surtout des pas : Gate, Pluck, Euclide ; plus rarement Broken, Glitch, Pompe). Ctrl+Z dans l'éditeur pour revenir en arrière.
- Glisse la petite **main** d'un LFO sur n'importe quel potard du rack. Pendant le survol, l'affectation joue déjà : tu l'entends et le potard montre la plage. La **molette** règle la plage et la direction. Lâche normalement pour un mouvement d'un seul côté, avec **Maj** pour un mouvement des deux côtés du réglage.
- Un petit anneau par affectation, **au-dessus du potard modulé** et sous le LFO : glisse-le haut / bas ou tourne la molette dessus pour changer la plage, **double-clic** dessus pour supprimer l'affectation.
- Le LFO suit la position de lecture d'Ableton : il tombe toujours juste, même en boucle.
