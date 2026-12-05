# Compost

Responsable : fx


> Etape AJ de la chaine 6 faite (05/12, Compost 0.1.28, moteur 0.28.0) : le critique se voit. Sur la partition, un petit
> voyant orange en haut a droite d'une case, sur la portee du role, quand une regle est enfreinte (plein : erreur ;
> cercle : avertissement) ; au survol, la remarque, sa regle, son niveau de savoir (prouve, convention, imaginaire perso)
> et sa source. Reglage "Critique" (Visible, Masquee) dans le bandeau superieur, a cote de Chiffrage. Le son ne change
> pas. Pour Claude : outil MCP `critiquer_composition` (une recette entiere, remarques par role et par case, reparations
> mesurees, la conseillee marquee, `appliquer` ecrit une recette reparee a cote). Mesure (71 recettes) : remarques
> visibles 0 % -> 100 % (toutes avec niveau et source) ; 134 remarques, 53 apres la reparation conseillee (les 23
> erreurs restantes sont dans des progressions ecrites : seule la conduite en bloc les ferait taire, jamais conseillee).
> Voir "Etape AJ" en fin de fichier. Suite de la chaine : AK (messages MIDI). Questions toujours ouvertes : Rythme
> harmonique par defaut (AD) ; epuration de l'interface (`paliers/PALIER-5.md` section 6, maquette
> https://claude.ai/artifact/CPAo5yVtzpdeW29pxGAAYK ).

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
| 4. Forme et espace | gabarits de forme, modulation, tension, vues (`paliers/PALIER-4.md`) | en cours : batterie, partition d'orchestre, formes et parties, macros, duree par case, edition des notes, melodie phrasee (chaines 4 et 5, 0.1.6 a 0.1.18) ; correctifs de l'audit (AA, 0.1.19) ; courbe de tension et forme qui pilote la musique (AE, 0.1.23) ; ornements d'accords (AF, 0.1.24) ; ternaire, swing, reglages de la batterie, jeux de basse (AG, 0.1.25) ; grooves et accents (AH, 0.1.26) ; modulation (AI, 0.1.27) |
| 5. Critique et assistant | profils par traite, citations, serveur MCP complet | commence : critique visible dans le plugin et outil MCP critiquer_composition (AJ, 0.1.28) |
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
- v0.1.22 (2026-12-05) : etape AD de la chaine 6 (cadences en fin de phrase, reprises d'accord mesurees, reglage Rythme
  harmonique, moteur 0.22.0). Detail en fin de fichier.
- v0.1.23 (2026-12-05) : etape AE de la chaine 6 (courbe de tension, profils des parties de la forme, reglage Energie de
  cette partie, moteur 0.23.0). Detail en fin de fichier.
- v0.1.24 (2026-12-05) : etape AF de la chaine 6 (ornements d'accords : appoggiature, note ajoutee, anticipation, moteur
  0.24.0). Detail en fin de fichier.
- v0.1.25 (2026-12-05) : etape AG de la chaine 6 (ternaire de toute la piste, swing, fantomes et charley ouvert de la
  batterie, dix jeux de basse, moteur 0.25.0). Detail en fin de fichier.
- v0.1.26 (2026-12-05) : etape AH de la chaine 6 (grooves, accords et melodie sur les accents de la batterie ou des
  accords, moteur 0.26.0). Detail en fin de fichier.
- v0.1.27 (2026-12-05) : etape AI de la chaine 6 (modulation : tonalite et passage de la partie, tons voisins, pivot,
  dominante du nouveau ton, retour ; moteur 0.27.0). Detail en fin de fichier.
- v0.1.28 (2026-12-05) : etape AJ de la chaine 6 (critique visible : voyants, info-bulle avec niveau et source, reglage
  Critique ; outil MCP critiquer_composition ; moteur 0.28.0). Detail en fin de fichier.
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

## Etapes L a V (2026-12-03)

Deplacees dans `JOURNAL-ETAPES-L-V.md` (le 2026-12-05, etape AD : limite de la Release).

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

## Etape AD : les progressions savent ou est la cadence (2026-12-05), version 0.1.22, moteur 0.22.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 153 (AC) fusionnee a
07:48 UTC ; verrou pose a 08:42 UTC. Question 3 de Fx (05/12) : a, la reprise d'un accord est permise avec sa
probabilite mesuree par style.

