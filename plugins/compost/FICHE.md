# Fiche : Compost

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

Cette fiche decrit Compost tel qu'il est (version 0.1.51, chaine 9 : `paliers/CHAINE-9.md`) : un generateur MIDI
harmonique, un chef qui compose avec le moteur (`moteur/`, base `savoir/`) et des pupitres qui jouent chacun un role
de sa table, cales sur l'hote. `paliers/` et `DECISIONS.md` font foi pour la cible. Ce que chaque version a change :
`FICHE-HISTORIQUE.md` (0.0.3 a 0.1.21), puis `NOTES.md` et les journaux `JOURNAL-ETAPES-*.md` ; le detail des tests de
W a BH : `VERIFICATIONS.md`.

## Intention

Un generateur MIDI harmonique multipistes pour Live : un chef compose la progression avec le moteur de Compost
(tonique, gamme, poids des styles, rang, graine), des pupitres, un par piste, en jouent chacun une partie (Basse, Accords,
Arpege, Melodie), la basse, l'arpege et la melodie lies aux accords,
cales sur le tempo de l'hote. Pour composer et jouer en live a partir de progressions qui tiennent la route.

## References d'ecoute

- Scaler 3 (synchro entre instances, une instance par instrument dans Live) : on prend la forme, pas le mini-DAW.
- Captain Plugins (etat partage entre plugins) : on prend l'idee du partage, pas les cinq plugins separes.
- Les dix progressions ecoutees dans Live au palier 1 (`recettes/ecoute/`) : ce que le moteur sait faire.

## Numeros de version

Demande de Fx (31/12/2026) : des numeros coherents avec Humus, qui disent l'avancement. La nouvelle fenetre sort donc en 0.9.0,
apres la 0.1.56. Ensuite : une nouveaute fait monter le deuxieme chiffre (0.10.0), une correction le troisieme (0.9.1). La
1.0.0 attend l'accord de Fx et la liste de `docs/METHODE.md`.

## Signal

- Pas d'entree audio. Entree MIDI ignoree.
- Chef : a chaque changement de reglage, une recette (une section, un cycle de N accords, quatre voix), composee par
  le moteur dans un fil hors temps reel. Le resultat (hauteurs par case et par voix, chiffrages) est copie dans une
  table de taille fixe publiee sous `juce::SpinLock` ; le fil audio fait seulement un `ScopedTryLock` et une copie,
  et garde l'ancienne table si le verrou est pris. Meme reglages = meme recette que `compost <recette.json>` (ligne
  de commande) = memes accords et memes voix (`tests/chef-defaut.json` pour les reglages par defaut).
- Composition impossible : la table d'avant reste, le message s'affiche au pied de l'interface.
- Progressions (etape AD, 0.1.22, moteur 0.22.0) : en fin de phrase (4 cases dans un cycle de 8, sinon tout le cycle),
  les accords que le style fait suivre de la tonique pesent plus (demi-cadence au milieu, retour a la tonique en fin de
  boucle ; regle `progression-cadence`) ; une case peut reprendre l'accord d'avant selon le Rythme harmonique (regle
  `progression-repetition`). La liste des progressions est le melange des motifs de reprises : sur 8 cases en quatre
  sons, les 500 premieres couvrent environ 16 % du style (52 % avant) ; au-dela, le curseur Commune -> Rare tire dans
  la queue.
