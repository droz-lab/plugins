# Fiche : Humus

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Une ligne "A REMPLIR" encore presente = fiche incomplete. Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

## Intention

Un synthé qui tient chaque rôle de Compost (basse, accords, arpège, mélodie, nappe, contrechant, FX, plus tard
batterie), aussi complet que les grands mais léger, et dont chaque réglage porte un nom qui dit ce qu'on va entendre.
Pour composer et jouer en live, par quelqu'un qui ne connaît pas le vocabulaire du sound design. Cette version 0.2.0
est le palier 1, la voix : un moteur analogique, un filtre, des enveloppes à gestes, une saturation, et le rôle
Basse. Elle doit tenir une basse psytrance et une ligne acid. On s'arrête là : pas de seconde couche, pas d'effets.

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

- Entrée : notes MIDI (note on, note off, CC 120 et 123). Pas d'entrée audio.
- Rôle Basse : une seule note à la fois, la dernière jouée ; quand on la relâche, on revient à la note encore tenue.
  Rôle Libre : huit notes en accord.
- Chaque voix : oscillateur analogique (dent de scie, carré, impulsion, en continu par Forme ; un seul, ou sept
  désaccordés et étalés gauche-droite par Épaisseur) -> filtre (échelle 24 dB qui sature, ou variables d'état
  12 dB : passe-bas, passe-bande, passe-haut) -> niveau. Deux enveloppes par voix, niveau et filtre, dessinées par
  le Geste et étirées par Durée.
