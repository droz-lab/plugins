# Droz Transi : notes

Responsable : yoy. Ce que le plugin doit faire : `FICHE.md`. Maquette validee et retours : `carnet/yoy/transi/`.

## Etat

- 0.1.0 (29/12/2026) : premiere version complete, conforme a la maquette 3, plus le clic droit sur une lane qui reinitialise
  toutes ses automations. Mesuree et testee, pas encore jugee a l'oreille dans un DAW.
- 0.2.0 (29/12/2026) : lane audio, retours de yoy (voir plus bas). Publiee a sa demande, pas encore jugee dans un DAW.

## Comment c'est fait

- `src/modele/` : l'etat (lanes, courbes, liens), les tirages, les sons, les presets. Aucun son, aucun ecran.
- `src/moteur/` : `Etat` devient un `Plan` immuable, publie au moteur. Une note lance un tour de plan, sans rien allouer.
- `Atelier` calcule la transition entiere en arriere-plan, au tempo de l'hote : formes d'onde a l'ecran, bouton Jouer, WAV.
  Il passe par le meme moteur que la note : Jouer donne le meme son (verifie par un test).
- `src/vue/` : `Courbes` (le dessin), `Lanes` (la pile), `Detail` (le panneau du bas), `Commun` (menus, contexte).
  Un composant ne garde jamais un pointeur vers l'etat : il garde le numero de sa lane et relit. Les menus capturent le
  contexte, jamais un composant qui peut etre reconstruit entre-temps.
- L'ecran se remet d'accord avec l'etat par deux signatures (pile, panneau). Tout nouveau choix affiche s'ajoute a la sienne
  (`PluginEditor.cpp`), sinon il ne se rafraichit pas.

## Decisions

- 44 parametres pour l'hote : fenetre, ligne centrale, jauge, entree du master, et volume, pitch, coupe-haut, passage des 10
  lanes. Le reste vit dans l'etat du plugin. Un reglage automatise dans le plugin suit sa courbe, pas l'hote.
- Les valeurs sont ecrites en 0..1 dans le projet.
- Changer la chaine d'effets pendant le son : les deux chaines se croisent, latences alignees (`Aligneur`), sinon clic.
- Une lane coupee ne calcule rien.
- Espace reste a l'hote (charte). Jouer se fait au bouton.
- Largeur minimale 1110 : en dessous la barre du haut ne tient plus.
- WAV glisse : ecrit dans Musique / Droz Transi, sous un nom neuf a chaque fois, car l'hote garde le lien vers le fichier.
- Sons d'usine : enregistrements de yoy, qui confirme qu'ils sont a lui, et quelques sons fabriques. Voir `sons-usine/LISEZMOI.md`.

## Relecture par un second agent (29/12/2026)

Quatorze constats, tous corriges, les principaux avec un test (`raccords`, `interface`, `plugin`) :
- Un geste s'arrete si l'etat est remplace sous lui (annuler, projet recharge) : `Contexte::perime()`.
- L'interface ne pousse a l'hote que ce qu'elle vient de changer, dans un geste ouvert puis ferme (`lacher`).
- Boucle de sample : les 10 ms de fin fondent dans le debut du tour suivant, donc un tour dure 10 ms de moins que le sample.
- Lane supprimee ou coupee pendant le son : elle retombe en douceur (`Aligneur::chuter`).
- Un plan retient ce que l'hote affichait a sa naissance (`Plan::accorder`) : deplacer une lane ne fait jamais jouer la
  valeur d'une autre place.
- Un preset retouche s'affiche "Nom *" et peut etre rechoisi.
Laisse : un projet avec de longs samples charges est lourd (environ 20 Mo la minute dans le pire cas).

## Premiers retours de yoy (29/12/2026)

- Allumer, cadenas, fleche de lane : chaque clic comptait deux fois. `juce::Button` appelle `clicked()` PUIS `onClick` :
  `Discret` ne doit jamais appeler `onClick` lui-meme. Les tests appelaient les courbes sans passer par la souris ; la partie
  `clics` clique maintenant sur chaque bouton par la fenetre.
