# Droz Snare

Responsable : yoy

## But

Fabrique des snares : attaque, corps et queue assembles bout a bout ou superposes, plus un sinus (SYNTH) a courbe de
pitch. Instrument MIDI, sortie stereo, Windows VST3, pour Ableton Live. Brique du futur module snare du Drum Sequencer.

## Etat

- v0.1.0 (15/12/2026) : premiere version complete, en chantier. Moteur 7 layers (S1 a S6 + SYNTH), Parts avec fondus
  croises a courbe automatique, defilement Ctrl + Maj, enveloppes dessinables (volume, pitch, filtre), alignement de
  phase, hasard avec verrous, velocite expressive, micro-variations semees, chaine master (transient, EQ, saturation,
  compresseur, reverb, clipper, sortie + limiteur), export WAV par glisser, Bibliotheque, presets avec leurs samples,
  annuler / retablir, A / B. Tests communs, tests du moteur et du plugin verts ; pluginval niveau 5 et 10 sous Linux.
- Retours V1 de yoy (15/12/2026), faits : onglet FX (chaine d'effets de Patafill, 9 modules deplacables, ecrans a
  la charte, remplace la page Master : avant, le master semblait "sans effet" car tout etait neutre et peu lisible) ;
  fondus des samples dans l'onglet Son (ne se croisent plus, coin du bas = bord du son, courbe a la pente) ;
  bandeau de navigation en haut (glisser = defiler / zoomer) ; selection au rectangle et deplacement groupe ;
  courbes Bezier plus douces, survol anime, clic droit = segment droit ; axe Lin / Log ; pitch des samples +/- 24 ;
  SYNTH mono sans pan ; potards Decalage / Fondus retires de la page Layer ; icones forme d'onde ; Parts en un clic.
