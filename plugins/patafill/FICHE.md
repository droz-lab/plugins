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
- Lecture : 48 voix, chaque coup = sample (bords et fondus du son, Pitch du kit + pitch du son + courbe de pitch du fill,
  interpolation cubique) -> coupe-bas puis coupe-haut (SVF 12 dB/oct) -> enveloppe A / D / R avec niveau de
  maintien (0 = forme pointue) -> tightness du pas (transient shaping par coup) -> Haas du coup (un canal retarde
  de 0 a 20 ms : Haas du son + courbe de Haas du pas) -> volume x accent (la velocite de la note est ignoree). Un coup a ratchets a
  une valeur de pitch, de tightness et de Haas par repetition.
- Pitch du kit (page Fill) : transpose tous les samples a la source, comme un sampler (plus aigu = plus court),
  -12 a +12 demi-tons entiers, Shift = reglage fin au centieme. Pris a chaque nouveau coup.
- Gate (allume par defaut) : quand la note MIDI est relachee (toutes les notes), le fill s'arrete et les sons en cours
  s'eteignent en 5 ms. Eteint : le fill va au bout (ancien comportement).
- Mono (page Pool, eteint par defaut) : un coup coupe le son precedent (aucun chevauchement entre one-shots, les basses
  de deux kicks ne s'empilent pas) ; le son coupe s'eteint en fondu (3 ms, jusqu'a 12 ms s'il lui reste de la basse).
- Edition pendant la lecture : tout changement du break (coups, courbes) s'entend tout de suite, la ou en est la
  tete de lecture, sans attendre la note suivante.
- Les types coches en haut du pool decident aussi des sons que la generation peut tirer (seulement les toms si
  seul Tom est coche). Les tranches d'une boucle importee qui se ressemblent a plus de 95 % ne sont gardees qu'une fois.
- Quatre courbes par pas de grille sur le break, toutes en marches (une valeur plate par pas ou sous-pas de ratchet,
  les points sur les bords des pas) : accents (0 a 100 %), pitch (-12 a +12 demi-tons, plus fine autour
  de 0), tightness (haut = coups epais, bas = coups serres, milieu = neutre), Haas (en marches, -20 a +20 ms :
  en haut la droite est retardee, en bas la gauche). Pitch, tightness et Haas sont plates a 0 au depart ; un de par
  courbe la tire au hasard (seme) ; trois options de Generation laissent la generation les tirer elle-meme.
- Un coup par pas au plus : ni la generation ni l'edition ne posent deux coups au meme instant.
- Le pad densite / complexite agit tout de suite sur le break : le fill est regenere avec la meme seed, chaque case
  garde ses propres tirages, donc monter la densite ajoute des coups sans changer ceux qui sont deja la. Les courbes
  retouchees a la main sont gardees. Avec une selection sur le break, le pad ne change que la plage selectionnee.
- Chaine master : gain d'entree -> modules dans l'ordre choisi (deplacables a la souris, ordre de depart
  ci-dessous), chacun eteignable -> volume de sortie -> limiteur. Ordre de depart : transient shaper -> EQ 4 bandes (CCB Rack) -> compresseur
  de bus (genou, sans limites VCA) -> OTT (multibande CCB Rack, memes reglages) -> saturation -> reverb (CCB Rack,
  pre-delai, largeur, amortissement) -> tilt (EQ en bascule autour de 800 Hz, comme dans CCB Rack) -> effet Haas (retard gauche ou droite) -> clipper (entree, seuil, genou de
  hard a soft, ADAA) -> volume de sortie -> limiteur (seuil = gain avant, plafond) -> securite (aucune valeur non finie, rien au-dessus de 0 dBFS).
- Sortie stereo. Latence annoncee : celle du limiteur (1,5 ms d'anticipation), toujours la meme.
- Cale au tempo et a la signature de l'hote, lus a chaque bloc. Le fill garde le tempo du moment ou il part.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| densite | Densite | 0 a 100 % | 50 % | de quelques coups aeres a un roulement plein |
| complexite | Complexite | 0 a 100 % | 40 % | d'une phrase simple (caisse, toms) a des syncopes, ghost notes, ratchets et sons qui changent |
| swing | Swing | 0 a 100 % | 0 % | les contretemps de la grille reculent, le fill balance |
| grille | Grille | 1/8, 1/16, 1/32, 1/8T, 1/16T, Mix, Mix T | 1/16 | la subdivision des coups ; Mix melange des subdivisions binaires, Mix T des ternaires |
| longueur | Longueur | 1 temps, 2 temps, 1 mesure, 2 mesures, 4 mesures | 1 mesure | la duree du fill (4 mesures : boucles melodiques) |
| pitch_kit | Pitch | -12 a +12 demi-tons | 0 | tout le kit monte ou descend ensemble, naturellement (a la source) |
| ratchet_prob | Ratchets | 0 a 100 % | 15 % | des coups doubles, triples ou quadruples tres serres apparaissent |
| sortie | Sortie | -24 a +12 dB | 0 dB | volume de sortie, avant le limiteur |

Disposition : trois pages, dans l'ordre Fill, Pool, FX, onglets a gauche entre le logo Droz et le titre (Fill ecrit
dans la police du titre, en gras) ; la barre (Generate, Lock, seed...) reste sur toutes. En haut a droite, symetrique
des onglets : gestionnaire de presets (fleches precedent / suivant, nom du preset, de = preset au hasard,
disquette = enregistrer d'un clic, puis le bouton ? de la visite ; clic sur le nom = menu en dossiers : presets
d'usine par categorie Drum Fill, Perc Loop, Top Drum, puis ceux de l'utilisateur avec ses sous-dossiers ;
Enregistrer, Nouveau dossier, Ouvrir un fichier, Ouvrir le dossier). La disquette ecrase le preset de
l'utilisateur en cours ; Init ou un preset d'usine ne sont jamais ecrases : elle demande un nom. Un preset rappelle tout : sons du pool,
break, generation, FX (fichier .patafill, dossier Droz/Patafill/Presets des donnees de l'utilisateur).
Fenetre redimensionnable en gardant ses proportions. En-tete : spirale et logo Droz (charte, sans l'orange), titre
PATAFILL et spirale qui pulsent a chaque coup selon sa velocite. Etoiles du fond bien visibles. Le mot "genou" n'apparait pas : Knee. Polices : Cinzel Decorative pour le titre, Federo pour les grands boutons et titres de panneaux, polices
de la charte Droz (Lexend Exa, Hanken Grotesk) pour tout le reste. GENERATE est le bouton star (halo or qui respire).
Animations (interrupteur dans la barre d'outils, allumees par defaut) : confettis aux couleurs des lanes a chaque coup,
lances depuis le titre vers les cotes, derriere l'interface (onde, pastilles, menus, modules), ceux qui tombent
s'eteignent vite ; Random des FX a le meme habillage que GENERATE (etincelle, onde de choc) ; au clic sur GENERATE, onde de choc,
poussiere d'or et balayage lumineux du nouveau break ; sur le break, la pastille jouee fait un « pop » et l'onde
s'allume derriere la tete de lecture.

- Pool : en haut, une case par type de son (Kick, Snare, Tom, Hat, Perc, Glitch, Misc : afficher / masquer et
  retirer de la generation ; Ctrl, Shift ou Alt + clic = ce type seul), l'interrupteur Mono, le temoin Fade All (une fausse forme
  d'onde avec ses deux poignees de fondu : les glisser donne le meme fondu d'entree / de sortie a tous les sons ;
  contre les clics des tranches melodiques) et l'explorateur du kit d'usine (ecouter et rajouter un son d'usine, par categorie ; Shift+clic
  selectionne une suite, Ctrl+clic un de plus, « Ajouter » les met tous). Une carte se glisse dans l'arrangement
  (fichier WAV du son). Editeur de coupes : la sensibilite montre les coupes en direct. Une carte par son (forme d'onde reelle, ecoute au clic, tag, type, poids en barre, Exclu, supprimer,
  editeur de coupes pour les boucles). Pastille cyan = son joue par le fill courant. Sur la forme d'onde : glisser
  le bord gauche ou droit recadre le son, glisser les petites poignees du haut regle les fondus d'entree et de
  sortie. Poids par defaut 50 % : monter un son prefere au-dessus sans baisser les autres.
- Fill : le break en forme d'onde (rendu reel, chaine master comprise, mis a jour a chaque reglage), bouton
  BOUNCE . DRAG dedans ; panneau Generation (pad XY densite/complexite, arcs ratchets / mutation, rail
  du swing, potard Pitch du kit, menus deroulants grille / longueur / ratchet max / sons max ; fleches dorees discretes
  sur le pad : vers la droite densite, vers le haut complexite) ; lanes des sons du fill
  seulement (8 au plus).
  Edition du break a la main : glisser un coup = le deplacer (cale sur la grille), le lacher sur un autre = les
  intervertir, Ctrl + glisser = le copier en ecrasant le coup d'arrivee (Ctrl peut etre presse en cours de geste,
  un « + » s'affiche), Ctrl + D = copier le coup choisi sur le pas suivant (en ecrasant), glisser vers le haut / le
  bas = nombre de ratchets (1 a 4), Alt + glisser = velocite, Shift+clic = ratchet +1, double-clic = retirer /
  ajouter, clic droit = menu (son, ratchet, ghost, ecouter, retirer), Suppr = retirer.
  Selection au rectangle (glisser dans le vide), comme dans l'explorateur de fichiers : Suppr l'efface, Ctrl + D la
  duplique juste apres, Ctrl + C / Ctrl + V la copie et la colle au pas sous la souris (en ecrasant) ; tant qu'une
  selection existe, GENERATE (bleu clair qui vacille) et Mutate ne regenerent que la plage selectionnee.
  Les copies (Ctrl + C / V, Ctrl + D) emportent aussi les valeurs des courbes des pas copies.
  Sous la forme d'onde : courbes accents, pitch, tightness et Haas, chacune avec son de (seulement les pas
  selectionnes s'il y a une selection) et son bouton reset (pitch, tightness, Haas a 0, accents a 80 %) ; un pas
  a ratchet se divise en un sous-pas par repetition sur les quatre courbes, accents compris ; Alt + glisser = remise a
  0 des pas survoles, Shift = reglage fin.
  Lanes : fleches gauche / droite = autre son du meme tag, de = autre son du pool, jamais un son deja dans le
  fill, et seulement un son que Generate peut tirer (type coche dans le pool, non exclu, poids > 0) ; Suppr sur la lane choisie = retirer ce son du fill (tous ses coups) ; glisser sa forme d'onde depose le son
  en WAV dans l'arrangement ;
  glisser une lane (sa pastille de couleur) dans le break pose un coup de ce son ; sous les lanes, un « + » par
  categorie (kick, snare, tom, hat, perc...) ajoute au fill un son de ce type, pose sur le premier pas libre.
- FX : un ecran graphique par module (poignees a glisser, molette = 3e reglage, double-clic = defaut), facon
  CCB Rack (molette sur une cloche de l'EQ : son Q, quatre fois plus vite qu'avant) ; on deplace un module en glissant sa poignee (a droite de son titre) : le module suit la souris.
  Boutons Random et Reset et potard Chaos en haut de la colonne de sortie. A droite, gain d'entree puis fader de sortie vertical
  avec le niveau dedans. Saturation : niveau d'entree et de sortie dans son ecran.

Autres reglages (automatisables aussi) :

- Lecture : `gate` (allume), `mono` (eteint).

- Generation : `mode` (rejouer le fill courant, par defaut / nouveau fill a chaque note), `verrou` (Lock),
  `velo_sens` (garde pour les anciens projets, sans effet : la velocite est ignoree), `ratchet_max` (2, 3 ou 4, menu),
  `sons_max` (1 a 8, menu, 8 : combien de sons differents un fill peut prendre dans le pool), `mutation` (intensite de Mutate), `gen_pitch`
  `gen_serre` `gen_haas` (la generation tire aussi la courbe de pitch / tightness / Haas ; eteints par defaut).
- Master (page FX) : `entree` (gain avant toute la chaine, -24 a +24 dB, 0 dB), `ts_on ts_attaque ts_maintien`, `eq_on eq_coupe_bas eq_pente_bas eq_b1_freq eq_b1_gain
  eq_b1_q eq_b2_freq eq_b2_gain eq_b2_q eq_coupe_haut eq_pente_haut`, `comp_on comp_seuil comp_ratio comp_attaque
  comp_relache comp_gain comp_genou`, `ott_on ott_mix ott_profondeur ott_temps ott_entree ott_sortie`,
  `sat_on sat_drive sat_mix`, `rev_on rev_duree rev_taille rev_mix rev_predelai rev_largeur rev_amorti`,
  `haas_on haas_retard`, `pitch_on pitch_freq pitch_mix pitch_mode pitch_demi` (frequency shifter retire,
  gardes pour les anciens projets, sans effet), `tilt_on tilt_pente` (-6 a +6 dB,
  0 dB), `chaos` (0 a 100 %, 40 %),
  `clip_on clip_entree clip_seuil clip_genou`, `lim_on lim_seuil lim_plafond`. Tous les
  modules sont allumes au depart mais neutres : reverb mix 0, saturation drive 0 dB et mix 50 %, compresseur ratio
  1:1, OTT amount 0, Haas 0 ms, clipper seuil 0 dB. Reverb : 0,2 a 1 s (inutile au-dela pour un fill). Le Mix global
  et le choix soft / hard du clipper sont retires (le genou le remplace). Ordre des modules : dans l'etat.
  Random : tire les effets autour de leur etat initial (gaussienne dont la largeur suit Chaos), sans jamais toucher
  au limiteur, au clipper, a l'EQ ni au tilt. Transient : large. Haas : un peu. Reverb : mix 20 % au plus, taille
  50 % au plus, duree 0,5 s au plus. Saturation : drive libre, mix 50 %. OTT : amount, style (sur toute sa
  course) et time larges. Compresseur : seuil jamais sous -15 dB, attaque, relache, un peu de genou. Reset : toute la page FX
  revient a l'etat initial (ordre des modules compris).
- Par sample (lanes, page Fill ; dans l'etat, pas automatisables) : pitch, Haas (-20 a +20 ms : envoie le son
  d'un cote), filtre graphique (coupe-bas, coupe-haut), enveloppe (attaque, decay, niveau de maintien, release),
  volume ; chacun avec une valeur de base et une plage de random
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
- Pool a l'ouverture : kit d'usine de one-shots de yoy (sa propre banque : kicks, snares dont 6 industrielles
  raccourcies, toms, hats, percs, glitch ; plus de categorie cymbale : l'analyse range ces sons en hat), compiles dans le plugin (`kit/`, detail dans kit/LISEZMOI.md).
  Le pool accepte 128 sons et 120 s d'audio (30 s par fichier) ; le kit y tient en entier.
- Tag Misc : un son importe qui ne sonne pas comme une batterie (tonal et tenu : note, nappe, accord) ; l'analyse
  le propose, on peut aussi le choisir a la main ; dans le fill il joue le role d'une percussion. Le kit
  d'usine n'en a pas.
- Tag Glitch (choisi a la main, jamais propose par l'analyse) : absent des fills a complexite 0, de plus en plus
  present quand elle monte.
  Tous les samples exclus : silence, rien ne plante.
- Note relachee : Gate allume, le fill s'arrete (fondu de 5 ms) ; Gate eteint, il continue. Nouvelle note : les voix en
  cours finissent (en Mono, elles sont coupees en fondu), le fill repart.
- Fill de 4 mesures : 32 noires au plus (4 mesures de 8/4), 384 coups, 256 pas de courbe.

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

- DECIDE (yoy, 2026-12-09) : vague 5 : Misc joue le role d'une percussion ; presets d'usine de yoy ranges en
  categories Drum Fill, Top Drum, Perc Loop ; l'utilisateur fait ses dossiers dans le browser ; « 1m » = une
  mesure, « 2t » = deux temps.
- SUPPOSE : la disquette ecrase sans question un preset de l'utilisateur ; sur Init ou un preset d'usine, elle
  demande un nom (Enregistrer sous).
- SUPPOSE : Hat loop 2t va dans Top Drum (charleston), Drum Fill snare 2t dans Drum Fill.
- SUPPOSE : le de des accents donne aussi une force a chaque repetition d'un ratchet (crescendo, decrescendo ou
  hasard) ; un ancien fill garde des repetitions qui suivent leur pas.

- DECIDE (yoy, 2026-12-09) : vague 4 : Pitch du kit par demi-tons entiers (Shift = fin) ; un preset rappelle aussi les
  sons du pool ; frequency shifter retire ; tilt hors de Random ; Gate par defaut.
- SUPPOSE : Gate suit toutes les notes : le fill s'arrete quand plus aucune note n'est tenue. L'ecoute (bouton
  Ecouter) et le bounce ne sont pas concernes.
- SUPPOSE : Fade All regle des fondus en ms (entree 0 a 50 ms, sortie 0 a 200 ms), appliques a tous les sons au
  lacher de la poignee ; un son plus court que ses fondus les garde a la moitie de sa duree.
- SUPPOSE : Mono est un parametre (automatisable, garde dans le projet et les presets), pas un reglage du pool.
- SUPPOSE : presets d'usine compiles dans le plugin depuis `presets/` (yoy les fait avec le kit d'usine) ; en
  attendant, le menu propose « Init » (tout au depart, kit d'usine).

- DECIDE (yoy, 2026-12-09) : vague 3 : Hat 1, Crash final et Perc 2 deviennent des snares ; Hat live 6 (doublon de
  Hat live 5) retire ; Suppr sur une lane retire le son du fill seulement ; Ctrl+V colle au pas sous la souris ;
  velocite de la note ignoree ; pitch shifter retire.
- SUPPOSE : generation locale = un fill complet tire avec une nouvelle seed, dont on ne garde que les coups de la
  plage selectionnee (le reste du break ne bouge pas) ; Mutate local pareil a partir de la mutation du fill.
- SUPPOSE : tranches "semblables a 95 %" = meme forme d'enveloppe et meme spectre (correlation des deux) ; on garde
  la premiere.
- SUPPOSE : prenom du responsable = yoy (suite CCB, Ableton sous Windows).
- DECIDE (yoy, 2026-12-08) : habillage Patafora (fond bleu nuit etoile, titre or Cinzel Decorative, Federo, spirale
  cyan), exception a `droz::ui` assumee. Le Verdict le signale en alerte ; a regler avant la 1.0.0 (exception admise
  dans la regle commune, ou theme commun).
- DECIDE (yoy, 2026-12-08) : pool a 128 sons et 120 s d'audio au total, 30 s par fichier ; a redescendre si l'etat
  du projet devient trop lourd.
- SUPPOSE : decay de l'enveloppe = duree avant la chute (release), pas une pente vers un sustain.
- SUPPOSE : le swing s'applique a la lecture (automatisable), pas a la generation ; rien en triolet.
- SUPPOSE : 8 sons au plus par fill (demande yoy : "pas plus de 6 ou 8").
- DECIDE (yoy) : ratchets = Shift+clic (+1, de 1 a 4 en boucle) ou glisser le coup vers le haut / le bas (un cran
  tous les 24 pixels environ) ; velocite = Alt + glisser ; Ctrl/Cmd+glisser copie, Ctrl + D copie a cote.
- DECIDE (yoy, 2026-12-09) : Ctrl + D, Ctrl + glisser et Ctrl + V ecrasent ce qui est deja la.
- SUPPOSE : le « + » des lanes : choisir une categorie tire un son de ce type (selon les poids) qui n'est pas deja
  dans le fill ; un sous-menu permet aussi de choisir le son par son nom. Le coup se pose sur le premier pas libre.
  Rien si le fill a deja Sons max sons.
- SUPPOSE : Haas par coup = un canal du coup demarre plus tard (aucune ligne a retard) ; Haas du son et du pas
  s'additionnent, bornes a 20 ms.
- SUPPOSE : tightness inversee a l'affichage seulement (haut = epais) : les fills deja enregistres sonnent pareil.
- SUPPOSE : Tilt place apres la reverb ; les anciens projets le recoivent juste avant le limiteur.
- SUPPOSE : Random touche aussi un peu le ratio du compresseur (1:1 a 3:1), sinon attaque, relache et genou
  n'auraient aucun effet ; avec le seuil au-dessus de -15 dB, ca reste doux.
- SUPPOSE : interrupteur Animations garde dans l'etat du plugin (pas un parametre automatisable).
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
