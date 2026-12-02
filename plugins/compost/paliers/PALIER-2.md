# Compost - fiche du palier 2 : le premier plugin 0.1

Statut : cadree le 2026-12-01 avec Fx (rythme, roles, graine), apres le verdict d'ecoute du palier 1. Relue le meme
jour contre le plan d'architecture annote par Fx (Drive) : nombre de reglages, emplacements de presets, notation.
Une session neuve doit pouvoir partir de cette fiche seule, avec `../DECISIONS.md` (qui fait foi), `../NOTES.md` et
`PALIER-1.md`.

## Intention

Mettre le moteur du palier 1 dans le plugin. En une phrase, validee par Fx : un chef qui compose la progression avec
le moteur (tonique, gamme, style, Surprise, graine) et des pupitres, un par piste, qui en jouent chacun une partie,
cales sur Live. On s'arrete quand deux pistes de Live jouent ensemble une progression du moteur (accords et basse),
qu'on change de progression en lecture sans note pendue, et que le Verdict est vert avec pluginval niveau 5.

## Ce qu'on livre

| Brique | Ou | Depend de |
|---|---|---|
| Base de connaissances embarquee dans le plugin, lue en memoire | `../moteur/` (chargement depuis des fichiers en memoire), `../plugin.cmake` | moteur |
| Chef : reglages vers recette, composition en tache de fond, table publiee aux pupitres | `../src/` | moteur |
| Pupitres : lecture calee sur la position de l'hote, accords tenus | `../src/` | chef |
| Glisser-deposer : le cycle du role en fichier MIDI | `../src/` | chef |
| Interface a la charte Droz, visuel du cycle | `../src/` | `droz::ui` |
| Tests du plugin (routage, chef et pupitre, changement en lecture, etat) | `../tests/` | tout |

Le moteur reste une bibliotheque sans JUCE. Le plugin passe de 0.0.2 a 0.1.0.

## Decisions de Fx (2026-12-01)

- Rythme au 0.1 : accords tenus, un accord par mesure (ou deux, reglage secondaire). Le vrai rythme vient au palier 3.
- Voix : quatre voix realisees par le moteur, partagees en "3 voix + 1 voix" : le role Accords joue les trois voix
  du haut, le role Basse la voix grave. La conduite des voix se calcule sur les quatre ensemble. A terme le nombre de
  voix sera elastique selon les roles poses, et la conduite s'y adaptera (pas au 0.1).
- Graine : les deux. Un reglage `graine` automatisable et mappable dans Live (une progression par valeur), et un
  bouton "Nouvelle" qui en tire une autre.
- Rappels du plan d'architecture annote (2026-12-01), qui priment sur la methode Droz pour ce projet : "ne suivons pas
  toute la methode Droz, seulement les regles qui suivent l'etat de l'art" ; "pas oblige de se limiter a 6
  [reglages en facade], faisons logique tant que l'interface est bien". Le palier 2 du plan comprend aussi les
  emplacements de presets mappables, accordes par Fx.
- Plafond du depot porte a 8 reglages en facade, d'autres pages au-dela (decision de Fx, PR `commun:` 56).

## Architecture du plugin (d'apres le plan, valide par Fx)

- Un seul binaire, deux modes. Le chef porte la composition et l'interface complete, et joue lui-meme un role. Un
  pupitre, pose sur une autre piste, regle sur un role, lit la composition du chef et sort ses notes sur sa piste.
- Partage dans le processus du DAW (verifie dans Live 12.4.16 sous Windows a l'essai 0.0.x). Le repli par memoire
  partagee entre processus (hotes qui isolent les plugins) reste prevu, pas au 0.1.
- Fils : un fil compositeur, hors temps reel, appelle le moteur (`composer`) et produit une table immuable ; le fil
  audio lit seulement la table courante et emet les evenements du bloc. Echange sous `juce::SpinLock` avec
  `ScopedTryLock` cote audio (regle du depot) ; une table ne se libere jamais sur le fil audio.
- Hasard a compteur du moteur : meme reglages, meme graine = memes notes, quels que soient la taille de bloc, la boucle
  ou le point de depart. Le plugin n'ajoute aucun hasard.
- Table des notes en cours par role : note-off garanti a l'arret, au saut, a la boucle, au contournement et au
  changement de table.
- Les notes ne sont pas des parametres de l'hote : la composition se refait a partir des reglages (et, plus tard, de
  la recette gardee dans l'etat versionne). Les reglages automatisables restent ceux du tableau.
- Presets : un parametre entier `emplacement` (8 cases) qu'on affecte a des presets, mappable dans Live, plutot que
  la liste de programmes VST3 (historique de bugs chez les hotes, rapport de plantage ouvert dans Live en 2026 selon
  le plan).
- Base de connaissances : les fichiers de `savoir/` embarques dans le binaire, lus par le meme chargeur que la ligne de
  commande (memes verifications). Meme base = memes resultats que `compost` et le serveur MCP.

## Interface (d'apres le plan)

Principe du plan, accepte par Fx : une seule page, trois profondeurs. Ce qui se voit toujours est peu de chose, le
reste s'ouvre sur place ; on dessine par logique, pas par plafond.

- En-tete Droz, puis la bande des reglages du chef (tableau ci-dessous) avec la graine et son bouton "Nouvelle".
- Au centre, au 0.1 : le cycle, une case par accord avec son chiffrage, la case jouee en orange, et les quatre voix
  dessinees en points par case (basse en bas). C'est la premiere forme de la "carte" du plan (temps a l'horizontale,
  roles a la verticale), qui s'etendra aux sections et aux roles au palier 3 et 4.
