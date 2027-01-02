# Base de connaissances de Compost : format des fichiers

Format 1. Lu par le moteur (`../moteur/src/savoir.cpp`), verifie a chaque PR par le test `compost_moteur`.
Tout est du JSON en UTF-8. Un champ inconnu est une erreur : une faute de frappe ne passe pas en silence.

## base.json, le manifeste

```json
{
  "format": 1,
  "systemes": ["systemes/12-tet.json"],
  "modes": ["modes/tradition.json"],
  "regles": ["regles/gammes.json"],
  "tables": ["tables/rock-corpus.json"],
  "fonctions": ["fonctions/quinn.json"],
  "profils": ["profils/familles.json"],
  "ecritures": ["ecritures/ecritures.json"],
  "motifs": ["motifs/jeux.json"],
  "batterie": ["batterie/patrons.json"]
}
```

- `format` : 1. Il monte seulement quand un ancien fichier ne peut plus etre lu tel quel.
- `systemes`, `modes`, `tables`, `fonctions`, `profils`, `ecritures`, `motifs`, `batterie` (facultatifs), `regles` : des listes de fichiers, chemins
  relatifs a ce dossier. L'ordre ecrit ici est l'ordre de lecture : il ne depend pas du systeme de fichiers, donc la
  meme base donne le meme resultat partout. Les systemes sont lus d'abord, puis les modes (qui nomment leur systeme),
  les regles, les tables, les fonctions, les profils (qui nomment leurs tables et leur fonction), les
  profils d'ecriture, les motifs et enfin les patrons de batterie.
- Le plugin embarque ces fichiers dans son binaire et les lit en memoire (`chargerBase` sur une liste de fichiers
  nommes comme ici, `modes/fx.json`) : meme manifeste, meme ordre, memes verifications que sur disque. Les noms
  sont sensibles a la casse (Windows et macOS les confondent sur disque, pas la memoire) : les ecrire tels quels.
- Des que le manifeste declare `ecritures`, chaque profil nomme par une regle stylistique doit en etre un.
- Un systeme, une famille de modes, une table, une fonction, un profil et un profil d'ecriture portent les memes champs qu'une regle (`id`, `titre`, `niveau`,
  `source`, `signe`, `test`) : leur notice. Elle est rangee avec les regles, sous leur identifiant.

## Un fichier de regles

```json
{
  "format": 1,
  "regles": [
    {
      "id": "identifiant-de-la-regle",
      "titre": "Ce que dit la regle, en une phrase",
      "niveau": "C",
      "famille": "stylistique",
      "source": { "ref": "Auteur annee", "url": "https://...", "licence": "CC BY" },
      "profils": ["nom-du-profil"],
      "test": "nom_du_test"
    }
  ]
}
```

| Champ | Obligatoire | Contenu |
|---|---|---|
| `id` | oui | minuscules sans accent, chiffres, tirets simples. Unique dans toute la base, stable a vie |
| `titre` | oui | une phrase |
| `niveau` | oui | `P` prouve (mesure ou mathematique), `C` convention d'une tradition nommee, `I` imaginaire personnel |
| `famille` | non | `perceptive` ou `stylistique`, pour une regle d'ecriture. Pas de champ pour le reste |
| `source.ref` | oui | la reference. Sans source : `choix Fx`, et le niveau est alors `I` |
| `source.url` | non | adresse de la source |
| `source.licence` | oui | licence des donnees ou du texte dont la regle est tiree |
| `signe` | au niveau `I` | qui porte ce choix |
| `profils` | si `stylistique` | les profils ou la regle est active. Elle ne l'est nulle part ailleurs |
| `test` | oui | nom du test qui verifie la regle |

## Un fichier de systemes de hauteurs

Racine : `{ "format": 1, "systemes": [ ... ] }`. Exemple complet : `systemes/12-tet.json`. En plus de la notice :

| Champ | Contenu |
|---|---|
| `periode` | nombre de pas par periode, de 2 a 64. Le moteur calcule modulo cette valeur : aucun "12" dans le code |
| `rapport` | rapport de frequence d'une periode (2 = octave) |
| `reference` | `{ "pas": 69, "hz": 440 }` : le diapason |
| `naturels` | pas des notes sans alteration, croissants. Leur nombre est le nombre de noms de notes |
| `noms` | par langue, les noms des notes. La premiere langue sert a l'affichage, toutes sont lues ; casse libre pour les lettres sans accent |
| `accords.saut` | regle de construction : un son tous les `saut` noms (2 = empilement de tierces) |
| `accords.qualites` | les qualites connues : `sons`, `casse` du chiffre romain, `marque` (avant la figure : `°`, `M`), `suffixe` (apres la figure : `sus4`), puis soit `pas` au-dessus de la fondamentale, soit `degres`. Pour une qualite a `degres` : `classique` (chiffrage classique de l'etat fondamental : `54`) et `retard` (`4-3`), facultatifs. `fixe` : vrai si la marque suffit en chiffrage classique (`ø7`, `°7`) |
| `accords.figures` | une liste par nombre de sons : le chiffre de chaque renversement (`["5", "4"]` pour deux sons, `["", "6", "64"]` pour trois) |
| `accords.alias` | ecritures acceptees en lecture : `["o", "°"]` |
| `accordages` | facultatif (etape BH, regle `accordage-micro`) : les accordages du systeme, pour jouer hors du tempere (voir dessous) |

Deux sortes de qualites. Avec `pas`, la qualite est empilee par le `saut` du systeme : ses sons portent un nom sur
deux (tierce, quinte, septieme), et un accord de septieme prolonge sa triade. Avec `degres`, la qualite dit ses
sons un a un, en degres au-dessus de la fondamentale, sans le 1 : `"4 5"` pour sus4, `"5"` pour la quinte a vide,
`"4 5 b7"` pour 7sus4. Les degres donnent les hauteurs et les noms des notes (do fa sol, pas do mi# sol). Une telle
qualite ne prolonge rien et n'est prolongee par rien : elle designe toujours le meme accord, quel que soit le mode,
et la regle du systeme ne la construit pas dans un mode (`accordsDuMode` ne rend que des accords empiles).

Limites du format 1 : une alteration (b ou #) vaut un pas ; les `pas` d'une qualite restent sous la periode, donc
pas encore d'accord de neuvieme. Deux qualites ne peuvent ni s'ecrire pareil ni avoir les memes pas. Au chargement,
le moteur ecrit puis relit chaque nom de note et chaque accord du systeme : une marque, une figure, un alias ou un
nom qui rend la lecture ambigue fait refuser le fichier. Un fichier de plus de 32 niveaux d'imbrication est refuse.

Accordages (etape BH). La musique se compose dans le systeme ; un accordage dit seulement a quelle hauteur sonne chaque
note : l'ecart de son degre au-dessus de la tonique (le degre du mode quand le mode a cette classe, sinon celui de
`degres`). Chaque accordage : `id` (`tempere` est reserve : pas d'accordage), `titre`, `degres` (l'orthographe par
defaut : un degre par classe du systeme, chaque classe une fois, le 1 en tete), puis l'une des deux formes :
- `rapports` : un rapport `"n/d"` par degre de `degres`, le premier `1/1`, croissants, sous la periode (juste intonation) ;
- `division` (pas egaux par periode), `naturels` (pas des noms sans alteration, le premier 0, croissants, sous la
  division) et `alteration` (pas d'un diese) : un degre ecrit vaut `naturels[nom] + alteration x alterations` (19 pas :
  do# = 1, reb = 2).
Un degre absent de `rapports` prend le rapport du degre de sa classe. La recette le choisit par `export.accordage`.

## Un fichier de modes

Racine : `{ "format": 1, "familles": [ ... ] }`. Une famille = une gamme mere et ceux de ses modes qu'on nomme.
La notice (source, niveau, test) est celle de la famille.

```json
{
  "id": "mineur-harmonique", "titre": "...", "niveau": "C", "source": { "ref": "...", "licence": "..." }, "test": "modes",
  "systeme": "12-tet",
  "degres": "1 2 b3 4 5 b6 7",
  "modes": [
    { "id": "phrygien-dominant", "nom": "Phrygien dominant", "alias": ["phrygien-majeur"], "rotation": 4,
      "degres": "1 b2 3 4 5 b6 b7" }
  ]
}
```

- `degres` : le chemin montant, en degres relatifs a la tonique. Un degre sans alteration est celui de la gamme des
  notes naturelles du systeme (en 12-tet : la gamme majeure). Les degres donnent a la fois les hauteurs et
  l'orthographe ; deux degres peuvent porter le meme chiffre (`b7 7` dans `fx-mineur-plus`).
- `rotation` : rang, depuis 0, du degre de la famille qui sert de tonique. Le moteur recalcule le mode par rotation
  et refuse le fichier si les `degres` ecrits ne sont pas exactement ceux-la (hauteurs et orthographe).
- `id` et `alias` : les noms sous lesquels une recette appelle le mode. Uniques parmi les modes.
- Une rotation qui ne s'ecrit pas comme un chemin montant depuis 1 est refusee (dans `fx-mineur-plus`, partir du
  dernier degre demanderait un "b1").
- Facultatifs, prevus par la recherche (`recherche/LISEZMOI.md`) et vides pour l'instant : `descendants` (chemin
  descendant s'il differe, fait de sons du mode), `poids` (`{ "melodie": [...], "harmonie": [...] }`, un nombre par degre).

## Un fichier de tables

Racine : `{ "format": 1, "tables": [ ... ] }`. Une table = un corpus compte. Elle dit combien de fois des suites
d'accords se rencontrent ; elle ne calcule ni probabilite ni surprise (c'est le travail du generateur, etape 4).
Les fichiers de `tables/` sont ecrits par `../outils/donnees/tables.py` (Rock Corpus, Billboard) et
`../outils/donnees/choco.py` (une table par style tiree de ChoCo) et `../outils/donnees/chordonomicon.py` (une table
par style tiree de Chordonomicon, tonalite estimee), jamais a la main. Un corpus par fichier,
pour que chaque fichier ait une seule licence d'origine (ChoCo : un fichier par style, tous sous la CC BY 4.0 de ChoCo ;
Chordonomicon : CC BY-NC 4.0, non commerciale) ; les notices sont dans `tables/NOTICE.md`.

