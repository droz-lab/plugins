# Compost : les decisions de Fx

Ce fichier fait foi pour Compost, avant `docs/METHODE.md` et les regles generales du depot, sauf les regles de
securite et de code temps reel de `CLAUDE.md`. Tout Claude qui travaille sur Compost le lit en premier.

Regle de tenue : une decision prise en conversation s'ecrit ici avant la fin du fil, datee, avec sa source. Une
decision qui en remplace une autre la barre (on garde la trace). Une supposition de Claude n'a rien a faire ici : elle
va dans les "Questions ouvertes" du palier, marquee SUPPOSE.

Sources : "plan" = plan d'architecture annote par Fx (Drive DROZ, Google Doc "Generateur MIDI harmonique - plan
d'architecture", annotations du 2026-12-01) ; "conv." = conversation du projet DROZ LAB ; "PR" = pull request.

## Methode et cadre

- 2026-12-01, plan. Ne pas suivre toute la methode Droz pour ce projet : seulement les regles qui suivent l'etat de
  l'art de la creation de plugins (temps reel, etat, tests, Verdict). Les contraintes comme le nombre de reglages ne
  sont pas gravees dans le marbre.
- 2026-12-01, conv. Plafond de reglages en facade du depot : 8 au lieu de 6, d'autres pages s'il faut d'autres jeux de
  controles (PR `commun:` 56). Pour Compost, l'interface se dessine par logique, pas par plafond.
- 2026-12-01, plan. Projet personnel pour l'instant : le droz-lab sert a la methode, a l'hebergement, aux sorties et
  a la relecture. Pas de dependance aux plugins de YoY et Zomban (Markov, Courbes) ; integrations et etat partage
  entre plugins Droz plus tard, quand les outils seront murs. Ne pas prendre Markov pour modele.
- 2026-12-01, plan. Preumdeug est trop peu abouti pour servir de pilote ; clips de jam et catalogue Droz trop
  rudimentaires pour servir de corpus. Terrains d'ecoute : tous en parallele.
- 2026-12-01, plan. Licence : gratuit avant tout, Claude tranche dans le respect du legal ; contacter des auteurs pour
  une licence gratuite sur demande est envisageable.
- 2026-12-01, conv. Claude pilote l'evolution du projet (ordre des etapes, chaine de taches planifiees, PR, fusion
  quand le Verdict est vert, fiche Regis), et previent Fx quand une machine doit etre allumee.
- 2026-12-01, conv. Les questions a trancher se posent a choix, dans les conversations du projet.
- 2026-12-01, plan. Machines : les memes outils iront sur Backup et X13 (pas seulement M2) ; Claude dit quand il faut
  allumer une autre machine. (Ajoute le 2026-12-02 a l'etape 1 du palier 2, relu dans les annotations du plan.)
- 2026-12-01, conv. Fx est pour l'instant le seul contributeur actif du depot : pas besoin d'attendre la relecture de
  YoY ou Zomban, y compris pour une PR `commun:`. Claude fusionne des que le Verdict est vert (la relecture par un
  second agent reste de mise). Les 8 reglages en facade sont dans main (PR 56).

- 2026-12-01, plan. A ne pas refaire, releve dans les plugins proches : le cable MIDI virtuel obligatoire et les
  fonctions centrales cachees au fond d'ecrans (Fx : "Effectivement"). (Ajoute le 2026-12-02 a l'etape 2 du palier 2.)

## Produit

- 2026-12-01, plan. Ordre : le moteur en bibliotheque d'abord, ecoute par des clips, puis le plugin par paliers.
- 2026-12-01, plan. Dans Live : un chef et des pupitres, une instance par piste. Live seulement (pas de Bitwig).
- ~~2026-12-01, plan. Pas de mini-DAW ni d'editeur interne : le piano roll de Live suffit.~~ Remplacee le 2026-12-02
  (voir "Partition" ci-dessous). Reste vrai : des clips generes par piste en Session ou en Arrangement, adaptatifs
  aux retouches a la main (conflits detectes, reparations proposees).
- 2026-12-01, plan. Assistant : critique deterministe + citations + Claude par MCP. Pas de modele local pour l'instant.
- 2026-12-01, plan. Trois niveaux de savoir affiches : prouve, convention, imaginaire personnel.
- 2026-12-01, plan. Distinguer les regles arbitraires d'une tradition (classique ou autre) de ce qui se fait
  aujourd'hui, et les regles "naturelles" qui servent le beau, a suivre a la lettre.
- 2026-12-01, plan. Repertorier les principaux systemes theoriques, mettre en place quelque chose de logique ; un
  profil utilisateur regle sur ses gouts. Demarrer sur l'evident, developper ce qui est pertinent.
- 2026-12-01, plan. Mode `fx-mineur-plus` (8 sons : mineur naturel + sensible), la dualite v / V7 au premier rang.
- 2026-12-01, plan. Skill "theorie Fx" (pas "theorie Droz") : propre a Fx, pas imposee a Droz.
- 2026-12-01, plan. Interessant, pour plus tard : mode suiveur pour le Sylphyo ; mode jam (dans Compost ou dans
  Maraboulegue) ; routes de modulation pour le DJ ; usage en cours de MAO a Uriage (profil debutant) ; OSC vers VJ et
  lumiere ; couche imaginaire partageable.
