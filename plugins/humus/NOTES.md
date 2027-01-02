# Humus

Responsable : fx

## But

Le synthé de la suite de Fx : Compost écrit les notes, Humus fait le son, un futur module d'effets fera l'espace
(noms réservés : Canopée ou Spores pour les effets, Mycélium pour ce qui relie les trois). Un synthé complet et léger,
qui tient chaque rôle de Compost, avec des réglages nommés en clair pour qui ne connaît pas le sound design.

## Etat

- v0.15.0 (02/01/2027) : 57 sons de plus pour Psy groovy, Mentalcore, Acidcore et Tribe : chaque voix y a deux à cinq sons, un par motif de Compost
  0.17.0 (CC 118). Les sons d'avant n'ont pas bougé, aucun paramètre ajouté. Calibrés sur la phrase qu'ils jouent : un son sec réglé sur une note tenue sort trop
  bas. Les premières versions étaient trop brillantes (gouttes, élastiques) : filtres baissés. Mesuré, pas encore écouté par Fx.
- v0.14.2 (02/01/2027) : chaque voix sonne à la même octave dans les 61 presets (retour de Fx, « certaines basses sont trop aigues ») ; basses et
  équilibre refaits. Aucun paramètre ajouté. Mesuré, pas encore écouté par Fx. Détail : « Une même hauteur partout ».
- v0.14.0 (01/01/2027) : les sons d'usine réglés d'après 278 morceaux choisis ou joués par Fx, style par style : basses, batteries, équilibre
  des voix, queues et échos ; neuf kicks de plus (un par style psy, techno et house). Aucun paramètre ajouté, un projet enregistré garde ses
  réglages, mais un preset reposé sonne autrement. Mesuré, pas encore écouté par Fx. Détail : « Le top 200 ».
