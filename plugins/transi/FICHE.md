# Fiche : Droz Transi

<!--
Responsable : yoy. Fiche ecrite a partir de ses demandes du 29/12/2026, apres trois maquettes (carnet/yoy/transi/).
-->

## Intention

Un instrument de sound design qui fabrique des transitions (whoosh, riser, downfall) : jusqu'a 10 lanes de synthe,
de sample, de granulaire ou d'audio, pilotees par des courbes dessinees autour d'une ligne centrale, l'instant de la bascule.
En compo : on lance avec une note, on bounce, on replace le son a la main au bon endroit.

## References d'ecoute

Sept sons fournis par yoy (hors du depot, qui est public), mesures le 29/12/2026 :

- Audio 2 (-2 et -4), Long Whoosh 12, Spectral Whoosh 1 : montee de 35 a 55 dB, pic entre 19 et 40 % de la duree,
  longue queue qui baisse regulierement en dB. Son sombre (surtout sous 700 Hz), les aigus s'ouvrent au pic.
- CCB Transition : meme forme, tenue autour d'une zone fixe (environ 360 Hz), tres large en stereo.
- Atonal Sweep 2 : beaucoup de partiels qui glissent et se croisent, un gros grave arrive vers 4 s, fin au maximum.
- Fractal Riser : echos qui se resserrent, montee jusqu'a 7,3 s, coupure nette, petite queue. Le plus dur : sa nappe
  vient d'une reverb retournee, ecartee du plugin. On vise l'approchant (sample a l'envers), pas l'identique.
- Ableton Live : les gestes de ses automations. On ne prend pas son apparence.

## Signal

- Entree : MIDI seulement. N'importe quelle note lance la transition entiere (sa hauteur ne change rien). Une nouvelle
  note relance depuis le debut, avec un fondu court. Pas d'entree audio. Sortie stereo.
- Fenetre : 1 a 16 mesures au tempo de l'hote. La ligne centrale se deplace (jusqu'a la toute fin) ; l'avant et l'apres
  en decoulent, les courbes s'etirent avec. Au depart : 4 mesures, centre au tiers environ.
- Par lane : source -> Volume (avant les effets : une coupure nette laisse sonner delai et reverb) -> 6 effets
  dans l'ordre choisi -> Passage -> Pan -> Sortie de lane.
  - Synthe : module wavetable d'IDGems Synth (tables Basique, Harmoniques, Pulse, Formant ; unisson de
    1 a 16 voix avec Desaccord, Blend et Spread ; Stretch et Shift inharmoniques) + module Noise (blanc, rose, vinyle, digital, vent, pluie, radio).
  - Sample : point de depart reglable sur la forme d'onde du panneau, bloc deplacable (par sa bande en bas de la lane, ou
    Ctrl + Maj + glisser n'importe ou dans la lane), boucle, envers, vitesse de scan. Fit etire sur toute la fenetre, Fit 1/2 du debut a la ligne
    centrale. La hauteur ne bouge pas, sauf bouton Tape. La forme d'onde du sample se voit dans la lane, etiree comme
    elle est lue, et dans le panneau avec la position de lecture.
  - Audio : un sample pose dans la lane comme dans l'arrangement d'Ableton. Un seul par lane. Voir "Mode Audio" plus bas.
  - Granulaire : un seul flux de grains, memes principes que CCB Granular, reecrit ici pour etre deterministe et suivre un pitch continu (position, taille, densite, spray, pitch, envers, largeur). Son
    ecran revient aussi : forme d'onde, grains en lueurs, tete de lecture, zone (`LaneScreen` de CCB Granular), a
    l'habillage Droz. La tete se prend a la souris pour regler la position.
  - Effets, chacun on/off : filtre, crush, distorsion, multibande, delai, reverb (modules CCB Rack). Multibande eteint
    au depart. Filtre en mode Clean au depart, partout. Un clic sur Delai ou Reverb ouvre le module entier, avec tous
    les reglages de CCB Rack. Automatisables : seulement ceux de la carte repliee (delai : temps, feedback, tone, mix ; reverb :
    mix, duree, taille, amorti). Le reste se regle sans courbe. Le module reverb montre son EQ (Focus, comme CCB Rack) : une
    bande a deux poignees.
  - Mouvement : 2 LFO par lane, master compris, a brancher sur n'importe quel reglage automatisable, vitesse et dose automatisables.
    Passage (Doppler) : un reglage qui bouge pan, pitch, volume et brillance comme un objet qui passe au centre.
- Master : Entree (volume fixe en tete de chaine, automatisable jusqu'au silence : on dessine la forme generale et les
  effets continuent de sonner) -> filtre, EQ, distorsion, compression, multibande, delai, reverb (modules CCB Rack), reordonnables et
  automatisables dans leur propre lane -> limiteur de securite. Pas de volume apres les effets.
- Courbes maitresses : 4 au plus. Chacune pilote autant de reglages qu'on veut ; chaque reglage lie garde son minimum,
  son maximum et son sens.
