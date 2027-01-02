# Fiche : Clairiere

Nom affiché : Clairière, nom de travail. Demandé par Fx le 02/01/2027 : « notre propre plugin de mixtering, capable de
tout faire avec la même logique que le reste : light, complet, efficace, all in one, idéalement avec live mode zéro
latence ». Cadrage : `carnet/fx/2027-01-02-suite-2027.md`. Pas de code ni de `plugin.json` tant que la maquette n'est pas
validée : avec un `plugin.json`, une fusion publierait un plugin vide.

## Intention

Mixer une piste, puis finir le morceau, avec un seul plugin et toujours les six mêmes gestes. Assez léger pour être sur
chaque piste, assez complet pour sortir un EP sans autre outil, et jouable sur scène sans latence.

Deux modes, comme Canopée :

- **Voix** : une instance par piste. Elle connaît son rôle et montre la voix qui la gêne le plus.
- **Morceau** : une instance sur le master. Elle montre les huit voix, et le morceau face à son style.

## References d'ecoute

- FabFilter Pro-Q et Pro-L 2 : la bande qu'on attrape sur le dessin et qui peut réagir au niveau, les crêtes vraies. Pas
  leurs fenêtres d'options.
- iZotope Neutron et Ozone : les instances qui se voient entre elles. Pas l'assistant qui règle tout, ni le poids.
- Breath One (yoy) : creuser une piste selon une autre, fréquence par fréquence, reste son métier. Clairière montre la
  gêne et propose un creux fixe.

## Signal

- Entrée mono ou stéréo, entrée sidechain facultative (le kick) -> Nettoyer -> Équilibrer -> Tenir -> Colorer -> Placer ->
  Pousser -> volume -> sortie. Ordre fixe.
- **Nettoyer** : coupe-bas (24 dB par octave), puis deux bandes qui baissent seulement quand ça perce, l'une dans le médium
  (Calmer), l'autre dans l'aigu (Sifflantes).
- **Équilibrer** : six bandes à variables d'état (`droz::FiltreSVF`), phase minimale. « Réagit » lie le gain d'une bande à
  son niveau : égaliseur dynamique, dé-esseur et multibande en un seul outil. Le gros potard dose toute la courbe.