- v0.13.1 (31/12/2026) : corrigé : après la fermeture, Live pouvait rester en mémoire et occuper un cœur (logo de l'en-tête, PR `commun:` 468, docs/PIEGES.md).
  Même son, même fenêtre. Pas encore essayé dans Live.
- v0.13.0 (31/12/2026) : douze kicks de teuf dans la voix Batterie, à la demande de Fx (« refaire toutes les saveurs des kicks de
  mentalcore/acidcore/tekno/tribe »). Mentalcore arrive avec Mental, Acidcore avec Acide, Tribe avec Roule, et leur basse joue une octave
  plus haut. Mesuré, pas encore écouté par Fx. Détail : « Les kicks de teuf ».
- v0.12.0 (31/12/2026) : neuf presets psytrance et tekno réglés d'après les morceaux de référence de Fx. Basse refaite pour Chillgressive,
  Psy progressive, Psy groovy, Forest, Dark psy et Hitech ; accords, arpège, mélodie, nappe et contrechant en retrait dans ces six-là et dans
  Mentalcore, Acidcore et Tribe. Mesuré, pas encore écouté par Fx. Détail : « Références de Fx ».
- v0.11.1 (31/12/2026) : les niveaux des 61 presets refaits avec les huit voix jouées partout (Compost 0.10.0 n'en coupe plus
  aucune) : voix rallumées en retrait, FX remontés, crête la plus haute à -0,6 dB. Mesuré sur 34 s par preset.
  Le test « chaque colonne va a sa voix » compare maintenant deux voix voisines : il comptait sur les zéros des voix coupées.
- v0.11.0 (31/12/2026) : l'équilibre des 61 presets, les huit voix ensemble, et une grosse caisse plus épaisse en Hitech.
  Mesuré, pas encore écouté par Fx. Détail : « L'équilibre des huit voix ».
- v0.10.1 (31/12/2026) : une vraie graine et ses racines sous chaque plante, à la demande de Fx. Même son.
- v0.10.0 (31/12/2026) : palier 4, Canopée. Quatre arbres et une pompe, vingt réglages à zéro par défaut, deux colonnes de
  plus à l'écran, des effets pour chaque son d'usine. Pas encore écouté par Fx. Détail : « Canopée ». Suite : Canopée en plugin seul.
- v0.9.0 (31/12/2026) : l'écran végétal, même son, mêmes identifiants. Une vraie plante au centre sert d'analyseur, une
  par rôle, les réglages sont en miroir autour d'elle, la graine s'éclaire à chaque note. Habillage végétal commun avec
  Compost (PR `commun:` 424). Validé par Fx sur maquette, pas encore vu dans Live. Détail : « La plante ».
- v0.8.0 (30/12/2026) : les seize presets des styles prioritaires de Fx (Compost 0.1.56), huit sons chacun : 128 de plus,
  496 en tout. Demande de Fx : pas de MP3 à trier avant, on implémente, il fait ses retours en jouant et envoie des
  exemples ; les réglages visent le sound design de chaque style. Pas encore écoutés. Détail : « Styles prioritaires ».
  Les 368 sons d'avant n'ont pas bougé.
- v0.7.0 (30/12/2026) : les huit voix de Compost, à la demande de Fx (« dès que possible on intègre à humus les 8 voix »).
  Cinq rôles de plus (Accords, Arpège, Contrechant, Batterie, FX), un son par preset pour chacun : 230 de plus, 368 en
  tout. Réglés à la mesure sur les motifs de Compost, pas encore écoutés. Détail : « Les huit voix ». Suite : l'habillage
  (autre fil, il redessine tout l'écran), puis le tri des sons par Fx.
- v0.6.0 (30/12/2026) : les 45 presets de Compost et Acid, trois sons chacun (138), à la demande de Fx (« créer les
  mêmes presets que dans Compost pour que ça colle, ensuite pouvoir switch de presets par rôle »). Le choix par rôle se
  fait dans Compost 0.1.54 (menu de la voix) ; ici la grille ne change déjà que son rôle. CC 119 = 20 + numéro. Baffle
  et Niveau ajoutés au moteur, neutres par défaut : rendus de Roseau et de `Humus_demo` identiques au bit près.
  Réglé à la mesure et d'après les 48 avis de Fx (voir « Avis de Fx »), pas encore réécouté.
- v0.5.0 (30/12/2026) : les sons d'usine, liés à Compost. Seize jeux de trois sons (`src/Sons.h`), une grille et deux
  flèches dans l'en-tête, « Avant », un cadenas. Compost choisit le jeu par CC 119. `src/moteur/` n'a pas changé : le
  son de Roseau non plus. Pas encore écouté par Fx. Reste côté Compost : l'envoi du numéro par les pupitres, dans sa
  propre PR (fil de la chaîne 9). Suite : le tri des sons par Fx, puis le palier 4.
- v0.4.0 (30/12/2026) : palier 3, le mouvement. Trois Ondes (cinq formes) calées au tempo ou libres, la Pression, huit
  liens que l'on crée en glissant une source sur un potard, un anneau par lien, l'écran au centre des macros qui bouge
  avec le son, un réglage Hauteur. Tout reste sur un seul écran (1200 x 880). Un ancien projet garde son son. Pas
  encore écouté par Fx.
- 30/12/2026, après la 0.3.1 : Fx valide l'écran unique et tranche les presets (voir plus bas). Suite : palier 3,
  le mouvement, puis les presets. Roseau (`plugins/roseau`, synthé à souffle de Fx) utilise `src/moteur/` par son
  chemin : avant d'y toucher, `docs/METHODE.md` 4.1 et les tests de Roseau.
- v0.3.1 (30/12/2026) : un seul écran. Demande de Fx : le moins possible de changements de page et de listes
  déroulantes. Plus d'onglets ni de menus : les 46 réglages sont visibles d'un coup, dans le sens du signal, chaque
  choix est une rangée de boutons. Même son, mêmes identifiants. Fenêtre de 1200 x 700. Validé par Fx sur capture le 30/12.
- v0.3.0 (30/12/2026) : palier 2, les sources. Deux couches à huit moteurs (analogique, quatre tables d'ondes, trois
  FM), grave, bruit, deux filtres avec quatre routages, rôles Mélodie et Nappe, huit macros en façade dont cinq
  suivent les messages de Compost (CC 1, 11, 74, 71, 7), molette de hauteur avec RPN 0. Sept pages de réglages.
  Un projet de la 0.2.0 se rouvre avec le même son. Sons réglés à la mesure, pas encore écoutés par Fx.
- v0.2.0 (30/12/2026) : palier 1, la voix. Moteur analogique (scie, carré, impulsion, unisson de sept), filtre en
  échelle qui sature et filtre à variables d'état, cinq gestes d'enveloppe, saturation, glissé, accent, départ d'onde
  remis à zéro, fondu de vol de voix, rôles Basse et Libre. Deux pages de réglages : façade (8) et Jeu (8).
  Écouté par Fx le 30/12 : « c'est une bonne base, on part là-dessus et on affinera plus tard ».
- v0.1.0 (30/12/2026) : squelette. Instrument MIDI, huit voix, dent de scie PolyBLEP, enveloppe fixe, un volume.
  Moteur dans `src/moteur/` en C++ pur, sans JUCE, pour sortir un jour dans `libs/`.

## Decisions de Fx (questionnaire du 30/12/2026)

- Projet perso d'abord, comme Compost. Les moteurs de YoY et Zomban sont réutilisés avec leur accord, par chemin.
- Un moteur de son en bibliothèque + un plugin autonome qui reconnaît les rôles et les messages de Compost. Compost
  l'embarque plus tard. Un rôle par instance.
- Premiers rôles : Basse, Nappe, Mélodie. Batterie plus tard, avec les voix de la Drum Machine.
- Sources : deux couches à moteur interchangeable + un grave + un bruit, mêmes réglages pour tous les moteurs.
  Premiers moteurs : analogique, wavetable, FM. Éditeur de wavetable complet. Samples après le premier palier.
- Code libre : Plaits (MIT) comme base de moteurs, Vital et Surge XT (GPLv3) comme références à lire.
- Forme : deux filtres visibles avec routage ; enveloppes par gestes (frappé, pincé, soufflé, frotté, tenu) avec la
  courbe complète en atelier ; un bouton de saturation en façade.
- Mouvement : on glisse une source sur un réglage, anneau animé ; calé au tempo par défaut ; 8 macros fixes, les mêmes
  pour tous les sons, que Compost pilote ; souffle, aftertouch et molette d'abord, MPE ensuite ; pas d'arpégiateur.
- Effets : chaîne courte (saturation, ensemble, délai, réverbe, compresseur), écrite comme un moteur séparé qui
  deviendra un plugin d'effets autonome. Le synthé suit le ducking de Compost.
- Vulgarisation : façade de 8 réglages par page + atelier complet sur le même son ; mot imagé en grand, terme
  technique et valeur au survol, bascule imagé / technique ; départ par rôle, patch vide possible ; dé à cadenas.
- Thème : le vivant pour l'univers, la lutherie pour les gestes. La cuisine reste en réserve.
- À ne pas faire : visuels animés qui ne montrent rien d'utile, noms rigolos. Le reste se juge sur pièce.
- Interface : écran central qui montre le son (onde, spectre, place du rôle) ; une seule fenêtre ; charte Droz comme
  base, habillage libre ; français d'abord.
- Presets dans la bibliothèque Droz (Son Droz). Cible de légèreté : huit instances sans craquement sur un portable.

## Paliers

0. Fiche, squelette, premier Verdict vert (cette version).
1. La voix : moteur analogique, filtre en échelle et à variables d'état, gestes d'enveloppe, saturation, unisson,
   glissé, accent, phase remise à zéro. Rôle Basse. À écouter : une basse psy, une ligne acid.
2. Wavetable et FM, deux couches, grave, bruit, deux filtres avec routage. Rôles Mélodie et Nappe. Macros de Compost.
3. Le mouvement : sources glissées, anneaux, LFO au tempo, écran central.
4. L'espace : moteur d'effets séparé, ducking.
5. La façade à thème : mots, double étiquette, dé, départ par rôle, presets. Maquette d'abord.
6. L'atelier : matrice, éditeur de wavetable, patch vide.
7. Autres rôles, corde et modal, samples, batterie, MPE.
8. Effets en plugin autonome, moteur de son embarqué dans Compost.

## Palier 1 : comment c'est fait (30/12/2026)

- `src/moteur/` : `Briques.h` (correction d'oscillateur, filtres, enveloppe, demi-bande), `Voix.h`, `Moteur.h`.
  Toujours en C++ pur. `tests/moteur_tests.cpp` le teste sans JUCE, `outils/demo.cpp` le fait jouer.
- Tout le moteur tourne à deux fois la fréquence de l'hôte sous 70 kHz, puis un demi-bande à passe-tout (pas de
  retard à annoncer) ramène le son. Un seul suréchantillonnage pour les oscillateurs, le filtre et la saturation.
- Filtre en échelle : quatre étages, boucle résolue sans retard, une saturation à l'entrée du premier étage.
  Essayé et abandonné : pousser l'entrée quand la résonance monte (pour garder le grave). La saturation écrasait
  alors la pointe de résonance (3 dB au lieu de 9 à 80 %), l'acid ne criait pas. Retenu : entrée basse (0,3) et
  niveau rattrapé en sortie.
- Correction d'oscillateur sur deux échantillons essayée d'abord : repliement à -52 dB pour une scie à 5 kHz. Sur
  quatre échantillons : sous -70 dB.
- Réglages lissés tous les 16 échantillons internes (8 ms), la coupure interpolée à chaque échantillon.
- Douze voix : huit jouables et quatre de réserve pour les fondus. Une voix reprise s'éteint en 4 ms, la nouvelle
  note part tout de suite sur une autre voix.
- Rôle Basse : pile des notes tenues (retour à la précédente), côtés coupés sous 150 Hz.
- Identifiants : `a_` et `b_` pour les couches, `f1_` et `f2_` pour les filtres, `m_` pour les macros (palier 2).
- Phrases de démonstration et fichiers MIDI : `Humus_demo rendus <dossier>`.

## Palier 2 : comment c'est fait (30/12/2026)

- `src/moteur/Tables.h` : la banque des tables d'ondes, calculée une fois au premier `preparer` (jamais dans le fil
  audio) et commune à toutes les instances, environ 2,6 Mo. Quatre tables de huit ondes, décrites par leurs
  harmoniques et calculées par transformée de Fourier inverse, en 18 versions de 512 à 1 harmonique. Lecture par
  interpolation cubique, fondu entre deux ondes voisines.
- Bande utile : une table ou une FM ne produit rien au-dessus de 0,3 fois la fréquence de calcul (28,8 kHz en 48 kHz).
  Essayé d'abord : laisser monter jusqu'à la moitié (48 kHz), puisque le demi-bande retire le reste. Abandonné : ce
  qui dépasse 24 kHz entre quand même dans le filtre et la saturation, qui le replient dans l'audible (Voyelles à
  5 kHz : -54 dB de repliement, puis -100 dB une fois la bande bornée). Avec dix niveaux à l'octave on perdait alors
  des aigus audibles : d'où les 18 niveaux (un rapport de 4/3 ou 3/2 entre deux).
- Le test de repliement ne regarde plus que sous 20 kHz : entre 20 et 24 kHz le demi-bande laisse passer un reste
  de ce qui se trouve entre 24 et 28 kHz. Inaudible, et déjà vrai au palier 1.
- FM : deux sons purs par oscillateur, lus dans une table de sinus. L'indice est plafonné selon la hauteur (même
  bande utile) et suit l'enveloppe de timbre (de 50 à 100 %).
