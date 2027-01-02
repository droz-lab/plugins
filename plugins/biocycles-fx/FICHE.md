# Fiche : Droz Biocycles FX

<!--
2026-12-11 : demande de Zomban ("je voudrais pouvoir utiliser Biocycles sur tout type de piste", choix "Deuxieme plugin
Biocycles FX" de la carte du 2026-12-09). Meme code que Droz Biocycles (plugins/courbes/src, voir plugin.cmake), compile
en effet. Tout ce qui n'est pas ecrit ici est dans plugins/courbes/FICHE.md et vaut pour les deux.
-->

## Intention

Biocycles sur n'importe quelle piste : audio, instrument ou bus. On pose Biocycles FX comme un effet, on charge des effets dedans (filtre, delai, distorsion...), on arme « Map », on touche un potard, et ses courbes vivantes le font bouger au tempo. Même interface, mêmes familles, évolution, écosystèmes et ensembles que Biocycles ; seule différence : le son vient de la piste au lieu d'un synthé chargé dedans.

## References d'ecoute

- Droz Biocycles (plugins/courbes) : on prend tout, sauf l'instrument en tête de chaîne.
- Stride (Stride Engine), version effet : on prend l'idée d'un hôte d'effets piloté par des courbes. Pas son look.
- ShaperBox : des effets modulés au tempo sur une piste audio. Pas ses effets maison : chez nous, les effets sont ceux qu'on charge.

## Signal

- Entrée : l'audio de la piste (mono ou stéréo, la sortie a le même format). Notes MIDI : transmises au premier plugin de la chaîne et utilisées par le départ « Note », si le DAW en envoie à un effet.
- Chaîne hébergée : jusqu'à 4 effets VST3 en série. Le son de la piste entre dans le premier, la sortie du dernier remplace le son d'origine. Latence annoncée = somme des latences de la chaîne.
- Sans plugin chargé, ou pendant qu'on change la chaîne : le son de la piste passe tel quel.
- Courbes, évolution, écosystèmes, parties, sortie CC, export MIDI, sorties automatisables : identiques à Biocycles (voir plugins/courbes/FICHE.md).
- Écoute allumée : le son test remplace le son de la piste, pour entendre la courbe seule.
- Calé au tempo : oui.

## Reglages en facade

Les mêmes réglages que Biocycles, avec les mêmes identifiants (un ensemble ou un projet passe de l'un à l'autre). Ceux de la courbe 1 :

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `o1_longueur` | Longueur | 1/32 à 32 mesures | 2 mesures | la durée d'un passage de la courbe : court = tremblement, long = lente montée |
| `o1_potard` | Potard | 0 à 100 % | 50 % | le point autour duquel la courbe bouge : le tourner déplace toute la course |
| `o1_amount` | Amount | 0 à 100 % | 100 % (50 % après un Map) | de combien la courbe s'écarte du potard ; à 0 %, le réglage reste pile au potard |
| `o1_moins` | Minimum | -100 à 100 % | -50 % | jusqu'où la courbe descend, compté depuis le potard |
| `o1_plus` | Maximum | -100 à 100 % | 50 % | jusqu'où elle monte, compté depuis le potard ; plus petit que le minimum, elle s'inverse |
| `o1_lissage` | Lissage | 0 à 200 ms | 2 ms | arrondit les marches et les sauts : à 0 des crans nets, plus haut un glissement |
| `o1_evolution` | Evolution | Non, Oui | Non | la courbe change d'une génération à l'autre, dans sa famille, au lieu de se répéter |
| `o1_role` | Rôle | Libre, Unisson, Suiveuse, Réponse, Contraire, Canon, Écho | Libre | comment la courbe écoute sa référence |
| `o1_couplage` | Couplage | 0 à 100 % | 50 % | à quel point elle obéit à son rôle |
| `evol_mesures` | Evolution : tous les | 1/4 à 32 mesures | 1 mesure | la durée d'une génération quand le rythme est « toutes les N mesures » |

Telecommande : tous les reglages se pilotent aussi depuis TouchOSC, par Cosmogony (`plugins/cosmogony/touchosc/`).

## Cas limites

- Silence en entrée, puis reprise du son : sans chaîne, silence puis le son tel quel ; avec chaîne, ce que font les effets (queues de délai et de réverbe gardées).
- Niveau d'entrée à 0 dBFS, réglages au maximum : Biocycles FX n'ajoute aucun gain ; une valeur non finie sortie d'un effet hébergé est remplacée par le son d'origine.
- Transport arrêté, boucle, saut de position, changement de tempo : comme Biocycles ; à l'arrêt, les courbes ne bougent pas et le son traverse toujours la chaîne.
- Automation rapide d'un réglage : comme Biocycles.
- 44,1 à 192 kHz, blocs de 16 à 2048 échantillons, mono : la chaîne reçoit le mono sur ses deux canaux, et seul le canal gauche de sa sortie ressort.
- Un instrument chargé dans la chaîne : accepté ; il ne sonne que si le DAW envoie des notes à l'effet (Bitwig oui, Ableton non).
- Ableton : un effet audio ne peut pas sortir de MIDI. Pour la Sortie CC, utiliser Biocycles (instrument).
- Biocycles et Biocycles FX gardent leurs courbes, ensembles et réglages du poste dans le même dossier « Droz/Droz Courbes ».

## Qualite attendue

- Repliement : sans objet, Biocycles FX ne traite pas l'audio lui-même.
- Charge : celle de la chaîne hébergée, plus le découpage en tranches de 64 échantillons.
- Latence : celle de la chaîne hébergée, annoncée à l'hôte. Chaîne vide : aucune.
- Position neutre : rien de chargé : le son ressort identique, à l'échantillon près.
- Déterminisme : comme Biocycles.

## Comment on verifie

- Tests communs, pluginval niveau 5. Le code étant celui de Biocycles, `plugins/courbes/tests` couvre les courbes.
- A l'oreille, dans Bitwig puis Ableton : une boucle de batterie de `boucles/` sur une piste audio, Biocycles FX dessus, un filtre chargé dedans, Map puis toucher sa coupure, famille Pompes sur 1/4 : le filtre pompe au tempo. Retirer le filtre : la boucle ressort identique.

## Hors perimetre

- Effets propres à Biocycles FX : il n'a pas de son à lui, tout vient des plugins chargés.
- Sidechain : plus tard, si besoin.
- Mélange sec / traité : à régler dans les effets chargés pour l'instant.
- Ce qui est hors périmètre de Biocycles l'est aussi ici.

## Questions ouvertes

- SUPPOSE : même interface que Biocycles, titre « Biocycles FX », emplacements « + Effet ».
- SUPPOSE : pas de réglage Sec / Traité dans Biocycles FX : à ajouter si Zomban le demande.
- SUPPOSE : les deux plugins partagent le dossier de données et le tuto (vu une fois pour les deux).
- Pas encore testé dans Bitwig ni Ableton.
