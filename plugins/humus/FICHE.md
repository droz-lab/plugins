# Fiche : Humus

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Une ligne "A REMPLIR" encore presente = fiche incomplete. Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

## Intention

Un synthé qui tient chaque rôle de Compost (basse, accords, arpège, mélodie, nappe, contrechant, batterie, FX), aussi complet que les grands mais léger, et dont chaque réglage porte un nom qui dit ce qu'on va entendre.
Pour composer et jouer en live, par quelqu'un qui ne connaît pas le vocabulaire du sound design. La 0.10.0 ajoute
Canopée, les effets, un arbre par effet : chêne (saturation), tremble (chœur, trémolo, phaser), saule (délai), séquoia
(réverbe), et une pompe qui suit le kick de Compost, ou celui de l'univers de Cosmogony quand Compost n'est pas là. La version 0.9.0 change
l'écran, pas le son : une vraie plante au centre, différente pour chaque rôle, les réglages en miroir autour d'elle, l'habillage végétal commun avec Compost. La 0.7.0
a donné à Humus les huit voix de Compost, à la demande de Fx (30/12/2026) : un Humus par piste, et tout le morceau sonne.
Les presets sont ceux de Compost : ses 61 presets principaux, mêmes noms, même rangement, et Acid en plus.
Chacun a huit sons, un par voix. La batterie joue les kits de la Droz Drum Machine de Zomban, les FX sont fabriqués ici. Quand Compost change de preset, pour tout le morceau ou pour une seule
voix, chaque Humus prend tout seul le son de son rôle ; un cadenas le retient. Pour que le rock, le metal et le punk
sonnent comme des guitares, un réglage Baffle s'ajoute après la saturation. À la
main, une grille les montre tous d'un coup. Le reste est celui du palier 3, le mouvement : trois Ondes calées au tempo et la pression du clavier, que l'on glisse sur un
réglage pour le faire bouger ; un anneau montre de combien, et l'écran, au centre, bouge avec le son. Elle doit
tenir une basse qui ondule à la croche, une nappe qui s'ouvre sur deux mesures et une mélodie qui vibre, calées sur
le morceau. Le reste est celui du palier 2 (deux couches à moteur interchangeable, grave, bruit, deux filtres avec
routage, rôles Basse, Mélodie et Nappe, huit macros que Compost pilote) sur un seul écran, sans onglet ni liste
déroulante. On s'arrête là : pas de mouvement différent pour chaque note d'un accord, pas d'enveloppe en plus,
pas d'import ni d'éditeur de table.

Plan complet, décisions de Fx et paliers 0 à 8 : `NOTES.md`.

## References d'ecoute

- Hive (u-he) : on prend la légèreté, un son large pour peu de calcul. On ne prend pas sa façade en jargon.
- Serum 2 et Vital : on prend l'ampleur (plusieurs moteurs, deux filtres, modulation glissée avec retour visuel).
  On ne prend pas le patch vide comme seul départ ni le nombre de réglages visibles à la fois.
- Plaits (Mutable Instruments) : on prend le principe du macro-oscillateur, des moteurs différents derrière les mêmes
  réglages. On ne prend pas ses trois noms abstraits.
- Acid V (Arturia) : la cible du palier 1 pour le filtre qui sature, le glissé et l'accent. On ne prend pas son
  séquenceur : les notes viennent de Compost ou du clavier.
- Esthétiques visées par Fx : acid / 303, tekno (mentalcore, acidcore, pumping tribe), psytrance, trance, funk,
  disco, synthwave.

## Signal

- Entrée : notes MIDI, molette de hauteur, pression du clavier (aftertouch de canal), CC 1, 7, 11, 71, 74 (les
  macros), CC 119 (le preset choisi par Compost), CC 120, 121 et 123, tempo et position de l'hôte. Pas d'entrée audio.
- Rôles Basse, Mélodie et Contrechant : une seule note à la fois, la dernière jouée ; quand on la relâche, on revient à
  la note encore tenue. Rôles Accords, Arpège, Nappe et Libre : huit notes en accord.
- Rôles Batterie et FX : un son à part par note, voir plus bas. Le reste de cette partie décrit les autres rôles.
- Chaque voix a quatre sources :
  - Couche A et couche B, le même jeu de réglages pour chacune (Moteur, Forme, Épaisseur, Niveau, Octave, Accord,
    Fin). La couche B est à zéro par défaut. Huit moteurs :
    - Analogique : dent de scie, carré, impulsion, en continu par Forme.
    - Table Harmoniques, Table Voyelles, Table Résonance, Table Creuse : quatre tables d'ondes d'usine de huit
      ondes chacune, Forme passe de l'une à l'autre en fondu. Harmoniques : du son pur à la dent de scie pleine.
      Voyelles : ou, o, a, è, é, i, u, eu. Résonance : un pic qui monte dans les harmoniques (comme un filtre qui
      siffle). Creuse : une harmonique sur deux, sur trois, sur quatre... (boisé, puis orgue, puis verre).
    - FM douce (1:1), FM creuse (2:1), FM cloche (3,5:1) : un son pur dont la hauteur est secouée par un autre.
      Forme règle de combien : du son pur au son très riche. Le geste l'anime : la note part riche et s'adoucit.
    - Épaisseur, pour tous les moteurs : un seul oscillateur à zéro, puis sept, désaccordés et étalés gauche-droite.
  - Grave : un son pur ou un carré, une ou deux octaves sous la note, au centre.
  - Bruit : un souffle, de sombre à clair, large.
- Deux filtres, les mêmes types pour chacun (échelle 24 dB qui sature, variables d'état 12 dB : passe-bas,
  passe-bande, passe-haut), chacun avec sa coupure, sa résonance, son balayage et son suivi. Routage :
  - Filtre 1 seul (défaut) : tout passe dans le filtre 1.
  - En série : tout passe dans le filtre 1, puis dans le filtre 2.
  - En parallèle : tout passe dans les deux, on additionne (3 dB plus bas, pour garder le niveau).
  - Séparés : couche A et grave dans le filtre 1, couche B et bruit dans le filtre 2.
