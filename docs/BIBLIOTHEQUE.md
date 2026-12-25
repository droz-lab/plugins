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
- `droz-harmonie-1` : la ligne `pas=` a ses durees en doubles croches (16 par mesure), pour tous. Cosmogony y ajoute `ticks=`
  (durees exactes, 48 par mesure, triolets compris). Lire une grille de la bibliotheque avec `lireHarmoniePreset`, qui
  convertit aussi les grilles de Cosmogony 0.8 et avant (ticks ecrits a la place des doubles croches). Un pas peut avoir
  un 7e champ, l'octave de l'accord (-2 a +2, absent = 0 : fondamentale au-dessus de la tonique), voir
  `droz::boson::demiTonsDepuisTonique`.
- Une memoire (scene) pointe vers des presets (`Ref`, ecrite `@<id>`), elle ne les recopie pas. Les presets cites sont copies
  dans `<live>/Bibliotheque/` (Emporter) : le dossier de live marche seul sur une cle USB.
- Cadenas R M S : un chargement ou une memoire ne touche pas a un type verrouille.
- "A trier" : les captures du jam y tombent avec leurs etiquettes, on range apres le live.
- Presets d'usine (Droz) : fournis par le plugin au demarrage (`ajouterUsine`), en lecture seule.
- Pre-ecoute : `Client::preecouter = presets::preecoute (processeur, charger)`. Le preset choisi joue dans le plugin, l'etat
  d'avant est garde ; Echap, Fermer ou un autre onglet le rendent ; Charger rend l'etat puis charge pour de bon.
- Glisser une ligne hors du navigateur : Rythme et Phrase partent en `.mid` (une mesure ; la phrase est rendue dans l'harmonie
  du moment si le plugin donne `Client::contexte`, sinon dans sa tonalite d'origine), le reste en `.droz`.
  Deposer un `.droz` sur le navigateur ouvert d'un plugin Droz le range dans la bibliotheque et le charge s'il est lisible.
  Deposer un `.mid` : la piste la plus fournie devient une Phrase, rangee dans l'harmonie du moment (`Client::contexte`).
- Phrases en degres : une phrase garde l'harmonie ou elle a ete ecrite (`tonique`, `gamme`, `grille`). `rendre (phrase, cible,
  lecture)` la recale : Suit l'accord (une tierce reste une tierce, les autres notes gardent leur degre), Suit la gamme, Fixe.
  Le menu Lecture du navigateur ecrit la lecture choisie dans le contenu (`lecture=`) avant de charger.
- Etiquettes communes `cle:valeur` (style, energie 1-5, role, longueur en mesures, ton), posees a l'enregistrement par
  `Client::etiquettesAuto` ; affichees sans la cle (`afficherEtiquette`).
- Favoris = presets etoiles ; Recents = les 20 derniers charges (`recents.txt` a la racine) ; Surprends-moi = un preset au
  hasard dans la liste filtree, jamais deux fois le meme de suite, charge comme un chargement normal (cadenas, quantification).

## Scenes (grille unique de Cosmogony)

- Meme adresse partout : Galaxy (1 a 16) x case (1 a 16) dans Cosmogony, le Drum Sequencer, Orbiter et Biocycles.
- Chaque plugin qui ecoute publie ses memoires dans la zone partagee `DrozBosonScenes1` (`droz/scenes.h` :
  `Scenes::publier`, une fois par seconde ou a chaque changement, fil de l'interface) : pleine ou non, nom court, Galaxy
  affichee, derniere case rappelee. Cosmogony les lit (`Scenes::lire`, cle = instance de presence) pour sa page Scenes.
- Une memoire garde une copie de ce qui joue (rappel instantane, sans lecture de disque) et les refs `@id` des presets
  charges (Emporter).
