# Droz Live : tous les VST du live sur tablette (TouchOSC)

`Droz Live.tosc` s'ouvre dans TouchOSC (la version actuelle, pas « Mk1 »). Sept onglets : Live, Pistes, Drum
Machine, Kit, Orbiter, Biocycles, Oreille, et un bandeau en bas, toujours visible. Le même fichier sur chaque tablette ;
chacune montre l'onglet qu'elle veut. Seuls restent les macros, les parties, les presets et ce qui sert en jouant.

## Relier

1. Un Cosmogony (0.13 ou plus) ouvert dans le projet : c'est lui qui parle à la tablette pour tous les autres.
2. TouchOSC > Connexions > OSC > connexion 1 : UDP, hôte = l'adresse IP du PC, port d'envoi 9100, port de réception 9101.
3. Lancer la surface (bouton lecture). En haut à droite : « Connecté ».

« Cosmogony ne répond pas » : tablette et PC sur le même réseau, pare-feu Windows (autoriser Bitwig en réseau privé), et un
seul programme à la fois sur le port 9100.

## Gestes

- Curseur : le doigt décide, puis la valeur du plugin revient. Curseurs centrés (filtre, panoramique...) : deux touches rapides = centre.
- − et + : tenir pour faire défiler.
- Pad : un doigt règle deux macros. Les flèches au-dessus changent ce que montre le pad ou le curseur.
- Pad « Rolls » : ça roule tant que le doigt reste. Vers la droite, plus de coups (2 à 6) ; en haut il monte en force, en bas il descend.
- Boutons du haut (Drum Machine, Orbiter, Biocycles) : quel plugin on règle. Sa place est gardée dans le projet.
- « Garder dans une case » puis une case : garde la scène. Une case seule : la rappelle.

## Le bandeau

- REC : tout ce qui bouge ensuite devient une boucle, une par réglage, à partir de la mesure suivante. Un geste = une boucle.
  Les menus et les presets n'en font pas.
- − / + : la longueur des prochaines boucles (1 à 16 mesures). « ↶ prise » enlève la dernière ; « Vider » (tenir) les enlève toutes.
- Six cases : les dernières boucles. Toucher la case la coupe, × l'efface.
- Rien d'autre depuis le 28/12 (le bandeau de `Droz Live.tosc`, plus ancien, a encore drop, partie, énergie...).

Dans la page Drum Machine, le rythme et le style sont ceux de son séquenceur ; s'il est éteint, ceux du Drum Sequencer
ouvert à côté.

## Un petit fichier par VST

`Droz Drum Machine.tosc` : la page Live de la Drum Machine et le bandeau. Il se relie comme le grand et demande
Cosmogony 0.13 et la Drum Machine 0.9, ou la 0.11.1 et le fichier du 02/01/2027 pour le pad « Rolls » (pour la 0.8.4 : la version du 28/12, dans l'historique du dépôt). Pour réunir plusieurs petits fichiers, `python generer.py sortie.tosc --pages machine,orbiter`
les assemble. Dans l'éditeur de TouchOSC, copier la page entière (le groupe « page_... ») dans le groupe « pages » d'un autre
de ces fichiers devrait marcher aussi : le script et le bandeau y sont les mêmes. « Droz Live.tosc » date de la Drum
Machine 0.7 et de l'ancien script : ne pas y copier ces pages, le refaire avec `generer.py`.

## Modifier

`python generer.py` refait le fichier : les pages sont dans `generer.py`, la logique dans `racine.lua`, le protocole en
tête de `../src/Tablette.h`. `essais/essai.sh <build>` joue une fausse tablette contre les vrais VST.
