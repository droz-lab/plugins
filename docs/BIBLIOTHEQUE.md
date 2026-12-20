# Bibliotheque de presets Droz

Une seule bibliotheque pour tous les plugins Droz (decision zomban, 18/12/2026). Code : `libs/droz_live/include/droz/bibliotheque.h`
(fichiers, recherche, refs, Emporter, contenus neutres) et `libs/droz_ui/include/droz/bibliotheque_ui.h` (navigateur commun).

## Trois types de briques, plus les kits

| Type | Sous-categories | Question |
| --- | --- | --- |
| Reglages | Jeu, Trajectoire, Regles, Role, Evolution | comment ca joue |
| Motifs | Rythme, Phrase, Harmonie, Courbe, Faisceau | ce qui est joue |
| Sons | Fiche son (pointeur : Program Change, selecteur, .vstpreset), Son Droz (V2) | avec quoi ca sonne |
| Kits | plusieurs briques d'un plugin (ex. ensembles de Biocycles) | |

Les preferences du poste (sorties, canaux, taille de fenetre) ne sont pas des presets.

## Regles

- Un fichier texte par preset (`.droz`) : en-tete `cle=valeur`, ligne `---`, contenu. Dossier : `Documents/Droz/Bibliotheque/<Type>/<Sous-categorie>/`.
- Contenus neutres (`droz-courbe-1`, `droz-rythme-1`, `droz-harmonie-1`, `droz-phrase-1`, `droz-fiche-son-1`) : lisibles par tous
  les plugins. La forme propre d'un plugin voyage a cote, en extension (`x.<plugin>=...`), ignoree par les autres.
- Une memoire (scene) pointe vers des presets (`Ref`, ecrite `@<id>`), elle ne les recopie pas. Les presets cites sont copies
  dans `<live>/Bibliotheque/` (Emporter) : le dossier de live marche seul sur une cle USB.
- Cadenas R M S : un chargement ou une memoire ne touche pas a un type verrouille.
- "A trier" : les captures du jam y tombent avec leurs etiquettes, on range apres le live.
- Presets d'usine (Droz) : fournis par le plugin au demarrage (`ajouterUsine`), en lecture seule.
- Pre-ecoute : `Client::preecouter = presets::preecoute (processeur, charger)`. Le preset choisi joue dans le plugin, l'etat
  d'avant est garde ; Echap, Fermer ou un autre onglet le rendent ; Charger rend l'etat puis charge pour de bon.
- Glisser une ligne hors du navigateur : Rythme et Phrase partent en `.mid` (une mesure, phrase sur do 60), le reste en `.droz`.
  Deposer un `.droz` sur le navigateur ouvert d'un plugin Droz le range dans la bibliotheque et le charge s'il est lisible.
