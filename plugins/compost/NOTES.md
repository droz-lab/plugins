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
- v0.1.11 (2026-12-04) : etape W de la chaine 5 (bandeau superieur, partition d'orchestre, muets, redemarrage,
  batterie dans l'Ecoute). Detail en fin de fichier.
- v0.1.12 (2026-12-04) : etape WB de la chaine 5 (bandeau des motifs, selecteur d'accords en bandeau, glisser un
  accord sur une case, nouveaux defauts des instances neuves). Detail en fin de fichier.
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

Deplace dans `JOURNAL-PALIER-1.md` (le 2026-12-03 : la Release reprend NOTES.md, limite de 125 000 caracteres).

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


## Etape Q : cadrage du palier 4 et maquette (2026-12-03), document seul

- Chaine 4 revisee apres les retours de Fx sur la 0.1.5 : revision en tete de `paliers/CHAINE-4.md` (ancien decoupage
  barre), les 19 retours dans `DECISIONS.md`, cadrage dans `paliers/PALIER-4.md` (inventaire des 44 parametres et leur
  sort, refonte de l'interface, modes du plus sombre au plus lumineux, formes du morceau et rythmique sourcees, etapes
  R a V, 8 questions pour Fx).
- Point 10 lu dans le code : "Fixer", Entree et double-clic font la meme chose (fixer l'accord preselectionne) ;
  proposition d'un seul geste (clic = essayer, reclic = garder, clic sur l'accord garde = liberer).
- Maquette cliquable : artefact prive de Fx (canvas Design), https://claude.ai/artifact/9gKbrwidX4Lq57eeiwr61a ;
  source dans `docs/maquette/`. Les 5 taches a tester : `paliers/PALIER-4.md`, section 11.
- La branche part de `fx/compost-session-test-q9` (PR 107, decision de Fx sur la question 9 et Set de test unique),
  verte mais pas fusionnee : la fusion de la PR 107 par cette tache planifiee a ete refusee par la session (pas
  contournee). Cette PR la contient ; la PR 107 devient sans objet une fois celle-ci fusionnee.
- Prochaine etape : R (retouches 0.1.6). Fx : tester la maquette et l'annoter.
- Verdict vert le 03/12 (PR 108), mais la fusion par la tache planifiee a ete refusee par la session (pas contournee) :
  a fusionner par Fx ou depuis la conversation DROZ LAB. Le declenchement de l'etape R a aussi ete refuse : elle part a
  son heure de secours (03/12, 21 h 13) et doit partir de cette branche si la PR n'est pas fusionnee.

## Etape R : retouches de l'interface (2026-12-03), version 0.1.6

Retouches de `paliers/PALIER-4.md` qui ne dependent pas de la maquette (section 9, R). Le son ne change pas : memes
identifiants, memes valeurs, memes tables (tests d'etat et de lecture inchanges et verts) ; pas de rendu MP3.
- Taille (retour 1) : page dessinee a 1100 x 780 dans un composant `Contenu`, mise a l'echelle par une transformation
  (`setTransform`), rapport fixe (`setFixedAspectRatio`). Paliers 100/125/150/200 % (boutons au-dessus du cycle), coin
  de 80 a 200 %. `tailleDepart` : une taille gardee au bon rapport revient au pixel pres (test commun), une taille
  d'avant 0.1.6 s'ouvre a 100 %. Textes du plugin relevés (etiquettes 11 en capitales, texte 12-13, chiffrages 14).
  Reste en dessous : le pied (11) et les boutons (10) de `droz::ui` : a relever par une PR `commun:` (pas faite ici).
- Modes (retour 3) : "Modes diatoniques", chaque famille du plus sombre au plus lumineux (`ordreDesModes`), verifie par
  un test qui recalcule l'ecart au majeur depuis la base. Valeurs du reglage inchangees.
- Chef / pupitre (retour 2) : `griser()` retire. Un pupitre ne montre que sa voix sur la portee et les reglages de son
  role (`PluginEditor::placer`), rien de grise. Synchro par `PluginProcessor::synchroniserRoles` (minuterie, 20 Hz) et
  des atomiques de `Partage` (et non par `Diffusion`, prevue au cadrage : plus simple, meme processus) : le meneur
  publie les 13 reglages des roles et applique les demandes des pupitres comme un geste ; un pupitre garde un miroir,
  envoie ce qu'on y change et attend que le chef l'ait applique avant de se resynchroniser. Teste dans les deux sens.
- Conduite des voix (retour 13) : le reglage `texture` s'appelle "Conduite des voix", options Classique / En bloc, en
  curseur a crans. Temoin (retour 14) : "Ecoute", deplace dans la bande du haut (SUPPOSE question 4 : nom "Ecoute" ;
  l'icone haut-parleur de la maquette n'est pas faite, le mot suffit pour l'instant).
- Un seul geste (retour 10) : selecteur et liste des progressions, clic = entendre et essayer, reclic = garder, clic sur
  l'accord garde = liberer (selecteur). Boutons "Fixer" et "Choisir" retires ; Entree reste.
- Notes MIDI entrantes (retour 11, volet 2) : relevees sur le fil audio (`releverEntrees`, deux `std::atomic<uint64_t>`,
  aucune allocation), dessinees en gris au bout de la case jouee (`portee::dessinerNoteEntrante`).
- Nouvelle -> de (retour 5) : `juce::ShapeButton` aux couleurs droz::ui, face de cinq.
- Curseurs a crans (retour 7) : classe `Crans` (curseur droz::ui + options ecrites dessous, clic sur une option).
  Mode, role, sons, duree, conduite, sortie, chiffrage, notes communes, octaves, redemarrage, densite de la melodie.
  Proposition : verser `Crans` et le de a `droz::ui` (PR `commun:`, relue par un autre membre).
- Verifie : ctest (8/8), pluginval niveau 5 en local, captures `compost-interface.png` (chef, 100 %),
  `compost-pupitre.png` (pupitre Basse, deux notes MIDI entrantes), `compost-interface-150.png`, comparees a
  `docs/habillage.png` (memes couleurs, polices, cadres).
- A regarder dans Live (Set de test) : rien a changer dans le Set ; ouvrir un pupitre Basse et un chef, changer le jeu
  de basse sur le pupitre (le chef suit), jouer quelques notes au clavier sur une piste Compost (elles s'affichent),
  essayer 125 % et 150 %.
- Prochaine etape : S (voix elastiques et critique "melodie contre accords" dans le moteur).
- Relecture par un second agent avant fusion, corrections faites : un rappel d'emplacement ou un etat relu sur un
  pupitre ne part plus au chef (le pupitre se recale) ; `releverEntrees` lit les octets MIDI sans construire de
  `MidiMessage` (un sysex aurait alloue sur le fil audio) ; notes entrantes effacees a `prepareToPlay` ; info-bulle
  aussi sur les options des crans. Laisse en l'etat (mineur, note ici) : une demande d'un pupitre perdue si le meneur
  change avant de l'appliquer ; le chef ouvre son propre geste s'il applique une demande pendant qu'on tire le meme
  reglage sur lui ; les info-bulles restent a 100 % quand la page est a 200 %.

## Etape S : voix elastiques et critique "melodie contre accords" dans le moteur (2026-12-03), version 0.1.7

`paliers/PALIER-4.md` 8.1, 8.2 et 8.4, moteur seul (0.16.0) : le plugin compose comme en 0.1.6. Aucune reponse
nouvelle de Fx dans la boucle (lue le 03/12 vers 18 h).
- Voix elastiques (recette `voix.elastiques: true`, nombre de voix auto ; regles `voix-elastiques`, `voix-basse-libre`) :
  trois voix d'accord, une de plus tant qu'un accord n'y tient pas. Melodie posee : plafond = bas de sa fenetre
  d'ambitus (mib4 par defaut), jamais sous do4 ni au-dessus de l'aigu du profil. Basse posee : voix d'accord au-dessus
  de do3 (Kovarsky 2021, Yamaha : avec un bassiste, la main gauche tient dans l'octave sous le do central). Une basse qui
  ne suit pas le motif joue a part (basse libre) : la realisation ne garde que des voix d'accord, `voix-basse` eteinte,
  la fondamentale d'un accord de quatre sons en etat fondamental peut manquer (Open Music Theory 2e, Jazz Voicings :
  "you may deliberately omit the root"), la cible de la basse prend la basse de l'accord, la ligne est critiquee sous
  les voix d'accord, l'arpege et l'export prennent toutes les voix, le motif d'accords lit une basse muette en tete.
  Nombre de voix, tessitures ou profil imposes : rien ne change, une remarque le dit ; aucune disposition possible :
  la conduite d'avant, une remarque le dit.
- Critique "melodie contre accords" (`critiquerMelodieAccords`, dans `Composition::avis`) : notes de temps fort ou d'au
  moins un temps, contre les voix d'accord de la case. `critique-croisement` (melodie sous la voix haute),
  `critique-doublure` (voix haute a l'unisson, ou a l'octave d'une note a la suivante : Kovarsky "Don't play the
  melody!"), `critique-seconde` (melodie un demi-ton ou une neuvieme mineure au-dessus d'une voix : "avoid note",
  Wikipedia d'apres Terefenko, Nettles, Haerle), `critique-densite` (plus de 5 notes attaquees ensemble dans moins de
  18 demi-tons, seuils sans source). Avertissements seulement. `proposer` : baisser les accords d'une octave (pas
  sous do3 avec une basse), voix elastiques (la piece est refaite), laisser ; chacune avec le nombre d'avis avant et
  apres. Sur les recettes d'ecoute : o-pop 55 avis -> 4 en voix elastiques, o-jazz 53 -> 5, o-fx-mineur-plus 55 -> 2.
- Sorties combinables (`export.sorties`, avec des roles ; regle `export-sorties`, `tableSorties`) : roles (la table
  d'avant, a l'octet), un-canal (une piste, canal 1, deux notes de meme hauteur jamais superposees), voix-separees (une
  piste et un canal par voix, chaque piste monophonique, le canal 10 saute ; plus de 15 canaux : refus qui nomme le
  champ). Le parametre `sortie` du plugin passe a `sorties` a l'etape V (PALIER-4.md 8.4).
- Ligne de commande : le rapport donne les avis, les propositions et la table des sorties. Serveur MCP :
  `generer_progression` prend `elastiques` et `sorties`.
- Verifie : MIDI et MusicXML de toutes les recettes de reference et d'ecoute identiques a l'octet ; rapports : la ligne
  de version, et la section "Melodie contre accords" ajoutee pour o-pop, o-jazz, o-fx-mineur-plus, p-eolien,
  p-ionien. Tests du moteur (nouveau `elastiques_tests.cpp`), proprietes, MCP : verts.
- Relecture par un second agent, corrections faites : la voix d'accord la plus grave etait jouee comme la basse du
  motif en basse libre (basse muette en tete pour `rythmer`) ; la dette 8.5 (ornements a deux mesures par accord),
  tentee, changeait la melodie de 6 variantes sur 270 sans nouveau reglage : retiree, a refaire derriere un reglage ;
  voix separees : legato coupe (pistes monophoniques), refus au-dela de 15 canaux ; plafond borne par l'aigu du profil,
  remarque quand la basse peut monter au-dessus des accords ; rapport des sorties juste avec `pistes: voix` ; retour a
  la conduite d'avant si les voix elastiques n'ont aucune disposition.

Ordre d'ecoute (recap du matin), rendus secs `recettes/ecoute/mp3/` (synthese simple) :
1. `s-pop-avant-apres.mp3` : o-pop tel quel (4 voix jusqu'a re5, la melodie se perd dedans), puis en voix elastiques
   (3 voix entre do3 et mib4, la melodie au-dessus, basse fondamentale-quinte a part). Ecouter si la melodie ressort.
2. `s-jazz-avant-apres.mp3` : o-jazz tel quel, puis en voix elastiques (basse marchante a part, trois voix d'accord
   entre do3 et mib4 au rythme charleston, la melodie au-dessus).
Set de test dans Live : rien a changer (le plugin ne change pas de son). Les recettes `s-*.json` s'ouvrent avec la
ligne de commande ou le serveur MCP.
- Prochaine etape : T (rythmique dans le moteur).

## Etape T : la batterie dans le moteur (2026-12-03), version 0.1.8, moteur 0.17.0

`paliers/PALIER-4.md` 7, moteur seul : le plugin compose comme en 0.1.7. Aucune reponse nouvelle de Fx dans la boucle
(lue le 03/12 vers 20 h 30).
- Patrons (`savoir/batterie/patrons.json`, section `batterie` du manifeste, `compost/batterie.h`) : 20 patrons dans 12
  styles, chacun avec sa notice (source lue le 03/12 par deux agents, adresse, niveau, test `batterie`) : house (2),
  techno (2), rock (2), funk, boom bap (2), trap (2), drum and bass (2), reggae (one drop, steppers x2), dembow, bossa,
  shuffle et jazz en douze pas (triolets). Sources : Native Instruments "Drum patterns", MusicRadar (four-to-the-floor,
  jungle et DnB, bossa), Attack Magazine (techno roulante), Wikipedia (boom bap, one drop), Tidal (trap), Soundbrenner
  et Modern Drummer (steppers), NI et zZounds (reggaeton), Cursa (shuffle), Marshall University et Vic Firth (jazz),
  Toussaint (clave de bossa). Toutes les grilles des pages sont des images : elles sont converties du texte (temps n =
  pas 4n-3) ; la conversion est dite dans chaque titre ou notice. Non trouve : afrobeat (aucune grille ouverte en
  texte), spang-a-lang exact (aucune source lue ne l'ecrit : ride en noires).
- Regles (`savoir/regles/batterie.json`) : `batterie-gm` (carte GM lue dans le manuel Finale, zoeblade refuse),
  `batterie-lecture`, `batterie-charley` (I : ouvert prioritaire), `batterie-densite` (I), `batterie-basse-suit`,
  `batterie-basse-evite` (MusicRadar beat programming, Ableton sidechain), `batterie-basse-defaut` (I),
  `batterie-remplissage` (NI Drum fills : demi-mesure facon Motown, mesure de caisse claire en house), `batterie-export`.
- Recette `roles.batterie` : `style` et `densite` (1 = le plus simple) ou `patron`, `basse_kick` (suit, evite, libre),
  `remplissage` (aucun, 4, 8, section). 4/4 seulement, refus qui nomme le champ sinon. Rien de tire au hasard.
- Basse et kick : la basse posee garde ses cibles et prend le rythme du kick. Suit : une note par kick (fantomes
  exclus), plus une au changement d'accord sans kick. Evite : une note au milieu entre deux kicks, coupee au kick
  suivant (l'effet d'un sidechain, en MIDI). Defaut : celui du patron ; un jeu de basse ecrit garde la main.
- Export : piste "Batterie" au canal 10 dans tous les modes de sortie (roles, un canal, voix separees) ; rien dans la
  partition MusicXML (portee de percussion a l'etape V). Rapport : patron, source, grille, relation basse et kick.
- Ligne de commande : la recette suffit. MCP : `generer_progression` prend `batterie`, `densite`, `basse_kick`,
  `remplissage` (essai `test_batterie`). Rendu : `outils/rendu/rendre_mp3.py` synthetise le canal 10 (kick, caisse
  claire, clap, cercle, charleys, ride, crash, toms ; bruit seme).
- Verifie : MIDI et MusicXML de toutes les recettes de reference et d'ecoute identiques a l'octet (rapports : la ligne
  de version) ; tests du moteur (nouveau `batterie_tests.cpp`), proprietes, MCP verts ; grilles relues dans les MIDI
  rendus (house, one drop, jazz, trap conformes aux sources) ; dans le MP3, kicks de la house a 0,488 s d'intervalle
  (123 BPM attendu).
- Relecture par un second agent, corrections faites : en Evite, une case sans place entre deux kicks faisait attaquer
  la basse avec le kick (trap, deux accords par mesure) ; deux remplissages colles quand une section n'est pas un
  multiple de 4 ou 8 (jamais deux de suite maintenant) ; le remplissage d'une demi-mesure coupait le groove des le pas
  9 alors qu'il commence au pas 11 (debut 11 : le kick du temps 3 reste) ; charley du DnB de NI en notes douces (g) sur
  les pas 8 et 10 ; titres trap simple et funk alignes sur leurs grilles ; sans kick entendu (jazz : kicks fantomes),
  la basse garde son jeu et le rapport le dit ; pas de grille de 1/3 pour les patrons a douze pas.
- Pas fait : les accords ne lisent pas les accents de la batterie (question 9 de PALIER-4.md) ; afrobeat ; ducking ;
  crash au retour du debut quand la piece boucle apres un remplissage.
- Refus de la session : la tache planifiee T (trig_01YU4ZjqkBNmvNDjVyfCprbr) n'a pas pu etre desactivee au debut (le
  verrou a ete pose par la branche) ; a desactiver a la main si elle reste active.

Ordre d'ecoute (recap du matin), rendus secs `recettes/ecoute/mp3/` (synthese simple, mono) :
1. `t-batterie.mp3` : 8 mesures par style avec accords et basse calee, remplissage toutes les 4 mesures, dans l'ordre
   house (123), techno roulante (131), rock (80), funk (100), boom bap (87), trap (130), drum and bass (174), one drop
   (75), dembow (95), bossa (120), shuffle (100), jazz (130). Tempos des cinq derniers sans source. A juger : chaque
   groove, les remplissages, la techno roulante (deduite d'un texte).
2. `t-basse-kick.mp3` : house puis rock, basse pulsee, chacun en Libre, Suit, Evite. A juger : si Evite (house) et
   Suit (rock) collent mieux que Libre.
3. Les `.mid` de `recettes/ecoute/reference/t-*.mid` dans Live : piste Batterie au canal 10, un kit GM (Drum Rack).
Set de test dans Live : rien a changer (le plugin ne change pas de son).
- Prochaine etape : U (navigateur unifie et formes dans le moteur).

## Etape U : navigateur de progressions unifie et formes du morceau dans le moteur (2026-12-03), version 0.1.9, moteur 0.18.0

`paliers/PALIER-4.md` 4.4 et 6, moteur seul : le plugin compose comme en 0.1.8 (il embarque seulement les nouveaux
fichiers de `savoir/`). Aucune reponse nouvelle de Fx dans la boucle (lue le 03/12 vers 22 h 30).
- Navigateur (`compost/navigateur.h`, regles `navigateur-*` dans `savoir/regles/navigateur-formes.json`) : rien de
  neuf dans le calcul, le catalogue (catalogue-k-meilleures), le rang (catalogue-rang), les scores (style-score) et les
  familles reunis par ligne. Identifiant stable `p1:` + accords en ecriture de reference separes par un espace
  (`p1:I V vi IV`, `p1:i bVI bIII bVII` en eolien) : relu en accords, independant du rang, des poids, de la tonique ;
  les alias du systeme (`viio`) sont reecrits (`vii°`) avant la recherche. Segment de chaque ligne (debut, fin) avec la
  meme somme que `choisirAuRang` ; `retrouver` rend le rang et le milieu du segment (le rang sans tirage y rend la meme
  progression) ; `tirerPres` = 🎲 (rang avec tirage). Etiquettes : styles de score >= 1, trois au plus. Etiquettes de
  filtre : 100 % chacune, aucune = les 12 styles a parts egales (`stylesDesEtiquettes`). Un etat 0.1.5 garde ses cases
  x0 a x7 en chiffrage du mode : `identifiantDesCases` les convertit, la progression se retrouve sous d'autres poids.
- Verifie : la liste de la 0.1.5 (moteur 0.15.0, commit 2325a9f, compile a part) et celle du navigateur 0.18.0 sont
  identiques (rang et part, 500 lignes) sur cinq reglages : ionien pop rock, jazz + un peu de latin en quatre sons,
  eolien 8 cases quatre sons, fx-mineur-plus electro + metal avec emprunts, dorien reggae + punk ; les quatre premieres
  lignes de pop rock sont figees dans le test `navigateur`.
- Formes (`savoir/formes/formes.json`, section `formes` du manifeste, `compost/formes.h`, regles `forme-*`) : 11
  formes, numero stable (0 = boucle, defaut) distinct du rang. Ordre : boucle, couplet-refrain, couplet-refrain avec
  pont, pre-refrain, AABA, strophique, blues, AABA composee, electro, theme-solos, rondo. Sources relues le 03/12 par un
  agent (Summach MTO 17.3 : 202 AABA et 93 strophiques sur 700 ; HNN/NYT 42 puis 84 % ; de Clercq 2017 tableau 2 ;
  HSD 2024 pont 44 %, HSD 2025 post-refrain lieu du crochet 63 % ; Covach ; EDM-98 ; OpenLearn) et Open Music Theory
  "Rondo" (ABACA). Corrections de PALIER-4.md 6 : adresse OpenLearn, [F5] (crochet, pas presence), [F9] ne nomme pas le
  rondo, [F15] ajoutee. Emplacements : une partie distincte = un emplacement (8 au plus), la boucle garde Partie 1 a 8.
  Filtre : formes des etiquettes allumees en tete, boucle premiere.
- Ligne de commande : `compost navigateur <recette> [--k] [--section] [--rang x] [--id "..."] [--etiquettes a,b|tous]`
  et `compost formes [<profil>...]`. Un argument inconnu rend maintenant le code 2 tout de suite. MCP :
  `navigateur_progressions` et `formes_du_morceau` (regles `mcp-navigateur`, `mcp-formes`), identifiant passe en ASCII
  (alias) pour Windows.
- Relecture par un second agent, corrections faites : alias non retrouves (`viio`), formes 1 et 2 dans un ordre
  contraire a leurs chiffres (le pont manque plus souvent qu'il n'est la : sans pont d'abord), notice du pre-refrain
  sans le 6 % de de Clercq, styles electro (pre-refrain) et metal (AABA composee) sans source retires, forme sans
  styles releguee par un filtre, `--id` qui avalait l'option suivante, etiquettes en double qui pesaient double,
  numero de forme invalide qui ajoutait des erreurs parasites et boucle possible hors du numero 0 ; tests figes sur la
  0.1.5, alias, emprunts appliques, un seul accord.
- Pas fait : parametre `forme` et emplacements renommes dans le plugin (etape V puis chaine 5) ; lecture enchainee de
  la forme (question 5) ; style rattache a chaque forme sans chiffre par style (SUPPOSE).
- Refus de la session : la tache planifiee U (trig_01Y5pPrE343G4Bi7j1vJNZeg) n'a pas pu etre desactivee au debut (le
  verrou a ete pose par la branche) ; a desactiver a la main si elle reste active.

Ordre d'ecoute (recap du matin) : rien de neuf a ecouter, le son ne change pas. A lire si Fx veut : `compost formes`
(ou l'outil MCP `formes_du_morceau`) et `compost navigateur` sur une recette, pour juger l'ordre des formes et les
etiquettes de style. Set de test dans Live : rien a changer.
- Prochaine etape : V (premiere tranche de la refonte si la maquette est annotee, sinon role Batterie), puis CHAINE-5.md.

## Etape V : role Batterie dans le plugin (2026-12-03), version 0.1.10

`paliers/PALIER-4.md` 7.2 et 9. Fx a valide la direction de la maquette ("on peut partir la dessus", DECISIONS.md) sans
annotation detaillee ; boucle lue le 03/12 vers 23 h : rien de nouveau ; aucun commentaire sur l'artefact de la
maquette. Premiere tranche retenue : le role Batterie, finie, plutot que la refonte de la mise en page a moitie (elle
touche les 2 200 lignes de l'editeur) ; la refonte devient la premiere etape de la chaine 5.
- Moteur inchange (0.18.0). Le chef calcule la batterie a chaque composition (`composerBatterie` dans `src/Chef.cpp` :
  composition en 4/4, cases doublees a deux mesures par accord comme pour la melodie) et la range dans la table
  (`Table::batterie`, 1 024 frappes au plus, dates en cases ; `alerteBatterie` hors 4/4). Basse et kick : Suit ou Evite
  recalent la basse posee avant la melodie (la melodie est jugee contre la basse jouee). Libre par defaut : la table
  d'un Set 0.1.x est la meme a l'octet (test).
- Reglages (declares apres tous les autres, `partie` reste le 33e) : `batterie_patron` (20 patrons, ordre fige
  `patronsDuPlugin`, menu par style `ordreDesPatrons`), `batterie_basse_kick` (Libre, Suit, Evite),
  `batterie_remplissage` (Aucun, 4, 8, Fin du cycle), `batterie` (la piste joue la batterie). Les trois premiers suivent
  la synchro des roles (pupitre <-> chef, `idsRoles` passe a 16). Pas dans les emplacements (SUPPOSE).
- Pourquoi `batterie` et pas une cinquieme valeur de `partie` : le device Max regle `partie` en k / 3 ; passer a 5
  valeurs aurait fait d'un pupitre Arpege (2/3) un pupitre Melodie dans le Set de test. Un geste sur `partie` ou `role`
  eteint `batterie` (dernier geste gagnant). La chaine 5 pourra remplacer les deux par un reglage "piste" a 16 valeurs
  (place pour Nappe, Contrechant) avec un nouveau device.
- Lecture : canal 10, force du patron telle quelle ; la piste Batterie joue seule meme en "Les quatre voix" ; le petit
  son interne ne la joue pas (accorde, il jouerait des hauteurs). Clip "Glisser la batterie" (canal 10).
- Interface : curseur Role a 5 crans (non attache, `PluginProcessor::choisirRole`), portee de percussion du pupitre
  Batterie (`Cycle::dessinerBatterie`), rangee Batterie du chef, cinq boutons de clip. Capture a 100 % et 200 % comparee
  a `docs/habillage.png` : couleurs, polices et controles de droz::ui, rien en dur.
- Verifie : routage (nouvelle `etapeV` : patrons, table, Libre a l'octet, Suit sur les kicks, 3/4, deux mesures par
  accord, reglage batterie et partie, pupitre Batterie a l'echantillon en blocs de 32 et 512, aucune allocation,
  changement de patron en lecture puis arret, clip, interface), ctest, pluginval niveau 5.
- Relecture par un second agent, corrections faites : "batterie" s'eteignait seulement par la minuterie quand
  `partie` bouge (l'export hors temps reel pouvait differer de l'ecoute) : suivi sur le fil audio, comme "role" (etat
  relu : "batterie" fait foi) ; glisser le curseur Role faisait passer `partie` par les roles intermediaires (applique au
  relache) ; info-bulles (Basse et kick sans effet avec "Suivre le motif" ou hors 4/4, defaut Rock simple) ; tests
  ajoutes (bascule sur le fil audio, etat d'avant 0.1.10). Laisse : le device Max ne sort pas de la Batterie en
  rechoisissant le role d'avant (question 12 de PALIER-4.md) ; remplissages sur un cycle qui n'est pas multiple de 4 ou
  8 (FICHE.md) ; reglages de la batterie hors des emplacements (SUPPOSE).
- Pas fait : portees empilees, + / x, panneau lateral (chaine 5) ; les accords ne lisent pas les accents (question 9) ;
  le device Max n'a pas de choix Batterie (ouvrir la fenetre de Compost) ; la batterie hors 4/4.
- Refus de la session : la tache planifiee V (trig_01Xpq2EgPWKgh7dori25KCzk) n'a pas pu etre desactivee au debut (le
  verrou a ete pose par la branche) ; a desactiver a la main si elle reste active.

Ordre d'ecoute (recap du matin), `recettes/ecoute/mp3/v-plugin-batterie.mp3` (sortie reelle du plugin : un chef aux
accords, un pupitre Basse pulsee, un pupitre Batterie, 8 mesures a 140 BPM chacun, synthese simple) :
1. Rock simple, Basse et kick Libre (la basse a chaque temps).
2. Rock simple, Suit, remplissage toutes les 4 mesures (la basse sur les kicks 1 et 3).
3. House, Evite, remplissage toutes les 4 mesures (la basse sur les contretemps entre les kicks).
Set de test dans Live : ajouter une piste MIDI avec Compost (Pupitre, Role Batterie dans la fenetre de Compost, le device
Max n'a pas ce choix) suivie d'un Drum Rack ; sur le chef, choisir un patron.
- Prochaine etape : chaine 5 (`paliers/CHAINE-5.md`), a lancer depuis la conversation DROZ LAB.

## Etape W : bandeau superieur et partition d'orchestre (2026-12-04), version 0.1.11

`paliers/CHAINE-5.md`, etape W ; retours de Fx sur la 0.1.10 (`DECISIONS.md`, 04/12). Avant de commencer : boucle lue
(rien depuis le 03/12), aucun commentaire sur l'artefact de la maquette ; main fusionnee en cours d'etape (gate
d'arpege a 10 % confirme par Fx, lectures de Claude confirmees : pour l'etape WB).
- Redemarrage (`redemarrage`, 49e reglage) : Instantane, Mesure, Cycle. Instantane = defaut d'une instance neuve ; un
  etat sans ce reglage (0.1.x) prend Mesure dans `setStateInformation` : il sonne pareil. Sur le fil audio : en
  Instantane, une table recue en lecture est prise au debut du bloc ; `memeJeu` compare ce que joue l'instance dans
  l'ancienne et la nouvelle (ligne du role, ou motif et hauteurs) : pareil, la table est prise sans rien couper (sinon
  chaque retouche d'un autre role ferait bafouiller toutes les pistes) ; different, note-off de tout puis la case en
  cours repart. Cycle : la table attend la fin du cycle de la table jouee.
- Muet par role (`muet_basse` ... `muet_batterie`, 50e a 54e) : lus par le fil audio (`muetsAudio`) ; un muet qui
  change sur un role que joue l'instance fait une reprise (tout coupe, la case repart sans le role muet). Publies par
  le chef avec les reglages des roles (`idsRoles` passe a 22, redemarrage compris) : les pupitres suivent, un
  changement sur un pupitre s'ecrit dans le chef. Pas ranges dans les emplacements (SUPPOSE).
- Portees posees : `PluginProcessor::portees` (bit par role, attribut `portees` de l'etat, pas un parametre),
  `poserPortee` retire (role muet) ou remet (il rejoue) ; le meneur les publie (`Partage::portees`) pour l'affichage
  des pupitres.
- Batterie dans l'Ecoute : `tambourOn` (canal 10) et huit voix `Tambour` rendues dans `rendreTemoin` : un sinus qui
  glisse et un bruit (xorshift seme par la note) passe-haut a un pole, chacun avec sa chute ; charley ferme qui coupe
  l'ouvert ; a l'arret tout s'eteint en 30 ms. Niveaux a l'oreille de Claude sur le rendu (kick le plus fort) : a
  regler avec Fx.
- Reglages de la batterie dans les emplacements (decision du 04/12) : `idsEmplacement` + 3. Un emplacement d'avant ne
  les a pas : il prend la valeur de l'etat (ils valaient pour tous les emplacements), pas le defaut ; regle generale
  dans la lecture des emplacements (un reglage absent de l'emplacement et present dans l'etat).
- Interface : `Cycle` devient la partition d'orchestre (`Portee.h`, `ligneJouee` : le modele de ce que joue un role,
  teste sans pixels ; `dessinerPorteeSeule`, `dessinerCleSeule`, `dessinerNoteJouee`). Lignes refaites seulement quand
  la table, les notes communes ou la mesure changent. `BoutonSon` (haut-parleur), "x", "+ Ajouter un role" sont des
  enfants de `Cycle`, places par `actualiser()`. Bandeau superieur : Mode, Sortie, Chiffrage, Port MIDI, Redemarrage,
  Ecoute (casque dessine), Taille (menu, 50 a 200 %, `echelleMin` 0,5), etat en deux lignes. Curseur Role retire
  (`choisirRole` au clic sur une portee).
- Ecarts a la consigne, voulus : le cadre du bas ne garde pas ses quatre rangees de la 0.1.10 : il montre les reglages
  du role choisi (comme le pupitre depuis 0.1.6), sinon cinq portees ne tenaient pas dans 780 points ; l'aide du clic
  au-dessus du cycle et le curseur Graine quittent la facade (info-bulles ; la graine reste un parametre). Durees en
  traits proportionnels, pas en figures de notes (question 13 de PALIER-4.md, avec 14 et 15).
- Device Max (`m4l/build.py`, regenere) : menu Role a cinq choix ; `t i i` puis `== 4` vers "48 x" (batterie) et
  `split 0 3` vers "33 k/3" (partie). Les rangs 33 et 48 sont verifies par un test. Pas essaye dans Live ni dans Max
  (pas d'acces ici) : a verifier par Fx, le .amxd est a recopier dans la User Library.
- Relecture par un second agent (lecture seule), corrections faites : device Max, le 48e reglage ne part plus au
  chargement du Set quand le menu n'est pas sur Batterie (objet `change` : une piste mise en Batterie dans la fenetre
  le restait-elle ? sinon un Set rouvert changeait de role) ; `portees` a 0 dans un etat retouche = toutes ; une frappe
  de batterie n'est plus reprise en route (changement de patron ou muet leve au milieu d'un pas : elle sonnait a cote
  du temps) ; niveaux de la batterie de l'Ecoute baisses de 3 dB (ecretage possible a 100 %) ; un role dont le muet
  est leve par un pupitre retrouve sa portee sur le chef. Trouve correct : pas d'allocation ni de verrou, pas de note
  pendue (Instantane, Cycle, muet, quatre voix), `memeJeu`, rangs des reglages, etat 0.1.10, synchro des pupitres.
  Laisse : l'Ecoute reste bornee par un ecretage dur (pas un limiteur) ; avec le device, sortir d'une Batterie choisie
  dans la fenetre demande de cliquer une portee (ou Batterie puis le role dans le menu du device).
- Verifie : routage (nouvelle `etapeW`, 14 controles ; le banc des tests d'avant se met en Mesure, ce que ces tests
  decrivent), ctest 8/8, pluginval niveau 5, `droz.py fiche-params`. Captures chef et pupitre a 100 % et 150 %,
  selecteur ouvert, portee retiree, comparees a `docs/habillage.png` (couleurs, polices et controles de droz::ui ; les
  icones composees dans le plugin sont a verser a droz::ui) et a la maquette (portees par role, nom cliquable,
  haut-parleur, x, +).
- Ecoute : `recettes/ecoute/mp3/w-ecoute-batterie.mp3`, le son de l'Ecoute seule, sans synthe : un chef aux accords, un
  pupitre Basse pulsee (Suit le kick), un pupitre Batterie, 120 BPM, 4 mesures de rock simple, 4 de house, 4 de funk,
  remplissage toutes les 4 mesures. A ecouter : la batterie s'entend-elle bien a cote des accords, les charleys ne
  sont-ils pas trop presents.
- A regarder dans Live : un Set 0.1.10 rouvert (Redemarrage sur Mesure, tout joue comme avant) ; une piste neuve
  (Instantane : changer d'accord en lecture s'entend tout de suite) ; cliquer les portees pour changer de role ; le
  haut-parleur d'une portee sur le chef fait taire la piste du pupitre ; le nouveau device Max, choix Batterie.
- Prochaine etape : WB (bandeau des motifs, selecteur d'accords en bandeau, nouveaux defauts ; gate d'arpege 10 %).

## Etape WB : bandeau des motifs, selecteur en bandeau, nouveaux defauts (2026-12-04), version 0.1.12

`paliers/CHAINE-5.md`, etape WB ; retours 8 a 15 de Fx sur la 0.1.10 (`DECISIONS.md`, 04/12). Avant de commencer :
boucle lue (aucune reponse depuis le 03/12), aucun commentaire sur l'artefact de la maquette, pas de "Reste de l'etape
W".
- Nouveaux defauts (instance neuve seulement) : `arpege_vitesse` 1/4, `arpege_gate` 10 %, `melodie_ambitus` 11 (le plus
  bas), `melodie_ornements` 0 % ; constantes `...Neuf` de `Chef.h`, a part des defauts du moteur (la structure
  `Reglages`, la recette et la ligne de commande gardent 1/16, 80 %, 12, 20 %). Un etat 0.1.3 et plus porte ses valeurs.
- Notes communes de la basse : `communes_basse` (55e reglage, propre a l'instance, Rejouees par defaut). Le fil audio
  choisit par canal (basse canal 1 : `communes_basse`, sinon `communes`) ; `tenirCommunes (role)` pour la partition et
  le clip. Un etat sans ce reglage prend la valeur de son `communes` (`setStateInformation`). `version_etat` reste 7.
  Lecture du retour 13 ("Basse : rejouer les notes tenues par defaut"), SUPPOSE, question 19 de PALIER-4.md. N'a
  d'effet que si la basse suit un motif plaque (les jeux de basse ont leur ligne).
- Bandeau des motifs : `glisses[role]` (un `juce::Slider` par role), `menuDuRole`, `clipDuRole`. Basse, arpege, melodie :
  `SliderAttachment` sur le reglage. Accords et batterie : `echelleDesMotifs` / `echelleDesPatrons` (`Chef.cpp`, tous
  du simple au dense par attaques par mesure, a egalite l'ordre du menu) et une `ParameterAttachment` qui traduit
  position <-> rang (le reglage garde le rang du motif : rien ne change pour l'etat ni l'automation). Menus de la
  basse, de l'arpege et de la melodie avec intitules : l'attache de JUCE compte les options sans les intitules (lu
  dans `juce_ComboBox.cpp`), donc l'ordre des valeurs suffit. La densite de la melodie passe du curseur a crans au
  couple curseur + menu, comme les autres roles. `Contenu::clic` : un clic sur le nom d'un role le choisit.
- Mise en page (1100 x 780 inchange) : bandeau des motifs 138 points (chef : cinq colonnes de 64, puis les autres
  reglages du role, 50), 80 sur un pupitre ; selecteur 102, fixe. La partition d'un chef passe d'environ 390 a 290
  points : cinq portees tiennent a interligne reduit (5 a 6 au lieu de 8). Les noms des lignes de la batterie gardent
  46 points de large meme a petit interligne. A revoir a l'etape X, qui refait le haut de la page.
- Ecarts a la consigne, voulus : Accords (longueur du cycle), Sons et Duree ne sont visibles que quand la portee
  Accords est choisie (seconde rangee du bandeau), plus de place ailleurs avant l'etape X (question 17) ; "Notes
  communes" n'est plus montre pour l'arpege, la melodie ni la batterie (sans effet sur leurs lignes) ; les cinq clips
  deviennent de petits boutons "Clip" pres du nom de chaque role (tirables sans changer de role).
- Selecteur (`Selecteur`) : toujours visible sur un chef ; `ouvrir (-1)` = la palette. `reconstruire` ne refait les
  boutons du mode et des emprunts que si leur liste ou l'ecriture change ; les cartes de suggestions d'avant restent,
  desactivees (35 %), jusqu'a `relever`. `BoutonTirable` (l'ancien `BoutonClip`, generalise) : au-dela de 6 points,
  `Selecteur::glisser` lance le glisser de JUCE (`DragAndDropContainer` = l'editeur, description "compost-accord:" +
  chiffrage classique, carte dessinee a l'echelle de la fenetre). `Cycle` est la cible (`DragAndDropTarget`) : `visee`
  (cadre clair epais), `depot` -> `PluginEditor::poserAccord` (plus tard sur le fil de message : garde l'accord,
  choisit la case, dit l'erreur). Un lacher ne libere jamais une case.
- "Conduite des voix" : nom garde ; la phrase du choix courant est ecrite a cote du curseur (`phraseConduite`),
  l'info-bulle dit les deux. Autres noms proposes a Fx : question 20.
- Tests : `etapeWB` (voir FICHE.md, "Comment on verifie") ; le banc remet les reglages des 0.1.x
  (`reglagesDAvantWB`), les tests d'avant decrivent ces versions. Le glisser a la souris lui-meme n'est pas teste (pas
  de souris sous xvfb) : la cible, le depot et la pose le sont. A essayer par Fx dans Live : glisser un accord du
  bandeau sur une case, a 100 % et a une autre taille (la carte suit-elle bien la souris ?).
- Verifie : ctest 8/8 (routage : 0 echec), pluginval niveau 5, `droz.py fiche-params`. Captures regardees
  (`compost-wb-chef-palette`, `-chef-100` case choisie, `-chef-attente` suggestions attenuees, `-chef-150`,
  `-pupitre-100`) et comparees a `docs/habillage.png` : fond, cadres, polices, curseurs, menus et boutons de droz::ui,
  orange seulement pour ce qui joue ou ce qui est regle (case jouee, role de la piste, valeur des curseurs, filet de
  probabilite).
- Ecoute : `recettes/ecoute/mp3/wb-defauts.mp3`, le son de l'Ecoute seule : chef aux accords, pupitres Basse, Arpege et
  Melodie, 120 BPM, case 2 imposee (VI6, meme basse que la case 1). Quatre mesures avec les reglages d'une instance
  0.1.11 (arpege en doubles croches liees, basse tenue sur deux mesures, ornements 20 %), puis quatre avec ceux d'une
  instance neuve 0.1.12 (arpege en noires tres detachees, basse rejouee a chaque accord, melodie sans ornement).
- Relecture par un second agent (lecture seule), corrections faites : les rappels des curseurs de motif sont vides
  dans le destructeur de l'editeur (fenetre fermee en plein glisser : `onDragEnd` appelait une attache deja detruite) ;
  un accord tire puis lache sur son propre bouton n'est plus un clic (il gardait ou liberait la case) ; un bouton
  grise ne se tire pas ; l'etat allume des suggestions attenuees suit la case ; info-bulle et curseur main sur le nom
  des roles ; la carte du glisser prend l'echelle de la page seule ; le test de l'etat 0.1.11 fait jouer la basse (4
  voix, note commune imposee) et compte les boutons crees. Trouve correct : pas d'allocation ni de verrou ajoutes,
  canal de la basse, rangs des reglages, emplacements et pupitres inchanges, pas de boucle entre curseur, attache et
  menu, generations des suggestions, mise en page a 1100 x 780 sans chevauchement.
  Laisse, a savoir : dans un Set 0.1.x ou "Notes communes" est automatise, l'automation ne touche plus la basse (elle
  garde la valeur du chargement, `communes_basse`) ; au clavier, un curseur de motif change le reglage sans geste
  d'automation (comme l'attache de JUCE).
- NOTES.md approche la limite de la Release (125 000 caracteres, docs/PIEGES.md) : a la prochaine etape, sortir les
  etapes A a K dans un journal a part, comme `JOURNAL-PALIER-1.md`.
- Prochaine etape : X (banque de progressions, formes du morceau, tonalite et mode).
