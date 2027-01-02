# Droz Riff

Responsable : zomban

## But

Double synthé de riffs : deux séquences pensées ensemble, chacune avec son motif et son son, un noyau qui reste, des ornements qui bougent, des courbes, une évolution écrite pas à pas et une page Live. Suit Cosmogony.

## Etat

- v0.4.0 (02/01/2027) : retours de Zomban sur la 0.3. Séq. 1 réécrite seule, Octave dans Motifs, source en liste avec son dé, Dry/Wet, Bypass, Delta, réglages sur les dessins, sorties séparées, « Générer » qui va aussi sur les effets, Suppr sur une courbe, potards du CCB Rack, charge affichée. Pas essayée dans Bitwig, pas écoutée.
- v0.3.0 (02/01/2027) : retours de Zomban sur la 0.2. Clics perdus dans Courbes et Évolution et bouton Séq. 2 corrigés ; courbes relatives, courbe sur courbe ; éditeur de grille d'Orbiter ; « Joue avec » ; enveloppe, Env Amount, interrupteurs, « Réglages seuls » ; alto et cello boisés ; effets à glisser, plus de réglages. Pas essayée dans Bitwig, pas écoutée.
- v0.2.0 (02/01/2027) : synthèse refaite (5 sources, un filtre par note, deux EQ), effets, courbes, évolution, page Live en sept onglets, bibliothèque, 27 presets, 27 sons, 11 chaînes d'effets. Pas encore essayée dans Bitwig ni jugée à l'oreille : seuls les niveaux, les spectres et les règles sont mesurés.
- v0.1.0 (31/12/2026) : première version jouable. Neuf façons d'écrire un motif, 14 sons, corps, écrasement, réverb, 16 mémoires, drop, Cosmogony. Pas encore essayée dans Bitwig ni jugée à l'oreille : seuls les niveaux et les règles sont mesurés.

## Decisions et lecons

- Le riff est écrit en la mineur et transposé à la lecture : changer de tonalité ou de mode ne réécrit rien.
- `src/moteur` ne dépend pas de l'interface. `Algos` n'alloue rien : l'évolution tourne sur le fil audio.
- `tests/reference.txt` vient du banc d'essai JavaScript que Zomban a validé (31/12/2026). Changer un algorithme voulu = refaire ce fichier et le dire ici.
- L'interface prend le verrou de `Partage`, l'audio l'essaie seulement : s'il est pris, l'étape, l'arrivée du drop ou la mémoire tombe au pas suivant, ou à la mesure pour la mémoire.
- Une mémoire rappelée force ses réglages dans l'audio tout de suite ; l'interface les écrit ensuite dans les paramètres.
- La saturation, les EQ, la compression, le Delay, la Reverb et la bande sont ceux du CCB Rack, compilés depuis son dossier et jamais modifiés ici (règle de yoy). `Chaine` et `Effets` les entourent : graves et attaque à côté de la saturation, volume rendu, envois par son, ducking.
- Mots usuels des synthés et des effets (Convolution, Stereo, Send, Decay) : Zomban ne veut pas de traductions qu'on comprend mal.
- Less is more (Zomban) : un preset n'a de courbe ou d'évolution que si elle le sert, un effet éteint ne montre et ne coûte rien.
- Volumes : `niveaux` mesure, `level` (sons) et `gain` (presets) dans `Usine.cpp` corrigent. Cible -22 LUFS par son et -20 par preset, sans crête au-dessus de -2 dB : les sons très percussifs restent un peu dessous. À refaire après tout changement de synthèse.
- Charge : plus du tiers vient du suréchantillonnage x4 de la saturation. Piste si c'est trop sur le PC de Zomban : ne traiter qu'un côté quand le son est mono.
- Présence dans Boson : `Source::riff`. Le lien « Joue avec » passe par l'événement `lien` de la pièce commune ; `Voisins` garde la mesure précédente de chaque partie. Un lien venu d'un partenaire inconnu est toujours accepté : les numéros d'instance changent quand on rouvre un projet, on ne compare l'ordre des messages que pour le même partenaire.
- Sur Analog et Wavetable en mono, un Decay court raccourcit aussi les notes tenues, pour garder le rebond des presets de la 0.2.

- Relecture de la 0.3 par un second agent le 02/01/2027 : 17 points. Corrigés, sauf deux limites écrites dans FICHE.md (Mouvement des projets 0.2, automation du mode Stereo).
- Chaque lien miroir a sa propre suite de numéros : ne comparer deux numéros que pour le même partenaire et la même partie.
- Relecture de la 0.2 par un second agent le 02/01/2027 : 11 points, tous corrigés, avec un test pour les projets de la 0.1, les échos longs et Annuler.
- Relecture par un second agent le 31/12/2026 : 15 points, tous corrigés sauf l'évolution qui ne revient pas au départ à la relance (choix écrit dans FICHE.md). Chaque cas de lecture a son test (`relecture`).

- Relecture de la 0.4 par un second agent le 02/01/2027 : 9 points, corrigés (gestes d'automation tenus sur les dessins, fondu des sorties séparées, « Générer » sur un réglage muet).

### Pièges

- Les points des dessins (`Dessins.cpp`) ont une seule table : ajouter un point, c'est une ligne, et `retours4` le glisse tout seul.
- Une page posée par-dessus une autre prend tous les clics, même vide : `hitTest` doit les laisser passer. C'était la panne des onglets Courbes et Évolution de la 0.2, et les tests qui appelaient les boutons directement ne la voyaient pas : cliquer par `getComponentAt`.
- Vider un effet remet aussi ses index à zéro : un second `prepareToPlay` à une fréquence plus basse raccourcit les tampons, et la réverb lisait alors hors du sien. Les tests du plugin passaient, `DrozRiff_outil test` tombait. L'outil remplace malloc : pour chercher avec `-fsanitize=address`, compiler aussi `tools/outil/outil.cpp` avec.
- Tests : jamais un `PluginProcessor` ou un grand etat sur la pile. Elle fait 8 Mo sous Linux et 1 Mo sous Windows, où MSVC additionne les blocs d'une fonction : tout passait ici et plantait là-bas.
- `retenir()` ne garde pas deux fois le même état : ne jamais dépiler `passe` à l'aveugle après un geste composé.
- Comparer deux états par leurs valeurs, pas par leur texte : l'aller-retour par 0 à 1 de l'hôte arrondit les grandes valeurs (20000 Hz), et un test échouait une fois sur quatre.
- Un `Bloc` de la fenêtre se place après l'ajout de ses pièces : `setBounds` avant, et rien ne s'affiche.
- Lancer les parties `drop` et `cosmogony` des tests l'une après l'autre : la seconde joue un faux Cosmogony, que toute autre partie lancée en même temps suivrait.
