# Compost

Responsable : fx


> Etape AC de la chaine 6 faite (05/12, Compost 0.1.21, moteur 0.21.0) : la melodie chante au-dessus des accords
> (fenetre calee sur leur voix haute, zero doublure ou croisement sur les temps forts des 76 recettes, avant 617), un
> seul sommet par phrase, velocites qui suivent la phrase. A ecouter : `recettes/ecoute/mp3/ac-avant-apres.mp3`. Voir
> "Etape AC" en fin de fichier. Suite de la chaine : AD (cadences). L'epuration de l'interface attend toujours les
> reponses de Fx a `paliers/PALIER-5.md` section 6 (maquette https://claude.ai/artifact/CPAo5yVtzpdeW29pxGAAYK ).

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
| 2. Premier plugin 0.1 | chef et pupitre, progression, voicings, basse, glisser-deposer (`paliers/PALIER-2.md`) | clos le 2026-12-03 (0.1.0, etape K) |
| 3. Basse, arpeges, melodie | lies aux accords (`paliers/PALIER-3.md`) | fait le 2026-12-03 (etapes L a P, 0.1.2 a 0.1.5) ; suite en chaines 4 et 5 |
| 4. Forme et espace | gabarits de forme, modulation, tension, vues (`paliers/PALIER-4.md`) | en cours : batterie, partition d'orchestre, formes et parties, macros, duree par case, edition des notes, melodie phrasee (chaines 4 et 5, 0.1.6 a 0.1.18) ; correctifs de l'audit (AA, 0.1.19) ; courbe de tension, forme qui pilote la musique, modulation : chaine 6 (AE, AI) |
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
- v0.1.13 (2026-12-04) : etape X de la chaine 5 (forme du morceau et bande des parties a la place des emplacements,
  Enchainer, tonalite et mode sur leur ligne, banque de progressions : etiquettes de style, recherche). Detail en fin de
  fichier.
- v0.1.14 (2026-12-04) : etape XM de la chaine 5 (bandeau des 8 macros, pages, apprentissage, de seme et annulable).
  Detail en fin de fichier.
- v0.1.15 (2026-12-04) : etape Y de la chaine 5 (duree et motif par case, accords de 4 mesures par defaut, gate des
  accords ; ornements d'accords reportes). Detail en fin de fichier.
- v0.1.16 (2026-12-04) : etape YB de la chaine 5 (dix jeux de basse, vitesse de la batterie /4 a x4 ; reglages
  pratiques de la batterie et Ternaire cadres, a trancher). Detail en fin de fichier.
- v0.1.17 (2026-12-04) : etape Z de la chaine 5 (edition des notes dans la portee : une note des Accords glissee
  devient une note imposee, la conduite se refait autour ; annuler, liberer). Detail en fin de fichier.
- v0.1.18 (2026-12-04) : etape ZM de la chaine 5, la derniere (melodie : rondes, forme de la phrase, notes de passage,
  silences, notes liees, glide, etendue en notes). Fin de la chaine 5. Detail en fin de fichier.
- v0.1.19 (2026-12-05) : etape AA de la chaine 6 (correctifs de l'audit du 05/12, sans changer la mise en page).
  Detail en fin de fichier.
- v0.1.20 (2026-12-05) : etape AB2 de la chaine 6 (premiere tranche de l'interface epuree). Detail en fin de fichier.
- v0.1.21 (2026-12-05) : etape AC de la chaine 6 (la melodie chante au-dessus des accords, moteur 0.21.0). Detail en fin
  de fichier.
- v0.0.2 (2026-12-01) : le clip depose porte son nom (role et tonique) au lieu de "Track 0".
- v0.0.3 (2026-12-02) : retouches apres l'ecoute du 0.1 (etape A de la chaine des retours, voir le journal).
- Essaye dans Live 12.4.16 le 2026-12-01 : voir "Ce que le palier 0 a appris".

## Decisions (Fx, 2026-12-01)

La liste complete, datee et sourcee, qui fait foi : `DECISIONS.md`. Resume des decisions de depart ci-dessous ; depuis :
partition d'orchestre et pupitres (03/12), palier 4 et chaine 5 (04/12 : batterie, macros, formes, duree par case,
edition des notes, melodie phrasee), continuite des Sets non exigee (04/12), retours sur la 0.1.18 et audit (05/12 :
interface a epurer d'apres le retour de Fx du 06/12, beaute musicale d'abord, `paliers/CHAINE-6.md`).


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

## Etapes A a K (2026-12-02 et 2026-12-03)

Deplace dans `JOURNAL-ETAPES-A-K.md` (le 2026-12-04, etape X : limite de taille de la Release).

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

## Etape X : banque de progressions, formes du morceau, tonalite et mode (2026-12-04), version 0.1.13

- Avant tout : boucle lue (aucune reponse depuis le 03/12), aucun commentaire sur l'artefact de la maquette, pas de
  "Reste de l'etape WB". Garde d'ordre : PR 125 (WB) fusionnee a 12:18 UTC ; verrou pose a 12:19.
- Banque (retours 4 et 5 du 03/12, 6 du 04/12 ; PALIER-4.md 4.4) : 12 etiquettes (`etiquettes`, TextButton de droz::ui)
  qui ne sont que les poids `poids_...` : clic = 100 % ou 0 % (`basculerStyle`), un poids partiel (etat d'avant, "un
  peu de" 35 %) allume et s'ecrit ("Latin 35 %"). "Style" et "Un peu de" retires. Aucune allumee : tous les styles a
  parts egales (`compost_plugin::poidsEffectifs`, applique a la lecture des parametres et des emplacements ; le moteur
  et `recetteDe` refusent toujours des poids tous nuls). Noms courts sur les etiquettes (`nomEtiquette`), complets dans
  l'info-bulle. La liste est inchangee (ListeVue du chef) : le test la compare ligne a ligne a `compost::navigateur`.
  Recherche rapide (`ListeProgressions::chercher`, `contient`) : accords a la suite, le dernier en debut de chiffrage,
  ecriture affichee ou classique, majuscules comptees. Le menu de filtre par style disparait ; `filtreStyle` reste dans
  l'etat (les tests d'avant le reglent) et un etat qui le porte montre "Style X seulement x" pour l'enlever. Commune ->
  Rare et le de en bas de la banque.
- Formes (PALIER-4.md 6, decision du 04/12 question 5) : `forme` (56e, entier 0 a 31 = numero de la forme dans la base,
  pas un rang de menu ; nom par `withStringFromValueFunction`) et `enchainer` (57e). `planDeForme` (cache par numero,
  forme inconnue = Boucle), `choisirPartie`, `choisirForme` (geste, puis premiere partie), `synchroniserForme`
  (minuterie, apres `synchroniserEmplacement`). `BandeParties` : composant dessine avec les couleurs et polices de
  droz::ui (comme Crans), une case par partie, pleine pour la partie jouee, cernee pour les autres passages du meme
  emplacement, corps 8,5 si le nom ne tient pas. Menu des formes classe par `formesClassees` avec les poids (refait
  seulement quand les poids changent). Accents ajoutes a l'affichage (`accentuer` : Pre-refrain, Montee, Theme,
  composee) : la base les ecrit sans accents.
- Enchainer : pendant la derniere case du cycle joue (`vuCase`, `vuCases`), le chef passe a l'emplacement de la partie
  suivante et `Chef::auCycle` passe a vrai : les tables publiees portent `Table::auCycle` (diffusees aux pupitres). Le
  fil audio ne prend une table `auCycle` qu'au retour du cycle (ni en Instantane, ni en Mesure avant), et pose alors
  `origine` (debut de la grille des cases, en noires) a cette date : la partie commence a sa premiere case meme si le
  cycle d'avant avait une autre longueur. Un depart ou un saut remet `origine` a 0 (comme avant). Le drapeau tombe
  quand le fil audio a pris une table `auCycle` (`vuAdoptionsAuCycle`) ou si on arrete ; un nouveau passage attend une
  case autre que la derniere (arret puis reprise dans la derniere case : la partie n'est pas sautee). Meme emplacement
  (Refrain, Refrain) : rien a recomposer. SUPPOSE : une partie dure un tour de son cycle.
- Mise en page : page de 1100 x 880 (780 avant) ; forme sous le bandeau ; a gauche Tonique et Mode (libelle "Mode",
  reglage `gamme`) puis la partition (354 points de haut contre environ 290 en 0.1.12) ; a droite la banque (360 de
  large, de la forme au selecteur). `tailleDepart` : une taille au rapport 1100/780 garde son echelle ; tolerance du
  rapport portee a 0,02 (le test commun agrandit de 60 x 40 et attend la meme taille au rechargement).
- Tests : `etapeX` (voir FICHE.md, "Comment on verifie"). Mis a jour : tailles (880), nombre de reglages (`>= 55` dans W
  et WB, 57 dans X). Le rendu MP3 de l'Ecoute vient du test d'Enchainer (`COMPOST_CAPTURE`).
- Relecture par un second agent (lecture seule), corrections faites : une partie commence a sa premiere case quand les
  cycles n'ont pas la meme longueur (`origine` ; le test essaie 2, 3 et 4 cases) ; drapeau baisse a l'adoption et pas a
  la premiere case vue (chef lent) ; pas de passage repete apres un arret dans la derniere case ; plan de forme copie
  dans `synchroniserForme` et `choisirPartie` (une automation de `forme` ne le change plus en route) ; menu des formes
  pas reclasse a chaque tic.
- Verifie : ctest 8/8, pluginval niveau 5 (SUCCESS), `droz.py fiche-params`. Captures regardees (`compost-x-chef-100`,
  `-chef-150`, `-pupitre-100`, `-recherche`) et comparees a `docs/habillage.png` : fond, cadres, polices, menus,
  boutons et cases de droz::ui, orange seulement pour ce qui joue ou ce qui est regle (partie jouee, etiquettes
  allumees, case jouee).
- Ecoute : `recettes/ecoute/mp3/x-enchainer.mp3`, l'Ecoute d'un chef en 4 voix (basse et accords), forme
  couplet-refrain enchainee : intro (do, 2 accords), couplet (re, 4), refrain (mi, 4), couplet, refrain, refrain, outro
  (sol, 3), puis l'intro et le couplet qui reviennent. A ecouter : chaque partie entre sur sa premiere case, au retour
  du cycle, sans note coupee ni trou.
- A essayer par Fx dans Live : Enchainer sur un Set avec pupitres (les pupitres suivent-ils la partie au bon moment ?),
  un pad par partie (reglage Emplacement), la recherche au clavier dans la banque.
- Petit defaut vu, pas touche : la phrase d'un pupitre dit "Pupitre de les accords" (nomDuRole avec article).
- Prochaine etape : XM (bandeau des 8 macros) ; la page aura besoin d'environ 50 points de plus ou d'une partition plus
  basse.

## Etape XM : bandeau des 8 macros (2026-12-04), version 0.1.14

- Avant tout : boucle lue (aucune reponse depuis le 04/12 10:00), aucun commentaire sur l'artefact de la maquette, pas
  de "Reste de l'etape X". Garde d'ordre : PR 128 (X) fusionnee a 13:13 UTC ; verrou pose a 13:2x UTC.
- Sources lues le 04/12 : Live 12, manuel, chapitre 24 "Instrument, Drum and Effect Racks" (Macro Controls : Map, une
  macro sur plusieurs reglages, Min / Max par assignation, Min au-dessus de Max = inverse, Rand qui tire les macros
  assignees, variations) ; Bitwig Studio, guide, "MIDI Controllers" (Remote Controls : 8 controles par page, pages de
  preset, assigner = cliquer le controle puis le reglage). Repris : Map par un geste, plages, inversion, de sur les
  seules macros assignees, pages de 8. Pas repris : nom et couleur propres a la macro, variations (le de et les
  emplacements en tiennent lieu), Live grise le reglage pilote (ici il reste reglable : dernier geste gagnant).
- `src/Macros.h/.cpp` (`compost_plugin::Macros`, cree a la fin du constructeur du processeur) : 4 pages de 8 macros,
  cibles (id, min, max normalises), 6 par macro. Ecoute tous les parametres (`AudioProcessorParameter::Listener`) :
  `parameterValueChanged` (fil audio possible, atomiques seulement) note la date d'un changement hors geste, hors
  ecriture d'une macro et hors ecriture du plugin (`Macros::Interne`, pose autour des synchronisations de la minuterie
  et de setStateInformation) : c'est l'hote ; `tenuParHote` = moins de 2 s. `parameterGestureChanged` compte les gestes
  et note le reglage touche pendant l'apprentissage ; l'assignation se fait dans `suivre()` (pas sous le verrou des
  rappels de JUCE). `suivre()` (minuterie du processeur, avant les synchronisations, pas pendant un chargement) : une
  macro qui a bouge ecrit ses cibles (geste complet, au pas du reglage), sauf celles que l'hote tient ou qu'on tire.
  `recaler` pose une macro sur son premier reglage (instance neuve, page, premiere cible, etat d'avant XM), sauf si
  l'hote l'automatise. De : SplitMix64 du numero du tirage et de la macro, au centieme ; Annuler remet les reglages
  (sauf ceux de l'hote) puis les macros sans effet ; l'historique se vide au changement de page.
- Etat : enfant `MACROS` (page, tirage, PAGE > MACRO > CIBLE), retire de l'arbre avant replaceState, relu avec
  tolerance (page hors bornes, reglage inconnu ou macro ignores, valeurs non finies) ; `apresChargement` : les macros
  relues ne s'appliquent pas. Pas de changement de `version_etat`.
- Interface : `BandeMacros` (PluginEditor.h), sous le bandeau superieur, chef et pupitre (voir FICHE.md, Interface). La
  page reste a 1100 x 880 : la partition passe de 354 a 290 points (le test de l'etape X demande 280 au lieu de 300).
- Corrige au passage : un clic sur une option d'un curseur a crans (`Crans::mouseUp`) n'etait pas un geste pour l'hote
  (l'attache de JUCE ne fait begin / end qu'au glisser) : il passe par `ScopedDragNotification`.
- Relecture par un second agent (lecture seule), corrections faites : l'apprentissage ignorait les ecritures de la
  minuterie mais pas celles du plugin (Enchainer, demandes des pupitres) ; une macro n'ecrit plus un reglage qu'on tire
  (gestes comptes) ; assignation sortie du rappel de geste ; une macro automatisee ne se recale pas ; un
  reapprentissage garde la plage reglee ; Annuler laisse les reglages de l'hote. Laisse, a savoir : si un hote charge
  l'etat hors du fil de message pendant que la minuterie lit les pages, une course reste possible (Live charge sur le
  fil de message) ; apres un rappel d'emplacement, les macros ne sont pas recalees (le premier mouvement fait sauter le
  reglage vers la plage).
- Echec en CI (Linux) corrige : la date d'un changement de l'hote etait notee `compteur | 1`, donc parfois une
  milliseconde dans le futur, et l'ecart non signe debordait (le reglage n'etait pas tenu). Ecart signe (`recent`).
- Verifie : ctest, pluginval niveau 5 (SUCCESS), `droz.py fiche-params`. Captures regardees (`compost-xm-chef-100`,
  `-detail`, `-assigner`, `-de`, `-chef-150`, `-pupitre-100`) et comparees a `docs/habillage.png`.
- Pas de rendu MP3 : le son ne change pas (les macros ecrivent dans les reglages existants).
- A essayer par Fx dans Live : mapper Macro 1 a un bouton du controleur, Assigner sur un curseur, le de ; une macro
  automatisee dans l'arrangement ; ce que fait Live quand une macro bouge un reglage qui a sa propre automation.
- Prochaine etape : Y (duree et motif par case).

## Etape Y : duree et motif par case, 4 mesures, gate des accords (2026-12-04), version 0.1.15

- Avant tout : boucle lue (aucune reponse depuis le 04/12 10:00), aucun commentaire sur l'artefact de la maquette, pas
  de "Reste de l'etape XM". Garde d'ordre : PR 130 (XM) fusionnee a 15:58 UTC. Le relais XM -> Y avait ete refuse
  (bloc retire du haut de ce fichier) ; Y a demarre a 17:02 UTC (verrou).
- Sources lues le 04/12 (cadrage des ornements) : Wikipedia, "Nonchord tone" (appoggiature : approchee par saut,
  resolue par degre, accentuee ; anticipation : "une note du second accord jouee tot" ; retard, broderie, echappee) ;
  Wikipedia, "Added tone chord" (add2/add9, add4, add6, 6/9 : une note ajoutee sans la septieme).
- Moteur : `compost::rythmerAccords` (motifs.h) joue chaque accord avec sa date, sa duree et son motif ; `rythmer` en
  est le cas uniforme (memes notes qu'avant, tests du moteur verts).
- Plugin, `Chef` : `ParCase` (duree et motif de chaque case, dans `Reglages`) ; `decouper` repete chaque accord de la
  composition en cases d'une unite (pgcd des durees en demi-mesures) quand les durees different ; sections comptees
  comme le moteur (cases / accords par mesure) ; table : `decoupee`, `suite`, `longueur`, `caseDe`, `motifDe`, motifs
  `autres` (un par motif different) ; `casesMax` 16 -> 64 ; `appliquerGate` raccourcit les frappes. 4 mesures : la
  repetition de la melodie et de la batterie (`mpa` fois), `noiresParCase`, la portee (alterations par mesure) vont
  jusqu'a 4. Une basse tenue fusionne ses notes sur les cases d'un meme accord.
- Lecture : `bornesAccord` ; le motif d'une case se lit depuis le debut de son accord, jusqu'a sa fin ; `entrerCase`
  avec `continuer` ne rejoue pas ce qui sonne dans la suite d'un accord (un saut ou un depart, si). Une nouvelle table
  prise au milieu d'un accord coupe ce que l'ancienne tenait au-dela (relecture). `memeJeu` compare les champs par case.
- Etat 8 : `d0` a `d7`, `m0` a `m7` dans CASES et chaque emplacement (absents : 0) ; `accords_gate` (66e reglage, dans
  les emplacements et la synchro des pupitres, absent : 100 %). `duree_accord` : "4 mesures" en fin de liste, defaut
  neuf. A savoir : une automation ou un mappage de `duree_accord` enregistre en valeur normalisee se decale (3 -> 4
  valeurs), de meme les plages des macros posees sur lui ; l'etat garde la valeur.
- Interface : menus "Duree" et "Motif" de cet accord dans le bandeau du selecteur (sous les accords du mode, a cote de
  la saisie) ; coin creux sur le chiffrage d'une case qui differe ; boite d'un accord sur toutes ses cases ; Duree des
  accords en menu, curseur Gate dans les autres reglages des Accords.
- Tests : `etapeY` (FICHE.md, "Comment on verifie") ; les tests d'avant remettent 1 mesure (`reglagesDAvantY`).
- Relecture par un second agent (lecture seule), corrections faites : sections de la grille decoupee (la melodie se
  taisait a 4 mesures avec une case de 2), table prise au milieu d'un accord (l'ancien accord sonnait sous le nouveau),
  portee bornee a 2 mesures, boite recalculee sur une copie de table a chaque case. Laisse : a 4 mesures dans une mesure
  de plus de 8 noires, la grille des lignes plafonne a 32 noires (comme avant au-dela de 16 noires a 2 mesures).
- Verifie : ctest, pluginval niveau 5 (SUCCESS), `droz.py fiche-params`. Captures regardees (`compost-y-chef-100`,
  `-chef-150`) et comparees a `docs/habillage.png` : couleurs, polices et menus de droz::ui, l'orange seulement pour ce
  qui joue ou ce qui est regle.
- Ecoute : `recettes/ecoute/mp3/y-avant-apres.mp3`, l'Ecoute d'un chef en 4 voix a 110 BPM, accords d'une mesure :
  8 mesures comme avant, puis la case 2 sur 2 mesures (un seul accord, pas rejoue), la case 1 en croches (son motif),
  gate 60 % (plus detache). A ecouter : la case longue tient sans attaque au milieu, rien ne pend a l'arret.
- A essayer par Fx dans Live : une instance neuve (4 mesures), Duree et Motif d'un accord depuis le bandeau, le Gate.
- Prochaine etape : YB (basse et batterie) ; les ornements d'accords restent (en tete de ce fichier).

## Etape YB : jeux de basse, vitesse de la batterie (2026-12-04), version 0.1.16

- Avant tout : boucle lue (aucune reponse depuis le 04/12), aucun commentaire sur l'artefact de la maquette. Garde
  d'ordre : PR 135 (Y) fusionnee a 18:01 UTC ; verrou pose a la suite. Le "Reste de l'etape Y" (ornements d'accords)
  touche aux accords : il reste en tete pour l'etape qui les reprendra.
- Sources lues le 04/12 (liste dans PALIER-4.md 7.3) : LANDR, Yamaha (deux pages), Wikipedia Tumbao et Boogie, Guitar
  World, Dummies, Puget Sound, Attack Magazine, Open Music Theory ; Drive DROZ, "FLX_MIDI v1 - spec et montage" (macro
  Vitesse : ClipRate, /4 a x4). Le patch Max "cliprate" n'a ete trouve ni dans le depot ni dans le Drive (seule sa spec).
- Moteur : `JeuBasse` gagne au bout croches, contretemps, pedale, fondamentale-quinte-octave, arpege-1-3-5, poussee,
  reggae, tumbao, funk, shuffle (regle `basse-jeu-dessins`) : un dessin d'une mesure de 4 temps cale sur la mesure,
  coupe a la fin de la case ; pedale liee sur tout le cycle ; le tumbao n'anticipe l'accord suivant qu'a la fin de
  l'accord, et l'approche ne remplace pas son anticipation. `ReglagesBatterie::vitesse` (regle `batterie-vitesse`) :
  la boucle par mesure de `jouerBatterie` passe a une table (date en tics, instrument) ; x1 = l'ancien code frappe pour
  frappe (verifie par le relecteur sur les 20 patrons, 4 remplissages, 5 decoupages ; seules 40 dates du shuffle
  changent au dernier chiffre du flottant). Recette : `roles.batterie.vitesse` ("/4" a "x4"), le rapport la dit.
- Plugin : "basse_jeu" a 16 valeurs (les 6 d'avant inchangees) ; menu par familles (`ordreDesJeuxBasse`) et curseur
  du plus simple au plus dense (`echelleDesJeuxBasse`). "batterie_vitesse" (67e reglage, /4 a x4, x1), dans les
  emplacements et la synchro des pupitres, en crans dans les autres reglages de la Batterie. La ligne de batterie de la
  table passe a 4096 notes (`notesBatterieMax`) : 8 accords de 4 mesures du patron le plus dense a x4 tiennent.
  Pas de changement de `version_etat` : un etat d'avant n'a pas la vitesse et joue x1.
- A savoir : une automation ou un mappage de "basse_jeu" enregistre en valeur normalisee se decale (6 -> 16 valeurs),
  comme "duree_accord" a l'etape Y ; l'etat garde la valeur. La macro "Jeu de basse" (page Rythme) balaie l'ordre des
  valeurs, pas l'echelle du curseur. En "Basse et kick" Suit ou Evite, la basse prend le rythme du kick sur les cibles :
  la pedale et les dessins se perdent (voulu, mais sans remarque).
- Tests : moteur (`basse-jeu-dessins`, `batterie-vitesse`), plugin (`etapeYB`) ; le test du curseur de basse de l'etape
  WB suit l'echelle ; le test d'etat de l'etape V compte 5 reglages "batterie..." retires.
- Relecture par un second agent (lecture seule, banc comparant l'ancien et le nouveau `batterie.cpp`), corrections
  faites : dessins cales sur la mesure (avec deux accords par mesure, la seconde moitie perdait le "et" du 4, la quinte
  du reggae, l'anticipation du tumbao), anticipation du tumbao seulement a la fin d'un accord long, approche qui
  effacait l'anticipation, capacite de la batterie (2048 -> 4096).
- Verifie : ctest, pluginval niveau 5 (SUCCESS), `droz.py fiche-params`. Captures regardees (`compost-yb-basse`,
  `-batterie`, `-batterie-150`) et comparees a `docs/habillage.png` : crans et menus de droz::ui, la Vitesse a cote de
  Basse et kick.
- Ecoute : `recettes/ecoute/mp3/yb-basse-jeux.mp3` (les dix jeux dans l'ordre croches, contretemps, pedale, 1-5-8,
  1-3-5, poussee, reggae, tumbao, funk, shuffle ; 8 mesures chacun en la eolien, i VI III VII, avec une batterie du
  style) et `yb-batterie-vitesses.mp3` (rock simple /4, /2, x1, x2, x4, basse qui suit le kick). A juger : les rythmes
  deduits (reggae, tumbao, funk, shuffle), et si x4 reste utile ou devient du bruit.
- Cadre sans construire (PALIER-4.md 7.3, questions 24 a 27) : reglages pratiques de la batterie (Swing et Force des
  fantomes recommandes), bouton Ternaire (un reglage de piste qui deplace les secondes croches au tiers de temps dans
  tous les roles) : a mettre en tete de CHAINE-6.md (il touche les cinq roles).
- A essayer par Fx dans Live : les jeux Tumbao et Shuffle sous une batterie bossa et shuffle, la Vitesse x2 sur un
  patron trap ou house.
- Prochaine etape : Z (edition des notes dans la portee).

## Etape Z : edition des notes dans la portee (2026-12-04), version 0.1.17

- Avant tout : boucle lue (aucune reponse depuis le 04/12 18:00), aucun commentaire sur l'artefact de la maquette, aucune
  note non lue sur la fiche Regis "generateur-harmonique". Garde d'ordre : PR 138 (YB) fusionnee a 19:23 UTC ; verrou
  pose a la suite. Le "Reste de l'etape Y" (ornements d'accords) reste en tete : Z ne touche pas a la lecture des accords.
- Sources : DECISIONS.md, Partition (2026-12-02 : "une note deplacee devient une contrainte et la conduite se refait
  autour") ; paliers/CADRAGE-PARTITION.md, etape 3 (une note imposee impossible est refusee avec la regle en cause) et
  SUPPOSE (contrainte de la conduite, pas ecriture directe dans la table) ; PALIER-4.md 4.7 volet 3.
- Moteur : `NoteImposee` (accord, voix ou -1, hauteur) dans `DemandeVoix::imposees` ; `realiser` ne garde que les
  dispositions candidates qui la portent (dans la couche de l'accord : un accord tenu la partage), le plus court chemin
  fait le reste. Refus (regle `voix-note-imposee`, ajoutee a savoir/regles/voix.json, niveau I) : pas d'accord ou de voix
  a ce rang, pas un son de l'accord, hors tessiture, aucune disposition qui la porte. Recette : `voix.imposees`
  (FORMAT.md). Liste vide : rien ne change (recettes de reference identiques ; version du moteur pas montee, comme aux
  etapes d'avant : elle est dans les rapports de reference).
- Plugin : `ParCase::note` (hauteur par case et par voix, 0 = libre) et `noteSur` (cle "accord@tonique.gamme") ;
  `notesQuiValent` ne passe a la recette que les notes dont la case joue la meme cle (sinon elles dorment) ; `recetteDe`
  les ecrit a chaque passage du cycle dans la section. `composerTable` : une composition refusee a cause d'elles est
  refaite sans, l'alerte le dit ; `Table::imposees` marque les voix jouees telles quelles. Processeur : `imposerNote`
  (verifie d'abord la conduite par `conduitePossible`, sur le fil de message, puis ecrit sous `verrouCases` si rien n'a
  bouge entre-temps), `libererNote`, `annulerNote` (32 au plus, vide au changement d'emplacement ou d'etat). Etat :
  `n0` a `n7`, `ns0` a `ns7` dans CASES et les emplacements, lecture tolerante ; pas de changement de `version_etat`.
- Interface (`Cycle`) : prise d'une tete de la portee Accords (de la derniere dessinee a la premiere ; a l'unisson, la
  voix la plus haute), glisser = aimantation sur le son de l'accord le plus proche (`cibleSous`, on l'entend, son nom
  s'ecrit), lacher = `deposerNote` ; table changee pendant le glisser : refus dit. Note imposee cerclee d'orange (aussi
  quand la portee fusionne une note commune tenue ou un unisson : `imposeesSous` regarde toutes les cases de la note) ;
  double-clic : liberee ; bouton "Annuler la note" en haut a gauche ; message sous les chiffrages (refus 9 s).
- Relecture par un second agent (lecture seule), corrections faites : notes communes tenues et unissons (cercle,
  double-clic et prise sur la bonne voix), une autre tonique ne fait plus ignorer toutes les notes (cle avec tonique et
  mode), course avec un etat recharge pendant la verification, table changee pendant le glisser, Annuler sans rien a
  annuler, alerte ajoutee a celle d'une ligne refusee, message de refus raccourci a sa raison. Laisse, a savoir : la
  verification compose sur le fil de message (quelques millisecondes pour 4 a 8 accords, pas mesure dans Live) ; une note
  tenue d'un accord au suivant n'a qu'une tete, on ne peut prendre que celle de la premiere case.

## Etape ZM : melodie, phrase, fin de la chaine 5 (2026-12-04), version 0.1.18

- AVANT TOUT : aucune reponse de Fx depuis midi (lire_reponses, vrac compris), aucun commentaire sur la maquette, aucune
  note non lue sur "generateur-harmonique". Garde d'ordre : PR 141 (Z) fusionnee a 20:58 UTC ; verrou pose a la suite.
  Le "Reste de l'etape Y" (ornements d'accords) reste en tete : ZM ne touche pas aux accords ; il passe en tete de
  CHAINE-6.md.
- Sources lues le 2026-12-04 : Open Music Theory, The sentence (fragmentation, "accelerated melodic rhythm" dans la
  continuation) et Phrase archetypes (periode : idee de base et idee contrastante ; "Increased rhythmic activity") ;
  Berklee Online, Mastering Melody (repetition, contraste de longueurs de notes, "rest space") ; Attack Magazine,
  Legato synths (un synthe mono ne glisse que si les notes se chevauchent). Liens dans savoir/regles/lignes.json.
- Moteur (`ReglagesMelodie`) : `DensiteMelodie::rondes` au bout de l'enum (noms de recette inchanges) ; `FormePhrase`
  (egale, ab, aaba, abac, periode, sentence, melangee) : la densite de chaque mesure vient de sa lettre ; `passage`,
  `silences` (chances), `liees`, `glide`. Ordre apres les ornements : passage, silences, liees, glide. Trois usages de
  hasard nouveaux (10 forme, 11 passage, 12 silence). Defauts = la melodie d'avant a la note pres (recettes de reference
  inchangees). Cinq regles ajoutees (melodie-forme, -passage, -silences, -liees, -glide), FORMAT.md, rapport (seulement
  ce qui differe des defauts).
- Ce qui a ete essaye et change : notes de passage d'abord sur la seconde moitie de la note (sur une ronde, le 3e temps :
  un temps fort, refuse par le test des types) -> la fin de la note, un temps au plus chacune ; elles comblaient aussi le
  saut avant une appoggiature (qui doit s'aborder par saut) -> jamais vers une appoggiature ; les silences coupaient un
  retard avant le temps fort -> jamais un retard ni une appoggiature ; la Sentence donnait la meme melodie que aaba sur
  une phrase de 4 mesures -> presentation un cran plus calme, continuation au moins deux crans plus vite.
- Plugin : `melodie_densite` passe a Rondes, Blanches, Noires, Croches (Rondes pour une instance neuve), version d'etat 9
  (un etat 8 et moins monte d'un cran, dans l'etat et chaque emplacement). Cinq reglages declares apres tous les autres
  (rangs 67 a 71), ranges dans les emplacements et suivis par les pupitres. Page de macros "Melodie" : forme, passage et
  silences a la place de trois reglages d'arpege. Interface : rangee Melodie (Etendue en notes, Phrase, Forme,
  Ornements, Notes de passage, Silences, Notes repetees, Glide), colonnes resserrees pour tenir dans 1100 points.
- Rendus (recettes/ecoute/mp3, 100 BPM, chef aux accords + pupitre Melodie, Ecoute, 8 mesures) : zm-rondes,
  zm-croches-rejouees et zm-croches-liees (comparer), zm-forme-aaba, zm-forme-sentence, zm-forme-melangee, zm-passage,
  zm-silences. Le glide ne s'entend pas dans l'Ecoute (pas de portamento) : a essayer sur un synthe mono en legato.
- Relecture par un second agent (lecture seule), corrections faites : en pupitre, la rangee de la melodie debordait (le
  Glide sans place) -> colonnes resserrees, test du pupitre ; notes de passage sur le 3e temps d'une ronde ou en doubles
  croches pointees en 3/4 -> une croche ou un temps, jamais sur un temps fort ni un debut de case (test rondes 4/4 et
  3/4) ; elles mangeaient la fin longue d'une phrase -> jamais la derniere note d'une phrase ; notes liees par-dessus la
  fin d'une phrase, ou d'un temps faible vers le squelette (le critique jugeait a la mauvaise date) -> pas liees ; silence
  sur la preparation d'un retard -> non ; formes muettes sur les phrases courtes -> lettres reparties sur les mesures
  avant la derniere, Sentence = Egale sous 3 mesures. Laisse : `reglagesDuRole` (jamais appele) ne connait pas les cinq
  reglages ; en pupitre le libelle "Notes de passage" s'abrege.
- Tests : compost_moteur, compost_routage (etapeZM), communs, pluginval niveau 5 : verts en local.
- Fin de la chaine 5 : fiche d'essai imprimable des 5 taches de compo (`docs/FICHE-ESSAI.md`, adaptee au plugin, avec
  les reperes de l'observateur) ; `paliers/CHAINE-6.md` (AA ornements d'accords, AB ternaire et swing, AC batterie hors
  4/4, AD grooves et accents, AE messages MIDI et ducking, AF pitch bend, AG Nappe, AH Contrechant), ses taches a creer
  par Fx dans la conversation DROZ LAB ; le veilleur de la chaine 5 est a couper.


## Etape AA : correctifs de l'audit du 05/12 (2026-12-05), version 0.1.19, moteur 0.20.0

Chaine 6, `paliers/CHAINE-6.md`. Les reponses de Fx (DECISIONS.md, 05/12 3 h 43) sont arrivees sur main pendant l'etape :
questions 1 a, 2 a, 9 a suivies ; question 8 b (Ecoute a 0 %) appliquee. Restent pour AB2 (CHAINE-6.md) : le
selecteur du role joue dans le bandeau superieur (question 1 : le double-clic sur le nom d'une portee, provisoire,
disparait) et les autres portees repliees sur un pupitre (nuance de la question 2).

- Cache de la table dans l'interface (`rafraichirTableAffichee`, `tableAffichee`) : copiee seulement quand son numero
  ou sa source change (avant : 160 Ko copies sous verrou a chaque evenement souris, 15 appels dont deux par mouseMove).
- Macros en rendu hors temps reel : processBlock les applique en tete de bloc quand `isNonRealtime()`
  (`Macros::suivreHorsTempsReel`, plan des cibles en atomiques, drapeau d'ecriture a part ; la minuterie ne s'en mele
  plus pendant l'export). Limite notee : un reglage lu par le chef s'entend quand le chef a recompose (comme une
  automation directe).
- Question 1 (SUPPOSE a) : un clic sur une portee ou le nom d'un role l'AFFICHE (ses reglages), le role JOUE ne change
  que par un double-clic sur le nom (barre orange = role joue). Question 2 (SUPPOSE a) : un pupitre ne montre que sa
  portee ; un clic sur son nom ouvre le menu des roles. Question 8 (b) : Ecoute a 0 %, inchangee. Question 9 (a) : la sortie "Les quatre voix" devient "Tous les roles" (chaque role pose et non muet
  sur son canal ; lecteur de lignes a plusieurs curseurs). Un Set sauve en "4 voix" joue maintenant tous les roles.
- Crans : Duree des accords (reordonnee 1/2, 1, 2, 4 ; etat 10, conversion de l'etat et des emplacements ; une
  automation ou une plage de macro enregistree avant echange 2 mesures et 1/2 mesure, continuite des Sets non
  exigee), Duree de cet accord (crans compacts sur la rangee du selecteur), Phrase (crans 1 a 16).
- Bandeau des macros en 12 points (noms en bas de casse sur deux lignes). Noms vus par l'hote alignes sur l'interface
  ("Melodie : etendue" avec la valeur en notes, "Accords : duree", "Basse : jeu"...). role, style, surprise, rythme :
  plus automatisables (identifiants gardes).
- reglagesDuRole complet (Y, YB, ZM) ; un seul releverEntrees ; versionMoteur 0.20.0 (0.19 pour Z, 0.20 pour ZM ; les
  56 rapports de reference ne changent que de premiere ligne) ; tableau des paliers et resume des decisions a jour.
- Decoupe sans changement de comportement : PluginEditor.cpp en Cycle, Selecteur, ListeProgressions, BandeParties,
  Crans, BandeMacros (+ EditeurCommun.h) ; l'etat dans Etat.cpp (+ ProcesseurCommun.h). Relecture : le decoupage
  compare ligne a ligne ne perd rien.
- Tests : etapeAA (cache, macros hors temps reel, propriete des assignations de macros sur 40 tirages, defauts et
  noms, etat 9 converti, reglagesDuRole, roles affiche et joue, Tous les roles) ; proprietes RapidCheck du moteur pour
  la melodie ZM (forme, passage, silences, liees, glide), les 16 jeux de basse, la vitesse de la batterie, les notes
  imposees. Tests d'avant adaptes (double-clic, menu du pupitre, rangs de duree, Banc garde l'ancienne "4 voix").
- Mesures (regle 17) : l'etape ne change pas ce que compose le moteur (references identiques a la premiere ligne
  pres) : pas de tableau avant / apres. Pas de MP3 (le son par defaut ne change pas ; "Tous les roles" est un choix).
- PR 107 et 126 fermees avec un mot. Leurs branches n'ont pas pu etre supprimees (refus de la session) : a supprimer a
  la main sur GitHub (fx/compost-session-test-q9, fx/compost-chaine5-taches-v2).
- Relecture par un second agent : drapeau d'ecriture partage entre fils (corrige), plan des macros lu dechire
  (corrige), table perimee au lacher d'un glisser (corrige) ; automations de duree_accord non converties (assume,
  note ci-dessus).
- Verifie : ctest 8/8 (Linux, local), `droz.py fiche-params`, captures regardees (chef 100 %, pupitre, melodie,
  selecteur) contre `docs/habillage.png`.

## Etape AB : proposition d'epuration de l'interface (2026-12-05), document et maquette, version inchangee (0.1.19)

Chaine 6, `paliers/CHAINE-6.md`. Pas de code du plugin, pas de nouvelle version. Reponses de Fx relues en AVANT TOUT
(DECISIONS.md du 05/12 ; boucle : rien de neuf depuis le 05/12 0 h ; fiche Regis : aucune note non lue).

- Inventaire de la 0.1.19, ecran par ecran : `paliers/PALIER-5.md` section 2 (environ 95 controles visibles sur un
  chef ; partition 290 points sur 880 ; pupitre vide a 60 % ; doublons de noms ; vocabulaire ; libelles de 11 points).
  Captures : `docs/inventaire-0.1.19/` (chef 100 % accords, melodie, batterie ; chef 75 % ; pupitre 100 % melodie,
  batterie ; pupitre 75 % basse).
- Outil de capture local (`docs/inventaire-0.1.19/capture_ab.cpp`, pas compile par le depot) : un chef avec les cinq
  portees posees et la basse en Fondamentale-quinte, chaque role affiche, 1100 x 880 et 825 x 660, puis un pupitre de
  chaque role ; avec un argument, il ecrit les vraies listes du plugin (choix des reglages, motifs, jeux de basse,
  rythmes par familles, modes, formes et leurs parties, styles, 24 premieres progressions de la banque). Construit par
  un `add_executable` ajoute a un plugin.cmake local, retire avant le commit ; lance sous xvfb-run.
- Proposition (PALIER-5.md sections 3 a 5) : une zone principale (la partition passe d'environ 290 a 420 points),
  quatre reglages au plus par role et "Plus" pour le reste, trois niveaux de texte (titres en capitales 12, libelles en
  minuscules 12, valeurs 14), une grille de 12 colonnes, l'orange pour ce qui joue seulement, un mot par idee, aide du
  controle survole dans le pied.
- Maquette cliquable, canvas Design prive : https://claude.ai/artifact/CPAo5yVtzpdeW29pxGAAYK (ecran "Apres", chef et
  pupitre, avec les vrais noms ; ecran "Avant" : deux captures numerotees). Copie : `docs/maquette-epuree/`.
- Dix questions a choix pour Fx (PALIER-5.md section 6) ; reponses a recopier dans DECISIONS.md. Ce que AB2 prend sans
  attendre : PALIER-5.md section 5 (role joue en haut, clic = afficher, portees repliees du pupitre, "Plus" par role,
  hierarchie de texte et grille, info-bulles devenues fausses depuis AA : partition, portees, Mode, Port MIDI).
- References lues le 05/12 (Scaler 3, Cthulhu, Captain Chords, Live 12, Ozone, ShaperBox 3, NN/g, IxDF, Apple HIG) :
  PALIER-5.md section 7, avec ce qui n'a pas pu etre lu.
- Relecture par un second agent : hauteurs du tableau 2.1 corrigees, questions 1, 4 et 5 signalent ce qui contredit
  les retours du 04/12, questions 2 et 7 disent que AB2 applique deja l'option a, gestes qui changent encore le role
  joue (double-clic, menu du pupitre) ajoutes a AB2 ; maquette : portee repliee du pupitre qui ne se repliait plus,
  saisie du chiffrage seulement case ouverte, ordre de Notes repetees, plages des gates, croix et "+ role", textes a 12.
- Mesures (regle 17) : sans objet (pas de musique touchee). Pas de MP3.

## Etape AB2 : premiere tranche de l'interface epuree (2026-12-05), version 0.1.20

Chaine 6, `paliers/CHAINE-6.md`, d'apres `paliers/PALIER-5.md` section 5 et les reponses de Fx du 05/12 (questions 1 a
et 2 a). AVANT TOUT : boucle (rien depuis le 05/12 0 h), commentaires de la maquette (aucun), notes Regis (aucune).

- Role joue : un menu "joue" dans l'en-tete, a droite du titre (chef et pupitre ; sur un chef, un role sans portee y est
  grise). C'est le seul geste qui le change. Le double-clic sur un nom de portee ou de role (provisoire depuis AA) et le
  menu des roles du pupitre sont retires (Cycle.cpp, PluginEditor.cpp).
- Clic sur une portee : l'affiche (ses reglages en bas), sur un chef comme sur un pupitre (`roleAfficheVu` ne depend
  plus du mode). Un pupitre renvoie au chef ce qu'on regle (synchroniserRoles, deja la depuis R).
- Pupitre : toutes les portees du chef (`porteesAffichees` = `porteesVues`), l'affichee ouverte, les autres repliees en
  26 points (nom, haut-parleur, filet ; `Rangee::repliee`). Un clic sur une repliee l'ouvre. Les notes MIDI entrantes ne
  vont jamais sur une portee repliee.
- "Plus" par role (PALIER-5.md 3.2, question 2 a) : quatre reglages au plus en facade, le reste derriere "Plus" (bouton
  sous le nom du role, "Moins" ouvert, sans orange). Les reglages avances prennent les demi-colonnes libres de la
  rangee quand ils y tiennent (Arpege, Batterie, Accords d'un pupitre), sinon une rangee dessous (Melodie, Accords d'un
  chef : la partition perd 58 points, la batterie tient encore, test). Etat : `plus_ouverts` (bit r), lu a 0 si absent
  ou illisible, sans monter version_etat (propriete ajoutee). Repartition : FICHE.md, bandeau du bas.
- Grille : les reglages du role sur les cinq colonnes des roles coupees en demi-colonnes (93 points), la premiere pour
  le nom et "Plus" ; meme chose sur un pupitre (la colonne du motif du role affiche seule au-dessus).
- Texte (PALIER-5.md 3.3, question 7 a appliquee d'avance) : libelles en Hanken 12 gris, tels qu'ecrits (majuscule
  initiale, plus de capitales) ; titres de zone en capitales 12 (noms des roles en bas, selecteur). Pas fait : valeurs
  en 14 (la taille des menus vient de droz::ui, PR `commun:` a proposer si Fx la veut), pads des parties (caps 10).
- Info-bulles corrigees : partition, portees, noms des roles, Mode, Port MIDI (canaux de "Tous les roles") ; crans de
  Sortie : "Tous les roles" en toutes lettres (question 9 a).
- Questions 1, 2, 8, 9 contre DECISIONS.md : 1 a et 2 a faites ici ; 8 b (Ecoute a 0 % par defaut) et 9 a (sortie
  "Tous les roles", tous les roles poses) deja justes depuis AA, verifies.
- Tests : etapeW (clic, double-clic sans effet, menu joue), pupitre (portees repliees, clic sur une repliee), role
  affiche sur un pupitre, nouveau test AB2 (Plus par role, meme rangee pour l'arpege, partition qui tient avec Plus
  ouvert, etat garde et tolerant, menu joue et roles grises), ZM (Plus ouvert pour les huit reglages). ctest 8/8 local.
- Captures avant / apres (chef et pupitre Melodie, 75, 100, 150 %, plus chef Melodie avec Plus ouvert, pupitre qui
  affiche la batterie) : `docs/captures-ab2/` ; outil `capture_ab2.cpp` (pas compile par le depot, mode d'emploi en
  tete). Comparees a `docs/habillage.png` : couleurs, polices et controles de droz::ui seulement.
- Relecture par un second agent : partition trop courte avec Plus ouvert (corrige : meme rangee quand ca tient, test de
  hauteur), menu joue pas regrise apres une automation du role (corrige), commentaires perimes (corriges), membre
  doubleClic mort (retire), notes entrantes sur une portee repliee (corrige). Assume : libelles a majuscule initiale.
- Mesures (regle 17) : sans objet, le moteur et le son ne changent pas. Pas de MP3.
- Reste pour dimanche (reponses de Fx a PALIER-5.md section 6) : bandeau de l'instance compact, macros repliables,
  ligne Morceau, selecteur d'une rangee, banque, vocabulaire, pied d'aide, point orange du role joue.

## Etape AC : la melodie chante au-dessus des accords (2026-12-05), version 0.1.21, moteur 0.21.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 151 (AB2) fusionnee a
06:26 UTC ; verrou pose a 06:42 UTC.

- Moteur (`composerMelodie`, regles `melodie-registre` refaite, `melodie-contour` refaite, `melodie-dynamique` neuve) :
  - registre par defaut do4 a do6 (avant do4 a sol5, SUPPOSE) ; fenetre de "ambitus" demi-tons qui commence sur la
    tonique ou la dominante, la plus basse au-dessus du quartile haut des voix hautes REALISEES des accords (sans la
    basse posee), ramenee sous le haut du registre s'il le faut (remarque) ;
  - squelette : seulement des sons de l'accord strictement au-dessus de sa voix haute (sinon jusqu'au haut du registre,
    sinon la fenetre et une remarque "croise") ; jamais deux notes jugees de suite a l'octave de la voix haute (critique-
    doublure), entre phrases aussi ; temps faibles d'au moins un temps au-dessus, et tous entre les notes du squelette
    qui les entourent a un ton pres ; appoggiature, retard, notes de passage, notes liees : au-dessus aussi ;
  - cadence : tonique au-dessus de la voix haute (jusqu'au haut du registre) ; sinon cadence relachee (remarque), la
    melodie reste au-dessus plutot que de croiser ;
  - arche : du bas de la fenetre au haut aux deux tiers des mesures qui chantent (la derniere, fin longue, compte comme
    la fin), puis retour en bas ; poids au carre ; un seul sommet impose (la note du squelette la plus proche des deux
    tiers porte la plus haute hauteur de la phrase, essais du plus haut au plus bas, puis sans sommet) ; temps faibles
    et ornements sous le sommet ; sur une phrase courte ou le sommet tombe dans la reprise aa', c'est la note reprise ;
  - dynamique : velocite = 90 x 10^(dB/40), 66 a 110 ; parabole -4 dB aux bords, 0 au sommet (Phrase arch, KTH) ;
    +3 dB par octave (High loud, Friberg 1991) ; +1,5 dB sur un temps fort ; sans hasard (calcul.h, pas de libm).
- Sources lues le 2026-12-05 : Music Theory, University of Queensland (sommet "reached once") ; Ewer, Secrets of
  Songwriting 2012 (sommet plutot tard) ; KTH, Phrase Arch ("crescendos and diminuendos", "parabolic function") ;
  Friberg 1991, Generative Rules for Music Performance (High Loud 3 dB/octave). Pas trouve de source chiffree pour les
  deux tiers ni pour les amplitudes : SUPPOSE, notes dans `savoir/regles/lignes.json`.
- Essaye et change : arche au milieu, quart et trois quarts (avant) -> sommet aux deux tiers, depart au tiers bas :
  sommet moyen a 0,24 (la melodie partait haut et repetait le sommet) -> sommet unique impose, depart et fin en bas ;
  sigma 1/6, 1/5, 1/4 de l'ambitus : sans effet mesurable (garde 1/4) ; cadence : tonique de la fenetre en dernier
  recours (croisait la voix haute) -> cadence relachee.
- Plugin : l'etendue se dit en intervalle ("Septieme majeure", "Octave"... "Douzieme", `nomEtendueMelodie`), menu, info-
  bulle et texte vu par l'hote (la fenetre n'a plus de notes fixes). Rien d'autre ne bouge dans l'interface (regle 18).
  Captures (outil `docs/captures-ab2/capture_ab2.cpp`, prefixe ac-) : `docs/captures-ac/` (chef Melodie, pupitre),
  comparees a `docs/habillage.png` : couleurs, polices et controles de droz::ui seulement ; la portee Melodie passe
  au-dessus de celle des accords.
