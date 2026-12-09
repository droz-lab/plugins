# Fiche : Droz Derive

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Ce que l'assistant a du supposer se note "SUPPOSE : ...".
Etat : le son se cherche dans le prototype HTML (prototype/), le plugin JUCE suivra en traduisant ce moteur.
-->

## Intention

Un multi-effet de destruction joue a la main : un grand pad XY partage en 8 zones d'effets qui se fondent les unes dans les autres. Le pad contient tout : la position regle aussi chaque effet, rien a regler a cote. On promene un point dessus et le son glitche en continu, d'un traitement a l'autre, sans saut. Le genre de son d'Infiltrator, mais sous les doigts, en compo comme en live.

## References d'ecoute

- Infiltrator : la palette (stretch, smear, crush, gate, stutter), la cible de caractere. On ne prend ni ses sequenceurs ni ses presets : ici tout se joue au pad.
- IDGems et IDGems Stretch (YoY) : le code des effets et leur son, repris tels quels (stretch, gate, stutter, pitch, formant, ring).
- CCB Crush (YoY) : le crush, repris de `CrushProcessor`.

## Signal

- Entree stereo (mono accepte).
- Le point (X, Y) donne a chaque zone un dosage (0 a 1), un balayage et une profondeur : l'angle choisit l'effet, la distance fait entrer l'effet (plein a 0,20 du centre) puis le pousse vers l'extreme jusqu'au bord. Centre = son propre. Entre deux zones voisines, les deux effets jouent ensemble. Point lisse (30 ms), dosages en rampe par paquets de 32 echantillons.
- Chaine, dans cet ordre, chaque effet neutre a dosage 0 : Stutter -> Stretch -> Pitch / Ring -> Spectral (Smear + Formant, une seule FFT) -> Filtre + Disto -> Crush -> Gate.
- Mix avec le son d'origine (retarde de la latence), Sortie, puis limiteur de securite (plafond doux a 0 dBFS, aucune valeur non finie).
- Latence : 1024 echantillons (la FFT du Spectral), constante, annoncee a l'hote.
- Cale au tempo : Stutter, Stretch et Gate suivent la position de l'hote. Position absente : horloge interne au tempo de l'hote, sinon 120.

## Reglages en facade

Aucun reglage d'effet a cote du pad : tout le son est dans le pad. La facade se limite a ces 6 reglages.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `x` | X | 0 a 1 | 0,5 | le point se deplace a gauche ou a droite sur le pad : on change d'effet, de dosage et de reglage |
| `y` | Y | 0 a 1 | 0,5 | le point se deplace en haut ou en bas sur le pad |
| `maintien` | Maintien | Eteint / Allume | Allume | allume : le point reste ou on le lache. Eteint : il revient au centre, le son redevient propre |
| `retour` | Retour | 20 a 2000 ms | 250 ms | la vitesse du retour au centre (Maintien eteint) : sec ou en glissade |
| `mix` | Mix | 0 a 100 % | 100 % | a 0 le son d'origine, a 100 le son traite seul |
| `sortie` | Sortie | -24 a +12 dB | 0 dB | le niveau final |