- `Voix.h` : chaque voix a deux couches (sept oscillateurs chacune au plus), un grave, un bruit semé, quatre filtres
  (deux pour le milieu, deux pour les côtés). Les filtres des côtés ne tournent que si une source est stéréo.
- Macros et messages : le moteur garde la valeur de chaque message (CC) à part des réglages, et les multiplie. Rien
  n'est écrit dans les paramètres depuis le fil audio, et un message ne se retrouve pas dans l'état du projet.
- Gains de sortie (Énergie, Souffle, CC 7, Espace) lissés à chaque échantillon, sur 8 ms : une pompe de Compost à
  32 messages par noire ne fait pas d'escalier.
- Mouvement : trois ondulations libres du moteur (0,19 Hz sur la Forme, 0,31 Hz sur les filtres, 5,3 Hz sur la
  hauteur), les mêmes pour toutes les voix. Remplacé au palier 3, gardé comme réglage par défaut du moteur.
- Interface (0.3.0, remplacée en 0.3.1) : sept onglets, la page montrée gardée dans l'état. L'écran dessine l'onde
  des deux couches par `Moteur::dessinerOnde` et la courbe des deux filtres.
- Rendus : `Humus_demo rendus <dossier>` (mélodie, nappe, ensemble, plus ceux du palier 1). `Humus_demo charge`.

## Palier 3 : comment c'est fait (30/12/2026)

- `Moteur.h` : à chaque pas de contrôle, `avancerSources` calcule les sources puis remplit `mod[cible]`, ce que le
  mouvement ajoute à chaque réglage, en part de la course de son potard. `calculer` et les gains de sortie
  l'ajoutent aux valeurs lissées. Une seule valeur par cible pour toutes les voix.
- Calage : le plugin donne tempo et position au début de chaque bloc (`transport`), le moteur avance ensuite la
  position à l'échantillon. La phase se lit dans la position (pas de compteur) : une boucle ou un saut recale. Le
  milliardième ajouté à la position évite qu'un arrondi retarde le début d'un tour selon la taille du bloc.
- Hasard et Dérive : la valeur d'un tour vient de son numéro par un mélange d'entiers. Même endroit du morceau, même
  valeur, à l'export comme à l'écoute.
- Un lien retiré ou rebranché s'éteint d'abord (`rebrancher`), pour ne pas sauter.
- Les sources et les cibles ont un numéro stable (`Source`, `Cible`, et `src/Cibles.h` pour le nom et le potard). On
  ajoute à la fin, on ne renumérote jamais.
- Roseau : le moteur sans liens réglés garde ceux d'avant le palier 3 et Roseau laisse Mouvement à zéro. Ses trois
  rendus sont identiques au bit près avant et après.
- Interface : `Poignee` (la pastille qu'on attrape), `PotardMobile` (le potard de la charte, plus l'anneau et la
  réception), `LigneLien`, `ChoixForme`. `ChoixMoteur` reste propre à Humus, `Boutons` vient de `droz::ui` (PR 413).
- (Remplacé en 0.9.0 : blanc cassé et numéro.) Écart à la charte : anneaux et pastilles sont dessinés dans le plugin, avec les couleurs de pistes
  (`colours::track` 1, 2, 4 et 3 : l'orange reste à « c'est réglé ici »). À monter dans `droz_ui` par une PR `commun:`
  une fois la formule validée par Fx : Compost et Roseau pourraient s'en servir.

## Écran unique : comment c'est fait (0.3.1, 30/12/2026 ; la disposition est remplacée en 0.9.0)

- `PluginEditor` pose tout à la taille de base (1200 x 700), en trois rangées : écran et macros, sources, filtres et
  jeu. Les cadres sont des `drawPanel`, les potards des `droz::ui::Knob` resserrés (68 x 96 hors macros).
- `Boutons` (dans `PluginEditor`) : des `juce::TextButton` côte à côte reliés à un paramètre à choix par un
  `juce::ParameterAttachment`. C'est la brique « choix entre 2 à 5 valeurs » de la charte. L'ordre montré peut
  différer de celui du paramètre (Rôle : Basse, Mélodie, Nappe, Libre).
- `ChoixMoteur` : deux lignes de boutons pour le même paramètre à huit choix (famille, puis table ou couleur de FM).
  Chaque famille retient son dernier choix tant que la fenêtre est ouverte.
- État : version 4. La page montrée n'existe plus. Une taille de fenêtre gardée par un état plus ancien est oubliée
  (autres proportions). Sans taille gardée, l'éditeur choisit : la base, ou moins sur un petit écran.
- Écart à la charte, validé par Fx le 30/12 : plus de huit réglages sur une page. Proposé pour tous : `Boutons` et
  `ChoixMoteur` peuvent monter dans `libs/droz_ui` et la règle des huit réglages s'assouplir (PR `commun:`). Compost
  a la même demande de Fx (réglages visibles sans roue ni sous-page, `plugins/compost/paliers/CHAINE-9.md`).
- Essayé d'abord en pensée, écarté : garder une façade de huit macros et replier le reste dans un atelier. C'est
  encore un changement de page pour le moindre réglage.

## Relecture par un second agent, 0.3.1 (30/12/2026)

- Corrigé : un projet enregistré sans avoir redimensionné la fenêtre gardait une taille nulle et se rouvrait à la
  taille minimale. La taille de première ouverture est maintenant gardée, et une taille nulle est ignorée.
