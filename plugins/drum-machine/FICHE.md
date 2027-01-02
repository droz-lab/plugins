# Fiche : Droz Drum Machine

<!-- Signe Zomban & Opus. Decisions de Zomban du 24/12/2026, maquette 2 validee. Mesures de reference : NOTES.md. -->

## Intention

La boîte à rythme complète du live de Zomban : le séquenceur génératif du Drum Sequencer et seize pistes de sons au plus dans un seul plugin (fusion demandée le 26/12/2026). Le séquenceur joue directement les sons ; des pads ou un clip peuvent aussi les jouer. Le MIDI reste possible, il n'est plus central. Chaque son sort déjà mixé, prêt à jouer : lourd sans être agressif (deep dubstep), acoustique et électronique mêlés (trip-hop), claquant (industriel), organique (folktronica). On joue sur une façade simple, on ouvre la page Son pour aller loin, surtout sur le kick.

## References d'ecoute

- Kick 3 (Sonic Academy) : on prend les courbes de hauteur et de volume à points, les couches décalées et leur phase, la vue de la basse derrière le kick. On veut des effets plus forts (filtre, distorsion, clipper). On ne prend pas encore la reconstruction d'un kick depuis un sample.
- XLN (Addictive Drums 2, XO, Life) : on prend le kit en emplacements et la bibliothèque à étiquettes. De XO on prend la carte des sons et les sons proches. Pas la batterie multi-échantillonnée.
- Pack glitch de YoY, mesuré : kicks courts qui se posent vers 46 Hz, snares au corps vers 310 Hz, hats minuscules et très larges. Repère de goût, aucun sample repris. Hats à la Aes Dana : fins, soufflés, texturés.

## Signal

