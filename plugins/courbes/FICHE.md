# Fiche : Droz Courbes

<!--
Fiche écrite après coup (plugin d'avant la méthode), à partir du code et de NOTES.md.
Elle décrit la v0.4.0 telle qu'elle est. Ce qui a été supposé est noté SUPPOSE dans "Questions ouvertes".
-->

## Intention

Dessiner ou générer des courbes calées au tempo et les envoyer en MIDI CC, pour faire bouger n'importe quel réglage d'un autre plugin ou du DAW. 8 courbes à la fois, une par onglet, rangées par familles de formes (rampes, pompes, marches, rebonds, gates, hasard...). Un mode Évolution fait varier les courbes toutes seules d'un cycle à l'autre, de façon rejouable. Pour la compo et le live, dans Bitwig d'abord, Ableton aussi.

## References d'ecoute

- ShaperBox : on prend les familles de formes et l'édition de courbe à la souris (points, tensions, marches). On ne prend ni son look ni ses effets audio : Courbes n'a pas de son, il pilote autre chose.
- Les LFO et modulateurs de Bitwig : on prend l'idée d'une modulation calée au tempo qu'on branche où on veut. On y ajoute les familles, le tirage au hasard et l'évolution.

## Signal

- Entrée : aucune entrée audio. Notes MIDI seulement si le départ d'un onglet est réglé sur Note.
- Position et tempo de l'hôte lus à chaque bloc.
- Par onglet (8) : position dans le cycle (Longueur, Décalage, Swing) -> valeur de la courbe -> plage Minimum à Maximum -> Lissage -> un CC MIDI (numéro et canal de l'onglet). Valeur réévaluée tous les 32 échantillons, envoyée seulement quand elle change.
- Mute et Solo par onglet. Évolution : à chaque cycle ou toutes les N mesures, la courbe est gardée, variée ou changée de famille, avec un fondu vers la suivante.
- Sortie MIDI : les CC, sur un seul port. Sortie audio : silencieuse, sauf Écoute (son test dont le volume suit la courbe).
- Latence : nulle. Calé au tempo : oui. Hôte à l'arrêt : rien n'est envoyé.

## Reglages en facade

Les 6 réglages principaux de l'onglet 1. Les 7 autres onglets ont les mêmes (`o2_...` à `o8_...`). Derrière : Mute, Solo, Grille, Ternaire, Décalage, Canal, Swing, Départ, Fondu, Cadenas, et tous les réglages d'Évolution (rythme, chances, intensité, poids par famille).

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `o1_longueur` | Longueur | 1/32 à 32 mesures | 2 mesures | la durée d'un passage de la courbe : court = tremblement, long = lente montée |
| `o1_cc` | Numéro de CC | 0 à 127 | 20 | le réglage visé change (celui qui écoute ce CC) |
| `o1_min` | Minimum | 0 à 100 % | 0 % | le bas de la course du réglage piloté |
| `o1_max` | Maximum | 0 à 100 % | 100 % | le haut de la course du réglage piloté |
| `o1_lissage` | Lissage | 0 à 200 ms | 2 ms | arrondit les marches et les sauts : à 0 des crans nets, plus haut un glissement |
| `o1_evolution` | Evolution | Non, Oui | Non | la courbe se met à varier d'un cycle à l'autre au lieu de se répéter |

## Cas limites

- Silence en entree, puis reprise du son : sans objet, pas d'entrée audio.
- Niveau d'entree a 0 dBFS, reglages au maximum : sans objet. Un CC reste entre 0 et 127, la plage Minimum à Maximum le borne.
- Transport arrete, boucle, saut de position, changement de tempo : à l'arrêt rien ne joue, ni CC ni évolution (la prochaine courbe s'affiche quand même). Boucle ou saut : la position dans le cycle suit l'hôte, et pour l'évolution c'est une nouvelle itération, pas un retour à la courbe de départ (sauf option "Seed à chaque lecture"). Tempo : la longueur suit le tempo de l'hôte.
- Automation rapide d'un reglage : la valeur passe par le Lissage, le CC n'est envoyé que s'il change. Changement de courbe par l'évolution : fondu réglable (50 % d'un cycle par défaut).
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : le tirage de l'évolution est semé par la position, donc le même endroit du morceau donne la même suite quelle que soit la taille de bloc.

## Qualite attendue

- Repliement : sans objet, pas de traitement audio.
- Charge : faible. L'évolution est calculée dans le fil audio sans allocation.
- Latence : nulle.
- Position neutre : tous les onglets en Mute, aucun CC ne sort.
- Déterminisme : même position et même graine = même suite de courbes, à l'écoute comme à l'export.
- Résolution : CC sur 7 bits (128 valeurs). Sur un réglage fin, les crans peuvent s'entendre.

## Comment on verifie

- Tests communs, pluginval niveau 5, et `tests/evolution.cpp` (transport, rythme, longueur, arrêt, déterminisme, seed, fondu, onglets liés, solo et mute).
- A l'oreille, dans un DAW : un CC branché sur la coupure d'un filtre, une forme Pompes sur 1/4, puis Évolution allumée sur une boucle de 4 mesures. On doit entendre le filtre suivre la courbe sans cran ni décalage, et retrouver la même suite en relançant au même endroit.
- Sans rien brancher : Écoute sur Oui.

## Hors perimetre

- CC 14 bits.
- Modulation directe d'un réglage du DAW sans passer par un CC.
- Traitement audio.
- Reprise des réglages de la v0.1 (identifiants abandonnés, voir NOTES.md).

## Questions ouvertes

- SUPPOSE : les 6 réglages en façade sont ceux de l'onglet 1 du tableau. A confirmer par Zomban.
- SUPPOSE : références ShaperBox et modulateurs Bitwig. A compléter par Zomban.
- Pas encore testé dans Bitwig ni Ableton : routage du CC, voir "Utilisation" dans NOTES.md.
- Habillage Droz : le plugin a son propre look (onglets, insectes, logo). A rapprocher de `docs/HABILLAGE.md`, à voir avec Zomban.
