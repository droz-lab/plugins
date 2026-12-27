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
- Boutons du haut (Drum Machine, Orbiter, Biocycles) : quel plugin on règle. Sa place est gardée dans le projet.
- « Garder dans une case » puis une case : garde la scène. Une case seule : la rappelle.

## Le bandeau

- REC : tout ce qui bouge ensuite devient une boucle, une par réglage, à partir de la mesure suivante. Un geste = une boucle.
  Les menus et les presets n'en font pas.
- − / + : la longueur des prochaines boucles (1 à 16 mesures). « ↶ prise » enlève la dernière ; « Vider » (tenir) les enlève toutes.
- Six cases : les dernières boucles. Le bouton sous la case la coupe, × l'efface.
- À droite : drop, partie, énergie, varier, annuler, freeze, mesure.

Dans la page Drum Machine, le rythme et le style sont ceux de son séquenceur ; s'il est éteint, ceux du Drum Sequencer
ouvert à côté.

## Modifier

`python generer.py` refait le fichier : les pages sont dans `generer.py`, la logique dans `racine.lua`, le protocole en
tête de `../src/Tablette.h`. `essais/essai.sh <build>` joue une fausse tablette contre les vrais VST.
