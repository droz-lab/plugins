# Fiche : Droz Cosmogony

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Ce que l'assistant a du supposer se note "SUPPOSE : ...".
Version longue, discutee avec Zomban le 11/12/2026 : https://claude.ai/artifact/StMwfD1monomGo9uTDHZMp
-->

## Intention

Le chef du live de Zomban dans Bitwig : il tient les lois de l'univers joue (tonalite, grilles, parties, energie,
drops, snapshots) et les transmet a tous les plugins Droz par Boson, le protocole commun (OSC). Il ne joue aucune
note : Zomban arme un ordre, Cosmogony le fait tomber au bon moment (immediat, temps, mesure, fin de grille, cycle).
Pour le live, seul ou avec des musiciens, apres une repetition ou l'on prepare quelques Galaxies.

## References d'ecoute

- Compost (Fx, ce depot) : on prend son moteur harmonique (progressions en degres, styles, forme) via une brique
  commune ; on ne copie pas le plugin.
- Captain Plugins, Scaler 3 : l'idee d'un etat partage entre instances, pas leurs interfaces.
- Le Drum Sequencer : le modele des drops (montee 1 a 32 mesures, respiration, intensite 1 a 5), de la bascule et des
  memoires.

## Signal

- Pas d'entree ni de sortie audio. Entree MIDI : clavier pour saisir une grille (accords reconnus en degres), notes de
  commande (comme le Drum Sequencer). Sortie MIDI : la grille jouee en accords sur le canal 16 (option).
