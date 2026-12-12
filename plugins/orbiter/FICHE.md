# Fiche : Droz Orbiter

<!--
Signé Zomban & Opus. Proposition complète (Claude Doc) : https://claude.ai/artifact/LiuKM5oH8zruuzWYFKH5jc
Moteur de notes : celui de Compost (plugins/compost/moteur, de Fx), lié tel quel, jamais copié (accord de Fx).
Première sortie visée : 0.3 (choix de Zomban du 12/12), avec les paliers 0.1 à 0.3 essayés par liens d'artefact.
-->

## Intention

Un générateur MIDI pour le live, un par piste : on lui donne un rôle (sub, basse, drone, pad, accords, arpège, lead,
contrechant ; acid, percs synthé, ear candy et transitions après la 0.3), il écrit une partie juste sur l'harmonie que
Cosmogony publie par Boson (tonalité, grille en degrés, partie, énergie du bus, drops) et la fait vivre : une idée
stable, des variations et un jeu dans les drops écrits par le générateur, que Zomban active et dose. Pour jouer en
live seul ou avec des musiciens, de l'ambient à la tech, sans jamais être ennuyeux sauf si on fige (Freeze).

## References d'ecoute

- Compost (Fx) : on prend tout le moteur de notes (26 jeux de basse, voix d'accords, nappe, arpèges, mélodie,
  contrechant Réponse, tension et profils de partie, CC et ducking). On ne prend pas le chef et les pupitres
  (Cosmogony est le chef), la partition, ni la batterie.
- Droz Drum Sequencer : on prend le modèle de jeu (idée, curseur Vie + Détails, Freeze, drops, commandes par notes
  MIDI, mémoires en banques de 16) et la DA. On ne prend pas les styles de batterie.
- Scaler 3 / Captain Plugins : l'état partagé entre instances, ici par Boson et pas par un plugin chef.

## Signal

- Entrée MIDI : seulement les commandes (canal réglé dans ⚙) et, plus tard, la Capture. Pas d'entrée audio.
- Boson (libs/droz_live) lu à chaque bloc : tonique, mode, gamme (jeu.h, 25 modes de Compost), transposition, grille
  en degrés (32 pas, durées, tenu), pas courant, partie, énergie générale et du bus suivi, phase du drop, mesure
  d'impact, réglages de jeu globaux (densité, complexité, symétrie, verrous), frappes du Drum Sequencer, commandes
  snapshot armé / tombé / gardé. Sans Cosmogony vivant : tonalité et grille locales, voyant « orbites liées » éteint.
- Idée : écrite par le moteur choisi (Compost en 0.1-0.3, Markov en 0.3) dans un fil hors temps réel, sur la longueur
  de la grille, gardée EN FONCTIONS (degré de l'accord ou de la gamme, octave, approche) : un changement de grille,
  de tonalité ou de mode la ré-réalise sur les nouveaux accords au plus court, sans la recomposer.
- Vie : variation par tour (part réglable), évolution fonction du numéro de cycle (déterministe), fantômes,
  passages, silences, ornements. Trajectoire : l'énergie du bus en 5 paliers (densité, octave, voix, vélocité,
  ouverture des CC) et un comportement par rôle pour montée, respiration et impact.
- Table publiée sous `juce::SpinLock`, le fil audio fait `ScopedTryLock` et garde l'ancienne ; bascule à la
  quantification (temps, mesure, fin de grille). Base `savoir/` de Compost chargée une fois par processus.