- 2026-12-01, conv. Nom de travail : Compost.
- ~~2026-12-01, conv. Styles : quatre familles (classique et savante, rock pop folk, jazz funk hip-hop, electro) et un
  profil personnalise, dont le mode de creation reste a trouver (pas un entretien).~~ Remplacee le 2026-12-02 (retour
  d'ecoute 6 : toutes les progressions dans un meme selecteur, le style suggere et filtrable).
- 2026-12-01, conv. Composer hors du DAW, rendu de partition complet, composition en notation : voulu, a cadrer.

## Notation

- 2026-12-01, conv. Chiffrage tout classique, lu dans le mode ; cas particuliers valides (deux septiemes degres de
  `fx-mineur-plus`, mineur naturel sans hausse automatique, pentatonique sans septieme).
- 2026-12-01, conv. Accords sans tierce dans le vocabulaire ; ecriture classique `V54`, `V74`, `V4-3` ; renversements
  en ecriture moderne (`V6sus4`) ; sans chiffrage classique etabli (`V5`, `Vsus2`), garder l'ecriture existante.
- 2026-12-01, conv. Envisage : un reglage du plugin pour basculer entre notation classique et moderne.
- 2026-12-01, PR 53. Partition : armature modale pour les modes d'eglise (re dorien sans alteration).

## Generation

- 2026-12-01, conv. Une progression part de la tonique et se rejoue en boucle par defaut ; ~~Surprise 0 = la plus
  probable, 0,5 = le style mesure, 1 = tout a egalite~~ (remplace le 2026-12-02 par le rang "Commune -> Rare", retours
  d'ecoute 2 et 7) ; pas de contrainte "accords tous differents".
- 2026-12-01, conv. Nombre de voix elastique selon le morceau et les roles poses ; Compost guide le choix.
- 2026-12-01, PR 54. Ecoute du palier 1 : progressions qui tiennent la route, consonantes, conduites et cadences qui
  collent ; feu vert pour le plugin.

- 2026-12-01, plan. Une composition tient dans un fichier texte (la recette) : tonique, mode, forme, progression de
  chaque section, reglages des roles, graine (Fx : "ok"). Une suggestion acceptee s'enregistre comme reglages et
  graine (section assistant, Fx : "ca me va"). (Ajoute le 2026-12-02 a l'etape 2 du palier 2.)
- 2026-12-01, plan. Un fil compositeur hors temps reel calcule une composition immuable ; hasard a compteur ; les
  notes ne sont pas des parametres de l'hote, elles vivent dans l'etat versionne ; peu de reglages automatisables
  (Fx : "ok", avec la mise en garde de ne pas trop se baser sur le Markov de YoY). Le plan parlait d'une permutation
  de pointeur ; la regle temps reel du depot (copie fixe sous SpinLock) s'applique. (Ajoute le 2026-12-02.)
- 2026-12-01, plan. Le bouton "humaniser" n'apporte pas de groove (Fx : "J'ai cette intuition depuis toujours") ; la
  tension depend surtout du volume, du registre et de la densite (Fx : "a penser correctement"). Pour les paliers 3
  et 4. (Ajoute le 2026-12-02.)

## Plugin 0.1 (palier 2)

- 2026-12-01, conv. Accords tenus au 0.1 ; le rythme vient au palier 3. ~~Rythme harmonique "un ou deux accords par
  mesure" (reglage secondaire, `paliers/PALIER-2.md`).~~ Remplace le 2026-12-02 (retour d'ecoute 8 : un systeme de
  strumming, des que possible).
- 2026-12-01, conv. Quatre voix realisees, roles Accords (3 voix du haut) et Basse (voix grave) ; plus tard, nombre
  de voix elastique selon les roles poses.
- ~~2026-12-01, conv. Graine automatisable et mappable dans Live, et bouton "Nouvelle".~~ Modifie le 2026-12-03 (retours
  sur la 0.1.5, point 5) : la graine sort de la facade et reste un parametre automatisable ; "Nouvelle" devient 🎲.
- ~~2026-12-01, plan. Presets : un parametre "emplacement" automatisable plutot que la liste de programmes VST3.~~
  Remplace le 2026-12-03 (retours sur la 0.1.5, point 6) : "Emplacement" devient le choix de la forme du morceau et de
  ses parties ; l'identifiant `emplacement` change de sens, "partie jouee" (`paliers/PALIER-4.md`, sections 3 et 6.3).
- 2026-12-01, plan. Hors Live, le chef seul sort aussi tous les roles sur des canaux separes, avec une table role vers
  canal modifiable (Fx : "ok" ; il n'a que Live, qui fusionne les canaux). (Ajoute le 2026-12-02 a l'etape 3 du
  palier 2 : au 0.1, sortie "les quatre voix", basse canal 1 et accords canal 2 ; la table modifiable viendra.)
- 2026-12-01, plan. Glisser-deposer : chaque role se depose en clip MIDI sur une piste, le chemin "je garde ce
  passage" ; plus tard, ecriture directe des clips dans le Set par l'API de Live (Fx : "ok"). Emplacements : le plan
  disait 8 ou 16 cases, Fx a repondu "ok" sans trancher ; 8 retenu par la fiche du palier 2. (Ajoute le 2026-12-02 a
  l'etape 4 du palier 2.)
- 2026-12-01, conv. En plus des progressions generees entieres : sequencer soi-meme ses progressions, accord par
  accord, avec des suggestions intelligentes selon les accords deja places. Il faut donc un selecteur d'accords
  (picker), en s'inspirant des plugins proches de ce que veut etre Compost.
- 2026-12-01, conv. Rendu de partition ("sheet music") en duplex integral, qui sert aussi d'editeur (rappel d'une
  demande deja faite).
- 2026-12-01, conv. Autonomie : Claude avance au maximum seul, permissions larges par defaut, prise de controle de
  l'ecran permise pour avancer sans attendre Fx ; M2 mis en hibernation quand le travail de la nuit est boucle.
- 2026-12-02, conv. Le chiffrage affiche se bascule par un reglage classique / moderne (question ouverte du palier 2,
  choix b). Le classique reste l'ecriture par defaut.
- 2026-12-02, conv. Tonique a egalite de quintes (six dieses ou six bemols) : ecriture en dieses, fa# majeur et re#
  mineur (preference de Fx). Remplace la supposition `tonique-ecriture` de l'etape 1, qui choisissait les bemols.
- 2026-12-02, conv. Suggestions du selecteur classees selon le style tel qu'il est mesure (Surprise 0,5), pas selon
  le reglage Surprise (supposition de l'etape 4 confirmee).
- 2026-12-02, conv. Pentatonique en triades sur un cycle impair : message affiche, la table d'avant continue (choix
  a). Fx doute de la regle stricte "deux cases voisines ne portent jamais le meme accord" : un meme accord sur deux
  cases arrive souvent. A revoir : une probabilite de repetition par style, mesuree dans les corpus, plutot qu'une
  interdiction (question ouverte du palier 2).

## Partition (cadrage du 2026-12-02, `paliers/CADRAGE-PARTITION.md`)

- 2026-12-02, conv. Composer hors du DAW : Compost en application autonome (choix a).
- 2026-12-02, conv. Ecriture en texte : la grille en degres a nous (choix a). Fx a essaye ABC : il aime l'idee, mais
  ce n'est pas intuitif pour lui.
- 2026-12-02, conv. La partition edite d'abord les accords (Compost reecrit les voix), puis les notes des voix (une
  note deplacee devient une contrainte et la conduite se refait autour).
- 2026-12-02, conv. La partition vit dans une page "Partition" du plugin, agrandissable (plein ecran sur cette page)
  et detachable dans sa propre fenetre, les deux.
- 2026-12-02, conv. Fx revient sur "pas d'editeur interne" : il veut un editeur de partition proche du complet, entre
  "n'editer que ce que Compost compose" et "editeur complet", sans tasser l'interface. Le piano roll et le sequenceur
  general restent a Live.

## Retours d'ecoute du 0.1 (2026-12-02, conv.)

Retours de Fx apres l'ecoute du plugin 0.1 dans Live, recopies tels quels, avec ses reponses aux questions a choix.

1. Dommage d'avoir deux pistes par role (plugin + son). Reponse a choix : le VST doit rester autonome, pas de patch
   Max pour fonctionner, ne pas charger de plugins dans Compost ; faire au mieux si le multi-routing depuis une
   instance ou l'External Instrument ne sont pas une option.
2. "Nouvelle" randomise la graine : il y a plein de progressions, mais un curseur a l'aveugle et un numero ne
   suffisent pas pour choisir. Partir des plus communes vers les plus rares. Reponses : les deux modeles (liste classee
   de la plus commune a la plus rare, puis familles de fonctions) ; le reglage Surprise est remplace par le rang
   (curseur "Commune -> Rare", Nouvelle tire au hasard pres du rang).
3. ~~Ordre des modes : Lydien, Ionien, Mixolydien, Dorien, Eolien, Phrygien, Locrien, puis les autres par categories en
   faisant apparaitre fx-mineur-plus, phrygien dominant, andalou, etc.~~ Remplace le 2026-12-03 (retours sur la 0.1.5,
   point 3 : "Modes diatoniques", du plus sombre au plus lumineux).
4. Visualisation : les points sans nom de note ni portee sont indechiffrables ; il faut le nom des notes et une
   portee.
5. Selecteur d'accords : fonctionnalite approuvee, deja efficace ; interface a ameliorer, pas de fenetre qui
   recouvre, tout dans la meme fenetre en restant compact.
6. Style : pas de categories hermetiques choisies arbitrairement ; toutes les progressions dans un meme selecteur, le
   style suggere d'apres les donnees existantes et filtrable.
7. Surprise : fonctionnement flou (remplace, voir 2).
8. Rythme "deux par mesure" : joue deux fois plus vite au lieu de repeter chaque accord. Reponse : mettre en place des
   que possible un systeme de strumming (distinct de la rythmique de percussion) qui reference les principaux types de
   jeu d'accords : plaques, blanche, noire, croche, double, valse, skank, gallop, ghost, clave, etc.
9. Texture (fusion / independantes) : pas compris ; a expliquer clairement dans l'interface.
10. Pas de bouton dedie pour liberer une case fixee : recliquer dessus la libere.
11. Aime les notes communes tenues plutot que rejouees, mais veut un reglage pour choisir.
12. La version monte a chaque mise a jour fusionnee (0.0.3, 0.0.4...) et le Droz Software Center est au centre des
    mises a jour : chaque etape fusionnee doit etre installable d'un clic depuis le Software Center.

## Retours sur les 0.0.4 et 0.0.5 (2026-12-02, conv.)

- Ecoute au clic d'une case ou d'un accord du selecteur, sur la sortie MIDI et le temoin, aussi pendant la lecture
  (reponse a choix ; fait en 0.0.5).
- Octave ecrite sur la portee (fait en 0.0.5). Reglage Chiffrage la ou se voit son effet, au-dessus du cycle (fait en
  0.0.5).
- La graine n'a pas d'effet a Surprise 0 : constate par Fx, voulu ; Surprise reste "un petit peu incomprehensible" :
  le faire evoluer, ne plus segmenter par styles, classer les progressions des plus aux moins evidentes, en ameliorant
  le reglage graine (confirme les retours 2, 6 et 7 ; cadrage de l'etape C, `paliers/CADRAGE-CATALOGUE.md`).
- Pouvoir jouer chaque note independamment, en plus de l'accord : clic sur une tete de note de la portee, la note
  seule ; ailleurs dans la case, l'accord (reponse a choix ; fait en 0.0.6).
- Le selecteur ne doit pas se fermer au clic d'un degre : une confirmation. Reponse a choix : un clic fait entendre et
  preselectionne, "Fixer" (ou Entree, ou double-clic) impose, le selecteur reste ouvert, "Fermer" ferme (fait en
  0.0.6).

## Reponses au cadrage du catalogue (2026-12-02, conv. ; `paliers/CADRAGE-CATALOGUE.md`, section 9)

1. Liste des progressions : les 500 plus communes, la queue atteignable par Nouvelle (choix a).
2. Curseur "Commune -> Rare" : la masse cumulee, le milieu du curseur est le style tel qu'il est mesure (choix a).
3. Styles : ChoCo d'abord (licences permissives), puis Chordonomicon en comptages agreges tant que Compost est gratuit
   (choix a).
4. Ordre des chantiers : motifs d'abord, puis catalogue, puis styles et familles (choix a).
5. "Deux par mesure" : "pas clair mais dans l'idee cette fonction "deux par mesure" disparait pour laisser place aux
   strummings". Conforme a ce qui est fait en 0.0.7 : `rythme` muet, un Set ancien converti en 1/2 mesure plaque (il
   sonne pareil), les motifs prennent la place.
6. Notes communes avec un motif rythme : tenues seulement quand le motif est plaque, rejouees avec un motif (choix a ;
   regle `motif-notes-communes`, niveau I signe Fx).
7. Pistes : essayer d'abord le port virtuel (choix c).
8. Question reformulee par Claude : "quand tu gardes une progression, qu'est-ce qui est enregistre pour la retrouver a
   l'identique ?" Reponse : "Ses accords". On enregistre les accords de la progression choisie ; la graine reste
   automatisable et ne sert qu'a Nouvelle.

## Motifs (etape E, 2026-12-02, conv.)

- Apres l'ecoute du 0.0.7 : "J'aime bien ces motifs c'est tout a fait l'idee ! Je pense qu'on peut encore en trouver
  d'autres, et trouver une maniere intelligente de les ordonner pour proposer les choix dans le plug." Fait en 0.0.8 :
  13 motifs de plus, menu par groupes d'usage, du plus simple au plus dense dans chaque groupe.
- 2026-12-02, conv. Apres l'envoi du 0.0.8 (capture du menu, rendus des 13 motifs), Fx : "Je valide ces trois
  propositions !" Valides : les huit familles du menu Motif et leur ordre (regles `groupe-motif-...`, niveau I signe
  Fx) ; les grilles deduites a l'oreille (train beat, stab house, montuno, rumba flamenca et les autres marquees
  "deduite") ; le decalage des automations Live de Motif d'un Set 0.0.7 (l'etat et les emplacements gardent le motif).

