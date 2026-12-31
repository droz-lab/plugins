# Mesures de l'etape DB : suite des FX (moteur 0.38.0)

Echo, coupure, descente de 808, balayage : quatre options de la voix FX, coupees par defaut. Toutes les formes de la base (11), forme en boucle, 4/4, jeu Transitions, montee de 4 mesures. Avant (0.1.50, moteur 0.37.0) : les options n'existent pas ; c'est aussi ce que joue la 0.1.51 options coupees. Apres : l'option allumee.

| Mesure | Avant (options coupees) | Apres (option allumee) |
|---|---|---|
| Echo : parties de 8 mesures (74) avec la frappe 42 sur le 3e temps de la derniere mesure | 0 % | 100 % |
| Coupure : passages vers une partie plus forte (28) precedes d'une mesure coupee, frappe 43 tenue | 0 % | 100 % |
| Descente : entrees plus fortes (28) avec la frappe 44 d'une mesure sur le premier temps | 0 % | 100 % |
| Balayage : tranches de 8 mesures hors montee, parties de 16 mesures (118), avec la frappe 45 tenue 8 mesures | 0 % | 100 % |
| Balayage : courbe au sommet au milieu de la tranche, puis revenue a 0 | 0 % | 100 % |
| Balayage : impacts ajoutes | 0 | 0 |
| Frappes 42 a 45 en tout | 0 | 248 |

Les quatre options ensemble, montee de 8 mesures, par jeu (Discret / Transitions / Plein) :

| Mesure | Parties de 8 mesures | 16 mesures | 32 mesures |
|---|---|---|---|
| Frappes par partie (au plus) ; le plugin en garde 512 | 5 / 6 / 128 | 6 / 7 / 129 | 8 / 9 / 131 |
| Rampes de la courbe par partie (au plus) ; le plugin en garde 16 | 2 | 6 | 10 |

- Frappes 36 a 41 et courbe (hors balayage) identiques a l'avant quand une option s'allume, trois jeux, parties de 8, 16 et 32 mesures : oui.
- Deterministe (la meme forme recomposee donne les memes frappes, rampes et coupures) : oui.

Recettes d'ecoute `recettes/ecoute/db-fx/` (couplet-refrain deux fois, 2 mesures coupees) :

| Dans les mesures coupees | 03 sans coupure | 04 avec coupure |
|---|---|---|
| Notes de la basse et de l'arpege qui sonnent | 48 | 0 |
| Frappes de batterie | 26 | 26 |

Les accords se taisent de meme a l'export MIDI et dans le plugin (tests "fx DB" du moteur et `etapeDB` du plugin).