- Deux enveloppes par voix, niveau et timbre (filtres et FM), dessinées par le Geste et étirées par Durée.
- Gestes : Frappé (part d'un coup, s'éteint seul), Pincé (part d'un coup, résonne longtemps), Soufflé (monte en
  douceur, tient), Frotté (monte lentement, tient plein), Tenu (plein tant que la note est tenue, seul le filtre
  retombe : le geste de l'acid).
- Hauteur : glissé d'une note à l'autre. Glissé à zéro : chaque note repart. Sinon, en « Notes liées », deux notes
  qui se chevauchent glissent sans réattaquer (le slide d'une 303, en Basse et en Mélodie seulement) ; en
  « Toujours », toute note glisse depuis la précédente. La molette de hauteur déplace toutes les notes, de ±2 demi-tons par défaut ; Compost règle cette
  étendue (RPN 0) avant de s'en servir.
- Accent : une note de vélocité 100 ou plus est accentuée. Elle sort plus fort, ouvre plus le filtre et le referme
  plus vite.
- Départ d'onde : remis à zéro (chaque note a la même attaque, pour une basse) ou libre (tirage semé).
- Vol de voix : la voix reprise s'éteint en 4 ms pendant que la nouvelle note part sur une voix neuve. Pas de clic,
  pas de retard.
- Somme des voix (milieu et côtés) -> place du rôle : en Basse, les côtés sont coupés sous 150 Hz (le grave reste
  au centre) ; en Accords, Arpège, Mélodie, Nappe et Contrechant, tout est coupé sous 100 Hz (le bas reste à la basse et au kick) ; en Libre,
  rien -> saturation (tangente hyperbolique, niveau compensé) -> Souffle et volume -> sortie stéréo.
- Macros : huit réglages fixes, les mêmes quel que soit le son. Cinq suivent un message de Compost (CC 1, 11, 74,
  71, 7). Le potard donne la valeur, le message la baisse : à 127 (ce que Compost envoie au repos et à l'arrêt), le
  son est celui du potard. CC 121 ou une reprise remet tout à 127.
- En dessous de 70 kHz, tout le moteur tourne à deux fois la fréquence de l'hôte, puis un filtre demi-bande ramène
  le son : le repliement des oscillateurs, du filtre et de la saturation tombe hors de l'audible.
- Le mouvement. Quatre sources : Onde 1, Onde 2, Onde 3 et Pression. Huit liens au plus ; un lien dit « cette
  source fait bouger ce réglage, de tant ». Le réglage bouge autour de la position de son potard, d'une part de sa
  course : la Dose du lien (de -100 à +100 %, négative = à l'envers), multipliée par la macro Mouvement. Plusieurs
  liens sur un même réglage s'additionnent. Le réglage déplacé reste dans la course de son potard ;
  un message de Compost s'applique après (CC 11 à zéro reste un silence).
  - Une Onde va et vient entre -1 et +1 : Sinus (aller-retour doux), Rampe (monte puis retombe d'un coup), Carré
    (haut, bas), Hasard (une valeur tirée à chaque tour, tenue), Dérive (une valeur tirée à chaque tour, rejointe
    en douceur). Le tirage est semé : même position dans le morceau, même valeur.
  - Calage « Tempo » (défaut) : un tour dure une valeur de note, de 8 mesures à la triple croche (une mesure = quatre
    noires). Calage « Libre » : un tour dure de 0,02 à 40 Hz, sans lien au tempo.
  - Départ « Continu » (défaut) : l'Onde tourne sans s'occuper des notes. Calée au tempo et l'hôte en lecture, elle
    suit la position du morceau : le début d'un tour tombe sur le début de la mesure, et une boucle ou un saut la
    recale. À l'arrêt, ou sans position donnée par l'hôte, elle continue seule au tempo connu (120 sans tempo).
    Départ « À la note » : l'Onde repart de zéro à chaque note qui démarre (pas sur une note liée) ; Hasard et
    Dérive tirent alors une nouvelle valeur à chaque note.
  - Pression : de 0 à 1, la pression du clavier après l'attaque (aftertouch de canal), lissée.
  - Une source est la même pour toutes les notes : un accord bouge d'un seul geste. Sa sortie est adoucie sur 2 ms
    (20 ms pour la Pression) : un Carré ou un saut de position ne claque pas.
  - Réglages qui peuvent bouger : Forme, Épaisseur, Niveau, Accord et Fin de chaque couche, Grave, Bruit, Couleur du
    bruit, Coupure, Résonance, Balayage et Suivi de chaque filtre, Hauteur, Saturation, et les macros Énergie,
    Souffle, Éclat, Timbre, Épaisseur et Espace ; et dans les effets, les doses des quatre arbres et les Retours du saule. Pas la Durée, le Glissé, l'Accent, le Volume ni la macro Mouvement.
- Rôle Batterie (`src/frappes/`). Les voix, les kits, la réverbe et l'écho sont ceux de la Droz Drum Machine
  (`plugins/drum-machine/src/moteur`), utilisés par leur chemin, pas copiés : quand Zomban change un son, Humus change
  aussi. Notes de Compost (General MIDI) : 36 kick, 37 rim, 38 caisse, 39 clap, 42, 44 et 46 charleys, 45 et 50 toms,
  49 crash, 51 ride. Une note sans son dans le kit ne fait rien. Un charley fermé coupe l'ouvert. Le kit vient avec le
  preset ; au départ, il sonne comme dans la Drum Machine, au niveau près.
- Le kick de teuf, en Batterie (`src/frappes/KickTek.h`, demande de Fx du 31/12/2026 : « refaire toutes les saveurs des kicks de
  mentalcore/acidcore/tekno/tribe »). Dans ces styles, la grosse caisse et la basse sont un seul bloc, un par temps. Douze saveurs, à la
  place du kick du kit, sur la même note 36 ; les autres pièces restent celles du kit.
  - Un oscillateur dont la hauteur plonge, puis tient sa note (de 41 à 65 Hz selon la saveur). Trois bosses de volume : la frappe, la queue et
    une basse à contretemps, plus ou moins forte selon la saveur (nette dans Rebond, Roule, Rebond sale, Plongeon et Plongeon riche). Elles attaquent une première saturation, un filtre qui se referme, une seconde saturation : le timbre
    vient de là. Un clic, un peu de souffle et une note pure s'ajoutent.
  - Queue et contretemps se comptent en temps : ils suivent le tempo de l'hôte (120 sans tempo). Un coup coupe le précédent en 3 ms.
    Le contretemps est dans le kick : il tombe entre deux temps, sans note de plus.
  - Les réglages de la pièce Kick et les macros gardent leur sens. Saturation pousse plus fort, Épaisseur ajoute la note pure, Éclat et
    Couleur ouvrent ou ferment les filtres, Longueur et Durée allongent la queue.
  - Au centre, sec. Avec une saveur, un genou retient la batterie sous 0 dB. Le même coup à chaque frappe, comme une boucle.
  - Les notes fantômes de la grosse caisse restent celles du kit. La pompe et Boson voient le kick comme avant.
  - Depuis la 0.14.0, neuf saveurs de plus, courtes et sans basse : une par style psy, techno et house. Leur preset arrive avec elles.
  - Chaque saveur vient d'une mesure faite chez Fx, sur ses morceaux : un réglage commun à quatre morceaux d'une même famille. Aucun
    audio dans le dépôt, aucun échantillon.
- Rôle FX : les frappes de transition de Compost, fabriquées par synthèse. Notes 36 Impact, 37 Coup inversé,
  38 Roulement, 39 Montée, 40 Bruit montant, 41 Bruit descendant, 42 Écho, 44 Descente 808, 45 Balayage, et les mêmes à
  chaque octave. Un clic sur « Essayer » joue l'effet en entier, il finit seul. La note 43 (Coupure) ne sonne pas : ce sont les autres voix qui se taisent. Montée, Roulement et Bruit
  suivent la courbe que Compost envoie (CC 74, 1 ou 71) ; sans courbe, ils comptent les temps au tempo de l'hôte.
- Macros en Batterie et en FX : Énergie (force des coups et leur mordant), Souffle (niveau), Éclat (sombre à clair), Timbre
  (accorde tout, d'une quinte environ de chaque côté), Épaisseur (grave et densité), Espace (largeur, réverbe et écho),
  Volume, plus Durée, Saturation, Accent. Elles suivent les mêmes messages de Compost, sauf en FX où CC 74, 1 et 71 sont
  la courbe. Le mouvement (Ondes, Pression) agit sur toutes les macros et sur la Saturation.
- Les sons d'usine (`src/Sons.h`, `src/SonsVoix.h`). Un son porte tous les réglages du timbre et du mouvement, avec les macros Mouvement
  et Espace. Il ne touche ni au Rôle, ni au Volume, ni au cadenas, ni aux macros Énergie, Souffle, Éclat, Timbre et
  Épaisseur : ce sont celles qu'on joue ou que Compost pilote. Il se range dans un preset et un
  rôle. Les 61 presets principaux de Compost, numéros stables à vie (le champ `numero` de son `repertoire.json`, les plus
  récents à la fin), puis Acid, que Compost ne connaît pas et qui se choisit à la main. Un preset a un son
  pour chacune des huit voix : 496 sons.
- Tous les sons d'un rôle sortent au même niveau perçu (basse -24, mélodie -19,5, nappe -20,5, accords et contrechant -21, arpège -21,5, batterie -21, FX -20 LUFS sur un motif de
  Compost, et sur un accord tenu pour les nappes, à 3 dB près), par leur réglage Niveau : il agit après la saturation, qui ne change pas.
- L'équilibre des huit voix : au même niveau, elles ne tiennent pas toutes ensemble. Chaque preset pose donc en plus, voix par
  voix, un Équilibre, tout au bout, après les effets : le timbre ne bouge pas. Mesuré les huit ensemble avec le vrai Compost
  (34 s par preset) : aucun preset ne dépasse 0 dB (crête la plus haute : -0,6 dB), basse et grosse caisse pèsent pareil dans
  le grave en psytrance, la grosse caisse passe devant et la nappe derrière en tekno, la basse passe devant en dub. En Chillgressive, Psy progressive, Psy groovy,
  Forest, Dark psy, Hitech, Mentalcore, Acidcore et Tribe, les voix mélodiques sont en retrait, comme dans les morceaux de référence de Fx.
- Baffle : le haut-parleur d'un ampli, après la saturation. Il retire ce qui est sous 80 Hz et au-dessus de 4 kHz
  (24 dB par octave en haut), avec une bosse à 2,5 kHz. À zéro, il n'est pas calculé.
- Le lien avec Compost : CC 119, sur n'importe quel canal. Valeur 21 à 81 : 20 + le numéro du preset. Valeur 1 à 15 :
  l'esthétique qu'envoyait Compost 0.1.52, elle désigne le preset qui a remplacé son jeu (16 : Acid). Humus pose le son
  de ce preset pour son rôle, si le cadenas est ouvert et si le preset est nouveau. Le même preset renvoyé (à chaque
  départ de lecture) ne fait rien : les retouches restent.
- Les variantes : pour Psy groovy, Mentalcore, Acidcore et Tribe, chaque rôle a deux à cinq sons, 57 de plus en tout (`src/SonsVariantes.h`), chacun taillé
  pour un motif de Compost. La 1 est le son d'origine. Compost dit laquelle par le CC 118, qui accompagne le CC 119 dans un ordre quelconque ;
  un numéro inconnu donne le son d'origine. À la main : recliquer sur le preset choisi dans la grille passe au son suivant, la case et l'en-tête disent
  « 2/5 ». Leur niveau vise celui du son d'origine, mesuré sur la phrase qu'elles jouent (`outils/calibrer.py --variantes`).
- Changement de son : la sortie s'efface en 5 ms, le son change, la sortie revient, en un dixième de seconde environ.
  Une note tenue continue avec le nouveau son. L'effacement ne dure jamais plus de 0,15 s, même si l'hôte est figé.
- Les effets : Canopée (`src/canopee/`, en C++ pur, écrit pour devenir aussi un plugin seul). Ils passent après tout le
  son du rôle, batterie et FX compris, et avant le Volume et le CC 7 (le Niveau du son, lui, passe avant pour les voix) :
  son -> chêne -> tremble -> son direct, qui nourrit le saule et le séquoia ; la moitié du saule entre aussi dans le séquoia.
  - Chêne, la saturation. Trois écorces : chaude (arrondit), dure (écrase), repliée (l'onde se replie). La dose pousse
    de 0 à 30 dB, le niveau est rattrapé. Pas de repliement audible (double fréquence et antidérivée).
  - Tremble, ce qui bouge. Chœur (trois voix par côté), trémolo (calé sur le tempo et la position), phaser (six étages).
    Le grave ne bouge pas, sauf en trémolo.
  - Saule, le délai, toujours calé au tempo. Ping-pong, stéréo, ou bande : les répétitions s'usent, saturent un peu, et
    la hauteur glisse quand le temps change. La dose règle ce qui entre : la baisser laisse finir les répétitions.
  - Séquoia, la réverbe. De 0,5 à 11 secondes environ (2 à mi-course), avec un recul (silence avant la queue) de 0 à 200 ms.
  - Le rôle décide de ce qui entre dans le saule et le séquoia : le grave reste sec, plus haut pour la basse et la batterie.
  - La macro Espace multiplie les deux : 0 % aucune queue, 50 % les doses telles quelles, 100 % le double.
- La pompe : le son baisse au coup de kick puis remonte, avec la courbe du ducking de Compost, ((1 - t / retour)²).
  - Elle baisse les queues seules, ou tout le son. En Batterie, jamais les coups eux-mêmes.
  - Le kick arrive par Boson (`libs/droz_live`), lu tel quel. Un Humus en Batterie y publie ses kicks
    pendant la lecture, au nom de Compost si Compost a envoyé son preset ; le Droz Drum Sequencer y publie déjà les siens. Compost passe devant : tant qu'un de ses kicks
    date de moins de huit secondes, celui du Drum Sequencer ne compte pas.
  - « Temps » : à chaque temps de la mesure, sans avoir besoin d'un kick. Les nappes de House, Chillgressive, Psy
    progressive, Full-on et Tribe arrivent ainsi : elles pompaient déjà à la noire par une Onde, que la pompe remplace.
  - Un saut, une boucle ou un départ de lecture oublie les kicks passés.
- Cosmogony : pendant une montée et la respiration qui la suit, le saule et le séquoia s'ouvrent peu à peu, jusqu'au
  double, et reviennent à l'impact. Pas si Compost est là (kick récent, ou preset reçu depuis l'ouverture du projet).
- Chaque son d'usine a ses effets (`src/Effets.h`), dosés par style et par voix. La basse n'a jamais de queue.
- Les notes et les messages partent à l'échantillon près, quelle que soit la taille du bloc. Latence annoncée nulle.

## Reglages en facade

Un seul écran, sans onglet ni liste déroulante, en miroir autour d'une plante (demandes de Fx, 30 et 31/12/2026) : un
imaginaire végétal, sans image qui « fait IA » ni métal. Fond vert très sombre, aucun cadre, des filets fins. Tout se
lit de haut en bas, dans le sens du signal :

- en haut, les rôles, d'un bord à l'autre. Le trait sous chacun a la couleur de sa voix dans Compost ;
- colonne de gauche : Couche A, le grave et la Hauteur, Filtre 1, Geste, Ondes 1 et 2 ;
- colonne de droite, en miroir : Couche B, le bruit et le glissé, Filtre 2, Routage, Onde 3 et Pression ;
- autour des feuilles, les huit macros : le geste à gauche, l'ampleur à droite ;
- aux deux bords, les effets, à la hauteur des rangées d'à côté : Chêne, Tremble et Pompe à gauche, Saule et Séquoia à droite, avec l'Équilibre dessous ;
- autour de la tige, le jeu (Durée, Accent, Glissé, Saturation, Baffle, Niveau), puis les huit liens.

Les potards sont en miroir d'un côté à l'autre. Les rangées de boutons gardent le même ordre des deux côtés, pour ne
pas avoir à relire. Un choix allumé est vert ; l'orange ne montre que ce qui sonne en ce moment.

La plante est l'analyseur : une vraie plante, prise sur une planche d'herbier. Le grave est en bas du feuillage, l'aigu à
la pointe (quatorze bandes ; sur la fougère, une par paire de folioles) ; le côté gauche écoute la voie gauche, le droit
la voie droite. Une feuille s'éclaire quand sa bande sonne. La graine, en bas, passe à l'orange à chaque note. Graine
et racines viennent d'une vraie germination, la même sous toutes les plantes : une fougère n'a pas de graine, c'est une
licence voulue.

Chaque rôle a sa plante, qui dit ce qu'il fait :

- Basse : Polypode commun, une fougère de sous-bois, ancrée au sol.
- Accords : Trèfle des prés, trois folioles par feuille, comme une triade.
- Arpège : Grande prêle, un étage de rameaux après l'autre.
- Mélodie : Sceau de Salomon, une seule tige qui dessine une courbe.
- Nappe : Capillaire, un feuillage fin qui remplit l'espace.
- Contrechant : Vesce à épis, une grimpante : elle s'appuie sur une autre.
- Batterie : Rhinanthe, ses graines mûres sonnent dans leur capsule.
- FX : Pissenlit, ses graines partent au vent.
- Libre : La graine et ses racines, une pousse, rien de plus : pas d'analyseur.

En Batterie et en FX, le même écran : les huit pièces prennent la place des couches et des filtres, quatre de chaque
côté. Le nom de la pièce est un bouton : un clic la fait sonner, et son point passe à l'orange à chaque frappe.
Hauteur prend la place de Glissé. Geste, Routage et Baffle, sans effet pour ces rôles, sont estompés.

Faire bouger un réglage : on attrape une source (Onde 1, 2, 3 ou Pression) et on la lâche sur un potard. Un lien se
crée, à +25 %. Le potard porte alors un anneau, avec le numéro de la source au bout (P pour la Pression), qui montre
jusqu'où le réglage va, et un point qui montre où il est. Les liens se lisent de part et d'autre de la tige : pour
chacun le numéro de sa source, son réglage, un curseur pour la Dose et une croix pour le retirer. Les places qui
restent sont marquées « libre ».

À côté du nom de chaque couche, son onde ; à côté du nom de chaque filtre, sa courbe avec, en voile, ce que le rôle
laisse à la basse. Tout y bouge avec le mouvement, tel que le son bouge.
Le moteur d'une couche se choisit sur deux lignes, la famille (Analogique, Table, FM) puis la table ou la couleur de
FM ; les deux lignes règlent le même paramètre. Les réglages du filtre 2 sont estompés tant que le routage est
« Filtre 1 ».

Dans l'en-tête, autour du nom Humus, le son :

- Le nom du preset, suivi de « (modifié) » dès qu'un réglage a bougé, ou « Choisir un preset ». Un clic ouvre la grille, posée
  sur le haut de la fenêtre : une colonne par famille de Compost (deux pour l'électronique, coupée à 135 BPM), du plus lent au plus rapide, une case par preset (son nom, son tempo), avec le nom du son pour le rôle en
  cours. Elle reste ouverte pendant qu'on essaie ; un second clic sur le nom, ou Fermer, la referme.
- Les deux flèches : le preset précédent (plus lent), le suivant (plus rapide), pour le même rôle.
- Avant : rend le son précédent avec ses retouches. Un second clic revient, pour comparer.
- `cadenas`, Cadenas : Ouvert, Fermé (Ouvert). Fermé (bouton allumé), le son reste quand Compost change de preset ou quand on
  change de rôle. La grille et les flèches marchent toujours : c'est un choix à la main. Pas d'automation.

Quand Compost change le son, le pied de la fenêtre dit quel preset et quel son sont arrivés.

Les huit macros :

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| m_energie | Énergie | 0 à 100 % | 100 % | De joué doucement à joué fort : le son sort plus fort, sature plus, et le filtre s'ouvre plus à chaque note. Suit CC 1 (molette de modulation). |
| m_souffle | Souffle | 0 à 100 % | 100 % | Comme le souffle dans un instrument à vent : à zéro, silence ; en montant, le son arrive et s'éclaircit. Suit CC 11. |
| m_eclat | Éclat | 0 à 100 % | 50 % | Du sourd au brillant : les deux filtres se ferment à gauche, s'ouvrent à droite (quatre octaves de chaque côté). Au milieu, le son tel qu'il est réglé. Suit CC 74. |
| m_timbre | Timbre | 0 à 100 % | 50 % | Déplace la Forme des deux couches : autre onde de la table, autre couleur. Au milieu, le son tel qu'il est réglé. Suit CC 71. |
| m_epaisseur | Épaisseur | 0 à 100 % | 0 % | Ajoute de l'épaisseur aux deux couches : le son s'élargit et bat. |
| m_mouvement | Mouvement | 0 à 100 % | 100 % | La dose générale du mouvement : à zéro le son est immobile, à 100 % chaque lien bouge de toute sa Dose. Sans lien, il ne fait rien. |
| m_espace | Espace | 0 à 100 % | 50 % | La largeur : à zéro tout est au centre, à 100 % les côtés sont deux fois plus présents. Dose aussi le saule et le séquoia. |
| volume | Volume | -60 à 0 dB | -6 dB | Le niveau de sortie. Tout en bas : silence. Suit CC 7. |

Les groupes (identifiant, nom, choix ou plage, valeur par défaut en premier ou entre parenthèses). Les boutons portent
parfois un nom plus court que le choix (Échelle, Bande, Liées, Zéro, -1 oct., Filtre 1), et une rangée un libellé plus court que son réglage (Grave et Son pour
l'octave et la forme du grave, Glisser, Départ) ; l'info-bulle donne le nom entier.

« Couche A » à gauche et « Couche B » à droite, les mêmes réglages avec le préfixe `a_` ou `b_` :

- `a_moteur`, `b_moteur`, Moteur : Analogique, Table Harmoniques, Table Voyelles, Table Résonance, Table Creuse,
  FM douce, FM creuse, FM cloche.
- `a_forme`, `b_forme`, Forme : 0 à 100 % (0). Analogique : de la dent de scie au carré à 50 %, puis à l'impulsion
  fine. Table : d'une onde à l'autre. FM : du son pur au son très riche.
- `a_epaisseur`, `b_epaisseur`, Épaisseur : 0 à 100 % (0). Un oscillateur, puis sept qui se désaccordent.
- `a_niveau`, `b_niveau`, Niveau : 0 à 100 % (A : 100, B : 0). À zéro la couche est éteinte et ne coûte rien.
- `a_octave`, `b_octave`, Octave : -2, -1, 0, +1, +2 (0).
- `a_accord`, `b_accord`, Accord : -12 à +12 demi-tons (0). Une quinte au-dessus, une tierce...
- `a_fin`, `b_fin`, Fin : -50 à +50 centièmes (0). Un léger décalage entre les deux couches les fait battre.

Sous les couches, le grave et la Hauteur à gauche, le bruit à droite :

- `grave`, Grave : 0 à 100 % (0). Le niveau du son grave ajouté sous la note.
- `grave_octave`, Octave du grave : Une octave dessous, Deux octaves dessous.
- `grave_forme`, Forme du grave : Son pur, Carré.
- `bruit`, Bruit : 0 à 100 % (0). Le niveau du souffle.
- `bruit_couleur`, Couleur du bruit : 0 à 100 % (50). Sombre à gauche (un grondement), clair à droite (un chuintement).
- `hauteur`, Hauteur : -12 à +12 demi-tons (0), en continu. Décale tout le son. Sert surtout de cible au mouvement :
  un vibrato (une Onde rapide, une petite Dose), une chute ou une montée (une Rampe, une grande Dose).

« Filtre 1 » à gauche et « Filtre 2 » à droite, préfixe `f1_` ou `f2_` :

- `f1_type`, `f2_type`, Filtre : Échelle 24 dB, Passe-bas 12 dB, Passe-bande, Passe-haut (filtre 2 : Passe-bas 12 dB).
  L'échelle sature et grogne, les trois autres restent propres.
- `f1_coupure`, `f2_coupure`, Coupure : 20 Hz à 20 kHz (300 Hz ; filtre 2 : 2 kHz). Le son s'ouvre ou se ferme.
- `f1_resonance`, `f2_resonance`, Résonance : 0 à 100 % (25). Le filtre chante à sa coupure. Tout en haut, le filtre
  en échelle siffle seul.
- `f1_env`, `f2_env`, Balayage : 0 à 100 % (55 ; filtre 2 : 0). De combien le filtre s'ouvre à chaque note avant de
  retomber.
- `f1_suivi`, `f2_suivi`, Suivi : 0 à 100 % (50). Le filtre s'ouvre avec la hauteur de la note.
- `routage`, Routage (sous le filtre 2) : Filtre 1 seul, En série, En parallèle, Séparés. Voir Signal.

Le rôle, le geste et le jeu :

- `role`, Rôle (tout en haut, d'un bord à l'autre) : Basse, Libre, Mélodie, Nappe, Accords, Arpège, Contrechant,
  Batterie, FX (montrés dans l'ordre de Compost : Basse, Accords, Arpège, Mélodie, Nappe, Contrechant, Batterie, FX, puis
  Libre). Voir Signal.
- `geste`, Geste (sous le filtre 1) : Frappé, Pincé, Soufflé, Frotté, Tenu. La façon dont la note naît et s'éteint.
- `duree`, Durée : 0 à 100 % (50). Étire le geste, de 8 fois plus court à 8 fois plus long.
- `saturation`, Saturation : 0 à 100 % (20). Du propre au tordu, à niveau à peu près égal.
- `baffle`, Baffle : 0 à 100 % (0). Le haut-parleur d'un ampli : retire le sifflant et l'extrême grave. Avec beaucoup de
  saturation, une scie devient une guitare.
- `glisse`, Glissé : 0 à 1000 ms (0). Le temps pour passer d'une note à la suivante.
- `niveau_son`, Niveau : -24 à +6 dB (0). Le niveau propre au son, après la saturation. Le Volume, lui, appartient au morceau.
- `equilibre`, Équilibre : -12 à +6 dB (0). La place de la voix parmi les huit du preset, après les effets. Au bas de la colonne de droite.
- `glisse_mode`, Quand glisser (à côté du bruit) : Notes liées, Toujours. Voir Signal.
- `accent`, Accent : 0 à 100 % (50). La force des notes accentuées (vélocité 100 et plus).
- `a_phase`, Départ d'onde (à côté du bruit) : Remis à zéro, Libre. Voir Signal.

Les huit pièces (rôles Batterie et FX), préfixes `p1_` à `p8_`. En Batterie : Kick, Caisse, Clap, Rim, Charleys,
Toms, Ride, Crash. En FX : Impact, Inversé, Roulement, Montée, Souffles, Écho, Descente, Balayage. Les mêmes quatre :

- `p1_hauteur`, Hauteur : -12 à +12 demi-tons (0).
- `p1_longueur`, Longueur : 0 à 100 % (50). De quatre fois plus court à quatre fois plus long.
- `p1_couleur`, Couleur : 0 à 100 % (50). Plus sombre à gauche, plus claire à droite.
- `p1_niveau`, Niveau : -40 à +12 dB (0). Tout en bas, la pièce se tait.
- `kit`, Kit : un kit de la Drum Machine. Il n'a pas de contrôle à lui : il vient avec le preset (la grille, les flèches ou
  Compost à partir de sa 0.1.54, qui envoie le preset à ces deux voix aussi). Pas d'automation. Gardé par son nom dans le projet.
- `kick`, Kick (à côté du nom de la pièce, en Batterie seulement) : Du kit, Rond, Sourd, Bloc, Descente, Râpe, Rebond, Roule, Rebond
  sale, Plongeon, Plongeon riche, Acide, Mental (Du kit). Deux flèches ; un clic sur le nom revient au kick du kit. Mentalcore, Acidcore et
  Tribe arrivent avec leur saveur. Pas d'automation. Un projet d'avant la 0.13.0 garde le kick de son kit (en Mentalcore, Acidcore et
  Tribe, il s'affiche donc « modifié » ; reposer le preset donne le nouveau kick).

Cadres « Onde 1 », « Onde 2 » et « Onde 3 », les mêmes réglages avec le préfixe `o1_`, `o2_` ou `o3_` :

- `o1_forme`, Forme : Sinus, Rampe, Carré, Hasard, Dérive. Voir Signal.
- `o1_calage`, Calage : Tempo, Libre.
- `o1_pas`, Vitesse (calage Tempo), la durée d'un tour : 8 mesures, 4 mesures, 2 mesures, 1 mesure, 1/2, 1/4 pointée,
  1/4, 1/8 pointée, 1/4 triolet, 1/8, 1/16 pointée, 1/8 triolet, 1/16, 1/16 triolet, 1/32. Défaut : 1 mesure pour
  l'Onde 1, 1/4 pour l'Onde 2, 1/16 pour l'Onde 3.
- `o1_hz`, Vitesse (calage Libre) : 0,02 à 40 Hz (1 Hz). Un seul potard Vitesse est montré, selon le calage.
- `o1_depart`, Départ : Continu, À la note. Voir Signal.

Les effets, aux deux bords, pour tous les rôles :

- `chene_dose`, Chêne : 0 à 100 % (0). `chene_couleur`, Couleur : 0 à 100 % (50), du grave à l'aigu.
  `chene_type`, écorce : Chaude, Dure, Repliée.
- `tremble_dose`, Tremble : 0 à 100 % (0). `tremble_type` : Chœur, Trémolo, Phaser. `tremble_vitesse`, Vitesse : 0,05 à
  10 Hz (0,6), pour le chœur et le phaser. `tremble_pas`, Vitesse du trémolo : une durée (1/8). Un seul des deux est montré.
- `saule_dose`, Saule : 0 à 100 % (0). `saule_pas`, Temps : de 1 mesure à 1/32 (1/8 pointée). `saule_retours`, Retours :
  0 à 100 % (40). `saule_couleur`, Couleur : 0 à 100 % (50). `saule_type` : Ping-pong (bouton « Pong »), Stéréo, Bande.
- `sequoia_dose`, Séquoia : 0 à 100 % (0). `sequoia_taille`, Taille : 0 à 100 % (50). `sequoia_couleur`, Couleur : 0 à
  100 % (50). `sequoia_recul`, Recul : 0 à 200 ms (20).
- `pompe_dose`, Pompe : 0 à 100 % (0). `pompe_retour`, Retour : 0,125 à 2 temps (0,5). `pompe_sur` : Kick, Chaque temps
  (bouton « Temps »). `pompe_cible` : Queues, Tout. À côté du nom, un point s'allume en orange quand elle baisse le
  son, avec la source du dernier kick : Compost, Drum Seq., Humus (une batterie sans Compost), ou « pas de kick ».

Cadre « Liens », huit liens, préfixes `l1_` à `l8_` :

- `l1_source`, Source : Aucune (défaut), Onde 1, Onde 2, Onde 3, Pression. Un nombre de 0 à 15 : la place est
  réservée pour les sources à venir.
- `l1_cible`, Cible : le réglage qui bouge, par son numéro (0 = aucun, liste dans `src/moteur/Moteur.h`). Un nombre de
  0 à 63, pour la même raison.
- `l1_dose`, Dose : -100 à +100 % (0). La part de la course du potard parcourue de chaque côté de sa position (d'un
  seul côté pour la Pression). Le curseur est plus fin près de zéro.

## Cas limites

- Aucune note : silence exact. Après la dernière note : silence exact une fois le relâchement fini (le moteur
  s'arrête et vide ses filtres).
- Niveau maximal : huit voix, deux couches, grave et bruit à fond, résonance à fond, saturation à fond. La
  saturation borne la somme à 0 dBFS par construction, puis le Souffle et le volume ne font que baisser. Niveau peut
  remonter de 6 dB : au-dessus de 0 dB, les crêtes s'arrondissent à partir de -4 dB et ne dépassent pas 0 dBFS. Équilibre
  peut ajouter 6 dB après les effets, mais seulement dans la marge du Volume : à eux deux ils ne dépassent pas 0 dB. Une valeur
  non finie remet le moteur à neuf et sort du silence. Un réglage non fini est ignoré : la valeur d'avant reste.
- Kick de teuf plus long qu'un temps (Longueur ou Durée à droite, tempo qui monte) : le coup suivant le coupe net, sans clic. À l'arrêt, le
  coup finit seul puis silence exact. Changer de saveur pendant un coup : le suivant prend la nouvelle.
- Résonance à fond sur le filtre en échelle : il siffle seul à sa coupure, borné par sa propre saturation. Voulu.
- Toutes les sources à zéro (couches, grave, bruit) : silence, sauf un filtre en échelle qui siffle.
- Changement de moteur, de filtre, de routage, de geste ou de rôle pendant une note : pris tout de suite. Le
  changement de rôle relâche les notes en cours. Un léger saut est possible au changement de moteur, de filtre, de
  routage ou de rôle, et quand l'Épaisseur d'une couche quitte zéro ou y revient.
- Note aiguë : une table perd ses harmoniques au-dessus de la moitié de la fréquence de calcul, la FM réduit sa
  richesse pour la même raison. Pas de repliement audible, le son devient plus pur tout en haut du clavier.
- Plus de voix libre (huit notes tenues plus quatre fondus en cours) : la voix la plus éteinte est reprise net.
- Macro et message ensemble. Énergie et Souffle : le potard à 60 % et le message à 64 donnent 30 %. Éclat : le
  message referme le filtre de cinq octaves au plus sous la position du potard. Timbre : il recule la Forme d'une
  demi-course au plus. Volume : CC 7 à 64 baisse de 12 dB. Aucun message reçu : le potard seul.
- Clavier branché en direct : une molette de modulation repose à 0, pas à 127. Dès qu'on la touche, l'Énergie suit
  la molette (à 0 : 12 dB plus bas, filtre moins ouvert). Même chose pour une pédale d'expression sur CC 11. CC 121
  ou une reprise remet tout au repos.
- Molette de hauteur : lissée (8 ms), étendue de 0 à 48 demi-tons par RPN 0. CC 121 la remet au centre et à ±2.
  L'étendue n'est pas gardée dans le projet : Compost la renvoie.
- Transport : seules les Ondes calées au tempo lisent l'hôte. En lecture, une Onde en départ Continu suit la position
  du morceau ; une boucle ou un saut la recale, adoucie sur 2 ms. À l'arrêt elle continue seule au dernier tempo.
  Sans tempo ni position (hôte qui n'en donne pas) : 120, et l'Onde tourne seule. Changement de tempo : la vitesse
  suit au bloc suivant. Tempo hors de 20 à 999 : borné. Une note tenue quand l'hôte s'arrête sonne jusqu'à son note
  off, ou jusqu'à un CC 123 ou 120.
- Valeur de CC 119 inconnue (0, 17 à 20, 82 et plus) : ignorée. Rôle Libre : Compost ne change pas le son ; la grille montre les sons de nappe.
- Kit d'un projet disparu ou renommé dans la Drum Machine : le premier kit de la liste prend sa place, rien ne plante.
- Passer d'un rôle à notes à Batterie ou FX, et retour : les réglages de l'autre côté restent en place. Les notes en
  cours se relâchent, les coups et la réverbe finissent. CC 120 : les coups s'effacent, la réverbe finit seule.
- Batterie et FX sans note : plus aucun calcul quatre secondes après la fin du dernier son. Même départ de lecture,
  même rendu : les petites différences d'un coup à l'autre repartent du début.
- Montée sans courbe ni tempo : elle compte à 120. Note relâchée avant la fin : la montée s'éteint, elle ne coupe pas net.
- Cadenas fermé puis rouvert : le son ne saute pas. Il suivra le prochain changement de preset.
- Changer de rôle à la main : si le son n'est pas retouché et le cadenas ouvert, on prend le son du même preset pour ce
  rôle. Un Humus tout neuf reçoit le son du preset que Compost a annoncé, sinon de Psytrance. Un son retouché reste. Un rôle changé par une
  automation ne change pas le son.
- Fenêtre fermée : le son suit Compost quand même. Pendant un export plus rapide que le temps réel, un changement de preset
  n'est pas placé à l'échantillon près, et la sortie ne s'efface pas (un petit saut possible, jamais un trou) : mieux
  vaut le preset déjà posé avant d'exporter.
- Projet enregistré avec la 0.6.0 ou avant : même son. Seule exception : une automation du Rôle dessinée dans l'hôte est
  décalée (la liste passe de quatre à neuf choix). La valeur enregistrée du Rôle, elle, est gardée.
- Projet enregistré avec la 0.5.0 : même son. Presque tous les sons ont été refaits ou remis à niveau depuis : le
  nom du preset est alors suivi de « (modifié) », et le son ne suit pas un changement de rôle fait à la main. Compost ne
  le recharge pas tant que le preset ne change pas ; mis à jour, il précise le preset d'une esthétique déjà reçue, ce
  qui ne recharge rien non plus. Recliquer sur le preset dans la grille donne le nouveau son.
- Projet enregistré avec la 0.4.0 ou avant : même son, et il se rouvre cadenas fermé, sans nom de son. L'ouvrir pour que
  Compost choisisse.
- Mouvement à zéro, ou aucun lien : le son est exactement celui des potards, et les Ondes ne coûtent presque rien.
- Un lien dont la source ou la cible est un numéro inconnu (projet d'une version plus récente) : ignoré par
  le son, montré « Inconnu » dans la liste, pour pouvoir le retirer.
- Lien sur l'Épaisseur d'une couche : si le mouvement la fait passer par zéro, le léger saut ci-dessus revient à
  chaque tour. Lien sur le Niveau, le Souffle ou l'Énergie avec un Carré : le niveau change
  en quelques millisecondes, sans clic. Lien retiré ou rebranché pendant une note : il s'éteint d'abord, sans saut.
- Plus de huit liens : le neuvième n'est pas créé, le pied de fenêtre le dit.
- Projet enregistré avec la 0.3.1 ou avant : même son. Le Mouvement d'avant (trois ondulations libres et fixes)
  devient trois Ondes libres (0,19 Hz, 0,31 Hz et 5,3 Hz) et quatre liens (Forme A, Forme B, Éclat, Hauteur) de
  même ampleur, à 0,6 % près sur le vibrato. Un projet où Mouvement était à zéro se rouvre sans lien, Mouvement à
  100 % (une automation de Mouvement partie de zéro n'a donc plus d'effet). La fenêtre a grandi (1200 x 880) : une taille gardée par un état plus ancien est oubliée.
- Toutes les doses d'effets à zéro : le son passe au bit près, et rien n'est calculé.
- Projet enregistré avec la 0.11.1 ou avant : même son. Pour les neuf presets réglés en 0.12.0, le nom est suivi de « (modifié) » : recliquer
  dessus dans la grille apporte le nouveau son.
- Projet enregistré avec la 0.10.1 ou avant : même son, Équilibre à 0. Si le preset a un équilibre, son nom est suivi de
  « (modifié) » : recliquer dessus dans la grille l'apporte. Tant qu'il est « (modifié) », changer de rôle garde le son.
- Projet enregistré avec la 0.9.0 ou avant : même son, effets à zéro. Le nom du preset est suivi de « (modifié) », puisque
  le preset, lui, a maintenant des effets : recliquer dessus dans la grille les apporte. Tant qu'il est « (modifié) », changer de
  rôle ne change pas le son. La fenêtre a changé de
  proportions (1520 x 880) : sa taille gardée est oubliée.
- Humus en Batterie dit maintenant ses kicks aux autres plugins Droz. Dans un projet qui a aussi un Orbiter, ses réglages
  Kick, Évite et Ear candy en tiennent compte, comme ils le font déjà avec le Drum Sequencer.
- Pas de kick dans le live : la pompe sur « Kick » ne fait rien. Même chose si Live gèle ou exporte la piste seule, sans la
  batterie : choisir alors « Temps », ou exporter le morceau entier.
- Le kick arrive au bloc suivant quand la piste de batterie est calculée après : la pompe est placée à sa vraie date, le
  début de la baisse peut être plus court d'un bloc.
- Queues : après la dernière note, elles finissent, puis silence exact. L'hôte est prévenu : 12 secondes de plus pour le
  séquoia, et pour le saule selon Temps et Retours, une minute au plus.
- Changer de sorte, de temps ou de taille en jouant : fondu, sans clic. Le saule en bande glisse en hauteur, c'est voulu.
- Une valeur non finie dans les effets : ils repartent à neuf, sur un silence. Leur sortie ne dépasse jamais 0 dBFS.
- Cosmogony et Compost ensemble : Compost décide. Ni l'un ni l'autre : les effets marchent, sans pompe sur kick ni ouverture.
- Automation rapide : chaque réglage continu est lissé (8 ms dans le moteur, 20 ms pour le volume).
- 44,1 à 192 kHz, blocs de 16 à 2048, mono (somme des deux canaux, à -6 dB) : même son. À partir de 88,2 kHz le
  moteur ne double plus sa fréquence.
- Projet enregistré avec la 0.2.0 : il se rouvre avec le même son (les nouveaux réglages prennent une valeur neutre).
  Deux exceptions : une automation du Rôle dessinée en 0.2.0 est décalée (la liste est passée de deux à quatre
  choix, « Libre » tout en haut devient « Nappe »), et des CC 1, 7, 11, 71 ou 74 présents dans les clips agissent
  maintenant sur le son.
  Projet de la 0.1.0 : il se rouvre, le volume est gardé, le son change (la 0.1.0 n'était qu'une dent de scie brute).
- Projet enregistré avec la 0.3.0 ou avant : même son. La fenêtre a changé de proportions (1200 x 700 au lieu de
  820 x 480), sa taille gardée est oubliée et elle se rouvre à sa taille de première ouverture.
- Première ouverture : 1520 x 880, ou moins si l'écran est petit (la fenêtre tient dans 90 % de sa largeur et 85 % de
  sa hauteur, jamais sous 1140 x 660). Ensuite la taille choisie est gardée dans le projet (de 1140 x 660 à 3040 x 1760,
  proportions fixes).

## Qualite attendue

- Tables d'ondes : chaque onde existe en 18 versions, de 512 harmoniques à une seule ; la voix prend celle dont
  toutes les harmoniques tiennent sous 0,3 fois la fréquence de calcul (28,8 kHz pour un projet en 48 kHz). Lecture
  par interpolation cubique. FM : la richesse est plafonnée selon la hauteur, dans la même bande. Mesuré dans
  `tests/moteur_tests.cpp` pour les quatre tables, la FM douce et la FM creuse, à quatre hauteurs : aucune raie
  audible hors harmoniques au-dessus de -70 dB. La FM cloche n'est pas mesurée ainsi : ses raies ne sont pas des
  harmoniques, c'est ce qui fait la cloche.
- Repliement de l'analogique : oscillateurs corrigés sur quatre échantillons (PolyBLEP à B-spline) et calculés à deux fois la
  fréquence de l'hôte, filtre demi-bande à 106 dB de réjection. Mesuré dans `tests/moteur_tests.cpp` : une dent de
  scie à 5 kHz, aucune raie hors harmoniques au-dessus de -70 dB (mesure : -72 dB).
- Charge, mesurée par `Humus_demo charge` sur la machine de test : 1 % d'un cœur pour une basse, 6 à 8 % pour huit
  notes tenues sur une couche épaisse (analogique, table ou FM), 15 % avec tout allumé (deux couches épaisses,
  grave, bruit, deux filtres en échelle, huit notes). Cible du projet : huit instances d'un Set Compost sans
  craquement sur un portable modeste ; à mesurer sur le X13 face à Hive.
- Mouvement : les sources se calculent tous les 16 échantillons internes (0,17 ms en 48 kHz). Une Onde calée suit
  la position de l'hôte à mieux qu'un millième de tour, quelle que soit la taille du bloc. Sans lien, la charge ne
  change pas ; huit liens coûtent très peu (le calcul se fait une fois pour toutes les notes).
- Effets, tout allumé : environ 2 % d'un cœur (`humus_canopee`). Retour du chêne à niveau : ±0,02 dB sur un son pur ;
  repliement sous -52 dB.
- Latence annoncée nulle. Rendu déterministe (le tirage des phases et celui du Hasard sont semés).
- Position neutre : saturation à 0 % et filtre ouvert, l'oscillateur passe presque intact (la saturation reste une
  tangente à gain 1, donc très légèrement arrondie sur les crêtes).

## Comment on verifie

- Tests communs et pluginval (Verdict), plus les tests du moteur (`humus_moteur_tests`) : silence exact, bornes,
  vol de voix sans clic, glissé, accent, grave au centre, réjection du demi-bande, repliement de chaque moteur à
  quatre hauteurs, chaque moteur sonne et se tait, couche B, grave, bruit, les quatre routages, rôles, macros et
  messages de Compost, molette, automation sans clic de chaque réglage continu, rendu identique d'une fois à l'autre.
  Pour le mouvement : la durée d'un tour au tempo, le calage sur la position de l'hôte (même son en blocs de 32 ou
  de 1024, recalage après un saut sans clic), les cinq formes, le départ à la note, chaque cible bouge, Mouvement à
  zéro rend le son des potards au bit près, un Carré sur le Souffle sans clic, la Pression, le Mouvement d'avant.
- Les effets (`humus_canopee`) : neutre au bit près, niveau et repliement du chêne, temps du saule à l'échantillon, durée du
  séquoia, pompe, silence exact, même son quelle que soit la taille du bloc, aucun clic, réglages au hasard. Dans le plugin
  (`humus_sons`) : projet d'avant sans effet, presets, kick d'un Humus à l'autre, Compost devant, montée de Cosmogony.
- Dans Live : un Humus Batterie et un Humus Nappe, preset Techno, lecture : la nappe pompe-t-elle avec le kick ? Preset
  Dub, voix Accords : les répétitions tombent-elles en place ? Espace de zéro à fond : l'espace s'ouvre-t-il ?
- Batterie et FX (`humus_frappes`) : chaque note de chaque kit sonne, bornes, silence exact, aucune allocation, rendu
  identique, chaque réglage de pièce s'entend, une montée suit sa courbe. Empreintes : le niveau, la brillance et la
  longueur de chaque son des 36 kits sont dans `tests/empreintes_batterie.txt`. Si Zomban change un son, le run le dit dans
  son résumé sans rien bloquer ; seul un kit disparu ou un son devenu muet est un échec.
- Les sons d'usine (`humus_sons`) : 496 sons, chacun sonne sans toucher le maximum et se tait, les presets de la
  banque de Compost sont tous là (nom, numéro, tempo, famille), les deux codes du CC 119, un son posé se relit tel quel, retouche, Avant, cadenas, numéro de Compost, rôle, projet
  rouvert, projets de la 0.5.0 et de la 0.4.0, changement de son sans saut sur une note tenue, grille.
- `Humus_demo son <identifiant> <fichier.mid> <piste> <sortie.wav>` joue un son d'usine sur les notes de Compost. À
  l'oreille : reconnaît-on l'esthétique ? Les trois sons d'un preset tiennent-ils ensemble, au même niveau ?
- `python outils/calibrer.py <Humus_demo>` mesure les niveaux et écrit `src/Niveaux.h` ; à relancer quand un son change.
  Puis `tools/banc/mesurer.js` pour la somme des huit, et `outils/equilibrer.py` pour ranger l'écart.
- `Humus_demo rendus <dossier>` écrit les phrases à écouter, et les mêmes en `.mid` pour les jouer dans Live :
  - `melodie.wav` (138 BPM, la mineur, 16 mesures) : huit mesures pincées (table Résonance et un carré une octave
    dessous, filtre en échelle), puis la même phrase soufflée (deux FM à l'octave, un peu de vibrato). Quelques notes
    liées glissent.
  - `nappe.wav` (même grille, la mineur, fa, do, sol) : huit mesures « voyelles » (table Voyelles épaisse, dent de
    scie une octave dessous, un souffle) dont l'Éclat monte comme le ferait la courbe Montée de Compost sur CC 74,
    puis huit mesures plus sombres (FM creuse et table Harmoniques, chacune dans son filtre, routage Séparés).
  - `ensemble.wav` (8 mesures) : kick de synthèse, basse du palier 1, nappe qui pompe sous le kick (ducking de
    Compost sur CC 11) et mélodie pincée. Pour juger la place de chaque rôle.
  - `mouvement.wav` (138 BPM, 16 mesures) : quatre mesures de basse dont le filtre ondule à la croche pointée (une
    Onde Sinus sur la Coupure), quatre mesures d'acid dont la Résonance et la Forme changent à chaque double croche
    (Hasard), puis huit mesures de nappe dont le filtre s'ouvre et se referme sur deux mesures pendant que le timbre
    dérive, avec la mélodie soufflée et son vibrato par-dessus.
  - `basse-psy.wav`, `basse-psy-kick.wav` et `acid.wav` du palier 1, inchangés à l'oreille.
- À l'oreille, pour le mouvement : l'ondulation de la basse tombe-t-elle sur le temps ? Le Hasard de l'acid reste-t-il
  musical ? La nappe respire-t-elle sans pomper ? Dans Live : glisser une Onde sur la Coupure, lancer la lecture,
  mettre une boucle : l'Onde repart-elle au même endroit à chaque tour ?
- À l'oreille : la mélodie se détache-t-elle sans être aigre ? La nappe est-elle large et vivante sans baver sur la
  basse ? Entend-on la différence entre les trois familles de moteurs ? La pompe de la nappe est-elle naturelle ?
- Toujours à faire, face à Hive (basse) et Acid V (acid), mêmes notes, niveaux égalisés : l'attaque de la basse
  est-elle aussi nette ? Le filtre crie-t-il sans devenir aigre ? Le slide et l'accent se comportent-ils comme attendu ?

## Hors perimetre

La suite du plan : Canopée en plugin seul, puis, dans l'ordre des paliers : façade à thème et presets (5), atelier
complet avec éditeur et import de tables, mouvement par note et enveloppes en plus (6), samples (7), moteur embarqué dans Compost (8). Pas de pédale, pas d'aftertouch par note, pas de MPE pour l'instant.
Les mots restent techniques et simples : des noms à thème viendront au palier 5. Sons d'usine : pas encore de dossier pour les sons de l'utilisateur (le projet de l'hôte
garde les retouches), ni de dé. Batterie : pas de séquenceur ni de sons à charger, c'est la Drum Machine qui les a.

## Questions ouvertes

- SUPPOSE (31/12/2026) : la note du kick de teuf est celle de la mesure, réglable par Hauteur ; elle ne suit pas la tonalité du morceau.
- Une même hauteur par voix dans tous les presets (Fx, 02/01/2027) : basse et mélodie sonnent une octave sous la note écrite, accords, arpège,
  nappe et contrechant à la note (`octaveDeVoix` dans `src/Sons.h`, vérifié par `humus_sons`). La seconde couche garde son écart : c'est du timbre.
- SUPPOSE : une saveur de kick par famille de styles suffit. Une nouvelle s'ajoute à la fin de la liste, sans toucher aux projets.
- Décidé par Fx le 30/12/2026 : le moins possible de changements de page et de listes déroulantes.
- Décidé par Fx le 30/12/2026, sur les captures de la 0.3.1 : « ok pour l'écran principal ». Un seul écran avec les
  46 réglages, en cadres par étape du signal. La charte demandait huit réglages au plus par page : la formule est
  proposée pour tous dans une PR `commun:`.
- Décidé par Fx le 30/12/2026 : pas de macro propre au Sylphyo sur cet écran. Le jeu au souffle est couvert par
  Roseau (`plugins/roseau`), qui utilise le moteur de Humus.
- Décidé par Fx le 30/12/2026, pour les presets (détail dans `NOTES.md`) : le son suit le preset de Compost tout
  seul, avec un cadenas pour le retenir ; un jeu de sons par esthétique ; les presets se font après le palier 3.
- SUPPOSE (recommandé à Fx le 30/12/2026, sa réponse est attendue) : la batterie est un rôle de Humus et joue avec les
  sons de la Drum Machine de Zomban, plutôt qu'un plugin de plus. Zomban est prévenu par la PR.
- SUPPOSE : huit pièces à quatre réglages, les mêmes en Batterie et en FX. Les deux charleys et les toms se règlent ensemble.
- SUPPOSE : le contrechant ne joue qu'une note à la fois, comme dans Compost.
- SUPPOSE : les 230 sons de la 0.7.0 et les 128 de la 0.8.0 sont réglés à la mesure, pas encore écoutés. À trier par Fx.
- SUPPOSE : seize jeux et pas quinze, l'acid en plus, parce que Fx le vise et que Compost ne l'a pas.
- SUPPOSE : les sons sont réglés à la mesure, au même niveau sur les notes de Compost. À trier par Fx à l'oreille.
- SUPPOSE : un son ne change ni le Volume ni les macros jouées, pour garder le mixage et les courbes en place.
- SUPPOSE : seul un changement de preset change le son. Relancer la lecture ne remet pas le son d'usine.
- SUPPOSE : un projet d'avant la 0.5.0 se rouvre cadenas fermé, pour ne pas perdre un son réglé à la main.
- SUPPOSE : le moteur se choisit en deux lignes de boutons (famille, puis table ou couleur de FM) plutôt qu'en une
  liste de huit ; les noms courts des boutons (Échelle, Bande, Liées, Zéro) suffisent avec l'info-bulle.
- SUPPOSE : la fenêtre fait 1200 x 880 à la base, et se réduit seule sur un petit écran à la première ouverture.
- SUPPOSE : les macros sont Énergie (CC 1), Souffle (CC 11), Éclat (CC 74), Timbre (CC 71), Épaisseur, Mouvement,
  Espace et Volume (CC 7), comme dans le plan. Un message de Compost baisse la macro à partir du potard, et 127 la
  laisse au potard : c'est ce que Compost envoie au repos et à l'arrêt.
- Décidé par Fx le 30/12/2026 : un message à 127 laisse la macro au potard, y compris pour CC 1 (le sens de
  Compost). Une molette de modulation de clavier, qui repose à 0, baisse donc l'Énergie dès qu'on la touche.
- SUPPOSE : la macro Mouvement est la dose générale de tous les liens, à 100 % par défaut (elle était à zéro). Un son
  neuf n'a aucun lien : il est immobile tant qu'on n'a rien glissé. Espace est la largeur et la part des queues.
- SUPPOSE : trois Ondes et la Pression comme sources, huit liens. Une source est la même pour toutes les notes d'un
  accord ; le mouvement note par note et des enveloppes en plus viennent avec l'atelier (palier 6).
- SUPPOSE : cinq formes (Sinus, Rampe, Carré, Hasard, Dérive). Pour une rampe qui descend ou un carré inversé, une
  Dose négative.
- SUPPOSE : la Dose se règle dans la liste des liens, autour de la tige, par un curseur, plutôt que sur le potard lui-même. On glisse
  pour créer le lien, on dose dans la liste, on retire par la croix.
- SUPPOSE : un réglage Hauteur (±12 demi-tons) est ajouté à côté du grave et du bruit, surtout pour servir de cible (vibrato,
  chutes).
- SUPPOSE : une mesure vaut quatre noires pour les Ondes, quelle que soit la signature du morceau.
- Décidé par Fx le 31/12/2026, sur la maquette : la fougère au centre (« oui bien mieux »), avec la graine dont elle
  sort ; les mêmes couleurs par rôle que Compost et une interface ressemblante ; à terme, une plante différente par rôle.
- Décidé par Fx le 31/12/2026, sur la planche des neuf plantes : « la DA me convient pour l'instant, on peut avancer ».
- SUPPOSE : les Ondes et la Pression n'ont plus de couleur, un numéro suffit : les couleurs vives disent le rôle.
- SUPPOSE : les anneaux et les numéros de source sont dessinés dans Humus. À monter dans `droz::ui` par une PR
  `commun:` quand un second plugin s'en servira.
- SUPPOSE : les moteurs sont un seul réglage de huit choix, tables et rapports de FM compris, pour garder les mêmes
  réglages (Forme, Épaisseur) quel que soit le moteur. Les quatre tables d'usine et les trois rapports de FM sont un
  premier jeu, à trier à l'écoute.
- SUPPOSE : en FM, le geste anime la richesse (la note part riche et s'adoucit), sans réglage à part.
- SUPPOSE : le grave et le bruit passent par les filtres comme les couches. En routage Séparés, le grave suit la
  couche A et le bruit la couche B.
- SUPPOSE : Mélodie veut dire une note à la fois, comme Basse, avec la molette de hauteur. Nappe veut dire huit notes.
  Les deux coupent le son sous 100 Hz, et la Nappe entre 6 dB plus bas dans la saturation pour que les accords
  restent propres. Le rôle Libre reste là pour essayer un son sans rien couper.
- SUPPOSE : choisir un rôle à la main apporte le son de ce rôle, dans le même jeu, tant que le son n'est pas retouché.
- SUPPOSE : pas d'import de table dans ce palier, contrairement au plan : il arrive avec l'éditeur de tables.
- SUPPOSE : le filtre en échelle est le modèle à quatre étages à transistors (type Moog), pas l'échelle à diodes
  d'une 303. À juger à l'écoute face à Acid V ; une échelle à diodes peut s'ajouter comme cinquième type de filtre.
- SUPPOSE : l'accent se déclenche à partir de la vélocité 100, comme le veut l'usage des séquences acid dans Live.
- SUPPOSE : la saturation est après les filtres, sur la somme des voix (comme une pédale derrière le synthé). Elle
  reste celle du synthé ; le chêne vient après, sur la somme.
- SUPPOSE : les noms affichés restent sobres (Coupure, Résonance, Balayage). Les mots imagés du thème arrivent au
  palier 5 ; seuls les noms affichés changeront, pas les identifiants.
- SUPPOSE : le volume ne dépasse pas 0 dB.
- Décidé par Fx le 31/12/2026 : un arbre par effet ; Canopée dans Humus d'abord, seule ensuite ; elle suit aussi Cosmogony, par Boson.
- SUPPOSE : Compost et Cosmogony ensemble, Compost passe devant.
- SUPPOSE : les arbres sont ceux des exemples donnés à Fx (chêne, tremble, saule, séquoia).
- SUPPOSE : pas de compresseur à part dans la chaîne, la pompe et le chêne en tiennent lieu.
- SUPPOSE : les effets des presets sont dosés d'après les usages de chaque style et à la mesure, pas encore écoutés.