- Laissé : le titre du cadre « Filtre 2 » ne s'estompe pas avec ses réglages. Pas de double-clic sur les rangées de
  boutons (comme les listes qu'elles remplacent). Des noms de boutons plus longs que la place rétréciraient les
  boutons sans garde-fou (vérifié sur la capture : tout tient). La propriété `page` d'un ancien état reste dans le
  projet, sans effet.

## Presets liés à Compost : plan (30/12/2026, proposé par Claude, tranché par Fx le même jour)

Fx : « on peut déjà commencer à penser des presets en lien avec Compost ». Fait en 0.5.0, avec les écarts notés plus
bas. Décidé par Fx :

- Le son suit le preset de Compost tout seul, avec un cadenas dans Humus pour le retenir (point 3).
- Un jeu de sons par esthétique (15), pas par preset principal (45) : les points 2 et 7 se lisent ainsi. Remplacé en
  0.6.0 : un par preset principal.
- Les presets se font après le palier 3 (mouvement au tempo), pour ne pas refaire les sons.
- Pas de macro propre au Sylphyo sur l'écran de Humus : Roseau couvre le jeu au souffle.

Le plan :

1. Un preset de Humus est un son pour un rôle (Basse, Mélodie, Nappe, puis les autres). Les huit macros gardent leur
   sens d'un son à l'autre : les courbes et le ducking de Compost marchent sur tous.
2. Même rangement que la banque principale de Compost (`plugins/compost/recettes/banque/repertoire.json`, 45 presets,
   5 familles, 15 esthétiques). À chaque preset principal correspond un jeu de sons, un par rôle joué : pour
   `banque-psytrance`, une basse psy, une mélodie, une nappe (accords et contrechant y sont coupés).
3. Le lien : quand Compost pose un preset principal, chaque pupitre envoie à son instrument un changement de
   programme (Program Change). Humus charge le son de ce preset pour son rôle. Un cadenas dans Humus garde le son en
   place, comme le cadenas des voix de Compost. Sans Compost, Humus reste autonome : on choisit le son à la main.
   Cela demande une étape côté Compost (sortie des pupitres), à inscrire dans sa chaîne 9.
4. Sans liste déroulante : le nom du son au centre de l'en-tête, comme le titre de Compost. Un clic ouvre une grille,
   une colonne par famille, les sons du rôle en cours. À côté : précédent, suivant, le dé de la charte.
5. Un fichier JSON par son (identifiant stable, par exemple `humus-psytrance-basse`, rôle, esthétique, réglages par
   identifiant de paramètre), embarqué dans le plugin, plus un dossier pour les sons de l'utilisateur.
6. Départ par rôle (décision F4 du cadrage) : choisir un rôle sur un son non retouché pose le son de base du rôle.
7. Premier lot, sur les esthétiques visées par Fx : psytrance, dark psy, goa, techno, techno roulante, dub techno,
   deep house, house, chillout, ambient, pop synthé (synthwave), plus un jeu acid : douze jeux, trois rôles, 36 sons.
   Claude les fabrique à la mesure, Fx trie à l'oreille (décision du cadrage).
8. Ordre proposé : d'abord le format, la grille et neuf sons (psytrance, techno, acid) dans Humus seul ; ensuite le
   changement de programme avec Compost.

Ce qui a changé en le faisant (0.5.0) :

- Program Change remplacé par CC 119. L'habillage VST3 de JUCE ne livre pas les changements de programme à
  `processBlock` (il ne connaît que les contrôleurs 0 à 127, la pression et la molette). CC 119 est libre dans la norme
  MIDI et Compost ne s'en sert pas. Convention arrêtée avec le fil de Compost : valeur 1 à 15 = esthétique, envoyée
  après la pose d'un preset principal et à chaque départ de lecture, sur le canal de chaque rôle joué.
- Les sons sont une table en C++ (`src/Sons.h`), pas des fichiers JSON : mêmes structures que le moteur, vérifiés à la
  compilation, jouables sans JUCE par `Humus_demo son`. Le JSON viendra avec les sons de l'utilisateur.
- Le premier lot couvre les 15 esthétiques plus l'acid (48 sons), pas les 12 jeux du point 7.
- Niveaux : chaque son a un facteur sur ses Niveaux, mesuré sur les vraies notes de la banque de Compost (pondération
  K) : basses vers -24, mélodies vers -19,5, nappes vers -20,5. Si on retouche un son, refaire cette mesure.
- Pas encore : le dé, le dossier de sons de l'utilisateur.

## Relecture par un second agent (30/12/2026)

- Corrigé : une note rejouée pendant son relâchement prenait une seconde voix sur la même hauteur.
- Laissé : le saut de niveau d'une voix reprise en plein son (fiche, cas limites), prévu au palier 1.

## Relecture par un second agent, palier 1 (30/12/2026)

- Corrigé : note coincée après un passage du rôle Libre au rôle Basse pendant que l'accord s'éteint (le note off
  tombait sur une voix en relâchement). Test ajouté.
- Corrigé : les enveloppes gardaient les durées de l'ancienne fréquence quand l'hôte en changeait. Test ajouté.
- Corrigé : un SysEx pouvait allouer dans `processBlock` ; la courbe de l'écran n'avait pas le même rattrapage que
  le moteur ; la fiche disait que l'état du filtre repartait de zéro.
- Laissé : avec Frappé ou Pincé et du glissé, une note liée sur une note presque éteinte ne s'entend presque pas
  (c'est le slide sans réattaque, à trancher à l'écoute). Un état 0.1.0 dont la fenêtre avait été agrandie se rouvre
  hors proportion, contenu centré.

## Relecture par un second agent, palier 2 (30/12/2026)

- Corrigé : un réglage non fini (hôte ou état abîmé) faisait lire hors des tables (plantage) ; il est maintenant
  ignoré, et le filet de sortie remet aussi les valeurs lissées à neuf. Test ajouté.
- Corrigé : une instance repréparée ne rendait pas comme une neuve (le compteur du pas de contrôle n'était pas remis
  à zéro). Test ajouté.
- Corrigé : un état 0.2.0 rappelé sur une instance déjà modifiée laissait les nouveaux réglages où ils étaient ; ils
  reprennent leur valeur par défaut. La phase du modulateur de la FM est en double précision comme la porteuse.
  L'étendue de la molette survit à une reprise. La fiche disait dix niveaux de table et un seul mode de mélange
  potard et message.
- Laissé : le Rôle est passé de deux à quatre choix, une automation du Rôle faite en 0.2.0 est décalée (libre en 0.x,
  `docs/METHODE.md` 5.7). CC 1 au repos à 127 et non à 0 : gardé, décidé par Fx le 30/12/2026 (sens de Compost). Petit saut quand
  l'Épaisseur passe par zéro ou qu'on change de rôle pendant un son (fiche, cas limites). Le test d'automation
  écoute derrière un filtre à 250 Hz, il verrait mal un clic né avant le filtre.

## Relecture par un second agent, palier 3 (30/12/2026)

- Corrigé : le mouvement poussait Hauteur, Accord, Fin, Coupure, Éclat et Timbre au-delà de la course du potard, alors
  que la fiche et l'anneau disent le contraire. Test ajouté.
- Corrigé : le Niveau d'une couche épaisse qui passait par zéro coupait net les côtés d'un filtre très résonant (clic
  à chaque tour). Les filtres des côtés tournent maintenant jusqu'à la fin de la note. Test ajouté.
- Corrigé : le Hasard en départ « À la note » donnait la même valeur à toutes les notes. Test ajouté.
- Corrigé : CC 11 à zéro n'était plus un silence avec un lien sur le Souffle. Test ajouté.
- Corrigé : Échap n'annulait pas un glissement ; un lien d'une version future tenait une place sans se voir.
- Laissé : un Carré sur le Niveau d'une couche ou sur le Grave avance par marches de 16 échantillons (résidu mesuré à
  -65 dBFS au-dessus de 5 kHz, sur un son pur).

## Relecture par un second agent, sons d'usine (30/12/2026)

- Corrigé : à l'export, la sortie pouvait rester effacée plusieurs secondes de morceau (l'effacement se comptait en temps
  réel). Pas d'effacement à l'export, et 0,15 s au plus sinon.
- Corrigé : aller-retour rapide de Compost entre deux presets (le mauvais son restait) ; « Avant » changeait le son sans
  effacer la sortie ; un numéro inconnu chassait un bon numéro ; un projet enregistré pendant l'attente perdait le
  numéro ; « Avant » remontait à un autre projet ; ordre de lecture côté audio ; Humus neuf en rôle Libre qui oubliait le
  jeu annoncé par Compost. Tests ajoutés, sauf pour l'ordre de lecture (quelques microsecondes).
- Laissé : poser un son écrit des dizaines de réglages d'un coup dans l'hôte ; l'effet sur l'annulation et sur une
  automation en cours d'enregistrement est à voir dans Live.

## Ce qui reste, connu

- Les sons de démonstration sont réglés à la mesure (niveaux, spectres), pas à l'oreille : à trier par Fx.
- Pas d'import de table ni d'éditeur : avec l'atelier (palier 6). Le plan le mettait au palier 2.
- Le rôle Libre garde le niveau d'entrée de la 0.2.0 dans la saturation : des accords y saturent vite. La Nappe entre
  6 dB plus bas.
- Une note de Mélodie ou de Basse qui en remplace une autre coupe la précédente en 4 ms, même en plein relâchement.
- Charge : 15 % d'un cœur avec tout allumé sur huit notes. Les oscillateurs analogiques calculent en double
  précision, les filtres en échelle tournent par voix : il y a de la marge à gagner avant la mesure sur le X13.
- Mouvement : une source est commune à toutes les notes d'un accord. Le mouvement par note, d'autres enveloppes et la
  matrice viennent avec l'atelier (palier 6). Une mesure vaut quatre noires, quelle que soit la signature.