- **Tenir** : compresseur à niveau compensé, dosage en parallèle. Il écoute la voix elle-même, ou le kick (sidechain
  audio s'il est branché, sinon les kicks reçus par Boson).
- **Colorer** : la saturation du chêne de Canopée, par son chemin (`plugins/humus/src/canopee/`), pas en copie.
- **Placer** : largeur milieu et côtés, grave en mono sous une fréquence réglable.
- **Pousser** : gain, puis écrêteur doux. En Morceau, un limiteur suit.
- **Mesures** : niveau perçu selon ITU-R BS.1770 (400 ms, 3 s, morceau entier), crête, accord gauche-droite. Une brique
  commune dans `libs/droz_dsp`, avec son test : Récolte s'en servira.
- **Entre instances** : chaque Voix publie son niveau dans sept bandes et son rôle, par une zone partagée à part (même
  technique que Boson, `libs/droz_live`, PR `commun:` à voir avec Zomban). Ces chiffres servent à l'écran et aux propositions,
  jamais au son : l'export d'une piste seule sonne donc pareil.
- **Latence, mode Live** (par défaut) : zéro échantillon. Limiteur sans anticipation : aucun échantillon ne dépasse le
  plafond, mais une crête entre deux échantillons peut le faire, et les attaques s'écrasent plus si on pousse fort.
- **Latence, mode Studio** : anticipation du limiteur et crêtes vraies, suréchantillonnage à phase linéaire. Visé : 5 ms,
  annoncés à l'hôte. Le mode demandé pendant la lecture s'applique au prochain arrêt.

## Reglages en facade

Tout sur un écran : six gros potards, les détails de l'étape choisie dessous. Chaque piste garde ses réglages.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| nettoyer | Nettoyer | 0 à 100 % | 0 % | le grave inutile part, ce qui siffle se calme |
| equilibrer | Équilibrer | 0 à 200 % | 100 % | la courbe dessinée, de rien au double ; plate au départ, donc sans effet |
| tenir | Tenir | 0 à 100 % | 0 % | le son se resserre, à niveau égal |
| colorer | Colorer | 0 à 100 % | 0 % | de propre à saturé, à niveau égal |
| placer | Placer | 0 à 200 % | 100 % | de mono à très large, le grave reste au centre |
| pousser | Pousser | 0 à 12 dB | 0 dB | plus fort, sans dépasser le plafond |
| volume | Volume | -60 à 6 dB | 0 dB | le niveau de sortie |

Ce qui touche tout :

- `mode` : Voix, Morceau (Voix). `latence` : Live, Studio (Live). `role` : les 8 voix de Compost, Libre (deviné d'après le
  nom de la piste, comme Canopée).
- `style` : la cible et le dosage de départ. `force` : repère de niveau, Écoute -14, Sortie -10, Club -8 LUFS. Un trait sur
  la mesure, il ne règle rien.
- `avant` : compare au son d'origine, à niveau perçu égal.

Détails, par étape :

- Nettoyer : `net_coupe` (20 à 640 Hz), `net_calmer`, `net_sifflantes` (0 à 100 %).
- Équilibrer, pour chaque bande de 1 à 6 : `eq1_freq`, `eq1_gain` (-9 à 9 dB), `eq1_largeur`, `eq1_reagit` (0 à 12 dB),
  `eq1_forme` (Cloche, Plateau, Coupe), et ainsi de suite jusqu'à `eq6_...`.
- Tenir : `tenir_ecoute` (Soi, Kick), `tenir_attaque`, `tenir_retour`, `tenir_parallele`.
- Colorer : `colorer_sorte` (Chaude, Dure, Bande), `colorer_couleur`. Placer : `placer_mono`, `placer_air`.
- Pousser : `pousser_sorte` (Doux, Franc), `pousser_plafond` (-10 à 0 dB), `pousser_retour`.

## Cibles par style

La zone verte du mode Morceau vient des morceaux de référence de Fx, déjà mesurés (`plugins/humus/outils/references.json`,
aucun titre ni son dans le dépôt) : la part de chacune des sept bandes, à 1,5 dB près. Elle est recalculée à partir des
médianes des pistes séparées, donc approchée. Le niveau perçu de ces morceaux n'est pas encore relevé : `force` s'appuie
sur des usages courants, pas sur sa musique.

## Cas limites

- Silence en entrée, puis reprise : silence en sortie, pas de souffle. Le niveau du morceau entier ne compte pas les silences.
- Entrée à 0 dBFS, tout à fond : la sortie ne dépasse pas le plafond. Aucune valeur non finie ne sort. Tous les réglages au
  repos, rien n'est plafonné : le son passe tel quel.
- Transport arrêté, boucle, saut, changement de tempo : le son ne dépend pas de la position. Au saut, les kicks notés sont
  oubliés. La mesure du morceau entier repart à zéro au retour au début.
- Automation rapide : lissée ; fréquence d'une bande comprise.
- 44,1 à 192 kHz, blocs de 16 à 2048, mono : même rendu quelle que soit la taille de bloc. En mono, Placer ne fait rien et le dit.
- Passage de Live à Studio en lecture : rien ne bouge avant l'arrêt, l'écran dit « au prochain arrêt ».
- Aucune autre instance, ou hôte qui isole les plugins : le plugin marche seul, l'écran dit que les autres voix manquent.
- Seize instances sur la même voix : la plus forte est montrée.

## Qualite attendue

- Position neutre : le signal ressort identique au bit près. En Studio, identique mais retardé de la latence annoncée.
- Repliement : Colorer et Pousser suréchantillonnés, moins de -45 dB sous la note en Live, moins de -80 dB en Studio.
- Crêtes vraies en Studio : au plus 0,1 dB au-dessus du plafond.
- Charge visée : 1 % d'un cœur par voix, 4 % sur le master. À mesurer au premier palier ; une étape au repos ne calcule pas.

## Comment on verifie

- Mesures : les signaux de test de l'EBU (Tech 3341), à 0,1 LU près. Neutralité, latence annoncée contre une impulsion,
  plafond, repliement : un test chacun.
- Rendus sec et traité sur `boucles/` du plugin : batterie, basse, nappe, et un mix des huit voix de Humus.
- Dans Live, par Fx : le Set « Compost 8 voix », une instance par piste et une sur le master, en jouant ; puis un export
  en Studio, comparé à niveau égal au mix brut et à un morceau de sa bibliothèque.

## Paliers

1. Mode Voix, en Live : Nettoyer, Équilibrer, Tenir, Colorer.
2. Mode Morceau : Placer, Pousser, les mesures. Assez pour finir un EP.
3. Les huit voix côte à côte, les cibles par style, les propositions.
4. Mode Studio, puis presets par style et par rôle.

## Hors perimetre

- Délai, réverbe, modulation : Canopée. Creuser une piste selon une autre en continu : Breath One. Garder l'audio : Récolte.
- Égaliseur à phase linéaire, séparation de pistes, correction d'une enceinte ou d'une pièce.
- Un réglage qui bouge seul pendant qu'on joue.

## Questions ouvertes

Posées à Fx dans la maquette :

- SUPPOSE : le nom, Clairière. Autres pistes : Serre, Sève.
- SUPPOSE : six étapes, dans un ordre fixe.
- SUPPOSE : le plugin propose, Fx clique. Il ne règle jamais seul.

À vérifier à l'usage :

- SUPPOSE : Live par défaut, même sur le master.
- SUPPOSE : 5 ms suffisent en Studio pour l'anticipation et les crêtes vraies.
- SUPPOSE : les trois repères de niveau (-14, -10, -8 LUFS).

## Sources

- Mesure du niveau et des crêtes vraies : ITU-R BS.1770-6 (12/2026),
  https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-6-202612-I!!PDF-E.pdf
- Latence d'un limiteur à crêtes vraies, environ 5 ms chez FabFilter :
  https://www.fabfilter.com/help/pro-l/using/truepeaklimiting
- Niveaux relevés sur dix titres électroniques, de -11,3 à -6,2 LUFS :
  https://www.izotope.com/en/learn/dance-electronic-analysis
