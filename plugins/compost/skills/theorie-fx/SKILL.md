---
name: theorie-fx
description: Théorie Fx pour Compost (droz-lab/plugins) : protocole pour ajouter une règle ou un profil à la base de savoir, avec source, niveau, test et PR. Quand Fx veut ajouter une règle ou un profil.
license: MIT
---

# Théorie Fx : ajouter une règle ou un profil à Compost

Compost est le générateur harmonique de Fx, dans le dépôt `droz-lab/plugins`, dossier `plugins/compost/`.
Sa théorie vit dans `plugins/compost/savoir/` (JSON), le format fait foi : `plugins/compost/savoir/FORMAT.md`.
Cette skill est celle de Fx : elle ne s'impose pas au reste de Droz.

Tous les chemins partent de la racine du dépôt. Avant tout : lire `CLAUDE.md`, `docs/PIEGES.md`, puis
`plugins/compost/NOTES.md`.

## Les trois niveaux

| Niveau | Sens | Exigence |
|---|---|---|
| `P` | prouvé : mesure ou mathématique | source publiée, chiffres retrouvés par un test |
| `C` | convention d'une tradition nommée | traité ou répertoire cité, page ou règle précise |
| `I` | imaginaire personnel | champ `signe` obligatoire (`fx`, `claude`...) ; sans source, `source.ref` = `choix Fx` |

Rien de non vérifié ne devient règle. Une source se lit vraiment (page ouverte, date de lecture notée), jamais de mémoire.
Ce qui reste incertain s'écrit `SUPPOSE : ...` dans les questions ouvertes de `plugins/compost/paliers/PALIER-1.md`.

## Ajouter une règle

1. **Formuler** la règle en une phrase avec Fx, et dire son niveau. Si elle change le son, demander à Fx de trancher
   (question à choix, option recommandée en premier).
2. **Choisir le fichier** dans `plugins/compost/savoir/regles/` : `gammes`, `chiffrage`, `tables`, `progressions`, `voix`, `export`,
   `mcp`. Nouveau sujet : nouveau fichier `<sujet>.json` à côté, ajouté à la liste `regles` de
   `plugins/compost/savoir/base.json`
   (l'ordre écrit est l'ordre de lecture).
3. **Écrire l'entrée** :
   ```json
   {
     "id": "voix-exemple",
     "titre": "Ce que dit la règle, en une phrase",
     "niveau": "C",
     "famille": "stylistique",
     "source": { "ref": "Auteur année, page", "url": "https://...", "licence": "..." },
     "profils": ["ecriture-satb-omt"],
     "test": "voix"
   }
   ```
   - `id` : minuscules sans accent, chiffres, tirets. Unique, **stable à vie** : on n'en réutilise jamais un.
   - `famille` : seulement pour une règle d'écriture. `perceptive` = active partout, débrayable ;
     `stylistique` = active dans ses `profils` d'écriture seulement (champ alors obligatoire).
   - `source.licence` toujours remplie. Corpus interdits : Hooktheory, Chordonomicon, The Session, non commerciaux.
4. **Coder** ce que la règle demande dans `plugins/compost/moteur/` si elle n'est pas que descriptive. Aucune
   constante en dur hors du savoir quand elle peut y vivre.
5. **Tester** : `test` nomme un test de `plugins/compost/moteur/tests/main.cpp` (`testConnu`). Ajouter dans le fichier de tests
   correspondant au moins un exemple écrit à la main qui passe et un qui échoue. Nouveau nom de test : l'ajouter à
   `testConnu`.
6. **Vérifier**, depuis la racine du dépôt :
   ```
   cmake -S plugins/compost/moteur -B build-moteur && cmake --build build-moteur && ctest --test-dir build-moteur
   build-moteur/compost regle <id>
   ```
   Si un fichier de `plugins/compost/recettes/reference/` change, c'est voulu ou c'est une faute : le refaire seulement si voulu
   (`build-moteur/compost plugins/compost/recettes/<nom>.json --sortie plugins/compost/recettes/reference`) et le dire à Fx.

## Ajouter un profil

Deux sortes, à ne pas confondre :

- **Profil de style** (`plugins/compost/savoir/profils/familles.json`) : d'où viennent les probabilités des accords.
  ```json
  { "id": "perso-nappes", "titre": "Ce qui est mesuré et ce qui ne l'est pas, en clair",
    "niveau": "I", "signe": "fx", "source": { "ref": "choix Fx", "licence": "aucune donnee reprise" },
    "test": "profils", "systeme": "12-tet", "tables": ["table-rock-corpus"], "fonction": "fonction-quinn" }
  ```
  `tables` vide : tirage à égalité, le rapport le dit. Niveau `P` seulement si tout repose sur des tables.
  Le test `profils` (`plugins/compost/moteur/tests/progression_tests.cpp`) compte les profils : mettre le compte à jour.
- **Profil d'écriture** (`plugins/compost/savoir/ecritures/ecritures.json`) : tessitures et nombre de voix, et les règles
  stylistiques qui le nomment. Champs : notice + `systeme`, `voix` (facultatif, 2 à 16), `tessitures`
  (`[["fa2", "sol5"]]`, do4 = 60).

Puis une recette d'essai dans `plugins/compost/recettes/` qui l'utilise, et son écoute par Fx dans Live.

## Livrer

1. Branche `fx/compost-<sujet>`, jamais `main`.
2. Dans la même PR : la règle ou le profil, son test, `plugins/compost/savoir/FORMAT.md` si le format bouge, une
   ligne datée dans `plugins/compost/NOTES.md`, la question ouverte dans `plugins/compost/paliers/PALIER-1.md` si Fx
   doit valider.
3. PR vers `main`, titre `compost: ...`. Prête quand le contrôle **Verdict** est vert.
4. Vérifier par le serveur MCP de Compost s'il est branché : `expliquer_regle` avec le nouvel identifiant rend la
   notice ; `analyser_suite` ou `generer_progression` montrent l'effet.
5. Dire à Fx en trois lignes : ce qui a changé, le lien de la PR, quoi écouter ou décider.
