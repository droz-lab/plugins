# Compost : cadrage du catalogue, du style, du strumming et des pistes

Cadrage seul, aucun code. Ecrit le 2026-12-02 par Claude (etape C de la chaine des retours d'ecoute, tache
planifiee, Fx absent). Il repond aux retours d'ecoute 1, 2, 6, 7 et 8 du 0.1 (`DECISIONS.md`, section "Retours
d'ecoute du 0.1"). `DECISIONS.md` fait foi ; rien d'ici n'y entre tant que Fx n'a pas tranche (section 8).

Sources : chaque fait vient d'une page lue le 2026-12-02 (adresse donnee a cote), ou du code du depot (fichier
nomme). Ce qui est calcule ou deduit par Claude est dit comme tel. Ce qui n'a pas ete verifie est marque "non
verifie".

## 1. Intention

Ce que Fx a dit (retours d'ecoute du 0.1, 2026-12-02) :

- Retour 2 : "Nouvelle" randomise la graine ; un curseur a l'aveugle et un numero ne suffisent pas pour choisir.
  Partir des plus communes vers les plus rares. Reponses : les deux modeles (liste classee de la plus commune a la
  plus rare, puis familles de fonctions) ; Surprise remplace par le rang (curseur "Commune -> Rare", Nouvelle tire au
  hasard pres du rang).
- Retour 6 : pas de categories hermetiques ; toutes les progressions dans un meme selecteur, le style suggere
  d'apres les donnees existantes et filtrable.
- Retour 8 : "deux par mesure" joue deux fois plus vite au lieu de repeter chaque accord. Un systeme de strumming
  des que possible, distinct de la rythmique de percussion, qui reference plaques, blanche, noire, croche, double,
  valse, skank, gallop, ghost, clave, etc.
- Retour 1 : dommage d'avoir deux pistes par role (plugin + son). Le VST reste autonome : pas de patch Max, pas de
  plugins charges dans Compost ; faire au mieux.

En une phrase : on choisit une progression dans une liste classee qu'on voit (chiffrage affiche), filtree par
style et par famille de fonctions, on la joue avec un motif de jeu d'accords nomme, et on compte le moins de pistes
possible dans Live.

## 2. Catalogue unique des progressions

### 2.1 Ce que le moteur sait deja

Lu dans `moteur/include/compost/progression.h` et `moteur/src/progression.cpp` :

- Une progression est une suite de cases ; chaque accord libre est un accord du mode (triades, ou triades et
  quatre sons) ou un emprunt declare ; deux cases voisines different ; depart sur la tonique et boucle par defaut.
- Sa probabilite P vient d'un modele de suites d'accords d'ordre 2 (repli a l'ordre 1 puis 0) compte dans les
  tables du profil (`savoir/tables/rock-corpus.json`, `savoir/tables/billboard.json`, additionnees pour
  `rock-pop-folk`).
