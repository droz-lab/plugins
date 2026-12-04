# Compost : journal des etapes A a K (palier 2, 2026-12-02 et 2026-12-03)

Sorti de `NOTES.md` a l'etape X (2026-12-04) : la Release reprend NOTES.md, limite de 125 000 caracteres
(docs/PIEGES.md). Texte inchange.

## Retours d'ecoute du 0.1 (2026-12-02)

- Retours de Fx recopies dans `DECISIONS.md` (12 points). Chaine de quatre etapes planifiees (A a D).
- Etape A, version 0.0.3 (branche `fx/compost-retours-a`) :
  - Menu des gammes : `ordreDesModes` (src/Chef.h), modes d'eglise du plus clair au plus sombre, puis Fx mineur+,
    pentatoniques, mineur harmonique et ses modes (phrygien dominant en second), mineur melodique et ses modes
    (lydien dominant et altere en tete), sous des intitules (`addSectionHeading`). Valeurs du parametre inchangees :
    article = rang dans `modesDuPlugin` + 1, attache a la main (`juce::ParameterAttachment`). "Andalou" n'est pas un
    mode de la base (c'est la cadence i bVII bVI V, que colore le phrygien dominant) : rien d'ajoute.
  - Tonique a egalite de quintes en dieses (`toniqueSimple`, regle `tonique-ecriture` mise a jour, test).
  - `chiffrage` (Classique, Moderne) : `chiffrageAffiche` et `classiqueDepuisModerne` (src/Chef.h). Moderne =
    l'ecriture de reference du moteur. La case range toujours le classique. Piege : "bVI" se lit aussi en classique
    (VI du mode abaisse) ; le texte tape se lit donc d'abord dans l'ecriture affichee, les boutons passent du classique.
  - `communes` (Tenues, Rejouees) : `jouerCase` coupe et relance les notes communes au meme echantillon ; le clip suit.
  - Selecteur : bouton "Liberer" retire ; recliquer l'accord allume libere (il reste actif meme grise par le moteur ;
    un accord tape hors des listes est ajoute allume en tete des emprunts) ; "Fixer" avec un champ vide libere aussi.
  - Texture : libelles "Voix independantes" / "Voix en fusion", info-bulle verifiee contre `voix.cpp` (fusion :
    paralleles, unissons et directes deviennent des licences).
  - Relecture par un second agent : corrige la case fixee impossible a liberer (bouton grise, accord tape hors des
    listes), l'info-bulle de saisie trompeuse en classique, le message d'erreur en moderne, l'ordre arret / reprise
    verifie dans le clip.
