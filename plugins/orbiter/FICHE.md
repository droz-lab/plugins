# Fiche : Droz Orbiter

<!--
Signé Zomban & Opus. Proposition complète (Claude Doc) : https://claude.ai/artifact/LiuKM5oH8zruuzWYFKH5jc
Moteur de notes : celui de Compost (plugins/compost/moteur, de Fx), lié tel quel, jamais copié (accord de Fx).
Première sortie visée : 0.3 (choix de Zomban du 12/12), avec les paliers 0.1 à 0.3 essayés par liens d'artefact.
-->

## Intention

Un générateur MIDI pour le live, un par piste : on lui donne un rôle (sub, basse, drone, pad, accords, arpège, lead,
contrechant ; acid, percs synthé, ear candy FX et transitions depuis la 0.5), il écrit une partie juste sur l'harmonie que
Cosmogony publie par Boson (tonalité, grille en degrés, partie, énergie du bus, drops) et la fait vivre : une idée
stable, des variations et un jeu dans les drops écrits par le générateur, que Zomban active et dose. Pour jouer en
live seul ou avec des musiciens, de l'ambient à la tech, sans jamais être ennuyeux sauf si on fige (Freeze).

## References d'ecoute

- Compost (Fx) : on prend tout le moteur de notes (26 jeux de basse, voix d'accords, nappe, arpèges, mélodie,
  contrechant Réponse, tension et profils de partie, CC et ducking). On ne prend pas le chef et les pupitres
  (Cosmogony est le chef), la partition, ni la batterie.
- Droz Drum Sequencer : on prend le modèle de jeu (idée, curseur Vie + Détails, Freeze, drops, commandes par notes
  MIDI, mémoires en banques de 16) et la DA. On ne prend pas les styles de batterie.
- Scaler 3 / Captain Plugins : l'état partagé entre instances, ici par Boson et pas par un plugin chef.

## Signal

- Entrée MIDI : seulement les commandes (canal réglé dans ⚙) et, plus tard, la Capture. Pas d'entrée audio.
- Boson (libs/droz_live) lu à chaque bloc : tonique, mode, gamme (jeu.h, 25 modes de Compost), transposition, grille
  en degrés (32 pas, durées, tenu), pas courant, partie, énergie générale et du bus suivi, phase du drop, mesure
  d'impact, réglages de jeu globaux (densité, complexité, symétrie, verrous), frappes du Drum Sequencer, commandes
  snapshot armé / tombé / gardé. Sans Cosmogony vivant : tonalité et grille locales, voyant « orbites liées » éteint.
- Grille (0.4) : `grille_source` Suit Cosmogony (la grille de Boson) ou Autonome : Orbiter écrit sa propre grille avec
  le générateur de progressions de Compost (le même que Cosmogony), lié tel quel. `grille_macros` : en Autonome,
  l'énergie, les drops, l'arc, le style et les snapshots de Cosmogony restent suivis (cochée) ou sont ignorés.
- Idée : écrite par le moteur choisi (Compost en 0.1-0.3, Markov en 0.3) dans un fil hors temps réel, sur la longueur
  de la grille, gardée EN FONCTIONS (degré de l'accord ou de la gamme, octave, approche) : un changement de grille,
  de tonalité ou de mode la ré-réalise sur les nouveaux accords au plus court, sans la recomposer.
- Vie : variation par tour (part réglable), évolution fonction du numéro de cycle (déterministe), fantômes,
  passages, silences, ornements. Trajectoire : l'énergie du bus en 5 paliers (densité, octave, voix, vélocité,
  ouverture des CC) et un comportement par rôle pour montée, respiration et impact. La respiration est un silence joué à la
  note près, juste avant l'impact (drone et ear candy continuent) ; la table de l'impact bascule pile sur l'impact (0.10.1).
- Table publiée sous `juce::SpinLock`, le fil audio fait `ScopedTryLock` et garde l'ancienne ; bascule à la
  quantification (temps, mesure, fin de grille). Base `savoir/` de Compost chargée une fois par processus.
- Rôles de la 0.5 (moteurs de libs/droz_gen, demande de Zomban du 20/12) :
  - Acid (bus 7) : une ligne façon 303 écrite d'après les statistiques d'un corpus de 24 motifs en degrés (6 familles),
    jamais un motif rejoué ; accents (vélocité + CC timbre à 110), slides (la note se lie à la suivante), octaves.
  - Percs synthé (bus 4) : deux couches euclidiennes ou des cellules A A B A, qui évitent les temps (kick, caisse claire)
    et le kick réel du Drum Sequencer ; chaque coup envoie un CC de bruit (timbre) et un CC de longueur.
  - Ear candy FX (bus 8) (0.13 : quand un shaker ou un arpège remplit la mesure, il laisse la place au kick et à la snare
    seulement, au lieu de se taire) : des objets rares (gouttes, bulle, grain, cloche, glitch), notes et rafales de CC, posés dans
    les trous des autres pistes (notes des autres Orbiter et frappes du DS lues par Boson) ; la Rareté règle leur chance
    de jouer à chaque tour, un objet dont la place est prise se tait en entier.
  - Transitions (bus 8) : la voix FX de Compost (frappes 36 à 41 d'un Drum Rack : impact, coup inverse, roulement,
    montée, bruit montant, bruit descendant). Dans la boucle : un petit passage en fin de grille. À chaque drop de
    Cosmogony : la montée (longueur et intensité du drop) et l'impact, joués à la date de l'impact, plus la courbe de
    montée sur le CC timbre.
