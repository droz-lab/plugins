# Compost : journal des etapes BA1 a BH (chaine 7, 2026-12-08)

Deplace de NOTES.md le 2026-12-09 (etape CA de la chaine 8 : allegement). D'abord les resumes qui etaient en tete de
NOTES.md, puis le detail de chaque etape. Consigne de la chaine : `paliers/CHAINE-7.md`.

## Resumes de fin de chaine (tete de NOTES.md)

Set de test (08/12, soir) : remonte sur Backup via AbletonMCP, sept roles (chef Accords, six pupitres), sons de la
Core Library ; `ESSAI-LIVE.md` refait pour la 0.1.44 (installer, Set, essai de la chaine 7, puis AK a BH). Serveur
MCP `compost` branche sur Backup.

0.1.44 (08/12) : rien de neuf, la sortie de BA4 et BH ensemble. BA4 (PR 213, autre session) et BH (PR 212) sont
parties toutes les deux en 0.1.43 a un quart d'heure d'ecart : la sortie 0.1.43 compile BA4 seule, sans la
micro-tonalite. Les deux reunies passent tous les tests (Compost_routage_tests, Linux, 0 echec). Lecon dans
docs/PIEGES.md n'est pas ajoutee ici (fichier commun) : deux sessions sur le meme plugin doivent se verifier la version
de main juste avant la PR.

Fin de la chaine 7 (08/12, Compost 0.1.43, moteur 0.36.0) : BA1 a BA3 (interface epuree), BB (grille texte), BC et
BD (application autonome), BE (retouches faites dans Live), BF (presets), BG (OSC), BH (micro-tonalite). Suite :
`paliers/CHAINE-8.md` (5 questions pour Fx, a lancer depuis la conversation DROZ LAB ; couper les deux taches de la
chaine 7). Quoi essayer : Preferences (roue) > Accordage = Juste (ou 19 / 31 pas), Sortie micro-tonale = MPE, sur un
synthe en mode MPE (Wavetable, Drift, Vital, Surge XT) ; une ligne seule peut passer en Molette par canal. Ecoute :
`recettes/ecoute/mp3/bh-accordages.mp3` (meme boucle tempere, 19 pas, 31 pas, juste). Essai : `ESSAI-LIVE.md`, etape
BH. A trancher : FICHE.md questions 16 a 18.

