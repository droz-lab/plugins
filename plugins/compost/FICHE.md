# Fiche : Compost

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

Cette fiche decrit Compost en chantier vers la 0.1 (`paliers/PALIER-2.md`, qui fait foi pour la cible, avec
`DECISIONS.md`). Etat a l'etape 2 du palier 2 : le chef compose avec le moteur, mais ce qui sort en MIDI est encore
le motif fixe de l'essai 0.0.x (i, iv, V, i). La lecture de la table du chef vient a l'etape 3.

## Intention

Un generateur MIDI harmonique multipistes pour Live : un chef compose la progression avec le moteur de Compost
(tonique, gamme, style, Surprise, graine), des pupitres, un par piste, en jouent chacun une partie (Accords ou Basse),
cales sur le tempo de l'hote. Pour composer et jouer en live a partir de progressions qui tiennent la route.

## References d'ecoute

- Scaler 3 (synchro entre instances, une instance par instrument dans Live) : on prend la forme, pas le mini-DAW.
- Captain Plugins (etat partage entre plugins) : on prend l'idee du partage, pas les cinq plugins separes.
- Les dix progressions ecoutees dans Live au palier 1 (`recettes/ecoute/`) : ce que le moteur sait faire.

## Signal

- Pas d'entree audio. Entree MIDI ignoree.
- Chef : a chaque changement de reglage, une recette (une section, un cycle de N accords, quatre voix), composee par
  le moteur dans un fil hors temps reel. Le resultat (hauteurs par case et par voix, chiffrages) est copie dans une
  table de taille fixe publiee sous `juce::SpinLock` ; le fil audio fait seulement un `ScopedTryLock` et une copie,
  et garde l'ancienne table si le verrou est pris. Meme reglages = meme recette que `compost <recette.json>` (ligne
  de commande) = memes accords et memes voix (`tests/chef-defaut.json` pour les reglages par defaut).