- Un cadre secondaire (deuxieme page si besoin) : longueur du cycle, sons, rythme harmonique, texture, sortie, temoin.
- Les trois vues geometriques du plan (cercle des quintes, carte des fonctions, plan de phase de Fourier) et la bande
  de tension viennent au palier 4.
- Charte `droz::ui` : six couleurs, un seul orange ; les fonctions se codent par position et par forme, pas par teinte.

## Fiche cible du 0.1

`../FICHE.md` sera reecrite dans la PR qui code ces reglages (le Verdict refuse une fiche qui nomme un reglage absent).

### Signal

- Pas d'entree audio. Entree MIDI ignoree. Sortie audio : le temoin de l'essai, muet par defaut.
- Chef : a chaque changement de reglage, une recette (une section, un cycle de N accords, quatre voix), composee par
  le moteur hors du fil audio. Le resultat (hauteurs par case et par voix, chiffrages) est copie dans une table de
  taille fixe, publiee sous `juce::SpinLock` ; le fil audio fait seulement un `ScopedTryLock` et garde l'ancienne
  table si le verrou est pris.
- Pupitre : lit la table du chef du meme processus (etat partage, verifie a l'essai 0.0.x). Sans chef : se tait et
  le dit.
- Lecture : position de l'hote en noires -> mesure -> case du cycle (le cycle boucle) -> notes du role. Un accord
  tenu prolonge ses notes ; un accord qui change coupe les notes qui partent et attaque les nouvelles, au debut de
  la mesure, a l'echantillon.
- Nouvelle table pendant la lecture : prise en compte a la mesure suivante. Arret, boucle, saut : note-off de tout.
- Latence nulle. Rien ne joue a l'arret.

### Reglages

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| mode | Mode | Chef, Pupitre | Chef | Chef : compose et impose. Pupitre : joue la composition du chef |
| role | Role | Basse, Accords | Accords | Accords : les trois voix du haut. Basse : la voix grave |
| tonique | Tonique | Do a Si | La | Transpose la progression |
| gamme | Gamme | les modes de la base | Eolien | Change la couleur : les accords sont ceux du mode |
| style | Style | Classique, Rock/Pop/Folk, Jazz/Funk/Hip-hop, Electro, Perso | Rock/Pop/Folk | Change les enchainements probables (seul Rock/Pop/Folk a des tables mesurees) |
| surprise | Surprise | 0 a 1 | 0,5 | 0 : la plus probable ; 0,5 : le style tel qu'il est mesure ; 1 : tout a egalite |

En facade aussi, puisque Fx l'a voulu mappable : `graine` (0 a 9999, automatisable, bouton "Nouvelle") et
`emplacement` (preset, 1 a 8, automatisable : un changement de preset pilote depuis Live, plutot que la liste de
programmes VST3, bugguee chez certains hotes d'apres le plan). Puis dans un cadre a part : `accords` (longueur du
cycle, 2 a 8, defaut 4), `sons` (triades ou quatre sons), `rythme` (un ou deux accords par mesure), `texture`
(independantes ou fusion), `sortie` (son role ou les quatre voix) et `temoin`. Identifiants existants gardes :
`mode`, `role`, `tonique`, `sortie`, `temoin`.

Le tableau "Reglages en facade" de `FICHE.md` en listera 8 : les six ci-dessus, `graine` et `emplacement` (plafond du
depot porte a 8 par la PR `commun:` 56).

### Cas limites

- Composition impossible (garde de cout, demande refusee) : le chef garde la table d'avant et affiche le message.
- Reglage tourne vite ou automatise : une composition a la fois, la derniere demande gagne ; jamais de calcul sur le
  fil audio.
- Mesure de l'hote autre que 2/4, 3/4 ou 4/4 : le cycle suit les mesures de l'hote, un accord par mesure.
- Plusieurs chefs dans le processus : chaque pupitre suit le premier declare ; le pied l'affiche.
- Etat : les reglages suffisent a refaire la meme composition (meme graine, meme base) : rien d'autre n'est sauve.
  Ancien etat 0.0.x : role Arpege ou Melodie devient Accords (`version_etat` 2).
- 44,1 a 192 kHz, blocs de 16 a 2048 : memes notes, memes dates.

## Ordre de travail

Une PR par etape, chacune avec ses tests, relue par un second agent avant fusion.

1. Fait le 2026-12-02 (voir `../NOTES.md`). Base embarquee : `chargerBase` depuis des fichiers en memoire (meme verification, meme ordre que sur disque),
   fichiers de `savoir/` mis dans le plugin par `juce_add_binary_data`. Le plugin lie le moteur. Tonique : choix de
   l'ecriture (la# ou sib) qui garde l'armature la plus simple, dans le moteur avec son test.
2. Fait le 2026-12-02 (voir `../NOTES.md`). Chef : reglages vers recette, composition en tache de fond, table fixe
   publiee. Tests : meme reglages = meme table que la ligne de commande ; aucun calcul ni allocation sur le fil audio.
3. Fait le 2026-12-02 (voir `../NOTES.md`). Pupitres et lecture : accords tenus, basse, changement a la mesure
   suivante, transport. Tests de routage adaptes.
4. Fait le 2026-12-02 (voir `../NOTES.md`). Glisser-deposer du cycle par role. Emplacements de presets (8 cases, reglages du chef ranges par case).
   Saisie accord par accord, cote moteur : une fonction `suggestions` qui, pour une case du cycle et les accords
   deja places autour, rend les accords permis classes par probabilite dans le style (meme modele, memes
   contraintes que le generateur ; contenu d'information affiche), avec son test. Les cases du cycle deviennent
   "imposees" ou "libres" dans l'etat du chef ; une case libre est tiree par la graine.
5. Fait le 2026-12-02 (voir `../NOTES.md`). Interface `droz::ui` : bande des reglages du chef, cycle au centre (cases, chiffrage, voix, case jouee en orange),
   cadre secondaire ; reglages du chef grises sur un pupitre. Selecteur d'accords (picker) : clic sur une case, les
   accords du mode et les emprunts, les suggestions en tete avec leur probabilite, fixer ou liberer la case. Avant
   d'ecrire : relever comment font les plugins proches (Scaler 3, Captain Chords, Hookpad, et ce que la recherche du
   plan cite), sources ouvertes, et retenir ce qui sert sans copier.
6. Ecoute dans Live sur M2 : deux pistes (chef Accords, pupitre Basse) sur deux instruments, changement de graine
   mappe en lecture. Version 0.1.0.

Apres le palier 2 (deja demande par Fx) : l'editeur de partition en duplex integral, qui rejoint "composer hors du
DAW". Cadre le 2026-12-02 dans `CADRAGE-PARTITION.md` (options, recommandation, etapes, questions pour Fx).

## Comment on verifie

- Tests communs du depot (robustesse, etat, temps reel, transport, reprise) et pluginval niveau 5.
- Tests du plugin : la table du chef egale ce que donne la ligne de commande pour la meme recette ; chaque note-on a
  son note-off ; memes notes a 32 et 512 echantillons ; changement de graine en lecture sans note pendue ; un pupitre
  joue la basse de la table du chef.
- Dans Live (M2) : deux pistes alimentees, calees ; graine mappee a un bouton ou un potard ; Set rouvert, meme
  progression.

## Hors perimetre

Editeur de partition (`CADRAGE-PARTITION.md`), rythme dans la mesure, arpeges, melodie, nombre de voix elastique selon les roles, plusieurs sections, modulation,
ecriture de clips dans le Set (voulue par Fx, adaptative aux retouches : palier suivant), bibliotheque de presets par
style, profil personnel, mode suiveur (Sylphyo), mode jam, interface definitive.

## Questions ouvertes

- Tranche par Fx le 2026-12-01 : plafond du depot a 8 reglages en facade, d'autres pages au-dela (PR `commun:` 56,
  fusionnee : la fiche du 0.1 liste les 8).
