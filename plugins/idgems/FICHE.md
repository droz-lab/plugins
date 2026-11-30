# Fiche : IDGems

<!--
Fiche écrite après coup (plugin migré, d'avant la méthode), à partir du code et de NOTES.md.
Elle décrit la v0.1.0 telle qu'elle est. Ce qui a été supposé est noté SUPPOSE dans "Questions ouvertes".
-->

## Intention

Une machine à glitch qu'on peut tirer au hasard : un rack de 27 effets rangés en 6 familles (glitch, destruction, pitch, filtres, espace, mouvement), avec séquenceurs, modulations et macros. Elle sert à casser, hacher et tordre un son calé au tempo, en compo comme en live. Un réglage Chaos dose le tout, du sage au carnage.

## References d'ecoute

- IDGems-Plugin, le plugin d'origine de YoY : c'est la cible, on doit sonner pareil après migration.
- Infiltrator, ShaperBox (références de niveau du collectif) : on prend le multi-effet rythmique à séquenceurs et la lisibilité. On ne copie ni leurs presets ni leur interface.
- Cible sonore précise par effet : à donner par YoY, voir "Questions ouvertes".

## Signal

- Entrée stéréo -> gain d'entrée.
- Rack : 27 effets, chacun avec son interrupteur et son dosage, dosage par famille. Effets déclenchables par le séquenceur, le MIDI ou les transitoires de l'entrée.
- Feedback global (quantité lissée, temps réglable).
- Chaîne de sortie : coupe-bas, mono des basses, compression multibande (OTT), écrêteur, limiteur avec plafond, gain de sortie.
- Dosage global entre son direct et son traité.
- Modulations : 10 LFO, 5 sources aléatoires, 8 macros, suiveur d'enveloppe, morph X/Y.
- Latence : annoncée à l'hôte, mise à jour quand elle change (effets à FFT). Un mode sans latence retire ces effets.
- Calé au tempo : oui, sur la position de l'hôte. Tempo absent : 120.

## Reglages en facade

Les 6 réglages globaux principaux. Derrière : les réglages de chaque effet, les dosages par famille, les macros, les LFO, la chaîne de sortie, les séquenceurs.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `chaos` | Chaos | 0 à 100 % | 50 % | du sage au carnage : dosage général, densité des séquenceurs, profondeur des modulations |
| `global_mix` | Dry/Wet global | 0 à 100 % | 100 % | à 0 le son d'origine, à 100 le son traité seul |
| `in_gain` | Gain entrée | -24 à +24 dB | 0 dB | le niveau qui attaque le rack, donc la dureté des distorsions |
| `out_gain` | Gain sortie | -24 à +24 dB | 0 dB | le niveau final, sans clic quand on le bouge |
| `fb_amount` | Feedback global | 0 à 95 % | 0 % | la sortie repart dans l'entrée : queues, résonances, puis emballement tenu par le limiteur |
| `lim_ceiling` | Plafond limiteur | -24 à 0 dB | -0,3 dB | le niveau maximal en sortie |

## Cas limites

- Silence en entree, puis reprise du son : les queues (délai, réverbe, feedback) s'éteignent, retour au silence vérifié par les tests communs. A la reprise, pas de clic.
- Niveau d'entree a 0 dBFS, reglages au maximum : le limiteur de sortie tient le plafond, aucune valeur non finie ne sort.
- Transport arrete, boucle, saut de position, changement de tempo : les séquenceurs suivent la position de l'hôte. A l'arrêt le son continue d'être traité. Tempo absent : 120.
- Automation rapide d'un reglage : gains, plafond, OTT et feedback lissés sur 20 ms. Les autres réglages continus : voir "Questions ouvertes".
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : couvert par les tests communs (reprise à une autre fréquence, tailles de bloc).

## Qualite attendue

- Repliement : la famille destruction est non linéaire. Un réglage de suréchantillonnage existe pour elle (`dest_os`).
- Charge : non mesurée, voir "Questions ouvertes".
- Latence : nulle en mode sans latence, sinon celle des effets à FFT, annoncée.
- Position neutre : tous les effets éteints, gains à 0 dB. Le signal ne ressort pas forcément identique au bit près (chaîne de sortie).
- Déterminisme : même entrée et même état = même sortie, pour que l'export sonne comme l'écoute.

## Comment on verifie

- Tests communs et pluginval niveau 5, plus `tests/StabilityTests.cpp` (stabilité des effets).
- A l'oreille : une boucle de batterie et une boucle mélodique, Chaos de 0 à 100 %, puis un tirage au hasard. Comparer au plugin d'origine IDGems-Plugin avec le même preset.
- A écouter en particulier après le correctif du 27/11 : bouger gain de sortie, OTT et feedback pendant la lecture, sans clic.

## Hors perimetre

- Nouvel effet ou nouveau réglage : cette version est une migration, à son identique.
- Fin du passage à l'habillage Droz (`droz::ui`) : il reste des couleurs ou polices en dur, signalées en alerte par le Verdict. A faire dans une PR à part.
- Remplacement des copies de DSP par `libs/droz_dsp` : après la fusion de la PR des briques communes.

## Questions ouvertes

- SUPPOSE : usage compo et live. A confirmer par YoY.
- SUPPOSE : les 6 réglages en façade sont ceux du tableau. YoY peut préférer les macros ou le morph.
- SUPPOSE : ordre exact de la chaîne de sortie (coupe-bas, mono, OTT, écrêteur, limiteur, gain). A vérifier par YoY.
- A dire par YoY : une cible d'écoute par famille d'effets, et la charge processeur acceptable.
- Lissage de tous les réglages continus des effets : non vérifié un par un, seuls les tests communs "clics" passent.
