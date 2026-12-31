# Fiche : Droz Transi

<!--
Responsable : yoy. Fiche ecrite a partir de ses demandes du 29/12/2026, apres trois maquettes (carnet/yoy/transi/).
-->

## Intention

Un instrument de sound design qui fabrique des transitions (whoosh, riser, downfall) : jusqu'a 10 lanes de synth,
de noise, d'audio ou de granulaire, pilotees par des courbes dessinees autour d'une ligne centrale, l'instant de la bascule.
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

- Entree : MIDI seulement. N'importe quelle note lance la transition (sa hauteur ne change rien), depuis le depart
  choisi sur la regle : le debut, sauf si on l'a deplace. Une nouvelle note relance, avec un fondu court. Pas d'entree audio. Sortie stereo.
- Fenetre : 1 a 16 mesures au tempo de l'hote. La ligne centrale se deplace (jusqu'a la toute fin) ; l'avant et l'apres
  en decoulent, les courbes s'etirent avec. Au depart : 4 mesures, centre au tiers environ.
- Par lane : source -> Volume (avant les effets : une coupure nette laisse sonner delai et reverb) -> 6 effets
  dans l'ordre choisi -> Passage -> Pan -> Sortie de lane.
  - Pre ou post, pour chaque LFO et pour le Passage : le mouvement avant les effets (la reverb garde la trace du son qui bouge) ou
    apres (tout bouge ensemble). Post au depart. Pour un LFO, ne compte que s'il fait bouger le volume, le pan ou l'Entree. Un petit
    schema montre l'ordre. Un projet d'avant la 0.3.0 garde l'ordre qu'il avait.
  - Synth : module wavetable d'IDGems Synth (tables Basique, Harmoniques, Pulse, Formant ; unisson de
    1 a 16 voix avec Desaccord, Blend et Spread ; Stretch et Shift inharmoniques).
  - Noise : blanc, rose, vinyle, digital, vent, pluie, radio, ou son propre fichier, qui tourne en boucle sans clic et reste
    dans le projet. Niveau et Couleur. C'est la lane neuve, en bruit blanc. Un synthe d'avant la 0.4.0 qui avait les deux devient
    deux lanes ; s'il n'y a plus de place, il garde son bruit.
  - Audio : des samples poses dans la lane comme dans l'arrangement d'Ableton, jusqu'a 64. Voir "Lane Audio" plus bas.
    La lane Sample est retiree en 0.3.0 : un ancien projet la retrouve en Audio, au plus proche (la vitesse de scan devient fixe).
  - Granulaire : un seul flux de grains, memes principes que CCB Granular, reecrit ici pour etre deterministe et suivre un pitch continu (position, taille, densite, spray, pitch, envers, largeur). Au depart : 280 ms, 28 par seconde, spray 1 %. Son
    ecran revient aussi : forme d'onde, grains en lueurs, tete de lecture, zone (`LaneScreen` de CCB Granular), a
    l'habillage Droz. La tete se prend a la souris pour regler la position.
  - Effets, chacun on/off : filtre, crush, distorsion, multibande, delai, reverb (modules CCB Rack). Multibande eteint
    au depart. Filtre en mode Clean au depart, partout. Un clic sur Delai ou Reverb ouvre le module entier, avec tous
    les reglages de CCB Rack. Automatisables : seulement ceux de la carte repliee (delai : temps, feedback, tone, mix ; reverb :
    mix, duree, taille, amorti). Le reste se regle sans courbe. Le module reverb montre son EQ (Focus, comme CCB Rack) : une
    bande a deux poignees.
  - Mouvement : 2 LFO par lane, master compris, a brancher sur n'importe quel reglage automatisable, vitesse et dose automatisables ; vitesse en Hz ou calee sur la grille.
    Passage (Doppler) : un reglage qui bouge pan, pitch, volume et brillance comme un objet qui passe au centre. Dans l'onglet Mouvement seulement.
- Master : Entree (volume fixe en tete de chaine, automatisable jusqu'au silence : on dessine la forme generale et les
  effets continuent de sonner) -> filtre, EQ, distorsion, compression, multibande, delai, reverb (modules CCB Rack), reordonnables et
  automatisables dans leur propre lane -> limiteur de securite. Deux LFO, un Passage et un Pan, pre ou post. Pas de volume apres les effets.