- Mesures (regle 17) : `compost_moteur_mesures` (nouveau test, `moteur/tests/mesures.cpp`) sur les 76 recettes de
  `recettes/` et `recettes/ecoute/` (melodie par defaut posee si absente) ; tableaux complets :
  `recettes/ecoute/mesures-ac-avant.md` et `mesures-ac-apres.md`. Objectifs verifies a chaque PR (zero sur les temps
  forts, etendue >= 70 %, sommet moyen 0,40 a 0,80, sommet unique >= 75 %, au moins 4 velocites).

| Recette | Etendue / ambitus | Hauteurs | Sommet (place) | Sommet unique | Doubl. + crois. temps forts | Velocites |
|---|---|---|---|---|---|---|
| p-eolien-quatre-roles (audit) | 0,25 -> 0,67 | 3 -> 6 | 0,00 -> 0,50 | 0 -> 100 % | 7 -> 0 | 1 -> 15 |
| o-pop | 0,71 -> 0,46 | 7 -> 5 | 0,12 -> 0,50 | 50 -> 100 % | 30 -> 0 | 1 -> 19 |
| o-jazz | 0,73 -> 0,69 | 7 -> 7 | 0,21 -> 0,44 | 25 -> 75 % | 28 -> 0 | 1 -> 22 |
| k2-electro | 0,42 -> 0,83 | 5 -> 7 | 0,12 -> 0,50 | 0 -> 100 % | 27 -> 0 | 1 -> 24 |
| **76 recettes (moyenne / total)** | **0,59 -> 0,74** | **5,6 -> 6,6** | **0,21 -> 0,46** | **23 -> 85 %** | **617 -> 0** | **1 -> 17** |

  Sommet 0,5 = deux tiers des 3 mesures qui chantent d'une phrase de 4. Hors temps forts : 984 -> 1 avis (une doublure).
  Limite : quand les accords montent haut (voix haute vers do5), la fenetre est ramenee sous do6 et le bas de la fenetre
  sert peu (o-pop 0,46) : la proposition "accords-octave-bas" du critique ou les voix elastiques laissent la place.
