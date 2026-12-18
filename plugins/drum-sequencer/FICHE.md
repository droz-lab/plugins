# Fiche : Droz Drum Sequencer

<!--
Signé Zomban & Opus. Le comportement de référence est le prototype web (prototype-grille.html, 0.0.63) :
le moteur C++ en est un portage, vérifié identique par les tests (empreintes de 8 mesures par style).
-->

## Intention

Une boîte à rythme générative : on choisit un style (trap, house, techno, drum & bass, rock...), elle écrit un groove complet de 12 pistes dans l'esprit du style, le joue calé sur le DAW et l'envoie en MIDI vers un drum rack. On le fait muter (dose 1 à 5, intensité visée) et on le sculpte avec quatre gestes (densité, complexité, symétrie, énergie). Il sert en compo et en live : trouver vite un groove carré mais pas ennuyeux, avec des variations et des fills toujours différents.

## References d'ecoute

- XO (XLN) : on prend le séquenceur 8 pistes à vélocité par pas, les mini-patterns à glisser, la clarté. On ne prend pas la carte des sons (la synthèse viendra en V2).
- Wavgrind : on prend l'équilibre entre complexité et simplicité, le « carré mais vivant ». On ne prend pas le moteur audio.
- XLN Life : on prend les contrôles organiques (densité, complexité, énergie). On ne prend pas le découpage d'audio.

## Signal

- Entrée : aucune (ni audio, ni MIDI utilisé).
- Réglages -> moteur (grooves écrits par style, recombinés par temps, gestes, hat 2 à modes, contretemps snare/clap, anticipations du kick, dialogue entre pistes) -> deux parties A et B de 16 pas.
- Lecture : position et tempo de l'hôte lus à chaque bloc. Forme du cycle de 4 mesures (AABA...), calques variation et fill tirés par mesure (graine propre à chaque fill joué), swing, humain et toucher du style, probabilités.
- Sortie MIDI : un seul canal (10 par défaut), une note par piste (kick 36, snare 38, charley 42, open hat 46...), notes courtes. Rolls joués en coups rapprochés.
- Sortie audio : stéréo, silencieuse sauf si Écoute est allumée (batterie d'esquisse, volume lissé, limiteur tanh).
- Latence : nulle. Calé au tempo : oui, ne joue que quand l'hôte joue.

## Reglages en facade

Derrière : forme, var et fill par mesure, fills et leur longueur, dose de mutation et bouton Muter, humain, coupure par piste, canal MIDI, écoute et son volume, taille de la fenêtre.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `style` | Style | 34 styles en V1 | Trap | tout le groove est réécrit dans l'esprit du style |
| `intensite` | Intensité | 1 à 5 | 3 | du groove nu (1) au groove chargé (5) |
| `densite` | Densité | 0 à 100 % | 50 | les coups doux tombent d'abord ; en haut les hats se remplissent |
| `complexite` | Complexité | 0 à 100 % | 40 | rolls, décalages, anticipations ; en bas, vraiment simple |
| `symetrie` | Symétrie | 0 à 100 % | 60 | la 2e moitié de la mesure rejoue la 1re (haut) ou s'en écarte (bas). Sur le pad Forme (0.12), l'axe vertical montre l'Asymétrie = 100 − Symétrie : en bas à gauche basique, en haut à droite le plus complexe et asymétrique |
| `energie` | Énergie | 0 à 100 % | 50 | accents, open hats ; règle aussi toute la dynamique (0 % : vélocités à 35 %, son plus sourd dans l'écoute ; 100 % : +20 %) |
| `variation` | Variation | 0 à 100 % | 50 | plus de notes ajoutées, retirées ou roulées dans les mesures Var, coups probables plus présents |
| `swing` | Swing | 50 à 75 % | 52 | les doubles croches paires reculent (50 = droit) |

Version 0.12 (jeu en direct, 2026-12-11, choix de Zomban) : Drop (bouton Drop du panneau Régénération) = une montée de 1 à 32 mesures, une respiration au choix, puis un impact (kick plein, crash) qui devient la mesure 1 d'un nouveau cycle ; par défaut il revient au pattern, une mémoire armée part à l'impact ; second appui pendant la montée = annuler ; la barre de progression du drop s'affiche dans le panneau. Freeze : toggle, aussi cadenas général (pas de nouveaux réglages, éditions ni mémoires tant qu'il tient), la timeline du DAW continue et le groove reprend à sa place. Vie : un curseur dans l'onglet Jeu, « Détails » ouvre Ornements (l'ancien curseur Variation) + Changent / cadenas, Évolution + Retour à l'idée, Fills, Courbes. Bascule déplacée dans l'onglet Mémoires. Pad Montée renommé Énergie. Point « i » par panneau (survol ou clic). Menu Style par familles avec recherche. Polymétrie par famille à la Régénération (Techno, Trance / Psy, Syncopes, House / Garage, Bass music : une percussion libre tourne sur 12, 6, 10 ou 14 pas, reprise à la mutation suivante). Régénération autour de ma grille : après Nouveau pattern ou Compléter, Régénérer applique des gestes de batteur à la grille qui joue (kick anticipé, ajouté ou retiré, ghosts autour du backbeat, rolls et accents de hats, contretemps, open hat, percus décalées, un temps de silence) au lieu de repartir du style ; kick du 1 et backbeat gardés ; rechoisir un style y renonce. 6 courbes au plus (3 rangées de cartes à partir de 5). Mes règles (⚙ Préférences, 7 règles du prototype : kick sur le 1, pas de kick avec la caisse, pas de charley sur le kick, pas de ghost juste avant la caisse, open hat sur le dernier contretemps, pas de rolls de charley, pas de percus sur le 1) : notes générées seulement, gardées dans le projet et sur le poste (preferences.xml) pour les nouvelles instances.

