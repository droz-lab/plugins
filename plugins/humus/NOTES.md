# Humus

Responsable : fx

## But

Le synthé de la suite de Fx : Compost écrit les notes, Humus fait le son, un futur module d'effets fera l'espace
(noms réservés : Canopée ou Spores pour les effets, Mycélium pour ce qui relie les trois). Un synthé complet et léger,
qui tient chaque rôle de Compost, avec des réglages nommés en clair pour qui ne connaît pas le sound design.

## Etat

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
  hauteur), les mêmes pour toutes les voix. Provisoire jusqu'aux LFO du palier 3.
- Interface : sept onglets (des `TextButton` de la charte), la page montrée est gardée dans l'état. L'écran dessine
  l'onde des deux couches par `Moteur::dessinerOnde` et la courbe des deux filtres.
- Rendus : `Humus_demo rendus <dossier>` (mélodie, nappe, ensemble, plus ceux du palier 1). `Humus_demo charge`.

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

## Ce qui reste, connu

- Les sons de démonstration sont réglés à la mesure (niveaux, spectres), pas à l'oreille : à trier par Fx.
- Pas d'import de table ni d'éditeur : avec l'atelier (palier 6). Le plan le mettait au palier 2.
- Le rôle Libre garde le niveau d'entrée de la 0.2.0 dans la saturation : des accords y saturent vite. La Nappe entre
  6 dB plus bas.
- Une note de Mélodie ou de Basse qui en remplace une autre coupe la précédente en 4 ms, même en plein relâchement.
- Charge : 15 % d'un cœur avec tout allumé sur huit notes. Les oscillateurs analogiques calculent en double
  précision, les filtres en échelle tournent par voix : il y a de la marge à gagner avant la mesure sur le X13.
- Mouvement n'est pas calé au tempo et ne se règle pas (vitesses fixes) : palier 3.
- Le changement de moteur pendant une note peut faire un saut (la phase est gardée, pas l'onde).
- L'écran montre l'onde sans épaisseur et la FM à mi-geste ; il ne montre ni le grave ni le bruit.
- Le filtre en échelle est à transistors (type Moog), pas à diodes (303) : à juger face à Acid V.
- Avec Frappé ou Pincé et du glissé, une note liée ne réattaque pas : elle peut tomber sur une note déjà éteinte.
- Une note liée garde l'accent de la note d'où elle vient (une 303 accentue aussi la note d'arrivée).
- Pas de mesure de charge face à Hive sur le X13, pas encore de comparaison dans Live face à Hive et Acid V.
- 30/12 : Humus 0.3.0 est dans le Set de test de Compost sur M2 (`Compost test 0.1.50.als`), trois pistes Basse Humus,
  Mélodie Humus, Nappe Humus qui prennent les notes des pupitres en « Post FX » ; détail dans
  `plugins/compost/ESSAI-LIVE.md`. Les trois jouent sur les notes de Compost (vu aux vumètres), pas encore écouté par Fx.
- Pas de boucle dans `boucles/` : sans objet pour un instrument, les rendus se font avec `Humus_demo`.
