# Droz Transi : notes

Responsable : yoy. Ce que le plugin doit faire : `FICHE.md`. Maquette validee et retours : `carnet/yoy/transi/`.

## Etat

- 0.1.0 (29/12/2026) : premiere version complete, conforme a la maquette 3, plus le clic droit sur une lane qui reinitialise
  toutes ses automations. Mesuree et testee, pas encore jugee a l'oreille dans un DAW.
- 0.2.0 (29/12/2026) : lane audio, retours de yoy (voir plus bas). Publiee a sa demande, pas encore jugee dans un DAW.
- 0.3.0 (30/12/2026) : lane Sample retiree, lane Audio facon arrangement, navigateur et 80 presets, presets d'automation, tonalite, pre/post,
  random a 150 %. Publiee.
- 0.4.0 (30/12/2026) : Synth et Noise separes, bibliotheque de samples, Pitch general, depart MIDI, plus de mode Audio/Automation, tri
  des presets par yoy (58). Publiee.
- 0.5.0 (30/12/2026) : retours de yoy, voir la section en bas. 61 presets. Testee, pas encore jugee dans un DAW.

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

- 45 parametres pour l'hote : fenetre, ligne centrale, jauge (et sa zone au-dela de 100 %), entree du master, et volume, pitch, coupe-haut, passage des 10
  lanes. Le reste vit dans l'etat du plugin. Un reglage automatise dans le plugin suit sa courbe, pas l'hote.
- Les valeurs sont ecrites en 0..1 dans le projet.
- Changer la chaine d'effets pendant le son : les deux chaines se croisent, latences alignees (`Aligneur`), sinon clic.
- Une lane coupee ne calcule rien.
- Espace reste a l'hote (charte). Jouer se fait au bouton.
- Largeur minimale 1250 (1110 avant la 0.3.0) : en dessous la barre du haut ne tient plus.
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

## 0.3.0 : samples, presets, tonalite (30/12/2026)

- `Lane::blocs` : jusqu'a 64 `RefSample`, chacun son `num`. `poserBloc` remplace un bloc et recouvre ce qu'il gagne ; `croiser` fait le
  fondu enchaine ; un reglage qui allonge s'arrete au voisin (`Bouge::rien`). Un geste repart toujours de l'etat d'avant.
- Au plus quatre samples a la fois par voix (`Joueur`) : deux qui se croisent, plus ceux d'une version precedente qui s'eteint.
- Jauge : `rnd_amount` garde ses 0..100 %, la suite est un parametre neuf, `rnd_wild`. Une automation d'avant relit donc le meme pourcentage.
- Version d'etat 2. Anciens projets : `convertirSamples` a la lecture. Un LFO sur le volume ou l'entree passait avant les effets et le Passage
  apres : c'est ce que `depuisArbre` rend quand le projet n'en dit rien (test : meme son a l'echantillon pres).
- Les huit premiers presets : ceux sans sample sonnent a l'identique. Les autres gardent leur forme a 1 ou 2 dB pres (sons d'usine
  normalises, lecteur different).
- `niveaux[]` dans `PresetsUsine.h` : correction mesuree (400 ms les plus forts, ponderation K) vers -11, ou -15 pour Ear candy. A refaire
  pour un preset ajoute ou change.
- Navigateur propre au plugin : la bibliotheque commune (`droz::ui::Bibliotheque`) a des sous-categories fixes qui ne vont pas ici. Elle
  utilise les controles `droz::ui`. Fichiers dans Documents/Droz/Transi, `DROZ_DONNEES` pour les tests.
- Un preset recu (`.transi`) s'ajoute en usine en le relisant puis en l'ecrivant dans `PresetsUsine.h`, a la fin de la liste.

- Relecture avant sortie (second agent, dix points, tous corriges avec leurs tests) : 64 samples au plus meme quand un geste coupe un voisin,
  tonalite du patch trouvee une fois puis gardee (`figerCle`), deux presets du meme nom jamais confondus, noms interdits par Windows.

## Mesures

- Calcul : 9 a 22 % d'un coeur selon le preset (machine de test chargee), une lane coupee 0.
- Forme (niveau, brillance, largeur dans le temps) comparee aux references de yoy : proche. Rien ne remplace l'ecoute.

## Essayer

- `DrozTransi_tests_transi modele`, `moteur`, `raccords`, `plugin`, `interface`, `clics`, `audio` : a lancer ensemble, moins d'une minute.
- `DrozTransi_tests_transi captures <dossier> 2` : quatorze ecrans en PNG.
- `DrozTransi_tests_transi rendus <dossier> [part parts]` : un WAV par preset, avec le temps de calcul. En quatre parts a la fois : 40 s.

## Essaye et abandonne

- Page d'apercu avec outil Courber : inutile dans le plugin, Alt suffit.
- Largeur minimale 900 : les boutons Automations et Sources disparaissaient.

## 0.4.0 (30/12/2026)

