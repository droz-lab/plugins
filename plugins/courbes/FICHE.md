# Fiche : Droz Biocycles (dossier courbes)

<!--
v0.5 ("V1" pour Zomban, 2026-12-07) : Courbes devient un hote, a la maniere de Stride.
Decisions de Zomban notees dans NOTES.md. Ce qui a ete suppose est note SUPPOSE dans "Questions ouvertes".
v0.6 (2026-12-07) : evolution par memoire et roles entre courbes (choix de Zomban : "Memoire et roles" d'abord,
les ecosystemes type Lotka-Volterra viendront plus tard).
v0.7 (2026-12-08) : demandes de Zomban : tilt, variations sur la fin seulement, parties A a D, la courbe reste
dans sa famille (bouton pour en changer), ALL MUTE / ALL SOLO / ALL EVOL, annuler partout, ensembles (presets complets).
v0.8 (2026-12-08) : choix de Zomban : 1A (modes d'evolution sur toutes les courbes), 2B (un seul type de preset + modes),
3A (apercu de la sortie en 2e trait), 4A (modes puis ecosystemes) ; premiers ecosystemes ; fenetre redimensionnable.
v1 (2026-12-08) : retours de Zomban apres la 0.8 + nouveau nom "Droz Biocycles" (code Dro1 et cible DrozCourbes inchanges,
projets compatibles). 8 ecosystemes, densite, export MIDI, sorties automatisables, tiroirs, cle a molette, tuto, specimens.
-->

## Intention

Faire bouger les réglages d'un synthé et de ses effets avec des courbes calées au tempo, sans passer par les CC : on charge le synthé (et ses effets) dans Courbes, on arme « Map », on touche un potard, et il devient une courbe. Une courbe au départ, un bouton + jusqu'à 8. Les courbes viennent de familles de formes (rampes, pompes, gates, organique, saccades, glissés acides...) et évoluent toutes seules d'une génération à l'autre en restant dans leur famille ; on change de famille seulement d'un clic. Chaque courbe se souvient de ses générations passées, même dessinées à la main : elle y revient comme à un refrain, et on peut épingler un motif qu'on aime. Les courbes s'écoutent entre elles : l'une suit l'autre, lui répond, va à l'opposé ou la rejoue en canon. On peut ne faire varier que la fin d'une courbe (le début reste fixe), la pencher vers le haut ou le bas (tilt), garder 16 mémoires par Galaxie (comme Cosmogony) et y revenir d'un clic, par automation ou au snapshot de Cosmogony, et partir d'ensembles tout prêts ou enregistrés. Des modes d'évolution (Dialogue, Miroir, Canon, Refrain...) règlent d'un coup toutes les courbes, et huit écosystèmes inspirés du vivant et de la physique (proie-prédateur, ronde, synchronisation, nuée, chaos doux, ressort, contagion, tension) font vivre ensemble les courbes dont l'évolution est allumée : chacune a sa fiche, qui dit d'où vient le modèle et ce qu'il fait au signal. Chaque courbe a son spécimen (mite, fourmi, gerris, luciole, scarabée, libellule, coccinelle, phasme) qui court sur sa tête de lecture. On peut ensuite exporter le résultat en clip MIDI (glisser dans le DAW) ou l'enregistrer en automation. Pour la compo et le live, dans Bitwig d'abord, Ableton aussi.

## References d'ecoute

- Stride (Stride Engine) : on prend l'idée d'hôte avec « Map » (toucher un potard crée sa courbe), une courbe par réglage visé, les générateurs de mouvement (ondes organiques superposées, rampes pointées et bégaiements, échantillonneur-bloqueur polyrythmique, glissés façon 303, glitch) et les outils qui relient les courbes (miroir, variantes, mélange). On ne prend ni son look, ni ses noms, ni sa version FX, ni le pont Max for Live.
- ShaperBox : familles de formes et édition à la souris (points, tensions, marches). Pas son look ni ses effets audio.
- Les modulateurs de Bitwig : une modulation calée au tempo qu'on branche où on veut. On y ajoute les familles et l'évolution.

## Signal

- Entrée : notes MIDI, transmises au plugin chargé dans Courbes (et utilisées par le départ « Note »). Pas d'entrée audio.
- Chaîne hébergée : jusqu'à 4 plugins VST3 en série (un instrument puis des effets), chargés dans Courbes. Sa sortie audio est la sortie de Courbes. Latence annoncée = somme des latences de la chaîne.
- Par courbe (1 à 8) : position dans le cycle (Longueur, Décalage, Swing) -> valeur de la courbe -> Tilt (plus de temps en haut ou en bas, 0 et 1 restent en place) -> écart autour du potard : potard + Amount x (Minimum à Maximum), borné à 0-100 % -> Lissage -> le réglage visé (cible Map) et, si « Sortie CC » est allumée, un CC MIDI.
- La valeur est réévaluée tous les 32 échantillons ; la chaîne hébergée est traitée par tranches de 32 échantillons au plus, pour qu'elle reçoive la modulation sans escalier.
- Évolution : toutes les N itérations (par défaut : à chaque itération) ou toutes les N mesures, une nouvelle génération est tirée dans la même famille (garder, revenir, varier). « Autre famille » (ou la liste des familles) est le seul moyen de changer de famille : la mémoire, les motifs épinglés, « Revenir » et les rôles restent dans la famille en cours.
- Varier (zone) : toute la courbe, ou seulement la dernière moitié, le dernier quart ou le dernier huitième. Le début reste celui de la courbe de départ, la fin change.
- Écosystème (global) : il n'agit que sur les courbes ouvertes dont l'évolution (E) est allumée. À chaque instant, une énergie par courbe (son ampleur : 1 = toute la courbe, vers 0 = elle se retire vers son potard) et un décalage de lecture. C'est une fonction de la position dans le morceau (Cycle = durée d'un tour, en générations de la courbe 1, de 1 à 64), donc la même à chaque lecture et à l'export. Vie = à quel point il agit. Densité = ce qu'il fait au détail : une courbe qui se retire tient aussi ses valeurs par paliers (plus elle se retire, plus les paliers sont longs) ; 0 % = seule l'amplitude bouge. Énergie appliquée à l'écart : une courbe qui se retire revient vers son potard (0.19).
- Écosystèmes : Proie-prédateur (Lotka, Volterra), Ronde (May, Leonard), Synchronisation (Kuramoto), Nuée (Reynolds, Vicsek : tout le monde dans le même sens, chacun un peu à côté), Chaos doux (Lorenz : jamais deux fois pareil, jamais n'importe quoi), Ressort (Hooke : la 1 tire, les autres suivent avec retard et rebond), Contagion (Kermack, McKendrick : une poussée passe d'une courbe à l'autre en s'affaiblissant), Tension (montée lente puis relâchement brusque).
- Export MIDI : une copie de Biocycles rejoue le morceau depuis le début, hors temps réel (évolution et écosystème compris), et range les CC dans un fichier `.mid` : un clip pour toutes les courbes ou un clip par courbe, sur N générations de la courbe 1. Glisser le bouton sur une piste le dépose ; un clic le range dans le dossier Exports.
- Sorties automatisables : allumées, chaque courbe pousse sa valeur sur les paramètres « Sortie 1 » à « Sortie 8 » (`sortie_1` à `sortie_8`), que le DAW peut enregistrer en automation.
- Modes d'évolution : un choix règle d'un coup, pour toutes les courbes ouvertes, les chances (garder, revenir, varier), l'évolution allumée, le rôle (la courbe 1 libre, les suivantes écoutent la précédente), le couplage, le grain et la zone.
- Program Change : 128 programmes. 1 à 40 = les ensembles Droz (kits d'usine de la bibliothèque), 41 à 128 = mes ensembles (kits Biocycles de la bibliothèque, par ordre alphabétique). Un Program Change MIDI, ou le programme choisi dans le DAW, charge l'ensemble au fil de l'interface (quelques dizaines de ms) ; il n'est pas transmis à la chaîne hébergée. Changer d'ensemble garde le nombre de courbes ouvertes.
- Mémoires (0.11, avant : parties A à D) : 16 mémoires par Galaxy, 16 Galaxys comme dans Cosmogony. Une mémoire garde les courbes jouées de toutes les courbes ouvertes. Le réglage « Mémoire » (`memoire`, automatisable) y ramène toutes les courbes d'un coup, au bloc suivant. Cosmogony (Boson) : snapshot armé = la Galaxy est préparée ; snapshot tombé = la mémoire de la même case revient à la position annoncée (en noires de l'hôte ; déjà passée : tout de suite ; case vide : rien ne change) ; « garder partout » = Biocycles range ses courbes dans cette case. Clic droit sur une mémoire : « Suivre les snapshots de Cosmogony » (allumé par défaut, gardé dans le projet). Anciens projets : parties A à D = mémoires 1 à 4 de la Galaxie 1, l'ancien réglage « Partie » marche encore.
- Notes MIDI de commande (0.15, carte commune `droz/gestes.h`) : sur le canal 16 (réglable, ou aucun, au clic droit sur une mémoire ; gardé dans le projet), 36 à 51 rappellent les mémoires, 52 = Varier sur la courbe affichée, 58 = Garder (dans la mémoire choisie, sinon la première case vide). Ces notes ne vont pas à la chaîne, mais ressortent du plugin. Un projet d'avant la 0.15 rouvre sur « Aucune ». Les autres notes du canal passent.
- Cosmogony (0.15) voit et change trois grands réglages : Écosystème, Vie, Densité.
- Interface (0.15, série du live, docs/HABILLAGE.md) : à droite de la première ligne Bibliothèque, annuler, rétablir, « ? », engrenage ; 16 cases de mémoire (vide = ranger, pleine = rappeler, Maj = écraser, Alt = vider, clic droit = menu) ; fenêtre du bas à onglets Forme, Évolution, Interactions (avant : tiroir Legacy), repliable ; curseurs à point lumineux, ambre pour ce qui change avec le temps, couleur de la courbe pour ses réglages. Clavier : 1 ou V sélection, 2 ou B crayon, Ctrl+Z / Ctrl+Maj+Z / Ctrl+Y, Ctrl+C / Ctrl+V, « ? ».
- Looper de Cosmogony (0.12, mode mapping) : Rec allumé dans Cosmogony, chaque réglage de Biocycles touché à la main (écosystème, tilt, Varier, Mémoire, réglages de courbe...) part en geste ; Cosmogony rejoue ensuite la prise en boucle et Biocycles la suit comme une automation, sauf sur le réglage que la main tient. L'automation de l'hôte n'est jamais envoyée. Biocycles se présente comme « Biocycles » (ou « Biocycles FX ») avec les noms de ses réglages ; son identifiant est gardé avec le projet, pour que les prises le retrouvent à la réouverture. Les réglages des plugins chargés dans la chaîne ne passent pas directement : on passe par le potard de la courbe qui les pilote.
- Courbes relatives au potard (0.19, demande Zomban : « comme dans Vital ») : chaque courbe bouge autour de la position de son potard (réglage `oN_potard`, le petit potard de sa carte). Valeur = potard + Amount x (Minimum + hauteur x (Maximum - Minimum)), bornée à 0-100 %. Même règle dans Droz Riff. Map prend la position du réglage touché comme potard et pose Amount à 50 % (de part et d'autre, ou d'un seul côté près d'un bord). Tourner le réglage dans la fenêtre du plugin chargé déplace le potard : la main garde le réglage tant qu'elle le tient, la courbe reprend autour du nouveau point au lâcher. À l'arrêt, tourner le potard règle directement la cible. Courbe muette : la cible revient au potard, qui la règle à la main. Une prise de Cosmogony enregistrée sur le potard le fait bouger, et la courbe suit autour ; une ancienne prise sur « Sortie N » remplace toujours la courbe. Changer d'ensemble garde le potard et la plage d'une courbe mappée. Sortie CC : Biocycles ne connaît pas la position du potard du synthé extérieur, c'est le potard de la carte qui fait référence.
- Une courbe pilote une autre courbe (0.19, demande Zomban) : au lieu d'un réglage de la chaîne, une courbe peut piloter un réglage d'une autre (`oN_vers`, `oN_vers_reglage`) : Amount, Vitesse, Potard, Minimum, Maximum, Décalage, Tilt, Swing, Lissage, Fondu, Couplage, Grain, Cohérence et les 4 macros de la famille. C'est relatif aussi : son écart s'ajoute au réglage, en part de sa course ; plusieurs sources s'additionnent. Trois façons de brancher : Map puis toucher le réglage, clic droit sur le réglage, clic droit sur la carte de la source. Le nom du réglage piloté prend la couleur de sa source. Vitesse : de 4 fois moins vite à 4 fois plus vite ; seule la lecture change, l'évolution reste au tempo, et la courbe se recale à chaque tour de sa source. Macros : sans effet sur une courbe dessinée à la main. Boucle (A pilote B qui pilote A) : refusée. Source muette : le réglage revient à sa position.
- Aperçu en pointillés (0.12.1) : devant la tête de lecture, la suite est calculée comme l'audio la jouera : position du DAW (plus l'horloge interne, qui décalait l'aperçu dès qu'on lançait la lecture ailleurs qu'au début), swing, tilt, densité et énergie de l'écosystème, énergie Cosmogony, courbe suivante au prochain changement avec son fondu, valeur de la main ou de la prise quand elle remplace la courbe. Seul le lissage n'est pas dessiné (le trait plein a un léger retard quand le lissage est haut).
- Mémoire : les 32 dernières générations de chaque courbe et jusqu'à 4 motifs épinglés. « Revenir » rejoue un souvenir (motif épinglé, ancienne génération ou courbe de départ). « Varier » sur une courbe dessinée ou retouchée à la main la déforme doucement (le Grain dit si on touche la forme d'ensemble ou le détail) au lieu de la remplacer par une courbe de sa famille.
- Rôle : après son tirage, une courbe peut se rapprocher d'une courbe de référence selon son rôle (Unisson, Suiveuse, Réponse, Contraire, Canon, Écho), d'autant plus que le Couplage est haut.
- Sortie MIDI : les CC des courbes dont « Sortie CC » est allumée. Sortie audio : celle de la chaîne, ou le son test d'Écoute.
- Calé au tempo : oui. Hôte à l'arrêt : les courbes ne bougent pas, la chaîne hébergée continue de sonner (notes tenues, queues d'effets).