- Le calage n'a été vérifié qu'avec un hôte simulé : boucle et saut dans Live restent à essayer sur M2.
- Le glisser-déposer a été vérifié en appelant le dépôt depuis un programme, pas à la souris dans un DAW.
- Le changement de moteur pendant une note peut faire un saut (la phase est gardée, pas l'onde).
- Écran unique : la seconde ligne du moteur ne porte
  qu'une phrase en Analogique. Un double-clic sur une rangée de boutons ne remet pas le choix par défaut.
- L'écran montre l'onde sans épaisseur et la FM à mi-geste ; il ne montre ni le grave ni le bruit.
- Le filtre en échelle est à transistors (type Moog), pas à diodes (303) : à juger face à Acid V.
- Avec Frappé ou Pincé et du glissé, une note liée ne réattaque pas : elle peut tomber sur une note déjà éteinte.
- Une note liée garde l'accent de la note d'où elle vient (une 303 accentue aussi la note d'arrivée).
- Pas de mesure de charge face à Hive sur le X13, pas encore de comparaison dans Live face à Hive et Acid V.
- 30/12 : Humus 0.3.0 est dans le Set de test de Compost sur M2 (`Compost test 0.1.50.als`), à la place du son
  de Live sur les pistes Basse, Mélodie et Nappe (huit pistes, pas de doublon) ; détail dans
  `plugins/compost/ESSAI-LIVE.md`. Les trois jouent sur les notes de Compost (vu aux vumètres), pas encore écouté par Fx.
- Pas de boucle dans `boucles/` : sans objet pour un instrument, les rendus se font avec `Humus_demo`.

## Avis de Fx sur les 48 sons de la 0.5.0 (30/12/2026)

Gardés tels quels dans leur preset : acid (basse, nappe), blues basse, chillout (3), classique nappe, electro (basse,
nappe), folk (3), hip-hop nappe, jazz (basse, nappe), latin (3), metal nappe, pop (basse, nappe), psytrance nappe,
reggae (basse, nappe), soul (basse, nappe), techno nappe. Refaits, avec ce que Fx en disait :

- « trop piquant », « cheap », « nasal » (mélodies de hip-hop, blues, jazz, soul, reggae) : elles jouaient entre 440 Hz
  et 1 kHz avec un filtre ouvert. Une octave plus bas, filtre plus fermé, son repensé (vibraphone, guitare).
- « pas saturé », « trop électro » (basses et mélodies de metal et de punk) : mettre les sons au même niveau par leurs
  sources avait vidé la saturation. D'où Niveau, tout au bout, et Baffle : sans haut-parleur, une scie saturée reste un synthé.
- « trop aigu » (basses techno et psytrance) : Compost écrit ces basses vers 43 ; elles sonnent une octave dessous.
- « très electro, pas très violoncelle » : table Harmoniques, frottement d'archet, coupure basse. « Trop de souffle »
  (flûte) : bruit réduit de moitié. « Trop wobbly » (orgue blues) : vibrato divisé par trois.
- « Goofy et pas punk mais sympa » : l'orgue de garage est parti dans le Ska.

Relecture par un second agent (30/12/2026), corrigé : le Baffle claquait en quittant zéro (fondu de 10 ms), les nappes
remontées de 6 dB écrêtaient en accord tenu (mesure en accord tenu, arrondi au-dessus de 0 dB), un projet de la 0.5.0
perdait une retouche quand le nouveau Compost précisait le preset (`memeChoix`). Laissé : « (modifié) » sur un projet de
la 0.5.0, le son d'avant reste exact.

Un preset ajouté dans Compost : ajouter sa ligne avant Acid dans `preset()`, ses trois sons, une ligne dans
`src/Niveaux.h`, puis `outils/calibrer.py`. Le test `humus_sons` rougit tant que ce n'est pas fait.

## Styles prioritaires (0.8.0, 30/12/2026)

Ce qui a guidé les réglages. Les sources lues sont dans les `liens` de chaque preset (`repertoire.json` de Compost) ; ce qui
suit en est l'application, à juger par Fx.

- Psy (progressive, full-on, forest, hitech) : basse en scie, filtre en échelle, enveloppe très courte, une octave sous la
  note. Plus le style est rapide, plus la note est courte ; plus il est sombre, plus le filtre est fermé. Leads en scie,
  filtre qui met 4 à 8 mesures à s'ouvrir, écho à la croche pointée ; hauteur qui se tord (groovy, hitech), sons sans
  hauteur nette (forest).
- Psychill, psybient, chillgressive : grave rond, nappes larges à mouvement lent, pincés avec beaucoup d'espace.
- Tekno (mentalcore, acidcore, tribe) : saturation de 0,6 à 0,85. 303 seule (une scie, résonance 0,84) en Arpège pour
  l'acidcore. Kits Fonderie, Enclume et Hangar, kick allongé et monté de 2 dB.
- Synthwave : scies désaccordées, nappe qui pleure comme une bande, caisse claire longue. Disco : basse au doigt, cordes,
  guitare en cocottes. Cloud rap : 808 en sinus glissée, chœurs. Post-rock : guitares tenues, écho large. Rock psyché :
  fuzz, wah, orgue tournant, sitar.
- Leçon de la 0.5.0 appliquée : les mélodies jouent une octave sous la note écrite. Mesuré puis refermé : les sons dont le
  centre du spectre dépassait 1,8 kHz.
- `retouches` (SonsVoix.h) : une pièce d'un kit réglée autrement pour un preset. Les kits de Zomban ne changent pas.
- La grille passe à six colonnes : l'électronique en prend deux, coupée à 135 BPM, et chaque colonne suit le tempo.
- Relu par un second agent (31/12/2026) : tableaux alignés, projets et Acid saufs.
- `outils/calibrer.py --presets a,b` : ne mesure que ces presets, les autres niveaux restent.

## Tailler un son sur un morceau (31/12/2026)

Demande de Fx : partir du sound design de ses morceaux préférés, style par style. `outils/tailler.py` fait le chemin, sur le PC où
sont les morceaux : rien ne sort, et ni audio ni extrait n'entrent dans le dépôt (il est public). On garde des réglages, pas un échantillon.

1. Construire le moteur au bout d'un tuyau : cible CMake `Humus_tailler` (ou, sans CMake, un seul fichier : `outils/tailler.cpp` avec
   `-Iplugins/humus/src -Ilibs/droz_dsp/include -std=c++20 -O3`).
2. `python outils/tailler.py "<morceau>" --role basse --a 3:20 --moteur <chemin de Humus_tailler>` ; sans `--a`, il cherche le passage où le son est le plus seul.
3. Lire `fiche.json` (écart, sûreté des notes, mesures des deux sons) puis poser `reglages.txt` dans `Sons.h` ou `SonsVoix.h`.
4. L'octave est celle de la note entendue : la recaler sur celle que Compost écrit pour ce rôle (monter la
   note de k octaves et baisser l'Octave de k : diviser aussi la Coupure par 2^(k x Suivi), sinon le filtre s'ouvre). Puis `calibrer.py --presets`,
   `equilibrer.py` si l'équilibre bouge, et l'avis de Fx dans Live.

- Ce qu'il compare : l'énergie par bande (72, de 20 Hz à 16 kHz) toutes les 10 ms, le spectre moyen et la largeur, en dB. Le niveau ne compte pas.
  Aller-retours du 31/12 sur des sons connus noyés dans un mélange : basse à 3,0 dB (même source, saturation proche, filtre fixe à la place
  du balayage), mélodie à 5,4 dB (même source, même épaisseur, même durée ; attaque et écho confondus). Au-delà de 6, le résultat n'est qu'un départ.