- Retours V2 de yoy (27/12/2026), faits : SYNTH coupe au depart et vraiment au centre (le moteur ne remplissait
  que le canal gauche) ; "Ecoute auto" ; hors Parts un sample est colle a gauche ; bord droit qui emmene le fondu de
  sortie ; sens de la courbe du fondu de sortie corrige ; bord des sons longs toujours atteignable (apercu jusqu'a
  4 s) ; crayon (touche B) ; epaisseur du fondu Parts en tirant la frontiere en haut / en bas ; bouton Parts
  encadre ; sons de test retires, claps ajoutes a l'usine ; bruits raccourcis a 300 ms avec fondu de 250 ms ;
  explorateur de presets par categories (12 presets d'usine) ; tuiles : rond = On / Off, menu des sons sur le nom,
  fleches, petit pan ; formes d'onde : une par layer en haut + la somme a part, contours lisibles, layer choisi
  rempli, survol d'une tuile, traces aussi dans Volume / Pitch / Filtre, layer coupe cache ; Annuler apres le hasard
  corrige (un tirage qui ne changeait que des reglages, comme SYNTH, n'avait pas son propre pas d'annulation).
- Relecture V2 par un second agent (27/12/2026) : corrige le menu des sons (fenetre fermee pendant le menu),
  la liste des presets relue sur le disque a chaque dessin (gardee 3 s), Echap pour l'explorateur, le verrou de
  phase de SYNTH apres le crayon, le simple clic au crayon. Laisse : l'apercu (4 s au plus) ne compte pas la queue
  de reverb du FX (affichage seulement) ; un vieil etat qui citait un son de test le signale comme perdu.
- v0.2.0 (29/12/2026), retours de yoy faits : Haas par layer (SYNTH compris, -30..+30 ms) et Width (samples,
  0..200 %, sans effet sur un mono) ; Pitch master (+/- 24, ajoute au pitch de chaque layer) ; onglet Master env
  (volume du coup entier, avant les FX, jamais tire au hasard) ; EQ de la reverb (sur la queue seule) ; export glisse
  dans un nouveau fichier a chaque fois (Documents/Droz/Snare/Exports) : le 2e glisser echouait car Ableton gardait
  ouvert le fichier fixe du dossier temporaire ; ecoute d'un layer seul au clic sur sa forme d'onde (sans FX) ; bulles
  dB et pan ; clic droit Vider / Reglages par defaut ; badge + du Ctrl ; curseur crayon ; points ecrases en forcant ;
  bord droit qui raccourcit les fondus ; menus : la tuile / la vue testee dans le rappel (fenetre fermee pendant le menu).
- Relecture 0.2.0 par un second agent (29/12/2026) : corrige le Pitch master oublie dans les durees (ecoute d'un layer
  coupee net, poignees de fin mal placees), SYNTH ecoute seul plafonne a 1 s, fondus croises Auto absents de l'ecoute
  seule, course entre interface et fil audio en fin d'ecoute, ecoute ecretee (baissee en bloc a la place), verrou de
  phase de SYNTH non rendu quand les points ecrases reviennent. Laisse : l'ecoute d'un layer n'est pas reechantillonnee
  si l'hote change de frequence pendant qu'elle joue (rare, la suivante est juste).
- Pas encore ecoute dans Ableton par yoy : c'est la prochaine etape (voir "A ecouter d'abord" dans MODE-EMPLOI.md).

## Fichiers

- `src/moteur/` : le moteur en C++ pur, sans JUCE (Types, Moteur, Analyse). Teste seul par `tests/moteur_tests.cpp`.
- `src/master/` : la chaine FX reprise de Patafill. `Dynamique.h` (transient, compresseur, saturation, clipper, tilt,
  Haas, limiteur), `ChaineMaster.*` (ordre des modules, EQ, OTT et reverb du CCB Rack).
- `src/plugin/Parametres.*` : parametres de l'hote (identifiants stables) et lecture sans verrou.
- `src/modele/` : ce que l'interface manipule. `ModeleSnare` (etat, annuler, presets, hasard, alignement, export),
  `Banque` (decodage, FLAC de l'etat), `Bibliotheque` (Usine embarquee, dossiers), `Apercu` (fil de calcul de
  l'ecran, meme moteur que le son).
- `src/vue/` : l'interface, tout en `droz::ui`. `VueSnare` (l'ecran), `VisuelSnare` (visuel central et editeur
  d'enveloppes), `Pages` (Layer, Jeu, Bibliotheque, Details de SYNTH), `PageFx` + `Ecrans` (onglet FX), `Tuiles` (7 tuiles, export).
- `sons-usine/` : la banque d'usine de yoy (snares, claps, bruits), embarquee dans le plugin. `src/vue/Presets.*` :
  l'explorateur de presets. Les presets d'usine sont dans le code (`presetsUsine[]` de `ModeleSnare.cpp`).
- `tests/plugin_tests.cpp` : tests du plugin entier ; ecrit aussi les rendus WAV et les captures (voir FICHE).

## Integrer le module snare dans un autre plugin (ex. Drum Sequencer)

Rien n'est global : on peut avoir autant de snares que de pistes.

1. Le son seul (fil audio) : `snare::Moteur` (`src/moteur/Moteur.h`), C++ pur.
   `prepare (sr)`, puis a chaque bloc `setParams (Params)` ; a chaque nouveau modele `setModele (Modele)` (copie de
   taille fixe, aucune allocation) ; `declencher (OptionsCoup { note, velocite, graine, variations })` a la position
   voulue dans le bloc (couper le rendu en morceaux), `rendre (L, R, n)` qui AJOUTE dans L et R. `caler()` pose les
   lissages sans glissement (apres `prepare`). Graine : position de l'hote + decalage, pour un rendu repetable.
2. Le master : `snare::ChaineMaster` (`prepare (sr, blocMax)`, `caler (reglages)`, `traiter (L, R, n, reglages)`).
   Latence nulle. Pour un sequenceur, une chaine par piste snare.
3. Les reglages : soit les parametres de l'hote (`snare::creerLayout()` + `ParamsHote`, prefixes `l1_` ... `mst_`),
   soit remplir `snare::Params` et `snare::ReglagesMaster` soi-meme.
4. L'interface : `snare::ModeleSnare (apvts, hote)` + `snare::vue::VueSnare (modele)`. `hote` implemente
   `snare::Hote` (publier un modele vers le fil audio, frequence, ecouter, auditionner, auditionnerSansFx, tete de lecture). Le plugin
   Snare le fait dans `PluginProcessor` : publication sous `juce::SpinLock`, le fil audio prend avec `ScopedTryLock`
   et garde l'ancien modele si le verrou est pris. Les samples sont des `shared_ptr` gardes par le modele ; le
   moteur ne lit que des pointeurs bruts, liberes seulement quand plus aucun coup ne les joue (`generationVue`).
5. L'etat : `ModeleSnare::versArbre (true)` / `depuisArbre` (samples en FLAC 24 bits dans l'arbre, se rouvre sans
   les fichiers d'origine). Rendu hors temps reel (export, ecran) : `snare::rendreSnare` (`src/modele/Apercu.h`).
6. CMake : reprendre les lignes de `plugin.cmake` (sources CCB, `SnareSons`, MP3) et compiler `src/moteur`,
   `src/master`, `src/modele`, `src/plugin`, `src/vue`.

## Decisions et lecons

- EQ de la reverb sans toucher au code CCB : la reverb tourne a 100 % mouille dans un tampon a part, l'EQ passe sur ce
  tampon, puis le melange sec / mouille est refait ici avec la meme loi (sec = min (1, 2 (1 - mix)), mouille =
  min (1, 2 mix)) et le meme lissage. Reverb a 0 % : au bit pres comme avant. EQ eteint : -45 dB d'ecart (l'EQ CCB
  colore a peine meme a plat, comme le module EQ).
- Haas : lignes a retard fractionnaire (interpolation lineaire) de 30 ms par layer, apres Width et avant le pan ; le
  retard se calcule en double (en float, 10 ms tombaient a 9,99997 ms). Le moteur prolonge le coup de la longueur de
  la ligne pour que la queue retardee sorte.
- Master env : multiplie le gain de chaque voix (comme le fondu de coupure), donc avant les FX ; le hasard ne la touche
  pas. Etat : propriete "envMaster" (absente dans un etat 0.1.0 : a plat).
- Ecoute d'un layer : rendue hors temps reel par `Moteur::rendreCoup` (seulLayer, forcerActif) puis jouee apres la
  chaine FX, bornee a +/- 1. La tete de lecture du visuel suit cette ecoute.
- Points ecrases : l'enveloppe est recalculee depuis celle du debut du geste a chaque mouvement (rien n'est perdu tant
  que le bouton est tenu) ; les indices de la selection sont remis a jour au fil du geste.

