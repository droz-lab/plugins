# Fiche : Humus

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Une ligne "A REMPLIR" encore presente = fiche incomplete. Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

## Intention

Un synthé qui tient chaque rôle de Compost (basse, accords, arpège, mélodie, nappe, contrechant, FX, plus tard
batterie), aussi complet que les grands mais léger, et dont chaque réglage porte un nom qui dit ce qu'on va entendre.
Pour composer et jouer en live, par quelqu'un qui ne connaît pas le vocabulaire du sound design. Cette version 0.3.1
garde le son du palier 2 et change l'interface : tout tient sur un seul écran, sans onglet ni liste déroulante.
Le palier 2, les sources : deux couches à moteur interchangeable (analogique, tables d'ondes, FM), un grave, un
bruit, deux filtres avec routage, les rôles Mélodie et Nappe, et huit macros fixes que Compost pilote. Elle doit
tenir une mélodie et une nappe, en plus de la basse et de l'acid du palier 1. On s'arrête là : pas de modulation
glissée, pas d'effets, pas d'import ni d'éditeur de table.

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

- Entrée : notes MIDI, molette de hauteur, CC 1, 7, 11, 71, 74 (les macros), CC 120, 121 et 123. Pas d'entrée audio.
- Rôles Basse et Mélodie : une seule note à la fois, la dernière jouée ; quand on la relâche, on revient à la note
  encore tenue. Rôles Nappe et Libre : huit notes en accord.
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
  au centre) ; en Mélodie et en Nappe, tout est coupé sous 100 Hz (le bas reste à la basse et au kick) ; en Libre,
  rien -> saturation (tangente hyperbolique, niveau compensé) -> Souffle et volume -> sortie stéréo.