Exemple abrege. Les comptes sont ceux du Rock Corpus ; les symboles sont renumerotes (le vrai fichier en a 36)
et `hors` n'a ici qu'une de ses raisons :

```json
{
  "id": "table-rock-corpus", "titre": "...", "niveau": "P",
  "source": { "ref": "...", "url": "https://rockcorpus.midside.com/", "licence": "CC BY 4.0" },
  "test": "tables",
  "systeme": "12-tet",
  "corpus": {
    "nom": "Rock Corpus (RS 200)", "version": "2.1", "recupere": "2026-12-01",
    "analyses": 400, "morceaux": 200, "script": "outils/donnees/tables.py",
    "archives": [ { "url": "https://.../rock_corpus_v2-1.zip", "sha256": "0869..." } ]
  },
  "comptages": [
    {
      "nom": "triades", "genre": "accords",
      "symboles": ["I", "i", "IV", "V", "bVII"],
      "passages": 1057,
      "hors": [["sans degre 5", 129]],
      "suites": [
        [ [0, 9280, 336] ],
        [ [0, 2, 3892, 247] ],
        [ [0, 2, 0, 2423, 201] ]
      ]
    }
  ]
}
```

| Champ | Contenu |
|---|---|
| `corpus` | de quoi refaire le comptage : nom, version, date de recuperation, nombre d'analyses et de morceaux, script, et chaque fichier compte avec son adresse et son empreinte SHA-256 |
| `comptages` | le meme corpus lu dans plusieurs vocabulaires. `nom` unique dans la table |
| `genre` | `degres` : les symboles sont des degres (`b7`). `accords` : des accords en ecriture de reference (`bVII`, `ii7`, `IM7`), a l'etat fondamental, sans accord applique |
| `symboles` | les symboles du comptage. Les lignes les designent par leur rang, depuis 0. Deux symboles ne designent jamais la meme chose |
| `passages` | nombre de passages comptes |
| `hors` | facultatif : les accords que ce vocabulaire n'a pas pu ecrire, par raison, avec leur nombre |
| `suites` | `suites[n - 1]` = les suites de n symboles. Une ligne : n rangs, puis le nombre d'occurrences, puis le nombre d'analyses ou la suite se rencontre. Lignes triees |

Ce qu'on compte (regles `table-comptage`, `table-vocabulaires`, `table-ponderation`) :

- Un passage = des accords qui se suivent dans un meme ton, sans coupure. Rien n'est compte d'un ton a l'autre, ni
  a travers un passage que le corpus n'annote pas.
- Un accord qui dure ou se repete compte une fois : une suite ne contient jamais deux fois de suite le meme symbole.
  Ce qui est "le meme" depend du vocabulaire : `I` puis `IM7` font un seul accord dans `fondamentales` et `triades`,
  deux dans `accords`.
- Un silence ne coupe pas : l'accord precedent est repute tenir (convention du Rock Corpus pour ses silences).
- Un accord applique est ramene a sa fondamentale reelle : `V/ii` compte comme `VI`.
- Une seule ecriture par hauteur : `b2`, `b3`, `#4`, `b6`, `b7` pour les fondamentales, `bII`, `bIII`, `#IV`, `bVI`,
  `bVII` pour les accords. Le choix de l'alteration est celui du tableau 2 de de Clercq et Temperley 2011. C'est le
  script qui l'applique ; le chargeur verifie seulement que deux symboles ne designent pas la meme chose.
- Trois vocabulaires au palier 1. `fondamentales` : tout accord qui a une fondamentale. `triades` : l'accord sans
  sa septieme, c'est-a-dire une triade, un accord suspendu (`sus4`, `sus2`) ou une quinte a vide. `accords` : le
  meme avec sa septieme s'il en a une.
- Comment un accord annote trouve sa qualite : on garde, tels qu'annotes, la tierce, la quarte ou la seconde
  suspendue, la quinte et la septieme ; sixtes, neuviemes, onziemes, treiziemes et basse sont ignorees. La qualite
  est celle du systeme qui a exactement ces sons.
- Rien n'est devine. Un accord sans quinte (dont une basse seule), ou dont les sons ne font aucune qualite du
  systeme, ou ecrit hors des conventions publiees de son corpus, n'entre pas dans `triades` ni `accords` : il coupe
  le passage et il est denombre dans `hors`. Il reste compte dans `fondamentales`.
- Les raisons de `hors` : `sans degre 5` (pas de quinte : basse seule, `1(b3,b7)`, et le `V11` du Rock Corpus),
  `qualite hors du systeme` (les sons gardes ne font aucune qualite : `5(b7)`, `sus2(b7)`, `1(b5,b7,3)`), `degre en
  double` (`maj7(b7)` : deux septiemes), `ecriture non documentee` (Rock Corpus : ce qui suit le chiffre n'est pas
  dans les conventions publiees par les auteurs), `fondamentale illisible`.
- Autour d'un accord ecarte, ses deux voisins comptent chacun une fois, meme s'ils sont identiques : `V V11 V`
  donne deux `V` dans `triades` et aucune transition (41 cas dans le Rock Corpus, 34 dans Billboard). Dans
  `fondamentales`, les trois n'en font qu'un.