- Tension et forme (etape AE, 0.1.23, moteur 0.23.0) : chaque case a une tension de 0 a 1 (energie de la partie,
  tension de l'accord d'apres Lerdahl, arche de la phrase, pente de la partie ; regles `tension-*`). Les velocites de
  tous les roles la suivent (accords par case, `Table::nuance` ; lignes note par note) ; la partie jouee (Intro,
  Couplet, Refrain... d'apres la forme) donne son profil : registre et densite de la melodie, ouverture de l'arpege,
  densite de la batterie et de l'arpege, cadence de fin de phrase (regle `forme-profil`). Reglage "Energie de cette
  partie" ; Sans : le calcul d'avant.
- Ornements d'accords (etape AF, 0.1.24, moteur 0.24.0 ; `compost::orner`, regle `accords-ornements`) : poses sur les
  notes des accords telles que la lecture les joue (motifs, durees par case, gate). Dans la table : `sansVoix` (par case,
  la voix du haut que les frappes ne jouent plus) et la ligne `ornements` (cette voix, ornement compris, et les notes
  ajoutees), jouee sur le canal des accords avec la nuance de sa case ; le clip et la portee font le meme calcul
  (`notesDuRole`). La ligne de commande les lit dans `harmonie.ornements` (type, quantite) et les pose sur son export ;
  elle fusionne les accords repetes d'un plaque (le plugin non) : memes regles, pas forcement les memes accords ornes.
- Pupitres : le premier chef declare dans le processus du DAW (le meneur) recopie sa table, depuis son fil, dans
  une diffusion commune (meme regle : SpinLock, `ScopedTryLock` cote audio). Un pupitre la lit et joue son role.
  Sans chef : il se tait et le dit.
- Lecture : position de l'hote en noires -> case du cycle (une case = deux mesures, une mesure ou une demi-mesure de
  l'hote, reglage Duree) -> frappes du motif dans la case (le motif repart au debut de chaque case, se repete s'il
  est plus court, est coupe s'il est plus long ; regle `motif-lecture`) -> notes du role : Basse = la voix grave (canal 1), Accords = les trois voix du haut (canal 2),
  Sortie "les quatre voix" = les deux. Basse posee (jeu autre que "Suivre le motif") et Arpege (canal 3) : une ligne
  de la table (etape N, ci-dessous), jouee note par note sur la grille de l'hote ; la ligne de basse remplace alors la
  voix grave, aussi dans "les quatre voix". Melodie (canal 4) : une ligne de la table (etape P), comme l'arpege. Le cycle est ancre au debut du morceau et boucle : partir de la mesure k donne
  ce que donne la lecture depuis zero a la mesure k.
- Accords tenus : au debut de chaque case, les notes qui partent recoivent leur note-off, les nouvelles leur
  note-on, au meme echantillon. Une note commune a deux accords voisins continue (notes communes "Tenues", par
  defaut) ou recoit note-off puis note-on au meme echantillon ("Rejouees"). Velocites fixes (basse 96, accords 80).
- Nouvelle table (reglage, graine, preset) : jouee a partir de la mesure suivante. Depart, arret, boucle, saut,
  contournement, changement de role, de sortie, de mesure ou de source : note-off de tout, puis l'accord de la case
  en cours attaque au debut du bloc (sauf a l'arret et en contournement).
- Lignes des roles (etape N, `paliers/PALIER-3.md` 4.5) : le chef les calcule avec le moteur (`compost::ligneDeBasse`,
  `compost::arpeger`, memes regles et memes notes que la recette avec `roles` en 4/4), sur un cycle, sur la grille de
  la mesure de l'hote (3/4 : trois noires par case en marchante ; deux mesures par accord : huit), et les copie dans la
  table, dates en cases (la lecture les remet sur la duree reelle de la case de l'hote : 7/8 compris), 1 024 notes au
  plus par ligne : au-dela, cette ligne se tait et le pied de la fenetre le dit, les accords jouent (l'arpege le plus
  dense en 4/4, 1/32 triolet sur 16 mesures, fait 768 notes). L'arpege joue les voix du haut (sans la voix grave). Le fil audio lit les notes
  et les joue a leur date ; une note en cours au depart ou apres un saut attaque au debut du bloc ; une nouvelle table
  entre a la mesure suivante. Velocites : basse 96, arpege 80, melodie 90 (force des notes du moteur ; melodie un peu
  au-dessus des accords, choix fait). Depuis 0.1.21 (etape AC, regle `melodie-dynamique`), la force des notes de la
  melodie suit la phrase (66 a 110 dans le moteur, soit environ 70 a 116 en sortie) : crescendo vers le sommet puis
  diminuendo, plus fort dans l'aigu (3 dB par octave) et sur les temps forts.
- Melodie (etape P) : le chef la compose avec `compost::composerMelodie` (regles `melodie-*`, etape O), sur un cycle,
  memes notes que la recette avec `roles.melodie` en 4/4 a une mesure par accord (test). Grille : la mesure de l'hote
  arrondie a la noire, composee sur 2, 3 ou 4 temps (le moteur ne sait que ceux-la : 6/4 = 3 temps de deux noires,
  5/4 et 7/4 = 4 temps etires, 3/4 a deux accords par mesure = 2 temps d'une noire et demie) ; a deux mesures par accord, chaque accord compte pour deux mesures (phrases, temps forts et
  cadences en vraies mesures). Elle est jugee contre la basse jouee : la ligne de basse posee, sinon la voix grave
  (regle `melodie-critique`). Le cycle est une piece entiere pour le moteur : une phrase de 4 mesures sur un cycle de 4
  accords finit sur sa cadence a chaque tour ; la reprise aa' demande au moins deux phrases (8 accords, ou phrase de 2).
  Chaque note porte son orthographe (le nom qu'elle a dans l'accord de sa case, sinon dans la gamme) pour la portee.
  Refusee par le moteur (registre trop etroit, mesure trop courte) : elle se tait, le pied le dit, le reste joue.
- Moteur seul (etape S, 0.1.7, pas encore en facade : le plugin compose comme en 0.1.6) : voix elastiques (recette
  `voix.elastiques` ; regles `voix-elastiques`, `voix-basse-libre`) : trois voix d'accord sous la fenetre de la melodie
  et au-dessus de do3 quand une basse est posee ; une basse qui ne suit pas le motif joue a part et libere la voix grave
  des accords (voicing sans fondamentale permis sur un accord de quatre sons). Critique "melodie contre accords"
  (regles `critique-doublure`, `critique-croisement`, `critique-seconde`, `critique-densite`) : il signale, propose
  (baisser les accords d'une octave, voix elastiques, laisser ; nombre d'avis avant et apres) et ne corrige rien.
  Sorties combinables (`export.sorties` : roles, un canal, voix separees sans le canal 10 ; regle `export-sorties`).
  Ligne de commande, serveur MCP (`elastiques`, `sorties`) et rapport ; le plugin les prendra a l'etape V.
- Moteur seul (etape T, 0.1.8, pas encore en facade) : batterie (recette `roles.batterie` ; regles `batterie-*`,
  patrons sources de `savoir/batterie/patrons.json`) : 20 patrons dans 12 styles (house, techno, rock, funk, boom bap,
  trap, drum and bass, reggae one drop et steppers, dembow, bossa, shuffle, jazz), du plus simple au plus dense ;
  remplissages en fin de phrase de 4 ou 8 mesures ou de section, crash et kick au temps qui suit ; canal 10 aux numeros
  General MIDI, dans tous les modes de sortie ; pas de partie de batterie dans la partition. Basse et kick : Suit (la
  basse attaque sur les kicks), Evite (entre les kicks, coupee au kick), Libre ; defaut du patron. 4/4 seulement.
  Ligne de commande, serveur MCP (`batterie`, `densite`, `basse_kick`, `remplissage`) et rapport ; le plugin la
  prendra a l'etape V (role Batterie).
- Moteur seul (etape U, 0.1.9, pas encore en facade) : navigateur de progressions unifie (`compost/navigateur.h` ;
  regles `navigateur-*`) : la liste du catalogue telle quelle, chaque ligne avec un identifiant stable (`p1:I V vi
  IV`, accords en ecriture de reference : ni le rang, ni les poids, ni la tonique ne le changent), son segment dans la
  masse du style, ses etiquettes de style (trois au plus, non hermetiques) et ses familles ; etiquettes de filtre
  allumees a 100 % chacune, aucune = tous les styles ; 🎲 = le tirage pres de la position (catalogue-rang) ; une
  progression gardee (etat 0.1.5, cases x0 a x7) se retrouve par son identifiant. Formes du morceau
  (`savoir/formes/formes.json`, `compost/formes.h` ; regles `forme-*`) : 11 formes de la boucle (defaut, comportement
  d'avant) au rondo, rangees de la plus courante a la plus rare d'apres Summach 2011, de Clercq 2017 et Hit Songs
  Deconstructed 2024-2025, les formes des etiquettes allumees en tete ; chaque partie distincte est un emplacement (8
  au plus, couplet 1 et 2 partagent leur progression), la boucle garde Partie 1 a Partie 8. Ligne de commande
  (`compost navigateur`, `compost formes`) et serveur MCP (`navigateur_progressions`, `formes_du_morceau`) ; le
  plugin les prendra avec la refonte de l'interface (etape V puis chaine 5).
- Role Batterie (etape V, 0.1.10, `paliers/PALIER-4.md` 7.2) : une piste dont le reglage `batterie` est allume joue la
  batterie que le chef calcule a chaque composition (`compost::jouerBatterie`, le patron choisi repete sur le cycle,
  remplissages comptes dans le cycle) : canal 10, numeros General MIDI, force du patron telle quelle (accent, normale,
  fantome). Elle joue seule, meme en sortie "Les quatre voix". Hors 4/4 (etape AL, 0.1.30, regle `batterie-mesures`) :
  elle lit la signature de l'hote (3/4 et 6/8 durent pareil, ils ne se jouent pas pareil) et joue dans la vraie mesure
  3/4, 5/4, 6/8, 7/8 ou 12/8 ; dix patrons y sont ecrits (Valse 3/4, Rock 3/4, Ballade 6/8, Ballade 6/8 balancee, Slow
  blues 12/8, Triolets 12/8, Rock 5/4, Jazz 5/4 en 3 + 2, Rock 7/8, Rock 7/8 en 3 + 2 + 2). Un patron choisi dans une
  autre mesure laisse la place a l'equivalent de la mesure de l'hote (meme style, puis meme debit ternaire ou droit, puis
  densite par noire la plus proche) et la portee de batterie le dit en petit ("Mesure 7/8 : joue "Rock 7/8""). Les
  lignes (basse, arpege, melodie) se composent sur la grille de l'hote : 6/8 en deux noires pointees, 12/8 en quatre,
  7/8 en quatre temps etires ; la basse en Suit attaque sur chaque kick de la vraie mesure. En 6/8, 12/8 et 7/8 : pas de
  swing, de Croches ternaires, de groove ni d'ouverture du charley (la grille n'est pas en noires ; le 6/8 et le 12/8
  sont deja ternaires). Autre mesure (2/4, 9/8...) : elle se tait et son pupitre le dit.
  L'Ecoute la joue depuis la 0.1.11 (etape W, retour 16) : une petite synthese par frappe du canal 10 (kick, caisse
  claire, clap, cercle, charleys ferme et ouvert, toms, crash, ride ; bruit seme par la note, aucune allocation ; le
  charley ferme coupe l'ouvert), pour entendre sans Drum Rack. Basse et kick : en Suit ou Evite, la basse posee (un jeu de basse
  choisi) prend le rythme du kick (`compost::basseSurKick`) ; Libre (defaut) : la basse d'avant, un Set 0.1.x sonne
  pareil.
- Redemarrage (0.1.11, etape W, retours 2 et 18 du 04/12) : quand une nouvelle table du chef s'entend. Instantane
  (defaut d'une instance neuve) : au bloc ou elle arrive ; si elle ne change rien a ce que joue la piste (son role, ou
  basse et accords en "4 voix"), elle est prise sans rien couper ; sinon les notes en cours recoivent leur note-off et
  la case en cours repart avec la nouvelle table, au meme echantillon. Mesure : au debut de la mesure suivante (ce que
  faisaient les 0.1.x). Cycle : au retour du cycle de la table jouee. Les pupitres suivent le reglage du chef.
- Muet par role (0.1.11, etape W) : `muet_basse`, `muet_accords`, `muet_arpege`, `muet_melodie`, `muet_batterie`. Un
  role muet ne joue plus sur aucune piste (ses notes en cours s'arretent, la lecture reprend la ou elle en est quand on
  le rallume) ; l'ecoute au clic reste audible. Regles sur le chef, suivis par les pupitres ; un pupitre qui en change
  un l'ecrit dans le chef. Une portee retiree ("x") rend son role muet et garde ses reglages.
- Lien avec Humus (0.1.52 ; numero du preset depuis la 0.1.54) : quand un preset de la banque principale est pose, chaque
  piste envoie 20 + le numero du preset (21 a 81 pour les 61 presets) en CC 119 sur le canal de son role ; Humus, sur cette piste, charge le son qui va avec. Le numero est le champ `numero` de
  `recettes/banque/repertoire.json`, fige par preset : un preset ajoute prend le suivant, quel que soit son cran. Humus
  0.6.0 ou plus (0.8.0 pour les numeros 46 a 61, une version d'avant garde son son) ; une 0.5.0 ignore ces valeurs. La 0.1.52 envoyait l'esthetique (1 a 15) : un Set enregistre avec elle
  garde cette valeur jusqu'a ce qu'un preset soit pose (le meme, par le grand menu, suffit), Humus comprend les deux. Canaux des notes : Basse 1, Accords 2, Arpege 3,
  Melodie 4, Nappe 5, Contrechant 6, FX 8, Batterie 10 (ces deux-la depuis la 0.1.54 ; un Drum Rack
  ignore ce message). Envoye quand le numero change (a l'arret tout de suite, en lecture avec les notes du
  nouveau preset), quand la piste change de role, et redit a chaque depart de lecture ; jamais de retour au repos. Rien
  sans preset principal : un preset utilisateur ou d'usine n'envoie rien, Humus garde son son. En sortie micro-tonale MPE,
  il part au canal 1 comme les autres CC (numeros differents selon les voix : le dernier recu gagne). Un role a cadenas
  garde le numero qu'il avait. CC et pas Program Change : un VST3 ne recoit pas les Program Change. Pas de reglage pour le
  couper (SUPPOSE : un synthe qui n'est pas Humus ignore le CC 119).
- Variantes par genre (demande de Fx du 02/01/2027 : "chaque voix aura plusieurs choix de sound design et de patterns
  associes aux caracteristiques de chaque genre"). Une variante = un motif et le son de Humus taille pour lui, choisis
  ensemble pour une voix d'un preset. La 1 est le preset tel quel. Liste : `recettes/banque/variantes.json`, 57 variantes
  pour Psy groovy, Mentalcore, Acidcore et Tribe, sur les huit voix. Basse, arpege, melodie et contrechant jouent une
  phrase ecrite (`savoir/motifs/phrases.json`, regle `phrase-lecture`) ; accords et nappe changent de motif, la batterie
  de patron, les FX de jeu. Elles sont en tete du menu de la voix, section "Variantes", sur le chef. Une variante ne
  touche que sa voix, dans toutes les parties. Un autre preset du morceau l'oublie, sauf sous cadenas ; un autre jeu
  choisi dans le menu quitte la phrase et garde le son. Hors d'une mesure a 4 temps, la voix joue son jeu calcule. Une
  phrase de basse garde son rythme : "Basse et kick" ne la recale pas.
  Vers Humus : CC 118 = le numero de la variante (1 : d'origine), juste avant le CC 119, toujours les deux ensemble. Un
  Humus d'avant la 0.15.0 ignore le CC 118 et garde le son du preset.
- Preset pour une seule voix (0.1.54, demande de Fx du 30/12) : dans le menu de chaque voix, "Preset pour cette voix"
  ouvre la banque principale. La voix prend les reglages qu'un preset du morceau lui donnerait (motif et reglages de jeu), dans toutes
  les parties, n'est plus muette, et envoie le numero de ce preset a Humus. La grille, la tonalite, la forme, le style, le
  ternaire, le groove et les autres voix ne bougent pas ; les retouches, les motifs poses case par case et les reglages lies au synthe de la piste (messages CC, ducking,
  molette, voix de la nappe) non plus. Le menu
  de la voix porte alors le nom du preset ; choisir ensuite un motif change le jeu de la partie jouee, pas le son. Un
  preset du morceau pose apres remplace tout, sauf les voix a cadenas. Le cadenas n'empeche pas ce choix, fait pour la
  voix. Sur le chef seulement.
- Messages de controle (etape AK, 0.1.29, moteur 0.29.0 ; regles `messages-courbes`, `messages-ducking`,
  `messages-sortie`) : chaque role ton (basse, accords, arpege, melodie) peut sortir un CC sur son canal (1, 11, 74, 7 ou
  71), de 0 a 127, qui suit une courbe (Tension, Arche, Montee, Vague ; Aucune : 127) et baisse a chaque coup de grosse
  caisse de la batterie (ducking : x (1 - profondeur), puis retour en (1 - t / L)^2, L = une croche ou l'ecart au kick
  suivant). Grille fixe d'un 32e de noire depuis l'origine des cases, plus la date de chaque kick (en ternaire ou avec un
  groove aussi) ; un message seulement quand la valeur change : memes messages aux memes echantillons quelle que soit la
  taille des blocs, au plus 32 par noire et par role (plus les kicks hors grille). Avant les notes a la meme date. Un
  role muet n'en sort pas ; batterie muette : plus de ducking. A l'arret, au saut, au changement de role ou de numero :
  chaque CC envoye revient a 127.
  "Tous les roles" : chaque role ton sur son canal. Le clip glisse les porte aussi (canal du clip). L'Ecoute suit les
  CC 7 et 11 (gain lisse en 3 ms) : la pompe s'entend sans synthe. Rien ne sort par defaut (comme la 0.1.28).
- Pitch bend de la melodie (etape AM, 0.1.31, moteur 0.31.0 ; regle `melodie-bend`) : molette sur le canal de la
  melodie (4), RPN 0 (etendue) avant la premiere valeur et quand l'etendue change, puis RPN nul. Quand deux notes
  differentes se touchent, la seconde attaque tournee de l'ecart (borne a l'etendue), puis la molette revient au centre
  en une double croche (la moitie de la note au plus), un message par 128e de noire au plus et seulement quand la valeur
  change ; au debut d'une glissade, la molette passe avant la note. Memes messages aux memes echantillons quelle que soit
  la taille des blocs ; aucune allocation. Centre (8192) a l'arret, au saut, au contournement, molette eteinte, melodie
  muette ou plus jouee ; la premiere note du cycle ne glisse pas. Export (ligne de commande, `"bend": { "etendue",
  "duree" }` dans `roles.melodie`) : sur la piste de la melodie, en vraies noires hors 4/4 ; rien en sortie un canal.
  L'Ecoute change la hauteur de ses notes a l'etendue reglee. Rien ne sort par defaut (comme la 0.1.30).
- Nappe (etape AN, 0.1.32, moteur 0.32.0 ; regles `nappe-disposition`, `nappe-conduite`, `nappe-motif`,
  `nappe-registre`) : sixieme role, canal 5. Les accords de la table tenus en notes longues : chaque accord pose en
  position serree (3 a 6 voix, tous ses sons, la fondamentale reprise a l'octave au-dela), puis ouvert (Ouverte : drop 2 ;
  Large : drop 2 + 4), au-dessus de sol2 ; d'un accord au suivant, la disposition qui bouge le moins (plus court chemin
  exact, retour au debut compris). Motif Tenue : une note commune n'est pas rejouee ; Par accord, Par mesure : toutes les
  voix repartent, une triple croche de silence avant. Force 72, nuancee par la courbe de tension. Toujours calculee
  (comme l'arpege) : elle sort sur une piste Nappe (reglage `nappe`, menu "joue" ou device Max) ou en "Tous les roles".
  Export (ligne de commande, `"nappe": { "voix", "ouverture", "motif", "place" }` dans `roles`) : une piste Nappe au
  canal 5, une piste par voix en sorties separees ; pas de partie MusicXML (choix fait). Mesures avant / apres :
  `recettes/ecoute/mesures-an.md`.
- Contrechant (etape AO, 0.1.33, moteur 0.33.0 ; regles `contrechant-rythme`, `contrechant-mouvement`,
  `contrechant-notes-guides`, `contrechant-registre`, `contrechant-critique`) : septieme role, canal 6. Une seconde ligne
  qui repond a la melodie jouee. Rythme (jeu) : Notes longues (une note par accord), Complementaire (une attaque a chaque
  temps ou la melodie n'attaque pas, et a chaque accord : il tient quand elle bouge, il bouge quand elle tient), Reponse
  (il ne joue que dans les silences et les notes longues de la melodie, apres leur premier temps ; sans place : notes
  longues, dit au rapport). Hauteurs : plus court chemin exact sur toutes ses attaques ; sur un temps fort un son de
  l'accord, la tierce ou la septieme de preference (notes guides) ; sur un temps faible une note de passage par degre ;
  mouvement contraire a la melodie de preference (reglage Contraire), jamais de quintes ni d'octaves paralleles ou
  directes contre la melodie et la basse, pas de croisement ni d'unisson avec la melodie, toujours au-dessus de la basse.
  Registre : Dessous, centre une octave sous la mediane de la melodie ; Dessus, une quinte au-dessus ; 18 demi-tons, pas
  sous sol2. Force 74 sur les temps forts, 66 ailleurs, nuancee par la courbe de tension. Le critique le juge contre la
  melodie et la basse : ses remarques s'affichent en voyants sur sa portee (role contrechant de `critiquerPiece`).
  Toujours calcule avec la melodie : il sort sur une piste Contrechant (reglage `contrechant`, menu "joue" ou device Max)
  ou en "Tous les roles". Export (ligne de commande, `"contrechant": { "jeu", "place", "contraire" }` dans `roles`) : une
  piste Contrechant au canal 6 ; pas de partie MusicXML ni de messages de controle (choix fait). Mesures avant / apres :
  `recettes/ecoute/mesures-ao.md`.
- FX / Transitions (etape CF, 0.1.50, moteur 0.37.0, R1 de Fx du 09/12 ; regles `fx-passage`, `fx-montee`, `fx-impact`,
  `fx-retombee`, `fx-egal`, `fx-frappes`) : huitieme role, canal 8, des frappes calees sur la forme. Chaque partie regarde
  celle d'avant et celle d'apres dans la suite de la forme (la forme repart du debut apres la derniere ; la Boucle est sa
  propre voisine) ; l'ecart d'energie de leurs profils (regle `forme-profil`, seuil 0,1) dit le passage : montee vers une
  partie plus forte (couplet -> refrain, montee -> drop, break -> montee), retombee vers une plus faible (drop -> break),
  sinon egal. Frappes, une hauteur par effet (premiers pads d'un Drum Rack) : 36 Impact, 37 Coup inverse, 38 Roulement,
  39 Montee, 40 Bruit montant, 41 Bruit descendant. Jeu Discret : coup inverse sur la derniere mesure avant une partie
  plus forte (il finit sur son premier temps) et impact a son entree. Transitions (defaut) : en plus, un bruit montant sur
  les dernieres mesures (reglage Montee : 1, 2, 4, 8 ; une partie Montee entiere), un bruit descendant sur les deux
  premieres mesures d'une partie plus faible, un coup inverse leger (force 72) entre deux parties egales. Plein : en plus,
  une montee tenue, un roulement qui double de vitesse a chaque quart de la montee (noires, croches, doubles, triples ;
  force de 50 a 115, huit mesures au plus) et un crash de bruit de quatre mesures apres l'impact. Courbe (CC 74 par defaut,
  reglage Courbe : Aucune, 74, 1, 71 ; pas de volume, qui ferait taire les FX hors des montees) : 0 hors des rampes, de 0 a 127 pendant une montee (en x^2), 0 sur l'impact,
  de 64 a 0 pendant un bruit descendant ; grille d'un 32e de noire comme les messages (etape AK) ; revient a 0 a l'arret.
  Forces telles quelles (pas de nuance par la tension ni de swing). Toujours calculees : une piste FX (reglage `fx`, menu
  "joue" ou device Max) ou "Tous les roles" les joue. Export (ligne de commande, `"fx": { "jeu", "montee", "cc" }` dans
  `roles`, sur les sections de la recette et leur `partie`) : une piste FX au canal 8 avec sa courbe ; rapport. Mesures
  avant / apres : `recettes/ecoute/mesures-cf.md`.
- Suite des FX (etape DB, 0.1.51, moteur 0.38.0 ; regles `fx-echo`, `fx-coupure`, `fx-descente`, `fx-balayage`) : quatre
  options de la voix FX, coupees par defaut (toutes coupees : la 0.1.50 a la note pres), chacune sur son pad et
  independante du jeu (Discret, Transitions, Plein). Echo (42) : une frappe sur le dernier temps fort de la derniere
  mesure de chaque partie (3e temps en 4/4 ; premier temps si la mesure fait moins de 4 noires), tenue jusqu'a la fin de
  la partie, force 100 : le pad porte l'echo (delai dans le Drum Rack). Coupure (43) : la derniere mesure avant une
  partie plus forte (montee au sens de `fx-passage`), basse, accords, arpege, melodie, nappe, contrechant et ornements se
  taisent (les notes en cours sont coupees a son debut), la batterie et les FX jouent ; frappe 43 tenue sur cette mesure,
  force 100. La coupure se fait apres la composition des lignes (moteur : fin de `composer()`, et les accords a l'export
  MIDI ; plugin : dans la table du chef, que chaque pupitre recoit, et dans le jeu des accords du fil audio) : elle vaut
  meme si la voix FX est muette. Descente de 808 (44) : une frappe d'une mesure au premier temps d'une partie plus forte,
  force 110, en plus de l'impact. Balayage (45) : dans une partie de 16 mesures ou plus, une frappe tenue 8 mesures
  toutes les 8 mesures, force 90, et la courbe en aller-retour (4 mesures de 0 a 127, 4 mesures de 127 a 0), sans impact ;
  une tranche qui toucherait la montee de fin de partie n'est pas jouee (la courbe y appartient a la montee). FX en boucle
  (0.10.0, plugin seul) : quand la partie tourne sur elle-meme (Enchainer coupe, ou forme d'une seule partie) dans un cycle
  plus court, Balayage a 8 ou 16 mesures fait revenir a cette periode un FX discret qui mene au tour suivant, sans impact :
  bruit montant (40) sur le dernier quart de la periode en Plein, balayage (45) sur sa derniere moitie sinon, le tout dans un
  cycle au plus ; force 100 (90 en Discret), courbe jusqu'a 76. Le compte part du debut du morceau et continue a travers une boucle
  de l'hote. Cycle qui ne divise pas la periode (blues de 12 mesures) : au cycle entier le plus proche. Rien si la partie a deja
  un bruit montant ou un balayage. Un clip glisse (un cycle) ne la garde que si elle joue a chaque cycle. Export
  (ligne de commande) : `"echo"`, `"coupure"`, `"descente"`, `"balayage"` (vrai / faux) dans `roles.fx` ; le rapport
  les nomme et compte les mesures coupees. Pas de coupure dans la partition MusicXML (choix fait). Mesures avant /
  apres : `recettes/ecoute/mesures-db.md`.
- Sortie audio stereo : un temoin, muet par defaut (Live demande une sortie audio a un VST3 qui sort du MIDI).
- Latence nulle. Rien ne joue a l'arret.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| mode | Instance (en-tete, 0.1.34 ; "Mode" avant) | Chef, Pupitre | Chef | Chef : compose et impose. Pupitre : suit le chef |
| partie | Role | Basse, Accords, Arpege, Melodie | Accords | La partie que joue la piste. Accords : les trois voix du haut (canal 2). Basse : la voix grave, ou la ligne du jeu de basse (canal 1). Arpege : les notes des voix du haut une a une (canal 3). Melodie : la ligne chantee composee sur les accords (canal 4, depuis 0.1.5). Depuis 0.1.3 (33e reglage, que vise le device Max). Batterie, Nappe et Contrechant se jouent par leurs reglages `batterie`, `nappe` et `contrechant` (hors de `partie`) |
| tonique | Tonique | Do a Si | La | Transpose la progression du chef (ecriture la plus simple : sib majeur, pas la# majeur ; a egalite, en dieses : fa# majeur, re# mineur) ; sans effet sur un pupitre |
| gamme | Gamme | les 25 modes de la base | Eolien | Change la couleur : les accords sont ceux du mode. Menu (0.1.6, retour 3) : "Modes diatoniques" du plus sombre au plus lumineux (Locrien, Phrygien, Eolien, Dorien, Mixolydien, Ionien, Lydien), puis Fx mineur+, pentatoniques, mineur harmonique et ses modes, mineur melodique et ses modes, chaque famille dans le meme sens (ecart au majeur, puis tierce mineure d'abord, PALIER-4.md section 5), sous des intitules (valeurs du reglage inchangees) |
| rang | Commune -> Rare | 0 a 100 % (pas de 0,001 %) | 50 % | Ou chercher la progression, en masse cumulee du style (regle `catalogue-rang`) : la liste des progressions mise bout a bout, chacune sur une longueur egale a sa part ; 0 : la plus commune, 50 % : la progression mediane du style mesure, au-dela de la liste : la queue (les rares). Remplace Surprise (0.0.10). Depuis 0.1.36 sans curseur en facade (le curseur Presets de la ligne Morceau le posait, un cran par progression, jusqu'a 0.1.45 ; depuis CE2 il parcourt la banque principale) |
| emplacement | Emplacement (la partie jouee) | 1 a 8 | 1 | La partie jouee de la forme : chaque partie est un emplacement (sa progression, ses reglages du chef, ses cases saisies) ; deux parties de meme nom partagent le leur. Choisie par un clic sur la bande des parties ou par pad (automatisable et mappable dans Live). Forme Boucle : les 8 emplacements, comme avant 0.1.13 |
| forme | Forme du morceau | numeros 0 a 31 (les 11 formes de `savoir/formes/formes.json`) | 0, Boucle | Les parties du morceau dans l'ordre (Intro, Couplet, Refrain...), qui nomment les emplacements. Le numero est celui de la forme dans la base, pas un rang de menu : une forme ajoutee ne decale rien. Menu classe de la plus courante a la plus rare, celles des styles allumes d'abord. Choisir une forme fait jouer sa premiere partie ; les emplacements gardent leur contenu. Un etat d'avant 0.1.13 : Boucle. Depuis 0.1.13 (56e reglage) |
| enchainer | Enchainer les parties | Eteint, Allume | Eteint | Allume, chef en lecture : chaque partie joue un tour de son cycle depuis sa premiere case, puis la suivante prend la main au retour du cycle (quel que soit le Redemarrage) ; a la fin de la forme, on repart du debut. Eteint : la partie se choisit a la main ou par pad (decision du 04/12, question 5). Depuis 0.1.13 (57e reglage) |

## Autres reglages (ligne et bandeau de chaque voix, ligne Morceau, Preferences, et poids des styles derriere les etiquettes de la banque)

| id | Nom | Plage | Defaut | Effet |
|---|---|---|---|---|
| role | Role (ancien, alias) | Basse, Accords | Accords | Le role du 0.1, garde pour l'ancien device Max et les automations des Sets 0.1.x : le tourner met `partie` a la meme valeur ; `partie` mise a Basse ou Accords le met pareil. Plus automatisable depuis 0.1.19 (etape AA ; identifiant garde, l'etat le relit) |
| graine | Graine | 0 a 9999 | 0 | 0 : la progression visee par le rang. Autre valeur : une voisine tiree pres du rang (a plus ou moins 5 % de masse), toujours la meme pour une valeur ; automatisable et mappable dans Live. Le de de la banque (ex-"Nouvelle", 0.1.6) en tire une autre (1 a 9999) ; hors facade depuis 0.1.11 |
| accords | Accords | 2 a 8 | 4 | Longueur du cycle |
| sons | Sons | Triades, Quatre sons | Triades | Quatre sons : les accords de septieme entrent dans le choix |
| duree_accord | Duree (crans) | 1/2 mesure, 1 mesure, 2 mesures, 4 mesures (valeurs 0 a 3, du plus court au plus long depuis 0.1.19, etat 10) | 4 mesures (1 mesure avant 0.1.15) | Duree d'un accord (rythme harmonique), que prend chaque case "comme le cycle". 1/2 mesure et cycle impair : le cycle est joue deux fois. Curseur a crans (0.1.19, etape AA ; menu avant). Reordonne a la 0.1.19 : un etat d'avant est converti (meme duree) ; une automation enregistree en valeur de 0 a 1 avant la 0.1.19 echange 2 mesures et 1/2 mesure. Nom vu par l'hote : "Accords : duree" |
| rythme_harmonique | Rythme harmonique (crans, ligne ou bandeau des Accords, chef seulement) | Style, Par case, Accelere | Style | Etape AD (0.1.22, question 3 de Fx du 05/12, reponse a). Style : une case peut reprendre l'accord de la case d'avant, avec la probabilite mesuree du style (pop rock 0,356 par case, Billboard et Rock Corpus ; les autres styles n'ont pas de durees dans leurs corpus : aucune reprise), un peu plus en debut de phrase (acceleration 0,15). Par case : un accord nouveau a chaque case (avant 0.1.22). Accelere : reprises en debut de phrase seulement (repetition 0,35, acceleration 1 : choix fait hors pop rock). Change la liste des progressions. Range dans les emplacements (absent d'un etat d'avant : Style). 73e reglage, en fin de liste. Nom vu par l'hote : "Accords : rythme harmonique" |
| energie_partie | Energie de cette partie (crans sur une rangee, dans la rangee de la forme, entre la bande des parties et Enchainer, chef seulement) | Auto, Sans, Nue, Calme, Moy., Haute, Pleine (0,15 / 0,35 / 0,5 / 0,7 / 0,9) | Auto | Etape AE (0.1.23). Auto : le profil de la partie jouee (refrain 0,8, plus haut de 2 demi-tons, plus dense ; couplet 0,45 ; intro et outro 0,3, plus nues ; montee qui monte ; cadence conclusive au refrain, a l'outro et a la coda, ouverte a l'intro, au pont, a la montee, au break et au solo ; Boucle : 0,5, neutre). Les velocites de tous les roles suivent la courbe de tension (0,7 + 0,6 x tension) ; une energie donnee remplace celle du profil (densite et registre suivent). Sans : ni courbe ni profil (le calcul d'avant ; un etat d'avant l'etape AE s'ouvre en Sans). La cadence de la partie change la liste des progressions. Range dans les emplacements. 74e reglage, en fin de liste. Nom vu par l'hote : "Partie : energie" |
| tonalite_partie | Tonalite de cette partie (menu sur la ligne Tonique et Mode, chef seulement ; le libelle dit le ton applique, Tonique et Mode grises quand un ton voisin decide) | Reglee, Ton principal, Dominante, Sous-dominante, Relatif, Relatif de la dominante, Relatif de la sous-dominante, Homonyme, Demi-ton au-dessus, Ton au-dessus | Reglee | Etape AI (0.1.27, regles `modulation-tons-voisins`, `modulation-retour`). Reglee : la Tonique et le Mode de la partie (comme avant). Ton principal : celui de la premiere partie de la forme (son emplacement, releve par la minuterie). Les autres : le ton voisin de ce ton principal (dominante, sous-dominante : meme mode, +7, +5 ; relatif : eolien a +9 d'un mode majeur, ionien a +3 d'un mode mineur ; relatifs de la dominante et de la sous-dominante ; homonyme : ionien <-> eolien ; demi-ton, ton : meme mode, +1, +2). La premiere partie de la forme donne le ton principal : sa tonalite reste Reglee (menu grise). La recette porte alors `"modulation"` (ton principal, passage, cases fixees a la main gardees ; demi-ton et ton sans retour). Range dans les emplacements. 84e reglage. Nom vu par l'hote : "Partie : tonalite" |
| passage_partie | Passage (menu a droite de la Tonalite, chef seulement, actif quand la partie module) | Pivot, Dominante secondaire, Directe | Pivot | Etape AI (0.1.27, regles `modulation-pivot`, `modulation-retour`, `modulation-directe`). Pivot : un accord commun aux deux tons (sous-dominante dans les deux, sinon l'ancienne tonique devenue sous-dominante ; jamais un accord de dominante), puis la dominante et la tonique du nouveau ton ; sans accord commun, la dominante seule. Dominante secondaire : la dominante du nouveau ton, puis sa tonique. Retour (pivot et dominante) : derniere case = dominante du ton principal ("V/IV" en sol depuis do), precedee d'un pivot de retour dans un cycle de 6 cases et plus. Directe : rien de prepare, pas de retour. Les cases de passage remplacent celles de la progression choisie ; une case fixee a la main garde son accord. Cycle de 2 : seulement V/I, I. Range dans les emplacements. 85e reglage. Nom vu par l'hote : "Partie : passage" |
| critique | Critique (crans, Preferences, a cote de Chiffrage ; chef et pupitre) | Visible, Masquee | Visible | Etape AJ (0.1.28, regles `critique-piece`, `critique-voyants`). Visible : les voyants du critique sur la partition (un petit point orange en haut a droite de la case, sur la portee du role : plein = erreur, cercle = avertissement ; sur le filet d'une portee repliee) ; au survol, la remarque, sa regle, son niveau de savoir (prouve, convention, imaginaire perso) et sa source. Masquee : plus de voyant. Affichage seulement, rien n'est corrige d'office, le son ne change pas. Propre a l'instance (pas dans les emplacements), non automatisable. 86e reglage. Nom vu par l'hote : "Critique" |
| basse_cc_courbe, accords_cc_courbe, arpege_cc_courbe, melodie_cc_courbe | Courbe CC (menu, bandeau du role ; sur la ligne pour la Basse et les FX, chef et pupitre) | Aucune, Tension, Arche, Montee, Vague | Aucune | Etape AK (0.1.29, regle `messages-courbes`). La forme du CC du role : Tension (la courbe de tension de l'etape AE, en rampe d'une case a la suivante ; sans "tension" : 64), Arche (chaque phrase monte jusqu'aux deux tiers puis redescend, demi-cosinus), Montee (le cycle de 0 a 127, puis retour en bas), Vague (une mesure, en bas au temps fort, en haut au milieu). Aucune : 127 (seul le ducking bouge). Suivie par les pupitres ; pas rangee dans les emplacements (choix fait). Noms vus par l'hote : "Basse : courbe CC"... |
| basse_cc_numero, accords_cc_numero, arpege_cc_numero, melodie_cc_numero | CC (menu, a cote) | 1 Modulation, 11 Expression, 74 Brillance, 7 Volume, 71 Timbre | 1 Modulation | Etape AK. Le numero du message, sur le canal du role. Nom vu par l'hote : "Basse : CC"... |
| basse_ducking, accords_ducking, arpege_ducking, melodie_ducking | Ducking (curseur, a cote) | 0 a 100 % | 0 % | Etape AK (regle `messages-ducking`). Au coup de grosse caisse, le CC du role baisse de cette part (60 % : 127 -> 51), puis remonte en une croche (plus vite si le kick suivant vient avant) : la pompe du sidechain, en MIDI. Sans batterie jouee ou muette : rien. Rangs 86 a 97 (les 12 reglages AK). Nom vu par l'hote : "Basse : ducking"... |
| melodie_bend | Pitch bend (menu, bandeau de la Melodie, a cote du Ducking ; chef et pupitre) | Eteint, ±1, ±2, ±3, ±4, ±5, ±7, ±12, ±24, ±48 demi-tons | Eteint | Etape AM (0.1.31, regle `melodie-bend`). Glissade pour un synthe sans portamento : quand deux notes differentes de la melodie se touchent (ou se chevauchent avec le Glide), la seconde attaque la molette deja tournee de l'ecart (elle sonne a la hauteur de la premiere), puis la molette revient au centre en ligne droite (en demi-tons) en une double croche, la moitie de la note au plus, un message par 128e de noire au plus. L'etendue est celle de la molette du synthe : le RPN 0 l'annonce au depart (et quand elle change) ; un ecart plus grand part de l'etendue, la note arrive juste. La premiere note du cycle ne glisse pas. Remise a zero garantie : la molette revient au centre a l'arret, au saut, au contournement, molette eteinte, melodie muette ou plus jouee, et a la fin de chaque glissade. Pour un synthe mono (ou en legato) : la molette tourne tout le canal, une note encore tenue ou dans sa queue glisserait aussi (a l'arret d'une note qui finit au debut de la glissade : son note-off part avant la molette). Canal de la melodie (4) seulement ; aussi dans le clip glisse de la melodie (RPN au debut, fini au centre) ; l'Ecoute la fait entendre. Suivi par les pupitres, pas range dans les emplacements (choix fait). 99e reglage. Nom vu par l'hote : "Melodie : pitch bend" |
| nappe | Joue la nappe | Eteint, Allume | Eteint | Etape AN (0.1.32). Allume : la piste joue la nappe (canal 5), quel que soit `partie`, comme `batterie` ; les deux s'excluent (allumer l'une eteint l'autre), un changement de `partie` ou `role` l'eteint. Menu "joue" de l'en-tete, ou le choix Nappe du device Max (100e reglage) |
| muet_nappe | Muet nappe | Joue, Muet | Joue | Etape AN. La nappe se tait ; haut-parleur de sa portee. 101e reglage (en fin de liste, pas avec les autres muets : les rangs d'avant ne bougent pas) |
| nappe_motif | Nappe : motif (menu sous le nom de la voix, curseur sur la barre de motif de sa ligne, etape CC) | Tenue, Par accord, Par mesure | Tenue | Etape AN (regle `nappe-motif`). Tenue : chaque voix tient sa note, une note commune a deux accords voisins continue sans etre rejouee. Par accord : toutes les voix repartent a chaque accord. Par mesure : a chaque barre. En reattaque, une triple croche de silence avant (choix fait). Suivi par les pupitres, hors emplacements (choix fait) |
| nappe_voix | Voix (crans, en facade de la Nappe) | 3 a 6 | 4 | Etape AN (regle `nappe-disposition`). Tous les sons de l'accord sonnent (meme une quinte que les accords omettent) ; au-dela, repris a l'octave |
| nappe_ouverture | Ouverture (crans, en facade de la Nappe) | Serree, Ouverte, Large | Ouverte | Etape AN. Serree : les voix dans une octave. Ouverte : drop 2 (la deuxieme voix depuis le haut descend d'une octave). Large : drop 2 + 4 (a 3 voix : la triade etalee 1-5-10). Ecart moyen mesure : 11,7 / 15,8 / 23,7 demi-tons |
| nappe_place | Place (crans, en facade de la Nappe) | Autour, Au-dessus | Autour | Etape AN (regle `nappe-registre`). Autour : registre des accords, centre vers mi4, jamais sous sol2 (43). Au-dessus : une octave plus haut |
| contrechant | Joue le contrechant | Eteint, Allume | Eteint | Etape AO (0.1.33). Allume : la piste joue le contrechant (canal 6), quel que soit `partie` ; `batterie`, `nappe` et `contrechant` s'excluent (allumer l'un eteint les autres), un changement de `partie` ou `role` l'eteint. Menu "joue" de l'en-tete, ou le choix Contrechant du device Max (106e reglage) |
| muet_contrechant | Muet contrechant | Joue, Muet | Joue | Etape AO. Le contrechant se tait ; haut-parleur de sa portee. 107e reglage. Un etat d'avant le garde muet et sans portee |
| contrechant_jeu | Contrechant : jeu (menu sous le nom de la voix, curseur sur la barre de motif de sa ligne, etape CC) | Notes longues, Complementaire, Reponse | Complementaire | Etape AO (regle `contrechant-rythme`). Notes longues : une note par accord (ligne de notes guides). Complementaire : il bouge quand la melodie tient ou se tait. Reponse : seulement dans ses silences et ses notes longues. Suivi par les pupitres, hors emplacements (choix fait) |
| contrechant_place | Place (crans, en facade du Contrechant) | Dessous, Dessus | Dessous | Etape AO (regle `contrechant-registre`). Dessous : vers une octave sous la melodie, en fond. Dessus : au-dessus d'elle (descant). Jamais de l'autre cote de la melodie a une attaque |
| contrechant_contraire | Contraire (curseur, en facade du Contrechant) | 0 a 100 % | 60 % | Etape AO (regle `contrechant-mouvement`). Poids du mouvement contraire face a la melodie (quand elle monte, il descend). Mesure : 83 % de mouvements contraires a 60 % (34 % pour la voix haute des accords) |
| fx | Joue les FX | Eteint, Allume | Eteint | Etape CF (0.1.50). Allume : la piste joue les FX (canal 8), quel que soit `partie` ; `batterie`, `nappe`, `contrechant` et `fx` s'excluent, un changement de `partie` ou `role` l'eteint. Menu "joue" de l'en-tete, ou le choix FX du device Max (113e reglage). En fin de liste |
| muet_fx | Muet FX | Joue, Muet | Joue | Etape CF. Les FX se taisent (et leur courbe revient a 0) ; haut-parleur de leur portee. Un etat d'avant les garde muets et sans portee |
| fx_jeu | FX : jeu (menu sous le nom de la voix, curseur sur la barre de motif de sa ligne) | Discret, Transitions, Plein | Transitions | Etape CF (regles `fx-montee`, `fx-impact`, `fx-retombee`, `fx-egal`). Pose par la banque principale (18 presets sur 45 jouent des FX, les autres les coupent). Suivi par les pupitres, hors emplacements |
| fx_montee | Montee (crans, en facade des FX) | 1, 2, 4, 8 mesures | 4 | Etape CF (regle `fx-montee`). Longueur de la montee avant une partie plus forte ; une partie Montee de la forme en est une entiere |
| fx_courbe | Courbe (crans, en facade des FX) | Aucune, 74, 1, 71 | 74 | Etape CF. Le CC de la courbe des FX au canal 8 (Aucune : pas de CC) |
| fx_echo | Echo (crans, en facade des FX) | Coupe, Allume | Coupe | Etape DB (regle `fx-echo`). Frappe 42 sur le dernier temps fort de la derniere mesure de chaque partie |
| fx_coupure | Coupure (crans, en facade des FX) | Coupe, Allume | Coupe | Etape DB (regle `fx-coupure`). Derniere mesure avant une partie plus forte : tous les roles sauf la batterie et les FX se taisent ; frappe 43 tenue |
| fx_descente | Descente (crans, en facade des FX) | Coupe, Allume | Coupe | Etape DB (regle `fx-descente`). Frappe 44 d'une mesure au premier temps d'une partie plus forte (descente de 808) |
| fx_balayage | Balayage (crans, en facade des FX) | Coupe, 8 mesures, 16 mesures | Coupe | Etape DB (regle `fx-balayage`). Partie de 16 mesures ou plus : frappe 45 tenue 8 mesures toutes les 8, courbe en aller-retour, sans impact. 0.10.0 : partie en boucle plus courte, une montee ou un balayage discret toutes les 8 ou 16 mesures (l'ancienne valeur Allume devient 8 mesures) |
| accordage | Accordage (Preferences, chef) | Tempere, 19 pas egaux, 31 pas egaux, Juste | Tempere | Etape BH (0.1.44, regle `accordage-micro`). Les memes notes sonnent a la hauteur de l'accordage : 19 pas (do# sous reb, tierces mineures presque pures), 31 pas (tierces majeures presque pures), juste sur la tonique (tierces pures, quinte du ii courte). Suivi par les pupitres avec la table ; dans les presets ; pas range dans les emplacements. Avant-dernier reglage. Avec un synthe MPE, ou la molette par canal pour une ligne |
| micro_sortie | Sortie micro-tonale (Preferences, chef et pupitre) | MPE, Molette par canal | MPE | Etape BH. Sans effet en Tempere. MPE : une note par canal membre (2 a 16) et sa molette (+/-48). Molette par canal : canal du role, molette +/-2 ; juste pour une ligne, les notes tenues ensemble au plus pres. Propre a l'instance, jamais dans un preset. Dernier reglage |
| accords_gate | Gate des accords | 10 a 100 % | 100 % | La part de chaque frappe du motif d'accords qui sonne : 100 %, le motif tel qu'il est ecrit (un plaque tient tout l'accord, les notes communes peuvent se tenir) ; moins, plus detache. Range dans les emplacements, suivi par les pupitres. Depuis 0.1.15 (66e reglage, retour 14 du 04/12) ; un etat d'avant : 100 % |
| accords_ornement | Ornement (menu, ligne ou bandeau des Accords, chef et pupitre) | Appoggiature, Note ajoutee, Anticipation, Les trois | Appoggiature | Etape AF (0.1.24, question 5 du 05/12, reponse b ; regle `accords-ornements`). Le type des ornements d'accords, sur la voix du haut : appoggiature (le degre de la gamme juste au-dessus attaque au changement d'accord, la moitie de la premiere frappe et une noire au plus, puis descend sur la note de l'accord) ; note ajoutee (add9 ou add6 d'une triade majeure ou mineure, dans la gamme, placee entre les voix, jamais doublee) ; anticipation (la note du haut de l'accord suivant une croche avant lui, rejouee au changement) ; Les trois : un type tire par accord orne. Range dans les emplacements, suivi par les pupitres. 75e reglage, en fin de liste. Nom vu par l'hote : "Accords : type d'ornement" |
| accords_ornements | Quantite (curseur, a cote du menu Ornement) | 0 a 100 % | 0 % | Etape AF (0.1.24). Chance qu'un accord porte un ornement, tiree par accord avec la graine (memes reglages, memes ornements ; plus de quantite garde ceux d'avant et en ajoute). 0 % : aucun, le son d'avant (un etat d'avant le prend). Range dans les emplacements, suivi par les pupitres. 76e reglage. Nom vu par l'hote : "Accords : ornements" |
| accords_accents | Accents (crans, ligne ou bandeau des Accords, sur une rangee de plus chez le chef) | Motif, Batterie | Motif | Etape AH (0.1.26, regle `accents-grille-commune`). Batterie : le motif d'accords est remplace par les accents de la batterie (kick, caisse claire, clap, side stick hors notes fantomes, premiere mesure du patron) : une frappe de toutes les voix par accent, jusqu'au suivant, force d'accent sur le 1 et la caisse claire, gate des accords pose dessus. Un motif propre a une case garde la main. Sans batterie (mesure autre que 4/4) : le motif. Recette : `"harmonie": { "accents": "batterie" }`. Range, suivi par les pupitres. 82e reglage
| ternaire | Croches (cases sur la ligne Morceau, chef seulement) | Droites, Ternaires | Droites | Etape AG (0.1.25, question 25 a de Fx du 05/12 : "Ternaire pour toute la piste" ; regle `rythme-ternaire`). Ternaires : dans chaque temps, la seconde croche passe au tiers de temps qui suit (longue-courte 2:1), pour tous les roles (frappes du motif d'accords, basse, arpege, melodie, ornements, batterie), pose sur la table au dernier moment ; les doubles croches suivent (lineaire par morceaux), les valeurs d'un temps et plus et les triolets ne bougent pas ; le clip glisse et l'export de la ligne de commande (`"ternaire": true`) aussi, la partition reste ecrite droit. Range dans les emplacements. 77e reglage. Nom vu par l'hote : "Croches" |
| groove | Groove (menu sur la ligne Morceau, a cote des Croches, chef seulement) | Aucun, MPC 54 %, MPC 58 %, MPC 62 %, MPC 66 %, MPC 71 %, En arriere, En avant, Accents | Aucun | Etape AH (0.1.26, regle `groove-gabarits`). Un gabarit par pas de double croche d'une mesure de 4 temps (decalage et facteur de force), pose sur la table au dernier moment pour tous les roles (frappes des motifs d'accords, basse, arpege, melodie, ornements, batterie) et sur le clip glisse ; l'export de la ligne de commande aussi (`"groove": "mpc-58"`), la partition reste droite. MPC n % : la seconde double croche de chaque croche a n % de la croche (swing de la MPC de Roger Linn ; 66 % = triolet). En arriere / En avant : les temps 2 et 4 de 0,03 noire apres ou 0,02 avant (choix fait). Accents : force x 1,10 sur le 1, 1,05 sur le 3, 1 sur 2 et 4, 0,9 sur les contretemps, 0,8 sur les doubles (choix fait). Forces lues sur la date droite (avant le ternaire), decalages poses apres, sur les seules notes restees sur la grille des doubles croches : en Croches ternaires, le swing MPC n'ajoute rien. En arriere, En avant et Accents seulement en 4/4 (mesure de l'hote), le swing MPC en toute mesure. Range dans les emplacements. 81e reglage
| motif | Motif | les 39 motifs de `savoir/motifs/jeux.json` (valeur = rang dans `motifsDuPlugin`, ordre fige) ; menu par groupes d'usage de la base (`groupe-motif-...`), du plus simple au plus dense dans chaque groupe (`ordreDesMotifs`) | Plaque | Jeu d'accords pendant la duree de l'accord : seulement les notes de l'accord realise. Lignes par voix (A tout, B basse, H voix du haut, 1 a 4 index depuis la basse) ; un motif sans ligne de basse laisse la basse tenir l'accord |
| rythme | (muet) | Un, Deux accords par mesure | Un | Ancien reglage, garde pour son identifiant et les anciens etats ; n'agit plus depuis 0.0.7. Plus automatisable depuis 0.1.19 |
| style | (muet) | Classique, Rock/Pop/Folk, Jazz/Funk/Hip-hop, Electro, Perso | Rock/Pop/Folk | Ancien reglage, garde pour son identifiant ; n'agit plus depuis 0.0.11. Un etat d'avant : la famille devient des poids (Classique -> Classique ; Rock/Pop/Folk, Electro, Perso -> Pop rock ; Jazz/Funk/Hip-hop -> Jazz, un peu de Soul et funk), et sert a redonner la progression d'un etat d'avant 0.0.10. Plus automatisable depuis 0.1.19 |
| surprise | (muet) | 0 a 1 | 0,5 | Ancien reglage, garde pour son identifiant ; n'agit plus depuis 0.0.10, sauf pour redonner la progression d'un etat d'avant (relue une fois a l'ancienne, puis enregistree par ses accords). Plus automatisable depuis 0.1.19 |
| poids_pop_rock | Poids pop rock | 0 a 100 % | 100 % | Part du pop rock dans le melange des styles (regle `style-ponderation`) : le modele est la moyenne des styles peses, qui classe la liste et guide Nouvelle. Pop rock seul = le modele d'avant 0.0.11. Regle par l'etiquette Pop rock de la banque (allumee = 100 %, eteinte = 0 % ; un poids partiel d'un etat d'avant ou d'une automation l'allume et s'ecrit sur elle, "Latin 35 %"), ou par automation. Tous les poids a 0 (aucune etiquette allumee) : tous les styles a parts egales (0.1.13 ; avant : refuse) |
| poids_jazz | Poids jazz | 0 a 100 % | 0 % | Part du jazz (ChoCo : iReal Pro et Jazz Corpus), comme poids_pop_rock |
| poids_blues | Poids blues | 0 a 100 % | 0 % | Part du blues (ChoCo : iReal Pro), comme poids_pop_rock |
| poids_latin | Poids latin et bresil | 0 a 100 % | 0 % | Part du latin et bresil (ChoCo : iReal Pro), comme poids_pop_rock |
| poids_folk | Poids folk et country | 0 a 100 % | 0 % | Part du folk et country (ChoCo : Nottingham et iReal Pro), comme poids_pop_rock |
| poids_soul_funk | Poids soul et funk | 0 a 100 % | 0 % | Part de la soul et du funk (ChoCo : iReal Pro), comme poids_pop_rock |
| poids_classique | Poids classique | 0 a 100 % | 0 % | Part du classique (ChoCo : When in Rome et Winterreise ; etiquettes de fonction de Quinn quand il est le plus lourd), comme poids_pop_rock |
| poids_electro | Poids electro | 0 a 100 % | 0 % | Part de l'electro (Chordonomicon : 1 001 grilles d'artistes classes electronic, tonalite estimee), comme poids_pop_rock. Depuis 0.1.1 ; absent d'un etat d'avant : 0 % |
| poids_hip_hop | Poids hip-hop | 0 a 100 % | 0 % | Part du hip-hop (Chordonomicon : 4 174 grilles d'artistes classes rap), comme poids_electro |
| poids_reggae | Poids reggae | 0 a 100 % | 0 % | Part du reggae (Chordonomicon : 1 548 grilles), comme poids_electro |
| poids_metal | Poids metal | 0 a 100 % | 0 % | Part du metal (Chordonomicon : 4 328 grilles), comme poids_electro |
| poids_punk | Poids punk | 0 a 100 % | 0 % | Part du punk (Chordonomicon : 7 587 grilles), comme poids_electro |
| texture | Conduite des voix (Texture avant 0.1.6) | Classique, En bloc | Classique | Curseur a crans. Classique (ex-"voix independantes") : les voix s'entendent separees, quintes et octaves paralleles, unissons et directes evites, au moins 4 voix en automatique. En bloc (ex-"voix en fusion") : elles peuvent bouger ensemble (paralleles, unissons et directes permis), pads et power chords, une voix par son de l'accord. Identifiant et valeurs inchanges |
| sortie | "Tous les roles" dans le menu Joue (0.1.34 ; "Sortie" avant) | Son role, Tous les roles | Son role | Tous les roles (0.1.19, etape AA, question 9 du 05/12 : a, Fx ; "Les quatre voix" avant) : chaque role pose et non muet sur son canal, ensemble (basse 1, accords 2, arpege 3, melodie 4, batterie 10), pour une seule piste qui joue tout. Avant la 0.1.19 : seulement basse et accords. Une piste Batterie joue seule |
| basse_jeu | Basse : jeu | Suivre le motif, Tenue, Pulsee, Fondamentale-quinte, Octaves, Marchante, puis (0.1.16) Croches, Contretemps, Pedale, Fondamentale-quinte-octave, Arpege 1-3-5, Poussee, Reggae, Tumbao, Funk, Shuffle, puis (0.1.25) Roulante, Psytrance, Pointee, Galop, Slap, Dub, Drum and bass, Hip-hop, Bossa, Afrobeat, puis (0.15.0) Deux doubles | Suivre le motif | Suivre le motif : la basse du 0.1 (voix grave realisee, jouee avec le motif d'accords, a son octave). Les autres : une ligne du moteur (regles `basse-jeu`, `basse-jeu-dessins`), dans le registre 35 a 61 (0.15.2 : tonique entre 38 et 49 dans tous les tons, la meme hauteur partout ; mi1 a sol3 avant), cible sur la voix grave de l'accord au premier temps (regle `basse-cible`) : tenue, la note a chaque temps, basse alternee, octaves en croches, walking bass (chemin et approche) ; depuis 0.1.16, dix jeux de plus au bout de la liste (les valeurs d'avant ne changent pas) : un dessin d'une mesure de 4 temps repete sur la case ; depuis 0.1.25 (etape AG, question 7 de Fx), dix de plus au bout (roulante et psytrance en doubles croches autour du kick, croches pointees, galop metal, slap, dub, drum and bass, hip-hop, bossa, afrobeat ; sources et choix faits dans la regle `basse-jeu-dessins`). Menu par familles, curseur du plus simple au plus dense. Range dans les emplacements |
| basse_approche | Basse : approche | Selon le jeu, Aucune, Diatonique, Par la quinte, Chromatique, Corpus jazz | Selon le jeu | La note juste avant l'accord suivant (regle `basse-approche`) ; selon le jeu : diatonique en marchante, aucune sinon ; corpus jazz : poids de FiloBass (`basse-approche-corpus`). Range dans les emplacements |
| arpege_ordre | Arpege : ordre | Montant, Descendant, Montant-descendant, Montant-descendant repete, Convergent, Divergent, Pivot grave, Pivot aigu, Alberti, Melange | Montant | L'ordre des notes de l'accord (sans la voix grave), par indices du grave a l'aigu (regles `arpege-ordre`, `arpege-alberti`) ; melange seme par la graine. Range dans les emplacements |
| arpege_vitesse | Vitesse | 1/4 a 1/32, pointees et triolets (pas de 1/32 pointee) | 1/4 (1/16 avant 0.1.12) | Duree d'un pas (regle `arpege-parametres`). Range dans les emplacements |
| arpege_octaves | Octaves | 1 a 4 | 1 | Nombre d'octaves parcourues avant de repartir (vers le bas en descendant). Range dans les emplacements |
| arpege_gate | Gate | 10 a 200 % | 10 % (80 % avant 0.1.12) | Duree de chaque note en part du pas : detache sous 100 %, lie au-dessus (coupe a la fin de l'accord). Range dans les emplacements |
| arpege_redemarrage | Redemarrage | A chaque accord, A chaque mesure, Continu, Au plus proche | A chaque accord | Ou l'arpege repart du debut ; au plus proche : a chaque accord, sur la note la plus proche de la derniere jouee (regle `arpege-enchainement`, choix fait). A deux mesures par accord, "a chaque mesure" repart toutes les deux mesures (le moteur compte la case comme une mesure). Range dans les emplacements |
| melodie_densite | Melodie : densite | Rondes, Blanches, Noires, Croches | Rondes (Croches avant 0.1.18) | Combien de notes chante la melodie (regle `melodie-rythme`) : une par mesure, une par temps fort, une par temps, ou une par temps et un temps coupe en deux croches par demi-mesure ; une note par changement d'accord ; fins de phrase longues. Rondes en tete depuis 0.1.18 (version d'etat 9 : un etat d'avant monte d'un cran, Croches reste Croches). Range dans les emplacements (0.1.5) |
| melodie_ambitus | Etendue (Ambitus avant 0.1.18) | 11 a 19 demi-tons, montres en intervalle depuis 0.1.21 : "Septieme majeure", "Octave"... "Douzieme" (en notes de 0.1.18 a 0.1.20) | 11, le plus bas (12 avant 0.1.12) | Ecart entre la note la plus grave et la plus aigue de la fenetre. Depuis 0.1.21 (etape AC, regle `melodie-registre`) la fenetre commence sur la tonique ou la dominante, juste au-dessus de la voix haute des accords, dans le registre do4 a do6 ; avant, au milieu de do4 a sol5. Range dans les emplacements (0.1.5) |
| melodie_phrase | Phrase (crans) | 1 a 16 mesures | 4 | Longueur d'une phrase : cadence a la fin de chacune (regles `melodie-phrase`, `melodie-cadence`), la deuxieme d'une paire reprend le debut de la premiere (`melodie-repetition`). Range dans les emplacements (0.1.5). Curseur a crans de 1 a 16 (0.1.19, menu avant) |
| melodie_ornements | Ornements | 0 a 100 % | 0 % (20 % avant 0.1.12) | Chance qu'un temps fort qui change d'accord porte une appoggiature ou un retard (regle `melodie-ornement`) ; 0 : que des sons de l'accord sur les temps forts. Range dans les emplacements (0.1.5) |
| melodie_forme | Forme | Egale, ab, aaba, abac, Periode, Sentence, Melangee | Egale | Forme rythmique de la phrase (regle `melodie-forme`) : la phrase coupee en parts, une par lettre ; b et c plus rapides ou plus lents que a ; Sentence : presentation un cran plus calme, continuation au moins deux crans plus vite ; Melangee : chaque mesure tiree a un cran pres, la meme d'une phrase a l'autre d'une paire ; les lettres se repartissent sur les mesures avant la derniere (fin longue), Sentence = Egale sous 3 mesures. Range, suivi par les pupitres. Depuis 0.1.18 (68e reglage) |
| melodie_passage | Notes de passage | 0 a 100 % | 0 % | Chance qu'une tierce ou une quarte entre deux notes qui se touchent se remplisse des notes du mode entre elles, a la fin de la premiere, jamais sur un temps fort ni vers une appoggiature (regle `melodie-passage`). Depuis 0.1.18 (69e) |
| melodie_silences | Silences | 0 a 100 % | 0 % | Chance qu'une note d'au moins un temps s'arrete a sa moitie ; jamais la derniere d'une phrase, ni un retard ou une appoggiature (regle `melodie-silences`). Depuis 0.1.18 (70e) |
| melodie_liees | Notes repetees | Rejouees, Liees | Liees | Deux memes notes qui se touchent : une seule note tenue (Liees, remplace "tenue" pour la melodie, retour 15) ou rejouee (regle `melodie-liees`). Un etat d'avant prend Liees. Depuis 0.1.18 (71e) |
| melodie_glide | Glide | Eteint, Allume | Eteint | Deux notes differentes qui se touchent se chevauchent d'une triple croche (au plus la moitie de la suivante) : un synthe mono en mode legato glisse (regle `melodie-glide`). L'Ecoute n'a pas de portamento : le glide s'entend sur le synthe. Pour un synthe sans portamento : Pitch bend (etape AM). Depuis 0.1.18 (72e) |
| melodie_accents | Accents (crans, en facade de la Melodie) | Libre, Batterie, Accords | Libre | Etape AH (0.1.26, regles `accents-grille-commune`, `melodie-caisse-claire`). Batterie : chaque attaque de la melodie hors des accents de la batterie va a l'accent le plus proche a une double croche au plus, sans sortir de sa case ni passer une autre note (la note d'avant suit, legato et glide gardes) ; Accords : la meme chose sur les attaques des accords (frappes du motif, ou de la batterie si les Accents des accords sont sur Batterie). Avec une caisse claire ou un clap sur 2 et 4 (backbeat), la melodie evite de la doubler et appuie 1, 3 ou les contretemps (au contretemps voisin, avant d'abord), sauf la derniere note de la phrase (Biamonte 2018). Libre : la melodie d'avant, a la note pres. Recette : `roles.melodie.accents`. Range, suivi. 83e reglage
| batterie | Joue la batterie | Eteint, Allume | Eteint | Allume : la piste joue la batterie (canal 10), quel que soit `partie`. Cliquer la portee Batterie l'allume, cliquer une autre portee l'eteint (0.1.11 ; avant : le curseur Role) ; le menu Role du device Max aussi (48e reglage) ; un changement de `partie` ou `role` (device Max, automation) l'eteint (dernier geste gagnant). Hors de `partie` pour que le device Max, qui regle `partie` en k / 3, et les Sets existants ne bougent pas. Depuis 0.1.10, declare en dernier |
| batterie_patron | Batterie : patron | les 34 patrons de `savoir/batterie/patrons.json` (dix hors 4/4 depuis 0.1.30 ; Psytrance, Disco, Synthwave et Cloud rap depuis 0.1.56, en fin de liste) (valeur = rang dans `patronsDuPlugin`, ordre fige) ; menu par style, du plus simple au plus dense (`ordreDesPatrons`) | Rock simple | Le rythme de la batterie (regles `batterie-lecture`, `batterie-densite`). Reglage du chef, edite aussi par un pupitre Batterie (synchro des roles). Pas range dans les emplacements (choix fait). Depuis 0.1.10 |
| batterie_basse_kick | Basse et kick | Libre, Suit, Evite | Libre | Suit : une note de basse sur chaque kick, plus une au changement d'accord sans kick ; Evite : une note entre deux kicks, coupee au kick suivant (regles `batterie-basse-suit`, `batterie-basse-evite`). Sans effet avec "Suivre le motif". Depuis 0.1.10 |
| batterie_remplissage | Remplissage | Aucun, Toutes les 4 mesures, Toutes les 8 mesures, Fin du cycle | Aucun | Une mesure (ou demi-mesure) de remplissage en fin de phrase, crash et kick au temps qui suit (regle `batterie-remplissage`) ; jazz et shuffle n'en ont pas. Depuis 0.1.10 |
| batterie_vitesse | Vitesse de batterie | /4, /2, x1, x2, x4 | x1 | Le patron lu plus vite ou plus lentement, cale sur la mesure : x2 deux fois par mesure, /2 une mesure du patron sur deux (regle `batterie-vitesse`, d'apres la macro Vitesse du rack FLX_MIDI de Fx) ; repart a chaque section ; le remplissage garde x1. Range dans les emplacements, suivi par les pupitres. Depuis 0.1.16 (67e reglage, retour 16 du 04/12) ; un etat d'avant : x1 |
| batterie_swing | Swing (curseur, en facade des reglages de la Batterie) | 0 a 100 % | 0 % | Etape AG (0.1.25, question 6 b). La seconde croche de chaque temps de la batterie retardee : 0 % droit, 100 % ternaire (2:1), 50 % : 7/12 du temps (regle `rythme-ternaire`). Une basse en Suit ou Evite prend le meme swing. Les patrons deja ternaires (shuffle, jazz) ne bougent pas. Avec les Croches ternaires : le plus grand des deux. Range dans les emplacements, suivi par les pupitres. 78e reglage |
| batterie_fantomes | Fantomes (curseur, bandeau de la Batterie) | 0 a 100 % | 35 % | Etape AG. Force des notes fantomes du patron, en part de la force d'une frappe : 35 % = 30, celle du patron (le son d'avant) ; 0 % : elles se taisent ; 100 % : aussi fortes qu'une frappe (regle `batterie-fantomes`). Apres la basse calee sur le kick (un kick fantome ne compte jamais) et avant la courbe de tension. Range, suivi. 79e reglage |
| batterie_ouverture | Charley ouvert (curseur, bandeau de la Batterie) | 0 a 100 % | 0 % | Etape AG. Sur les contretemps de croche, le charley ferme devient ouvert : 25 % le "et" du 4, 50 % et du 2, 75 % et du 3, 100 % tous (regle `batterie-ouverture`, ordre choix fait) ; un contretemps sans charley n'en gagne pas, jamais deux ouverts ensemble. Range, suivi. 80e reglage |
| temoin | Ecoute (Temoin avant 0.1.6) | 0 a 100 % | 0 % (question 8 du 05/12 : b, Fx) | Niveau du petit son interne, pour entendre sans synthe, batterie comprise (0.1.11) ; une pre-ecoute, marquee d'un casque dans le bandeau superieur. |
| redemarrage | Changements (en-tete, 0.1.34 ; "Redemarrage" avant) | Instantane, Mesure, Cycle (ecrits Direct, Mesure, Cycle) | Instantane | Quand un changement du chef s'entend : tout de suite (notes en cours coupees proprement), au debut de la mesure suivante, ou au retour du cycle. Un etat d'avant la 0.1.11 prend Mesure. Suivi par les pupitres. Depuis 0.1.11 |
| muet_basse | Muet basse | Joue, Muet | Joue | La basse se tait sur toutes les pistes ; haut-parleur de sa portee ; automatisable, mappable en pad. Depuis 0.1.11 |
| muet_accords | Muet accords | Joue, Muet | Joue | Les accords se taisent. Depuis 0.1.11 |
| muet_arpege | Muet arpege | Joue, Muet | Joue | L'arpege se tait. Depuis 0.1.11 |
| muet_melodie | Muet melodie | Joue, Muet | Joue | La melodie se tait. Depuis 0.1.11 |
| muet_batterie | Muet batterie | Joue, Muet | Joue | La batterie se tait. Depuis 0.1.11 |
| chiffrage | Chiffrage | Classique, Moderne | Classique | Affichage seulement. Classique : lu dans la gamme (VII en la mineur = sol majeur, V54). Moderne : rapporte a la gamme majeure de la tonique (bVII, IM7, Vsus4). Propre a l'instance |
| communes | Notes communes | Tenues, Rejouees | Tenues | Rejouees : une note commune a deux accords voisins repart a chaque accord (piano, guitare), en lecture et dans les clips. Vaut pour les accords de la piste (et pour sa basse avant 0.1.12). Propre a l'instance |
| communes_basse | Notes communes de la basse | Tenues, Rejouees | Rejouees | La meme note de basse sous deux accords voisins, quand la basse suit un motif plaque : rejouee a chaque accord, ou tenue. Propre a l'instance ; depuis 0.1.12 (55e reglage, retour 13 du 04/12) ; un etat d'avant prend la valeur de son `communes` |
| port_virtuel | Port MIDI (menu "Coupe" ou un port du systeme) | Coupe, Allume | Coupe | Envoie aussi la sortie de l'instance (basse canal 1, accords canal 2) sur un port MIDI du systeme, choisi par son nom (garde dans l'etat, `port_nom`) ; sous Windows, un bouclage de Windows MIDI Services cree avant. Dans Live, chaque piste de son ecoute ce port sur son canal. Envoi sur un fil a part (jamais le fil audio), retard non compense, pas d'export hors temps reel. Propre a l'instance, pas range dans les emplacements. Essai, en attente de l'essai dans Live (0.0.13) |
| macro_1 | Macro 1 | 0 a 100 % | 0 % (posee sur son reglage) | Bandeau des macros (0.1.14, retour 3 du 04/12) : pilote les reglages qu'on lui assigne dans la page courante, chacun de son min a son max (min au-dessus du max : sens inverse). Automatisable et mappable dans Live. Une instance neuve, un changement de page et un etat d'avant 0.1.14 la posent sur son premier reglage (rien ne saute). Son texte porte le nom de ce qu'elle pilote (0.14.0). Depuis 0.1.14 (58e reglage) |
| macro_2 | Macro 2 | 0 a 100 % | 0 % | Comme macro_1 (59e) |
| macro_3 | Macro 3 | 0 a 100 % | 0 % | Comme macro_1 (60e) |
| macro_4 | Macro 4 | 0 a 100 % | 0 % | Comme macro_1 (61e) |
| macro_5 | Macro 5 | 0 a 100 % | 0 % | Comme macro_1 (62e) |
| macro_6 | Macro 6 | 0 a 100 % | 0 % | Comme macro_1 (63e) |
| macro_7 | Macro 7 | 0 a 100 % | 0 % | Comme macro_1 (64e) |
| macro_8 | Macro 8 | 0 a 100 % | 0 % | Comme macro_1 (65e) |
| phrase_basse | Basse : phrase | 0 a 255 | 0 (le jeu) | Numero stable de la phrase ecrite qui remplace le jeu ; un numero inconnu joue le jeu |
| phrase_arpege | Arpège : phrase | 0 a 255 | 0 (le jeu) | Pareil pour l'arpege |
| phrase_melodie | Mélodie : phrase | 0 a 255 | 0 (le jeu) | Pareil pour la melodie |
| phrase_contrechant | Contrechant : phrase | 0 a 255 | 0 (le jeu) | Pareil pour le contrechant |

Les defauts de l'arpege, de la melodie et de `communes_basse` sont ceux d'une instance neuve depuis la 0.1.12 (retours
12, 13 et 15 de Fx du 04/12) ; le moteur, la recette et la ligne de commande gardent les leurs (1/16, gate 80 %,
ambitus 12, ornements 20 %). Un etat 0.1.3 et plus porte ses valeurs : il sonne pareil.

Hors facade : un "Clip" par role a tirer vers une piste du DAW : la spore de droite depuis la 0.11.0 (0.1.12 : un bouton ; avant : "Glisser la basse", "Glisser les accords"... ; batterie sur le canal 10), qui deposent le cycle de ce role en fichier MIDI (joue avec le motif, comme la lecture : meme fonction
`compost::rythmer`, ou la ligne de la table pour une basse posee, l'arpege et la melodie ; nomme d'apres le role, la tonique, le
mode et les accords : `Compost-Accords-la-eolien-i-VI-III-VII.mid`), sur un chef comme sur un pupitre.

## Interface

Etat 0.12.0 (etape EB, demandes de Fx du 31/12/2026, 15 h 15, sur la page de l'etape EA ; maquette validee par Fx le 31/12/2026 : portee au centre, symetrique, imaginaire du sol).
Cette section fait foi ; plus bas, les details des etapes d'avant valent la ou ils ne la contredisent pas.

- Page de 1600 x 820 (un peu moins haute que 16:9, pour la barre des taches de Windows), dessinee puis mise a l'echelle,
  rapport fixe ; 85 % au depart (1360 x 697). Taille : menu de 50 a 200 %, coin entre les deux, gardee dans l'etat. Une
  fenetre 16:9 des versions 0.9.0 a 0.10.0 garde sa largeur ; une taille de l'ancienne page (1100 de large) garde son
  echelle a 85 % pres. Habillage terre (`docs/HABILLAGE.md`), couleurs de role communes avec Humus : `c::role`.
- Image : l'etape d'avant la plante. Une coupe de sol et, de chaque cote, une gaine de champignon a huit spores, une par
  voix ; une graine devant chaque nom. Planches du domaine public, sources dans `images/LISEZMOI.md`. Rien derriere les portees.
- Les spores servent. A gauche : un clic choisit la voix, ou la remet si elle est retiree. A droite : le Clip, a tirer vers une
  piste du DAW ("Clip" s'ecrit au survol). En lecture, une spore s'eclaire quand sa voix joue ; muette ou retiree, elle s'eteint.
- De haut en bas, tout sur un ecran, chaque rangee centree et separee de la suivante par un filet : en-tete, macros (quatre de
  chaque cote du de, des pages et du retour ; elles ne se replient plus), ligne Morceau, ligne Parties (chef ; la fleche entre
  les deux les replie en une phrase), les voix avec leur portee, les reglages de la voix choisie sur deux lignes, la palette
  d'accords (chef), l'etat. Pas de roue par voix, pas de "Plus", pas de "Regler".
- Palette : une seule rangee. Une case ouverte : les emprunts passent dans leur menu "+N", a leur place les suggestions, puis
  duree, motif et saisie de cette case (un emprunt se pose alors par le menu ; pour le glisser, fermer la case).
- En-tete : a gauche Instance et Joue ; au centre le titre, qui nomme le preset pose et ouvre le panneau des presets.
  Sur un chef, une fleche de chaque cote pose le preset precedent ou suivant (dans l'ordre du tempo, en boucle), et le
  curseur de la banque est dessous, entre son rang ("12 / 61") et le tempo conseille. En glissant, le titre, le rang et le tempo
  suivent ; le preset se pose quand on s'arrete un quart de seconde sur un cran, ou quand on lache.
- Panneau des presets (`src/BanquePresets.*`), centre sous le titre : une colonne par famille, la plus fournie au milieu sur deux
  colonnes, les autres en miroir de part et d'autre ; dessous Mes presets, puis Sauver, Renommer, Dossier. Un clic pose le
  preset et laisse le panneau ouvert, pour comparer en ecoutant ; double-clic, Echap ou un clic ailleurs le ferme. Les
  fleches du clavier s'y deplacent, Entree pose. Le bouton de preset d'une voix ouvre le meme panneau, la banque seule.
  Un pupitre n'y trouve que les presets de l'utilisateur.
  Les presets d'usine "Un par style" ne sont plus au menu. Sauver propose le nom affiche. A droite : Changements, Taille,
  Ecoute, Preferences (Assigner, Port MIDI, OSC, Chiffrage, Critique, Accordage, Sortie micro-tonale).
- Ligne Morceau : Tonalite, Progression, de, Croches et Groove (sortis des Preferences), tonalite et
  passage de la partie.
- Une ligne par voix, toujours visible, dans l'ordre FX, Melodie, Contrechant, Arpege, Accords, Nappe, Basse, Batterie.
  A gauche : le nom ; dessous M, S, le cadenas, et la croix sur la voix choisie. Au milieu sa portee, sur les deux tiers de la
  page. A droite : le preset de cette voix seule (chef) ; dessous la barre de motif (glisser : du plus simple au plus dense ; la
  fleche : le menu par categories, "Mes reglages"). Un clic sur la ligne choisit la voix : tous ses reglages (dont Courbe CC,
  N° de CC, Ducking) sont sous la partition.
- Portees | Reglages, en haut du bloc de droite (chef ; bouton garde par Fx le 31/12, "bien visible") : les portees laissent la
  place aux reglages des huit voix, tous, chacun sur la ligne de sa voix. Treize colonnes, les memes pour toutes les voix, en
  miroir autour du centre ; Courbe CC, N° de CC et Ducking toujours dans les trois de droite, une graine la ou il n'y a rien ; un
  curseur y est une case remplie jusqu'a sa valeur. Rien d'autre ne bouge ni ne change de taille (Fx, 31/12 ; une
  voix seule en grand s'y replie) ; sous les voix, a la
  place du bandeau, la portee de la voix choisie. Une vue, pas gardee : la fenetre s'ouvre toujours sur les portees.
- Clavier : le dernier reglage clique est encadre d'un filet, les fleches le font bouger d'un cran (un centieme de la course
  pour un curseur continu), Maj + fleche de dix. Echap le lache. Toute autre touche va a l'hote (espace lance la lecture).
  SUPPOSE : Live laisse passer les fleches a la fenetre du plugin (a verifier).
- Annuler la note, Annuler la retouche ou Rendre les lignes : au pied de la page, de part et d'autre de l'etat.
- Double-clic sur le nom d'une voix (chef) : elle seule, en grand ; de nouveau : toutes. Un clic sur une voix repliee y passe.
- Zoom : la largeur des mesures seule ("-", "+", "Ajuster", Ctrl + molette, Maj + molette pour defiler), de 100 a 400 %. Les
  noms, les reglages et les huit voix restent a l'ecran. `zoom_partition_v` d'un etat d'avant est ignore.
- Listes, cases et curseurs : double-clic = valeur par defaut ; une liste a sa ligne "Defaut : ..." dans son menu. La
  molette ne change pas un reglage pose a cote de la partition.
- Mode Assigner : la consigne est au pied de la page, a la place de l'etat ; rien ne bouge au-dessus.
- Pupitre : la ligne de sa voix, ses reglages, sa portee ; sans chef, ses reglages restent.

Details par etape :

- Retouches faites dans Live (etape BE, 0.1.40 ; regles retouche-clip, retouche-ligne, retouche-accords) : un clip MIDI
  (.mid) glisse sur la fenetre du chef (plugin ou application ; Ouvrir le prend aussi) est relu. Cadre orange au survol ;
  le clip que la fenetre vient d'exporter par Clip n'est pas repris. Ses notes vont a leur role : nom de la piste lu mot
  par mot ("Compost-Melodie-la-eolien-...", "Basse", "Voix 2"), sinon les canaux de la table des sorties (1 basse, 2
  accords, 3 arpege, 4 melodie, 5 nappe, 6 contrechant, 10 batterie) si le clip en joue plusieurs, sinon les Accords.
  Une ligne (basse, arpege, melodie, nappe, contrechant, batterie) joue les notes du premier tour du cycle telles
  quelles (ni calees, ni eclaircies, ni nuancees ; 512 notes au plus par role) ; les roles composes apres elle (le
  contrechant apres la melodie) et la critique se refont autour. Les accords : l'accord de chaque case du cycle est
  reconnu (sons ponderes par leur duree, basse de la piste Basse si elle est dans le clip, sinon etat fondamental),
  ecrit en chiffrage classique dans le mode et impose dans la case ; les sons de l'accord qui sonnent au debut de la
  case deviennent des notes imposees (voix 1 a 3, les plus hautes), sinon la note haute seule, sinon aucune. Le message
  dit ce qui a ete fait, dans la rangee des chiffrages ("Retouche : Melodie : 66 notes du clip"). Bouton "Annuler la
  retouche" au pied de la page (revient a la piece d'avant : lignes, cases, notes imposees) ; plus tard il
  devient "Rendre les lignes" (les roles retouches rejouent les lignes composees). Une ligne ne vaut que pour un cycle de
  la meme longueur (un autre la laisse dormir). Gardees dans l'etat et dans chaque emplacement. Pupitre : le message
  renvoie au chef. Ligne de commande : `compost <recette.json> --retouche <clip.mid> [--role <role>]` ; recette : champ
  `retouches`.
- Application autonome (etape BC, 0.1.38) : `Compost` / `Compost.exe`, sans DAW. La meme fenetre, en chef seul (pas de
  Chef | Pupitre ni de bulle), et dessous une barre a la meme echelle : Transport (Lecture / Arret, barre d'espace ;
  l'arret revient au debut et coupe les notes), Position (mesure.temps), Tempo (30 a 300, defaut 120), Mesure (2/4,
  3/4, 4/4, 5/4, 6/8, 7/8, 12/8 ; defaut 4/4), Sortie MIDI (un port du systeme, chaque role sur son canal ; defaut
  Coupee), Carte son (pour l'Ecoute, le son interne), Exporter MIDI (le cycle, une piste par role pose et non muet,
  avec tempo et mesure). Premier lancement : Ecoute 80 % et "Tous les roles". Reglages, tempo, mesure et carte gardes
  dans `Droz/Compost.settings` (dossier de l'utilisateur), rien en ligne. Ligne de commande : `--exporter f.mid
  [--tempo n]`, `--capture f.png [--echelle e]`, `[--ouvrir] f.json | f.txt`.
- Fichiers de l'application (etape BD, 0.1.39) : intitule "Fichier" a droite de la barre, trois boutons. Ouvrir : une
  grille texte (.txt, une barre ou un retour a la ligne par mesure, comme le champ Grille) ou une recette (.json, format
  du moteur, `savoir/FORMAT.md`). Enregistrer : un menu, Recette (.json : les reglages du chef, le cycle, le tempo et la
  mesure du transport ; la ligne de commande la lit) ou Grille texte (.txt : le cycle joue). Exporter MIDI (BC). Glisser
  un .txt ou un .json sur la fenetre l'ouvre aussi (cadre orange pendant le survol) ; un .mid est relu (etape BE,
  ci-dessous). Les dialogues partent du dossier du dernier fichier. Une recette ouverte pose : tonique, mode, styles
  (poids ; l'etiquette seule a 100 %), sons, duree (demi-mesure ou non), rythme harmonique, motif, ornements, ternaire,
  groove, accents des accords, texture, energie (tension), graine, surprise, et le cycle de sa premiere section (accords
  imposes, "?" libre, ou "auto" et sa longueur) ; le transport prend son tempo et sa mesure. Ce que le chef ne porte pas
  (sections 2 et plus, modulation, emprunts, notes imposees, reglages des roles, partie de la forme, cadence, phrase,
  voix elastiques, autre nombre de voix, tempo hors de 30 a 300, mesure hors de la liste) est nomme dans un message, le
  reste s'applique ; une partie dont la Tonalite n'etait pas "Reglee" y revient (la recette donne le ton). Ses notes
  imposees reviennent sur les cases dont l'accord est ecrit. Refus (fichier illisible, champ faux, mode hors de la liste
  du plugin, accord illisible, cycle hors de 2 a 8) : rien ne change, le message nomme le champ ou le caractere.
  Enregistrer une recette : les durees et motifs propres a une case n'y sont pas (message ; la grille .txt garde les
  durees) ; une recette qui ne se relirait pas (2 accords par mesure en 3/4, ternaire en 6/8) n'est pas ecrite.
- Grille texte (etape BB, 0.1.37, regle `grille-texte`) : le champ et le bouton "Grille" sont retires de la fenetre (etape DG,
  retrait valide par Fx, question G1). L'ecriture reste lue et ecrite par l'application (.txt), les recettes et la banque
  ("i VI | III VII | iv | V" : une barre par mesure, "%" repete la mesure, "." tient l'accord d'avant, "?" laisse la case
  libre, 2 a 8 accords de 1/2, 1, 2 ou 4 mesures). Une grille posee met la duree la plus courante dans le reglage Duree
  (0.1.53) : ses cases suivent Duree et sa macro, une case de duree differente garde la sienne. Limites : les retards
  ("V4-3") ne se posent pas en case.

- Ligne MORCEAU (etape BA3, 0.1.36) : titre a gauche avec une fleche ; un clic le replie en une ligne (resume : tonalite,
  grille, forme, partie jouee ; garde dans l'etat, `morceau_replie`, absent = deplie). Deplie : Tonalite (tonique et mode
  sous un seul intitule), Progression (bouton a la largeur de la grille jouee, fleche vers le bas : ouvre la banque),
  Banque principale (etape CE2, 0.1.46 : le curseur Presets de BA3 change de role ; un cran par preset principal, "n / N
  nom" a cote, voir "Banque principale" plus bas ; la progression se choisit dans la banque des progressions, le reglage
  `rang` de l'hote reste, sans curseur), le de ; a droite, la tonalite de la partie et son Passage (etape AI). Chaque intitule au-dessus de son controle.
- Ligne PARTIES (BA3) : titre a gauche, la Forme juste a gauche des cases de parties, chaque case a la largeur de son nom
  (texte de 13 ; si toutes ne tiennent pas, elles se partagent la place au prorata et passent en 11), Energie de cette
  partie en cases, Enchainer a droite.
- Banque en panneau flottant (BA3) : a droite par-dessus la partition, sur toute sa hauteur, ouverte par Progression, un
  clic ailleurs la ferme (la partition ne bouge pas). Styles en pastilles a la largeur de leur nom (allumee : claire ;
  eteinte : grise et barree ; jamais d'orange), recherche, "Fonctions : toutes" (ex "Toutes les familles"), liste d'une
  ligne par grille : n, grille, fonctions, Part avec une barre relative a la plus courante.
- Reglages d'une case (BA3 en panneau flottant ; etape CC, R7 de Fx : dans la rangee du haut du selecteur) : Duree de
  cet accord, Motif de cet accord, Ou taper, x, a droite des suggestions ; plus rien ne couvre la partition ; caches avec
  la case.
- Palette d'accords toujours depliee (BA3) : "PALETTE D'ACCORDS" (ou "Case n" et ses suggestions), puis "Dans la gamme ·
  <tonique> <mode>" et "Hors gamme · dominantes secondaires et emprunts", chacun au-dessus de ses accords.
- Presets utilisateur et cadenas (etape CD, 0.1.49 ; `paliers/CHAINE-8.md` R5, R3 et les cadenas de R4 ;
  `src/SousPresets.cpp`, `src/EditeurSousPresets.cpp`) :
  - Cadenas : au bout du menu de motifs de chaque voix (chef seulement), un cadenas (ouvert gris, ferme clair). Ferme :
    quand un preset de la banque principale se pose, la voix garde son motif, ses reglages propres (ligne et bandeau) et
    son muet ; le reste du preset se pose. Garde dans l'etat ("cadenas", un bit par role), propre a l'instance (jamais
    dans un preset "tous", rappeler un preset ne le change pas). Etat abime : rien de verrouille. Limite : la grille du
    preset et l'oubli des durees et motifs par case valent meme si les Accords sont verrouilles.
  - "(modifié)" : chaque voix a une reference (ses reglages au dernier geste qui l'a posee : preset principal, motif
    choisi, sous-preset rappele ou sauve, premiere visite d'une partie ; une reference par partie). Un reglage propre qui
    s'en ecarte : son menu dit "<nom> (modifié)" (nom = le sous-preset rappele, sinon le motif). Changer de motif (menu,
    curseur, macro, automation) reprend la reference. Un pupitre n'est jamais "modifie" (il recopie le chef). References
    gardees dans l'etat (`REFERENCES`).
  - Sous-presets : sous les motifs de chaque menu de voix, "Mes reglages de <voix>" (les presets de ce role, ceux du menu
    Preset de l'etape BF : memes fichiers .compost dans Documents/Droz/Compost/Presets) puis la case vide a la disquette :
    grisee "Case vide (rien de modifié)", active "Sauver « <nom> (modifié) »" : un clic ecrit le fichier
    "<nom> (modifié)" (numerote " 2", " 3"... s'il existe : jamais rien d'ecrase) et en fait la reference. Un clic sur un
    sous-preset le rappelle (gestes ; le titre garde son nom). Meme chose dans le menu de la Forme
    ("Mes formes", portee "forme" : la forme par son identifiant stable et la suite de ses parties ; absente du menu
    Preset, ignoree par une version d'avant). Rechoisir la forme dans la liste remet sa suite de la base.
  - Parties (R5) : le bouton "±" juste apres les cases de la ligne Parties ouvre "Ajouter apres « <partie jouee> »" (les
    parties de la forme : Couplet, Refrain... ; pas de sorte nouvelle) et "Supprimer « <partie jouee> »" (il en reste
    toujours une ; la suivante devient la partie jouee ; les reglages de l'emplacement restent ranges). La forme devient
    "<forme> (modifié)". La suite changee vaut pour sa forme (une autre forme l'oublie), gardee dans l'etat
    (`suite_perso`, relue en verifiant chaque partie). Rien sur la Boucle (8 parties fixes).
  - Macros, page Motifs (R3, 5e page, a la fin : les etats d'avant gardent leurs numeros) : Melodie, Contrechant, Arpege,
    Accords, Nappe, Basse, Batterie (l'ordre de la partition), chacune le curseur de motif de sa voix, du plus simple au
    plus dense comme ce curseur (Accords, Basse, Batterie : par l'echelle des motifs, cible marquee "echelle" dans
    l'etat ; aussi en rendu hors temps reel) ; la 8e libre. Une page inconnue (version plus recente) : la page Libre.
- Pupitre (BA3) : le cadre de la fenetre dans la couleur de sa voix ; "PUPITRE" puis "Pupitre de <voix> · suit le chef ·
  <tonalite>" (la voix dans sa couleur) a la place des lignes Morceau et Parties ; sa portee ouverte, avec sa ligne et son
  bandeau ; ni banque ni palette.

- Partition classique (etape BA2, 0.1.35 ; `paliers/PALIER-5.md` section 8) : chaque note prend la figure de sa duree
  (ronde, blanche, noire, croche, double croche, pointees ; jusqu'a une noire d'une attaque a la suivante, l'ecart entre
  les deux, au-dela la duree qui sonne ; au-dela de la ronde, une ronde), hampes (en haut sous la ligne du milieu, une
  hampe par attaque), crochets, ligatures des croches et doubles d'un meme temps ; cle de sol ou de fa, armure du mode,
  chiffre de mesure de l'hote (4/4 sans hote) ; batterie : cle de batterie, une hampe par frappe, ligature par temps. La
  place garde la date (les notes restent a leur moment). Fond Noir par defaut, Papier en option (Preferences,
  "Partition" ; garde dans l'etat, `partition_papier`). Les notes de chaque voix restent dans sa rangee (decoupe).
- Voix (etape BA2) : ordre par registre, l'aigu en haut (Melodie, Contrechant, Arpege, Accords, Nappe, Basse, puis
  Batterie ; FX tout en haut depuis DG), le meme pour les portees, le bandeau des voix et le menu Joue. Une couleur par voix, la meme partout (point
  et nom de la portee, notes, titre de sa colonne de motif) : Accords bleu ciel, Basse violet, Arpege turquoise, Melodie
  jaune, Nappe vert, Contrechant sable, Batterie rose (couleurs de pistes de droz::ui ; plus sombres sur papier) ; FX
  gris (le gris de droz::ui : les huit couleurs de pistes sont prises).
  Devant chaque nom : la croix qui retire la voix (chef) ; apres : M (muet, plein orange quand muet) et S (solo : elle
  seule sonne, les autres voix posees passent en muet ; reclic : toutes rejouent). "+ Ajouter une voix" sous la derniere.
  Le bouton Clip au bout de chaque portee (ouverte ou repliee), plus dans le bandeau des voix. Sur un chef, clic sur le
  nom d'une voix (ou une voix repliee) : elle seule, en grand, les autres repliees ; une autre : y passer ; reclic : tout
  deplier (vue, pas gardee). Interligne de 6 points au plus : les signes ne grandissent pas avec la place.
- En-tete d'une ligne (etape BA1, 0.1.34 ; `paliers/PALIER-5.md` section 8, annotations de Fx) : le second bandeau
  disparait. Logo Droz a gauche et COMPOST au centre (charte, `drawHeader`, sans la version ; etape CE2 : le titre est le
  bouton de la banque principale, meme police) ; a gauche du titre
  "Instance" (Chef | Pupitre en cases, avec une bulle blanche du nombre de pupitres relies au chef, chef comme pupitre)
  et "Joue" (menu : les roles, puis "Tous les roles", qui est le reglage `sortie` : plus de controle Sortie a part) ; a
  droite "Changements" (Direct | Mesure | Cycle, le reglage `redemarrage`), "Taille %" (etape CB : un menu 50, 67, 75, 85,
  100, 125, 150, 200 % ; le coin regle entre les paliers, le menu montre alors le pourcentage), "Ecoute" (casque et petit curseur, la valeur en bulle),
  puis la roue crantee des Preferences (etape CB : pleine, 8 dents ; elle rappelait un soleil). Lecture, tempo et pupitres vus ne sont plus dans l'en-tete (Live les montre ; le pied
  garde l'etat). Intitules en Hanken 11, centres au-dessus de leur controle ; tous les controles de 24 points.
- Banque principale (etape CE2, 0.1.46 ; `paliers/CHAINE-8.md` R4, `paliers/CADRAGE-BANQUE.md`) : le titre au centre de
  l'en-tete (capitales 15, 200 points de large, une petite fleche ; il se resserre jusqu'a 70 % pour un nom long) nomme le
  preset principal pose ("COMPOST" sans preset, et toujours sur un pupitre, sans menu). Un clic ouvre le grand menu : une
  colonne par famille (Savant ; Chanson et guitares ; Blues, jazz, soul, hip-hop ; Caraibes et Amerique latine ;
  Electronique), les presets du plus lent au plus rapide avec leur tempo conseille (et la mesure si ce n'est pas 4/4), le
  preset pose coche. Le curseur "Banque principale" de la ligne Morceau les parcourt : 61 crans (45 avant la 0.1.56), par tempo croissant (a
  tempo egal : l'ordre du grand menu ; reponse 2 b de Fx), double-clic : le premier ; le cran se pose quand on lache le
  curseur (clavier, molette : tout de suite). Un preset principal (repertoire `recettes/banque/repertoire.json`, embarque
  a part de la base, reponse 5 a) pose sur le chef, comme des gestes : la forme (son climax devient la partie
  jouee ; les autres parties sont videes et reprennent le preset a leur premiere visite), les poids (son style a 100 %,
  les autres a 0), tonique, mode, sons, duree d'un accord, motif des accords, jeu de basse, arpege (ordre, vitesse),
  densite de la melodie, jeu du contrechant, motif de la nappe, patron de batterie, ternaire et groove ; tout autre
  reglage du morceau (ceux que range une partie : graine, texture, octaves de l'arpege...) reprend son defaut ; cases,
  notes imposees et retouches sont oubliees ; les muets (0.10.0, demande de Fx : aucun preset ne coupe de voix, les huit
  jouent, l'utilisateur coupe lui-meme), puis sa grille, lue en classique quel que soit
  le Chiffrage affiche (cases imposees). Le meme preset donne donc le meme morceau, quoi qu'il y ait eu avant (teste). Pas
  d'annulation : reposer un preset efface les parties composees (cadenas en CD). Le curseur ne repose pas le preset deja
  pose (le grand menu le peut, pour revenir a son etat de depart) ; la molette ne le tourne pas. Le tempo et la
  mesure sont conseilles (l'hote garde les siens). Garde dans l'etat (`principal`, identifiant stable "banque-..." ;
  inconnu ou absent : aucun) ; un preset d'usine ou de l'utilisateur "tous les roles" l'efface (un preset sauve n'emporte
  pas le principal), un preset d'un role non ; poser un principal remplace le nom au titre. 61 presets : 45, trois par esthetique, et les seize des styles prioritaires de Fx (0.1.56), numeros 46 a 61 (reponse
  1 c) ; salsa avec le patron bossa en attendant un patron de salsa (reponse 3 b, dit dans le repertoire) ; psytrance,
  Goa et dark psy en mineur+ (`fx-mineur-plus`, reponse 4 b). Blues en 7 accords (le cycle en tient 8 au plus : sans le
  IV de la mesure 2). Pas encore : cadenas par role (CD), "(modifie)" quand on touche un reglage apres (CD).
  Climax en boucle (Fx, 30/12) : la partie de depart est la plus energique de la forme (`rangDuClimax`, energies de
  `profilsParties`) : drop, refrain, solo, couplet, grille ; A dans un AABA ou un rondo (SUPPOSE). Enchainer s'eteint : elle
  tourne, les autres parties se choisissent a la main. Une forme prise dans son menu commence toujours par sa premiere partie.
  Tant que la partie tourne, son entree (impact, crash, descente de 808) ne joue qu'une fois, au premier debut de cycle (Fx, 31/12).
  Un seul accord (Fx, 30/12) : tous les presets de la famille Electronique tournent sur un accord, sauf Synthwave (couplet et
  refrain : une chanson). Ambient, Trip-hop et Chillout compris (confirme par Fx le 31/12). Les autres familles gardent leur suite.
- Presets de l'utilisateur (etape BF, 0.1.41 ; dans le menu du titre depuis DG) : "Mes presets" (les fichiers du dossier,
  tries par nom ; la portee entre parentheses si c'est un role), puis "Sauver...", "Renommer << nom >>..."
  (preset de l'utilisateur courant seulement) et "Ouvrir le dossier des presets". Sauver et Renommer ouvrent un panneau
  flottant sous le bouton : Nom (Entree : valider, Echap : fermer), "Garde" (Tous les roles | le role affiche ; un
  pupitre : le role seul), Sauver (ou Renommer) et Fermer, et le message d'un refus. Un nom qui existe : le bouton devient
  "Remplacer", un second clic ecrase. Preset "tous les roles" : le morceau entier (reglages, cases, notes imposees et
  retouches, parties et emplacements, macros), sans ce qui tient a l'instance (Chef ou Pupitre, role joue, Tous les roles,
  Ecoute, port MIDI, taille, vues). Preset d'un role : ses reglages (ceux que montre son pupitre), poses comme des gestes
  (un pupitre les renvoie au chef ; tonalite, cases et autres roles ne bougent pas). Fichiers : `<nom>.compost` (XML,
  `COMPOST_PRESET` version_preset 1, nom, portee "tous" ou "basse"... "contrechant", version du plugin) dans
  Documents/Droz/Compost/Presets ; partager = copier le fichier dans ce dossier. Preset d'usine : les reglages d'une
  instance neuve, le style seul allume (100 %, les autres 0), tonalite, motif, jeu de basse, patron de batterie et
  densite propres au style (Questions ouvertes, 16), cases libres, forme Boucle ; macros de l'instance gardees.
- Micro-tonalite (etape BH, sortie 0.1.44 ; palier 6, regle `accordage-micro`) : "Accordage" (chef, toute la piste ; parametre
  `accordage`) = Tempere (defaut), 19 pas egaux, 31 pas egaux, Juste. La musique ne change pas (memes notes, memes
  accords) ; chaque note sonne a la hauteur que l'accordage donne a son degre au-dessus de la tonique de la partie (degre
  du mode, sinon 1 b2 2 b3 3 4 #4 5 b6 6 b7 7) : 19 pas (do# sous reb), 31 pas (proche du mesotonique), juste a 5
  limites (tierces 5/4 et 6/5 ; la quinte du ii est courte de 22 cents). Les pupitres suivent le chef (l'accordage et
  la table des ecarts voyagent avec la table). "Sortie micro-tonale" (chaque instance ; parametre `micro_sortie`, jamais
  dans un preset) = MPE (defaut : une note par canal membre 2 a 16, molette +/-48 avant le note-on, zone basse annoncee
  par RPN 6 = 15 et RPN 0 = 48 ; CC et programme sur le canal maitre 1 ; batterie inchangee sur 10) ou Molette par canal
  (la note garde le canal de son role, la molette +/-2 du canal prend son ecart ; juste pour une ligne, des notes tenues
  ensemble jouent au plus pres et la ligne d'etat les compte). Sous un accordage, la glissade de la melodie (AM) se coupe
  et la ligne d'etat le dit ("accordage juste en MPE ; glissade de la melodie coupee"). L'Ecoute joue accorde. Export
  du moteur : `export.accordage` de la recette, `--accordage` de la ligne de commande, messages MTS en tete du fichier
  MIDI. Le clip glisse reste tempere (Questions ouvertes, 18).
- Sortie OSC vers VJ et lumiere (etape BG, 0.1.42 ; palier 6, `paliers/CHAINE-7.md`) : dans les Preferences, "OSC (VJ,
  lumiere)" = menu Coupe / Allume (defaut Coupe) et bouton "Essai" (actif quand c'est allume : envoie `/compost/essai`
  "Compost") ; dessous, "Adresse OSC (hote:port)", champ de texte (defaut `127.0.0.1:9000` ; Entree ou sortie du champ :
  validee, une adresse illisible est refusee et l'ancienne revient ; Echap : l'ancienne ; double-clic : le defaut). Allume,
  la ligne d'etat dit "OSC vers <adresse>". Propre a l'instance, garde dans son etat (`osc_actif`, `osc_adresse`, pas des
  parametres de l'hote), jamais dans un preset. Messages OSC 1.0 en UDP, un paquet par message (`docs/OSC.md`) :
  `/compost/transport i` (1 depart, 0 arret), `/compost/position iif` (mesure, temps, BPM ; a chaque temps, unite du
  denominateur, mesures depuis le debut du morceau de l'hote), `/compost/accord ssfi` (chiffrage, fonction T S D Tx ou
  vide, tension 0 a 1, case du cycle ; a chaque accord qui commence), `/compost/<role>/note ii` (hauteur, velocite, 0 =
  fin ; roles basse, accords, arpege, melodie, nappe, contrechant, batterie, par le canal de sortie). Transport, temps et
  accords : le chef seul ; les notes : chaque instance, ce qu'elle joue. Fonction : theorie
  du style, sinon Quinn ; tension : la courbe de la piece (meme sans le reglage Tension). Recepteur de test :
  `outils/osc/recepteur.py`.
- Mode Assigner (etape BA1 ; point 15 des retours sur la 0.1.5 ; regle `assigner`, Questions ouvertes) : un bandeau sous
  l'en-tete, "ASSIGNER" en orange et la consigne ("1. Clique un reglage : il va a la Macro n, qui prend son nom. 2. Dans
  Live, MIDI Map (Ctrl+M) : clique Macro n du plugin, tourne un potard ou frappe un pad."), "Termine" a droite. Les
  macros passent sur la page Libre ; la premiere macro libre apprend (le prochain geste sur un reglage lui va, sur toute
  sa plage), puis la suivante ; plus de macro libre : la consigne le dit. Le controleur se relie a la macro dans l'hote
  (les reglages `macro_1` a `macro_8` sont stables), pas dans le plugin.
- Curseurs a cases (etape BA1) : un curseur a crans dont les options tiennent cote a cote dans sa place devient une
  rangee de cases jointives (la choisie sur fond de filet, texte clair, soulignee d'orange) ; sinon il garde son curseur
  et ses options dessous (reglages des roles trop etroits, repris en BA3). Les intitules sont centres au-dessus partout.
- Menus (etape BA1) : un menu de plus de 10 choix s'ouvre en colonnes (une par dizaine, 6 au plus, remplies colonne par
  colonne : motifs, jeux de basse, rythmes, modes, formes) ; chaque menu garde sa fleche (droz::ui).
- FX (etape CF, 0.1.50) : leur portee en haut (sous la Batterie avant DG), la meme portee rythmique (cinq lignes, cle de batterie), chaque
  effet a la place d'un instrument : Impact au kick (hampe en bas), Roulement a la caisse claire, Bruit descendant au tom
  aigu, Montee a la ride, Bruit montant au charley ouvert (un rond), Coup inverse au crash ; une partie sans FX le dit
  sur sa portee. Menu des trois jeux sous le nom ; sur sa ligne : Montee, Courbe CC, Echo, Coupure ; Descente et Balayage dans son bandeau. Le selecteur montre
  les FX de la case comme des frappes. "FX" dans le menu "joue", la page de macros Motifs (8e macro) et le device Max.
  Etape DB (0.1.51) : quatre options : Echo,
  Coupure, Descente, Balayage, chacun Coupe / Allume (crans de droz::ui, info-bulle, double-clic = Coupe) ; le titre du
  panneau nomme le jeu ("Reglages · FX · Jeu"). Sur la portee : Echo au tom medium, Coupure au charley au pied (une croix
  sous la portee), Descente au tom basse, Balayage au charley ferme (une croix au-dessus) ; pendant une mesure coupee les
  portees des roles tons sont vides. Le device Max n'est pas refait : il designe les reglages par leur rang, et les
  quatre nouveaux sont en fin de liste (118e a 121e).
- Contrechant (etape AO, 0.1.33) : sa portee juste sous celle de la Melodie (retiree par "x", remise par "+ Ajouter un
  role") ; sa colonne dans le bandeau des motifs (jusqu'a 0.1.47 ; depuis CC son menu sous son nom) ; ses reglages en
  facade : Place, Contraire ; ses voyants du critique sur sa portee. "Contrechant" dans le menu "joue" de l'en-tete. Les
  sept colonnes du bandeau des motifs sont plus etroites (six avant ; titres coupes, a reprendre avec l'epuration).
- Nappe (etape AN, 0.1.32) : sa portee juste sous celle des Accords (retiree par "x", remise par "+ Ajouter un role") ;
  sa colonne dans le bandeau des motifs (jusqu'a 0.1.47 ; depuis CC son menu sous son nom) ; ses reglages en facade : Voix,
  Ouverture, Place. "Nappe" dans le menu "joue" de l'en-tete. Les six colonnes du bandeau des motifs sont plus etroites
  (cinq avant).
- Lettres de la forme (etape AM, 0.1.31 ; regle `melodie-forme-lettres`) : au-dessus de la portee de la melodie (et de
  ses noms de notes), une bande de 14 points : au debut de chaque phrase un filet et A, ou A' pour la seconde phrase
  d'une paire de meme longueur (elle reprend la premiere) ; au debut de chaque part de la Forme (ab, aaba, abac,
  Periode, Sentence) sa lettre en minuscule italique (a, b, c ; la continuation d'une sentence : b). Egale et Melangee :
  les lettres des phrases seules. On ecrit ce qui s'entend : une part qui ne joue pas (phrase trop courte, aaba sur 4
  mesures donne a a b) n'est pas ecrite. Une lettre qui ne tient pas avant la suivante est sautee. Chef et pupitre.

- Critique visible (etape AJ, 0.1.28 ; regles `critique-piece`, `critique-voyants`) : le chef range dans la table, au
  plus 48, les remarques du critique sur ce qui joue : Accords (conduite des voix : quintes et octaves paralleles,
  croisements, ecarts...), Basse (la ligne posee contre les voix d'accord), Melodie (contre la basse ; contre les
  accords : doublure, croisement, seconde, densite). Une par regle, par case et par role. Sur la partition, un voyant
  discret en haut a droite de la case, sur la portee du role (plein : erreur ; cercle : avertissement ; sur le filet
  d'une portee repliee d'un pupitre). Au survol : la case et son accord, chaque remarque, sa regle, son niveau de savoir
  (prouve, convention, imaginaire perso, avec la lettre P, C, I) et sa source (coupee a 240 caracteres). Rien n'est
  corrige d'office : la reparation se demande a Claude (outil MCP `critiquer_composition`). Reglage Critique
  (Preferences) : Masquee, plus rien.
- Textes (etape CB, P1 de Fx) : menus, cases et listes en Hanken 14, intitules en 13, chiffrages du haut en 21 gras ; aucun
  nom de note sur une portee (P3 : le survol et le selecteur les donnent).
- Hauteur des voix (etape CB, R9 de Fx) : toutes les voix ouvertes a la meme hauteur, batterie comprise ; un interligne
  commun, le plus grand qui laisse tenir chaque voix (plafond 8, 12 pour une voix seule) ; 0 chevauchement de tetes (test).
- Tonalite et Passage de la partie (etape CB, question de Fx du 09/12) : grises expres, et le controle le dit. Tonalite
  grisee sur la partie principale (intitule "Tonalite : partie principale, elle donne le ton", info-bulle : choisir une
  autre partie) ; Passage grise tant que la partie ne change pas de ton (intitule "Passage (sans)", info-bulle).
- Bandeau des macros (0.1.14, retour 3 du 04/12 ; `src/Macros.h` ; etape BA1, 0.1.34), sur un chef comme sur un
  pupitre, 76 points de haut, ouvert par defaut : a gauche "MACROS" avec sa fleche (clic : replie en une ligne de 30
  points, "nom valeur" de chaque macro ; reclic : deplie ; vue non gardee dans l'etat) et le menu des pages (Jeu, Rythme,
  Melodie, Libre ; dernier article : "Retablir la page ..."), puis huit potards (`macro_1` a `macro_8`) sur 8 colonnes
  egales, chacun avec dessous le nom d'une ligne (12, gris ; la macro prend le nom de ce qu'on lui assigne, "Nom +1" a
  deux reglages ; "Macro n" sans reglage ; orange pendant l'apprentissage) et la valeur (13, clair ; rien sans reglage),
  a droite le de (sans texte) et la fleche de retour (annule le dernier tirage). Une instance neuve ouvre la page Libre
  (0.1.34 ; un etat relu garde sa page, un etat d'avant XM reste sur Jeu). Clic sur
  le nom d'une macro : son detail a la place des potards, "Macro 8 / Mouvement", "Assigner" (allume : le prochain
  controle touche sur la page s'ajoute, sur toute sa plage), "Fini", et une colonne par reglage (6 au plus) : son nom
  ("(hote)" quand l'hote le tient), "x" pour le retirer, curseurs Min et Max (double-clic : 0 et 100 %). Pages par
  defaut : Jeu (Commune -> Rare, Accords, Sons, Conduite des voix, Motif, Duree d'un accord, Notes communes, Tonique),
  Rythme (patron, remplissage, basse et kick, jeu et approche de basse, vitesse et gate d'arpege, Redemarrage), Melodie
  (densite, etendue, phrase, ornements, forme, notes de passage, silences, "Mouvement" = densite de melodie et
  vitesse d'arpege ; avant 0.1.18 : ordre, octaves et redemarrage d'arpege a la place de forme, passage, silences),
  Libre (vide). Assignations, plages, page courante et numero du tirage gardes dans l'etat (`MACROS`).
  Regles : une macro ecrit sur le fil de message (minuterie, 20 fois par seconde), jamais dans processBlock, et
  seulement quand elle bouge ; un reglage change par l'hote hors geste (automation) dans les 2 dernieres secondes n'est
  pas touche (l'hote gagne), un reglage qu'on tire non plus ; changer de page ne change aucun reglage ; au rechargement
  d'un Set, rien ne s'applique. Le de est seme (le n-ieme tirage donne toujours les memes valeurs) ; Annuler remet les
  macros et leurs reglages exactement (16 tirages, sur la meme page).
- Sous le bandeau, chef (0.1.13, retours 4 et 6 du 04/12) : la forme du morceau. Le menu "Forme du morceau" (les formes
  de la plus courante a la plus rare, celles des styles allumes d'abord), la bande des parties (une case par partie
  dans l'ordre de la forme : Intro, Couplet, Refrain... ; la partie jouee pleine en orange, les autres passages du meme
  emplacement cernes d'orange ; clic = la partie jouee ; info-bulle : son emplacement, pour le pad ; Boucle : "Partie 1"
  a "Partie 8"), et "Enchainer" (une case : allumee, en lecture, un filet sous la partie jouee avance avec le cycle).
  Remplace les 8 boutons d'Emplacement. Pupitre : "Pupitre de la basse : suit le chef. Tonalite : ...".
- Dessous, a gauche (chef) : Tonique et Mode sur leur ligne (le reglage `gamme`, menu par familles), puis la partition.
- Au centre, la partition d'orchestre (retour 7 du 04/12) : une portee par voix, par registre depuis 0.1.35 (voir
  "Partition classique" et "Voix" plus haut). Chaque portee montre ce que le role joue vraiment sur le cycle : chaque
  note a sa date, avec la figure de sa duree depuis 0.1.35 (notation proportionnelle de 0.1.11 a 0.1.34).
  Accords : les trois voix du haut jouees avec le motif (plaque : une attaque par case ; un motif rythme : chaque
  frappe). Basse : la ligne du jeu de basse, ou la voix grave avec le motif. Arpege, Melodie : leur ligne. Batterie :
  portee de batterie en notation standard (etape BA4, comme la maquette) : cinq lignes, chaque instrument a sa place
  d'usage (kick au 1er interligne, caisse claire au 3e, toms selon leur hauteur, ride, charley et crash au-dessus, charley
  au pied sous la portee), mains hampes en haut, pieds hampes en bas, ligatures par temps et par voix ; croix pour
  cymbales et charley, rond pour le charley ouvert, tete pleine pour les peaux, fantome plus petit ; les tetes se
  reduisent pour ne jamais se toucher (au plus fin : 2,2 points de rayon). Cle de sol ou de fa selon le registre du role,
  armature, alterations par mesure, lignes supplementaires, barres de mesure. Les portees se partagent la hauteur selon
  les notes les plus hautes et les plus basses de chacune, au meme interligne. Une portee peu dense (une attaque par
  case au plus) ecrit le nom de ses notes au-dessus (octaves a la francaise, La3 = 440 Hz).
- Chiffrage de chaque case au-dessus de la premiere portee, un carre orange devant un accord garde ; la case jouee
  cerclee d'orange sur toutes les portees, un trait orange suit la lecture, les notes qui sonnent passent en orange.
- A gauche de chaque portee : son nom (le role de la piste a une barre orange), un haut-parleur (muet du role : barre
  et eteint quand il est muet, la portee s'efface a 35 %) et, sur un chef, "x" qui retire la portee (le role devient
  muet, ses reglages sont gardes ; pas la derniere). "+ Ajouter un role" sous la derniere portee remet une portee
  retiree. Portees posees gardees dans l'etat (`portees`), montrees aussi par les pupitres.
- Role joue et role affiche (0.1.20, etape AB2, question 1 du 05/12, reponse de Fx : a). Le role JOUE par la piste
  (`partie`, ou `batterie` pour la Batterie ; barre orange sur sa portee et sur son nom en bas) se choisit dans
  l'en-tete, a droite du titre : le menu "joue" (Accords, Basse, Arpege, Melodie, Batterie ; sur un chef, un role sans
  portee y est grise). C'est le seul geste qui le change. Cliquer une portee ou son nom l'AFFICHE seulement (nom en
  clair, ses reglages dans le bandeau du bas), sur un chef comme sur un pupitre : on regle les autres parties depuis
  n'importe quelle instance (un pupitre renvoie au chef ce qu'on y change). Le double-clic sur un nom (0.1.19,
  provisoire) et le menu des roles du pupitre ne changent plus rien. Clic dans une case : on entend son accord et, sur un
  chef, elle devient la case du selecteur ; clic sur un chiffrage : la meme chose ; clic sur une tete de note : on
  l'entend seule.
- Pupitre (0.1.20, etape AB2, question 2 du 05/12 : a, avec la nuance de Fx) : la portee affichee est ouverte (au debut,
  celle du role qu'il joue), les autres portees du chef sont repliees en une ligne fine (26 points) avec leur nom, leur
  haut-parleur et un filet ; un clic sur une portee repliee l'ouvre (et replie l'autre) et montre ses reglages. Ni "x"
  ni "+".
- Curseurs a crans (retour 7) : tout reglage de 5 options au plus (mode, role, sons, duree, conduite des voix, sortie,
  chiffrage, notes communes, octaves et redemarrage de l'arpege) : toutes les options ecrites
  sous le curseur, la courante en clair, un clic sur une option la choisit, double-clic = defaut. Au-dela (accords,
  motif, gamme, jeux de basse, ordre et vitesse d'arpege, ambitus, phrase) : menus.
- (Avant BA3 ; depuis 0.1.36 : banque flottante, Presets sur la ligne Morceau, voir plus haut.) A droite (chef seulement), de la forme jusqu'au selecteur : la banque "Progressions" (0.1.13, retours 4 et 5 du 03/12,
  6 du 04/12). En haut, les 12 etiquettes de style (Pop rock, Jazz, Blues, Latin, Folk, Soul funk, Classique, Electro,
  Hip-hop, Reggae, Metal, Punk) : chacune est un poids `poids_...` (allumee = 100 %, un clic l'eteint, 0 %) ; plusieurs
  se melangent a parts egales ; aucune = tous les styles. Elles remplacent "Style" et "Un peu de" et classent la liste ;
  ce ne sont pas des portes. Puis la liste : les 500 progressions les plus communes du melange pour les reglages du
  chef (la liste du navigateur du moteur, etape U), une ligne chacune (rang, chiffrage en grand, part du style,
  etiquette de style et score, familles de fonctions en petit), avec au-dessus la recherche rapide (taper des accords,
  "ii V" : les progressions qui les jouent a la suite, le dernier pouvant etre le debut d'un chiffrage, ecriture
  classique ou moderne, majuscules comptees ; Echap vide) et le filtre par famille (garde dans l'etat). Le filtre par
  style d'avant n'a plus de menu : un etat qui le porte le montre ("Style Jazz seulement x", un clic l'enleve). En bas,
  Commune -> Rare (`rang`, mappable) et le de (tire une autre graine de 1 a 9999 ; la graine reste un parametre de
  l'hote, hors facade). Glisser Commune -> Rare remet la graine a 0. La ligne
  jouee est en orange ; jouee hors de la liste : "Jouee : hors de la liste (plus rare)". Un seul geste (retour 10) :
  clic = on entend la progression (0,6 s par accord) et elle est a l'essai ; reclic sur la meme ligne (ou Entree) = elle
  est gardee (accords enregistres, Commune -> Rare pose sur elle). Plus de bouton "Choisir" ni de double-clic a part.
- Notes MIDI entrantes (retour 11, volet 2) : une note jouee au clavier vers le plugin s'affiche sur la portee, en gris
  clair, au bout de la case jouee (la premiere a l'arret), le temps qu'elle sonne, sur la portee du role de la piste
  (la premiere portee a hauteurs pour une piste Batterie) ; orthographe simple dans l'armature. Elle n'est pas renvoyee en sortie.
- Ecoute au clic : un clic sur une tete de note fait entendre cette note seule ; un clic ailleurs dans une case (chef
  comme pupitre) fait entendre son accord. Une seconde, sur la sortie MIDI et dans l'Ecoute, a l'arret comme en
  lecture, memes voix, canaux et velocites que la lecture ; une note deja jouee par la lecture n'est ni rejouee ni
  coupee ; un nouveau clic arrete l'ecoute precedente.
- Selecteur (etape CC, 0.1.48, R7 de Fx) : deux rangees, 98 points, sous la partition. En haut "SUGGESTIONS" : sans
  case, une phrase dit quoi faire ; avec une case, "Case n · accords | notes de <voix> | frappes" et son etat, puis selon
  la voix affichee : Accords et Nappe, les accords suggeres par le moteur (5 cartes au plus, chiffrage, pourcentage,
  filet) ; Basse, Arpege, Melodie, Contrechant, les notes que la voix joue dans la case, du grave a l'aigu, ecrites comme
  la portee (octaves a la francaise, La3 = 440 Hz), clic : l'entendre seule, "+N" pour celles qui ne tiennent pas ;
  Batterie, ses frappes et leur nombre ("Charley ×8"), a lire. A droite : Duree de cet accord, Motif de cet accord, Ou
  taper, x. Dessous, "PALETTE D'ACCORDS" : les 7 accords du mode puis les emprunts ("+N"), chacun sous son intitule. Plus
  aucun panneau sur la partition : la case ouverte garde son contour. Ce qui suit decrit l'etat d'avant pour le reste
  (gestes, glisser, essayer, garder) :
- Selecteur d'accords (0.1.12, retour 8 du 04/12) : un bandeau sous la partition et la liste, toujours la sur un chef,
  a hauteur fixe (102 points : rien ne saute quand on choisit une case). Trois rangees. La premiere : "Case n" et ses
  suggestions (8 cartes au plus, chiffrage, pourcentage et filet de probabilite), puis l'etat de la case ("Libre : VII.
  Clic : essayer ; reclic : garder.") et "x" qui la lache. La deuxieme : les 7 accords du mode a place fixe (grises si
  le moteur ne peut pas les poser la), puis les emprunts (16 au plus, sur deux rangees). La troisieme : "Ou taper", la
  saisie d'un chiffrage. Sans case choisie : "Accords a glisser", la palette du mode et des emprunts ; un clic fait
  entendre l'accord et ne pose rien. Glisser un accord (suggestion, mode ou emprunt) sur une case de la partition le
  pose : on l'entend au depart, une carte suit la souris, la case visee prend un cadre clair, et au lacher l'accord y
  est garde et la case devient la case choisie ; un accord illisible : la case reste libre, le bandeau le dit. Le geste
  unique reste (retour 10) : clic = on entend l'accord, il est a l'essai (cadre clair) ; reclic = il est garde (fixe a
  la case, allume) ; clic sur l'accord garde = la case est liberee. Un chiffrage tape s'impose par Entree (lu dans
  l'ecriture affichee, l'autre en repli) ; Entree sans texte garde l'accord a l'essai ; Echap lache la case.
  Rafraichissement sans clignotement : a un changement de case, de gamme, de sons, de longueur, de tonique,
  d'emplacement ou de chiffrage, les boutons du mode et des emprunts restent en place (seul leur etat change, ils ne
  sont refaits que si leur liste change) et les suggestions d'avant restent affichees, attenuees et pas cliquables,
  jusqu'a l'arrivee des nouvelles (calculees hors du fil de l'interface).
- Reglages des roles : ceux du chef ; le pupitre en garde un miroir, ce qu'on y change part au chef (comme un geste
  d'automation) et revient sur toutes les instances, dernier geste gagnant (`synchroniserRoles`, 20 fois par seconde ; muets et
  redemarrage compris ; choix fait : l'automation se fait sur le chef).
- Texte (0.1.20, etape AB2, PALIER-5.md 3.3, question 7 a appliquee avant la reponse) : titres de zone en capitales
  Lexend Exa 12 (noms des roles en bas, titres du selecteur) ; libelles des reglages en minuscules, Hanken Grotesk 12,
  gris ; plus de capitales de 11 points dans la fenetre (les pads des parties gardent les leurs, a trancher dimanche).
  Valeurs des menus : la taille de `droz::ui` (13), 14 demanderait une PR `commun:`.
- Info-bulle sur chaque controle ; double-clic sur un curseur = valeur par defaut. Couleurs, polices et controles de
  `droz::ui` seulement (le curseur a crans, le de, le haut-parleur des portees et le casque sont composes dans le plugin avec ses couleurs et polices :
  proposition de les verser a `droz::ui`, PR `commun:` a faire).

## Emplacements et saisie accord par accord

- Forme du morceau (0.1.13, PALIER-4.md 6) : `forme` nomme les 8 emplacements (planForme du moteur : une partie
  distincte par emplacement, dans l'ordre de premiere apparition ; Couplet-refrain avec pont : Intro 1, Couplet 2,
  Refrain 3, Pont 4, Outro 5) et donne la suite des parties. La partie jouee (rang dans la suite) suit l'emplacement :
  un pad qui choisit un emplacement joue la prochaine partie qui l'utilise. Enchainer : pendant la derniere case du
  cycle joue, le chef passe a l'emplacement de la partie suivante et compose ; ses tables portent "au cycle" : le fil
  audio (chef et pupitres) les prend au retour du cycle et les commence a leur premiere case (la grille des cases a
  alors son origine a cette date ; un depart ou un saut la remet au debut du morceau). choix fait : une partie dure un
  tour de son cycle.
- Emplacements : le parametre `emplacement` choisit une case parmi 8. Chacune range les reglages du chef (tonique,
  gamme, style, surprise, graine, accords, sons, duree, motif, texture, rang, et depuis 0.0.11 les poids des
  styles : sept, douze depuis 0.1.1 ; un emplacement d'avant met les cinq nouveaux a 0), les cases saisies du cycle et la
  progression choisie (ses accords). Changer
  d'emplacement remet ces reglages (vus par l'hote comme des gestes) ; tourner un reglage le range dans
  l'emplacement courant ; un emplacement jamais visite prend une copie des reglages du moment. Lu 20 fois par seconde
  sur le fil de message, jamais sur le fil audio ; la nouvelle table entre a la mesure suivante.
- Cases du cycle : chacune est imposee (un chiffrage classique lu dans la gamme, "V7") ou libre (donnee par la
  progression choisie). Une case au-dela de la longueur du cycle est gardee et revient si le cycle s'allonge.
- Duree et motif par case (0.1.15, etape Y ; PALIER-4.md 4.6) : chaque case a deux champs, rangés avec elle (etat et
  emplacements, `d0` a `d7` et `m0` a `m7`) : "Duree de cet accord" (comme le cycle, 1/2, 1, 2, 4 mesures) et "Motif de
  cet accord" (comme le role, ou un motif de la liste), dans le bandeau du selecteur quand une case est ouverte ; une
  case qui differe porte un coin creux en haut a droite de son chiffrage. Les accords ne changent pas (la progression
  est composee comme avant). Si les durees different, la table se decoupe en cases d'une unite, la plus petite duree du
  cycle : un accord en occupe plusieurs (sa boite sur la partition les couvre toutes), son motif se lit depuis son
  debut, sur toute sa duree, et il n'est pas rejoue au passage d'une case a la suivante ; basse, arpege, melodie et
  batterie se calculent sur cette grille (une basse tenue tient tout l'accord). Au plus 64 cases : au-dela (des
  demi-mesures et des accords de 4 mesures, total impair qui fait jouer le cycle deux fois), la composition est refusee
  avec un message et la table d'avant reste. Un etat d'avant 0.1.15 : tout "comme le cycle", "comme le role".
- Notes imposees (0.1.17, etape Z ; PALIER-4.md 4.7 volet 3 ; regle `voix-note-imposee`) : sur un chef, une tete de
  note de la portee Accords (les trois voix du haut) se glisse vers le haut ou le bas ; elle s'aimante sur le son de
  son accord le plus proche (on l'entend en passant, son nom s'ecrit a cote). Au lacher, la note est imposee a cette
  voix de cette case du cycle : le chef recompose, la conduite des voix se refait autour (seules les dispositions qui la
  portent restent candidates ; memes regles et meme cout pour le reste), a chaque passage de la case. Impossible (la
  basse, pas un son de l'accord, hors tessiture, aucune disposition sans croisement) : rien ne change et un message dit
  pourquoi, sous les chiffrages. Une note imposee est cerclee d'orange ; double-clic dessus : elle se libere ; "Annuler
  la note" (au pied de la page) revient au changement d'avant (32 au plus, vide a un changement
  d'emplacement ou d'etat). Rangement par case avec l'accord sur lequel elle a ete posee (etat et emplacements, `n0` a
  `n7` et `ns0` a `ns7`) : un autre accord a cette case la laisse dormir (pas jouee, gardee), l'accord rendu la rend.
  Devenue impossible (un autre reglage), le chef compose sans les notes imposees et le pied le dit. Un pupitre n'impose
  rien (la portee Accords ne se glisse que sur un chef). Etat d'avant 0.1.17 : aucune note imposee.
- Progression choisie (0.0.10 ; DECISIONS.md, reponse 8) : son identite est la suite de ses accords. Elle est
  enregistree dans l'etat (enfant CHOIX) et dans chaque emplacement, et la recette les ecrit tous comme cases. Elle vaut
  pour ses reglages (gamme, poids des styles, sons, longueur, cases fixees, rang, graine) : l'un d'eux bouge, et le chef en
  choisit une autre au rang (dans la liste des cases fixees), qu'il enregistre. Fixer une case a l'accord qu'elle joue
  deja ne change rien d'autre. Un etat d'avant 0.0.10 redonne sa progression : le chef la recalcule une fois avec
  surprise, graine et le profil de son reglage "style" d'alors, puis l'enregistre par ses accords. Un etat 0.0.10 garde
  sa progression (ses accords) ; ses poids viennent de son ancien style. Sans liste (catalogue refuse : trop de
  combinaisons), le generateur au style mesure, avec la graine ; depuis 0.0.11 tous les styles ont une table et la
  liste se calcule dans tous les cas essayes.
- Suggestions (moteur, `compost::suggestions`) : pour une case, les accords de la gamme et les emprunts qu'on peut y
  poser, classes par probabilite dans le style, avec leur contenu d'information ; memes modele et contraintes que le
  generateur ; le selecteur d'accords les affiche en tete.

## Cas limites

- Reglage tourne vite ou automatise : une composition a la fois, la derniere demande gagne ; les reglages sont lus
  deux fois a 5 ms d'ecart avant de composer (un preset qui change tout ne donne pas un melange). Jamais de calcul
  sur le fil audio. Pire composition mesuree : environ 300 ms (8 accords, quatre sons).
- Micro-tonalite (etape BH) : la sortie accordee se fait en fin de bloc, dans un tampon reserve, sans allocation ni
  verrou (tables fixes de 64 notes). MPE : 15 canaux membres ; une 16e note tenue vole le canal de la plus ancienne (note
  coupee) ; note-off retrouve par canal et hauteur d'origine. Changement d'accordage ou de sortie, contournement, retour
  au tempere : ce qui sonne accorde s'arrete sur son canal de sortie et les molettes reviennent au centre. Etat d'avant
  0.1.44 : Tempere, MPE (rien ne change). Recette avec un accordage inconnu : refusee, le message nomme les connus.
- OSC (etape BG) : rien dans processBlock que des copies de taille fixe dans une file sans verrou (4095 evenements) ; un
  fil a part fait les paquets et les envoie a leur date ; file pleine : evenement perdu et compte. Adresse injoignable ou
  logiciel ferme : UDP, rien ne casse ni n'attend (la resolution d'un nom se fait sur le fil d'envoi). Export hors temps
  reel : aucun envoi. Etat d'avant 0.1.42 : coupe, adresse par defaut. Saut, boucle : le temps en cours repart au debut
  du bloc ; mesure et temps depuis le debut de la derniere mesure de l'hote s'il le donne. Messages envoyes par date
  croissante (dates d'un bloc jamais avant celles du bloc d'avant). Coupee en lecture : fin des notes allumees et arret
  partent ; allumee en lecture : depart puis accord en cours ; reprise sur place : l'accord n'est pas redit. Adresse en
  IPv4 (nom resolu au changement, puis toutes les 2 s s'il manque ; IPv6 refusee) ; introuvable : la ligne d'etat le
  dit. Pas de compensation de latence (comme le port MIDI).
- Preset (etape BF) : un preset d'une version d'avant se relit par la lecture tolerante de l'etat (conversions, reglage
  absent = son defaut) ; un reglage inconnu (version d'apres) est ignore ; un fichier qui n'est pas un preset, ou d'une
  portee inconnue, est refuse sans rien changer (et n'apparait pas dans la liste) ; plus de 4 Mo : ignore. Tous les roles
  sur un pupitre : refuse, nomme (le morceau vit dans le chef). Ecriture a cote puis a la place (jamais a moitie ecrit) ;
  nom vide ou deja pris : refus nomme ; point de tete retire, noms reserves de Windows (CON, NUL...) prefixes de "_".
  Un preset de role ecrit chaque choix aussi par son texte (une liste reordonnee plus tard le retrouve). Rappeler "tous
  les roles" passe par la lecture de l'etat : pas un geste pour l'hote (une automation armee peut l'enregistrer comme un
  saut), l'annulation des retouches et des notes est effacee. Rien dans processBlock ni sur le reseau.
- Composition impossible : pentatonique majeure ou mineure, triades, cycle impair (deux triades seulement, deux
  accords voisins doivent differer). La table d'avant reste ; sans table d'avant, rien a jouer (choix fait,
  `paliers/PALIER-2.md`).
- Langue de l'hote a virgule decimale : sans effet (lecture des nombres en "C" sur le fil du chef et au chargement
  de la base).
- Etat : `version_etat` 3 (cases saisies et 8 emplacements, en plus des parametres). Etat 2 : cases libres,
  emplacements vides. Etat 0.0.x : role Arpege ou Melodie devient Accords ; un reglage absent de l'etat prend sa
  valeur par defaut. Etat illisible : reglages courants gardes ; valeur d'emplacement hors bornes ou non finie :
  bornee ; chiffrage illisible : le chef garde la table d'avant et le dit. Les reglages et les cases suffisent a
  refaire la meme composition (meme graine, meme base) : aucune note n'est sauvee.
- Etat 6 (0.1.0 a 0.1.2) : `partie` prend la valeur de `role` ; les reglages des roles prennent leur defaut, la basse
  "Suivre le motif" : un Set 0.1.x rouvert sonne pareil (test : memes notes aux memes echantillons). Etat 7 depuis 0.1.3.
- Etat 7 sans les reglages de la melodie (0.1.3, 0.1.4) : ils prennent leur defaut, dans les parametres comme dans les
  emplacements, sans changer de version d'etat ; une piste Accords, Basse ou Arpege sonne pareil (test). Une piste
  qui etait en Melodie (muette jusqu'a 0.1.4) joue maintenant la melodie.
- Melodie impossible (mesure de l'hote plus courte que deux noires avec deux accords par mesure, ou refus du moteur) :
  elle se tait, le pied de la fenetre le dit ; accords, basse et arpege jouent.
- Ancien device Max for Live (Role sur le parametre 2, `role`) : `role` recopie dans `partie` (minuterie, 20 fois par
  seconde) ; le device regenere regle `partie` (parametre 33, valeur k / 3).
- Mesure de l'hote qui change : les lignes, en cases, suivent tout de suite la nouvelle duree de case ; le chef les
  recalcule sur la nouvelle grille (nombre de temps de la marchante). Mesure qui n'est pas un nombre entier de noires
  (7/8) : le moteur compte 4 temps, remis a l'echelle de la case de 3,5 noires.
- Automation de `role` (Set 0.1.x) : le fil audio la suit des le bloc suivant, aussi a l'export hors temps reel ; la
  minuterie recopie ensuite dans `partie`.
- Chiffrage saisi illisible dans la gamme : refuse a la saisie. Changer de gamme ensuite peut rendre un chiffrage
  hors du vocabulaire : le chef garde la table d'avant et affiche le message.
- Emplacement change pendant la lecture : nouvelle table a la mesure suivante, comme un reglage.
- Emplacement automatise et rendu hors ligne : lu 20 fois par seconde sur le fil de message, pas a l'echantillon ; un
  export plus rapide que le temps reel peut sauter un changement (comme les autres reglages du chef).
- Transport arrete, boucle, saut : note-off de tout ce qui sonne. Contournement : note-off de tout ; un chef
  contourne continue de diffuser sa table aux pupitres (seule sa propre sortie se tait).
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons : memes notes aux memes echantillons quelle que soit la taille de
  bloc (verifie a 32, 441 et 512).
- Mesure de l'hote : 2/4, 3/4, 4/4, 6/8... : une case par mesure de l'hote (4/4 si l'hote ne la donne pas). La
  signature compte aussi (etape AL) : un passage de 3/4 a 6/8 recompose sur l'autre grille et l'autre patron. Le cycle
  est compte depuis le debut du morceau avec la mesure courante : un changement de mesure en cours de morceau coupe
  tout et recale le cycle comme si toute la piste etait dans la nouvelle mesure (choix fait).
- Role a l'ouverture d'un Set (0.10.0) : le device Max renvoie son menu Role une seconde apres le chargement ; il repare un etat
  range sans son role (Nappe et Contrechant jouaient la Basse). Un role choisi dans la fenetre de Compost est garde (`role_fenetre`
  dans l'etat) : ce rappel est ecarte dans les 10 s qui suivent le dernier chargement, tant que rien n'a joue, puis le dernier
  geste gagne. Un Set d'avant la 0.10.0 ne le note pas : le menu du device y gagne.
- Lecture lancee avant la premiere composition : silence jusqu'a la mesure qui suit l'arrivee de la table.
- Suite des FX (etape DB) : pas de coupure dans une partie d'une seule mesure (elle n'aurait rien joue), ni en Boucle ou
  entre deux parties egales (aucune partie plus forte ne suit) ; l'echo joue aussi sur la derniere partie ; le balayage
  de 8 mesures ne joue pas dans une partie de moins de 16 mesures (dans le plugin une partie est un cycle : il faut 16
  mesures de cycle, par exemple 4 accords de 4 mesures) ; en boucle, la relance discrete le remplace (0.10.0) ; la coupure vaut meme FX muets ; une note tenue qui entre dans la mesure
  coupee s'arrete a son debut ; a l'arret ou au saut, rien ne reste pendu. Toutes options allumees, jeu Plein, partie de
  32 mesures : 131 frappes et 10 rampes au plus (la table en garde 512 et 16).
- Aucun chef dans le processus : un pupitre coupe ce qui sonne, se tait et l'affiche ("AUCUN chef vu").
- Plusieurs chefs : les pupitres suivent le premier declare (le pied l'affiche) ; s'il part ou passe pupitre, le
  suivant prend le relais en quelques dizaines de ms, sa table entre a la mesure suivante.

## Qualite attendue

Latence nulle, charge audio negligeable (une copie de table d'environ 1 ko au plus par bloc). Aucune allocation ni
verrou bloquant dans `processBlock`. Meme reglages, meme graine, meme base : meme table, quels que soient l'hote, la
langue ou la taille de bloc. La liste des progressions se calcule dans le fil du chef (jusqu'a 0,5 s), jamais sur le
fil audio ni sur celui de l'interface.

## Comment on verifie

Temoins musicaux (`moteur/tests/temoins.cpp`, `compost_moteur_temoins`, chaine 9, etape DT) : les 173 recettes du depot
redonnent, note a note, ce que garde `recettes/temoins/` (grilles, accords, notes de chaque role, courbe des FX,
empreinte des notes de chaque piste exportee ; pas le pitch bend, les messages de controle ni l'accordage). Un
changement de musique du moteur fait echouer la PR, celles d'Orbiter et de Cosmogony comprises, tant que les temoins ne
sont pas refaits expres (`recettes/LISEZMOI.md`).

Automatique (`tests/routage_tests.cpp`, `compost_routage`) : base embarquee = base du disque ; table du chef = ce que
donne la vraie ligne de commande pour la meme recette (six jeux de reglages) ; 700 combinaisons de mode, sons,
longueur et duree d'accord (refus attendus seulement la ou le moteur ne peut rien) ; refus qui garde la table d'avant ;
langue francaise ; aucune allocation dans `processBlock` pendant que de nouvelles tables arrivent ; conversion de
l'etat 0.0.x ; lecture : chaque case joue les voix du role dans la table, notes communes tenues, evenements aux
seuls debuts de case, aucune note pendue ni doublee, memes notes a 32, 441 et 512 echantillons, depart a la mesure k,
depart en cours de mesure, 3/4, deux accords par mesure, saut, arret, contournement, role et sortie changes en
lecture, graine changee en lecture (nouvelle table a la mesure suivante) ; pupitre qui joue la basse du chef et suit
sa graine, pupitre sans chef, deux chefs ; clips de la basse et des accords, nommes en ASCII ; suggestions = celles
du moteur ; case imposee jouee, cases libres qui suivent la graine, case liberee = table d'avant ; emplacements
ranges, rappeles, sauves et relus ; etat 2 et etat hostile ; selecteur : accords du mode, emprunts lisibles, hors du
mode, sans doublon, pour toutes les gammes, imposes ils se composent (ionien, eolien et dorien), suggestions ecrites
comme les accords du mode ; editeur ouvert, suggestions recues hors du fil de l'interface, editeur detruit en plein
calcul ; 0.0.3 : menu des gammes (chaque mode une fois, ordre de Fx), chiffrage moderne (aller-retour pour tous les
accords du mode de toutes les gammes, saisie tapee), notes communes rejouees (lecture et clip), case liberee en
recliquant (meme grisee, ou tapee hors des listes) ; 0.0.4 : orthographe de la table = celle de la ligne de commande,
chaque note dessinee redonne la note jouee (20 reglages : 5 modes, 4 toniques, sons et longueurs), pas des lignes des
deux cles, armature, secondes decalees, colonnes d'alterations, selecteur sous le cycle sans recouvrement a la taille
par defaut et a la taille minimale, tout le selecteur visible a la taille par defaut, cadre rendu a la fermeture,
taille de fenetre gardee et agrandie depuis celle du 0.0.3 ; etape N : `partie` 33e reglage (valeurs k / 3), `role` et
`partie` qui se suivent, etat 0.1.0 rouvert (Basse, Accords) = memes notes, lignes de la table = recette avec `roles`
(4/4), registre et cibles de la marchante, grille de l'hote (3/4, deux mesures par accord), tous les jeux et ordres,
arpege le plus dense (768 notes), chef Accords et pupitres Basse et Arpege a l'echantillon, memes notes a 32 et 512
echantillons, aucune allocation, changements de jeu, d'ordre, de vitesse et de graine en lecture puis arret sans note
pendue, depart en cours de note, ligne de basse dans "les quatre voix", clips par role ; etape P : reglages de la
melodie (defauts du moteur, emplacements, `partie` reste le 33e), melodie de la table dans le registre et l'ambitus,
triee, orthographiee, = recette avec `roles.melodie` et basse marchante posee (ligne de commande), trois densites x
quatre phrases x trois durees d'accord x trois mesures de l'hote, phrases comptees en mesures de l'hote a deux mesures
par accord, portee de la melodie (hauteurs ecrites justes, mi majeur sans alteration ajoutee), etat 0.1.3 rouvert
(Accords, Arpege) = memes notes, chef et pupitres Basse et Melodie a l'echantillon, memes notes a 32 et 512
echantillons, aucune allocation, densite, ambitus, phrase, ornements, graine et longueur du cycle changes en lecture
puis arret sans note pendue, depart au milieu d'une note, interface d'une piste Melodie ouverte et rouverte (taille
minimale et par defaut), partie passee de Arpege a Melodie en lecture. Moteur (`compost_moteur`), melodie (etape O, test
`melodie`) : sur une soixantaine de recettes (trois densites, 4/4, 3/4, 2/4, deux accords par mesure, avec et sans
basse), chaque note porte une regle, aucune note de temps fort hors de l'accord sauf appoggiature, chaque note
etrangere est une note de passage, une broderie ou un retard bien forme, aucun chromatisme, ambitus et registre
tenus, rien au-dela de l'octave, retour apres un saut, fin de section longue et sur la tonique (demi-cadence sur V),
meme graine meme melodie, reprise aa' du rythme et du squelette, quintes et octaves basse contre melodie comptees
(licence en fusion), piste MIDI canal 4 et partie P4. Suite du moteur : suggestions egales a
l'enumeration exacte des progressions, frequences du generateur sur 3000 graines, contraintes, refus, cout ;
orthographe du dessin = notes et armature du MusicXML de reference, pour les cinq recettes du depot ; catalogue
egal au tri de l'enumeration complete (4 cases en triades, en boucle et jouee une fois), meme demande meme liste,
tirage dans la queue hors de la liste, temps de 8 cases en quatre sons a K = 500 sous 2 secondes ; rang (0.0.10) :
sans tirage le segment qui contient la position, avec tirage toujours dans la fenetre (300 tirages, queue comprise).
Plugin, 0.0.10 : un etat 0.0.9 (et un emplacement 0.0.9, cycle libre) redonne la meme progression ; relu en 0.0.10,
la meme ; surprise muet ; graine 0 = la progression du curseur ; Nouvelle dans la fenetre du rang (24 tirages, queue
pres du bout Rare) ; meme rang et meme graine, meme progression ; fixer une case a l'accord joue ne change rien ;
jazz en quatre sons sur 8 cases compose sans liste ; liste = catalogue du moteur, ligne jouee reperee, ligne choisie
jouee et curseur pose sur elle, une progression par emplacement, rendue par l'etat, case fixee respectee ; ecoute
d'une ligne : quatre accords a 0,6 s, rien ne pend, aucune allocation.

Tests de chaque etape, de W (0.1.11) a BH (0.1.44) : `VERIFICATIONS.md` (deplace le 09/12, etape CA).

Etape CC (0.1.48, `etapeCC`) : le menu de la Basse regle `basse_jeu` ; la tete du selecteur montre accords, notes ou frappes
selon la voix affichee. Les roues et leur panneau sont remplaces par la ligne et le bandeau de chaque voix (etape DG).

Etape CD (0.1.49, `etapeCD`) : cadenas (la basse verrouillee garde jeu, approche et muet sur 12 poses, les accords
changent 10 fois ; etat ; pas dans un preset "tous") ; "(modifié)" (un reglage propre, pas un autre motif ; par partie ;
jamais sur un pupitre) ; sous-preset de voix sauve, numerote, rappele tel quel, le titre garde son nom ; parties
ajoutees et supprimees, forme "(modifié)", sous-preset de forme et etat (allers-retours), jamais moins d'une partie,
rien sur la Boucle ; etat d'avant CD et etat abime ; page Motifs dans l'ordre de l'echelle (21 pas, du premier au
dernier motif) et son etat ; interface : 7 cadenas sans toucher les menus, case vide grisee puis active, sous-presets
listes, bouton "±" a droite des cases ; pupitre sans cadenas. Test XM adapte (page hors plage : Libre).

Dans Live, a l'etape 6 du palier 2 : deux pistes (chef Accords, pupitre Basse), graine mappee, Set rouvert.

Etape DB (0.1.51, `etapeDB`, tests moteur "fx DB" et `compost_moteur_fx_suite_mesures`) : options coupees = aucune
frappe 42 a 45, aucune coupure, frappes 36 a 41 et courbe identiques ; chaque option a sa place sur les 11 formes
(`recettes/ecoute/mesures-db.md`) ; recette `roles.fx` (lue, export, rapport) ; deterministe ; temoins des 165 recettes
d'avant inchanges, 8 nouveaux (`ecoute/db-fx/`). Plugin : quatre reglages en fin de liste (118e a 121e), Coupe par
defaut, suivis par les pupitres, hors emplacements, sauves et relus, absents d'un etat d'avant = coupes ; table (mesure
coupee sans role ton, batterie intacte, frappes 42 et 43 a leur place, boucle sans coupure, descente avec l'impact,
balayage a partir de 16 mesures) ; lecture (canaux 1 a 6 muets dans la mesure coupee, batterie identique, frappe 43
tenue, memes notes hors coupure, blocs de 512 et de 97, aucune note pendue, aucune allocation) ; pupitre Accords qui se
tait avec le chef ; banque (reggae, hip-hop, trap, ambient) ; interface (six controles du panneau visibles, info-bulle,
double-clic, sans recouvrement) ; captures `docs/captures-db/`.

Etape CF (0.1.50, `etapeCF`, tests moteur "fx" et `compost_moteur_fx_mesures`) : passages lus sur l'energie ; forme
electro (4 montees, 2 retombees, 4 impacts) ; impact au premier temps de chaque drop, coup inverse qui finit dessus,
partie Montee entiere, montee bornee a sa partie ; courbe a 0 hors montee, au sommet juste avant le drop, 0 sur
l'impact, qui retombe au break ; Plein (roulement 4 / 8 / 16 / 32 par quart, force qui monte, montee tenue, crash de
bruit) ; Discret (inverses et impacts seuls, sans courbe) ; Boucle seule ; fin du morceau ; recette `roles.fx` (lue,
refusee hors bornes, export canal 8 notes et CC, rapport, cc 0 sans courbe) ; deterministe. Plugin : cinq reglages en fin
de liste (fx au 113e), suivis, hors emplacements, etat (et etat d'avant : muets, sans portee), quatre roles exclusifs,
table calee sur les voisines, canal 8 seul et CC 74 qui monte, blocs de 512 et 97, aucune note pendue, courbe a 0 a
l'arret, aucune allocation, Tous les roles et muet, clip (frappes et courbe), portee sous la batterie sans chevauchement,
device Max. Mesures (toutes les formes de la base) : `recettes/ecoute/mesures-cf.md`. Ecoute :
`recettes/ecoute/mp3/cf-fx-transitions.mp3`.

Etape CE2 (0.1.46, `etapeCE2`, test moteur `compost_repertoire` ; chiffres a 45 presets, les memes controles passent sur
61 depuis la 0.1.56) : 45 presets principaux embarques, 15 esthetiques
(trois au moins chacune), crans 1 a 45 par tempo croissant, identifiants uniques, 5 familles ; chacun se pose sur un chef
(reglages gouvernes, poids, muets, forme, grille relue) ; salsa avec le patron bossa et la batterie jouee ; psytrance,
Goa et dark psy en mineur+ ; garde dans l'etat (identifiant inconnu : aucun ; un preset d'usine l'efface) ; refuse sur un
pupitre ; grand menu (5 colonnes, 45 articles, le pose coche) ; le curseur pose le preset du cran ; titre au centre, sans
toucher au nom du preset de l'utilisateur ; pupitre : ses presets seuls. Mesure : 45 / 45 poses ; entre deux crans voisins (44 paires),
le style change 39 fois, la forme 40, le motif d'accords 43. Ecoute : `recettes/ecoute/mp3/ce2-banque-principale.mp3`.

Etape EA (0.11.0) : `etapeEA` : page symetrique, spores (choisir, remettre, Clip).
Etape DG (0.9.0) : `etapeDG`, `etapeDB`, `etapeBA2`, `etapeCB` : les huit lignes visibles et leurs reglages dans la ligne
(toutes tailles, mode Assigner compris), zoom en largeur seule, menu du titre, preset par voix, double-clic (voix seule, et
une voix repliee qui ne se referme pas), defaut des listes, nom propose par Sauver.

Set pret a jouer (demande de Fx du 31/12/2026) : installer Compost pose aussi, dans la User Library de Live, le device
`Compost.amxd` et le Template `Compost 8 voix` : huit pistes, une par role, device puis Humus, preset Psytrance pose, 145 BPM.
La piste Batterie est le chef. Retour C « Queues Canopée » : délai et réverbe seuls, départs fermés. Sans Humus, sans Max for Live ou avant Live 12.4, ce Set ne joue pas ; le plugin, lui, marche.

Mapper dans Live (demande de Fx du 31/12/2026, 0.14.0) : Live ne voit pas les reglages d'un plugin heberge dans un device Max.
La face de `Compost.amxd` porte donc huit potards, Macro 1 a Macro 8, dans les deux sens avec les macros de Compost, chacun avec
le nom de ce qu'il pilote. Ils se mappent (MIDI Map, Key Map, Macro d'un rack, LFO) et s'automatisent. Un Set d'avant s'ouvre sans
qu'aucun reglage ne bouge : au chargement, le plugin fait foi.

## Hors perimetre

Interface definitive (vues geometriques et bande de tension : palier 4), ecoute d'un accord au survol, bibliotheque de presets par style, styles hors ChoCo (Chordonomicon), nuances, batterie (palier 3), melodie, plusieurs sections, ecriture de clips dans le
Set, repli par memoire partagee entre processus.

## Questions ouvertes

Variantes par genre (02/01/2027), a juger par Fx dans Live :
- SUPPOSE : un motif et son son se choisissent ensemble, pas dans deux menus.
- SUPPOSE : trois a cinq choix par voix et par genre suffisent avant de passer au genre suivant.
- SUPPOSE : les phrases ecrites sont des figures typiques tirees de sources sur le genre, pas des morceaux releves.

Tri du 08/12/2026 (`paliers/CHAINE-7.md`, reponse a de Fx) : les SUPPOSE notes etape apres etape depuis la 0.0.3 (une
soixantaine, jamais relus) sont ranges en trois. Restent ici les vrais choix (son, usage), chacun pose a Fx dans sa
boucle, option actuelle en premier ; les reglages fins sans enjeu passent dans "Choix faits" (section suivante) ; ceux que
des decisions ou des etapes suivantes ont remplaces sont retires (leur histoire est dans NOTES.md, les JOURNAL-* et
DECISIONS.md).

1. Glissade du pitch bend de la melodie (AM) : tranchee par Fx le 16/12 : b) reglable, par un curseur aimante aux
   valeurs rythmiques. Actuel : fixe, une double croche ; a faire en chaine 9 (G2).
2. Retour du ducking (AK) : tranchee par Fx le 16/12 : b) reglable, plus fin, a la double croche pour les rolling
   basses. Actuel : fixe, une croche ; a faire en chaine 9 (G3).
3. Rythme harmonique par defaut (AD) : tranchee, a) Style (reponse 3 a de Fx du 05/12, defaut depuis la 0.1.22).
4. Nappe et Contrechant sur une instance neuve (AN, AO) : a) poses et sonores (actuel : en "Tous les roles", canaux 5 et
   6) ; b) poses mais muets ; c) retires (a ajouter par "+ Ajouter une voix").
5. Controleur et macros (BA1, regle `assigner`) : tranchee par Fx le 16/12 : les deux (a en place, b a faire en
   chaine 9, G4). a) le controleur se relie aux macros dans Live (MIDI Map sur Macro 1 a
   8 ; actuel) ; b) apprentissage MIDI dans le plugin (il lit les CC de son entree : piste armee ou en monitoring).
6. Relacher S (solo, BA2) : tranchee par Fx le 16/12 : b (a faire en chaine 9, G5). a) toutes les voix posees rejouent (actuel) ; b) on revient aux muets d'avant le solo.
7. Couleur du Contrechant (BA2) : tranchee par Fx le 16/12 : b (chaine 9, G6). a) lavande, deja dans droz::ui (actuel) ; b) ajouter "sable" a droz::ui (PR `commun:`).
8. Fond Papier de la partition (BA2, ecart a la charte "fond presque noir") : a) le garder dans Compost (actuel) ; b) le
   verser a droz::ui (paire papier / encre, PR `commun:`) ; c) le retirer.
9. Titre de l'en-tete (BA1) : perimee depuis CE2 (0.1.46 : le titre au centre est le bouton de la banque
   principale). a) logo et COMPOST au centre (charte, `drawHeader` ; actuel) ; b) COMPOST a gauche comme la
   maquette (evolution de `drawHeader`, PR `commun:`).

10. Styles de la banque sur une instance neuve (BA3 ; annotation "tous allumes par defaut") : tranchee par Fx le
   16/12 : b (a faire en chaine 9, G8). a) Pop rock seul allume
   (actuel : le son d'une instance neuve ne change pas) ; b) tous allumes (le dé et le classement melangent les douze).
11. Grille texte et cases libres (BB) : tombe avec le retrait du champ Grille (Fx, 16/12 ; chaine 9, G1). Etait : a) la grille montre les accords joues, tires compris, et la poser
   impose chaque accord ecrit (actuel ; "?" pour garder une case libre) ; b) la grille montre "?" pour les cases libres
   (on la relit telle quelle sans rien imposer, mais on ne voit plus l'accord tire).
12. Grille texte, une mesure de 3 ou 4 accords (BB) : tombe avec le retrait du champ Grille (G1). Etait : a) refusee dans le plugin (la case la plus courte dure
   une demi-mesure) et dans une recette a deux cases par mesure (actuel) ; b) cases d'un temps (Duree 1/4, a ajouter).

13. Application autonome (BC) : tranchee par Fx le 30/12 : a (on garde Compost.exe). a) une application JUCE propre a Compost, la meme fenetre plus une barre de
   transport, sans le format Standalone de JUCE (actuel : il demanderait de changer `DROZ_FORMATS` pour tous les
   plugins) ; b) le format Standalone de JUCE (PR `commun:`, fenetre d'options de JUCE, pas de transport). Pose dans la
   boucle.
14. Recette ouverte dans l'application (BD) : SUPPOSE : a) seule la premiere section devient le cycle, le reste est nomme
   (actuel : le chef joue un cycle, la forme vit sur la ligne Parties) ; b) chaque section devient une partie de la forme
   (emplacements A, B, C...). A trancher avec l'etape BE.

15. Retouches faites dans Live (BE) : SUPPOSE : a) relire un clip glisse sur la fenetre du chef (actuel) ; la capture
   d'un tour sur l'entree MIDI d'un pupitre reste a faire ; b) les deux. Un clip sans nom de role ni canaux de la table
   va aux Accords (SUPPOSE ; autre choix : le role de la portee seule). Une ligne retouchee joue telle quelle, sans
   swing ni nuance de la courbe de tension (SUPPOSE : ce qu'on a joue dans Live fait foi).

16. Presets (BF) : SUPPOSE : a) les douze presets d'usine tels qu'ecrits (tonalite, mode, motif, jeu de basse, patron et
   densite par style, `src/Presets.cpp`), a reprendre a l'oreille ; b) Fx donne les siens. Le mot "Preset" sert deja au
   curseur de la ligne Morceau (un cran par progression, annotation de Fx) : SUPPOSE : a) l'en-tete dit "Preset" (les
   jeux de reglages), le curseur garde "Presets" ; b) le curseur devient "Grilles". Les presets d'usine sont dans un
   sous-menu (12 articles) ; un preset ne s'efface pas depuis le menu (le dossier s'ouvre : on y jette le fichier).

17. OSC (BG) : SUPPOSE : a) adresses `/compost/...` en francais sans accent, un paquet par message, mesures comptees
   depuis le debut du morceau de l'hote, sans compensation de latence ; b) un prefixe reglable par instance (deux Compost
   vers le meme logiciel) et des bundles dates. Pas de reception OSC (piloter Compost depuis le VJ) : a demander si utile.

18. Micro-tonalite (BH) : SUPPOSE : a) accordage par degre sur la tonique de la partie, trois accordages (19, 31 pas,
   juste a 5 limites, gamme asymetrique), sortie MPE par defaut, clip glisse tempere ; b) aussi une juste intonation
   "adaptative" (chaque accord juste sur sa fondamentale : plus de quinte courte au ii, mais des notes communes qui
   bougent), des accordages de la base de Fx (fichiers Scala), ou le clip avec ses molettes MPE. Composer vraiment en
   19 ou 31 pas (tierces neutres, septiemes naturelles) demande un systeme a lui (format 2 : une alteration de 2 pas) :
   chaine 8 si Fx le veut.

19. Banque principale (CE1, CE2, R4) : tranchee par Fx le 09/12 (45 presets, crans par tempo, bossa pour la salsa,
   mineur+ pour psytrance et Goa, repertoire dans `recettes/banque/`) ; dans le plugin depuis 0.1.46. SUPPOSE (CE2) :
   a) un preset principal pose aussi la forme et la grille, et vide les autres parties (elles reprennent le preset) ;
   b) les 23 presets ajoutes en CE2 (liens I `claude-ce2` : tonalites, grilles, tempos sans source) a juger a l'oreille ;
   c) le blues en 7 accords, sans le IV de la mesure 2 (cycle de 8 cases au plus) ; d) afrobeat avec la batterie funk,
   ska avec la batterie rock simple (aucun patron propre dans la base).

20. FX / Transitions (CF, R1) : SUPPOSE : a) passages lus sur l'energie des profils des parties (seuil 0,1), frappes 36
   a 41 pour un Drum Rack d'effets, CC 74 par defaut, Transitions par defaut, couleur grise ; b) a regler a l'oreille.
   Suite des FX (DB, 0.1.51) : SUPPOSE : c) echo, coupure, descente de 808 et balayage sont des options coupees par
   defaut, chacune une frappe sur son pad (42 a 45) : c'est le Drum Rack qui fait le son (delai, souffle, 808, bruit
   filtre), Compost ne pose pas d'envoi de delai ; d) la coupure fait taire tous les roles sauf la batterie, une mesure,
   meme si la voix FX est muette ; e) l'echo tombe sur le 3e temps de la derniere mesure de chaque partie ; f) le
   balayage demande une partie de 16 mesures : dans le plugin, ou une partie est un cycle de 4 a 8 mesures le plus
   souvent, il ne joue que si le cycle fait 16 mesures (tranche par Fx le 31/12 : montee ou balayage discret en boucle, 0.10.0) ; g) les presets de la
   banque dont le champ `fx` decrit une de ces idees allument l'option (liens I `claude-db`, a juger a l'oreille) ; les
   forces (100, 100, 110, 90) a regler a l'oreille. Sur une instance neuve, les FX sont poses et sonores en "Tous les roles" comme la nappe et le contrechant
   (question 4). Pas de partie MusicXML ni de retouche glissee pour les FX (un clip FX glisse sur le chef est ecarte).
   La partie jouee prend l'energie de son reglage, ses voisines celle de leur profil (SUPPOSE). Ni swing ni groove sur
   les FX (le roulement reste droit). Forme enchainee, meme partie deux fois de suite (refrain, refrain), Instantane et
   "Tous les roles" : les FX de la seconde changent a son entree (une coupure si les FX jouent).

A verifier (pas une question) : le partage d'etat entre instances, verifie dans Live 12.4.16 sous Windows le 01/12, l'est
aussi sur Mac (les tests Compost plantent sous Mac depuis le 07/12, "Bus error" : chantier a ouvrir).

## Choix faits (reglages fins, a reprendre seulement si l'oreille ou l'usage le demande)

- Partition (BA2) : pas de liaisons ni de silences graves (la place dit le silence) ; valeur ecrite = ecart jusqu'a
  l'attaque suivante jusqu'a une noire, sinon la duree qui sonne ; ligature par noire (en 6/8 aussi) ; une seconde a
  hampe en bas garde sa tete decalee a droite ; sur papier, les boutons x, S et "+" gardent leur dessin sombre ; S passe
  par les muets (pas de nouveau reglage, suivi par les pupitres).
- Panneaux (BA3) : noms longs des menus de voix termines par "..." sans table d'abreviations ("Fond.-quinte") ; Presets
  indexe toute la banque (pas les lignes filtrees) ; la banque ne se garde pas ouverte dans l'etat ; la palette garde sa
  seconde rangee (emprunts) meme vide.
- En-tete (BA1) : Croches, Groove et Critique dans les Preferences ; repli des macros non garde dans l'etat.
- Contrechant (AO) : trois jeux, Complementaire par defaut ; Reponse apres le premier temps d'une note de melodie d'au
  moins deux temps ; Dessous une octave sous la mediane de la melodie, Dessus une quinte au-dessus (18 demi-tons) ;
  Contraire 60 % ; forces 74 et 66 ; reglages communs a toutes les parties ; pas de CC ni de partie MusicXML.
- Nappe (AN) : motifs Tenue, Par accord, Par mesure ; respiration d'une triple croche ; force 72 ; registre Autour 43 a 88,
  Au-dessus +12 ; reglages communs a toutes les parties ; pas de CC ni de partie MusicXML.
- Pitch bend (AM) : en ligne droite en demi-tons, un message par 128e de noire ; etendue ±2 d'abord ; la premiere note du
  cycle ne glisse pas ; pas dans les emplacements ; pas de molette a l'export sur un seul canal.
- Messages et ducking (AK) : retour en (1 - t / L)^2 raccourci au kick suivant ; courbes de 0 a 127 ; reglages communs a
  toutes les parties ; la batterie ne sort pas de messages.
- Modulation (AI) : ton principal = la premiere partie de la forme ; relatifs et homonyme en ionien ou eolien ; ordre
  pivot, dominante, tonique a l'entree, pivot de retour a partir de 6 cases ; demi-ton et ton sans retour. Limites : une
  partie qui boucle sans Enchainer rejoue l'entree et le retour a chaque tour ; pentatoniques sans accord de passage ; la
  modulation vaut pour une partie entiere.
- Grooves et accents (AH) : En arriere 0,03 noire, En avant 0,02 ; backbeat reconnu sur la premiere mesure ; accords sur
  la batterie : la premiere mesure du patron, sans remplissages. Pas construit : grooves extraits d'enregistrements, un
  groove par role, swing 16 de la batterie seule.
- Ternaire et batterie (AG) : doubles croches en ternaire placees lineairement par morceaux ; swing sur toute la
  batterie ; ordre du charley ouvert ; forces de la roulante (55) et de la psytrance (65) ; dates des jeux pointee,
  slap, dub, drum and bass, hip-hop, afrobeat deduites des sources.
- Ornements d'accords (AF) : appoggiature a 0,8 de la force (par-dessus), note ajoutee a 0,85 (neuvieme deux fois sur
  trois) ; anticipation rejouee ; pas de note ajoutee sous sol 3.
- Tension et forme (AE) : valeurs des profils et poids de la courbe (seul le sens des ecarts est source) ; velocite
  0,7 + 0,6 t ; seuils de densite et d'ouverture ; Auto par defaut (Sans pour un Set d'avant).
- Cadences (AD) : "Accelere" = repetition 0,35 et acceleration 1 ; la reprise vaut quelle que soit la duree d'une case ;
  force de la cadence 1 sans reglage dans le plugin.
- Melodie (ZM, AC) : "Forme" a part de "Phrase" ; notes de passage sur une tierce ou une quarte ; silences = note coupee
  a sa moitie ; glide d'une triple croche ; etendue ecrite en notes, la plus resserree par defaut ; registre et dynamique
  depuis AC : `savoir/regles/lignes.json`.
- Duree par case (Y) : "4 mesures" dans Duree ; gate des accords 10 a 100 % ; le motif d'un accord de plusieurs cases se
  lit depuis son debut.
- Jeux de basse (YB) : rythmes reggae, tumbao, funk et ordre du shuffle deduits des sources ; dessins sur 4 temps.
- Notes imposees (Z) : une note glissee va sur un autre son de son accord ; seules les trois voix des Accords se
  glissent ; une note imposee vaut tant que sa case joue le meme accord ; Annuler sans Retablir.
- Macros (XM) : quatre pages fixes ; 6 reglages par macro ; l'hote gagne 2 s ; le de tire de 0 a 100 % par centiemes ;
  une macro automatisee suit l'automation a 20 Hz. A essayer dans Live : une macro qui bouge un reglage automatise peut
  desactiver cette automation.
- Forme et banque (X) : une partie dure un tour de son cycle ; aucune etiquette allumee = tous les styles ; la recherche
  prend le dernier accord tape comme debut de chiffrage ; choisir une forme fait jouer sa premiere partie.
- Motifs (WB) : `communes_basse` a part (Rejouees) ; curseurs du simple au dense toutes familles confondues.
- Portees (W) : une portee retiree = role muet ; muets hors des emplacements ; redemarrage et muets regles sur le chef ;
  en Instantane, une table qui ne change pas ce que joue la piste est prise sans couper.
- Batterie (T, V) : charley ouvert prioritaire ; Basse et kick du patron par defaut ; "Fin du cycle" pour le remplissage
  de section ; reglages hors des emplacements ; noms courts des patrons. Limite : "toutes les 4 / 8 mesures" sur un
  cycle qui n'en est pas un multiple compte depuis le debut du cycle.
- Navigateur et formes (U) : trois etiquettes de style par ligne au plus ; ordre et parties de certaines formes deduits.
- Voix et critique (S) : trois voix d'accord sous la melodie toujours ; plafond au bas de l'ambitus de la melodie ; seuils
  de densite sans source mesuree.
- Basse et arpege (M) : registre mi1 a sol3 (35 a 61 dans le plugin depuis 0.15.2) ; arpege sans la voix grave quand une basse est posee ; redemarrage "au plus
  proche" sans source ouverte.
- Catalogue et styles (0.0.10 a 0.1.1) : fenetre de Nouvelle a 5 % de masse ; "un peu de" = 35 % ; seuil de 1 000 grilles
  par style ; punk ajoute ; familles : marche harmonique a partir de trois enonces, boucle comprise.
- Premiers choix (0.0.3 a 0.0.13) : pentatonique, triades et cycle impair refuses avec un message ; Chiffrage et Notes
  communes propres a chaque instance ; suggestions classees au style mesure ; un emplacement neuf copie les reglages du
  moment ; emprunts sans probabilite ; densite = attaques par mesure de 4/4 ; un motif sans ligne de basse laisse la
  basse tenir ; forces et gates des motifs a l'oreille. Nom de travail Compost (`code` et `cible` figes).