- Composition impossible : la table d'avant reste, le message s'affiche au pied de l'interface.
- Sortie MIDI (encore l'essai 0.0.x a cette etape) : note-on et note-off a l'echantillon, cales sur la position de
  l'hote. Sortie audio stereo : un temoin, muet par defaut (Live demande une sortie audio a un VST3 qui sort du MIDI).
- Etat partage : le chef publie sa tonique dans le processus du DAW, les pupitres la lisent.
- Latence nulle. Rien ne joue a l'arret.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| mode | Mode | Chef, Pupitre | Chef | Chef : compose et impose. Pupitre : suit le chef |
| role | Role | Basse, Accords | Accords | Accords : les trois voix du haut. Basse : la voix grave |
| tonique | Tonique | Do a Si | La | Transpose la progression (ecriture la plus simple : sib majeur, pas la# majeur) |
| gamme | Gamme | les 25 modes de la base | Eolien | Change la couleur : les accords sont ceux du mode |
| style | Style | Classique, Rock/Pop/Folk, Jazz/Funk/Hip-hop, Electro, Perso | Rock/Pop/Folk | Change les enchainements probables (seul Rock/Pop/Folk a des tables mesurees) |
| surprise | Surprise | 0 a 1 | 0,5 | 0 : la plus probable ; 0,5 : le style tel qu'il est mesure ; 1 : tout a egalite |
| graine | Graine | 0 a 9999 | 0 | Une autre progression du meme style par valeur ; automatisable et mappable dans Live |

## Autres reglages (cadre secondaire)

| id | Nom | Plage | Defaut | Effet |
|---|---|---|---|---|
| accords | Accords | 2 a 8 | 4 | Longueur du cycle |
| sons | Sons | Triades, Quatre sons | Triades | Quatre sons : les accords de septieme entrent dans le choix |
| rythme | Rythme | Un, Deux accords par mesure | Un | Deux : le cycle va deux fois plus vite (cycle impair : joue deux fois) |
| texture | Texture | Independantes, Fusion | Independantes | Fusion : quintes et octaves paralleles permises (pads, power chords) |
| sortie | Sortie | Son role, Tous les roles | Son role | Essai 0.0.x : les quatre motifs a la fois, canaux 1 a 4 (devient "les quatre voix" a l'etape 3) |
| temoin | Temoin | 0 a 100 % | 0 % | Niveau du petit son interne, pour entendre sans synthe |

A venir (palier 2) : `emplacement` (presets, 8 cases, etape 4), bouton "Nouvelle" pour la graine (etape 5).
Hors facade : la zone "Glisser le clip", qui depose 4 mesures du role en fichier MIDI.

## Cas limites

- Reglage tourne vite ou automatise : une composition a la fois, la derniere demande gagne ; les reglages sont lus
  deux fois a 5 ms d'ecart avant de composer (un preset qui change tout ne donne pas un melange). Jamais de calcul
  sur le fil audio. Pire composition mesuree : environ 300 ms (8 accords, quatre sons).
- Composition impossible : pentatonique majeure ou mineure, triades, cycle impair (deux triades seulement, deux
  accords voisins doivent differer). La table d'avant reste ; sans table d'avant, rien a jouer. SUPPOSE, a trancher
  par Fx (`paliers/PALIER-2.md`).
- Langue de l'hote a virgule decimale : sans effet (lecture des nombres en "C" sur le fil du chef et au chargement
  de la base).
- Etat : `version_etat` 2. Etat 0.0.x : role Arpege ou Melodie devient Accords ; un reglage absent de l'etat prend
  sa valeur par defaut. Etat illisible : reglages courants gardes. Les reglages suffisent a refaire la meme
  composition (meme graine, meme base) : rien d'autre n'est sauve.
- Transport arrete, boucle, saut : note-off de tout ce qui sonne. Contournement : note-off de tout.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons : memes notes quelle que soit la taille de bloc.
- Aucun chef dans le processus : un pupitre joue avec sa propre tonique et l'affiche.

## Qualite attendue

Latence nulle, charge audio negligeable (une copie de table de 780 octets au plus par bloc). Aucune allocation ni
verrou bloquant dans `processBlock`. Meme reglages, meme graine, meme base : meme table, quels que soient l'hote, la
langue ou la taille de bloc.

## Comment on verifie

Automatique (`tests/routage_tests.cpp`, `compost_routage`) : base embarquee = base du disque ; table du chef = ce que
donne la vraie ligne de commande pour la meme recette (six jeux de reglages) ; 700 combinaisons de mode, sons,
longueur et rythme (refus attendus seulement la ou le moteur ne peut rien) ; refus qui garde la table d'avant ;
langue francaise ; aucune allocation dans `processBlock` pendant que de nouvelles tables arrivent ; conversion de
l'etat 0.0.x ; note-off, taille de bloc, arret, saut, chef et pupitre.

Dans Live, a l'etape 6 du palier 2 : deux pistes (chef Accords, pupitre Basse), graine mappee, Set rouvert.

## Hors perimetre

Lecture de la table (etape 3), glisser-deposer du cycle, presets, saisie accord par accord, interface definitive
(etapes 4 et 5), rythme dans la mesure, arpeges, melodie, plusieurs sections, modulation, ecriture de clips dans le
Set, repli par memoire partagee entre processus.

## Questions ouvertes

- Verifie le 2026-12-01 dans Live 12.4.16 (Windows) : les instances partagent leur etat par une variable commune.
  SUPPOSE : c'est vrai aussi sur Mac et dans les prochaines versions de Live. Un repli entre processus reste a prevoir.
- SUPPOSE : pentatonique, triades et cycle impair : refus affiche (voir `paliers/PALIER-2.md`).
- Nom de travail Compost (`DECISIONS.md`). `code` et `cible` sont figes : si le nom change, seul le nom affiche changera.
