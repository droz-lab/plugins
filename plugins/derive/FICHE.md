# Fiche : Derive

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Ce que l'assistant a du supposer se note "SUPPOSE : ...".
Etat : le son s'est cherche dans le prototype HTML (prototype/) ; le plugin JUCE (src/Moteur.h) en est la traduction.
-->

## Intention

Un multi-effet de destruction joue a la main : un grand pad XY partage en quartiers d'effets (12 au depart) qui se fondent les uns dans les autres. On compose sa propre carte : ordre des quartiers, doubles, suppressions, et fondus plus ou moins larges entre voisins (demande de YoY, 2026-12-14 : "du controle dans le plugin"). Le pad contient tout : la position regle aussi chaque effet, rien a regler a cote. On promene un point dessus et le son glitche en continu, d'un traitement a l'autre, sans saut. Le genre de son d'Infiltrator, mais sous les doigts, en compo comme en live.

## References d'ecoute

- Infiltrator : la palette (stretch, crush, gate, stutter), la cible de caractere. On ne prend ni ses sequenceurs ni ses presets : ici tout se joue au pad.
- IDGems et IDGems Stretch (YoY) : le code des effets et leur son, repris tels quels (stretch, gate, stutter).
- CCB Crush (YoY) : le crush, repris de `CrushProcessor`.

## Signal

- Entree stereo (mono accepte).
- Le point (X, Y) donne a chaque zone un dosage (0 a 1), un balayage et une profondeur : l'angle choisit l'effet, la distance fait entrer l'effet (plein a 0,20 du centre) puis le pousse vers l'extreme jusqu'au bord. Centre = son propre. Entre deux zones voisines, les deux effets jouent ensemble. Point lisse (30 ms), dosages en rampe par paquets de 32 echantillons.
- Quartiers d'usine, dans le sens des aiguilles d'une montre depuis le haut : Stretch, Gate, Filtre, Delai, Stutter, Crush, Gate 3, Stretch 2, Disto, Gate 2, Filtre + Disto, Stutter 2. Les doubles sont regles autrement et ont d'autres voisins, donc d'autres melanges. La carte se modifie (voir "Quartiers") : de 1 a 16 quartiers, partages a parts egales.
- Fondu entre voisins (`fondu`) : 0 % bords nets (un seul effet a la fois, un fondu de 6 % du quartier contre les clics) ; 50 % le fondu d'origine (chaque effet descend jusqu'au milieu du voisin) ; 100 % chaque effet deborde jusqu'a deux quartiers plus loin. Lisse comme le point (30 ms).
- Chaine, dans cet ordre, chaque effet neutre a dosage 0 : Stutter -> Stutter 2 -> Stretch -> Stretch 2 -> Disto -> Filtre + Disto -> Filtre -> Delai -> Crush -> Gate -> Gate 2 -> Gate 3. La chaine suit la famille de l'effet, pas sa place sur le pad (un double se place a cote de l'original ; deux doubles, dans l'ordre du pad).
- Compensation de volume : une zone ressort au niveau du son d'origine (moyennes lentes sur 0,4 s, correction de -12 a +12 dB, baisse en 50 ms, remonte en 250 ms). Les gates ne sont compensees qu'a moitie, pour que le trou s'entende. Au centre, aucune correction.
- Mix avec le son d'origine, Sortie, puis limiteur de securite (plafond doux a 0 dBFS, n'agit qu'au-dessus de -0,7 dBFS, aucune valeur non finie).
- Latence : nulle.
- Cale au tempo : Stutter, Stretch et Gate suivent (le Delai et la Gate 3 sont libres, en Hz) la position de l'hote. Position absente : horloge interne au tempo de l'hote, sinon 120.

## Reglages en facade

