# Cartes illustrees du Droz Software Center

Chaque plugin peut avoir sa carte, a son image. Chacun fait la sienne ; sans image, la carte reste simple.

## Ajouter la tienne

1. Pose `plugins/<dossier>/carte.jpg` : 1200 x 480, JPEG, moins de 300 Ko.
2. Ouvre une PR. Rien d'autre : pas de version a monter, le plugin n'est pas recompile. L'image arrive dans l'appli (0.7.0 et plus) a la prochaine mise a jour du catalogue, dans l'heure.

Pour que ce soit beau :

- L'essentiel tient dans le milieu (864 x 480) : une carte etroite coupe les bords, une carte tres large coupe le haut.
- Le bas se fond dans une couleur unie et sombre. L'appli la lit sur la derniere ligne et en peint toute la carte ; trop claire, elle est assombrie pour que le texte se lise.
- Pas de texte ni de logo dans l'image : le nom est ecrit dessous.
- L'image vient du plugin lui-meme (ses planches, son visuel) ou d'une source libre de droits, notee ici. Jamais d'image generee.

Voir le resultat avant la PR : `apps/centre/NOTES.md`, « Verifier ».

## Les cartes de Fx

Refaites par `fabrique.py`, depuis les images deja dans les plugins, avec leurs teintes.

| Plugin | Image | Source |
|---|---|---|
| Compost | Une gaine de champignon et ses huit spores, une par voix, sur une coupe de sol | L.-R. et C. Tulasne, 1863 ; P. E. Muller, 1887. Domaine public. Detail dans `plugins/compost/images/LISEZMOI.md` (Compost 0.11.0) |
| Humus | Ses plantes, une par voix | Herbier du Smithsonian, CC0. Numeros dans `plugins/humus/NOTES.md` |
| Canopee | Ses quatre arbres : chene, tremble, saule, sequoia | Herbier du Smithsonian, CC0. Numeros dans `plugins/canopee/NOTES.md` |
| Set Live de Compost (`carte-set.jpg`) | Les cartes de Compost, Humus et Canopee, fondues cote a cote | Celles du dessus |
| Roseau | Les plumets d'un roseau (*Phragmites*) | Herbier du Smithsonian, CC0, NMNH-04360454 : `https://smithsonian-open-access.s3-us-west-2.amazonaws.com/media/nmnh/NMNH-04360454.jpg`. Le papier est retire |