- Courbes maitresses : 4 au plus. Chacune pilote autant de reglages qu'on veut ; chaque reglage lie garde son minimum,
  son maximum et son sens. "Lier au hasard" en lie un par tranche de 10 % de la jauge, 15 au plus, dans tout le projet : seulement
  des reglages qui s'entendent, ni verrouilles, ni dessines, ni lies a la main. Relancer remplace les liens au hasard d'avant. S'il ne
  reste rien de libre, rien ne bouge et un message le dit a cote du bouton ; s'il en reste peu, la courbe les prend et le message dit combien.
  Chaque pastille d'une courbe maitresse a sa croix : le reglage est delie et reprend la valeur de son potard.
- Latence : celle des modules sur-echantillonnes, annoncee. Apres la fenetre, les queues d'effets finissent de sonner.

## Lane Audio

- Plusieurs samples par lane. Le debut de chacun est a une distance en temps de la ligne centrale ; quand la ligne bouge, il la suit.
  Ce qui depasse de la fenetre ne s'entend pas. Un sample pose sur un autre recouvre la partie dessous.
- Le sample touche est le sample choisi : l'onglet Source montre ses reglages a lui (gain, pitch, decalage en Hz, warp, boucle,
  envers). Volume, pan, effets, LFO et Passage sont a la lane ; le pitch et le decalage de la lane s'ajoutent a ceux du sample.
- Samples et courbes se touchent ensemble, sans mode : un point se cree sur le trait de la courbe, tout le reste est au sample.
- Bandeau du nom : deplace le sample ; avec Ctrl, le duplique (aussi depuis la forme d'onde). Clic dans la forme d'onde : pose la tete
  de lecture. Ctrl + E coupe la, Ctrl + D repete juste apres, R retourne, Suppr enleve. Tout reste dans la meme lane.
- Bord : coupe. Maj + bord : etire. Coin du haut : longueur du fondu ; tire sur le voisin colle, il fait un fondu enchaine. Coin du
  bas : le bord et le fondu ensemble, le haut du fondu ne bouge pas. Alt sur la ligne d'un fondu : la courbe (double-clic : droite).
- Ctrl + Maj + glisser : fait defiler le contenu, le bloc ne bouge pas. Fichier entier : rien a defiler ; en boucle, ca tourne.
- Bouts du bandeau : coupent aussi, comme le bord juste en dessous. Le milieu deplace.
- Double-clic sur un sample : sa Source s'ouvre en bas.
- Warp allume : l'etirement garde la hauteur et le sample suit le tempo. Eteint : etirer change aussi la hauteur, et le sample
  garde sa vitesse quel que soit le tempo.
- Pitch du sample, warp eteint : comme une bande, +12 demi-tons = deux fois plus court, le debut ne bouge pas, la forme d'onde suit. Warp
  allume : la duree reste. Le Pitch de la lane, le Pitch general et le decalage en Hz ne changent jamais la duree. Un projet ou un preset
  d'avant la 0.5.0 garde son son, tant qu'on ne touche pas au pitch du sample.
- Aucun random ne touche aux samples. Sources ne fait rien sur ces lanes.

- Onglet Source : fleches et liste changent le sample choisi, Charger en ajoute un a la tete de lecture. Clic droit sur le de : un sample
  au hasard.

Deposer un son (fichier, ou depuis la bibliotheque de samples) : jamais de question, c'est de l'audio. Sur une lane Audio, le sample s'ajoute
la ou on le lache. Sur une autre lane, ou dans le vide, une nouvelle lane Audio nait ; celle qu'on visait ne bouge pas. Sur le module
Granulaire ou Noise du panneau du bas, il remplace le son du module.

Une lane Audio qui devient Granulaire garde son sample : celui qui est choisi, s'il y en a plusieurs.

## Presets, samples et pitch

- Navigateur en haut : 61 presets d'usine en neuf categories (Whoosh, Sweep atonal, Echo riser, Downfall, Tonal riser, Vocal based,
  Ear candy, Instrument based, Impact), plus User. Le plugin s'ouvre sur Init. Chaque preset sonne des la note, sans attente. Recherche,
  favoris, precedent et suivant. Enregistrer, renommer, supprimer, exporter : un fichier par preset, avec ses samples. On en recoit un
  en le deposant sur la fenetre. Un clic ailleurs ou la croix ferme.
- Bibliotheque de samples, a gauche du navigateur : familles d'usine, un dossier a soi, sons deja charges, avec leur forme d'onde. Clic :
  ecouter. Glisser vers les lanes : poser. Une croix dans le champ efface la recherche, une autre ferme la fenetre.
- Presets d'automation, bouton Presets d'une lane : plusieurs courbes d'un coup, calees sur la ligne centrale et la duree. Ils
  remplacent seulement les reglages qu'ils contiennent et allument leurs effets. Dix d'usine, et une categorie User (un fichier chacun).
