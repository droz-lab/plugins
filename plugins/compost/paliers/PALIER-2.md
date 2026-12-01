# Compost - fiche du palier 2 : le premier plugin 0.1

Statut : cadree le 2026-12-01 avec Fx (rythme, roles, graine), apres le verdict d'ecoute du palier 1. Relue le meme
jour contre le plan d'architecture annote par Fx (Drive) : nombre de reglages, emplacements de presets, notation.
Une session neuve doit pouvoir partir de cette fiche seule, avec `../NOTES.md` et `PALIER-1.md`.

## Intention

Mettre le moteur du palier 1 dans le plugin. En une phrase, validee par Fx : un chef qui compose la progression avec
le moteur (tonique, gamme, style, Surprise, graine) et des pupitres, un par piste, qui en jouent chacun une partie,
cales sur Live. On s'arrete quand deux pistes de Live jouent ensemble une progression du moteur (accords et basse),
qu'on change de progression en lecture sans note pendue, et que le Verdict est vert avec pluginval niveau 5.

## Ce qu'on livre

| Brique | Ou | Depend de |
|---|---|---|
| Base de connaissances embarquee dans le plugin, lue en memoire | `../moteur/` (chargement depuis des fichiers en memoire), `../plugin.cmake` | moteur |
| Chef : reglages vers recette, composition en tache de fond, table publiee aux pupitres | `../src/` | moteur |
| Pupitres : lecture calee sur la position de l'hote, accords tenus | `../src/` | chef |
| Glisser-deposer : le cycle du role en fichier MIDI | `../src/` | chef |
| Interface a la charte Droz, visuel du cycle | `../src/` | `droz::ui` |
| Tests du plugin (routage, chef et pupitre, changement en lecture, etat) | `../tests/` | tout |

Le moteur reste une bibliotheque sans JUCE. Le plugin passe de 0.0.2 a 0.1.0.

## Decisions de Fx (2026-12-01)

- Rythme au 0.1 : accords tenus, un accord par mesure (ou deux, reglage secondaire). Le vrai rythme vient au palier 3.
- Voix : quatre voix realisees par le moteur, partagees en "3 voix + 1 voix" : le role Accords joue les trois voix
  du haut, le role Basse la voix grave. La conduite des voix se calcule sur les quatre ensemble. A terme le nombre de
  voix sera elastique selon les roles poses, et la conduite s'y adaptera (pas au 0.1).
- Graine : les deux. Un reglage `graine` automatisable et mappable dans Live (une progression par valeur), et un
  bouton "Nouvelle" qui en tire une autre.
- Rappels du plan d'architecture annote (2026-12-01), qui priment sur la methode Droz pour ce projet : "ne suivons pas
  toute la methode Droz, seulement les regles qui suivent l'etat de l'art" ; "pas oblige de se limiter a 6
  [reglages en facade], faisons logique tant que l'interface est bien". Le palier 2 du plan comprend aussi les
  emplacements de presets mappables, accordes par Fx.

## Fiche cible du 0.1

`../FICHE.md` sera reecrite dans la PR qui code ces reglages (le Verdict refuse une fiche qui nomme un reglage absent).

### Signal

- Pas d'entree audio. Entree MIDI ignoree. Sortie audio : le temoin de l'essai, muet par defaut.
- Chef : a chaque changement de reglage, une recette (une section, un cycle de N accords, quatre voix), composee par
  le moteur hors du fil audio. Le resultat (hauteurs par case et par voix, chiffrages) est copie dans une table de
  taille fixe, publiee sous `juce::SpinLock` ; le fil audio fait seulement un `ScopedTryLock` et garde l'ancienne
  table si le verrou est pris.
