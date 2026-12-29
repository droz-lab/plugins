# Fiche : Droz Transi

<!--
Responsable : yoy. Fiche ecrite par l'assistant a partir des demandes de yoy du 29/12/2026.
Elle ira dans plugins/transi/ quand le squelette du plugin sera cree (`tools/droz.py nouveau`), au debut du code.
-->

## Intention

Un instrument de sound design qui fabrique des transitions (whoosh, riser, downfall) : jusqu'a 10 lanes de synthe,
de sample ou de granulaire, pilotees par des courbes dessinees autour d'une ligne centrale, l'instant de la bascule.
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
  - Synthe : module wavetable d'IDGems Synth (tables Basique, Harmoniques, Pulse, Formant ; unisson ; Stretch et Shift
    inharmoniques) + module Noise (blanc, rose, vinyle, digital, vent, pluie, radio).
  - Sample : bloc deplacable, boucle, envers, vitesse de scan. Fit etire sur toute la fenetre, Fit 1/2 du debut a la ligne
    centrale. La hauteur ne bouge pas, sauf bouton Tape.
  - Granulaire : une seule lane du moteur CCB Granular (position, taille, densite, spray, pitch, envers, largeur).
  - Effets, chacun on/off : filtre, crush, distorsion, multibande, delai, reverb (modules CCB Rack). Multibande eteint
    au depart.
  - Mouvement : 2 LFO par lane, a brancher sur n'importe quel reglage continu, vitesse et dose automatisables.
    Passage (Doppler) : un reglage qui bouge pan, pitch, volume et brillance comme un objet qui passe au centre.
- Master : filtre, EQ, distorsion, compression, multibande, delai, reverb (modules CCB Rack), reordonnables et
  automatisables dans leur propre lane -> volume de sortie -> limiteur de securite.
- Courbes maitresses : 4 au plus. Chacune pilote autant de reglages qu'on veut ; chaque reglage lie garde son minimum,
  son maximum et son sens.
- Latence : celle des modules sur-echantillonnes, annoncee. Apres la fenetre, les queues d'effets finissent de sonner.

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
| `master_out` | Sortie | -24 a +12 dB | 0 dB | le niveau general |

Automations : points et crayon (touche B), pente des segments, selection au rectangle, copier, coller, grille, annuler,
points a la verticale (coupure nette), formes toutes pretes (montee, chute, montee puis chute, saccade, miroir, inverser).
Le volume se dessine en dB. Une lane repliee montre ses courbes superposees dans une bande fine ; ouverte, seulement
celles utilisees, un bouton + ajoute les autres. Une couleur par famille de reglage, la meme dans toutes les lanes.

Random : part toujours de l'etat actuel. Peu : reglages et pentes. Moitie : courbes, LFO, bruits, tables. Fort : effets
allumes ou eteints, ordre des effets. Toujours garde : le sens de chaque montee et descente, le sommet sur la ligne centrale, les
liens, les samples, le type des lanes, la duree, le volume de sortie. Annulable.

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
- SUPPOSE : le random ne tire pas d'autres samples et ne touche pas a la duree.
- SUPPOSE : tables d'onde d'usine seulement (pas d'import de wavetable) dans la premiere version.
- SUPPOSE : habillage Droz.
