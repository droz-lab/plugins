# Compost

Responsable : fx

## But

Generateur MIDI harmonique multipistes : la fonction harmonique comme moteur de plusieurs pistes coordonnees
(progressions, voix, melodie, rythme, forme), avec une critique d'ecriture qui explique ses remarques.
Projet de Fx, heberge au Droz Lab pour la methode, les sorties et la relecture a trois. Il ne depend d'aucun autre
plugin du depot et ne pose pas de brique commune pour l'instant.

Le nom n'est pas tranche (Compost, Conductor ou autre). `code` (Com1) et `cible` (Compost) sont figes a la 0.0.1.

## Paliers

| Palier | Contenu | Etat |
|---|---|---|
| 0. Cadrage | decisions, plugin d'essai de routage, fiche du palier 1 | fait le 2026-12-01 : la forme chef et pupitres tient dans Live |
| 1. Noyau harmonique | bibliotheque + ligne de commande, sans plugin (`paliers/PALIER-1.md`) | etapes 1 a 8 faites le 2026-12-01 (squelette ; hauteurs, gammes, modes, accords en degres ; tables de comptage ; accords sans tierce ; fonctions, profils, progressions, Surprise, hasard ; conduite des voix et critique ; recette, ligne de commande, exports MIDI et MusicXML ; serveur MCP et skill "theorie Fx" ; ecoute de dix progressions dans Live). Clos le 2026-12-01 |
| 2. Premier plugin 0.1 | chef et pupitre, progression, voicings, basse, glisser-deposer (`paliers/PALIER-2.md`) | cadre le 2026-12-01 ; etapes 1 et 2 faites le 2026-12-02 |
| 3. Basse, arpeges, melodie | lies aux accords (`paliers/PALIER-3.md`) | cadre le 2026-12-03 (etape L) ; M (moteur, 0.1.2), N (plugin, 0.1.3), O (moteur, 0.1.4) et P (plugin, 0.1.5) faites le 2026-12-03. Suite : chaine 4 (`paliers/CHAINE-4.md`) |
| 4. Forme et espace | gabarits de forme, modulation, tension, vues | - |
| 5. Critique et assistant | profils par traite, citations, serveur MCP complet | - |
| 6. Finitions | presets, OSC vers VJ et lumiere, micro-tonalite, autres systemes | - |

## Etat

- v0.0.1 (2026-12-01) : plugin d'essai de routage. Aucune theorie : progression fixe i, iv, V, i, quatre roles
  ecrits en dur (`src/Motifs.h`). Chef et pupitres partagent la tonique par une variable commune au processus.
  Sortie MIDI calee a la position de l'hote, note-off garanti (arret, saut, boucle, contournement).
  Temoin sonore interne, muet par defaut. Bouton qui depose un clip MIDI de 4 mesures par glisser-deposer.
- Tests : `compost_routage` (plugin entier) et tests communs.
- v0.0.2 (2026-12-01) : le clip depose porte son nom (role et tonique) au lieu de "Track 0".
- v0.0.3 (2026-12-02) : retouches apres l'ecoute du 0.1 (etape A de la chaine des retours, voir le journal).
- Essaye dans Live 12.4.16 le 2026-12-01 : voir "Ce que le palier 0 a appris".

## Decisions (Fx, 2026-12-01)

La liste complete, datee et sourcee, qui fait foi : `DECISIONS.md`. Resume :


- Forme dans Live : un chef et des pupitres, une instance par piste. Live seul pour l'instant (pas de Bitwig).
- Le moteur de theorie s'ecrit d'abord comme une bibliotheque C++ sans JUCE, ecoutee par des clips dans Live.
  Il vit dans `plugins/compost/moteur/`, pas dans `libs/` : pas de brique commune tant que le projet est personnel.
- Pas de mini-DAW ni d'editeur interne : le piano roll de Live suffit. Cible : des clips generes par piste, en
  Session ou en Arrangement, qui s'adaptent aux retouches faites a la main (conflits detectes, reparations proposees).
- Methode Droz : on garde les regles d'etat de l'art (temps reel, etat, tests, Verdict). La limite de reglages en
  facade n'est pas une contrainte de conception pour Compost. Plafond du depot porte a 8 (PR `commun:` 56).
