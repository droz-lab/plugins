# Roseau

Responsable : fx. Nom choisi par Fx le 30/12/2026.

## But

Le synthé de base de Fx pour jouer au Sylphyo : posé sur une piste vide, il répond aux gestes sans rien mapper. Un autre
membre a aussi un Sylphyo, d'où un profil de joueur à part des sons.

## Etat

- v0.2.2 (02/01/2027) : la fenêtre tient dans l'écran, barre des tâches et barre de titre comptées (une fenêtre trop grande est ramenée à l'ouverture, minimum à la
  moitié de la page), et la barre d'espace lance ou arrête la lecture de Live (`droz/fenetre.h`, PR `commun:` 482). Même son. L'espace n'est pas encore essayé dans Live.
- v0.2.1 (31/12/2026) : corrigé : après la fermeture, Live pouvait rester en mémoire et occuper un cœur (logo de l'en-tête, PR `commun:` 468, docs/PIEGES.md).
  Même son, même fenêtre. Pas encore essayé dans Live.
- v0.1.0 (30/12/2026) : palier « la voix au souffle ». Souffle, roulis, tangage, pitch-bend, profil de joueur, trois
  sons (Flûte, Lead chaud, Lead psy). Sons réglés à la mesure sur des gestes simulés, pas encore écoutés par Fx ni
  joués au Sylphyo.

- v0.2.0 (31/12/2026) : habillage végétal, fenêtre refaite (FICHE.md, « Interface »). Le son ne change pas. Pas encore vue
  par Fx dans Live.

## Decisions

- Forme (Fx, 30/12/2026) : plugin à part, moteur de Humus. Façade, gestes et sons propres au Sylphyo ; un progrès du
  moteur sert aux deux.
- Le moteur est utilisé par son chemin, sans y toucher. Tout le jeu est dans `src/Jeu.h`, en C++ pur, testé sans JUCE.
- Humus joue plein son sans message de souffle ; ici, pas de souffle = silence. Réglé dans `Jeu.h`, pas dans le moteur.
- Le moteur ne va qu'à 48 demi-tons de molette. `Jeu.h` lui envoie la hauteur déjà mise à l'échelle : une étendue de 96
  réglée dans l'instrument joue juste, bornée à quatre octaves.
- Les RPN reçus sont ignorés : l'étendue est celle qu'affiche le plugin.
- Source automatique : la première qui porte du souffle, gardée jusqu'à la prochaine préparation. Le Sylphyo peut envoyer
  le souffle en CC 11, CC 2 et pression à la fois.
- Un son est une recette dans le code ; les potards tournent autour. Changer de son ne déplace aucun potard.
- Le profil vit dans le projet. « Garder ce profil » l'écrit aussi dans `Droz/Roseau/profil.xml` (données de
  l'application), lu à la création d'une instance seulement.

- Deux pages gardées (0.2.0) : le profil se règle une fois, il n'est pas le son. Plus aucune liste déroulante.
- Une fenêtre d'avant la 0.2.0 n'est pas reprise (autres proportions) : `version_etat` 2, la taille repart à neuf.

## Le roseau

*Phragmites*, herbier du Smithsonian, CC0, NMNH-04360454 (Brisbane, C. T. White) :
`https://smithsonian-open-access.s3-us-west-2.amazonaws.com/media/nmnh/NMNH-04360454.jpg`. C'est la plante de droite de la
planche ; à gauche, son reflet. `planche/roseau.png` : rouge = clarté, vert = part de plumet, bleu = opacité ; les teintes
sont dans `src/Roseaux.cpp`. Les bandes de papier qui la tenaient sont comblées avec la plante prise juste au-dessus et juste
au-dessous. Script : dossier du projet Claude de Fx, `roseau/source/planche.py`.

Voir l'écran sans hôte : `Roseau_plugin_tests captures <dossier>` (repos, en jeu, page Profil).

## Relecture (second agent, 30/12/2026)

Quatre défauts trouvés, tous corrigés, testés côté `Jeu.h` (le contournement par un vrai hôte reste à essayer) : note coincée après un contournement par l'hôte, Ouverture à zéro qui
laissait encore le filtre bouger, ancienne position gardée quand on change le repos ou le CC d'un geste, message d'attente
absent après un changement de source. Rien laissé de côté.

0.2.0 (31/12/2026), rien de bloquant. Corrigé : image bornée à 1,5 fois la taille de base (11 ms par image à 2x), roseaux non
redessinés pour la colonne d'air, taille gardée quand un ancien état se charge fenêtre ouverte, arrêt fenêtre cachée. Laissé :
les teintes de plante sont écrites dans `Roseaux.cpp`, comme dans Humus et Canopée ; à mettre en commun dans `droz::ui`.

## Mesures (30/12/2026, machine de développement Linux)

- Montée du souffle de 1 à 100 en 6 s : 0,5 dB au plus par tranche de 9 ms.
- La à mi, roulis à plat : arrivé en moins de 10 ms (90 % du chemin). Roulis à fond : 0,76 s (90 %), 1 s (95 %).
- Charge : 0,8 % d'un cœur pour le moteur, 1,1 % pour le plugin entier. Latence : zéro.

## Suite

- Enregistrer le Sylphyo de Fx en MIDI et en faire le test de référence.
- Palier espace : délai et réverbe au tangage, trois autres sons.
