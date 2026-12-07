# Fiche : Droz Courbes

<!--
v0.5 ("V1" pour Zomban, 2026-12-07) : Courbes devient un hote, a la maniere de Stride.
Decisions de Zomban notees dans NOTES.md. Ce qui a ete suppose est note SUPPOSE dans "Questions ouvertes".
-->

## Intention

Faire bouger les réglages d'un synthé et de ses effets avec des courbes calées au tempo, sans passer par les CC : on charge le synthé (et ses effets) dans Courbes, on arme « Map », on touche un potard, et il devient une courbe. Une courbe au départ, un bouton + jusqu'à 8. Les courbes viennent de familles de formes (rampes, pompes, gates, organique, saccades, glissés acides...) et évoluent toutes seules d'une génération à l'autre en restant dans leur famille ; on change de famille seulement d'un clic. Pour la compo et le live, dans Bitwig d'abord, Ableton aussi.

## References d'ecoute

- Stride (Stride Engine) : on prend l'idée d'hôte avec « Map » (toucher un potard crée sa courbe), une courbe par réglage visé, les générateurs de mouvement (ondes organiques superposées, rampes pointées et bégaiements, échantillonneur-bloqueur polyrythmique, glissés façon 303, glitch) et les outils qui relient les courbes (miroir, variantes, mélange). On ne prend ni son look, ni ses noms, ni sa version FX, ni le pont Max for Live.
- ShaperBox : familles de formes et édition à la souris (points, tensions, marches). Pas son look ni ses effets audio.
- Les modulateurs de Bitwig : une modulation calée au tempo qu'on branche où on veut. On y ajoute les familles et l'évolution.

## Signal

- Entrée : notes MIDI, transmises au plugin chargé dans Courbes (et utilisées par le départ « Note »). Pas d'entrée audio.
- Chaîne hébergée : jusqu'à 4 plugins VST3 en série (un instrument puis des effets), chargés dans Courbes. Sa sortie audio est la sortie de Courbes. Latence annoncée = somme des latences de la chaîne.
- Par courbe (1 à 8) : position dans le cycle (Longueur, Décalage, Swing) -> valeur de la courbe -> plage Minimum à Maximum -> Lissage -> le réglage visé (cible Map) et, si « Sortie CC » est allumée, un CC MIDI.
- La valeur est réévaluée tous les 32 échantillons ; la chaîne hébergée est traitée par tranches de 32 échantillons au plus, pour qu'elle reçoive la modulation sans escalier.
- Évolution : toutes les N itérations ou toutes les N mesures, une nouvelle génération est tirée dans la même famille (garder, revenir, varier). « Autre famille » change de famille à la main.
- Sortie MIDI : les CC des courbes dont « Sortie CC » est allumée. Sortie audio : celle de la chaîne, ou le son test d'Écoute.
- Calé au tempo : oui. Hôte à l'arrêt : les courbes ne bougent pas, la chaîne hébergée continue de sonner (notes tenues, queues d'effets).

## Reglages en facade

Les réglages de la courbe 1. Les autres courbes ont les mêmes (`o2_...` à `o8_...`). Derrière : Mute, Solo, Grille, Ternaire, Décalage, Numéro et canal de CC, Swing, Départ, Fondu, Cadenas, et les réglages d'Évolution.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `o1_longueur` | Longueur | 1/32 à 32 mesures | 2 mesures | la durée d'un passage de la courbe : court = tremblement, long = lente montée |
| `o1_min` | Minimum | 0 à 100 % | 0 % | le bas de la course du réglage piloté |
| `o1_max` | Maximum | 0 à 100 % | 100 % | le haut de la course du réglage piloté |
| `o1_lissage` | Lissage | 0 à 200 ms | 2 ms | arrondit les marches et les sauts : à 0 des crans nets, plus haut un glissement |
| `o1_evolution` | Evolution | Non, Oui | Non | la courbe change d'une génération à l'autre, dans sa famille, au lieu de se répéter |
| `o1_sortie_cc` | Sortie CC | Non, Oui | Non | la courbe envoie aussi son CC MIDI, en plus du réglage mappé |
| `evol_mesures` | Evolution : tous les | 1/4 à 32 mesures | 1 mesure | la durée d'une génération quand le rythme est « toutes les N mesures » : long = changements rares et amples |