- Limites : Demucs sépare bien la basse et la batterie, mal une mélodie posée sur une nappe (même piste « other »). Prendre un passage
  où le son est seul. Batterie et FX ne sont pas couverts.
  Un son en cloche (FM creuse ou cloche) trompe la lecture des notes : vérifier la sûreté. Le mouvement lent (plus long que l'extrait) se règle à
  la main, et la phase de l'Onde est celle de l'extrait : faire commencer `--a` sur un premier temps. L'accent n'est pas mesuré.
- `outils/tailler_essai.py` : aller-retour sur des sons connus, à relancer si le moteur ou la recherche change.

## Références de Fx (0.12.0, 31/12/2026)

Morceaux donnés par Fx, analysés chez lui (aucun audio ici). On en garde des mesures : le timbre de la basse et la place de chaque groupe.

| Style | Références | Basse, écart avant | après |
|---|---|---|---|
| Chillgressive | deux morceaux | 26,8 dB | 11,9 |
| Psy progressive | deux morceaux | 7,5 | 4,7 |
| Psy groovy | deux morceaux | 15,2 | 13,1 |
| Forest | deux morceaux (70 %, 30 %) | 11,4 | 6,3 |
| Dark psy | les deux mêmes (70 %, 30 %) | 20,7 | 8,9 |
| Hitech | deux morceaux | 9,8 | 6,7 |

- Méthode : une seule basse cherchée pour les deux morceaux du style à la fois (même mesure que `tailler.py`), sur le filtre du son d'usine.
  Retouches ensuite, à la main : résonance de 0,05 là où le calcul trouvait zéro, un reste de mouvement et de FM en Forest et Dark psy,
  pas de Grave en Hitech ni en Psy groovy (le calcul en proposait). Les écarts « après » sont ceux des sons tels qu'ils sont ici.
- Au-delà de 6 dB, c'est un rapprochement, pas une ressemblance (deux morceaux différents ne se laissent pas suivre par un seul son).
  Psy groovy est le moins sûr : ses deux basses se lisent déjà mal seules (5,9 et 7,3 dB).
- Durée : le calcul voulait un geste Frappé très long (0,9 à 1), mais son relâchement monte alors à 160 ms et la dernière note du temps déborde sur
  le kick. Geste Tenu à la place (relâchement de 12 ms), Frappé à 0,65 en Hitech : quelques dixièmes à 2 dB de plus selon le style, et la place du kick reste nette.
- Constat commun : nos basses étaient trop brillantes au-dessus de 250 Hz et trop courtes. Elles sont plus sourdes, plus tenues, avec moins de balayage.
- Équilibre : dans les références, tout ce qui n'est ni basse ni batterie pèse de -9 à -15 dB sous le mélange (jusqu'à -20 en tekno) ; chez nous, -3 à -5.
  Les cinq voix mélodiques ont baissé de 3 à 6 dB (4,5 pour la mélodie de Psy groovy, déjà au plancher), soit environ 60 % de l'écart, puis tout le preset est
  remonté de 0,5 à 2 dB pour garder son niveau perçu (la basse de Psy groovy de 1 seulement, elle passait devant ses références).
  Mesuré sur 34 s : de -16,9 à -14,7 LUFS, crête la plus haute à -0,8 dB.
- Pas repris : les mélodies (mêlées à trop d'autres sons pour être lues) et la basse tekno (la grosse caisse et la basse
  ne se séparent pas). Pas de référence pour Psytrance, Goa, Full-on ni Psychill : rien de changé, leurs mélodies restent donc plus devant que dans les neuf autres.
- Vu, pas traité : la batterie de Psy progressive et de Psy groovy a environ 6 dB de médium (500 Hz à 2 kHz) de plus que les références.

## Les kicks de teuf (0.13.0, 31/12/2026)

Demande de Fx, avec sa piste : « en tekno souvent on est sur un kick+basse tous les temps, avec peut-être un sub en contretemps ».

- Mesure, chez lui (aucun audio ici) : 435 morceaux de tekno, tribe, acidcore et mentalcore. Le même kick revient à chaque temps, alors on
  replie 32 temps du passage le plus régulier et on fait la moyenne : le reste s'efface. 213 kicks assez nets, rangés en quatorze
  groupes (Ward) selon leur forme et leur timbre dans le temps. Deux groupes mal calés écartés, restent douze saveurs.
- Ce qu'on y lit : presque tous tiennent une note de 45 à 55 Hz tout le temps, à plat, sans trou entre deux coups. Dans cinq groupes sur
  douze, la bande 110-700 Hz remonte pile au milieu du temps (de 10 dB environ) pendant que le grave ne bouge pas : c'est la basse à
  contretemps, collée au kick. L'intuition de Fx est juste, et plus précise que prévu : ce n'est pas le sub qui revient, c'est le médium.
- Le moteur (`src/frappes/KickTek.h`) : un oscillateur, ses bosses de volume, une saturation, un filtre, une seconde saturation. La Drum
  Machine de Zomban n'est pas touchée : son kick a une seule saturation et pas de contretemps.
- Le réglage (`outils/tailler_kick.py regler`) : un seul jeu de valeurs pour quatre morceaux d'un groupe, par CMA-ES. Le calage et la note
  sont libres pour chaque morceau : ils ne comptent pas dans l'écart. Vérifié d'abord sur un kick connu, retrouvé à 3,4 dB près.

| Saveur | Morceaux du groupe | Écart moyen |
|---|---|---|
| Rond | 17 | 5,2 dB |
| Sourd | 18 | 5,1 |
| Bloc | 14 | 4,8 |
| Descente | 8 | 6,0 |
| Râpe | 9 | 6,1 |
| Rebond | 29 | 5,3 |
| Roule | 24 | 5,4 |
| Rebond sale | 31 | 5,7 |
| Plongeon | 4 | 6,5 |
| Plongeon riche | 8 | 5,5 |
| Acide | 25 | 4,2 |
| Mental | 19 | 5,0 |

- Retouche à la main : `grain` (le souffle dans la queue) plafonné à 0,35. Le calcul montait jusqu'à 1 parce qu'un kick moyen garde un reste
  des autres sons ; la forme ne change presque pas, le souffle baisse.
- Au même niveau perçu en boucle à 165 BPM, un peu au-dessus du kick des kits.
- Basse une octave plus haut dans les trois presets (annulé en 0.14.2, à écouter) : à -1 octave elle tombait entre 27 et 55 Hz, sur la note du kick.
- Au banc (34 s, avant puis après) : Mentalcore -15 puis -14,4 LUFS, Acidcore -15,3 puis -15, Tribe -14,7 puis -14,6 ; crêtes -3,4, -3,3 et
  -3,2 dB. La batterie est à 3 dB environ sous le mélange.
- Relecture par un second agent, corrigé avant la sortie : Longueur ne raccourcissait pas le contretemps, deux notes doublées à moins de 3 ms
  claquaient, une longue queue restait sous le kit en revenant à « Du kit », Niveau n'agissait qu'au coup suivant.
- Limites : ces écarts sont ceux d'un son face à quatre morceaux, un rapprochement de famille. Un kick moyen perd ce qui change d'un coup à
  l'autre. La note du kick ne suit pas la tonalité. Techno et Techno roulante gardent le kick de leur kit (jusqu'à la 0.14.0).

## Une même hauteur partout (0.14.2, 02/01/2027)

Fx : « assure toi que tous les presets jouent à la même hauteur ! certaines basses sont trop aigues ».
- Mesuré au banc : 50 basses sur 61 avaient leur première couche à la note, les 11 autres (psy, techno) une octave dessous. Dix mélodies
  sonnaient une octave au-dessus des autres, quatre arpèges au-dessus, quatre en dessous, cinq nappes en dessous.
- `octaveDeVoix` (Sons.h) cale la première couche par voix, après `Accordage.h` ; la seconde suit du même écart. Un son ajouté s'y plie tout seul.
- Basses refaites ensuite avec `accorder.js` contre les mêmes médianes : 20 réglages repris (`poser_accords.py --tout`). En tekno, l'octave basse
  rapproche des morceaux (Mentalcore 4,1 puis 0,9 dB, Acidcore 7,3 puis 2,4) : ce qui était écrit ici, « la basse joue une octave au-dessus
  du kick », était faux. Lo-fi et Ambient restent loin (10 dB) : leurs morceaux jouent une basse plus haute que notre règle commune.
