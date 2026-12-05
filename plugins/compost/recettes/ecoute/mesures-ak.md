# Mesures de l'etape AK (messages de controle)

Produit par `compost_moteur_messages savoir recettes` (moteur 0.29.0). Regle 17 de paliers/CHAINE-6.md : avant (0.1.28, aucun message) et apres. 85 recettes d'ecoute avec une batterie.

| Essai | Pieces | CC avant | Kicks ou le CC descend (par role) | Retours complets avant le kick suivant | Messages par noire (moyenne / plus) | Etendue | Correlation avec la tension |
|---|---|---|---|---|---|---|---|
| ducking | 85 | 0 | 3146 sur 3146 (100 %) | 2572 sur 2572 (100 %) | 11.5 / 32 | 51 a 127 | - |
| tension | 85 | 0 | - | - | 4.4 / 18 | 19 a 121 | 0.999 (la plus faible, 85 pieces) |
| arche | 85 | 0 | - | - | 15.6 / 32 | 0 a 127 | - |
| montee | 85 | 0 | - | - | 6.7 / 9 | 0 a 127 | - |
| vague | 85 | 0 | - | - | 29.1 / 30 | 0 a 127 | - |

Essai ducking : chaque role ton pose sort le CC 11, ducking 60 % (127 x 0,4 = 51 au kick). Essais de courbe : les accords sortent le CC 1, sans ducking ; tension avec "tension": true. Grille d'un 32e de noire : 32 messages par noire au plus.
