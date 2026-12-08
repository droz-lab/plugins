# Essai de Compost dans Ableton Live

But : savoir si la forme "un chef et des pupitres" tient dans Live, avant d'ecrire le moteur. Un quart d'heure.
Noter chaque reponse a cote de sa question, meme "ca ne marche pas" : c'est le resultat attendu de l'essai.
Premier passage fait le 2026-12-01 (Live 12.4.16) : resultats dans `NOTES.md`.

Installer : Droz Software Center > Compost > Installer. Puis Live > Preferences > Plug-ins > Rescanner.

## 1. Le plugin se charge et joue

1. Piste MIDI A : y deposer Compost (categorie Instruments). Laisser Mode = Chef, Role = Basse.
2. Monter Temoin a 50 %, lancer la lecture.
   - [ ] On entend la basse, calee au clic de Live ?
   - [ ] La grille avance, le pied affiche le tempo de Live ?
3. Arreter, relancer, boucler 2 mesures, changer le tempo en lecture.
   - [ ] Toujours cale ? Une note reste-t-elle pendue ?

## 2. La sortie MIDI vers une autre piste

1. Piste MIDI B avec un synthe. "MIDI From" = piste A. Dans la seconde liste, choisir "Compost" : Live propose
   "Post FX" par defaut, et avec ce choix rien n'arrive. Monitor = In, ou piste armee.
   - [ ] Compost apparait-il dans la seconde liste ?
   - [ ] Le synthe de B joue-t-il la basse ?
2. Sur A, passer Sortie a "Tous les roles".
   - [ ] B recoit-elle les quatre roles melanges ?
   - [ ] Dans B, enregistrer un clip : sur quel canal les notes arrivent-elles ? Peut-on choisir un canal dans "MIDI From" ?
3. Remettre Sortie a "Son role".

## 3. Chef et pupitres

1. Piste MIDI C : Compost, Mode = Pupitre, Role = Arpege, Temoin a 50 %. Piste D : idem, Role = Melodie.
   - [ ] Le pied du chef (piste A) affiche-t-il "2 pupitre(s) vu(s)" ?
   - [ ] Le pied des pupitres affiche-t-il "chef vu" ?
   - [ ] Les trois instances jouent-elles ensemble, sans decalage audible ?
2. Sur le chef, changer Tonique (La vers Do) en lecture.
   - [ ] Les pupitres suivent-ils tout de suite ?
3. Geler la piste C (Freeze), puis exporter la piste C seule.
   - [ ] Le pupitre joue-t-il encore la bonne tonique ?
4. Enregistrer le Set, fermer Live, rouvrir.
   - [ ] Modes, roles et tonique sont-ils revenus ? Le chef revoit-il ses pupitres ?

## 4. Glisser-deposer

1. Tirer le bouton "Glisser le clip" vers une case vide de la Session, puis vers l'Arrangement.
   - [ ] Un clip de 4 mesures arrive-t-il dans les deux cas ? Les notes sont-elles les bonnes ?

## 5. Si le temps le permet

- [ ] Meme essai avec la beta de Live 13 si elle est installee.
- [ ] Charge du processeur avec 8 pupitres.

## Resultat

A recopier dans `NOTES.md` (Ce que le palier 0 a appris) et, pour ce qui sert a tous, dans `docs/PIEGES.md`.

## Session de test (Set unique, depuis le 2026-12-03)

Fx teste Compost dans un seul Set, toujours le meme, sur le M2 :
`C:\PROJETS\0_TOOLS\Compost test Project\Compost test.als` (Live 12.4.16 Suite, 120 BPM).

| Piste | Devices | Mode | Role (canal) |
|---|---|---|---|
| Basse | Compost.amxd, Bassic | Pupitre | Basse (1) |
| Accords | Compost.amxd, Grand Piano | Chef | Accords (2) |
| Arpege | Compost.amxd, Plucked Keys | Pupitre | Arpege (3) |
| Melodie | Compost.amxd, Lead Thing | Pupitre | Melodie (4) |

Regles :
- Chaque etape qui ajoute un role ou un reglage a ecouter met ce Set a jour (piste ajoutee, pas de nouveau Set) et le
  dit dans NOTES.md. On ne cree pas d'autre Set d'ecoute.
- Le device `m4l/Compost.amxd` doit etre a jour dans la User Library
  (`Documents\Ableton\User Library\Presets\MIDI Effects\Max MIDI Effect\Compost.amxd`). Vu le 2026-12-03 : la copie du
  M2 datait de la 0.1.0 (menu Role a deux valeurs, Basse et Accords) alors que le plugin etait en 0.1.5 ; remplacee par
  celle de main (ancienne copie gardee en `.bak-0.1.0`). Le Software Center ne pose que le VST3 : il doit aussi poser
  le device (a faire, chaine 4).
