# Le robot de la page d'accueil

La page d'accueil du depot (`README.md`) est refaite toute seule par `centre.yml`. `main` est protegee : le robot passe par une PR (branche `robot/accueil`, un seul fichier), et la fusionne quand le Verdict est vert.

Pour que ce Verdict compte, le push du robot doit venir d'une application GitHub de l'organisation. Sans elle, tout marche sauf la derniere etape : un membre fusionne la PR du robot a la main.

## Installer l'application (une fois, par un proprietaire de l'organisation, 10 minutes)

1. Ouvrir https://github.com/organizations/droz-lab/settings/apps/new
2. Remplir :
   - **GitHub App name** : `droz-lab-robot` (le nom doit etre libre sur tout GitHub)
   - **Homepage URL** : `https://github.com/droz-lab/plugins`
   - **Webhook** : decocher **Active**
3. **Repository permissions**, trois lignes a changer, tout le reste sur "No access" :
   - **Contents** : Read and write
   - **Pull requests** : Read and write
   - **Checks** : Read-only
4. **Where can this GitHub App be installed?** : Only on this account. Puis **Create GitHub App**.
5. Sur la page de l'application :
   - copier le **Client ID** (il commence par `Iv`)
   - **Generate a private key** : un fichier `.pem` se telecharge
6. Menu de gauche **Install App** > droz-lab > **Only select repositories** > `plugins` > Install.
7. Dans le depot : https://github.com/droz-lab/plugins/settings/variables/actions
   - onglet **Variables** > New repository variable : nom `ROBOT_CLIENT_ID`, valeur le Client ID
   - onglet **Secrets** > New repository secret : nom `ROBOT_CLE`, valeur tout le contenu du fichier `.pem` (l'ouvrir avec le Bloc-notes, tout copier)
8. Supprimer le fichier `.pem` de l'ordinateur. Ne jamais le coller dans une conversation ni dans le depot.

## Verifier

Actions > Centre > Run workflow. Le resume du run dit ou en est la page d'accueil : "a jour", "son push a lance le Verdict", puis "PR fusionnee" au passage suivant (quelques minutes plus tard, ou a l'heure suivante).

## Ce que l'application peut faire

Pousser des branches, ouvrir et fusionner des PR sur `plugins`, lire les controles. Elle ne contourne pas la protection de `main` : sa PR attend le Verdict comme les autres, et `centre.yml` refuse de fusionner une PR du robot qui toucherait autre chose que `README.md`.

Pour la retirer : Settings de l'organisation > GitHub Apps > Uninstall, et supprimer la variable et le secret. Le robot revient au fonctionnement sans application.
