# Droz Software Center

Responsable : Fx

## But

Une appli Windows et Mac qui liste tous les plugins Droz, les installe, les met a jour et les desinstalle depuis une seule fenetre. Plugins publies et plugins en chantier ("essai"). Pour chacun : sa fiche en clair, sa version, un bouton.

Telecharger : `Droz-Software-Center-Setup.exe` (Windows) ou `Droz-Software-Center-Mac.dmg` (Mac) sur la [page de l'atelier](https://github.com/droz-lab/plugins/releases/tag/dernier).

## Etat

- v0.9.0 (demande de YoY, 01/01/2027) : version Mac (macOS 11 et plus, puce Apple et Intel). Meme fenetre, memes cartes. L'appli telecharge le zip du plugin, le verifie, puis l'echange d'un coup avec l'ancien dans `~/Library/Audio/Plug-Ins/VST3` : aucun droit demande. Un plugin sans version Mac reste visible, marque "pas encore sur Mac", sans bouton. Cmd+Q pendant une installation est refuse, comme la croix. Limites : pas de chantiers "a l'essai" sur Mac ; l'application autonome de Compost et le script Bitwig de Cosmogony ne sont pas poses ; l'appli n'est pas signee par Apple, macOS la bloque au premier lancement.
- v0.8.0 (demande de Fx, 31/12/2026 : le Set de Compost visible par les gens qui ont Ableton Live) : section "Pour Ableton Live", avec une carte par Set. Installer pose tout ce que le Set contient et qui manque (Compost, Humus, Canopee), plugin par plugin ; une fois pret, "Ouvrir dans Live". Un Set se declare dans le `plugin.json` du plugin dont l'installeur le pose : `"set_live": {"nom", "description", "avec": [plugins]}`, avec `m4l/<nom>.als` et, si on veut, `carte-set.jpg` (1200 x 480). Il est la quand son fichier et tous ses plugins le sont. Live absent du PC : les plugins s'installent, la carte dit pourquoi le Set manque. Limites : la carte du Set s'absente entre la fusion d'une version du plugin et sa sortie (10 a 20 min), pour ne jamais annoncer un Set que l'installeur en ligne ne pose pas encore ; donc ajouter un `set_live` oblige a monter la version du plugin ; la mise a jour d'un plugin du Set passe par la carte du plugin ; desinstaller Compost laisse le fichier du Set.
- v0.7.0 (demande de Fx, 31/12/2026) : cartes illustrees. Un plugin qui a un `carte.jpg` dans son dossier le montre en haut de sa carte, et la carte prend la couleur du bas de l'image. Faites pour Compost, Humus, Canopee et Roseau ; les autres gardent leur carte simple jusqu'a ce que leur auteur pose la sienne. Mode d'emploi et sources : `cartes/LISEZMOI.md`. Le catalogue gagne le champ `carte`, que les anciennes versions ignorent. Dans une section, les cartes illustrees passent devant, sur leurs propres rangees.
- v0.6.1 (signale par Fx, 31/12/2026, Canopee introuvable) : la recherche ignore les accents. « canopée » ne trouvait pas Canopee, dont le nom dans le catalogue n'a pas d'accent.
- v0.6.0 (demande de Fx, 30/12/2026) : un tableau de Clara en fond (`apps/centre/fond.jpg`, embarque dans l'appli), fixe derriere la grille, sous un voile sombre. En-tete, ligne d'outils et pied gardent un fond presque plein, les cartes sont a peine transparentes, les titres de section ont une pastille : tout le texte reste lisible. Une seule ligne d'outils : recherche, filtres, et "Tout mettre a jour" a droite quand il y a de quoi. Le dossier VST3 et son bouton Changer descendent dans le pied. Une section "A mettre a jour" passe en tete. Chaque carte porte un filet en haut (vert : installe et a jour, orange : mise a jour ou travail en cours) et se cerne au survol. Cartes un peu moins hautes (200 au lieu de 208).
- v0.5.0 (demande de Zomban, 25/12/2026) : un plugin publie peut se dire "en chantier" (`"chantier": true` dans son `plugin.json`). Sa carte passe dans la section "En chantier", porte l'etiquette "en chantier", et sa bulle precise qu'il peut encore beaucoup changer. Le catalogue gagne le champ `chantier`.
- v0.4.0 (demande de Zomban, 11/12/2026) : recherche par nom (Echap efface), filtres par type, collection, createur et etat (installes, pas installes, a mettre a jour). Etat d'une carte : "installe" et la version en vert si a jour (`colours::ok`, ajoute a la charte), orange s'il y a une mise a jour, gris sinon. Au survol d'une carte, une bulle montre la fiche, la description entiere, les reglages, le type, les collections et le createur. Le catalogue gagne trois champs : `famille` (le type : champ `famille` du `plugin.json` s'il existe, ex. "generateur MIDI", sinon "effet audio" ou "instrument"), `collections` (la categorie du dossier, ex. `plugins/CCB/` -> "CCB", plus le champ `collections` du `plugin.json`, ex. `["Live"]`) et `description_complete`. Captures : `centre-bulle.png` et `centre-filtre.png` en plus.
- v0.3.0 : interface reprise a la charte (tailles de texte, marges et grille de `docs/HABILLAGE.md`). Une grille de cartes centree, tout est symetrique. Plus de bouton Actualiser : le catalogue se relit quand la fenetre revient devant, ou avec F5. "Tout mettre a jour" n'apparait que s'il y a quelque chose a mettre a jour.
- v0.2.0 : une seule fenetre, plus grande. Chaque plugin montre l'intention et les reglages de sa `FICHE.md`. Icone Droz. L'onglet Atelier, le message a copier et les liens sont retires.
- v0.1.0 : premiere version. Onglets Plugins et Atelier, dossier VST3 au choix, "Tout mettre a jour", plugin verrouille par un DAW detecte avant de toucher a quoi que ce soit, affichage sans reseau.

## Comment ca marche

| Morceau | Ou | Role |
|---|---|---|
| Catalogue | `catalogue.json` sur la page `dernier`, ecrit par `python tools/droz.py catalogue` (`centre.yml`) | plugins publies, plugins a l'essai, PR en attente, fiches a ecrire, message a coller, derniere version de l'appli |
| Essais | page `dernier`, comme tout le reste, remplie par `essais.yml` apres chaque Verdict vert d'une branche (un push suffit, pas besoin de PR) | un installeur par plugin en chantier, toujours le dernier, et `essais.json` qui dit de quel commit il vient |
| Installer | l'appli telecharge l'installeur du plugin (`tools/installeur.iss`) et le lance en silencieux avec `/DIR=<dossier VST3>` | Windows demande les droits a chaque installation (pas de signature de code) |
| Ce qui est installe | `<Nom>.vst3\Contents\Resources\droz.ini`, pose par l'installeur : `version` et `build` | la verite est sur le disque, pas dans un registre de l'appli. Sans ce fichier : `moduleinfo.json` |
| Set Live | `<Nom>.vst3\Contents\Resources\live.txt`, pose par l'installeur : un chemin de Set par ligne | dit ou est la User Library sans que l'appli ait a la chercher ; refait a chaque installation |
| Mac | `mac.yml`, apres chaque Sortie ou a la main : compile ce qui n'a pas encore sa version Mac, pose `<Nom>-Mac.zip`, le `.dmg` et `mac.json` sur la page `dernier`. Emballage et signature ad hoc : `tools/mac.sh` | separe de Compilation et de Sortie : un Mac absent ou un plugin rate ne bloque rien. Le catalogue gagne un champ `mac` (version, adresse) par plugin et pour l'appli. Un plugin rate n'est retente qu'a sa version suivante, ou a la main |
| Set Live sur Mac | les chemins sont notes dans `live/<plugin>.txt`, a cote du catalogue garde | un fichier ajoute dans le paquet casserait sa signature |
| Desinstaller | l'appli retire le paquet `.vst3`. Dossier protege : elle se relance avec les droits (`--retirer`) juste pour ce retrait | |
| Plugin charge dans un DAW | Windows : gestionnaire de redemarrage, puis essai d'ouverture en ecriture. Mac : `lsof` | l'appli nomme le plugin et le programme, ne touche a rien, propose Reessayer |
| Illustrations | `plugins/<dossier>/carte.jpg` sur main, adresse dans le catalogue avec l'empreinte du fichier. Lues sur leur propre fil, gardees dans `vignettes/` a cote du catalogue | une image changee est relue sans nouvelle version de l'appli ni du plugin ; sans reseau, la copie du disque sert |
| Reglages | `%APPDATA%\Droz\DrozSoftwareCenter.settings` (Mac : `~/Library/Application Support/Droz/`) : dossier VST3, prenom. A cote : dernier catalogue lu | sans reseau, l'appli montre ce qui est installe et dit que le catalogue n'a pas ete lu |

Sources : `src/Moteur` (toute la logique, sans fenetre), `src/Systeme` (ce qui depend de Windows), `src/Vignettes` (les illustrations, ecrit par YoY dans la PR 260), `src/Interface.h` (la fenetre, `droz::ui` seulement), `src/Essai.cpp` (essai automatique), `src/Main.cpp` (modes de lancement).

## Verifier

Le controle Verdict (job "Droz Software Center", Windows) : compile l'appli, fabrique son installeur, l'installe en silencieux, puis lance

```
DrozSoftwareCenter.exe --essai --catalogue a.json --suite b.json --dossier <vst3> --donnees <tmp>
```

Sans fenetre : lit le catalogue, installe le plugin modele, verifie le fichier pose, coupe le reseau, charge le plugin comme un DAW et verifie que la mise a jour est refusee sans rien casser, met a jour, desinstalle. Code de sortie non nul au moindre ecart. Le journal et les captures des onglets sont dans l'artifact `apercu-centre`.

Mac : `mac.yml` fait le meme essai sur un vrai Mac a chaque push d'une branche qui touche a l'appli, sans rien publier. Le Linux suit le chemin du Mac (zips).

Chez soi, sans Windows (faux zips, pas de reseau https) :

```
cmake -S . -B build -DDROZ_CENTRE=ON -DDROZ_PLUGINS=_modele
cmake --build build --target DrozSoftwareCenter
python apps/centre/essai/fabriquer.py /tmp/essai --faux
<appli> --essai --catalogue /tmp/essai/a.json --suite /tmp/essai/b.json --dossier /tmp/essai/vst3 --donnees /tmp/essai/donnees --live /tmp/essai/live
<appli> --capture /tmp/essai/captures --catalogue /tmp/essai/exemple.json --dossier /tmp/essai/vst3-exemple
```

`<appli> --catalogue <fichier> --dossier <dossier>` ouvre la fenetre sur un catalogue local.

## Publier une version

Monter `version` dans `apps/centre/app.json`, fusionner. `sortie.yml` cree la Release `centre-v<version>` et pose l'installeur sur la page `dernier`. L'appli deja installee affiche "Une nouvelle version du centre existe" et ouvre le telechargement.

## Decisions et lecons

- 2026-11-27, Fx. Appli autonome, Windows seul, JUCE et `droz::ui`, dans le meme depot. Pas de version plugin, pas de Mac ni Linux. (Mac ajoute le 01/01/2027, demande de YoY : a part, sans toucher au chemin Windows.)
- 2026-11-27, Fx. Tout est installable, chantiers compris. Une mise a jour ne part jamais sans clic.
- 2026-11-27, Fx. L'appli ne se met pas a jour elle-meme : elle previent et ouvre le telechargement.
- 2026-11-27, Fx. L'appli s'installe pour l'utilisateur, sans droits d'administrateur. Les droits ne sont demandes que pour ecrire dans le dossier VST3.
- 2026-11-27, Fx. Un essai garde souvent le meme numero de version d'un commit a l'autre : c'est le `build` (7 premiers caracteres du commit) qui dit s'il y a du nouveau.
- 2026-11-27, Fx. Les essais ne sont publies que pour les branches du depot, jamais pour une PR venue d'un autre depot : sinon n'importe qui pourrait faire distribuer un executable par l'appli.

- 2026-11-27, Fx. Retour a chaud sur la 0.1.0 : trop d'infos. Une seule fenetre, les fiches, les versions, un bouton. Ce qui sert aux membres (ou en est l'atelier) vit sur la page d'accueil du depot, pas dans l'appli.
- 2026-11-27, Fx. Icone : l'image du collectif (`icone.png`), la meme que l'avatar de l'organisation.

