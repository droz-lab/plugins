# Serveur MCP de Compost

Palier 1, etape 7 (catalogue : palier 2, etape F ; critique : chaine 6, etape AJ). Les outils pour Claude (application de bureau ou Claude Code), en transport stdio :

| Outil | Ce qu'il fait | Regle |
|---|---|---|
| `generer_progression` | ecrit une recette, la compose, et range dans un dossier `<nom>.json`, `.mid`, `.musicxml`, `.rapport.txt`. Nom par defaut : tonique, mode, style, graine et une empreinte de la recette (rien n'est ecrase par une autre recette) | `mcp-generer` |
| `analyser_suite` | une suite d'accords en chiffrage classique : contenu d'information dans le style, voix, verdicts du critique | `mcp-analyser` |
| `expliquer_regle` | la notice d'une regle de la base (titre, niveau, source, licence, test, fichier) ; vide : la liste | `mcp-expliquer` |
| `critiquer_composition` | une recette (objet ou chemin d'un `.json`) composee puis critiquee entiere : par role (Accords, Basse, Melodie) et par case, chaque remarque avec sa regle, son niveau de savoir (P, C, I) et sa source ; puis les reparations (accords une octave plus bas, voix elastiques, autre graine, conduite en bloc, laisser), mesurees en refaisant la piece, la conseillee marquee. `appliquer` : la reparation est ecrite dans une nouvelle recette `<nom>-reparee.*` ; la recette donnee n'est jamais modifiee | `mcp-critiquer` |
| `catalogue_progressions` | les k progressions les plus probables d'un style pour un cycle (50 par defaut, 500 au plus comme la liste du plugin), leur part du style et leur contenu d'information, la masse couverte, un tirage dans la queue ; n'ecrit rien | `mcp-catalogue` |

Le serveur n'a aucune theorie : il appelle la ligne de commande `compost` (`../cli/`), qui appelle le moteur.
Meme recette, meme graine : memes fichiers, que ce soit par le serveur ou par la ligne de commande.

## Fichiers

- `compost_outils.py` : les outils, bibliotheque standard de Python seulement.
- `serveur.py` : les declare avec le SDK officiel `mcp` 2.3.0 (licence MIT, Anthropic), fige dans `requirements.txt`.
- `essais.py` : essais des outils (test ctest `compost_mcp`), dont les cinq recettes du depot redonnees a l'octet.
- `essais_sdk.py` : un client du SDK lance le serveur et appelle les outils (test `compost_mcp_sdk`, saute
  sans le SDK).

## Installer (une fois par machine)

Depuis la racine du depot, avec Python 3.10 au moins.

Mac et Linux :

```
cmake -S plugins/compost/moteur -B build-moteur && cmake --build build-moteur --config Release
python3 -m venv plugins/compost/outils/mcp/.venv
plugins/compost/outils/mcp/.venv/bin/pip install -r plugins/compost/outils/mcp/requirements.txt
```

Windows (PowerShell) :

```
cmake -S plugins/compost/moteur -B build-moteur; cmake --build build-moteur --config Release
py -m venv plugins\compost\outils\mcp\.venv
plugins\compost\outils\mcp\.venv\Scripts\pip install -r plugins\compost\outils\mcp\requirements.txt
```

Le Python du venv est alors `plugins\compost\outils\mcp\.venv\Scripts\python.exe`.

## Brancher dans Claude

Claude Code (chemins absolus) :

```
claude mcp add --transport stdio compost -- /chemin/du/depot/plugins/compost/outils/mcp/.venv/bin/python /chemin/du/depot/plugins/compost/outils/mcp/serveur.py
```

Application de bureau : `claude_desktop_config.json` (Mac : `~/Library/Application Support/Claude/`, Windows :
`%APPDATA%\Claude\`), puis quitter et relancer l'application :

```json
{
  "mcpServers": {
    "compost": {
      "command": "/chemin/du/depot/plugins/compost/outils/mcp/.venv/bin/python",
      "args": ["/chemin/du/depot/plugins/compost/outils/mcp/serveur.py"],
      "env": { "COMPOST_SORTIE": "/Users/moi/Compost" }
    }
  }
}
```

Variables (toutes facultatives) :

- `COMPOST_CLI` : chemin de la ligne de commande. Defaut : `build-moteur/` ou `build/compost_moteur/` du depot (et
  leurs sous-dossiers `Release/` et `Debug/`), puis le PATH.
- `COMPOST_SAVOIR` : une autre base que celle du depot.
- `COMPOST_SORTIE` : ou ranger les fichiers generes. Defaut : `~/Compost` (SUPPOSE, a confirmer par Fx).

## Ce qui reste a faire

- Analyser une realisation ecrite a la main (hauteurs donnees voix par voix) : le moteur sait le faire (`critiquer`),
  la ligne de commande pas encore.
- Sortie structuree (JSON) en plus du rapport en texte.