- Macros : huit réglages fixes, les mêmes quel que soit le son. Cinq suivent un message de Compost (CC 1, 11, 74,
  71, 7). Le potard donne la valeur, le message la baisse : à 127 (ce que Compost envoie au repos et à l'arrêt), le
  son est celui du potard. CC 121 ou une reprise remet tout à 127.
- En dessous de 70 kHz, tout le moteur tourne à deux fois la fréquence de l'hôte, puis un filtre demi-bande ramène
  le son : le repliement des oscillateurs, du filtre et de la saturation tombe hors de l'audible.
- Les notes et les messages partent à l'échantillon près, quelle que soit la taille du bloc. Latence annoncée nulle.
  Pas de lien au tempo : le Mouvement est libre pour l'instant, il se calera au tempo avec le palier 3.

## Reglages en facade

Un seul écran, sans onglet ni liste déroulante (demande de Fx, 30/12/2026) : tout le son se voit d'un coup, dans le
sens du signal. En haut l'écran et les huit macros ; au milieu les sources (Couche A, Couche B, Grave et bruit) ; en
bas le routage, les deux filtres et le jeu. Chaque choix est une rangée de boutons, celui qui est allumé en orange.
Le moteur d'une couche se choisit sur deux lignes, la famille (Analogique, Table, FM) puis la table ou la couleur de
FM ; les deux lignes règlent le même paramètre. Les réglages du filtre 2 sont estompés tant que le routage est
« Filtre 1 seul ».

Les huit macros :

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| m_energie | Énergie | 0 à 100 % | 100 % | De joué doucement à joué fort : le son sort plus fort, sature plus, et le filtre s'ouvre plus à chaque note. Suit CC 1 (molette de modulation). |
| m_souffle | Souffle | 0 à 100 % | 100 % | Comme le souffle dans un instrument à vent : à zéro, silence ; en montant, le son arrive et s'éclaircit. Suit CC 11. |
| m_eclat | Éclat | 0 à 100 % | 50 % | Du sourd au brillant : les deux filtres se ferment à gauche, s'ouvrent à droite (quatre octaves de chaque côté). Au milieu, le son tel qu'il est réglé. Suit CC 74. |
| m_timbre | Timbre | 0 à 100 % | 50 % | Déplace la Forme des deux couches : autre onde de la table, autre couleur. Au milieu, le son tel qu'il est réglé. Suit CC 71. |
| m_epaisseur | Épaisseur | 0 à 100 % | 0 % | Ajoute de l'épaisseur aux deux couches : le son s'élargit et bat. |
| m_mouvement | Mouvement | 0 à 100 % | 0 % | À zéro, le son est immobile. En montant, le timbre et le filtre ondulent lentement et la hauteur vibre un peu. |
| m_espace | Espace | 0 à 100 % | 50 % | La largeur : à zéro tout est au centre, à 100 % les côtés sont deux fois plus présents. |
| volume | Volume | -60 à 0 dB | -6 dB | Le niveau de sortie. Tout en bas : silence. Suit CC 7. |

Les cadres (identifiant, nom, choix ou plage, valeur par défaut en premier ou entre parenthèses). Les boutons portent
parfois un nom plus court que le choix (Échelle, Bande, Liées, Zéro, -1 oct.) ; l'info-bulle donne le nom entier.

Cadre « Couche A » et cadre « Couche B », les mêmes réglages avec le préfixe `a_` ou `b_` :

- `a_moteur`, `b_moteur`, Moteur : Analogique, Table Harmoniques, Table Voyelles, Table Résonance, Table Creuse,
  FM douce, FM creuse, FM cloche.
- `a_forme`, `b_forme`, Forme : 0 à 100 % (0). Analogique : de la dent de scie au carré à 50 %, puis à l'impulsion
  fine. Table : d'une onde à l'autre. FM : du son pur au son très riche.
- `a_epaisseur`, `b_epaisseur`, Épaisseur : 0 à 100 % (0). Un oscillateur, puis sept qui se désaccordent.
- `a_niveau`, `b_niveau`, Niveau : 0 à 100 % (A : 100, B : 0). À zéro la couche est éteinte et ne coûte rien.
- `a_octave`, `b_octave`, Octave : -2, -1, 0, +1, +2 (0).
- `a_accord`, `b_accord`, Accord : -12 à +12 demi-tons (0). Une quinte au-dessus, une tierce...
- `a_fin`, `b_fin`, Fin : -50 à +50 centièmes (0). Un léger décalage entre les deux couches les fait battre.

Cadre « Grave et bruit » :

- `grave`, Grave : 0 à 100 % (0). Le niveau du son grave ajouté sous la note.
- `grave_octave`, Octave du grave : Une octave dessous, Deux octaves dessous.
- `grave_forme`, Forme du grave : Son pur, Carré.
- `bruit`, Bruit : 0 à 100 % (0). Le niveau du souffle.
- `bruit_couleur`, Couleur du bruit : 0 à 100 % (50). Sombre à gauche (un grondement), clair à droite (un chuintement).

Cadre « Filtre 1 » et cadre « Filtre 2 », préfixe `f1_` ou `f2_` :

- `f1_type`, `f2_type`, Filtre : Échelle 24 dB, Passe-bas 12 dB, Passe-bande, Passe-haut (filtre 2 : Passe-bas 12 dB).
  L'échelle sature et grogne, les trois autres restent propres.
- `f1_coupure`, `f2_coupure`, Coupure : 20 Hz à 20 kHz (300 Hz ; filtre 2 : 2 kHz). Le son s'ouvre ou se ferme.
- `f1_resonance`, `f2_resonance`, Résonance : 0 à 100 % (25). Le filtre chante à sa coupure. Tout en haut, le filtre
  en échelle siffle seul.
- `f1_env`, `f2_env`, Balayage : 0 à 100 % (55 ; filtre 2 : 0). De combien le filtre s'ouvre à chaque note avant de
  retomber.
- `f1_suivi`, `f2_suivi`, Suivi : 0 à 100 % (50). Le filtre s'ouvre avec la hauteur de la note.
- `routage`, Routage (une rangée de boutons au-dessus des deux filtres) : Filtre 1 seul, En série, En parallèle, Séparés. Voir Signal.

Cadre « Jeu » :

- `role`, Rôle : Basse, Libre, Mélodie, Nappe (montrés dans l'ordre Basse, Mélodie, Nappe, Libre). Voir Signal.
- `geste`, Geste : Frappé, Pincé, Soufflé, Frotté, Tenu. La façon dont la note naît et s'éteint.
- `duree`, Durée : 0 à 100 % (50). Étire le geste, de 8 fois plus court à 8 fois plus long.
- `saturation`, Saturation : 0 à 100 % (20). Du propre au tordu, à niveau à peu près égal.
- `glisse`, Glissé : 0 à 1000 ms (0). Le temps pour passer d'une note à la suivante.
- `glisse_mode`, Quand glisser : Notes liées, Toujours. Voir Signal.
- `accent`, Accent : 0 à 100 % (50). La force des notes accentuées (vélocité 100 et plus).
- `a_phase`, Départ d'onde : Remis à zéro, Libre. Voir Signal.

## Cas limites

- Aucune note : silence exact. Après la dernière note : silence exact une fois le relâchement fini (le moteur
  s'arrête et vide ses filtres).
- Niveau maximal : huit voix, deux couches, grave et bruit à fond, résonance à fond, saturation à fond. La
  saturation borne la somme à 0 dBFS par construction, puis le Souffle et le volume ne font que baisser. Une valeur
  non finie remet le moteur à neuf et sort du silence. Un réglage non fini est ignoré : la valeur d'avant reste.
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
- Transport arrêté, boucle, saut de position, changement de tempo : sans effet, le plugin ne lit pas la position de
  l'hôte. Une note tenue quand l'hôte s'arrête sonne jusqu'à son note off, ou jusqu'à un CC 123 ou 120.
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
- Première ouverture : 1200 x 700, ou moins si l'écran est petit (la fenêtre tient dans 90 % de sa largeur et 85 % de
  sa hauteur, jamais sous 900 x 525). Ensuite la taille choisie est gardée dans le projet (de 900 x 525 à 2400 x 1400,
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
- Latence annoncée nulle. Rendu déterministe (le tirage des phases est semé).
- Position neutre : saturation à 0 % et filtre ouvert, l'oscillateur passe presque intact (la saturation reste une
  tangente à gain 1, donc très légèrement arrondie sur les crêtes).

## Comment on verifie

- Tests communs et pluginval (Verdict), plus les tests du moteur (`humus_moteur_tests`) : silence exact, bornes,
  vol de voix sans clic, glissé, accent, grave au centre, réjection du demi-bande, repliement de chaque moteur à
  quatre hauteurs, chaque moteur sonne et se tait, couche B, grave, bruit, les quatre routages, rôles, macros et
  messages de Compost, molette, automation sans clic de chaque réglage continu, rendu identique d'une fois à l'autre.
- `Humus_demo rendus <dossier>` écrit les phrases à écouter, et les mêmes en `.mid` pour les jouer dans Live :
  - `melodie.wav` (138 BPM, la mineur, 16 mesures) : huit mesures pincées (table Résonance et un carré une octave
    dessous, filtre en échelle), puis la même phrase soufflée (deux FM à l'octave, un peu de vibrato). Quelques notes
    liées glissent.
  - `nappe.wav` (même grille, la mineur, fa, do, sol) : huit mesures « voyelles » (table Voyelles épaisse, dent de
    scie une octave dessous, un souffle) dont l'Éclat monte comme le ferait la courbe Montée de Compost sur CC 74,
    puis huit mesures plus sombres (FM creuse et table Harmoniques, chacune dans son filtre, routage Séparés).
  - `ensemble.wav` (8 mesures) : kick de synthèse, basse du palier 1, nappe qui pompe sous le kick (ducking de
    Compost sur CC 11) et mélodie pincée. Pour juger la place de chaque rôle.
  - `basse-psy.wav`, `basse-psy-kick.wav` et `acid.wav` du palier 1, inchangés à l'oreille.
- À l'oreille : la mélodie se détache-t-elle sans être aigre ? La nappe est-elle large et vivante sans baver sur la
  basse ? Entend-on la différence entre les trois familles de moteurs ? La pompe de la nappe est-elle naturelle ?
- Toujours à faire, face à Hive (basse) et Acid V (acid), mêmes notes, niveaux égalisés : l'attaque de la basse
  est-elle aussi nette ? Le filtre crie-t-il sans devenir aigre ? Le slide et l'accent se comportent-ils comme attendu ?

## Hors perimetre

La suite du plan, dans l'ordre des paliers : modulation glissée, LFO au tempo et écran central (3), effets et
ducking interne (4), façade à thème et presets (5), atelier complet avec éditeur et import de tables (6), autres
rôles, samples et batterie (7), moteur embarqué dans Compost (8). Pas de pédale, pas d'aftertouch, pas de MPE pour
l'instant. L'habillage est celui de la charte, avec des mots techniques simples : la façade à thème vient au
palier 5, après une maquette. Pas encore de presets : la piste de travail, liée à la banque de Compost, est dans
`NOTES.md`.

## Questions ouvertes

- Décidé par Fx le 30/12/2026 : le moins possible de changements de page et de listes déroulantes.
- Décidé par Fx le 30/12/2026, sur les captures de la 0.3.1 : « ok pour l'écran principal ». Un seul écran avec les
  46 réglages, en cadres par étape du signal. La charte demandait huit réglages au plus par page : la formule est
  proposée pour tous dans une PR `commun:`.
- Décidé par Fx le 30/12/2026 : pas de macro propre au Sylphyo sur cet écran. Le jeu au souffle est couvert par
  Roseau (`plugins/roseau`), qui utilise le moteur de Humus.
- Décidé par Fx le 30/12/2026, pour les presets (détail dans `NOTES.md`) : le son suit le preset de Compost tout
  seul, avec un cadenas pour le retenir ; un jeu de sons par esthétique ; les presets se font après le palier 3.
- SUPPOSE : le moteur se choisit en deux lignes de boutons (famille, puis table ou couleur de FM) plutôt qu'en une
  liste de huit ; les noms courts des boutons (Échelle, Bande, Liées, Zéro) suffisent avec l'info-bulle.
- SUPPOSE : la fenêtre fait 1200 x 700 à la base, et se réduit seule sur un petit écran à la première ouverture.
- SUPPOSE : les macros sont Énergie (CC 1), Souffle (CC 11), Éclat (CC 74), Timbre (CC 71), Épaisseur, Mouvement,
  Espace et Volume (CC 7), comme dans le plan. Un message de Compost baisse la macro à partir du potard, et 127 la
  laisse au potard : c'est ce que Compost envoie au repos et à l'arrêt.
- Décidé par Fx le 30/12/2026 : un message à 127 laisse la macro au potard, y compris pour CC 1 (le sens de
  Compost). Une molette de modulation de clavier, qui repose à 0, baisse donc l'Énergie dès qu'on la touche.
- SUPPOSE : Mouvement est pour l'instant une ondulation libre et fixe (timbre, filtre, léger vibrato), et Espace la
  largeur. Mouvement prendra les LFO au tempo du palier 3, Espace les effets du palier 4. Leurs identifiants restent.
- SUPPOSE : les moteurs sont un seul réglage de huit choix, tables et rapports de FM compris, pour garder les mêmes
  réglages (Forme, Épaisseur) quel que soit le moteur. Les quatre tables d'usine et les trois rapports de FM sont un
  premier jeu, à trier à l'écoute.
- SUPPOSE : en FM, le geste anime la richesse (la note part riche et s'adoucit), sans réglage à part.
- SUPPOSE : le grave et le bruit passent par les filtres comme les couches. En routage Séparés, le grave suit la
  couche A et le bruit la couche B.
- SUPPOSE : Mélodie veut dire une note à la fois, comme Basse, avec la molette de hauteur. Nappe veut dire huit notes.
  Les deux coupent le son sous 100 Hz, et la Nappe entre 6 dB plus bas dans la saturation pour que les accords
  restent propres. Le rôle Libre reste là pour essayer un son sans rien couper.
- SUPPOSE : un rôle ne change pas les réglages du son. Le départ par rôle (un son prêt quand on choisit Nappe) vient
  avec les presets, au palier 5.
- SUPPOSE : pas d'import de table dans ce palier, contrairement au plan : il arrive avec l'éditeur de tables.
- SUPPOSE : le filtre en échelle est le modèle à quatre étages à transistors (type Moog), pas l'échelle à diodes
  d'une 303. À juger à l'écoute face à Acid V ; une échelle à diodes peut s'ajouter comme cinquième type de filtre.
- SUPPOSE : l'accent se déclenche à partir de la vélocité 100, comme le veut l'usage des séquences acid dans Live.
- SUPPOSE : la saturation est après les filtres, sur la somme des voix (comme une pédale derrière le synthé). Elle
  deviendra le premier étage du moteur d'effets au palier 4.
- SUPPOSE : les noms affichés restent sobres (Coupure, Résonance, Balayage). Les mots imagés du thème arrivent au
  palier 5 ; seuls les noms affichés changeront, pas les identifiants.
- SUPPOSE : le volume ne dépasse pas 0 dB.