- Etape B, version 0.0.4 (branche `fx/compost-retours-b`) :
  - Portee : `src/Portee.h` et `.cpp`, premier pas de la page Partition (`paliers/CADRAGE-PARTITION.md`, option A).
    Deux parties : un modele de dessin sans pixels (`portee::modeleDe` : pas de portee, portee de la voix, alteration
    visible, colonne d'alteration, tete decalee pour une seconde, unisson), que les tests verifient, et le rendu
    (lignes, cles, armature, rondes, alterations, lignes supplementaires, noms). Reutilisable tel quel par la page.
  - Orthographe : `compost::orthographier` (moteur, `export.cpp`), meme regle que le MusicXML (nom par degre dans
    l'accord, armature modale). Le chef la recopie dans la table (`ecrireOrthographe`, champs `lettres`,
    `alterations`, `octaves`, `quintes`) : le pupitre la recoit avec les hauteurs, rien a recalculer a l'affichage.
  - Police : Leland 0.77 (SIL OFL 1.1, nom reserve "Leland"), embarquee telle quelle (`notation/`, sha256 dans
    `notation/LISEZMOI.md`). Les glyphes sont tires de la police en chemins une seule fois, puis mis a l'echelle par
    leur boite SMuFL (metadata.json) : le rendu ne depend pas de la facon dont chaque systeme lit la hauteur d'une
    police. GitHub de MuseScoreFonts pas joignable depuis la session : fichier pris dans le paquet npm
    `@vexflow-fonts/leland` 1.0.1 (OFL-1.1).
  - Ecart connu avec le MusicXML : deux cases voisines au meme accord (note liee dans l'export) redessinent leur
    alteration ; ne se produit pas aujourd'hui (deux cases voisines ne portent jamais le meme accord).
  - Selecteur : panneau de la fenetre a la place du cadre secondaire, a sa hauteur voulue (`hauteurVoulue`), le cycle
    garde le reste (200 pixels au moins) ; titre, saisie et boutons sur une ligne, libelles a gauche des rangees,
    deux rangees d'emprunts au plus (le reste se tape).
  - Fenetre 960 x 720 par defaut, 760 x 640 au moins ; une taille gardee plus petite est agrandie.
  - Alerte `droz.py verifier` (habillage) : "1 police en dur dans Portee.cpp". C'est la police de notation, pas une
    police d'interface : `droz::ui` n'a pas de glyphes musicaux. Laissee en alerte (0.x) plutot que contournee ;
    si un autre plugin dessine un jour des notes, la proposer dans `libs/droz_ui` par une PR `commun:`.
  - Relecture par un second agent : corrige les colonnes d'alterations comptees sans l'ecart des portees (test
    ajoute), la largeur reservee aux noms (seconde), le message de portee indisponible, le texte d'aide du selecteur
    qui ne tenait pas, l'armature bornee a 7, la FICHE (ecart des liaisons, notes orange du role).

## Retours de Fx sur le 0.0.4 (2026-12-02), version 0.0.5

- Graine "qui ne fait plus rien" : seulement a Surprise 0 (la progression la plus probable, sans tirage) ; voulu, et
  l'etape C remplace Surprise par le rang Commune -> Rare. Test ajoute : le curseur de l'interface change la
  progression (minuterie des emplacements comprise).
- Temoin "accords ou basse" : il joue ce que sort l'instance ; Sortie "Les quatre voix" les fait entendre ensemble.
- Ecoute au clic : `PluginProcessor::ecouter` (demande fixe sous SpinLock, numero qui monte), jouee par le fil audio
  (`jouerEcoute`) sur la sortie MIDI et le temoin, une seconde, a l'arret comme en lecture (choix de Fx). Disposition
  d'un chiffrage du selecteur : `dispositionEcoute` (Chef.cpp). Le temoin ne relache plus ses voix a l'arret pendant
  une ecoute.
- Octave ecrite sur la portee (choix de Fx), a la francaise. Chiffrage deplace au-dessus du cycle. Selecteur : le
  message "le moteur classe..." n'apparait qu'apres 400 ms (il clignotait a chaque ouverture).
- Relecture par un second agent : corrige le double note-on quand la lecture attaque une note que l'ecoute tient
  (note pendue), le clic du contournement qui sonnait a la reprise, la doublure de la basse au lieu de la
  fondamentale (V6 doublait la sensible), la duree (un bloc de trop), l'ecoute de l'accord qu'on libere. Tests ajoutes.

## Etape C : cadrage du catalogue (2026-12-02)

- `paliers/CADRAGE-CATALOGUE.md` (document seul, aucun code, version inchangee : rien d'installable de neuf) :
  catalogue classe des progressions (K meilleures par programmation dynamique, curseur "Commune -> Rare" en masse
  cumulee, Nouvelle pres du rang, chiffrage comme identifiant), style par ponderation de tables (ChoCo, puis
  Chordonomicon en agrege), familles de fonctions, motifs de jeu d'accords (format par voix et par pas, `rythme`
  remplace par duree d'un accord + motif), pistes (Live fusionne les canaux entre pistes : 2N est le minimum en
  routage interne, paires en groupes, port virtuel en option apres essai). Huit questions a choix pour Fx.
- Relecture par un second agent : corrige l'etat des pistes (le chef joue deja un role, 2N et non 2N + 1), l'ordre
  des etapes aligne sur la question 4, le sort du parametre `style`, la tension avec "graine mappable" nommee
  (question 8), le cout de la boucle (couples de depart), le compte double en quatre sons, la liste integree au
  lieu d'un menu, le rejet borne.

## Retours de Fx sur le 0.0.5 (2026-12-02), version 0.0.6

- Note seule : `portee::voixSous` / `boiteTete` (meme geometrie que le dessin), `Cycle::xAccord` partage par le dessin
  et le clic ; `PluginProcessor::ecouterNote` (la demande d'ecoute porte un masque de voix).
- Selecteur : `preselectionner` (on entend, cadre clair), `valider` ("Fixer", Entree, double-clic par un
  `MouseListener` sur chaque bouton). Apres une saisie, le selecteur se refait a jour plus tard sur le fil de message
  (`callAsync`) : le clic vient peut-etre d'un bouton que la remise a jour detruit.
- Retours notes dans `DECISIONS.md` ; Surprise, styles et graine attendent le cadrage C et les reponses de Fx.
- Relecture par un second agent : corrige le double-clic sur l'accord fixe qui le liberait puis le refixait, le
  double-clic qui imposait un accord grise, le double-clic qui imposait le texte tape, Entree qui rejouait l'accord au
  lieu de fixer (le bouton prenait le focus clavier), la preselection gardee quand les suggestions la grisent, les
  info-bulles "Clic : fixe la case". Test ajoute (clic puis Entree).
## Etape D : strumming (2026-12-02), version 0.0.7

- Moteur 0.7.0 : `compost/motifs.h` (`compiler`, `rythmer`, `plaque`), section `motifs` de la base (lecteur dans
  `savoir.cpp`, 64 attaques au plus par motif), 26 motifs dans `savoir/motifs/jeux.json` et trois regles dans
  `savoir/regles/motifs.json`. `harmonie.motif` dans la recette : sans motif ou avec le plaque, l'export MIDI est le
  meme a l'octet (les cinq references inchangees, seule la ligne de version des rapports monte).
- Plugin : `duree_accord` et `motif` (nouveaux identifiants, ranges dans les emplacements) ; `rythme` reste declare et
  muet ; etat version 4 (un etat 3 converti dans les parametres et chaque emplacement). La table porte les frappes du
  motif (64 au plus, taille fixe) ; la lecture avance d'evenement en evenement (fins de notes, frappes, cases), une
  nouvelle table entre a un debut de mesure et retrouve sa case sur la nouvelle grille. Les clips passent par
  `notesDuRole` (donc `rythmer`) : un test compare la lecture et le clip sur 13 motifs et durees, a un echantillon pres.
- Piege : GCC 13 refuse `Table t = {}` quand un membre par defaut d'une structure imbriquee vaut une constante d'un
  autre espace de noms (`compost::forceAttaque`) ; litteral 85 et `static_assert`.
- Relecture par un second agent (simulateur hors depot, 124 800 cas) : lecture = `rythmer` hors unisson ; corrige
  l'unisson en notes communes tenues (le clip rejouait une note que la lecture tenait), table abimee bornee (aucune
  boucle sans fin), garde sur la boucle d'entree de case, plafond de 64 attaques verifie a la lecture de la base.
  Restent, notes : entree en milieu de case (depart, saut) qui reunit les frappes encore sonores en une attaque ;
  position juste sous une frontiere de case (deja la avant).
- Rendus : `compost` sur une recette par motif (la eolien, 110 a la noire), son de synthese simple, sec et traite
  (reverberation et saturation douce), envoyes a Fx.

## Etape E : motifs par familles (2026-12-02), version 0.0.8

- Reponses de Fx au cadrage C ecrites dans `DECISIONS.md` (1a, 2a, 3a, 4a, 5 conforme, 6a, 7c, 8 "ses accords") ;
  suppositions tranchees retirees de FICHE, PALIER-2, CADRAGE-CATALOGUE ; `motif-notes-communes` signee Fx.
- Recherche par trois agents en parallele (pages ouvertes, une phrase de preuve par motif). Retenus : folk (Wikipedia
  Strum, grille lue), boom-chicka, train beat (deduit), stab house (deduit des etapes MusicRadar), dembow (Orphiq,
  lu), cumbia (Music Will, lu), tumbao (Soundbrenner), montuno (squelette deduit de Wikipedia Guajeo), rumba flamenca
  (Berklee, deduit), cloche standard (Wikipedia Bell pattern, lu), ternaire lent, valse jazz (jazzguitar.be), polka.
  Ecartes : Bo Diddley (= clave son 3-2), second line (tresillo en doubles), partido-alto (sources en desaccord,
  partitions en image), highlife, soca, anticipation pop (l'accord pousse est celui d'apres). Les partitions de
  Wikipedia etaient desactivees ce jour-la : seules les grilles ecrites en texte sont "lues".
- Moteur 0.8.0 : champ `groupe` d'un motif (une notice `groupe-motif-...` de la base, verifiee a la lecture),
  `compost::attaquesParMesure`. Plugin : `ordreDesMotifs` (groupes dans l'ordre de la base, densite croissante,
  filet "Autres" pour un motif sans groupe), menu Motif par `ParameterAttachment` comme la Gamme (id = rang + 1).
- Ternaires 12/8 ecrits en 4/4 sur 12 pas : un motif en "12/8" dure 6 noires, il serait coupe dans un Set en 4/4.
- Build local : 2 coeurs et 7 Go, `-j3` ou `-j4` tient, `-j16` tue le compilateur.
- Relecture par un second agent : densite ramenee a une mesure de 4/4 (la bossa et la polka en 2/4 passaient pour
  deux fois moins denses), titres du stab house et du montuno alignes sur leur grille, source des groupes "proposition
  de Claude" et non "choix Fx", attache du menu declaree apres le menu. Note : les automations Live sur Motif d'un Set
  0.0.7 se decalent (valeur de 0 a 1 sur une liste allongee) ; l'etat et les emplacements, eux, gardent le motif.

## Etape F : catalogue dans le moteur (2026-12-02), version 0.0.9

- Moteur 0.9.0 : `catalogue` et `tirerQueue` dans `progression.h` / `progression.cpp` (memes contraintes et meme
  preparation que le generateur), `Usage::catalogue = 2` dans `hasard.h`, `demandeDe` dans `recette.h` (la demande
  d'une section, partagee par `composer` et la ligne de commande). Regles `catalogue-k-meilleures` et `catalogue-queue`
  (test `catalogue`, `tests/catalogue_tests.cpp`), `mcp-catalogue` (test `outil_mcp`).
- Methode : pas de liste de K par etat (cout estime du cadrage : 300 millions d'operations), mais une recherche du
  meilleur d'abord : chaque debut de progression vaut ce qu'il a deja plus le maximum exact de sa fin (la
  programmation dynamique de Surprise 0, une table par couple de depart en boucle). Les progressions completes sortent
  dans l'ordre ; environ K x cases x accords debuts gardes. Nombre de progressions permises : la meme somme avec
  chaque poids a 1 (b = 0).
- Temps mesures ici (Linux du depot, 2 coeurs, Release), 8 cases en quatre sons, K = 500 : ionien 30 ms (116 532 962
  progressions permises, masse couverte 51,7 %), fx-mineur-plus 200 ms (masse 53,1 %), ionien avec sept emprunts
  133 ms ; 16 cases en quatre sons 74 ms ; un tirage dans la queue 3 a 180 ms. Pas mesure sur M2 (session dans le
  nuage) : le test echoue au-dela de 2 secondes, Windows le passe a chaque PR.
- Verifie : 4 cases en triades, en boucle (186) et jouee une fois (216) = tri de l'enumeration complete par
  `progression()` imposee ; chaque K de 1 a 250 donne le debut de la liste complete ; meme demande, meme liste (graine
  et Surprise sans effet) ; liste et tirage de fx-mineur-plus releves en hexadecimal (Linux = Windows a chaque PR) ;
  recettes de reference : MIDI et MusicXML identiques a l'octet, seule la ligne de version des rapports monte.
- Relecture par un second agent (enumeration complete sur 29 demandes : boucle, lineaire, n = 1 et 2, cases tenues,
  accord impose hors du mode, emprunts, quatre sons ; 3000 tirages de queue) : corrige la memoire de la recherche
  (chaque debut copiait toute sa suite ; 128 cases a K = 10 000 faisaient tomber le calcul : debuts en tableau
  parent-element, garde K x cases x accords), l'ordre des egalites (deux rotations d'une boucle differaient a l'arrondi :
  termes additionnes du plus petit au plus grand, et marge d'arrondi a la coupe en K), la masse au-dessus de 1 et les
  "-0.00 bits" d'une progression seule, le total calcule deux fois dans la queue, les options `--k`, `--section` et
  `--sortie` mal placees, un outil MCP borne a 500 lignes. Note : un nombre de progressions permises au-dela de 2^53
  est arrondi (affiche "environ").
- Build local : `-j2` (le build du plugin et celui du moteur en meme temps).

## Etape G : rang, Nouvelle et la liste (2026-12-02), version 0.0.10

- Moteur 0.10.0 : `choisirAuRang` dans `progression.h` (regle `catalogue-rang`, test `catalogue`) : la liste mise bout a
  bout en segments de longueur la part ; sans tirage, le segment qui contient la position ; avec tirage, une position a
  egalite dans plus ou moins 5 % (`Usage::rang = 3`), la queue par `tirerQueue`. Recettes de reference : MIDI et
  MusicXML identiques a l'octet, seule la ligne de version des rapports monte.
- Plugin : parametre `rang` (0 a 1, pas de 1e-5, defaut 0,5, affiche en %) ; `surprise` muet (libelle "ancien, muet").
  `Choix` (accords + `Contexte` : gamme, style, sons, longueur, cases fixees, rang, graine) dans le processeur, l'etat
  (version 5, enfant CHOIX : `choix` 0 rien, 1 accords, 2 a recalculer ; `x0` a `x7`) et chaque emplacement (memes
  attributs). Le contexte n'est pas ecrit : relu, il est celui des reglages relus ; a la sauvegarde, un choix qui ne
  vaut plus pour les reglages n'est pas ecrit.
- Fil du chef : choix valide, il compose tout de suite puis calcule la liste ; sinon la liste (cache par demande),
  `choisirProgression` (heritage : surprise et graine ; pas de liste : generateur a 0,5 ; sinon `choisirAuRang`), puis
  `retenirChoix` chez le processeur, refuse si le choix ou les reglages ont bouge, ou pendant un chargement d'etat ou
  un rappel d'emplacement : rien n'est publie, la boucle relit (une progression de passage ne s'entend pas). L'interface
  ecrit toujours apres ses parametres (choix dans la liste : le curseur d'abord ; emplacement : les reglages d'abord) :
  son choix l'emporte.
- Interface : `ListeProgressions` (ListBox habillee `droz::ui`) a droite du cycle, un tiers de la largeur (280 a 380
  pixels) ; liste copiee du chef (`Chef::liste`, `ListeVue`), relevee 10 fois par seconde ; refuse de choisir ou de
  faire entendre une ligne d'une liste perimee (reglages changes, liste pas encore recalculee). Ecoute d'une ligne :
  `ecouterProgression`, une suite d'accords dans la demande d'ecoute (taille fixe), enchainee sur le fil audio.
- Captures : `compost-rang.png` (960 x 720, ligne 12 choisie, ligne 15 preselectionnee) et `compost-rang-min.png` (760
  x 640, fx-mineur-plus en quatre sons, 8 cases, 53 % du style montre sur 3 657 142 860 permises).
- Relecture par un second agent (sondes sur 1750 reglages) : corrige le catalogue refuse qui laissait le chef muet
  (200 cas : styles sans table en quatre sons sur 7 ou 8 cases ; repli sur le generateur), fixer une case a l'accord
  joue qui changeait les autres, une progression de passage publiee quand l'enregistrement etait refuse, le choix ou
  l'ecoute dans une liste perimee, la ligne jouee reperee dans une liste d'autres reglages, la selection perdue au
  changement d'ecriture, le texte d'un pupitre, la precision du curseur (millieme : les lignes rares ne se
  retrouvaient pas), la liste calculee avant de composer quand le choix vaut. Notes : la graine ne revient a 0 qu'au
  glisser du curseur ; taper "0,5" dans la boite du rang donne 0,5 % (la valeur est en %) ; une attaque d'ecoute peut
  tomber un echantillon tot en fin de bloc.
- pluginval niveau 5 : passe (Linux, local).
- Build local : dependances X11 et ALSA de `compilation.yml` a installer dans une session neuve.

## Etape H : tables par style (2026-12-02), version 0.0.11

- Donnees : `outils/donnees/choco.py` compte ChoCo 1.0.0 (Zenodo 7706751, archive de 467 Mo, sha256 dans
  `sources.json`, licence lue dans `LICENSE.md` de l'archive : CC BY 4.0 sauf Chordify, Mozart et JAAH en NC-SA). Six
  tables : jazz (12 716 grilles : iReal Pro et Jazz Corpus), blues (426), latin et bresil (2 951), folk et country
  (3 558 : Nottingham et iReal Pro), soul et funk (1 131), classique (313 : When in Rome et Winterreise). Exclus :
  Band-in-a-Box et Real Book (redistribution), Weimar (ODbL), Wikifonia, les parts NC de ChoCo, et dans When in Rome
  les analyses reprises d'ABC (NC-SA), BPS et TAVERN (relecture : elles y etaient d'abord). Genre iReal Pro -> style :
  `style_ireal`, ordre de priorite ecrit dans le script. Grilles de plus de 1000 accords sautees (22, repetitions mal
  developpees : une seule faisait 12 % de la table jazz), exercices ecartes par l'artiste. Meme archive, memes fichiers
  a l'octet (deux passes comparees). Tables : 7 Mo de plus dans le plugin (jazz 3,3 Mo) ; chargement et pluginval
  inchanges a l'oeil (pluginval niveau 5 en 1 s).
- Moteur 0.11.0 : `Modele::melange` (regle `style-ponderation`) : moyenne pesee des distributions des styles sur un
  alphabet commun ; une seule part non nulle = `Modele::depuis` exactement (pop rock pese seul = tables d'avant, teste
  au bit pres sur progression et catalogue). `Demande::styles`, champ `style` des profils (sept styles : `rock-pop-folk`
  "Pop rock" et six `style-...`), recette `styles`, `scoresStyle` et `filtrerStyle` (regles `style-score` et
  `style-filtre`, test `styles`). Rapport : poids et scores de chaque section ; `compost catalogue` : les deux styles
  de chaque ligne, option `--filtre <profil>`. Recettes de reference : MIDI et MusicXML identiques a l'octet, les
  rapports gagnent la ligne des styles.
- Plugin : sept parametres `poids_...` (0 a 1, pop rock 1 par defaut), `style` muet (libelle "ancien, muet"), etat
  version 6 (un etat 5 : la famille devient des poids, la progression choisie reste ; un etat 4 se recalcule avec le
  profil de son "style" d'alors, `Reglages::styleAncien`), poids dans les emplacements (rangs 11 a 17). Contexte d'un
  choix : les poids en proportions (pop rock a 50 % ou 100 % : meme choix). Interface : menus Style et Un peu de (35 %)
  a la place du menu Style ; liste notee (scores dans `ListeVue`, calcules par le fil du chef), etiquette "Jazz 2,6" ;
  filtre par style sous la liste (propre a l'instance, etat "filtre_style"), info-bulle avec les sept scores.
- Constate : le score compare des modeles de tailles differentes. Les petits corpus (blues) ont un modele plus plat et
  sortent devant sur des progressions peu vues partout ; des boucles tres pop (I V vi IV) sortent sous 1 en pop rock
  parce que le pop rock mesure en a beaucoup d'autres. A ecouter ; piste : calibrer par style (rang de la progression
  dans le catalogue de chaque style plutot que sa probabilite).
- Relecture par un second agent : corrige les analyses NC de When in Rome, les cases imposees qui comptaient dans les
  scores (une case fixee faisait sortir un style a 7), un profil sans style accepte en ponderation, le choix perdu au
  moindre mouvement d'un poids qui ne change pas le melange, l'ancien Jazz/Funk/Hip-hop converti a 100 % + 100 %
  (montre "un peu de" a tort ; maintenant 100 % + 35 %), le filtre sans scores muet, le test d'etat reste en version 5.
- Tests locaux : moteur (ctest 5 sur 5), plugin (ctest 8 sur 8, `compost_routage` avec `stylesH`), pluginval niveau 5
  passe (Linux). Capture `compost-styles.png` (jazz et un peu de latin, filtre Jazz, 312 lignes sur 500).
- Reste : Chordonomicon (electro, hip-hop, reggae, metal) en comptages agreges tant que Compost est gratuit
  (DECISIONS, reponse 3) ; familles de fonctions (etape I).

## Etape I : familles de fonctions (2026-12-02), version 0.0.12

- Sources lues le 2026-12-02 (par un agent, WebFetch) : Wikipedia EN (Cadence, Plagal cadence, Andalusian cadence,
  ii-V-I, '50s progression, I-V-vi-IV, Secondary chord, Borrowed chord, Sequence, Turnaround, Backdoor progression),
  Wikipedia FR (Cadence harmonique, Cellule-anatole, Anatole), Open Music Theory (four-chord schemas, modal schemas,
  blues-based schemas, intro to pop schemas, modal mixture, tonicization, ii-V-I, diatonic sequences), Biamonte 2010,
  Temperley 2011. Page Wikipedia "I-vi-ii-V" refusee par la session : lue sur le miroir Wikiwand (Circle progression).
  Aucune page francaise ne dit "cadence anatole" : le terme est "anatole" ou "cellule-anatole".
- Moteur 0.12.0 : `familles.h` / `familles.cpp` (`famillesDe`, `filtrerFamille`, `nomsFamilles`, `familleDe`), 17
  familles dans l'ordre d'affichage (schemas nommes, cadences, procedes), un masque de bits par progression. Les
  intervalles (tierces, quintes, septiemes, degres) viennent du systeme, rien en dur. Regles `famille-lecture`, une par
  famille, `famille-filtre` (test `familles`, `tests/familles_tests.cpp`). Fichier `regles/familles-fonctions.json` :
  `familles.json` existait deja dans `profils/` et `juce_add_binary_data` refuse deux fichiers du meme nom.
- Ligne de commande : familles entre crochets en fin de ligne, `--famille <id>` (avec ou sans "famille-") ; outil MCP
  `catalogue_progressions(famille=...)`. Recettes de reference : MIDI et MusicXML identiques a l'octet, seule la ligne
  de version des rapports monte.
- Plugin : `LigneListe::familles` (calcule sur le fil du chef avec la liste, `noterFamilles`), `ListeVue::familles`,
  second menu sous la liste ("Toutes les familles"), filtres combines, etat "filtre_famille" (identifiant de regle,
  facultatif, pas de changement de version d'etat). Lignes sur deux rangs (32 pixels). L'info-bulle du filtre par style
  promettait "Double-clic : tous" sans que ce soit fait : corrigee en "Par defaut : tous".
- Relecture par un second agent (sondes sur 7 modes, triades et quatre sons, boucle et jouee une fois ; plugin et ligne
  de commande donnent les memes familles) : corrige tout accord applique compte V/x (ii/V, IV/IV), V/V non reconnu en
  mineur naturel et mixolydien, le filtre enregistre par son rang (maintenant par identifiant), la demi-cadence lue
  apres la fusion d'une boucle qui finit sur son premier accord, la navette sur un simple renversement, V7/IV lu comme
  tonique. Laisse et note : cadence parfaite au sens large (renomme "Cadence parfaite (authentique)"), cycle des quintes
  par la reprise en boucle, andalouse pas cherchee en majeur relatif, V/x possibles hors du majeur (eolien IV bVII).
- Tests locaux : moteur (ctest 8 sur 8 avec le plugin), `compost_mcp` 28 essais, pluginval niveau 5 passe (Linux).
  Captures `compost-familles.png` (filtre ii V I, 52 lignes sur 500, jazz et un peu de latin) et
  `compost-familles-liste.png`.
- Suite : etape J, les pistes (cadrage, etape 6).

## Etape J : les pistes (2026-12-02), version 0.0.13

Cadrage du catalogue, section 6 et etape 6 ; reponse 7c de Fx ("essayer d'abord le port virtuel") ; retour d'ecoute 1
(deux pistes par role).

- Essai sur la machine Windows de Fx : fait le 2026-12-03 (voir "Essai du 2026-12-03" plus bas). Le port n'a pas ete
  essaye : aucun bouclage sur le M2, et Fx ne veut pas dependre d'un port externe. Essaye a la place : rack natif
  (impossible) et device Max for Live qui heberge Compost (marche).
- Ce qui est fait sans l'essai, parce que l'essai en a besoin : l'option "port MIDI virtuel" (reglage `port_virtuel`,
  nouveau, coupe par defaut ; le port choisi par son nom, `port_nom` dans l'etat). Live fusionne les canaux en routage
  interne et force un canal en sortie vers un port : seul Compost peut envoyer chaque role sur son canal a un port.
  `src/PortVirtuel.h/.cpp` : le fil audio recopie sa sortie MIDI dans une file sans verrou (4095 evenements, file
  pleine = perdus et comptes) ; un fil a part ouvre le port (jamais le fil audio), envoie chaque evenement a sa date
  (horloge du bloc + decalage, a la milliseconde), eteint les notes allumees quand on coupe, change de port ou ferme ;
  port absent : reessai toutes les deux secondes, le pied le dit. Rien d'ouvert sans port choisi. Menu "Port MIDI"
  dans le cadre secondaire, a cote de Notes communes.
- Limites connues (cadrage, option D) : retard non compense par Live ; l'export hors temps reel ne passe pas par le
  port (geler ou exporter : passer par les clips glisses) ; JUCE ne cree pas de port sous Windows, le bouclage doit
  exister avant ; "cable MIDI virtuel obligatoire" est dans "A ne pas refaire" : l'option reste une option.

- Relecture par un second agent : corrige l'export hors temps reel qui serait parti en rafale sur le port
  (`isNonRealtime`), une file pleine qui pouvait perdre un note-off (255 places gardees aux note-off ; une perte quand
  meme : tout eteindre), la coupure qui attendait le fil audio (le reglage passe par la minuterie, `suivre`), le menu
  qui affichait "Coupe" option allumee sans port (article "Allume, aucun port choisi"), le fil d'envoi reveille 1000
  fois par seconde au repos (200 ms au repos, priorite haute), l'enumeration des ports toutes les deux secondes (a
  l'ouverture du menu seulement). Laisse et note : un port qui disparait une fois ouvert n'est pas detecte ; deux
  instances sur le meme port melangent leurs canaux ; sous Windows, l'attente d'une milliseconde du fil d'envoi depend
  de la resolution du minuteur du systeme (jusqu'a environ 15 ms) : c'est ce que l'essai doit mesurer.
- Tests locaux (Linux) : `compost_routage` 0 echec (11 essais "port", dont aucune allocation dans processBlock option
  allumee, etat garde, etat ancien, file pleine, export) ; ctest 8 sur 8 ; pluginval niveau 5 passe. Bout a bout non
  teste ici (pas de port virtuel ALSA dans la machine de travail). Capture `compost-port.png`.

### Protocole de l'essai du port (Windows, Live 12), environ 20 minutes

1. [x] Installer Compost 0.0.13 depuis le Droz Software Center, rescanner les plug-ins dans Live. (2026-12-03 : le
   centre ne proposait la mise a jour qu'apres un redemarrage ; Live a relu le plugin seul au lancement.)
2. Windows MIDI Services : ouvrir l'application des reglages MIDI de Windows et relever le nom des bouclages
   disponibles (une paire A et B est annoncee par defaut ; en creer une sinon). Noter le nom exact vu dans Live.
3. Live > Preferences > Link, Tempo et MIDI : le bouclage en entree, "Piste" active ; en sortie, tout coupe (Compost
   envoie lui-meme, Live ne doit rien y renvoyer).
4. Piste 1 : Compost, Mode Chef, Sortie "Les quatre voix", Temoin a 0. Cadre du bas, menu "Port MIDI" : choisir le
   bouclage. Le pied doit dire "port MIDI ouvert".
   - [-] Le bouclage est-il dans le menu ? Le pied dit-il "ouvert" ?
5. Piste 2 : un synthe, "MIDI From" = le bouclage, canal 1, Monitor In. Piste 3 : un autre synthe, canal 2.
   - [-] La piste 2 joue-t-elle la basse seule, la piste 3 les accords seuls ?
   - [-] Arret, boucle de 2 mesures, saut, changement de tempo : une note reste-t-elle pendue ?
   - [-] Couper le menu (Coupe) en pleine lecture : tout s'eteint-il ?
6. Latence : sur la piste 2, enregistrer 4 mesures a 120 BPM ; dans le clip, lire l'ecart entre la premiere note et
   le debut de la mesure (zoom maximal, ou consolider et regarder la position). Refaire avec un tampon audio de 128 puis
   512 echantillons. Comparer a l'oreille avec la piste 1 (Temoin a 50 %).
   - [-] Ecart mesure (ms) a 128 et a 512 :
   - [-] Audible avec une batterie de Live ?
7. Enregistrer le Set, fermer Live, rouvrir : le port est-il repris (menu et pied) ?
8. A noter ici, puis decider avec Fx : garder l'option (et la passer a la table role vers canal), ou la retirer.

   [-] = pas fait le 2026-12-03 : aucun bouclage MIDI sur le M2 (Windows ne voit que AIO Midi et FLX4-4D, outil de
   reglages de Windows MIDI Services absent), et Fx prefere une architecture sans port externe. A refaire seulement si
   l'option port est gardee.

### Option C : un Set modele en groupes (marche a suivre, a faire avec Fx)

Pas de fichier `.als` dans le depot : un Set ecrit sans Live pour le verifier risque de ne pas s'ouvrir. A faire dans
Live 12 en cinq minutes, puis garder comme modele :

1. Piste A : Compost, Mode Chef, Role Accords. Piste B : le son des accords, "MIDI From" = piste A puis "Compost"
   (pas "Post FX"), Monitor In.
2. Piste C : Compost, Mode Pupitre, Role Basse. Piste D : le son de la basse, "MIDI From" = piste C puis "Compost",
   Monitor In.
3. Selectionner A et B, Ctrl+G (grouper), renommer le groupe "Accords", le replier. Pareil pour C et D : "Basse".
   Chaque role tient sur une ligne ; le mixage se fait sur le groupe.
4. Fichier > Enregistrer le Set comme modele (Live 11 et plus ; sinon l'enregistrer dans la bibliotheque) sous
   "Compost deux roles".
   - [ ] Le modele s'ouvre-t-il avec une ligne par role (groupes replies), et les deux sons jouent-ils ?

   - [x] Fait le 2026-12-03, mais avec le device Max for Live a la place de "MIDI From" (voir ci-dessous) : modele
     "Compost deux roles" dans User Library/Templates, deux pistes (Accords, Basse), chacune [Compost dans Max] puis
     Operator. Rouvert : une ligne par role, les deux jouent. Pas besoin de groupe : chaque role tient deja sur une piste.

### Essai du 2026-12-03 (M2, Windows, Live 12.4.16 Suite, Compost 0.0.13)

Question de Fx : un synthe peut ecouter plusieurs pistes, mais Compost ne peut pas envoyer sur plusieurs ; il ne veut
pas dependre d'un port externe. Choix : pupitres + groupes, et si possible un rack natif ou un patch Max ; le port
seulement si les deux sont impossibles.

- Rack natif : impossible. Une chaine Live ne tient qu'un instrument : charger Operator apres Compost remplace Compost
  (verifie). Compost est un instrument (seul moyen d'avoir sa sortie MIDI dans Live), donc pas de Compost puis synthe
  dans une meme chaine. Deux chaines en parallele ne se passent pas le MIDI.
- Patch Max : marche. Device MIDI Max for Live `m4l/` : `vst~ 2 2 Compost @prefer VST3`, sa sortie MIDI (4e sortie,
  index 4) vers `midiout`. Le synthe se place apres le device, sur la meme piste. Resultats :
  - Max for Live tourne dans le processus de Live (pas de Max.exe ; Compost.vst3 charge par Live) : les instances
    hebergees partagent l'etat comme les autres. Le pied du second Compost disait "2 chefs", puis "Pupitre : suit le
    chef" une fois passe en Pupitre.
  - Tempo et transport de Live suivis (120 BPM affiches, Compost joue a la lecture, se tait a l'arret).
  - Roles separes : 4 mesures enregistrees depuis chaque piste ("MIDI From" = la piste, Post FX). Piste Basse :
    seulement La1 et Sol1 (45, 43), 4 notes. Piste Accords : seulement les accords (60 64 72, 59 67 74), 12 notes.
  - Retard : premiere note a 0,0015 temps du debut de mesure a 120 BPM, soit 0,75 ms (tampon audio du moment, non
    releve ; 128 et 512 pas mesures, le retard est deja sous la milliseconde). C'est le chemin interne de Live, pas un
    port.
  - Notes pendues : aucune a l'arret, en boucle de 2 mesures, au changement de tempo (120 vers 143) ni au saut dans la
    boucle (niveau de piste a 0 apres l'arret).
  - Etat : `vst~` range l'etat complet de Compost dans le Set (bloc "C74Snapshot", embed 1). Set enregistre, rouvert :
    Mode Pupitre, Role Basse et la progression du chef sont revenus.
  - Pas essaye : export audio (Ctrl+Maj+R) et gel de piste avec Compost dans Max ; Live sans Suite (Max for Live est
    dans Suite seulement, ou en option sur Standard) ; Mac.
  - Le device est un essai : la fenetre de Compost s'ouvre par le message "open", Mode et Role se reglent dans Compost.
- Decision de Fx (2026-12-03) : on garde les trois, device Max, groupes replies et option port (`DECISIONS.md`,
  "Pistes"). Suite : `paliers/CADRAGE-PISTES.md`. Le code 0.0.13 est inchange.
- 2026-12-03, nuit : device propre `m4l/Compost.amxd` (remplace le device d'essai). Face : Mode, Role (`live.menu`,
  automatisables), bouton Ouvrir. `vst~` regle le parametre n par la liste "n valeur" (n a partir de 1, valeur 0..1) :
  1 = mode, 2 = role. Piege vu : un `live.menu` n'envoie rien tant que sa valeur ne change pas ; le Role par defaut
  (Basse) n'arrivait jamais a Compost, reste en Accords. Parade : `live.thisdevice` relance les deux menus au
  chargement. Verifie sur le M2 (roles separes, modele rouvert). Pas encore : export audio, gel, Mac.

## Etape K1 : deux familles de plus (2026-12-03), version 0.1.0

Restes de l'etape I (NOTES, "Laisse et note") : andalouse pas cherchee en majeur relatif ; cadence phrygienne
(cadrage du catalogue, section 4, "iv6 V en mineur"). Etape K demandee par Fx le 2026-12-03 ("Etape suivante (K)").

- Sources lues le 2026-12-03 : Wikipedia EN, Cadence (la demi-cadence phrygienne y est "a half cadence iv6-V in
  minor", basse du sixieme degre au cinquieme par demi-ton, souvent precedee de v) ; Wikipedia EN, Andalusian cadence :
  la version en ligne ne parle plus que de i bVII bVI V (eolien) et iv III II I (phrygien) ; une ancienne version,
  lue sur une copie IPFS (https://bafybeiemxf5abjwjbikoz4mc3a3dla6ual3jsgpdr4cjr3oz3evfyavhwq.ipfs.4everland.io/wiki/Andalusian_cadence.html),
  ecrit "vi - V - IV - III with respect to a major key". Moore, "The Flamenco Key" (https://pages.ucsd.edu/~moore/solbul.pdf) :
  meme descente notee iv III II I en mode de mi.
- Moteur 0.13.0 : `famille-andalouse` reconnait aussi vi V IV III (III majeur) ; nouvelle famille
  `famille-cadence-phrygienne` (rang apres la demi-cadence, 18 familles) : mode a tierce mineure, la suite finit sur V,
  l'accord d'avant est iv (etat fondamental ou premier renversement ; un iv en quarte et sixte ne compte pas).
  SUPPOSE : le renversement n'est verifie que s'il est ecrit, parce que les progressions du catalogue sont a l'etat
  fondamental et que la basse se choisit a la conduite des voix. Regles et sources dans
  `savoir/regles/familles-fonctions.json`, exemples positifs et negatifs dans `moteur/tests/familles_tests.cpp`.
- Plugin : rien a changer dans le code. Le menu des familles et la ligne de la liste lisent `compost::familles()` ;
  le filtre est garde par identifiant, une famille inseree ne decale pas un filtre enregistre.
- Recettes de reference : seule la ligne de version des rapports monte (0.12.0 vers 0.13.0).
- Relecture par un second agent : corrige l'accord d'avant la fin lu sur la premiere case d'un bloc tenu (i iv iv64 V
  etait reconnu), V puis V7 a la fin qui masquaient le iv, l'andalouse en majeur relatif acceptee en mode mineur, la
  description de l'outil MCP et la regle `famille-lecture`. Tests ajoutes (mineur harmonique, fx-mineur-plus, iv
  emprunte en majeur). Laisse et note : en boucle, i iv V compte phrygienne meme si la reprise ramene V sur i (meme
  convention que la demi-cadence : la derniere case avant la fusion).
- Version 0.1.0 : Fx a choisi le 2026-12-03 de clore le palier 2 maintenant ("Maintenant"), son ecoute du modele
  "Compost deux roles" viendra en 0.1.x.
- Tests locaux : moteur ctest 5 sur 5 (Linux).
- Suite : K2, tables Chordonomicon (autre branche) ; puis palier 3 (melodie, basse et arpeges lies aux accords).

## Etape K2 : Chordonomicon (2026-12-03), version 0.1.1

Cinq styles de plus, tires de Chordonomicon en comptages agreges : Electro, Hip-hop, Reggae, Metal, Punk. Decision de
Fx : Chordonomicon en comptages agreges tant que Compost est gratuit (`DECISIONS.md`, reponses au cadrage du catalogue,
3). Licence de la source : CC BY-NC 4.0, non commerciale.

Sources lues le 2026-12-03 :

- Fiche du jeu de donnees et API du Hub : https://huggingface.co/datasets/ailsntua/Chordonomicon (README, "license:
  cc-by-nc-4.0" ; commit f3a8b678bd65639c01caa342921733f1db01be23 ; fichier `chordonomicon_v2.csv`, 264 198 044
  octets, sha256 9d2f4ccd...9a8d, confirme par l'en-tete x-linked-etag du Hub).
- Article : https://arxiv.org/abs/2410.22046 et sa version 4 en PDF (https://arxiv.org/pdf/2410.22046v4) : source
  Ultimate Guitar, doublons fusionnes, accords identiques consecutifs fusionnes, "Each song's tonal key was excluded",
  genres par l'API Spotify, 12 genres principaux d'apres Musicmap ; l'article ne dit pas comment `main_genre` est
  calcule. L'API Spotify ne donne de genres qu'aux artistes : genre de l'artiste.
- Profils de Krumhansl et Kessler 1982 : valeurs relues sur https://music-computing.github.io/amads/_autosummary/amads.pitch.key.profiles.html
  (bibliotheque AMADS, qui cite Krumhansl et Kessler 1982).
- Pour le controle : McGill Billboard 2.0 et ChoCo 1.0.0, deja dans `outils/donnees/sources.json` (memes empreintes).

Ce qui a ete fait :

- `outils/donnees/chordonomicon.py` (essais, controler, faire ; detail dans `outils/donnees/LISEZMOI.md`) et
  l'entree `chordonomicon` de `sources.json`. Les donnees brutes restent hors du depot.
- Lecture : 56 qualites dans le fichier, 35 traduites en Harte (`no3d` = quinte a vide, `add13` = sixte), 21 laissees
  illisibles (moins de 0,03 % des accords). `Esus4` est mi sus4, pas mi diese.
- Tonalite estimee (la source n'en donne pas) par deux methodes qui doivent donner la meme tonique, chacune avec un
  ecart net : Krumhansl-Schmuckler sur les sons des accords et vraisemblance dans un modele de transitions entre triades
  appris sur la table du Rock Corpus. Une section qui sonne nettement mieux dans une autre tonique n'est pas comptee
  (modulation). Grilles ambigues ecartees.
- Essais avant le choix (scripts de travail hors depot) : Krumhansl-Schmuckler seul, 79 % de toniques justes sur
  Billboard, toutes grilles gardees ; profils de Temperley-Kostka-Payne et d'Albrecht-Shanahan, moins bons ;
  unigrammes de triades (Rock Corpus), 67 % ; transitions de triades, 77 % ; aucune methode seule ne depasse 80 % sans
  rien ecarter. L'accord des deux methodes plus les ecarts minimaux donne 97 % en ecartant environ la moitie.
- Fiabilite (`python -I chordonomicon.py controler <cache>`, seuils choisis sur Billboard pair) : Billboard impair
  97,5 % de toniques justes (53 % gardees) ; Isophonics 96,7 % ; Robbie Williams 97,3 % ; iReal Pro folk 93,2 %,
  blues 92,3 %, jazz 86,8 %, latin 86,9 %, soul et funk 88,7 %. Erreurs surtout a la quarte ou a la quinte.
- Tables (`faire`, 45 s, deux passes identiques a l'octet) : electro 1 001 grilles gardees sur 2 713 (37 %), hip-hop
  4 174 sur 10 875 (38 %), reggae 1 548 sur 3 777 (41 %), metal 4 328 sur 11 131 (39 %), punk 7 587 sur 15 871 (48 %),
  apres 855 doublons (meme morceau Spotify ou meme grille). Sections coupees pour modulation : 4 % (electro) a 10 %
  (metal). 2,4 Mo en tout dans le plugin. Seuil d'une table : 1 000 grilles gardees.
- Coup d'oeil sur les tables (triades, transitions les plus frequentes) : metal i-bVI, bVII-i, bVI-bVII-i ; hip-hop
  i-iv, i-bVI ; punk et reggae I-IV, V-I ; electro IV-I, vi-IV. Scores de style de vi IV I V : Electro 3,2, Hip-hop
  3,0, Metal 1,7 ; pop rock 0,16.
- Base : cinq tables (`savoir/base.json`), cinq profils `style-electro` ... `style-punk` (`savoir/profils/familles.json`,
  niveau P, licence CC BY-NC 4.0), notice (`savoir/tables/NOTICE.md`), `FORMAT.md`.
- Plugin : `nbStylesPeses` 7 -> 12 ; cinq reglages nouveaux, identifiants neufs (`poids_electro`, `poids_hip_hop`,
  `poids_reggae`, `poids_metal`, `poids_punk`), en fin de liste, ranges dans les emplacements (rangs 18 a 22) ; menus
  Style, Un peu de, filtre de la liste et info-bulles suivent. Ces cinq reglages sont declares apres `port_virtuel`,
  en fin de liste de l'hote : les rangs des 27 reglages d'avant ne bougent pas (le device Max designe Mode et Role par
  leur rang ; test `K2 : les cinq poids nouveaux en fin de liste`). Etat : version 6 inchangee ; un etat d'avant n'a pas
  ces poids, ils valent 0 (parametres et emplacements), le morceau ne change pas (test `K2 : un etat 0.0.13...`).
- Non change, voulu : un etat d'avant 0.0.11 "Jazz/Funk/Hip-hop" ou "Electro" garde sa conversion (Jazz et un peu de
  Soul ; Pop rock), pour sonner pareil. Le moteur ne change pas (0.13.0, celui de K1) ; seule la base change.

Decisions de Claude (SUPPOSE, a confirmer par Fx) :

- Punk ajoute aux quatre styles demandes : 16 066 grilles, aucun style de la base ne le couvre. Pop, rock, pop rock,
  alternative, country, soul et jazz de Chordonomicon ne sont pas pris : la base a deja ces styles (tables d'experts ou
  ChoCo). Options si Fx le veut : retirer Punk (un poids de moins), ou ajouter Alternative (47 252 grilles).
- Electro passe juste le seuil (1 001 grilles). Une grille de guitare d'Ultimate Guitar sur un morceau electro dit peu
  du morceau : a ecouter avant de s'y fier.
- Le genre est celui de l'artiste : un morceau acoustique d'un artiste de metal compte en metal.

Limites :

- Tonalite estimee : 3 a 13 % d'erreurs selon le repertoire controle ; dans les cinq styles, pas mesurable (aucun
  corpus annote). Grilles ambigues (modales, sans tierce, deux accords en boucle) sous-representees ; le modele de
  transitions vient du rock, ce qui pousse un peu vers des lectures "rock".
- Grilles d'amateurs (accords simplifies, capodastre), sans durees ; une partie souvent ecrite une fois pour plusieurs.
- Scores de style : la moyenne se fait maintenant sur douze styles, dont des styles proches du pop rock (punk, reggae)
  : les scores de toutes les progressions bougent, et "I vi IV V" sort plus haut en reggae (2,1) qu'en pop rock (1,8).
  Le test `I vi IV V` compare maintenant le pop rock aux seuls styles de ChoCo. Les rapports des recettes de
  reference gagnent cinq scores ; MIDI et MusicXML identiques a l'octet.
- Licence non commerciale : si Compost devient payant, retirer ces tables et ces styles (ou l'accord des auteurs).

Tests :

- `python -I tables.py essais` (avec ceux de `chordonomicon.py` : lecteur, sus, transposition dans les douze tons,
  relatifs ecartes, modulation coupee, comptage) ; ctest 8 sur 8 (moteur, plugin, donnees, MCP) ; `compost_routage`
  avec `stylesK2` (place des poids, chaque style compose, etat 0.0.13 relu, poids et filtre rendus par l'etat et les
  emplacements, liste notee en metal) ; pluginval niveau 5 passe (Linux, local).
- Capture `compost-styles-k2.png` (Metal et un peu de Punk, la eolien, filtre Metal : 51 lignes sur 186).
- A ecouter : `recettes/ecoute/k2-electro.mid`, `k2-hip-hop`, `k2-reggae`, `k2-metal`, `k2-punk` (dossier
  `recettes/ecoute/reference/`, une recette par style, deux sections de quatre accords) ; puis dans le plugin, Style =
  chaque nouveau style, curseur Commune -> Rare au milieu, Nouvelle quelques fois.