- Pupitre : lit la table du chef du meme processus (etat partage, verifie a l'essai 0.0.x). Sans chef : se tait et
  le dit.
- Lecture : position de l'hote en noires -> mesure -> case du cycle (le cycle boucle) -> notes du role. Un accord
  tenu prolonge ses notes ; un accord qui change coupe les notes qui partent et attaque les nouvelles, au debut de
  la mesure, a l'echantillon.
- Nouvelle table pendant la lecture : prise en compte a la mesure suivante. Arret, boucle, saut : note-off de tout.
- Latence nulle. Rien ne joue a l'arret.

### Reglages

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| mode | Mode | Chef, Pupitre | Chef | Chef : compose et impose. Pupitre : joue la composition du chef |
| role | Role | Basse, Accords | Accords | Accords : les trois voix du haut. Basse : la voix grave |
| tonique | Tonique | Do a Si | La | Transpose la progression |
| gamme | Gamme | les modes de la base | Eolien | Change la couleur : les accords sont ceux du mode |
| style | Style | Classique, Rock/Pop/Folk, Jazz/Funk/Hip-hop, Electro, Perso | Rock/Pop/Folk | Change les enchainements probables (seul Rock/Pop/Folk a des tables mesurees) |
| surprise | Surprise | 0 a 1 | 0,5 | 0 : la plus probable ; 0,5 : le style tel qu'il est mesure ; 1 : tout a egalite |

En facade aussi, puisque Fx l'a voulu mappable : `graine` (0 a 9999, automatisable, bouton "Nouvelle") et
`emplacement` (preset, 1 a 8, automatisable : un changement de preset pilote depuis Live, plutot que la liste de
programmes VST3, bugguee chez certains hotes d'apres le plan). Puis dans un cadre a part : `accords` (longueur du
cycle, 2 a 8, defaut 4), `sons` (triades ou quatre sons), `rythme` (un ou deux accords par mesure), `texture`
(independantes ou fusion), `sortie` (son role ou les quatre voix) et `temoin`. Identifiants existants gardes :
`mode`, `role`, `tonique`, `sortie`, `temoin`.

Le controle Verdict du depot refuse plus de 6 lignes dans le tableau "Reglages en facade" de `FICHE.md` (regle commune,
`tools/droz.py`). Voir "Questions ouvertes".

### Cas limites

- Composition impossible (garde de cout, demande refusee) : le chef garde la table d'avant et affiche le message.
- Reglage tourne vite ou automatise : une composition a la fois, la derniere demande gagne ; jamais de calcul sur le
  fil audio.
- Mesure de l'hote autre que 2/4, 3/4 ou 4/4 : le cycle suit les mesures de l'hote, un accord par mesure.
- Plusieurs chefs dans le processus : chaque pupitre suit le premier declare ; le pied l'affiche.
- Etat : les reglages suffisent a refaire la meme composition (meme graine, meme base) : rien d'autre n'est sauve.
  Ancien etat 0.0.x : role Arpege ou Melodie devient Accords (`version_etat` 2).
- 44,1 a 192 kHz, blocs de 16 a 2048 : memes notes, memes dates.

## Ordre de travail

Une PR par etape, chacune avec ses tests, relue par un second agent avant fusion.

1. Base embarquee : `chargerBase` depuis des fichiers en memoire (meme verification, meme ordre que sur disque),
   fichiers de `savoir/` mis dans le plugin par `juce_add_binary_data`. Le plugin lie le moteur. Tonique : choix de
   l'ecriture (la# ou sib) qui garde l'armature la plus simple, dans le moteur avec son test.
2. Chef : reglages vers recette, composition en tache de fond, table fixe publiee. Tests : meme reglages = meme table
   que la ligne de commande ; aucun calcul ni allocation sur le fil audio.
3. Pupitres et lecture : accords tenus, basse, changement a la mesure suivante, transport. Tests de routage adaptes.
4. Glisser-deposer du cycle par role. Emplacements de presets (8 cases, reglages du chef ranges par case).
5. Interface `droz::ui` : six potards ou menus, cadre secondaire, visuel du cycle (une case par accord, chiffrage,
   case jouee en orange).
6. Ecoute dans Live sur M2 : deux pistes (chef Accords, pupitre Basse) sur deux instruments, changement de graine
   mappe en lecture. Version 0.1.0.

## Comment on verifie

- Tests communs du depot (robustesse, etat, temps reel, transport, reprise) et pluginval niveau 5.
- Tests du plugin : la table du chef egale ce que donne la ligne de commande pour la meme recette ; chaque note-on a
  son note-off ; memes notes a 32 et 512 echantillons ; changement de graine en lecture sans note pendue ; un pupitre
  joue la basse de la table du chef.
- Dans Live (M2) : deux pistes alimentees, calees ; graine mappee a un bouton ou un potard ; Set rouvert, meme
  progression.

## Hors perimetre

Rythme dans la mesure, arpeges, melodie, nombre de voix elastique selon les roles, plusieurs sections, modulation,
ecriture de clips dans le Set (voulue par Fx, adaptative aux retouches : palier suivant), bibliotheque de presets par
style, profil personnel, mode suiveur (Sylphyo), mode jam, interface definitive.

## Questions ouvertes

- A trancher par Fx : le plafond de 6 du Verdict. (a) Le tableau de la fiche garde les 6 reglages principaux, les
  autres sont listes dans une section a part : rien a changer dans le commun. (b) Une PR `commun:` qui fait de ce
  plafond une alerte en 0.x, pour tout le depot (a relire par un autre membre).
- A trancher par Fx : affichage du chiffrage dans le plugin, classique seulement ou un reglage classique / moderne
  (Fx l'a envisage le 2026-12-01).
- Restee ouverte depuis PALIER-1.md : composer hors du DAW, rendu de partition, mode de composition en notation
  ("a etudier dans un cadrage a part, avant le palier 2"). Pas fait ; ne bloque pas le 0.1, a caler avec Fx.

- SUPPOSE : texture par defaut `independantes` pour tous les styles ; `fusion` au choix dans le cadre secondaire.
- SUPPOSE : la graine va de 0 a 9999 (un pas de reglage par graine, mappable).
- SUPPOSE : gamme par defaut Eolien, style par defaut Rock/Pop/Folk (le seul mesure), cycle de 4 accords.
- SUPPOSE : role par defaut Accords (le chef joue les accords, un pupitre la basse).
- SUPPOSE : changement de table a la mesure suivante (pas a la fin du cycle).
- Les reglages du chef sur un pupitre sont ignores ; a griser dans l'interface.