- Charger ne posait rien : il remplacait en silence le sample choisi. Il ajoute maintenant un bloc a la tete de lecture.
- `Type::noise` s'ajoute a la fin des types. A la lecture, une lane synthe avec bruit et onde est coupee en deux (`separer`) ; a dix
  lanes elle reste entiere (`Lane::mixte`). Test : meme son a moins de -70 dB d'ecart.
- La Tonalite d'un ancien projet devient des pitchs une fois pour toutes (`convertirTon`). `Etat::hauteur` est le Pitch general ;
  dans un preset enregistre il est fondu dans les lanes (`figerHauteur`).
- `Etat::depart` : d'ou part la note. Le rendu de fond, lui, est toujours entier.
- Presets faits par yoy : `presets-usine/*.transi`. Dans `PresetsUsine.h`, `rogne` = silence retire au debut (en temps), `niveau` = dB
  ajoutes a l'entree du master. Les deux sont mesures : -11 LUFS au plus fort, -15 pour Ear candy, depart a moins de 33 dB du maximum.
  Un test refuse un preset d'usine qui attend plus de 0,75 s.
- `Extinction` : sous -72 dB la queue s'efface. Sans elle, la reverb d'Init trainait plus de dix secondes, inaudible.
- `juce::String (x, 0)` n'arrondit pas : il ecrit toutes les decimales. Passer par `roundToInt`.
- Abandonne : le mode Audio/Automation (touche A), le preset Depart, 30 presets de la 0.3.0 (choix de yoy).

Relecture par un second agent (30/12/2026), rien de bloquant. Corrige : fichier illisible qui bloquait les fleches, tirages qui piochaient
dans les sons seulement parcourus, ancienne tonalite d'un granulaire perdue si l'hote sauve aussitot, molette du Pitch, dossier de
samples relu a chaque clic, tete de lecture apres Annuler, courbe de vitesse d'un LFO au passage Hz / Sync.
Laisse :
- Les sons parcourus restent en memoire jusqu'a la fermeture du plugin (30 Mo pour une minute), pas dans le projet.
- Preset enregistre avec une courbe de pitch et un Pitch general tous deux extremes : ecrete a 48 demi-tons.
- Ancien synthe avec bruit dont le DAW automatisait le volume, le pitch, le coupe-haut ou le passage : l'automation ne suit que
  l'onde, pas la nouvelle lane de bruit.

## 0.5.0 (30/12/2026)

Retours de yoy sur la 0.4.0 :

- Un son lache devient toujours de l'audio, sans question. Lache dans le module Granulaire ou Noise du bas, il en prend la place.
- `RefSample::bande` : sans warp, le pitch du sample change sa duree. Un projet d'avant n'a pas ce champ : un sample pitche y garde sa duree
  (`bande` faux) jusqu'a ce qu'on touche a son pitch ou a son warp. Les presets d'usine ecrits en code aussi.
- `vitesse` ne contient pas le pitch ; `vitesseA()` si. Le moteur n'ajoute donc le pitch du sample que s'il n'est pas dans la vitesse (`hauteur()`).
- Le potard Pitch du sample repart toujours des samples d'avant lui, tant que rien d'autre n'a bouge : allonge, il est coupe au voisin, et il doit
  retrouver sa fin quand on revient.
- Verrouiller les pitchs : `verrousBouton` retient les cadenas fermes par le bouton, pour ne rouvrir que ceux-la. Un LFO qui vise une hauteur
  verrouillee ne change plus (vitesse, dose, forme). Le bouton est a la session, pas au preset.
- Tirages verrouilles : la lane garde la tonalite du son de depart (`Lane::accord`, un nombre, pas le son : il n'est plus forcement dans le
  projet rouvert). Sans ca, un bruit tire en route la faisait oublier, et la lane ne tirait plus que des bruits.
- Lier au hasard : rien de libre, rien ne bouge, et un message sous le bouton.
- Scoring garde le depart MIDI choisi par yoy (0,2) : son debut est tres bas, on ne l'a donc pas rogne.
- Icone de la bibliotheque de samples : `Icone::samples` de `droz::ui`, ajoutee par une PR `commun:` a part.
- Relecture par un second agent (31/12/2026) : rien de bloquant. Corriges : tonalite perdue au projet rouvert, Sample au hasard muet sous
  verrou, fin du sample coupee par le potard Pitch une fois relache, Maj + molette sur Mac (pas essaye sur un Mac), preset marque retouche
  sans raison, double-clic au bout du bandeau. Laisse : eteindre le warp raccourcit un sample a +48 dt et tres etire (butee de vitesse).
- pluginval 10 sous Linux, machine chargee : 2 passages sur 40 plantent a la toute fin (code 139). La pile est entierement dans pluginval
  (boucle d'evenements VST3 de JUCE cote hote), apres le dernier test, pendant qu'il ecrit SUCCESS. Pas compare avec un autre plugin.