- Sortie MIDI : un canal (1 par défaut), notes du rôle ; 4 courbes CC (moteur droz::courbes, bouton + jusqu'à 8) ;
  Program Change par scène en option. Ducking CC sur les kicks reçus.
- Sortie audio : stéréo, silencieuse sauf Écoute (petite synthèse d'esquisse, limiteur).
- Boson en retour : présence (Qui écoute), ligne d'annuaire de piste, partie jouée (zone pistes, PR commun à venir).
- Latence nulle. Calé au tempo : ne joue que quand l'hôte joue.

## Reglages en facade

Derrière (page Détails et ⚙) : doses de chaque geste de Vie, registre bas et haut, bus suivi, canal MIDI et canal
des commandes, courbes CC, Program Change, plages des dés, Écoute, taille de la fenêtre.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `role` | Rôle | Sub, Basse, Drone, Pad, Accords, Arpège, Lead, Contrechant | Basse | toute la partie change de fonction et de registre |
| `moteur` | Moteur | Compost, Markov (les moteurs permis par le rôle) | Compost | une autre façon d'écrire l'idée |
| `jeu` | Jeu | selon le rôle : 26 jeux de basse, 10 ordres d'arpège, densités de mélodie, ouvertures de nappe... | selon le rôle | le dessin principal de la partie |
| `vie` | Vie | 0 à 100 % | 40 | 0 : l'idée seule à chaque tour ; haut : elle varie et évolue beaucoup |
| `octave` | Octave | -3 à +3 | 0 | la partie monte ou descend d'une octave par cran |
| `energie_source` | Énergie | Bus, Générale, Fixe | Bus | d'où vient l'énergie qui dose densité, voix et ouverture |
| `style` | Style | Suit Cosmogony, Ambient, Dub techno, Tech, Dubstep, IDM, Folktronica | Suit Cosmogony | les défauts du rôle pour le style |
| `quantif` | Quantif | Temps, Mesure, Fin de grille | Mesure | quand tombent les changements |

Boutons : Régénérer, Muter, Revenir (10 niveaux), Freeze (1 à 4 mesures), Garder (prochaine case libre de la Galaxy),
dés par groupe (Rythme, Hauteurs, Timbre, Vie, Tout ; clic = petite dose, Maj + clic = toute la plage, cadenas par
réglage, Octave et Rôle verrouillés par défaut). Notes de commande : 48 Régénérer, 49 Muter, 50 Revenir, 51 Freeze,
52 Capture (plus tard), 53 Garder, 54/55 octave -/+, 56 à 60 les dés.

## Cas limites

- Pas de Cosmogony : grille locale (I-VI-III-VII en la mineur, une mesure par accord), voyant éteint, tout joue.
- Cosmogony change de grille ou de tonalité : l'idée est ré-réalisée, bascule à la quantification, notes off
  propres. Grille vide (0 pas) : le rôle tient l'accord de la tonique.
- Transport arrêté, boucle, saut, changement de tempo : note off de tout, reprise calée sur la position de l'hôte
  (la lecture depuis la mesure k donne ce que donne la lecture depuis zéro à la mesure k).
- Snapshot tombé sans mémoire dans la case : la partie en cours continue.
- Automation rapide de Vie ou d'Octave : appliquée au pas suivant, jamais au milieu d'une note.
- 44,1 à 192 kHz, blocs de 16 à 2048 : mêmes notes aux mêmes dates.
- Plusieurs générateurs sur le même rôle : chacun sa graine (identifiant d'instance), pas de doublon forcé.

## Qualite attendue

- Aucune allocation, verrou ni accès fichier dans `processBlock` ; la composition se fait hors temps réel.
- Déterministe : même graine, même grille, même énergie = même partie (tests d'empreintes).
- Charge : moins de 1 % d'un cœur par instance en lecture ; une recomposition sous 50 ms.
- Aucune note pendue (test arrêt, saut, bascule de grille, changement de rôle).

## Comment on verifie

- Tests : empreintes de partie par rôle et par style, ré-réalisation d'une idée sur une autre grille (mêmes
  rythmes), notes off, transport, état sauvegardé et rechargé, pluginval 5.
- Rendus WAV de 32 mesures par rôle et par style de départ, sur une grille de Cosmogony, avec et sans Vie.
- Projet d'essai Bitwig : Cosmogony + Drum Sequencer + un générateur par rôle + sons Bitwig de secours, liste
  d'essai cochée par Zomban.

## Hors perimetre

- Avant la 0.3 : rôles Acid, Percs synthé, Ear candy, Transitions ; moteurs Acid, Euclide, Drone, Capture ;
  écoute des musiciens par l'audio ; TouchOSC.
- Zone pistes de Boson (annuaire, tableau des parties, commandes par piste) : PR commun à part.
- Hébergement d'un synthé dans le plugin (façon Biocycles) : plus tard si besoin.

## Questions ouvertes

- DÉCIDÉ (Zomban 12/12) : un seul plugin à rôles.
- DÉCIDÉ (Zomban 12/12) : nom « Droz Orbiter » ; les rôles gardent leurs noms classiques, un petit dessin reliera plus tard les noms stylés.
- DÉCIDÉ (Zomban 12/12) : nouveaux moteurs dans libs/ ; le moteur de Compost est utilisé tel quel, toute modification est annoncée à Zomban avant.
- DÉCIDÉ (Zomban 12/12) : Program Change dès la 0.3. Analog Lab V les suit (Bank MSB = playlist, Bank LSB = song, Program = preset) ; Vital les ignore → un CC du générateur pilote un Instrument Selector de Bitwig.
- DÉCIDÉ (Zomban 12/12) : première sortie publiée en 0.3 avec sub, basse, drone, pad, accords, arpège, lead, contrechant.
- Anciens générateurs Max for Live (Markov) introuvables : le moteur Markov part de zéro.
- Interface en onglets autorisée (Zomban 12/12).