- Moteur (`progression.cpp`, regles `progression-cadence` et `progression-repetition` neuves, `progression-contraintes`
  et `surprise-inclinaison` remises au propre) :
  - cadence : en fin de phrase (4 cases dans un cycle de 8 ou plus multiple de 4, sinon tout le cycle ; champ
    `phrase`), chaque accord libre pese en plus (P(tonique | accord) / P(tonique))^cadence, lu a l'ordre 1 dans le
    modele du style (borne x0,22 a x7,4) ; une progression jouee une fois finit sur la tonique (x3, SUPPOSE) apres un
    accord qui y mene ; sans table : V x2 (SUPPOSE). Le facteur est garde avec l'evenement (`Evenement::place`), ajoute
    a `poids` hors des caches, sous l'exposant b : generateur, suggestions, catalogue et queue le voient ;
  - reprises : une case libre peut reprendre l'accord de la case libre d'avant (le meme accord tenu), jamais au debut
    d'une phrase ni contre une case imposee ; probabilite repetition x (1 + acceleration x (1 - 2x)). Le generateur
    tire un motif de reprises (cle `Usage::tenue`), le refait si le motif n'est pas admis (moins de deux accords, ou un
    evenement libre sans accord possible), puis tire la progression ; a Surprise 0, le motif admis le plus probable. Le
    catalogue est le melange des motifs les plus probables (12 en triades, 6 en quatre sons ou avec emprunts, masse
    0,995), chaque progression pesant P(motif) x sa part dans son motif, renormalise sur les motifs admis ; la queue
    tire un motif par essai ; les scores de style lisent la suite des accords nouveaux (une boucle qui finit sur son
    accord de depart n'est plus notee 0 partout) ;
  - Demande : `cadence` (0 par defaut = avant), `phrase`, `repetition` (0 par defaut, -1 = du style),
    `acceleration` ; recette : `harmonie.cadence` (1 par defaut), `harmonie.phrase`, `harmonie.repetition` et
    `harmonie.acceleration` ("style" par defaut) ; profil : `repetition`, `acceleration` (pop rock 0,356 et 0,15).
- Mesures dans les corpus (`outils/donnees/repetitions.py`, archives de `sources.json`, empreintes verifiees) : reprises
  par case 0,363 (Billboard), 0,344 (Rock Corpus), 0,356 ensemble ; Billboard 0,395 en premiere moitie de ligne, 0,340
  en seconde (acceleration 2(d - f)/(d + f) = 0,15) ; fins de ligne en fin de section : V 0,34, I 0,32, IV 0,13, bVII
  0,06 ; part des fins sur une cadence (V, I apres V/IV/bVII, IV ou bVII puis I) : 0,72 en fin de section, 0,63 au
  milieu. Reprise selon la duree de la case (Billboard) : 0,60 a 1/2 mesure, 0,38 a 1, 0,41 a 2 : pas de baisse avec la
  duree, la meme repetition vaut pour toutes les durees. ChoCo et Chordonomicon n'ont pas de durees : les autres styles
  gardent l'interdiction (aucune reprise), comme CHAINE-6.md le demande.
- Plugin : reglage "Rythme harmonique" (`rythme_harmonique`, 73e, en fin de liste ; Style, Par case, Accelere ; defaut
  Style), derriere "Plus" des Accords sur le chef (regle 18), range dans les emplacements ; il entre dans le contexte
  du choix et la cle de la liste. Un etat d'avant le rang (heritage) recompose sans cadence ni reprise.
  Captures (outil `docs/captures-ad/capture_ad.cpp`) : `docs/captures-ad/` (bandeau des Accords, Plus ouvert, 75, 100
  et 150 %), comparees a `docs/habillage.png` : crans de droz::ui, couleurs et polices de la charte, rien d'autre ne
  bouge.
- Mesures (regle 17) : `compost_moteur_cadences` (nouveau test, `moteur/tests/cadences.cpp`, objectifs verifies a
  chaque PR) ; tableaux complets : `recettes/ecoute/mesures-ad.md`. Extrait (120 tirages, ionien, en boucle) :

| Style, 8 cases | Fin du cycle : cadence | Milieu : cadence | Milieu : sur V (demi-cadence) | Reprises (1re / 2e moitie) |
|---|---|---|---|---|
| Pop rock | 0,93 -> 0,97 | 0,69 -> 0,72 | 0,23 -> 0,38 | 0 -> 0,335 (0,375 / 0,315) |
| Jazz | 0,91 -> 0,99 | 0,72 -> 0,83 | 0,38 -> 0,71 | 0 -> 0 |
| Latin et bresil | 0,94 -> 1,00 | 0,66 -> 0,89 | 0,34 -> 0,70 | 0 -> 0 |
| Classique | 0,82 -> 0,85 | 0,69 -> 0,83 | 0,45 -> 0,73 | 0 -> 0 |
| Electro | 0,93 -> 0,97 | 0,71 -> 0,69 | 0,26 -> 0,31 | 0 -> 0 |
| **Corpus (Billboard)** | 0,72 (fin de section) | 0,63 | 0,25 (0,34 en fin de section) | 0,356 (0,395 / 0,340) |

  Les boucles qui partent de la tonique finissent deja souvent sur un accord qui y ramene (le modele lit la fin de la
  boucle) : la cadence de fin de cycle bouge peu ; ce qui change, c'est la demi-cadence au milieu, et les styles ou V
  mene a la tonique (jazz, latin, classique) la marquent le plus ; l'electro, le metal, le hip-hop, dont les tables ne
  font pas de V un chemin vers la tonique, bougent peu (d'apres le style). Recettes : 0,73 -> 0,75 de fins sur une
  cadence, 0,04 de reprises (la plupart des recettes imposent leurs accords).
- MP3 : `recettes/ecoute/mp3/ad-avant-apres.mp3` (100 BPM, rendu sec, deux tours chacun ; recettes de 8 accords libres,
  do ionien, basse et melodie, ecrites pour l'ecoute) : pop rock avant (I vi I vi IV V I vi) puis apres (I I IV V | I I I
  V : reprises en debut de phrase, V a la fin de chaque phrase), jazz avant (I IV I IV iii vi ii V) puis apres (I IV I V
  | I vi ii V : demi-cadence au milieu). Ecouter : la fin de la premiere phrase qui suspend sur V, l'accord qui dure
  deux cases en debut de phrase en pop.
- Tests : `compost_moteur` (`cadencesEtReprises` : demande par defaut = generateur d'avant, reprises jamais en debut de
  phrase ni sur une case imposee, deterministes, jazz sans reprise, catalogue melange ordonne et sans doublon, queue
  hors de la tete, demi-cadence a la case 4, progression jouee une fois finie sur I, bornes), `compost_moteur_cadences`,
  `compost_mcp` (catalogue de 4 cases : 294 progressions avec les reprises, 186 sans), routage `etapeAD` ; essais
  d'avant adaptes la ou ils supposaient un accord nouveau par case (Par case pose dans le Banc : saisie, strumming,
  etape W, etape Z, notes liees ; positions du rang dans la masse listee ; etats d'avant le rang ; pentatonique
  impaire : composee avec une reprise, refusee en Par case). `COMPOST_ROUTAGE="etape4 rangG"` lance seulement ces
  groupes du test de routage.
- Relecture par un second agent (lecture seule), corrections faites : un motif qui collait le depart sur la tonique
  contre une tonique imposee faisait echouer le generateur (76 graines sur 200 pour "? ? I ?") -> motifs admis
  verifies, retires sinon ; la masse des motifs sans progression perdue dans le catalogue -> renormalisee ; generateur
  et queue qui retombaient sur "aucune reprise" au lieu de retirer -> retirent ; Surprise 0 qui variait avec la graine ->
  motif le plus probable ; le reglage pas range dans les emplacements (choix perdu) -> range ; les etats d'avant le rang
  qui ne redonnaient plus leur progression -> sans cadence ni reprise ; cout du catalogue (8 cases, quatre sons :
  268 ms avec 16 motifs) -> 6 motifs en quatre sons ; un evenement qui couvre deux fins de phrase compte une fois ;
  arrondi au pair de Python dans le script -> au plus proche. Laisse (note) : les suggestions ignorent les reprises
  (marges exactes sans repetition) ; la part d'une progression tiree dans la queue n'est pas renormalisee.
- Limites et a decider :
  - le cycle par defaut d'une instance neuve (la eolien, 4 cases, pop rock, rang 50 %) devient i i i iv : la liste
    melangee met en tete les progressions a reprises (moins d'accords, chacun plus probable) ; question posee a Fx
    (garder Style par defaut ou Par case) ;
  - sur 8 cases en quatre sons, les 500 progressions listees couvrent environ 16 % du style (52 % avant) : au-dela, le
    curseur Commune -> Rare tire dans la queue (au poids du style, pas a la rarete) ;
  - un accord repris est tenu a la lecture, mais rejoue dans le clip et par compost::rythmer avec Notes communes
    "Rejouees" (deja vrai pour deux cases imposees au meme accord) : a unifier ;
  - Rock Corpus compte aussi les frontieres de debut de phrase (il ne marque pas les phrases), Billboard seulement
    l'interieur des lignes ; les deux sont fondus dans 0,356.

## Etape AE : courbe de tension et forme qui pilote la musique (2026-12-05), version 0.1.23, moteur 0.23.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 155 (AD) fusionnee a
10:17 UTC ; verrou pose vers 10:35 UTC.

- Sources lues le 05/12 : Farbood 2012 (modele de tension, Music Perception 29(4) : nuance et hauteur de la melodie
  pesent 3, densite d'attaques et tempo 2, harmonie, basse et voix interieures 1 ; 2661 auditeurs) ; Van Balen,
  Burgoyne, Wiering et Veltkamp 2013 (ISMIR, 6462 sections de Billboard : le refrain un peu plus aigu, plus rugueux,
  timbre plus varie, plage dynamique plus etroite ; sonie seule non significative) ; regle "Harmonic Charge" de KTH
  (Friberg, Sundberg : accords eloignes de la tonique plus forts, sans valeur chiffree sur la page). Deja lues le 01/12 :
  Lerdahl via Henry 2017 et Wagner 2014 (delta = i + j + k, surface), Herremans et Chew 2016, Solberg 2014 et Raveform
  (sections de l'electro). Toutes dans `savoir/regles/navigateur-formes.json` (regles `tension-harmonique`,
  `tension-courbe`, `tension-roles`, `forme-profil`).
- Moteur (`compost/tension.h`, `tension.cpp`) : distance de Lerdahl (12 pas ; la sensible d'un mode mineur reste dans
  sa region, SUPPOSE), tension harmonique par case (delta depuis la tonique + surface), courbe de tension par case (0 a
  1 : energie + 0,35 x ecart harmonique / 12 + 0,1 x arche + pente x place), profils des 18 parties connues,
  `profilSelon` (une energie donnee : densite et registre suivent l'ecart), outils des roles (nuance 0,7 + 0,6 t,
  eclaircir batterie et arpege, densite de la melodie d'un cran, registre et elevation de la melodie, octave de plus a
  l'arpege). Recette : `"tension": true`, `sections[].partie`, `sections[].energie` ; `harmonie.cadence` multipliee par
  le facteur de la partie ; `ReglagesMelodie::elevation` (la fenetre de la melodie part plus haut au-dessus des
  accords). Sans "tension" : les fichiers d'avant a l'octet (fichiers de reference inchanges, seule la ligne de version
  des rapports change).
- Plugin : reglage "Energie de cette partie" (`energie_partie`, 74e, en fin de liste : Auto, Sans, Nue, Calme, Moyenne,
  Haute, Pleine ; defaut Auto), crans sur une rangee dans la rangee de la forme (regle 18), range par emplacement ; la
  partie de chaque emplacement vient de la forme (`partiesDesFormes`, calcule a la construction, lu sans verrou par le
  fil du chef). La recette du chef porte la tension, la partie et l'energie donnee ; `Table::nuance` (velocite des
  accords par case, lue par `frapper` et le clip) ; les lignes recoivent la courbe (basse, arpege, melodie, batterie) et
  le profil (registre, densite, ouverture). Etat d'avant (sans le reglage) : Sans, lui et ses emplacements. Le facteur de
  cadence entre dans le contexte du choix (`Contexte::cadence`) : la liste change avec la partie.
- Mesures (regle 17) : `compost_moteur_tension` (nouveau test, objectifs verifies a chaque PR) ; tableau complet :
  `recettes/ecoute/mesures-ae.md`. Ensemble des 71 recettes d'ecoute, chacune jouee en intro, couplet, refrain :

| Partie | Velocite moyenne | Ecart type dans la partie | Attaques par mesure (lignes) |
|---|---|---|---|
| Avant (sans tension) | 83,2 | 7,0 | 13,2 |
| Intro | 74,2 | 9,2 | 8,7 |
| Couplet | 80,7 | 9,7 | 13,2 |
| Refrain | 97,5 | 10,1 | 13,2 |

  Melodie du refrain 1,81 demi-ton plus haut que celle du couplet en moyenne (9 recettes avec melodie) ; correlation
  tension harmonique / velocite des accords de 0,89 a 0,99 (0 avant : velocite fixe). Distances : I -> V 5, IV 5, vi 7
  (Henry 2017), ii 8, iii 7, viio 8, bVII 10, bVI 14 ; i -> V en mineur 6.
- MP3 : `recettes/ecoute/mp3/ae-forme-avant-apres.mp3` (110 BPM, rendu sec, 52 s chacune) : une forme couplet-refrain
  entiere (intro, couplet, refrain, couplet, refrain, outro, 4 mesures chacune ; la eolien, pop rock, basse en croches,
  arpege, melodie, batterie rock), une recette par partie comme le plugin les compose (`recettes/ecoute/ae-forme/`, la
  version "avant" = les memes sans "tension" ni "partie"), enchainees par `outils/rendu/enchainer_midi.py`. Avant :
  six fois la meme chose. Apres : intro nue (arpege en croches une sur deux, batterie sans charleston hors des temps,
  melodie plus clairsemee, plus douce), refrain plus fort, plus aigu, melodie plus dense, arpege sur deux octaves,
  outro qui retombe. Ecouter : le passage couplet -> refrain, et les accords tendus (V, ii) un peu plus appuyes.
- Captures : `docs/captures-ae/` (rangee de la forme, couplet-refrain, Refrain, 75, 100 et 150 %), comparees a
  `docs/habillage.png`.
- Tests : `compost_moteur` (groupe "tension" : distances de Henry, i -> V en mineur, courbe bornee et deterministe, V plus
  tendu que I, roles qui la lisent, refrain plus fort et plus aigu que le couplet, intro eclaircie, champs refuses hors
  bornes, profils complets), `compost_moteur_tension`, routage `etapeAE` (reglage, recette, table, clip, etat d'avant) ;
  `tests/chef-defaut.json` porte la tension et la partie.
- Relecture par un second agent (lecture seule), corrections faites : la courbe appliquee a la batterie avant
  `basseSurKick` faisait passer des kicks fantomes (30) au-dessus du seuil -> courbe sur une copie ; la liste changeait
  avec la partie sans que le choix le sache -> `Contexte::cadence` (et la partie passee a `reglagesDe` pour les
  emplacements, a l'ecriture et a la lecture de l'etat) ; le V du mineur sortait a 11 (changement de region) -> la
  sensible reste dans la region (6) ; l'arche se decalait quand la phrase ne divise pas le cycle -> comptee dans le
  cycle. Laisse (note) : au changement d'emplacement, une table peut etre calculee une fois avec la partie nouvelle et
  les reglages d'avant (recalculee aussitot).
- Limites et a decider : les valeurs des profils, des poids et des seuils sont SUPPOSE (seul le sens des ecarts est
  source) ; une recette de plusieurs parties (ligne de commande) garde registre et densite de la melodie pour toute la
  piece ; l'ouverture des voix des accords eux-memes n'est pas faite (seul l'arpege s'ouvre) ; le tempo, autre indice de
  Farbood, n'est pas touche (c'est l'hote qui le donne).

## Etape AF : ornements d'accords (2026-12-05), version 0.1.24, moteur 0.24.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 159 (AE) fusionnee a
11:42 UTC ; verrou pose vers 12:15 UTC. Reponse de Fx suivie : question 5 b (menu du type et curseur de quantite).

- Sources : Wikipedia "Nonchord tone" et "Added tone chord" (lues le 04/12, cadrage de l'etape Y) ; J. Peterson,
  "Embellishing Tones", Open Music Theory (lu le 05/12) : appoggiature "usually on a strong part of the beat", quittee
  par degre, "more common ... left by motion downward" ; anticipation "a chord tone heard early", "usually on a weaker
  part of the beat", quittee par la meme note. Regle `accords-ornements` (`savoir/regles/motifs.json`).
- Moteur (`compost/ornements.h`, `ornements.cpp`) : `orner` pose les ornements sur des notes deja rythmees
  (`rythmerAccords`), voix du haut seulement ; un tirage par accord (`Usage::accordOrnement`, nouveau numero 14) compare
  a la quantite ; le type de chaque accord est choisi d'abord, une appoggiature et l'anticipation de l'accord suivant
  (meme voix) gardent celle dont le tirage est le plus petit : plus de quantite garde les ornements d'avant.
  Appoggiature : degre de la gamme au-dessus (1 ou 2 demi-tons), la moitie de la premiere frappe (une noire au plus),
  resolution a 0,8 de la force ; une frappe de moins d'une croche est remplacee, la suivante resout. Note ajoutee : add9
  (2 fois sur 3) ou add6 d'une triade majeure ou mineure, dans la gamme, placee entre les voix au plus loin des notes de
  l'accord, pas sous le sol 3, suit les frappes du haut a 0,85. Anticipation : la note du haut de l'accord suivant, une
  croche avant, si elle n'est pas deja dans l'accord d'avant ; la voix du haut d'avant (et une note ajoutee de meme
  hauteur) s'arrete la. Recette : `harmonie.ornements` { type, quantite } ; l'export MIDI les pose (un plaque fusionne
  les accords repetes, comme avant ; quantite 0 : l'export d'avant a l'octet).
- Plugin : reglages `accords_ornement` (75e, Appoggiature / Note ajoutee / Anticipation / Les trois) et
  `accords_ornements` (76e, 0 a 100 %, defaut 0), en fin de liste, ranges dans les emplacements, suivis par les pupitres
  (reglages des Accords, `nbReglagesRoles` 31) ; menu sur une demi-colonne et curseur derriere "Plus" des Accords (regle
  18). `ecrireOrnements` (Chef.cpp) appelle `orner` sur les notes que la lecture joue (motifs, durees, gate), puis remplit
  `Table::sansVoix` (la voix du haut des accords dont le haut change) et la ligne `Table::ornements` (partie 5, canal des
  accords, nuance de la case a la lecture). `frapper` saute les voix de `sansVoix` ; la ligne joue avec les Accords
  (`lignesMax` 5) ; `notesDuRole` (clip, portee) fait le meme calcul (hauteur hors bornes pour les voix laissees, puis la
  ligne). `memeJeu` compare aussi `sansVoix` et la ligne ; une nouvelle table prise au milieu d'un accord rattaque la
  voix du haut de la ligne comme ses frappes (`reprendreOrnements`). Recette du plugin : `harmonie.ornements` quand la
  quantite est au-dessus de 0. Etat inchange (version 10) : un etat d'avant prend 0 %.
- Mesures (regle 17) : `compost_moteur_ornements --verifier` (nouveau test), tableau complet :
  `recettes/ecoute/mesures-af.md`. 71 recettes d'ecoute, accords seuls avec leur motif :

| Type | Quantite | Accords ornes | Voix du haut etrangere aux changements | Attaques du haut par accord | Appoggiatures resolues par degre | Notes ajoutees dans la gamme / doublees / ecart moyen | Anticipations a la croche |
|---|---|---|---|---|---|---|---|
| avant (aucun) | 0 % | 0.00 | 0.00 | 1.84 | - | - | - |
| appoggiature | 30 % | 0.35 | 0.32 | 2.17 | 169 / 169 | - | - |
| appoggiature | 60 % | 0.57 | 0.52 | 2.39 | 277 / 277 | - | - |
| appoggiature | 100 % | 1.00 | 0.91 | 2.79 | 485 / 485 | - | - |
| note ajoutee | 30 % | 0.26 | 0.00 | 1.84 | - | 125 / 0 / 1.94 | - |
| note ajoutee | 60 % | 0.42 | 0.00 | 1.84 | - | 203 / 0 / 2.19 | - |
| note ajoutee | 100 % | 0.72 | 0.00 | 1.84 | - | 347 / 0 / 2.12 | - |
| anticipation | 30 % | 0.21 | 0.00 | 2.03 | - | - | 103 / 103 |
| anticipation | 60 % | 0.34 | 0.00 | 2.14 | - | - | 166 / 166 |
| anticipation | 100 % | 0.56 | 0.00 | 2.33 | - | - | 273 / 273 |
| les trois | 30 % | 0.21 | 0.03 | 1.94 | 13 / 13 | 50 / 0 / 2.10 | 41 / 41 |
| les trois | 60 % | 0.33 | 0.05 | 2.02 | 29 / 29 | 66 / 0 / 2.26 | 67 / 67 |
| les trois | 100 % | 0.62 | 0.20 | 2.20 | 100 / 100 | 109 / 0 / 2.14 | 94 / 94 |

  "Voix du haut etrangere aux changements" : part des attaques de la voix du haut au debut d'un accord qui ne sont pas
  une note de l'accord (0 avant : aucune tension melodique dans les accords). La part d'accords ornes reste sous la
  quantite pour la note ajoutee (pas sur les accords de septieme ni diminues) et l'anticipation (pas sur le premier
  accord, ni quand la note est deja la).
- MP3 : `recettes/ecoute/mp3/af-ornements.mp3` (90 BPM, rendu sec, accords et basse pulsee, la eolien, i VI III VII i
  iv VII III, 21 s chacun) : avant, appoggiature 60 %, note ajoutee 100 %, anticipation 100 %, les trois 60 %
  (recettes `recettes/ecoute/af-ornements/`). Ecouter : la voix du haut qui attaque un ton au-dessus puis se pose ; la
  couleur add9 ; la note du haut qui arrive en avance sur le temps faible.
- Captures : `docs/captures-af/` (chef a 75, 100 et 150 %, pupitre Accords a 100 %, "Plus" ouvert), comparees a
  `docs/habillage.png` : menu et curseur de droz::ui, orange seulement pour la valeur reglee.
- Tests : `compost_moteur` (groupe "ornements"), `compost_moteur_ornements`, routage `etapeAF` (reglages, recette,
  table, la lecture joue le clip pour les quatre types en plaque et en gallop sans note pendue, etat).
- Relecture par un second agent (lecture seule), corrections faites : en Instantane, changer seulement les ornements
  passait par `memeJeu` (la voix du haut se taisait) -> `sansVoix` et la ligne compares ; table prise au milieu d'un
  accord : la voix du haut ne se rattaquait pas -> `reprendreOrnements` ; anticipation sur une note ajoutee de meme
  hauteur -> la note ajoutee s'arrete ; plus de quantite pouvait retirer une anticipation -> choix des types d'abord,
  conflit tranche par le tirage ; quantite ecrite par `std::to_string` (separateur de la langue) -> `centiemes` ;
  velocite de la ligne arrondie en deux temps -> un seul, comme le clip. Laisse (note) : la ligne de commande fusionne
  les accords repetes d'un plaque, le plugin non (memes regles, pas forcement les memes accords ornes) ; en export
  une piste par voix, une quantite au-dessus de 0 fusionne les unissons entre voix.
- Limites et a decider : forces (0,8, 0,85), proportion add9 / add6, appoggiature toujours par-dessus, anticipation
  rejouee plutot que liee : SUPPOSE. Pas de retard (note de l'accord d'avant tenue puis resolue) : a proposer a Fx si
  le reste plait.

## Etape AG : ternaire, swing, reglages de la batterie, jeux de basse (2026-12-05), version 0.1.25, moteur 0.25.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 161 (AF) fusionnee a
13:07 UTC ; verrou pose a la suite. Reponses de Fx suivies : 6 b (Swing, Force des fantomes, Ouverture du charley ;
Ternaire pour toute la piste) et 7 a "et plus" (inventaire large de jeux de basse).

- Sources lues le 05/12 (liste dans les regles `basse-jeu-dessins`, `rythme-ternaire`, `batterie-fantomes`,
  `batterie-ouverture`) : LANDR "10 bassline styles" ; Attack Magazine "Warehouse rolling techno bass" ; Bonedo
  "Psytrance produzieren #1" ; Wikipedia "Heavy metal gallop" et "Dub music" ; Talkingbass "Bossa nova bass lines" ;
  Splice "How to write a bassline for different genres" ; Soundfly (afrobeat) ; Open Music Theory "Swing rhythms" et
  Yamaha (lus le 04/12, PALIER-4.md 7.3). Aucune source ne donne de grille pour pointee, slap, dub, drum and bass,
  hip-hop, afrobeat : dates deduites, SUPPOSE.
- Moteur : `compost/ternaire.h` (`placerTernaire`, `ternariser`, `finTernaire`) : un seul calcul, pose au dernier moment
  (export MIDI ; table du plugin) sur des notes ecrites droit ; dans chaque temps la seconde croche passe a 1/2 + swing/6,
  lineaire par morceaux ; attaques hors de la grille des doubles croches et fins sur la grille des triolets immobiles
  (jamais applique deux fois, le shuffle reste juste). Recette : `"ternaire": true` (racine), `roles.batterie.swing`,
  `fantomes`, `ouverture` ; `swingDesRoles` (la basse calee sur le kick prend le swing de la batterie) ; `reglerBatterie`
  (charley ouvert dans l'ordre et du 4, du 2, du 3, du 1 ; fantomes = fantomes x 85, 0,35 donne 30) apres l'eclaircie et
  avant la courbe. La partition MusicXML et le rapport restent ecrits droit (comme une partition de jazz "swing").
  `JeuBasse` : roulante, psytrance, pointee, galop, slap, dub, drumAndBass, hipHop, bossa, afrobeat au bout de la liste.
- Plugin : `ternaire` (77e reglage, crans "Croches" Droites / Ternaires dans le bandeau superieur du chef ; colonnes
  du bandeau resserrees pour garder l'etat a droite), `batterie_swing` (78e, en facade de la Batterie),
  `batterie_fantomes` (79e, 35 %) et `batterie_ouverture` (80e) derriere "Plus" de la Batterie ; ranges dans les
  emplacements (`reglagesDe` lit le ternaire, qui change la table des accords), les trois de la batterie suivis par les
  pupitres (`nbReglagesRoles` 34). `basse_jeu` a 26 valeurs (menu : familles Electro, Rock et funk, Reggae latin afro ;
  echelle du plus simple au plus dense d'apres les mesures). `appliquerTernaire` (Chef.cpp) en fin de `composerTable` :
  lignes (tolerance d'un millieme de noire, dates en float) et frappes des motifs, retriees par insertion. Etat
  inchange (version 10) : un etat d'avant prend les defauts.
- Mesures (regle 17) : `compost_moteur_rythme --verifier` (nouveau test), tableau complet `recettes/ecoute/mesures-ag.md`.
  Ternaire sur 61 recettes avec des roles : rapport longue / courte des croches 1,00 -> 2,00 (accords, arpege, melodie,
  basse), 1,08 -> 1,99 (batterie : shuffle et jazz deja ternaires) ; plus aucun contretemps droit ; attaques sur les temps
  inchangees ; sans ternaire, 61 exports identiques a l'octet. Swing de la batterie 0 / 50 / 100 % : 1,08 / 1,44 / 1,99.
  Fantomes 0 / 35 / 70 / 100 % : 0 / 152 / 152 / 152 notes, force 30 / 59 / 85. Charley ouvert 0 / 25 / 50 / 100 % :
  0,71 / 1,19 / 1,83 / 3,04 ouverts par mesure, aucun doublon. Jeux (attaques par mesure) : drum and bass 2, dub et
  hip-hop 3, bossa 4, pointee 5, afrobeat 6, slap 9, galop et psytrance 12, roulante 16.
- MP3 (100 BPM, la eolien, i VI III VII, deux tours de 4 mesures, recettes `recettes/ecoute/ag-rythme/`) :
  `ag-ternaire.mp3` (tous les roles en croches, droit puis ternaire) ; `ag-batterie-reglages.mp3` (funk : swing 0, 50,
  100 % ; fantomes 0 et 100 % ; charley ouvert 25 et 100 %) ; `ag-basse-jeux.mp3` (les dix jeux, chacun sous une
  batterie de son style). Ecouter : le balancement du ternaire, la caisse claire fantome du funk, l'ouvert du "et" du 4,
  et juger les jeux deduits (slap, dub, afrobeat).
- Captures : `docs/captures-ag/` (chef a 75, 100 et 150 %, pupitre Batterie a 100 %, "Plus" ouvert), comparees a
  `docs/habillage.png` : crans et curseurs de droz::ui, orange pour la valeur reglee ; l'etat du bandeau superieur
  ("Lecture, 120 BPM") tient encore a 100 %.
- Tests : `compost_moteur` (groupe "ternaire", jeux de basse dans "lignes"), `compost_moteur_rythme`, routage `etapeAG` ;
  `etapeV` compte 8 reglages "batterie..." retires, `etapeAF` accepte plus de 76 reglages ; essais MCP : jeu refuse
  "zouk" (slap existe). pluginval niveau 5 : SUCCESS. `droz.py fiche-params` : vert.
- Relecture par un second agent (lecture seule), corrections faites : la fin d'une note de shuffle (2/3) etait deplacee
  en ternaire et mordait sur la courte suivante -> `finTernaire` laisse les fins sur la grille des triolets ; tolerance
  trop serree pour les dates en float de la table (3/4, 5/4, cycles longs) -> un millieme de noire ; frappes des motifs
  retriees apres deplacement.
- Limites et a decider : doubles croches en ternaire placees lineairement (1/3, 5/6) ; swing a la croche seulement (pas
  de "swing 16") ; ordre du charley ouvert ; forces douces de roulante et psytrance : SUPPOSE. Les grooves par pas et
  les accents partages sont l'etape AH.

## Etape AH : grooves et grille rythmique commune (2026-12-05), version 0.1.26, moteur 0.26.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 163 (AG) fusionnee a
14:02 UTC ; verrou pose a 14:42 UTC. Decision suivie : "humaniser n'apporte pas de groove" (01/12) : des gabarits
publies, pas du hasard.

- Sources lues le 05/12 (regles `groove-gabarits`, `accents-grille-commune`, `melodie-caisse-claire`) : Attack Magazine,
  entretien avec Roger Linn sur le swing de la MPC (seconde double croche de chaque croche retardee ; 50 % droit, 54 %
  detend sans sonner swing, 66 % triolet parfait, reglages utiles jusqu'a environ 70 %) ; Biamonte, "Formal functions
  of metric dissonance in rock music" (Routledge Companion to Popular Music Analysis, 2018, p. 192-194 : la melodie fait
  contrepoint au backbeat en appuyant 1 et 3 ou les contretemps, les couches se rejoignent en fin de phrase ; le kick et
  la basse coincident souvent) ; Berklee Online, "Singers: how to talk to your band about grooves". Non lu (page
  refusee) : Camara et al. (RITMO, Oslo) sur le jeu laid-back et pushed : amplitudes de En arriere / En avant SUPPOSE.
- Moteur : `compost/groove.h` (gabarits, `placerGroove`, `forceGroove`, `grooverForces`, `grooverDates`,
  `accentsBatterie`, `caisseClaire`, `backbeat`, `motifDesAccents`, `attaquesAccords`, `calerMelodie`) ; recette :
  `"groove"` (racine), `harmonie.accents` ("motif", "batterie"), `roles.melodie.accents` ("libre", "batterie",
  "accords") ; `motifDesAccords` (recette.h) donne le motif que les accords jouent, lu par l'export et par la grille de
  la melodie. Le groove se pose a l'export : forces sur les dates droites, ternaire, puis decalages sur les notes restees
  sur la grille des doubles croches. La melodie se cale dans `composer`, avant le critique.
- Plugin : `groove` (81e reglage, menu dans le bandeau superieur du chef, a cote des Croches), `accords_accents` (82e,
  derriere "Plus" des Accords : chez le chef, une rangee de plus, les reglages avances passent a la ligne au-dela de
  9 demi-colonnes), `melodie_accents` (83e, en facade de la Melodie, la place libre de la rangee). Ranges dans les
  emplacements ; les deux accents suivis par les pupitres (`nbReglagesRoles` 36). Table : `grooverForcesTable` avant
  `appliquerTernaire`, `grooverDatesTable` apres ; accords sur la batterie dans `ecrireLignes` (frappes de la premiere
  mesure, gate pose) ; melodie calee dans `ecrireMelodie` (batterie de la table, frappes de la table). Etat inchange
  (version 10) : un etat d'avant prend les defauts.
- Mesures (regle 17) : `compost_moteur_accents --verifier` (nouveau test), tableau `recettes/ecoute/mesures-ah.md`. Neuf
  recettes avec une melodie, chacune sur cinq batteries (45 pieces). Melodie sur la caisse claire, styles a backbeat :
  33 % -> 0 % (calee sur la batterie ou sur les accords). Melodie sur un accent permis (kick) : rock 42 -> 54 %, funk
  47 -> 55 %, boom bap 34 -> 55 %, house 42 -> 42 %, reggae 20 -> 20 % (une seule frappe, au 3). Attaques deplacees : 33
  a 46 %. Aucune note perdue. Accords sur les accents de la batterie : 76 % (motif) -> 100 %. Grooves sur l'export :
  seconde double croche a 54,2 / 57,9 / 62,1 / 66,7 / 70,8 % de la croche ; temps 2 et 4 a +14,6 ms (En arriere) et
  -10,4 ms (En avant) a 120 BPM ; Accents : forces 92 / 85 / 86 / 72 / 28 (1, 3, 2 et 4, contretemps, doubles) contre
  84 / 82 / 86 / 80 / 35. Groove aucun et melodie libre : exports identiques a l'octet.
- MP3 (100 BPM, la eolien, i VI III VII, deux tours de 4 mesures, recettes `recettes/ecoute/ah-grooves/`) :
  `ah-grooves.mp3` (batterie funk, basse funk, arpege en doubles croches : aucun, MPC 54, 62, 66, 71, En arriere,
  Accents) ; `ah-accents.mp3` (batterie rock : melodie libre, calee sur la batterie, sur les accords en tresillo ; puis
  batterie funk : accords en croches, puis sur les accents de la batterie). Ecouter : le balancement des doubles croches
  de 54 a 71 %, la caisse claire un peu en retard de En arriere, la melodie qui quitte les temps 2 et 4, les accords qui
  frappent avec le kick et la caisse claire.
- Captures : `docs/captures-ah/` (chef a 75, 100 et 150 %, Accords avec "Plus" ouvert ; chef Melodie et pupitre Melodie a
  100 %), comparees a `docs/habillage.png`.
- Relecture par un second agent (lecture seule), corrections faites : le motif des accents des accords etait lu sur la
  batterie finale (fantomes rendus plus forts par le reglage ou la tension comptes comme accents) -> pris sur le patron,
  avant les reglages de jeu (`Composition::motifAccents`) ; En arriere, En avant et Accents lisaient la mesure de 4 temps
  en toute mesure -> seulement en 4/4 (`grooveSelonMesure`) ; une note a l'attaque hors grille (ternaire) gardait sa fin
  et chevauchait la suivante avancee -> la fin suit ; `calerMelodie` : la note d'avant suivie d'un court silence n'etait
  pas raccourcie -> elle s'arrete avant l'attaque avancee ; batterie sans accent : le motif choisi (comme le plugin).
  Reste noté (mineur) : un motif de 3 noires lit les pas du groove dans le motif.
- Tests : `compost_moteur` (groupe "groove"), `compost_moteur_accents`, routage `etapeAH` ; `etapeAG` accepte plus de 80
  reglages ; `etapeAA` : moteur 0.26.0, dix reglages a la Melodie.
- Limites et a decider : amplitudes de En arriere / En avant et facteurs des Accents (SUPPOSE) ; un seul groove pour
  toute la piste (pas un par role) ; grooves extraits d'enregistrements (Groove MIDI Dataset) pas faits ; calage de la
  melodie a une double croche au plus ; la grille "Accords" ignore les motifs propres aux cases.

## Etape AI : modulation et emprunts phrases (2026-12-05), version 0.1.27, moteur 0.27.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 165 (AH) fusionnee a
15:52 UTC ; verrou pose a 16:42 UTC.

- Sources lues le 05/12 (regles `modulation-tons-voisins`, `modulation-pivot`, `modulation-retour`, `modulation-directe`
  de `savoir/regles/progressions.json`) : Open Music Theory (Gotham et al.), "Extended Tonicization and Modulation to
  Closely Related Keys" (tons voisins = une alteration d'ecart ; en majeur I -> V et I -> vi les plus courants, en mineur
  i -> III et i -> v ; meilleur pivot : sous-dominante dans les deux tons, puis l'ancienne tonique devenue
  sous-dominante ; "V becomes I" est un mauvais pivot ; la cadence etablit le ton) ; NPR 2022 d'apres Chris Dalla Riva
  (un quart des numeros un du Billboard des annees 1960 a 1990 changent de ton, souvent d'un demi-ton ou d'un ton vers le
  haut, au dernier refrain) ; Griffiths 2015, Popular Music 34(1) (resume seul : la modulation "truck-driver"). Non lus
  (pages refusees) : Griffiths en entier, Hanenberg (MTO 22.2, "Rock Modulation and Narrative").
- Moteur : `compost/modulation.h` (`TonVoisin`, `Passage`, `tonDe`, `pivotEntre`, `casesDePassage`, `modeMajeur`) ;
  recette : `sections[].modulation` (`depuis` : le ton principal ; `passage` ; `retour` ; `garder` : cases dont l'accord
  ecrit l'emporte). La section est composee dans le ton de la recette ; les cases de passage, calculees a la lecture,
  remplacent celles du cycle dans `demandeDe` (imposees : le style choisit le reste autour d'elles). Pivot : accord
  commun, sans fonction de dominante (V ou sensible) dans l'un ou l'autre ton, ni tonique du ton d'arrivee ; puis
  V(7)/I et I ; retour : V(7)/x (x = la tonique principale lue dans le ton de la partie, alteree si besoin : V/bVII),
  precede d'un pivot de retour (ayant une fonction de sous-dominante) a partir de 6 cases. Triades : V ; quatre sons :
  V7. Rapport : une ligne "modulation". Sans "modulation" : les fichiers d'avant (references : seule la ligne de version
  change).
- Plugin : `tonalite_partie` (84e reglage) et `passage_partie` (85e), menus sur la ligne Tonique et Mode du chef (regle
  18), ranges dans les emplacements. Le ton principal = l'emplacement de la premiere partie de la forme, releve par la
  minuterie (`releverPrincipal`, atomiques) et a la lecture de l'etat ; `reglagesParametres` applique le ton voisin
  (`appliquerTonalite`, table calculee une fois : `tonaliteDeLaPartie`) : tout le plugin (selecteur, saisie, clip,
  orthographe) voit le ton de la partie. La premiere partie reste Reglee (menu grise). `recetteDe` ecrit la modulation
  (cases fixees a la main en `garder` ; demi-ton et ton sans retour : le changement de ton du pop). Le contexte de la
  progression choisie et la cle des notes imposees portent la modulation. Interface : Tonique et Mode grises quand un
  ton voisin decide, le libelle dit le ton ("Tonalite de cette partie : Do ionien (majeur)"), Passage actif seulement
  quand la partie module. Etat inchange (version 10) : un etat d'avant prend Reglee et Pivot.
- Mesures (regle 17) : `compost_moteur_modulation --verifier` (nouveau test), tableau `recettes/ecoute/mesures-ai.md`.
  71 recettes d'ecoute, chacune rejouee dans les 8 tons voisins de son ton (568 parties par maniere) :

| Maniere | Notes hors du ton principal au 1er accord | 1er accord commun aux deux tons | Nouveau ton etabli (V -> I) | Retour (derniere case = V du ton principal) |
|---|---|---|---|---|
| Avant (ton change sans passage) | 0,72 | 36 % | 7 % | 10 % |
| Pivot | 0,20 | 76 % (100 % des cycles de 4 cases et plus quand un pivot existe) | 100 % | 100 % |
| Dominante secondaire | 1,07 | 18 % | 100 % | 100 % |

  Sans accord commun (homonyme, demi-ton : 0 a 1 %) le pivot devient la dominante du nouveau ton. La dominante
  secondaire entre volontairement par une note etrangere (la sensible du nouveau ton).
- MP3 (110 BPM, rendu sec, recettes `recettes/ecoute/ai-modulation/`, enchainees par `outils/rendu/enchainer_midi.py`,
  qui accepte maintenant une longueur par fichier, `b.mid@8`) : `ai-pivot.mp3` : couplet en la mineur, pont de 8 mesures
  en do majeur, refrain en la, dernier refrain un ton plus haut (directe) ; d'abord AVANT (le pont simplement regle en
  do), puis APRES (pivot : ii, V/I, I ... ii, V/vi = re mineur, sol, do ... re mineur, mi majeur). `ai-dominante.mp3` :
  couplet en la, pont en fa majeur (relatif de la sous-dominante), refrain ; avant, puis dominante secondaire (V/I, I ...
  V/iii = do, fa ... mi majeur). Ecouter : l'entree du pont qui glisse au lieu de sauter, et le mi majeur final du pont
  qui ramene le refrain en la.
- Captures : `docs/captures-ai/` (chef a 75, 100 et 150 %, pupitre a 100 % ; Partie 2 en Relatif, Pivot, cycle de 8),
  comparees a `docs/habillage.png` (couleurs, polices, menus de droz::ui ; menus grises en gris attenue). Outil :
  `docs/captures-ai/capture_ai.cpp`.
- Tests : `compost_moteur` (groupe "modulation"), `compost_moteur_modulation`, routage `etapeAI` ; `etapeAH` accepte plus
  de 83 reglages ; `etapeAA` : moteur 0.27.0. pluginval niveau 5 : SUCCESS (Linux, local).
- Relecture par un second agent (lecture seule), corrections faites : la progression choisie gardait les accords de
  passage quand on changeait Tonalite ou Passage -> la modulation entre dans le `Contexte` ; une case fixee a la main
  sur une case de passage rendait la liste inutilisable -> `garder` ; une note imposee survivait a un changement de
  passage et faisait echouer la composition -> la cle de la note porte la modulation ; la premiere partie pouvait
  prendre un ton voisin d'elle-meme -> toujours Reglee ; le selecteur lisait le mode regle au lieu du mode applique ->
  mode de la partie ; pivot de retour sans fonction accepte -> refuse ; demi-ton et ton revenaient a chaque tour -> sans
  retour dans le plugin. Laisse (note dans FICHE.md, Questions ouvertes) : une partie qui boucle sur elle-meme rejoue
  entree et retour a chaque tour ; deux accords par mesure et cycle impair ; pentatoniques sans passage.
- Limites et a decider : le ton principal est celui de la premiere partie de la forme (SUPPOSE) ; les emprunts d'un
  seul accord dans la phrase (tonicisation breve) restent a la main (selecteur : dominantes secondaires, emprunts) ; pas
  de reglage "Tonalite" sur un pupitre (il suit la table du chef).

## Etape AJ : critique visible et reparation par MCP (2026-12-05), version 0.1.28, moteur 0.28.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 167 (AI) fusionnee a
17:47 UTC ; verrou pose a 18:43 UTC.

- Pas de source nouvelle : le critique ne cree aucune regle, il rassemble les verdicts que le moteur rend deja (conduite
  des voix, Huron 2001 ; basse posee ; melodie contre basse ; avis melodie contre accords) et montre la notice de chaque
  regle (niveau P, C, I et source, deja dans la base). Regles nouvelles, niveau I signe Claude : `critique-piece`,
  `critique-reparation`, `critique-voyants` (`savoir/regles/lignes.json`), `mcp-critiquer` (`mcp.json`).
- Moteur : `compost/critique.h` (`Remarque`, `critiquerPiece`, `Bilan`, `noticeDe`, `Reparation`, `reparer`).
  Reparations, chacune mesuree en refaisant la piece : accords une octave plus bas (geste dans le DAW ; refusee si une
  voix passerait sous la basse), voix elastiques, autre graine (la meilleure de 8 ; les cases ecrites restent), conduite
  en bloc (seulement s'il reste des erreurs ; listee, jamais conseillee : elle change la regle), laisser. Gardee si elle
  retire une remarque sans ajouter d'erreur. `Composition::lue` : la recette telle que lue (composer y pose les reglages
  de la partie, etape AE, une seule fois : refaire depuis `recette` les aurait poses deux fois ; `proposer` corrige
  aussi). Ligne de commande : `compost critique <recette.json>` (JSON : accords, bilan, remarques avec niveau, titre et
  source, reparations et champs de la recette a changer). References : seule la ligne de version change.
- MCP : `critiquer_composition` (recette ou chemin ; texte par role et par case ; `appliquer` : la conseillee, ou
  `reparation`, ecrite dans `<nom>-reparee.json/.mid/.musicxml/.rapport.txt` ; la recette donnee n'est jamais modifiee).
- Plugin : la table porte au plus 48 remarques (`RemarqueTable` : role, case, voix, gravite, regle, texte de 160 octets
  coupe sans casser l'UTF-8), une par regle, case et role (la plus grave l'emporte), rangees par le fil du chef :
  Accords a la premiere case de l'accord (a chaque tour d'un cycle joue deux fois), Basse (ligne posee), Melodie
  (refaite sur la melodie jouee, apres le calage sur les accents). Le fil audio ne les lit pas (table un peu plus grosse,
  meme copie). Voyants dans `Cycle` : point plein ou cercle orange (droz::ui accent), diametre d'un interligne, en haut a
  droite de la case ; sur le filet d'une portee repliee. Info-bulle : case et accord, chaque remarque, regle, niveau et
  lettre, source (240 caracteres au plus), puis "Rien n'est corrige d'office". Reglage `critique` (86e, non
  automatisable, propre a l'instance, hors emplacements) ; bandeau superieur resserre pour lui faire place (l'etat
  garde sa colonne a droite). Etat inchange (version 10) : un etat d'avant prend Visible.
- Mesures (regle 17) : `compost_moteur_critique --verifier` (nouveau test), tableau `recettes/ecoute/mesures-aj.md`.

| 71 recettes d'ecoute | Avant l'etape | Apres |
|---|---|---|
| Remarques visibles dans le plugin, avec niveau et source | 0 % (rien n'etait montre) | 100 % (134 sur 134, toutes C) |
| Remarques (erreurs) avant / apres la reparation conseillee | - | 134 (23) -> 53 (23) |
| Recettes a remarques ameliorees par la reparation conseillee | - | 18 sur 34 (53 %, toutes par une autre graine) |

  Par role : Accords 94, Basse 27, Melodie 13. Les 23 erreurs sont des paralleles dans des progressions ecrites a la
  main (aucune graine n'y change rien) ; la conduite en bloc les ferait devenir des licences, ce n'est pas une correction.
- Son : inchange (affichage seulement) : pas de MP3.
- Captures : `docs/captures-aj/` (chef a 75, 100 et 150 %, Critique masquee, pupitre a 100 % : voyant sur la portee
  repliee de la Basse ; graine 1, la dorien, basse fondamentale-quinte : une quinte parallele a la case 3), comparees a
  `docs/habillage.png` (seule couleur vive : l'accent orange ; polices et curseurs a crans de droz::ui). Le numero de
  version de la capture est celui du dossier de compilation local (0.1.27) : la Release dira 0.1.28.
- Tests : `compost_moteur` (groupe "critique", dont une recette avec tension), `compost_moteur_critique`, `compost_mcp`
  et `compost_mcp_sdk` (outil nouveau), routage `etapeAJ` (reglage, remarques rangees, 7 modes x 6 graines x trois
  grilles dont deux mesures par accord et des durees de case differentes, voyants, info-bulle, Masquee, pupitre) ;
  `etapeAI` accepte plus de 85 reglages ; `etapeAA` : moteur 0.28.0. pluginval niveau 5 : SUCCESS (Linux, local, sans
  les essais d'interface).
- Relecture par un second agent (lecture seule), corrections faites : bilans faux avec "tension" (refaire depuis la
  recette lue) ; "accords une octave plus bas" ne recalculait que les avis (refusee maintenant si une voix passe sous la
  basse) ; conduite en bloc conseillee alors qu'elle ne corrige rien (jamais conseillee) ; un avertissement pouvait
  cacher une erreur de la meme regle (la plus grave l'emporte) ; second tour d'un cycle decoupe sans remarque Accords ;
  info-bulle d'un voyant figee apres une nouvelle table ou Masquee (effacee au dessin) ; tests sans decoupe ni deux
  mesures par accord (ajoutes) ; commentaire deplace dans la ligne de commande. Laisse : la colonne Sortie passe de 112 a
  100 (« Tous les roles » tient encore a 75 et 100 %, verifie sur les captures).
- Limites et a decider : 48 remarques au plus dans la table (le reste compte, l'info-bulle renvoie a l'outil MCP) ;
  pas de voyant sur l'Arpege ni la Batterie (aucune regle ne les juge) ; pas de reparation proposee dans le plugin lui-meme
  (Claude par MCP, comme decide le 01/12 : "critique deterministe + citations + Claude par MCP").
