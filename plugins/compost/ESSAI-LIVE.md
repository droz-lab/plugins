# Essai de Compost dans Ableton Live

A jour pour la 0.1.44 (08/12/2026). Un seul Set d'ecoute, toujours le meme. Noter chaque reponse a cote de sa question,
meme "ca ne marche pas". Les retours se collent dans la conversation DROZ LAB ; Claude les recopie dans `DECISIONS.md`
et en fait l'etape CB de `paliers/CHAINE-8.md`.

## Installer (une fois par version)

1. Live ferme. Droz Software Center > Compost > Installer (ou la Release `compost-v0.1.44`, `Compost-Setup.exe`).
2. Rien a copier : l'installeur pose le device `Compost.amxd` et le Set `Compost 8 voix.als` dans la User Library de Live
   (`Presets\MIDI Effects\Max MIDI Effect\` et `Templates\`). Absents (compte Windows sans droits, disque reseau) : les
   copier la depuis `plugins/compost/m4l`. Installer aussi Humus.
3. Live > Preferences > Plug-ins > Rescanner. La version se lit dans le titre des Preferences de Compost (roue en haut a
   droite) : "Preferences · v0.1.44".

## Partir du Set pret a jouer : `Compost 8 voix`

Pour qui installe Compost et veut jouer sans rien cabler. Il faut Live 12.4 ou plus avec Max for Live (Suite), Humus et
Canopee. Le Droz Software Center (0.8.0) a une carte pour ce Set : elle installe le tout, puis l'ouvre.

- Nouveau morceau : navigateur de Live > Templates > `Compost 8 voix`. Live ouvre un Set sans titre, l'original reste intact.
- Dans un morceau deja ouvert : glisser `Compost 8 voix` du navigateur vers la zone vide a droite des pistes.
- Lecture : les huit voix jouent (Psytrance, 145 BPM). Piste Batterie, bouton Ouvrir du device : c'est le chef, tout s'y
  choisit. Poser un preset met Live a son tempo et dans sa gamme ; boutons Tempo et Gamme du device pour couper.
- Retour C, `Queues Canopée` : l'echo et la reverbe du preset Dub de Canopee, sans le son direct. Ferme au depart ; monter le
  depart C d'une piste pour la jeter dedans. Sans Canopee, Live le signale et le reste joue.
- Un Set modifie se garde sous un autre nom : la version suivante de Compost remplace celui-ci.

Fabrique hors de Live par `m4l/fabriquer_set.py` (mode d'emploi en tete du fichier).

## Mapper un reglage de Compost

1. Device Compost > Configurer : la fenetre s'ouvre. Toucher les reglages voulus : chacun prend un potard sur le device (32 au plus).
2. Terminé. La croix d'un potard, visible pendant Configurer, rend sa place.
3. Live, Ctrl+M : cliquer ce potard, bouger le controleur. Pour une automation : clic droit > Afficher l'automation.

Un seul potard pour plusieurs reglages : les macros (fenetre > roue > Assigner), potards Macro 1 a 8 du device.

## Le Set de test

Depuis le 08/12 sur Backup : `C:\PROJETS\0_TOOLS\Compost test Project\Compost test.als` (Live 12 Suite, 120 BPM, 4/4).
L'ancien Set du M2 (meme chemin, 0.1.10, quatre roles) n'est plus tenu a jour.

| Piste | Devices | Device : Mode, Role | Canal | Son |
|---|---|---|---|---|
| 1 Accords (chef) | Compost.amxd, E-Piano Classic | Chef, Accords | 2 | piano electrique |
| 2 Basse | Compost.amxd, Basic Analog Bass | Pupitre, Basse | 1 | basse analogique |
| 3 Arpege | Compost.amxd, Basic Vintage Pluck | Pupitre, Arpege | 3 | pluck |
| 4 Melodie | Compost.amxd, Lead Thing | Pupitre, Melodie | 4 | lead |
| 5 Batterie | Compost.amxd, 909 Core Kit | Pupitre, Batterie | 10 | 909 (carte General MIDI, kick 36) |
| 6 Nappe | Compost.amxd, Analog Soft Pad | Pupitre, Nappe | 5 | pad |
| 7 Contrechant | Compost.amxd, Cello Strings | Pupitre, Contrechant | 6 | violoncelle |
| A Reverb, B Delay | retours du Set par defaut | - | - | - |

### Le Set a jour : `Compost test 0.1.50.als` sur Backup, tout en Humus (31/12/2026)

Le Set d'ecoute de Fx est `C:\PROJETS\0_TOOLS\Compost test Project\Compost test 0.1.50.als` sur **Backup** (152 BPM),
avec Compost 0.9.1, Humus 0.11.0 et Canopee 0.1.0. La copie de M2 (30/12) est plus ancienne. Le tableau ci-dessus decrit
l'ancien Set. Huit pistes, une par role, sans piste en double (demande de Fx) : `Compost.amxd` puis Humus.

| Piste | Role de Humus | Son pose (preset Psytrance, envoye par Compost) |
|---|---|---|
| Batterie (chef) | Batterie | `humus-psytrance-batterie`, kit `orbite` |
| Basse | Basse | `humus-psytrance-basse` (Volume a 0 dB, les autres a -6 dB) |
| Nappe | Nappe | `humus-psytrance-nappe`, puis Canopee **eteinte** |
| Accords | Accords | `humus-psytrance-accords` |
| Arpege | Arpege | `humus-psytrance-arpege` |
| Melodie | Melodie | `humus-psytrance-melodie` |
| Contrechant | Contrechant | `humus-psytrance-contrechant` |
| FX | FX | `humus-psytrance-fx` |
| C-Queues Canopee (retour) | - | Canopee, style Dub, « Queues seules » ; departs C fermes |

Les huit pistes sont actives (Accords, Arpege et Contrechant etaient coupes dans la version d'avant).

Deux essais Canopee, pas encore ecoutes :
1. Piste Nappe, allumer Canopee (style Techno).
   - [ ] La nappe se creuse-t-elle a chaque kick ? (La Nappe de Humus a deja sa propre pompe : a comparer.)
2. Monter le depart C d'une piste, par exemple Melodie.
   - [ ] N'entend-on que le delai et la reverbe sur le retour ?

Copie du Set d'avant : `Backup\Compost test 0.1.50 [avant mise a jour 2026-12-31].als`.

Sons de l'ancien Set : presets de la Core Library de Live 12 Suite, rien de tiers. Ecoute (le son interne de Compost) a 0 % partout.

Regles :
- Une etape qui ajoute un role ou un reglage a ecouter met ce Set a jour (piste ajoutee, pas de nouveau Set) et le dit
  dans `NOTES.md`.
- Le device decide du Mode et du Role (ses menus font foi) ; un changement fait dans la fenetre de Compost n'y remonte
  pas.
- Monte par Claude via AbletonMCP (Remote Script AbletonMCP sur Backup, telemetrie coupee) : pistes, devices et
  parametres un appel par geste. Le serveur MCP `compost` (outils `generer_progression`, `critiquer_composition`...) est
  branche sur le meme poste (`outils/mcp/LISEZMOI.md`).

## Essai de la 0.1.44 : l'interface epuree et la chaine 7

Rien de la chaine 7 (BA1 a BH) n'a encore ete essaye dans Live : c'est le plus urgent. Ouvrir la fenetre du chef
(bouton Ouvrir du device de la piste 1), lecture.

1. Les sept roles jouent (ou en ajoutant des voix par "+ Ajouter une voix" sur le chef).
   - [ ] Chaque piste sort du son, calee au clic ? Le chef montre une bulle "6" (pupitres vus) a cote d'Instance ?
   - [ ] Une note reste-t-elle pendue a l'arret, en boucle, au changement de tempo ?
2. En-tete d'une ligne : Instance, Joue, Preset, Changements (Direct, Mesure, Cycle), Taille %, Ecoute, roue.
   - [ ] Lisible de loin a 100 % ? Taille 125 / 150 / 200 et le coin : rien ne se chevauche ?
   - [ ] Changements = Mesure puis Cycle : une nouvelle progression attend-elle bien la barre ou le cycle ?
3. Ligne Morceau : Tonalite, Progression (ouvre la banque), curseur Presets, de. Ligne Parties : forme, Energie,
   Enchainer.
   - [ ] La banque (styles en pastilles, recherche, Fonctions) se lit-elle ? Le curseur Presets est-il un bon geste ?
   - [ ] Forme Couplet-Refrain, Enchainer allume : les parties se suivent au bout de leur cycle ?
4. Partition : chaque voix dans sa couleur, l'aigu en haut ; M, S, la croix ; clic sur un nom = cette voix seule.
   - [ ] Figures de notes, armure, batterie sur cinq lignes sans tetes qui se touchent ?
   - [ ] Le bouton Clip au bout d'une portee glisse un clip juste dans la Session et dans l'Arrangement ?
5. Une case : clic sur un chiffrage (panneau flottant : duree, motif, saisie), palette d'accords (dans la gamme, hors
   gamme, "+N").
   - [ ] Essayer, garder, liberer (reclic) : le geste est-il clair ?
6. Grille (bouton au coin haut gauche de la partition) : taper `i VI | III VII | iv | V`, Entree ; puis une faute.
   - [ ] La grille devient le cycle ? Le refus dit-il ou est la faute ?
7. Retouche (BE) : glisser un clip de melodie retouche a la main sur la fenetre du chef.
   - [ ] "Retouche : Melodie : n notes du clip" ; la critique et le contrechant se refont ? "Annuler la retouche" revient ?
8. Presets (BF) : Preset > Usine > Un par style (Jazz, Electro, Reggae) ; Sauver... "essai", Tous les roles puis le role
   affiche ; rappeler.
   - [ ] Un preset d'usine sonne-t-il comme son style ? Le preset d'un role ne touche-t-il qu'a ce role ?
9. OSC (BG) : Preferences > OSC Allume, Essai (un recepteur OSC sur 127.0.0.1:9000 si on en a un).
   - [ ] La ligne d'etat dit "OSC vers 127.0.0.1:9000" ; rien ne change au son ?
10. Micro-tonalite (BH) : voir l'etape BH plus bas.
11. Enregistrer le Set, fermer Live, rouvrir.
    - [ ] Roles, reglages, cases, presets et parties reviennent ? Le chef revoit ses six pupitres ?
12. Ce qui gene le plus, ce qui manque le plus pour composer (priorites de la chaine 8).

## Essais des etapes AK a BH (pas encore faits)

Dans le meme Set. Chaque etape dit sa version d'origine ; tout se fait sur la 0.1.44.

## Etape AK : messages de controle et ducking MIDI (0.1.29)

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
2. Accords, "Plus", puis "Messages" : Ducking 60 %, CC 1 Modulation. Sur la piste : Expression Control apres le device,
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

## Etape AL : batterie hors 4/4 (0.1.30)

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


## Etape AM : pitch bend de la melodie, lettres de la forme (0.1.31)

But : verifier qu'un synthe sans portamento glisse d'une note a l'autre, que la molette revient toujours au centre, et
que les lettres de la forme se lisent sur la portee.

1. Piste Accords (chef), piste Melodie (pupitre Melodie) vers un synthe mono sans portamento (Analog, Wavetable en Mono
   avec Glide a 0, ou un plugin tiers). Melodie : Densite Noires, Notes repetees Liees.
2. Melodie, "Plus" puis "Messages" : Pitch bend sur ±2 demi-tons. Regler la molette du synthe sur ±2 aussi (s'il ne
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


## Etape AN : role Nappe (0.1.32)

But : verifier que la nappe tient les accords en notes longues, larges et liees, sur son canal, et que le device Max la
choisit.

1. Pistes 1 Accords (chef) et 6 Nappe du Set de test (device : Mode Pupitre, Role Nappe ; dans la fenetre : Instance
   Pupitre, Joue Nappe), pad derriere.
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

## Etape AO : role Contrechant (0.1.33)

But : verifier que le contrechant repond a la melodie (il bouge quand elle tient, va a l'oppose, ne la double pas), sur
son canal, et que le device Max le choisit.

1. Pistes 1 Accords (chef), 4 Melodie (densite Blanches pour lui laisser de la place) et 7 Contrechant du Set de test
   (device : Mode Pupitre, Role Contrechant ; violoncelle derriere).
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

## Etape BH : micro-tonalite (0.1.43)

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
