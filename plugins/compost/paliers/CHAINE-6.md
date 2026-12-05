# Compost : chaine 6 (revision du 05/12 : audit, beaute musicale, rythme, expression)

Revisee par Claude le 05/12/2026 vers 4 h dans la conversation DROZ LAB, a la demande de Fx, apres son essai de la
0.1.18 (DECISIONS.md, "Retours de Fx sur la 0.1.18") et un audit en trois volets (plugin, moteur, exploitation) dont
le resume est plus bas. Remplace la version du 04/12 (etapes AA a AH, reprises ci-dessous sous d'autres lettres).
Un retour de Fx qui arrive pendant la chaine fait foi sur cette consigne : l'etape le suit et le note.

Priorite (reponse de Fx du 05/12 a 3 h 43, question 4 c) : l'interface d'abord (etapes AA, AB, AB2), puis la beaute
musicale (AC a AE), puis le rythme et l'expression. Reponses aux questions 1 a 10 : DECISIONS.md, section "Reponses de
Fx aux questions de CHAINE-6.md" ; elles remplacent les SUPPOSE ci-dessous.

## Audit du 05/12 (Compost 0.1.18, main efc1854)

Etat sain : main vert, release 0.1.18 complete (installeur Windows), processBlock propre (TryLock seulement, pas
d'allocation), note-off garantis (arret, saut, boucle, role, muet, mesure, contournement), FICHE et reglages alignes,
version_etat 9 avec lecture tolerante. Tests : compost_routage couvre chaque etape W a ZM.

Ecarts aux decisions :
- Pupitre : toutes les portees restent visibles (les autres en gris), alors que le retour 2 du 03/12 dit "un pupitre
  n'affiche que sa voix" (src/PluginEditor.cpp vers 1015).
- Curseurs crantes : Duree, Duree de cet accord et Phrase restent en menus (la continuite des Sets permet de reordonner).
- Clic sur une portee : il change le role JOUE de la piste (partie), meme pour ecouter une note : piegeux en jam.
- Sortie "4 voix" : ne sort que basse et accords, alors qu'il y a cinq roles.
- Ecoute a 0 % par defaut : le clic sur une note est muet a la premiere ouverture sans synthe.
- Bandeau des macros en 11 points (minimum 12, PALIER-4.md 4.11) ; noms vus par l'hote pas alignes sur l'interface
  (melodie_ambitus "12 dt" sous "Ambitus") ; anciens reglages muets (role, style, surprise, rythme) encore automatisables.

Problemes de code :
- Macros appliquees par la minuterie a 20 Hz : l'automation d'une macro ne suit pas un rendu hors temps reel (regle
  "l'export sonne comme l'ecoute").
- tableVue() copie la table (environ 160 Ko) sous verrou, 15 appels dans l'editeur dont deux par mouseMove : lenteur
  sur le X13, pile chargee. Corriger par un cache rafraichi quand le numero de table change.
- Fichiers trop gros : PluginEditor.cpp (4049 lignes, constructeur de 565), PluginProcessor.cpp (2884,
  setStateInformation de 270), Chef.cpp (1958).
- reglagesDuRole ignore les 5 reglages de ZM ; versionMoteur reste 0.18.0 malgre Z et ZM ; tableau des paliers et
  resume des decisions de NOTES.md perimes.

Moteur et musique (verifie sur des sorties) :
- Melodie : sur p-eolien-quatre-roles, 19 notes sur 3 hauteurs pour un ambitus de 12 demi-tons ; 13 a 55
  doublures ou croisements avec la voix haute des accords sur 4 mesures. Cause : le registre de la melodie (60 a 79)
  recouvre le soprano des accords, la fenetre est centree sans tenir compte de la voix haute realisee, et le critique
  ne signale qu'apres coup. Fenetre toujours "re#4 a re#5" quelle que soit la tonalite. Velocite fixe (85) : aucune
  dynamique de phrase ; trois velocites fixes pour toutes les lignes (110, 85, 30), non sourcees.
- Progressions : modele de trigrammes en boucle qui ignore la place dans la phrase ; pas de cadence placee ; rythme
  harmonique uniforme. "Jamais deux fois le meme accord de suite" reste une regle stricte (Fx en doutait le 02/12),
  et les tables fusionnent les repetitions a la source.
- Forme : une forme ne fait que nommer les parties (couplet et refrain sans profil d'energie, de densite, de cadence).
- Absents du plan : modulation, courbe de tension (decidee le 01/12), critique visible dans le plugin, Compost en
  application autonome, grille texte en degres, adaptation aux retouches faites dans Live.
- Constantes de l'arche melodique non sourcees ; "surprise-inclinaison" decrite comme validee alors que Surprise est
  barre ; aucun test ne mesure la qualite (etendue utilisee, sommet, melodie au-dessus des accords).
- PR 107 et 126 : contenu deja sur main ou perime, a fermer (fait par l'etape AA).

## Questions pour Fx (05/12, option recommandee en premier, suivie en SUPPOSE jusqu'a la reponse)

1. Clic sur une portee : a) il choisit la portee affichee et ses reglages, le role JOUE se change par un geste
   explicite (double-clic sur le nom, ou le menu du bandeau superieur) ; b) garder : le clic change le role joue.
2. Pupitre : a) sa seule portee, comme decide le 03/12 ; b) les autres en gris (actuel).
3. Meme accord deux cases de suite : a) permis, avec une probabilite mesuree par style (tables refaites sans fusion
   la ou les durees existent) ; b) seulement a la main (actuel).