- Chaque corpus est lu selon ses propres conventions, meme quand elles divergent : dans Billboard un `11` a une
  tierce (tableau 1 de de Haas et Burgoyne 2012) et entre comme accord de septieme ; dans le Rock Corpus `V11` est
  une triade de IV sur une basse de V, sans tierce ni quinte de V, et reste dehors.
- Le nombre d'analyses a cote du nombre d'occurrences dit si une suite est repandue : une suite frequente dans
  peu d'analyses vient de quelques morceaux qui la repetent.

Ce que le moteur verifie au chargement, en plus de la forme : chaque symbole se relit a l'identique ; chaque
symbole est compte ; une suite n'est ni plus frequente ni presente dans plus d'analyses que les suites plus courtes
qu'elle contient ; les prolongements d'une suite ne la depassent pas ; le nombre de passages est exactement le
total des suites de un moins celui des suites de deux.

Les tableaux publies par de Clercq et Temperley 2011 (fondamentales, transitions, triplets) sont retrouves a
chaque passage des tests, a partir de leurs analyses d'origine : `../moteur/tests/tables_tests.cpp`.

## Un fichier de fonctions

Racine : `{ "format": 1, "fonctions": [ ... ] }`. Une fonction = une theorie qui etiquette un accord d'apres les
degres qu'il contient. Exemple complet : `fonctions/quinn.json`. En plus de la notice :

```json
{
  "systeme": "12-tet",
  "etiquettes": [ { "id": "T", "nom": "tonique", "degres": "1 3 5 6 7", "declencheurs": "1 3" } ],
  "exceptions": [ { "degres": "1 3 6", "etiquette": "Tx" } ]
}
```

- `degres` : les noms de degres que l'etiquette admet, sans alteration. Seul le nom compte : `b7` et `7` sont le 7.
- `declencheurs` : ceux de ces degres qui departagent. Ils font partie de `degres`.
- Regle de lecture : un accord porte l'etiquette qui admet tous ses degres ; a plusieurs, celle qui a le plus de
  declencheurs dans l'accord ; encore a egalite, toutes. Aucune ne l'admet : pas d'etiquette (`iii7` chez Quinn).
- `exceptions` (facultatif) : un accord fait exactement de ces degres porte cette etiquette, avant toute autre regle.
  L'etiquette d'une exception est libre : elle n'a pas a figurer dans `etiquettes` (`Tx`).
- Une fonction etiquette, elle n'interdit rien. La source de `fonction-quinn` donne le cycle T, S, D, T comme une
  tendance du style classique, pas comme une regle : aucun enchainement n'est filtre.

## Un fichier de profils de style

Racine : `{ "format": 1, "profils": [ ... ] }`. Exemple complet : `profils/familles.json`. En plus de la notice :

| Champ | Contenu |
|---|---|
| `systeme` | le systeme de hauteurs du profil |
| `tables` | les tables ou le profil tire ses probabilites. Leurs comptes s'additionnent : chaque accord annote pese autant, quel que soit le corpus. Liste vide : rien n'est mesure, le tirage se fait a egalite et le rapport le dit |
| `fonction` | facultatif : la fonction qui etiquette les accords. Absente : pas d'etiquettes |
| `style` | facultatif : le nom court d'un style pesable ("Jazz"). Present, le profil est un style : on peut le peser (regle `style-ponderation`) et chaque progression y recoit un score (regle `style-score`). Un style repose sur au moins une table ; deux styles n'ont jamais le meme nom |
| `repetition`, `acceleration` | facultatifs (etape AD, regle `progression-repetition`) : probabilite qu'une case reprenne l'accord de la case d'avant, de 0 a 0,9 (0 par defaut : jamais), et glissement des reprises vers le debut de la phrase, de 0 a 1. Une repetition mesuree repose sur au moins une table ; la source de la mesure est dans la notice de la regle |

La notice dit ce qui est mesure et ce qui ne l'est pas : niveau `P` pour un profil qui repose sur des tables, `C`
pour une convention sourcee, `I` signe pour le reste. Le titre le dit en clair.

## Un fichier de profils d'ecriture

Racine : `{ "format": 1, "ecritures": [ ... ] }`. Exemple complet : `ecritures/ecritures.json`. Un profil d'ecriture
active les regles stylistiques qui le nomment dans leur champ `profils` ; les regles perceptives sont actives dans
tous les profils. En plus de la notice :

| Champ | Contenu |
|---|---|
| `systeme` | le systeme de hauteurs |
| `voix` | facultatif : nombre de voix impose, de 2 a 16 |
| `tessitures` | bornes comprises, la note la plus grave d'abord : `[["fa2", "sol5"]]`. Une seule paire : commune a toutes les voix (obligatoire sans `voix`). Sinon une par voix, de la basse vers le haut |

Une hauteur s'ecrit nom, alterations, octave, en notation scientifique : do4 = 60 et la4 = 69 comme en MIDI, l'octave
suit le nom (si#3 = do4). Hauteur = pas de la note + periode x (octave + 1).

## Conduite des voix et critique

Rien de ceci n'est dans un fichier : c'est ce que le moteur calcule (`../moteur/include/compost/voix.h`). Les regles
sont dans `regles/voix.json`.

- Une realisation donne a chaque accord N hauteurs, de la basse vers le haut. Candidats d'un accord : hauteurs dans
  les tessitures, basse de l'accord (son renversement) dans la voix grave, tous les sons presents (seule la quinte
  peut manquer, quand il y a moins de voix que de sons : `voix-sons`), pas de croisement.
- Verdict : identifiant de regle, accord, voix, gravite (erreur, avertissement, licence), texte. Les gravites
  dependent de la texture (`voix-gravites`) : en texture fusion, unissons, paralleles et directes sont des licences.
- Cout (`voix-plus-court-chemin`) : erreurs, puis avertissements, puis deplacement total en pas, puis ecart au
  milieu des tessitures. Plus court chemin exact dans le graphe en couches, retour en boucle compris.
- Paralleles et directes : memes definitions que music21 10.5.2, verifiees par l'oracle
  (`../moteur/tests/donnees/oracle/music21-voix.json`, ecrit par `../outils/donnees/oracle_music21.py voix`).
  Ecart voulu : le mouvement semblable d'une quinte diminuee vers une quinte juste est une directe ici, music21
  l'appelle parallele sans le compter.
- Nombre de voix "auto" (`voix-nombre-auto`) : propose, avec sa raison dans le rapport.
- Regles perceptives debrayables une a une (`eteintes`) ; une regle stylistique ne se debraye pas, on change de
  profil d'ecriture. `voix-basse` et `voix-sons` ne se debrayent pas : ils definissent l'accord.

## Progressions, probabilites et Surprise

Rien de ceci n'est dans un fichier : c'est ce que le moteur calcule a partir des tables d'un profil
(`../moteur/include/compost/modele.h` et `progression.h`). Les regles sont dans `regles/progressions.json`.

- Vocabulaire : une demande en triades lit le comptage `triades` de chaque table, une demande a quatre sons le
  comptage `accords`. Un symbole = la classe de la fondamentale reelle et la qualite ; renversement et orthographe
  ne comptent pas. Dans un vocabulaire de triades, `V7` compte comme `V`, comme dans les tables.
- Probabilite (`modele-repli`) : du contexte le plus court au plus long (deux accords au plus),
  `p_k(e) = (compte(e) + t x p_(k-1)(e)) / (n + t)`, avec n le nombre de fois ou le contexte est prolonge et t le
  nombre d'accords differents qui le prolongent. Sous l'ordre zero : tous les symboles a egalite. Un contexte jamais
  prolonge s'en remet au plus court ; le rapport le signale (`repli`).
