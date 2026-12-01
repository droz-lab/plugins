# Base de connaissances de Compost : format des fichiers

Format 1. Lu par le moteur (`../moteur/src/savoir.cpp`), verifie a chaque PR par le test `compost_moteur`.
Tout est du JSON en UTF-8. Un champ inconnu est une erreur : une faute de frappe ne passe pas en silence.

## base.json, le manifeste

```json
{
  "format": 1,
  "systemes": ["systemes/12-tet.json"],
  "modes": ["modes/tradition.json"],
  "regles": ["regles/gammes.json"]
}
```

- `format` : 1. Il monte seulement quand un ancien fichier ne peut plus etre lu tel quel.
- `systemes`, `modes` (facultatifs), `regles` : des listes de fichiers, chemins relatifs a ce dossier. L'ordre ecrit
  ici est l'ordre de lecture : il ne depend pas du systeme de fichiers, donc la meme base donne le meme resultat
  partout. Les systemes sont lus d'abord, puis les modes (qui nomment leur systeme), puis les regles.
- Un systeme et une famille de modes portent les memes champs qu'une regle (`id`, `titre`, `niveau`, `source`,
  `signe`, `test`) : leur notice. Elle est rangee avec les regles, sous leur identifiant.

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
| `accords.qualites` | les qualites connues : `sons`, `casse` du chiffre romain, `marque` (ecriture de reference), `pas` au-dessus de la fondamentale, `fixe` (vrai si la marque suffit en chiffrage classique : `ø7`, `°7`) |
| `accords.figures` | une liste par nombre de sons : le chiffre de chaque renversement (`["", "6", "64"]`) |
| `accords.alias` | ecritures acceptees en lecture : `["o", "°"]` |

Limites du format 1 : une alteration (b ou #) vaut un pas ; les `pas` d'une qualite restent sous la periode, donc
pas encore d'accord de neuvieme. Deux qualites ne peuvent ni s'ecrire pareil ni avoir les memes pas. Au chargement,
le moteur ecrit puis relit chaque nom de note et chaque accord du systeme : une marque, une figure, un alias ou un
nom qui rend la lecture ambigue fait refuser le fichier. Un fichier de plus de 32 niveaux d'imbrication est refuse.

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

## Ce que le moteur refuse

Avec la moindre erreur, aucune regle n'est chargee. Chaque message nomme le fichier et le champ :

```
regles/voix.json : champ "regles[2].niveau" : "X" : attendu P, C ou I
```

## Ajouter une regle

1. L'ecrire dans un fichier de `regles/`, avec sa source et sa licence. Rien de non verifie ne devient regle.
2. Ajouter le fichier a `base.json` s'il est nouveau.
3. Ecrire le test nomme dans `test`.

Les tables de transition et les profils de style auront leur propre section ici quand leur etape arrive
(paliers/PALIER-1.md, etapes 3 et 4). Les exemples de `../moteur/tests/donnees/` ne sont pas de vraies regles.