4. Priorite : a) beaute musicale (melodie, cadences, tension, forme), puis rythme, puis expression ; b) rythme
   d'abord ; c) interface d'abord.
5. Ornements d'accords (ancienne 21) : a) les trois (appoggiature, note ajoutee, anticipation) au hasard seme ;
   b) menu du type + quantite ; c) notes ajoutees seulement.
6. Batterie (24, 25) : a) Swing et Force des fantomes, Ternaire pour toute la piste ; b) a + Ouverture du charley ;
   c) Swing seul.
7. Basse (26, 27) : a) ajouter doubles croches roulantes (trance) et croches pointees, garder les rythmes deduits ;
   b) assez de jeux.
8. Ecoute par defaut : a) 30 % ; b) 0 %.
9. Sortie "4 voix" : a) elle sort tous les roles poses, renommee "Tous les roles" ; b) renommee "Basse + accords".
10. Pause pour tester : a) le veilleur ne lance plus d'etape apres dimanche 06/12 12 h (Paris), celle qui tourne
    finit ; b) 14 h ; c) jusqu'a ce que Fx coupe.

## Regles, methode, autorisations

Celles de `CHAINE-5.md` restent en vigueur a l'identique : regles d'enchainement 1 a 16 (taches sans heure, verrou,
garde d'ordre, veilleur toutes les heures qui lance la premiere etape sans PR fusionnee, une seule etape a la fois,
fusion automatique activee des la PR ouverte, notes de Fx sur Regis lues en AVANT TOUT) et section "Methode,
autorisations, decisions, refus" (sources lues et datees, droz::ui seul, etat versionne et tolerant, identifiants
stables, tests, pluginval niveau 5, captures comparees a `docs/habillage.png`, MP3 quand le son change, relecture par
un second agent, FICHE.md et NOTES.md dans la meme PR, version au patch suivant). Continuite des Sets : pas exigee.
Ajouts du 05/12 :
17. Chaque etape qui touche la musique ajoute au moins un test de MESURE (pas seulement de contrainte) : ce qu'elle
    ameliore se chiffre sur les recettes de `recettes/ecoute/` avant et apres (tableau dans la PR et dans NOTES.md).
18. Jusqu'au retour detaille de Fx du 06/12, seule l'etape AB2 retouche la mise en page (premiere tranche de
    l'epuration, d'apres les decisions deja prises) ; ailleurs, un nouveau reglage prend la place la plus simple dans
    le bandeau de son role.