- Latence : celle des modules sur-echantillonnes, annoncee. Apres la fenetre, les queues d'effets finissent de sonner.

## Mode Audio

- Le sample garde sa vitesse : ni le tempo ni la duree ne l'etirent. Son debut est a une distance en temps de la ligne centrale ;
  quand la ligne bouge, il la suit et garde cette distance. Ce qui depasse de la fenetre ne s'entend pas.
- Gestes d'Ableton, dans la bande basse de la lane : glisser le bloc le deplace, ses bords le coupent, ses deux coins du haut
  font les fondus. Tout suit la grille, Alt = sans la grille (les fondus sont libres). Clic droit : couper en deux ici (Ctrl + E),
  dupliquer a la suite (Ctrl + D), boucler (tirer le bord droit ajoute des tours), envers, fondus a zero, sample entier.
- Un seul sample par lane : couper et dupliquer creent donc une lane juste dessous, avec les memes effets et automations.
- Pitch : demi-tons (pitch shifter) et Decalage en Hz (frequency shifter, son inharmonique), tous deux automatisables et
  cumulables. Aucun ne deplace le sample ni ne change sa duree. A zero, le son est celui du fichier.
- Gain du sample a part, sans automation ; Volume, Pan, effets, LFO et Passage comme les autres lanes.
- Aucun random ne touche au sample, a sa place, a ses bords ni a ses fondus. Sources ne fait rien sur ces lanes.

Deposer un fichier audio : un menu demande Sampler ou Audio. Sur une lane, elle change de type et prend ce son ; dans le vide, une
nouvelle lane nait. En Audio, le sample se pose la ou on le lache.

## Reglages en facade

D'autres pages portent le reste (source, effets, mouvement, master). `l1_` existe de `l1_` a `l10_`.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `win_bars` | Duree | 1 a 16 mesures | 4 | la transition s'allonge, les courbes s'etirent |
| `win_centre` | Centre | debut a fin de la fenetre | 31 % | la bascule arrive plus tot ou plus tard |
| `rnd_amount` | Random | 0 a 100 % | 25 % | jusqu'ou le tirage s'eloigne de l'etat actuel |
| `l1_vol` | Volume | silence a +6 dB | 0 dB | le niveau de la source, avant ses effets |
| `l1_pitch` | Pitch | -48 a +48 demi-tons | 0 | la source monte ou descend |
| `l1_lp` | Coupe-haut | 40 Hz a 20 kHz | 20 kHz | le son s'assombrit ou s'ouvre |
| `l1_passage` | Passage | 0 a 100 % | 0 % | le son frole l'auditeur a la ligne centrale |
| `master_in` | Entree | silence a +12 dB | 0 dB | le niveau qui entre dans les effets du master ; coupe, leur queue continue |

Lanes : nommees Lane 1, Lane 2... selon leur place, renommables. Tete de lane : poignee pour la deplacer a la souris, muet,
solo (il l'emporte sur le muet), cadenas (aucun random n'y touche), de (random des automations de cette lane seulement ; clic
droit : automations, source ou tout). Les effets se deplacent aussi a
la souris. Alt + molette regle la hauteur d'une lane ouverte, sans toucher aux autres ; gardee dans le projet. Plus petit que le minimum : la lane se replie. Repliee et agrandie : elle s'ouvre.

Cadenas : au-dessus de chaque reglage, a cote de chaque choix (table, bruit, sample, voix, modes) et sur chaque courbe
maitresse. Verrouille = aucun random n'y touche, ni la valeur, ni la courbe, ni le lien ; aucune courbe n'y est ajoutee.

Bouton d'automation sous chaque reglage : clic = creer ou montrer la courbe, Ctrl + clic = la supprimer (le reglage reprend sa
valeur). Sur Mac, Ctrl + clic vaut un clic droit : les deux marchent.

Clic droit sur une lane : reinitialiser toutes ses automations d'un coup (courbes et liens). Les reglages reprennent leur valeur,
les courbes maitresses restent, et c'est annulable.

Ecoute : une tete de lecture se pose d'un clic sur la regle, un glisser choisit une zone, la boucle la repete. C'est le bouton
Jouer du plugin ; une note MIDI joue toujours la transition entiere, depuis le debut. Partir du milieu doit sonner comme si on
avait joue depuis le debut, queues d'effets comprises : l'ecoute se fait sur un rendu calcule en arriere-plan.

Automations : points et crayon (touche B, le curseur devient un crayon), pente des segments (Alt + glisser entre deux points), Alt sur un point = sans la grille, selection au rectangle, copier, coller, grille, annuler,
points a la verticale (coupure nette), formes toutes pretes (montee, chute, montee puis chute, saccade, miroir, inverser).
Le volume se dessine en dB. Une lane repliee montre ses courbes superposees dans une bande fine ; ouverte, seulement
celles utilisees, un bouton + ajoute les autres. Une couleur par famille de reglage, la meme dans toutes les lanes.

Trois randoms globaux :

- Tout varier : part toujours de l'etat actuel. Peu : reglages et pentes. Moitie : courbes, LFO, bruits, tables. Fort : ordre
  des effets.