- Trois niveaux de savoir affiches separement : prouve, convention, imaginaire personnel.
- Regles d'ecriture : separer ce qui vient de la perception (actif par defaut, debrayable) des conventions d'une
  tradition (profils nommes d'apres leur source).
- Assistant : critique deterministe + citations + Claude par MCP. Pas de modele local.
- Licence : gratuit avant tout. Retenu par Claude a la demande de Fx : moteur et recettes en MIT, donnees en CC BY
  (tables issues de sources a partage a l'identique dans des fichiers separes, avec leur notice), plugin en AGPLv3
  (JUCE gratuit). La licence du depot reste a trancher a trois (docs/METHODE.md, 5.10).
- Styles : quatre familles (classique et savante, rock pop folk, jazz funk hip-hop, electro) et un profil
  personnalise. Mode de creation du profil personnalise a determiner : pas un entretien.
- Mode `fx-mineur-plus` confirme : mineur naturel + sensible.
- Chiffrage des accords : classique par defaut, lu dans le mode (VII = sol majeur en la mineur, I7 = do mi sol si en
  do) ; reglage d'affichage classique / moderne depuis la 0.0.3.
- Les accords sans tierce entrent dans le vocabulaire (quinte a vide, sus4, sus2, 7sus4).
- Nombre de voix elastique selon le morceau, propose par Compost avec sa raison.
- Voulu : composer hors du DAW dans un outil relie a Compost, rendu de partition complet, composition en notation.
  Cadre le 2026-12-02 dans `paliers/CADRAGE-PARTITION.md`, cinq questions a trancher par Fx.
- Mode jam : hors de Compost (projet Maraboulegue), qui pourra s'appuyer sur le meme moteur.

## Ce que le palier 0 a appris

Essai du 2026-12-01 sur le poste de Fx : Ableton Live 12.4.16, Windows, Compost 0.0.1. Constate par Fx a l'ecran et
par Claude en relisant des clips enregistres dans Live.

| Question | Reponse |
|---|---|
| Le plugin se charge, joue, se restaure avec le Set | Oui |
| La sortie MIDI apparait dans "MIDI From" | Oui : piste Compost, puis "Compost" dans la seconde liste |
| Un synthe d'une autre piste joue les notes en direct | Oui, des que la seconde liste est sur "Compost". Sur "Post FX" (le choix par defaut) : rien n'arrive, sans message |
| Precision des notes | Au plus un echantillon apres la grille (releve dans le clip enregistre, 144 BPM, 44,1 kHz, tampon de 32) |
| "Tous les roles" sur une seule piste | Les quatre roles arrivent melanges, canaux fusionnes. Deux roles sur la meme note au meme instant : Live n'en garde qu'une (3 notes de melodie perdues par mesure) |
| Chef et pupitre partagent leur etat | Oui : le pupitre joue la tonique du chef, et suit un changement de tonique a la double croche suivante |
| Glisser-deposer vers la Session | Oui : clip de 4 mesures, notes justes. Le clip s'appelait "Track 0" (corrige en 0.0.2) |

Conclusion : la forme "un chef et des pupitres, une instance par piste" tient dans Live. Une instance qui sort
plusieurs roles ne sert a rien dans Live.

Pas encore essaye : glisser-deposer vers l'Arrangement, geler ou exporter une piste pupitre seule, plus de trois
instances, beta de Live 13, reouverture du Set avec verification que le chef revoit ses pupitres.

Incident : Live a plante (violation d'acces) pendant un script de pilotage (AbletonLiveMCP) qui creait une piste MIDI
et changeait deux fois son entree vers les pistes Compost dans le meme appel. Le meme routage fait a la main, puis
par des appels separes (LiveMCP), ne plante pas. Cause non etablie ; rien n'indique Compost a ce stade. A surveiller.

Les lecons utiles a tous sont dans `docs/PIEGES.md`.

## Pieges rencontres

- `juce::MidiBuffer::addEvent` peut allouer. Le plugin ecrit dans son propre tampon, reserve dans `prepareToPlay`
  (`ensureSize`), puis le recopie dans celui de l'hote. Ne pas les echanger (`swapWith`) : on recupere alors le
  tampon de l'hote, sans reserve. Reste une alerte "temps reel" dans les tests communs : leur tampon MIDI part vide
  et grandit a la premiere note. Le wrapper VST3 de JUCE reserve le sien, donc pas d'allocation dans un vrai hote
  tant qu'un bloc reste sous environ 200 evenements.
- Date d'un evenement dans le bloc : premier echantillon a la date ou juste apres ; s'il tombe apres le bloc, il
  attend le suivant. La date absolue ne depend alors plus de la taille de bloc.

## Palier 1, journal

- Etape 1 (2026-12-01) : squelette. `moteur/` compile sans JUCE (C++20, cible `compost::moteur`) et se teste seul
  ou avec le depot (test `compost_moteur`, branche dans `plugin.cmake`). Le moteur n'est pas encore lie au plugin.
  `savoir/` : format 1 des fichiers de la base (`savoir/FORMAT.md`), base vide. Le chargeur refuse toute regle sans
  identifiant unique, source, licence, niveau (P, C, I) et test ; niveau I = signe ; regle stylistique = profils.
- Dependance : choc (Tracktion, ISC), fige au commit 8af031c, pris par FetchContent. En-tetes seuls.
- Choix : le manifeste `base.json` liste les fichiers dans l'ordre de lecture, pour que la meme base donne le meme
  resultat sur tous les systemes. Un champ inconnu est une erreur.
- Pas fait a l'etape 1, volontairement : RapidCheck (arrive avec les premieres proprietes a tester, etape 2),
  aucune vraie regle dans la base (elles entrent avec leur module et leur test).
- Etape 2 (2026-12-01) : hauteurs, gammes, modes, accords en degres. Toujours sans plugin.
  - `hauteurs` : le systeme de hauteurs est une donnee (`savoir/systemes/12-tet.json` : periode, noms des notes,
    qualites d'accords, figures). Aucun 12 ni 7 dans le code. Limite : une alteration vaut un pas.
  - `gammes` : masque de bits, modes par rotation, brillance (somme des pas), symetries, vecteur d'intervalles.
    Les modes a transpositions limitees sortent du meme calcul (gamme par tons : 1 mode, octatonique : 2).
  - Modes : 25, en quatre familles de tradition (diatonique, mineur harmonique, mineur melodique, pentatonique),
    l'union pentatonique du Rock Corpus et `fx-mineur-plus`. Un mode = des degres ecrits (`1 2 b3...`), donc
    hauteurs et orthographe ; le chargeur refuse un mode qui n'est pas la rotation annoncee de sa famille.
  - `accords` : en memoire un accord est explicite et sans mode (fondamentale sur la gamme majeure, rang de
    qualite). `accordsDuMode` construit les accords d'un mode par la regle du systeme (un son tous les deux noms) :
    `fx-mineur-plus` donne v et V, v7 et V7 ; la pentatonique majeure ne donne que I et vi, et le moteur dit
    pourquoi les autres degres n'ont pas d'accord.
  - Chiffrage classique, decision de Fx du 2026-12-01 ("tout classique") : le texte se lit dans le mode. Le chiffre
    designe le degre du mode (VII = sol majeur en la mineur), le 7 est la septieme du mode (I7 = do mi sol si en
    do majeur). Detail et cas particuliers : `savoir/FORMAT.md`, "Chiffrage". La premiere version de l'etape
    (qualite entiere dans le symbole, bVII en mineur) reste comme ecriture de reference pour les tables et les tests.
  - Valide par Fx le 2026-12-01 (regle `chiffrage-degre-du-mode`, niveau I, signee Fx) : `fx-mineur-plus` a deux septiemes degres, donc
    `VII` = sol majeur et `vii°` = sol# diminue (l'accord qui tient dans le mode), `i7` = la do mi sol et la septieme
    majeure s'ecrit `i7[#7]`. En mineur naturel, `vii°` = sol sib reb : pour sol# si re, ecrire `#vii°`.
  - Oracle music21 10.5.2, dans les deux sens. `outils/donnees/oracle_music21.py generer` ecrit le fichier de
    reference que `ctest` relit sans Python : 84 modes, 4048 accords en ecriture de reference, 7520 chiffrages
    classiques lus dans sept modes. `verifier` compare a music21 le releve du moteur (`compost_moteur_releve`) :
    84 modes, 4788 accords en reference, 1372 en classique, 0 ecart. music21 ne connait ni les pentatoniques, ni
    l'union pentatonique, ni `fx-mineur-plus` : ces quatre-la reposent sur les tests du moteur. Les chiffrages ou
    music21 suit une autre regle (trois filtres, expliques dans le script) ne sont pas compares.
  - RapidCheck (BSD-2), fige au commit 2c3c436 : dix proprietes, 300 cas chacune, graine fixe (`RC_PARAMS` dans CMake).
  - Prevu sans etre rempli : chemin descendant et poids des degres d'un mode. Pas encore prevu : fondamentale
    facultative, fragments (jins, tetracordes), periode autre que l'octave dans les noms de notes. A reprendre
    quand un systeme non tertiaire entre dans la base.
  - Pieges music21 : `IM7` est lu comme `I7` sans message. En mineur, `vi` et `vii` en minuscules sont hausses.
    `i7` en do majeur rend do mib sol sib : sur une triade etrangere au mode, la septieme ne vient plus du mode.
  - Relecture par un second agent avant fusion (2026-12-01), rien de bloquant, tout corrige dans la meme PR : une
    rotation qui demanderait un "b1" est refusee (elle donnait une gamme vide) ; un accord rempli a la main avec un
    rang inexistant rend un texte vide ; un nombre trop grand n'est plus tronque ; au chargement, le systeme ecrit
    puis relit chaque note et chaque accord (une marque ou un nom ambigu fait refuser le fichier) ; fichier trop
    imbrique refuse. Le vocabulaire d'accords a sa propre regle, `chiffrage-vocabulaire`, niveau I, a valider par Fx.
- Etape 3 (2026-12-01) : pipeline de donnees et tables de comptage. Toujours sans plugin.
  - Licences relues sur les pages des auteurs. Rock Corpus : CC BY 4.0, ecrit a la fin de la section "The Corpus"
    de sa page d'accueil (usage et adaptation permis, y compris commercial, a condition de citer). Le dossier E de
    la recherche avait raison, le dossier A avait manque la phrase. McGill Billboard : CC0. Notices :
    `savoir/tables/NOTICE.md`. La page de Billboard est a `ddmal.ca` ; l'ancienne adresse
    (`ddmal.music.mcgill.ca`) a rendu une erreur 404 au telechargement.
  - Pipeline : `outils/donnees/tables.py` (recuperer, controler, faire), `rock_corpus.py`, `billboard.py`,
    `sources.json` (adresse, version, date et empreinte de chaque fichier). Bibliotheque standard de Python
    seulement : harte-library et jams, prevus dans la fiche, n'ont pas servi. Les corpus restent hors du depot.
    Refait depuis un cache vide : memes tables, a l'octet.
  - Lecteur du Rock Corpus, reecrit d'apres la description des auteurs : pour les 400 analyses, il rend la liste
    d'accords qu'ils publient (debut, symbole, fondamentale, ton). Piege : un ton peut changer au milieu d'une
    mesure (4 analyses) ; le ton se garde donc avec chaque accord, pas avec la mesure.
  - Tableaux publies retrouves. Sur les 99 analyses d'origine de chaque auteur, le comptage redonne les tableaux
    2 (occurrences et nombre de morceaux par fondamentale), 3 (les 144 transitions) et 7 (dix triplets, meme ordre)
    de de Clercq et Temperley 2011, a une demi-unite pres : l'arrondi de la moyenne des deux auteurs. Total :
    9326,5 accords en moyenne. C'est un test du moteur (`tables_tests.cpp`), relance a chaque PR.
  - Tables livrees dans `savoir/tables/` : deux corpus, trois vocabulaires (fondamentales, triades, accords),
    suites de un, deux et trois accords, avec pour chaque suite son nombre d'occurrences et le nombre d'analyses
    ou elle se rencontre. Rock Corpus (400 analyses de 200 morceaux) : 36570 accords par les fondamentales,
    31 triades et 68 accords differents. Billboard (890 annotations) : 80604 accords, 46 triades, 106 accords.
  - Conventions, ecrites comme regles de la base (`savoir/regles/tables.json`) : `table-comptage` (celles de
    l'article de 2011), `table-ponderation` (les deux analyses du Rock Corpus additionnees ; doublons de Billboard
    gardes, comme le recommandent ses auteurs), `table-vocabulaires` (niveau I, signee claude, a valider par Fx).
  - Ce qui sort des vocabulaires `triades` et `accords`, sans rien deviner. Billboard : 8,4 % des accords (7013),
    presque tous sans tierce (6919, soit 8,3 % : quinte a vide `5` 1782 fois, basse seule `1` 1649, famille `sus4`
    environ 3000, `sus2` 252) ; le reste : sans quinte (70), `1(b5,b7,3)` qui n'est aucune qualite du systeme (21),
    deux septiemes a la fois (3). Rock Corpus : 1,6 % (605), a parts egales entre les accords sans tierce (308 :
    `V11`, `s4`, `7s4`) et les ecritures que la page des auteurs ne documente pas (297 : `9`, `+11`, `d9`, `d7#9`,
    `b5`, `#9`, `11` ailleurs que sur V, `7b9`, `d6`, `a65`, `a7`, `+9`). Ces accords restent comptes dans
    `fondamentales`. Dans `triades` et `accords` ils coupent le passage : on ne compte pas une transition qu'on
    ne sait pas ecrire. Consequence : `V Vsus4 V` donne deux `V` et aucune transition (73 cas dans le Rock Corpus,
    505 dans Billboard).
  - Chaque corpus garde ses conventions, meme quand elles divergent : dans Billboard un `11` a une tierce (tableau
    1 du rapport de de Haas et Burgoyne 2012, lu le 2026-12-01), dans le Rock Corpus `V11` n'en a pas.
  - Limite connue du Rock Corpus : les auteurs disent ne pas avoir entierement normalise ce qui suit le chiffre, et
    notent parfois une quinte a vide en majuscule ou en minuscule au juge. Les fondamentales sont sures (c'est ce
    qu'ils publient), les qualites le sont moins.
  - Les deux corpus donnent la tonique, pas le mode : une table melange morceaux majeurs et mineurs. Le contexte
    vient de l'accord precedent. Pas de tri par mode a cette etape.
  - Billboard : l'index donne 742 couples titre et artiste distincts pour 890 annotations ; les auteurs annoncent
    740 morceaux. L'index ecrit trois morceaux de deux facons ("Righteous Brothers" et "The Righteous Brothers",
    une apostrophe en plus ou en moins pour deux autres) : 739 une fois ces ecritures rapprochees. Le champ
    `morceaux` de la table garde 742, le compte brut de l'index, et le dit dans son titre.
  - Moteur 0.3.0 : `tables.h` (Table, Comptage, Ligne ; `occurrences`, `suivants`), lecture dans `savoir.cpp`.
    Le chargeur refuse une table dont un symbole ne se relit pas, dont deux symboles designent la meme chose, dont
    une suite depasse ce qu'elle contient, ou dont le nombre de passages ne tombe pas juste. Format de la base
    inchange (1) : la section `tables` du manifeste est facultative.
  - Tests : petite table ecrite a la main, 33 tables fautives (une erreur chacune), tableaux publies, reperes des
    vraies tables, cinq proprietes RapidCheck de plus dont une sur des tables fabriquees au hasard et recomptees
    naivement. Nouveau test `compost_donnees` : `tables.py essais`, une centaine de cas ecrits a la main pour les
    lecteurs, la reduction au vocabulaire et le comptage ; lance par `ctest` quand Python est la.
    GCC, Clang et MSVC sans avertissement.
  - Relecture par un second agent avant fusion (2026-12-01), rien de bloquant. Il a recompte les trois vocabulaires
    des deux corpus avec ses propres lecteurs : aucun ecart, sur toutes les cellules. Il a compare le lecteur du
    Rock Corpus aux analyses developpees des auteurs, relu les nombres des tableaux publies, et essaye 66 bases
    fautives sous ASan et UBSan sans plantage. Corrige dans la meme PR : un pourcentage mal attribue dans la fiche
    du palier (sans tierce et ecritures non documentees confondus) ; aucun test ne couvrait la lecture des qualites
    (d'ou `essais`) ; `11` hors de V dans le Rock Corpus range par erreur avec les accords sans tierce ; lecteurs
    qui sautaient en silence un fichier mal forme ; notice de licence plus exacte ; date impossible acceptee par
    le chargeur.
  - Pas fait, volontairement : probabilites et surprise (etape 4), durees des accords, debuts et fins de morceau,
    sections (Billboard les annote : a reprendre si le generateur en a besoin), tri par mode.
- Vocabulaire (2026-12-01, apres l'etape 3) : les accords sans tierce entrent, decision de Fx.
  - Quatre qualites de plus dans `savoir/systemes/12-tet.json` : quinte a vide (`V5`), `Vsus4`, `Vsus2`, `V7sus4`.
    Seize qualites en tout. Le choix de ces quatre et leur ecriture sont de Claude, a valider par Fx (regle
    `chiffrage-sans-tierce`). Pas retenus, faute de poids dans les corpus : `sus2` avec septieme (37 accords de
    Billboard), quinte a vide avec septieme (107).
  - Format : une qualite peut dire ses sons un a un (`"degres": "4 5"`) au lieu d'etre empilee par tierces, et
    porter un `suffixe` ecrit apres la figure (`V7sus4`, `V65sus4`). Une liste de figures pour deux sons : `5`, et
    `4` quand la quinte est a la basse. Format de la base inchange (1) : les anciens fichiers se lisent tels quels.
  - Moteur 0.3.1 : les sons d'un accord portent le nom que dit sa qualite (do fa sol, pas do mi# sol). Une qualite
    a degres propres ne prolonge rien et n'est pas construite par la regle du systeme dans un mode : `accordsDuMode`
    rend les memes accords qu'avant. En chiffrage classique elle designe le meme accord dans tous les modes, comme
    `ø7` et `°7` ; seul le chiffre se lit dans le mode (`VII7sus4` en la mineur = sol do re fa).
  - Pas d'oracle pour ces quatre : music21 10.5.2 lit ces textes autrement (`Vsus4` = sol do, `V5` = sol si re).
    Il a ses propres ecritures (`V54` = sol do re, `V[no3]` = sol re, `V7[no3][add4]` = sol do re fa) : un oracle
    par traduction est possible, pas fait. Ces quatre reposent sur les tests du moteur (notes
    attendues ecrites a la main, relecture dans les 25 modes sur chaque degre, proprietes au hasard). L'oracle
    relance sur les douze autres qualites compare les memes accords qu'a l'etape 2 (4788 en reference, 1372 en
    classique) : 0 ecart.
  - Tables refaites. Toutes les anciennes lignes sont inchangees, au nombre pres (verifie ligne a ligne contre la
    version precedente) : seules des lignes s'ajoutent. Reduction au vocabulaire : on garde tierce, quarte ou
    seconde suspendue, quinte et septieme telles qu'annotees, et on prend la qualite qui a exactement ces sons.
  - Ce qui reste hors des tables de triades et d'accords. Billboard : 2,2 % des accords en triades (1810, dont la
    basse seule `1` 1649 fois), 2,3 % en accords (1954 : s'y ajoutent `5(b7)` 107 fois et `sus2(b7)` 37 fois).
    Rock Corpus : 1,2 % (426 : `V11` 129 fois, sans tierce ni quinte de V ; ecritures non documentees 297).
    Avant : 8,4 % et 1,6 %.
  - Ce que ca donne : `Vsus4` est la douzieme "triade" de Billboard (1583 fois, dans 206 annotations sur 890),
    `V7sus4` s'y rencontre 947 fois, et `IV V7sus4 I` 156 fois. Le Rock Corpus n'ecrit aucune quinte a vide : ses
    auteurs la notent en majuscule ou en minuscule, au juge.
- Etape 4 (2026-12-01) : fonction par style, profils, generateur de progressions, Surprise, hasard a compteur.
  Toujours sans plugin. Moteur 0.4.0, recale sur le vocabulaire a seize qualites (accords sans tierce).
  - Sources relues par deux agents avant d'ecrire (pages ouvertes, rien de memoire). Ce qui en sort :
    - Quinn, dans Open Music Theory 1e : T = 1 3 5 6 7, S = 1 2 3 4 6, D = 2 4 5 6 7 ; declencheurs 1 3, 4 6,
      5 7. Un accord prend la fonction qui admet tous ses degres, puis celle qui a le plus de declencheurs.
      6-1-3 = Tx. Alterations ignorees. La page limite la regle au classique et dit que la fonction depend du
      style ; le cycle T S D T y est une tendance, pas un interdit. Donc : des etiquettes, aucun filtre.
    - Rock et pop : aucune regle calculable publiee (Biamonte 2010 et Open Music Theory 2e donnent des
      etiquettes au cas par cas, Nobile 2016 definit la fonction par la forme). `rock-pop-folk` n'a pas d'etiquettes.
    - Cheung et al. 2019 : surprise = -log2 p, incertitude = entropie, modele IDyOM entraine sur McGill
      Billboard (745 morceaux). Ils ne publient ni la borne d'ordre ni la methode d'echappement : on ne pretend
      pas refaire leur modele. Gold et al. 2019 porte sur des melodies, pas des accords. Agres et al. 2017
      n'a tire que des boucles de faible contenu d'information.
    - Formules lues dans Pearce 2005 (these, chapitre 6) et Pearce et Wiggins 2004 (JNMR 33(4)), reglages dans le
      code d'IDyOM. IDyOM par defaut : methode C, lissage interpole, ordre non borne, base 1 / (alphabet + 1 - symboles vus),
      puis renormalisation. Ici : methode C interpolee, deux accords de contexte, base 1 / alphabet (somme 1
      sans renormaliser).
    - Philox : l'article ne dit pas quels mots du compteur sont multiplies ; lu dans le code de Random123
      (BSD 3 clauses, notice dans `moteur/NOTICE.md`). Les trois vecteurs de reference passent.
  - `hasard` : Philox4x32-10, tirage = fonction de (graine, role, section, mesure, pas, usage). `droz::hash01`
    du depot n'a pas servi : le moteur ne depend de rien, et Philox a des vecteurs de reference publies.
  - `calcul` : logarithme et exponentielle ecrits avec les quatre operations, compilation sans fusion
    multiplication-addition. Raison : `std::log` et `std::exp` different d'un systeme a l'autre sur le dernier
    chiffre, et "meme recette = meme fichier" doit tenir entre Windows, Linux et Mac. Trois valeurs sont gardees au
    bit pres dans les tests, et sept progressions : Linux et Windows (x86-64) les verifient a chaque PR. Pas
    encore verifie sur Mac (ARM64), qui n'est pas compile sur les PR.
  - `modele` : probabilites a partir des tables d'un profil, comptes additionnes. Symbole = classe de la
    fondamentale reelle + qualite.
  - `savoir` : deux sections de plus, `fonctions` et `profils` (format inchange, 1). Cinq profils : `rock-pop-folk`
    (mesure, deux tables), `classique-savante` (etiquettes de Quinn, pas de table), `jazz-funk-hiphop`, `electro`
    et `perso` (vides, declares). Un profil sans table tire a egalite et le dit.
  - `progression` : contraintes dures, puis poids P^b sur la progression entiere, calcule exactement (somme sur
    toutes les progressions permises, pas un tirage accord par accord). Rapport par accord : contenu
    d'information, entropie, contexte utilise, repli, etiquettes.
  - Constate sur les vraies tables, a savoir avant l'ecoute :
    - La progression la plus probable de quatre accords est une alternance de deux (`i iv i iv` en eolien,
      `I IV I IV` en majeur). C'est ce que disent les comptes : les allers-retours sont tres frequents. Si on veut
      quatre accords differents, il faut une contrainte de plus (pas faite).
    - Les tables melangent morceaux majeurs et mineurs. Sans contexte, `V` pese plus que `i` dans
      `fx-mineur-plus`, et `IV` plus que `i` en dorien. D'ou le depart sur la tonique par defaut. Le vrai remede
      est de compter par mode dans le pipeline (pas fait).
    - Un accord du mode jamais vu dans les corpus (`III+` en `fx-mineur-plus`) reste possible a Surprise haute,
      vers 23 bits.
  - Relecture par un second agent avant fusion (2026-12-01), rien de bloquant. Il a recalcule le modele en
    Python sur les deux tables (ecarts sous 1e-15 bit), enumere toutes les boucles de 3 et 4 accords en ionien
    et compare 20000 tirages par reglage a P^b (khi-deux dans la norme, Surprise 0 = la plus probable dans neuf
    problemes, Surprise 1 = egalite), teste des demandes et des fichiers hostiles sous ASan et UBSan sans
    plantage. Corrige dans la meme PR : garde de cout (une demande acceptee pouvait bloquer 30 s ; au-dela de
    3e7 combinaisons elle est refusee), test par enumeration ajoute, reglage Surprise minuscule traite comme 0,
    seuil de l'exponentielle, periode non sourcee retiree d'un titre, textes qui disaient "toutes les machines"
    ou "parmi les accords permis ici" a tort. Reste : le calcul est lent (tables de hachage et allocations dans
    la boucle), a reprendre avant le plugin.
  - Pas fait, volontairement : elaboration (dominantes secondaires, substitution tritonique : module 6 de la fiche,
    qui n'a pas d'etape a lui), rythme harmonique et recette (etape 6), tables classiques et jazz, comptage par
    mode et debuts de section, placement des ecarts selon l'incertitude (Cheung 2019), contrainte "accords tous
    differents".
  - A valider par Fx : `progression-contraintes` (depart sur la tonique et boucle par defaut),
    `surprise-inclinaison` (0,5 = le style mesure), `hasard-cle`.
- Notation classique des accords sans tierce (2026-12-01, apres l'etape 4), decision de Fx. Moteur 0.4.1.
  - `V54` = sus4, `V74` = 7sus4, lus et ecrits ; `Vsus4` et `V7sus4` restent lus et restent l'ecriture de reference
    (tables inchangees). `V5` et `Vsus2` : pas de faux chiffrage classique. Le choix classique / moderne a l'ecran
    se fera dans le plugin (palier 2).
  - `V4-3` : deux accords sur la meme basse. Nouvelles fonctions `lireAccords` et `ecrireRetard`. Une case de
    progression reste un accord : le retard n'y entre pas encore.
  - Dans le fichier du systeme : champs `classique` et `retard` d'une qualite, rien en dur dans le code.
  - SUPPOSE : les renversements gardent l'ecriture moderne (`V6sus4`) ; `v54` est refuse comme `vsus4` ; pas de
    retard sur un accord de septieme (`V74-3`). A valider par Fx.
  - music21 10.5.2, relance le 2026-12-01 : `V54` = sol do re (d'accord). `V74` = sol do fa, sans la quinte : ecart
    avec la decision (sol do re fa). `IV54` en do majeur = fa si do (quarte du mode) : ici fa sib do. `V4-3` y
    est un renversement (re fa sol si). Pas d'oracle possible sur ces ecritures : tests du moteur.
- Decisions de Fx (2026-12-01, apres l'etape 4) : `progression-contraintes` (depart sur la tonique, boucle par
  defaut) et `surprise-inclinaison` (0 / 0,5 / 1) valides ; pas de contrainte "accords tous differents" ;
  renversements des accords suspendus en ecriture moderne (`V6sus4`) valides. Notes dans les sources des regles.
- Etape 5 (2026-12-01) : conduite des voix et critique minimale. Toujours sans plugin. Moteur 0.5.0.
  - Sources relues par deux agents avant d'ecrire (pages ouvertes, rien de memoire) : Huron 2001 (les 13 regles
    traditionnelles, D1 a D23), Open Music Theory v2 (chapitre SATB : tessitures, espacement, doublures ; CC BY-SA
    4.0), Tymoczko 2008 (taille d'une conduite : somme des deplacements, une conduite minimale sans croisement
    existe toujours), Pachet et Roy 2001 (domaines = tessitures, contraintes par accord et entre accords ; ils ne
    parlent pas de programmation dynamique), music21 `voiceLeading.py` (definitions exactes).
  - `voix` : candidats par accord (tessitures, basse, sons, pas de croisement), cout lexicographique (erreurs,
    avertissements, deplacement, registre), plus court chemin exact dans le graphe en couches. En boucle : une
    recherche par disposition du premier accord, retour compris. Un accord tenu garde sa disposition. Le critique
    est le meme pour generer et pour analyser une realisation ecrite a la main (`critiquer`).
  - Regles (`savoir/regles/voix.json`) : perceptives d'apres Huron (tessiture, espacement, croisement,
    chevauchement, unissons, note commune, paralleles, directes), actives partout, debrayables ; structurelles
    (basse, sons) ; stylistiques, actives dans le profil d'ecriture `ecriture-satb-omt` seulement : celles d'Open
    Music Theory (douzieme entre basse et tenor, sensible et septieme jamais doublees) et les consecutives par
    mouvement contraire (regle 12 de la tradition, que Huron ne derive pas de la perception).
  - Profils d'ecriture : nouvelle section facultative du manifeste (`ecritures`), format inchange (1). Deux profils :
    `ecriture-libre` (Huron : fa2 a sol5 pour toutes les voix) et `ecriture-satb-omt` (quatre voix, tessitures
    d'Open Music Theory). Le chargeur refuse une regle stylistique qui nomme un profil d'ecriture absent.
  - Texture : `independantes` ou `fusion`. Huron le dit (p. 19) : ses regles valent pour des voix a garder
    separees. En fusion (pads, power chords, psytrance), unissons, paralleles et directes deviennent des licences.
  - Hauteurs absolues : `lireHauteur` / `ecrireHauteur`, notation scientifique (do4 = 60, la4 = 69).
  - Constate en ecoutant les nombres : sans regle d'espacement, la premiere version mettait la tierce juste au-dessus
    de la basse et le soprano une onzieme au-dessus de l'alto ; avec l'octave entre voix superieures (regle 3 de la
    tradition chez Huron) et le registre en departage, `I IV V7 I` sort en dispositions d'ecole
    (do3 do4 sol4 mi5 ...). Le departage "le plus grave d'abord" poussait tout vers le bas : remplace par l'ecart au
    milieu des tessitures (Huron D2 : centre vers re4), l'ordre fixe ne sert plus qu'a egalite parfaite.
  - Oracle music21 10.5.2 (`oracle_music21.py voix`) : 4000 quatuors tires au hasard, 0 ecart sur six detections
    (quintes, octaves ou unissons paralleles, quinte directe, octave ou unisson direct, chevauchement, croisement).
    music21 lit unisson et octave sous le meme nom simple : par mouvement contraire ils se confondent, comme ici.
    Ecartes et comptes : 129 quatuors qu'il orthographie autrement qu'en intervalle juste (sixte diminuee...), et
    75 ou il appelle parallele le mouvement semblable d'une quinte diminuee vers une quinte juste sans le compter ;
    ici c'est une directe (D22).
  - Tests : exemples ecrits a la main par regle, profil d'ecriture inconnu, seize petits problemes compares a une
    recherche exhaustive (meme cout minimal), cout rendu = critique de la realisation, realisation de reference
    gardee (`I IV V7 I` a quatre voix d'Open Music Theory), demandes refusees, propriete RapidCheck (300 cas :
    tout mode, toute tonique, renversements, 3 a 5 voix, deux profils, deux textures, boucle ou non).
  - Temps (ici, Linux) : quatre voix, huit accords en boucle, environ 20 ms ; cinq voix, quatre accords en boucle,
    0,3 s ; six voix, quatre accords sans boucle, 1,2 s. Garde de cout : au-dela de 20000 dispositions par accord,
    8 millions de passages, 1,5e8 passages x paires de voix, ou 4e8 operations en boucle, la demande est refusee
    avec un message qui dit quoi resserrer.
  - Relecture par un second agent avant fusion (2026-12-01). Bloquant, corrige : un accord tenu ne comptait qu'une
    fois ses verdicts et son registre dans la recherche (16 ecarts sur des milliers de problemes compares a une
    recherche exhaustive) ; le test exhaustif a maintenant des accords tenus, et sa recherche a lui (3600 problemes)
    ne trouve plus d'ecart. Corrige aussi : messages qui disaient "base32" au lieu de "champ" ; hauteurs extremes
    (debordement entier) refusees par `critiquer` ; garde de cout qui ignorait le cout d'un passage (16 voix :
    11 s et 127 Mo acceptes) ; contraire sorti de `voix-paralleles` vers `voix-consecutives` ; note commune
    alignee sur D10 (meme hauteur, une classe perdue = un avertissement) ; centre du registre dit tel qu'il est
    (do4, milieu de fa2-sol5) ; sensible lue dans le systeme ; profil d'ecriture a une voix refuse au chargement.
    Verifie sans ecart par lui : 12675 quatuors contre music21, sources Huron et Open Music Theory, demandes
    hostiles sous ASan et UBSan, Clang -Weverything et GCC sans avertissement.
  - Pas fait, volontairement : espacement minimal entre voix graves (aucun seuil publie), resolution de la sensible
    et de la septieme, doublures preferees, intervalles melodiques interdits, regles non traditionnelles de Huron,
    directes limitees aux voix extremes, nombre de voix variable d'une section a l'autre (la recette arrive a
    l'etape 6), orthographe des notes (l'export MusicXML de l'etape 6 la prendra dans les degres).
  - A valider par Fx : `voix-gravites`, `voix-plus-court-chemin`, `voix-sons`, `voix-nombre-auto`.
- Etape 6 (2026-12-01) : recette, ligne de commande, export MIDI et MusicXML, fichiers de reference. Toujours sans
  plugin. Moteur 0.6.0.
  - Sources relues par deux agents avant d'ecrire (pages ouvertes, rien de memoire) : Standard MIDI Files 1.0 (copie
    integrale a McGill : en-tete, temps delta, format 1 = carte de tempo en piste 1, meta FF 03, 51, 58, 59, 2F, fin
    de piste obligatoire, "running status" facultatif), forum de la MIDI Association (ordre a la meme date : rien
    dans la norme), aide d'Ableton (un fichier de format 1 donne une piste Live par piste MIDI ; le nom de piste
    repris par Live : non verifie), MusicXML 4.0 (reference des elements, tutoriel, ordre des enfants du XSD,
    `accidental` necessaire pour dessiner une alteration, licence W3C FSA). Le code de choc relu ici.
  - `recette` : lecture stricte (un champ inconnu ou hors bornes est refuse, le message nomme le champ), puis
    `composer` : un cycle par section, repete, puis toute la piece a plusieurs voix d'un seul tenant. Les erreurs
    du generateur sont traduites en champs de la recette (`sections[0].progression[1]`).
  - `export` : MIDI ecrit par le moteur, pas par choc. Le `File::save` de choc (commit fige) omet l'octet FF du
    second de deux meta-evenements qui se suivent (il traite FF comme un statut courant), et passe en format 0
    quand il n'y a qu'une piste. Verifie sur un petit programme : `ff 03 01 41 00 51 03 ...`. Ecrire soi-meme
    coute 60 lignes ; choc sert encore de lecteur independant dans les tests.
  - MusicXML : deux portees, une division par noire, notes nommees par leur degre dans l'accord (lab majeur : V7 =
    mib sol sib reb), alterations dessinees d'apres l'armature et ce qui court dans la mesure, ties sur les accords
    tenus, chiffrage sous la basse, nom de section en repere. Les cinq partitions de reference et des cas a 2/4
    et deux accords par mesure passent le XSD 4.0 (`xmllint --schema`, ici ; pas dans les tests, faute de schema
    dans le depot). Pas ouvert dans MuseScore : le code de MuseScore valide contre le XSD a l'import.
  - Ligne de commande `compost` (`outils/cli/`) : recette en entree, `.mid`, `.musicxml` et `.rapport.txt` en
    sortie ; une erreur n'ecrit aucun fichier. Cinq recettes (`recettes/`), une par famille, et leurs fichiers dans
    `recettes/reference/`, compares a l'octet a chaque PR (Linux et Windows ; `.gitattributes` empeche la conversion
    des fins de ligne).
  - Tests : exemples de quantite a longueur variable de la norme, 31 recettes refusees (champ nomme), armature de
    seize tonalites et modes, orthographe en lab majeur, sol# puis becarre en la mineur harmonique, recettes du depot
    contre les references, relecture de chaque fichier MIDI par le lecteur de choc (pistes, fin de piste, chaque
    note ouverte puis fermee, fins avant debuts), douze graines de plus par recette.
  - Constate en ecoutant les nombres : les profils sans table tirent a egalite, ce qui donne `III+` en electro des
    la graine du plan (`i III+ iv VI`). Le style ne pesera qu'avec des tables pour ces familles.
  - Pas fait, volontairement : nombre de voix different d'une section a l'autre, rythme dans la mesure (un accord
    tient sa case), armature MIDI (FF 59 ne dit que majeur ou mineur), tempo a virgule, mesures composees,
    verification du XSD dans les tests, ouverture dans MuseScore.
  - Relecture par un second agent avant fusion (2026-12-01). Il a ecrit son propre lecteur MIDI (Python, bibliotheque
    standard) et son propre controle des alterations, puis fait passer 171 recettes (2/4 a 4/4, 2 a 10 voix, dix
    toniques dont fa#, sib, do#, dob, treize modes, accords appliques) : norme SMF respectee, notes relues = hauteurs
    realisees, XSD 4.0 valide, step + alter + octave redonnent chaque hauteur, ASan et UBSan muets, cas hostiles
    refuses en moins de 2 s. Corrige dans la meme PR : bornes de la recette alignees sur celles du moteur (256
    accords par section et dans la piece) ; erreurs du generateur et des voix traduites en champs de la recette ;
    canal 1 pour toutes les pistes (la voix 10 tombait sur le canal de batterie General MIDI) ; tonique refusee
    au-dela de sept dieses ou bemols, l'enharmonique proposee (`sol#` ionien : `lab`) ; ligne de commande qui
    n'avale plus `--savoir` comme dossier de sortie et n'ecrit les fichiers qu'une fois les trois prets ; U+FFFE et
    U+FFFF retires des textes de la partition ; marque d'ordre des octets sautee ; chiffrage affiche au debut d'une
    section meme sur un accord tenu ; test du becarre ajoute ; code mort retire ; avertissements sur la ligne de
    commande.
  - A valider par Fx : `export-armature`, `recette-cycle`, `export-portees`, `export-midi` (piste unique par defaut,
    velocite 80, canal 1).
- Decision de Fx (2026-12-01, apres l'etape 6) : `export-armature` validee, choix A. Les modes d'eglise prennent
  l'armature modale (re dorien sans alteration). Notee dans la source de la regle ; fichiers de reference inchanges.
- Etape 7 (2026-12-01) : serveur MCP minimal et skill "theorie Fx". Toujours sans plugin. Moteur inchange (0.6.0).
  - Sources relues par deux agents avant d'ecrire (pages ouvertes, rien de memoire) : specification MCP sur
    modelcontextprotocol.io (derniere revision 2026-07-28 ; transport stdio : un message JSON-RPC par ligne, stdout
    reserve au protocole, journaux sur stderr ; erreur d'outil = resultat `isError`, pas erreur JSON-RPC), SDK Python
    officiel (`mcp` 2.3.0 du 2026-10-02, ligne stable, MIT, Python 3.10 ; en v2 `FastMCP` devient `MCPServer`, et
    `ToolError` porte le message jusqu'au modele ; teste ici dans un environnement jetable), doc Claude Code et
    application de bureau (declaration d'un serveur stdio), format des skills (agentskills.io, docs Anthropic :
    `name` en minuscules, chiffres et tirets, donc `theorie-fx` ; description de 200 caracteres au plus pour un
    televersement sur claude.ai).
  - Ligne de commande : `compost regle <id>` (notice, voisins si inconnue) et `compost regles [<debut>]`.
  - `outils/mcp/` : `compost_outils.py` (les trois outils, bibliotheque standard), `serveur.py` (SDK `mcp` 2.3.0,
    fige dans `requirements.txt`). Le serveur n'a aucune theorie : generer = ecrire une recette et appeler la ligne
    de commande, la recette gardee a cote des fichiers ; analyser = une recette dont le cycle est impose, donc le
    modele de style, la conduite des voix et le critique existants ; expliquer = `compost regle`. Un accord illisible
    est nomme par son rang dans la suite (`accord 2 de la suite`).
  - Regles `mcp-generer`, `mcp-analyser`, `mcp-expliquer` (`savoir/regles/mcp.json`, niveau I, test `outil_mcp`).
  - Tests : `compost_mcp` (22 essais, bibliotheque standard : les cinq recettes du depot passees par l'outil
    redonnent leurs fichiers de reference a l'octet, recette gardee qui refait le meme MIDI, refus sans fichier
    ecrit, notices, voisins, identifiants hostiles refuses) et `compost_mcp_sdk` (un client du SDK lance le serveur
    en stdio et appelle les trois outils ; saute, code 77, si le SDK n'est pas installe, ce qui est le cas sur les
    machines de GitHub).
  - Constate : en triades, `V7` dans `I IV V7 I` (do majeur, rock-pop-folk) vaut 1,86 bits (lu comme `V`) ; a quatre
    sons, 5,43 bits. Le choix de `sons` change la mesure : l'outil le dit dans sa description.
  - Skill "theorie Fx" : `skills/theorie-fx/SKILL.md`, protocole pour ajouter une regle et un profil (fichiers,
    champs, niveau, test, PR). Pas imposee a Droz : aucun outil pour la proposer a Fx dans la session, envoyee en
    fichier.
  - Pas fait, volontairement : analyse d'une realisation ecrite a la main (le moteur a `critiquer`, la ligne de
    commande pas encore), sortie JSON structuree, ressources et invites MCP.
  - Relecture par un second agent avant fusion (2026-12-01) : ctest 5/5, fil JSON-RPC brut propre (rien que du JSON
    sur stdout), determinisme et refus sans fichier verifies, injection d'arguments refusee. Corrige dans la meme PR :
    une recette complete seule etait refusee par le schema (tonique, mode, style obligatoires) ; deux recettes
    differentes ecrasaient le meme nom par defaut (empreinte de la recette ajoutee) ; dossier relatif resolu contre
    le dossier du serveur (rendu absolu) ; `"voix": "3"` refuse (lu comme nombre) ; ligne de commande cherchee aussi
    dans `Debug/`, installation Windows ecrite ; `compost --savoir X regle id` accepte, identifiant vide nomme ;
    noms de fichier sans accent ni nom reserve de Windows ; recette passee par un chemin relatif (un compte Windows
    accentue ne fuit plus dans les messages) ; chemins de la skill tous depuis la racine.
  - A valider par Fx : `mcp-generer`, `mcp-analyser` (sans boucle par defaut), `mcp-expliquer`, dossier par defaut
    `~/Compost`.
- Etape 8 (2026-12-01) : ecoute dans Live 12 sur M2. Dix progressions, deux par famille : les cinq recettes de
  reference et cinq de plus (`recettes/ecoute/`, fichiers dans `recettes/ecoute/reference/`), posees par
  `outils/live/preparer_ecoute.py` (une piste "Compost ecoute", Grand Piano, une scene par progression avec son tempo et
  sa mesure ; chaque geste dans un appel a part au script de controle AbletonLiveMCP). Clips relus dans Live : notes,
  longueurs, tempos et mesures conformes aux fichiers.
  - Verdict de Fx : les progressions tiennent la route. Pas forcement les plus evidentes pour chaque style, ce qui
    n'etait pas le but ; tout est consonant, on repere des conduites de voix et des cadences qui collent. Feu vert
    pour le plugin (palier 2).
  - A garder en tete : seul `rock-pop-folk` tire dans des tables mesurees ; classique, jazz, electro et perso tirent a
    egalite parmi les accords du mode. Le style ne pesera qu'avec des tables pour ces familles.
- Palier 1 clos le 2026-12-01. Suite : palier 2 (premier plugin 0.1), cadre dans `paliers/PALIER-2.md` avec Fx le
  2026-12-01 : accords tenus, roles Accords (3 voix) et Basse (1 voix), graine automatisable et bouton "Nouvelle".

- Palier 2, etape 1 (2026-12-02) : base embarquee dans le plugin, plugin lie au moteur, ecriture de la tonique. Le
  plugin ne change pas encore de reglages (FICHE.md inchangee, version 0.0.2). Moteur inchange en version (0.6.0).
  - `chargerBase (std::vector<FichierBase>)` : meme chargeur que sur disque. Une seule fonction de lecture par nom
    relatif ; le disque et la memoire ne different que par elle, donc memes verifications, meme ordre (celui du
    manifeste), memes messages. Propre a la memoire : deux fichiers de meme nom (`./` ne compte pas) sont refuses.
  - Plugin : `plugin.cmake` lie `compost::moteur` (compile en code independant de la position, il entre dans le
    VST3) et embarque tous les `savoir/**/*.json` par `juce_add_binary_data` (espace `CompostSavoir`, 17 fichiers,
    environ 640 ko). juce_add_binary_data ne garde que le nom court du fichier : la configuration refuse deux noms
    courts identiques et ecrit la table des noms relatifs (`CompostSavoirNoms.h`). `src/Savoir.cpp` :
    `baseEmbarquee()`, lue une fois par processus au premier appel (statique local), partagee par chef et pupitres,
    jamais depuis le fil audio. Le processeur la lit a sa construction (`baseValide`, environ 50 ms pour la premiere
    instance du processus, rien pour les suivantes) : sans cet appel, l'editeur de liens laisserait la base et le
    moteur hors du VST3. Le chef s'en servira a l'etape 2.
  - L'essai 0.0.x (`src/Motifs.h`) passe de l'espace `compost` a `compost_essai` : son `Pas` heurtait celui du
    moteur. Code temporaire, remplace aux etapes 2 et 3.
  - Relecture par un second agent avant fusion (2026-12-02) : rien de bloquant. Corrige : base reellement dans le
    VST3 (appel du processeur) ; enharmonique proposee par la recette testee (sol# : lab ; mi## : solb ; fab : mi) ;
    egalite "nom le moins altere" testee (si lydien, fa locrien) ; un dossier nomme par le manifeste est introuvable
    sur disque comme en memoire ; casse des noms notee dans FORMAT.md ; test sans portee retire.
  - Ecriture de la tonique : `toniqueSimple (systeme, mode, classe)` (recette.h), regle `tonique-ecriture`
    (niveau I, signee claude, test `tonique`) : l'armature la plus simple dans le mode, puis le nom le moins altere,
    puis les bemols a egalite (SUPPOSE, PALIER-2.md). La proposition d'enharmonique de la recette (sol# ionien :
    lab) passe par elle.
  - Tests : moteur (disque et memoire donnent la meme base et les memes erreurs dans le meme ordre, pour la base
    d'exemple, la base fautive et la vraie ; ordre des fichiers donnes sans effet ; fichier absent, base vide,
    double, JSON casse ; tonique pour les douze classes en ionien et eolien, modes d'eglise, mineurs hors rotation,
    et propriete : armature minimale pour chaque mode de la base et chaque classe). Plugin (`compost_routage`) :
    base embarquee valide, chaque JSON de savoir/ embarque a l'octet, meme base que sur disque, et les cinq recettes
    du depot composees avec la base embarquee redonnent leurs `.mid` et `.musicxml` de reference a l'octet.

- Palier 2, etape 2 (2026-12-02) : le chef. Version du plugin inchangee (0.0.2, la sortie MIDI est encore l'essai) ;
  moteur inchange (0.6.0). FICHE.md reecrite pour le chantier vers la 0.1.
  - `src/Chef.h/.cpp` : `Reglages` (valeurs simples) -> `recetteDe` (le JSON que lirait la ligne de commande ;
    tonique ecrite par `toniqueSimple`, surprise en centiemes ecrite sans printf) -> `lireRecette` + `composer` ->
    `tableDe` (table fixe : 16 cases, 4 voix, chiffrages de 31 octets, numero). Un fil `juce::Thread` par instance,
    priorite basse, lit les parametres (atomiques) toutes les 20 ms ; deux lectures identiques a 5 ms d'ecart avant
    de composer ; une composition a la fois, la derniere demande gagne ; publication sous `juce::SpinLock` ; le fil
    audio fait `ScopedTryLock` et copie si le numero a change, sinon garde sa table. Echec : table d'avant gardee,
    message garde (affiche au pied). Un pupitre ne compose pas.
  - Parametres ajoutes (identifiants nouveaux, version 1) : `gamme` (25 modes, ordre fige dans `modesDuPlugin`, noms
    lus dans la base), `style` (5 profils), `surprise` (0 a 1, pas 0,01), `graine` (0 a 9999), `accords` (2 a 8),
    `sons`, `rythme`, `texture`. `role` ramene a Basse, Accords (defaut Accords) ; `version_etat` 2 ; un ancien
    Arpege ou Melodie devient Accords ; tout parametre absent de l'etat reprend son defaut.
  - Pas de lissage sur `surprise` : elle ne touche aucun signal audio, elle relance une composition.
  - Provisoire jusqu'a l'etape 3 : la sortie MIDI joue encore les quatre motifs de l'essai (`Sortie` = tous : canaux 1
    a 4), et la grille de l'interface les montre. Le chef ne publie sa table qu'a son propre fil audio ; le partage
    avec les pupitres vient a l'etape 3.
  - A savoir pour la suite : un `AudioParameterChoice` s'automatise en valeur de 0 a 1. Passer `role` de 4 a 2 choix
    decale une ancienne automation (Accords valait 1/3), et chaque mode ajoute a la base decalera les automations de
    `gamme` (l'etat, lui, garde le rang). Accepte en 0.x ; a regler avant la 1.0 (places reservees ou ordre fige).
  - Trouve : le lecteur JSON du moteur (choc, `strtod`) suit la langue du fil. Sous une langue francaise, "0.50" est
    refuse ("Syntax error in number"), donc toute recette avec une surprise decimale echouait chez un hote regle
    ainsi. Parade dans le plugin : `LocaleC` (langue "C" pour les nombres, le temps du fil du chef et du chargement
    de la base). La ligne de commande et le serveur MCP ne changent pas de langue : pas touche. Entree dans
    `docs/PIEGES.md` a proposer dans une PR `commun:`.
  - Trouve : pentatonique majeure ou mineure, triades, cycle impair : aucune progression possible (deux triades
    seulement). Refus affiche, question posee a Fx (`paliers/PALIER-2.md`, Questions ouvertes).
  - Tests (`compost_routage`, 21 s) : ordre et contenu des modes et styles ; recette par defaut =
    `tests/chef-defaut.json` ; pour six jeux de reglages, la table du plugin = la composition de sa recette par la
    base du disque, et la vraie ligne de commande lancee sur cette recette ecrit le MIDI de cette composition ; un
    pupitre ne compose pas ; refus (pentatonique) qui garde la table et le message ; chef a part pilote hors bornes
    puis reprise ; 250 compositions (mode, style, sons) en moins de 2 s chacune (pire 270 ms) ; 700 combinaisons dont
    seuls les 12 cas pentatoniques sont refuses ; langue francaise ; sonde malloc/free (glibc) sur le fil audio
    pendant 4 s de lecture et 20 changements de graine : zero ; etat version 2 et conversion des quatre anciens roles.
  - Alerte "temps reel" des tests communs (`Compost_outil test`) : 2 a 3 allocations, deja la sur main avant cette
    etape (verifie : 2 sur main, 3 ici, sans la lecture de table aussi). Elles viennent du `juce::MidiBuffer` de
    l'outil commun, cree sans reserve, qui grandit quand le plugin y recopie ses notes ; la sonde de
    `compost_routage`, avec un tampon reserve, compte zero. Correction a proposer dans une PR `commun:` (reserver le
    tampon MIDI de l'outil), avec l'entree PIEGES sur la langue.
  - Relecture par un second agent avant fusion (2026-12-02) : course, allocation et destruction verifiees saines.
    Corrige dans la meme PR : couverture des refus (le balayage ne voyait pas les pentatoniques), langue du fil,
    lecture en deux temps des reglages, `MidiBuffer` du banc reserve et fenetre de mesure plus longue, defauts des
    parametres absents d'un vieil etat, test des modes par ensemble plutot que par position, FICHE et NOTES. Laisse :
    le fil demarre a la construction (pluginval et le scan de l'hote composent une fois, 300 ms au pire a la
    fermeture) ; a revoir si la charge se voit.

- Palier 2, etape 3 (2026-12-02) : pupitres et lecture. La sortie MIDI joue enfin la table du chef ; l'essai 0.0.x
  (`src/Motifs.h`) est retire. Version du plugin inchangee (0.0.2, la 0.1.0 vient a l'etape 6) ; moteur inchange.
  Aucun parametre ajoute ni retire (etat toujours version 2) ; seul le libelle "Tous les roles" devient "Les quatre
  voix".
  - Diffusion (`src/Chef.h`) : le premier chef declare dans le processus devient le meneur (`Partage::meneur`, son
    identifiant unique, atomique compare-echange depuis son fil audio ; rendu quand il passe pupitre ou disparait, le chef suivant le reprend a son
    bloc suivant). Son fil de chef recopie sa table dans `Partage::diffusion` (SpinLock bloquant bref, hors temps
    reel) ; un pupitre la lit par `ScopedTryLock` sur son fil audio, et seulement si elle vient du meneur courant
    (l'identifiant de l'auteur est garde avec la table). Le numero diffuse monte a chaque ecriture, quel que soit le
    chef : un changement de meneur se voit comme une nouvelle table. Le partage de la tonique de l'essai
    est retire (la table porte les hauteurs).
  - Lecture (`PluginProcessor::processBlock`) : source (table du chef, diffusion, aucune) ; case = plancher(position /
    longueur de case), longueur = mesure de l'hote / accords par mesure, cycle ancre au debut du morceau ; au debut de
    chaque case, note-off des notes qui partent puis note-on des nouvelles au meme echantillon, notes communes tenues
    (`jouerCase`). Deux tables cote audio : "recue" (copiee a chaque bloc si nouvelle) et "jouee" (remplacee seulement
    a un debut de mesure ; la case est renumerotee si le rythme harmonique change). Reprise (depart, saut, boucle,
    changement de source, de role, de sortie ou de mesure) : tout coupe, table recue prise, accord de la case en cours
    au debut du bloc. Dates a l'echantillon comme l'essai (plafond, evenement apres le bloc attendu au suivant).
  - Interface : la grille de l'essai devient le cycle (cases, chiffrage, voix en points, case jouee en orange) ; pied :
    pupitre qui suit, ou "AUCUN chef vu, silence", et le nombre de chefs. "Glisser le clip" depose le cycle du role,
    accords tenus (forme simple, a reprendre a l'etape 4 avec le glisser-deposer complet).
  - Tests (`compost_routage`, une trentaine d'essais de lecture en plus) : chaque case joue les voix du role dans la table (Accords,
    Basse, les quatre voix) ; notes communes tenues ; evenements aux seuls debuts de case ; ni note pendue ni note-on
    double ; memes evenements a 32, 441 et 512 echantillons ; depart a la mesure 3 = mesure 3 depuis zero ; depart en
    cours de mesure ; 3/4 ; deux accords par mesure ; saut ; arret ; contournement ; role et sortie changes en
    lecture ; graine changee en lecture (nouvelle table a la mesure suivante) ; pupitre qui joue la basse du chef et
    suit sa graine ; pupitre sans chef (note-off, silence) ; deux chefs et relais ; clip. La sonde d'allocation du
    test du chef tourne maintenant sur une vraie lecture : zero. Tests communs : 0 echec, 0 alerte (l'alerte "temps
    reel" de l'etape 2 a disparu).
  - Relecture par un second agent avant fusion (2026-12-02) : rien de bloquant (ni allocation, ni verrou bloquant, ni
    `juce::String` sur le fil audio). Corrige dans la meme PR : auteurs de la diffusion designes par un identifiant
    unique plutot que par une adresse (une instance neuve a la meme adresse ne publiait pas, et un pupitre pouvait
    jouer la table de l'ancien meneur) ; `prepareToPlay` rappele en lecture ne perd plus les notes tenues (note-off au
    bloc suivant) ; bloc vide ignore (pas de fausse reprise) ; un meneur passe pupitre sans bloc ne diffuse plus ;
    membres inutiles retires ; tests ajoutes (rythme change en lecture, pre-roll, prepareToPlay en lecture, diffusion
    par auteur). Laisse, accepte : un saut de position (ou une derive de l'hote de plus de 1/1000 de noire) rejoue
    l'accord en cours ; une table arrivee juste avant une barre entre a cette barre ou a la suivante selon la taille
    de bloc (chef asynchrone, reste "a la mesure suivante") ; au changement de meneur, l'ancien peut publier une
    derniere fois juste apres le nouveau, corrige par le nouveau en 20 ms.
  - Constate : la lecture lancee avant la premiere composition se tait jusqu'a la mesure qui suit la table (le test
    du temoin attend le chef).

- Palier 2, etape 4 (2026-12-02) : glisser-deposer par role, emplacements de presets, saisie accord par accord
  (moteur et etat du chef). Version du plugin inchangee (0.0.2, la 0.1.0 vient a l'etape 6) ; moteur 0.6.0 (fonction
  ajoutee, aucune sortie changee : les fichiers de reference sont identiques).
  - Moteur : `suggestions (base, demande, indice)` (progression.h), regle `progression-suggestions` (niveau I, signee
    claude, test `suggestions`). Pour une case, chaque accord permis recoit la part des progressions permises qui
    l'y posent, au style tel qu'il est mesure (Surprise 0,5), la case libre et sans depart force ; contenu
    d'information = -log2 de cette part. Le generateur est decoupe sans changer un seul resultat : une preparation
    commune (`preparer` : profil, modele, univers, evenements, candidats, garde de cout), les deux passes arriere
    partagees (`remonterLineaire`, `remonterBoucle`), un `logTotal`. En boucle, le poids d'une progression ne depend
    pas de l'evenement de depart : la boucle commence a la case choisie et a sa voisine la moins fournie. Poids lus
    une fois dans une table dense (deux fois plus rapide, generation comprise, memes valeurs) ; garde de cout propre
    (6e7). Pire cas du plugin mesure : 0,5 s.
  - Tests moteur (`suggestions_tests.cpp`) : egales a 1e-9 pres a l'enumeration exacte des progressions (2^-bits de
    chaque boucle, en boucle et jouee une fois, case du milieu et case 0) ; sur 3000 graines, le generateur tire
    chaque accord en proportion de sa suggestion (pire ecart sous 4,5 ecarts types) ; voisines imposees exclues ;
    case choisie lue libre ; emprunts proposes ; quatre sons ; Surprise et graine sans effet ; etiquettes de fonction ;
    refus nommes (case hors cycle, profil inconnu, aucune possibilite) ; temps.
  - Plugin : `Reglages::cases` (8 chiffrages de taille fixe, vide = libre) ; la recette ecrit une liste
    (`["?", "iv", "?", "V7"]`) seulement si une case est imposee, sinon "auto" comme avant (meme fichier). Saisie
    (`saisirCase`, chiffrage lu dans la gamme, refus nomme), `casesSaisies`, `suggestions (i)` (refusees sur un
    pupitre). Cases protegees par un SpinLock lu par le fil du chef, jamais par le fil audio.
  - Emplacements : parametre `emplacement` (1 a 8, identifiant nouveau, version 1). Minuterie du processeur (20 Hz,
    fil de message) : `synchroniserEmplacement` range les reglages du chef et les cases dans l'emplacement courant,
    et a un changement d'emplacement remet ceux du nouveau (`setValueNotifyingHost` entre deux gestes). Etat
    `version_etat` 3 : enfants `CASES` (c0 a c7) et `EMPLACEMENTS` (courant, 8 x rempli, valeurs, cases), retires de
    l'arbre des parametres a la lecture ; valeurs bornees, non finies remplacees par le defaut.
  - Glisser-deposer : `ecrireClip (role)`, deux zones "Glisser la basse" et "Glisser les accords" ; la table porte
    la tonique et la gamme de son chef pour nommer le clip (`Compost-Accords-la-eolien-i-VI-III-VII`), en ASCII.
  - Tests plugin (`compost_routage`) : deux jeux de reglages de plus contre la vraie ligne de commande (cases saisies,
    case hors du cycle gardee) ; suggestions = moteur ; saisie, graine, liberation ; emplacements ranges, rappeles,
    composes, sauves, relus sans doublon ; etat 2 ; etat hostile ; clips basse et accords, noms. Tests communs : 0
    echec, 0 alerte.
  - Relecture par un second agent avant fusion (2026-12-02) : generateur identique a l'octet a celui de main sur 6000
    demandes au hasard (modes, profils, sons, boucle, depart, Surprise, cases imposees dans et hors du mode, emprunts,
    refus) ; suggestions egales a l'enumeration complete sur 400 cycles (n = 1 et 2 compris). Corrige dans la meme
    PR : sauvegarde depuis un autre fil (verrou des emplacements pris avant la copie de l'etat ; pendant qu'un
    emplacement est remis, il fait foi) ; chargement concurrent de la minuterie (drapeau `chargement`, et apres un
    chargement l'emplacement courant est rappele : un etat sauve a mi-chemin se repare) ; plus de verrou tenu pendant
    qu'on previent l'hote (risque d'interblocage) ; clip : fichier ancien non effacable (ouvert par le DAW) remplace
    par un nom libre, jamais d'ecriture a la suite ; caractere de controle dans une case relue : case libre ; cache
    des poids vide quand `b` est fixe ; test qui pouvait planter sur une liste vide ; commentaire sur la duree des
    suggestions. Laisse, accepte : un accord lisible mais impossible a sa case (`i7` en triades a cote du depart sur
    la tonique) est accepte a la saisie, le chef garde la table d'avant et le dit (le selecteur de l'etape 5 ne
    proposera que les suggestions) ; l'emplacement est lu 20 fois par seconde sur le fil de message, pas a
    l'echantillon : un rendu hors ligne peut sauter un changement d'emplacement automatise (comme les autres reglages
    du chef, qui recomposent hors du fil audio).

- Palier 2, etape 5 (2026-12-02) : interface `droz::ui` et selecteur d'accords. Version du plugin inchangee (0.0.2, la
  0.1.0 vient a l'etape 6, apres l'ecoute) ; moteur inchange.
  - Releve avant d'ecrire le selecteur (sources ouvertes, rien de copie). Hookpad (hooktheory.com/hookpad-3-user-guide,
    hooktheory.com/blog/hookpad-chord-progressions) : palette de 7 degres a place fixe, couleur fixe par degre,
    emprunts et accords secondaires dans un panneau a part, suggestions "Magic" notees de 1 a 100 selon la frequence
    dans TheoryTab, rangees en Safe / Adventurous / Spicy ; reproche : la palette se vide apres des accords rares.
    Scaler 3 (soundonsound.com/reviews/scaler-music-scaler-3, musictech.com/reviews/plug-ins/scaler-3-review,
    forum.scalermusic.com) : accords tires dans la sequence, ampoule de suggestions sans probabilite, emprunts par clic
    droit et pages multiples ; reproches : interface chargee, "shows results and not reasons", remplacement par
    glisser peu fiable. Captain Chords (mixedinkey.com/captain-plugins, soundonsound.com) : rangee des 7 triades de la
    tonalite et une rangee de variantes, saisie libre ; pas de suggestion probabiliste ; reproche : resultats "pareils".
    Chordjam (manuel Audiomodern) : un accord verrouille s'affiche en orange et le hasard ne le touche plus. Ableton
    Live 12 (Stacks) : pave Tonnetz, racine limitee a la gamme du clip. Le plan (marche) : Hookpad pour le stockage en
    degres et le classement par popularite ; rejet du mini-DAW et des fonctions cachees.
  - Retenu : degres a place fixe (on reconnait un accord a sa position, pas a une teinte, charte a un seul orange) ;
    suggestions en tete avec une barre orange et leur pourcentage, les memes probabilites que le tirage (une case libre
    tire "avec ces chances-la") ; emprunts dans une rangee a part, l'origine en info-bulle ; fixer = carre orange sur
    la case (reglee ici, l'idee du verrou de Chordjam), liberer d'un clic ; saisie libre du chiffrage ; pas de liste
    vide (les accords du mode restent toujours la) ; tout sur une page, rien au fond d'un menu. Laisse : codage par
    couleur, pages multiples, ecoute au survol (a voir a l'etape 6), familles sur / aventureux / epice (le pourcentage
    le dit deja).
  - Interface : en-tete, bande (Mode et Role a gauche, filet, Tonique, Gamme, Style, Surprise ; Graine et "Nouvelle",
    8 boutons d'Emplacement), cycle au centre (chiffrage, fixee ou libre, quatre voix, numero de case, case jouee
    cerclee d'orange ; clic = selecteur), cadre "Cycle et sortie" (Accords, Sons, Rythme, Texture, Sortie, Temoin, deux
    zones a glisser), pied. Reglages du chef grises sur un pupitre. Fenetre 800 x 560 par defaut, 680 x 480 au moins.
    Libelles du reglage `rythme` raccourcis ("Un par mesure") : seul le texte change.
  - Selecteur (`Selecteur`, dans `PluginEditor`) : suggestions (`PluginProcessor::suggestions`) calculees dans un fil a
    part (ThreadPool d'un fil), deposees dans un "courrier" partage releve par une minuterie de l'interface ; un calcul
    d'une ouverture plus ancienne est ignore (et retire s'il n'a pas commence) ; l'editeur detruit attend le calcul en
    cours. A l'arrivee des suggestions, seule leur rangee est refaite (un clic commence ailleurs n'est pas perdu).
    `accordsDuModeDe` et `empruntsDe` (src/Chef.h) : accords du mode en chiffrage (triades, et septiemes en quatre
    sons, comme le moteur) ; emprunts sans doublon de sons, relus dans le mode, 16 au plus. La table porte la longueur
    du cycle (`Table::accords`) : la case k de la table est la case k % accords du cycle, meme si le reglage a deja
    change. Changer gamme, sons, longueur, tonique ou emplacement rouvre le selecteur (ou le ferme si la case sort).
  - Tests (`compost_routage`, etape5) : sept triades d'eolien ; emprunts lisibles, hors du mode, sans doublon, 16 au
    plus pour les 25 gammes en triades et quatre sons ; 45 emprunts imposes a la case 2 se composent (ionien triades,
    eolien et dorien quatre sons) ; suggestions ecrites comme les accords du mode (eolien, ionien quatre sons,
    fx-mineur-plus quatre sons) ; editeur cree, selecteur ouvert et suggestions recues, editeur detruit en plein
    calcul. Captures : `COMPOST_CAPTURE=<dossier>` ecrit l'interface et le selecteur (defaut et taille minimale, pire
    cas fx-mineur-plus quatre sons).
  - Relecture par un second agent avant fusion (2026-12-02) : ni plantage ni acces au fil audio ; charte respectee.
    Corrige : selecteur perime quand le cycle ou la gamme change (il se rouvre ou se ferme) ; indice de case lu dans
    la table et non dans le reglage ; ordre des emprunts conforme au commentaire et plus utile (triades de tous les
    modes avant les septiemes, modes les plus empruntes d'abord) ; calculs qui s'empilaient ; boutons recrees sous la
    souris ; marque des cases etroites ; tests renforces (trois gammes, ecriture commune). Constate en corrigeant : en
    quatre sons, le moteur choisit parmi triades ET septiemes ; le selecteur montre donc les deux. Laisse, accepte :
    a la taille minimale, avec fx-mineur-plus en quatre sons (21 accords du mode), les emprunts ne tiennent plus et le
    selecteur invite a agrandir ou a taper le chiffrage.

## Cadrage de la partition (2026-12-02)

- `paliers/CADRAGE-PARTITION.md`, document seul, aucun code. Reprend la section "Ecrire hors du DAW" de
  `PALIER-1.md`. Recherche lue le 2026-12-02, sources dans le document.
- Recommande : la partition est une vue de la recette (le duplex passe par la recette, pas par un moteur de
  gravure) ; grille texte en degres facon RomanText ; Compost en application autonome pour l'atelier hors DAW ;
  dessin maison `droz::ui` + police SMuFL OFL au 0.x, puis Verovio (LGPL v3, bibliotheque partagee) apres un essai
  mesure, quand rythme et melodie arrivent. Pas de vue web (bug d'echelle WebView dans Live, juin 2026).
- Non verifie : taille de Verovio compile, prise en charge de son SVG par le lecteur SVG de JUCE, licence d'OSMD,
  activite de Lomse, lecture de `<numeral>` par MuseScore, desactivation de l'echelle auto dans Live 13.
- Questions pour Fx (section 7) : ou composer hors DAW, quelle ecriture texte, quoi editer d'abord, ou vit la
  partition, et comment accorder "pas d'editeur interne" (decision Produit) avec la partition en duplex.
- Relecture par un second agent (2026-12-02) : corrige la tension avec "pas d'editeur interne" (nommee, question 5),
  les phrases attribuees a Fx sans source, un exemple de grille qui ne passait pas le format, `A:` ambigu avec
  RomanText, le Standalone qui demande une PR `commun:`, le chargement d'une bibliotheque partagee non verifie,
  `<numeral>` garde avec `<words>`.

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

## Etape L : cadrage du palier 3 (2026-12-03), document seul

- `paliers/PALIER-3.md` : basse, arpeges et melodie lies aux accords ; ordre choisi (basse et arpeges d'abord, puis
  melodie, qui reprend le module `lignes`) ; etapes M, N, O, P avec leurs criteres ; chaine 4 annoncee ; six questions
  pour Fx (recommandations suivies en SUPPOSE).
- Recherche sur sources ouvertes lues le 2026-12-03 par trois agents en parallele : `recherche/palier3-basse.md`,
  `recherche/palier3-arpeges.md`, `recherche/palier3-melodie.md` (un fait par ligne, adresse, niveau). Limites :
  en.wikipedia.org refuse a l'outil (miroirs lus), pages lues par un outil qui resume.
- Decisions de Fx du 2026-12-03 recopiees dans `DECISIONS.md` (section Palier 3).
- Relecture par un second agent : corrige le device Max (etendre `role` casserait les Sets 0.1.0 : nouveau reglage
  `partie` en SUPPOSE, question 6), le registre de la basse (cible transposee), les niveaux P, C, I de la base, la
  lecture temps reel (lignes dans la table de taille fixe), l'export sans doublon de basse, les criteres de P.
- Pas de changement de version ni de code. Suite : etape M (basse et arpeges dans le moteur).

## Etape M : basse et arpeges dans le moteur (2026-12-03), version 0.1.2, moteur 0.14.0

- Module `moteur/include/compost/lignes.h` (sans JUCE) : `ligneDeBasse`, `arpeger`, `ciblesBasse`, `ordreArpege`.
  Methode "cible puis chemin" (Dias et Guedes 2013). Chaque note porte sa raison (regle et decision), ecrite dans le
  rapport. Une case de basse ne depend que de sa cible, de la suivante et de ses tirages : test de decoupage.
- Basse : six jeux (`motif` par defaut = rythme de la ligne de basse du motif d'accords ; `tenue`, `pulsee`,
  `fondamentale-quinte`, `octaves`, `marchante`) ; approches `aucune`, `diatonique`, `quinte`, `chromatique`, `corpus`
  (poids de FiloBass, table 4) ; registre mi1 a sol3. La ligne posee est re-critiquee contre les voix d'accord
  (verdicts qui touchent la basse dans le rapport).
- Arpege : dix ordres definis par indices (montant, descendant, montant-descendant avec ou sans extremes repetes,
  convergent, divergent, pivot grave ou aigu, Alberti, melange seme), vitesse 1/4 a 1/32 (triolets, pointees),
  octaves 1 a 4, gate 0,05 a 2, redemarrage accord, mesure, continu ou proche ; sans la voix grave si une basse est
  posee.
- Recette : section facultative `roles` (FORMAT.md) ; `melodie` refusee jusqu'a l'etape O. Exports : une piste MIDI
  et une partie MusicXML par role (Basse canal 1, Accords canal 2, Arpege canal 3), accords sans la voix grave quand
  la basse est posee. Sans `roles`, fichiers d'avant a l'octet (seule la ligne de version des rapports monte).
  MusicXML des roles valide contre le schema 4.0 (22 fichiers, triolets, 3/4, deux accords par mesure, deux voix).
- Regles nouvelles (`savoir/regles/lignes.json`, test `lignes`) : `basse-cible` (I, signee Claude en attente),
  `basse-jeu`, `basse-approche`, `basse-chemin`, `basse-registre` (C), `basse-approche-corpus` (P),
  `basse-critique` (I), `arpege-ordre`, `arpege-alberti`, `arpege-parametres` (C), `arpege-enchainement` (I),
  `export-roles` (I). Hasard : usages 4 et 5, roles 1 (basse), 2 (arpege), 3 (melodie, reserve).
- Ligne de commande : la recette suffit. MCP : `generer_progression` prend `basse`, `approche`, `arpege`, `vitesse`,
  `motif` (essai `test_roles_basse_arpege`).
- Decide en route (SUPPOSE) : la cible reste au plus proche de la precedente, mais entre deux octaves a une quinte au
  plus, celle du cote du milieu du registre (sans cela un cycle de quintes monte au plafond : constate sur ii V I vi) ;
  le chemin ne repete ni la note d'avant ni l'approche qui suit ; l'approche choisit le cote le plus proche de la note
  d'avant (a egalite, un tirage) ; dans la partition, la duree ecrite va jusqu'a l'attaque suivante quand le silence
  est court (gate et swing non ecrits). La pedale n'est pas codee (pas dans les criteres de M).
- Rendus (synthese simple, sec, mono, 96 kb/s) : `recettes/ecoute/mp3/m-basse.mp3` et `m-arpege.mp3`, deux secondes de
  silence entre chaque recette ; recettes `recettes/ecoute/m-*.json`, fichiers dans `recettes/ecoute/reference/`.

- Relecture par un second agent (150 recettes sans `roles` comparees a main a l'octet, 224 recettes au hasard avec
  `roles` : aucune note nulle, pendue ou hors bornes, mesures MusicXML pleines). Corrige : en marchante, l'approche ne
  repete plus la cible quand l'accord dure deux temps, et le chemin ne finit plus sur la cible suivante sans approche ;
  approches hors du mode nommees avec la lettre voisine de leur cible (mib vers fa, pas re#) ; 1/32 pointee refusee ;
  tests renforces (pas de repetition sur toute la ligne, canaux lus piste par piste, redemarrages continu, mesure et
  proche verifies) ; titres de `basse-registre` et `basse-critique` alignes sur la source et sur le code (la critique
  porte sur la cible, pas sur les notes du chemin ni l'octave jouee en jeu octaves).

Ordre d'ecoute (recap du matin) :

1. `m-basse.mp3` : sol majeur pop, meme progression, motif croches pour les accords ; dans l'ordre tenue, pulsee,
   fondamentale-quinte, octaves, motif (bossa), puis marchante sur ii V I vi en fa (style jazz, approches du corpus).
   A juger : la marchante (chemin et approches), la quinte dessous en fondamentale-quinte, le registre.
2. `m-arpege.mp3` : la eolien, style electro, quatre sons, basse tenue, arpege 1/16 sur deux octaves, gate 0,6 ; dans
   l'ordre montant, descendant, montant-descendant, montant-descendant-repete, convergent, divergent, pivot-grave,
   pivot-aigu, alberti, melange. A juger : quels ordres garder en tete du menu de l'etape N.
3. Les `.mid` de `recettes/ecoute/reference/m-*.mid` dans Live : pistes Basse, Accords, Arpege separees.


## Etape N : basse et arpeges dans le plugin (2026-12-03), version 0.1.3

- Reglage `partie` (Basse, Accords, Arpege, Melodie ; 33e reglage, valeur k / 3), declare apres tous les autres ;
  `role` garde (libelle "Role (ancien, alias)") : la minuterie recopie un changement de `role` dans `partie`, et
  `partie` mise a Basse ou Accords dans `role` (`synchroniserPartie`). Etat 7 : un etat 6 prend `partie` = `role`.
  Melodie : la piste se tait et le dit au pied de la fenetre (etape P).
- Reglages des roles sur le chef (question 1, SUPPOSE a), ranges dans les emplacements : `basse_jeu` (Suivre le motif,
  Tenue, Pulsee, Fondamentale-quinte, Octaves, Marchante), `basse_approche` (Selon le jeu, Aucune, Diatonique, Par la
  quinte, Chromatique, Corpus jazz), `arpege_ordre` (les dix ordres), `arpege_vitesse` (1/4 a 1/32, pointees et
  triolets, sans 1/32 pointee), `arpege_octaves` (1 a 4), `arpege_gate` (10 a 200 %), `arpege_redemarrage`.
  "Suivre le motif" = la basse du 0.1 telle quelle (defaut : question 3, SUPPOSE a) : un Set 0.1.x sonne pareil.
- Le chef calcule les lignes sur son fil (`compost_plugin::ecrireLignes` : `compost::ligneDeBasse` et
  `compost::arpeger` sur la composition, la mesure comptee comme celle de l'hote), copiees dans la table (1 024 notes
  par ligne au plus, dates en cases ; au-dela, la ligne se tait avec un message). Le fil audio lit les notes a leur date (curseur
  tour du cycle et rang ; `placerLigne`, `prochaineNoteLigne`, `jouerNoteLigne`, `reprendreLigne`), sans calcul ni
  allocation. Canaux : basse 1, accords 2, arpege 3. Une basse posee remplace la voix grave, aussi dans "Les quatre
  voix" ; l'arpege n'est pas dans "Les quatre voix" (question 7, SUPPOSE a).
- Interface : une rangee "Roles" dans le cadre secondaire (titre "Cycle, roles et sortie"), grisee sur un pupitre ;
  menu Role a quatre valeurs ; clip "Glisser l'arpege" ; ecoute au clic sur un pupitre Arpege : les voix du haut sur
  le canal 3. Capture regardee et comparee a `docs/habillage.png` (memes couleurs, polices, menus et panneaux).
- Device Max for Live (`m4l/build.py`, regenere) : menu Role a quatre valeurs, divise par 3, envoye au parametre 33
  (`partie`). Un Set qui garde l'ancien device (parametre 2, `role`) joue pareil.
- Modele de Set "Compost quatre roles" (groupes replies, sans Max for Live), a monter avec Fx quand le M2 est allume :
  quatre groupes replies, chacun une piste MIDI avec Compost et une piste de son en "MIDI From" sur la premiere.
  Groupe "Accords" : Compost en Chef, Role Accords. Groupe "Basse" : Pupitre, Role Basse, un synthe de basse. Groupe
  "Arpege" : Pupitre, Role Arpege, un synthe pince ou un piano electrique. Groupe "Melodie" : Pupitre, Role Melodie
  (muet jusqu'a l'etape P). Le jeu de basse et l'arpege se reglent sur le chef (rangee Roles). Avec le device Max : une
  piste par role, le device puis le synthe, menus Mode et Role du device.
- Relecture par un second agent : corrige, les dates des lignes en cases (7/8 et changement de mesure justes) ; une
  ligne refusee (trop dense) se tait avec un message, les accords sont publies quand meme (avant : toute la table
  refusee) ; `role` lu sur le fil audio (automation d'un Set 0.1.x juste a l'export hors temps reel) ; note d'ecoute
  reprise seulement s'il reste une place. Laisse : "a chaque mesure" avec deux mesures par accord repart toutes les
  deux mesures (le moteur compte la case comme une mesure, ecrit dans FICHE.md) ; le menu Role du device regenere est
  a verifier dans Live (une valeur Accords enregistree en normalise 1,0 par l'ancien device deviendrait Melodie : a
  regarder au montage du modele) ; la minuterie ecrit `role` quand `partie` passe a Basse ou Accords (une automation
  enregistree peut doubler).
- Tests (`etapeN` dans `tests/routage_tests.cpp`) : voir FICHE.md, "Comment on verifie". pluginval niveau 5 : passe
  (Linux, en local). ctest : 8 sur 8.
- Rendu (synthese simple, sec, mono, 96 kb/s ; `outils/rendu/rendre_mp3.py`, MIDI de la ligne de commande, memes
  notes que le plugin en 4/4 : test) : `recettes/ecoute/mp3/n-trois-roles.mp3`, recettes `recettes/ecoute/n-*.json`,
  fichiers dans `recettes/ecoute/reference/`.

Ordre d'ecoute (recap du matin) :

1. `n-trois-roles.mp3` : la eolien, i VI III VII, 110 BPM, accords plaques (nappe), basse et arpege comme trois
   pupitres du plugin ; dans l'ordre : basse marchante et arpege montant 1/16 (les reglages du plugin, sauf le jeu) ;
   fondamentale-quinte et Alberti 1/8 ; octaves et pivot grave 1/16 sur deux octaves, redemarrage au plus proche.
   A juger : l'equilibre des trois roles, la marchante sous un arpege, quel jeu et quel ordre mettre par defaut.
2. Dans Live (M2) : le modele "Compost quatre roles" ou le device Max regenere, un Set 0.1.x rouvert (il doit sonner
   pareil).


## Etape O : melodie liee aux accords dans le moteur (2026-12-03), version 0.1.4, moteur 0.15.0

- `compost::composerMelodie` (`moteur/src/lignes.cpp`, sans JUCE) et `critiquerMelodie`. Recette : `roles.melodie`
  (`densite` blanches, noires ou croches ; `ambitus` 11 a 24, defaut 12 ; `phrase` en mesures, defaut 4 ; `registre`
  do4 a sol5 ; `ornements` 0 a 1, defaut 0,2). Exports : piste MIDI "Melodie" canal 4, partie MusicXML P4 en cle de
  sol ; rapport : chaque note avec sa regle ("mesure 1, temps 1  melodie-squelette : si4, tierce de l'accord"), la
  part des sons de l'accord, les remarques et les verdicts basse contre melodie. Sans `roles.melodie`, fichiers
  d'avant a l'octet (seule la ligne de version des rapports monte).
- Algorithme : (1) squelette, un son de l'accord par temps fort et par changement d'accord, tire phrase par phrase
  par une chaine de Markov du second ordre sous contraintes (Pachet, Roy et Barbieri 2011) : poids = attraction de
  Lerdahl x biais d'arche x notes guides ; interdits : plus d'une octave, continuer apres un saut d'une quarte ou plus,
  quintes et octaves avec la basse d'un temps fort au suivant ; notes imposees : cadences (tonique en fin de section,
  2 ou 7 sur V, cadence parfaite) et reprise aa' (tete de la phrase 2 = tete de la phrase 1). (2) Temps faibles :
  toutes les suites possibles de sons de l'accord, notes de passage et broderies (notes du mode seulement), tirees
  selon l'attraction. (3) Temps forts de changement d'accord : appoggiature ou retard, avec la chance `ornements`,
  refuses s'ils creent une faute avec la basse. Debut de phrase : poids a la racine carree (surprise placee).
- Regles nouvelles (`savoir/regles/lignes.json`, test `melodie`, `moteur/tests/melodie_tests.cpp`) :
  `melodie-squelette` (I, signee Claude en attente), `melodie-notes-guides`, `melodie-ornement`, `melodie-cadence`,
  `melodie-repetition`, `melodie-contour`, `melodie-recherche`, `melodie-critique` (C), `melodie-intervalles`,
  `melodie-phrase`, `melodie-surprise` (P), `melodie-rythme`, `melodie-registre` (I). Source lue pour la critique :
  Open Music Theory, Second-species counterpoint, 2026-12-03. Hasard : usages 6 a 9.
- MCP : `generer_progression(..., melodie="croches")` (essai `test_role_melodie`). Ligne de commande : la recette
  suffit.
- Decide en route (SUPPOSE, PALIER-3.md section 10) : note repetee 1/16 (a 1/4, la ligne pietinait sur une note) ;
  la reprise se raccourcit par la fin avant de tomber (avec une basse marchante, les quintes et octaves bloquent
  souvent la reprise entiere : o-jazz) ; pas d'echappee ni d'anticipation.
- Relecture par un second agent (fuzz de 550 recettes au hasard : modes, styles, 2/4 3/4 4/4, un ou deux accords par
  mesure, densites, ambitus, phrases, ornements, basse, texture ; MusicXML plein, MIDI relu, chaque ornement verifie
  contre ses voisines ; references sans melodie identiques a l'octet). Corrige : une note de cadence n'est plus
  reprise (phrase d'une mesure : la reprise passait devant la cadence) ; un ornement qui deplace la note du squelette
  ne cree plus de quinte ou d'octave avec une basse qui bouge ; bonus du degre 3 apres la racine ; titres des regles
  alignes sur le code. Note : dix rapports de `recettes/ecoute/reference` (k2-*, *-2) datent d'avant 0.14.0, laisses
  tels quels (non compares par les tests).

Ordre d'ecoute (recap du matin), rendus secs `recettes/ecoute/mp3/` (synthese simple, melodie en voix claire) :

1. `o-pop.mp3` : sol majeur, I V vi IV puis vi IV I V, 100 BPM, basse fondamentale-quinte, melodie en croches. A
   juger : le naturel du squelette (beaucoup de broderies), la reprise aa' (mesures 5 a 6 = 1 a 2), la fin du A sur sol
   et du B en demi-cadence sur V.
2. `o-jazz.mp3` : fa majeur, ii V I vi puis ii V iii vi ii V I I, basse marchante (corpus), motif charleston. A juger :
   la melodie contre la marchante ; aucune note guide conjointe n'est tiree ici (le poids x4 ne suffit pas toujours :
   dire s'il faut les imposer en jazz).
3. `o-fx-mineur-plus.mp3` : la fx-mineur-plus, A tire au hasard puis i iv V7 i, basse tenue, noires. A juger : la
   sensible sol# sur V7 (cadence parfaite sol#4 la4 a la fin), le retard la4 sol#4 des mesures 1 a 2.
4. Les `.mid` de `recettes/ecoute/reference/o-*.mid` dans Live : pistes Basse, Accords, Melodie separees.


## Etape P : melodie dans le plugin (2026-12-03), version 0.1.5

- La valeur Melodie de `partie` joue : canal 4, velocite 90 (SUPPOSE). Le chef compose la melodie sur son fil
  (`compost_plugin::ecrireMelodie`, appelee par `ecrireLignes`) avec `compost::composerMelodie`, la copie dans la table
  (`Table::melodie`, 1 024 notes au plus, dates en cases) avec l'orthographe de chaque note (lettre et alteration
  rangees dans le bourrage de `NoteLigne`, qui reste sur 12 octets) ; le fil audio la lit comme l'arpege
  (`ligneDe` remplace les choix basse ou arpege repetes). Grille : la mesure de l'hote arrondie a la noire ; a deux
  mesures par accord, la composition est doublee case par case pour le moteur (phrases et temps forts en vraies
  mesures). La melodie est jugee contre la basse jouee (la ligne posee, remise sur la grille, sinon la voix grave).
- Reglages (chef, ranges dans les emplacements, declares apres `partie` qui reste le 33e) : `melodie_densite`
  (Blanches, Noires, Croches ; defaut Croches), `melodie_ambitus` (11 a 19 demi-tons ; 19 = registre do4 a sol5 entier),
  `melodie_phrase` (1 a 16 mesures, defaut 4), `melodie_ornements` (0 a 100 %, defaut 20 %). Defauts = ceux du moteur
  (test). Pas de nouvelle version d'etat : absents d'un etat 7, ils prennent leur defaut.
- Interface : rangee "Melodie" sous celle des roles (densite, ambitus, phrase, ornements, un filet, notes communes et
  port), quatrieme clip "Glisser la melodie" (les quatre clips sur la derniere rangee). Une piste Melodie montre sa
  ligne sur la portee du haut (tete noire a sa date dans la case, alterations par mesure ; accords en gris sans noms ;
  case jouee en orange) : `portee::modeleMelodie` et `dessinerNoteMelodie` (glyphe noteheadBlack de Leland, boite
  mesuree avec fontTools). Hauteur minimale de la fenetre 690 (640 avant : la liste des progressions ne montrait plus
  qu'une ligne et demie). Capture regardee a 760 x 690 et 960 x 720, comparee a `docs/habillage.png` : memes couleurs
  (jetons droz::ui), polices, menus, panneaux et filets ; rien ne se recouvre.
- Device Max for Live : rien a changer (menu Role a quatre valeurs depuis 0.1.3, Melodie = 1,0 sur `partie`).
- Tests (`etapeP` dans `tests/routage_tests.cpp`, et deux tests de `etapeN` mis a jour : la piste passee en Melodie
  joue, clip de la melodie) : voir FICHE.md, "Comment on verifie". ctest 8 sur 8, tests communs de l'outil (0 echec, 0
  alerte), pluginval niveau 5 : passe (Linux, en local).
- Relecture par un second agent. Corrige : une mesure de l'hote longue (8/4, 16/8) faisait exploser la recherche des
  temps faibles du moteur (70 s pour 8 temps, jamais fini a 16 ; le fil du chef restait bloque) : la melodie se
  compose maintenant sur une grille de 2, 3 ou 4 temps (`grilleMelodie` : le plus grand qui divise la mesure, sinon 4
  etires ; pair avec deux accords par mesure, 3/4 compte 2 temps d'une noire et demie) ; avec deux accords par mesure
  et un nombre de temps impair, des notes passaient par-dessus le changement d'accord (corrige, test sur 3 a 16
  noires) ; basse triee avant la critique ; alterations de la portee remises a chaque vraie mesure ; le test de l'etat
  0.1.3 part de reglages de melodie loin du defaut. Laisse (moteur, a reprendre avec la chaine 4) : la recherche des
  temps faibles reste exponentielle dans le moteur ; a deux mesures par accord, la deuxieme mesure du meme accord
  compte comme un changement pour les ornements.
- Rendu (synthese simple, sec, mono, 96 kb/s ; `outils/rendu/rendre_mp3.py`, nouvelle option `--tours 2` : le cycle
  joue deux fois comme dans le plugin, ou la melodie d'un cycle revient telle quelle) : `recettes/ecoute/mp3/p-melodie-plugin.mp3`,
  recettes `recettes/ecoute/p-*.json`, fichiers dans `recettes/ecoute/reference/`.

Ordre d'ecoute (recap du matin) :

1. `p-melodie-plugin.mp3`, premier tiers : `p-eolien-quatre-roles`, la eolien i VI III VII, 110 BPM, les quatre
   roles comme quatre pistes du plugin (accords plaques, basse fondamentale-quinte, arpege montant 1/16, melodie en
   croches), deux tours. A juger : l'equilibre des quatre, et surtout la melodie d'un cycle de 4 accords : une seule
   phrase, qui tourne autour de do5 et si4 (beaucoup de broderies, rapport `reference/p-eolien-quatre-roles.rapport.txt`) ;
   dire si elle doit bouger davantage (ambitus plus large, poids de la note repetee, notes guides).
2. Deuxieme tiers : `p-ionien-deux-phrases`, do ionien, huit accords, basse marchante, melodie en noires : deux
   phrases, la deuxieme reprend le debut de la premiere (aa'), cadence sur do. A juger : la reprise et la cadence.
3. Dernier tiers : `p-dorien-blanches`, re dorien i IV, basse tenue, Alberti 1/8, melodie en blanches, ambitus 15,
   ornements 50 %. A juger : une melodie lente au-dessus d'un arpege, les retards et appoggiatures.
4. Dans Live (M2) : le modele "Compost quatre roles" (NOTES.md, etape N), la piste Melodie sur un synthe de lead ; la
   portee d'une piste Melodie ; un Set 0.1.x rouvert (il doit sonner pareil).

## Fin de la chaine 3 (2026-12-03)

- P fusionnee (PR 103, 0.1.5). Consigne de la chaine 4 ecrite (`paliers/CHAINE-4.md`).
- REFUS : la session planifiee de P n'a pas pu creer les taches de la chaine 4 (la creation d'une tache planifiee
  depuis une tache planifiee demande l'accord de Fx dans un message direct). Rien n'a ete contourne. A faire avec
  Fx : creer les cinq taches listees a la fin de `paliers/CHAINE-4.md`, ou les lancer a la main.

