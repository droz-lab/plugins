# Fiche : Markov

<!--
Fiche écrite après coup (plugin d'avant la méthode), à partir du code, de NOTES.md et du mode d'emploi.
Elle décrit la v0.1.0 telle qu'elle est. Ce qui a été supposé est noté SUPPOSE dans "Questions ouvertes".
-->

## Intention

Un générateur de mélodies MIDI pour 8 synthés à la fois : chaque piste choisit ses notes avec une chaîne de Markov sur les degrés de la gamme, et son rythme sur une grille de pas. Il sert en compo, pour trouver des suites de notes qu'on n'aurait pas écrites, puis les garder : même graine et mêmes réglages redonnent les mêmes notes. Il ne fait pas de son lui-même, sauf une petite écoute de test.

## References d'ecoute

- Séquenceurs à probabilités (chance de jouer par pas, vélocité tirée dans un écart) : on prend l'idée de la grille qu'on dessine. On ne prend pas le hasard libre : ici tout est rejouable à l'identique.
- Générateurs mélodiques par chaîne de Markov : on prend la matrice de passage d'une note à l'autre, visible et modifiable à la souris, et l'apprentissage depuis un clip. On ne prend pas l'apprentissage sur de gros corpus.
- Aucun plugin précis n'a été donné comme cible par yoy : voir "Questions ouvertes".

## Signal

- Entrée : MIDI seulement (pour l'apprentissage). Pas d'entrée audio.
- Position et tempo de l'hôte lus à chaque bloc, comparés en échantillons.
- Par piste (8) : grille de 1 à 32 pas à la division choisie (1/4 à 1/32, triolets compris) -> le pas joue ou non (chance du pas, ou mode Chaîne) -> degré tiré dans la matrice (ordre 1 ou 2, température) -> hauteur la plus proche de la note précédente dans la tessiture -> note MIDI placée à l'échantillon près, vélocité tirée autour de la valeur du pas.
- Sortie MIDI : un seul port, piste n sur le canal n. Une note à la fois par piste.
- Sortie audio : stéréo, silencieuse sauf si Écoute est activée (une voix sinus par piste, volume lissé, limiteur).
- Latence : nulle. Calé au tempo : oui, ne joue que quand l'hôte joue.

## Reglages en facade

Les 6 réglages globaux. Derrière, par piste : active, note min et max, nombre de pas, division, durée, chances du mode Chaîne, matrice et grille de pas. Et aussi : gamme personnalisée, Apprendre, Écoute et son volume, Régénérer, Réinitialiser.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `gamme` | Gamme | 10 gammes : majeur, mineur, modes, pentatonique, chromatique, personnalisée | Majeur | les notes possibles changent, la couleur de la mélodie avec |
| `tonique` | Tonique | 12 notes | Do | tout se transpose |
| `graine` | Graine | 1 à 9999 | 1 | une autre suite de notes et de rythmes, toujours la même pour une graine donnée |
| `temperature` | Température | 0,1 à 4 | 1 | à gauche des mélodies prévisibles, à droite plus aléatoires |
| `ordre` | Ordre | Ordre 1, Ordre 2 | Ordre 1 | en ordre 2 la note dépend des deux précédentes : les motifs appris ressortent mieux |
| `rythme` | Rythme | Pas à pas, Chaîne | Pas à pas | en Chaîne la chance de jouer dépend du pas d'avant : des grappes de notes et des respirations |

## Cas limites

- Silence en entree, puis reprise du son : sans objet, pas d'entrée audio. Sans MIDI entrant, rien n'est appris et la matrice ne bouge pas.
- Niveau d'entree a 0 dBFS, reglages au maximum : sans objet pour le MIDI. L'écoute intégrée passe par un limiteur, sa sortie reste finie.
- Transport arrete, boucle, saut de position, changement de tempo : à l'arrêt, plus de notes et un note-off est envoyé. Boucle ou saut : note-off, puis la chaîne est rejouée en silence depuis le pas 0 jusqu'à la position (65 536 pas au plus), donc la boucle rejoue la même suite. Avant le pas 0 (pré-roll) rien ne joue. Tempo ou position absents : rien ne joue. Changement de tempo : les pas suivent la position de l'hôte.
- Automation rapide d'un reglage : matrice, gamme ou température changées en cours de lecture ne recalculent rien, la chaîne continue depuis la note en cours. Graine, division ou activation d'une piste relancent son calcul. Pas de note bloquée : note-off garanti tant que l'hôte appelle le plugin, y compris en contournement.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : mêmes notes aux mêmes positions quelle que soit la taille de bloc (hasard à compteur). La sortie audio ne sert qu'à l'écoute.

## Qualite attendue

- Repliement : aucune source non linéaire dans le chemin MIDI. L'écoute intégrée (sinus, limiteur tanh) n'est pas faite pour être enregistrée.
- Charge : négligeable en lecture. Le coût est borné après un saut (65 536 pas rejoués au plus).
- Latence : nulle.
- Position neutre : toutes les pistes éteintes, aucune note ne sort.
- Déterminisme : même graine, mêmes réglages, même position = mêmes notes, à l'écoute comme à l'export.

## Comment on verifie

- Tests du plugin : `markov_moteur` (moteur seul) et `markov_plugin` (plugin entier), plus les tests communs et pluginval niveau 5.
- A l'oreille, dans un DAW : un synthé par piste sur les canaux 1 à 8, boucle de 4 mesures. La boucle doit rejouer la même suite à chaque passage, et l'export doit sonner comme l'écoute. Aucune note ne doit rester tenue à l'arrêt, sur un saut ou en éteignant une piste.
- Sans synthé : cocher Écoute.
- Pas de boucle audio dans `boucles/` : le plugin ne traite pas de son.

## Hors perimetre

- 8 ports MIDI séparés (impossible avec JUCE 9.0.6, voir NOTES.md).
- Export MIDI par glisser-déposer vers le DAW.
- Mode "évolution" (la boucle varie d'un passage à l'autre).
- Matrice d'ordre 2 modifiable à la souris.
- Accords : une piste joue une note à la fois.

## Questions ouvertes

- SUPPOSE : usage visé = compo, pas le live. A confirmer par yoy.
- SUPPOSE : pas de plugin de référence précis. A donner par yoy (un ou deux noms, ce qu'on en prend ou non).
- SUPPOSE : les 6 réglages en façade sont les 6 réglages globaux. A confirmer par yoy.
- Pas encore essayé dans un vrai DAW (Ableton, Reaper) : routage par canal, boucles, export. Voir NOTES.md.
