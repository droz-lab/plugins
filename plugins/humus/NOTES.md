# Humus

Responsable : fx

## But

Le synthé de la suite de Fx : Compost écrit les notes, Humus fait le son, un futur module d'effets fera l'espace
(noms réservés : Canopée ou Spores pour les effets, Mycélium pour ce qui relie les trois). Un synthé complet et léger,
qui tient chaque rôle de Compost, avec des réglages nommés en clair pour qui ne connaît pas le sound design.

## Etat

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

## Relecture par un second agent (30/12/2026)

- Corrigé : une note rejouée pendant son relâchement prenait une seconde voix sur la même hauteur.
- Laissé : le saut de niveau d'une voix reprise en plein son (fiche, cas limites), prévu au palier 1.

## Ce qui reste, connu

- Vol de voix sans fondu : petit clic possible à la neuvième note (palier 1).
- La mesure de charge comparée à Hive n'est pas faite : le contrôle commun « charge » suffit pour un squelette.
- Pas de boucle dans `boucles/` : sans objet pour un instrument, les rendus se font avec `--notes`.