- MP3 : `recettes/ecoute/mp3/ac-avant-apres.mp3` (100 BPM, rendu sec, avant puis apres : p-eolien-quatre-roles, o-pop,
  o-jazz, p-ionien-deux-phrases). Ecouter : la melodie au-dessus des accords, la montee vers un sommet puis la
  descente, les nuances (plus fort au sommet).
- References refaites (`recettes/reference`, `recettes/ecoute/reference`, moteur 0.21.0). Les recettes de base n'ont pas
  de melodie : seules leurs premieres lignes changent.
- Tests : `compost_moteur` (temps forts au-dessus dans chaque cas melodie, registre), proprietes RapidCheck (AC :
  temps forts au-dessus ou remarque, velocites 66..110 et variees, determinisme ; ZM : registre), `compost_mcp` (plus
  de croisement ni de doublure a quatre voix), `compost_moteur_mesures`, routage `etapeAC` et etapes P, AA, ZM adaptees.
- Relecture par un second agent (lecture seule), corrections faites : velocite centree sur 100 alors que le plugin la
  rapporte a 85 (melodie +18 %, sommets ecretes a 127) -> centree sur 90, bornee a 110, arche de -4 dB (a -6 dB, une phrase courte en rondes restait collee au plancher 66 : propriete RapidCheck) ; retard prepare par un temps
  faible court sous les accords, et notes liees qui deviennent longues sous eux -> refuses ; sommet impose qui coupait
  la reprise aa' sur les phrases courtes -> le sommet prend la note reprise ; domaine etendu reduit a une seule note
  au-dessus de la fenetre -> tous les sons au-dessus ; fiche de regle `melodie-registre` perimee -> refaite. Laisse
  (note) : les tests ne bornent plus l'ecart grave-aigu a l'ambitus (la melodie peut depasser le haut de la fenetre
  quand l'accord l'y pousse) ; repli "note repetee" des temps faibles qui peut redire le sommet ; un echec total reste
  possible si un saut de plus d'une octave est force (jamais vu sur 76 recettes et 600 tirages).

