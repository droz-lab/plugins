# Fiche : Droz Snare

<!--
Responsable : yoy. Fiche ecrite par l'assistant a partir du cahier des charges de yoy (15/12/2026), qui vaut
confirmation de l'idee. Ce qui n'y etait pas precise est note "SUPPOSE" en bas.
-->

## Intention

Un instrument qui fabrique des snares de trois facons dans la meme fenetre : bout a bout (l'attaque d'un sample, le
corps d'un autre, la queue d'un troisieme, relies par des fondus croises), superposees (des snares entieres empilees,
taillees par fondus et enveloppes), ou les deux a la fois. Un layer SYNTH (sinus a courbe de pitch) donne les corps
claquants. Pour la compo et le sound design dans Ableton ; c'est aussi la brique du futur module snare du Drum
Sequencer, donc moteur, chaine master et interface sont separes.

## References d'ecoute

- Kick 3 (Sonic Academy) : on prend l'edition des enveloppes (points, courbure, zoom, snap), les layers toujours
  visibles en bas, le layer Sub (sinus, harmoniques, phase). On ne prend ni son apparence, ni ses sons.
- Chop Suey (Dawesome) : on prend l'assemblage attaque / corps / queue relie par des fondus. Pas son apparence.
- Ableton Live : le geste Ctrl + Maj + glisser qui fait defiler le contenu d'un clip sans bouger le clip.

## Signal

- Entree : MIDI seulement (n'importe quelle note, n'importe quel canal), pas d'entree audio. Sortie stereo.
- Note -> coup one-shot a l'echantillon pres -> 7 layers (S1 a S6 : un sample chacun ; SYNTH : sinus + 4 harmoniques).
- Par layer sample : lecture alignee sur le transitoire + defilement + decalage + alignement de phase, pitch (bouton,
  enveloppe sur +/- 24 demi-tons, keytrack, variation), enveloppe de volume, fondus d'entree et de sortie a courbe
  reglable (`l1_cin`, `l1_cout`), filtre un bouton (passe-bas a gauche, passe-haut a droite, transparent au centre) +
  enveloppe de filtre, saturation, polarite, pan, volume. SYNTH : mono, au centre (pas de pan), coupe (M) au depart.
- Hors Parts, un sample part toujours du debut du coup (colle a gauche) : raccourcir son debut le rogne, sans le
  decaler. Le decalage d'un layer ne joue qu'en Parts (et pour SYNTH).
- Un bruit charge (nom avec "noise" ou "bruit") est raccourci a 300 ms avec un fondu de sortie courbe de 250 ms.
- Mode Parts : chaque layer de role Attaque, Corps ou Queue est fenetre par sa zone (frontieres 15 et 90 ms par
  defaut), fondus croises reglables, courbe automatique selon la ressemblance des deux sons. Les layers Libres ne
  sont pas touches. Allumer Parts quand aucun layer n'a de role : S1, S2, S3 deviennent Attaque, Corps, Queue (un
  layer vide est tire au hasard dans la Bibliotheque), comme une decoupe en trois.
