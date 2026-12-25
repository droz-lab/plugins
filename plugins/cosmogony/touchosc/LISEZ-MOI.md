# Droz Live : tous les VST du live sur tablette (TouchOSC)

`Droz Live.tosc` s'ouvre dans TouchOSC (la version actuelle, pas « Mk1 »). Sept onglets : Live, Pistes, Drum Seq, Drum
Machine, Orbiter, Biocycles, Oreille. Le même fichier sur chaque tablette ; chacune montre l'onglet qu'elle veut.

## Relier

1. Un Cosmogony (0.11 ou plus) ouvert dans le projet : c'est lui qui parle à la tablette pour tous les autres.
2. TouchOSC > Connexions > OSC > connexion 1 : UDP, hôte = l'adresse IP du PC, port d'envoi 9100, port de réception 9101.
3. Lancer la surface (bouton lecture). En haut à droite : « Connecté ».

« Cosmogony ne répond pas » : tablette et PC sur le même réseau, pare-feu Windows (autoriser Bitwig en réseau privé), et un
seul programme à la fois sur le port 9100.

## Gestes

- Curseur : le doigt décide, puis la valeur du plugin revient. Curseurs centrés (filtre, panoramique...) : deux touches rapides = centre.
- − et + : tenir pour faire défiler.
- Boutons du haut (Drum Seq, Drum Machine, Orbiter, Biocycles) : quel plugin on règle. Sa place est gardée dans le projet.
- « Garder dans une case » puis une case : garde la scène. Une case seule : la rappelle.

## Modifier

`python generer.py` refait le fichier : les pages sont dans `generer.py`, la logique dans `racine.lua`, le protocole en
tête de `../src/Tablette.h`. `essais/essai.sh <build>` joue une fausse tablette contre les vrais VST.