- Construit par Claude via AbletonLiveMCP (pistes creees, devices charges un appel par geste, Mode et Role regles
  par les parametres du device), lecture verifiee : les quatre pistes sortent du son.

## Template de test complet (0.1.10, a monter dans le Set de test le 2026-12-04)

Demande de Fx du 04/12 : un Set de test complet, avec des sons de synthe adaptes a chaque partie, pour un vrai test
avant ses reviews. Sons faits avec les instruments de Live 12 Suite (Drift, Wavetable, Drum Rack) et reglages ecrits
ici, pour ne dependre d'aucun preset dont le nom pourrait changer. 120 BPM, 4/4 (la batterie ne joue qu'en 4/4).

| Piste | Devices (dans l'ordre) | Mode | Role (canal) | Son vise |
|---|---|---|---|---|
| 1 Accords (chef) | Compost.amxd, Wavetable, Reverb | Chef | Accords (2) | Pad doux et large |
| 2 Basse | Compost.amxd, Drift, Saturator | Pupitre | Basse (1) | Basse ronde, attaque nette |
| 3 Arpege | Compost.amxd, Drift, Echo | Pupitre | Arpege (3) | Pluck court |
| 4 Melodie | Compost.amxd, Drift, Reverb | Pupitre | Melodie (4) | Lead chantant |
| 5 Batterie | Compost.amxd, Drum Rack (kit 909 ou 808 de la Core Library), Glue Compressor | Pupitre | Batterie (10) | Kit electro |
| 6 Clavier (facultatif) | entree MIDI du clavier, sortie vers la piste 4 | - | - | Voir les notes jouees sur la portee |
| A Reverb | Hybrid Reverb, 30 % humide | retour | - | Espace commun |
| B Echo | Echo 1/8 pointee, 25 % | retour | - | Profondeur de l'arpege et du lead |

Reglages des sons (point de depart, a ajuster a l'oreille) :
- Accords, Wavetable : osc 1 table "Basics" en scie, osc 2 une octave dessous a -6 dB ; filtre passe-bas 12 dB vers
  1,5 kHz, peu de resonance ; enveloppe d'amplitude attaque 300 ms, relache 1,2 s ; unison 3 voix, desaccord faible ;
  Reverb 25 % ; envoi A -10 dB. Volume -10 dB (le pad reste derriere).
- Basse, Drift : forme scie + sous-oscillateur ; filtre passe-bas 24 dB vers 600 Hz, enveloppe de filtre courte
  (decroissance 200 ms, quantite moyenne) ; amplitude attaque 2 ms, relache 80 ms ; mono, glide coupe ; Saturator
  doux (drive 4 dB). Volume -6 dB, aucun envoi.
- Arpege, Drift : forme carree ou impulsion etroite ; filtre passe-bas vers 2,5 kHz, enveloppe de filtre rapide
  (decroissance 150 ms) ; amplitude attaque 1 ms, decroissance 250 ms, maintien 0 ; Echo 1/8 pointee, 20 % ; envoi B
  -12 dB. Volume -12 dB.
- Melodie, Drift : scie + carree melangees, filtre vers 3 kHz ; amplitude attaque 15 ms, maintien plein, relache
  300 ms ; vibrato leger (LFO 5 Hz sur la hauteur, quantite faible) ; Reverb 15 % ; envoi A -8 dB. Volume -7 dB.
- Batterie, Drum Rack : un kit 909 ou 808 de la Core Library. Les pads de Live commencent a C1 = 36 : kick 36,
  cercle 37, caisse claire 38, clap 39, charley ferme 42, charley au pied 44, charley ouvert 46, crash 49, ride 51,
  toms 45 et 50 (carte General MIDI que Compost envoie) ; verifier que chaque son tombe sur le bon pad et deplacer
  ceux qui manquent. Le Drum Rack ecoute tous les canaux (la batterie sort sur le 10). Glue Compressor leger.
  Volume -6 dB.
- Ecoute (le petit son interne de Compost) : a 0 % sur toutes les pistes (les synthes jouent).

Monter le Set : depuis une conversation de l'application de bureau sur le M2 (AbletonLiveMCP), comme le 03/12 :
pistes et devices un appel par geste, Mode et Role par les parametres du device ; la piste Batterie se met en Batterie
dans la fenetre de Compost (le menu Role du device n'a pas encore ce choix : etape W de la chaine 5). Garder l'ancien
Set en copie (`Compost test 0.1.5.als`).

## Test complet de la 0.1.10 (avant les reviews de Fx)

A faire dans le template ci-dessus, en notant pour chaque point : ce qui marche, ce qui gene, ce qui manque. Les
reviews se collent ensuite dans la conversation DROZ LAB (ou dans la boucle) ; Claude les recopie dans DECISIONS.md
avant de lancer la chaine 5.

1. Progression (chef) : la liste Progressions, clic = entendre et essayer, reclic = garder ; le curseur Commune ->
   Rare ; le de ; les menus Style et Un peu de ; Accords (longueur), Sons, Duree. Ecouter si la progression change
   bien et si le geste est clair.
2. Une case : clic sur un accord du cycle, le selecteur (suggestions, accords du mode, emprunts), essayer, garder,
   liberer ; taper un chiffrage. Clic sur une tete de note : on l'entend seule.
3. Accords : Motif (menu par familles), Conduite des voix (Classique / En bloc), Notes communes (Tenues / Rejouees).
4. Basse : Jeu (tenue, pulsee, fondamentale-quinte, octaves, marchante), Approche ; puis avec la batterie, Basse et
   kick sur Suit puis Evite (le jeu de basse doit etre autre que Suivre le motif).
5. Arpege : ordre, vitesse, octaves, gate, redemarrage.
6. Melodie : densite, ambitus, phrase, ornements ; la melodie ressort-elle au-dessus du pad ?
7. Batterie (nouveau 0.1.10) : chaque style du menu Patron (house, techno, rock, funk, boom bap, trap, drum and bass,
   reggae, dembow, bossa, shuffle, jazz) ; Remplissage 4, 8, Cycle (crash et kick au temps suivant) ; la portee de
   percussion du pupitre (la case jouee en orange) ; "Glisser la batterie" vers une piste avec un Drum Rack.
8. Pupitres : sur un pupitre, changer un reglage de son role, verifier que le chef et les autres pupitres du meme role
   suivent ; Role sur le curseur a 5 crans ; jouer au clavier sur la piste 4 et voir les notes sur la portee.
9. Emplacements 1 a 8 : ranger deux ambiances, passer de l'une a l'autre en lecture.
10. Taille 100, 125, 150, 200 % et coin ; tonique, gamme (modes du plus sombre au plus lumineux), Chiffrage.
11. Transport : arret, boucle, saut de position, changement de tempo : aucune note pendue.
12. Fermer et rouvrir le Set : tout revient (role Batterie compris).
13. Ce qu'il manque le plus pour composer (priorites pour la chaine 5).


## Etape AK : messages de controle et ducking MIDI (0.1.29, a faire dans le Set de test)

But : verifier que les CC de Compost arrivent au synthe et que la pompe (ducking) tombe sur le kick. Rien ne sort tant
qu'aucun reglage n'est tourne (un Set d'avant sonne pareil).

Ce qu'on sait avant d'essayer (aide d'Ableton, "Using MIDI CC in Live", lue le 05/12) : les instruments de Live ne
repondent pas aux CC envoyes sur une piste ; des plugins tiers oui (souvent clic droit sur un reglage, apprentissage
MIDI). Live garde les CC recus dans l'enveloppe "MIDI Ctrl" d'un clip. Le device Max for Live "Expression Control"
(Live Suite) branche la molette de modulation (CC 1) sur n'importe quel reglage d'un device : c'est le chemin le plus
simple pour un instrument de Live. A verifier : qu'il voit bien le CC 1 qui sort de Compost dans `vst~` (device
`m4l/`), et que Live importe les CC d'un clip glisse en enveloppe.

1. Piste Accords (device Compost du Set, chef, joue Accords, synthe derriere dans la meme piste) et piste Batterie
   (pupitre Batterie, patron house). Lecture.
2. Accords, "Plus", puis "CC" : Ducking 60 %, CC 1 Modulation. Sur la piste : Expression Control apres le device,
   source Modwheel, cible le volume (ou le gain d'un Utility) du synthe, plage 0 a 100 %. On doit entendre la nappe
   s'effacer a chaque kick et revenir avant le suivant. Avec un synthe tiers : CC 11 Expression ou 7 Volume, sans
   Expression Control.
3. Muet de la batterie (x sur sa portee) : la pompe s'arrete. La rallumer : elle revient.
4. Courbe Tension (energie de la partie sur Haute, puis Calme) sur le CC 74 Brillance branche au filtre : le filtre
   s'ouvre sur les cases tendues. Montee : le filtre s'ouvre sur tout le cycle et retombe a la reprise. Vague : un
   balancement d'une mesure.
5. "Tous les roles" sur une seule piste : chaque role sur son canal (basse 1, accords 2, arpege 3, melodie 4).
6. Glisser le clip des Accords dans une piste : ouvrir l'enveloppe "MIDI Ctrl" du clip, le CC y est-il ?
7. Sans synthe : Ecoute a 30 %, Accords en CC 11 et ducking 100 % : la pompe s'entend dans le casque.
8. Arret, boucle, saut : la valeur revient a son niveau sans ducking a l'arret ; rien ne reste baisse.
9. Export audio de 8 mesures (hors temps reel) : la pompe tombe au meme endroit qu'a l'ecoute.

Noter : ce qui marche, ce qui gene (temps de retour d'une croche : trop court, trop long ?), le CC le plus utile.

## Etape AL : batterie hors 4/4 (0.1.30, a faire dans le Set de test)

But : verifier que Compost lit la signature de Live et que la batterie joue dans la vraie mesure.

1. Piste Accords (chef) et piste Batterie (pupitre Batterie, patron Rock simple). Ecoute a 30 % ou un Drum Rack.
2. Signature de Live a 7/8 (en haut a gauche). Lecture : la batterie joue un 7/8 (kick, caisse, kick, caisse sur sept
   croches) ; la portee de batterie ecrit "Mesure 7/8 : joue "Rock 7/8"".
3. Basse (jeu Pulsee) et Basse et kick sur Suit : une note de basse sur chaque kick.
4. Passer a 3/4, puis a 6/8 (meme duree) : la batterie change de patron (rock 3/4, puis ballade 6/8) ; les accords
   restent un par mesure.
5. Patron Valse 3/4 en 4/4 : il joue un patron de 4/4 et le dit. En 2/4 : la batterie se tait et le dit.
6. 12/8 : slow blues ; 5/4 : choisir Jazz 5/4 (3 + 2).
7. Glisser le clip de la batterie en 7/8 : le clip tombe sur la grille de Live.

Noter : les patrons qui sonnent juste, ceux qui manquent (remplissages hors 4/4 ?), le rendu des lignes en 7/8.


## Etape AM : pitch bend de la melodie, lettres de la forme (0.1.31, a faire dans le Set de test)

But : verifier qu'un synthe sans portamento glisse d'une note a l'autre, que la molette revient toujours au centre, et
que les lettres de la forme se lisent sur la portee.

1. Piste Accords (chef), piste Melodie (pupitre Melodie) vers un synthe mono sans portamento (Analog, Wavetable en Mono
   avec Glide a 0, ou un plugin tiers). Melodie : Densite Noires, Notes repetees Liees.
2. Melodie, "Plus" puis "Regler" : Pitch bend sur ±2 demi-tons. Regler la molette du synthe sur ±2 aussi (s'il ne
   comprend pas le RPN). Lecture : les pas d'un ton glissent jusqu'a leur note ; les sauts plus grands partent de 2
   demi-tons en dessous ou au-dessus (petit "scoop").
3. Mettre le synthe et Compost a ±12 : chaque saut glisse en entier, en une double croche. Toutes les notes arrivent
   justes (accordeur de Live sur la piste du synthe).
4. Arreter la lecture en pleine glissade, puis relancer : le synthe joue juste (molette au centre). Pareil en coupant
   la Melodie (x), en eteignant Pitch bend, en desactivant Compost (bouton de Live).
5. Glisser le clip de la Melodie dans une piste : la molette est dans le clip (enveloppe Pitch Bend de Live), elle finit
   au centre.
6. Forme aaba, Phrase 4 : au-dessus de la portee de la melodie, "A a a b" puis "A' a a b". Sentence : "A a a b".
   Egale : "A", "A'" seulement.

Noter : l'etendue qui sonne le mieux, si la double croche est trop courte ou trop longue, si le synthe a compris le RPN.


## Etape AN : role Nappe (0.1.32, a faire dans le Set de test)

But : verifier que la nappe tient les accords en notes longues, larges et liees, sur son canal, et que le device Max la
choisit.

1. Piste Accords (chef). Nouvelle piste MIDI avec Compost (ou le device Max refait, `m4l/Compost.amxd`), Mode Pupitre,
   en haut "joue" : Nappe (device : Role Nappe). Apres lui, un synthe de pad (Wavetable, preset "Pad", attaque lente).
2. Lecture : un accord tenu par case, 4 voix ; les notes communes (la et do de i a VI) continuent sans etre rejouees.
   Sur la portee Nappe du chef (sous les Accords), les rondes liees.
3. Ouverture : Serree, Ouverte, Large. Le pad s'ouvre ; chaque voix bouge peu d'un accord a l'autre. Voix 6 : plus riche.
4. Motif : Par accord (le pad repart a chaque accord, un souffle avant), Par mesure (avec des accords de 4 mesures, il
   repart a chaque barre). Place Au-dessus : une octave plus haut.
5. Chef en Sortie "Tous les roles" : la nappe sort au canal 5. Une piste qui ecoute ce canal (Port MIDI ou routage de
   Live) la joue seule. Le haut-parleur de la portee Nappe la fait taire.
6. Device Max : passer le Role de Nappe a Batterie puis a Accords : la piste suit (Nappe et Batterie ne jouent jamais
   ensemble). Arreter la lecture : plus aucune note ne tient.
7. Glisser le clip de la Nappe dans une piste : ses notes longues.

Noter : l'ouverture qui sonne le mieux, la respiration en Par accord (trop courte ?), la place par rapport a la melodie,
un reglage qui manque (octave, etendue, nappe propre a chaque partie de la forme ?).

## Etape AO : role Contrechant (0.1.33, a faire dans le Set de test)

But : verifier que le contrechant repond a la melodie (il bouge quand elle tient, va a l'oppose, ne la double pas), sur
son canal, et que le device Max le choisit.

1. Piste Accords (chef), melodie posee (densite Blanches pour lui laisser de la place). Nouvelle piste MIDI avec Compost
   (ou le device Max refait, `m4l/Compost.amxd`), Mode Pupitre, en haut "joue" : Contrechant (device : Role
   Contrechant). Apres lui, un synthe doux et different de celui de la melodie (cor, violoncelle, Wavetable "Soft").
2. Lecture : Complementaire (defaut) : quand la melodie tient une blanche, le contrechant bouge ; quand elle avance, il
   tient. Sur la portee Contrechant du chef (sous la Melodie), ses notes.
3. Jeu : Notes longues (une note par accord, la tierce ou la septieme), Reponse (seulement dans les silences et les notes
   longues de la melodie : une question, une reponse). Place Dessus : il passe au-dessus de la melodie (descant).
4. Contraire : 0 % puis 100 % : a 100 %, quand la melodie monte, il descend presque toujours.
5. Critique visible : un voyant sur sa portee si une quinte ou une octave parallele reste (rare : il les evite).
6. Chef en Sortie "Tous les roles" : le contrechant sort au canal 6. Le haut-parleur de sa portee le fait taire.
7. Device Max : passer le Role de Contrechant a Nappe puis a Batterie puis a Melodie : la piste suit (un seul de
   Batterie, Nappe, Contrechant a la fois). Arreter la lecture : plus aucune note ne tient.
8. Glisser le clip du Contrechant dans une piste : ses notes.

Noter : le jeu qui sonne le mieux, la place (dessous, dessus), s'il gene la melodie, un reglage qui manque (densite,
registre en octaves, imitation de la melodie, contrechant propre a chaque partie de la forme ?).

## Etape BH : micro-tonalite (0.1.43, a faire dans le Set de test)

Un synthe MPE sur la piste qui recoit le chef (Live : Wavetable ou Drift, "MPE" allume dans le menu de l'appareil ; ou
Vital, Surge XT). Compost en Chef, Sortie "Tous les roles" ou "Son role" (Accords), Ecoute a 0.
1. Preferences (roue) > Accordage = Juste, Sortie micro-tonale = MPE. Lecture.
   - [ ] Les accords tenus sonnent plus "calmes" (moins de battements) qu'en Tempere ? Le ii est-il plus dur ?
   - [ ] Aucune note pendue a l'arret, au saut de boucle, en repassant en Tempere ?
2. Accordage = 19 pas, puis 31 pas : comparer avec Tempere sur la meme boucle.
3. Une piste Basse (pupitre) sur un synthe mono sans MPE : Sortie micro-tonale = Molette par canal.
   - [ ] La basse est-elle juste ? (Un synthe dont la molette n'est pas a +/-2 : le regler a 2.)
4. A noter : quel accordage garder pour un live, et si un clip glisse devrait garder l'accordage.
Ecoute sans Live : `recettes/ecoute/mp3/bh-accordages.mp3` (la meme boucle tempere, 19 pas, 31 pas, juste).
