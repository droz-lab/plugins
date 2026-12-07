# CCB

Suite d'effets de coloration vintage / lo-fi pour rendre des synthes trop propres plus organiques.

| Plugin | Etat |
|---|---|
| CCB Tape | termine, version 0.1.0 (saturation et instabilites de bande) |
| CCB Distortion | termine (5 modes de saturation, courbe de transfert) |
| CCB Comp | termine (compresseur vintage Opto / VCA / FET) |
| CCB Noise | termine (couche de bruit organique qui suit le synthe) |
| CCB Filter | termine (HP + LP colores, pente continue 6-72 dB/oct, resonance ladder) |
| CCB Delay | termine (echo a bande graphique : Stereo / Ping-Pong / Mid-Side) |
| CCB Crush | termine (bitcrusher graphique : pad Bits / Rate, oscilloscope) |
| CCB Reverb | termine (hall onirique : FDN 16 lignes, Focus spectral, Freeze, Modern / Vintage) |
| CCB Rack | a venir (assemble toutes les briques) |

## Telecharger (tous les plugins, un seul zip, liens fixes)

- Windows : https://github.com/YoY-coder/CCB/releases/download/derniere-version/CCB-Windows.zip
- Mac : https://github.com/YoY-coder/CCB/releases/download/derniere-version/CCB-macOS.zip

Le zip contient toujours le meme dossier `CCB/` avec `VST3/` (les huit plugins) et, sur Mac, `AU/`.
Il est remplace automatiquement a chaque envoi sur `main` qui compile et passe les tests.

**Installer et utiliser dans Ableton : [docs/INSTALLATION.md](docs/INSTALLATION.md)**

