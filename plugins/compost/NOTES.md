# Compost

Responsable : fx


> Configurer et preset qui regle le Set (02/01/2027, Compost 0.16.0 ; Fx : "ajouter les 8 macros au patch max n'est pas suffisant,
> j'ai besoin du bouton configurer pour faire apparaitre n'importe quel parametre" ; "penses-tu possible pour un preset de modifier le
> global tempo ainsi que la main scale ?"). Moteur inchange.
> - 32 potards `Reglage n` dans le device, caches tant qu'ils sont libres. La table est dans le plugin (`src/CasesLive`), dans l'etat.
>   Le potard ecrit directement le parametre, a son rang, en objets Max ; le script (`m4l/cases.js`, v8.codebox) ne fait que l'affichage.
> - `vst~` ne lit que la valeur et le texte d'un parametre : 34 parametres de service, en fin de liste, parlent au device par leur texte.
> - Les noms des potards dans Live : nom long fixe (`Reglage 3`), nom court pose par le script. Changer le nom long en marche est
>   deconseille par Cycling '74 (risque de plantage).
> - Plus de trois reglages touches d'un coup (preset, de) : rien n'est pris.
> - Tempo et gamme : le compteur de `live_preset` monte a chaque preset pose ; le premier releve apres l'ouverture ne fait que le noter.
> - Ecartes : plus de pages de macros (la macro double le reglage) ; Compost pose en VST direct, avec le vrai Configurer de Live (il
>   faudrait une piste MIDI de plus par voix, Live ne sort pas le MIDI d'un VST sur sa propre piste).
> - Relecture par un second agent : le bouton ne pouvait pas fermer le mode (JUCE n'ecrit pas une valeur egale a celle qu'il lit), un
>   reglage a crans ramenait le potard, la gamme d'un preset sauve sur une partie transposee etait fausse, un petit preset de voix
>   prenait des places ; corriges. Laisse : une place rendue puis reprise garde l'automation de Live (dit dans la fiche).
> - Essaye dans Live 12.4.17 sur M2 (02/01/2027, Set Compost 8 voix, ecran pilote) : Configurer prend curseur et boutons a crans, les
>   potards pilotent Compost, tempo et gamme suivent le preset a l'arret et en lecture, le bouton Tempo eteint est respecte ; Live se ferme
>   bien apres. Les 17 noms de gammes existent dans la liste de Live.
> - Vu la : le titre des potards se coupait (« Batterie... »), il dit maintenant le reglage sans la voix. Le menu d'automation et l'API
>   de Live gardent `Reglage 3` : le nom court n'y remonte pas. Pas essaye : un vrai controleur, une automation enregistree.
>
> 0.15.1 (02/01/2027, moteur et sons inchanges) : la fenetre tient dans l'ecran, la barre d'espace lance la lecture (demandes de Fx).
> - Son ecran de 1366 x 768 etait plein a 85 % : la barre de titre ne comptait nulle part. « 100 % » = la plus grande taille qui tient
>   (environ 83 % de la page chez lui). A l'ouverture, une fenetre trop grande est ramenee ; l'application autonome compte sa barre.
> - Espace : dans un device Max, la touche partait a la fenetre de Max et se perdait. Elle est envoyee a la fenetre principale de Live
>   (`droz/fenetre.h`, PR `commun:` 482). PAS essaye dans un vrai Live : Fx l'essaie lui-meme. Maj + espace n'est pas traite.
> - Si Live ignore la touche : piste de secours, `live_set is_playing` par le device Max.
>
> 0.15.0 (01/01/2027) : d'apres 278 morceaux de Fx, mesures sur son PC (medianes par style seulement, rien d'autre n'en sort).
> - Tempos : 18 presets prennent la mediane de leur style (au moins quatre morceaux, tempo sans ambiguite) ; Techno (140) est un compromis entre l'usage et dix morceaux plus rapides. Ecrit par
>   `outils/donnees/repertoire_top200.py`, sources dans `repertoire.json` (`top200-fx`). Les crans du curseur Morceau suivent ; les numeros MIDI ne bougent pas.
> - Jeu de basse "Deux doubles" (`deux-doubles`, en fin de liste) : les deux dernieres doubles du temps, rien juste apres le kick.
>   Psy groovy, Acidcore, Tribe et Mentalcore le prennent ; avant, ils etaient en contretemps. Fx : "psy groovy ne signifie pas toujours basse offbeat".
>   Techno passe de Roulante a Psytrance (trois doubles apres le kick).
> - Psytrance : charley ouvert accentue a contretemps. Harmonie, densite et formes inchangees : les mesures ne les contredisent pas.
> - La liste des jeux de basse s'allonge d'un cran : un projet garde son jeu, mais une automation de "Jeu de basse" deja ecrite peut tomber a cote.
> - Pas encore ecoute par Fx.
>
> 0.14.1 (31/12, moteur inchange) : corrige : apres la fermeture, Live pouvait rester en memoire et occuper un coeur (logo de l'en-tete, PR `commun:` 468, docs/PIEGES.md). Meme son, meme fenetre. Pas encore essaye dans Live.
>
> Macros sur la face du device Max (31/12, Compost 0.14.0 ; Fx : "je n'ai pas acces au configure mode [...] je ne peux donc
> pas les mapper"). Live ne voit pas les reglages d'un plugin heberge dans `vst~` : ni Configurer, ni MIDI Map, ni automation.
> Il ne voit que les objets `live.*` du device. Retenu : huit potards Macro 1 a 8 sur la face, relies dans les deux sens aux
> reglages `macro_1` a `macro_8` ; le choix de ce qu'on mappe reste dans la fenetre (Assigner), comme Configurer. Moteur inchange.
> - Le nom du reglage pilote passe par le texte de la macro ("Nom : 45 %", `ReglageMacro`) : `vst~` le rend avec la valeur.
> - Set d'avant : a l'ouverture le plugin fait foi, les potards se posent dessus et n'envoient rien avant 1,5 s.
> - Ecartes : un potard par reglage (plus de cent), des cases libres reglees dans Max (l'assignation existe deja dans le plugin et
>   se garde dans son etat). Limite : huit reglages a la fois par piste ; une macro peut en piloter six.
> - Essaye dans Live 12.4.17 (Windows, 31/12), copie du Set "Compost 8 voix", device 0.14.0 et plugin installe d'avant : potard vers
>   Compost et retour, MIDI Map et menu d'automation proposes, un Set dont les huit pistes ont des macros differentes s'ouvre avec les
>   bonnes valeurs. Ctrl+Z defait un mouvement fait dans la fenetre. Juste apres l'ouverture d'un Set d'avant, Ctrl+Z propose
>   "Change Macro 8" sans effet, valeurs gardees. Pas essaye : le nom sous le potard (il faut le plugin 0.14.0), un controleur reel,
>   une automation jouee, et la presentation finale (valeur retiree du potard, texte sur trois lignes).
> - Relecture par un second agent : l'ecart du retour se comptait entre deux releves, un reglage lent ne passait jamais ; corrige.
>
> Set pret a jouer (31/12, demande de Fx : "integrer le template routing MIDI avec le patch max + le humus integre") :
> `m4l/Compost 8 voix.als`, pose dans les Templates de Live par l'installeur, avec `Compost.amxd`. Huit pistes, device puis Humus,
> Psytrance. Retenu : un Template, parce que le meme fichier s'ouvre comme nouveau Set et se glisse dans un Set ouvert. Ecartes :
> un rack (une chaine par voix, mais plus de volume, d'envoi ni de clip par piste), un Pack (.alp, a installer a la main, hors du
> Software Center). `m4l/fabriquer_set.py` y met les etats sortis du banc d'essai et controle les roles. A relancer quand le preset de
> depart change. Essaye dans Live 12.4.17 sur Backup (31/12) : s'ouvre sans titre, device retrouve sans chemin absolu, roles justes, les
> huit voix sonnent, silence a l'arret. Pas essaye : le glisser dans un Set ouvert. LIMITES : Live 12.4 et plus ; desinstaller Compost par le Software Center laisse le device et le Set.
>
> Canopee dans le Set, et sa carte dans le Software Center (31/12, demande de Fx : "on y greffera aussi canopee"). Canopee est en
> retour C, preset Dub, "Queues seules", departs fermes : Humus a deja les memes effets voix par voix, une Canopee par piste les
> doublerait, et un depart ouvert changerait l'equilibre mesure. Pompe a zero pour la meme raison. Le retour est fabrique par le
> script (copie du retour B et d'un Humus, etat ecrit en clair dans `CANOPEE`), sur le modele du retour C du Set de test de Fx.
> Sorti en 0.13.0 avec le Set, moteur et fenetre inchanges. `set_live` dans `plugin.json` et `carte-set.jpg` font sa carte. Essaye dans Live 12.4.17 (Windows, 31/12) : s'ouvre par son chemin en nouveau Set sans titre, 8 voix sonnent, retour C muet departs fermes, queues presentes a -6 dB puis silence apres l'arret (niveaux mesures, pas ecoute).
>
> Etape EC (31/12, Compost 0.12.1, moteur inchange ; retours de Fx sur la 0.12.0) :
> - Curseur des presets : titre, rang et tempo suivent le glisser (`presetMontre`). Le preset se pose apres 250 ms d'arret sur un
>   cran, ou au lacher (`suivreCurseurPresets`) ; pas a chaque cran traverse, qui rechargerait huit voix.
> - Spores restees allumees ou eteintes apres un M ou un S : `Spores::paint` notait la lumiere des huit spores alors que la page
>   n'en redessinait qu'un morceau ; la minuterie les croyait a jour. Seul `relever()` la note, et il redessine toute la colonne.
> - Vue Reglages : la partition gardait sa largeur mais prenait la place du bandeau, toutes les voix bougeaient. Elle garde sa
>   taille ; a la place du bandeau, la portee de la voix choisie (`Apercu`, `Cycle::dessinerPortee`).
> - Tests `etape EC` dans `etapeEA` et `etapeEB`. Pas essaye dans Live.
> - Relecture par un second agent : portee illisible en Papier, ligne du morceau pas replacee apres un preset, portee rognee avec
>   peu de voix, pose apres un passage en pupitre ; corriges, pas relus une seconde fois.
> - Vu une fois sur huit passages : `etapeV` "memes frappes en blocs de 32 et de 512" rouge, machine chargee (quatre groupes en
>   parallele), verte les six fois suivantes, seule. Cause pas cherchee ; ce code n'est pas touche ici.
>
> Etape EB (31/12, Compost 0.12.0, moteur inchange ; demandes de Fx du 31/12, 15 h 15 : curseur des presets pres du titre avec
> precedent et suivant, menu des presets symetrique, reglages aux fleches du clavier, "tous les reglages de chaque voix sur sa
> ligne"). Rien ne change au son, aucun identifiant ne bouge. Detail dans la fiche, section Interface.
> Le menu des presets est un composant de la page (`BanquePresets`), plus un menu du systeme : il reste ouvert pendant qu'on essaie.
> Clavier (`src/EditeurClavier.cpp`) : un seul chemin pour curseurs, listes et cases ; les listes ne prennent plus le clavier
> pour elles, la page le recoit. Chaque appui est un geste complet pour l'hote.
> Vue Reglages : les memes controles changent de parent (`montrerReglages`), aucun n'est double. Portees et reglages ensemble sur une
> ligne : ecarte, la portee perdrait environ les deux tiers de sa largeur.
> Fx (15 h 34) garde le bouton, le veut bien visible, et trouve bizarre un nombre de reglages different par voix : treize colonnes
> communes (`colonnesDeVoix`), graines dans les cases vides. L'ordre des reglages y suit la largeur des colonnes.
> Relecture par un second agent, douze points corriges : reglages perdus apres un passage en pupitre, bouton devant les panneaux,
> voix seule dans la vue Reglages, fleches sur un nom "(modifie)", Echap, messages caches, defilement au clavier, coche d'une
> voix, preset disparu, panneau ouvert au changement de mode, bouton "+" couvert, textes perimes. Les corrections et les
> colonnes n'ont pas ete relues une seconde fois.
> A essayer dans Live : les fleches arrivent-elles au plugin, et espace lance-t-il toujours la lecture quand un reglage est choisi.
> Test `etapeEB`.
>
> Etape EA (31/12, Compost 0.11.0, moteur inchange ; demandes de Fx du 31/12 : "calquer le design sur notre DA biologique",
> "l'etape compost comme etant anterieure au vegetal", "la plus grande largeur possible pour la portee", "ergonomique et
> symetrique", un peu moins haut que 16:9). Rien ne change au son, aucun identifiant ne bouge.
> 1600 x 820. La portee au centre (1032 points au lieu de 648), le sol, les spores et les graines autour (`src/Sol.cpp`,
> `images/`). Reglages de la voix choisie sur deux lignes sous la partition (`placerBandeau`) : ceux des autres voix ne sont
> plus a l'ecran, c'est le prix de la largeur (dit a Fx, accepte sur la maquette). Habillage terre dans `droz::ui`.
> Ecarte par Fx sur les maquettes : tableau de Clara en fond, fougere (trop vegetal), strates de sol derriere les portees.
> Choix faits : les notes gardent les tetes de la police de musique (des tetes en forme de spore se confondaient avec elles) ;
> la croix ne parait que sur la voix choisie ; les macros ne se replient plus (36 points de haut) ; Clip sort des portees.
> Limite : les spores ont une place fixe. Une voix retiree, ou la ligne Morceau repliee, decale un peu les rangees de la partition
> par rapport a elles ; la couleur fait le lien.
> Relecture par un second agent, corrige : cases dessinees et visees sous le bloc de droite au zoom, spore d'une autre voix
> pendant une voix seule, spores eteintes encore claires (la gaine portait les siennes), cinquieme suggestion cachee, noms coupes
> dans une forme de douze parties (l'energie passe en liste), bouton Annuler ou Rendre des retouches. Corrections testees, pas
> relues une seconde fois.
> Test `etapeEA`. Plusieurs groupes de `compost_routage` lances en meme temps : donner un `TMPDIR` a chacun, `chef` y ecrit un
> dossier au nom fixe.
>
> Compost 0.10.0 (31/12, moteur inchange ; demandes de Fx du 31/12 : "accords et fx ne semblent pas jouer", "toutes les 8 voix
> jouent toujours par defaut, c'est moi qui les coupe", "pour fx, montee/balayage discret").
> 1. Aucun preset ne coupe plus de voix (`muets` vide partout ; le champ reste lu). Rallumer ne suffisait pas : un accord plaque
> (ou une nappe tenue, une basse en pedale) sur un accord en boucle n'attaque qu'une fois puis s'eteint, donc motif repete
> (blanches, charleston, tresillo) ou nappe Par mesure la ou le banc mesurait moins de 40 % de presence. Raisons dans les `liens`.
> Niveaux remis dans Humus 0.11.1 (`Equilibre.h`), mesures sur 34 s par preset.
> 2. FX en boucle : `relancerFx` (Chef.cpp) met la frappe une fois dans la table, avec `relanceFxTours` ; le fil audio ne la joue
> qu'un tour sur n (`relanceFxMuette`). Dans le plugin et pas dans le moteur : une periode plus longue que le cycle n'existe
> pas dans une recette. Pas de nouveau reglage : `fx_balayage` gagne un troisieme cran. LIMITE : une automation de ce reglage
> dessinee a "Allume" (1.0) tombe sur 16 mesures ; un etat enregistre, lui, relit 8 mesures.
> 3. Role perdu a l'ouverture (constate dans Live : menu Nappe, etat nappe=0, la piste joue la Basse) : l'etat garde par vst~ se
> pose apres le menu. Le device renvoie le role une seconde apres (`m4l/build.py`), Compost garde un role choisi dans sa
> fenetre (`roleFenetre`). LIMITE : un Set enregistre avant la 0.10.0 ne dit pas d'ou vient le role ; si le menu du device et
> la fenetre y different, le menu gagne a l'ouverture. Le .amxd est pose par l'installeur depuis la version suivante. Le Mode a la
> meme faiblesse, pas constatee : laisse. Ecarte : un retour de Compost vers le menu (le device n'a pas de sortie pour ca).
> Relecture par un second agent, corrige : role de la fenetre perdu au rappel d'un preset "tous", relance jamais jouee dans une
> boucle de l'hote plus courte que sa periode, geste au menu avale apres le chargement d'une autre piste (corrections pas
> relues une seconde fois).
> Meme famille, trouve a l'essai dans Live : une piste Melodie (partie=3, role=0 dans l'etat) jouait la Basse, donc malgre son M.
> Le device envoie partie=3 avant l'etat ; a la relecture seul "role" bougeait, et le fil audio le croyait. Existait avant la 0.10.0.
> Tests : groupe `fxEnBoucleEtRole`, `muetsHuitPistes`.
>
> Etape DG (31/12, chaine 9, tranche 2, Compost 0.9.0, moteur inchange) : la fenetre au format d'un ecran, d'apres la maquette
> annotee par Fx. 1600 x 900, une ligne par voix avec ses reglages (plus de roue ni de "Plus"), bandeau fixe pour les autres
> (`src/EditeurVoix.cpp`), palette au-dessus des suggestions, zoom en largeur seule, un seul menu de presets (le titre), Croches et
> Groove sur la ligne Morceau, FX en haut. Habillage vegetal et couleurs de role communs avec Humus (`"habillage": "vegetal"`,
> `c::role`). Rien ne change au son, aucun identifiant ne bouge.
> Choix faits : double-clic sur un nom = voix seule (le simple clic choisit la voix) ; la barre de motif est remplie dans la
> couleur du role, comme la maquette, alors que la charte la garde pour les traits (exception a verser un jour a `droz::ui`) ;
> une taille d'avant garde son echelle a 85 % pres. `zoom_partition_v` et `plus_ouverts` d'un etat d'avant sont ignores.
> Retires : champ Grille (G1 ; reste dans l'application et les recettes), presets d'usine "Un par style" du menu
> (`presetsUsine()` ne sert plus qu'aux tests, a retirer avec eux).
> Relecture par un second agent : double-clic entre les reglages d'une ligne ou sur une voix repliee, defaut des listes, titre
> pris par le preset d'une seule voix, molette sur les barres, info-bulles, nom propose par Sauver : corriges et testes (les
> corrections n'ont pas ete relues une seconde fois).
> Laisse : en mode capture seulement (`COMPOST_CAPTURE`), le test de la liste "fx-mineur-plus" ne repere pas la case jouee
> (-1) ; la CI ne passe pas par la, cause pas cherchee. A 200 %, un etat d'avant s'ouvre en 2720 x 1530.
> Test `compost_routage` instable sous Windows (31/12, corrige) : le fil audio lit la table avec un essai de verrou ; quand le
> fil du chef le tenait au premier bloc, la lecture partait un bloc plus tard ou avec l'ancienne table. Le banc donne
> maintenant la table au plugin avant chaque depart (`Banc::prendreLaTable`), et `recevoirLaTable` l'attend en lecture. En
> forcant le verrou pris la moitie du temps, etapeN et etapeBH passent de 12 echecs a 0 ; restent quatre groupes sensibles
> seulement dans ce cas extreme (application, lien Humus, redemarrage de l'etape W, coupure de l'etape DB).
>
> Climax en boucle et electro sur un accord (31/12, Compost 0.9.0, moteur inchange ; demandes de Fx du 30/12) : `poserPrincipal` eteint
> Enchainer et choisit la partie la plus energique (`choisirForme (n, true)`, `rangDuClimax`). B et C ecartes : le A d'un
> AABA ou d'un rondo est la partie principale (SUPPOSE). La premiere partie reste vide tant qu'on ne la visite pas, comme
> les autres : elle reprend le ton et les reglages du climax. Dix presets passent sur un accord, meme nombre de cases
> (la longueur du cycle, donc des FX, ne bouge pas) ; l'ancienne grille est notee dans leurs `liens`. Synthwave garde sa
> suite. Test `climaxEtElectro`. Impact (0.9.1, reponse de Fx du 31/12) : un drop qui tourne ne
> rejoue pas son entree. Impact, crash et descente de 808 sortent une fois par entree (depart ou changement de partie), au
> premier debut de cycle ; un reglage tourne ou une boucle de l'hote ne les rejoue pas (`entreeFxDejaJouee`, fil audio). Le
> clip glisse et l'export les gardent. Retombee, montee et balayage : a chaque tour, comme avant. Laisse aussi : le ton principal reste celui de la premiere partie, donc une
> partie mise en ton voisin (Relatif...) ne suit pas une Tonique changee ensuite au climax. Relu par un second agent.
> Styles prioritaires (30/12, Compost 0.1.56, moteur inchange ; demande de Fx, sans liste a valider ni pre-ecoute : il fait
> ses retours dans Live) : seize presets, numeros 46 a 61, dans son ordre. Psychill, Psybient, Chillgressive, Psy
> progressive, Psy groovy (offbeat), Full-on, Forest, Hitech, Mentalcore, Acidcore, Tribe, Disco, Synthwave, Cloud rap,
> Post-rock, Rock psyche. L'electro tourne sur un seul accord, les autres ont une suite. Chaque choix a sa source ou son
> niveau I dans les `liens` de `repertoire.json` (`repertoire.py verifier`). Quatre patrons de batterie ajoutes en fin de liste
> (`batterie-psytrance`, `-disco`, `-synthwave`, `-cloud`) ; Psytrance et Dark psy passent sur le premier. Les crans suivent le
> tempo ; le numero, lui, est fige. LIMITE : la liste des patrons passe de 30 a 34, donc une automation de "Batterie : patron"
> dessinee dans Live, ou une macro qui le vise, tombe sur un patron voisin des le cinquieme de la liste (comme au passage de
> 20 a 30). Le patron enregistre dans un Set, lui, ne bouge pas. Aucun preset d'avant
> n'est renumerote. SUPPOSE : "groovy" = psy a basse sur le contretemps (offbeat) ; a confirmer par Fx.
> Relecture par un second agent (31/12), corrige : le balayage allume ne joue qu'en cycle de 16 mesures (dit dans les `liens`),
> la coupure manquait a Psy groovy, ordre de Chillgressive et Deep house. Laisse : un Set de la 0.1.52 qui n'a garde que
> l'esthetique, si on y choisit un preset de la meme esthetique, ne change pas le son de Humus (`memeChoix`).
> Preset pour une seule voix (30/12, Compost 0.1.54, moteur inchange ; demande de Fx : "switch de presets par role") :
> `poserPrincipalVoix`, sous-menu "Preset pour cette voix" du menu de chaque voix. Le preset d'une voix n'a pas d'etat a
> lui : c'est le numero de `jeux_sons` (`principalDeVoix`), donc le son et la coche ne peuvent pas se contredire. Pose dans
> toutes les parties deja reglees, parce que Humus n'a qu'un son par piste. CC 119 = 20 + `numero` du preset (champ fige
> de `repertoire.json`), et plus l'esthetique : convenu avec le chantier Humus (0.6.0, un son par preset et par role).
> Aucune note ne change tant qu'on n'utilise pas le sous-menu. Test `lienHumus`. Laisse : une voix retouchee dans Live
> garde ses notes retouchees (comme avec le menu des motifs).
> Batterie et FX envoient aussi leur numero (canaux 10 et 8), pour le Humus a 8 voix. Relecture par un second agent :
> les reglages CC, ducking et molette de la voix revenaient au defaut, le nom du preset manquait dans les parties neuves
> et survivait a un preset du morceau : corriges et testes (batterie, FX et corrections pas relus une seconde fois).
> Laisse : re-choisir le meme preset au curseur de la banque dans un Set 0.1.52 n'envoie rien (le grand menu, si) ;
> course improbable si l'hote change de partie pendant qu'on pose le preset.
> Macro Duree sans effet (30/12, retour de Fx, Compost 0.1.53, moteur inchange) : une grille posee donnait a chaque case sa
> propre duree des qu'elle differait du reglage Duree, qui n'avait alors plus prise. 20 des 45 presets de la banque
> disaient 2 ou 4 mesures (hardcore : 1/2) avec une grille d'un accord par mesure : la macro n'y faisait rien, et la facade
> affichait une duree fausse. `appliquerGrilleEcrite` met la duree la plus courante dans le reglage et laisse ces cases
> "comme la progression" ; `repertoire.json` dit la duree entendue ("1 mesure"), `repertoire.py verifier` le controle.
> Mesure : macro suivie sur 45 presets sur 45 (25 avant), notes de depart identiques (tables des 45 comparees avant et
> apres). Test `macroDuree`. Laisse : un Set enregistre avant garde ses durees par case (reposer le preset le corrige) ;
> dans les trois blues, les cases de 2 et 4 mesures gardent leur duree quand la macro bouge ;
> un potard de macro ne se recale pas quand une grille ou un preset change son reglage (toutes les macros, deja avant) : son
> premier mouvement repart de sa position. Relecture par un second agent : test etendu a la table jouee, `%` apres une
> mesure de plusieurs accords relu comme le plugin dans `repertoire.py`.
> Lien avec Humus et couleurs communes (30/12, chaine 9, Compost 0.1.52, moteur inchange) : CC 119 = numero de
> l'esthetique du preset principal (`PluginProcessor::numeroEsthetique`, ordre fige, 1 a 15), par role joue sauf batterie et
> FX. Le numero voyage dans `Reglages::jeuxSons` puis `Table::jeuxSons` : les pupitres le recoivent avec la table du chef.
> Un numero par role, pour que le cadenas garde celui d'avant ; etat `jeux_sons` (absent : l'esthetique du preset pour
> tous). Le plan disait Program Change (choix de Fx : le son suit Compost) : JUCE ne les donne pas a un VST3, d'ou le CC,
> convenu avec le chantier Humus. Relecture par un second agent : la Nappe et le Contrechant partaient sur les
> canaux 6 et 7 au lieu de 5 et 6 (`canalDeLigne`), numero pas redit au changement de role a l'arret, numero d'un role a
> cadenas perdu au rappel d'un preset : corriges. Aucune note ne change. Test `lienHumus`. Contrechant en sable, fond Papier et teintes sur
> papier pris dans `droz::ui` (PR 417). Laisse : ouvrir un Set envoie le numero ; c'est Humus qui ignore un numero deja recu
> (sinon il ecraserait un son regle a la main). Humus le recoit
> depuis la 0.5.0 (PR 418) ; essaye par Fx le 30/12 : les sons suivent.
> Etape DB faite (30/12, chaine 9, tranche 1, Compost 0.1.51, moteur 0.38.0) : suite des FX, quatre options de la voix
> FX, coupees par defaut (tout coupe : la 0.1.50 a la note pres). Echo (frappe 42, 3e temps de la derniere mesure de
> chaque partie), Coupure (frappe 43 tenue ; derniere mesure avant une partie plus forte : tous les roles sauf la
> batterie et les FX se taisent), Descente de 808 (frappe 44, une mesure, a l'entree d'une partie plus forte), Balayage
> (frappe 45 tenue 8 mesures toutes les 8 dans une partie de 16 mesures ou plus, courbe en aller-retour, sans impact).
> Regles `fx-echo` (C, Sound On Sound, "Dub Mixing"), `fx-coupure` (C, MusicRadar, "8 classic recipes for a perfect
> drop"), `fx-descente` (C, Sweetwater, "5 Transition Effects..."), `fx-balayage` (I, choix de Claude, geste lu chez
> Beat Kitchen) : pages lues le 30/12/2026 par l'outil de lecture web (resume d'un petit modele, pas le texte entier).
> Moteur : `ReglagesFx` (quatre booleens), `ResultatFx::coupures`, `couperLigne`, coupe en fin de `composer()` et des
> accords a l'export MIDI, `roles.fx.echo / coupure / descente / balayage` dans les recettes, rapport. Plugin :
> `fx_echo`, `fx_coupure`, `fx_descente`, `fx_balayage` (Coupe / Allume) en fin de liste (118e a 121e), ranges comme
> `fx_montee` (suivis par les pupitres, hors emplacements, poses par la banque) ; la coupure est dans la table du chef
> (`couperTable`, `Table::coupureDebut / coupureFin`) et le fil audio fait taire les accords (`coupureDuTour`) ; panneau
> de la voix FX : seconde rangee toujours visible. `version_etat` inchangee (un etat d'avant relit les options coupees).
> Device Max pas refait : il parle par rang (113e = `fx`), les nouveaux sont apres. Banque : echo pour reggae, dub,
> trip-hop, dub techno ; coupure pour hip-hop ; descente pour trap ; balayage pour ambient, techno roulante, chillout,
> psytrance, dark psy, goa, techno (liens I `claude-db`) ; 22 presets gardent les FX muets (27 avant).
> Mesures (`recettes/ecoute/mesures-db.md`, 11 formes) : chaque option 0 % -> 100 % a sa place (74 parties, 28 montees,
> 28 entrees, 118 tranches), frappes 36 a 41 et courbe inchangees, 131 frappes et 10 rampes au plus par partie (la table
> en garde 512 et 16, `rampesFxMax` monte de 8 a 16). Temoins : les 165 d'avant identiques sans `--refaire`, 8 nouveaux
> (`ecoute/db-fx/`) ; `recettes/reference/` : seule la ligne "moteur 0.38.0" des cinq rapports change.
> Ecoute : `recettes/ecoute/mp3/db-fx-suite.mp3` (5 min 28, sons de synthese d'`outils/rendu/rendre_mp3.py`, pas ecoute
> par Claude) : 0:00 reggae sans echo, 0:55 avec (echos vers 1:06, 1:19, 1:32, 1:45) ; 1:50 pop sans coupure, 2:33 avec
> (coupures 2:40 a 2:42 et 2:59 a 3:02) ; 3:15 trap sans descente, 3:47 avec (3:53 et 4:07) ; 4:18 electro sans
> balayage, 4:53 avec (sommets vers 5:01 et 5:16). Captures avant / apres : `docs/captures-db/` (chef panneau FX ouvert,
> pupitre FX ; 75, 100, 150 %).
> Verifie le 30/12 sous Linux : tests du moteur et du plugin (29 sur 29), pluginval niveau 5, fiche et plugin d'accord,
> repertoire 0 erreur ; a reglages par defaut, 0.1.50 et 0.1.51 sortent les memes notes aux memes echantillons (six cas
> de 20 s compares, hors depot).
> Relecture par un second agent (30/12), corrige avant la PR : les ornements d'accords jouaient pendant la coupure (leur
> ligne s'ecrit apres les autres : recoupee) ; une coupure allumee en pleine lecture laissait sonner l'accord deja tenu
> (`memeJeu` compare la coupure) ; un groove "En avant" donnait un accord de quelques milliemes juste avant la coupure
> (`compost::margeCoupureFx`, 0,05 noire) ; un Set de la 0.1.50 perdait le nom de son sous-preset FX (trois valeurs
> lues, sept attendues : completees). Echec rare de "etape CF : memes FX [...] blocs de 512 et de 97" : cause trouvee,
> une vraie course d'avant DB (premier bloc pendant que le chef pose la table : verrou refuse, depart avec une table vide,
> premiere note perdue en redemarrage Mesure ou Cycle). L'instance prend maintenant la premiere table des qu'elle arrive,
> et les tests partent une fois la table recue (`Banc::departAvecTable`).
> Laisse : seuil du balayage a 16 mesures (dans le plugin une partie est un cycle : il ne joue que pour un cycle de 16
> mesures, soit ambient et techno roulante dans la banque ; `mesuresMinBalayageFx` a 8 si Fx le veut) ; la coupure vaut
> meme FX muets ; pas de coupure dans la partition MusicXML ; swing et groove passent apres la coupure dans le plugin
> (accords verifies avec chaque groove et chaque motif ; pas de test hors 4/4 ni en swing) ; une ligne retouchee (clip glisse) est coupee comme les autres ; forces des
> frappes (100, 100, 110, 90) a regler a l'oreille. Pas teste : Windows, Mac, Live.
> Suite : DD (PR `commun:`, droz::ui).
> Set de test (30/12, pas de code) : `Compost test 0.1.50.als` sur M2 joue Humus 0.3.0 sur les pistes Basse, Melodie et
> Nappe, a la place des sons de Live (huit pistes) ; voir `ESSAI-LIVE.md`, "Le Set a jour" (31/12 : Humus sur les huit pistes, sur Backup).
> Etape DT faite (30/12, chaine 9, tranche 1, version inchangee 0.1.50, moteur inchange) : temoins musicaux du moteur
> (`docs/METHODE.md` 4.1 et 6.12, regle 26 de `paliers/CHAINE-9.md`). `moteur/tests/temoins.cpp` compose les 165
> recettes du depot (`recettes/*.json`, `recettes/ecoute/**`) et compare ligne a ligne a `recettes/temoins/*.notes.txt`
> (760 Ko) : grilles, accords realises, notes de chaque role, courbe des FX ; dates en milliemes de noire. Echec = la
> recette, la ligne, attendu / obtenu ; `--refaire` recrit (seulement si le changement est voulu, dit dans la PR,
> Zomban prevenu). Verifie : une hauteur changee a la main dans un temoin est signalee ; deux compositions de la meme
> recette donnent le meme texte. Aucun changement de son ni de plugin : pas de MP3, pas de capture. Relecture par un
> second agent (4 points) : ce que l'export pose apres `composer()` (rythme et ornements des accords, ternaire, swing,
> groove) n'etait pas vu, 44 recettes avaient le meme temoin qu'une autre : ajoute en empreinte des notes de chaque piste
> MIDI ; dossier vide ou introuvable qui passait ; `--refaire` qui effacait le temoin d'une recette en echec ; ecriture
> non verifiee : corriges. Laisse : pitch bend, messages de controle (ducking, CC) et accordage hors des temoins (ils
> passent par cos et pow, pas identiques au dernier chiffre entre Linux et Windows ; les cinq `reference/*.mid`
> compares a l'octet les couvrent en partie) ; deux recettes qui ne different que par le titre ont le meme temoin ;
> `docs/METHODE.md` 6.12 dit encore "a brancher" (fichier commun : PR `commun:` a part).
> (30/12, chaine 9, cadrage, pas de code, version inchangee 0.1.50) : `paliers/CHAINE-9.md` (etapes DA,
> DT, DB, DC, DD puis DE a DZ, regles 25 a 27, inventaire des controles par zone). Reponses de Fx du 16/12 versees dans
> `DECISIONS.md` (G1 a G9 : champ Grille a retirer, glisse et ducking reglables, apprentissage MIDI, solo qui rend les
> muets, sable, fonds, tous les styles allumes, application a confirmer) ; questions 1, 2, 3, 5, 6, 7, 9 a 13 de la
> fiche triees. Verifie dans la 0.1.50 : rythme harmonique et titre perimes ; Nappe, Contrechant et FX toujours poses et
> sonores sur une instance neuve (garde). Reponses de Fx du 30/12 versees : a partout, aucune tache repoussee n'entre
> (pas de Mac), Compost.exe gardee ; retours R1 a R4 (fenetre en proportion d'ecran, reglages par role visibles sans
> roue, FX au-dessus de la Melodie, lien avec Humus) pour la tranche 2. Suite : DT (temoins musicaux du moteur), DB, DD.
>
> Etape CF faite (09/12, chaine 8, tranche 2, Compost 0.1.50, moteur 0.37.0) : 8e voix FX / Transitions (R1), fin de la
> chaine 8. Frappes au canal 8 sur les premiers pads d'un Drum Rack (36 Impact, 37 Coup inverse, 38 Roulement, 39 Montee,
> 40 Bruit montant, 41 Bruit descendant) et une courbe (CC 74 par defaut). Calees sur la forme : chaque partie regarde
> celle d'avant et d'apres dans la suite (`noterVoisines`), l'ecart d'energie de leurs profils dit montee, retombee ou
> egal (seuil 0,1). Jeux Discret, Transitions (defaut), Plein ; Montee 1 / 2 / 4 / 8 mesures (une partie Montee entiere) ;
> Courbe Aucune / 74 / 1 / 71. Moteur : `compost/fx.h`, `roles.fx` des recettes, piste FX et courbe a l'export, rapport ;
> regles `fx-*` (sources EDMProd, Sweetwater, MusicRadar lues le 09/12). Plugin : role exclusif comme batterie, nappe,
> contrechant (`fx` au 113e reglage, device Max refait), portee rythmique sous la batterie, menu des jeux, facade Montee
> et Courbe, selecteur, page de macros Motifs (8e macro), clip (frappes et courbe), etat d'avant : muets et sans portee.
> Banque principale : `fx_jeu` pose par les 45 presets ; 18 jouent des FX (house, techno, psytrance, goa, drum and bass
> en Plein ; pop, reggaeton, trap, ambient, chillout, deep house, dark psy... en Transitions ; metal en Discret), les
> autres les coupent (liens I `claude-cf`). Relecture par un second agent (7 points) : clip FX glisse sur le chef lu
> comme accords (ecarte maintenant), CC 7 / 11 qui faisaient taire les FX (retires du menu), roulement trop long en 9/4
> (512 notes), coupure en Instantane avec des FX muets (corrigee), saut de la courbe a 127 au break (part de 64) :
> corriges. Laisses (fiche, question 20) : energie de la partie jouee prise au reglage, de ses voisines au profil ; ni
> swing ni groove sur les FX ; meme partie deux fois de suite enchainee en Instantane et Tous les roles. Mesures
> (`recettes/ecoute/mesures-cf.md`, 11 formes, 28 montees, 22 retombees, 24 egaux) : montees et entrees fortes marquees
> 0 % -> 100 % ; retombees 0 % -> 100 % (Transitions, Plein) ; courbe juste 100 % ; au plus 125 frappes par partie
> (Plein). Ecoute : `recettes/ecoute/mp3/cf-fx-transitions.mp3` (0:00 electro sans FX, 1:11 Transitions montee 2, 2:23
> Plein montee 4, 3:34 couplet-refrain Discret, 4:17 couplet-refrain Transitions montee 1). Captures : avant
> `docs/captures-cf/avant-*` (0.1.49, celles de CD), apres `docs/captures-cf/compost-cf-*` (chef en forme electro sur la
> Montee, pupitre FX, 75 / 100 / 150 %). pluginval niveau 5 : vert. Tests : moteur "fx", `compost_moteur_fx_mesures`,
> routage `etapeCF` ; adaptes W, AA, AK, BH, CC, CD, messages. Fin de la chaine 8.
>
> Etape CD faite (09/12, chaine 8, tranche 2, Compost 0.1.49) : presets utilisateur (R5), page Motifs (R3), cadenas (R4).
> Cadenas au bout du menu de chaque voix (chef) : un role verrouille garde motif, reglages propres et muet quand un preset
> principal se pose ; dans l'etat, pas dans un preset. "(modifié)" : chaque voix a une reference par partie ; un reglage
> propre qui s'en ecarte fait dire "<nom> (modifié)" au menu ; un autre motif la reprend ; pupitre jamais. Sous les
> motifs : "Mes reglages de <voix>" (les presets de role de BF, memes fichiers) et la case vide a la disquette qui sauve
> "<nom> (modifié)" (numerote, rien d'ecrase). Pareil pour la Forme ("Mes formes", portee "forme", hors menu Preset). Bouton
> "±" apres les cases des parties : ajouter apres la partie jouee (une des parties de la forme), supprimer la partie
> jouee ; suite gardee dans l'etat ; rien sur la Boucle. Page de macros "Motifs" (5e) : un curseur de motif par voix,
> dans l'ordre simple -> dense (echelle). Relecture par un second agent (9 points) : menus qui ne se rouvraient plus
> (hidePopup oublie), menus hors habillage, "(modifié)" perdu a chaque changement de partie (references par partie),
> faux "(modifié)" sur un pupitre, cadenas abime qui verrouillait tout, rechoisir la forme ne la remettait pas, nom long
> qui bloquait la numerotation, versionSuite non atomique, test du cadenas vide : corriges. Laisse : la grille du preset
> et l'oubli des motifs par case meme si les Accords sont verrouilles ; rechoisir le meme motif ne remet pas une voix
> modifiee ; un sous-preset "X (modifié)" retouche dit "X (modifié) (modifié)". Pas de changement du son par defaut (une
> pose de preset ou une forme changee a la main seulement) : pas de MP3. Captures : avant `docs/captures-cd/avant-*`
> (0.1.48, celles de CC), apres `docs/captures-cd/compost-cd-*` (chef et pupitre a 75, 100, 150 % ; chef : Basse
> verrouillee, Arpege sauve, forme avec une Intro ajoutee). pluginval niveau 5 : vert. Suite : CF (FX / Transitions).
>
> Etape CC faite (09/12, chaine 8, tranche 2, Compost 0.1.48) : les voix en ligne (R8) et les suggestions discretes (R7).
> R8 : le bandeau des motifs sous la partition disparait. Sous le nom de chaque voix, son menu de motifs (memes menus,
> memes reglages, identifiants inchanges) et une roue ; la roue ouvre "Reglages · <voix> · <jeu>", un panneau flottant
> sous sa ligne (au-dessus si la place manque) : curseur de motif crante, Plus, facade, avances, messages CC. Une autre
> roue y passe, reclic ou "x" ferme ; vue seulement, pas dans l'etat. La partition passe de 362 a 506 points de haut a
> 100 % (67 par voix sur sept). Une portee de moins de 46 points garde son nom seul (voix seule pour retrouver le menu).
> R7 : plus de panneau sur la partition. Le selecteur passe a deux rangees (98 points) : en haut "SUGGESTIONS" de la case
> selon la voix affichee (Accords et Nappe : 5 accords suggeres ; Basse, Arpege, Melodie, Contrechant : ses notes dans
> la case, ecrites comme la portee, clic = l'entendre, "+N" ; Batterie : ses frappes et leur nombre), puis duree, motif,
> saisie et "x" de la case ; dessous la palette d'accords. Relecture par un second agent (9 points) : octave des notes
> (La4 anglo-saxon -> nom de la portee), panneau de la voix qui passait devant la banque et la grille a chaque tic,
> tests adaptes qui ne mesuraient plus rien (AK, interface, WB : la roue s'ouvre avant de mesurer), etat de la case faux
> pour notes et frappes, puces pas refaites aux notes communes, notes coupees sans "+N" : corriges. Laisse : le curseur
> du panneau sans intitule (le titre dit "densite", "jeu"...). Pas de changement de son (interface seule, moteur et
> processeur intacts) : pas de MP3. Test des 5 taches (PALIER-5.md section 8), refait par Claude en parcours (personne
> la nuit), clics avant / apres : 1. tonalite et progression 4 / 4 ; 2. accord de la palette sur la case 2, deux fois
> plus long 4 / 4, mais avant le panneau couvrait les notes sous la case et l'oeil allait de la case a la palette, apres
> tout est dans le selecteur ; 3. batterie muette, melodie seule 2 / 2 ; 4. forme et refrain 3 / 3 ; 5. basse en
> "Marchante" puis seule en grand 3 / 3, mais avant le menu etait dans le bandeau du bas (aller-retour), apres sur la
> ligne de la basse. Reste a faire avec une vraie personne. Captures : avant `docs/captures-cc/avant-*` (0.1.47, ce sont
> celles de CE2, identiques a CA), apres `docs/captures-cc/` (chef et pupitre a 75, 100, 150 %, reglages de la Melodie,
> case avec accords, case avec notes). A noter : le test "liste : fx-mineur-plus, 8 cases en quatre sons" (rangG)
> echoue seulement avec COMPOST_CAPTURE (chemin des captures, pas lance par Verdict) ; sans lien avec CC (liste non
> touchee), pas verifie sur main. Suite : CD (presets utilisateur).
>
> Etape CA faite (09/12, chaine 8, tranche 2, Compost 0.1.47) : allegement, sans changement de son ni d'interface.
> NOTES.md 71 -> 26 Ko : les etapes BA1 a BH et les resumes de la chaine 7 dans `JOURNAL-ETAPES-BA-BH.md`, ceux de la
> chaine 6 a la fin de `JOURNAL-ETAPES-AA-AO.md`. FICHE.md 167 -> 136 Ko : l'historique des versions 0.0.3 a 0.1.21 dans
> `FICHE-HISTORIQUE.md`, les tests de chaque etape de W a BH dans `VERIFICATIONS.md` (la fiche garde ce que fait le
> plugin et les tests de la chaine 8). Aucune ligne perdue (verifie par script). `PluginEditor.cpp` 2968 -> 1597 lignes :
> la ligne Morceau, la grille, la banque et les styles dans `src/EditeurMorceau.cpp`, Preferences, Preset, OSC et
> Assigner dans `EditeurPanneaux.cpp`, le dessin dans `EditeurPeinture.cpp`, le placement dans `EditeurPlacement.cpp` ;
> le constructeur appelle `construirePreferences` et `construirePanneaux` (memes controles, meme ordre). Fonctions
> deplacees telles quelles (memes lignes, verifie par script). Verifie : 16 captures (CB et CE2, chef, pupitre, 75 a
> 150 %, grille, zoom, grand menu) identiques au pixel a celles de main, 12 MIDI de CE2 identiques a l'octet. Le reste du
> constructeur (1000 lignes, ses aides locales menu, curseur, crans) reste a decouper plus tard. Relecture par un second
> agent : pur deplacement confirme (constructeur recompose = l'ancien, ligne a ligne) ; renvois des journaux vers
> `VERIFICATIONS.md` corriges. Suite : CC.
>
> Etape CE2 faite (09/12, chaine 8, tranche 2, Compost 0.1.46) : la banque principale (R4) dans le plugin, avec les
> reponses de Fx a CE1. Repertoire : 45 presets (trois par esthetique ; 23 ajoutes, liens I `claude-ce2` a juger a
> l'oreille), crans par tempo croissant, salsa avec le patron bossa, psytrance / Goa / dark psy en mineur+, blues en 7
> accords (cycle de 8 au plus), embarque a part (`recettes/banque/repertoire.json`, cible `Compost_banque`). Plugin
> (`src/Banque.cpp`) : le titre au centre de l'en-tete nomme le preset pose et ouvre le grand menu (une colonne par
> famille, tempo conseille) ; le curseur Presets de la ligne Morceau devient "Banque principale" (45 crans). Un preset
> pose, comme des gestes sur le chef : la forme (les autres parties videes, elles reprennent le preset), les poids, 15
> reglages (ceux qu'il ne nomme pas : defaut), les voix coupees, puis la grille. Garde dans l'etat (`principal`). Corrige
> en route : la vitesse d'arpege "1/16t" ne se lisait pas (le menu dit "1/16 triolet"). Relecture par un second agent
> (8 points) : grille lue selon le Chiffrage affiche (Moderne : autres accords), reglages et cases d'avant gardes (le
> meme preset sonnait autrement selon l'historique), preset nomme avant la grille, molette qui posait un preset a chaque
> cran, menu Preset qui nommait encore l'ancien, preset sauve qui emportait le principal, refus affiche pour toujours,
> test de grille trop large : corriges et testes. Laisse : pas d'annulation d'une pose (CD), le tempo et la mesure
> seulement conseilles. Mesure : 45 / 45 poses ; entre
> crans voisins, style change 39 / 44, forme 40, motif 43. Ecoute : `recettes/ecoute/mp3/ce2-banque-principale.mp3`
> (12 crans, un sur quatre, chacun a son tempo, cycle joue 2 fois : 0:00 blues lent, 1:38 metal lent, 2:07 lo-fi, 2:33
> hip-hop, 2:56 folk, 3:17 pop rock, 3:37 blues rock, 4:27 bossa, 4:44 metal, 4:59 psytrance, 5:15 drum and bass, 5:28
> hardcore). Captures : avant `docs/captures-ce2/avant-*` (0.1.45), apres `docs/captures-ce2/` (chef, pupitre a 75, 100,
> 150 %, grand menu). Pas encore : cadenas par role et "(modifie)" (CD), tempo pose par l'application autonome.
> Suite : CA (allegement).
>
> Etape CB faite (09/12, chaine 8, Compost 0.1.45, fin de la tranche 1) : zoom de la partition (R10) et compacite.
> Zoom de la partition seule : "-", "+", "Ajuster" en haut a gauche, Ctrl + molette (Maj : mesures seules, Alt : hauteur
> seule), 100 a 400 %, molette pour defiler (Maj : les mesures), garde dans l'etat. Voix toutes a la meme hauteur (R9),
> batterie aux hampes raccourcies, 0 chevauchement. Plus aucun nom de note sur une portee (P3). Taille en menu 50 a 200 %
> et roue crantee (R2). Chiffrages en 21 gras (R6). Menus 14, intitules 13, boutons capitales 12 (P1). Grille en panneau
> flottant (question 2 b). Tonalite et Passage disent pourquoi ils sont grises. Detail : section "Etape CB" en fin de
> fichier. Captures : `docs/captures-cb/`. Tranche 2 (CE2, CA, CC, CD, CF) : a lancer par Fx depuis DROZ LAB.
>
> Etape CE1 faite (09/12, chaine 8, sans code de plugin, version inchangee 0.1.44) : repertoire de la banque principale.
> `recettes/banque/repertoire.json` : 22 presets principaux (15 esthetiques demandees + 7 variantes : country, jazz
> valse, salsa, trap, dub, techno roulante, goa), 5 familles, cran du curseur Morceau, chaque role nomme (meme muet),
> 94 liens sources (22 P mesures, 46 C conventions lues et datees, 26 I choix de Claude). Grilles tirees du catalogue du
> moteur 0.36.0 (4 premieres progressions par style, releve du 09/12). Test ctest `compost_repertoire`
> (`outils/donnees/repertoire.py verifier`) : chaque reglage, motif, patron, mode, forme et poids existe dans le plugin,
> lu dans `src/` et `savoir/`, tempos dans leur plage, poids, et aucun lien plus sur que sa source ; six fautes
> inserees a la main sont refusees. Relecture par un second agent (14 points) : comptes, liens mal attribues, grilles du
> blues (12 mesures) et de la psytrance, Alberti en double, country sans train : corriges. Version inchangee : aucun
> code embarque, rien a sortir. Son :
> `recettes/ecoute/mp3/ce1-repertoire.mp3` (8 mesures par preset, minutage dans le cadrage, section 7) ; MIDI :
> `recettes/banque/mid/`. Cadrage et 5 questions : `paliers/CADRAGE-BANQUE.md`. Suite : CB (zoom de la partition).
> Pas fait : la forme dans le rendu, les FX (CF), une table de style propre a la psytrance et a la techno.

> Chaines 6 et 7 : `JOURNAL-ETAPES-AA-AO.md`, `JOURNAL-ETAPES-BA-BH.md`.

## But

Generateur MIDI harmonique multipistes : la fonction harmonique comme moteur de plusieurs pistes coordonnees
(progressions, voix, melodie, rythme, forme), avec une critique d'ecriture qui explique ses remarques.
Projet de Fx, heberge au Droz Lab pour la methode, les sorties et la relecture a trois. Il ne depend d'aucun autre
plugin du depot et ne pose pas de brique commune pour l'instant.

Le nom n'est pas tranche (Compost, Conductor ou autre). `code` (Com1) et `cible` (Compost) sont figes a la 0.0.1.

## Paliers

| Palier | Contenu | Etat |
|---|---|---|
| 0. Cadrage | decisions, plugin d'essai de routage, fiche du palier 1 | fait le 2026-12-01 : la forme chef et pupitres tient dans Live |
| 1. Noyau harmonique | bibliotheque + ligne de commande, sans plugin (`paliers/PALIER-1.md`) | etapes 1 a 8 faites le 2026-12-01 (squelette ; hauteurs, gammes, modes, accords en degres ; tables de comptage ; accords sans tierce ; fonctions, profils, progressions, Surprise, hasard ; conduite des voix et critique ; recette, ligne de commande, exports MIDI et MusicXML ; serveur MCP et skill "theorie Fx" ; ecoute de dix progressions dans Live). Clos le 2026-12-01 |
| 2. Premier plugin 0.1 | chef et pupitre, progression, voicings, basse, glisser-deposer (`paliers/PALIER-2.md`) | clos le 2026-12-03 (0.1.0, etape K) |
| 3. Basse, arpeges, melodie | lies aux accords (`paliers/PALIER-3.md`) | fait le 2026-12-03 (etapes L a P, 0.1.2 a 0.1.5) ; suite en chaines 4 et 5 |
| 4. Forme et espace | gabarits de forme, modulation, tension, vues (`paliers/PALIER-4.md`) | en cours : batterie, partition d'orchestre, formes et parties, macros, duree par case, edition des notes, melodie phrasee (chaines 4 et 5, 0.1.6 a 0.1.18) ; correctifs de l'audit (AA, 0.1.19) ; courbe de tension et forme qui pilote la musique (AE, 0.1.23) ; ornements d'accords (AF, 0.1.24) ; ternaire, swing, reglages de la batterie, jeux de basse (AG, 0.1.25) ; grooves et accents (AH, 0.1.26) ; modulation (AI, 0.1.27) |
| 5. Critique et assistant | profils par traite, citations, serveur MCP complet | commence : critique visible dans le plugin et outil MCP critiquer_composition (AJ, 0.1.28) ; messages de controle et ducking MIDI (AK, 0.1.29) ; batterie hors 4/4 (AL, 0.1.30) ; pitch bend de la melodie et lettres de la forme (AM, 0.1.31) ; role Nappe (AN, 0.1.32) ; role Contrechant (AO, 0.1.33), fin de la chaine 6 |
| 6. Finitions | presets, OSC vers VJ et lumiere, micro-tonalite, autres systemes | fait : presets (BF, 0.1.41), sortie OSC (BG, 0.1.42), micro-tonalite (BH, 0.1.43, fin de la chaine 7) ; reste : vrais systemes a 19 ou 31 pas (CHAINE-8.md) |

## Etat

- v0.0.1 (2026-12-01) : plugin d'essai de routage. Aucune theorie : progression fixe i, iv, V, i, quatre roles
  ecrits en dur (`src/Motifs.h`). Chef et pupitres partagent la tonique par une variable commune au processus.
  Sortie MIDI calee a la position de l'hote, note-off garanti (arret, saut, boucle, contournement).
  Temoin sonore interne, muet par defaut. Bouton qui depose un clip MIDI de 4 mesures par glisser-deposer.
- Tests : `compost_routage` (plugin entier) et tests communs.
- v0.1.11 (2026-12-04) : etape W de la chaine 5 (bandeau superieur, partition d'orchestre, muets, redemarrage,
  batterie dans l'Ecoute). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.12 (2026-12-04) : etape WB de la chaine 5 (bandeau des motifs, selecteur d'accords en bandeau, glisser un
  accord sur une case, nouveaux defauts des instances neuves). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.13 (2026-12-04) : etape X de la chaine 5 (forme du morceau et bande des parties a la place des emplacements,
  Enchainer, tonalite et mode sur leur ligne, banque de progressions : etiquettes de style, recherche). Detail dans
  `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.14 (2026-12-04) : etape XM de la chaine 5 (bandeau des 8 macros, pages, apprentissage, de seme et annulable).
  Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.15 (2026-12-04) : etape Y de la chaine 5 (duree et motif par case, accords de 4 mesures par defaut, gate des
  accords ; ornements d'accords reportes). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.16 (2026-12-04) : etape YB de la chaine 5 (dix jeux de basse, vitesse de la batterie /4 a x4 ; reglages
  pratiques de la batterie et Ternaire cadres, a trancher). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.17 (2026-12-04) : etape Z de la chaine 5 (edition des notes dans la portee : une note des Accords glissee
  devient une note imposee, la conduite se refait autour ; annuler, liberer). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.18 (2026-12-04) : etape ZM de la chaine 5, la derniere (melodie : rondes, forme de la phrase, notes de passage,
  silences, notes liees, glide, etendue en notes). Fin de la chaine 5. Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.19 (2026-12-05) : etape AA de la chaine 6 (correctifs de l'audit du 05/12, sans changer la mise en page).
  Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.20 (2026-12-05) : etape AB2 de la chaine 6 (premiere tranche de l'interface epuree). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.21 (2026-12-05) : etape AC de la chaine 6 (la melodie chante au-dessus des accords, moteur 0.21.0). Detail dans
  `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.22 (2026-12-05) : etape AD de la chaine 6 (cadences en fin de phrase, reprises d'accord mesurees, reglage Rythme
  harmonique, moteur 0.22.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.23 (2026-12-05) : etape AE de la chaine 6 (courbe de tension, profils des parties de la forme, reglage Energie de
  cette partie, moteur 0.23.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.24 (2026-12-05) : etape AF de la chaine 6 (ornements d'accords : appoggiature, note ajoutee, anticipation, moteur
  0.24.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.25 (2026-12-05) : etape AG de la chaine 6 (ternaire de toute la piste, swing, fantomes et charley ouvert de la
  batterie, dix jeux de basse, moteur 0.25.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.26 (2026-12-05) : etape AH de la chaine 6 (grooves, accords et melodie sur les accents de la batterie ou des
  accords, moteur 0.26.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.27 (2026-12-05) : etape AI de la chaine 6 (modulation : tonalite et passage de la partie, tons voisins, pivot,
  dominante du nouveau ton, retour ; moteur 0.27.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.28 (2026-12-05) : etape AJ de la chaine 6 (critique visible : voyants, info-bulle avec niveau et source, reglage
  Critique ; outil MCP critiquer_composition ; moteur 0.28.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.29 (2026-12-05) : etape AK de la chaine 6 (messages de controle par role : courbes et ducking sur la grosse caisse,
  bouton Regler derriere Plus, l'Ecoute suit les CC 7 et 11 ; moteur 0.29.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.30 a v0.1.32 (2026-12-05 et 06) : etapes AL (batterie hors 4/4), AM (pitch bend, lettres de la forme), AN (role
  Nappe, moteur 0.32.0). Detail dans `JOURNAL-ETAPES-AA-AO.md`.
- v0.1.33 (2026-12-06) : etape AO de la chaine 6, la derniere (role Contrechant, moteur 0.33.0). Fin de la chaine 6.
- v0.1.41 (2026-12-08) : etape BF de la chaine 7 (presets : sauver, rappeler, renommer, tous les roles ou un role,
  12 presets d'usine par style). Detail en fin de fichier.
- v0.1.45 (2026-12-09) : etape CB de la chaine 8 (zoom de la partition, voix a la meme hauteur, plus de noms de notes,
  Taille en menu, roue crantee, textes plus gros, grille flottante). Detail en fin de fichier.
- v0.1.43 (2026-12-08) : etape BA4 (retour de Fx du 08/12 : plus dense, lisible de loin, sans chevauchement ; batterie
  en notation standard). Detail en fin de fichier.
- v0.1.42 (2026-12-08) : etape BG de la chaine 7 (sortie OSC vers VJ et lumiere : transport, temps, accords avec
  fonction et tension, notes par role ; Preferences ; `docs/OSC.md`). Detail en fin de fichier.
- v0.1.40 (2026-12-08) : etape BE de la chaine 7 (retouches faites dans Live : clip MIDI relu, lignes retouchees,
  accords reconnus, moteur 0.35.0). Detail en fin de fichier.
- v0.1.39 (2026-12-08) : etape BD de la chaine 7 (ouvrir et enregistrer une grille .txt et une recette .json dans
  l'application, glisser-deposer). Detail en fin de fichier.
- v0.1.38 (2026-12-08) : etape BC de la chaine 7 (application autonome : la fenetre du plugin, un chef seul, transport
  interne, sortie MIDI vers un port, Ecoute sur la carte son, export du cycle en MIDI). Detail en fin de fichier.
- v0.1.37 (2026-12-08) : etape BB de la chaine 7 (grille texte en degres : moteur 0.34.0, champ "grille" des recettes,
  `compost grille` et `--grille`, champ Grille sous la partition du chef). Detail en fin de fichier.
- v0.1.36 (2026-12-08) : etape BA3 de la chaine 7 (lignes Morceau et Parties, banque et case en panneaux flottants,
  Presets "n / N", palette toujours depliee, voix crantees en couleur, pupitre aligne). Detail en fin de fichier.
- v0.1.35 (2026-12-08) : etape BA2 de la chaine 7 (partition classique, voix par registre et en couleur, voix seule, M S,
  Clip au bout de la portee, fond Noir ou Papier). Detail en fin de fichier.
- v0.1.34 (2026-12-08) : etape BA1 de la chaine 7 (en-tete d'une ligne, Preferences, macros, mode Assigner, curseurs a
  cases, menus en colonnes). Detail en fin de fichier.
- v0.0.2 (2026-12-01) : le clip depose porte son nom (role et tonique) au lieu de "Track 0".
- v0.0.3 (2026-12-02) : retouches apres l'ecoute du 0.1 (etape A de la chaine des retours, voir le journal).
- Essaye dans Live 12.4.16 le 2026-12-01 : voir "Ce que le palier 0 a appris".

## Decisions (Fx, 2026-12-01)

La liste complete, datee et sourcee, qui fait foi : `DECISIONS.md`. Resume des decisions de depart ci-dessous ; depuis :
partition d'orchestre et pupitres (03/12), palier 4 et chaine 5 (04/12 : batterie, macros, formes, duree par case,
edition des notes, melodie phrasee), continuite des Sets non exigee (04/12), retours sur la 0.1.18 et audit (05/12 :
interface a epurer d'apres le retour de Fx du 06/12, beaute musicale d'abord, `paliers/CHAINE-6.md`).


- Forme dans Live : un chef et des pupitres, une instance par piste. Live seul pour l'instant (pas de Bitwig).
- Le moteur de theorie s'ecrit d'abord comme une bibliotheque C++ sans JUCE, ecoutee par des clips dans Live.
  Il vit dans `plugins/compost/moteur/`, pas dans `libs/` : pas de brique commune tant que le projet est personnel.
- Pas de mini-DAW ni d'editeur interne : le piano roll de Live suffit. Cible : des clips generes par piste, en
  Session ou en Arrangement, qui s'adaptent aux retouches faites a la main (conflits detectes, reparations proposees).
- Methode Droz : on garde les regles d'etat de l'art (temps reel, etat, tests, Verdict). La limite de reglages en
  facade n'est pas une contrainte de conception pour Compost. Plafond du depot porte a 8 (PR `commun:` 56).
- Trois niveaux de savoir affiches separement : prouve, convention, imaginaire personnel.
- Regles d'ecriture : separer ce qui vient de la perception (actif par defaut, debrayable) des conventions d'une
  tradition (profils nommes d'apres leur source).
- Assistant : critique deterministe + citations + Claude par MCP. Pas de modele local.
- Licence : gratuit avant tout. Retenu par Claude a la demande de Fx : moteur et recettes en MIT, donnees en CC BY
  (tables issues de sources a partage a l'identique dans des fichiers separes, avec leur notice), plugin en AGPLv3
  (JUCE gratuit). Depot sous AGPLv3 depuis le 07/12/2026 (docs/METHODE.md, 5.10).
- Styles : quatre familles (classique et savante, rock pop folk, jazz funk hip-hop, electro) et un profil
  personnalise. Mode de creation du profil personnalise a determiner : pas un entretien.
- Mode `fx-mineur-plus` confirme : mineur naturel + sensible.
- Chiffrage des accords : classique par defaut, lu dans le mode (VII = sol majeur en la mineur, I7 = do mi sol si en
  do) ; reglage d'affichage classique / moderne depuis la 0.0.3.
- Les accords sans tierce entrent dans le vocabulaire (quinte a vide, sus4, sus2, 7sus4).
- Nombre de voix elastique selon le morceau, propose par Compost avec sa raison.
- Voulu : composer hors du DAW dans un outil relie a Compost, rendu de partition complet, composition en notation.
  Cadre le 2026-12-02 dans `paliers/CADRAGE-PARTITION.md`, cinq questions a trancher par Fx.
- Mode jam : hors de Compost (projet Maraboulegue), qui pourra s'appuyer sur le meme moteur.

## Ce que le palier 0 a appris

Essai du 2026-12-01 sur le poste de Fx : Ableton Live 12.4.16, Windows, Compost 0.0.1. Constate par Fx a l'ecran et
par Claude en relisant des clips enregistres dans Live.

| Question | Reponse |
|---|---|
| Le plugin se charge, joue, se restaure avec le Set | Oui |
| La sortie MIDI apparait dans "MIDI From" | Oui : piste Compost, puis "Compost" dans la seconde liste |
| Un synthe d'une autre piste joue les notes en direct | Oui, des que la seconde liste est sur "Compost". Sur "Post FX" (le choix par defaut) : rien n'arrive, sans message |
| Precision des notes | Au plus un echantillon apres la grille (releve dans le clip enregistre, 144 BPM, 44,1 kHz, tampon de 32) |
| "Tous les roles" sur une seule piste | Les quatre roles arrivent melanges, canaux fusionnes. Deux roles sur la meme note au meme instant : Live n'en garde qu'une (3 notes de melodie perdues par mesure) |
| Chef et pupitre partagent leur etat | Oui : le pupitre joue la tonique du chef, et suit un changement de tonique a la double croche suivante |
| Glisser-deposer vers la Session | Oui : clip de 4 mesures, notes justes. Le clip s'appelait "Track 0" (corrige en 0.0.2) |

Conclusion : la forme "un chef et des pupitres, une instance par piste" tient dans Live. Une instance qui sort
plusieurs roles ne sert a rien dans Live.

Pas encore essaye : glisser-deposer vers l'Arrangement, geler ou exporter une piste pupitre seule, plus de trois
instances, beta de Live 13, reouverture du Set avec verification que le chef revoit ses pupitres.

Incident : Live a plante (violation d'acces) pendant un script de pilotage (AbletonLiveMCP) qui creait une piste MIDI
et changeait deux fois son entree vers les pistes Compost dans le meme appel. Le meme routage fait a la main, puis
par des appels separes (LiveMCP), ne plante pas. Cause non etablie ; rien n'indique Compost a ce stade. A surveiller.

Les lecons utiles a tous sont dans `docs/PIEGES.md`.

## Pieges rencontres

- `juce::MidiBuffer::addEvent` peut allouer. Le plugin ecrit dans son propre tampon, reserve dans `prepareToPlay`
  (`ensureSize`), puis le recopie dans celui de l'hote. Ne pas les echanger (`swapWith`) : on recupere alors le
  tampon de l'hote, sans reserve. Reste une alerte "temps reel" dans les tests communs : leur tampon MIDI part vide
  et grandit a la premiere note. Le wrapper VST3 de JUCE reserve le sien, donc pas d'allocation dans un vrai hote
  tant qu'un bloc reste sous environ 200 evenements.
- Date d'un evenement dans le bloc : premier echantillon a la date ou juste apres ; s'il tombe apres le bloc, il
  attend le suivant. La date absolue ne depend alors plus de la taille de bloc.

## Palier 1, journal

Deplace dans `JOURNAL-PALIER-1.md` (le 2026-12-03 : la Release reprend NOTES.md, limite de 125 000 caracteres).

## Cadrage de la partition (2026-12-02)

- `paliers/CADRAGE-PARTITION.md`, document seul, aucun code. Reprend la section "Ecrire hors du DAW" de
  `PALIER-1.md`. Recherche lue le 2026-12-02, sources dans le document.
- Recommande : la partition est une vue de la recette (le duplex passe par la recette, pas par un moteur de
  gravure) ; grille texte en degres facon RomanText ; Compost en application autonome pour l'atelier hors DAW ;
  dessin maison `droz::ui` + police SMuFL OFL au 0.x, puis Verovio (LGPL v3, bibliotheque partagee) apres un essai
  mesure, quand rythme et melodie arrivent. Pas de vue web (bug d'echelle WebView dans Live, juin 2026).
- Non verifie : taille de Verovio compile, prise en charge de son SVG par le lecteur SVG de JUCE, licence d'OSMD,
  activite de Lomse, lecture de `<numeral>` par MuseScore, desactivation de l'echelle auto dans Live 13.
- Questions pour Fx (section 7) : ou composer hors DAW, quelle ecriture texte, quoi editer d'abord, ou vit la
  partition, et comment accorder "pas d'editeur interne" (decision Produit) avec la partition en duplex.
- Relecture par un second agent (2026-12-02) : corrige la tension avec "pas d'editeur interne" (nommee, question 5),
  les phrases attribuees a Fx sans source, un exemple de grille qui ne passait pas le format, `A:` ambigu avec
  RomanText, le Standalone qui demande une PR `commun:`, le chargement d'une bibliotheque partagee non verifie,
  `<numeral>` garde avec `<words>`.

## Etapes A a K (2026-12-02 et 2026-12-03)

Deplace dans `JOURNAL-ETAPES-A-K.md` (le 2026-12-04, etape X : limite de taille de la Release).

## Etapes L a V (2026-12-03)

Deplacees dans `JOURNAL-ETAPES-L-V.md` (le 2026-12-05, etape AD : limite de la Release).

## Etapes W a ZM (2026-12-04)

Deplacees dans `JOURNAL-ETAPES-W-ZM.md` (le 2026-12-05, etape AK : limite de la Release).

## Etapes AA a AO (2026-12-05 et 06)

Deplacees dans `JOURNAL-ETAPES-AA-AO.md` (le 2026-12-08, etape BC : la Release de la 0.1.37 a echoue, limite de
125 000 caracteres).

## Etapes BA1 a BH (chaine 7, 2026-12-08)

Deplacees dans `JOURNAL-ETAPES-BA-BH.md` (le 2026-12-09, etape CA : allegement ; resumes de fin de chaine compris).
Les resumes de fin de chaine 6 sont a la fin de `JOURNAL-ETAPES-AA-AO.md`.

## Etape CB : zoom de la partition et compacite (2026-12-09, 0.1.45, chaine 8)

Retours de Fx du 09/12 (CHAINE-8.md) : R10 (zoom, priorite), P1, P3, R2, R6, R9, question 2 b (Grille), Tonalite et
Passage grises.

- Zoom (R10, `Cycle::zoomer`, `defiler`, `mouseWheelMove`) : la geometrie se fait sur une hauteur virtuelle (vue x zoom
  vertical, plafonds compris) et des cases de largeur x zoom horizontal ; `xCasesFixe` garde le debut des mesures (cles,
  armure et chiffre de mesure restent, comptes a l'interligne sans zoom) et `portees` la zone visible sous les
  chiffrages ; tout ce qui est dessine ou clique hors de la vue est coupe ou ignore (cases, prises de note, voyants,
  roles). Le panneau de la case suit (surVue). Etat : `zoom_partition_h`, `zoom_partition_v` (proprietes d'instance, hors
  presets). Le defilement n'est pas garde.
- R9 : toutes les rangees ouvertes a la meme hauteur, interligne commun (le plus petit qui fait tenir chaque voix).
  Batterie : 8,5 ecarts (9,5 avant), hampes des mains 2 (2,5), pieds 1,5 sous la ligne du bas (2).
- P3 : la bande des noms de notes ne se pose plus (`Besoin::noms` toujours faux) ; test.
- R2 : Taille = ComboBox (ids 1 a 8 ; entre deux paliers, le pourcentage en texte) ; `roue()` dessine une roue crantee
  pleine trouee (test : centre vide).
- R6 : chiffrages en body 21 gras (17), rangee 36 (30). P1 : LookCompost : menus et listes 14, libelles 14, boutons en
  capitales 12 (10, droz::ui) avec repli 11 puis 10 ; polices 11-12 -> 13 dans l'editeur, Crans en 14 (marges 5 au lieu
  de 8 pour que la ligne Parties tienne). Voix seule et pupitre : plafond d'interligne 16 (12).
- Grille (question 2 b) : `panneauGrille` (PanneauFlottant) sous le bouton, champ, aide, refus ; plus rien sur les
  chiffrages.
- Tonalite et Passage : info-bulle et intitule selon l'etat (partie principale ; partie sans changement de ton).

Mesures (a 100 %, chef, sept voix ; `etapeCB` et `etapeBA2` imprimees, `fond nu` = pixels du fond de la page sur la
capture) :

| | avant (0.1.44) | apres (0.1.45) |
|---|---|---|
| partition | 402 px | 402 px |
| hauteur des portees | inegale (batterie la plus haute, 84 a 103) | 50,3 px chacune, batterie comprise |
| interligne commun | 4,04 | 4,27 |
| ecart de la batterie | 8,0 | 5,0 (a la taille des autres voix) |
| chiffrages du haut | 17 | 21 gras |
| menus / listes | 13 | 14 |
| intitules | 11-12 | 13 |
| boutons (capitales) | 10 | 12 |
| fond nu, chef | 55,3 % | 54,8 % |
| fond nu, pupitre | 61,4 % | 60,9 % (avant le plafond de voix seule a 16) |

- Relecture par un second agent (9 points). Corriges : clics, double-clics et prises de note sous les cles ou hors de la
  vue quand on a defile ; boite d'une case plus basse que la vue ; voyants hors vue ; panneau de la case qui ne suivait
  pas le zoom ; zoom vertical qui elargissait les cles ; molette avalee sur un axe sans zoom. Laisse : "Annuler la note"
  et la retouche, a droite du zoom, mordent sur le premier chiffrage quand ils sont la (deja le cas de la retouche avant).
- Limites : le fond nu baisse peu (P1 pas fini : la place vide est surtout dans la partition et sous les reglages du
  bas, que CC doit refaire en mettant les menus sur la ligne de chaque voix) ; les sept portees a 4,27 d'interligne
  restent petites a 100 % : le zoom vertical est fait pour ca.
- Captures : avant `docs/captures-cb/avant-*` (0.1.44), apres `docs/captures-cb/` (chef et pupitre a 75, 100, 150 % ;
  zoom 156 % ; zoom defile ; grille). Tests : `etapeCB` ; BA1, BA2 (seuil de la batterie), BB (grille flottante) mis a
  jour. pluginval niveau 5 vert en local (Linux).