## Reglages en facade

Les réglages de la courbe 1. Les autres courbes ont les mêmes (`o2_...` à `o8_...`). Derrière : Mute, Solo, Grille, Ternaire, Décalage, Sortie CC (`o1_sortie_cc`), Numéro et canal de CC, Swing, Départ, Fondu, Cadenas, les réglages d'Évolution, et pour la mémoire et le rôle : Référence (`o1_reference`, la courbe écoutée : Précédente ou Courbe 1 à 8) et Grain (`o1_grain`, ce que « Varier » déforme sur une courbe dessinée : la forme d'ensemble ou le détail). En v0.7 : Tilt (`o1_tilt`, -100 à 100 %, 0 par défaut : la courbe passe plus de temps en haut ou en bas), Varier (`o1_zone` : Toute la courbe, Dernière moitié, Dernier quart, Dernier huitième ; seule la fin évolue) et Partie (`partie` : Aucune, A, B, C, D ; gardé pour les anciens projets, = mémoires 1 à 4). En 0.11 : Mémoire (`memoire` : Aucune, 1 à 16, de la Galaxie affichée). En v0.8 : Écosystème (`eco_type`), Cycle (`eco_cycle`) et Vie (`eco_vie`, 0 à 100 %, 50 %). En v1 : `eco_type` gagne Nuée, Chaos doux, Ressort, Contagion, Tension ; `eco_cycle` va de 1 à 64 générations (16) ; Densité (`eco_densite`, 0 à 100 %, 50 %) ; Sortie 1 à 8 (`sortie_1` à `sortie_8`, écrites par Biocycles quand « Sorties automatisables » est allumé). L'interface tient sur une colonne (maquette « Interface V1 ») : Galaxie, 16 mémoires et ALL MUTE / SOLO / ÉVOL toujours visibles en haut, les 4 macros de la famille toujours visibles à côté de la famille (cadre à la couleur de la courbe), outils d'édition à côté du sélecteur Flèche / Crayon, trois tiroirs animés en bas (Forme : réglages généraux ; Évolution ; Legacy : mémoire et rôle), un ouvert à la fois, et la Sortie CC dans une carte ouverte par l'icône en bas à droite. E ouvre Évolution, Alt + clic ouvre tout.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `o1_longueur` | Longueur | 1/32 à 32 mesures | 2 mesures | la durée d'un passage de la courbe : court = tremblement, long = lente montée |
| `o1_potard` | Potard | 0 à 100 % | 50 % | le point autour duquel la courbe bouge : le tourner déplace toute la course |
| `o1_amount` | Amount | 0 à 100 % | 100 % (50 % après un Map) | de combien la courbe s'écarte du potard ; à 0 %, le réglage reste pile au potard |
| `o1_moins` | Minimum | -100 à 100 % | -50 % | jusqu'où la courbe descend, compté depuis le potard |
| `o1_plus` | Maximum | -100 à 100 % | 50 % | jusqu'où elle monte, compté depuis le potard ; plus petit que le minimum, elle s'inverse |
| `o1_lissage` | Lissage | 0 à 200 ms | 2 ms | arrondit les marches et les sauts : à 0 des crans nets, plus haut un glissement |
| `o1_evolution` | Evolution | Non, Oui | Non | la courbe change d'une génération à l'autre, dans sa famille, au lieu de se répéter |
| `o1_role` | Rôle | Libre, Unisson, Suiveuse, Réponse, Contraire, Canon, Écho | Libre | comment la courbe écoute sa référence : la suit, lui répond une demi-courbe plus tard, va à l'opposé, la rejoue en canon ou en écho adouci |
| `o1_couplage` | Couplage | 0 à 100 % | 50 % | à quel point elle obéit à son rôle : bas = elle garde sa personnalité, haut = presque une copie transformée |
| `evol_mesures` | Evolution : tous les | 1/4 à 32 mesures | 1 mesure | la durée d'une génération quand le rythme est « toutes les N mesures » : long = changements rares et amples |