## Pistes (etape J, 2026-12-03, conv.)

- Fx, devant l'essai : "je questionne le fait de dependre d'un port virtuel externe pour faire fonctionner le plug, il
  faudrait trouver une architecture independante". Puis : pupitres + groupes, un rack natif ou un patch Max si c'est
  faisable, le port en plus seulement si les deux sont impossibles. Revient sur "pas de patch Max" du retour 1.
- Apres l'essai (rack natif impossible, device Max for Live qui heberge Compost verifie, `NOTES.md` etape J) : on
  garde les trois chemins, device Max, groupes replies et option port (choix "Max + groupes + port").
- La suite (device Max propre, place du port) : cadrage d'abord, `paliers/CADRAGE-PISTES.md`, code avance des que
  possible.

## Palier 3 (2026-12-03, conv. ; `paliers/CHAINE-3.md`, `paliers/PALIER-3.md`)

- 2026-12-03, conv. Palier 2 clos en 0.1.0 ; l'ecoute du modele "Compost deux roles" par Fx viendra en 0.1.x.
- 2026-12-03, conv. Chaine 3 = palier 3 d'abord. Premier module : "Melodie + basse et arpeges, liés aux accords !
  roles et voix elastiques en decouleront rapidement pour completer la palette, apres dans quel ordre construire ca a
  toi de voir. Ensuite viendra rythmique." L'ordre de construction est laisse a Claude (choisi et justifie dans
  `paliers/PALIER-3.md`, section 3).
