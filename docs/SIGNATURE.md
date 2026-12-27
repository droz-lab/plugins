# Code signing policy

Statut : rien n'est signe aujourd'hui, Windows signale un editeur inconnu. SignPath Foundation a refuse la demande le 08/12/2026 (projet pas encore assez visible publiquement). On pourra recandidater. La signature est deja branchee dans les workflows, inactive tant que `SIGNPATH_ORGANIZATION_ID` n'est pas pose.

Ce qui suit est la politique qui s'appliquera si une demande est acceptee. La page d'accueil devra alors porter la mention : "Free code signing provided by SignPath.io, certificate by SignPath Foundation".

## Ce qui sera signe

- `Droz-Software-Center-Setup.exe` (installeur du Droz Software Center) et `DrozSoftwareCenter.exe` (l'appli installee).
- Plus tard, si le rythme d'approbation le permet : les installeurs Windows des plugins (`<Nom>-Setup.exe`).

Rien d'autre n'est signe avec ce certificat. Les binaires tiers ne sont jamais signes en notre nom.

## D'ou viennent les binaires signes

- Uniquement du depot public [droz-lab/plugins](https://github.com/droz-lab/plugins), branche `main`.
- Compiles par GitHub Actions sur des machines hebergees par GitHub (workflows `sortie.yml` et `compilation.yml`), jamais sur un poste perso.
- Les scripts de compilation et les workflows font partie du code source : toute modification passe par une PR et le controle Verdict. La relecture d'un autre membre est bienvenue, pas obligatoire.

## Roles

| Role | Membres |
|---|---|
| Auteurs (commit sur une branche, PR vers `main`) | [@fx-jam](https://github.com/fx-jam), [@YoY-coder](https://github.com/YoY-coder), [@Zomban000](https://github.com/Zomban000) |
| Relecteurs (toute contribution exterieure est relue avant fusion) | [@fx-jam](https://github.com/fx-jam), [@YoY-coder](https://github.com/YoY-coder), [@Zomban000](https://github.com/Zomban000) |
| Approbateur (valide chaque demande de signature dans SignPath) | [@fx-jam](https://github.com/fx-jam) |

- `main` est protegee : pas de push direct (sauf le README, refait par le robot), PR et controle "Verdict" obligatoires.
- Double authentification (MFA) obligatoire pour tous les membres, sur GitHub et sur SignPath.
- Chaque version est approuvee a la main avant signature.

## Confidentialite (privacy policy)

Le Droz Software Center lit la liste des versions publiees sur GitHub (github.com et ses serveurs de telechargement) pour proposer les installations et mises a jour. Il n'envoie aucune donnee personnelle, aucune statistique, aucun identifiant. Les plugins n'envoient rien sur le reseau.

## Desinstallation

Le Droz Software Center et chaque plugin se desinstallent depuis "Applications installees" de Windows. Le Software Center desinstalle aussi les plugins depuis sa fenetre.

## Contact et signalement

Ouvrir une issue sur [droz-lab/plugins](https://github.com/droz-lab/plugins/issues).