Aucun reglage d'effet a cote du pad : tout le son est dans le pad. La facade se limite a ces 7 reglages. X et Y sont deux parametres separes, tous deux automatisables dans le DAW : le trajet du point s'ecrit comme deux courbes d'automation (demande de YoY).

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `x` | X | 0 a 1 | 0,5 | le point se deplace a gauche ou a droite sur le pad : on change d'effet, de dosage et de reglage |
| `y` | Y | 0 a 1 | 0,5 | le point se deplace en haut ou en bas sur le pad |
| `maintien` | Maintien | Eteint / Allume | Allume | allume : le point reste ou on le lache. Eteint : il revient au centre, le son redevient propre |
| `retour` | Retour | 20 a 2000 ms | 250 ms | la vitesse du retour au centre (Maintien eteint) : sec ou en glissade |
| `mix` | Mix | 0 a 100 % | 100 % | a 0 le son d'origine, a 100 le son traite seul |
| `sortie` | Sortie | -24 a +12 dB | 0 dB | le niveau final |
| `fondu` | Fondu | 0 a 100 % | 50 % | a 0 on passe d'un effet a l'autre d'un coup, a 50 le fondu d'origine, a 100 les effets voisins se melangent large |

## Quartiers

La carte des quartiers se regle dans la liste "Quartiers", a droite. Ce n'est pas un parametre de l'hote (pas
d'automation) : elle est gardee dans le projet (etat, `version_etat` 2 ; un projet 0.2 retrouve la carte d'usine).

- Glisser une ligne : change l'ordre des quartiers autour du pad (la liste se lit du haut du pad, dans le sens des aiguilles d'une montre).
- `+` : duplique le quartier, la copie se place juste apres. `x` : le supprime, les voisins s'elargissent.
- Ajouter : un menu des 12 effets, le nouveau quartier se place en dernier (juste avant le haut du pad). Usine : revient aux 12 d'origine.
- Limites : 1 a 16 quartiers ; 4 Stretch et 4 Stutter au plus (ils gardent du son en memoire). Le `+` et le menu s'eteignent a la limite.
- En plein jeu : l'effet s'efface en 4 ms vers le son d'origine, la carte change, l'effet revient. Pas de clic.

## Carte du pad

Ce que le point regle dans chaque zone. Ce ne sont pas des parametres de l'hote : ils decoulent de X et Y. Profondeur : du
bord du centre (0) au bord du pad (1). Balayage : d'un bord de la zone a l'autre, dans le sens des aiguilles d'une montre.

