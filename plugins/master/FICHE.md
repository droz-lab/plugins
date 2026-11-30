# Fiche : Droz Master

<!--
Fiche écrite après coup (plugin d'avant la méthode), à partir du code et de NOTES.md.
Elle décrit la v0.1.0 telle qu'elle est. Ce qui a été supposé est noté SUPPOSE dans "Questions ouvertes".
-->

## Intention

Une chaîne de mastering complète dans un seul plugin : 8 modules qu'on allume, éteint et range dans l'ordre qu'on veut, de l'égaliseur au limiteur. Chaque module travaille au choix en stéréo, mid-side, gauche-droite ou transitoire-tonal. Pour finir un morceau au mix, pas pour jouer en direct : la latence est d'environ 48 ms.

## References d'ecoute

- Ozone : on prend la chaîne à modules réordonnables et le mode de travail par module. On ne prend pas les assistants automatiques, ni plusieurs exemplaires du même module.
- Pro-C (compresseur à caractères) et Soothe (suppresseur de résonances) : références d'écoute pour comparer nos rendus. Rien n'est repris de leur code, tout est conçu à partir de principes publics.

## Signal

- Entrée stéréo -> gain d'entrée.
- 8 modules dans l'ordre choisi. Ordre par défaut : EQ 5 bandes, EQ dynamique 3 bandes, suppresseur de résonances, compresseur à 5 caractères, compresseur multibande 4 bandes, exciter multibande 3 bandes, clipper, limiteur à anticipation avec crêtes vraies.
- Par module : mode (Stéréo, Mid-Side, Gauche-Droite, Transitoire-Tonal) et une dose par partie. A 0 % la partie ressort intacte.
- Gain de sortie, puis limiteur de sécurité à 0 dBFS.
- Latence : fixe, que les modules soient allumés ou non, annoncée à l'hôte. 2291 échantillons à 48 kHz (47,7 ms).
- Calé au tempo : non.

## Reglages en facade

Les 6 réglages qu'on touche en premier. Derrière : environ 140 réglages, rangés par module dans l'interface. L'ordre de la chaîne se règle en glissant les modules, il n'est pas automatisable.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `entree` | Entrée | -24 à +24 dB | 0 dB | le niveau qui attaque la chaîne, donc combien les compresseurs et le clipper travaillent |
| `comp_seuil` | Seuil du compresseur | -60 à 0 dB | -18 dB | plus bas, plus le morceau est tenu et dense |
| `res_profondeur` | Profondeur des résonances | 0 à 100 % | 50 % | les fréquences qui sifflent ou agressent sont plus ou moins rabotées |
| `lim_gain` | Gain du limiteur | 0 à 24 dB | 0 dB | le volume perçu monte, puis le son se tasse si on pousse trop |
| `lim_plafond` | Plafond du limiteur | -12 à 0 dBFS | -1 dBFS | le niveau maximal en sortie |
| `sortie` | Sortie | -24 à +24 dB | 0 dB | le volume final, après toute la chaîne |

## Cas limites

- Silence en entree, puis reprise du son : retour au silence une fois la latence et les relâches passées, vérifié par les tests communs. Pas de bruit ajouté.
- Niveau d'entree a 0 dBFS, reglages au maximum : le limiteur tient son plafond en crêtes vraies, le limiteur de sécurité garde la sortie sous 0 dBFS. Si une valeur non finie apparaît : silence et remise à zéro.
- Transport arrete, boucle, saut de position, changement de tempo : sans effet, le plugin ne suit pas le tempo. Il traite ce qui entre, à l'arrêt aussi.
- Automation rapide d'un reglage : réglages continus lissés. Changer l'ordre, un mode, une forme d'EQ ou un caractère : fondu de 4 ms, puis un court silence (environ 50 ms) si le routage change. Allumer ou éteindre un module : fondu de 15 ms.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : couvert par les tests communs. La latence change avec la fréquence (résonances : 2048 échantillons à 44,1 et 48 kHz, 4096 à 96 kHz).

## Qualite attendue

- Repliement : l'exciter et le clipper sont non linéaires, le clipper est suréchantillonné 4 fois. Le limiteur détecte les crêtes entre les échantillons.
- Charge mesurée : environ 10 % d'un coeur tout allumé en stéréo, environ 21 % en transitoire-tonal partout.
- Latence : 47,7 ms à 48 kHz, fixe.
- Position neutre : un module éteint ou à dose 0 % rend sa partie intacte. La découpe transitoire-tonal se reconstruit exactement quand le module ne fait rien.
- Crête vraie mesurée à -0,97 dBFS pour un plafond à -1.

## Comment on verifie

- Tests communs, y compris tous les modules allumés en stéréo, mid-side et transitoire-tonal. pluginval niveau 5.
- A l'oreille, sur `boucles/mix-synthe.wav` (8 s, batterie, basse, nappe avec une résonance volontaire à 3,2 kHz) : la résonance doit baisser avec le suppresseur, et le limiteur doit monter le volume sans pomper ni saturer. Comparer à niveau égal avec le son d'entrée.
- A mesurer : crête vraie en sortie sous le plafond, latence annoncée égale à la latence réelle.

## Hors perimetre

- Mode faible latence pour jouer en direct.
- Mesure de loudness (LUFS), préréglages de départ.
- Points d'EQ déplaçables sur le spectre, écoute solo d'une bande ou d'une partie.
- Plusieurs exemplaires d'un même module.

## Questions ouvertes

- SUPPOSE : les 6 réglages en façade sont ceux du tableau. A confirmer par yoy.
- SUPPOSE : usage mastering et bus de mix, pas le live. A confirmer par yoy.
- Habillage : le plugin a sa propre direction "cosmique" (une seule couleur lavande). A rapprocher de `docs/HABILLAGE.md`, qui est obligatoire pour tous.
- Pas encore écouté dans un vrai DAW ni comparé aux références à niveau égal.