- Tranche par Fx le 2026-12-02 : un reglage classique / moderne pour le chiffrage affiche (DECISIONS.md). Fait en
  0.0.3 (reglage `chiffrage`).
- Tranche par Fx le 2026-12-02 : tonique a egalite de quintes en dieses (fa# majeur, re# mineur), pas en bemols.
  Remplace la supposition `tonique-ecriture` de l'etape 1. Fait en 0.0.3, avec son test.
- Tranche par Fx le 2026-12-02 : suggestions classees selon le style mesure (supposition de l'etape 4 confirmee) ;
  pentatonique en triades sur cycle impair : message et table gardee (supposition de l'etape 2 confirmee).
- Ouverte le 2026-12-02 (Fx) : la regle "deux cases voisines ne portent jamais le meme accord" est trop stricte, un
  meme accord sur deux cases arrive souvent. Piste : une probabilite de repetition par style, mesuree dans les
  corpus, a la place de l'interdiction ; le cas pentatonique en cycle impair disparait alors.
- Restee ouverte depuis PALIER-1.md : composer hors du DAW, rendu de partition, mode de composition en notation.
  Cadre le 2026-12-02 (`CADRAGE-PARTITION.md`) ; les cinq questions sont tranchees le meme jour (DECISIONS.md,
  section Partition). Ne bloque pas le 0.1.

- SUPPOSE : texture par defaut `independantes` pour tous les styles ; `fusion` au choix dans le cadre secondaire.
- SUPPOSE : la graine va de 0 a 9999 (un pas de reglage par graine, mappable).
- SUPPOSE : gamme par defaut Eolien, style par defaut Rock/Pop/Folk (le seul mesure), cycle de 4 accords.
- SUPPOSE : role par defaut Accords (le chef joue les accords, un pupitre la basse).
- SUPPOSE : changement de table a la mesure suivante (pas a la fin du cycle).
- Les reglages du chef sur un pupitre sont ignores ; a griser dans l'interface.
- SUPPOSE (etape 2, 2026-12-02), question posee a Fx : pentatonique majeure ou mineure en triades avec un cycle
  impair (3, 5 ou 7 accords) ne compose pas (deux triades seulement, et deux accords voisins doivent differer). Le
  chef garde la table d'avant et affiche le message. Choix proposes : A) refus affiche, la table d'avant reste (fait,
  recommande : rien de cache, l'interface de l'etape 5 pourra griser) ; B) passer seul en quatre sons et le dire ;
  C) arrondir le cycle au nombre pair superieur et le dire.
- SUPPOSE (etape 2) : la recette du chef est fixe hors reglages : tempo 120 (sans effet sur la table), mesure 4/4,
  une section "A", depart sur la tonique et boucle, quatre voix, ecriture libre, tessitures par defaut. Avec deux
  accords par mesure et un cycle impair, la section fait N mesures et le cycle s'y joue deux fois.
- Ecart signale (etape 2) : le plan d'architecture parlait d'une permutation de pointeur pour publier la table ;
  la regle du depot (CLAUDE.md, code temps reel, qui prime sur DECISIONS.md) et cette fiche disent copie de taille
  fixe sous SpinLock. C'est la copie qui est faite (780 octets au plus).
- SUPPOSE (etape 1, 2026-12-02) : tonique a egalite de quintes (six dieses ou six bemols : fa# ou solb majeur, re# ou
  mib mineur), l'ecriture en bemols (solb majeur, mib mineur). Regle `tonique-ecriture`, a valider par Fx. Le reste
  suit l'armature la plus simple (sib majeur plutot que la# majeur), deja demande.
- SUPPOSE (etape 3, 2026-12-02) : une note commune a deux accords voisins est tenue, pas rejouee (lecture litterale de
  "un accord qui change coupe les notes qui partent et attaque les nouvelles"). Pour un piano, on pourrait preferer
  tout rejouer : a confirmer a l'ecoute de l'etape 6.
- SUPPOSE (etape 3) : velocites fixes, basse 96, accords 80 (les nuances viennent au palier 3, plan).
- SUPPOSE (etape 3) : canaux fixes, basse canal 1, accords canal 2, en sortie "son role" comme "les quatre voix". Le
  plan prevoit une table role vers canal modifiable (Fx : "ok") ; pas au 0.1, Live fusionne les canaux.
- SUPPOSE (etape 3) : le cycle est compte depuis le debut du morceau avec la mesure courante de l'hote ; un changement
  de mesure en cours de morceau coupe tout et recale le cycle comme si toute la piste etait dans la nouvelle mesure.
  JUCE ne donne pas le numero de mesure en VST3, mais l'hote donne le debut de la derniere mesure (Live le renseigne) :
  on pourra y caler le cycle si Fx joue des morceaux a mesures changeantes.
- SUPPOSE (etape 3) : depart (ou boucle, saut) au milieu d'une case : l'accord de la case en cours attaque tout de
  suite, plutot que d'attendre la case suivante.
- SUPPOSE (etape 3) : un chef contourne se tait mais continue de diffuser sa table ; les pupitres jouent toujours.
- Ecart signale (etape 3) : le plan dit "repli par fichier en memoire partagee" ; pas au 0.1 (deja note plus haut).
- SUPPOSE (etape 4, 2026-12-02) : les suggestions d'une case se classent au style tel qu'il est mesure (Surprise
  0,5) : la probabilite d'un accord est la part des progressions permises qui le posent la. Le reglage Surprise ne
  change pas le classement (il ne pese que sur le tirage des cases libres). Autre lecture possible : classer a la
  Surprise reglee (a 1, tout a egalite).
- SUPPOSE (etape 4) : la case choisie est consideree libre et sans depart force sur la tonique (la saisir l'impose) ;
  un accord egal a une case imposee voisine n'est pas propose (ce serait le tenir, pas en poser un nouveau).
- SUPPOSE (etape 4) : emplacements, tourner un reglage le range tout de suite dans l'emplacement courant (pas de
  bouton "ranger") ; un emplacement jamais visite prend une copie des reglages du moment. Le mode, le role, la sortie
  et le temoin ne sont pas ranges (ils sont propres a l'instance et a sa piste).
- SUPPOSE (etape 4) : changer d'emplacement change les parametres du chef par des gestes vus de l'hote ; si ces
  reglages sont aussi automatises dans Live, l'automation et l'emplacement se disputent (accepte en 0.x).
- SUPPOSE (etape 4) : on tire un clip par role (deux zones, basse et accords), sur un chef comme sur un pupitre ; le
  clip porte le nom du role, de la tonique, du mode et des accords, en ASCII (`vii°` devient `viidim`).
- Constate (etape 4) : le calcul des suggestions coute jusqu'a 0,5 s (8 cases, quatre sons, fx-mineur-plus : 21
  accords possibles). Le selecteur de l'etape 5 devra le lancer hors du fil de message.
- SUPPOSE (etape 5, 2026-12-02) : le selecteur montre les suggestions du moteur (8 au plus) avec leur probabilite, les
  accords du mode a place fixe (ordre des degres ; en quatre sons, triades puis septiemes, comme le moteur qui choisit
  parmi les deux), et 16 emprunts au plus sans probabilite : dominantes secondaires (V/x, ou V7/x en quatre sons),
  puis accords majeurs et mineurs (semi-diminues en quatre sons) des modes paralleles, du plus emprunte au moins
  emprunte (majeur, mineur naturel, mineur harmonique, mixolydien, dorien, phrygien, lydien, mineur melodique) ; les
  accords diminues et augmentes d'un autre mode sont laisses a la saisie. Autre voie possible : declarer ces emprunts
  dans la demande pour que le moteur les classe aussi (plus lent, garde de cout).
- SUPPOSE (etape 5) : ~~un clic fixe la case et ferme le selecteur~~ (remplace en 0.0.6 : un clic fait entendre et
  preselectionne, "Fixer" impose, le selecteur reste ouvert) ; pas d'ecoute au survol (le plugin sort du MIDI, il
  faudrait jouer l'accord sur la piste : a voir a l'etape 6). ~~Le selecteur s'ouvre sur place, par-dessus le cycle et
  le cadre secondaire, la bande restant visible.~~ Remplace en 0.0.4 (retour d'ecoute 5) : panneau a la place du cadre
  secondaire, sous le cycle.
- SUPPOSE (etape 5) : chiffrage classique seulement dans l'interface ; la question classique / moderne reste ouverte.
- SUPPOSE (etape 5) : sur un menu deroulant, le clic ouvre la liste : pas de double-clic = defaut, le defaut est ecrit
  dans l'info-bulle (les curseurs ont le double-clic).
- SUPPOSE (etape 5) : les libelles du reglage `rythme` deviennent "Un par mesure", "Deux par mesure" (seul le texte
  change, l'identifiant et les valeurs restent : une automation deja ecrite garde son effet).
- ~~SUPPOSE (etape 5) : fenetre de 800 x 560 par defaut, 680 x 480 au moins~~ (960 x 720 et 760 x 640 en 0.0.4) (un etat plus petit est agrandi) ; a la taille
  minimale, les rangees du selecteur qui ne tiennent pas sont cachees et le selecteur le dit.

## Etape F (2026-12-02) : catalogue dans le moteur, 0.0.9

Fait : `catalogue (base, demande, K)` dans `progression.h` (regle `catalogue-k-meilleures`) : les K progressions
permises les plus probables, au poids du style mesure (Surprise 0,5, la graine ne sert pas), avec la part de chacune,
la masse couverte et le nombre de progressions permises ; classement exact, egal au tri de l'enumeration complete.
`tirerQueue` (regle `catalogue-queue`) : un tirage hors de la liste par rejet, 64 essais au plus, usage de hasard 2.
Ligne de commande `compost catalogue <recette> [--k] [--section]`, outil MCP `catalogue_progressions` (regle
`mcp-catalogue`). Moteur 0.9.0. Rien ne change a l'ecoute dans le plugin : la liste arrive dans l'interface a l'etape G.

- Constate (0.0.9, Linux du depot, 2 coeurs) : 8 cases en quatre sons, K = 500 : 30 ms en ionien, 200 ms en
  fx-mineur-plus, 133 ms en ionien avec sept emprunts. Sous les 2 secondes du cadrage : pas d'elagage. Non mesure sur M2.
- SUPPOSE (0.0.9) : 64 essais pour la queue (cadrage, section 2.3) ; essais epuises ou queue vide : la derniere de la
  liste.
- SUPPOSE (0.0.9) : l'outil MCP liste 50 progressions par defaut, 500 au plus (la liste du plugin) ; la ligne de
  commande va jusqu'a 10 000.
- SUPPOSE (0.0.9) : deux rotations d'une meme boucle ont exactement la meme probabilite et toutes deux sont listees
  (le depart sur la tonique en garde plusieurs : I IV I V et I V I IV) ; l'egalite se tranche par l'ordre des accords
  du mode. Les regrouper est une question pour l'interface (etape G).
- SUPPOSE (0.0.9) : gardes du catalogue : celle du generateur (3e7), les tables de maximums (4e6 nombres) et la
  recherche (K x cases x accords possibles sous 4e6) ; au-dela, un refus qui nomme le champ.

## Etape G (2026-12-02) : rang, Nouvelle et la liste dans l'interface, 0.0.10

Fait (cadrage du catalogue, etape 3 ; `DECISIONS.md`, reponses 1, 2 et 8) : parametre `rang` (curseur "Commune ->
Rare", nouvel identifiant, range dans les emplacements) ; `surprise` muet ; moteur `choisirAuRang` (regle
`catalogue-rang`, usage de hasard 3) ; la progression choisie enregistree par ses accords (etat version 5, enfant
CHOIX, attributs des emplacements) ; liste des 500 dans la fenetre, a droite du cycle (cadre "Progressions"), ecoute
au clic d'une ligne, choix au double-clic, Entree ou "Choisir". Moteur 0.10.0, plugin 0.0.10.

- Un etat 0.0.9 redonne la meme progression : le choix est marque a recalculer, le chef refait une fois le calcul de
  surprise et graine, puis enregistre les accords. Une recette d'avant n'a pas change de sens (le moteur lit toujours
  surprise et graine) ; une recette ecrite par le plugin 0.0.10 porte les accords choisis en cases.
- SUPPOSE (0.0.10) : Nouvelle tire une position a egalite dans une fenetre de plus ou moins 5 % de masse autour du rang
  (cadrage, section 2.5), a regler a l'oreille. Constate : pres du milieu, en 4 cases et triades, la fenetre ne couvre
  que deux ou trois progressions (i VII i VII et i VII VI VII pesent beaucoup) ; Nouvelle y retombe souvent sur la meme.
- SUPPOSE (0.0.10) : graine 0 = la progression visee par le curseur, sans tirage ; une autre graine = une voisine
  tiree. Glisser le curseur remet la graine a 0 (pas le double-clic ni l'automation du rang).
- SUPPOSE (0.0.10) : un choix ne vaut que pour ses reglages (gamme, style, sons, longueur, cases fixees, rang,
  graine). Changer l'un d'eux fait choisir au rang ; revenir en arriere ne rend pas une ligne choisie dans la liste
  (sauf si le curseur la vise encore). Fixer une case a l'accord qu'elle joue garde la progression ; liberer une case
  fait choisir au rang.
- SUPPOSE (0.0.10) : les cases fixees au selecteur restent des contraintes de la liste (chaque ligne les porte) ; la
  progression choisie n'est pas ecrite en cases fixees.
- SUPPOSE (0.0.10) : ecoute d'une ligne au clic (pas au survol, cadrage 2.4) : 0,6 s par accord, disposition simple
  du selecteur (`dispositionEcoute`), pas la conduite des voix de la composition.
- SUPPOSE (0.0.10) : etiquettes d'une ligne a cette etape : "rotation du n" (meme boucle qu'une ligne d'avant, jouee
  depuis une autre case ; question laissee a l'etape G par l'etape F). Les rotations restent listees, pas regroupees.
  Styles et familles viendront aux etapes H et suivantes.
- Constate (0.0.10) : le catalogue refuse certains reglages (trop de combinaisons : styles sans table en quatre sons
  sur 7 ou 8 cases, union pentatonique et fx-mineur-plus des 6 cases dans ces styles). SUPPOSE : le chef prend alors le
  generateur au style mesure (Surprise 0,5) avec la graine, et la liste le dit. A revoir avec les tables par style.
- Le curseur va au cent-millieme de la masse (0,001 %) : une ligne choisie, meme rare, se retrouve sous son point.

## Etape H (2026-12-02) : tables par style, 0.0.11

Fait (cadrage du catalogue, section 3 et etape 4 ; `DECISIONS.md`, reponse 3 et retour d'ecoute 6) : six tables de
ChoCo (jazz, blues, latin et bresil, folk et country, soul et funk, classique) a cote de pop rock, chacune avec sa
notice (`savoir/tables/NOTICE.md`) et l'empreinte de l'archive ; le modele devient un melange pese de styles (regle
`style-ponderation`) ; `style` muet avec conversion (etat version 6) ; score de style par progression (regle
`style-score`) dans le rapport, dans `compost catalogue` et dans la liste du plugin ; filtre par style de la liste
(regle `style-filtre`). Moteur 0.11.0, plugin 0.0.11.

- Pop rock pese seul redonne les tables actuelles : teste au bit pres (progression, catalogue, table du chef).
- SUPPOSE (0.0.11) : "un peu de" = 35 % ; filtre a partir d'un score de 1, affichage seulement (le rang et Nouvelle
  parcourent toute la liste) ; Electro et Perso d'un etat d'avant -> Pop rock, Jazz/Funk/Hip-hop -> Jazz et un peu de
  Soul et funk ; score = P dans le style / moyenne des P des styles, cases imposees exclues ; menus Style et Un peu de
  ne montrent que les deux poids les plus lourds (un troisieme, mis par automation, est remis a 0 au prochain geste
  sur ces menus).
- SUPPOSE (0.0.11) : sous-corpus de ChoCo gardes et exclus, regle genre iReal Pro -> style, grilles de plus de 1000
  accords et exercices ecartes (`outils/donnees/LISEZMOI.md`, "choco.py"). Licences d'origine de When in Rome,
  Nottingham, iReal Pro, Jazz Corpus et Winterreise a relire avant la 1.0.0.
- Reste de l'etape 4 du cadrage : Chordonomicon en comptages agreges (styles absents de ChoCo). Suite : etape I,
  familles de fonctions.

## Etape I (2026-12-02) : familles de fonctions, 0.0.12

Fait (cadrage du catalogue, section 4 et etape 5 ; `DECISIONS.md`, retour d'ecoute 2 : "les deux modeles", liste classee
puis familles) : 17 familles reconnues sur les accords d'une progression (`moteur/include/compost/familles.h`), chacune
regle de la base avec sa definition, sa source lue le 2026-12-02 et son test (`savoir/regles/familles-fonctions.json`,
test `familles`, exemples positifs et negatifs par famille) ; une progression peut en porter plusieurs. Etiquettes sous
chaque ligne de la liste, filtre par famille a cote du filtre par style (regle `famille-filtre`), dans la ligne de
commande (`compost catalogue --famille`) et l'outil MCP (`famille`). Moteur 0.12.0, plugin 0.0.12. Rien ne change a
l'ecoute.

- Familles : andalouse, axe (I V vi IV et rotations, lecture mineure i bVI bIII bVII), annees 50, anatole (I vi ii V,
  iii vi ii V, VI7 II7), ii V I, double plagale, eolienne (et Mario), navette, marche, cadence parfaite (au sens large :
  authentique, V renverse et vii° compris), plagale, rompue, demi-cadence, cycle des quintes, dominante secondaire,
  emprunt (mode parallele, majeur <-> mineur naturel), sans dominante. Les cadences phrygienne (iv6 V) et la
  substitution tritonique ne sont pas reconnues.
- SUPPOSE (0.0.12) : marche harmonique a partir de trois enonces d'un modele de deux accords (deux feraient d'I IV V I
  une marche) ; filtre d'affichage seulement, comme le filtre par style ; en boucle, la reprise compte (V I IV en
  boucle est un cycle de quintes : 12 des 186 boucles de 4 triades en ionien le portent par la reprise) ; andalouse
  seulement sur la tonique mineure ; menus de filtre sans double-clic (defaut dans l'info-bulle, comme les autres menus,
  supposition de l'etape 5).
- Constate (0.0.12) : sans emprunts declares, le catalogue d'un mode diatonique ne contient aucun accord hors du mode,
  donc ni "emprunt" ni "V/x" ; ces familles servent avec les emprunts et les cases fixees au selecteur. En eolien, IV
  (majeur, dorien) suivi de bVII se lit V/x ; en pentatonique mineure, un enchainement diatonique du mineur naturel peut
  aussi se lire V/x : a ecouter.
- Lignes de la liste sur deux rangs (32 pixels) : les accords, puis les familles en petit ; a la taille minimale, quatre
  lignes et demie visibles.

## Etape J (2026-12-02) : les pistes, 0.0.13

Fait (cadrage du catalogue, section 6 et etape 6 ; reponse 7c de Fx) : l'option "port MIDI virtuel" (reglage
`port_virtuel`, coupe par defaut ; nom du port dans l'etat, `port_nom` ; menu "Port MIDI" du cadre secondaire). La
sortie de l'instance part aussi, sur un fil a part, vers un port du systeme ; dans Live, chaque piste de son ecoute ce
port sur son canal (basse 1, accords 2). Pas de changement de version d'etat (lecture tolerante).

- A faire avec Fx (machine Windows injoignable le 2026-12-02) : l'essai du port Windows MIDI Services dans Live 12,
  latence mesuree, et le Set modele en groupes repliees (option C). Protocole et marche a suivre : `../NOTES.md`,
  etape J.
- SUPPOSE (0.0.13) : option ecrite avant l'essai, parce que l'essai en a besoin ; elle envoie ce que sort l'instance
  (Sortie "Les quatre voix" pour les deux roles) ; port absent : reessai toutes les deux secondes, le pied le dit ;
  file de 4095 evenements, pleine : evenements perdus et comptes.

## Retours d'ecoute du 0.1 (2026-12-02), etape A : 0.0.3

Fait : ordre du menu des gammes, tonique a egalite en dieses, reglage `chiffrage`, reglage `communes`, case liberee
en recliquant, texture expliquee (voir `../NOTES.md`). Les etapes B a D (rang Commune -> Rare, styles filtrables,
portee et noms de notes, selecteur dans la meme fenetre, strumming) suivent.

- SUPPOSE (0.0.3) : `chiffrage` et `communes` sont propres a l'instance (ni ranges dans les emplacements ni diffuses
  par le chef) : chaque piste choisit selon son instrument.