Carte Sortie (icône en bas à droite), ligne « Cosmogony » : Ne suit pas (défaut), Énergie générale, ou Bus 1 à 8. Avec
Cosmogony dans le live (Boson), l'énergie choisie ouvre toutes les courbes au-dessus de 50 % et les referme en dessous
(facteur 0,2 à 1,8 sur la course, lissé) ; à 50 %, rien ne change. Gardé dans le projet, pas dans les ensembles. Sans
Cosmogony qui publie, rien ne change. Voyant « orbites liees » dans l'en-tete, a gauche du « ? » : orange quand un Cosmogony mene (info-bulle : ce que Biocycles en suit), gris sinon. Biocycles se signale a Cosmogony chaque seconde (liste « Qui ecoute »).

Même ligne, case « Suivre Orbiter » (0.14 ; décochée par défaut depuis la 0.14.2 après un plantage signalé dans Bitwig ; gardée dans le projet sous `suit_orbiter_2`, pas dans les ensembles) : avec un
Orbiter posé sur la même piste de l'hôte (même nom de piste, zone partagée Liens de libs/droz_live), Biocycles le suit.
Son énergie ouvre ou referme les courbes à la place de celle de Cosmogony (même facteur 0,2 à 1,8) ; l'évolution
« toutes les N mesures » se cale sur la longueur de sa grille ; à l'impact d'un drop, toutes les courbes repartent de
leur seed avec la nouvelle partie. La case devient « Orbiter lié » quand le lien est fait ; le voyant le dit aussi.
Orbiter cache alors ses propres courbes.