- Somme des layers -> velocite -> chaine FX (reprise de Patafill, onglet FX) : volume d'entree, puis 9 modules dans
  l'ordre choisi (on les deplace a la poignee) : transient, EQ, compresseur, OTT, saturation, reverb, Haas, clipper,
  tilt (EQ, OTT et reverb : modules CCB Rack) -> volume de sortie -> limiteur (toujours la, en securite : plafond a
  0 dBFS s'il est eteint ; aucune valeur non finie ne sort).
- Latence : 1,5 ms (anticipation du limiteur), annoncee a l'hote ; l'ecran et l'export la retirent.
- Pas cale au tempo. Le hasard des micro-variations est seme par la position de l'hote : meme passage, meme son.

## Reglages en facade

Page Layer (5 potards du layer choisi ; meme rangee pour S1 a S6, prefixes `l1_` a `l6_`) : Volume, Pan, Pitch,
Filtre, Saturation. Fondus, leurs courbes et decalage se reglent a la souris dans l'onglet Son (points du haut =
fondus, coins du bas = bord du son, pente = courbe `l1_cin` / `l1_cout` de -100 a +100 %, clic droit = droite) et
restent automatisables. SYNTH choisi :
Volume, Pitch, Filtre, Saturation, Harmoniques (`syn_harm`), Phase (`syn_phase`) ; ses harmoniques, ses fondus, son
decalage et sa resonance sont dans le panneau Details. Autres pages : Jeu (velocite, micro-variations du layer choisi,
resonance, hasard, reference d'alignement), Bibliotheque. Onglet FX (en haut, a cote de Son, Volume, Pitch, Filtre) :
les 9 modules avec leurs ecrans, `fx_*` (entree, sortie, chaque module et son interrupteur). Frontieres et fondus des
Parts (`prt_f1`, `prt_f2`, `prt_x1`, `prt_x2`, courbes `prt_a*`, `prt_c*`) : dans le visuel (glisser, clic droit) ;
en mode Parts, un layer qui a un role montre les fondus croises a la place des siens.
Visuel : bandeau du haut = navigation (glisser a l'horizontale : defiler ; a la verticale : zoomer), bouton Lin / Log
pour l'axe du temps ; en haut a droite, une petite forme d'onde par layer (dans sa couleur : montrer / cacher sa
trace) et une blanche pour la somme. Chaque layer est trace en contour de son volume ; le layer choisi est rempli et
passe devant ; survoler une tuile fait ressortir son layer ; un layer coupe ou eteint n'est pas trace. Les memes
traces restent en fond dans Volume, Pitch et Filtre. Selection de points au rectangle (les points choisis bougent
ensemble, Suppr les retire) ; touche B = crayon (dessiner la courbe a main levee). Glisser le bord droit d'un son
emmene son fondu de sortie ; le coin bas droit garde le haut du fondu. En Parts, une frontiere tiree en haut / en
bas regle l'epaisseur du fondu croise.
Tuiles du bas : rond de couleur = On / Off du layer (gris = eteint), nom du son = menu de la Bibliotheque, fleches =
son voisin, petit potard de pan a cote du volume (S1 a S6, double-clic = centre).
Presets : explorateur par categories (Snare, Heavy snare, Clap, Rim, Mes presets), 12 presets d'usine ; un preset
enregistre se range dans la categorie choisie.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `l1_vol` | Volume | silence a +12 dB | 0 dB | le niveau du layer |
| `l1_pan` | Pan | gauche a droite | centre | la place du layer dans la stereo |
| `l1_pitch` | Pitch | -24 a +24 demi-tons, au centieme | 0 | plus grave et plus long a gauche, plus aigu et plus court a droite |
| `l1_filtre` | Filtre | -100 a +100 | 0 (transparent) | a gauche un passe-bas se ferme (plus mat), a droite un passe-haut s'ouvre (plus fin) |
| `l1_sat` | Saturation | 0 a 100 % | 0 | le layer s'epaissit, puis se casse |
| `l1_fin` | Fondu d'entree (visuel) | 0 a 200 ms | 0 | l'attaque du layer s'adoucit |
| `l1_fout` | Fondu de sortie (visuel) | 0 a 1000 ms | 5 ms | la fin du layer s'eteint plus ou moins vite |
| `l1_decal` | Decalage (visuel) | 0 a 500 ms | 0 | le layer arrive plus tard dans le coup |

## Cas limites

- Pas de note : silence vrai. Fin du coup : retour au silence (les voix s'eteignent sous -100 dB).
- Notes tres rapprochees : un nouveau coup coupe le precedent par un fondu de 3 ms, sans clic. Option Queues : jusqu'a
  4 coups se superposent, le plus ancien est coupe par le meme fondu.
- Note relachee : ignoree (one-shot). Toutes notes et tous canaux declenchent.
- Saturation, gain +12 dB, 7 layers au maximum : limiteur de securite en sortie, crete bornee a -0,3 dBFS.
- Transport arrete, boucle, saut, changement de tempo : sans effet sur le son (pas de lien au tempo). Le hasard
  seme lit la position de l'hote ; sans position, un compteur de coups le remplace.
- Automation rapide : volume, pan, pitch, filtre et saturation lisses ; decalage, fondus et frontieres lus au
  declenchement du coup (pas de saut au milieu d'un coup).
- Changement de sample, d'enveloppe ou de defilement : pris au coup suivant, sans verrou ni allocation cote audio.
- 44,1 a 192 kHz, blocs de 16 a 2048 : meme son a l'echantillon pres quelle que soit la taille de bloc. Samples a une
  autre frequence que le projet : lus a la bonne vitesse (interpolation). Sortie mono : somme des deux canaux.
- Sample illisible, trop long (plus de 10 s) ou preset casse : message clair dans le pied de page, rien ne change.

## Qualite attendue

- Repliement : saturation des layers et clipper sans surechantillonnage, clipper en ADAA.
  Lecture des samples par interpolation cubique.
- Charge : vise 10 % d'un coeur avec 7 layers, tout le master allume, Queues et doubles croches a 180 BPM ; mesure
  9 a 14 % sur la machine de test (seuil d'alerte des tests communs : 25 %).
- Latence 1,5 ms (limiteur). Filtre au centre, saturation a 0, modules FX eteints : le layer ressort tel quel (a -40 dB
  pres : l'EQ du CCB Rack colore a peine meme a plat).
- La forme d'onde de l'ecran et l'export WAV sortent du meme moteur que le son, sans micro-variation.

## Comment on verifie

- Rendus WAV (bout a bout, superpose, mixte), sec et avec master, a ecouter au casque : pas de creux ni de bosse
  aux frontieres, pas de clic au redeclenchement.
- Tests du moteur (ctest `snare_moteur`) : zones muettes hors de leur fenetre, meme sample dans les trois roles =
  sample d'origine, somme des layers Libres, layer Libre insensible aux frontieres, defilement exact,
  realignement de phase (1 ms, polarite), frequence de SYNTH qui suit la courbe, clics, repetabilite de 16 a 2048.
- Tests du plugin (ctest `snare_plugin`) : ecran et export identiques au son joue (au bit pres, les trois exemples),
  premier coup = coups suivants, blocs de 16 a 2048 identiques micro-variations allumees, etat rouvert sans le fichier
  d'origine, etat et preset illisibles, annuler / retablir (30 etapes et plus), A / B, preset enregistre et recharge a
  l'identique, des et verrous, aligner annulable, raccourcis clavier, export glisse (WAV 24 bits, sans silence au
  debut), charge 7 layers + toute la chaine FX, chaque module FX s'entend et s'eteint, deplacer un module change le
  son et s'annule, etat de la 0.1.0 converti, bouton Parts (roles poses, roles existants gardes), banque d'usine
  lue (27 sons), bruit raccourci et fini en silence, presets ranges par categorie, hasard (tout, un layer, SYNTH, une
  partie) puis Annuler = meme etat et meme son, SYNTH au centre (gauche = droite).
- Rendus : `DrozSnare_plugin_tests <dossier>` ecrit les trois exemples, sec et traite. Captures :
  `DrozSnare_plugin_tests captures <dossier>` (3 tailles x 5 onglets).

## Hors perimetre

Decoupe automatique d'un sample, detection de la note du corps, flams, rolls et ghost notes, queue calee sur le
tempo, sequenceur, reconstruction par analyse, declenchement par un signal audio externe, version Mac.

## Questions ouvertes

- SUPPOSE : le bouton "Pitch" d'un layer allume ou eteint son enveloppe de pitch (la "variation de la hauteur").
  Eteint, le layer joue a hauteur fixe (bouton Pitch + keytrack).
- SUPPOSE : les temps des enveloppes partent du debut du layer (son decalage), pas du coup : deplacer un layer Libre
  deplace ses enveloppes. Le defilement (Ctrl + Maj) ne les bouge pas.
- SUPPOSE : la courbe "Auto" des fondus croises mesure la correlation des deux sons sur la zone du fondu et applique
  la loi g = t / racine(t^2 + (1-t)^2 + 2 rho t (1-t)) : lineaire a rho = 1, puissance constante a rho = 0.
- SUPPOSE : verrou de phase de SYNTH = la phase de depart s'applique au point choisi au lieu du debut ; changer
  l'attaque avant ce point ne change pas la phase du corps.
- Banque d'usine embarquee (dossier "Usine Droz" : 19 snares, 6 claps et 2 bruits de yoy, accord de yoy pour le
  depot public) ; le hasard, Parts et les presets d'usine y piochent. Les sons de test par synthese sont retires.
- SUPPOSE : crayon = les points dessines remplacent ceux de la portion repassee, simplifies pour tenir dans les 32
  points de l'enveloppe.
- SUPPOSE : potards secondaires (resonance, micro-variations) sur la page Jeu ; les centiemes du pitch se reglent au
  clavier dans la valeur du potard Pitch (pas de 0,01 demi-ton).
- SUPPOSE : la reverb du master tourne sans modulation : avec, le coup exporte et le coup joue different selon le
  moment (sa modulation suit l'horloge). Moins de "vie" dans la queue, mais export = ecoute.
- SUPPOSE : "Ecoute auto" allumee par defaut, comme demande ; elle rejoue le coup a la fin de chaque geste qui change
  le son (relacher un potard, un point, un bouton, un depot).
- SUPPOSE : un fichier depose sur une zone alors que les six layers sont pris : un menu demande lequel remplacer.
- SUPPOSE : en fenetre minimale, les boutons Lier et Log de l'editeur d'enveloppe se cachent faute de place (ils
  reviennent des que la fenetre s'elargit).
