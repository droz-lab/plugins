# Fiche : Patafill

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

## Intention

Un generateur de breaks de batterie qui sonne "batteur", pas "hasard" : une note MIDI declenche un fill
cale au tempo de Live, joue a partir d'un pool de samples que l'on glisse dans le plugin (one-shots ou
boucles decoupees). Sert en compo et en arrangement : trouver vite un fill, le figer, le retoucher, puis le
glisser en WAV dans l'arrangement.

## References d'ecoute

- Un batteur acoustique qui finit sa phrase (toms qui descendent, caisse qui monte, crash au bout) : on en prend
  la logique des roles (grosse caisse sur les temps forts, caisse et toms au coeur, charleston en remplissage).
- XLN XO / Atlas (generation a partir d'un pool trie) : on prend le tri automatique par type de son. On ne prend
  pas la carte 2D des sons.
- Les fills a ratchets de la drill et de la jungle : on prend les roulements tres serres sur un pas.

## Signal

- Entree : MIDI seulement (n'importe quelle note, a l'echantillon pres). Pas d'entree audio.
- Generation (hors fil audio, ou dans le fil audio sans allocation en mode "nouveau fill a chaque note") :
  seed -> cellules de la grille ponderees (temps forts, progression vers la fin, complexite) -> role de chaque
  sons retenus pour ce fill (8 au plus : un par role, puis des extras selon les poids) -> role de chaque
  coup selon son tag -> sample tire selon son poids -> tirages des reglages du sample (pitch en gaussienne,
  le reste uniforme dans sa plage) -> courbe d'accents.
- Lecture : 48 voix, chaque coup = sample (bords et fondus du son, pitch du son + courbe de pitch du fill,
  interpolation cubique) -> coupe-bas puis coupe-haut (SVF 12 dB/oct) -> enveloppe A / D / R -> tightness du pas
  (transient shaping par coup) -> volume x accent x velocite de la note. Un coup a ratchets a une valeur de pitch et
  de tightness par repetition.
- Trois courbes par pas de grille sur le break : accents (0 a 100 %), pitch (-12 a +12 demi-tons, plus fine autour
  de 0), tightness (-100 a +100 %, 0 = neutre). Pitch et tightness sont plates a 0 au depart ; un de par courbe la
  tire au hasard (seme).
- Le pad densite / complexite agit tout de suite sur le break : le fill est regenere avec la meme seed, chaque case
  garde ses propres tirages, donc monter la densite ajoute des coups sans changer ceux qui sont deja la. Les courbes
  retouchees a la main sont gardees.
- Chaine master : gain d'entree -> modules dans l'ordre choisi (deplacables a la souris, ordre de depart
  ci-dessous), chacun eteignable -> volume de sortie -> limiteur. Ordre de depart : transient shaper -> EQ 4 bandes (CCB Rack) -> compresseur
  de bus (genou, sans limites VCA) -> OTT (multibande CCB Rack, memes reglages) -> saturation -> reverb (CCB Rack,
  pre-delai, largeur, amortissement) -> effet Haas (retard gauche ou droite) -> clipper (entree, seuil, genou de
  hard a soft, ADAA) -> volume de sortie -> limiteur (seuil = gain avant, plafond) -> securite (aucune valeur non finie, rien au-dessus de 0 dBFS).
- Sortie stereo. Latence annoncee : celle du limiteur (1,5 ms d'anticipation), toujours la meme.
- Cale au tempo et a la signature de l'hote, lus a chaque bloc. Le fill garde le tempo du moment ou il part.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| densite | Densite | 0 a 100 % | 50 % | de quelques coups aeres a un roulement plein |
| complexite | Complexite | 0 a 100 % | 40 % | d'une phrase simple (caisse, toms) a des syncopes, ghost notes, ratchets et sons qui changent |
| swing | Swing | 0 a 100 % | 0 % | les contretemps de la grille reculent, le fill balance |
| grille | Grille | 1/8, 1/16, 1/32, 1/8T, 1/16T, mixte | 1/16 | la subdivision des coups ; mixte melange plusieurs subdivisions dans un fill |
| longueur | Longueur | 1 temps, 2 temps, 1 mesure, 2 mesures | 1 mesure | la duree du fill |
| ratchet_prob | Ratchets | 0 a 100 % | 15 % | des coups doubles, triples ou quadruples tres serres apparaissent |
| sons_max | Sons max | 2 a 8 | 8 | combien de sons differents un fill peut prendre dans le pool |
| sortie | Sortie | -24 a +12 dB | 0 dB | volume de sortie, avant le limiteur |

Disposition : trois pages, la barre (Generate, Lock, seed...) reste sur toutes.

- Pool : une carte par son (forme d'onde reelle, ecoute au clic, tag, type, poids en barre, Exclu, supprimer,
  editeur de coupes pour les boucles). Pastille cyan = son joue par le fill courant. Sur la forme d'onde : glisser
  le bord gauche ou droit recadre le son, glisser les petites poignees du haut regle les fondus d'entree et de
  sortie. Poids par defaut 50 % : monter un son prefere au-dessus sans baisser les autres.
- Fill : le break en forme d'onde (rendu reel, chaine master comprise, mis a jour a chaque reglage), bouton
  BOUNCE . DRAG dedans ; panneau Generation (pad XY densite/complexite, arcs ratchets / velocite / mutation, rail
  du swing, segments grille / longueur / ratchet max) ; lanes des sons du fill seulement (8 au plus).
  Edition du break a la main : glisser un coup = le deplacer (cale sur la grille), le lacher sur un autre = les
  intervertir, Ctrl + glisser = le copier, glisser vertical ou Alt = velocite, Shift+clic = ratchet +1, Ctrl+clic
  = ratchet -1, double-clic = retirer / ajouter, clic droit = menu (son, ratchet, ghost, ecouter, retirer).
  Sous la forme d'onde : courbes accents, pitch et tightness, chacune avec son de.
  Lanes : fleches gauche / droite = autre son du meme tag, de = autre son au hasard dans le pool ; glisser une
  lane (sa pastille de couleur) dans le break pose un coup de ce son.
- Effets : un ecran graphique par module (poignees a glisser, molette = 3e reglage, double-clic = defaut), facon
  CCB Rack ; on deplace un module en glissant sa poignee (a droite de son titre). A droite, gain d'entree puis fader de sortie vertical
  avec le niveau dedans. Saturation : niveau d'entree et de sortie dans son ecran.

Autres reglages (automatisables aussi) :

- Generation : `mode` (rejouer le fill courant, par defaut / nouveau fill a chaque note), `verrou` (Lock), `velo_sens`
  (sensibilite a la velocite), `ratchet_max` (2, 3 ou 4), `mutation` (intensite de Mutate).
- Master (page Effets) : `entree` (gain avant toute la chaine, -24 a +24 dB, 0 dB), `ts_on ts_attaque ts_maintien`, `eq_on eq_coupe_bas eq_pente_bas eq_b1_freq eq_b1_gain
  eq_b1_q eq_b2_freq eq_b2_gain eq_b2_q eq_coupe_haut eq_pente_haut`, `comp_on comp_seuil comp_ratio comp_attaque
  comp_relache comp_gain comp_genou`, `ott_on ott_mix ott_profondeur ott_temps ott_entree ott_sortie`,
  `sat_on sat_drive sat_mix`, `rev_on rev_duree rev_taille rev_mix rev_predelai rev_largeur rev_amorti`,
  `haas_on haas_retard`, `clip_on clip_entree clip_seuil clip_genou`, `lim_on lim_seuil lim_plafond`. Tous les
  modules sont allumes au depart mais neutres : reverb mix 0, saturation drive 0 dB et mix 50 %, compresseur ratio
  1:1, OTT amount 0, Haas 0 ms, clipper seuil 0 dB. Reverb : 0,2 a 1 s (inutile au-dela pour un fill). Le Mix global
  et le choix soft / hard du clipper sont retires (le genou le remplace). Ordre des modules : dans l'etat.
- Par sample (lanes, page Fill ; dans l'etat, pas automatisables) : pitch, filtre graphique (coupe-bas,
  coupe-haut), enveloppe (attaque, decay, release), volume ; chacun avec une valeur de base et une plage de random
  (clic droit glisse ou Alt). Plus tag, poids, exclusion. Plus de transient shaper ni d'enveloppe de pitch par son.

## Cas limites

- Silence en entree, puis reprise du son : sans note, silence exact. Une note relance le fill du debut.
- Niveau d'entree a 0 dBFS, reglages au maximum : 48 voix pleines + saturation : le limiteur tient le plafond, la
  securite coupe a 0 dBFS, aucune valeur non finie ne sort.
- Transport arrete, boucle, saut de position, changement de tempo : le fill part sur la note, pas sur la position ;
  il garde le tempo lu au depart. Sans tempo donne par l'hote : 120 BPM, 4/4.
- Automation rapide d'un reglage : les reglages de generation servent au fill suivant ; ceux du master sont lisses.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : les samples sont reechantillonnes a la lecture. Sortie
  stereo seulement.
- Pool a l'ouverture : kit d'usine de 40 one-shots de yoy, tires de ses boucles et glitch fills ou faits un par un
  (4 kicks, 11 snares dont 6 industrielles, 8 toms, 3 hats, 2 cymbales, 2 percs, 10 glitch), 12 s d'audio,
  compiles dans le plugin (`kit/`). Il prend 40 des 64 places du pool.
- Tag Glitch (choisi a la main, jamais propose par l'analyse) : absent des fills a complexite 0, de plus en plus
  present quand elle monte.
  Tous les samples exclus : silence, rien ne plante.
- Note relachee : le fill continue (one-shot). Nouvelle note : les voix en cours finissent, le fill repart.

## Qualite attendue

- Repliement : saturation et soft clipper par antiderivee (ADAA), pas de surechantillonnage en 0.x.
- Charge : sous 10 % d'un coeur a 48 kHz avec 48 voix, generation comprise.
- Latence : 1,5 ms (anticipation du limiteur), annoncee.
- Neutre : modules du master eteints : les samples sortent tels quels (au volume pres).
- Rendu deterministe : meme seed, memes reglages = meme fill, au bit pres. L'export (BOUNCE . DRAG) sonne comme l'ecoute.

## Comment on verifie

- Tests automatiques (`patafill_tests`) : meme seed = meme fill, decoupe sur une boucle synthetique (coupes au bon
  endroit), rendu hors ligne (fini, non vide, sous 0 dBFS, meme rendu deux fois), tags des sons synthetises de test,
  kit d'usine lu en entier et tags retrouves a 70 % au moins.
- Ecoute : rendus WAV du kit d'usine, sec (master eteint) et traite, a densite 30 et 80 %, complexite 20 et 80 %.
  Ecouter : la grosse caisse tombe sur les temps, les toms descendent, a densite basse le fill respire.
- Dans Live : une note par mesure sur 8 mesures, en mode "nouveau fill" puis "rejouer", Lock, BOUNCE . DRAG vers
  l'arrangement, edition du break a la souris.

## Hors perimetre

- Sorties separees par instrument (une seule sortie stereo).
- Export MIDI du fill.
- Edition fine des samples au-dela des bords et des fondus (inversion, gain par region).
- Bibliotheque de sons perso hors du plugin (abandonnee, yoy 2026-12-08).
- Format AU, CLAP, Mac teste (VST3 Windows d'abord).

## Questions ouvertes

- SUPPOSE : prenom du responsable = yoy (suite CCB, Ableton sous Windows).
- DECIDE (yoy, 2026-12-08) : habillage Patafora (fond bleu nuit etoile, titre or Cinzel Decorative, Federo, spirale
  cyan), exception a `droz::ui` assumee. Le Verdict le signale en alerte ; a regler avant la 1.0.0 (exception admise
  dans la regle commune, ou theme commun).
- SUPPOSE : limite du pool = 64 sons et 60 s d'audio au total, 30 s par fichier (l'etat du projet reste sous ~15 Mo).
- SUPPOSE : decay de l'enveloppe = duree avant la chute (release), pas une pente vers un sustain.
- SUPPOSE : le swing s'applique a la lecture (automatisable), pas a la generation ; rien en triolet.
- SUPPOSE : 8 sons au plus par fill (demande yoy : "pas plus de 6 ou 8").
- SUPPOSE : raccourcis de ratchet = Shift+clic (+1) et Ctrl/Cmd+clic sans glisser (-1), de 1 a 4 en boucle ;
  Ctrl/Cmd+glisser copie le coup.
- SUPPOSE : le pad (et Sons max) regenere depuis la seed du fill : un fill mute ou edite a la main repart de sa
  seed ; les courbes sont gardees si la grille n'a pas change. Pas d'entree d'historique par mouvement.
- SUPPOSE : bords a glisser seulement pour un one-shot (une tranche se regle dans l'editeur de coupes de sa
  boucle) ; fondus pour tous les sons sauf une boucle entiere. Double-clic : remise a zero.
- SUPPOSE : courbe de pitch par pas, valeurs en demi-tons entiers (Shift = au dixieme pres) ; elle s'ajoute au
  pitch du son. Tightness : positif = attaque plus forte et queue plus courte, negatif = attaque adoucie et queue
  remontee (jusqu'a +8 dB).
- SUPPOSE : effet Haas = un seul reglage, -20 a +20 ms (negatif : la gauche est retardee, positif : la droite).
- SUPPOSE : le limiteur reste toujours le dernier module ; le gain d'entree toujours le premier.
- SUPPOSE : la seed tapee retrouve le fill genere ; une mutation garde sa propre seed derivee.