Version 0.13 (retours Zomban 2026-12-12) : à côté de Régénérer, trois boutons K+S, Hats et Percs régénèrent seulement ce groupe (pistes 1-4, 5-8 ou 9-12) selon la dose ; les autres pistes, la forme, la graine, l'intensité et les courbes ne bougent pas, les cadenas restent ; si rien n'a changé (piste vide, style à un seul groove), il réessaie un peu plus fort. Notes MIDI 55, 56, 57 sur le canal des commandes. Nouveau type de fill « Batteur », d'après le moteur de Patafill (yoy) : un break qui passe par tout le kit (kick sur les temps forts, caisse au milieu du fill, toms de plus en plus présents et qui descendent de l'aigu au grave, hats qui s'effacent, deux percus au plus, ghosts, ratchets, une des quatre formes d'accents, subdivision mixte par temps) ; une fois sur trois, un fill d'une mesure garde le groove jusqu'au milieu de la mesure (idée de Compost) ; il entre dans le choix « auto » de toutes les familles. Montées de drop (jouées comme un batteur) : la densité monte d'un bout à l'autre (départ et force selon l'intensité, comme en 0.12) ; par-dessus, 13 jeux de batteur en 4 niveaux (roulement, linéaire, paradiddle, cascade de toms, 3-3-2, unisson kick + tom, flas, doubles de kick, ghosts, hats, percus, ride ou cloche, clap) remplacent le roulement de caisse, une cellule de 2 temps par jeu, choisis selon la place dans la montée comme les rôles de Patafill (hats, ride et ghosts au début, caisse au milieu, toms, flas et unissons vers la fin). Une phrase tient une unité de 1, 2 ou 4 mesures (thème sur les cellules paires, développement sur les impaires, relance sur la dernière), les unités suivent A A B A. La fin (½ mesure à 2 mesures) est tirée parmi six : roulement, break, cascade de toms, stop, unisson, hats. Le fill Batteur enchaîne aussi ces jeux six fois sur dix. Drop et arc : si un arc tourne, l'impact du drop tombe à la fin de l'arc (montée de la longueur choisie si elle tient, sinon plus courte ; moins d'une demi-montée avant la fin : fin de l'arc suivant).

Version 0.16 (retours Zomban 2026-12-18) : colonne de droite sans onglets, de haut en bas RND · Drop, Mémoires (avec Bascule, Swing et Humain, gardés par chaque mémoire), Jeu, Gestes. RND (à la place de Régénérer, comme CCB Rack) : bouton RND relié par un fil lumineux à Amount (`dose`, 1 à 5) et Intensité (`intensite_visee`, 1 à 5) ; on règle les deux puis RND, quantifié à la mesure suivante pendant la lecture (second appui = annuler). Les boutons K+S / Hats / Percs du haut sont retirés : chaque groupe de la grille a son dé (même RND, groupe seul, quantifié), son M et son S (coupure et solo de tout le groupe, Alt + clic sur M = solo) ; le style du groupe s'ouvre au-dessus des pas. Plus de dé pour la Vie. Drop : bouton animé commun (`droz::ui::BoutonDrop`, montée, respiration, impact, armé) ; « Drop » retiré des réglages d'arc (l'arc ne finit plus en drop). Freeze (`freeze_longueur`) : ½ temps, 1 temps, 2 temps, ½, 1, 2, 4 mesures. Dosage (bouton du Jeu) : part de chacun des 9 types de fill en mode auto et des 4 sortes de variation (ajouts, trou d'un temps, retraits, rolls et hauteur), 0 à 200 %, 100 % = le style. Pendant un fill, pitch, decay et effet Haas bougent (comme Patafill) : par Boson par défaut, ou en MIDI (note transposée, CC 72 decay, CC 76 Haas remis à 64 après le fill), ou éteint (⚙ > Fills). Grille : mode Sél. (rectangle sur plusieurs pistes), Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+D (dupliquer à droite), Suppr, Ctrl+A, Échap. Petite croix sur chaque mesure de la Séquence : la mesure ne joue pas, le cycle se raccourcit à 1, 2 ou 3 mesures (jamais 0), drop et bascule suivent. Taille de la fenêtre dans ⚙. Mes règles : + pattern basique (kick, snare, charley seulement), deux mains comme un batteur (deux frappes au plus par pas, priorité caisse > percus > hats, un roll prend les deux mains), jamais de percus avec le kick. Gestes (densité, complexité, symétrie, énergie) actifs sur une grille dessinée à la main (neutres à leurs valeurs par défaut). Psytrance : kick sur tous les temps, fills compris. Drill UK : caisse sur 2.4 et 4.3. Bug : note MIDI d'une piste, la note du kit ne coche plus « Octave -2 », recliquer la note cochée revient à celle du kit, et une mémoire ne remet plus l'ancienne note / sortie de hauteur.

Sur la grille (0.3, rendu du prototype) : clic = poser / enlever (vélocité et probabilité des voyants Vél / Prob), glisser vertical = le mode « Glisser » choisi (Vél, Prob, Écart, Roll ; Maj = probabilité, Alt = écart), glisser horizontal = remplir la ligne, Ctrl + clic = roll, clic droit = effacer. Cadenas par piste : la piste garde ce qu'elle joue (mutation, style, variations et fills ne la touchent plus). Annuler / rétablir (Ctrl+Z, Ctrl+Maj+Z), copier A vers B et B vers A, effacer mes notes. 4 banques A-D de 16 mémoires, avec nom et couleur : case vide = ranger, case pleine = rappeler à la bascule, Maj + clic = écraser, Alt + clic = vider, pastille = couleur, double-clic ou clic droit = renommer et menu. Gestes : Densité, Complexité, Symétrie et Énergie se règlent sur deux pads XY (Forme : Complexité / Symétrie ; Montée : Densité / Énergie). Calques variation et fill affichables ou masqués. Arc (`arc` : Off, 8 ou 16 mesures ; `arc_forme` : Montée, Montée sur la 2e moitié, Vague, Montée puis chute ; `arc_profondeur` : ± 10, 20, 35 ou 50 %) : le point Densité / Énergie bouge mesure par mesure autour des gestes (ligne orange sur le pad Montée), fill 2 fois plus long en fin d'arc. Export MIDI (0.5) : menu Export MIDI (le cycle, 1, 2 ou 4 cycles, avec ou sans variations et fills ; parties A et B sur une mesure ; chaque piste), tuiles à glisser dans le DAW ou à enregistrer ; (0.12 : plus de flèche d'export sur les parties ; le nom d'une piste ne s'exporte plus, glissé vers le haut ou le bas il règle tous les pas de la piste selon le mode Glisser, Maj = probabilité, Alt = écart ; les pistes s'exportent dans le menu Export). Le .mid contient exactement ce qui joue. Vitesse (`vitesse` : ×½ half-time, ×1, ×2 double-time) : le motif lit la position du DAW multipliée ; le tempo usuel du style s'affiche à côté du tempo du DAW (orange quand on en sort), un plugin ne peut pas changer le tempo du DAW. Tempo du clip exporté : DAW ou milieu du tempo usuel du style. Onglet Jeu (0.6, comme le prototype) : curseurs Variation, Swing, Humain (un seul dé pour tout le Jeu ; le dialogue entre pistes reste dans le moteur à 40 %, son réglage `dialogue` est retiré de l'interface en 0.12 : doublon avec le geste Forme) ; Fill : allumé ou non, type (`type_fill` : auto selon le style, type qui tourne du plus calme au plus fort, ou type fixe Caisse, Toms, Hats, Coupure, Percus, Unisson, Silence, Break, Batteur ; chaque fill reste un nouveau break), longueur, cadenas (garder le break qui vient de jouer) et ◀ (revenir aux breaks précédents) ; Variations (`variations_changent` : Changent à chaque cycle ou Fixes) + cadenas (garder celles du cycle) ; Groove : importer un .mid (bouton ou glisser), son toucher et son placement remplacent le swing, dose réglable, × pour le retirer. Canal MIDI et Écoute sont dans ⚙ Préférences. Dés : Forme et Montée (gestes tirés entre 10 et 90 %), et un dé par piste (nouvelle graine pour la piste seule). Mesure (0.7, `mesure` dans la barre du haut) : 4/4, 12/8 et 6/8 ternaires (temps divisé en 3, triolets, pas de swing), 5/4, 7/8, 9/8, 5/8 ; la mesure se compte depuis le début du DAW. Longueur par piste (engrenage de la piste, de 2 à 32 pas) : une piste plus courte ou plus longue que la mesure tourne en décalé (polymétrie), sa longueur s'affiche sur l'engrenage ; l'export écrit la signature rythmique. Hauteur (0.8) : bouton Pitch de la barre d'édition (glisser une note règle sa hauteur de −12 à +12 demi-tons ; Alt : le roll glisse ; sans le mode : Ctrl + Alt ; un clic remet à 0), gamme (`gamme` : penta mineure, mineure, majeure, phrygien, penta majeure, chromatique) des percus mélodiques et des variations de hauteur générées par style (rolls de hats qui glissent en trap, percus en question-réponse). Engrenage de piste : Toute la piste (0.12, parties A et B d'un coup, notes qui jouent) = vélocité (−20 %, −10 %, +10 %, +20 %, ou toutes à 127, 100, 80, 60), probabilité (100 à 25 %), écart de vélocité, roll, hauteur à 0 ; longueur, note MIDI, sortie de la hauteur (notes transposées, ou note fixe + CC de hauteur 64 = 0, numéro et plage réglables), solo (bouton S à côté de M depuis la 0.12, aussi Alt + clic ou clic droit sur M). Courbes (0.8, panneau sous la grille, 4 au plus) : chacune vise une piste ou un groupe (kick + snare, kicks, snares, hats, percussions, tout) et règle Pitch (notes transposées), Filtre (CC 74), Decay (72), Volume (7), Pan (10), Effet (91) ou un CC libre ; forme rampe, LFO, pas par temps, suit les accents, souffle (fills et silences) ou dessin au crayon (Maj : ligne, Alt : par temps) ; cadenas (mutation et style la gardent), On, dé, ×. Générées avec le style. Régénération (0.12) : doses 1 à 3, elles gardent forme et adressage et bougent un peu (phase, courbure, détail) ; dose 4, une sur deux change de forme ; dose 5, toutes changent, cible et paramètre compris (jamais deux sur le même CC) ; dessins seulement à 5, cadenas jamais. Courbes vivantes (0.12) : Énergie = amplitude autour du centre (50 % = la courbe telle quelle), Complexité = petits mouvements pas à pas (et deux pas par temps en forme « pas » au-dessus de 70 %), Densité = combien de pas bougent, Symétrie haute = le détail se répète à chaque demi-mesure, basse = le LFO dérive de mesure en mesure ; mesure « Var » = variante (LFO décalé et deux fois plus vif, autres pas, rampe retournée, souffle ouvert). Le pitch ne prend que l'énergie, les dessins et la forme « accents » ne sont pas modulés. Elles partent en CC pendant la lecture et dans le clip exporté (option Courbes). Évolution (0.9, `evolution`, onglet Jeu, 0 % par défaut) : à chaque cycle de 4 mesures, les pistes qui évoluent (case « Évolue à chaque cycle » de l'engrenage, point orange ; toutes sauf kick et snare par défaut) changent un peu, de façon cumulée : notes probables retirées, notes du groove voisin ajoutées, vélocités reprises. Elle repart du pattern à chaque lecture depuis le début (le cycle 10 sonne toujours pareil, l'export aussi) ; la grille montre le pattern du cycle qui joue ; cadenas = garder ce que l'évolution a fait (écrit dans la grille, évolution remise à 0). Style par groupe (0.10) : l'étiquette de chaque groupe (Kick et snare, Hats, Percussions) ouvre un menu de styles par famille ; le groupe prend ses pistes de ce style (les percussions prennent aussi ses sons), « Comme le style principal » le remet. Bouton Patterns (à côté du Style) : Mes patterns (enregistrer sous un nom, même nom = remplacer, recharger, supprimer ; grilles A et B, forme, mesure, fills, variations, courbes, gestes, styles des groupes ; ne touche pas aux notes, sortie de la hauteur et solo des pistes) et Mes styles (un mélange de styles par groupe), gardés sur le poste (dossier Droz/Drum Sequencer, fichiers mes-patterns.xml et mes-styles.xml). Pistes ajoutées (0.10, bouton « + Piste », jusqu'à 4) : hors styles, ni variation, ni fill, ni évolution ; on les dessine ou on les tire au dé (coups au hasard selon la densité) ; note 60 à 63 par défaut, réglable ; coupure, solo, longueur, retirer (engrenage) ; les lignes se resserrent pour que la grille garde sa hauteur. Conditions par pas (0.11, comme Elektron et le prototype) : 1:2, 2:2 (une mesure sur deux), 1:4 à 4:4 (une sur quatre), FILL (seulement quand la mesure a son fill), !FILL (seulement sans fill), PRE (comme la dernière condition de la piste) ; le générateur en pose sur des coups doux quand la complexité monte, Maj + Alt + clic les fait tourner à la main, étiquette en haut à droite de la case ; lecture et export les suivent. Patterns > Nouveau pattern (grille vide) et Compléter ma grille (0.11) : lit la grille (kick, backbeat, hats, rolls, ghosts, percus), prend le style le plus proche (affiché « lu à … % » dans le pied de page), garde les pistes dessinées, génère les autres, B reprend les pistes de A, tire forme, variations, fills et dose de variation. Banques de mémoires (0.11) : A à D au départ, + en ajoute jusqu'à Z, Alt + clic retire une banque vide. Visite guidée (0.11) : 5 étapes au premier lancement (choisir, écouter, muter, ranger, glisser), à revoir dans ⚙ Préférences. Bascule des mémoires (`bascule`, panneau Mutation) : Temps, Mesure ou Cycle (défaut), une mémoire rappelée en lecture part au prochain temps, à la prochaine mesure ou au début du cycle.


## Autres pages de reglages

Onglet Jeu (Vie et ses détails), panneau Régénération (Drop, Freeze), ⚙ Préférences.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `vie` | Vie | 0 à 100 % | 50 | d'un geste, à quel point la batterie bouge : 0 = figée, 50 = normal, 100 = très vivante (ornements, évolution, fills, courbes) |
| `vie_fills` | Vie : fills | 0 à 100 % | 50 | part des fills dans la Vie : bas = les fills se répètent, haut = chaque fill est un nouveau break |
| `vie_courbes` | Vie : courbes | 0 à 100 % | 50 | combien les gestes et variations font bouger les courbes CC |
| `evolution_retour` | Retour à l'idée | Jamais, 4, 8, 16 cycles | Jamais | l'évolution repart du pattern de départ tous les N cycles |
| `intensite_visee` | Intensité (RND) | 1 à 5 | 3 | s'applique seulement au clic sur RND |
| `drop_montee` | Montée du drop | 1 à 32 mesures | 2 | longueur de la montée : caisse qui se resserre, kick qui s'efface, courbes qui s'ouvrent |
| `drop_respiration` | Respiration du drop | Aucune, 1 croche, 1 temps, 2 temps, 1 mesure | 1 temps | le trou juste avant l'impact, changeable à la volée |
| `drop_intensite` | Intensité du drop | 1 à 5 | 3 | 1 très subtil, 2 plus fin, 3 le dosage naturel, 4 juste au-dessus mais utilisable, 5 abusé (pas de kick avant la fin, crash et vélocités au maximum) |
| `drop_rotation` | Drops qui tournent | on / off | off | chaque drop prend l'intensité suivante (1 → 5) |
| `arc_drop` | Arc qui finit en drop | on / off | off | retiré de l'interface en 0.16, sans effet (identifiant gardé) |
| `freeze` | Freeze | on / off | off | fige et boucle les dernières mesures ; le morceau continue derrière, rien de nouveau n'entre |
| `freeze_longueur` | Longueur du freeze | ½ temps, 1 temps, 2 temps, ½, 1, 2, 4 mesures | 1 mesure | longueur de la boucle figée |
| `canal_commandes` | Canal des commandes | 0 à 16 | 16 | notes MIDI reçues : 36-51 mémoires de la banque affichée, 52 Régénérer, 53 Drop, 54 Freeze, 55-57 Régénérer kick+snare / hats / percus (0 = aucune) |

⚙ Préférences > Cosmogony : « Suivre le drop de Cosmogony » (oui par défaut, gardé dans le projet, pas un paramètre
d'hôte). Quand Cosmogony lance un drop (par Boson), le Drum Sequencer fait le sien avec la montée, la respiration et
l'intensité de Cosmogony, impact sur la même noire ; Cosmogony annule, le drop suivi s'arrête. Sans Cosmogony qui
publie (ou fermé depuis plus de 2 s), rien ne change. Le Drum Sequencer envoie aussi ses frappes de kick (piste 1) et de
caisse (piste 3) par Boson, datées en noires, pour la basse qui suit et le ducking.
⚙ Préférences > Cosmogony : « L'énergie de Cosmogony règle la Vie » (oui par défaut, gardé dans le projet). La moyenne
de l'énergie des bus 1, 3 et 4 de Cosmogony multiplie la Vie par paliers de 25 % (énergie 0 = Vie x0,5, milieu = Vie telle
quelle, 1 = Vie x1,5, plafond 100 %), seulement au début d'une mesure, avec une marge pour ne pas osciller sur une
frontière. Le Freeze bloque aussi ce changement.
⚙ Préférences > Cosmogony : « Le jeu de Cosmogony règle style, swing, groove, gestes » (0.14, oui par défaut, gardé
dans le projet). Ce que la main bouge dans Cosmogony arrive ici : style (sauf « Chacun le sien »), swing (0 droit = 50 %,
1 = 67 %), humain (0-1 = 0-25 %), groove (Shuffle, Dilla, En avant, En arrière remplacent le groove importé ; Droit retire
seulement celui qu'il a posé), densité, complexité et symétrie (moyenne des bus 1, 3 et 4, valeur propre d'un bus
verrouillé). Seul ce qui change est recopié : une retouche locale tient jusqu'au prochain mouvement de Cosmogony ; au
premier contact, seules les valeurs qui diffèrent des défauts de Cosmogony sont imposées. « Garder partout » dans
Cosmogony range l'état dans la mémoire de la même case (banque = Galaxy).

0.15 (retours Zomban 12/12) : l'énergie de Cosmogony (moyenne des bus 1, 3, 4) règle aussi le paramètre Énergie du DS
(0-100 = 0-100, donc les vélocités suivent) ; swing de Cosmogony 0-100 % = 50-75 % ici ; le swing s'ajoute au groove
(il n'est plus grisé quand un groove est choisi) ; le style du live de Cosmogony s'applique quand le style DS de
Cosmogony est « Chacun le sien » ; quand l'arc de Cosmogony tourne, l'arc du DS se met en pause (réglage rendu à
l'arrêt). Mappage : chaque réglage touché à la main est annoncé à Cosmogony (looper en mode mapping) et peut être
rejoué par lui ; le numéro d'instance est gardé avec le projet.


Cosmogony (0.13, Boson) : voyant « orbites liees » en haut a droite (orange quand Cosmogony mene) ; son etat en bas a droite (tonalite, partie, energie batterie, montee, effet sur la Vie et la tonalite). ⚙ Preferences : Suivre le drop ; l'energie regle la Vie ; kick, snare et percus suivent la tonalite (sons supposes en do, -5 a +6 demi-tons, hats exclus ; SUPPOSE : reference en do) ; les snapshots de Cosmogony rappellent mes memoires (case n de la Galaxy g = memoire n de la banque g, au moment choisi par Cosmogony). Le Drum Sequencer se signale a Cosmogony chaque seconde.

## Cas limites

- Silence en entree, puis reprise du son : sans objet, pas d'entrée. À l'arrêt de l'hôte, plus aucune note, un note-off par piste.
- Niveau d'entree a 0 dBFS, reglages au maximum : sans objet pour le MIDI. L'écoute passe par un limiteur, sortie toujours finie.
- Transport arrete, boucle, saut de position, changement de tempo : chaque coup est une fonction de la position, donc une boucle rejoue exactement la même chose ; saut ou boucle = note-off de toutes les pistes puis reprise à la position. Tempo ou position absents : rien ne joue. Tempos extrêmes (20 à 999) : aucune note bloquée.
- Automation rapide d'un reglage : le groove est regénéré dans le bloc (sans allocation) ; changer de style envoie d'abord les note-off de l'ancien kit.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : mêmes notes au même échantillon quelle que soit la taille de bloc.

## Qualite attendue

- Repliement : aucun traitement non linéaire dans le chemin MIDI. L'écoute (oscillateurs simples, bruit filtré, tanh) sert à entendre le groove, pas à être enregistrée.
- Charge : quelques dizaines de microsecondes par regénération, négligeable en lecture.
- Latence : nulle.
- Déterminisme : même style, mêmes réglages, même graine, même position = mêmes notes, à l'écoute comme à l'export.

## Comment on verifie

- `drum-sequencer_moteur` : 8 mesures identiques au prototype pour chaque style, déterminisme, gestes et intensité qui agissent, fills différents à chaque passage, mutation.
- `drum-sequencer_plugin` : notes sur le canal 10, note-off à l'arrêt, boucle qui rejoue la même chose, mêmes notes en blocs de 64 et 512, piste coupée, tempos extrêmes, rendu WAV d'écoute (Trap et House).
- Tests communs et pluginval niveau 5.
- À l'oreille : dans Bitwig ou Ableton, un drum rack derrière (Ableton : MIDI From = la piste du plugin, puis le nom du plugin, pas Post FX). Boucle de 4 mesures : le groove ne bouge pas, les fills changent à chaque passage.

## Hors perimetre

Cette version 0.1 ne fait pas encore : la synthèse des sons (V2), le style par groupe de pistes, l'import de groove, les pistes ajoutées. Tout cela existe dans le prototype et arrive par étapes.

## Questions ouvertes

- SUPPOSE : canal MIDI 10 par défaut (batterie General MIDI) et notes General MIDI par piste ; à valider dans le drum rack de Zomban.
- SUPPOSE : couleurs des pistes et des calques prises dans `droz::ui` (variation en bleu, fill en violet) ; les couleurs du prototype (kicks rouges, snares orange, variation cyan, évolution ambre) demandent une PR `commun:` sur l'habillage.
- SUPPOSE : Écoute éteinte par défaut (le plugin est d'abord une source MIDI).
