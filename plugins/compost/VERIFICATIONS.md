# Compost : verifications par etape (deplace de FICHE.md)

Deplace de FICHE.md, section "Comment on verifie", le 2026-12-09 (etape CA de la chaine 8 : allegement). Ce que les
tests verifient, etape par etape, de W (chaine 5) a BH (chaine 7). Les tests eux-memes : `tests/routage_tests.cpp`
(fonctions `etape...`) et les tests du moteur (`moteur/tests/`). Les etapes de la chaine 8 restent dans FICHE.md.

Etape W (0.1.11) : rangs des reglages (partie 33e, batterie 48e, redemarrage 49e, muets 50e a 54e) et device Max ;
etat 0.1.10 rouvert (Mesure, rien de muet, toutes les portees, patron de batterie garde) et etat 0.1.11 relu ;
redemarrage Instantane, Mesure et Cycle dates a l'echantillon, sans note pendue ; table sans effet sur le role prise
sans couper ; muet en lecture (coupe, silence, reprise, aucune allocation), en "4 voix", suivi par un pupitre et renvoye
au chef ; batterie de l'Ecoute audible, bornee, deterministe, sans allocation, silencieuse a l'arret ; modele de la
partition (accords par case ou par frappe, lignes de basse, d'arpege, de melodie, frappes ; orthographe juste) ;
interface du chef et du pupitre (bandeau, cinq portees, clic = role, selecteur, haut-parleur, x et +, taille 50 %).

Etape WB (0.1.12) : reglages d'une instance neuve (arpege 1/4, 1 octave, gate 10 % ; basse rejouee ; melodie sans
ornement, ambitus au plus bas) et `communes_basse` 55e ; etat 0.1.11 rouvert (la basse prend la valeur de `communes`,
arpege et melodie gardes, memes notes) ; notes communes de la basse en lecture (Rejouees attaque a chaque case, Tenues
prolonge, les accords ne changent pas) ; echelles des curseurs (chaque motif et chaque patron une fois, du simple au
dense) ; interface du chef (cinq curseurs, menus et clips au meme niveau, curseur vers reglage et retour, clic sur un
nom = role sans que rien ne bouge, phrase de la conduite, palette, case choisie sans saut, suggestions attenuees puis
remplacees, cible du glisser, accord pose, accord refuse, case lachee) et du pupitre (son motif seul, pas de selecteur,
rien de grise). Les tests d'avant tournent avec les reglages des 0.1.x (le banc les remet).