- 2026-11-27, Fx. Retour sur la 0.2.0 : symetrique, epure, a la charte. D'ou les cartes centrees, les tailles de texte de la charte (15, 13, 11, 9) et un seul bouton par carte quand c'est possible.

- 2026-12-11, Zomban. Filtres et recherche ne sont pas retenus d'une ouverture a l'autre : a l'ouverture, on voit toujours tout.

- 2026-12-30, Fx. Fond : un tableau de Clara, choisi parmi ceux du Drive (Charte Graphique > Tableau Clara). Il ne vaut que pour le centre, qui est une appli et pas un plugin : l'habillage des plugins ne change pas. Sans `fond.jpg` l'appli compile quand meme, sur le fond uni. Changer de tableau : remplacer ce fichier (JPEG, environ 2500 px de large, moins de 1 Mo), rien d'autre. Les opacites sont en tete de `Interface.h` (`voileFond`, `voileBande`, `voileCarte`). Credit dans le pied. Clara partage ses tableaux pour qu'ils servent le plus possible : ils sont la base de toute la charte Droz (Fx, 30/12/2026).
- 2026-12-31, Fx. Illustrations verifiees par leur empreinte avant d'etre gardees : sans cela, un telechargement coupe restait affiche jusqu'au prochain changement d'image. Laisse de cote apres relecture : fermer l'appli pendant un telechargement d'image bloque peut prendre quelques secondes ; les images se remettent a la taille a chaque reconstruction de la grille (a revoir si beaucoup de plugins en ont une).
- 2026-12-30, Fx. Le dossier VST3 se regle une fois : il n'a pas a tenir une ligne en haut. Ce qui demande un geste (mises a jour) passe devant le reste.

## Pas dans cette version

- Mise a jour a chaud d'un plugin charge dans un DAW : Windows verrouille le fichier, et le DAW garde l'ancienne version en memoire.
- Signature du code : Windows affiche un avertissement a l'installation de l'appli. Pistes dans `docs/METHODE.md`, partie 5.
- Capture de l'interface de chaque plugin sur sa carte : PR 260 de YoY, ouverte. Son chargement d'images est deja repris ici. Vue liste compacte : proposee le 30/12/2026, pas faite.
- Suivi detaille des chantiers, journal des versions, boite a idees, comptes, licences.