- Automations : fait varier les courbes et les liens, et en dessine de nouvelles, coherentes avec la bascule (le filtre s'ouvre
  vers le centre, la reverb s'eloigne aux bouts...). Aucun potard, effet ni son ne change. La valeur du potard reste, quand
  elle laisse de la place, celle du centre. Un nouveau tirage remplace les courbes tirees avant, sauf celles retouchees a la main.
- Sources (sans jauge) : chaque lane prend une autre table d'onde, un autre bruit ou un autre sample. Rien d'autre ne bouge.

Et un de par module de source (wavetable, unisson, noise, sample, granulaire) : il change le son du module, et ses reglages selon
la jauge ; jamais le niveau ni les courbes.

La resonance des filtres ne depasse jamais 30 % apres un random (valeur, courbe ou lien), sauf si elle est verrouillee.

Le hasard n'allume et n'eteint jamais rien : effet eteint, LFO eteint, source, Passage ou Decalage Hz a zero restent ainsi. Il ne change pas le
mode des filtres, ni le Drive d'un filtre en Clean (sans effet dans ce mode, donc grise). Une lane ou un reglage verrouille ne bouge pas, ni les courbes maitresses qu'il suit. Toujours garde : le sens de chaque montee et descente, le sommet sur la ligne centrale, les
liens, les samples (sauf Sources et de de module), le type des lanes, la duree, la ligne centrale, l'Entree du master. Annulable.

Banque d'usine : 10 sons (terrain et textures enregistres par yoy, trois sons fabriques), en plus des tables et des bruits. Rangee par famille,
avec le nom visible. Le depot et l'installeur sont publics : seulement des sons faits par nous ou libres de droits.

## Cas limites

- Silence en entree, puis reprise du son : instrument, pas d'entree audio. Sans note, silence. Apres la fenetre, les
  queues s'eteignent puis silence complet (feedback du delai borne sous 100 %).
- Niveau d'entree a 0 dBFS, reglages au maximum : le limiteur tient la sortie, aucune valeur non finie ne sort.
- Transport arrete, boucle, saut de position, changement de tempo : la transition vit sur sa propre horloge, lancee par la
  note ; transport arrete, elle joue quand meme. Tempo lu en continu (la fenetre suit) ; absent : 120.
- Automation rapide d'un reglage : lisse ; une coupure verticale dure 3 ms, sans clic.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : meme forme, independante de la taille de bloc.
- Sample absent ou illisible : la lane se tait et le dit. Les samples sont gardes dans le projet.
- Centre a la toute fin : pas d'apres, les courbes de l'apres sont gardees et reviennent avec lui.

## Qualite attendue

- Repliement : wavetables a bande limitee ; distorsion et filtre sur-echantillonnes (modules CCB).
- En bas a droite, en part d'un coeur : PATCH, le poids de la transition jouee par une note (mesure a chaque calcul), et CPU,
  ce que le plugin prend en ce moment. Orange a partir de 70 %.
- Charge : un effet ou une lane eteinte ne coute rien. Vise 25 % d'un coeur pour un usage normal (3 lanes dont 1 ou 2
  granulaires). 10 granulaires restent possibles, sans promesse. A mesurer tot.
- Rendu deterministe : meme preset, meme son (hasard seme), l'export est identique a l'ecoute.
- CCB Rack et CCB Granular ne changent pas de son.

## Comment on verifie

- Tests communs et pluginval niveau 5. Tests du moteur : courbes, centre deplace, Fit, liens, random (sens garde, sommet
  au centre), coupure nette sans clic.
- Un preset par reference, compare en mesures (niveau, brillance, largeur dans le temps) puis a l'oreille par yoy.

## Hors perimetre

- Traiter le son de la piste (une version effet viendra peut-etre plus tard).
- Trou avant la bascule, reverb inversee, hachage qui accelere, de par type de transition, montee infinie (refuses par yoy
  le 29/12/2026).
- Placement automatique dans le morceau.

## Questions ouvertes

- SUPPOSE : le Volume agit avant les effets, la Sortie de lane apres.
- SUPPOSE : 2 LFO par lane et 4 courbes maitresses suffisent.
- SUPPOSE : le numero d'une lane suit sa place (la deplacer change son numero, pas un nom choisi).
- SUPPOSE : 5 voix d'unisson au depart.
- SUPPOSE : Sources tire dans toute la banque, plus les samples charges dans le projet ; il ne change ni le type d'une lane, ni sa
  note de base, ni le nombre de voix.
- SUPPOSE : tables d'onde d'usine seulement (pas d'import de wavetable) dans la premiere version.
- SUPPOSE : habillage Droz.
- SUPPOSE : couper ou dupliquer un sample Audio cree une lane, puisqu'une lane n'en porte qu'un.
- SUPPOSE : "Tout" au clic droit du de d'une lane = ses reglages, ses courbes et sa source.
- SUPPOSE : un ancien projet avec une courbe sur un reglage qui n'est plus automatisable la perd ; le potard reprend la main.
