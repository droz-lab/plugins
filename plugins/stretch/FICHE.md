# Fiche : IDGems Stretch

<!--
Fiche écrite après coup (plugin migré, d'avant la méthode), à partir du code et de NOTES.md.
Elle décrit la v0.1.0 telle qu'elle est. Ce qui a été supposé est noté SUPPOSE dans "Questions ouvertes".
-->

## Intention

Geler le son en rythme : à chaque pas, le son direct passe le temps d'un grain, puis ce grain est rejoué en boucle jusqu'au pas suivant. On obtient un son tenu, métallique ou granuleux selon la taille du grain, calé au tempo. Pour les transitions et les builds, en compo et en live.

## References d'ecoute

- Infiltrator, effet stretch réglé "speed 0, grain 40 Hz, 1/16" : c'est la cible, le moteur est calqué sur l'analyse d'un rendu. On prend la boucle exacte d'un seul grain (forme d'onde intacte), pas un nuage de grains superposés.
- On ne prend pas le réglage de vitesse ni le dosage : cahier des charges de YoY, vitesse toujours 0 et mix toujours 100 %.

## Signal

- Entrée stéréo (mono accepté).
- A chaque pas (Rate, en fraction de mesure) : le son direct passe pendant un grain (durée 1/Grain), puis ce grain boucle jusqu'au pas suivant. Raccord de boucle en fondu, retour au son direct en fondu à puissance constante.
- Sortie : coupe-bas puis coupe-haut 24 dB par octave, résonance commune.
- Pas de dosage : le son traité sort seul.
- Latence : nulle.
- Calé au tempo : oui. Hôte à l'arrêt ou position absente : horloge interne libre, au tempo de l'hôte ou à 120.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `rate` | Rate | 1/32 à 2/1, triolets compris | 1/16 | la fréquence à laquelle on capture un nouveau grain : rapide = haché, lent = longues tenues |
| `grain_hz` | Grain | 1 à 500 Hz | 40 Hz | la hauteur du gel : bas = répétitions audibles, haut = note métallique. Un grand saut glisse comme une bande |
| `hp` | Coupe-bas | 20 Hz à 20 kHz | 20 Hz | retire le grave du son gelé |
| `lp` | Coupe-haut | 20 Hz à 20 kHz | 20 kHz | retire l'aigu du son gelé |
| `reso` | Resonance | 0 à 100 % | 0 % | une bosse à la fréquence des deux filtres |

## Cas limites

- Silence en entree, puis reprise du son : un grain de silence boucle en silence. Au pas suivant le nouveau son est capturé.
- Niveau d'entree a 0 dBFS, reglages au maximum : pas de gain ajouté par le gel. La résonance au maximum peut dépasser le niveau d'entrée : voir "Questions ouvertes".
- Transport arrete, boucle, saut de position, changement de tempo : à l'arrêt l'effet continue sur son horloge interne. En lecture les pas suivent la position de l'hôte, un saut recale le pas.
- Automation rapide d'un reglage : le grain est lissé (10 ms) et limité en vitesse, la position dans la boucle est gardée en proportion : pas de saut ni de clic. Coupe-bas et coupe-haut entrent et sortent en fondu de 5 ms en bout de course.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : couvert par les tests communs. Mémoire prévue pour un grain d'une seconde à toute fréquence.

## Qualite attendue

- Repliement : pas de non-linéarité. La boucle est une copie exacte du son, sans changement de hauteur.
- Charge : faible (une lecture de tampon et quatre filtres).
- Latence : nulle.
- Position neutre : il n'y en a pas, l'effet gèle toujours. Filtres grands ouverts, le grain ressort intact.
- Aucune allocation pendant le traitement.

## Comment on verifie

- Tests communs et pluginval niveau 5. Outil de rendu : `tools/StretchRender.cpp`.
- A l'oreille : une boucle de batterie et une nappe, Rate 1/16 et Grain 40 Hz, à comparer au rendu Infiltrator de référence.
- A écouter en particulier (correctif du 27/11) : un grand saut de Grain de 1 Hz à 500 Hz glisse au lieu de claquer. A valider ou refuser par YoY.

## Hors perimetre

- Réglage de vitesse et dosage dry/wet (cahier des charges).
- Passage à l'habillage Droz (`droz::ui`) : à faire dans une PR à part.
- Remplacement des copies de DSP par `libs/droz_dsp` : après la fusion de la PR des briques communes.

## Questions ouvertes

- SUPPOSE : usage transitions et builds, en compo et en live. A confirmer par YoY.
- SUPPOSE : le glissement du Grain sur un grand saut est acceptable. Si le saut net était voulu, on adapte le test plutôt que le plugin.
- A décider par YoY : limiteur de sécurité en sortie, la résonance pouvant monter en niveau.
- Retour de YoY sur les versions d'avant : "pas ouf". Ce qui manque au son reste à préciser par lui.