| Zone | Profondeur (on s'eloigne du centre) | Balayage (on tourne dans la zone) |
|---|---|---|
| Stretch | pas de capture 1/4 -> 1/32 | grain 6 Hz (repetitions) -> 300 Hz (note metallique) |
| Stretch 2 | grain 8 Hz -> 140 Hz (repetitions graves -> bourdon) | pas de capture 1/8, 1/8T, 1/16, 1/16T, 1/32 |
| Gate | division 1/8 -> 1/32 | motif : hasard, 7/16, regulier, 5/8, 3/8 |
| Gate 3 (libre, en Hz, 100 % d'effet des qu'on entre dans la zone : les trous sont des silences) | la vitesse derive seule (+/- 1 octave), coups plus courts | vitesse 90 Hz (presque une note) -> 0,3 Hz, atteinte en glissant (~0,4 s) : ralentissements organiques |
| Gate 2 (regulier) | coups de 60 % -> 10 % du pas, secs | division 1/4 -> 1/16T |
| Stutter | tranche 1/8 -> 1/64 (le roulement accelere) | hauteur par repetition -1,5 -> +1,5 dt |
| Stutter 2 | repetitions hachees (jouees 100 -> 35 %), qui s'eteignent et descendent | tranche 1/4 -> 1/16T |
| Filtre | se ferme ; resonance moderee qui ne monte qu'au bord (Q 1 a mi-course, 2,8 au bord) | passe-bas -> passe-bande -> passe-haut |
| Disto | drive 2 -> 26 dB | caractere : douce -> asymetrique -> repli |
| Filtre + Disto | drive 3 -> 22 dB, resonance moderee (Q 2,5 au bord) | coupure 150 Hz -> 6 kHz |
| Crush | 10 -> 1,5 bits | frequence 12 kHz -> 500 Hz |
| Delai (court, libre) | feedback 30 -> 95 % : du flanger fige a la resonance ou aux echos qui chantent | temps 0,4 ms (resonance aigue) -> 60 ms (echo court), sur tout le coeur de la zone ; le temps glisse en ~60 ms, la note glisse avec |

## Interface

En-tete, pied, cadres et potards : charte Droz (`droz::ui`). Le pad garde exactement le design du prototype, a la demande
de YoY (2026-12-10) : il est devenu une brique commune, `droz::ui::PadDerive` (`libs/droz_ui/include/droz/pad_derive.h`,
PR `commun:`), plutot qu'une exception dans le plugin. A droite : la facade (Maintien, Retour, Mix, Sortie, Fondu) et la liste
"Quartiers" (dosage et reglage en cours de chaque quartier, modifiable : voir "Quartiers"), qui clignote avec les gates.
Boutons Ajouter et Usine sur la ligne du titre de la liste. A 16 quartiers dans une petite fenetre, la ligne de
description se cache pour garder les noms lisibles.

Pad : fond noir, chaque zone a sa geometrie en traits fins (rayons, arcs, damier, anneaux, cercles, tunnel de triangles,
tapis et triangle de Sierpinski, trame, dents de scie, spirale), une fractale de polygones qui tourne au tempo au centre,
l'onde enroulee en anneau orange. Pas de couleurs : gris et l'orange Droz pour ce qui joue. On clique et on glisse sur le
pad ; double-clic : retour au centre. Maintien eteint : au lacher, le point revient au centre en Retour ms (anime par la
fenetre : fenetre fermee, il reste ou il est). Image de travail plafonnee a 640 px pour tenir 30 images par seconde.

Visuel : l'image du pad subit les memes effets, au meme dosage, dans le meme ordre et cale au tempo (Crush pixelise,
Stretch etire une tranche figee, Stutter repete en mosaique ou en bandes, Gate clignote, Filtre floute, detoure ou ne
garde qu'une bande, Disto sature, tremble et inverse les couleurs au repli, Delai resonne en tunnel de copies emboitees). La liste a droite suit les gates.

## Cas limites

- Silence en entree, puis reprise du son : les effets a memoire (stretch, stutter, delai) rejouent du silence puis capturent le son au pas suivant. Retour au silence en moins de 2 s.
- Niveau d'entree a 0 dBFS, reglages au maximum : le limiteur de securite tient 0 dBFS, aucune valeur non finie.
- Transport arrete, boucle, saut de position, changement de tempo : les effets cales recalent leur pas sur la position recue (le stretch et le stutter capturent au pas suivant). Arret : horloge interne.
- Automation rapide de X et Y : point lisse 30 ms, dosages en rampe, pas de clic.
- Fondu automatise vite : lisse 30 ms, pas de clic (test des quartiers).
- Changement de quartiers en plein jeu, a 48 ou 192 kHz : fondu de 4 ms, pas de clic, rien de lourd dans le fil audio (un Stretch ou un Stutter qui change de quartier repart de zero sans vider sa memoire ; hors service, il continue d'ecouter le son).
- Projet 0.2 (sans quartiers enregistres) ou liste illisible : carte d'usine.
- 44,1 a 192 kHz, blocs de toute taille, mono : tout est exprime en Hz, secondes et noires. Le moteur travaille par paquets de 32 echantillons cales sur le temps absolu : le rendu ne depend pas de la taille des blocs. Mono : le canal est traite comme une stereo identique, on garde la gauche.

## Qualite attendue

- Delai : 100 % wet des 17 % de dosage, la sortie ne contient que le signal retarde (pas de phasing avec le sec). Feedback sature dans la boucle (tanh) et coupe-haut a 9 kHz : il chante sans jamais s'emballer.
- Repliement : les deux Disto (tanh, repli) et le Crush en creent. Le crush le veut (c'est son son). Les Disto : pas de surechantillonnage en 0.x, pour sonner comme le prototype. SUPPOSE : a ajouter (2x) avant la 1.0.0 si l'oreille le demande.
- Charge : plugin a 2 a 3 % d'un coeur a 48 kHz, point dans n'importe quelle zone (machine de test). Cible : moins de 15 %.
- Latence : nulle.
- Carte d'usine et Fondu 50 % : le son est celui de la 0.2.1 au bit pres (verifie sur 7 positions du pad).
- Position neutre (point au centre) : le son ressort identique (verifie par `prototype/rendu.js` et le test "taille de bloc").
- Deterministe : aleatoire seme (hasard du gate, derive de la Gate 3).

## Comment on verifie

- `node plugins/derive/prototype/clics.js` : un sinus traverse chaque zone, point fixe puis balaye ; compte les sauts plus grands que 4 fois ceux du sinus. Sans `--compense` (la compensation monterait le sinus et fausserait la mesure). Attendu : 0 en point fixe hors Crush et Disto (dont les marches et fronts raides sont le son).
- `node plugins/derive/prototype/rendu.js <dossier> [boucle.wav]` : rend le son sec, chaque zone au plein et une balade en spirale de 32 s, et verifie que le centre est neutre et qu'aucune valeur non finie ne sort.
- A l'oreille, dans le prototype : balade lente d'une zone a sa voisine, pas de saut ni de clic. Retour au centre : son propre.
- Plugin : tests communs, pluginval, et le meme son que le prototype : a point fixe dans chaque zone, l'ecart entre le rendu du plugin (`Derive_outil rendu`) et celui du prototype reste 30 a 70 dB sous le signal (Crush et Gate 3, plus chaotiques, vers -30 dB).
- Captures avec du son : `cmake -DDERIVE_APERCU=ON`, puis `Derive_apercu <boucle.wav> <image.png> <x> <y> [secondes] [echelle] [quartiers] [fondu]` (donne aussi le temps de dessin d'une image ; quartiers = ids separes par des virgules, ex. `stutter,stutter,filtre`).
- `Derive_quartiers` (lance par ctest) : change, supprime, duplique des quartiers en plein jeu et balaie le Fondu, a 48 et 192 kHz ; sauts de la sortie compares a ceux du sinus d'entree (attendu : moins de 4 fois). Verifie aussi que Fondu 50 % = la carte d'avant.

## Hors perimetre

- Pas de sequenceur, de LFO ni de modulation du point : on joue a la main (ou par automation de X et Y).
- Quartiers de taille egale : on ne les redimensionne pas un par un (le Fondu regle tous les bords a la fois).
- La carte des quartiers ne s'automatise pas (elle se garde dans le projet).
- Le prototype HTML reste a 12 zones fixes : les quartiers et le Fondu n'existent que dans le plugin.
- Pas de tirage au hasard, pas de presets dans cette version.
- Pas de reglages d'effet hors du pad (decision de YoY, 2026-12-09).

## Questions ouvertes

- SUPPOSE : un seul Fondu pour tous les bords, plutot qu'un reglage par frontiere. YoY a demande "gerer les fades entre les quartiers, les accentuer ou les enlever completement" : un potard suffit pour ca. Un fondu par frontiere ou une largeur par quartier viendraient ensuite si le besoin se fait sentir.
- SUPPOSE : la chaine garde l'ordre par famille d'effet (repetitions, couleur, decoupe), quel que soit l'ordre sur le pad. Changer l'ordre du pad change les voisins, donc les melanges, pas l'ordre de traitement.
- SUPPOSE : 16 quartiers au plus, 4 Stretch et 4 Stutter au plus (memoire : un Stutter garde 6 s de son).

- SUPPOSE : la carte a 12 zones et l'ordre des voisins (voir Signal). YoY a demande des doubles de Stretch, Gate, Stutter et un Filtre et une Disto separes ; Filtre + Disto est garde. Puis un Delai court resonant, place entre Filtre et Stutter. Les voisins se melangent : choisir les voisins, c'est choisir les melanges.
- SUPPOSE : gates compensees a moitie seulement. Sur la boucle de test, toutes les zones sortent entre -1,9 et 0 dB du son d'origine.