- Gestes : Frappé (part d'un coup, s'éteint seul), Pincé (part d'un coup, résonne longtemps), Soufflé (monte en
  douceur, tient), Frotté (monte lentement, tient plein), Tenu (plein tant que la note est tenue, seul le filtre
  retombe : le geste de l'acid).
- Hauteur : glissé d'une note à l'autre. Glissé à zéro : chaque note repart. Sinon, en « Notes liées », deux notes
  qui se chevauchent glissent sans réattaquer (le slide d'une 303) ; en « Toujours », toute note glisse depuis la
  précédente.
- Accent : une note de vélocité 100 ou plus est accentuée. Elle sort plus fort, ouvre plus le filtre et le referme
  plus vite.
- Départ d'onde : remis à zéro (chaque note a la même attaque, pour une basse) ou libre (tirage semé).
- Vol de voix : la voix reprise s'éteint en 4 ms pendant que la nouvelle note part sur une voix neuve. Pas de clic,
  pas de retard.
- Somme des voix (milieu et côtés) -> en rôle Basse, les côtés sont coupés sous 150 Hz : le grave reste au centre
  -> saturation (tangente hyperbolique, niveau compensé) -> volume lissé (20 ms) -> sortie stéréo.
- En dessous de 70 kHz, tout le moteur tourne à deux fois la fréquence de l'hôte, puis un filtre demi-bande ramène
  le son : le repliement des oscillateurs, du filtre et de la saturation tombe hors de l'audible.
- Les notes partent à l'échantillon près, quelle que soit la taille du bloc. Latence annoncée nulle (le filtre
  demi-bande retarde de quelques échantillons, sans voie directe à aligner). Pas de lien au tempo.

## Reglages en facade

Une seconde page, « Jeu », porte le reste : voir sous le tableau.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| a_forme | Forme | 0 à 100 % | 0 % | De la dent de scie (pleine, brillante) au carré (creux, boisé) à 50 %, puis à l'impulsion fine (nasale). |
| a_epaisseur | Épaisseur | 0 à 100 % | 0 % | À zéro, un seul oscillateur, net. En montant, sept oscillateurs se désaccordent : le son s'élargit et bat. |
| f1_coupure | Coupure | 20 Hz à 20 kHz | 300 Hz | Le son s'ouvre (clair) ou se ferme (sourd). |
| f1_resonance | Résonance | 0 à 100 % | 25 % | Le filtre chante à sa coupure. Tout en haut, le filtre en échelle siffle seul. |
| f1_env | Balayage | 0 à 100 % | 55 % | De combien le filtre s'ouvre à chaque note avant de retomber : le « wah » d'une basse ou d'une ligne acid. |
| duree | Durée | 0 à 100 % | 50 % | Étire le geste : court et sec à gauche, long à droite (de 8 fois plus court à 8 fois plus long). |
| saturation | Saturation | 0 à 100 % | 20 % | Du propre au tordu : le son grossit, se compresse et gagne des aigus, à niveau à peu près égal. |
| volume | Volume | -60 à 0 dB | -6 dB | Le niveau de sortie. Tout en bas : silence. |

Page « Jeu » (identifiant, nom, choix ou plage, valeur par défaut en premier ou entre parenthèses) :

- `role`, Rôle : Basse, Libre. Basse : une note à la fois, grave au centre. Libre : huit notes en accord.
- `geste`, Geste : Frappé, Pincé, Soufflé, Frotté, Tenu. La façon dont la note naît et s'éteint.
- `f1_type`, Filtre : Échelle 24 dB, Passe-bas 12 dB, Passe-bande, Passe-haut. L'échelle sature et grogne, les trois
  autres restent propres.
- `glisse`, Glissé : 0 à 1000 ms (0). Le temps pour passer d'une note à la suivante.
- `glisse_mode`, Quand glisser : Notes liées, Toujours. Voir Signal.
- `accent`, Accent : 0 à 100 % (50). La force des notes accentuées (vélocité 100 et plus).
- `f1_suivi`, Suivi : 0 à 100 % (50). Le filtre s'ouvre avec la hauteur de la note. À 100 %, chaque note a la même
  couleur.
- `a_phase`, Départ d'onde : Remis à zéro, Libre. Voir Signal.

## Cas limites

- Aucune note : silence exact. Après la dernière note : silence exact une fois le relâchement fini (le moteur
  s'arrête et vide ses filtres).
- Niveau maximal : huit voix, résonance à fond, saturation à fond. La saturation borne la somme à 0 dBFS par
  construction, puis le volume ne fait que baisser. Une valeur non finie remet le moteur à neuf et sort du silence.
- Résonance à fond sur le filtre en échelle : il siffle seul à sa coupure, borné par sa propre saturation. Voulu.
- Changement de filtre, de geste ou de rôle pendant une note : pris tout de suite. Le changement de rôle relâche
  les notes en cours. Un léger saut est possible au changement de filtre (le nouveau filtre reprend l'état de l'ancien).
- Plus de voix libre (huit notes tenues plus quatre fondus en cours) : la voix la plus éteinte est reprise net.
- Transport arrêté, boucle, saut de position, changement de tempo : sans effet, le plugin ne lit pas la position de
  l'hôte. Une note tenue quand l'hôte s'arrête sonne jusqu'à son note off, ou jusqu'à un CC 123 ou 120.
- Automation rapide : chaque réglage continu est lissé (8 ms dans le moteur, 20 ms pour le volume).
- 44,1 à 192 kHz, blocs de 16 à 2048, mono (somme des deux canaux, à -6 dB) : même son. À partir de 88,2 kHz le
  moteur ne double plus sa fréquence.
- Projet enregistré avec la 0.1.0 : il se rouvre, le volume est gardé, les nouveaux réglages prennent leur valeur
  par défaut. Le son change (la 0.1.0 n'était qu'une dent de scie brute).

## Qualite attendue

- Repliement : oscillateurs corrigés sur quatre échantillons (PolyBLEP à B-spline) et calculés à deux fois la
  fréquence de l'hôte, filtre demi-bande à 106 dB de réjection. Mesuré dans `tests/moteur_tests.cpp` : une dent de
  scie à 5 kHz, aucune raie hors harmoniques au-dessus de -70 dB (mesure : -72 dB).
- Charge, mesurée par `Humus_demo charge` sur la machine de test : 1 % d'un cœur pour une basse, 5 à 7 % dans le pire
  cas (huit notes tenues, sept oscillateurs chacune). Cible du projet : huit instances d'un Set Compost sans
  craquement sur un portable modeste ; à mesurer sur le X13 face à Hive.
- Latence annoncée nulle. Rendu déterministe (le tirage des phases est semé).
- Position neutre : saturation à 0 % et filtre ouvert, l'oscillateur passe presque intact (la saturation reste une
  tangente à gain 1, donc très légèrement arrondie sur les crêtes).

## Comment on verifie

- Tests communs et pluginval (Verdict), plus les tests du moteur (`humus_moteur_tests`) : silence exact, bornes,
  vol de voix sans clic, glissé, accent, grave au centre, automation sans clic, réjection du demi-bande,
  repliement.
- `Humus_demo rendus <dossier>` écrit les phrases à écouter : `basse-psy.wav` (145 BPM, fa dièse, seule, et
  `basse-psy-kick.wav` avec un kick de synthèse), `acid.wav` (138 BPM, 16 pas avec slides et accents ; 8 mesures en dent
  de scie puis 8 en carré plus saturé, la coupure s'ouvre et se referme sur chaque moitié), et
  les mêmes phrases en `.mid` pour les jouer dans Live sur Hive et Acid V.
- À l'oreille, face à Hive (basse) et Acid V (acid), mêmes notes, niveaux égalisés : l'attaque de la basse est-elle
  aussi nette et régulière ? Le filtre crie-t-il sans devenir aigre ? Le slide et l'accent se comportent-ils comme
  attendu ?

## Hors perimetre

La suite du plan, dans l'ordre des paliers : wavetable, FM, seconde couche, grave, bruit, second filtre et routage,
rôles Mélodie et Nappe, macros de Compost (2), modulation glissée et écran central (3), effets (4), façade à thème
et presets (5), atelier complet (6), autres rôles, samples et batterie (7), moteur embarqué dans Compost (8). Pas de
pitch bend, pas de pédale, pas de MPE pour l'instant. L'habillage est celui de la charte, avec les mots techniques
simples : la façade à thème vient au palier 5, après une maquette.

## Questions ouvertes

- SUPPOSE : le rôle Basse veut dire une note à la fois et le grave au centre. Le rôle Libre garde huit voix pour
  essayer le moteur en accords en attendant les rôles Mélodie et Nappe.
- SUPPOSE : le filtre en échelle est le modèle à quatre étages à transistors (type Moog), pas l'échelle à diodes
  d'une 303. Il crie et sature, mais n'a pas exactement le grain d'une 303. À juger à l'écoute face à Acid V ; une
  échelle à diodes peut s'ajouter comme cinquième type de filtre.
- SUPPOSE : l'accent se déclenche à partir de la vélocité 100, comme le veut l'usage des séquences acid dans Live.
- SUPPOSE : la saturation est après le filtre, sur la somme des voix (comme une pédale derrière le synthé). Elle
  deviendra le premier étage du moteur d'effets au palier 4.
- SUPPOSE : les noms affichés restent sobres (Coupure, Résonance, Balayage). Les mots imagés du thème arrivent au
  palier 5 ; seuls les noms affichés changeront, pas les identifiants.
- SUPPOSE : le volume ne dépasse pas 0 dB. Il deviendra la macro Volume (CC 7) que Compost pilote.