- Contenu d'information (`information-contenu`) : `-log2` de la probabilite, en bits, parmi les accords du mode et
  les emprunts, moins l'accord d'avant. Le depart sur la tonique et les cases imposees ne changent pas cette mesure. Entropie : l'incertitude avant le choix.
- Contraintes dures (`progression-contraintes`), avant tout tirage : accords du mode ou emprunts declares, deux
  accords voisins differents, cases imposees. Par defaut la premiere case libre est sur le premier degre et la
  progression se rejoue en boucle (le contexte du premier accord est la fin de la boucle).
- Surprise (`surprise-inclinaison`) : chaque progression permise pese `P^b`, `b = (1 - s) / s`. A 0, la plus
  probable ; a 0,5, le style tel qu'il est mesure ; a 1, toutes a egalite.
- Suggestions (`progression-suggestions`, `suggestions` dans `progression.h`) : pour une case du cycle, chaque accord
  permis recoit la part des progressions permises qui le posent la (poids du style a Surprise 0,5, la case elle-meme
  libre et sans depart force sur la tonique, les autres cases gardees). Classees de la plus grande part a la plus
  petite ; contenu d'information = `-log2` de la part. Sert a la saisie accord par accord du plugin.
- Catalogue (`catalogue-k-meilleures`, `catalogue` dans `progression.h`) : les K progressions permises les plus
  probables (500 par defaut, de 1 a 10 000), de la plus probable a la moins, au poids du style a Surprise 0,5 (la
  graine ne sert pas). Classement exact, celui du tri de l'enumeration complete, sans parcourir les autres : recherche
  du meilleur d'abord, guidee par le maximum exact de ce qui peut finir chaque debut de progression. Pour chaque
  progression : ses accords (son identite), sa part (probabilite / somme de toutes les permises) et son contenu
  d'information ; pour la liste : la masse couverte et le nombre de progressions permises (exact jusqu'a 2^53,
  arrondi au-dela). A egalite exacte (deux rotations d'une boucle), l'ordre des accords du mode puis des emprunts.
- Queue du catalogue (`catalogue-queue`, `tirerQueue`) : un tirage au poids du style hors de la liste, par rejet, 64
  essais au plus ; cle = (graine, role 0, section, rang de la case, numero d'essai, usage 2). Queue vide ou essais
  epuises : la derniere de la liste.
- Rang (`catalogue-rang`, `choisirAuRang`) : le curseur "Commune -> Rare" vise une position de 0 a 1 dans la masse
  du style, la liste mise bout a bout (un segment par progression, de longueur sa part). Sans tirage : le segment qui
  contient la position. Avec tirage (Nouvelle) : une position tiree a egalite a plus ou moins 0,05 du rang ; cle =
  (graine, role 0, section, 0, 0, usage 3). Au-dela de la masse listee : le tirage dans la queue.
- Hasard (`hasard-compteur`, `hasard-cle`) : un tirage par accord nouveau, cle = (graine, role 0, section, rang de
  la case, pas 0, usage 1). Meme base, meme demande : memes accords (`calcul-reproductible`), verifie a chaque
  PR sur Linux et Windows, pas encore sur Mac.

## Chiffrage des accords

Un accord s'ecrit en degres, jamais en noms de notes. Decision de Fx (2026-12-01) : le chiffrage classique, lu dans
le mode de la recette. Forme : alterations, chiffre romain, marque, figure, crochet facultatif, puis `/degre` pour un
accord applique. Exemples : `i`, `VII`, `V7`, `iiø65`, `III+`, `I7[b7]`, `V7/ii`.

- Le chiffre designe le degre du mode. En la mineur naturel : `III` = do mi sol, `VI` = fa la do, `VII` = sol si re.
  `b` et `#` alterent ce degre : `bII` = sib re fa, `#vii°` = sol# si re.
- La casse fait la tierce, quel que soit le mode : `V` en la mineur = mi sol# si, `v` = mi sol si, `IV` = re fa# la.
  Marques : `°` diminue, `+` augmente. Sans marque, la quinte est juste.
- Figures : `6`, `64` pour les triades ; `7`, `65`, `43`, `42` pour les accords de quatre sons.
- Le `7` est la septieme que donne le mode : `I7` = do mi sol si en do majeur, sol si re fa en sol mixolydien ;
  `i7` = la do mi sol en la mineur naturel, la do mi sol# en la mineur harmonique.
- `ø7` (demi-diminue) et `°7` (septieme diminuee) designent toujours le meme accord, dans tous les modes.
- Accords sans tierce, toujours en majuscules. Chiffrage classique (decision de Fx, 2026-12-01) : `V54` = quarte
  et quinte, `V74` = quarte, quinte et septieme mineure (sol do re fa). L'ecriture moderne `Vsus4` et `V7sus4` est
  lue aussi ; le moteur ecrit la classique. `V5` (quinte a vide ; `V4` quand la quinte est a la basse) et `Vsus2`
  n'ont pas de chiffrage classique : memes ecritures dans les deux notations. Les renversements gardent l'ecriture
  moderne, la figure avant `sus` : `V6sus4`, `V65sus4`. Le chiffre designe le degre du mode, le reste ne depend pas
  du mode : `VII74` en la mineur = sol do re fa. Pas de crochet sur ces accords.
- Retard : `V4-3` designe deux accords sur la meme basse, `V54` puis `V`. La casse dit la triade d'arrivee
  (`v4-3` = mi la si puis mi sol si en la mineur). Seulement apres le chiffre d'une triade a l'etat fondamental.
  `lireAccords` le lit, `ecrireRetard` l'ecrit ; `lireAccord` ne lit qu'un accord et le refuse.
- Crochet : la septieme du mode, alteree. `I7[b7]` = do mi sol sib en do majeur, `i7[#7]` = la do mi sol# en la mineur.
- `/degre` : accord applique. Le degre vise se lit dans le mode ; ce qui precede la barre se lit dans la gamme
  majeure de ce degre (`V7/ii`, `vii°7/V`, `V/VII`).
- Ecritures acceptees en lecture : `o` pour `°`, `/o` pour `ø`.
- Les qualites connues sont celles du systeme. Tout autre texte est refuse avec un message.

Cas particuliers (regle `chiffrage-degre-du-mode`, niveau I, valides par Fx le 2026-12-01) :

- Deux degres du meme chiffre (`b7` et `7` dans `fx-mineur-plus`) : le chiffre seul designe celui sur lequel l'accord
  tient dans le mode. `VII` = sol si re, `vii°` = sol# si re. A defaut, le plus bas. Avec une alteration, `#` monte
  depuis le plus bas et `b` descend depuis le plus haut : `#VII` = sol# si# re#, `bvii°` = sol sib reb. Pour la
  septieme, le premier des deux : `i7` = la do mi sol, `i7[#7]` = la do mi sol#.
- Le mode n'a pas le degre (pentatonique) : la fondamentale se compte sur la gamme majeure, et le `7` demande un
  crochet (`I7[7]` septieme majeure, `I7[b7]` septieme mineure). Sans crochet, le moteur le dit.
- Ecarts avec music21, qui lit le meme format : en mineur, music21 hausse `vi` et `vii` en minuscules (`vii°` = sol#
  si re) ; ici on ecrit `#vii°`, ou on prend un mode qui a la sensible. Sur une triade etrangere au mode, music21 ne
  prend pas la septieme dans le mode (`i7` en do majeur = do mib sol sib) ; ici toujours (do mib sol si).

En memoire et dans les tables, un accord ne depend d'aucun mode : fondamentale comptee sur la gamme majeure, qualite
explicite. Cette ecriture de reference (`bVII`, `IM7`, `iM7`, `I+M7` ; `7` = septieme mineure) sert aux tables de
corpus, aux tests et a l'oracle, pas a la saisie. Regle `chiffrage-reference`.

## La grille texte

Etape BB (regle `grille-texte`, `../moteur/include/compost/grille.h`) : la progression comme on la note a la main, en
degres. La meme ecriture partout : champ `grille` d'une section de recette, `compost <recette.json> --grille "..."`,
`compost grille <recette.json>` (la grille de chaque section, telle que la piece la joue), champ Grille du plugin (chef).

- `|` ou un retour a la ligne separe les mesures ; les accords d'une mesure se la partagent a parts egales
  (`i VI | iv V` : deux mesures de deux accords). Barres en tete et en fin permises. Sans aucune barre, un accord par
  mesure (`i VI III VII` = quatre mesures).
- Les accords en chiffrage classique, lu dans le mode (`VII` = sol majeur en la mineur), ou moderne (`bVII`) : la
  lecture essaie l'ecriture demandee (classique par defaut ; le plugin suit son reglage Chiffrage), puis l'autre.
  Emprunts `V/V`, renversements `V65`, retards `V4-3`, ecritures `o` et `/o` : comme le chiffrage ci-dessus.
- `.` tient l'accord d'avant (`iv .` = iv sur toute la mesure, comme `iv`) ; `%` repete la mesure d'avant, seul dans
  sa mesure : apres une mesure d'un seul accord, cet accord est tenu (`i | %` = i sur deux mesures), sinon la mesure est
  rejouee (`i V | %` = `i V | i V`) ; `?` laisse la case libre (le moteur la tire).
- Une erreur nomme le caractere (depuis 1), la mesure et ce qui etait attendu : `caractere 5 (mesure 2) : "Vx" :
  attendu un accord en degres (...)`.
- L'ecriture du moteur : mesures separees par ` | `, le moins d'accords qui disent chaque mesure, `%` pour une mesure
  tenue ou rejouee ; une seule mesure de plusieurs accords finit par ` |`. Ecrire puis relire redonne la meme grille.
- Durees : en recette, `harmonie.accords_par_mesure` cases par mesure ; dans le plugin, des demi-mesures (un accord de
  1/2, 1, 2 ou 4 mesures, 2 a 8 accords).

## La recette

Une recette n'est pas un fichier de la base : c'est ce qu'on demande au moteur (`../moteur/include/compost/recette.h`,
regles `recette-format` et `recette-cycle`). Un fichier JSON en UTF-8, que la ligne de commande, le futur plugin et le
serveur MCP lisent pareil. Exemples : `../recettes/`, une par famille de style.

```json
{
  "recette": 1,
  "titre": "Nappe en la fx-mineur-plus",
  "tonique": "la",
  "mode": "fx-mineur-plus",
  "style": "electro",
  "tempo": 145,
  "graine": 20261201,
  "mesure": "4/4",
  "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
  "sections": [
    { "nom": "A", "mesures": 8, "progression": "auto", "accords": 4, "surprise": 0.3 },
    { "nom": "B", "mesures": 8, "progression": ["i", "iv", "V7", "i"] }
  ],
  "voix": { "nombre": "auto", "ecriture": "ecriture-libre", "texture": "fusion", "tessitures": [["la2", "mi5"]] },
  "export": { "pistes": "une", "velocite": 80 }
}
```

| Champ | Obligatoire | Contenu |
|---|---|---|
| `recette` | oui | 1, le format de la recette |
| `titre` | non | nom de la sequence MIDI et titre de la partition. Defaut : `Compost` |
| `tonique` | oui | nom de note, dans une des langues du systeme (`la`, `sib`, `F#`). Refusee si l'armature depasse sept dieses ou bemols (`sol#` ionien : ecrire `lab`) |
| `mode` | oui | identifiant ou alias d'un mode de la base |
| `style` | oui | identifiant d'un profil de style (`profils/`) |
| `styles` | non | ponderation des styles (regle `style-ponderation`) : `{ "rock-pop-folk": 1, "style-jazz": 0.35 }`, des poids de 0 a 1, au moins un non nul. Present : le modele est le melange de ces styles ; `style` garde la theorie (etiquettes de fonction). Absent : le modele de `style`, comme avant. Le rapport ecrit les poids et, pour chaque section, les scores de style de son cycle |
| `tempo` | oui | noires par minute, entier de 20 a 400 |
| `graine` | oui | entier de 0 a 2^53 - 1 |
| `mesure` | non | `2/4`, `3/4` ou `4/4` (defaut) ; etape AL : `5/4`, `6/8`, `7/8`, `12/8`, composes sur une grille de 5, 2, 4 et 4 temps (6/8 et 12/8 en noires pointees, 7/8 etire) et exportes a la duree reelle de la mesure (signature MIDI comprise ; la partition MusicXML garde la grille). `ternaire` et `groove` y sont refuses en 6/8, 7/8, 12/8 (regle `batterie-mesures`) |
| `harmonie.sons` | non | 3 (triades, defaut) ou 4 (triades et accords de quatre sons) |
| `harmonie.accords_par_mesure` | non | 1 (defaut) ou 2 (mesure a 2 ou 4 temps) |
| `harmonie.motif` | non | identifiant d'un motif de jeu d'accords (`savoir/motifs/`) pour l'export MIDI ; absent : accords plaques |
| `harmonie.depart_tonique`, `harmonie.boucle` | non | contraintes de `progression-contraintes`, vraies par defaut. `boucle` vaut aussi pour la conduite des voix de la piece |
| `harmonie.cadence` | non | de 0 (aucune) a 2, 1 par defaut : poids de la cadence en fin de phrase (regle `progression-cadence`, etape AD). 0 : le generateur d'avant |
| `harmonie.phrase` | non | cases par phrase, de 0 a 256 ; 0 (defaut) : 4 quand le cycle a au moins 8 cases et un multiple de 4, sinon tout le cycle |
| `harmonie.repetition`, `harmonie.acceleration` | non | `"style"` (defaut : celles du profil, regle `progression-repetition`) ou un nombre (repetition de 0 a 0,9, acceleration de 0 a 1). `"repetition": 0` : un accord nouveau a chaque case, comme avant l'etape AD |
| `harmonie.ornements` | non | objet `{ "type": ..., "quantite": ... }` (etape AF, regle `accords-ornements`) : `type` parmi `"appoggiature"`, `"ajoutee"`, `"anticipation"`, `"melange"` (defaut appoggiature), `quantite` de 0 a 1, chance qu'un accord porte un ornement (defaut 0 : aucun, l'export d'avant). Poses par l'export MIDI sur la voix du haut des accords |
| `tension` | non | `true` : courbe de tension et forme qui pilote la musique (etape AE ; regles `tension-harmonique`, `tension-courbe`, `tension-roles`, `forme-profil`). Une valeur de 0 a 1 par case (energie de la partie, tension harmonique de Lerdahl, arche de la phrase, pente de la partie) : les velocites de tous les roles la suivent ; la cadence de fin de phrase prend le facteur de la partie ; une piece d'une seule partie regle aussi registre et densite de la melodie, ouverture de l'arpege, densite de la batterie et de l'arpege. Defaut `false` : les fichiers d'avant, a l'octet |
| `sections[].nom` | non | defaut : A, B, C... |
| `sections[].mesures` | oui (sauf avec `grille`) | de 1 a 256, et 256 accords au plus par section (mesures x accords par mesure) et dans la piece. Avec `grille` : defaut, le nombre de mesures de la grille ; donne, la grille s'y repete (elle doit en remplir les cases) |
| `sections[].progression` | non | `"auto"` (defaut) ou une liste de chiffrages classiques, `"?"` pour une case libre |
| `sections[].grille` | non | etape BB (regle `grille-texte`) : la progression ecrite en grille texte (ci-dessous), `"i VI \| III VII \| iv \| V"`, a la place de `progression` et `accords`. Elle donne le cycle, `harmonie.accords_par_mesure` cases par mesure (un accord tenu sur deux cases y est repete) ; une mesure de plus d'accords que de cases est refusee. Meme section en `progression` : meme fichier, a l'octet |
| `sections[].accords` | non | avec `"auto"` seulement : longueur du cycle, 256 au plus. Defaut : toute la section. Un long cycle libre peut etre refuse (trop de combinaisons) : le message le dit |
| `sections[].surprise` | non | de 0 a 1, defaut 0,5 |
| `sections[].emprunts` | non | accords permis en plus de ceux du mode |
| `sections[].partie` | non | avec `tension` : la partie de la forme (`boucle`, `intro`, `couplet`, `pre-refrain`, `refrain`, `post-refrain`, `pont`, `outro`, `a`, `b`, `c`, `grille`, `montee`, `drop`, `break`, `theme`, `solo`, `coda`), qui donne son profil (regle `forme-profil`). Defaut : le nom de la section s'il en est une, sinon `boucle` |
| `sections[].energie` | non | avec `tension` : l'energie de la partie, de 0 a 1 ; densite et registre suivent l'ecart au profil. Defaut : celle du profil |
| `sections[].modulation` | non | etape AI (regles `modulation-*`) : la section est dans le ton de la recette (`tonique`, `mode`) et vient d'un autre ton. `{ "depuis": { "tonique": "la", "mode": "eolien" }, "passage": "pivot", "retour": true }`. `depuis.tonique` obligatoire, `depuis.mode` : celui de la recette par defaut. `passage` : `pivot` (defaut : accord commun aux deux tons, puis dominante et tonique du nouveau ton), `dominante` (dominante du nouveau ton, puis sa tonique), `directe` (rien de prepare). `retour` (defaut : vrai, sauf `directe`) : la derniere case est la dominante du ton `depuis`, precedee d'un pivot de retour dans un cycle de 6 cases et plus. Les cases de passage remplacent celles du cycle ecrit. Absent : comme avant, a l'octet |
| `voix.nombre` | non | `"auto"` (defaut) ou de 2 a 16. En pratique, avec les tessitures par defaut, cinq voix au plus passent la garde de cout ; au-dela, des tessitures taillees voix par voix |
| `voix.ecriture` | non | profil d'ecriture (`ecritures/`), defaut `ecriture-libre` |
| `voix.texture` | non | `independantes` (defaut) ou `fusion` |
| `voix.tessitures` | non | `"defaut"` (celles du profil d'ecriture) ou des paires `["fa2", "sol5"]`, de la basse vers le haut ; une seule paire vaut pour toutes les voix |
| `voix.eteintes` | non | regles perceptives debrayees |
| `voix.imposees` | non | Notes imposees (regle `voix-note-imposee`) : une liste de `{ "accord": 3, "voix": 2, "note": "mi4" }`, accord = rang dans la piece entiere a partir de 1, voix a partir de 1 (1 = la plus grave ; sans `voix` : une voix quelconque), note de do-1 a sol9. L'accord doit porter cette hauteur ; la conduite se refait autour. Impossible : erreur qui nomme le champ et la regle. Defaut : aucune |
| `voix.elastiques` | non | `true` : voix elastiques, le nombre de voix suit les roles poses (trois voix d'accord sous la melodie, au-dessus de do3 avec une basse ; une basse qui ne suit pas le motif joue a part). Avec `nombre` auto, sans `tessitures` ni profil qui impose ses voix. Defaut `false` (regles `voix-elastiques`, `voix-basse-libre`) |
| `export.pistes` | non | `une` (defaut : une piste Harmonie) ou `voix` (une piste par voix). Canal 1 partout |
| `export.accordage` | non | etape BH : un accordage du systeme du mode (`19-tet`, `31-tet`, `juste`) ; absent ou `tempere` : l'export d'avant, a l'octet. Le fichier MIDI accorde chaque touche par deux messages MTS (F0 7F 7F 08 02) en tete de la carte de tempo, dans le ton de la recette (regle `accordage-micro`) |
| `export.sorties` | non | avec des roles : `roles` (defaut : Basse 1, Accords 2, Arpege 3, Melodie 4, Nappe 5, Contrechant 6, Batterie 10), `un-canal` (une piste, canal 1), `voix-separees` (une piste et un canal par voix monophonique, le 10 saute) (regle `export-sorties`) |
| `export.velocite` | non | de 1 a 127, defaut 80 |
| `roles` | non | lignes posees sur les accords (palier 3, etape M ; `../moteur/include/compost/lignes.h`, regles de `regles/lignes.json`). Absent : les fichiers d'avant, a l'octet. Present : au moins `basse`, `arpege`, `melodie` (etape O), `batterie` (etape T), `nappe` (etape AN) ou `contrechant` (etape AO) |
| `roles.basse.jeu` | non | `motif` (defaut : le rythme de la ligne de basse de `harmonie.motif`, tenue sans motif), `tenue`, `pulsee`, `fondamentale-quinte`, `octaves`, `marchante` (regle `basse-jeu`) |
| `roles.basse.approche` | non | note avant chaque changement d'accord : `aucune`, `diatonique`, `quinte`, `chromatique`, `corpus` (poids de FiloBass). Defaut : `diatonique` en `marchante`, `aucune` sinon (regles `basse-approche`, `basse-approche-corpus`) |
| `roles.basse.registre` | non | `["mi1", "sol3"]` par defaut, au moins une octave (regle `basse-registre`) |
| `roles.basse.ecrite` | non | identifiant d'une phrase ecrite (voir « Phrases ecrites ») ; elle remplace le jeu. Pareil pour `roles.arpege.ecrite`, `roles.melodie.ecrite`, `roles.contrechant.ecrite` |
| `roles.nappe` | non | etape AN : la nappe, accords tenus en voix larges au-dessus de la basse (regles `nappe-*`) ; piste Nappe au canal 5 (une par voix en `voix-separees`), pas de partie MusicXML. `{}` : les defauts |
| `roles.nappe.voix` | non | 3 a 6, defaut 4 (regle `nappe-disposition`) |
| `roles.nappe.ouverture` | non | `serree`, `ouverte` (defaut, drop 2), `large` (drop 2 + 4) |
| `roles.nappe.motif` | non | `tenue` (defaut : notes communes liees), `accord`, `mesure` (reattaque, regle `nappe-motif`) |
| `roles.nappe.place` | non | `autour` (defaut, centre mi4, au-dessus de sol2) ou `dessus` (une octave plus haut) (regle `nappe-registre`) |
| `roles.contrechant` | non | etape AO : une seconde ligne qui repond a la melodie (regles `contrechant-*`), critiquee contre elle et la basse ; piste Contrechant au canal 6, pas de partie MusicXML. Sans melodie : une ligne de notes guides. `{}` : les defauts |
| `roles.contrechant.jeu` | non | `longues` (une note par accord), `complementaire` (defaut : il bouge quand la melodie tient), `reponse` (seulement dans ses silences et notes longues) (regle `contrechant-rythme`) |
| `roles.contrechant.place` | non | `dessous` (defaut, vers une octave sous la melodie) ou `dessus` (une quinte au-dessus) (regle `contrechant-registre`) |
| `roles.contrechant.contraire` | non | 0 a 1, defaut 0,6 : poids du mouvement contraire face a la melodie (regle `contrechant-mouvement`) |
| `roles.arpege.ordre` | non | `montant` (defaut), `descendant`, `montant-descendant`, `montant-descendant-repete`, `convergent`, `divergent`, `pivot-grave`, `pivot-aigu`, `alberti`, `melange` (regles `arpege-ordre`, `arpege-alberti`) |
| `roles.arpege.vitesse` | non | `1/4`, `1/8`, `1/16` (defaut), `1/32`, suivis ou non de `t` (triolet) ou `.` (pointe ; pas de `1/32.`) |
| `roles.arpege.octaves` | non | 1 (defaut) a 4 |
| `roles.arpege.gate` | non | part du pas que dure la note, 0,05 a 2, defaut 0,8 (plus de 1 : legato) |
| `roles.arpege.redemarrage` | non | `accord` (defaut), `mesure`, `continu`, `proche` (regle `arpege-enchainement`) |
| `roles.arpege.voix` | non | `toutes` ou `haut` (sans la voix grave). Defaut : `haut` si une basse est posee, `toutes` sinon |
| `roles.melodie.densite` | non | `rondes` (une note par mesure et par changement d'accord, etape ZM), `blanches` (temps forts et changements d'accord), `noires`, `croches` (defaut : chaque temps, un temps coupe en deux croches par demi-mesure) (regle `melodie-rythme`) |
| `roles.melodie.ambitus` | non | ecart entre la note la plus grave et la plus aigue, 11 a 24 demi-tons, defaut 12, au milieu du registre (regle `melodie-intervalles`) |
| `roles.melodie.phrase` | non | longueur d'une phrase en mesures, 1 a 16, defaut 4 (regles `melodie-phrase`, `melodie-repetition`) |
| `roles.melodie.registre` | non | `["do4", "sol5"]` par defaut, au moins 11 demi-tons et au moins l'ambitus (regle `melodie-registre`) |
| `roles.melodie.ornements` | non | chance d'une appoggiature ou d'un retard sur un temps fort eligible, 0 a 1, defaut 0,2 (regle `melodie-ornement`) |
| `roles.melodie.forme` | non | forme rythmique de la phrase : `egale` (defaut, le rythme d'avant), `ab`, `aaba`, `abac`, `periode`, `sentence`, `melangee` (regle `melodie-forme`) |
| `roles.melodie.passage` | non | chance qu'une tierce ou une quarte entre deux notes se remplisse de notes de passage, 0 a 1, defaut 0 (regle `melodie-passage`) |
| `roles.melodie.silences` | non | chance qu'une note d'au moins un temps ne dure que sa premiere moitie, 0 a 1, defaut 0 (regle `melodie-silences`) |
| `roles.melodie.liees` | non | `true` : deux memes notes qui se suivent sont liees en une seule ; defaut `false` (regle `melodie-liees`) |
| `roles.melodie.glide` | non | `true` : deux notes differentes qui se suivent se chevauchent d'une triple croche (portamento d'un synthe mono) ; defaut `false` (regle `melodie-glide`) |
| `roles.batterie.style` | un des deux | style de batterie : `house`, `techno`, `rock`, `funk`, `boom-bap`, `trap`, `drum-and-bass`, `reggae`, `dembow`, `bossa`, `shuffle`, `jazz` (les styles des patrons de `batterie/` ; etape AL : `valse`, `ballade`, `blues` en plus) ; la densite se compte parmi les patrons du style ecrits dans la mesure de la recette ; un patron d'une autre mesure joue son equivalent (regle `batterie-mesures`) ; aucun patron en 2/4 |
| `roles.batterie.densite` | non | avec `style` : 1 (defaut, le patron le plus simple du style) a n, du plus simple au plus dense (regle `batterie-densite`) |
| `roles.batterie.patron` | un des deux | identifiant d'un patron (`batterie-house`), a la place de `style` |
| `roles.batterie.basse_kick` | non | `suit` (la basse attaque sur les kicks), `evite` (entre les kicks, coupee au kick), `libre` (la basse garde son jeu). Defaut : celui du patron, ou `libre` si `roles.basse.jeu` est ecrit (regles `batterie-basse-*`) |
| `roles.batterie.remplissage` | non | `aucun` (defaut), `4`, `8` (fin de chaque phrase de 4 ou 8 mesures et de chaque section), `section` ; crash et kick au premier temps qui suit (regle `batterie-remplissage`) |

- Le cycle d'une section se repete pour remplir ses cases (mesures x accords par mesure) : sa longueur doit en etre
  un diviseur. Il se calcule une fois (hasard : graine de la recette, rang de la section).
- Puis toute la piece est realisee a plusieurs voix d'un seul tenant : un seul nombre de voix pour la recette.
- Un champ inconnu, d'un mauvais type, hors bornes, ou qui nomme ce que la base n'a pas : refus, le message nomme le
  champ (`champ "sections[1].mesures" : vaut 0, attendu de 1 a 256`), et la ligne de commande n'ecrit rien. Les erreurs du
  generateur et de la conduite des voix sont traduites en champs de la recette (`sections[0].progression[1]`,
  `voix.tessitures`).

## Exports

- MIDI (`export-midi`, `export-midi-ordre`) : format 1, 480 ticks par noire, piste 1 = carte de tempo (nom,
  mesure, tempo), puis les notes. Un accord tenu prolonge ses notes. Pas d'armature MIDI.
- MusicXML 4.0 (`export-musicxml`, `export-orthographe`, `export-armature`, `export-portees`) : une partie sur deux
  portees, chiffrage sous la basse, notes orthographiees d'apres leur degre dans l'accord. Valide contre le schema
  XSD 4.0. Le systeme doit avoir sept noms de notes en douze pas (le 12-tet de la base).
- Rapport en texte : accords, contenu d'information, voix, verdicts du critique.
- Avec une section `roles` (`export-roles`) : une piste MIDI par role pose (Basse canal 1, Accords canal 2, Arpege canal
  3) et une partie MusicXML par role ; avec une basse posee, les accords ne gardent que les voix au-dessus de la voix
  grave (`export.pistes` garde son sens) ; en basse libre (voix elastiques), toutes les voix realisees sont des voix
  d'accord. Le rapport donne chaque note de basse avec sa regle, les verdicts du critique sur la basse posee, et le
  resume de l'arpege. Avec une melodie : les avis du critique "melodie contre accords" (`critique-*`) et ses
  propositions (`critique-propositions`), chacune avec le nombre d'avis avant et apres ; rien n'est corrige d'office.
  `export.sorties` change les pistes MIDI (`export-sorties`), pas la partition.
- Avec une batterie (`batterie-export`) : une piste "Batterie" sur le canal 10 (General MIDI, `batterie-gm`), quelles que
  soient les sorties ; pas de partie dans la partition (portee de percussion : etape V). Le rapport donne le patron, sa
  source, sa grille, la relation basse et kick et le nombre de frappes de remplissage.
- `export-deterministe` : memes fichiers a l'octet ; les fichiers de `../recettes/reference/` sont compares a
  chaque PR.

## Serveur MCP et notices

Le serveur MCP (`../outils/mcp/`, regles `mcp-generer`, `mcp-analyser`, `mcp-expliquer`, `mcp-catalogue` dans
`regles/mcp.json`)
n'ajoute rien a ce format : il ecrit des recettes et appelle la ligne de commande.

- `compost regle <id>` : la notice d'une regle, d'un systeme, d'une famille de modes, d'une table ou d'un profil,
  champ par champ, telle que la base la lit. Inconnue : les identifiants voisins, code 1.
- `compost regles [<debut>]` : les identifiants, un par ligne, dans l'ordre du manifeste.
- `compost catalogue <recette> [--k <nombre>] [--section <rang>] [--filtre <profil>]` : le catalogue d'une section
  (la section 0 par defaut), K = 500 par defaut. Une ligne d'en-tete (permises, listees, masse couverte), puis une ligne
  par progression : rang, part en pour cent, bits, chiffrages, et entre parentheses les deux styles ou elle est la
  plus courante avec leur score (regle `style-score`) ; `--filtre` ne garde que les lignes de score d'au moins 1 dans
  ce style (regle `style-filtre`), avec leur rang dans la liste entiere ; enfin le tirage dans la queue avec la graine de la
  recette. N'ecrit aucun fichier. L'outil MCP `catalogue_progressions` ecrit la recette d'une section et l'appelle
  (50 par defaut, 500 au plus).
- `compost navigateur <recette> [--k <nombre>] [--section <rang>] [--rang <0 a 1>] [--id "<identifiant>"]
  [--etiquettes <profil,profil...|tous>]` : le navigateur unifie (regles `navigateur-...`, `../moteur/include/compost/navigateur.h`).
  Meme liste que `compost catalogue`, chaque ligne avec son segment dans la masse du style (en %), son identifiant
  stable (`p1:` puis les accords en ecriture de reference, separes par un espace : `p1:I V vi IV`), ses etiquettes de
  style (trois au plus, score d'au moins 1) et ses familles. `--etiquettes` remplace les styles de la recette par ces
  etiquettes allumees a parts egales (`tous` : tous les styles). `--rang` : la progression a cette position et le
  tirage pres d'elle (bouton 🎲). `--id` : rang et position d'une progression. Outil MCP `navigateur_progressions`.
- `compost formes [<profil>...]` : les formes du morceau, de la plus courante a la plus rare, celles des styles nommes
  d'abord. Outil MCP `formes_du_morceau`.
- Analyser une suite = une recette d'une section dont le cycle est impose, un accord par mesure, `boucle` faux par
  defaut. Le contenu d'information se lit dans le vocabulaire de `harmonie.sons` : a 3, un `V7` compte comme `V`.

## Ce que le moteur refuse

Avec la moindre erreur, aucune regle n'est chargee. Chaque message nomme le fichier et le champ :

```
regles/voix.json : champ "regles[2].niveau" : "X" : attendu P, C ou I
```

## Motifs

Section `motifs` du manifeste, fichiers `{ "format": 1, "motifs": [...] }`. Un motif porte les champs d'une regle (id,
titre, niveau, source, test) et : `mesure` ("2/4", "3/4", "4/4", "2/2", "6/8", "12/8"), `pas` (1 a 64, toutes
mesures), `mesures` (1 a 4, defaut 1), `duree` ("accord" : la grille s'etale sur l'accord ; absent : elle dure ses
mesures), `swing` (50 a 75, nombre de pas pair), `gate` (5 a 100), `groupe` (facultatif : identifiant d'une regle `groupe-motif-...` de la base ; le menu Motif
du plugin montre les groupes dans l'ordre de la base, sous le titre de la notice jusqu'aux deux-points, et dans un
groupe du plus simple au plus dense, `compost::attaquesParMesure`, attaques ramenees a une mesure de 4/4), `voix` : un objet de lignes `A` (accord entier),
`B` (basse), `H` (voix du haut), `1` a `8` (index depuis la voix grave), chacune une grille d'autant de symboles que
de pas (espaces permis) : `X` accent, `x` attaque, `g` note fantome, `-` tenue, `.` silence. Une grille ne commence pas
par une tenue ; 64 attaques au plus. Lecture : regle `motif-lecture`.

## Phrases ecrites

Section `phrases` du manifeste, fichiers `{ "format": 1, "phrases": [...] }` (`motifs/phrases.json`, regle
`phrase-lecture`). Une phrase remplace le jeu calcule d'une voix. Elle porte les champs d'une regle (id, titre, niveau,
source, test) et : `numero` (1 a 255, stable a vie : c'est ce que garde un projet), `nom` (court, pour le menu), `role`
(`basse`, `arpege`, `melodie`, `contrechant`), `pas` (par mesure, 16 par defaut, 24 pour des triolets), `notes` : une
chaine par mesure (1, 2 ou 4), espaces permis. Chiffre = degre compte depuis la fondamentale de l'accord, `'` et `,` une
octave au-dessus ou au-dessous, `!` accent, `?` note douce, `~` glisse vers la suivante, `-` tenue, `.` silence. Seulement
dans une mesure a 4 temps ; ailleurs le jeu calcule joue. Les variantes du plugin (`../recettes/banque/variantes.json`)
disent quelle phrase va avec quel son de Humus.

## Batterie

Section `batterie` du manifeste, fichiers `{ "format": 1, "patrons": [...] }` (paliers/PALIER-4.md 7, etape T). Un
patron porte les champs d'une regle (id, titre, niveau, source, test) et : `style`, `mesure` (etape AL, facultatif :
`4/4` par defaut, `3/4`, `5/4`, `6/8`, `7/8`, `12/8`), `pas` (en 4/4 : 16, doubles croches, ou 12, triolets de croches ;
ailleurs 1 a 48 parts egales de la mesure, en croches pour les patrons de l'etape AL), `mesures` (1 ou 2), `basse_kick` (`suit`, `evite` ou `libre` : ce que dit
la source du style, `libre` sans source), `remplissage` (facultatif : identifiant d'un remplissage lu plus haut, de
meme `pas`), `lignes` : un objet de grilles par instrument (`kick`, `snare`, `clap`, `rim`, `charley-ferme`,
`charley-pied`, `charley-ouvert`, `ride`, `crash`, `tom-aigu`, `tom-grave`), `X` accent, `x` frappe, `g` note fantome,
`.` silence, autant de symboles que `pas` x `mesures`. Un remplissage a `"type": "remplissage"`, `pas`, `debut` (premier
pas remplace, 1 = toute la mesure), `garde` (lignes du patron qui continuent) et ses `lignes` sur une mesure. Calculs :
`../moteur/include/compost/batterie.h`.

## Formes

Section `formes` du manifeste, fichiers `{ "format": 1, "formes": [...] }` (paliers/PALIER-4.md 6, etape U). Une forme
porte les champs d'une regle (id, titre, niveau, source, test) et : `numero` (identifiant stable du reglage `forme` du
plugin, unique, jamais reutilise ; 0 est la boucle), `nom` (affiche), `parties` (dans l'ordre joue : `boucle`, `intro`,
`couplet`, `pre-refrain`, `refrain`, `post-refrain`, `pont`, `outro`, `a`, `b`, `c`, `grille`, `montee`, `drop`,
`break`, `theme`, `solo`, `coda` ; 8 noms distincts au plus, `boucle` seule), `styles` (facultatif : profils de style
pesables ou elle est courante ; absent : tous). Le fichier les range de la plus courante a la plus rare (regle
`forme-classement`). Calculs : `../moteur/include/compost/formes.h`.

## Ajouter une regle

1. L'ecrire dans un fichier de `regles/`, avec sa source et sa licence. Rien de non verifie ne devient regle.
2. Ajouter le fichier a `base.json` s'il est nouveau.
3. Ecrire le test nomme dans `test` (`../moteur/tests/main.cpp`, `testConnu`).
4. Verifier la notice : `compost regle <id>`, ou l'outil `expliquer_regle` du serveur MCP.

Protocole pas a pas, regle et profil, jusqu'a la PR : `../skills/theorie-fx/SKILL.md` (skill "theorie Fx").

Les exemples de `../moteur/tests/donnees/` ne sont pas de vraies regles.