- Export = ecoute = ecran : meme moteur, meme chaine, rendu d'un "premier coup" (velocite 1, sans micro-variation).
  Trois choses cassaient l'egalite, toutes corrigees et testees :
  - le compresseur CCB glissait depuis ses reglages d'usine au demarrage : `caler()` pose les reglages et vide les
    memoires des modules ;
  - la reverb CCB module ses lignes avec une horloge : modulation coupee (SUPPOSE dans la fiche) ;
  - le limiteur de securite restait bloque a 1 - 1e-4 apres un coup (arrondi en float) : le retour au repos se
    termine a 2e-4 pres. Le premier coup et les suivants sont maintenant identiques au bit pres.
- Defilement : un contenu qui commence au milieu du sample recoit un micro-fondu de 0,75 ms (sinon clic). Le test du
  defilement compare donc a partir du 40e echantillon.
- Fondus croises "Auto" : correlation des deux sons sur la zone du fondu, loi g = t / racine(t^2 + (1-t)^2 +
  2 rho t (1-t)). Verifie : meme sample dans les trois roles = sample d'origine a 6e-8 pres.
- Mesure de frequence du test SYNTH : moyenne par periode placee au milieu de la periode (sinon biais de 6 a 13 %).
- Les potards recrees au changement de layer doivent recevoir `sendLookAndFeelChange()` : sinon leur boite de valeur
  garde le cadre blanc du style JUCE.
- Ecoute auto : la vue ecoute tous les clics de ses enfants ; si le modele a change pendant le geste, elle rejoue le
  coup 200 ms apres le relachement (une seule fois par geste).
- Onglet FX : OTT et clipper eteints par defaut (allumes, meme neutres, ils changent un peu le son : phase de l'OTT,
  crete rognee par le clipper). Toucher un reglage d'un module l'allume. Le limiteur reste en securite meme eteint.
- Limiteur repris de Patafill : son retour au repos se bloquait aussi en float ; meme correction qu'avant (arrondi a
  2e-4 pres et compteur de repos).
- Courbes : Bezier rationnelle (controle a = 0,5 (1 - 0,95 c), poids 1 + 4 c^2), monotone, pente max 38 a c = 1.
  Le meme dessin sert aux enveloppes et aux fondus des samples.
- Le pan de SYNTH (`syn_pan`) a ete retire avant toute sortie : aucun etat publie ne le contient.
- Charge : 9 a 14 % d'un coeur dans le pire cas teste (tout allume, Queues, doubles croches a 180 BPM).

## A faire ensuite

- Ecoute de yoy dans Ableton (Windows) ; regler les exemples a l'oreille.
- Banque d'usine : yoy depose ses samples dans `Documents/Droz/Snare/Usine/` (rien a recompiler). Aucun sample de
  yoy n'est dans le depot (public) sans son accord.
- Bruits : pas de generateur interne. yoy prefere ses propres bruit rose et bruit blanc (2 s, stereo, 44,1 kHz).
- Banque d'usine (15/12/2026) : les 19 snares et les 2 bruits de yoy, faits par lui, sont verses au depot public
  avec son accord ("Integre tous les samples au depot public") : `sons-usine/`, noms nettoyes (sans date),
  embarques (4,3 Mo) dans le dossier "Usine Droz" de la Bibliotheque (Snares, Bruits). Cle d'etat "usine:<fichier>".
- Potard Filtre : pas de PR `commun:` (abandonne par yoy). A la place, le Filtre de la page Layer est un peu plus
  gros que les autres (`Potard::gros`, page plus haute de 14 px), sans dessin hors de `droz::ui`.
- Si la reverb manque de vie : proposer une modulation calee sur le coup (meme phase a chaque coup).