Ce que le point regle dans chaque zone (pas des parametres de l'hote : ils decoulent de X et Y). Profondeur : du bord du
centre (0) au bord du pad (1). Balayage : d'un bord de la zone a l'autre, dans le sens des aiguilles d'une montre.

| Zone | Profondeur (on s'eloigne du centre) | Balayage (on tourne dans la zone) |
|---|---|---|
| Stretch | pas de capture 1/4 -> 1/32 | grain 6 Hz (repetitions) -> 300 Hz (note metallique) |
| Smear | longueur 60 -> 99,5 % | diffusion 0 -> 100 % |
| Formant | mouvement 0 -> 8 Hz (effet qui parle) | decalage -12 -> +12 dt |
| Pitch / Ring | anneau 30 Hz -> 1,5 kHz, de plus en plus present | transposition -24 -> +24 dt |
| Crush | 10 -> 1,5 bits | frequence 12 kHz -> 500 Hz |
| Filtre + Disto | drive 6 -> 36 dB, resonance | coupure 150 Hz -> 6 kHz |
| Gate | division 1/8 -> 1/32 | motif : hasard, 7/16, regulier, 5/8, 3/8 |
| Stutter | tranche 1/8 -> 1/64 (le roulement accelere) | hauteur par repetition -1,5 -> +1,5 dt |

Visuel : l'image du pad subit les memes effets, au meme dosage et cale au tempo (Crush pixelise, Stretch etire une
tranche figee, Stutter repete en mosaique, Gate clignote, Smear laisse des trainees, Formant ondule, Pitch zoome et
teinte, Ring raye, Disto sature et floute). Le reste de la fenetre suit plus legerement.

## Cas limites

- Silence en entree, puis reprise du son : les effets a memoire (stretch, stutter, smear) rejouent du silence puis capturent le son au pas suivant. Retour au silence en moins de 2 s.
- Niveau d'entree a 0 dBFS, reglages au maximum : le limiteur de securite tient 0 dBFS, aucune valeur non finie.
- Transport arrete, boucle, saut de position, changement de tempo : les effets cales recalent leur pas sur la position recue (le stretch et le stutter capturent au pas suivant). Arret : horloge interne.
- Automation rapide de X et Y : point lisse 30 ms, dosages en rampe, pas de clic.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : tout est exprime en Hz, secondes et noires. Mono : le canal est recopie a droite.

## Qualite attendue

- Repliement : la Disto (tanh) et le Crush en creent. Le crush le veut (c'est son son). La Disto : SUPPOSE suréchantillonnage 2x dans le plugin, pas dans le prototype.
- Charge : prototype a environ 1/14 du temps reel sur un coeur en JavaScript. Cible plugin : moins de 15 % d'un coeur.
- Latence : 1024 echantillons, constante.
- Position neutre (point au centre) : le son ressort identique au bit pres a 6e-8, retarde de la latence (verifie par `prototype/rendu.js`).
- Deterministe : aleatoire seme (hasard du gate, diffusion du smear).

## Comment on verifie

- `node plugins/derive/prototype/rendu.js <dossier> [boucle.wav]` : rend le son sec, chaque zone au plein et une balade en spirale de 32 s, et verifie que le centre est neutre et qu'aucune valeur non finie ne sort.
- A l'oreille, dans le prototype : balade lente d'une zone a sa voisine, pas de saut ni de clic. Retour au centre : son propre.
- Plugin : tests communs, pluginval, et les memes rendus compares a ceux du prototype.

## Hors perimetre

- Pas de sequenceur, de LFO ni de modulation du point : on joue a la main (ou par automation de X et Y).
- Zones fixes : on ne les deplace pas, on ne les redimensionne pas.
- Pas de tirage au hasard, pas de presets dans cette version.
- Pas de reglages d'effet hors du pad (decision de YoY, 2026-12-09).

## Questions ouvertes

- SUPPOSE : le nom Derive (dossier `derive`). A changer avant la premiere sortie si YoY veut un autre nom.
- SUPPOSE : la carte : Stretch en haut, puis dans le sens des aiguilles Smear, Formant, Pitch / Ring, Crush, Filtre + Disto, Gate, Stutter. Les voisins se melangent : choisir les voisins, c'est choisir les melanges.
- SUPPOSE : le Smear est un lissage spectral dans le temps (une FFT), pas une reverbe.
- A DECIDER (commun) : la charte interdit les degrades, or le pad en couleurs degradees est l'idee du plugin. A proposer en PR `commun:` (un pad de zones dans `droz::ui`) avant de faire l'interface JUCE.
- SUPPOSE : niveaux non compenses entre zones (stutter +4 dB, smear -5 dB, disto +6 dB sur la boucle de test). A equilibrer a l'oreille.