19. Pause pour tester (question 10 b) : le veilleur ne lance aucune NOUVELLE etape apres le dimanche 06/12 a
    14 h, heure de Paris (une reprise d'etape commencee, oui). L'etape qui finit apres le dimanche 06/12 a 11 h ecrit
    en tete de NOTES.md "Ou en est la chaine 6" (etapes faites, version a installer, quoi ecouter, questions ouvertes)
    et envoie une notification push a Fx (trois lignes). La chaine reprend quand Fx le dit, a la premiere etape sans
    PR fusionnee.
20. Les reponses de Fx aux questions ci-dessus arrivent dans DECISIONS.md par la conversation ou par sa boucle
    (lire_reponses) : chaque etape les relit en AVANT TOUT et suit la reponse, pas le SUPPOSE.

## Etapes (dans l'ordre ; ancienne lettre du 04/12 entre parentheses)

- **AA** (fx/compost-audit-correctifs) : corrections de l'audit, sans changer la mise en page. Cache de la table dans
  l'editeur (plus de copie par evenement souris) ; macros appliquees aussi en rendu hors temps reel (cibles calculees
  dans processBlock a partir d'une copie atomique des plages, ou a defaut appliquees au debut de chaque bloc quand
  isNonRealtime() ; test d'export) ; questions 1, 2, 8 et 9 selon la reponse ou le SUPPOSE ; Duree, Duree de cet accord
  et Phrase en curseurs crantes (valeurs reordonnees) ; macros en 12 points ; noms et textes vus par l'hote alignes sur
  l'interface ; anciens reglages muets non automatisables (identifiants gardes) ; reglagesDuRole complete ; un seul
  releverEntrees ; versionMoteur monte et suit les etapes ; NOTES.md (tableau des paliers, resume des decisions) a
  jour ; PR 107 et 126 fermees avec un mot, branches supprimees. Decoupe sans changement de comportement :
  PluginEditor.cpp en un fichier par composant (Cycle, Selecteur, ListeProgressions, BandeMacros, Crans), conversion
  des etats de PluginProcessor.cpp dans Etat.cpp ; captures identiques avant / apres a part les corrections.
  Tests de proprietes pour les nouveautes W a ZM (notes imposees, formes de phrase, passage, silences, liees, glide,
  jeux de basse, vitesse de la batterie, assignations de macros).
- **AB** (fx/compost-proposition-epuree) : document et maquette seulement, pas de code du plugin. Inventaire ecran
  par ecran de la 0.1.18 (capture de chaque zone, chef et pupitre, 100 % et 75 %), ce qui encombre, ce qui se repete,
  ce qu'un compositeur sans culture DAW ne comprend pas (vocabulaire), et une proposition d'epuration : moins de
  controles visibles a la fois (reglages avances repliables par role), hierarchie typographique, alignements, espace,
  symetrie (gout de Fx), d'apres des references lues (Scaler 2, Cthulhu, Captain Chords, Ableton Live, iZotope,
  Cableguys ; sources datees). Maquette cliquable HTML autonome (cdnjs / jsdelivr seulement) avec les vrais noms et
  les vraies listes, publiee en artefact (outils claude-artifacts : list_types d'abord, type Design s'il existe), sinon
  dans `docs/maquette-epuree/index.html` et le Drive DROZ. Ajouter a `paliers/PALIER-5.md` (nouveau) : principes,
  avant / apres, questions a choix pour Fx. C'est la base de son retour du dimanche. Notification push a Fx avec le
  lien de la maquette (une ligne).
- **AB2** (fx/compost-interface-epuree-1) : premiere tranche de l'epuration, d'apres les decisions deja prises et la
  proposition de AB (sans attendre l'annotation de Fx, tout ce qui n'en decoule pas reste pour dimanche) : selecteur du
  role JOUE dans le bandeau superieur, a droite du titre (question 1) ; cliquer une portee choisit seulement la portee
  affichee et ses reglages, depuis n'importe quelle instance, chef ou pupitre (on edite les autres parties partout) ;
  pupitre : sa portee ouverte, les autres repliees en une ligne fine avec leur nom, un clic les deplie (question 2) ;
  reglages avances de chaque role repliables ; hierarchie typographique, alignements et espaces de la proposition AB ;
  verifier ce que AA a fait des questions 1, 2, 8, 9 contre DECISIONS.md et corriger (Ecoute a 0 % par defaut,
  question 8 b). Captures avant / apres a 75, 100 et 150 %, chef et pupitre.
