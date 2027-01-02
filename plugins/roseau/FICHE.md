# Fiche : Roseau

Nom choisi par Fx le 30/12/2026. `cible`, `code`, nom et dossier ne changent plus.
Cahier des charges validé par Fx le 30/12/2026 (forme : plugin à part, moteur de Humus).

## Intention

Un synthé à souffle qui se joue au Sylphyo sans rien mapper : on le pose sur une piste vide et on souffle. Le souffle fait
naître, grandir et mourir le son, comme sur un instrument à vent. Pour la compo et le live, en lead mono.

## References d'ecoute

- Respiro (Imoxplus) : ses durées de glissé (20 ms au plus court, 1 s au plus long) et la réponse au souffle. Pas sa
  modélisation acoustique.
- SWAM (Audio Modeling) : un geste par contrôleur, le portamento au roulis. Pas l'imitation d'un vrai instrument.
- Couleur cherchée par Fx : rond, chaud, presque un son pur, doux. Ni nasal, ni métallique, ni dur.

## Signal

- MIDI, tous les canaux confondus. Pas d'entrée audio.
- Souffle (CC 11, CC 2 ou pression, trouvé tout seul) -> courbe -> lissage -> volume et ouverture du filtre.
- Roulis (CC 76) -> temps de glissé, de 20 ms à la valeur du potard Glissé.
- Tangage (CC 75, 64 à l'horizontale, zone neutre) -> timbre et éclat.
- Pitch-bend -> hauteur, étendue réglée dans le plugin. Vélocité et slider (CC 1, 12, 13) : sans effet.
- Notes -> moteur de Humus, utilisé par son chemin (`plugins/humus/src/moteur`), rôle Mélodie, geste Tenu, une note à la fois.
- Volume -> sortie stéréo (ou mono), bornée à 0 dBFS par la saturation du moteur.
- Latence annoncée : zéro. Rien n'est calé au tempo.

## Reglages en facade

Les potards partent du son choisi (menu `son` : Flûte, Lead chaud, Lead psy) : au milieu, le son tel quel.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| ouverture | Ouverture | 0 à 100 % | 50 % | de combien le souffle ouvre le filtre : à 0 il ne joue que sur le volume |
| eclat | Éclat | 0 à 100 % | 50 % | du sourd au brillant, à souffle égal |
| timbre | Timbre | 0 à 100 % | 50 % | la forme de l'onde, du plus pur au plus riche |
| epaisseur | Épaisseur | 0 à 100 % | 0 % | un oscillateur, puis sept de plus en plus désaccordés |
| chaleur | Chaleur | 0 à 100 % | 50 % | la saturation, du propre au gras |
| glisse | Glissé | 20 à 3000 ms | 1000 ms | le glissé le plus long, roulis à fond |
| tangage | Tangage | 0 à 100 % | 50 % | de combien pencher l'instrument change le timbre |
| volume | Volume | -60 à 0 dB | -6 dB | le niveau de sortie |

Page Profil (l'instrument et le joueur, gardée à part des sons, rappelable sur chaque nouvelle piste) : `souffle_source`,
`souffle_courbe`, `souffle_lissage`, `glisse_min`, `glisse_courbe`, `roulis_repos`, `cc_glisse`, `tangage_zone`,
`cc_timbre`, `molette`.

## Interface

- Fenêtre : ramenée à l'ouverture si elle dépasse l'écran, barre des tâches et barre de titre comptées ; le projet garde sa taille pour un écran plus grand. Barre d'espace : lance ou arrête la lecture de Live (Windows).

Habillage végétal (Fx, 31/12/2026 : « végétalisons le roseau dès que possible »), 1100 x 640. Tout est symétrique.

- De chaque côté, un vrai roseau d'herbier et son reflet. Le souffle les éclaire en montant de la base au plumet (0,4 s) ;
  le tangage les écarte ou les redresse. Dans le silence ils restent visibles.
- Au milieu, la colonne d'air : le souffle naît au centre, en orange, et s'en va vers les roseaux (3 s). Dessous, le roulis
  avec le glissé qu'il donne, et le tangage.
- Page Jouer : les trois sons en boutons, puis Le son (timbre, éclat, épaisseur, chaleur), Les gestes (ouverture, glissé,
  tangage) et Sortie. Page Profil, à la même place : la source du souffle en boutons, puis Souffle, Tangage, Roulis, Hauteur.

## Cas limites

- Silence en entree, puis reprise du son : pas de souffle = silence exact, même touches enfoncées. Aucun souffle reçu
  depuis l'ouverture : silence, et l'interface le dit. Source « Sans souffle (clavier) » pour essayer au clavier.
- Niveau d'entree a 0 dBFS, reglages au maximum : pas d'entrée ; la sortie reste sous 0 dBFS.
- Transport arrete, boucle, saut de position, changement de tempo : sans effet. CC 120 et 123 relâchent les notes, CC 121
  remet les gestes au repos.
- Automation rapide d'un reglage : lissée. Changer de son en jouant : fondu de moins de 60 ms.
- Une note relâchée alors qu'on souffle encore : le son tient jusqu'à 120 ms pour laisser venir la suivante.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : même son, même rendu quelle que soit la taille de bloc.

## Qualite attendue

Repliement : celui de Humus (calcul à la fréquence double sous 70 kHz). Charge : moins de 3 % d'un cœur pour une voix.
Latence zéro. Souffle sur 7 bits : une montée lente ne laisse entendre aucun escalier.

## Comment on verifie

- `roseau_jeu` (tests sans JUCE) : silence exact sans souffle, 60 s de souffle tenu, montée lente sans marche, glissé court à
  plat et long roulis à fond, notes liées sans trou, source du souffle trouvée seule, rendu indépendant du bloc.
- `Roseau_demo rendus <dossier>` : la même phrase jouée par gestes simulés, pour chaque son. À remplacer par un vrai
  enregistrement MIDI du Sylphyo de Fx dès qu'il existe.
- Puis Fx le joue au Sylphyo dans Live.

## Hors perimetre

- Délai et réverbe (palier suivant, avec le tangage), trois autres sons (basse glissée, pad soufflé, voix).
- Android et iPad (paliers 4 et 5).
- Imitation acoustique, polyphonie, MPE, arpégiateur, éditeur de tables.

## Questions ouvertes

- SUPPOSE : le tangage va vers le clair quand on lève l'instrument (CC 75 au-dessus de 64).
- SUPPOSE : 120 ms de tenue entre deux notes suffisent. À vérifier sur un enregistrement du Sylphyo.
- SUPPOSE : les trois premiers sons sont Flûte, Lead chaud et Lead psy.