Etape BH faite (08/12, 0.1.43, moteur 0.36.0 ; regle `accordage-micro`) : trois accordages du systeme 12-tet dans la
base (`savoir/systemes/12-tet.json`, champ `accordages`) : 19 et 31 pas egaux (diese = 1 ou 2 pas : do# sous reb) et
juste a 5 limites sur la tonique (gamme asymetrique). L'ecart d'une note se lit sur son degre au-dessus de la tonique
de la partie (degre du mode, sinon l'orthographe par defaut). Moteur : `compost/accordage.h`, `export.accordage`,
`--accordage`, messages MTS en tete du MIDI (aller-retour teste) ; `rendre_mp3.py` les lit. Plugin : reglages
`accordage` (chef, suivi par les pupitres avec la table) et `micro_sortie` (instance : MPE ou molette par canal), dans
les Preferences ; sortie accordee en fin de bloc (`src/Micro.cpp`), sans allocation ; la glissade de la melodie se
coupe sous un accordage, la ligne d'etat le dit et compte les notes "au plus pres" a la molette. Mesure (151 recettes,
ecart moyen au pur des tierces majeures / mineures / quintes) : tempere 13,7 / 15,6 / 2,0 cents ; juste 0,2 / 3,0 /
3,6 ; 31 pas 1,0 / 6,0 / 5,2 ; 19 pas 7,6 / 0,2 / 7,2. Essaye et laisse : composer en 19 ou 31 pas (le format 1 de la
base veut une alteration d'un pas : 31 pas en demande 2) ; juste adaptative ; clip glisse accorde (Live ignore le MTS
d'un clip) : question 18. Captures : avant `docs/captures-bg/` (Preferences de la 0.1.42), apres `docs/captures-bh/`
(chef et pupitre a 75, 100, 150 % : Accordage et Sortie micro-tonale sous Groove, dans le panneau de la maquette ;
pupitre : la sortie seule). Relecture par un second agent : prepareToPlay ne vide plus la table des notes accordees,
tampons de meme reserve, note-off d'une note deja coupee avale, canal 10 hors de l'annonce MPE ; appliques.
pluginval niveau 5 : vert en local (Linux).

## Detail des etapes

## Etape BA1 : en-tete d'une ligne, Preferences, macros, Assigner (2026-12-08, 0.1.34)

Chaine 7, `paliers/CHAINE-7.md` ; fait foi : `paliers/PALIER-5.md` section 8 (annotations de Fx). AVANT TOUT : PR 196
fusionnee ; fiche Regis "generateur-harmonique" : aucune note non lue ; boucle (lire_reponses depuis le 07/12) : rien ;
commentaires de la maquette : tous deja repris dans la section 8. Pas de son change (pas de MP3 ni de mesure).

- En-tete d'une ligne, le second bandeau disparait : Instance (Chef | Pupitre en cases, bulle du nombre de pupitres),
  Joue (les roles puis "Tous les roles" = reglage `sortie`), au centre COMPOST (charte), a droite Changements (Direct |
  Mesure | Cycle = `redemarrage`), Taille % (100 | 125 | 150 | 200 ; le coin regle le reste, aucune case allumee entre deux
  paliers), Ecoute (casque, petit curseur, valeur en bulle), roue des Preferences. Intitules Hanken 11 centres au-dessus.
- Preferences : panneau flottant sous la roue (Assigner, Port MIDI, Chiffrage, Critique ; Croches et Groove sur un chef),
  version dans son titre ; un clic ailleurs le ferme (ecouteur de souris sur toute la page).
- Curseurs a cases : `Crans` compact redessine (cases jointives, la choisie sur fond de filet, soulignee d'orange) ; un
  curseur a crans dont les options tiennent dans sa place passe en cases (Duree, Sons, Conduite des voix, Energie...),
  sinon il garde son curseur. Double-clic = defaut aussi en cases (relecture).
- Menus : `LookCompost` (derive de droz::ui::LookAndFeel, sans dessin) ouvre un menu de plus de 10 choix en colonnes
  (une par dizaine, 6 au plus). A verser a droz::ui si un autre plugin en a besoin.
- Macros : 76 points, potard puis nom (12) et valeur (13) dessous, 8 colonnes ; repli en une ligne par "MACROS" ; de sans
  texte, fleche de retour a la place d'"Annuler" (grisee a 35 % sans tirage) ; page Libre pour une instance neuve
  (`Macros::pageLibre`) ; une macro a plusieurs reglages s'appelle "Premier +n".
- Mode Assigner (cadre ici, regle `assigner` : SUPPOSE option a, FICHE.md Questions ouvertes) : le plugin donne a la
  prochaine macro libre de la page Libre le prochain reglage touche, la macro prend son nom ; le controleur se relie a la
  macro dans l'hote (MIDI Map de Live). Un reglage deja pilote par une autre macro de la page n'est plus repris par
  l'apprentissage (relecture : sinon retoucher un reglage le doublait).
- Tests : `etapeBA1` (8 verifications : colonnes des menus, en-tete d'une ligne, Joue et Tous les roles, Preferences,
  macros, Assigner, Taille, pupitre) ; `etapeW` (Taille en cases) et `etapeXM` (page Libre d'une instance neuve, nom sous
  le potard) adaptes. ctest : 21 sur 21 sans COMPOST_CAPTURE (comme le Verdict). pluginval niveau 5 : SUCCESS (Linux,
  local). Deja present sur main, hors BA1 : avec COMPOST_CAPTURE seulement, "liste : fx-mineur-plus, 8 cases en quatre
  sons, la jouee reperee" echoue (verifie sur la 0.1.33 : meme echec ; le bloc ne tourne qu'avec les captures).
- Captures : `docs/captures-ba1/` (chef et pupitre a 75, 100, 150 %, Preferences ouvertes, Assigner, macros repliees ;
  avant : captures de la 0.1.33 dans `docs/captures-ba1/avant/`), comparees a la maquette et a `docs/habillage.png`.
- Relecture par un second agent : doublon d'apprentissage, double-clic en cases, fermeture des Preferences, bulle de
  l'Ecoute dans la page, fleche grisee, repeints inutiles, bulle des pupitres figee : corriges.
- Ecarts a la maquette, voulus : logo Droz a gauche et COMPOST au centre (charte : "COMPOST a gauche" demande une PR
  `commun:` sur `drawHeader`) ; Croches, Groove et Critique dans les Preferences ; fond Noir | Papier et ordre des voix
  par registre (menu Joue compris) viennent avec la partition (BA2) ; reglages des roles et bandeau des voix (BA3).

## Etape BA2 : partition classique, voix en couleur (2026-12-08, 0.1.35)

Chaine 7, enchainee par Fx dans la conversation DROZ LAB apres la fusion de BA1 (« enchaine une fois que c'est passe »),
dans la meme session. Fait foi : `paliers/PALIER-5.md` section 8 (copie de la maquette rafraichie a BA1). AVANT TOUT :
rien de neuf (boucle, notes Regis). Pas de son change (pas de MP3 ni de mesure).

- Figures (Portee.h, `valeurDe`, `dessinerTete`, `dessinerCrochet`, `dessinerMesure` ; glyphes SMuFL de Leland mesures
  au fontTools : tete blanche, crochets, chiffres de mesure) ; hampes et ligatures dans `Cycle::dessinerFigures` ;
  batterie : cle, hampes, ligatures par temps. Chiffre de mesure : la signature de l'hote (`vuSignature`).
- Voix : `Cycle::ordre` par registre ; `Cycle::couleurVoix` ; croix, M (BoutonSon redessine en "M"), S
  (`basculerSolo`, par les muets) ; Clip au bout (`Cycle::placerClip`, l'editeur place ses boutons) ; voix seule
  (`montrerSeule`, chef) ; decoupe par rangee (les notes restent dans leur portee, hampes bornees).
- Fond Noir | Papier : `processor.partitionPapier` (etat `partition_papier`, absent = Noir), "Partition" dans les
  Preferences ; `Cycle::encre`.
- Tests : `etapeBA2` (8 verifications : figures, ordre et couleurs, etat du papier, portees et boutons, voix seule, solo,
  papier, pupitre) ; `etapeW` (clic sur le nom = voix seule puis reclic ; la piste passe a la premiere voix qui reste,
  par registre : Melodie) et `etapeBA1` (7 controles dans les Preferences) adaptes. ctest : 21 sur 21 sans
  COMPOST_CAPTURE (avec : l'echec connu de la liste fx-mineur-plus, deja sur la 0.1.33). pluginval niveau 5 : SUCCESS (Linux, local).
- Captures : `docs/captures-ba2/` (chef 75, 100, 150 %, voix seule, solo de la basse, papier ; pupitre 75, 100, 150 %).
- Relecture par un second agent : texte de la batterie et "Rien a jouer" coupes par la decoupe, hampes hors de la
  rangee, Clip passes devant les Preferences, retrait d'une voix en solo (tout muet), chiffre de mesure en /8, Noir |
  Papier pas resynchronise, aide de la partition : corriges. Ecarts notes en SUPPOSE (FICHE.md) : papier et charte,
  Contrechant lavande, seconde a hampe en bas.
- Test des 5 taches (PALIER-5.md section 8) : pas fait, personne de disponible cette nuit. Reste a faire avant BA3 si
  possible (Fx ou une personne qui compose sans DAW, sur la maquette).
- Interligne : 6 au plus (au lieu de 8) : sur un chef avec sept voix rien ne change (2,4 a 4) ; une voix seule ou un
  pupitre gardent des signes de taille normale, la place restante en marge.

## Tri des SUPPOSE de FICHE.md (2026-12-08, apres BA2, version inchangee 0.1.35)

Demande de Fx (conversation DROZ LAB, reponse a : juste apres BA2, PR a part). Une soixantaine de SUPPOSE accumules
depuis la 0.0.3, jamais relus. "Questions ouvertes" ne garde que 9 vrais choix (3 deja dans la boucle : glissade, ducking,
rythme harmonique ; 6 poses le 08/12 : q691 Nappe et Contrechant sur une instance neuve, q692 controleur et macros, q693
relacher S, q694 couleur du Contrechant, q695 fond Papier, q696 titre de l'en-tete) et un point a verifier (partage
d'etat sous Mac). Les reglages fins passent dans "Choix faits" (une ligne par etape). Retires car remplaces : notation
proportionnelle et ordre des portees (BA2), clic dans une case qui change le role (AB2), Clip pres du nom (BA2), page
1100 x 880 et partition qui cede 64 points (XM), "Les quatre voix" (AA), melodie reglee sur le chef seulement et son
registre (chaine 4, AC), questions 24 a 27 de PALIER-4.md (tranchees le 05/12, 6 b). Dans le corps de la fiche, les
mentions restantes deviennent "choix fait". Une reponse de Fx se recopie dans DECISIONS.md et met la fiche a jour.

## Etape BA3 : lignes Morceau et Parties, panneaux flottants (2026-12-08, 0.1.36)

Chaine 7, lancee par le veilleur (tache "Compost chaine 7, etape"). Fait foi : `paliers/PALIER-5.md` section 8 et la
maquette (copie dans `docs/maquette-epuree/`). AVANT TOUT : boucle (lire_reponses depuis le 08/12) : rien ; fiche Regis
"generateur-harmonique" : aucune note non lue ; "droz-lab" : notes de Claude seulement (sans lien avec Compost). Pas de
son change (pas de MP3 ni de mesure). Test des 5 taches : toujours pas fait (personne de disponible la nuit).

- Ligne MORCEAU (repliable, `morceau_replie` dans l'etat) : Tonalite (tonique et mode), Progression (`BoutonMenu`, la
  grille jouee, `Cycle::grilleAffichee`), Presets (curseur, un cran par ligne de la banque, "n / N" ; `choisirPreset` =
  `ListeProgressions::choisir`, graine a 0), de ; a droite ton de la partie et Passage. Le curseur `rang` n'est plus en
  facade (reglage de l'hote garde, pose par Presets). Replie : resume (tonalite, grille, forme, partie).
- Ligne PARTIES : titre, Forme, cases a la largeur de leur nom (`BandeParties::largeurNaturelle`, texte 13, prorata et 11
  si trop longues), Energie, Enchainer. Pour tenir les 8 "Partie n" : colonne des titres 88, marge des cases 18.
- Banque flottante (`PanneauFlottant`, enfant du contenu ajoute apres la partition) : 380 points a droite de la partition,
  toute sa hauteur ; ouverte par Progression, fermee par un clic ailleurs (`Fermeur::surClicBanque`) ou par Progression ;
  pastilles (`Pastille`) a la largeur de leur nom, eteinte barree ; liste d'une ligne (24 points) : n, grille, fonctions,
  Part et sa barre (relative a la plus courante, `partMax`) ; "Fonctions : toutes".
- Case flottante : `Selecteur::panneauCase` (duree, motif, saisie, x), pose par `placerPanneauCase` sous
  `Cycle::zoneChiffrageDe` ; passe devant une seule fois a l'ouverture (les Preferences restent au-dessus).
- Palette : 110 points (intitules au-dessus des groupes : "Dans la gamme · La eolien", "Hors gamme · dominantes
  secondaires et emprunts" ; colonne du titre 150, "PALETTE D'ACCORDS").
- Bandeau des voix : `LookCompost::drawLinearSlider` (propriete "voix" : couleur ARGB ; un trait par cran, 64 au plus),
  menus "abrege" (texte 12, "..." au lieu d'ecraser) ; titre "NOM · jeu" (nom ellipse d'abord).
- Pupitre : cadre de 2 points dans la couleur de sa voix, ligne "Pupitre de <voix> · suit le chef · <tonalite>".
- Tests : `etapeBA3` (8 verifications : etat du repli, deux lignes et partition pleine largeur, Presets, banque flottante,
  case flottante, voix crantees, repli au clic, pupitre) ; `etapeX` adapte (la Tonalite au-dessus de la Forme, la banque
  flotte dans la partition : l'ancienne attente "banque a droite de la partition" est remplacee). Routage complet : 0
  echec ; ctest : 20 sur 20 ; pluginval niveau 5 : SUCCESS (Linux, local).
- Captures : `docs/captures-ba3/` (chef 75, 100, 150 %, banque ouverte, case ouverte, morceau replie ; pupitre 75, 100,
  150 %). Avant : `docs/captures-ba2/` (meme 0.1.35). Comparees a la maquette : memes zones et ordre ; ecarts voulus :
  logo et COMPOST au centre (question 9), ton de la partie et Passage gardes sur la ligne Morceau (absents de la maquette,
  reglages de l'etape AI), Energie sur la ligne Parties.
- Relecture par un second agent : etapeX casse (adapte), place de la ligne Morceau non bornee (bouton Progression borne
  par la place restante), panneaux repasses devant les Preferences a chaque placement, placer() a chaque changement de
  grille (seulement si la largeur du bouton change), double-clic et graine de Presets, ombre hors droz::ui : corriges.
- Question posee (FICHE.md, 10) : styles allumes sur une instance neuve (Pop rock seul garde : le son ne change pas).

## Etape BB : grille texte en degres (2026-12-08, 0.1.37, moteur 0.34.0)

Consigne : `paliers/CHAINE-7.md`, BB (question 2, option a, sans reponse de Fx : SUPPOSE note dans FICHE.md, questions
11 et 12). Regle `grille-texte` (savoir/regles/chiffrage.json), format : `savoir/FORMAT.md`, "La grille texte".

- Moteur (`compost/grille.h`, `src/grille.cpp`) : `lireGrille` (barres "|" ou retours a la ligne ; sans barre un accord
  par mesure ; "." tenu, "%" mesure repetee (tenue apres un seul accord, rejouee sinon), "?" libre ; classique ou
  moderne, l'autre en repli ; chiffrages rendus classiques par le moteur ; erreur : caractere UTF-8 depuis 1, mesure,
  attendu), `ecrireGrille` (le moins d'accords par mesure, "%", " |" final pour une seule mesure de plusieurs accords),
  `accordsDeGrille` / `grilleDAccords` (durees en pas), `progressionDeGrille` / `grilleDeProgression` (cycle de recette,
  tenue repetee).
- Recette : `sections[].grille` a la place de `progression` (et `accords`) ; `mesures` facultatif avec elle (celles de la
  grille ; donne : le cycle s'y repete). `poserGrille` (section qui module refusee) et `grillesDe` (la grille jouee de
  chaque section). Ligne de commande : `compost grille <recette> [--moderne]`, `compost <recette> --grille "..."
  [--section n]`.
- Plugin : `grilleDuCycle` / `lireGrilleCycle` (Chef), `grilleTexte` / `appliquerGrille` (processeur, fil de message,
  cases et durees sous `verrouCases`, reglage `accords` par geste) ; champ `grilleTexte` sous la partition (chef),
  intitule au-dessus, message de refus a droite, Echap et perte du focus : retour au cycle joue ; Entree sur le texte
  joue : rien ; filtre (retour a la ligne -> barre, espace insecable -> espace). Rien de nouveau dans l'etat ni dans
  processBlock.
- Mesures (regle 21, aller-retour) : toutes les recettes du depot et d'ecoute qui composent (une cinquantaine) : la
  grille de chaque section relue redonne ses accords, en classique et en moderne ; chaque section ecrite en
  "progression" posee en grille redonne le meme fichier MIDI, a l'octet. Le son ne change pas : pas de MP3 (rien a
  entendre de different).
- Tests : moteur, test "grille" ; plugin, `etapeBB` (grille -> cycle, refus, moderne, aller-retour avec le cycle joue,
  case changee, refus sans effet, Chiffrage, champ, Entree, message, Echap, Entree sans changement, pupitre) ; `etapeAA`
  attend le moteur 0.34.0 ; la partition garde ses 280 points en 100 % (`etapeX`) : 4 points seulement entre elle et
  l'intitule de la grille. ctest : 20 sur 20 ; pluginval niveau 5 : SUCCESS (Linux, local).
- Captures : `docs/captures-bb/` (chef 75, 100, 150 %, refus ; pupitre 75, 100, 150 %). Avant : `docs/captures-ba3/`.
  Maquette : la grille texte n'y figure pas (fonction de BB) ; elle prend une rangee entre partition et palette, le reste
  ne bouge pas ; le pupitre est inchange.
- Relecture par un second agent : Entree sur la grille affichee figeait les cases libres et allongeait un cycle impair
  (corrige : rien n'est pose si le texte n'a pas change) ; texte tape non pose laisse affiche (retour au cycle a la perte
  du focus) ; retour a la ligne colle lu comme espace (filtre) ; erreur de recette nommee "progression" au lieu de
  "grille" (corrige). Notes dans FICHE.md : retards refuses en case, cases au-dela du cycle effacees, partie qui module.

## Etape BC : application autonome (2026-12-08, 0.1.38)

Consigne : `paliers/CHAINE-7.md`, BC (question 1, option a sans reponse de Fx : SUPPOSE, FICHE.md question 13 ;
DECISIONS.md du 02/12 : "Compost en application autonome, choix a").

- Pas le format Standalone de JUCE : il se regle par `DROZ_FORMATS`, commun a tous les plugins (PR `commun:`), et
  compile alors le code du VST3 avec `JucePlugin_Build_Standalone`. A la place, une application JUCE a nous
  (`app/Application.cpp`, cible `Compost_Application`, fichier `Compost` / `Compost.exe` / `Compost.app` dans
  `<build>/Compost_artefacts/Application`), liee au meme code que le plugin comme `Compost_outil`. Elle ouvre la meme
  fenetre (l'editeur) et ajoute dessous une barre de transport, a la meme echelle.
- Chef seul : `PluginProcessor::autonome` (pose avant l'editeur) cache Chef | Pupitre et la bulle ; le pied dit
  "Application autonome" et ou lancer la lecture. Le mode est remis a Chef a chaque lancement.
- Transport interne (`app/Transport.h`, sans fenetre, teste) : `Transport` est la tete de lecture (lecture, tempo 30 a
  300, mesure 2/4 a 12/8, position) ; `Moteur` fait tourner processBlock sur la carte son, tampons reserves a
  l'ouverture, blocs decoupes si la carte en envoie un plus grand. Arret = retour au debut, notes coupees (le plugin
  voit l'arret comme dans un DAW). Barre d'espace : lecture / arret.
- Son interne : l'Ecoute (le temoin du plugin), sur la carte choisie par "Carte son" (selecteur de JUCE). Premier
  lancement : Ecoute 80 % et "Tous les roles", sinon on n'entendrait rien.
- Sortie MIDI : le port MIDI du plugin (etape J, `PortVirtuel` : file sans allocation, envoi sur un autre fil), choisi
  dans la barre ("Sortie MIDI", Coupee par defaut) ; chaque role sur son canal.
- Export : `ecrireCycle` (processeur) ecrit le cycle en MIDI de format 1 : piste 1 tempo, signature (ecrite a la main :
  celle de JUCE pose 1 et 96 au lieu de 24 et 8), puis une piste par role pose et non muet qui joue, sur son canal ;
  chaque piste est le clip du role (`sequenceDuRole`, extrait de `ecrireClip`, inchange). Ecrit a cote puis remplace.
  Bouton "Exporter MIDI" (choix du fichier) et `Compost --exporter f.mid [--tempo n]` (sans fenetre).
- Reglages gardes dans le fichier de l'utilisateur (`Droz/Compost.settings`) : etat du plugin, tempo, mesure, carte
  son ; sauves a la fermeture et chaque minute. Rien en ligne (regle 23).
- `Compost --capture f.png [--echelle e]` : l'image de la fenetre (captures de cette etape).
- Le son ne change pas (le plugin compose et joue pareil) : pas de MP3 ni de mesure musicale.
- Tests (regle 21) : `etapeBC` : export relu (tempo, 4/4, chaque piste = le clip du role a son canal, meme fichier a
  l'octet), tous muets refuse ; transport (silence a l'arret, lecture sur 7 canaux, Ecoute audible et bornee, position
  au tempo puis apres changement de tempo, signature 3/4 recue, arret sans note tenue) ; en-tete sans Chef | Pupitre.
- NOTES.md depassait 125 000 caracteres : la Publication de la 0.1.37 a echoue (HTTP 422). Les etapes AA a AO sont
  sorties dans `JOURNAL-ETAPES-AA-AO.md`.
- Captures : `docs/captures-bc/` (application 75, 100, 150 %). Le plugin ne change pas a l'oeil (chef et pupitre :
  `docs/captures-bb/`).

- ctest : 21 sur 21 (Linux, local) ; pluginval niveau 5 : SUCCESS (Linux, local). Mac (run 48009391275, case "mac") :
  Compost et l'application compilent ; ctest garde le "Bus error" connu de compost_routage et compost_tests (deja sur
  main depuis le 07/12).
- Relecture par un second agent : fenetre "Carte son" encore ouverte a la fermeture (plantage en sortie : elle parle a
  la carte son deja detruite ; corrige, fermee avec la barre) ; `--exporter` pouvait sortir une table composee en 4/4
  avant que la mesure gardee arrive (corrige : un bloc d'abord, export seulement si la table est sur la bonne mesure) ;
  export sans envoi au port MIDI (non temps reel) ; message d'echec aussi dans un .txt (pas de console sous Windows) ;
  dossier de l'export cree ; Lecture grisee sans carte son, avec l'explication. Reste a voir sur Mac : le plist par
  defaut de CMake n'a pas `NSHighResolutionCapable` (affichage possiblement flou sur Retina).
- Installeur Windows : PR `commun:` 204, fusionnee (`tools/installeur.iss`, `compilation.yml`) : une case "Installer aussi
  l'application" (cochee par defaut) pose `Compost.exe` dans Program Files\Droz\Compost avec un raccourci dans le menu
  Demarrer ; l'essai de l'installeur verifie qu'elle est posee.

## Etape BD : grille et recette dans l'application (2026-12-08, 0.1.39)

Consigne : `paliers/CHAINE-7.md`, BD. Aucune note de Fx ni reponse dans la boucle a l'ouverture de l'etape.

- `app/Fichiers.h` (sans fenetre, teste) : `ouvrir` et `enregistrer` selon l'extension (.txt grille, .json recette ; .mid :
  message, relu a l'etape BE). Ecriture a cote puis a la place ; lecture limitee a 1 Mo, CRLF et ligne vide finale
  toleres (une grille peut s'ecrire une mesure par ligne).
- Processeur (`src/Recette.cpp`) : `recetteTexte` = `recetteDe` (la recette que le chef compose) dont l'application
  remplace le tempo et la mesure par ceux de son transport (le plugin garde 120 et 4/4 : il compose sur la grille de
  l'hote) ; `ouvrirRecette` lit la recette par le moteur (`lireRecette` : champ faux refuse et nomme), refuse un mode
  hors de la liste du plugin ou un accord illisible sans rien changer, puis pose chaque reglage comme un geste et le
  cycle de la premiere section (cases imposees, "?" libre, durees "comme la progression", progression choisie oubliee).
  Ce que le chef ne porte pas est rendu dans une liste et affiche. Rien dans processBlock ni dans l'etat.
- Barre de l'application : Ouvrir, Enregistrer (menu Recette / Grille), Exporter MIDI sous l'intitule "Fichier" ; Tempo
  et Sortie MIDI un peu plus etroits pour leur faire place. Glisser-deposer sur toute la fenetre (cadre orange au
  survol). `Compost --ouvrir f` ou `Compost f` (Ouvrir avec du systeme) ; avec `--capture`, l'image apres ouverture.
- Notes imposees (etape Z) : la recette les porte (`voix.imposees`) ; a l'ouverture elles reviennent sur les cases dont
  l'accord est ecrit (voix 1 a 3, premiere section), si une conduite existe ; sinon elles sont nommees.
- Limite : une recette ne porte ni les durees ni les motifs propres a une case (la ligne de commande ne les connait pas) :
  l'enregistrement le dit ; la grille .txt garde les durees. Une recette qui ne se relirait pas (2 accords par mesure en
  3/4, ternaire en 6/8) n'est pas ecrite : le message du moteur s'affiche.
- Le son ne change pas (rien de nouveau dans la composition) : pas de MP3 ; la recette rouverte redonne la meme table.
- Tests (`etapeBD`, regle 21) : grille .txt aller-retour (et une mesure par ligne en CRLF, refus nomme) ; recette .json
  aller-retour avec note imposee, tempo 97 et 3/4 (meme recette a l'octet, meme table) ; avertissement des durees par
  case ; recette fausse et .mid refuses ; deux sections ; 3/4 + demi-mesure non ecrite, cycle de 9 refuse, accents gardes ;
  les 151 recettes d'ecoute ouvertes, recette du chef stable a l'aller-retour.
- Captures : `docs/captures-bd/` (application 75, 100, 150 %, et apres ouverture d'une recette re dorien 3/4 a 96, deux
  sections). Avant : `docs/captures-bc/`. Le plugin (chef et pupitre) ne change pas a l'oeil : `docs/captures-bb/`.
  Maquette : la barre de l'application n'y figure pas ; elle suit la charte (intitules au-dessus, boutons droz::ui).
- Relecture par un second agent (13 points) : partie qui module (tonalite ignoree : elle revient a Reglee, nomme) ;
  recette ecrite mais illisible (3/4 + demi-mesure : relue avant d'ecrire) ; accents des accords remis a 0 (gardes sans
  batterie dans la recette) ; cycle hors de 2 a 8 qui changeait quand meme ton et mode (refus, rien ne change) ; notes
  imposees de la section 2, de la basse, conduite verifiee sur les anciens reglages (corrige) ; pas de garde pendant la
  pose (enApplication, Accords avant les cases) ; ecrasement silencieux quand l'extension est ajoutee (refus) ; Mac :
  "Ouvrir avec" par anotherInstanceStarted ; tempo et mesure non repris nommes ; type d'ornement garde a quantite 0 ;
  .mid de l'editeur glisse sur la fenetre (ignore) ; grille sur un pupitre (message) ; attentes du chef verifiees. Reste :
  la grille enregistree juste apres un changement peut etre celle de la table d'avant (le chef recompose en quelques ms).
- Question ajoutee (FICHE.md, 14) : une recette de plusieurs sections, premiere section seule (actuel) ou une partie de
  la forme par section.

## Etape BE : retouches faites dans Live (2026-12-08, 0.1.40, moteur 0.35.0)

Consigne : `paliers/CHAINE-7.md`, BE (question 3, option a sans reponse : SUPPOSE, FICHE.md question 15). Aucune note de
Fx ni reponse dans la boucle a l'ouverture de l'etape.

- Moteur (`compost/retouche.h`, regles retouche-clip, retouche-ligne, retouche-accords dans `savoir/regles/chiffrage.json`) :
  `lireClip` (fichier MIDI format 0 ou 1, statut courant, note-on de force 0, note sans fin fermee en fin de piste ;
  abime, format 2, SMPTE : refus nomme) ; `separerRoles` (nom de piste lu mot par mot, sinon canaux de la table des
  sorties, sinon le role choisi) ; `reconnaitreAccord(s)` (toutes les qualites du systeme sur chaque nom naturel ou
  altere d'un cran ; note = duree des sons de l'accord - sons etrangers - moitie du poids moyen par son absent ; la basse
  jouee doit en faire partie ; a egalite fondamentale a la basse, accord du mode, moins de sons, moins d'alterations
  ecrites ; basse d'une ligne a part : sa note du debut de case seule ; basse absente : etat fondamental) ;
  `retoucherLigne`, `retoucherAccords` (cycle de la section, notes imposees par voix depuis le haut, repli note haute puis
  aucune) ; champ `retouches` des recettes (le role est pose, sa ligne n'est ni composee ni eclaircie ni nuancee) ;
  `compost <recette> --retouche clip.mid [--role r]`. La force relue est ramenee a celle de la recette (l'export joue
  velocite x force / 85) : la piste reexportee est identique a l'octet.
- Plugin : `Retouches` dans les reglages (6 roles x 512 notes, en cases de la table, longueur du cycle gardee) ; le chef
  les pose a la place des lignes composees (`ligneRetouchee`, Chef.cpp), avant les roles qui en dependent.
  `PluginProcessor::retoucherClip` (src/Retouche.cpp, fil de message) : lignes, puis accords reconnus case par case
  (cases imposees, progression choisie oubliee) et notes imposees verifiees par `conduitePossible` avant d'ecrire.
  `annulerRetouche` (un niveau), `oublierRetouches`. Etat : `rt0` a `rt5` dans CASES et dans chaque emplacement, lecture
  tolerante (ligne illisible oubliee), pas de nouvelle version d'etat (absent = aucune). Editeur : glisser un .mid (cadre
  orange), message dans la rangee des chiffrages, bouton "Annuler la retouche" / "Rendre les lignes". Application :
  glisser ou Ouvrir un .mid. Rien dans processBlock.
- Pas fait (reste de la consigne, a reprendre) : la capture d'un tour sur l'entree MIDI d'un pupitre (la consigne dit
  "ou" ; le glisser couvre l'usage dans Live). Une ligne retouchee n'a pas de critique propre (la melodie retouchee est
  critiquee contre les accords).
- Mesures (`compost_moteur_retouche_mesures`, 138 recettes d'ecoute droites, exportees puis relues ; AVANT : aucun clip
  relu, 0 %) : lignes 100 % des notes retrouvees, pistes reexportees 100 % identiques ; accords reconnus 98,5 % (memes
  sons), 98,0 % (meme chiffrage) ; ornements d'accords 75 % (notes ajoutees, appoggiatures : un autre accord a l'oreille
  aussi) ; notes d'accords rejouees apres la retouche 98,5 % ; retouches d'accords abouties 100 %.
- Son : `recettes/ecoute/mp3/be-retouche-melodie.mp3` (ao-contrechant/03, avant puis apres : mesures 5 a 8 de la melodie
  une tierce plus haut dans Live ; 8 notes changent, le contrechant en refait 4) et `be-retouche-accords.mp3` (mesure 7 :
  re fa la devient mi sol si ; reconnu v, la conduite et la basse suivent). Clips : `recettes/ecoute/be-retouches/`.
- Tests (`etapeBE`, regle 21) : aller-retour Clip -> copie -> relu pour les six lignes (meme ligne) et les accords (memes
  chiffrages, memes voix) ; melodie changee jouee telle quelle, contrechant change ; etat sauve et relu, ligne abimee
  oubliee ; annuler ; accord change reconnu ; refus (clip exporte par la fenetre, fichier abime, pupitre) ; editeur
  (survol, depot, message, bouton). Moteur : test "retouche" (fichier ecrit a la main, roles, reconnaissance, champ
  `retouches`, refus nommes, aller-retour sur toutes les recettes d'ecoute). pluginval niveau 5 : vert.
- Captures : `docs/captures-be/` (chef avant / apres a 75, 100, 150 %, survol ; pupitre avant / apres). Avant :
  `docs/captures-bb/`. A cote de la maquette : le bouton prend la place d'"Annuler la note" (meme rangee), rien d'autre ne
  bouge ; le pupitre ne change pas.

- Relecture par un second agent (15 points) : corriges : swing et groove poses deux fois sur une ligne relue (le chef ne
  les pose plus sur une ligne retouchee) ; velocite qui montait a chaque aller-retour (force ramenee a la velocite du
  role) ; passage du cycle qui joue un autre accord (le premier fait foi, ses notes ne s'imposent pas, c'est dit) ;
  recette a la main qui ferait des millions de notes (boucle d'au moins une noire, 65 536 notes au plus) ; notes
  ouvertes d'un fichier hostile comptees ; ligne de commande : accords retouches sur la piece deja recomposee avec les
  lignes, clip plus court que la piece qui boucle ; borne de voix ; annulation effacee par un geste a la main (case,
  note) et liberation de memoire hors du verrou. Laisses (notes ici) : la recette enregistree (BD) ne porte pas les
  retouches ; dans le plugin, un clip Accords sans piste Basse s'ecrit a l'etat fondamental (la basse est toujours un
  role a part) ; les reglages passent a 38 Ko (retouches de taille fixe ; a surveiller sur Mac, pile du fil du chef) ; un
  clip reecrit au meme chemin que le dernier exporte est ignore ; le moteur, lui, pose encore swing et groove de la
  recette a l'export d'une ligne retouchee (la ligne de commande ; le test l'evite).

## Etape BF : presets (2026-12-08, 0.1.41)

Consigne : `paliers/CHAINE-7.md`, BF (palier 6, question 4 a). Aucune note de Fx ni reponse dans la boucle a l'ouverture.

- Processeur (`src/Presets.cpp`) : fichier `<nom>.compost` (XML `COMPOST_PRESET`, version_preset 1, nom, portee, version
  du plugin) dans Documents/Droz/Compost/Presets. Portee "tous" : l'etat du chef (getStateInformation) sans ce qui tient a
  l'instance (reglages mode, role, partie, batterie, nappe, contrechant, sortie, temoin, port_virtuel ; proprietes
  taille, port, vues, filtres, preset_nom) ; rappel = cet etat + l'instance courante, passe par setStateInformation (la
  lecture tolerante et les conversions d'etat valent pour un preset d'avant ; chef seulement). Portee d'un role : ses
  reglages (`reglagesDuRole`), chaque choix ecrit aussi par son texte (une liste reordonnee le retrouve), rappeles comme
  des gestes (un pupitre les renvoie au chef). Usine : 12 presets (`usine-pop-rock` ... `usine-punk`, identifiants
  stables), fabriques a la volee : reglages d'une instance neuve, style seul a 100 %, tonalite, mode, duree (1 mesure ; 2
  pour electro, hip-hop, reggae, metal), sons, motif, jeu de basse, patron, densite, groove propres au style ; cases,
  parties et retouches videes, macros de l'instance gardees. Nom et identite du preset courant (le nom est garde dans
  l'etat, "preset_nom"). Ecriture par replaceWithText (a cote puis a la place). Rien dans processBlock ni sur le reseau.
- Editeur : bouton-menu "Preset" dans l'en-tete entre Joue (150 au lieu de 168) et le titre ; menu Usine (sous-menu),
  Mes presets, Sauver..., Renommer << nom >>..., Ouvrir le dossier ; panneau flottant Nom / Garde (Tous les roles | role
  affiche ; pupitre : role seul) / Sauver (Remplacer au second clic si le nom existe) / Fermer ; un refus de rappel
  s'affiche dans le panneau sans bouton Sauver. L'application autonome a le meme menu.
- Mesures (`etapeBF`) : AVANT, pas de preset (0 sur 12) ; APRES : 12 / 12 presets d'usine changent la piece et
  n'allument que leur style ; aller-retour sauver -> rappeler : memes reglages, memes cases, meme table, texte identique.
  Grilles composees et remarques du critique (defaut : i | i | i | iv en 4 mesures, 0) : Pop rock Do I V V IV (1), Jazz
  Fa I IV I V7 (2), Blues La mixolydien I7 IV I7 IV (4), Latin Re eolien i v iv v (1), Folk Sol I V I V (0), Soul funk
  Mi dorien i v i v (1), Classique Re mineur harmonique i V i V (0), Electro La i VI (0), Hip-hop Fa i7 VI7 (2), Reggae Sol
  i VI (0), Metal Mi phrygien i iv (2), Punk Mi I IV I IV (0). Grilles de 2 ou 4 accords, souvent i V i V : c'est la
  progression la plus commune du style (rang 50 %) ; le curseur Presets de la ligne Morceau en donne d'autres.
- Son : `recettes/ecoute/mp3/bf-presets-usine.mp3` (cycle par defaut puis les 12, 110 BPM, `rendre_mp3.py`) ; MIDI :
  `recettes/ecoute/bf-presets/`.
- Tests (`etapeBF`, regle 21) : voir VERIFICATIONS.md (ex FICHE.md, "Comment on verifie"). pluginval niveau 5 : vert (Linux). ctest : vert.
- Captures : `docs/captures-bf/` (chef au preset Jazz 75, 100, 150 % ; panneau Sauver ; nom pris -> Remplacer ; pupitre
  75, 100, 150 % et son panneau). Avant : `docs/captures-be/` (chef-apres, pupitre-apres). A cote de la maquette : elle
  n'a pas de menu Preset ; il suit la charte de l'en-tete (intitule au-dessus, bouton a fleche de droz::ui, 24 points) ;
  "Joue" perd 18 points, rien d'autre ne bouge.
- Relecture par un second agent (13 points). Corriges : ecriture .tmp maison (perte possible) remplacee par
  replaceWithText ; menu asynchrone qui relisait le dossier au clic (mauvais preset si le dossier change) : la liste
  montree fait foi ; preset de role sans protection contre une liste reordonnee (texte des choix ecrit) ; commentaire
  contraire au code (usine : toutes les portees, comme une instance neuve) ; homonymes usine / utilisateur (identite du
  courant : id ou chemin) ; point de tete et noms reserves de Windows ; menu lent (racine seule lue) ; refus de rappel
  qui ouvrait un panneau Sauver ; panneau qui ne suivait pas le bouton. Laisses : verrou pris par la minuterie pour lire
  le nom courant (court) ; rappel "tous" qui n'est pas un geste pour l'hote (note dans FICHE.md) ; un fichier renomme
  dehors donne "seul un preset de l'utilisateur se renomme".
- Pas fait : effacer un preset depuis le menu (le dossier s'ouvre) ; ouvrir un .compost glisse sur la fenetre.

## Etape BG : sortie OSC vers VJ et lumiere (2026-12-08, 0.1.42)

Consigne : `paliers/CHAINE-7.md`, BG (palier 6). Aucune note de Fx ni reponse dans la boucle a l'ouverture.

- `src/Osc.h`, `src/Osc.cpp` (SortieOsc) : sur le modele du port MIDI virtuel. Le fil audio copie des evenements de taille
  fixe (transport, temps, accord, note) dans une AbstractFifo ; un fil "Compost OSC" les range par date, fait les paquets
  OSC 1.0 a la main (pas de module juce_osc : rien a changer au CMake commun) et les envoie par juce::DatagramSocket.
  Adresse "hote:port", resolue en IPv4 par getaddrinfo sur le fil d'envoi (la prise JUCE est IPv4 ; localhost en IPv6
  d'abord sur Mac et Windows ne recevrait rien). Coupee en lecture : ce qui attend part, puis fin des notes allumees et
  transport 0. Dates d'un bloc jamais avant celles du bloc d'avant (debutBloc).
- Processeur : transport au depart et a l'arret, temps dans oscTemps (debut de mesure de l'hote si donne), accord dans
  entrerCase (une fois par accord ; redit apres un saut, et a l'allumage en lecture), notes depuis sortieMidi (canal ->
  role). Transport, temps, accords : chef seul ; notes : chaque instance. Rien hors temps reel.
- Table : `fonctions[case]` (theorie du style, sinon Quinn) et `tension[case]` (courbe de la piece, en centiemes,
  calculee meme sans le reglage Tension ; la nuance des velocites ne change pas : le son est identique, pas de MP3).
- Etat : `osc_actif`, `osc_adresse` (proprietes de l'instance, exclues des presets). Pas de nouveau parametre d'hote.
- Editeur : deux lignes dans les Preferences (OSC Coupe / Allume + Essai ; Adresse OSC), etat dans la ligne du bas.
- `docs/OSC.md` (adresses, branchements), `outils/osc/recepteur.py` (recepteur de test, Python seul, essaye).
- Mesures (`etapeBG`) : 4 s a 140 BPM, chef en Tous les roles : 189 messages (10 temps, 3 accords, 174 notes = les 174
  notes MIDI, 2 transports), 0 perdu, 0 allocation dans processBlock ; paquet accord : 40 octets.
- Tests : `etapeBG` (voir VERIFICATIONS.md (ex FICHE.md, "Comment on verifie")) ; etapeBA1 compte 2 controles de plus dans les Preferences.
  ctest vert, pluginval niveau 5 vert (Linux).
- Captures : `docs/captures-bg/` (Preferences ouvertes, chef et pupitre a 75, 100, 150 % ; chef allume). Avant :
  `docs/captures-ba1/compost-ba1-preferences-100.png` (meme panneau sans OSC) et `docs/captures-bf/`. La maquette n'a pas
  d'OSC : deux lignes de plus dans le panneau, a la charte (intitule au-dessus, menu droz::ui, bouton Essai, champ comme
  la Grille) ; rien d'autre ne bouge.
- Relecture par un second agent (8 points). Corriges : localhost et noms en IPv6 (resolution IPv4 a nous, refaite toutes
  les 2 s si introuvable, pas a chaque paquet) ; envoi dans le desordre dans un bloc (tri par date) ; mesures fausses
  si la signature change (debut de mesure de l'hote) ; etat "ouvert" meme sans envoi (introuvable affiche, perdus
  affiches) ; coupure en lecture qui laissait des notes allumees, allumage en lecture sans depart ni accord ; accord
  redit a chaque reprise sur place ; instances qui doublaient transport, temps et accords (chef seul) ; fil reveille
  1000 fois par seconde a vide (2 ms). Laisses : prefixe par instance et bundles dates (question 17) ; dates prises a
  l'heure du calcul du bloc (un hote qui calcule en avance envoie un peu tot) ; minuterie de Windows (1 a 2 ms de jeu).
- Pas fait : reception OSC (piloter Compost depuis le VJ) ; essai avec un vrai logiciel de VJ (a faire par Fx).

## Etape BA4 : densite de la maquette, batterie en notation standard (2026-12-08, 0.1.43)

Retour de Fx du 08/12 (conversation DROZ LAB, capture du plugin apres la chaine 7 contre la maquette epuree) : elements
plus petits et trop de vide ; notes de batterie qui se chevauchent ; un bandeau texte entre la partition et la palette (la
grille BB). Objectif donne : interface compacte et bien equilibree, lisible de loin, sans chevauchement. Consigne :
`claude/compost-ba4-consigne.md` du projet DROZ LAB. Faite hors chaine, pendant BH (branche a part, sans toucher au moteur).

- Budget vertical a 100 % sur un chef (base 1100 x 880) : macros 76 -> 56 (nom et valeur a droite du potard) ; palette
  110 -> 52 (une rangee : titre, 7 accords du mode, emprunts ; ceux qui ne tiennent pas dans "+N", un menu) ; grille 42 ->
  0 (bouton "Grille" en haut de la colonne des Clip, champ par-dessus la rangee des chiffrages, refus a droite, Echap ou
  "Fermer" la referme, la banque se ferme). Les suggestions d'une case passent dans son panneau flottant (cartes, filet,
  etat de la case), au-dessus de la duree, du motif et de la saisie ; ouvrir une case ferme la banque.
- Partition : 282 -> 402 points ; plafond d'interligne 6 -> 8 (12 pour une voix seule ou un pupitre) ; colonne des noms
  176 -> 164 (x, M, S de 20 plus pres du nom).
- Batterie (EditeurCommun.h, `pasDePercussion`) : une portee de cinq lignes, chaque instrument a sa place (Weinberg, PAS
  1994 : kick 1er interligne, caisse 3e, toms selon leur hauteur, ride sur la ligne du haut, charley au-dessus, crash sur
  la ligne supplementaire, charley au pied dessous) ; mains hampes en haut, pieds hampes en bas, ligatures par temps et par
  voix ; secondes d'une meme hampe decalees en alternance ; tetes reduites pour ne jamais se toucher (rayon au plus
  0,4 x l'ecart entre deux frappes voisines, 2,2 au moins) ; interligne de la batterie 8 (84 points de rangee au moins).
  L'info "Mesure 7/8 : joue ..." passe sous le nom de la voix.
- Mesure (`etapeBA2`, imprimee) : partition 402 points, interligne 4,0 (sept voix), case 200 points, batterie 8,0 ;
  0 chevauchement de tetes de batterie (48 frappes, boites reelles comptees, decalages compris).
- Tests : etapeBB (grille fermee par defaut, bouton au coin, champ sur les chiffrages, Echap la referme), etapeBA3
  (palette 52, suggestions dans le panneau), etapeBA1 et XM (nom a droite du potard), interface (un emprunt cache reste
  joignable par "+N"), etapeBA2 (batterie sans chevauchement, plafond de la voix seule).
- Relecture par un second agent. Corriges : bouton Grille qui couvrait "Annuler la note" (deplace en haut des Clip) ;
  focus perdu au clic sur une suggestion (Echap et Entree) ; hampes des pieds et crash hors de la rangee ; places des
  cymbales decalees d'un cran ; compteur de chevauchement trop indulgent ; emprunts caches sans acces (menu "+N") ;
  panneau et message de refus sous la banque ; focus du champ a l'ouverture ; noms de macros serres ; tete fantome
  detachee de sa hampe ; secondes en serie ; texte de mesure sur les cymbales ; code mort (ligneDePercussion).
- Limites : en batterie x4 (triples croches sur une case courte), les tetes tombent au plancher (2,2) et peuvent se
  toucher ; une seule ligature par groupe (pas de double barre pour les doubles croches), comme avant ; grille ouverte,
  les chiffrages des premieres cases ne s'ouvrent plus au clic (la refermer).
- Captures : `docs/captures-ba4/` (chef 75, 100, 150 % ; pupitre ; case ouverte ; grille refusee ; voix seule). Avant :
  `docs/captures-bg/`, capture de Fx dans la conversation.
- Test qui echoue en local seulement (deja avant ce changement, sans lien avec l'interface) : "liste : fx-mineur-plus ...
  la jouee reperee" (attente de 20 s sous xvfb) ; a surveiller sur Actions.