- Duree et ligne centrale : fixes sous tous les randoms (test : 320 tirages a fond, valeurs de l'hote comprises).
- Alt sur un point, un bloc de sample ou la regle = sans grille. Alt entre deux points courbe toujours le segment.
- Hauteur de chaque lane ouverte : Alt + molette, gardee dans le projet (`hauteur`), hors historique.
- Pastille de couleur devant chaque famille dans les menus de reglages.

Audit du meme jour, rapport rendu a yoy, puis corrige avec son accord :
- Drive du filtre : sans effet en mode Clean, le mode de depart et celui des 8 presets. Il est grise, avec une explication.
- Deux clics au meme endroit reprennent le point pose par le premier, meme si la grille l'a decale (`Courbes::ajouter`).
- Solo et muet ensemble : le solo l'emporte.
- Des points partout, plus de virgule au survol.
- Poids du patch et CPU affiches en bas a droite (`Jauge`). Deux nombres, car Jouer lit un rendu deja calcule : son CPU ne dit
  rien du patch. Le poids vient du rendu de fond (`Rendu::charge`), chaque lane gardant le sien.
Seconde relecture (29/12/2026), rien de bloquant, corrige : molette ignoree pendant un geste, Retablir garde apres un changement
de hauteur, hauteur remise a l'ecran quand l'etat est remplace. PATCH est une estimation plutot haute (fil de fond, basse
priorite) : a comparer a CPU sur un vrai Mac pendant une note.
Laisse tel quel, choix de yoy : annuler remet les replis du master et des courbes maitresses comme ils etaient, pas ceux des lanes.
Connu : 10 granulaires a fond avec tous les effets depassent le temps reel (137 %).

## 0.2.0 : lane audio et retours de yoy (29/12/2026)

- Quatrieme type de lane, `audio` : un bloc pose dans le temps (`Bloc`, `couperBloc`, `tirerBloc`, `retournerBloc`, `bouclerBloc`
  dans `Etat`). Sa place est gardee en temps musicaux depuis la ligne centrale (`temps`), sa vitesse ne suit pas le tempo.
- `LecteurBloc` : le pitch passe par des grains centres sur l'instant lu, donc rien ne glisse. `DecaleurHz` : decalage en Hz par
  paire de passe-tout ; exactement transparent a zero. Mesure : sample a sa place a moins de 3 ms pres, a tout pitch.
- Un seul sample par lane (choix de yoy) : couper en deux ou dupliquer cree une lane juste dessous, memes effets, meme graine.
- Aucun random ne touche au son, a la place, aux bords ni aux fondus d'une lane audio. Le random Sources la saute.
- Dans le delai et la reverb, seuls quatre reglages chacun sont automatisables (`automatisable`). Une courbe ou un LFO de la 0.1.0
  pose ailleurs est retire a la lecture ; la valeur du potard reste.
- Resonance : 30 % au plus apres tout random (`plafonner`), courbes et liens compris.
- Master : deux LFO aussi. Sur le volume et l'entree du master, un LFO ne fait que creuser.
- Molette : une lane qui se replie sous la souris ne passe pas le geste a la suivante (verrou de 400 ms, `ListeLanes::molette`).
- Relecture par un second agent avant publication, corrige avec tests : la boucle d'un fichier entier claquait (`Boucleur` : le
  raccord fond avec ce qui suit, sinon ce qui precede, sinon rapproche les deux bouts) ; annuler pendant un geste arrete le geste
  meme si l'ecran s'est rafraichi entre-temps (`Contexte::compte`) ; un Decalage Hz a zero reste a zero sous les randoms ;
  couper suit la grille.
- Laisse : une coupe est jointive au tempo ou elle est faite (place en temps, longueur en secondes) ; si le tempo change ensuite,
  un trou ou un recouvrement apparait. C'est la consequence du choix "le sample garde sa vitesse".
- Le glisser-deposer d'un fichier et la mise en page du crayon sont testes sous Linux ; a verifier dans un DAW, Mac et Windows.

## Mesures

- Calcul : 9 a 22 % d'un coeur selon le preset (machine de test chargee), une lane coupee 0.
- Forme (niveau, brillance, largeur dans le temps) comparee aux references de yoy : proche. Rien ne remplace l'ecoute.

## Essayer

- `DrozTransi_tests_transi modele`, `moteur`, `raccords`, `plugin`, `interface`, `clics`, `audio` : a lancer ensemble, moins d'une minute.
- `DrozTransi_tests_transi captures <dossier> 2` : onze ecrans en PNG.
- `DrozTransi_tests_transi rendus <dossier>` : un WAV par preset, avec le temps de calcul.

## Essaye et abandonne

- Page d'apercu avec outil Courber : inutile dans le plugin, Alt suffit.
- Largeur minimale 900 : les boutons Automations et Sources disparaissaient.