- 2026-12-03, conv. Retours : un recap par jour, une alerte seulement si quelque chose bloque.
- 2026-12-03, conv. Pistes par role : device Max for Live "Compost" (`m4l/`), groupes replies et option port, les
  trois gardes (rappel de la section Pistes).

## Reponses au cadrage du palier 3 (2026-12-03, conv. ; `paliers/PALIER-3.md`, section 9)

1. Ou se reglent les roles : "c je pense" (le chef propose, le pupitre peut forcer), "a penser comme une partition ou
   le nombre de portees = le nombre de voix".
2. Melodie et voix d'accord : pas tranche. "Parfois un SATB + melodie fait trop de notes en meme temps ou peut faire
   des conflits, mais parfois ca ne se gene pas." Plutot : separer basse, accords (keys, plucks, pads, arps) et melodie
   (leads), accords d'au moins 3 sons, et trouver un moyen de suggerer quand ca cree des conflits (proposition de
   Claude dans `paliers/PALIER-3.md`, question 2). Proposition validee par Fx le 2026-12-03 ("ok ca a l'air bien on
   valide ca pour l'instant") : trois familles separees, une passe du critique "melodie contre accords" qui signale et
   propose (doublure, croisement, seconde mineure, densite), en tete de la chaine 4.
3. Basse par defaut : la tonique en contretemps (sobre, discret), qui evolue selon un ou plusieurs curseurs ou filtres
   du plus simple au plus charge.
4. Approches et notes etrangeres : pas de modele qui colle a tout prix aux styles ; une recommandation par style
   acceptable mais assez neutre, et on peut toujours choisir une couleur.
5. Rythme de la melodie : plutot a (cellules simples, reglage de densite), mais peut etre influence par le motif
   d'accords choisi.
6. Choisir le role d'une piste : "idealement ca revient juste a ajouter une portee pour laquelle on picke le role afin
   que le generateur sache dans quel registre il joue et pour quelle fonction, mais toutes les pistes se ressemblent et
   correspondent a une nouvelle piste MIDI dans le DAW".
7. Sorties : pouvoir choisir ses combinaisons, tout fusionner dans un canal, repartir par roles avec 2 a 4 voix pour
   les accords, ou tout separer (voix monophoniques, "contrepoint").
- Suite voulue : finir O, enchainer sur P (plugin a jour), puis Fx fera un retour detaille sur l'etat et les
  perspectives.

## Question 9 et session de test (2026-12-03, conv.)

- Question 9 de `paliers/PALIER-3.md` (melodie sur un cycle court) : a) d'abord, la melodie composee sur deux tours du
  cycle (deux phrases aa'). Mais "l'idee est de pouvoir etendre a plus large et des formes de motifs differentes" :
  longueur de phrase et forme du motif (aa', ab, aaba, abac, phrase et periode, sentence, etc.) deviennent des
  reglages, choisis d'apres ce qui existe ("regarder ce qui existe pour trouver des choix de parametres") : formes
  documentees en theorie de la forme et parametres des generateurs de melodie existants, sources lues et notees.
- Session de test unique : Fx ecoute Compost directement dans Live plutot que sur les exports MP3. Les tests de Compost
  se font toujours dans le meme Set, enregistre et tenu a jour : `C:\PROJETS\0_TOOLS\Compost test Project\Compost
  test.als` sur le M2 (voir `ESSAI-LIVE.md`, "Session de test").

## Retours de Fx sur la 0.1.5 (2026-12-03, conv.)

Retours donnes par Fx dans la conversation DROZ LAB du 03/12/2026, recopies fidelement depuis la consigne de l'etape Q
ecrite par Claude vers 16 h dans cette conversation (revision en tete de `paliers/CHAINE-4.md`). Le detail, les suites et les questions : `paliers/PALIER-4.md`.

Cap inchangé : un maximum de choix, Compost doit pouvoir séquencer quasi n'importe quoi de n'importe quel style. Mais
l'interface devient complexe : rester logique, compact et simple.

1. Resize intelligent : il peine à voir les détails et à lire le texte, trop petit sur son écran.
2. Chef / pupitres : actuellement ça ne va pas, dans les pupitres une partie des paramètres est grisée et d'autres non,
   ça semble aléatoire. Choix de Fx (réponse à choix) : le chef voit et pilote tout (vue d'ensemble, passer d'une voix à
   l'autre en un clic) ; un pupitre n'affiche que sa voix, rien de grisé, éditable, synchro avec le chef.
3. « Modes d'église » est désuet. Choix : « Modes diatoniques ». Ordre : du plus sombre au plus lumineux, si on peut le
   déterminer sans flou (pour les diatoniques : Locrien, Phrygien, Éolien, Dorien, Mixolydien, Ionien, Lydien ; pour les
   autres, critère calculé et écrit, par exemple le nombre de degrés abaissés par rapport au majeur, à sourcer).
   Remplace l'ordre Lydien → Locrien du 02/12.
4. Styles : la dualité « style » et « un peu de » n'est pas claire. À fusionner avec l'étiquetage des progressions, de
   façon fine et peu visible : le style n'est qu'un critère de filtrage pour orienter le choix des progressions, pas
   des catégories hermétiques. Ça prend trop de place pour l'instant.
5. « Commune → Rare » ne vaut que pour l'ordre de rangement : à fusionner avec la « graine » (pas intuitive, pour lui
   ce sont des presets) et avec le tableau « Progressions », qui a le même rôle. « Nouvelle » devient « random », avec
   le symbole (🎲 ou dessin équivalent) plutôt que le mot.
6. « Emplacement » devient le choix de la forme du morceau / des parties (intro, couplet, refrain, pont, outro, etc.)
   plutôt qu'un séquenceur 8 pas, avec des formes classées de la plus évidente à la moins commune selon nos recherches
   de données.
7. Partout : curseurs plutôt que menus déroulants quand il y a peu d'options, idéalement avec les options visibles
   avant de bouger le curseur, sans encombrer.
8. Rôles (accords, basse, mélodie, arpège) : on change de rôle d'un clic, et tout s'affiche dans la portée à l'écran,
   une portée séparée par rôle ; « + » pour en ajouter, « x » pour en supprimer. Strummings / motifs / patterns adaptés
   au rôle et sélectionnables plus facilement. Un rôle ne s'applique pas forcément.
9. Éviter au maximum les changements de fenêtre : si tout apparaît dans la même interface c'est cadeau ; pourquoi pas
   les paramètres complets d'un rôle quand on le clique. Dépasser la dualité « cycles, rôles et sorties » contre « case
   n ».
10. Quelle différence entre « fixer » et double-cliquer un accord ? (à vérifier dans le code ; but : un seul geste)
11. Notes individuelles : choix de Fx : entendre une note au clic + la voir apparaître sur la portée quand on la joue
    en MIDI + éditer les notes dans la portée.
12. Durée et motif de chaque accord modifiables individuellement.
13. Ce que fait « texture » n'est toujours pas clair. Proposition de Claude : « Conduite des voix : Classique / En
    bloc » en curseur (Classique = les voix évitent quintes et octaves parallèles ; En bloc = elles peuvent bouger
    ensemble, pads, power chords), à vérifier contre le code (vérifié à l'étape Q : `paliers/PALIER-4.md`, section 4.8).
14. « Témoin » n'est pas évident comme nom de contrôle : autre nom, autre emplacement.
15. Tous les paramètres utiles en live / jam sont pensés pour être mappés (curseur ou pads).
16. Mélodie : plus de logique, notamment ambitus / phrase dont le fonctionnement n'est pas intuitif.
17. Générateur rythmique à implémenter rapidement comme voix supplémentaire (relation kick / basse / snare pensée comme
    en compo électro).
18. Plus tard : option sidechain / ducking MIDI ; courbes de messages MIDI ; grooves.
19. Méthode d'ergonomie à trouver pour que tout soit vraiment intuitif : l'interface doit plaire à un.e
    compositeur.ice qui n'a jamais touché un VST ou un DAW mais connaît bien ces mécanismes, sans barrière de jargon
    technique.

Méthode retenue par Claude (19) : maquette cliquable avant le code (même mise en page, même vocabulaire) que Fx teste et
annote ; vocabulaire de musicien seulement (portée, voix, mesure, forme, motif) ; test final de 5 tâches de compo avec
quelqu'un qui n'a jamais touché un VST. Fx a vu cette proposition et a lancé la chaîne.

Suppositions que ces retours tranchent (retirees de `paliers/PALIER-3.md`, section 10, et du code a l'etape qui y
touche) :
- Reglages des roles ranges sur le chef (PALIER-3.md, question 1, SUPPOSE) : tranche par le point 2. Ils restent ranges
  dans le chef (une seule source), mais un pupitre les affiche et les edite pour sa voix, synchro avec le chef.
- "Un peu de" un second style a 35 % (`unPeuPoids`, SUPPOSE de l'etape H) : tranche par le point 4. Le menu "Un peu de"
  disparait ; les poids par style restent des parametres, regles par les etiquettes de filtre du navigateur.
- Ordre des modes du plus clair au plus sombre (code `ordreDesModes`, retour d'ecoute 3 du 02/12) : remplace par le
  point 3.

## Maquette du palier 4 (2026-12-03, conv.)

- Apres avoir vu la maquette cliquable (artefact https://claude.ai/artifact/9gKbrwidX4Lq57eeiwr61a), Fx : "j'aime bien
  mieux l'interface designee, on peut partir la dessus !" La mise en page de la maquette devient la direction de la
  refonte (portees par role, panneau lateral, navigateur unifie, forme en bande de parties). Les 8 questions de
  `paliers/PALIER-4.md` (section 12) restent ouvertes, suivies en SUPPOSE.
- Fx autorise Claude a fusionner et a enchainer automatiquement les etapes suivantes de la chaine.

## Questions de PALIER-4.md tranchees avant la chaine 5 (2026-12-04, conv.)

Posees par Claude dans la conversation DROZ LAB a la fin de la chaine 4 (questions a choix), reponses de Fx :
- Lancement de la chaine 5 : apres ses reviews detaillees de la 0.1.10 ; les taches sont creees sans heure, Fx dit
  "go", ses reviews sont recopiees ici et l'etape W part en les integrant.
- Question 1 (geste unique) : a, garde (clic = entendre et essayer, reclic = garder, clic sur l'accord garde = liberer).
- Question 2 (pupitre) et question 8 (pupitre qui force) : a et a. Les changements d'un pupitre s'ecrivent dans le
  chef, tous les pupitres du role suivent ; l'idee du pupitre qui garde sa propre valeur est abandonnee.
- Question 3 (menu des modes) : a, familles gardees, chacune du plus sombre au plus lumineux.
- Question 4 (nom du Temoin) : a, "Ecoute" avec un haut-parleur, en haut.
- Question 5 (forme) : c, les deux. La partie jouee se choisit a la main ou par pad (defaut) ; un interrupteur
  "enchainer" fait enchainer seul les parties de la forme en lecture.
- Question 6 (duree et motif par case) : a, chaine 5 ; et dans la chaine 5, avant l'edition des notes dans la portee.
- Question 7 (mappage des roles) : a, un reglage "muet" par role, automatisable et mappable en pad (le haut-parleur de
  chaque portee le commande).
- Question 9 (accords et batterie) : a, pour l'instant les accords gardent leur motif, seule la basse se cale sur le
  kick (a revoir en chaine 6 apres ecoute).
- Question 12 (device Max et Batterie) : a, refaire le device avec un choix Batterie relie au reglage `batterie`
  (etape W).
- Reglages de la batterie (SUPPOSE de l'etape V) : ranges dans les emplacements comme ceux des autres roles.
- Test final des 5 taches de compo : une personne choisie par Fx ; Claude prepare une fiche d'essai imprimable.
- Restent ouvertes : questions 10 et 11 (charley ouvert et ferme au meme pas ; jeu de basse choisi a la main et kick),
  suivies en SUPPOSE (choix a, faits).


## Retours de Fx sur la 0.1.10 (2026-12-04, conv.)

Teste sur le x13, sans Max ni sortie MIDI : chefs et pupitres, sons de base (Ecoute). "Ca avance bien", "ce projet est
tres encourageant". Fx demande d'adapter le plan et que la chaine continue la nuit et le matin (c'est le "go").

Mise en page voulue, de haut en bas :
1. Taille : il aime le resize ; ajouter un dezoom sous 100 % ; ranger le reglage plus discretement, sur le bandeau
   superieur.
2. Bandeau superieur : quelques reglages essentiels, discrets et larges : mode Chef / Pupitre, "Son role / 4 voix",
   chiffrage, port MIDI (jonction du routage), redemarrage, et Ecoute avec un symbole de casque (pour ne pas la
   confondre avec une sortie master : "le preview saura se montrer sympa mais tout le pouvoir est dans le MIDI, a
   simplifier au plus possible pour inciter a l'utiliser").
3. Dessous : un bandeau de 8 controles macro, mappables sur n'importe quel reglage du plugin, plusieurs pages de
   presets si besoin. C'est la que va le de : il tire les valeurs des macros.
4. Dessous : les presets de formes de morceau, qui remplacent les 8 emplacements.
5. Puis tonalite et mode.
6. Puis les presets de progression, qui incluent les styles : "Style" et "Un peu de" fusionnent en filtres de cette
   banque, "de maniere habile pour naviguer facilement : complet et pratique".
7. Le visualiseur a portees "va dans une bonne voie" : montrer fidelement ce que joue chaque voix, comme une vraie
   partition d'orchestre (le format "presque DAW" a pistes elastiques de la maquette). Il centralise les roles : on
   passe de l'un a l'autre en cliquant, plus de curseur Role.
8. Le selecteur d'accords (picker) sur un bandeau sous la partition, pour glisser les accords choisis sur
   l'arrangement. Ameliorer le rendu du rafraichissement des suggestions.
9. Plus de double fenetre "cycle, roles et sortie" / "case n" : tout dans la meme interface ; le bandeau du bas est
   reserve aux motifs.
10. Les motifs sont "la cle de la banque de presets du plug" (editer le MIDI tres vite) : mis en valeur, tous au meme
    niveau visuel ; pour chaque role un controle glissant (curseur ou bouton rotatif) qui change de motif, plus un petit
    menu deroulant pour choisir par categories ou filtres.

Reglages et defauts :
11. "Conduite des voix Classique / En bloc, ca fait quoi ?" : le nom et l'aide ne suffisent pas. Reponse donnee dans la
    conversation ; a rendre evident dans l'interface (etape WB).
12. Arpege, defauts : vitesse 1/4, 1 octave, gate 10.
13. Basse : rejouer les notes tenues par defaut ; plus de jeux, objectif : couvrir tous les motifs de basse classiques.
14. Accords : duree par defaut 4 mesures ; un gate ; une possibilite d'ornements.
15. Melodie, defauts : ornements 0 % ; notes communes "liee" (ce reglage remplace "tenue" : il lie les memes notes qui
    se suivent quand on ne veut pas les rejouer) ; ambitus bas (numerotation a faire evoluer) ; densite ronde. Faire
    evoluer "phrase" pour alterner entre differentes durees de notes. Ajouter un curseur notes de passage, un curseur
    silences, et un glide.
16. Batterie : meme logique de role que les autres. On ne l'entend pas encore sans synthe (l'Ecoute ne la joue pas) :
    a continuer. Lui trouver quelques reglages pratiques, et la possibilite de jouer x2, x4, /2, /4, inspire du patch
    Max "cliprate" fait ensemble.
17. Methode : parachever le relais automatique des taches planifiees apres leur fin, sans refus ni doublon.

18. (message suivant) "Le mode de redemarrage peut etre instantane par defaut."
19. Un bouton ternaire (triolet), avec une repartition intelligente du 3 entre accords, arpege, basse, melodie et
    batterie. "Hate de continuer ce plug, ca va tout changer."

Lectures de Claude, suivies en SUPPOSE jusqu'a correction :
- "redemarrage" du bandeau superieur (retours 2 et 18) : lu comme le moment ou un changement s'entend (aujourd'hui la
  table du chef n'est adoptee qu'au debut de la mesure suivante) : un reglage "Redemarrage" Instantane (defaut) /
  Mesure / Cycle, dans le bandeau superieur. Le redemarrage de l'arpege reste avec l'arpege.
- "gate 10" : c'est bien 10 % (Fx, 04/12 : "bien pour les arp") ; l'etape WB met 10 %. Les autres lectures ci-dessous
  sont confirmees ("le reste nickel").
- "4 mesures" par accord : nouvelle valeur du reglage Duree (aujourd'hui 2 mesures au plus), defaut des instances
  neuves seulement ; un Set existant garde ses valeurs.
- Le de des macros s'ajoute au de des progressions (qui tire une progression pres de la position) : deux des.
- Les nouveaux defauts ne touchent que les instances neuves ; un Set 0.1.x rouvert sonne pareil.

## Continuite des Sets (2026-12-04, conv., Fx)

- "Tu peux refondre le plug tant que tu veux sans te soucier des sessions ou je l'ai utilise, ce n'est que du test pour
  l'instant, pas besoin de conserver une continuite de comment ca sonne dans les anciens sets."
- Donc, jusqu'a nouvel ordre de Fx : un Set 0.1.x rouvert n'a plus a sonner pareil ; un nouveau defaut vaut pour tous ;
  une liste de valeurs peut etre reordonnee ; pas de conversion d'etat pour garder un son. Restent (regles du depot,
  CLAUDE.md) : un etat d'avant se relit sans planter (lecture tolerante, version_etat monte si le format change),
  identifiants de reglages jamais reutilises pour autre chose.


## Retours de Fx sur la 0.1.18 (2026-12-05, conv.)

- "Epoustoufle par les premiers resultats" ; la plupart des fonctionnalites marchent bien ; il reste beaucoup de travail
  avant une version satisfaisante, mais "ca prend bonne forme".
- A ameliorer : l'interface (l'epurer, la rendre plus belle), l'UX et l'ergonomie, la logique d'emplacement des
  fonctions. Retour detaille de Fx le dimanche 06/12 : d'ici la, pas de refonte de la mise en page, seulement des
  corrections et une proposition d'epuration a annoter (etape AB de la chaine 6 revisee).
- Il demande une analyse du code confrontee aux decisions, puis une chaine qui tourne seule jusqu'au moment de tester
  une nouvelle version (dimanche apres-midi). Audit et chaine : `paliers/CHAINE-6.md` (revision du 05/12).

## Reponses de Fx aux questions de CHAINE-6.md (2026-12-05, 3 h 43, conv.)

- "Je suis d'accord sur toute la ligne" (audit et chaine revisee), "on est bien, tu peux y aller".
- 1 a, precise : le role JOUE se choisit dans le bandeau tout en haut, a droite du titre ; cliquer une portee ne change
  jamais le role joue. Ca permet d'editer les autres parties depuis n'importe quelle instance.
- 2 a, avec une nuance : le pupitre montre sa portee, les autres repliees (une ligne fine avec leur nom) pour pouvoir
  passer de l'une a l'autre.
- 3 a : un meme accord deux cases de suite est permis, avec sa probabilite mesuree par style.
- 4 c : l'interface d'abord.
- 5 b : ornements d'accords par un menu du type et un curseur de quantite.
- 6 b : Swing, Force des fantomes et Ouverture du charley ; Ternaire pour toute la piste.
- 7 a, et plus : "la basse merite plus de jeux !" (inventaire large par style, pas seulement les deux proposes).
- 8 b : Ecoute a 0 % par defaut.
- 9 a : la Sortie "4 voix" sort tous les roles poses, renommee "Tous les roles".
- 10 b : le veilleur ne lance plus d'etape apres le dimanche 06/12 a 14 h (Paris).

## Annotations de Fx sur la maquette epuree (2026-12-07 et 08, conv. et commentaires de l'artefact)

- Detail complet : `paliers/PALIER-5.md`, section 8 ; il remplace les questions de la section 6 partout ou il tranche.
- "Je trouve ca deja bien" ; il a valide les propositions de Claude en deux fois ("applique tout") : coherence des
  menus, orange reserve, preferences, sept voix, case flottante, M / S, cle et armure, vraies progressions, pupitre
  aligne, textes plus grands, mode Assigner MIDI, test des 5 taches, decoupage de BA en BA1 a BA3.
- A garde : macros visibles meme non assignees, palette toujours depliee, Forme juste a gauche des parties.


## Tables Chordonomicon gardees (2026-12-23, conv., Fx)

- "Pas d'usage commercial prevu pour compost, on peut garder." Confirme la reponse 3 au cadrage du catalogue.
- Les cinq tables (electro, hip-hop, reggae, metal, punk) restent en CC BY-NC 4.0, hors de l'AGPLv3 du depot. Limite
  connue et acceptee : voir `docs/METHODE.md`, 5.10. A rouvrir si Compost devient payant ou passe en 1.0.0.


## Reponses de Fx du 16/12 (2026-12-16, boucle Regis, questions q684 a q697 ; versees le 30/12, chaine 9)

Source : fiche Regis du chantier (etapes s32 et s5). Les numeros "question n" sont ceux de `FICHE.md`.

- Grille d'accords : pas de saisie en texte, seulement le selecteur. Le champ Grille livre le 08/12 (BB) est a retirer.
- Glisse de la melodie : duree reglable par un curseur aimante aux valeurs rythmiques (question 1 : b).
- Ducking : plus fin, a la double croche pour les rolling basses (q685 ; question 2 : b).
- Controleur relie aux macros : les deux facons, MIDI Map de Live et apprentissage dans le plugin (q692 ; question 5).
- Relacher S (solo) rend les muets d'avant (q693 ; question 6 : b).
- "Sable" ajoute a la charte commune pour le Contrechant (q694 ; question 7 : b).
- Fonds de la charte commune tires des peintures d'une artiste du Droz (q695). Son accord pour le depot public est
  confirme par Fx le 30/12 (fil du Software Center).
- Tous les styles allumes sur une instance neuve, "si c'est encore d'actualite" (q697 ; question 10 : b). Verifie le
  30/12 dans la 0.1.50 : le reglage existe toujours, donc la reponse s'applique.
- Application autonome : Fx a choisi le format Standalone de JUCE ; a confirmer, la question ne disait pas que l'appli
  Compost.exe (BC) etait deja livree (question 13, reposee le 30/12).
- Fx croit perimees : rythme harmonique (q684), Nappe et Contrechant (q691), titre de l'en-tete (q696). Verification du
  30/12 : deux le sont : le rythme harmonique (reponse 3 a du 05/12, defaut "Style" depuis la 0.1.22)
  et le titre (bouton de la banque principale depuis CE2) ; Nappe et Contrechant sont toujours poses et sonores sur une
  instance neuve, l'actuel est garde.

Mise en oeuvre : `paliers/CHAINE-9.md` (G1 a G9).


## Reponses et retours de Fx du 30/12 (2026-12-30, page cliquable et fil DROZ LAB)

- Chaine 9 : toutes les reponses conseillees (detail dans `paliers/CHAINE-9.md`), sauf : aucune des taches repoussees
  n'entre (Mac, critique par traite, 19 / 31 pas, OSC en reception, 1.0.0).
- Application autonome : on garde Compost.exe (le Standalone de JUCE choisi le 16/12 est abandonne).
- Modele fine-tune pour l'assistant : abandonne (critique deterministe + Claude par MCP).
- Fonctions abandonnees : retirees du code. "Peu importe les anciens sets, on est toujours en developpement."
- Fichier commun : "a mettre a jour avec la base des tableaux" de l'artiste du Droz.
- Retours sur la 0.1.50 : "l'UI de compost est actuellement carree", la proportion de base doit etre celle d'un ecran
  standard ; "je n'aime pas trop que le detail des parametres par role soit cache dans la molette, tout devrait etre
  visible au maximum sans sous-page, on doit trouver mieux" ; "mettre FX au dessus de melodie et pas en dessous de
  batterie" ; "commencer a adapter compost au projet de synthe Humus qui arrive et qui sera lie".

## 30/12/2026 : maquette de la nouvelle fenetre, annotee par Fx

- Disposition C (reglages sur la ligne de chaque voix, bandeau pour le reste), format 16:9, tableau de Clara tel quel en fond,
  Croches et Groove sortis des Preferences vers la ligne Morceau. Avis sur les nouveaux FX : en attente (pas encore ecoutes).
- "dans compost inverse la palette et les suggestions" : palette en haut.
- "seule la partition doit zoom/dezoom, on doit toujours voir les 8 voix a la fois".
- "[preset] et la section main presets centrale font doublon" : un seul menu, le titre.
- "le code couleur soit le meme entre compost et humus, et que l'interface soit plutot ressemblante par souci de coherence" ;
  direction visuelle commune validee "pour l'instant".