- Entrée : MIDI (une note par piste). Entrée audio latérale facultative « Basse » : affichée derrière le kick, jamais entendue.
- Séquenceur (`seq_actif`, allumé dans une instance neuve) : le Drum Sequencer entier, ses fichiers et non une copie. Tout ce qu'il fait est décrit dans `plugins/drum-sequencer/FICHE.md`. Il joue les sons à l'échantillon près, connaît le kit (pistes, noms, groupes, muets, solos) et annonce ses coups de fond : la présnare ne devine plus rien. Ses courbes bougent directement les réglages d'un son (macro, filtre, longueur, volume, panoramique, reverb). Éteint : la Drum Machine d'avant, jouée par des notes.
- Trois pages. Séquences : la façade du séquenceur. Synthèse : les pages Kit, Son, Mix et Bibliothèque, la même colonne de pistes au même endroit que la grille, et les pas de la piste choisie, modifiables sans changer de page. Live : rien à régler, tout à jouer. La piste choisie est la même partout.
- Page Live : « À pousser » (Drop, Freeze, Fill, Roll, Build), chacun avec sa longueur ou son choix, par les flèches ou une liste ; les mémoires, avec Varier, Bibliothèque, Développer, Contraster, Dépouiller et Avant ; huit macros et quatre pads XY choisis dans une bibliothèque qui explique chacun ; les seize pistes, et au-dessus quatre pads de groupe (Kick, Snares, Hats, Percs). Toucher coupe, tenir met en solo.
- Build : les éléments entrent un par un, avec deux choix, le chemin et l'étape. Cinq chemins de cinq étapes (Classique, Tribal, Techno, Clave, Kick en dernier). « + hat » est la première piste, en partant du haut, qui joue parmi hat fermé, pédale, shaker et ride ; « + tous les hats » ajoute les autres. Tant que Build est allumé, même à l'étape 5 : mesure A seule, ni fill, ni variation, ni arc, ni crash. L'éteindre rend la séquence complète. Fill, Roll et Drop tenus ou lancés à la main jouent quand même ; l'impact d'un Drop éteint Build.
- Build allumé se voit partout : une étiquette dans l'en-tête, et « B » sur le bouton M des pistes qu'il retient. Il baisse aussi légèrement le kit (filtre, punch, largeur, volume, clarté, longueur), de moins en moins à chaque étape, et plus du tout quand tout joue.
- Roll : sur le hat, la snare, le kick ou les percussions, au choix, avec le nombre de coups par pas (2, 3, 4 ou 6).
- Live montre où on en est (mesures, pas, arc ; un clic coupe une mesure) sous les pads, et porte l'Intensité, l'Évolution, les Ornements, Garder et Départ. Le contenu d'une macro se lit au survol. Trois layouts livrés : Familles, Montée, Ambiance et coups.
- Complexité : à quel point le rythme est imprévisible, du tout droit (0) au très tordu (100 : rolls, triolets, pistes de longueurs différentes). Asymétrie : à 0 la seconde moitié de la mesure répète la première, au milieu elle répond, à 100 elle s'en éloigne. Au départ (40 et 40) le motif est celui du style. Le 1 du kick, la snare de fond, les claves, les crashs et ce qu'on a dessiné ne bougent jamais.
- Dessin dans la grille : ce qu'on pose ou retire à la main s'affiche et joue toujours, quelles que soient les macros, les variations et l'évolution. Seul un fill passe par-dessus. Varier repart de là. Ctrl + D recopie une piste (pas et son) sur celle du dessous.
- « Agit sur » (tout, pattern ou sons) et « Tombe à » (temps, mesure, séquence, Cosmogony) valent pour les mémoires, Varier, les gestes et la bibliothèque. Les gestes sur les sons restent légers.
- Effets actifs : au-dessus de la grille, une étiquette par famille qui change ce qu'on entend (macros, variations, fills, courbes, évolution...). Un clic la suspend, « Tel quel » les suspend toutes : la grille seule joue. Rien n'est effacé.
- Fiche d'une case : au survol, ce qui l'influence et ses valeurs (vélocité, probabilité, écart, roll, hauteur). Maj + clic, ou l'outil Sélection, la garde ouverte : on retouche les valeurs, ou on retire une influence sur cette case seulement.
- Évolution : le pattern bouge à chaque cycle, sans toucher aux réglages. « Garder » en fait le nouveau départ, « Départ » y revient. Une case qui n'a aucune chance de jouer n'est plus dessinée.
- Onglet Règles (ancien onglet avancé) : trois colonnes, les règles générales comprises. « Jamais de snare sur le kick » est décochée au départ, les ornements sont à 33 %.
- Intensité : un seul nom pour la dose générale (Amount et Énergie n'existent plus en façade). Frappe est la macro, Force est celle du Drop.
- Puissance processeur, en bas à droite : la part du temps disponible que prend le plugin.
- Interrupteurs : chaque onglet Séquences et Synthèse porte le sien. Synthèse éteinte, le séquenceur continue en MIDI, sans aucun son.
- Exclusions, page Son des hats et cymbales : qui coupe ce son, et qui il coupe.
- Page Son du kick : zoom, grille en temps ou en millisecondes, point d'entrée de la hauteur réglable seul, kick complet au-dessus du fantôme.
- Bibliothèque (page Séquences ou Live) : une carte par pattern, avec son dessin, son énergie et son nom, rangées par style ; les kits de la même façon. Favoris, derniers joués, dossiers (glisser une carte), noms, masqués (rien n'est perdu), « Ranger le pattern joué ». Ce qu'on charge arrive à la bascule. On peut ne prendre que certains rôles.
- Rôles : une icône chacun, blanche ; la couleur dit toujours le son. L'onglet Rôles règle par rôle le swing, le placement, et qui joue avec qui.
- « Joue avec » en miroir avec Droz Riff : réglé d'un côté, le lien se voit et se change de l'autre (relation, et qui s'adapte à qui). Riff peut aussi jouer avec toute la batterie : quatre rôles changent alors ensemble.
- Crashs rares : rock, drum & bass, breakbeat et industriel, sinon un drop à 5. Le drop à 1 est presque rien, à 5 il est entier.
- Un même nom, un même bouton : Densité, Complexité, Asymétrie, Swing et Largeur, dans Live, sont les réglages de Séquences et de Synthèse (↔). Le mot « macro » n'existe plus que dans Live. Un repère cyan, sur les pads de Séquences et les effets du kit, montre où une macro pousse un réglage. Trois couleurs : le jeu (cyan), le son (orange), l'espace (vert d'eau). Les huit macros, les quatre pads et le ressort se gardent en « layouts », communs à tous les projets.
- Macros de la page Live (`live_<nom>`) : chacune bouge ensemble le jeu et le son. Elles s'ajoutent aux réglages sans les changer : au neutre, le son est exactement celui d'avant. Un drop pousse la macro de son choix pendant sa montée, chaque fill la sienne, un peu autrement à chaque fois.
- Mémoires : prise dans Live, elle garde le pattern, le kit et la position des macros (on choisit si elles reviennent) ; prise dans Séquences, le pattern seul. De petites icônes disent ce qu'elle contient. Le changement tombe au temps choisi, le son et le motif ensemble.
- Une couleur par piste, celle de son groupe de sons.
- Export (en-tête, toutes les pages), un panneau en deux moitiés, MIDI et audio : clips MIDI à glisser, sortie des notes en direct, ou WAV 24 bits de 4, 8 ou 16 mesures, en un fichier ou un par groupe. L'export est rejoué hors ligne par une copie : la musique continue.
- Note -> piste : la note exacte, sinon le même son, sinon une piste du même groupe. Une batterie GM joue donc toujours.
- Voix de synthèse par piste (deux par piste, fondu à la redéclenche) : kick, snare, clap, hat, grains, cymbale, peau, lame, FM, tôle. Plus une couche de sample facultative.
- Droz Snare, de YoY, sur une piste de snare ou de clap (bouton dans la page Son) : son écran complet s'ouvre, avec ses six layers, son synthé, ses effets et ses presets. Le coup fini joue sur la piste comme un sample seul, à son volume dans le kit ; les macros, la présnare et le mixage agissent dessus. Ses réglages sont dans le projet et dans les kits enregistrés. Ses micro-variations à chaque coup ne sont pas reprises.
- Avant le coup (présnare, prékick, préperc), facultatif par piste : le son de la piste à l'envers, un souffle qui monte, de petites frappes ou une note qui glisse, de 1/32 à 1/4 avant, puis un court silence. Il tombe toujours devant un vrai coup, jamais devant un fill ni un roll. Le Drum Sequencer annonce ses coups de fond à l'avance : l'élan suit alors ces annonces et rien d'autre. Sans annonces (clip, pads, ancien Drum Sequencer), le plugin devine d'après les mesures déjà jouées (boucle, 1, 2 ou 4 mesures), dès la deuxième mesure, et se tait s'il doute : fill en cours, coups serrés, coup entendu une seule fois, fin de phrase pas encore entendue. Seule limite sans annonces : le tout premier fill d'un cycle de plus de 8 mesures. Rien n'est retardé. Il ne joue pas à chaque coup : la Présence (25 % au départ) choisit d'abord les fins de phrase (mesures 8, 4, puis 6 et 2) et le premier temps d'une phrase, puis de plus en plus de coups, jusqu'à tous à 100 %. Le coup lui-même n'est jamais déplacé. Le choix varie d'une phrase à l'autre, toujours pareil au même endroit du morceau. Ou une note MIDI choisie le lance.
- Kick fantôme et snare fantôme : variantes liées, elles reprennent les réglages de la piste d'origine.
- Varier (le dé) : tire autre chose pour un son, un groupe ou tout le kit. Un petit écart retouche les macros, un grand écart prend aussi un autre son du même type, d'abord les plus proches. Le niveau est repesé : le kit reste mixé (une piste avec un sample garde le sien). « La queue suit la tonalité » reste comme choisi. Une piste au cadenas ne bouge pas. Ne touchent jamais au dé : notes, groupes, sorties, niveaux, envois, élans, samples.
- Annuler et rétablir : 50 pas, tout ce qui fait le kit (sons, macros, courbes, élans, mixage). Pas les macros du kit ni muet et solo, qui se jouent.
- Sons proches et carte : chaque son d'usine a une empreinte (16 bandes sur 8 instants). Deux sons proches à l'oreille sont voisins sur la carte. On clique ou on glisse d'un point à l'autre pendant que le motif tourne : la piste choisie prend le son.
- Tes samples : on ajoute des dossiers entiers à la bibliothèque (bouton ou glisser). Chaque fichier est lu en arrière-plan, reçoit une empreinte et une famille (d'après son nom, son dossier, sinon à l'oreille), et prend sa place sur la carte parmi les sons d'usine. On choisit quels dossiers et sous-dossiers sont visibles, sur la carte, dans la liste et dans Proches. Choisir un sample le joue seul, pesé comme un son d'usine ; la synthèse la plus proche reste derrière, éteinte (potard Synthèse). Sur une piste jouée par un sample, le dé prend un autre sample proche, de la même famille et des dossiers visibles. Les boucles (nom) et les fichiers de plus de 10 s sont laissés de côté. Rien n'est copié ni envoyé : seuls des chemins et des mesures sont gardés, sur l'ordinateur.
- Page Kit : huit pistes principales en haut, les secondaires dessous, chacune sous la sienne (kick fantôme sous le kick, snare fantôme sous la snare, rim sous le clap, pédale sous le hat fermé, shaker sous le hat ouvert, crash sous la ride). Glisser le nom d'une tuile sur une autre case échange leurs places, le kit s'en souvient. Changer de groupe se fait au clic droit.
- Bibliothèque de sons : sous la liste ou la carte, les seize pistes (les huit principales, puis les huit autres). On y glisse un son, depuis la liste, la carte ou les derniers sons ; une case vide ajoute une piste. Cliquer une piste la choisit.
- Carte : molette pour zoomer sous le curseur, glisser le vide pour se déplacer. De près, les noms s'affichent. Les samples se lisent en arrière-plan : la carte ne se fige pas, et seul le dernier point visé se charge.
- Derniers sons : chaque son essayé entre tout seul dans une bande sous la carte, le plus récent d'abord (60 au plus), et son trajet se voit sur la carte. On réécoute d'un clic, on recule et on avance avec les flèches, on en épingle, on en glisse un sur une piste. Rien n'est enregistré : tout s'efface quand le plugin se ferme.
- Macros d'un son : douze par machine. Les six premières font le son lui-même ; les six autres (`p1_m7` à `p16_m12`) le transforment et sont neutres au départ, donc les sons d'usine ne changent pas. Selon la machine : Glissé, Couleur, Largeur, Nuance, Attaque, Drive, Tube, Tremblé, Étouffé, Grain, et pour le kick Plongeon, Harmoniques, Écrasé, Rondeur, pour la snare Fils et Pièce. Elles agissent aussi sur un sample, sauf celles qui changent la synthèse (Plongeon, Harmoniques, Fils, Pièce).
- La page Son montre les douze. La page Kit en montre six par piste, au choix : un clic sur le nom d'une macro la remplace. Le choix vaut pour toutes les pistes de la même machine (tous les hats, par exemple), dans tous les kits ; il est gardé dans le projet et sert de départ aux suivants. Il ne change jamais le son.
- Pads XY, page Son : deux par machine, chacun sur deux macros qui jouent l'une contre l'autre (Drive et Écrasé du kick, Métal et Souffle du hat). Les axes se choisissent.
- Le dé tire les six premières macros. Il ne retouche les six autres que si elles servent déjà.
- Favoris : une étoile sur les sons, les samples et les kits, gardée sur l'ordinateur et commune à tous les projets. Un bouton ne montre qu'eux.
- Filtre par style, pour les kits et les sons. Style d'un son d'usine : ses étiquettes et les kits qui l'emploient. Style d'un sample : les noms de son fichier et de ses dossiers, sinon celui du son d'usine qui lui ressemble le plus.
- Notes de commande communes à la série (canal 16 par défaut, réglable ou aucun) : 52 varier le kit, 55 kick et snare, 56 hats et cymbales, 57 percussions, 62 annuler. Une note de commande ne joue aucun son. En lecture, la même note au même endroit tire la même chose. Le changement tombe quelques centièmes de seconde après la note : pour un export exact, garder le kit voulu plutôt que la note. Un projet d'avant la 0.3 s'ouvre sans canal de commande.
- Cosmogony peut enregistrer et rejouer les réglages, comme pour les autres générateurs.
- Traitement par piste : macros du kit (filtre, disto, clipper, punch, grave, sale, largeur), niveau, panoramique, envois délai et reverb.
- Sortie : Principale (stéréo) ou une des huit sorties séparées, au choix par piste. Délai et reverb dans la principale. Clipper doux de sécurité sur chaque sortie.
- Latence nulle. Le délai suit le tempo de l'hôte. Tonalité : la queue du kick peut suivre la tonique de Cosmogony, l'attaque ne bouge pas.

## Reglages en facade

Les macros du kit, communes à toutes les pistes. Derrière, par piste : douze macros propres au son, niveau, panoramique, envois, muet, solo.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `kit_filtre` | Filtre | -100 à 100 % | 0 | à gauche tout s'étouffe, à droite il ne reste que l'aigu |
| `kit_disto` | Disto | 0 à 100 % | 0 | de la chaleur, puis une saturation franche |
| `kit_clipper` | Clipper | 0 à 100 % | 0 | les crêtes s'écrasent, le kit devient dense et claquant |
| `kit_punch` | Punch | -100 à 100 % | 0 | attaques adoucies, ou plus pointues |
| `kit_grave` | Grave | -100 à 100 % | 0 | le bas s'allège ou s'épaissit |
| `kit_court` | Court | 0 à 100 % | 0 | tous les sons raccourcissent, le kit devient sec |
| `kit_sale` | Grain | 0 à 100 % | 0 | grain numérique, comme un vieux sampler |
| `kit_loin` | Loin | 0 à 100 % | 0 | le kit recule dans la reverb |

## Autres pages de reglages

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `kit_largeur` | Largeur | 0 à 200 % | 100 | du mono au très large |
| `kit_basse` | Basse libre | 0 à 100 % | 0 | la queue du kick raccourcit et les autres sons quittent le grave |
| `varier_ecart` | Écart du dé | 0 à 100 % | 40 | à gauche de petites retouches, à droite d'autres sons |
| `volume` | Volume | -60 à 6 dB | 0 | niveau général |
| `reverb_taille` | Taille | 0 à 100 % | 55 | d'une petite pièce sombre à un grand espace |
| `reverb_ton` | Ton | 0 à 100 % | 22 | reverb sombre ou claire |
| `delai_temps` | Délai | 1/16 à 1/4 | 1/8 pointé | écart des répétitions |
| `delai_retour` | Retour | 0 à 90 % | 35 | nombre de répétitions |

| `seq_actif` | Séquenceur | éteint, allumé | allumé | le plugin joue tout seul, ou attend des notes |
| `son_actif` | Synthèse | éteint, allumé | allumé | le plugin sonne, ou n'envoie que du MIDI |
| `live_drop_macro` | Macro du drop | aucune, 23 macros | Tension | ce que la montée pousse |
| `live_drop_dose` | Dose du drop | -100 à 100 % | 45 | de combien |
| `live_fill_macro` | Macro des fills | aucune, 23 macros | Espace | ce que chaque fill pousse |
| `live_fill_dose` | Dose des fills | -100 à 100 % | 25 | de combien |

Telecommande : tous les reglages se pilotent aussi depuis TouchOSC, par Cosmogony (`plugins/cosmogony/touchosc/`). Depuis la 0.7, la tablette commande aussi la page Live : macros et pads montrés, fill et roll tenus (lâchés seuls après 2,5 s sans nouvelle), sans kick, sans hats, varier, avant, neutre, ressort, portées des mémoires. Depuis la 0.8.3, elle suit la page Live de la 0.8 : Base et ce qu'elle garde, Développer, Contraster, Dépouiller, un seul « Agit sur », sans snares, sans percussions, et la couleur de chaque piste. Depuis la 0.9, Build, son chemin et son étape y remplacent Base. Depuis la 0.11.1, le pad Rolls s'y joue aussi (coups et montée sous le doigt). Un fichier avec cette seule page : `Droz Drum Machine.tosc`.

## Cas limites

- Projet d'avant la 0.6 : il s'ouvre avec le séquenceur éteint et sonne comme avant.
- Séquenceur allumé et notes reçues : les deux jouent. Les notes de commande (canal 16) vont au séquenceur.
- Windows : la fenêtre est dessinée par le processeur. L'engrenage de la page Synthèse permet de revenir à la carte graphique (choix gardé pour l'ordinateur), et d'ouvrir le journal de la fenêtre (blocages, fenêtre ou curseur cachés).
- Fenêtre fermée pendant qu'on tient Fill, Roll, un pad ou une piste : tout est relâché.
- Silence en entrée, puis reprise du son : sans note, sortie exactement nulle une fois les queues éteintes.
- Niveau d'entrée à 0 dBFS, réglages au maximum : l'entrée audio n'est que mesurée. Réglages au maximum : clipper de sécurité, crête sous 0 dBFS, aucune valeur non finie.
- Transport arrêté, boucle, saut de position, changement de tempo : les notes jouent toujours, l'affichage des pas s'arrête avec le transport, le délai glisse vers son nouveau temps.
- Le motif change : l'élan prévu peut monter une fois devant un coup qui ne vient plus. Un coup joué coupe toujours son élan. Un coup fantôme n'en a pas.
- Le dé pendant la lecture : le coup qui sonne finit, le suivant prend le nouveau son. Deux tirages de suite s'annulent un par un.
- Tout au cadenas : le dé ne change rien et le dit.
- Transport arrêté (pads) : pas d'élan automatique, seulement par sa note.
- Automation rapide d'un réglage : macros du kit, niveaux et envois lissés. Les six macros d'un son sont lues à chaque coup : un coup qui sonne ne change pas en route.
- 44,1 à 192 kHz, blocs de 16 à 2048 échantillons, mono : même son. Sortie principale stéréo seulement.

## Qualite attendue

Saturations par intégrale (ADAA), carrés corrigés (polyBLEP) : repliement discret sur les hats aigus. Moins de 15 % d'un cœur avec seize pistes jouées. Latence nulle. Macros du kit au repos : aucun traitement.

## Comment on verifie

- Chaque kit joue le même groove de deux mesures : rendus dans `/mnt/project-files/boite-a-rythme/rendus-0.4/`. On écoute le poids du kick, la place de la snare, les hats derrière.
- Mesure de chaque son d'usine : hauteur de la queue, durée utile, centroïde, crête, comparés aux repères de NOTES.md.
- Tests : élan plus rare quand la Présence baisse, fins de phrase d'abord ; tous les sons finis et audibles, retour au silence, même son à toute taille de bloc, note vers piste, variante liée, sorties séparées, état complet. Dé : cadenas respecté, même graine même tirage, niveau tenu, annuler rend l'état exact. Carte : la table livrée correspond aux sons.

- Fusion : `tests/tests_fusion.cpp` (même son à toute taille de bloc, mémoires, présnare jamais sur un fill, chaque macro audible et sans débordement, export identique à la lecture, liens avec Cosmogony).

## Hors perimetre

Moteur de snare de YoY (dès que son plugin est publié). Effets par groupe, mémoires liées à Cosmogony, hats et percussions approfondis (ensuite). Batterie échantillonnée et kit tiré d'un enregistrement : plus tard.

## Questions ouvertes

- SUPPOSE : Avant ne ramène pas le curseur Énergie que Développer ou Dépouiller a bougé d'un cran.
- SUPPOSE : pages Séquences et Synthèse ont chacune leur Annuler. Sur la page Live, Avant défait le dernier Varier.
- SUPPOSE : la disposition de la page Live (quelles macros sont montrées) n'est pas rappelée par une mémoire, seulement leurs positions.
- SUPPOSE : Neutre remet les raccourcis à leur valeur de départ, sauf le Swing, qui vient du style.
- SUPPOSE : tout sort par défaut dans la sortie principale, un bouton répartit les groupes sur trois bus (kick et snare, hats et cymbales, percussions).
- SUPPOSE : un décalage de couche négatif retarde les autres couches du kick au lieu d'ajouter de la latence.
- SUPPOSE : l'élan automatique ne part que devant les coups francs (force 45 % et plus), jamais si un autre coup de la piste tombe pendant sa montée.
- SUPPOSE : les projets de la 0.2 prennent aussi une Présence de 25 %.
- SUPPOSE : plusieurs pistes des kits d'usine ont déjà un élan, les autres aucun.
- SUPPOSE : le dé ne change jamais le type d'un son (une snare reste une snare).
- SUPPOSE : 30 000 samples au plus. Les étiquettes de caractère ne concernent que les sons d'usine.
- SUPPOSE : le silence au début d'un sample est retiré à la lecture, pour que le coup tombe sur le temps (sauf dans un projet d'avant la 0.3).
- SUPPOSE : glisser un son de la carte vers une piste prend le dernier son sur lequel on s'est arrêté, et la piste choisie retrouve celui qu'elle avait.
- SUPPOSE : deux styles cochés montrent les sons de l'un ou de l'autre.
- SUPPOSE : cliquer un point de la carte pose le son sur la piste ; annuler le retire.
- SUPPOSE : la queue du kick suit la tonalité seulement si on l'allume.