## Cas limites

- Silence en entree, puis reprise du son : sans objet pour Courbes ; la chaîne hébergée traite ses notes comme d'habitude.
- Niveau d'entree a 0 dBFS, reglages au maximum : Courbes n'ajoute pas de gain. Un plugin hébergé qui sort des valeurs non finies est coupé (sortie à zéro) au lieu de les laisser passer.
- Transport arrete, boucle, saut de position, changement de tempo : à l'arrêt les courbes ne bougent pas. Boucle ou saut : la position suit l'hôte, nouvelle génération pour l'évolution (sauf « Seed à chaque lecture »). Tempo : la longueur suit le tempo de l'hôte.
- Automation rapide d'un reglage : la valeur passe par le Lissage. Le réglage mappé reçoit la valeur toutes les 32 échantillons au plus.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : le tirage de l'évolution est semé par la position. La chaîne hébergée est préparée à la même fréquence et à la même taille de bloc que Courbes.
- Plugin hébergé introuvable à la réouverture du projet (désinstallé, autre machine) : son emplacement reste dans la chaîne, grisé, avec son nom ; les courbes gardent leur cible et reprennent quand il revient.
- Plugin hébergé chargé ou retiré pendant la lecture : la chaîne est échangée sans attendre côté audio ; au pire un bloc de silence.

## Qualite attendue

- Repliement : sans objet, Courbes ne traite pas l'audio lui-même.
- Charge : celle de la chaîne hébergée, plus un peu pour le découpage en tranches de 32 échantillons.
- Latence : celle de la chaîne hébergée, annoncée à l'hôte.
- Position neutre : aucune courbe mappée et Sortie CC éteinte : rien ne sort à part le son de la chaîne.
- Déterminisme : même position et même graine = même suite de courbes, à l'écoute comme à l'export.
- Résolution : réglage mappé en valeur continue (pas de crans). CC sur 7 bits.

## Comment on verifie

- Tests communs (sans plugin hébergé), pluginval niveau 5, et `tests/evolution.cpp` (transport, rythme, longueur, arrêt, déterminisme, seed, fondu, onglets liés, solo et mute, familles, évolution qui reste dans sa famille).
- A l'oreille, dans Bitwig puis Ableton : charger un synthé dans Courbes, Map puis toucher sa coupure, forme Pompes sur 1/4, puis Évolution sur 4 mesures. Le filtre suit la courbe sans cran ; la même suite revient en relançant au même endroit ; la famille ne change pas tant qu'on ne clique pas « Autre famille ».
- Sans rien charger : Écoute sur Oui.

## Hors perimetre

- Version FX (piste audio) : plus tard, si besoin.
- Mapping des appareils natifs d'Ableton (Max for Live).
- AU, CLAP, VST2 dans la chaîne hébergée : VST3 seulement.
- CC 14 bits.
- Plusieurs réglages pilotés par une même courbe : une courbe = un réglage, comme Stride.

## Questions ouvertes

- SUPPOSE : chaîne de 4 plugins au plus (1 instrument + 3 effets). A confirmer par Zomban.
- SUPPOSE : une courbe pilote un seul réglage (Map sur un réglage déjà mappé le reprend pour la courbe choisie).
- SUPPOSE : les projets v0.4 rouvrent avec leurs courbes ouvertes et « Sortie CC » allumée, pour qu'ils sonnent pareil.
- SUPPOSE : nombre d'itérations visibles dans le grand visuel, de 1 à 8, 4 par défaut.
- Pas encore testé dans Bitwig ni Ableton : hébergement, Map, fenêtres des plugins hébergés.
