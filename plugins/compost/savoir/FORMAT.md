# Base de connaissances de Compost : format des fichiers

Format 1. Lu par le moteur (`../moteur/src/savoir.cpp`), verifie a chaque PR par le test `compost_moteur`.
Tout est du JSON en UTF-8. Un champ inconnu est une erreur : une faute de frappe ne passe pas en silence.

## base.json, le manifeste

```json
{ "format": 1, "regles": ["regles/voix.json"] }
```

- `format` : 1. Il monte seulement quand un ancien fichier ne peut plus etre lu tel quel.
- `regles` : les fichiers de regles, chemins relatifs a ce dossier. L'ordre ecrit ici est l'ordre de lecture :
  il ne depend pas du systeme de fichiers, donc la meme base donne le meme resultat partout.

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

## Ce que le moteur refuse

Avec la moindre erreur, aucune regle n'est chargee. Chaque message nomme le fichier et le champ :

```
regles/voix.json : champ "regles[2].niveau" : "X" : attendu P, C ou I
```

## Ajouter une regle

1. L'ecrire dans un fichier de `regles/`, avec sa source et sa licence. Rien de non verifie ne devient regle.
2. Ajouter le fichier a `base.json` s'il est nouveau.
3. Ecrire le test nomme dans `test`.

Les tables de transition, les modes et les profils de style auront leur propre section ici quand leur etape arrive
(paliers/PALIER-1.md, etapes 2 a 4). La base est vide au depart : les exemples des tests sont dans
`../moteur/tests/donnees/` et ne sont pas de vraies regles.