- Pitch, en haut a gauche : transpose toutes les sources de -24 a +24 demi-tons, Maj pour le reglage fin. Il revient a zero quand on
  change de preset. Il remplace la Tonalite de la 0.3.0 ; un ancien projet garde sa hauteur.
- Verrouiller les pitchs, a cote : un bouton pour des transitions tonales et stables. Il ferme d'un coup le cadenas de tout ce qui change la
  hauteur, sur toutes les lanes et celles a venir : Pitch, Stretch, Shift, Decalage Hz, Passage et sa duree, temps et offset du delai. Un LFO
  qui fait bouger l'un d'eux ne change plus. Le desaccord de l'unisson reste libre. Un second clic rouvre, sauf ce qu'on avait ferme soi-meme. Tant qu'il
  est allume, Sources et les des ne prennent que des sons de la meme tonalite, ou sans tonalite. Il reste allume quand on change de
  preset, et n'est pas enregistre dedans.

## Reglages en facade

D'autres pages portent le reste (source, effets, mouvement, master). `l1_` existe de `l1_` a `l10_`.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `win_bars` | Duree | 1 a 16 mesures | 4 | la transition s'allonge, les courbes s'etirent |
| `win_centre` | Centre | debut a fin de la fenetre | 31 % | la bascule arrive plus tot ou plus tard |
| `rnd_amount` | Random | 0 a 100 %, puis jusqu'a 150 % (suite de la meme jauge, parametre `rnd_wild`) | 25 % | jusqu'ou le tirage s'eloigne de l'etat actuel ; au-dela de 100 %, courbes sauvages |
| `l1_vol` | Volume | silence a +6 dB | 0 dB | le niveau de la source, avant ses effets |
| `l1_pitch` | Pitch | -48 a +48 demi-tons | 0 | la source monte ou descend |
| `l1_lp` | Coupe-haut | 40 Hz a 20 kHz | 20 kHz | le son s'assombrit ou s'ouvre |
| `l1_passage` | Passage | 0 a 100 % | 0 % | le son frole l'auditeur a la ligne centrale |
| `master_in` | Entree | silence a +12 dB | 0 dB | le niveau qui entre dans les effets du master ; coupe, leur queue continue |

Volume de lane, et VU-metre dans le meme trait : un fader couche sous les types d'une lane ouverte, le meme reglage que Sortie (apres les effets). Sur le master, l'Entree.

Couleur de lane : clic droit, Couleur, huit teintes Droz ; la forme d'onde la prend.

Pitch : demi-tons pleins partout, potards comme points de courbe. Maj : reglage fin.

Jauge du random : elle colle un peu a 100 %, il faut forcer pour en sortir.

La lane en cours a un trait orange a gauche et un fin lisere blanc, discret, tout autour.

Chaine d'effets : clic molette ou Ctrl + Alt + glisser la fait defiler.

Menu + Automation : pastille pleine devant un reglage deja dessine, creuse s'il suit une courbe maitresse.

Lanes : nommees Lane 1, Lane 2... selon leur place, renommables. Tete de lane : poignee pour la deplacer a la souris, muet,
solo (il l'emporte sur le muet), cadenas (aucun random n'y touche), de (random des automations de cette lane seulement ; clic
droit : automations, source, tout, ou un sample au hasard). Les effets se deplacent aussi a
la souris. Alt + molette regle la hauteur d'une lane ouverte, sans toucher aux autres ; gardee dans le projet. Plus petit que le minimum : la lane se replie. Repliee et agrandie : elle s'ouvre.

Cadenas : au-dessus de chaque reglage, a cote de chaque choix (table, bruit, sample, voix, modes) et sur chaque courbe
maitresse. Verrouille = aucun random n'y touche, ni la valeur, ni la courbe, ni le lien ; aucune courbe n'y est ajoutee.

Bouton d'automation sous chaque reglage : clic = creer ou montrer la courbe, Ctrl + clic = la supprimer (le reglage reprend sa
valeur). Sur Mac, Ctrl + clic vaut un clic droit : les deux marchent.

Clic droit sur une lane : reinitialiser toutes ses automations d'un coup (courbes et liens). Les reglages reprennent leur valeur,
les courbes maitresses restent, et c'est annulable.

Ecoute : un clic sur la regle, ou le triangle blanc, pose le depart : Jouer et la note MIDI partent de la (garde dans le projet et le
preset, double-clic : le debut). Un glisser choisit une zone, pour Jouer seulement ; la boucle la repete. Partir du milieu doit sonner comme si on
avait joue depuis le debut, queues d'effets comprises : l'ecoute se fait sur un rendu calcule en arriere-plan.