Telecommande : tous les reglages se pilotent aussi depuis TouchOSC, par Cosmogony (`plugins/cosmogony/touchosc/`). Depuis la 0.18, elle change aussi d'ensemble.

Même ligne, case « Courbes d'Orbiter » (0.17, Zomban 25/12 : « les courbes d'Orbiter se sync avec celles de Biocycles
si Biocycles est présent, le second ouvert ouvre les courbes déjà chargées dans le premier » ; cochée par défaut, gardée
dans le projet sous `partage_courbes`, pas dans les ensembles) : avec un Orbiter sur la même piste, les deux ont les
mêmes courbes (zone partagée de `droz/courbes_partagees.h`). Le second ouvert reprend celles du premier ; ensuite une
courbe changée d'un côté passe de l'autre (nombre de courbes, CC, forme et points, longueur, minimum / maximum, mute).
Une courbe reprise ou changée par Orbiter passe en Sortie CC. Indépendant de « Suivre Orbiter » (énergie, grille, drops).

## Cas limites

- Silence en entree, puis reprise du son : sans objet pour Courbes ; la chaîne hébergée traite ses notes comme d'habitude.
- Niveau d'entree a 0 dBFS, reglages au maximum : Courbes n'ajoute pas de gain. Un plugin hébergé qui sort des valeurs non finies est coupé (sortie à zéro) au lieu de les laisser passer.
- Transport arrete, boucle, saut de position, changement de tempo : à l'arrêt les courbes ne bougent pas. Boucle ou saut : la position suit l'hôte, nouvelle génération pour l'évolution (sauf « Seed à chaque lecture »). Tempo : la longueur suit le tempo de l'hôte.
- Automation rapide d'un reglage : la valeur passe par le Lissage. Le réglage mappé reçoit la valeur toutes les 32 échantillons au plus.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : le tirage de l'évolution est semé par la position. La chaîne hébergée est préparée à la même fréquence et à la même taille de bloc que Courbes.
- Plugin hébergé introuvable à la réouverture du projet (désinstallé, autre machine) : son emplacement reste dans la chaîne, grisé, avec son nom ; les courbes gardent leur cible et reprennent quand il revient.
- Rôle dont la référence est fermée, ou est la courbe elle-même : la courbe se comporte comme « Libre ».
- « Oublier » vide la mémoire et les motifs épinglés de la courbe ; « Revenir » ramène alors à la courbe de départ.
- Fichier `.vst3` ou preset `.vstpreset` glissé sur Courbes : le plugin se charge dans le premier emplacement libre de la chaîne (avec les réglages du preset). Preset d'un plugin introuvable ou chaîne pleine : message, rien ne change.
- Partie vide choisie (automation, bouton) : rien ne change. Partie enregistrée avec moins de courbes ouvertes qu'aujourd'hui : les courbes en plus continuent leur route.
- Bibliothèque (0.13, bouton Bibliothèque) : le navigateur commun des plugins Droz. Kits = ensembles ; Motifs › Courbe (la courbe affichée, lisible par les autres plugins Droz) et Faisceau (toutes les courbes ouvertes) ; Réglages › Évolution (modes, chances, poids des familles, écosystème) ; Sons › Fiche son (la chaîne hébergée). Une courbe chargée devient la courbe et la seed de l'onglet affiché. Pré-écouter (0.13.1) : formes, évolution et kits jouent tout de suite, Échap rend l'état d'avant (une chaîne hébergée ne se pré-écoute pas). Une courbe du Drum Sequencer ou d'Orbiter se charge ici ; déposer un fichier .droz sur le navigateur ouvert le range et le charge. Grille des scènes (0.14.1) : les mémoires (16 Galaxies × 16 cases) sont publiées chaque seconde pour la grille des scènes de Cosmogony (case pleine, nombre de courbes).
- Ensemble (preset de tout Courbes) : courbes, seeds, réglages, rôles, parties, motifs épinglés. La chaîne hébergée, les cibles Map, la Sortie CC, le numéro et le canal de CC ne bougent pas. Fichier illisible : message, rien ne change.
- Annuler / Rétablir (Ctrl+Z, Ctrl+Maj+Z) : 60 pas, pour les courbes et tous les réglages, gardés quand on ferme la fenêtre (pas avec le projet). La chaîne hébergée n'est pas concernée. Une modification d'automation par le DAW compte aussi comme un pas.
- VST3 installés hors du dossier standard : Courbes cherche aussi dans le dossier choisi dans le Droz Software Center et dans les dossiers ajoutés à la main (menu d'un emplacement > Dossiers de recherche), retenus pour tous les projets. « Chercher à nouveau » relit les dossiers après une installation. Les appareils natifs du DAW (Bitwig, Ableton) ne sont pas des VST3 : ils n'apparaissent jamais.
- Écosystème avec une seule courbe ouverte : Ronde et Synchronisation ne font rien ; Proie-prédateur fait vivre la courbe 1 comme une proie. Changement d'écosystème ou de Vie pendant la lecture : l'énergie glisse en 80 ms, sans clic.
- Fenêtre : redimensionnable de 840 x 600 à 2800 x 2000 ; tout grandit ou rapetisse d'un bloc (100 % = 1400 x 1000), la taille est gardée avec le projet.
- Écosystème : une courbe sans E (évolution éteinte) n'est jamais touchée ; les rangs (proie, meneuse...) se comptent parmi les courbes avec E. Une seule courbe avec E : Ronde et Synchronisation ne font rien.
- Export MIDI sans courbe qui joue (toutes muettes) : rien n'est écrit, message. Courbe muette : pas de clip pour elle.
- Premier lancement : un tuto en 5 étapes (son, Map, dessiner, lecture, écosystème) avance tout seul à chaque geste ; montré une fois par poste, relancé par « ? ». Réglages du poste (engrenage) : spécimens, taille, info-bulles, dossier Biocycles, dossiers VST3, format et durée d'export, canal et premier CC des nouvelles courbes ; gardés hors projet.
- Ancien « Droz Courbes.vst3 » encore installé à côté de « Droz Biocycles.vst3 » : même identifiant, le DAW peut en voir deux ; supprimer l'ancien.
- Retirer un mapping : clic droit sur l'onglet de la courbe (« Retirer le mapping ») ou bouton « Retirer le mapping » de la carte Sortie CC ; la courbe garde sa forme et repasse en « Aucune cible : Map ». Grisé si la courbe n'a pas de cible.
- Plugin hébergé chargé ou retiré pendant la lecture : la chaîne est échangée sans attendre côté audio ; au pire un bloc de silence.
- Orbiter suivi qui disparaît (fermé, muet 2 s) : Biocycles reprend l'énergie de Cosmogony et son propre rythme d'évolution. Impact annoncé puis saut dans le morceau au-delà : la relance est oubliée.

## Qualite attendue

- Repliement : sans objet, Courbes ne traite pas l'audio lui-même.
- Charge : celle de la chaîne hébergée, plus un peu pour le découpage en tranches de 32 échantillons.
- Latence : celle de la chaîne hébergée, annoncée à l'hôte.
- Position neutre : aucune courbe mappée et Sortie CC éteinte : rien ne sort à part le son de la chaîne.
- Déterminisme : même position et même graine = même suite de courbes, à l'écoute comme à l'export.
- Résolution : réglage mappé en valeur continue (pas de crans). CC sur 7 bits.

## Comment on verifie

- Tests communs (sans plugin hébergé), pluginval niveau 5, et `tests/evolution.cpp` (écosystèmes finis et seulement sur les courbes avec E, cycle à 1, Chaotique sans « garder », export MIDI, sorties automatisables, transport, rythme, longueur, arrêt, déterminisme, seed, fondu, onglets liés, solo et mute, familles, évolution qui reste dans sa famille même avec Revenir et un motif d'une autre famille, mémoire, motifs épinglés, rôles, courbe dessinée qui varie sans changer de nature, tilt, dernier quart dont le début ne bouge pas, parties, ALL ÉVOL, annuler, ensembles).
- A l'oreille, dans Bitwig puis Ableton : charger un synthé dans Courbes, Map puis toucher sa coupure, forme Pompes sur 1/4, puis Évolution sur 4 mesures. Le filtre suit la courbe sans cran ; la même suite revient en relançant au même endroit ; la famille ne change pas tant qu'on ne clique pas « Autre famille ».
- Sans rien charger : Écoute sur Oui.

## Hors perimetre

- Version FX (piste audio) : c'est Droz Biocycles FX (plugins/biocycles-fx), mêmes sources compilées en effet.
- Mapping des appareils natifs d'Ableton (Max for Live).
- AU, CLAP, VST2 dans la chaîne hébergée : VST3 seulement.
- CC 14 bits.
- Plusieurs réglages pilotés par une même courbe : une courbe = un réglage, comme Stride.
- Phrases A A B A, apprentissage du geste : plus tard.
- Piloter directement les appareils natifs de Bitwig (Tool, EQ+...) : impossible depuis un VST3. On allume « Sortie CC » et on utilise le modulateur MIDI de Bitwig sur l'appareil.
- Glisser un plugin déjà ouvert dans le DAW : impossible en VST3 (chaque plugin est isolé). On glisse son fichier `.vst3` ou un preset `.vstpreset`.

## Questions ouvertes

- SUPPOSE : chaîne de 4 plugins au plus (1 instrument + 3 effets). A confirmer par Zomban.
- SUPPOSE : une courbe pilote un seul réglage (Map sur un réglage déjà mappé le reprend pour la courbe choisie).
- SUPPOSE : les projets v0.4 rouvrent avec leurs courbes ouvertes et « Sortie CC » allumée, pour qu'ils sonnent pareil.
- SUPPOSE : nombre d'itérations visibles dans le grand visuel, de 1 à 8, 4 par défaut.
- SUPPOSE : une courbe écoute une seule référence. La mémoire des 32 générations n'est pas gardée dans le projet (elle se refait en jouant) ; les motifs épinglés, eux, le sont.
- SUPPOSE : « Revenir » choisit un motif épinglé 6 fois sur 10 s'il y en a, sinon une ancienne génération (les récentes plus souvent) ou la courbe de départ.
- SUPPOSE : une partie garde les courbes jouées (pas les réglages) ; un ensemble garde tout sauf ce qui branche Courbes au projet (chaîne, cibles, sortie CC).
- SUPPOSE : 40 ensembles de départ Droz en 5 groupes (Départs, Rythme, Lent, Écosystèmes, Acide et glitch) ; ceux de l'utilisateur sont des Kits de la bibliothèque commune (0.13, `docs/BIBLIOTHEQUE.md`), plus des fichiers `.courbes`.
- SUPPOSE : la densité agit en tenant la courbe par paliers quand elle se retire (choix laissé par Zomban), réglable de 0 à 100 %.
- SUPPOSE : le dossier de données reste « Droz/Droz Courbes » pour retrouver les courbes et ensembles déjà enregistrés.
- SUPPOSE : en Proie-prédateur, les courbes 1, 3, 5, 7 sont des proies et 2, 4, 6, 8 leurs prédatrices, par paires.
- Pas encore testé dans Bitwig ni Ableton : hébergement, Map, fenêtres des plugins hébergés.