- **AC** (fx/compost-melodie-registre) : la melodie chante au-dessus des accords. Registre cale sur la voix haute
  REALISEE des accords (la melodie au-dessus, sans doublure ni croisement sur les temps forts : contrainte a la
  composition, pas seulement critique) ; fenetre qui suit la tonalite et le mode ; arche reelle : un sommet par phrase
  (place d'apres les sources sur le point culminant, par exemple vers les deux tiers), l'etendue choisie vraiment
  utilisee ; dynamique de phrase (velocite qui suit l'arche et les temps forts, d'apres des sources sur l'expression) ;
  constantes de l'arche sourcees ou marquees SUPPOSE. Mesures avant / apres sur toutes les recettes d'ecoute :
  etendue utilisee, nombre de hauteurs, place du sommet, doublures et croisements (objectif : zero sur les temps
  forts). MP3 avant / apres.
- **AD** (fx/compost-cadences) : les progressions savent ou est la cadence. Position dans la phrase dans le tirage
  (fin de phrase : demi-cadence ou cadence parfaite selon la place, d'apres les sources et les tables), rythme
  harmonique qui peut accelerer vers la cadence (reglage simple, defaut d'apres le style) ; question 3 : la repetition
  d'un accord devient une probabilite mesuree par style (tables refaites sans fusion la ou Billboard et Rock Corpus
  donnent les durees ; ailleurs, interdiction gardee et notee) ; "surprise-inclinaison" remise au propre. Mesures :
  part des phrases qui finissent sur une cadence, par style, comparee aux corpus. MP3.
- **AE** (fx/compost-tension-forme) : courbe de tension et forme qui pilote la musique (decision du 01/12, jamais
  construite). Une courbe de tension par phrase et par partie, calculee (distance tonale, fonction, densite, registre ;
  modeles publies lus, par exemple Lerdahl, Farbood, Herremans et Chew), que tous les roles lisent (velocite, registre,
  densite, ouverture des voix). Chaque partie de la forme recoit un profil (energie, densite, type de cadence) : le
  refrain plus haut et plus dense que le couplet, l'intro et l'outro plus nues, d'apres les sources. Dans le plugin :
  un reglage "Energie" par partie dans la bande des parties (sans deplacer de bandeau). MP3 d'une forme entiere.
- **AF** (fx/compost-ornements-accords) (AA) : ornements d'accords (question 5 b : un menu du type, appoggiature, note
  ajoutee, anticipation, et un curseur de quantite). Moteur puis plugin. MP3.
- **AG** (fx/compost-ternaire-swing) (AB) : questions 6 b et 7. Ternaire pour toute la piste, Swing, Force des
  fantomes, Ouverture du charley ; basse : "elle merite plus de jeux" : inventaire large sur sources par style (trance
  roulante, croches pointees, octaves disco, slap funk, reggae one drop et steppers, dub, drum and bass, techno
  rolling, psytrance, house offbeat, hip-hop 808, walking jazz, latin, afrobeat, rock, metal...), ceux qui manquent
  ajoutes et testes. MP3 par reglage et par jeu.
- **AH** (fx/compost-grooves-accents) (AD) : grooves (decalages et forces par pas, gabarits publies) et grille
  rythmique commune : accords et melodie peuvent prendre les accents de la batterie et du motif (option par role),
  la melodie evite de doubler les attaques de la caisse claire quand c'est le style. Mesure : coincidences d'attaques
  entre roles. MP3.
- **AI** (fx/compost-modulation) : modulation et emprunts phrases. Le pont (ou une partie choisie) peut moduler :
  accord pivot, dominante secondaire, modulation directe, vers les tons voisins d'abord (sources lues), avec retour au
  ton principal avant la reprise ; dans le plugin, "Tonalite de cette partie" dans la bande des parties. MP3.
- **AJ** (fx/compost-critique-visible) : le critique dans le plugin, discret : un petit voyant par case ou par portee
  quand une regle est enfreinte, la remarque et sa source au survol, le niveau de savoir (prouve, convention,
  imaginaire perso) ; un reglage pour le masquer. MCP : un outil qui critique une composition entiere et propose une
  reparation.
- **AK** (fx/compost-messages-midi) (AE) : courbes de CC par role et sidechain / ducking MIDI. Essai dans Live decrit.
- **AL** (fx/compost-batterie-mesures) (AC) : batterie hors 4/4 (3/4, 6/8, 12/8, 5/4, 7/8), basse et kick suit.
- **AM** (fx/compost-pitch-bend) (AF) : pitch bend de la melodie, lettres de la forme de la phrase sur la portee.
- **AN** (fx/compost-nappe) (AG) : role Nappe. Retours de la fiche d'essai d'abord s'ils existent.
- **AO** (fx/compost-contrechant) (AH) : role Contrechant. FIN DE CHAINE : bilan, CHAINE-7.md (application autonome
  et grille texte en degres, retouches faites dans Live, palier 6), fiche Regis, notification a Fx (dont : couper le
  veilleur).

## Taches planifiees de la chaine 6 (creees le 05/12 depuis la conversation DROZ LAB, sans heure)

Identifiants dans le texte du veilleur (tache "Compost chaine 6, veilleur", reprise de celui de la chaine 5) et sur la
fiche Regis "generateur-harmonique". Taches de la chaine 5 desactivees.