- Etat commun publie a chaque changement : tonique, mode, transposition, grille active (degres et durees), partie
  (type + nom), energie globale et par bus (8) avec verrous par piste, drop en cours (montee, respiration, intensite,
  mesure d'impact), snapshot arme ou en cours.
- Diffusion : Boson, memoire partagee nommee du systeme (marche entre plugins et entre processus, aucun reglage de
  Bitwig a faire) ; OSC UDP pour TouchOSC (entree 9100, retours 9101). Aucun envoi reseau depuis processBlock : l'OSC
  part d'un fil a part.
- Cale sur la position de l'hote : les ordres tombent sur la grille choisie ; le tempo n'est que lu (un VST3 ne
  change pas le tempo ; l'extension Bitwig "Droz" s'en charge).
- Snapshots : valeurs choisies des plugins Droz, par parametre "glisse pendant la montee" ou "bascule a l'impact",
  tonalite et partie en option ; banques de 16.
- Courbes : le moteur de Biocycles (brique commune) peut animer energie et reglages sur N mesures.
- Latence : aucune.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| energie | Energie | 0 a 100 % | 50 % | Tous les generateurs ecoutants deviennent plus denses, plus ouverts, plus forts (sauf pistes verrouillees) |
| tonique | Fondamentale (menu deroulant) | Do a Si | La | La tonalite de tout le live, a la quantification choisie |
| mode | Gamme | les 25 gammes de Compost (modes, harmoniques, melodiques, pentatoniques, blues, exotiques) | mineur | La couleur de la gamme suivie par les generateurs (une gamme de 5 ou 8 notes publie sa parente a 7 notes dans Boson v1, la gamme exacte dans la zone de jeu) |
| transposition | Transposition | -12 a +12 demi-tons | 0 | Tout le live monte ou descend d'un geste |
| quantification | Quantification | immediat, temps, mesure, fin de grille, cycle | mesure | Quand un ordre arme tombe |
| montee | Montee | 1 a 32 mesures | 2 | La longueur de la montee avant l'impact d'un drop |
| respiration | Respiration | aucune, croche, temps, 2 temps, mesure | temps | Le vide juste avant l'impact |
| intensite | Intensite | 1 a 5 | 3 | La force du drop, de tres leger a abuse |

## Autres pages de reglages

Jeu a la main et en-tete de partition (V2, 12/12), publies par Boson dans la zone de jeu (`droz/jeu.h`) :

| id | Nom | Plage | Defaut | Ce qu'on entend |
|---|---|---|---|---|
| densite | Densite | 0 a 100 % | 50 % | Plus ou moins de notes chez les generateurs qui ecoutent |
| complexite | Complexite | 0 a 100 % | 50 % | Rythmes et accords plus simples ou plus riches |
| symetrie | Symetrie | 0 a 100 % | 50 % | Phrases regulieres ou bancales |
| swing | Swing | 0 a 100 % | 0 % | Double-croche impaire retardee (100 % = d'un tiers) |
| humain | Humanisation | 0 a 100 % | 0 % | Ecart de temps et de force (graine fixe) |
| groove | Groove | Droit, Shuffle, Dilla, En avant, En arriere | Droit | Placement et force de chaque double-croche |
| style_ds | Style Drum Sequencer | Chacun le sien + 39 styles | Chacun le sien | Le style impose a tous les Drum Sequencer |
| style_compost | Style Compost | Chacun le sien + 12 styles | Chacun le sien | Le style des pupitres Compost et de Generer |
| style_general | Style du live | Aucun + 39 styles (ceux du DS) | Aucun | Un style pour tous les generateurs (chacun prend le plus proche) ; style DS et style Compost passent devant |
| arc | Arc | off, 8, 16, 32 mesures | off | Energie et densite montent et descendent mesure par mesure pour tout le live (DS, Biocycles, Orbiter suivent) |
| arc_forme | Forme de l'arc | montee, montee 2e moitie, vague, montee puis chute | montee | Le dessin de l'arc (meme formule que le DS) |
| arc_profondeur | Profondeur de l'arc | +-10, 20, 35, 50 % | +-20 % | De combien l'arc pousse autour de la main |
| arc_drop | Arc qui finit en drop | oui / non | non | Retire de l'interface le 18/12 (Zomban) ; l'identifiant reste, sans effet |
| arc_cible | Ce que l'arc bouge | energie et densite / + forme | energie et densite | Avec forme : plus complexe et moins carre en montant |
| tempo_pilote | Cosmogony mene le tempo | oui / non | non | Allume : Bitwig suit le tempo de Cosmogony (script de controleur) |
| tempo | Tempo | 40 a 240 BPM | 120 | Le tempo demande a Bitwig |
| tempo_rampe | Rampe de tempo | d'un coup, 1, 2, 4, 8, 16 mesures | d'un coup | Bitwig rejoint le tempo d'un coup ou en glissant |
| effet1 a effet8 | Effet 1 a 8 | oui / non | non | Effets actives a la main (bits publies, chaque plugin choisit quoi en faire) |

Fenetre V2 (« la partition vivante », habillage du Drum Sequencer, un « i » par panneau ; 1280 x 860 de base, mise a
l'echelle de 50 a 200 %, ratio garde) :
- En-tete (en haut), repliable (18/12, garde dans l'etat ; replie = une ligne qui resume) : Live, Galaxy, quantification,
  fondamentale (menu deroulant), gamme (menu par familles), transposition, Tempo (allume,
  BPM, rampe), swing, humain,
  groove, style du live, style DS, style Compost, Qui ecoute, voyant, fleches Defaire / Refaire (Ctrl+Z, Ctrl+Maj+Z ou Ctrl+Y),
  engrenage (taille de la fenetre 75 a 150 %, grille seule, parametres generaux, mix subtil).
- Deroule (18/12) : dans le Journal (vue Deroule = sommaire partie par partie avec sa duree ; vue Tout = journal brut).
  La partie a lancer (type, nom, Lancer ; Maj+clic = renommer la partie en cours) est sous les scenes.
- Grille vivante (toute la largeur gauche) : grilles, saisie, puis Choisir // Generer // mesures / 7e / surprise (0.6.1 : le
  style est celui des parametres generaux, plus de menu Style dans la grille) ; bouton grille seule (scenes et cadres du bas
  replies, garde dans l'etat) ;
  l'editeur de grilles ; la vue du live sur 8 mesures avec tete de lecture, 7 lignes (accords, parties et drops, journal,
  evenements des generateurs par Boson, notes des Orbiters en piano roll (evenement Boson `note`, une couleur par
  Orbiter, legende avec le nom de piste), courbes actives, boucles du looper).
- Choisir (18/12) : bibliotheque de progressions du style choisi, dans la gamme du live, pour la longueur demandee, de
  la plus courante a la plus rare (catalogue du moteur de Compost, lecture seule, 300 premieres), avec leur part et
  leurs familles de fonctions ; filtre par famille et recherche d'accords ; clic = dans la grille qui joue.
  0.5 : menu Source = Catalogue de Compost ou Mes grilles (bibliotheque de presets, Motifs > Harmonie, grilles gardees
  par Cosmogony ou Orbiter, recherche aussi par nom et etiquettes) ; bouton Garder = la grille qui joue part dans Mes grilles.
- Pistes (0.5, Boson v2, zone DrozBosonLive2) : jusqu'a 32 generateurs inscrits, au-dela des 8 bus. Une ligne par piste
  (nom de la piste, role, bus) : energie, densite, complexite, symetrie propres (glisser = la piste se verrouille et joue sa
  valeur ; V la rend a son bus ; double-clic = 50 %), M coupe, S solo, F fige, R regenere (suivis par Orbiter 0.13 et le Drum
  Sequencer 0.26 ; les valeurs propres ne le sont pas encore). Cosmogony publie aussi le
  tableau des parties (snapshots de la Galaxy « avec partie » + partie en cours), lisible par tous les plugins.
- Mesures (18/12) : la longueur de la grille generee ou choisie (1 a 16 mesures) ; nombre d'accords = mesures / duree
  d'un accord.
- Qui ecoute : nom du plugin et nom de sa piste dans l'hote (zone Boson DrozBosonPistes1).
- Scenes (droite) : Galaxy, 4 x 4 snapshots, fondu, avec tonalite, avec partie, puis la partie a lancer.
- Jeu (bas gauche) : pads XY comme le DS (Energie : densite / energie ; Forme : complexite / asymetrie), chemin de
  l'arc en orange, point bleu = ce qui part vraiment ; arc (longueur, forme, profondeur, ce qu'il bouge) ;
  Drop (bouton anime commun avec le DS : droz::ui::BoutonDrop), Annuler, montee, respiration, intensite.
- Entrer (bas milieu) : bus vise (ou tout le live), 8 cadenas, energie / densite / complexite / symetrie du bus (le
  toucher verrouille le bus), effets FX1 a FX8. Verrouiller (cadenas, OSC, curseur) garde ce que le bus jouait a
  ce moment, au lieu de le remettre a 50 % (0.6.1).
- Looper (bas droite), mode mapping : Rec qui reste allume, longueur 1 a 16 mesures (2 par defaut), filtres par plugin
  et par type, canal MIDI, Tout effacer ; liste qui defile, la plus recente en haut (nom plugin · reglage, heure,
  mesure, longueur, tags, forme, etat, M = muette, x = supprimer).

Tempo (V2) : un VST3 ne change pas le tempo de l'hote ; le script de controleur Bitwig `bitwig/DrozCosmogony.control.js`
(a copier dans Documents/Bitwig Studio/Controller Scripts/Droz/, puis Reglages > Controleurs > Ajouter > Droz >
Cosmogony) recoit /cosmo/tempo f f f (BPM, rampe en mesures, noires par mesure) sur 127.0.0.1:9102, envoye par le fil
OSC a chaque changement et une fois par seconde, seulement si « Tempo » est allume. Rampe lineaire, pas de 50 ms.
Aussi publie dans la zone de jeu (tempoCible, rampeMesures). TouchOSC : /cosmo/tempo f, /cosmo/tempo/pilote i,
/cosmo/tempo/rampe i.

Looper en mode mapping (0.3, demande Zomban 12/12) : Rec reste allume ; chaque chose touchee devient une prise : un
geste de Cosmogony, un reglage de n'importe quel plugin Droz qui a le Mappeur (evenement Boson `geste`), les notes du
canal du looper. Une seule prise enregistre a la fois par reglage ; une nouvelle prise coupe les anciennes du meme
reglage. Les reglages des autres plugins sont rejoues par les lignes « Reglages » de Boson (le plugin les applique
lui-meme). Noms par l'annuaire Boson (gardes avec le projet, « absent » si le plugin n'est plus la). Tags automatiques :
plugin + famille (Filtre, Volume, Geste, Groove, Effet, Hauteur, Drop, Autre, MIDI). 128 prises a la fois : pleine,
la plus ancienne prise coupee est reprise. Heure et mesure gardees avec le projet.

Ctrl+Z (0.3) : l'historique garde l'etat (reglages, grilles, scenes, prises, verrous) apres chaque changement stable
0,4 s, 64 pas. Le journal, les Galaxies, la partie en cours et la taille de fenetre n'en font pas partie.

Looper (V2, avant la 0.3) : 8 prises calees sur la grille generale. Une prise d'automation enregistre la main sur une cible puis
boucle (moteur Pulsar commun) ; la main reprend la priorite tant qu'elle bouge. Une prise MIDI enregistre les notes
du canal choisi (512 notes au plus) des la premiere note, puis les rejoue en boucle sur la sortie ; supprimer une
prise coupe ses notes tenues. Prises gardees dans le projet (un ancien « geste » devient la prise 1 sur l'energie).
Audio : plus tard.

Scenes (V2) : un snapshot garde aussi le jeu (densite, complexite, symetrie, swing, humain, groove, styles, effets) ; au
rappel, ces valeurs s'imposent jusqu'au prochain geste de la main. Garder un snapshot envoie « garder partout » : chaque
plugin qui ecoute range son etat dans sa memoire de la meme case (banque = Galaxy).

Partie : un type (Libre, Intro, Couplet, Montee, Drop, Respiration, Pont, Outro) et un nom libre (31 octets). Lancer =
armee, tombe a la quantification, ou sur l'impact pendant un drop. Renommer = tout de suite. Publiee par Boson.
Journal : chaque partie, changement de tonalite, montee, impact, drop annule et snapshot rappele, avec sa mesure ;
128 lignes (les plus anciennes s'effacent), garde dans le projet, a copier pour refaire le morceau.

Grilles d'accords (panneau du bas) : 8 grilles au temps (demande de Zomban, 2026-12-12). Une case = une mesure,
8 par rangee, 2 rangees visibles (molette pour les suivantes). Une grille neuve fait 4 mesures vides ; « + » ajoute
une mesure, sans limite pratique (256 accords par grille). Une case se divise en 2, 3 ou 4 (fractions de mesure).
Un accord de 2 mesures est UN bloc sur 2 cases (tenu, joue une fois) ; le meme accord rejoue a chaque mesure fait 2
blocs separes (rejoue). Accords en degres (I a VII, emprunts bII, bIII, bVI, bVII, qualite, septieme, neuvieme).
Clic sur une case (ou une fraction) = son menu : degre, emprunt, qualite, 7e/9e, « Tenu » (prolonge l'accord d'avant),
« Rejouer l'accord d'avant », Vide, Octave de l'accord, Diviser la mesure 1/2/3/4, Inserer/Supprimer la mesure.
Octave de l'accord (25/12, demande de Zomban) : -2 a +2. Le registre part de la tonique : a l'octave normale la
fondamentale est de 0 a 11 demi-tons au-dessus de la tonique (le V au-dessus d'elle), a l'octave -1 en dessous.
Le nom de l'accord le dit comme une partition (V 8vb, IV 8va, 15mb / 15ma). L'octave part dans Boson (Accord::octave), dans les presets de grilles
(Mes grilles) et dans le projet ; la sortie MIDI des accords la suit, Orbiter la lit. Saisie clavier : un accord
joue (ou une seule note = l'accord de la gamme sur ce degre) se pose au relache dans la premiere case vide, sur la
duree choisie (1/4 a 4 mesures) ; la grille grandit au besoin ; pendant la saisie les notes ne commandent rien.
La grille qui joue boucle depuis sa premiere mesure (les mesures vides comptent : silence harmonique) ; une autre
grille choisie prend la suite a sa fin. « Fin de grille » = fin de la grille qui joue. Duree interne en ticks (48 par
mesure) ; Boson publie les 32 accords qui suivent celui qui joue, durees en doubles croches.
Sortie MIDI : accords serres autour du do 3, canal 16. L'accord en cours est publie par Boson (grille, pas courant).

Generer (accord de Fx, 2026-12-11) : le moteur de progressions de Compost (plugins/compost/moteur, base savoir/,
utilises tels quels, sans copie) compose une grille au style choisi (12 styles : pop rock, jazz, blues, latin, folk,
soul et funk, classique, electro, hip-hop, reggae, metal, punk), dans le mode de Cosmogony : 4, 8 ou 16 accords,
septiemes en option, Surprise 0 a 100 %. Elle remplace la grille qui joue ; rappuyer = une autre graine. Calcul hors
fil audio et hors fil de l'interface (le premier appel charge la base).

Galaxies (12/12) : jusqu'a 16 themes prepares, chacun avec ses 16 snapshots, ses 8 grilles et sa tonalite. Menu en haut
du panneau Snapshots : choisir, + Nouvelle, Dupliquer, Renommer, Supprimer. Changer de Galaxy garde la courante et charge
l'autre (snapshots et grilles tout de suite, tonalite a la quantification). TouchOSC : /cosmo/galaxie i (1-16).
Gardees dans l'etat du projet (un ancien projet devient « Galaxy 1 »).

Dossier de live (12/12, brique commune droz::univers) : bouton « Live » en haut (nom du live en cours) : enregistrer,
ouvrir un autre live, nouveau live, enregistrer sous, choisir le dossier des lives (disque ou cle USB), montrer le
dossier. Cosmogony y range <live>/cosmogony/galaxies.xml (toutes les Galaxies, lisible) et journal.txt. Ouvrir un live
remplace les Galaxies ; un live neuf part des Galaxies en cours. Acces disque seulement sur le fil de l'interface.

Energie par bus (sous les snapshots) : un verrou et un curseur par bus (Kick/Snare, Basse, Hats, Percs, Pads, Accords,
Leads, FX). Bus verrouille = garde son curseur, ne suit plus l'energie generale ni les drops. Garde dans l'etat et dans les snapshots.
Geste : remplace par le Looper (prise sur la cible Energie) ; /cosmo/rec et /cosmo/effacer pilotent cette prise.

OSC (TouchOSC), port UDP 9100 (un seul Cosmogony ecoute) : /cosmo/drop, /cosmo/annuler, /cosmo/snapshot i (1-16),
/cosmo/garder i, /cosmo/rec, /cosmo/effacer, /cosmo/bus/N f (0-1, verrouille le bus), /cosmo/verrou/N 0|1,
/cosmo/energie f (0-1), /cosmo/tonique, /cosmo/mode, /cosmo/transposition, /cosmo/montee, /cosmo/respiration,
/cosmo/intensite, /cosmo/quantification (entiers), /cosmo/partie i (0-7, armee), /cosmo/partie/nom s (renomme),
/cosmo/partie/suivante s [type 0-7] (0.9 : nom et type de la prochaine partie, armee), /cosmo/grille i (0.9 : 1-8, armee),
/cosmo/piste/coupe s i, /cosmo/piste/solo s i, /cosmo/piste/fige s i, /cosmo/piste/regenerer s (0.9 : s = nom de la piste,
i = 0|1) ou /cosmo/piste/N/coupe i (N = ligne du panneau Pistes),
/cosmo/densite, /cosmo/complexite, /cosmo/symetrie, /cosmo/swing, /cosmo/humain f (0-1), /cosmo/groove i, /cosmo/gamme i,
/cosmo/effet/N 0|1. Un bouton qui envoie 1 puis 0 : seul l'appui compte.
Retours vers la tablette (port 9101) : /cosmo/etat/energie, drop, snapshot, arme, geste, tonique, mode, bus/N, verrou/N, pleins,
partie, partie/nom.

0.11 : TouchOSC pilote tous les VST de la serie du live par ce meme port (fichier et mode d'emploi : `touchosc/`). Chaque
plugin publie ses reglages dans la zone partagee droz/telecommande.h ; `src/Tablette.h` (protocole complet en tete) les
traduit en adresses /droz/<place>/<reglage>. Places : ds1-2, dm1-2, orb1-12, bio1-8 (Biocycles et FX), ore1-6, cosmo ;
gardees dans le projet. Jusqu'a 4 tablettes, chacune ne recoit que la page qu'elle montre. Les adresses /cosmo/... restent.

0.13 (Zomban, 26/12) : le looper en mode mapping se commande aussi de la tablette (/droz/looper/..., bandeau toujours visible) : REC,
longueur, annuler, vider, et les six dernieres prises (couper, effacer). Un menu, un pas ou une commande touches sur la tablette ne
deviennent pas des prises. Un geste continu = une seule prise, d'ou qu'il vienne : la boucle ne se refait qu'apres avoir lache.
Places : ds1-4, le sequenceur d'une Drum Machine est annonce par /droz/dmN/seq.

Launchpad Mini : mis de cote (Zomban, 12/12, pas de Launchpad) ; le code de la page master reste, sans bouton, et un
ancien etat ou il etait allume est ignore. Tout se fait a la souris et par TouchOSC.

Qui ecoute (12/12) : chaque plugin Droz relie se signale par Boson environ chaque seconde (source, version). Bouton « Qui
ecoute · N » en haut (clic = la liste avec les versions), noms dans le pied de page. Voyant « orbites liees » dans
l'en-tete (orange : Cosmogony mene et publie ; gris : un autre Cosmogony mene, ou l'audio n'a pas demarre). Le meme
voyant est dans chaque plugin qui ecoute.

Commandes MIDI (carte commune DS / Orbiter / Cosmogony, 24/12), sur le canal des commandes (16 par defaut, engrenage) : 36 a 51 = scenes 1 a 16, 52 = Varier, 53 = Drop (second appui = annuler), 58 = Garder la scene qui joue, 59 / 60 / 61 = Developper / Contraster / Depouiller, 62 = annuler le drop.
Snapshots a l'ecran : clic = rappel (a la quantification, ou a l'impact pendant un drop), case vide ou Maj+clic = garder l'etat
actuel ; "Avec tonalite", "Avec partie" et "Fondu" (bascule nette ou glisse 1 a 8 mesures) s'appliquent aux snapshots gardes ensuite.

- Bibliothèque de presets commune (0.4.1, menu du bouton du live) : « Bibliothèque de presets… » ouvre le navigateur commun des plugins Droz. Motifs › Harmonie = la grille affichée, en degrés (lisible par Orbiter) ; Réglages › Trajectoire (montée, respiration, intensité, quantification, arc) et Jeu (énergie, groove, styles, effet). « Emporter les presets dans ce live » copie dans `<live>/Bibliothèque` tous les presets cités par les fichiers du live (docs/BIBLIOTHEQUE.md).

Grille des scenes (0.5.1, bouton Grille du cadre des scenes) : une ligne par plugin Droz qui ecoute (nom de sa piste),
une colonne par case de la Galaxy courante ; chaque case montre si le plugin y a une memoire et son nom (zone partagee
`droz/scenes.h`, publiee par chaque plugin ; un plugin trop ancien s'affiche « a mettre a jour »). Clic sur une case :
la scene est rappelee partout a la quantification (comme un pad). Program Change sur l'entree MIDI : programme 1 a 16 =
case, Bank Select (CC 0) 0 a 15 = Galaxy (une autre Galaxy est d'abord ouverte, puis la case armee).

Musiciens (0.6, avec Droz Oreille, un par musicien sur la piste de sa sortie aux) : la grille vivante a une ligne
Musiciens (une voie par Oreille : energie, attaques, note, tonalite entendue ; zone partagee `droz/ecoute.h`). En haut de
la grille vivante, la bande Oreille propose ce qui dure plus de 8 s : changer de tonalite (re mineur…), de densite
(attaques par temps des musiciens, 4 = 100 %) ou d'energie, quand l'ecart depasse 20 %. OK = applique a la mesure
suivante (tout de suite transport arrete) ; × = plus de proposition de ce genre pendant une minute. Rien ne change sans
OK, sauf le mix subtil : case Mix (parametre `mix_musiciens`, coupe par defaut), l'energie moyenne des musiciens pousse
l'energie du live (generale et bus non verrouilles) de 10 % au plus, lissee sur 2 s.

### Clave du morceau (0.7.1, Zomban 21/12)
- Menu « Clave » a cote du Style (id `clave_morceau`) : « Suivre le DS » (defaut, rien n'est impose : le Drum Sequencer donne la clave) ou un des 12 modeles du DS (quatre temps, contretemps, backbeat, tresillo 3-3-2, 3-3-3-3-2-2, son 3-2, rumba 3-2, bossa, two-step, skip garage, trap, cloche afro).
- Un modele choisi est impose a tout le live par la zone Boson `droz/clave.h` (DrozBosonClave1, `impose = 1`, 16 pas, origine = mesure 1 de l'hote), republiee toutes les 500 ms. Le DS, Orbiter et les autres la suivent.
- Une scene garde la clave du moment et la ramene a son rappel (jusqu'au prochain geste sur le menu). Galaxy = ses 16 scenes.
- Grille vivante : les accents de la clave du morceau au pied de la ligne Accords, orange si imposee, avec son nom.

### Grille vivante 0.7.2 (Zomban 22/12)
- 7 lignes : Accords, Parties · drops, Notes, **Batterie** (nouvelle), Courbes, Boucles, Musiciens.
- Batterie : tous les coups du Drum Sequencer (evenement Boson note, source drumSequencer) en 4 rangs K, S (orange : la snare declenche Cosmogony), HH, P (percus), d'apres la note GM. Avant le DS 0.21.1 : seulement ses frappes kick/snare.
- Notes : seulement les Orbiters. Clic sur le nom d'un Orbiter = la ligne se cale sur sa plage, les autres en fond ; re-clic = tous.
- Molette sur la grille vivante : 4, 8 (defaut) ou 16 mesures.
- Les fenetres de nom (FX, Galaxy, live) se ferment bien apres OK / Annuler.

### Interface 0.7 (15 simplifications validees par Zomban le 21/12)
- En-tete : bouton « Pistes · N » (remplace Qui ecoute, la liste des plugins relies est en bas du panneau), Journal, « ? » (aide en 9 etapes), fleches Defaire / Refaire (clic long ou clic droit sur Defaire : historique nomme), engrenage.
- Parametres generaux : une seule ligne Groove (groove, swing, humain) + un seul menu Style. Forcer un style pour les DS ou pour Compost / Generer passe par l'engrenage (affiche en orange).
- Grille : une rangee (grilles 1-8, clic droit : jouer, sortie MIDI, effacer ; clavier de saisie, clic droit : durees ; Choisir, Generer, mesures, 7e, Surprise). Bande Oreille seulement quand un musicien ou une proposition existe.
- Grille vivante : 6 lignes (Accords, Parties · drops avec le journal, Notes avec les generateurs, Courbes, Boucles, Musiciens). Clic sur un nom de ligne = la replier (etat `lignes_repliees`). Clic sur un musicien : sa fiche + « compter dans les propositions et le mix ».
- Scenes : clic droit sur une case = Garder ici, avec tonalite, avec partie, arrivee en fondu (N mesures), affiches sur la case.
- Jeu a la main : un menu Arc (off ou ligne x forme) ; ce que l'arc bouge est dans l'engrenage.
- Bus · effets : tableau des 8 bus (clic sur le numero = Entrer, barre = niveau, double-clic = rendre la main, cadenas). Effets FX1-8 a noms courts, clic droit = renommer (5 lettres, etat `noms_effets`).
- Looper : Rec, duree, un bouton Filtres (plugin, type de reglage, canal MIDI) qui resume les filtres actifs.
- Grille seule : DROP et Annuler restent visibles en haut a droite.
- Raccourcis : D = Drop, Echap = annuler le drop, 1-8 = armer une grille, F1-F12 (Maj+F1-F4 = 13-16) = scenes, Ctrl+G = grille seule, ? = aide. Espace reste a l'hote (lecture).

### Flow creatif 0.8 (Zomban 22/12, doc « Cosmogony : le flow creatif »)
Ecran de haut en bas : Socle (parametres generaux), Idees (16 cartes = scene + grille + conduite + rangs), Developper (Varier, Developper, Contraster, Depouiller + vignettes « Avant » des 8 dernieres bascules), grille vivante, et en bas trois onglets : Preparer la suite / Bus / Looper. A droite, la Main : deux pads XY au choix (Jeu, Forme, Lumiere, Conduite, Groove, Batterie, Tension), DROP, montee, respiration, intensite, 8 effets, « Qui mene » (rang 1 lead a 5 suiveur, facon de jouer, fin de phrase par piste).

| id | Nom | Plage | Defaut | Ce qu'on entend |
|---|---|---|---|---|
| preparer | Preparer | non / oui | non | Tant qu'il est allume, ce qu'on touche (potards, pads, potards du DS ou d'un Orbiter, automation de l'hote) est note au lieu de jouer |
| prepa_quand | Quand | cycle, mesure, drop, fondu | mesure | Moment ou tout ce qui est prepare bascule d'un bloc (fondu = mesure + glissement de 2 mesures) |
| prepa_garder | Garder a la bascule | non / oui | non | La bascule range aussi le resultat dans la premiere carte Idee vide |
| registre, brillance | Lumiere | 0 a 100 % | 50 % | Registre grave/aigu et brillance publies aux generateurs (zone Conduite) |
| groupe, dialogue | Conduite | 0 a 100 % | 50 % | Jeu ensemble vs chacun ; reponses entre pistes |
| dissonance, mouvement | Tension | 0 a 100 % | 50 % | Notes hors accord permises ; vitesse des changements |
| batt_hats, batt_ks | Batterie | 0 a 100 % | 50 % | Densite des hats/percs, force kick+snare (decalage d'energie des bus 1, 3, 4) |

Limite connue : un potard d'un autre plugin bouge pendant la capture revient a sa valeur de depart au relache, puis prend la valeur preparee a la bascule. Les plugins non recompiles avec le nouveau Mappeur (PR 315) ne sont pas captes.

### Fenetres, generateurs, journal des actions (0.10, Zomban 24/12)
- Deux fenetres a onglets : en bas et a droite. Chacune montre la page choisie (Idees, La main, Preparer la suite, Bus, Looper) ; une page choisie d'un cote quitte l'autre ; chaque fenetre se replie (chevron). Disposition gardee dans l'etat (« disposition »). Par defaut : Idees en bas, La main a droite. Piece commune droz/panneaux.h (fil DS).
- Idees devient un onglet (16 cartes : 2 rangees en bas, 2 colonnes a droite). Les gestes (Varier, Developper, Contraster, Depouiller, Avant) restent au-dessus de la grille.
- Generateurs (Socle, « Generateurs ▾ ») : les grands reglages que chaque generateur publie (zone Facade, PR commune 333) : style, clave, energie, vie, role… Un menu par generateur (nom de sa piste) pour les changer d'ici.
- Style et clave relies dans les deux sens : le style choisi dans Cosmogony passe aux generateurs (par le nom du choix ; Ambient = Downtempo, Tech = Techno, IDM = Breakbeat) ; un style change dans un generateur passe dans Cosmogony puis aux autres. Un generateur sur « Suit Cosmogony » n'est pas touche. Clave : sur « Suivre le DS », Cosmogony ne change pas (le DS mene) ; sur un modele impose, un changement dans le DS devient la clave du morceau.
- Journal, vue « Actions » : ce que fait chaque geste (Varier, Developper, Contraster, Depouiller, raccourcis : les reglages qui changent, avant → apres, et quand ca tombe), Generer, Choisir, Regenerer une piste, un style venu d'un generateur, la suite preparee qui tombe.

## Cas limites

- Musiciens silencieux ou Oreille fermee : plus de proposition, mix subtil revient a 0, la voie disparait au bout de 2 s.
- Silence en entree, puis reprise du son : sans objet (pas d'audio) ; l'etat reste publie.
- Niveau d'entree a 0 dBFS, reglages au maximum : sans objet ; energie a 100 % et intensite 5 restent bornees.
- Transport arrete, boucle, saut de position, changement de tempo : un ordre arme attend la lecture ; au saut, la
  grille et la partie se recalent sur la position ; un drop en cours a l'arret est annule et le dit.
- Automation rapide d'un reglage : l'energie est lissee avant d'etre publiee ; tonique et mode attendent leur
  quantification.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : memes ordres aux memes positions quelle que soit la taille
  des blocs.

## Qualite attendue

- Aucun son produit : pas de repliement en jeu. Charge negligeable (moins de 1 % d'un coeur).
- Deterministe : memes ordres aux memes positions, memes messages Boson, quelle que soit la taille des blocs.
- Un plugin Droz qui ecoute marche toujours sans Cosmogony.

## Comment on verifie

- Tests : ordres quantifies (mesure, cycle, fin de grille) aux bons echantillons ; drop de 1 a 32 mesures avec
  respiration ; snapshot glisse / bascule ; etat sauvegarde et recharge ; recepteur OSC local (comme l'etape BG de
  Compost).
- Ecoute : avec le Drum Sequencer et un pupitre Compost dans Bitwig, un drop de 8 mesures intensite 3 tombe juste.

## Hors perimetre

Oreille (analyse des musiciens, dialogue plus tard), looper audio, mini-applis pour le public, pads Akai, MPC de secours, version cle USB, pilotage des
plugins tiers par leur nom (extension Bitwig, plus tard).

## Questions ouvertes

- SUPPOSE : le moteur harmonique de Compost passe dans une brique commune `libs/` avec l'accord de Fx (Zomban s'en
  occupe) ; sans accord, les grilles se saisissent pas a pas seulement.
- SUPPOSE : une case vide pour un plugin = il continue ce qu'il joue.
- SUPPOSE : livraison d'un coup avec les mises a jour du Drum Sequencer, de Biocycles et de Compost.
- SUPPOSE : port Boson 9100 en reception, 9101 vers TouchOSC.
- SUPPOSE : plus de pistes que les 8 bus (jusqu'a 32) arrivent avec l'annuaire des pistes de Boson v2 (fil des generateurs).
- SUPPOSE : le script Bitwig se copie a la main (pas encore dans l'installeur commun).