Automations : points et crayon (touche B, le curseur devient un crayon), pente des segments (Alt + glisser entre deux points), Alt sur un point = sans la grille, selection au rectangle, copier, coller, grille, annuler,
points a la verticale (coupure nette), formes toutes pretes (montee, chute, montee puis chute, saccade, miroir, inverser).
Le volume se dessine en dB. Une lane repliee montre ses courbes superposees dans une bande fine ; ouverte, seulement
celles utilisees, un bouton + ajoute les autres. Une couleur par famille de reglage, la meme dans toutes les lanes.

Trois randoms globaux. La jauge va a 150 % : jusqu'a 100 %, ce qui est decrit ici. Au-dela, les courbes (maitresses comprises) deviennent
sauvages : points en plus, tendances renversees, coupures, l'action serree autour de la ligne centrale. Le sommet du volume reste a la ligne centrale. Meme a 150 % ne bougent jamais :
duree, ligne centrale, ce qui est verrouille, samples Audio, effets eteints, resonance au-dessus de 30 %. Le spray tire ne depasse jamais 20 %.

Detail :

- Tout varier : part toujours de l'etat actuel. Peu : reglages et pentes. Moitie : courbes, LFO, bruits, tables. Fort : ordre
  des effets.
- Automations : fait varier les courbes et les liens, et en dessine de nouvelles, coherentes avec la bascule (le filtre s'ouvre
  vers le centre, la reverb s'eloigne aux bouts...). Aucun potard, effet ni son ne change. La valeur du potard reste, quand
  elle laisse de la place, celle du centre. Un nouveau tirage remplace les courbes tirees avant, sauf celles retouchees a la main.
- Sources (sans jauge) : chaque lane prend une autre table d'onde, un autre bruit ou un autre sample. Rien d'autre ne bouge.

Et un de par module de source (wavetable, unisson, noise, granulaire) : il change le son du module, et ses reglages selon
la jauge ; jamais le niveau ni les courbes.

La resonance des filtres ne depasse jamais 30 % apres un random (valeur, courbe ou lien), sauf si elle est verrouillee.

Le hasard n'allume et n'eteint jamais rien : effet eteint, LFO eteint, source, Passage ou Decalage Hz a zero restent ainsi. Il ne change pas le
mode des filtres, ni le Drive d'un filtre en Clean (sans effet dans ce mode, donc grise). Une lane ou un reglage verrouille ne bouge pas, ni les courbes maitresses qu'il suit. Toujours garde jusqu'a 100 % : le sens de chaque montee et descente, le sommet sur la ligne centrale, les
liens, les samples (sauf Sources et de de module), le type des lanes, la duree, la ligne centrale, l'Entree du master. Annulable.

Banque d'usine : 42 sons (enregistres ou fabriques par yoy, plus trois sons calcules), en plus des tables et des bruits. Rangee par famille,
avec le nom visible. Le depot et l'installeur sont publics : seulement des sons faits par nous ou libres de droits.

## Cas limites

- Silence en entree, puis reprise du son : instrument, pas d'entree audio. Sans note, silence. Apres la fenetre, les
  queues s'eteignent puis silence complet (sous -72 dB, elles s'effacent en une seconde ; feedback du delai borne sous 100 %).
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

- Tests communs et pluginval niveau 5. Tests du moteur : courbes, centre deplace, samples, warp, liens, random (sens garde, sommet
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
- SUPPOSE : boucler, ou reprendre un fichier entier, s'arrete au sample suivant au lieu de le recouvrir ; seul un geste a la souris recouvre.
- SUPPOSE : un sample qui suit le tempo (warp) garde ses fondus en proportion.
- SUPPOSE : un random ne choisit jamais pre ou post.
- SUPPOSE : sous -72 dB, la queue d'une reverb s'efface en une seconde.
- SUPPOSE : le Pitch general touche aussi les bruits et percussions poses en Audio ou en Granulaire.
- SUPPOSE : un fichier charge dont le nom ne dit pas la tonalite n'est pas tire quand les pitchs sont verrouilles (rien ne dit s'il est juste).
- SUPPOSE : allumer ou eteindre le warp garde la longueur du sample, pas forcement sa hauteur. Exception : pitch et etirement extremes ensemble,
  la vitesse arrive en butee.
- SUPPOSE : "Tout" au clic droit du de d'une lane = ses reglages, ses courbes et sa source.
- SUPPOSE : un ancien projet avec une courbe sur un reglage qui n'est plus automatisable la perd ; le potard reprend la main.