> Regle du depot : tous les plugins vivent sur la branche `main`. Une nouvelle brique se developpe
> sur une branche, puis est fusionnee dans `main` ; on ne garde pas de branches paralleles qui
> contiennent chacune une partie de la suite (c'est ce qui donnait des zips incomplets).
> Ajouter une brique = l'ajouter dans `CMakeLists.txt` et dans la liste `CCB_PLUGINS` de
> `.github/workflows/build.yml`.

## CCB Granular (projet a part)

Instrument granulaire a trois lanes de samples (grains neon, warp a marqueurs, enveloppe a points, CCB Filter).
Il fait partie de l'ecosysteme CCB mais **pas de la suite du Rack** : il a son propre zip et sa propre compilation
(`.github/workflows/granular.yml`). Cahier des charges et etat : [docs/CCB_GRANULAR.md](docs/CCB_GRANULAR.md).

- Windows : https://github.com/YoY-coder/CCB/releases/download/granular-derniere-version/CCB-Granular-Windows.zip
- Mac : https://github.com/YoY-coder/CCB/releases/download/granular-derniere-version/CCB-Granular-macOS.zip

Code : `plugins/CCBGranular/` (plugin et interface), `shared/dsp/granular/` (moteur), `tests/Granular*` (tests, captures).
Pour compiler la suite sans lui : `-DCCB_BUILD_GRANULAR=OFF`.

## Organisation

```
CMakeLists.txt         racine, un target par plugin
shared/dsp/            traitements reutilisables, sans interface
                       (DspCommon, TapeProcessor, DistortionProcessor, CompProcessor,
                        NoiseProcessor, FilterProcessor, DelayProcessor, CrushProcessor,
                        ReverbProcessor + reverb/HallEngine)
shared/ui/             direction artistique commune (CCBLookAndFeel, CCBComponents) et ecrans
                       propres a chaque brique (CCBVuMeter, CCBNoiseScope, CCBCrushPad...), gabarit commun
                       CCBModuleLayout, sections de reglages CCBSections, panneaux dans ui/panels/
shared/util/           outils communs (Randomizer)
plugins/CCB<Nom>/      PluginProcessor + PluginEditor (Tape, Distortion, Filter, Comp, Noise, Delay, Crush, Reverb)
tests/                 tests DSP (un fichier <Brique>Tests.cpp par brique), captures d'interface
```

JUCE 8 (8.0.15) est telecharge automatiquement par CMake. Formats : VST3 (Windows et macOS) et Audio Unit (macOS),
binaire universel Intel + Apple Silicon sur Mac. Stereo uniquement.

### Compiler et installer (resume ; pas a pas dans [docs/INSTALLATION.md](docs/INSTALLATION.md))

| Systeme | Commandes | Plugins produits |
|---|---|---|
| Windows (Visual Studio 2022) | `cmake -S . -B build -G "Visual Studio 17 2022" -A x64` puis `cmake --build build --config Release` | `build\plugins\CCB<Nom>\CCB<Nom>_artefacts\Release\VST3\CCB <Nom>.vst3` |
| macOS (Xcode) | `cmake -S . -B build -G Xcode` puis `cmake --build build --config Release` | `build/plugins/CCB<Nom>/CCB<Nom>_artefacts/Release/VST3/CCB <Nom>.vst3` et `.../Release/AU/CCB <Nom>.component` |

- Windows : copier les `.vst3` dans `C:\Program Files\Common Files\VST3`.
- macOS : copier les `.vst3` dans `~/Library/Audio/Plug-Ins/VST3` et les `.component` dans `~/Library/Audio/Plug-Ins/Components`.
- Ableton Live : Preferences > Plug-ins > activer « dossiers systeme VST3 » (et « Audio Units » sur Mac) > **Rescanner**.
  Les plugins apparaissent dans le navigateur, categorie Plug-ins, dossier **CCB**.

## Contrat d'une brique CCB (pour le futur CCB Rack)

Chaque effet est une classe de `shared/dsp/`, sans aucune dependance a l'interface :

| Fonction | Role |
|---|---|
| `static addParameters (layout)` | declare ses parametres, IDs prefixes (`tape_`, `dist_`, `comp_`, `noise_`, `filt_`, `dly_`, `crush_`, `rev_`...), stables a vie |
| `static addRandomRanges (Randomizer&)` | plages musicales pour RND (jamais output / bypass) ; plages elargies a Amount eleve, echelle log possible |
| `attach (apvts)` | se branche sur les parametres de l'hote |
| `prepare (sampleRate, blockSize)`, `reset()` | allocations et remise a zero, hors fil audio |
| `process (AudioBuffer&)` | traitement temps reel : aucune allocation, aucun verrou |
| `getLatencySamples()` | latence actuelle, lisible depuis n'importe quel fil |

Les briques qui dependent du tempo (Delay, Reverb) ont aussi `setTempo (bpm)` : dans un plugin seul, le
processeur le lit dans l'AudioPlayHead a chaque bloc ; dans le Rack, le processeur parent le lira une fois et le transmettra.

Le Rack pourra donc empiler les briques dans n'importe quel ordre, en additionnant leurs latences.

## CCB Filter : comment il est construit

Chaque filtre (HP puis LP, en serie) = une **boucle ladder 4 poles** qui porte la resonance,
suivie de **6 sections du 2e ordre** (forme TPT / ZDF, Zavalishin) qui donnent la pente.

- **Pente continue 6-72 dB/oct** : aux pentes multiples de 6, les poles sont places en Butterworth
  exact (-3 dB a la coupure, pente nette des la premiere octave). Entre deux, le pole supplementaire
  arrive continument "depuis l'infini" et les autres glissent vers leur place suivante. Un seul chemin
  de signal : pas de fondu entre deux sorties, donc aucun probleme de phase ni de creux. Mesure :
  27 dB/oct demande -> 27.1 mesure ; 72 -> 72.3.
- **Resonance** : la boucle ladder (k de 0 a ~3.7, oscillation a 4) est lue sous la forme
  `sortie = entree de boucle + k x premier etage`, soit `(1 + kG) / (1 + kG^4)` : un pic a la coupure
  qui vaut 1 (0 dB) en dessous et au-dessus. Elle s'ajoute a n'importe quelle pente, y compris 6 et
  12 dB/oct, sans creuser le grave et sans changer la pente lointaine. L'accord des etages suit k
  pour que le pic tombe pile sur la frequence reglee. Res Comp 0 % reproduit la perte de grave d'un
  ladder brut.
- **Caractere** : saturation dans la boucle de reaction et dans chaque etage, ronde et symetrique
  (Ladder), plus dure et asymetrique (Diode), absente (Clean, strictement lineaire). Le passage d'un
  mode a l'autre fait fondre les courbes de saturation en 20 ms, sans dedoubler le traitement.
- **Prewarping** exact de toutes les coupures, calcul en double precision, suréchantillonnage
  1x/2x/4x avec alignement fractionnaire exact du signal traite sur le dry (mix sans effet de peigne).
- La courbe affichee est calculee avec les memes formules que le son (ecart mesure < 0.01 dB).

## CCB Reverb : comment elle est construite

- **Reseau a retards retroactifs (FDN) de 16 lignes**, matrice de **Hadamard 16 x 16** normalisee (orthogonale,
  transformee rapide : 64 additions). Longueurs de 33 a 105 ms a Size 100 % (x0.22 a Size 0 %), arrondies a des
  **nombres premiers distincts** (donc premiers entre eux). Un changement de Size fait glisser les longueurs
  (vitesse bornee a 3 %) : ni clic ni zipper.
- **Decay** : gain de chaque ligne `g = 10^(-3 L / (RT60 fs))` calcule depuis sa longueur. Mesure sur la reponse
  impulsionnelle (bande medium) : 1.008 s pour 1 s, 3.97 s pour 4 s.
- **Decay selon la frequence** : dans chaque ligne, deux plateaux du 1er ordre (grave sous 220 Hz : Bass Mult ;
  aigu au-dessus de Damping). Le module d'un filtre du 1er ordre est monotone : le gain de boucle reste
  `<= max (g_grave, g_medium, g_aigu) < 1` a tous les reglages, le reseau est toujours stable.
- **Diffusion** : 4 all-pass de Schroeder en serie par canal avant le reseau. **Reflexions precoces** : 12 prises
  par canal (7 a 92 ms, mises a l'echelle par Size). **Pre-delai** 0-500 ms ou synchronise (1/64 a 1/2, T et D),
  change par fondu de 50 ms entre deux tetes de lecture (pas de glissement qui ferait chanter la queue).
- **Modulation** : chaque ligne a son LFO lent (vitesses toutes differentes) plus une derive aleatoire, lecture a
  retard fractionnaire par interpolation d'Hermite.
- **Freeze** : gains de boucle -> 1, plateaux neutres, entree coupee, en fondu de 350 ms (sur les gains de bande,
  pour rester stable pendant le fondu). Mesure : niveau stable a 3 dB pres sur 20 s, en Modern comme en Vintage.
- **Vintage** : le meme moteur tourne a **24 kHz** : anti-repliement Butterworth d'ordre 8 a 9.5 kHz, conversion
  par interpolation d'Hermite, retour a la frequence de l'hote et filtre anti-image identique. Grain d'un
  convertisseur "gain-ranging" (mantisse 10 bits) a l'entree, memoire de ~16 bits avec dither dans la boucle,
  modulation 2.4 fois plus profonde et plus aleatoire, aigus plus courts. Passage Modern <-> Vintage : fondu de 300 ms,
  le moteur qui arrive repart d'une memoire propre.
- Autour : **Focus** (passe-haut + passe-bas 12 dB/oct, sur l'entree du wet seulement), anti-DC, **Width** (M/S),
  **ducking** (enveloppe du sec, retour regle par Duck Release), limiteur doux de securite sur le wet, Mix, Output.
  Aucune latence : le sec n'est jamais retarde. Mix 0 % = sortie identique bit a bit a l'entree.
- **CPU** (mesure, un coeur, blocs de 256) : environ 1.7 % a 48 kHz en Modern, 1.6 % en Vintage
  (`CCBTests --bench-reverb` pour 44.1 a 192 kHz).

## Verifications automatiques

A chaque envoi sur GitHub (Actions > Compilation) : compilation Windows, macOS (universel) et Linux,
tests DSP de toutes les briques (`tests/*Tests.cpp`), auval (AU) sur macOS, pluginval niveau 10 sur Windows et macOS, captures de l'interface
et rendus WAV d'ecoute telechargeables.
En local : `ctest --test-dir build -C Release --output-on-failure`.

## Licences des elements tiers

- JUCE 8.0.15 (AGPLv3 / licence commerciale JUCE), telecharge a la compilation.
- Polices Chakra Petch et Share Tech Mono : SIL Open Font License 1.1 (`shared/ui/fonts/*-OFL.txt`).