- Sortie MIDI : un canal (1 par défaut), notes du rôle ; deux CC envoyés avec les attaques selon le rôle (`cc_a` timbre,
  `cc_b` longueur) ; 4 courbes CC (moteur droz::courbes, bouton + jusqu'à 8) ;
  Program Change et CC de sélecteur à la bascule d'une mémoire (Analog Lab V : Bank MSB = playlist, Bank LSB = song,
  Program = preset ; Vital : CC vers un sélecteur d'instruments de Bitwig).
- Sortie audio : stéréo, silencieuse sauf Écoute (petite synthèse d'esquisse, saturation douce tanh).
- Boson en retour : présence (Qui écoute), nom de la piste (zone Pistes). Depuis la 0.13, inscrit au panneau Pistes de
  Cosmogony (nom, rôle, bus) : couper, solo, figer et régénérer agissent sur Orbiter. Sans Cosmogony, rien n'est imposé.
- Lien Biocycles (0.5) : un Biocycles posé sur la même piste de l'hôte (même nom de piste) se lie tout seul. Orbiter
  lui donne, par la zone partagée Liens (libs/droz_live liens.h), l'énergie qu'il joue, la longueur de sa grille et
  ses drops (phase et position de l'impact). Lié : bouton « Biocycles lié » dans l'en-tête, l'onglet Courbes se
  cache et les courbes d'Orbiter n'envoient plus de CC (Biocycles fait ce travail). Menu du bouton : « Garder les
  courbes d'Orbiter » (onglet et CC reviennent, gardé dans le projet). Biocycles fermé ou muet depuis 2 s : délié.
- Latence nulle. Calé au tempo : ne joue que quand l'hôte joue.

## Reglages en facade

Quatre onglets (accord de Zomban, 12/12) : Jeu, Courbes, Mémoires, Sortie. Huit réglages au plus par page.
21/12 (Zomban) : la page Sortie s'ouvre par l'engrenage en haut à droite, avec la taille de la fenêtre (75, 100,
125, 150 %) ; Capturer est dans le menu du bouton Bibliothèque ; Ctrl+Z annule un réglage, Ctrl+Y (ou Ctrl+Maj+Z) le
refait ; Freeze porte le flocon, et tout ce qui tire au hasard (dés, Régénérer, Générer) porte le dé commun
(`droz/icones.h`).
0.8 (Zomban, 21/12) : les onglets passent EN BAS, la grille reste visible sur toutes les pages et prend la place qui
reste au-dessus (elle rétrécit quand la page en demande plus). En haut : Bibliothèque, source de la grille, Grille,
Gamme, engrenage. Édition complète dans la grille : clic dans le vide = une croche à la double croche la plus proche
(à la hauteur de la rangée ; en mode Gamme, seulement des notes de la gamme), glisser une note = la déplacer (temps et
hauteur, pas de la double croche), son bord droit = sa longueur, double-clic ou clic droit = l'effacer. La partie
éditée devient la phrase jouée (en fonctions sur la grille qui jouait, Vie et énergie s'y appliquent encore), gardée
dans le projet (`phrase_jouee`, aussi pour une phrase chargée de la bibliothèque) ; Ctrl+Z annule une édition ;
Régénérer revient au moteur ; un texte orange au-dessus de la grille dit qu'une partie imposée joue. Jeux de basse
rangés par familles dans le menu (Posées, Électro, Doubles croches, Groove, Du monde, Arpégées) ; cadre Idée : rôle et
jeu, moteur et style, réglages du rôle, rangée Varier (dés), gestes avec Quand (`quantif`) en tête.

0.10 (Zomban, 22/12, maquette « chemin créatif ») : la façade se lit de haut en bas.
- En haut : Bibliothèque, les outils de la grille (Sélection, Crayon, Gomme), source de la grille, Grille, Gamme,
  engrenage (taille 90, 100, 125, 150 % de 1080 × 860).
- « 1 · Qu'est-ce qui joue » : les 12 rôles en tuiles dessinées (clic = `role`), puis les jeux du rôle en vignettes qui
  montrent leur motif (calculé par l'atelier sur la grille du moment), rangés par familles pour la basse ; flèches
  quand ils ne tiennent pas sur une ligne (clic = `jeu`).
- La grille au centre (rouleau), toujours visible.
- Décider : Varier (dé) et sa cible (Tout = grande variation ; Rythme, Hauteurs, Timbre, Vie = petite dose, Maj + clic
  grande ; Nouvelle idée = Régénérer), Muter, Garder, Freeze, la quantification, puis « Avant » : les 8 dernières idées
  en vignettes, la plus récente à droite ; un clic y revient (les plus récentes partent). Revenir (note 50) marche
  toujours.
- En bas, la page et ses onglets en colonne à droite : Jeu, Courbes, Mémoires, Interactions. Page Jeu = « 2 · Quel
  caractère » : Énergie (`energie_fixe`), Vie, Registre (`octave`), Clave (`clave`), bouton Avancé : un tiroir sur la
  grille avec moteur, style, source de l'énergie, les réglages du rôle et « Vie en détail ».
- Outils de la grille : Sélection (V) choisit des notes (Ctrl + clic en ajoute), les déplace ensemble, Suppr les efface,
  Ctrl+A choisit tout ; Crayon (B) pose une note et la tire en longueur ; Gomme (E) efface au clic ou en glissant.
  Alt + glisser haut/bas sur une note : sa force (toutes les notes choisies si elle en fait partie). Les notes sont
  dessinées plus ou moins opaques selon leur force. Ctrl+C / Ctrl+V : copier / coller la mesure sous la souris par le
  presse-papiers (texte « DROZ-ORBITER-MESURE 1 »), donc aussi d'un Orbiter à un autre ; la mesure collée remplace
  celle d'arrivée.
- Correction : la grille montre la table qui JOUE (avant, elle montrait parfois déjà le tour suivant, d'où un décalage
  entre ce qu'on voyait et ce qu'on entendait au changement d'idée).

0.11 (Zomban, 22/12) :
- Outils de la grille aussi sur les touches 1, 2, 3 (comme Bitwig), V, B, E restent ; les boutons portent leur numéro.
- La force (vélocité) de chaque note est écrite dans la note, comme l'ancien DS (au-dessus quand la note est trop basse).
- Page Jeu : deux pads XY à la place des quatre potards : Énergie (gauche-droite) / Vie (bas-haut), Registre / Clave.
  Double-clic : valeurs d'usine. Les valeurs sont écrites dans le pad.
- La Vie s'affiche en entier dans la page Jeu, en trois groupes (les notes, le toucher, dans le temps), plus de tiroir.
  Avancé garde moteur, style, source de l'énergie et réglages du rôle.
- Interactions sans dose : Ignore / Suit / Évite suffit (les paramètres `*_dose` restent pour les projets, sans effet,
  sauf `kick_dose` à 100 % qui garde l'écriture d'avant pour sub, basse et percs).

0.12 (Zomban, 22/12 : « les courbes peuvent aussi être pensées et intégrées aux générateurs ») : courbe de phrase.
- Une courbe CC écrite avec les notes (brique commune `droz/courbe_phrase.h`, la même que le DS). Sa forme dépend du
  rôle : basse et acid s'ouvrent sur les attaques (forces ramenées à l'étendue de la partie) ; lead, contrechant et
  arpège suivent la hauteur ; pad, drone, accords et sub s'ouvrent lentement sur la grille ; percs = la longueur des
  coups ; ear candy sur ses attaques ; transitions sans forme (énergie et drop seulement).
- Elle se répète avec la phrase, s'écarte sur le tour B du groupe (Vie évolution), suit l'énergie, se ferme pendant la
  respiration d'un drop et s'ouvre en grand à l'impact. Kick en « Évite » (Interactions) : elle se creuse sur ses coups.
- Réglages en tête de l'onglet Courbes : `phrase_cc` (0-127, 74 ; 0 = éteinte), `phrase_dose` (0-100 %, 60),
  `phrase_base` (0-127, 64). Une courbe libre réglée sur le même CC s'ajoute à la phrase au lieu de l'envoyer en double.
- Elle joue aussi quand Biocycles est lié (les deux ensemble).
- Affichée sous les notes ; le crayon la redessine (64 points par tour, gardés dans le projet, clé `phrase_main`) ;
  la gomme ou un double-clic revient à la courbe de la phrase.

0.14 (Zomban, 24/12 : « sélecteur de patterns comme dans DS », « changer la vélocité de toutes les notes facilement ») :
- Sélecteur d'idées : « Plus d'idées ▸ » au bout de la ligne des jeux, ou un clic sur le jeu déjà choisi, ouvre une
  fenêtre de 12 aperçus pour le rôle. Idées Droz : un jeu (menu) ou tous les jeux ; la première carte est l'idée du
  jeu telle quelle, les autres sont des graines et des mutations (comme Muter, sauf en polyphonie) ; « Autres idées ↻ »
  en donne 12 de plus. Mes phrases : les phrases de la bibliothèque commune (Motifs › Phrase, « À trier » compris).
  Clic = poser la carte (jeu, graine, mutation ; l'idée d'avant part dans « Avant »), double-clic = poser et fermer,
  clic en dehors ou Échap = fermer. Garder range la phrase qui joue dans la bibliothèque (étiquette « gardé »).
  Changer de rôle ferme la fenêtre (0.20 : la fenêtre suit le rôle, voir plus bas).
- `force_globale` (25-200 %, 100) : bouton VÉLOCITÉ de la barre d'édition de la grille (nommé « Vélocité » depuis 0.16). Glisser à droite ou en haut = plus fort
  (Maj = fin), molette = 5 %, double-clic = 100 %. Toutes les notes sortent à force × réglage (1 à 127), la grille
  affiche la force qui sort.

0.15 (Zomban, 24/12 : les grands paramètres lus et changés dans les deux sens avec Cosmogony) : Orbiter publie
`style`, `role`, `jeu`, `vie` et `clave` dans la zone Facade (`droz/facade.h`), sous le nom de sa piste. Le menu
Générateurs de Cosmogony les montre et les change comme une automation ; un changement fait dans Orbiter s'y voit.
Sur « Suit Cosmogony », le style n'est pas touché.

0.16 (Zomban, 24/12 : « panneau à droite comme dans le nouveau DS, on choisit l'onglet, tout repliable », même règle
que le DS et Cosmogony, pièce commune `droz/panneaux.h`) :
- Deux fenêtres : en bas (toute la largeur) et à droite (le long de la grille et de Décider, 8 px au-dessus du bas).
  Chacune choisit sa page dans son en-tête : Jeu, Courbes, Mémoires, Interactions. Une page n'est jamais dans les deux :
  la choisir d'un côté l'échange. Le chevron replie : le bas devient une bande de 24 px, la droite de 28 px, et la
  grille prend la place. Par défaut : Jeu en bas, Mémoires à droite. Gardé dans le projet (`disposition`).
- À droite (étroit), chaque page se range sur une colonne ; ce qui ne tient pas se cache et un mot le dit (replier le
  bas, ou ouvrir la page en bas). Sortie (engrenage) s'ouvre toujours en bas.
- (Zomban 24/12, après la première capture) Ligne du haut : Bibliothèque, puis Varier et sa cible, Muter, les gestes
  de Cosmogony (Développer, Contraster, Dépouiller), Garder, Freeze (le flocon seul), la quantification ; à droite
  `?` et l'engrenage. Il n'y a plus de ligne Décider sous la grille.
  - Développer : `energie_decalage` +15, Vie +10, ornements +10, et Muter.
  - Contraster : un autre jeu du rôle, l'autre registre (0 ↔ ±1 octave), l'énergie décalée de l'autre côté (±20 si nulle).
  - Dépouiller : `energie_decalage` −25, Vie −15, silences de la Vie +25, et Muter. Ctrl+Z annule chacun.
- Barre d'édition dans le cadre de la grille (dessins communs `droz/icones.h`, comme Biocycles et le DS) : Sélection,
  Crayon, Gomme, Vélocité (touches 1 2 3 4 ; V B E), Annuler, Rétablir, Copier, Coller (la mesure survolée en dernier),
  le voyant VÉL (vélocité des notes posées, reprend la note touchée, double-clic 100), et à droite la source de la
  grille, son tiroir Grille et Gamme / Chromatique.
- Comme le DS : la vélocité se voit en hauteur de barre dans chaque note (la case en fond). Mode Vélocité : glisser
  haut/bas sur une note (sur une note choisie, toutes les choisies ; Ctrl+A puis glisser = toutes).
- Les onglets ont un dessin animé par page (`droz::ui::dessinerPage`), comme les tiroirs de Biocycles.
- `energie_decalage` (−50 à +50, 0) : ajoutée à l'énergie suivie ; dans le tiroir Avancé avec `force_globale`
  (Vélocité générale).
- « Avant » (les 8 dernières idées) passe dans la page Mémoires, comme le DS.
- Le bouton Bibliothèque porte le logo commun (dé, bibliothèque, flocon partout).

Onglet Interactions (0.10, Zomban 22/12) : pour tous les rôles, une ligne par source, Ignore / Suit / Évite (la dose
de 0.10 est retirée en 0.11).

- `kick` (Ignore, Suit, Évite ; Ignore) et `kick_dose` (100 %) : les frappes de kick du DS (35-36)
- `snare` (Ignore) et `snare_dose` (60 %) : les frappes de snare du DS (37-40)
- `hats` (Ignore) et `hats_dose` (60 %) : les hats du DS (42, 44, 46 ; DS à partir de sa version qui les publie)
- `clave_rel` (Suit) et `clave` (50 %, aussi le potard Clave de la page Jeu) : la clave du morceau (Cosmogony ou DS)
- `orb1` / `orb2` (Ignore) et `orb1_dose` / `orb2_dose` (60 %) : les notes d'un autre Orbiter, choisi par son nom de
  piste (gardé dans le projet)

Suit : une note sur un coup de la source joue plus fort (jusqu'à +24), une note hors de ses coups plus doux (jusqu'à
-12) et se tait parfois (dose fixe 60 % depuis 0.11). Évite : une note qui tombe sur un coup se tait toujours (0.11) ; une note longue (plus d'une croche) se décale d'une double croche à la place. Tirages
déterministes. On lit la dernière mesure de la source ; une source muette depuis plus d'une mesure ne compte plus. Sub,
basse et percs avec le kick à 100 % gardent l'écriture d'avant (le kick posé dans l'idée). Clave : Suit = la clave
d'avant (0.9), Évite = les notes sur les accents se taisent. « Valeurs d'usine » remet les relations et les doses.

Page Jeu :

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `role` | Rôle | Sub, Basse, Drone, Pad, Accords, Arpège, Lead, Contrechant, Acid, Percs synthé, Ear candy FX, Transitions | Basse | toute la partie change de fonction et de registre |
| `jeu` | Jeu | selon le rôle : jeux de basse, motifs d'accords, ouvertures de nappe, 10 ordres d'arpège... | 4 | le dessin principal de la partie |
| `moteur` | Moteur | Compost, Markov (Markov : rôles à une voix) | Compost | une autre façon d'écrire l'idée |
| `style` | Style | Suit Cosmogony, Ambient, Dub techno, Tech, Dubstep, IDM, Folktronica, puis (0.19) Trip-hop, Deep dubstep, Électro, Downtempo, Organic house, Psytrance, Drum & bass / halftime, Acid house, Lo-fi hip-hop, Afro house, UK bass, Riddim, Glitch hop, Future garage | Suit Cosmogony | la couleur : harmonie, densité, vélocité, Vie et swing (carte de chaque style dans `src/moteur/Styles.h`) ; Suit Cosmogony prend le style du live |
| `vie` | Vie | 0 à 100 % | 40 | 0 : l'idée seule à chaque tour ; haut : elle varie (voisines, silences, octaves, fantômes) |
| `octave` | Registre | -3 à +3 | 0 | la partie monte ou descend d'une octave par cran |
| `energie_source` | Énergie | Bus, Générale, Fixe | Bus | d'où vient l'énergie (5 paliers : densité, vélocité, octave de l'arpège) |
| `quantif` | Quantif | Suit Cosmogony, Immédiat, Temps, Mesure, Fin de grille, Cycle (liste commune `droz::gestes::Quand`) | Suit Cosmogony (Mesure sans lui) | quand tombent les changements, gestes et mémoires |

Réglages propres au rôle (0.4), montrés selon le rôle (0.10 : dans le tiroir Avancé ; `kick` et `clave` passent dans
l'onglet Interactions) (« Selon le jeu » garde ce que le jeu pose) :

- Sub : `subdivision` (Selon le jeu, Noires, Croches, Doubles croches, Triolets), `glide`, `kick`
- Basse : `subdivision`, `approche` (Selon le jeu, Aucune, Diatonique, Chromatique), `glide`, `kick`
- Drone : `nappe_voix` (Selon le jeu, 3 à 6), `nappe_ouverture` (Serrée, Ouverte, Large), `nappe_place` (Autour, Dessus)
- Pad : `nappe_voix`, `nappe_ouverture`, `nappe_rejeu` (Tenue, Par accord, Par mesure), `nappe_place`, `nappe_evite` (0.13, « Évite le lead », allumé ; éteint dans un projet d'avant : une note tenue à un demi-ton d'une note d'un autre Orbiter lead, contrechant, arpège ou acid change d'octave au tour suivant)
- Accords : `acc_sons` (3 sons, 4 sons), `acc_basse` (garder la voix grave)
- Arpège : `arp_vitesse` (1/4 à 1/32, triolets ; 1/16), `arp_octaves` (1-4, 2), `arp_gate` (10-150 %, 80), `arp_redemarrage` (Accord, Mesure, Continu, Proche)
- Lead : `mel_forme` (Selon le jeu, Égale, AB, AABA, ABAC, Période, Sentence, Mélangée), `mel_phrase` (La grille, 1, 2, 4, 8 mesures), `mel_ambitus` (11-24, 12), `mel_ornements` (20 %), `mel_passage` (30 %), `mel_liees`, `glide`
- Contrechant : `contre_place` (Dessous, Dessus), `contre_contraire` (60 %), `mel_forme`, `mel_phrase` (0.13 ; « La grille » = 4 mesures au plus pour le jeu Réponse, 8 dans un projet d'avant), `mel_ambitus`, `mel_ornements`, `glide`
- Acid (0.5, corpus agrandi en 0.6.1) : jeux = familles du corpus de 188 motifs (Tout le corpus, Classique, Roulant,
  Minimal, Squelch, Mélodique, Hypnotique, Acid techno, Acid trance, Dub acid, Psy, Electro), avec les règles d'une bonne
  ligne (cellule qui revient, 3-4 accents en contretemps hors des temps du kick, slides audibles, une octave environ) ;
  `acid_silences` (50 % = comme le corpus, 0 roule, 100 % plein de trous), `acid_slides` (50 %), `acid_accents` (50 %),
  `acid_longueur` (1 ou 2 mesures), `cc_a` (CC de l'accent, 70)
- Percs synthé (0.5) : jeux Euclide 3/8, 5/16, 7/16, Tresillo, Contretemps, Cellules, Polymétrie 3, Polymétrie 5 ;
  `perc_couleur` (Pluck : les notes de l'accord en haut ; Bois et peau : deux percussions accordées ; Noise : touches
  fixes 60, 62, 64), `perc_evite` (oui), `kick`, `cc_a` (bruit, 70), `cc_b` (longueur, haut = court, 72)
- Ear candy FX (0.5) : jeux Mélange, Gouttes, Bulles, Grain, Cloches, Glitch ; `rarete` (60 % ; 0 environ un objet par
  mesure, 100 % un toutes les 16 mesures), `cc_a` (rafale, 70)
- Transitions (0.5) : jeux Discret, Transitions, Plein (ceux de Compost) ; `trans_fins` (passage en fin de grille, oui),
  `cc_a` (courbe de montée, 70). Hauteurs fixes : la note d'octave ne les déplace pas.

Jeux de basse en doubles croches écrits par Orbiter (au bout de la liste) : Roulante 16e, Galop 16e, Off-beat 16e.

Clave (0.9, Zomban 21/12) : `clave` (50 %), dans les réglages du rôle pour le sub, la basse, l'arpège, l'acid et les percs
synthé. Orbiter lit la clave du morceau publiée par Boson (zone DrozBosonClave1 : celle qu'impose Cosmogony, sinon
celle du Drum Sequencer). Jusqu'à 50 % : les notes posées sur un accent de la clave jouent plus fort (jusqu'à +28 de
vélocité), les autres un peu plus doux (jusqu'à -14). Au-delà de 50 % : les notes de sub, de basse et d'acid à un pas
d'un accent libre viennent s'y poser, note par note, de façon déterministe (100 % : toutes). 0 : la clave est ignorée.

Tiroir Vie (bouton Détail) : `vie_silences` (50 %), `vie_ornements` (30 %), `vie_tonales` (50 %), `vie_rythme` (20 %),
`vie_velocite` (30 %), `vie_humain` (0), `vie_longueur` (0), `vie_evolution` (Aucune, 2, 4, 8 cycles ; 4), `vie_memoire`
(0 : variations neuves ; haut : elles reviennent). Chaque dose est multipliée par le potard Vie.

Tiroir Grille (en-tête, à côté de Grille : Suit Cosmogony / Autonome) : `grille_style` (12 styles de Compost, Electro),
Générer, `grille_mesures` (1-16, 4), `grille_7e`, `grille_surprise` (50 %), `grille_tonique` (La), `grille_gamme` (25 modes,
mineur), `grille_macros` (oui). Bouton Gamme / Chromatique : le rouleau montre les notes de la gamme ou les 12.
21/12 (Zomban) : en mode Gamme, Orbiter ne JOUE aussi que les notes de la gamme (locale ou de Cosmogony) : une note
hors gamme (passage chromatique, emprunt, ornement) glisse vers la note de gamme la plus proche (celle du dessous à
égalité). Chromatique : tout passe. Cases au-dessus du rouleau : clic = menu de la case (les 7 degrés, Emprunts bIII
bVI bVII bII #IV, Couleur, Septième, Couper en deux en demi-mesures, Joindre à la suivante, Revenir à la grille
générée). Une case changée à la main fait de la grille celle d'Orbiter (Autonome, dans la tonalité qui jouait) ; elle
est gardée dans le projet (`grille_main` dans l'état).

Aussi sur la page Jeu : `energie_fixe` (énergie quand la source est Fixe ou sans Cosmogony, 60 %), `kick` (Ignore,
Suit, Évite : sub et basse face au kick du Drum Sequencer, montré seulement pour eux), `freeze`. Boutons : Régénérer, Muter, Revenir (10
niveaux), Garder, Freeze ; dés Rythme, Hauteurs, Timbre, Vie, Tout (clic = petite dose, Maj + clic = toute la plage).

Page Courbes : 4 courbes CC en façade (la dose de chacune est sa macro), bouton + jusqu'à 8. Par courbe n (1 à 8) :
`cn_famille` (21 familles de Biocycles), `cn_forme` (1 à 8), `cn_mesures` (1 à 16 mesures), `cn_cc` (défauts 74, 71,
1, 76, 77, 78, 79, 80), `cn_base` (0-127, 64), `cn_dose` (0 à 100 %, 0 = éteinte).

Page Mémoires : Galaxy (1 à 16) et ses 16 cases ; Garder ici, Effacer. Preset du synthé, gardé dans chaque case :
`pc` (Program Change oui/non), `pc_msb` (Playlist d'Analog Lab V), `pc_lsb` (Song), `pc_prog` (Preset, 1-128),
`sel` (CC de sélecteur oui/non), `sel_cc` (20), `sel_val` (0).
Patterns (0.4.1, demande de Zomban) : 16 cases sous le Preset du synthé. Case vide : clic = ranger la phrase qui joue
(aussi dans la bibliothèque, Motifs › Phrase) ; case pleine : clic = la rejouer, Maj + clic = ranger à la place,
Alt + clic = vider. Gardées dans l'état du plugin (et donc dans le projet du DAW).

Bibliothèque de presets commune (0.4.1, docs/BIBLIOTHEQUE.md), boutons Bibliothèque et Capturer à côté des onglets.
Orbiter écrit et lit : Motifs › Phrase (l'idée en fonctions, qui se rejoue juste sur n'importe quelle grille, avec son
rôle, les réglages du rôle et la graine ; plus les notes réalisées sur la grille du moment, lisibles par les autres
plugins), Réglages › Rôle (les réglages propres au rôle), Réglages › Jeu (jeu, moteur, style, Vie et son détail,
octave, énergie, quantification, freeze), Sons › Fiche son (Program Change et CC de sélecteur), Kits (les quatre).
Capturer : la phrase part dans « À trier » (étiquette jam). Une phrase chargée reste jouée tant que le rôle, la
graine et les réglages du rôle ne changent pas : Régénérer, Muter ou un autre rôle reviennent au moteur. Cadenas
R M S : au rappel d'une mémoire, M garde l'idée (rôle, moteur, graine), R garde le jeu (jeu, style, octave, Vie),
S garde le Preset du synthé.
0.4.2 : une mémoire rangée pendant qu'une phrase de la bibliothèque joue la garde, et la rejoue telle quelle au rappel
(sauf cadenas M). Motifs › Harmonie : la grille qui joue se range ; une grille chargée devient la grille d'Orbiter
(`grille_source` passe en Autonome), en degrés, avec la tonique et la gamme du tiroir Grille ; Générer revient au
générateur. Pré-écouter dans le navigateur : le preset joue, Échap rend l'état d'avant. Glisser une phrase du
navigateur vers le DAW : un .mid ; déposer un .droz sur le navigateur ouvert le range et le charge.
0.5.1 : une phrase garde l'harmonie où elle a été jouée (en degrés). Une phrase venue d'ailleurs (un .mid déposé sur
le navigateur, un autre plugin) ou lue « Suit la gamme » / « Fixe » (menu Lecture du navigateur) est rendue dans
l'harmonie qui joue, puis remise en fonctions : elle suit ensuite la grille comme une idée d'Orbiter. Glisser une phrase
vers le DAW la rend dans la tonalité et sur la grille du moment. Étiquettes automatiques à l'enregistrement : rôle,
style, énergie (si Fixe), longueur, ton.
Grille des scènes : les mémoires (16 Galaxies × 16 cases) sont publiées chaque seconde pour la grille des scènes de
Cosmogony (le nom du rôle, « * » si la mémoire garde une phrase de la bibliothèque).

Page Sortie : `canal` (1), `canal_cmd` (16), `bus` (0 = celui du rôle), `ecoute` (non). `freeze_longueur` (liste
commune : ½ temps, 1 temps, 2 temps, ½ mesure, 1 mesure, 2 mesures, 4 mesures ; 1 mesure) est à côté du flocon depuis 0.16 ; `freeze_mesures` (1 à 4) n'est
plus montré, il sert seulement à convertir les projets d'avant (version_etat 1).

Notes de commande (canal des commandes), carte commune `droz::gestes::lireNote` depuis 0.16 (comme le DS et
Cosmogony) : 36 à 51 mémoires 1 à 16 de la Galaxy, 52 Varier, 54 Freeze, 55 / 56 / 57 dés Rythme, Hauteurs, Timbre
(petite dose), 58 Garder, 59 Développer, 60 Contraster, 61 Dépouiller, 62 Avant, 64/65 octave -/+, 66 Muter. Pas de
drop local : 53 et 63 sont ignorées. Gestes propres : 67 dé Vie, 68 dé Tout. (Avant 0.16 : 48 à 60, voir NOTES.)

Contrôles communs (`droz/controles.h`) : curseurs au point lumineux (couleur par sens : Vie en ambre, hauteurs en vert
d'eau, ornements en cyan), pads XY Énergie / Vie et Registre / Clave, grille des 16 mémoires, un « i » par fenêtre,
`?` en haut à droite (touches et notes), raccourcis par `lireTouche`.

Mémoires (règle commune, `GrilleMemoires`) : case vide, clic = ranger ; case pleine, clic = rappeler à la quantif (elle
clignote en attendant) ; Maj + clic = écraser ; Alt + clic = vider ; clic droit = menu.

Telecommande : tous les reglages se pilotent aussi depuis TouchOSC, par Cosmogony (`plugins/cosmogony/touchosc/`). Depuis la 0.23, elle passe aussi d'une idée à l'autre du jeu choisi.

0.18 (retours de Zomban, 25/12) :
- Courbes : bouton « Muter les courbes » (`courbes_muettes`, défaut non) : coupe d'un coup toutes les courbes CC, la courbe
  de phrase comprise ; un second clic les rend.
- Piano roll : boutons « Oct - » / « Oct + » : les notes choisies (toutes si aucune) d'une octave ; flèche haut / bas :
  les notes choisies d'un pas (de la gamme en mode Gamme, d'un demi-ton en chromatique) ; Maj + flèche : d'une octave.
  Une seule annulation (Ctrl+Z) par geste.
- La source de la grille d'accords (`grille_source` : Suit Cosmogony / Autonome) quitte la barre de la grille, et la
  quantification (`quantif`, « Quand ça change ») la ligne du haut : les deux vont dans les réglages généraux (engrenage).

0.19 (Zomban, 25/12 : « plus de styles, aux générateurs et aux presets ») : 14 styles de plus, 20 en tout.
- Chaque style a sa carte (`src/moteur/Styles.h`) : profil harmonique de Compost, densité au plus (tous rôles, et
  mélodie : lead, arpège, accords), densité au moins du pouls (basse, arpège), vélocité, Vie, swing (doubles-croches de
  contretemps en retard, jusqu'au triolet) et sous-division de la basse quand son réglage est « selon le jeu »
  (psytrance : doubles croches qui roulent).
- Trip-hop et lo-fi hip-hop : lents, jazz, beaucoup de swing, peu de notes au lead. Deep dubstep : couleur reggae, peu
  dense, swing léger. Électro, acid house, afro house : le pouls tient. Downtempo, organic house, future garage :
  chauds, swing moyen. Drum & bass / halftime, UK bass, glitch hop : vivants. Riddim : lead très sobre, peu de Vie.
- Les 6 styles d'avant gardent exactement leur comportement. Les styles du live (DS, publiés par Cosmogony) se
  traduisent vers les nouveaux : Lo-fi, Boom bap, Hip-hop → Lo-fi hip-hop ; Downtempo ; Organic → Organic house ;
  UK garage → Future garage ; UK bass et Mid-tempo → UK bass ; Psytrance ; Riddim ; Halftime, Drum & bass, Liquid,
  Jungle → Drum & bass / halftime ; Afro house et Amapiano → Afro house.

0.20 (Zomban, 25/12 : « bibliothèque de presets comme dans DS », réponses au doc de proposition ; « muter chaque courbe facilement ») :
- La fenêtre « Choisir une idée » devient la **Bibliothèque** (même bouton, même place). Filtres : Rôle (s'ouvre sur
  celui de la piste), Style (tous ou un des 20), Intensité (toutes ou 1 à 5), Jeu (Idées Droz) ou Chercher (Mes phrases).
- Idées Droz = les presets d'usine : chaque carte porte un rôle, un jeu, un style et une intensité (tirés de son numéro
  quand le filtre est « tous » : toujours les mêmes cartes). L'aperçu montre l'idée jouée à son intensité et dans son
  style. Cinq points sous la carte = l'intensité. Rien n'est stocké : les cartes sont recalculées (rôle × 20 styles × 5
  intensités × jeux × pages).
- Poser une carte : son jeu, sa graine, son style, l'énergie fixe de son intensité (10, 30, 50, 70, 90 %) et, si c'est
  la carte d'un autre rôle, ce rôle. `energie_source` ne change pas : en Bus ou Générale, l'intensité ne joue qu'en Fixe.
- Pré-écoute (case gardée dans le projet, décochée par défaut) : cochée, un clic pose la carte et la fait jouer ;
  décochée, un clic choisit seulement la carte, double-clic, Entrée ou « Poser » la pose. Jamais au survol.
- Mes phrases : les filtres lisent les étiquettes communes (role:, style:, energie:). Garder ajoute rôle, style,
  intensité (si l'énergie est fixe) et jeu.
- Le rôle de la piste change ailleurs (tuiles, Cosmogony) : la fenêtre suit au lieu de se fermer.
- Courbes : bouton M en tête de chaque ligne (`c1_muette` … `c8_muette`) et à côté de la courbe de phrase
  (`phrase_muette`) : coupe cette courbe seule. « Muter les courbes » coupe toujours tout.
- Courbes : champ « vers… » sur chaque ligne : le nom du paramètre que ce CC pilote, tapé à la main (le plugin ne voit
  pas le mapping de l'hôte), gardé dans le projet (propriété `cN_nom`). Même champ dans le DS.
- Bibliothèque : « Tous les rôles » en tête du menu Rôle (Mes phrases sans étiquette de rôle redeviennent visibles).
- Styles du DS 0.34 traduits : Deep dubstep, Trip-hop, Électro, IDM / Glitch (→ IDM).

0.21 (Zomban, 25/12 23h : « des motifs pensés sur plusieurs mesures, variation en 4 et 8 selon l'accord, notes tenues
qui passent la barre ; le jeu d'accords de Compost qui frappe une fois sans tenir ; ajouter / supprimer des mesures ») :
- `phrase_plan` (Phrase : Aucune, AAAB, AAAB AAAC, ABAC ; défaut AAAB) pour sub, basse, pad, accords, arpège : la
  mesure 1 est la cellule, les mesures A la reprennent sur leur accord, B et C la varient (relance vers l'accord suivant,
  dépouillée, contour, élan ; pour pad et accords : renversement, une frappe, poussée, respiration). La variation
  dépend de l'accord de la mesure ; C ne reprend jamais la façon de B. La phrase tient dans la grille (cycle).
- `liaisons` (Liaisons, 0-100 %, défaut 30 %) pour sub, basse, arpège : une note tenue jusqu'à la barre et qui appartient
  à l'accord suivant passe la barre (la note du premier temps disparaît).
- Accords : jeu « Frappé » (une frappe de l'accord en début de mesure, courte, pas tenue), rangé après Plaqué.
- Octave par accord (Cosmogony 0.12, `Accord::octave` -2..+2) : la partie sous cet accord monte ou descend d'autant
  d'octaves, par rapport à sa place habituelle.
- Barre d'édition : Mes− / Mes+ ajoutent ou retirent une mesure à la grille autonome (`grille_mesures`, 1 à 16) ;
  en « Suit Cosmogony », voir 0.22 (la longueur de la phrase).

0.22 (Zomban 25/12 : « les courbes d'Orbiter se sync avec celles de Biocycles si Biocycles est présent, le second
ouvert ouvre les courbes déjà chargées dans le précédent » ; « ajouter et supprimer des mesures directement ») :
- Courbes partagées avec le Biocycles de la piste (`droz/courbes_partagees.h`) : mêmes courbes des deux côtés (nombre,
  CC, famille et forme, points dessinés ou évolués, longueur, plage base/dose ↔ minimum/maximum, M, nom « vers… »). Le
  second ouvert reprend celles du premier, puis un changement d'un côté passe de l'autre. Lié, l'onglet Courbes reste
  visible ; c'est Biocycles qui envoie les CC (« Garder les courbes d'Orbiter » les rallume aussi dans Orbiter).
  Une courbe reprise qui n'est pas la forme de sa famille est jouée et dessinée telle quelle (pas gardée dans le projet :
  au rechargement, Biocycles la redonne : ouverts à moins de 5 s d'écart, c'est Biocycles qui publie le premier).
  Biocycles retiré : la publication est effacée, le prochain lien repart de « le premier ouvert gagne ».
- Mes− / Mes+ en « Suit Cosmogony » : `phrase_mesures` (0 = la longueur de la grille, 1 à 16) donne à la phrase sa propre
  longueur sans toucher la grille de Cosmogony. La phrase est écrite sur sa longueur et jouée sur le plus petit commun
  multiple des deux (une phrase de 5 sur une grille de 4 revient sur d'autres accords, tout retombe ensemble après 20
  mesures). Au-delà de 32 mesures (ou 32 cases), elle suit la grille et le pied de la fenêtre le dit. En grille
  autonome, Mes− / Mes+ changent la grille (0.21).
- `courbes_visibles` peut descendre à 1 (Biocycles peut n'avoir qu'une ou deux courbes).

## Cas limites

- Pas de clave (aucun Drum Sequencer ni Cosmogony qui la publie, ou DS arrêté depuis plus de 2 s) : la partie
  joue comme sans le réglage Clave.
- Pas de Cosmogony : grille locale (I-VI-III-VII en la mineur, une mesure par accord), voyant éteint, tout joue.
- Cosmogony change de grille ou de tonalité : l'idée est ré-réalisée, bascule à la quantification, notes off
  propres. Grille vide (0 pas) : le rôle tient l'accord de la tonique.
- Transport arrêté, boucle, saut, changement de tempo : note off de tout, reprise calée sur la position de l'hôte
  (la lecture depuis la mesure k donne ce que donne la lecture depuis zéro à la mesure k).
- Snapshot armé puis tombé : la mémoire de la même case (Galaxy annoncée) bascule à la date dite, avec son Program
  Change. Case vide : la partie en cours continue. « Garder partout » range le jeu actuel dans la case.
- Automation rapide de Vie ou d'Octave : appliquée au pas suivant, jamais au milieu d'une note.
- 44,1 à 192 kHz, blocs de 16 à 2048 : mêmes notes aux mêmes dates.
- Plusieurs générateurs sur le même rôle : chacun sa graine (identifiant d'instance), pas de doublon forcé.
- Lien Biocycles : deux pistes au même nom se lient par erreur (renommer une piste suffit) ; hôte qui ne donne pas le
  nom de piste (updateTrackProperties) : pas de lien, les courbes d'Orbiter jouent comme avant.

## Qualite attendue

- Aucune allocation, verrou ni accès fichier dans `processBlock` ; la composition se fait hors temps réel.
- Déterministe : même graine, même grille, même énergie = même partie (tests d'empreintes).
- Charge : moins de 1 % d'un cœur par instance en lecture ; une recomposition sous 50 ms.
- Aucune note pendue (test arrêt, saut, bascule de grille, changement de rôle).

## Comment on verifie

- Tests : empreintes de partie par rôle et par style, ré-réalisation d'une idée sur une autre grille (mêmes
  rythmes), notes off, transport, état sauvegardé et rechargé, pluginval 5.
- Rendus WAV de 32 mesures par rôle et par style de départ, sur une grille de Cosmogony, avec et sans Vie.
- Projet d'essai Bitwig : Cosmogony + Drum Sequencer + un générateur par rôle + sons Bitwig de secours, liste
  d'essai cochée par Zomban.

## Hors perimetre

- Moteurs Drone et Capture ; écoute des musiciens par l'audio ; TouchOSC.
- Corpus acid tiré de bases de données publiques (Elektronauts, Matrixsynth...) : pas fait, le corpus est écrit pour
  Droz ; on pourra l'enrichir de motifs que Zomban fournit.
- Zone pistes de Boson (annuaire, tableau des parties, commandes par piste) : PR commun à part.
- Hébergement d'un synthé dans le plugin (façon Biocycles) : plus tard si besoin.

## Questions ouvertes

- SUPPOSE (0.21, sans réponse au doc https://claude.ai/artifact/4jroCqDc1qqxiuWjZ2TBA1) : phrase de 4 mesures AAAB par défaut ;
  courbes partagées avec Biocycles : le premier ouvert gagne (fait en 0.22).

- DÉCIDÉ (Zomban 20/12, carte) : les 4 nouveaux rôles livrés ensemble (acid, percs synthé, ear candy FX, transitions).
- SUPPOSE : les CC par attaque sont 70 (timbre) et 72 (longueur, release time GM) par défaut ; 0 les coupe.
- SUPPOSE : les transitions lisent la longueur de montée et l'intensité du drop de Cosmogony ; sans Cosmogony, seulement
  les fins de grille.
- SUPPOSE : l'ear candy se tait pendant le drop sauf pendant la respiration, où il peut jouer (un son dans le vide).

- DÉCIDÉ (Zomban 18/12, « ok » sur la fiche de propositions 0.4) : grille autonome, piano roll, réglages par rôle,
  basse en doubles croches, Vie détaillée, Kick seulement pour sub/basse. Lien Biocycles en 0.5. Les 16 patterns sont
  faits par la bibliothèque de presets commune.
- SUPPOSE : la grille autonome reste dans Orbiter (moteur/Grille.cpp, appelle compost::progression) ; la sortir dans
  libs/ avec celle de Cosmogony plus tard.
- DÉCIDÉ (Zomban 12/12) : un seul plugin à rôles.
- DÉCIDÉ (Zomban 12/12) : nom « Droz Orbiter » ; les rôles gardent leurs noms classiques, un petit dessin reliera plus tard les noms stylés.
- DÉCIDÉ (Zomban 12/12) : nouveaux moteurs dans libs/ ; le moteur de Compost est utilisé tel quel, toute modification est annoncée à Zomban avant.
- DÉCIDÉ (Zomban 12/12) : Program Change dès la 0.3. Analog Lab V les suit (Bank MSB = playlist, Bank LSB = song, Program = preset) ; Vital les ignore → un CC du générateur pilote un Instrument Selector de Bitwig.
- DÉCIDÉ (Zomban 12/12) : première sortie publiée en 0.3 avec sub, basse, drone, pad, accords, arpège, lead, contrechant.
- Anciens générateurs Max for Live (Markov) introuvables : le moteur Markov part de zéro.
- Interface en onglets autorisée (Zomban 12/12).