- Niveaux, puis équilibre refaits : basse et batterie à 0,8 dB ou moins de leur style, crête la plus haute à -0,8 dB au banc.
- Le son « Basse à contretemps » s'appelle « Basse qui rebondit », le preset « Psy groovy » perd « (offbeat) » : sa basse joue deux doubles.
- Un projet enregistré garde l'ancien son : recliquer le preset.

## Le top 200 (0.14.0, 01/01/2027)

Demande de Fx : « décortiquer ces morceaux et en tirer la meilleure bibliothèque de presets possible pour compost, humus, et canopée ».
Base : 278 morceaux, ses choix par style puis ses plus joués en DJ. Tout le calcul s'est fait sur son PC. Ici, seulement des médianes par
style (`outils/references.json`), sans titre ni artiste ; aucun son repris.

**La méthode.** `mesurer_morceaux.py` sépare basse, batterie, voix et reste, cale la grille, puis mesure l'équilibre, sept bandes et la place
de chaque double croche. `mesurer_espace.py` : queues, échos, largeur, pompe. `lire_mesures.py` et `comparer.py` : les médianes.
`mesurer_presets.py` passe les 61 presets, rendus au banc, dans les mêmes outils : on compare deux mesures faites pareil.

**Ce qu'on a trouvé, puis changé.**
- Les mélodies, nappes et accords étaient 5 à 8 dB trop forts presque partout : `Equilibre.h` refait (`peser.py`, puis `equilibrer.py`). Le
  reste vise les trois quarts de l'écart : les morceaux ont des passages sans mélodie, ici les huit voix jouent toujours.
- Le charley à contretemps était trop faible en psy, le clap trop fort. Les kicks de plusieurs kits lents étaient 3 à 6 demi-tons trop graves.
- `accorder.js` cherche six réglages de basse et neuf de batterie contre les médianes, sans s'éloigner du son de départ plus que nécessaire ;
  `poser_accords.py` écrit `src/Accordage.h` et laisse de côté ce qui ne rapproche pas assez. Écart moyen après : 2 dB ou moins le plus souvent.
- Le médium des kicks psy était trop chargé : neuf kicks trouvés par `kicks_par_style.py`, chacun un réglage commun aux quatre
  morceaux les plus réguliers de leur style. Ils sont courts, et laissent la basse jouer sur les doubles suivantes.
- Queues trop longues en Psychill et Chillgressive (4 s contre 1 s environ) : `canopee/Dosages.h`.

**Laissé tel quel.** Kick du Disco : celui de son kit, plus proche des morceaux que le kick house. Basses de Mentalcore, Acidcore et Tribe (reprises en 0.14.2). Basses de
Synthwave, Trip-hop et Lo-fi : déjà justes. Classique : pas de basse ni de batterie à comparer. Hip-hop, Dub et Dub techno : un ou deux
morceaux seulement, trop peu pour régler un son (Dub techno : les queues seules, elles étaient nettement trop longues). Les styles sans morceau (pop, jazz, blues, latin, metal, punk...) n'ont pas bougé.

**Limite.** La séparation range une partie de la basse dans la batterie, surtout la double qui suit le kick, et mange son aigu : au-dessus de
500 Hz, seul un gros écart compte. Techno : le kick reste le moins juste des neuf (5,8 dB d'écart moyen, contre 3 à 4 pour les autres).

## L'équilibre des huit voix (0.11.0, 31/12/2026)

- Constat, au banc d'essai : chaque son était au niveau de son rôle, mais 16 presets sur 61 dépassaient 0 dB (+2,3 au plus) et
  le niveau perçu allait de -20,4 à -12,2 LUFS. Après : crête la plus haute à -1,2 dB, de -20,4 à -14,7 LUFS, les presets
  prioritaires de -16,9 à -14,8. Ballades, ambient, jazz et classique ne sont pas remontés, exprès.
- `src/Equilibre.h` : une ligne par preset, une colonne par voix. Écrit par `outils/equilibrer.py <gains.json>`, qui ajoute à la table
  les écarts essayés avec `tools/banc/mesurer.js --gains`. `calibrer.py` n'y touche pas : il règle chaque son seul.
- Un réglage à part, et non le Niveau : pour les voix, Niveau passe avant les effets, le bouger changerait le grain du chêne.
  À zéro par défaut, donc un projet d'avant ne change pas.
- Règles : basse et grosse caisse au même poids sous 120 Hz en psytrance (masteringthemix.com, « How to balance kick and
  bass ») ; basse devant en dub et reggae (Sound On Sound, « Dub Mixing ») ; grosse caisse devant, nappe derrière en tekno (usage
  courant, sans source chiffrée).
- Hitech : la grosse caisse avait des crêtes hautes et peu de grave. Longueur 36 -> 50 %, Saturation du kit 20 -> 35 % : 3 dB de grave
  en plus sous la même crête, et 1 dB de plus au mélange. Un ton
  plus grave et 60 % de longueur donnaient encore 4 dB de grave : pas retenu, de peur qu'elle couvre la basse à 185 BPM (supposé, pas écouté).
- Relu par un second agent (31/12/2026), corrigé : Volume à 0 dB et Équilibre à +6 dB pouvaient dépasser 0 dBFS (à eux deux,
  jamais plus de 0 dB), l'info-bulle de Niveau, le test des colonnes.
- Acid n'est pas dans Compost, donc pas mesuré : équilibre à zéro.

## Les huit voix : comment c'est fait (0.7.0, 30/12/2026)

- Rôles ajoutés en fin d'énumération (4 Accords, 5 Arpège, 6 Contrechant, 7 Batterie, 8 FX). Un projet garde la valeur
  brute, donc rien ne bouge ; une automation du Rôle (valeur de 0 à 1) dessinée avant se décale, comme en 0.3.0.
- Accords, Arpège et Contrechant passent par le moteur de toujours (`src/moteur/`). Roseau, qui l'utilise, garde ses tests verts.
- Batterie et FX vivent dans `src/frappes/`, à part de `src/moteur/`, pour que Roseau n'en dépende pas.
- **Dépendance à Zomban** : `Batterie` et `Fx` incluent `plugins/drum-machine/src/moteur` (voix, kits, réverbe, écho) par
  son chemin (METHODE 4.1). Rien n'y est modifié. Écarté : un plugin de batterie de plus (Fx a déjà la Drum Machine, et
  Compost veut un Humus par voix) ; copier les sons (ils vieilliraient à part).
- `tests/empreintes_batterie.txt` : l'empreinte de chaque son de chaque kit. Un écart (1 dB, 1,5 dB de brillance, 15 % de
  longueur) s'écrit dans le résumé du run, sans bloquer. En prendre acte : `humus_frappes_tests --empreintes`, puis
  `outils/calibrer.py` si les niveaux ont bougé.
- Le kit se pèse hors du fil audio (`poserKit`), qui reçoit un pointeur atomique. Dans l'état : la valeur et son nom
  (`kit_nom`), pour survivre à un nouveau rangement des kits.
- En FX, CC 74, 1 et 71 sont la courbe de Compost et ne touchent pas aux macros.
- Niveaux : `src/NiveauxVoix.h` et `src/NiveauxFrappes.h`, écrits par `outils/calibrer.py` (`--roles fx` pour un seul rôle).
  Les motifs de Compost n'ont pas de piste FX : `Humus_demo son` joue alors sa propre phrase (`phraseFx`).
- Un clic sur un rôle entraîne le son du même preset ; une automation du rôle ne change pas le son.
- Relecture par un second agent (30/12/2026), corrigé : « Essayer » en FX ne s'arrêtait jamais (Inversé, Montée, Souffles,
  Balayage), une montée se perdait sous un Souffle fermé, changer de rôle ne la relâchait pas, la Saturation claquait en FX,
  un kit disparu donnait un kit au hasard, l'ancien kit pouvait jouer un coup au changement de preset, Hauteur et Niveau
  agissaient sans se voir. Laissé : la réverbe continue après CC 120.
