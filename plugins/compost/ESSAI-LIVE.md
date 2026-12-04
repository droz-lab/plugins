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