- Le moteur calcule deja, par programmation dynamique sur les couples (accord d'avant, accord courant), soit la
  somme de toutes les progressions permises (pour tirer et pour les suggestions), soit le maximum (Surprise 0). Le
  tirage pese chaque progression P^b, b = (1 - Surprise) / Surprise.

Le catalogue est donc deja la : c'est l'ensemble des progressions permises, chacune avec sa P. Il manque de
l'enumerer dans l'ordre et de le montrer.

### 2.2 Combien de progressions

Calcul de Claude (formule des coloriages d'un cycle : (k-1)^n + (-1)^n (k-1), divise par k pour fixer la premiere
case sur la tonique ; boucle, voisins differents, cycle de n cases, k accords permis). Le depart
sur une tonique en quatre sons ouvre deux premiers accords (I et I7) : colonnes 14 et 21, compte double (4 082
et non 2 041 pour 4 cases), plus si un emprunt est pose sur la tonique ; une case imposee reduit le compte.

| Cycle | 7 accords (triades) | 14 accords (quatre sons) | 21 accords (avec 7 emprunts) |
|---|---|---|---|
| 2 | 6 | 13 | 20 |
| 3 | 30 | 156 | 380 |
| 4 | 186 | 2 041 | 7 620 |
| 5 | 1 110 | 26 520 | 152 380 |
| 6 | 6 666 | 344 773 | 3 047 620 |
| 8 | 239 946 | 58 266 481 | 1 219 047 620 |

Jusqu'a quelques milliers, on enumere tout. Au dela, on n'enumere que la tete de liste.

### 2.3 Comment enumerer et classer

Recommande : les K meilleures progressions par la meme programmation dynamique, en gardant a chaque etat non plus
la meilleure suite mais les K meilleures (liste triee, fusion des listes des predecesseurs). C'est la variante
"K meilleurs chemins" du calcul du maximum que le moteur fait deja ; elle donne exactement les K premieres
progressions par P decroissante, sans parcourir les autres. La boucle (le dernier accord revient au premier) se
traite comme aujourd'hui (`remonterBoucle`), en fixant le couple de depart (premier et deuxieme accord), puis en
fusionnant les listes obtenues pour chaque couple.

- K = 500 (tranche par Fx le 2026-12-02, question 1) : assez pour couvrir la plus grande partie de la masse de probabilite dans les cas
  courants (a mesurer, etape 1), assez peu pour un calcul court.
- La queue (rang au dela de K) n'est pas listee mais reste atteignable : "Nouvelle" pres du bout "Rare" tire dans
  la queue avec le tirage actuel, en excluant les K de tete (rejet), avec un nombre d'essais borne (64, SUPPOSE) ;
  si la tete couvre presque toute la masse et que les essais s'epuisent, Nouvelle prend la derniere de la liste.
- Masse couverte : la somme des P des K premieres, divisee par la somme de toutes les progressions permises (que le
  moteur calcule deja), dit quelle part du style la liste montre. Elle s'affiche.

Cout (estimation de Claude, a mesurer a l'etape 1) : etats = k^2 (196 en quatre sons), cases = n, listes de K, et
le calcul refait pour chaque couple de depart (2 x 14 = 28 en quatre sons). Pour n = 8, k = 14, K = 500 : de
l'ordre de 28 x 8 x 196 x 14 x 500, soit environ 300 millions d'operations plus les fusions de listes : quelques
secondes au pire, hors du fil audio (le fil compositeur existe deja, `Chef.cpp`). Pistes si c'est trop lent : K
plus petit pour les longs cycles, ou elaguer les couples de depart dont le maximum ne peut entrer dans les K. Le
moteur a deja une garde de cout (`combinaisons > 3e7`, `progression.cpp`) ; le catalogue aura la sienne.

Cache : la liste depend de (profil ou ponderation de style, mode, sons, cycle, emprunts, cases imposees, depart,
boucle). Elle se calcule a la demande dans le fil compositeur, se garde en memoire (quelques listes recentes) et ne
s'ecrit pas dans l'etat : elle se recalcule a l'identique (rendu deterministe).

### 2.4 Ce qu'on voit avant de choisir

Une liste integree a la fenetre, qu'on fait defiler (pas un menu qui s'ouvre par-dessus : retour 5, compact, rien
qui recouvre), une ligne par progression :

`12  i VI III VII   3,1 %   pop rock 0,8   cadence : aucune ; famille : boucle eolienne`

- le rang ; le chiffrage, dans l'ecriture choisie (classique ou moderne) ;
- la part du style (P divisee par la somme), pas un nombre de morceaux : c'est une probabilite du modele, pas un
  comptage direct de chansons (a dire dans l'info-bulle) ;
- les etiquettes de style et de famille (sections 3 et 4) ;
- au survol, l'ecoute au clic de 0.0.5 joue la progression (meme mecanisme, une case apres l'autre) (SUPPOSE).

### 2.5 Le curseur "Commune -> Rare" et "Nouvelle"

Le curseur remplace Surprise. Trois lectures possibles du curseur (question 2) :

- a. Position en masse cumulee (recommande) : le curseur x de 0 a 1 vise la progression ou la masse cumulee depuis
  la tete atteint x. 0 : la plus commune ; 0,5 : la progression "mediane" du style ; pres de 1 : la queue. Avantage :
  le milieu du curseur est le style tel qu'il est mesure, comme l'ancien Surprise 0,5 ; le geste suit ce qu'on
  entend. Inconvenient : les rares se serrent pres du bout droit.
- b. Rang en echelle logarithmique : x vise le rang exp(x . ln N). Les rares ont plus de place ; le milieu ne
  correspond a rien de mesure.
- c. Rang lineaire : simple, mais le curseur passe presque toute sa course dans des progressions rares.

"Nouvelle" tire au hasard une progression voisine du rang vise : dans une fenetre de masse [x - 0,05 ; x + 0,05]
(SUPPOSE), chaque progression pesee par sa P. Le tirage reste a compteur (`moteur/include/compost/hasard.h`) avec
un nouvel usage numerote (`Usage::catalogue = 2`), pour ne pas changer les tirages deja ecrits.

### 2.6 Ce que devient la graine

Aujourd'hui la graine (0 a 9999, automatisable) choisit un tirage. Proposition :

- L'identifiant stable d'une progression est son chiffrage (texte, par exemple `i VI III VII`), pas un numero. Un
  rang change des que la base change (nouvelle table, nouveau style) ; le chiffrage, jamais. Le choix s'enregistre
  dans l'etat et dans la recette comme cases fixees, ce qui existe deja (`Demande::cases`).
- La graine reste la graine de "Nouvelle" et des autres tirages a venir (motifs, humanisation) ; elle n'est plus le
  moyen de choisir une progression.
- Le curseur "Rang" est un nouveau parametre (nouvel identifiant `rang`, CLAUDE.md : jamais de reutilisation).
  `surprise` reste declare pour l'hote (identifiants stables a vie) mais n'agit plus, et sort de l'interface.
- Le parametre `style` (menu Classique, Rock/Pop/Folk, Jazz/Funk/Hip-hop, Electro, Perso) reste declare et muet
  quand la ponderation de la section 3 arrive (nouveaux identifiants, un par style pese). Etat ancien : le style
  choisi devient une ponderation a 100 % sur ce style (les profils sans table restent a egalite, comme aujourd'hui).

Tension avec deux decisions de Fx, nommee ici et posee en question 8 : `DECISIONS.md` dit "Graine automatisable et
mappable dans Live" pour changer de progression (Plugin 0.1, 2026-12-01) et "une suggestion acceptee s'enregistre
comme reglages et graine" (Generation). La proposition remplace la graine par le chiffrage comme identifiant de la
progression choisie ; la graine reste automatisable mais pilote Nouvelle a rang constant. Rien n'est remplace tant
que Fx n'a pas repondu.

### 2.7 Etats, recettes et automations existants

- Etat : `version_etat` monte. A la lecture d'un etat ancien, le chef recalcule une fois la progression avec
  l'ancien calcul (surprise, graine) et la fixe en cases. Le morceau sonne pareil.
- Recettes : le format (`savoir/FORMAT.md`) garde `surprise` et `graine` en lecture ; une recette ancienne donne la
  meme progression. Les nouvelles ecrivent les cases et `rang`.
- Automations : une automation de `graine` dans un Set existant continue de changer de progression (la graine
  pilote "Nouvelle" a rang constant), mais pas vers les memes progressions qu'avant. Une automation de `surprise`
  ne fait plus rien. A dire dans les notes de version (0.x : pas de promesse, mais on previent).

## 3. Style non hermetique

### 3.1 Principe

Pas de menu "style" qui enferme : un seul catalogue, chaque progression porte des scores de style, et le style
choisi est une ponderation, pas une porte.

- Ponderation : le modele de suites d'accords devient un melange des tables par style, pese par un curseur par
  style (ou un style principal et "un peu de" un autre). Le classement et les tirages suivent ce melange.
- Suggestion : pour une progression donnee, son score dans chaque style (sa probabilite dans le modele du style,
  divisee par sa probabilite dans le modele de tous les styles) donne "plutot pop rock, un peu soul". C'est la
  ligne de la section 2.4.
- Filtre : "montrer seulement ce qui est courant en jazz" garde les progressions dont le score jazz depasse un
  seuil, sans en supprimer du catalogue.

Ce n'est possible qu'avec des tables par style. Aujourd'hui il n'y en a qu'une famille mesuree.

### 3.2 Quelles donnees existent

Dans le depot : Rock Corpus (200 morceaux, CC BY 4.0) et McGill Billboard (890 annotations, CC0), voir
`savoir/tables/NOTICE.md`. Rien de mesure pour classique, jazz, electro (`savoir/profils/familles.json`).

Corpus ouverts lus le 2026-12-02 :

| Corpus | Contenu | Style par morceau | Licence | Taille |
|---|---|---|---|---|
| ChoCo, de Berardinis et al. 2023 (https://zenodo.org/records/7706751, https://www.nature.com/articles/s41597-023-02410-w.pdf) | 20 086 fichiers JAMS, 1 575 409 accords, tonalite annotee (20 029) ; 18 corpus reunis | par sous-corpus ; iReal Pro a un champ style par grille (jazz, blues, bresilien, latin, country, pop), Weimar a style et groove | CC BY 4.0 sauf JAAH, Chordify, sonates de Mozart en CC BY-NC-SA 4.0 (https://github.com/smashub/choco) ; Band-in-a-Box "not for commercial use" (https://smashub.github.io/docs/choco/metadata_license) | zip de 467,1 Mo |
| Chordonomicon, Kantarelis et al. 2024 (https://arxiv.org/html/2410.22046v1, https://huggingface.co/datasets/ailsntua/Chordonomicon) | 667 858 grilles d'Ultimate Guitar, accords absolus, sans tonalite | genre Spotify de l'artiste, pas du morceau ; `main_genre` sur 277 925 morceaux | CC BY-NC 4.0 (donnees) | CSV de 264 Mo |
| Weimar Jazz Database (https://jazzomat.hfm-weimar.de/download/download.html) | 456 solos | Traditional, Swing, Bebop, Cool, Hardbop, Postbop, Fusion | ODbL | non note |
| When in Rome (http://github.com/MarkGotham/When-in-Rome) | plus de 2 000 analyses de 1 500 oeuvres en chiffres romains, dont les chorals de Bach | classique | CC BY-SA 4.0 pour les nouveaux contenus, licence d'origine pour le reste | non note |
| Hooktheory (https://github.com/edychat/sheetsage, https://hooktheory.com/api/trends/docs) | environ 20 Mo de grilles ; API de probabilites d'accord suivant | aucun genre | CC BY-NC-SA 3.0 ; API "totally fine for personal use" (https://forum.hooktheory.com/t/hooktheory-api-and-vst-plug-in/237) | 20 Mo |
| 9GDB, Alicante (https://grfia.dlsi.ua.es/cm/projects/prosemus/database.php) | 856 pieces, 9 styles (baroque, classique, romantique, pre-bop, bop, bossa, blues, pop, celtique) | oui | "research purposes only" | non note |

Ce qui manque (meme source) : reggae, electro, metal, hip-hop et latin n'ont aucun corpus ouvert annote par des
experts sous licence permissive ; seul Chordonomicon les couvre, par l'etiquette Spotify de l'artiste. Funk et
gospel sont minces. En electro, une "grille" d'accords a peu de sens pour une bonne partie du repertoire.

### 3.3 D'ou tirer les tables par style

Recommande, dans cet ordre (question 3) :

1. ChoCo, sans Band-in-a-Box ni les trois sous-corpus NC : ajoute jazz (iReal Pro, Weimar), blues, bresilien et
   latin (iReal Pro), folk (Nottingham), classique (When in Rome, Winterreise), en degres puisque la tonalite est
   annotee. Licence compatible avec une table derivee distribuee, comme les deux tables actuelles. A verifier par
   sous-corpus a l'etape 3 (licence lue dans le fichier, pas seulement dans la page de ChoCo).
2. Chordonomicon pour les styles que rien d'autre ne couvre, en comptages agreges seulement, cite, et seulement
   tant que Compost est gratuit (licence NC) : decision de Fx (DECISIONS : "gratuit avant tout, dans le respect du
   legal"). Deux defauts a afficher : genre de l'artiste, grilles d'amateurs, tonalite a estimer.
3. Pas Hooktheory, iRb, 9GDB : pas de licence de redistribution lue.

Chaque table garde son niveau de savoir (P, C ou I) et sa notice, comme aujourd'hui.

## 4. Familles de fonctions

Deuxieme entree du catalogue (retour 2, "les deux") : au lieu du rang, on part d'une famille, puis on voit les
progressions de cette famille classees de la plus commune a la plus rare.

Familles proposees, reconnues par des regles sur le chiffrage (deterministes, testables, chacune avec sa source a
citer a l'etape 4) :

| Famille | Regle de reconnaissance (sur le cycle, boucle comprise) |
|---|---|
| Cadence parfaite (authentique) | V ou V7 (ou vii o) suivi de I ou i |
| Cadence plagale | IV ou iv suivi de I ou i |
| Demi-cadence | le cycle s'arrete sur V |
| Cadence rompue (evitee) | V suivi de vi ou VI |
| Cadence phrygienne et andalouse | iv6 V en mineur ; descente i VII VI V |
| Emprunts (melange modal) | un accord hors mode, emprunte au mode parallele (bVI, bVII, iv en majeur) |
| Marches | un motif de deux accords repete a un intervalle fixe (quintes descendantes, tierces) |
| Cycle des quintes | au moins trois fondamentales enchainees par quarte ascendante |
| Boucles modales sans dominante | aucune fonction dominante (eolien i VI III VII, mixolydien I bVII IV) |
| Pedale et ostinato | deux accords en alternance, ou une basse commune |
| ii V I et turnarounds | ii V I, I vi ii V, iii vi ii V |

La fonction de chaque accord vient deja du profil quand il en a une (`savoir/fonctions/quinn.json`, d'apres Open
Music Theory). Une progression peut etre dans plusieurs familles. SUPPOSE : les noms et les regles seront ecrits et
sources a l'etape 4 ; la liste ci-dessus est une proposition de Claude, pas une source.

## 5. Strumming : les jeux d'accords

### 5.1 Ce qui remplace le reglage "rythme"

Deux reglages au lieu d'un :

- Duree d'un accord (rythme harmonique) : 2 mesures, 1 mesure, 1/2 mesure. C'est ce que faisait "deux par mesure",
  qui a surpris Fx.
- Motif (jeu d'accords) : comment l'accord est joue pendant sa duree : plaque, blanches, croches, skank, etc.

Ce que Fx attendait de "deux par mesure" (chaque accord repete deux fois) est "1 mesure" + motif "blanches".
Nouveaux identifiants (`duree_accord`, `motif`) ; `rythme` reste declare et n'agit plus. Etat ancien : "Un par
mesure" donne 1 mesure + plaque ; "Deux par mesure" donne ce qu'il jouait (1/2 mesure + plaque), pour que le Set
sonne pareil (question 5).

Distinct de la rythmique de percussion (retour 8) : le motif ne joue que les notes de l'accord realise par la
conduite des voix ; la batterie viendra au palier 3 avec son propre format.

### 5.2 Les motifs

Legende des grilles : `X` attaque accentuee, `x` attaque, `g` note fantome (etouffee, presque sans hauteur), `-`
tenue, `.` silence, `B` basse seule. Sauf mention, 4/4 sur 16 pas de double croche groupes par temps
(1 e & a | 2 e & a | 3 e & a | 4 e & a). "Deduit" : grille posee par Claude parce que la source decrit sans noter.

| Motif | Grille | Detail | Source |
|---|---|---|---|
| Plaque (ronde) | `X--- ---- ---- ----` | tenu toute la duree | valeurs de notes (deduit) |
| Blanches | `x--- ---- x--- ----` | | deduit |
| Noires | `x--- x--- x--- x---` | quatre par mesure, facon Freddie Green | https://jazzguitar.be/blog/jazz-guitar-chord-rhythms |
| Croches | `x.x. x.x. x.x. x.x.` | bas sur les temps, haut sur les "et" | https://fachords.com/guitar-strumming-patterns |
| Croches rock (palm mute) | `x.x. x.x. x.x. x.x.` | toutes vers le bas, courtes (Ramones) | https://www.premierguitar.com/articles/28265-how-to-jam-out-like-the-ramones |
| Doubles | `xxxx xxxx xxxx xxxx` | bas sur 1 et "&", haut sur "e" et "a" | https://www.premierguitar.com/rhythm-rules-syncopated-16th-note-rhythms |
| Valse (3/4, 12 pas) | `B... x... x...` | basse et accent sur 1, accords plus legers sur 2 et 3 | https://tunable.pages.dev/rhythm/waltz-pattern/ (source modeste) |
| Skank ska | `..x. ..x. ..x. ..x.` | coup vers le haut sur chaque contretemps | https://en.wikipedia.org/wiki/Ska_stroke |
| Skank reggae | `.... X... .... X...` | accord court et percussif sur 2 et 4 | https://en.wikipedia.org/wiki/Ska_stroke, https://www.berklee.edu/berklee-today/spring-2015/The-Woodshed-Bubblin |
| Bubble (orgue reggae) | main gauche `..x. ..x. ..x. ..x.`, main droite `.... X... .... X...` | droit ou swingue | https://www.berklee.edu/berklee-today/spring-2015/The-Woodshed-Bubblin |
| Gallop | `x.xx x.xx x.xx x.xx` | une croche et deux doubles, etouffe | https://en.wikipedia.org/wiki/Heavy_metal_gallop |
| Ghost (chucks) | `X.g. X.g. X.g. X.g.` (deduit) | note fantome : duree, presque pas de hauteur, tres douce | https://en.wikipedia.org/wiki/Ghost_note |
| Funk en doubles (scratch) | `XggX ggXg XggX gXgg` (deduit) | mouvement continu, doubles non accentuees etouffees | https://www.guitarworld.com/lessons/funk-guitar-scratching-beginners |
| Clave son 3-2 | `x..x ..x. ..x. x...` | sur deux mesures de 2/2 ou une de 4/4 | https://en.wikipedia.org/wiki/Clave_(rhythm) |
| Clave son 2-3 | `..x. x... x..x ..x.` | inversion des deux moities (deduit de la meme page) | idem |
| Clave rumba 3-2 | `x..x ...x ..x. x...` | | idem |
| Tresillo (8 pas) | `x..x ..x.` | 3 + 3 + 2 | https://en.wikipedia.org/wiki/Tresillo_(rhythm) |
| Habanera (8 pas) | `x..x x.x.` (deduit) | tresillo et deuxieme temps | idem |
| Pompe manouche | `x... X... x... X...` | quatre coups courts, leger accent sur 2 et 4 | https://www.premierguitar.com/rhythm-rules-gypsy-jazz-primer |
| Charleston | `x--- --x. .... ....` | noire pointee et croche, avec swing | https://learn.jazzguitarlessons.net/blog/jazz-guitar-toolbox-2-3-basic-comping-rhythms |
| Bossa (2/4, 8 pas) | basse `B... B...`, accord `x.x. .x..` | sans swing, syncope decalee en deuxieme mesure | https://en.wikipedia.org/wiki/Bossa_nova |
| Stride | `B... x... B... x...` | basse ou octave sur 1 et 3, accord sur 2 et 4 | https://en.wikipedia.org/wiki/Stride_piano |
| Shuffle | croches `x.x.` avec swing 66 % | premiere croche au moins double de la seconde | https://en.wikipedia.org/wiki/Swung_note |
| Arpege | index montant ou descendant | notes de l'accord l'une apres l'autre | https://en.wikipedia.org/wiki/Arpeggio |
| Alberti | index `1 3 2 3` en doubles (durees deduites) | grave, aigu, milieu, aigu | https://en.wikipedia.org/wiki/Alberti_bass |

Restent incertains (sources en desaccord ou partitions illisibles) : position du bubble (contretemps chez Berklee,
"e" et "a" chez https://www.soundbrenner.com/blogs/articles/reggae-rhythm), deuxieme mesure de la bossa, montuno
(motif de deux mesures cale sur la clave 2-3, https://en.wikipedia.org/wiki/Guajeo, grille exacte non trouvee en
texte), coup vers le haut de la pompe. Ils entrent en SUPPOSE, a valider a l'oreille par Fx.

### 5.3 Format de motif pour le moteur

Inspire de la tablature de batterie (une ligne par voix, https://en.wikipedia.org/wiki/Drum_tablature), des lignes
d'index de Cthulhu (1 = la note la plus grave de l'accord ; velocite, gate et retard par pas,
https://medias.audiofanzine.com/files/cthulhu-manual-475318.pdf) et des champs de Band-in-a-Box (120 tics par
noire, duree, avance, poids, https://www.pgmusic.com/manuals/bbw2026full/chapter14.htm). Un motif est un objet de
la base (`savoir/motifs/*.json`), avec niveau de savoir et source comme le reste :

```json
{
  "id": "motif-bossa",
  "titre": "Bossa nova, guitare, facon Joao Gilberto",
  "niveau": "C",
  "source": { "ref": "Wikipedia, Bossa nova", "url": "https://en.wikipedia.org/wiki/Bossa_nova" },
  "mesure": "2/4", "pas": 8, "mesures": 1, "swing": 50, "gate": 60,
  "voix": { "B": "B...B...", "A": "x.x..x.." }
}
```

- Voix : `A` accord entier, `B` basse seule, `H` voix du haut sans la basse, `1` a `8` index d'arpege.
- Symboles : `X` velocite 110, `x` 85, `g` 30 et tres court, `-` tenue, `.` silence (valeurs SUPPOSE, a l'oreille).
- Champs : `swing` en pour cent (50 droit, 66 shuffle), `gate` en pour cent du pas, `avance` en tics de 120 par
  noire (facultatif), `sens` facultatif (`D` et `U`, pour un decalage de quelques millisecondes entre cordes,
  plus tard).
- Un motif plus court que la duree de l'accord se repete ; plus long, il se coupe au changement d'accord.
- Les notes communes tenues (retour 11, reglage deja fait en 0.0.3) : une note commune tenue d'un accord au
  suivant n'est pas rejouee si le motif attaque sur le premier pas ; avec un motif rythme, elle est rejouee
  (question 6, choix a de Fx le 2026-12-02).

## 6. Une piste par role, sans Max ni plugin heberge

### 6.1 Ce que disent les sources

- Live prend la sortie MIDI d'un plugin : une piste choisit dans "MIDI From" la piste du plugin, puis le plugin.
  Mais "Live merges all MIDI channels to one channel when being routed internally from track to track. It is
  therefore not possible to send MIDI to separate tracks via separate MIDI channels."
  (https://help.ableton.com/hc/en-us/articles/209070189-Accessing-the-MIDI-output-of-a-VST-plug-in ; article sans
  date, il dit "VST" sans preciser VST3.)
- Le choix par canal sous "MIDI From" n'existe que pour un port externe : "The Input Channel chooser offers the
  individual input channels of the selected MIDI port" (https://www.ableton.com/en/live-manual/12/routing-and-i-o).
  Un fil KVR le confirme : la sortie multicanal d'un plugin "arrives in the receiving track as MIDI channel 1 data"
  (https://www.kvraudio.com/forum/viewtopic.php?p=8643817).
- Sortie MIDI d'un VST3 JUCE vers Live 12.0.10 : fonctionne (https://forum.juce.com/t/midi-cc-from-vst3-in-ableton-live-11/51107).
  C'est ce que Compost fait deja.
- Plusieurs bus MIDI : le code JUCE (`juce_audio_plugin_client_VST3.cpp`, branche master,
  https://raw.githubusercontent.com/juce-framework/JUCE/master/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp)
  ne declare qu'un bus d'evenements en sortie ; "VST3-wrapped JUCE plugins only support up to one input/output event
  bus" (https://forum.juce.com/t/multiple-midi-port-vst3-processing/61662). Il faudrait modifier JUCE ; et rien de
  lu ne montre que Live proposerait un choix par bus. Non verifie dans Live.
- External Instrument : envoie le MIDI d'une piste vers un instrument pose sur une autre piste ou vers un port
  externe (manuel Live 12, meme page). Il ne separe pas une sortie en canaux : il ne regle pas le probleme.
- Port MIDI virtuel : Windows MIDI Services a des bouclages integres, multi-clients, sans pilote, deploye par
  etapes en 2026 (https://blogs.windows.com/windowsexperience/2026/02/17/making-music-with-midi-just-got-a-real-boost-in-windows-11/).
  loopMIDI annonce un pilote jusqu'a Windows 10 (https://www.tobias-erichsen.de/?p=53) et a casse sous Windows 11 en
  mars 2026 (https://forums.steinberg.net/t/tool-loopmidi-for-virtual-midi-interfaces-stopped-working-win11-solved/1026745).
  JUCE ne cree un port virtuel que sur Linux, macOS et iOS (https://docs.juce.com/master/classMidiOutput.html) :
  sous Windows, il doit exister avant. Sur un port externe, Live filtre les canaux.

### 6.2 Ce que ca donne

Le minimum avec le routage interne de Live est d'une instance de Compost par role : Live fusionne les canaux, donc
chaque piste de son doit ecouter une source qui ne sort que son role. Et une piste qui porte Compost (place
d'instrument) ne peut pas porter aussi l'instrument du son (deduit : un seul instrument par chaine ; Live n'accepte
pas les VST comme effets MIDI, non verifie sur source).

Options, pour N roles :

| Option | Pistes | Avantages | Limites |
|---|---|---|---|
| A et B. Aujourd'hui : le chef joue deja un role (FICHE : chef Accords, pupitre Basse), un pupitre par autre role, chacun avec sa piste de son | 2N | rien a faire, c'est le minimum en routage interne | le retour 1 |
| C. A, et chaque paire (Compost + son) rangee dans un groupe de Live replie | 2N, vues comme N | une ligne par role a l'ecran, mixage par groupe | le nombre reel ne baisse pas |
| D. Port virtuel en option : le chef sort chaque role sur son canal vers un port (Windows MIDI Services), chaque piste de son l'ecoute sur son canal | N + 1 | le vrai "une piste par role" | dependance systeme ("cable MIDI virtuel obligatoire" est dans "A ne pas refaire") ; pas d'export hors temps reel ; synchro hors du moteur de Live ; envoi hors du fil audio a ecrire |
| E. Clips : chaque role se depose en clip sur sa piste de son (deja fait, "je garde ce passage") | N (Compost retire ensuite) | zero piste en plus une fois fige | plus rien de vivant |
| F. Modifier JUCE pour plusieurs bus | ? | | aucun indice que Live s'en servirait ; fork de JUCE |

Recommandation (question 7) : C comme organisation par defaut (un Set modele ou chaque paire est groupee et
repliee), D comme option pour qui accepte un port virtuel, E pour figer. On le dit honnetement a Fx : avec Live seul
et sans Max, une piste par role n'est pas atteignable en routage interne ; Compost est deja au minimum (2N), le
mieux est de ranger chaque paire en groupe. Premier essai a faire, dont tout depend : Live 12 accepte-t-il un VST3
en effet MIDI devant un instrument sur la meme piste ? (Si oui, N pistes sans rien d'autre.) Puis, avant de coder
D, un essai du port Windows MIDI Services dans Live 12 sur la machine Windows.

## 7. Options comparees et recommandation

| Sujet | Recommande | Autres options |
|---|---|---|
| Classement | K meilleures par programmation dynamique, K = 500, queue atteignable | tout enumerer (impossible au dela de 6 cases en quatre sons) ; tirages repetes et comptes (approximatif) |
| Curseur | masse cumulee (le milieu = le style mesure) | rang logarithmique ; rang lineaire |
| Identifiant | le chiffrage fixe dans l'etat | le rang (instable) ; la graine (aveugle) |
| Style | ponderation de tables par style, score affiche, filtre | menus fermes (refuse par Fx) |
| Donnees | ChoCo sans les parts NC, puis Chordonomicon en agrege tant que c'est gratuit | Chordonomicon seul ; rien de plus |
| Rythme | duree d'un accord + motif nomme | garder "rythme" et ajouter des motifs |
| Pistes | paires groupees et repliees ; port virtuel en option apres essai | statu quo ; fork de JUCE |

Pourquoi : chaque recommandation reutilise ce que le moteur fait deja (programmation dynamique, hasard a compteur,
cases fixees, tables et notices), ne casse aucun Set existant, et ne promet rien que les sources ne disent pas.

## 8. Etapes

Chaque etape est une PR qui passe le Verdict et monte la version (retour 12), installable depuis le Droz Software
Center. Ordre recommande (question 4) : les motifs d'abord, demandes "des que possible" ; l'ordre suivra la reponse
de Fx.

1. Motifs. `savoir/motifs/` avec les motifs de la section 5.2, lecteur du format, `duree_accord` et `motif` dans le
   plugin et la recette, `rythme` muet avec conversion. C'est fait quand : chaque motif rendu en `.mid` a ses
   attaques aux pas de sa grille (test) ; aucune note pendue au changement d'accord ni a l'arret ; un etat 0.0.5
   recharge sonne pareil ; rendu WAV sec et traite par motif, envoye a Fx.
2. Catalogue dans le moteur. `catalogue(base, demande, K)` : les K premieres progressions par P, la masse couverte,
   la queue par rejet borne. C'est fait quand : pour un cycle de 4 en triades (186 progressions), la liste egale le
   tri de l'enumeration complete ; pour 8 cases en quatre sons, K = 500, temps mesure sur M2 et note dans
   `NOTES.md` (sous 2 secondes, sinon elagage) ; meme demande, meme liste, sur Linux et Windows.
3. Rang, Nouvelle, et le catalogue dans l'interface. Parametre `rang`, liste integree (rang, chiffrage, part,
   etiquettes), ecoute au survol, choix fixe en cases ; `surprise` muet ; `version_etat` monte avec conversion.
   C'est fait quand : un etat 0.0.5 recharge donne la meme progression ; une recette ancienne aussi ; Nouvelle
   reste dans la fenetre du rang ; tests communs et pluginval niveau 5 verts ; capture envoyee.
4. Tables par style. Script de comptage de ChoCo (sous-corpus permis, licences lues dans les fichiers), notices,
   niveau de savoir ; ponderation dans le modele ; `style` muet avec conversion ; score de style par progression ;
   filtre. C'est fait quand : chaque table a sa notice et son empreinte ; pop rock pese seul redonne les tables
   actuelles ; les scores d'une progression sont dans le rapport de la ligne de commande. Fait le 2026-12-02 (0.0.11,
   etape H de la chaine) : six tables ChoCo (jazz, blues, latin, folk, soul et funk, classique) ; voir `PALIER-2.md`,
   etape H. Chordonomicon fait le 2026-12-03 (0.0.15, etape K2) : electro, hip-hop, reggae, metal, punk, tonalite
   estimee ; voir `NOTES.md`, etape K2.
5. Familles de fonctions. Regles de reconnaissance sourcees, etiquettes dans le catalogue, entree par famille.
   C'est fait quand : chaque regle a son test (exemples positifs et negatifs) et sa source ; une progression peut
   porter plusieurs familles. Fait le 2026-12-02 (0.0.12, etape I de la chaine) : 17 familles,
   `savoir/regles/familles-fonctions.json` ; voir `PALIER-2.md`, etape I.
6. Pistes. D'abord l'essai : un VST3 en effet MIDI devant un instrument dans Live 12, resultat note. Puis un Set
   modele en groupes (option C) ; essai du port Windows MIDI Services dans Live 12 sous Windows (option D), latence
   mesuree ; si l'essai est bon et que Fx le veut, l'option, envoi hors du fil audio. C'est fait quand : les deux
   essais sont notes dans `NOTES.md` ; le Set modele s'ouvre avec une ligne par role. En cours le 2026-12-02 (0.0.13, etape J) :
   l'option port virtuel est ecrite (l'essai en a besoin), coupee par defaut ; les essais dans Live et le Set modele
   restent a faire avec Fx (machine Windows injoignable), protocole dans `NOTES.md`.

## 9. Questions pour Fx

Option recommandee en premier. Tranchees par Fx le 2026-12-02 (`../DECISIONS.md`, "Reponses au cadrage du
catalogue") : 1a, 2a, 3a, 4a, 5 conforme a la 0.0.7, 6a, 7c, 8 "ses accords" (proche de a).

1. Combien de progressions montrer dans la liste ?
   a. les 500 plus communes, la queue atteignable par Nouvelle (recommande)
   b. les 100 plus communes
   c. toutes quand c'est possible (jusqu'a quelques milliers), sinon 500
2. Que vise le curseur "Commune -> Rare" ?
   a. la masse cumulee : le milieu du curseur est le style tel qu'il est mesure (recommande)
   b. le rang en echelle logarithmique : plus de place pour les rares
   c. le rang lineaire
3. D'ou tirer les styles ?
   a. ChoCo (licences permissives) d'abord, puis Chordonomicon en comptages agreges tant que Compost est gratuit
      (recommande)
   b. ChoCo seulement : moins de styles, aucune licence non commerciale
   c. Chordonomicon d'abord : tous les styles, genre de l'artiste, licence non commerciale
4. Dans quel ordre faire les chantiers ?
   a. motifs (strumming) d'abord, puis catalogue, puis styles et familles (recommande : c'est le retour qui sonne,
      Fx l'a demande "des que possible")
   b. catalogue d'abord, puis motifs
   c. styles d'abord
5. Un Set qui jouait "deux par mesure" :
   a. garde ce qu'il jouait (un accord par demi-mesure), le nouveau motif "blanches" est au choix (recommande : rien
      ne change sans qu'on le demande)
   b. passe a "un accord par mesure, en blanches" (ce que "deux par mesure" voulait dire pour Fx)
6. Notes communes avec un motif rythme :
   a. tenues seulement quand le motif est plaque ; rejouees avec un motif (recommande)
   b. le reglage "notes communes" s'applique aussi aux motifs
7. Les pistes :
   a. chaque paire (Compost + son) en groupe replie dans un Set modele ; port virtuel en option apres un essai
      (recommande)
   b. les groupes seulement, pas de port virtuel
   c. essayer d'abord le port virtuel
8. La graine (tension avec "graine mappable" et "suggestion enregistree comme graine", DECISIONS) :
   a. la progression choisie s'enregistre par son chiffrage ; la graine reste automatisable et pilote Nouvelle a
      rang constant (recommande)
   b. garder la graine comme identifiant de la progression, le rang en plus
   c. un numero de catalogue stable a la place de la graine

## 10. Suppositions

- K = 500 tranche par Fx (question 1). SUPPOSE : fenetre de Nouvelle de plus ou moins 5 % de masse ; a regler a
  l'oreille.
- SUPPOSE : l'ecoute au survol de la liste reprend l'ecoute au clic de 0.0.5.
- SUPPOSE : les familles de la section 4 sont une proposition de Claude, a sourcer a l'etape 4.
- SUPPOSE : velocites des symboles de motif (110, 85, 30) et gate ; a l'oreille.
- SUPPOSE : grilles marquees "deduit" en 5.2, bubble, bossa en deuxieme mesure, pompe : a valider par Fx. Le montuno
  est entre en 0.0.8 comme squelette deduit (cote 2 sur les temps, cote 3 en contretemps).
- SUPPOSE : Live n'accepte pas un VST3 comme effet MIDI avant un instrument (non verifie sur source) ; c'est ce qui
  impose une piste Compost a part. A verifier dans Live a l'etape 6.
- SUPPOSE : la regle "deux cases voisines different" reste en place pour le catalogue ; si elle devient une
  probabilite de repetition (question ouverte du palier 2), les comptes de 2.2 montent et la methode ne change pas.
- Lecture de licences par Claude, pas par un juriste : ChoCo hors parts NC et Billboard, Rock Corpus en table
  derivee distribuee ; Chordonomicon seulement tant que Compost est gratuit.