- Compost n'envoie le CC 119 aux voix Batterie et FX qu'à partir de la 0.1.54 (PR 420). Avant, choisir leur son à la main.

## La plante : comment c'est fait (0.9.0, 31/12/2026)

- Demandes de Fx : « la DA est encore trop loin du thème biologique visé », une interface symétrique, et surtout pas
  d'images qui « font IA ». Trois maquettes dessinées ont été écartées pour cela ; une planche d'herbier scannée a
  convaincu tout de suite. Référence citée : Synplant 2, « plus moderne sans le côté métallique ».
- Sources : herbier du Smithsonian (National Museum of Natural History), domaine public (CC0). *Polypodium vulgare*
  NMNH-01595974, *Trifolium pratense* 02297864-000004, *Equisetum telmateia* 01399361, *Polygonatum orientale* 03964015,
  *Adiantum capillus-veneris* 03465021, *Vicia cracca* 02446097, *Rhinanthus groenlandicus* 03920766,
  *Taraxacum ceratophorum* 02171750.
- Ce qui est retouché : adhésifs effacés, planche détourée, une seule fronde de capillaire, tiges du trèfle rapprochées,
  trois rhinanthes réunies, hampe du pissenlit allongée. La graine, les racines et le bas de la tige sont les mêmes
  partout.
- La graine et les racines (0.10.1) : une vraie germination, *Hernandia nymphaeifolia*, plantule échouée sur une plage de
  Micronésie, NMNH-03808354 (CC0). La graine tient encore à la tige. La première, fabriquée dans la matière d'une foliole,
  a été refusée par Fx (« la graine diffère du reste, qui est très beau ») : ne plus rien fabriquer, chercher la planche.
  Deux radicelles retirées, racine principale raccourcie en pointe.
  Hors de la forme, clarté et numéro suivent le point le plus proche : sinon un liseré vert s'allume autour des racines.
- Chaque image de `plantes/` (640 x 1536) porte trois mesures par point : rouge = clarté, vert = numéro de partie, bleu = opacité.
  Numéros : feuilles de gauche 0 à 104, de droite 120 à 224 (huit par bande, de la pointe vers le bas, les valeurs
  entre deux fondent une paire dans l'autre), tige 240, collet 241 à 243 (du vert au bois), racines 244, graine 248.
- `Plante` : la planche est mise à la taille des points de l'écran une fois par taille de fenêtre, puis chaque image
  n'est qu'une lecture de table (partie, clarté) vers une couleur. Rien ne se redessine quand rien ne bouge.
  Seuls le feuillage et la graine se redessinent, pas les potards autour : 2,6 ms par image à 100 %, 8,8 ms à 200 %
  (mesuré ici, 30 images par seconde ; 7,6 et 21 ms avant ce découpage).
- Changer ou ajouter une plante : son PNG dans `plantes/`, une ligne dans `plugin.cmake`, une entrée dans `planteDuRole`.
- Le fil audio copie la sortie dans un anneau d'atomiques, seulement quand une fenêtre est ouverte. Le spectre (FFT de
  4096 points, 14 bandes de 40 Hz à 12 kHz, 3 dB de plus par octave) se calcule sur le fil de l'interface.
- « 50 % » et non « 50.0 % » : les potards retirent les zéros inutiles à l'affichage, le paramètre ne change pas.
- Écarts à la charte, sur la maquette validée par Fx : pas de cadres (`drawPanel`) mais des filets ; des potards de
  62 x 88 à 84 x 100, sous le minimum de 68 x 96 ; les six teintes de la plante sont dans `Plante.cpp`. À écrire dans
  « Habillage vegetal » de `docs/HABILLAGE.md` quand Compost passera au même habillage.

## Canopée : comment c'est fait (0.10.0, 31/12/2026)

- `src/canopee/` : C++ pur, ne dépend que de `libs/droz_dsp`. Le futur plugin seul le prendra par son chemin, avec les
  mêmes identifiants de réglages. `Briques.h` (ligne à retard, fondu marche-arrêt, demi-bande, écorces), `Arbres.h` (un
  arbre par effet), `Canopee.h` (la chaîne, la pompe, `Role` dans l'ordre de Compost).
- `regler` tous les 64 échantillons, avec le mouvement ; `transport` et `kick` au début du bloc ; `rendre` sur place.
- La fréquence vient de `prepareToPlay` (`frequence`), pas de `getSampleRate()` : zéro chez un hôte qui ne l'a pas posée,
  et alors le kick partait à une date « non finie ».
- Boson : même événement `frappe` (note 36) que le Drum Sequencer, avec `Source::compost`. Pas de second protocole.
- Sans son à traiter les effets dorment, la pompe aussi : son point à l'écran ne bouge que si le Humus sonne.
- Essayé et abandonné : un passe-haut à un pôle à l'entrée du séquoia (la basse y entrait à -7 dB ; 12 dB par octave : -23 dB).

### Les effets des presets

`src/Effets.h`, une branche par style. Ce qui vient d'une source :

- Dub, reggae : croche pointée, aigus et graves coupés, saturation dans l'écho (Attack Magazine, « Creating Dub Delays With
  Standard Plugins ») ; réverbe à ressort et retours joués (MusicRadar, « 25 dub tips »).
- Dub techno : croche pointée sur les accords, réverbe, compresseur calé sur le kick (Attack Magazine, « Basic Channel Style Dub Techno »).
- Ambient et psychill : longue réverbe dont le bas est coupé, délai calé au tempo à l'aigu adouci (Sound On Sound, « Sound Design For Ambient Music »).
- Post-rock : saturation, puis délais, puis réverbe ; réverbe sombre, long recul (Guitar World, guide de la guitare ambient).
- Le reste (psytrance, tekno, synthwave, disco, trip-hop...) : usage courant, sans source chiffrée. À juger à l'oreille.

Neuf sons imitaient un écho pointé ou une pompe par une Onde sur le Souffle (Écho de dub, Lead qui s'ouvre, Sirène mentale,
Accord en écho, et les cinq nappes ci-dessus dans la fiche) : lien retiré, le saule ou la pompe le remplace, niveau remesuré.
Les nappes « Accord dub » gardent le leur : sur un accord tenu, c'est lui qui fait le rythme. Un projet qui a déjà un de
ces sons ne change pas.

Mesuré sur les motifs de Compost, avec et sans effets (`Humus_demo son ... 1 effets`) : le niveau perçu reste à 3 dB près.
Le calibrage des sons se mesure toujours sans effets.

### Relecture par un second agent (31/12/2026)

Rien de bloquant. Corrigé : un kick revenait à chaque tour de boucle ; le Recul grésillait en bougeant ; le CC 7 passait
avant le chêne ; deux rendus de la même instance différaient ; un Humus Batterie sans Compost bloquait Cosmogony ; durée du
séquoia fausse dans la fiche ; queue annoncée trop courte. Laissé, écrit dans la fiche : un projet d'avant garde son son en
changeant de rôle, puisque son preset est « (modifié) ».

## Relecture par un second agent, écran végétal (31/12/2026)

- Rien de bloquant. Corrigé : la plante restait allumée quand l'hôte n'appelle plus le plugin (elle s'éteint après un
  tiers de seconde sans son nouveau) ; les messages du pied parlaient d'un cadre « Liens » qui n'existe plus ; le trait du
  rôle suivait le bouton et non le rôle ; la fiche décrivait encore les anciens cadres.
- Laissé : taper « 2k » dans Coupure donne 20 Hz (déjà vrai avant), il faut taper 2000.
