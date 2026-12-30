# Humus

Responsable : fx

## But

Le synthé de la suite de Fx : Compost écrit les notes, Humus fait le son, un futur module d'effets fera l'espace
(noms réservés : Canopée ou Spores pour les effets, Mycélium pour ce qui relie les trois). Un synthé complet et léger,
qui tient chaque rôle de Compost, avec des réglages nommés en clair pour qui ne connaît pas le sound design.

## Etat

- v0.2.0 (30/12/2026) : palier 1, la voix. Moteur analogique (scie, carré, impulsion, unisson de sept), filtre en
  échelle qui sature et filtre à variables d'état, cinq gestes d'enveloppe, saturation, glissé, accent, départ d'onde
  remis à zéro, fondu de vol de voix, rôles Basse et Libre. Deux pages de réglages : façade (8) et Jeu (8).
  Pas encore écouté par Fx : les sons sont réglés à la mesure (spectres, formes d'onde), pas à l'oreille.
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
- Identifiants : `a_` pour la première couche, `f1_` pour le premier filtre. La seconde couche et le second filtre
  du palier 2 prendront `b_` et `f2_`.
- Phrases de démonstration et fichiers MIDI : `Humus_demo rendus <dossier>`.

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

## Ce qui reste, connu

- Le filtre en échelle est à transistors (type Moog), pas à diodes (303) : à juger face à Acid V.
- Avec Frappé ou Pincé et du glissé, une note liée ne réattaque pas : elle peut tomber sur une note déjà éteinte.
- Une note liée garde l'accent de la note d'où elle vient (une 303 accentue aussi la note d'arrivée).
- Changer de type de filtre pendant une note peut faire un léger saut (le nouveau filtre reprend l'état de l'ancien).
- Pire cas à 5 à 7 % d'un cœur : les oscillateurs calculent en double précision, il y a de la marge à gagner.
- Pas de mesure de charge face à Hive sur le X13.
- Le visuel est dessiné depuis les réglages, il ne montre pas encore l'enveloppe en mouvement (écran central,
  palier 3).
- Pas de boucle dans `boucles/` : sans objet pour un instrument, les rendus se font avec `Humus_demo`.