- SUPPOSE (0.0.3) : "recliquer dessus la libere" se lit dans le selecteur (recliquer l'accord allume) ; un clic sur la
  case du cycle continue d'ouvrir le selecteur.
- SUPPOSE (0.0.3) : ordre dans les familles, du plus usuel au moins usuel (mineur harmonique, phrygien dominant... ;
  mineur melodique, lydien dominant, altere...). "Andalou" n'est pas un mode de la base (cadence) : rien d'ajoute.
- SUPPOSE (0.0.3) : moderne = ecriture de reference du moteur (degres rapportes a la gamme majeure de la tonique).
- SUPPOSE (0.0.3) : supposition de l'etape 3 sur les notes communes tranchee par Fx (retour 11) : reglage, defaut Tenues.

## Retours d'ecoute du 0.1 (2026-12-02), etape B : 0.0.4

Fait : les voix du cycle sur un grand systeme (cle de sol, cle de fa, armature, alterations, nom de chaque note),
code reutilisable pour la page Partition (`../src/Portee.h`, modele de dessin et rendu separes) ; orthographe par le
moteur (`compost::orthographier`, la regle du MusicXML) ; selecteur d'accords dans la fenetre, a la place du cadre
secondaire ; fenetre 960 x 720 par defaut (voir `../NOTES.md`). Restent C (rang Commune -> Rare, styles filtrables)
et D (strumming).

- SUPPOSE (0.0.4) : le selecteur prend la place du cadre secondaire quand une case est choisie (une des deux voies
  proposees dans la consigne) ; le cycle reste visible au-dessus, plus serre. Autre voie : un panneau fixe sous le
  cycle, toujours visible, qui demanderait une fenetre plus haute.
- ~~SUPPOSE (0.0.4) : sur la portee, le nom de la note sans octave~~ Tranche par Fx le 2026-12-02 : octave ecrite sur
  la portee (fait en 0.0.5, a la francaise : La3 = 440 Hz).
- SUPPOSE (0.0.4) : police Leland (celle de MuseScore) plutot que Bravura : meme licence, fichier cinq fois plus
  leger ; a changer d'un fichier si Fx prefere l'autre a l'oeil.
- SUPPOSE (0.0.4) : rondes pour les accords tenus (une case = une mesure ou une demi-mesure), sans chiffre de mesure
  ni liaisons : la portee montre les hauteurs, la duree viendra avec le strumming (etape D) et la page Partition.
- SUPPOSE (0.0.4) : voix hors du role joue en gris, celles du role en clair, la case jouee en orange (comme les points
  du 0.1).

## Etape D (2026-12-02) : strumming, 0.0.7

Fait : bibliotheque de 26 motifs de jeu d'accords (`savoir/motifs/jeux.json`, notices sourcees, test `motifs`), regles
`motif-lecture`, `motif-notes-communes`, `motif-basse-tenue` ; `compost::compiler` et `compost::rythmer` dans le
moteur (0.7.0) ; `harmonie.motif` dans la recette ; reglages `duree_accord` et `motif` (nouveaux identifiants),
`rythme` muet et converti (etat version 4) ; lecture temps reel par frappes, clips par la meme fonction que la
lecture. Les questions du cadrage (`CADRAGE-CATALOGUE.md`, section 9) sont tranchees par Fx le 2026-12-02
(`../DECISIONS.md`) : les recommandations suivies en 0.0.7 sont confirmees.

- Tranche par Fx (question 5) : "Deux par mesure" disparait au profit des motifs ; il devient 1/2 mesure + plaque
  (le Set sonne pareil).
- Tranche par Fx (question 6, choix a) : notes communes tenues seulement entre notes plaquees entieres ; rejouees avec
  un motif.
- SUPPOSE (0.0.7) : la duree "2 mesures" vit dans le plugin seulement ; la recette garde `accords_par_mesure` (1 ou 2)
  et la partition MusicXML reste en accords plaques.
- SUPPOSE (0.0.7) : un motif sans ligne de basse laisse la basse tenir l'accord (regle `motif-basse-tenue`).
- SUPPOSE (0.0.7) : index d'arpege depuis la voix grave des quatre voix (1 = basse) : en deux instances, la basse joue
  l'index 1, les accords les autres.
- SUPPOSE (0.0.7) : tresillo et habanera tenus jusqu'a l'attaque suivante (grille du cadrage en notes courtes) ;
  forces (110, 85, 30) et gate par motif ; grilles "deduites" ; position du bubble. A valider a l'oreille.
- SUPPOSE (0.0.7) : version 0.0.7 : 0.0.5 et 0.0.6 deja prises par les retours sur le 0.0.4 et le 0.0.5.

## Etape E (2026-12-02) : motifs par familles, 0.0.8

Fait : 13 motifs de plus (39 en tout), sources et notes dans `savoir/motifs/jeux.json` : folk (D DU UDU), boom-chicka,
train beat, stab house, dembow, cumbia, tumbao, montuno sur clave 2-3, rumba flamenca, cloche standard 12/8, ternaire
lent, valse jazz, polka. Menu Motif par groupes d'usage (huit notices `groupe-motif-...` dans
`savoir/regles/motifs.json`, champ `groupe` de chaque motif), du plus simple au plus dense dans chaque groupe
(`compost::attaquesParMesure`) ; `motifsDuPlugin` seulement allonge (rangs d'avant inchanges). Moteur 0.8.0.

- Valide par Fx le 2026-12-02 (`../DECISIONS.md`) : les huit groupes et leur ordre (Tenus et pulses ; Pop, rock,
  folk ; Basse et accord alternes ; Contretemps reggae et ska ; Funk et danse ; Afro-latins et claves ; Jazz, swing
  et ternaires ; Arpeges et piano), regles de niveau I signees Fx.
- SUPPOSE (0.0.8) : densite = dates d'attaque distinctes, toutes lignes confondues, notes fantomes comprises,
  ramenee a une mesure de 4/4 ; a egalite, l'ordre fige.
- SUPPOSE (0.0.8) : les ternaires 12/8 (cloche, ternaire lent) sont ecrits en 4/4 sur 12 pas (triolets de croches),
  pour tomber juste dans un Set en 4/4 ; un vrai 12/8 a l'hote viendra avec la mesure de l'hote.
- Valide par Fx le 2026-12-02 : grilles deduites (train beat en croches, stab house sur une mesure, montuno, tumbao
  avec accord tenu, rumba flamenca, basse du ternaire, boom-chicka sur l'index 3, polka). Ecartes faute
  de grille ou parce qu'ils doublent l'existant : partido-alto, Bo Diddley (= clave son 3-2), second line (tresillo en
  doubles), soca, highlife, anticipation pop (il faudrait connaitre l'accord suivant).
- Accepte par Fx le 2026-12-02 : les automations de l'hote sur `motif` (valeur de 0 a 1) se decalent avec la liste
  allongee, comme pour les modes (NOTES.md) ; l'etat et les emplacements gardent le rang.

## Retours sur le 0.0.4 (2026-12-02) : 0.0.5

Fait : ecoute au clic (case du cycle, accord du selecteur ; MIDI et temoin, a l'arret comme en lecture, choix de Fx),
octave sur la portee, Chiffrage au-dessus du cycle, clignotement du selecteur corrige.

- SUPPOSE (0.0.5) : l'ecoute dure une seconde et joue les voix du role de l'instance (comme la lecture), pas toujours
  les quatre : on entend ce que jouera l'instrument de la piste.
- SUPPOSE (0.0.5) : un accord du selecteur s'entend dans une disposition simple (basse de l'accord en dessous, autres
  sons serres au-dessus du sol3), pas dans la conduite des voix que le chef calculera une fois la case fixee.

## Retours sur le 0.0.5 (2026-12-02) : 0.0.6

Fait : clic sur une note pour l'entendre seule ; selecteur qui preselectionne au clic et impose sur "Fixer" (Entree,
double-clic), sans se fermer (reponses a choix de Fx, `../DECISIONS.md`).

- SUPPOSE (0.0.6) : un clic sur une note ne rouvre pas le selecteur (seul le clic hors des tetes l'ouvre).
- SUPPOSE (0.0.6) : recliquer l'accord deja fixe le libere tout de suite, sans "Fixer" (retour d'ecoute 10 garde).
- SUPPOSE (0.0.6) : apres "Fixer", le selecteur reste sur la meme case (pas de passage automatique a la suivante).
- SUPPOSE (0.0.6) : une note cliquee sonne meme si elle est de l'autre role que l'instance (canal de sa voix) : on a
  clique dessus pour l'entendre. A confirmer par Fx (autre voie : seulement les notes du role de la piste).
