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
  coup selon son tag -> sample tire selon son poids -> tirages des reglages du sample (pitch en gaussienne,
  le reste uniforme dans sa plage) -> courbe d'accents.
- Lecture : 48 voix, chaque coup = sample (pitch + enveloppe de pitch, interpolation cubique) -> filtre
  multimode (SVF) -> transient shaper -> enveloppe A / D / R -> volume x accent x velocite de la note.
- Chaine master, ordre fixe, chaque module eteignable : transient shaper -> EQ 4 bandes (CCB Rack) -> compresseur
  de bus -> OTT (multibande CCB Rack) -> saturation -> reverb (CCB Rack) -> soft clipper -> melange sec/traite
  -> volume de sortie -> limiteur (plafond reglable) -> securite (aucune valeur non finie, rien au-dessus de 0 dBFS).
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
| mix | Mix | 0 a 100 % | 100 % | du son sec des samples au son passe dans la chaine master |
| sortie | Sortie | -24 a +12 dB | 0 dB | volume de sortie, avant le limiteur |

Disposition : deux pages. Fill = grille, Generation (densite, complexite, swing, ratchets, grille, longueur...)
et tableau des sons ; Effets = chaine master, puis Mix et Sortie. La barre (Generate, Lock, DRAG...) reste sur les
deux pages.

Autres reglages (automatisables aussi) :

- Generation : `mode` (nouveau fill a chaque note / rejouer le fill courant), `verrou` (Lock), `velo_sens`
  (sensibilite a la velocite), `ratchet_max` (2, 3 ou 4), `mutation` (intensite de Mutate).
- Master (page Effets) : `ts_on ts_attaque ts_maintien`, `eq_on eq_coupe_bas eq_b1_freq eq_b1_gain eq_b2_freq eq_b2_gain
  eq_coupe_haut`, `comp_on comp_seuil comp_ratio comp_attaque comp_relache comp_gain`, `ott_on ott_mix
  ott_profondeur`, `sat_on sat_drive sat_mix`, `rev_on rev_duree rev_taille rev_mix`, `clip_on clip_drive`,
  `lim_on lim_plafond`.
- Par sample (tableau des sons, page Fill ; dans l'etat, pas automatisables) : pitch, filtre (mode, coupure, resonance), transient shaper
  (attaque, maintien), enveloppe (attaque, decay, release), enveloppe de pitch (quantite, duree), volume ;
  chacun avec une valeur de base et une plage de random. Plus tag, poids, exclusion.

## Cas limites

- Silence en entree, puis reprise du son : sans note, silence exact. Une note relance le fill du debut.
- Niveau d'entree a 0 dBFS, reglages au maximum : 48 voix pleines + saturation : le limiteur tient le plafond, la
  securite coupe a 0 dBFS, aucune valeur non finie ne sort.
- Transport arrete, boucle, saut de position, changement de tempo : le fill part sur la note, pas sur la position ;
  il garde le tempo lu au depart. Sans tempo donne par l'hote : 120 BPM, 4/4.
- Automation rapide d'un reglage : les reglages de generation servent au fill suivant ; ceux du master sont lisses.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : les samples sont reechantillonnes a la lecture. Sortie
  stereo seulement.
- Pool a l'ouverture : kit d'usine de 18 one-shots tires des boucles de yoy (3 kicks, 4 snares, 5 toms, 2 hats,
  2 cymbales, 2 percs), compiles dans le plugin (`kit/`).
  Tous les samples exclus : silence, rien ne plante.
- Note relachee : le fill continue (one-shot). Nouvelle note : les voix en cours finissent, le fill repart.

## Qualite attendue

- Repliement : saturation et soft clipper par antiderivee (ADAA), pas de surechantillonnage en 0.x.
- Charge : sous 10 % d'un coeur a 48 kHz avec 48 voix, generation comprise.
- Latence : 1,5 ms (anticipation du limiteur), annoncee.
- Neutre : modules du master eteints et mix a 0 % : les samples sortent tels quels (au volume pres).
- Rendu deterministe : meme seed, memes reglages = meme fill, au bit pres. L'export (Drag) sonne comme l'ecoute.

## Comment on verifie

- Tests automatiques (`patafill_tests`) : meme seed = meme fill, decoupe sur une boucle synthetique (coupes au bon
  endroit), rendu hors ligne (fini, non vide, sous 0 dBFS, meme rendu deux fois), tags des sons synthetises de test,
  kit d'usine lu en entier et tags retrouves a 70 % au moins.
- Ecoute : rendus WAV du kit d'usine, sec (master eteint) et traite, a densite 30 et 80 %, complexite 20 et 80 %.
  Ecouter : la grosse caisse tombe sur les temps, les toms descendent, a densite basse le fill respire.
- Dans Live : une note par mesure sur 8 mesures, en mode "nouveau fill" puis "rejouer", Lock, Drag vers l'arrangement.

## Hors perimetre

- Sorties separees par instrument (une seule sortie stereo).
- Export MIDI du fill.
- Edition fine des samples (fondus, inversion).
- Format AU, CLAP, Mac teste (VST3 Windows d'abord).

## Questions ouvertes

- SUPPOSE : prenom du responsable = yoy (suite CCB, Ableton sous Windows).
- DECIDE (yoy, 2026-12-08) : habillage Patafora (fond bleu nuit etoile, titre or Cinzel Decorative, Federo, spirale
  cyan), exception a `droz::ui` assumee. Le Verdict le signale en alerte ; a regler avant la 1.0.0 (exception admise
  dans la regle commune, ou theme commun).
- SUPPOSE : limite du pool = 64 sons et 60 s d'audio au total, 30 s par fichier (l'etat du projet reste sous ~15 Mo).
- SUPPOSE : decay de l'enveloppe = duree avant la chute (release), pas une pente vers un sustain.
- SUPPOSE : le swing s'applique a la lecture (automatisable), pas a la generation ; rien en triolet.
- SUPPOSE : la seed tapee retrouve le fill genere ; une mutation garde sa propre seed derivee.