Etape X (0.1.13) : `forme` 56e et `enchainer` 57e ; la banque est la liste du navigateur du moteur ligne a ligne (pop
rock, puis aucune etiquette = tous les styles) ; recherche (accords a la suite, debut de chiffrage, majuscules) ;
etiquettes (clic = 100 % ou 0 %, poids partiel montre) ; Boucle (8 parties, clic) ; forme couplet-refrain avec pont
(parties dans l'ordre, refrains partages, clic, pad) ; menu des formes classe par styles ; mise en page (forme, tonalite
et mode, banque au-dessus du selecteur, partition d'au moins 300 points) ; pupitre sans forme ni banque ; etat 0.1.12
rouvert (Boucle, progression, emplacements) ; Enchainer en lecture, redemarrage Instantane, cycles de 2, 3 et 4 cases :
la basse de chaque mesure est celle de la partie attendue, case par case, sur la forme entiere puis la reprise.

Etape XM (0.1.14) : `macro_1` a `macro_8` aux rangs 57 a 64 ; pages par defaut, macros posees sur leurs reglages ;
assignation (plage, sens inverse, deux reglages, 6 au plus, retrait) ; apprentissage par un geste (pas une macro) ;
l'hote gagne, un reglage tire reste au geste, les ecritures du plugin ne comptent pas ; changer de page ne change aucun
reglage ; etat (page et assignations gardees, rien ne s'applique au rechargement), etat d'avant XM, arbre abime ; de
seme (deux instances, memes valeurs), annulable exactement, rejouable, macro libre immobile ; interface (bandeau sous le
bandeau superieur, potards relies, detail, Assigner puis un geste, Min / Max, retrait, de et Annuler, pupitre).

Etape Y (0.1.15) : instance neuve a 4 mesures (melodie et batterie remplissent le cycle) ; lecture a 4 mesures sans
attaque hors des debuts de case ; gate a 50 % (memes attaques, notes de moitie) ; duree par case (memes accords et
memes voix, accord de 2 mesures pas rejoue, notes communes tenues au-dela) ; 1/2 et 4 mesures dans un cycle, refus
au-dela de 64 cases ; 4 mesures et une case de 2 (toutes les lignes jouent) ; motif par case ; lecture d'un chef avec
une case de 2 mesures et une case en croches (rien au milieu de l'accord long, rien ne pend) ; etat 8 relu, etat 7
comme avant ; interface (menus de la case relies). Les tests d'avant remettent 1 mesure (`reglagesDAvantY`).

Etape YB (0.1.16) : moteur, chaque jeu dessine (dates, notes de l'accord, forces, pedale liee, tumbao qui n'anticipe
qu'avant le changement, deux accords par mesure, MusicXML plein, deterministe) ; vitesse de la batterie (x1 = lecture
d'avant, x2 et x4, /2 et /4, reprise par section, remplissage a x1, refus d'une vitesse inconnue). Plugin
(`etapeYB`) : basse_jeu garde ses 6 premieres valeurs, batterie_vitesse 67e reglage, emplacements et pupitres, chaque
jeu dans la table et le registre, x2 / x4 / /2 dans la table, etat relu et etat sans vitesse en x1, menu par familles
et curseur relies.

Etape Z (0.1.17) : moteur (`voix`, notes imposees : voix du haut deplacee et portee sans erreur, meme critique, sans
voix, refus nommant la regle et la raison, accord tenu ; `recette`, champ `voix.imposees` lu, applique et refuse).
Plugin (`etapeZ`) : note jouee a chaque passage de sa case avec les memes accords, recette du chef, refus hors de
l'accord et pour la basse, etat relu et etat abime, note qui dort sous un autre accord et revient, Annuler et liberer,
pupitre, interface (aimantation, depot, cercle, refus dit) ; rendu `z-note-imposee`.

Etape ZM (0.1.18) : moteur (`melodie`, quatre densites x sept formes sur la recette pop et rondes, sur cinq recettes
x 4/4 et 3/4 avec et sans basse : toutes les proprietes de la melodie ; les defauts redonnent la melodie d'avant ;
rondes, une note par mesure ; chaque forme change le rythme, la sentence accelere et differe de aaba ; notes de
passage presentes, de leur type, jamais sur un temps fort, deterministes ; silences sans bouger les attaques ni les
fins de phrase ; liees sans perte de duree ; glide court entre notes differentes ; refus de recette). Plugin
(`etapeZM`) : cinq reglages apres tous les autres (72), defauts, emplacements et pupitres ; toutes densites et formes
dans la table ; rondes, liees et glide dans la table ; etat garde, etat 0.1.17 relu (Croches reste Croches) ; forme et
glide entre chef et pupitre ; interface (etendue en notes, rangee de la melodie dans la fenetre, curseur des rondes aux
croches) ; huit rendus `zm-*`. Etape AF : moteur (`compost_moteur`, test "ornements" : quantite 0 sans
effet, appoggiature d'un degre au-dessus resolue dans l'accord, note ajoutee neuvieme ou sixte dans la gamme jamais
doublee, anticipation une croche avant, une hauteur une note a la fois, deterministe, plus de quantite garde les
ornements d'avant, recette lue et refusee hors bornes, export d'avant a l'octet a 0 %) ; mesures
(`compost_moteur_ornements --verifier`, `recettes/ecoute/mesures-af.md`) ; plugin (`etapeAF` : deux reglages en fin
de liste, defauts, emplacements, pupitres ; recette ; table ; la lecture joue le clip pour les quatre types, plaque et
gallop, rien ne pend ; etat).

Etape AG (0.1.25) : moteur (`compost_moteur`, test "ternaire" : calcul commun (seconde croche a 2/3, doubles croches,
temps immobiles, swing a moitie, triolets et fins de shuffle immobiles, jamais deux fois) ; recette sans ternaire =
export d'avant a l'octet, partition ecrite droit ; swing de la batterie seule et basse calee sur le kick ; fantomes a
35 % = batterie d'avant, a 0 % seuls les fantomes se taisent, a 100 % force d'une frappe ; charley ouvert dans l'ordre
4, 2, 3, 1 sans doublon ; dates des nouveaux jeux ; chaque jeu exporte en MusicXML plein et deterministe) ; mesures
(`compost_moteur_rythme --verifier`, `recettes/ecoute/mesures-ag.md`) ; plugin (`etapeAG` : quatre reglages en fin de
liste (77 a 80), defauts, emplacements, pupitres, 26 jeux de basse au menu, etat ; table ternaire (basse, arpege,
batterie, motif au tiers de temps, lignes triees) ; swing de la batterie seule, basse en Suit avec lui ; fantomes et
charley dans la table ; dix jeux dans la table ; la lecture joue le clip en ternaire, rien ne pend).

Etape AH (0.1.26) : moteur (`compost_moteur`, test "groove" : gabarits (MPC 54 et 66 %, croches immobiles, temps 2 et 4
seuls en arriere / en avant, hierarchie des forces, ordre des doubles croches garde, aucun = notes identiques) ; calage
de la melodie (caisse claire quittee vers le contretemps d'avant, fenetre d'une double croche, fin de phrase gardee,
jamais dans la case suivante, raisons au meme rang) ; recette : groove aucun = export d'avant a l'octet, MPC 58 % change
l'export et pas la partition ; accords sur les accents de la batterie, refuses sans batterie ; melodie sur la batterie
rock : moins de caisse claire, aucune note perdue, libre = la melodie d'avant) ; mesures (`compost_moteur_accents
--verifier`, `recettes/ecoute/mesures-ah.md`) ; plugin (`etapeAH` : trois reglages en fin de liste (81 a 83), defauts,
emplacements, pupitres, etat ; table : groove aucun identique, MPC 66 % sur l'arpege, Accents plus forts et plus doux ;
accords sur les accents ; melodie qui quitte la caisse claire).

Etape AI (0.1.27) : moteur (`compost_moteur`, test "modulation" : tons voisins de do majeur et la mineur, armatures a une
alteration au plus, pivot do -> sol (IV) et retour (ii), cases de passage pour 2, 4 et 8 cases, homonyme sans pivot,
meme ton sans passage, partie en sol composee (premier accord commun, re majeur, derniere case sol majeur), garder,
directe, champs refuses, rapport) ; mesures (`compost_moteur_modulation --verifier`, `recettes/ecoute/mesures-ai.md`) ;
plugin (`etapeAI` : deux reglages en fin de liste (84, 85), defauts, emplacements, premiere partie toujours Reglee, ton
voisin applique, etat ; table IV V/I I V/IV en sol depuis do, premiere case commune, derniere case dominante de do ;
directe ; 7 modes x 10 tonalites x 3 passages x 4 longueurs, tout se compose).

Etape AJ (0.1.28) : moteur (`compost_moteur`, test "critique" : remarques de la conduite des voix, licences ecartees,
notices (P, C, I, absente), reparations (laisser en dernier, aucune qui ajoute une erreur, deterministes, la conseillee
tient son bilan), melodie (un avis = une remarque), composition echouee) ; mesures (`compost_moteur_critique --verifier`,
`recettes/ecoute/mesures-aj.md`) ; serveur MCP (`compost_mcp` et `compost_mcp_sdk` : `critiquer_composition`,
appliquer, recette donnee intacte, refus) ; plugin (`etapeAJ` : reglage Critique en fin de liste (86), non automatisable,
hors emplacements, etat ; remarques rangees dans la table (plafond 48, une par regle et par case, UTF-8 entier, licence
ignoree) ; 7 modes x 6 graines : regle connue, role a portee, case valide, deterministes ; voyants dessines, info-bulle
(remarque, regle, niveau, source), Masquee, pupitre).

Etape AO (0.1.33) : moteur (`compost_moteur`, test "contrechant" : regles dans la base ; recette (jeu inconnu,
contraire hors bornes, champ inconnu) ; sans melodie, ligne de notes guides ; 3 jeux x 2 places : une note a la fois,
au-dessus de la basse, jamais de l'autre cote de la melodie, raisons contrechant-*, aucune erreur du critique ; Longues :
attaques aux changements d'accord ; Complementaire : il ne bouge que quand la melodie tient ; Reponse : jamais sur une
attaque de la melodie ; notes guides ; contraire 1 contre 0 ; deterministe, canal 6 a l'export, table des sorties,
rapport ; une ligne posee a l'octave de la melodie : critique et critiquerPiece la signalent) ; mesures
(`compost_moteur_contrechant_mesures --verifier`, `recettes/ecoute/mesures-ao.md`) ; plugin (`etapeAO` : cinq reglages
en fin de liste (contrechant au 106e), defauts, suivis, hors emplacements, etat, device Max ; Batterie, Nappe et
Contrechant s'excluent, `partie` l'eteint ; table (une note a la fois, sous la melodie ; Notes longues ; Dessus) ; piste
sur le canal 6 seul, memes notes en blocs de 512 et 97, aucune note pendue, aucune allocation ; Tous les roles et muet ;
clip ; portee sous la Melodie et reglages visibles, captures). Essai dans Live : `ESSAI-LIVE.md`, "Etape AO".

Etape AN (0.1.32) : moteur (`compost_moteur`, test "nappe" : recette (bornes, champ inconnu), 3 a 6 voix x 3 ouvertures
x 2 places : sons de l'accord seulement, tous presents, aucun unisson, registre ; ecart croissant de Serree a Large ;
conduite (3 demi-tons au plus par voix en Serree) ; Tenue : notes liees, jamais rejouees a la suite ; Par accord, Par
mesure ; deterministe, canal 5 a l'export, rapport) ; mesures (`compost_moteur_nappe_mesures --verifier`,
`recettes/ecoute/mesures-an.md`) ; plugin (`etapeAN` : six reglages en fin de liste (nappe au 100e), defauts, suivis par
les pupitres, hors emplacements, etat ; Nappe et Batterie s'excluent, `partie` l'eteint ; table (4 voix, registre,
notes liees, Par accord 4 x 4) ; piste Nappe sur le canal 5 seul, memes notes en blocs de 512 et 97, aucune note pendue
a l'arret, aucune allocation ; Tous les roles et muet ; clip ; portee sous les Accords et reglages visibles, captures).
Essai dans Live : `ESSAI-LIVE.md`, "Etape AN".

Etape AK (0.1.29) : moteur (`compost_moteur`, test "messages" : noms et numeros, formes des courbes et bornes, ducking
(descente, retour quadratique, raccourci, tour suivant), grille et changements seulement, kicks d'une ligne, recette et
export (CC sur la piste du role, descente a chaque kick de l'export, deterministe, rien d'actif = export d'avant a
l'octet), refus) ; mesures (`compost_moteur_messages --verifier`, `recettes/ecoute/mesures-ak.md`) ; plugin (`etapeAK` :
12 reglages en fin de liste (86 a 97), defauts, suivis par role, hors emplacements, etat ; aucun message par defaut ;
ducking a chaque kick et retour, memes messages en blocs de 512 et de 97, au plus 32 par noire, 127 a l'arret, clip
glisse, batterie muette, Vague de 0 a 127, Tous les roles par canal, l'Ecoute suit le CC 11 ; bouton Regler de chaque
role ton, pupitre ; active en lecture sans rafale ; changement de numero). Essai dans Live : `ESSAI-LIVE.md`, section "Etape AK".

Etape BB (0.1.37, moteur 0.34.0) : moteur (`compost_moteur`, test "grille" : barres, retours a la ligne, sans barre ;
"." et "%" (tenu, rejoue) ; V7/V, V65, V4-3, o ; moderne et repli ; erreurs nommees (caractere en UTF-8, mesure, attendu) ;
ecriture au plus court, "%", une seule mesure ; ecrire puis relire, dans les deux ecritures ; recette avec "grille" = meme
MIDI qu'en "progression", mesures donnees, refus ; aller-retour sur toutes les recettes du depot et d'ecoute : la grille
de chaque section relue redonne ses accords, et chaque section ecrite en "progression" posee en grille redonne le meme
MIDI, a l'octet) ; ligne de commande (`compost grille`, `--grille`) ; plugin (`etapeBB` : grille -> cycle (nombre,
durees, "?" libre), refus nommes, moderne ; grille posee puis relue du cycle joue a l'identique ; une case changee la
reecrit ; refus sans rien changer ; le reglage Chiffrage ; champ sous la partition, Entree, message, Echap ; rien sur un
pupitre ; captures).

Etape BC (0.1.38, `etapeBC`) : l'export du cycle se relit (tempo, mesure, chaque piste = le clip du role sur son
canal, meme fichier a l'octet ; tous muets : refus et message) ; le transport interne fait jouer le chef sans hote
(silence a l'arret, Ecoute audible et bornee, position au tempo, changement de tempo et de mesure, arret sans note
tenue) ; l'en-tete de l'application n'a pas Chef | Pupitre ; captures de l'application a 75, 100, 150 %.

Etape BA4 (0.1.43, `etapeBB`, `etapeBA2`, `etapeBA3`, `etapeBA1`) : grille fermee par defaut, son bouton au coin de la
partition, champ sur la rangee des chiffrages, Echap la referme ; palette d'une rangee (52), suggestions dans le panneau
de la case ; macros de 56, nom a droite du potard ; batterie en notation standard sans tete qui en touche une autre
(compteur `chevauchementsBatterie` a 0) ; mesure imprimee (hauteur de la partition, interligne, largeur d'une case).

Etape BG (0.1.42, `etapeBG`) : coupe par defaut, adresse lue (et fausses refusees) ; paquets OSC 1.0 relus octet par
octet ; un recepteur de test (prise UDP locale) pendant 4 s a 140 BPM en Tous les roles : depart puis arret, 10 temps
qui se suivent avec le tempo, accords avec chiffrage, fonction et tension, autant de notes OSC que de notes MIDI (basse,
accords, melodie, batterie), rien de perdu, aucune allocation dans processBlock ; Essai recu ; coupee en lecture : l'arret
en dernier et aucune note restee allumee, puis plus rien ; rallumee en lecture : depart et accord en cours ; 3/4 : trois
temps par mesure ; pupitre : ses notes seules ; export hors temps reel : rien ; etat garde, etat d'avant coupe, preset rappele sans effet ; fonction et tension de chaque case de la table
(i = T, V = D) ; Preferences : menu, adresse, refus, Essai actif seulement allume, chef et pupitre.

Etape BH (0.1.44, `etapeBH`, moteur `accordage` et `compost_moteur_accordage_mesures`) : accordages lus (et mal ecrits
refuses : classe en double, rapports decroissants, `tempere` reserve, naturel hors division) ; ecarts par degre (5/4 =
-13,69 cents, 19 pas : fa# 9 pas sous solb 10 pas) et par ton (orthographe du mode, tonique) ; MTS aller-retour a 0,007
cent pres sur 128 touches ; export tempere identique a l'octet, export juste = deux messages MTS de plus, relus egaux aux
ecarts. Plugin : reglages en fin de liste, sauves et relus, la sortie a l'instance ; table du chef accordee (la mineur
juste : do +15,64) ; tempere = sortie d'avant ; MPE : zone annoncee, chaque note sur un canal membre libre avec la molette
de son ecart, batterie sur 10, aucune allocation, rien de pendant a l'arret, au contournement ni au retour au tempere ;
molette par canal : melodie seule juste, glissade coupee, accords comptes "au plus pres" ; Preferences chef et pupitre.
Mesure (151 recettes d'ecoute, ecart moyen au pur des tierces majeures / mineures / quintes des accords) : tempere 13,7 /
15,6 / 2,0 cents ; 19 pas 7,6 / 0,2 / 7,2 ; 31 pas 1,0 / 6,0 / 5,2 ; juste 0,2 / 3,0 / 3,6 (16,6 % des quintes a plus de
10 cents : le ii). Ecoute : `recettes/ecoute/mp3/bh-accordages.mp3`.

Etape BF (0.1.41, `etapeBF`, regle 21) : douze presets d'usine aux identifiants stables, chaque reglage nomme se lit ;
preset de tous les roles sauve, reglages et cases changes, rappele : memes reglages, memes cases, meme table ; le fichier
ne garde ni Chef/Pupitre, ni la sortie, ni la taille, et le rappel ne les change pas ; texte sauve, relu, resauve :
identique ; preset de la basse : seuls ses reglages reviennent ; nom pris (refus, puis Remplacer), nom vide, renommer
(fichier et nom courant), renommer vers un nom pris, preset d'usine non renommable ; pupitre : tous les roles refuse,
un role rappele ; preset d'un etat 8 converti, reglage absent a son defaut, reglage inconnu ignore, textes faux refuses
sans rien changer ; nom du preset courant garde dans l'etat ; chaque preset d'usine n'allume que son style et change la
piece ; editeur : menu (usine, les miens, actions), rappel par le menu, panneau Sauver (nom propose, Remplacer, ferme
apres ecriture), Renommer, pupitre limite a son role.

Etape BE (0.1.40, `etapeBE`, moteur `retouche` et `compost_moteur_retouche_mesures`, regle 21) : chaque ligne exportee
par Clip puis relue redonne la meme ligne (basse, arpege, melodie, nappe, contrechant, batterie) ; les accords relus
redonnent les memes chiffrages et les memes voix ; une melodie changee est jouee telle quelle et le contrechant change ;
la retouche reste dans l'etat (une ligne illisible est oubliee) ; annuler revient a la piece d'avant ; clip abime,
pupitre, clip que la fenetre vient d'exporter : refus nommes. Moteur, sur les recettes d'ecoute exportees puis relues :
100 % des notes des lignes retrouvees et 100 % des pistes reexportees identiques, 98,5 % des accords reconnus (memes
sons ; ornements d'accords : 75 %), 98,5 % des notes d'accords rejouees apres la retouche.

Etape BD (0.1.39, `etapeBD`, regle 21) : grille .txt enregistree puis rouverte sur un autre chef (meme grille, memes
cases ; une mesure par ligne en CRLF ; grille fausse refusee, chef inchange) ; recette .json enregistree (lue par le
moteur, tempo et mesure du transport) puis rouverte (meme recette a l'octet, meme table composee) ; recette fausse et
clip .mid refuses avec un message ; recette de deux sections : la premiere devient le cycle, la seconde est nommee ;
note imposee rendue ; recette illisible en 3/4 non ecrite ; cycle de 9 refuse ; accents des accords gardes ;
toutes les recettes d'ecoute s'ouvrent (ou sont refusees avec un message) et la recette du chef est stable a
l'aller-retour.
