# Compost - fiche du palier 3 : basse, arpeges et melodie lies aux accords

Statut : cadre le 2026-12-03 par Claude (etape L de la chaine 3, `CHAINE-3.md`), document seul, sans code. Fx n'est
pas derriere l'ecran : ses decisions du 2026-12-03 sont dans `../DECISIONS.md` (qui fait foi) ; ce que Claude a du
trancher est marque SUPPOSE et repris en "Questions pour Fx" (option recommandee en premier). Une session neuve doit
pouvoir partir de cette fiche seule, avec `../DECISIONS.md`, `../NOTES.md`, `PALIER-2.md` et `../savoir/FORMAT.md`.

Ce fichier fait foi pour le decoupage des etapes M, N, O et P (regle de `CHAINE-3.md`).

Avancement : M faite le 2026-12-03 (version 0.1.2, moteur 0.14.0 ; detail et ordre d'ecoute dans `../NOTES.md`,
"Etape M"). N faite le 2026-12-03 (version 0.1.3 ; `../NOTES.md`, "Etape N"). O faite le 2026-12-03 (version 0.1.4, moteur
0.15.0 ; `../NOTES.md`, "Etape O"). P faite le 2026-12-03 (version 0.1.5 ; `../NOTES.md`, "Etape P"). Palier 3
fini cote code ; suite : chaine 4 (`CHAINE-4.md`).

## 1. Intention

En une phrase (decision de Fx du 2026-12-03, `DECISIONS.md`) : la progression du chef nourrit trois nouvelles
parties, une ligne de basse, un arpege et une melodie, chacune liee aux accords case par case, jouee par un pupitre sur
sa piste, et le tout reste deterministe (meme recette, meme graine, memes notes).

Critere de Fx (memoire du projet DROZ LAB sur claude.ai, `areas/generateur-harmonique.md`, hors du depot ; repris ici) : la beaute avant la regle ; tension, relachement
et surprises phrasees ; souvent les chemins les plus simples ; une coherence rythmee entre les voix ; pas de choix
arbitraire. Traduit en exigences pour ce palier :

- chaque note posee a une raison qu'on peut afficher (une regle de la base, avec sa source et son niveau) ;
- les chemins simples d'abord : par defaut, la fondamentale, le pas conjoint, la note commune ; le reste se demande ;
- la surprise est placee (debut de phrase ou de section), pas repandue ;
- les nouvelles parties suivent la grille rythmique deja en place (motifs de jeu d'accords) tant que la rythmique
  n'existe pas (chaine 4).

On s'arrete quand, dans Live, quatre pistes (accords, basse, arpege, melodie) jouent ensemble une progression du
moteur, calees, sans note pendue, avec le Verdict vert et pluginval niveau 5, et qu'une recette ecrite a la main donne
les memes quatre parties par la ligne de commande.

## 2. Ce que disent les sources (lues le 2026-12-03)

Les releves complets, un fait par ligne avec son adresse, sa date de lecture et son niveau (A corpus ou experience, B
convention enseignee, C page isolee ou manuel) : `../recherche/palier3-basse.md`, `../recherche/palier3-arpeges.md`,
`../recherche/palier3-melodie.md`. Les faits deja confirmes au palier 1 sont dans
`../recherche/passe2-D-melodie-rythme-forme-genre.md` (section 2.1). Ici, seulement ce qui decide la conception.

### 2.1 Basse

- Sur un changement d'accord, la basse joue la fondamentale dans 67,9 % des cas (32,7 % sur l'ensemble des notes) ;
  l'arrivee sur le nouvel accord se fait surtout par demi-ton (-1 : 26,75 %, +1 : 20,97 %), puis par ton (+2 : 11,90 %),
  par la quinte (quarte montante : 9,66 %), par note repetee (7,26 %). Corpus FiloBass, 53 646 notes de walking bass
  jazz (Riley et Dixon, ISMIR 2023, https://arxiv.org/pdf/2311.02023). Niveau A, jazz seulement.
- Generateur publie de walking bass : d'abord la note cible (un son de l'accord suivant, la fondamentale dans leur
  reglage), puis le chemin, rempli du temps fort au temps faible ; temps forts sur des sons de l'accord, temps faibles
  sur des notes de la gamme, dernier temps en approche chromatique possible (Dias et Guedes, SMC 2013,
  https://core.ac.uk/download/62725604.pdf). Niveau C (pas d'evaluation d'ecoute).
- Approche au dernier temps avant le changement : chromatique par-dessus ou par-dessous, diatonique, par la quinte, ou
  encadrement ; fondamentale ou quinte aux temps 1 et 3 (pages de pedagogie jazz, niveau C, adresses dans le releve).
- Progression pedagogique de densite : fondamentale a chaque temps, puis fondamentale et quinte, puis arpege, puis
  approches (Yamaha, niveau C). Basse alternee fondamentale et quinte, la quinte souvent dessous (Alternate bass,
  miroir Wikipedia, niveau B).
- Pedale de tonique ou de dominante sous des accords qui changent (Pedal point, miroir Wikipedia, niveau B). Basse de
  lamento 1 b7 b6 5 et sa version chromatique, la basse imposant le renversement des accords (Open Music Theory, Puget
  Sound, niveau B).
- Registre : mi1 (MIDI 28) note la plus grave de la contrebasse (Open Music Theory 2e) et de la basse 4 cordes (Bass guitar, miroir Wikipedia) ;
  limites basses des intervalles pour les voix d'accord, pas pour la basse seule (Sweetwater, niveau B).

### 2.2 Arpeges

- Les noms des ordres different d'un fabricant a l'autre ("Outside-In" de Logic = "Inside Out" de SqHarmony) : un
  ordre se definit par une suite d'indices sur les notes triees du grave a l'aigu (manuels Logic, SqHarmony, Ableton,
  niveau C).
- Ordres documentes : montant, descendant, montant-descendant sans ou avec repetition des extremes, convergent,
  divergent, pivot grave ou aigu (la note pivot revient un pas sur deux, logique de basse alternee), ordre de jeu,
  melange (chaque note une fois par cycle, rebattu). Octaves de 1 a 4 ; gate en pourcentage du pas (plus de 100 % :
  legato) ; redemarrage a chaque note ou a la mesure (Ableton). Vitesses 1/4 a 1/32, pointees et triolets. Niveau C.
- Basse d'Alberti : bas, haut, milieu, haut (indices 0 2 1 2), la note grave tenant lieu de basse (Wikipedia Alberti bass,
  Puget Sound, niveau B) ; autour du do central (Pressbooks Solfege, niveau C). Picking Travis : le pouce alterne deux notes graves sur chaque noire,
  les aigus sur les contretemps (niveau C).
- Dans un accord brise, la note la plus grave du groupe fixe le renversement (MyMusicTheory, niveau C).
- Aucune source ouverte trouvee pour l'enchainement d'un arpege a l'accord suivant "au plus proche" : on reprend la
  regle de proximite deja dans la base (`savoir/regles/voix.json`), en SUPPOSE.

### 2.3 Melodie

Deja confirme au palier 1 (passe2-D) : proximite des hauteurs, retour apres un saut (regression vers le milieu,
von Hippel et Huron 2000), pas conjoints plutot descendants et sauts plutot montants (Vos et Troost 1989), attraction
melodique de Lerdahl, modele de Temperley (hauteur centrale, ambitus, proximite), echecs des melodies generees de
Pearce et Wiggins 2007 (chromatisme, grands intervalles, tessiture qui derive, phrases qui ne finissent pas sur la
tonique ; dans les chorals de reference, 57 intervalles sur 9 042 depassent la quinte, ambitus moyen 11,8 demi-tons).

Nouveau (releve `palier3-melodie.md`) :

- Notes etrangeres a l'accord : definitions par la facon d'arriver et de partir (passage, broderie, appoggiature,
  echappee, retard, anticipation, pedale) ; appoggiature et retard sur temps fort, echappee et anticipation sur temps
  faible (Open Music Theory, "Embellishing tones", niveau B).
- Part des sons de l'accord : 81 % dans les themes de Mozart et Beethoven (corpus TAVERN, Hu et Arthur, niveau A),
  environ quatre sur cinq dans la chanson bresilienne (corpus MPB, CC BY 4.0, niveau A), 58 % dans les solos bebop,
  presque egal sur tous les temps (Bunks, Dixon, Di Giorgi 2025, niveau A). Aucun chiffre publie trouve pour la part
  des sons de l'accord sur temps fort et temps faible dans la chanson : a mesurer (CoCoPops ou MPB).
- Phrases : 4 ou 8 mesures le plus souvent ; a la fin d'une phrase, V va a I avec une probabilite de 0,89 contre 0,47
  ailleurs ; 72 % des phrases de fin de section finissent sur une ronde ou plus (POP909, Dai et al. 2020, niveau A).
  Plus de la moitie des phrases se repetent tout de suite ; dans 79 % des chansons, 15 a 35 % de la duree est du
  materiel nouveau ; la surprise est la plus forte en debut de section, la plus faible au milieu des phrases (Dai et
  al. 2022, niveau A).
- Cadence : parfaite, la melodie finit sur 1 venant de 2 ou de 7 ; demi-cadence, 1 7 ou 3 2 sur V. Periode et phrase
  (sentence) (Open Music Theory, niveau B).
- Arche melodique : moyenne des hauteurs par position sur environ 20 000 phrases de chansons folkloriques occidentales, "compatible"
  avec une arche, beaucoup d'exceptions (Huron 1996, niveau A, article primaire non ouvert).
- Lignes de notes guides (tierces et septiemes, la septieme descend d'un demi-ton vers la tierce de l'accord suivant
  dans ii V I) : Smither, Music Theory Online 25(2), 2019, niveau B.
- Methode de generation sous contraintes : les chaines de Markov sous contraintes (Pachet, Roy et Barbieri, IJCAI 2011)
  garantissent exactement des notes imposees (premiere, derniere, notes de cadence) en gardant les probabilites du
  modele, sans boucle d'essais, en O(L n^2). Niveau C (methode publiee).
- Donnees pour des statistiques plus tard : MPB en CC BY 4.0 (la plus sure) ; HookTheory en CC BY-NC-SA 3.0 (non
  commercial, a eviter pour des tables livrees) ; CoCoPops, POP909, TAVERN : licence non verifiee.

## 3. Ordre de construction (choisi par Claude, Fx laisse le choix)

1. Basse d'abord (M, N), parce que :
   - elle existe deja (la voix grave de la conduite) : on l'enrichit sans casser ; par defaut le son ne change pas ;
   - la methode "cible puis chemin" (Dias et Guedes) est celle qu'on reprend pour la melodie : on l'ecrit une fois
     dans le moteur (module `lignes`), sur le cas le plus simple, une voix qui ne descend jamais sous la conduite ;
   - les donnees sont les meilleures (corpus FiloBass, niveau A) et la basse porte le plus l'harmonie a l'oreille.
2. Arpeges avec la basse (M, N), parce que c'est une extension directe des motifs de jeu (ils ne font que choisir,
   dans un ordre, les notes de l'accord deja realise) : peu de risque, gain d'ecoute immediat, et c'est la meme page de
   reglages de role dans le plugin.
3. Melodie ensuite (O, P), parce qu'elle s'appuie sur ce qui precede : la note cible et les notes de passage du module
   `lignes`, la grille rythmique du motif, et la critique entre voix extremes (basse contre melodie). C'est la partie
   la plus risquee (les melodies generees echouent vite, Pearce et Wiggins 2007) : elle part la derniere, avec le
   squelette le plus simple d'abord.
4. Chaine 4 (annoncee, section 8) : roles et voix elastiques, puis rythmique, dans l'ordre voulu par Fx.

## 4. Architecture

### 4.1 Moteur : un module `lignes`

Nouveau fichier `moteur/include/compost/lignes.h` (bibliotheque sans JUCE, comme le reste). Entree commune : une
`Composition` (accords, chiffrages, realisation des voix) et la grille du motif (`MotifCompile`). Sortie commune : des
`NoteRythmee` (meme type que `rythmer`, dates en noires), donc memes exports. Dans le plugin, ces notes ne se lisent
pas telles quelles sur le fil audio : voir 4.5.

- `ligneDeBasse (base, composition, reglagesBasse)` : pour chaque case, la cible a la classe de hauteur de la voix
  grave de la realisation (elle porte le renversement choisi par la conduite des voix), transposee a l'octave la plus
  proche de la note precedente dans le registre de la basse ; puis le chemin jusqu'a la cible suivante selon le jeu
  choisi. Le renversement ne change jamais. La voix grave realisee peut monter au-dessus du registre d'une basse (do4
  dans la recette rock-pop-folk, la tessiture d'`ecriture-libre` va de fa2 a sol5) : d'ou la transposition. SUPPOSE :
  la critique des quintes et octaves porte sur la hauteur jouee par la basse, pas sur la voix realisee ; a ajouter a
  l'etape M (une ligne de basse posee est re-critiquee contre les voix d'accord).
- `arpeger (base, composition, reglagesArpege)` : les notes de l'accord realise (les voix choisies), un ordre defini
  par indices, une vitesse, des octaves, un gate, un redemarrage.
- `melodie (base, composition, reglagesMelodie)` (etape O) : squelette de sons de l'accord sur les temps forts,
  remplissage par notes etrangeres de type connu, phrases, cadence, contour.
- Hasard : la cle du hasard a compteur a deja un champ `role` (`hasard.h`). SUPPOSE : role 1 = basse, 2 = arpege,
  3 = melodie, avec de nouveaux usages numerotes a la suite (4 et plus). Attention : cette numerotation du hasard n'est pas celle du
  reglage `role` du plugin (index 0 Basse, 1 Accords). L'harmonie (role 0) ne tire rien de plus : une
  recette existante donne les memes accords et la meme conduite, a l'octet.

### 4.2 Recette

Nouvelle section facultative `roles` (format `recette` 1 garde : un champ absent = comportement d'avant, export a
l'octet). Exemple :

```json
"roles": {
  "basse":   { "jeu": "fondamentale-quinte", "approche": "diatonique", "registre": ["mi1", "sol3"] },
  "arpege":  { "ordre": "montant", "vitesse": "1/16", "octaves": 1, "gate": 0.8, "redemarrage": "accord", "voix": "haut" },
  "melodie": { "densite": "croches", "ambitus": 12, "phrase": 4, "registre": ["do4", "sol5"] }
}
```

Exports : une piste MIDI par role pose (canal = table role vers canal, section 5), une portee MusicXML par role. Sans
`roles`, `export.pistes` (`une` ou `voix`) garde son sens et ses canaux (fichiers d'avant a l'octet). Avec une basse
posee, la piste Accords ne garde que les voix au-dessus de la voix grave (pas de doublon de la basse), quel que soit
`export.pistes` ; `voix` continue de separer ces voix une par piste.
Ligne de commande et serveur MCP lisent la meme section (outil `composer` existant ; un outil `expliquer_note` qui rend
la regle de chaque note est un plus, pas une condition).

### 4.3 Regles de la base

Chaque regle nouvelle a un identifiant, une source lue, un niveau de la base et un test (`savoir/regles/lignes.json`,
test `lignes`). Les niveaux de la base sont P (prouve), C (convention), I (imaginaire personnel, signe Fx)
(`savoir/FORMAT.md`) ; A, B, C entre parentheses rappellent le niveau du releve. Rien de non verifie ne devient
regle : ce qui est seulement suppose reste SUPPOSE dans le code, ou devient I quand Fx le signe. Liste prevue
(identifiants definitifs a l'etape qui les code) :

| Identifiant | Ce qu'elle dit | Source | Niveau |
|---|---|---|---|
| `basse-cible` | la note du premier temps d'une case a la classe de la voix grave realisee (choix de conception ; FiloBass ne mesure que la fondamentale : 67,9 %) | FiloBass (A) ; Dias et Guedes (C) | I a signer, SUPPOSE d'ici la |
| `basse-jeu` | jeux, du plus simple au plus dense : suivre le motif (0.1.0), tenue, pulsee, fondamentale-quinte, octaves, marchante | Yamaha (C) ; Alternate bass (B) ; disco, talkingbass (C) | C |
| `basse-approche` | la derniere note avant une cible : aucune, diatonique, par la quinte, chromatique ; poids du corpus en jazz | FiloBass (A) ; pages jazz (C) | P en jazz, C ailleurs |
| `basse-chemin` | temps forts sur des sons de l'accord, temps faibles sur des notes de gamme | Dias et Guedes ; pages jazz (C) | C |
| `basse-registre` | borne basse mi1 (MIDI 28) ; borne haute sol4 (MIDI 67, Dias et Guedes) ; octave de la cible au plus proche | Open Music Theory (B) ; Dias et Guedes (C) | C ; borne haute plus basse (sol3) en SUPPOSE |
| `basse-pedale` | tonique ou dominante tenue sous plusieurs accords, sans compter de faute | Pedal point (B) | C |
| `arpege-ordre` | un ordre = une suite d'indices sur les notes triees | Logic ; SqHarmony ; Ableton (C) | C |
| `arpege-alberti` | indices 0 2 1 2 | Alberti bass ; Puget Sound (B) | C |
| `arpege-octaves`, `arpege-gate`, `arpege-redemarrage` | parametres d'arpegiateur | Ableton ; Logic (C) | C |
| `arpege-enchainement` | au changement d'accord, partir de la note la plus proche de la derniere jouee | aucune source ouverte ; proximite de `voix.json` par analogie | SUPPOSE dans le code, I si Fx le signe |
| `melodie-squelette` | sons de l'accord sur les temps forts (deduit de la taxonomie d'Open Music Theory, qui ne l'ecrit pas ; faux en bebop, Bunks 2025), notes guides conjointes (Smither 2019, B) | Open Music Theory ; Smither 2019 | I a signer, SUPPOSE d'ici la ; notes guides C |
| `melodie-ornement` | une note etrangere est d'un type connu (passage, broderie...) a sa place metrique | Open Music Theory (B) | C |
| `melodie-intervalles` | proximite, retour apres un saut, rien au-dela de l'octave | passe2-D (A) | P |
| `melodie-phrase`, `melodie-cadence` | phrases de 4 mesures, fin sur 2 ou 7 sur V, puis 1 sur I, longue en fin de section | POP909 (A) ; Open Music Theory (B) | P (phrases, fins longues) ; C (degres de cadence) |
| `melodie-repetition` | la phrase 2 reprend le rythme et le contour de la phrase 1 (aa') ; regle exacte deduite : Dai mesure la repetition (plus de 50 % des phrases), le schema aa' vient d'Open Music Theory | Dai 2022 (A) ; Open Music Theory (B) | C |
| `melodie-surprise` | les choix rares en debut de phrase ou de section | Dai 2022 (A) | P |
| `melodie-contour` | biais d'arche par phrase (hauteur et place du sommet a regler a l'oreille) | Huron 1996 (A, article primaire non ouvert) | C |
| `melodie-recherche` | notes imposees garanties par Markov sous contraintes | Pachet, Roy, Barbieri 2011 (C) | C (methode) |

### 4.4 Critique

Le critique actuel juge les voix de la conduite. Ajouts prevus : quintes et octaves paralleles entre basse et melodie
(voix extremes) en texture `independantes`, sur les notes des temps forts seulement (une note de passage ne compte
pas : regle a sourcer a l'etape O) ; la pedale et les notes etrangeres typees sont des licences, pas des fautes.

### 4.5 Temps reel dans le plugin

Le plugin lit aujourd'hui une `Table` de taille fixe (`src/Chef.h` : hauteurs par case et par voix, 64 frappes au
plus), publiee sous `juce::SpinLock` et lue en `ScopedTryLock` (regle de CLAUDE.md). Une ligne marchante, un arpege
au 1/32 sur plusieurs octaves ou une melodie n'y tiennent pas. Prevu :

- les lignes se calculent sur le fil compositeur du chef, hors fil audio, en meme temps que la composition ;
- la table gagne, par role, un tableau de notes de taille fixe (debut, fin, hauteur, force), borne fixee a l'etape N
  (ordre de grandeur : un cycle de 8 cases x 2 mesures x 32 notes = 512 notes par role ; SUPPOSE), copie publiee
  comme la table actuelle ; le fil audio ne fait que lire et emettre ;
- au-dela de la borne : la composition est refusee avec un message (garde de cout), jamais tronquee en silence.

## 5. Interface et routage

Principe garde (`DECISIONS.md`, Pistes) : un role par pupitre, une piste par role, trois chemins (device Max, groupes
replies, option port).

- Choix du role : nouveau reglage `partie` (Basse, Accords, Arpege, Melodie), ajoute en une fois a l'etape N (Melodie
  muette et le disant jusqu'a P) ; `role` reste lu (alias cache : Basse ou Accords) et un etat ancien est converti
  (`version_etat` monte ; la conversion "Arpege ou Melodie d'un etat 0.0.1 devient Accords" reste pour les etats 1).
  Raison (SUPPOSE, question 6) : etendre `role` casserait les Sets du device Max. `m4l/build.py` envoie l'index du menu
  tel quel comme valeur normalisee (Accords = 1,0) : avec quatre valeurs, 1,0 deviendrait Melodie, et le device
  renvoie son menu a chaque chargement. Un nouvel identifiant laisse les Sets 0.1.0 (device ancien, automations sur
  `role`) jouer pareil, comme pour `rythme`, `surprise` et `style`.
- [Tranche le 2026-12-03, DECISIONS.md, retours sur la 0.1.5, point 2 : ranges sur le chef, affiches et edites par le pupitre de la voix] Les reglages des roles sont ceux du chef (question 1) : ranges dans la recette, dans les emplacements, et
  diffuses aux pupitres avec la table. Une page "Roles" dans le cadre secondaire du chef, une rangee par role (Basse,
  Arpege, Melodie), 3 a 5 reglages chacun, a la charte `droz::ui`. Le pupitre montre en lecture seule les reglages de
  son role.
- Nouveaux identifiants de parametres (jamais de reutilisation) : `basse_jeu`, `basse_approche`, `arpege_ordre`,
  `arpege_vitesse`, `arpege_octaves`, `arpege_gate`, `melodie_densite`, `melodie_ambitus` (liste finale a l'etape qui
  les code ; automatisables seulement si l'ecoute le demande, le reste en etat).
- Sortie "Les quatre voix" devient "Tous les roles", table role vers canal : basse 1, accords 2, arpege 3, melodie 4
  (SUPPOSE ; la table modifiable du plan vient plus tard). Le port MIDI suit la meme table.
- Device Max (`m4l/build.py`) : regenere a l'etape N, une seule fois, menu Role a quatre valeurs relie a `partie`,
  avec la valeur normalisee index / (n - 1) (plus l'index brut) ; l'ancien device continue de marcher sur `role`.
- Groupes replies (chemin sans Max for Live) : un modele de Set a quatre roles, "Compost quatre roles" (chef Accords,
  pupitres Basse, Arpege, Melodie, chacun replie avec sa piste de son en "MIDI From"), decrit dans NOTES.md a
  l'etape N, monte avec Fx quand le M2 est allume.
- Glisser-deposer : une zone par role pose (le clip du role, joue comme la lecture, par la meme fonction).
- Portee du cycle : la melodie sur la cle de sol au-dessus des accords (etape P), en orange quand c'est le role joue.

## 6. Etapes (une PR chacune, relue par un second agent avant fusion)

### M : basse et arpeges dans le moteur (branche `fx/compost-basse-arpeges-moteur`, version 0.1.x)

Fait le 2026-12-03 (0.1.2). Ecarts au plan, notes : la pedale (`basse-pedale`) n'est pas codee (aucun critere de M
ne la demande ; a reprendre avec la page Roles ou a l'etape O) ; la cible garde la regle "au plus proche" mais, entre
deux octaves a une quinte au plus, prend celle du cote du milieu du registre (sinon un cycle de quintes monte au
plafond) ; regles en plus : `basse-approche-corpus` (P, poids FiloBass), `basse-critique` (I), `export-roles` (I) ;
hasard : usages 4 (approche de basse) et 5 (melange d'arpege), roles 1 basse, 2 arpege, 3 melodie (reserve).
Le test de decoupage couvre la basse ; l'arpege se calcule sur toute la piece (les redemarrages continu, mesure et
proche dependent de la position dans la piece) : a l'etape N, il se calcule sur le fil du chef avec le cycle entier.
La vitesse 1/32 pointee est refusee (non ecrivable sur la grille de la partition).

Contenu : module `lignes` (basse, arpege) ; regles et tests ; section `roles` de la recette (FORMAT.md) ; exports MIDI
et MusicXML par role ; ligne de commande et serveur MCP ; recettes d'ecoute (une par jeu de basse, une par ordre
d'arpege) et leurs rendus MP3.

C'est fait quand :

- une recette sans `roles` donne les memes fichiers qu'avant, a l'octet (seule la ligne de version du rapport monte) ;
- chaque premier temps de case de la basse a la classe de hauteur de la voix grave realisee, dans le registre de la
  basse (test sur toutes les recettes de reference) ; la ligne posee est re-critiquee contre les voix d'accord ;
- jeu "marchante" sur une boucle ii V I : quatre noires par mesure, la note avant chaque changement est une approche
  d'un type permis, rien sous mi1 ni au-dessus de sol3 ;
- chaque ordre d'arpege donne la suite d'indices attendue sur un accord de 3 et de 4 sons (test par ordre, avec les
  deux variantes de montant-descendant) ; melange seme : meme graine, meme suite ;
- memes notes quel que soit le decoupage (test de determinisme comme celui des motifs) ;
- `ctest` du moteur vert ; NOTES.md, FICHE.md et ce fichier a jour ; rendus MP3 et ordre d'ecoute dans NOTES.md.

### N : basse et arpeges dans le plugin (branche `fx/compost-basse-arpeges-plugin`)

Fait le 2026-12-03 (0.1.3). Ecarts au plan, notes : la page "Roles" est une rangee du cadre secondaire (toujours
visible, rien de cache au fond d'un ecran : DECISIONS.md, 2026-12-01) ; "Suivre le motif" garde la basse du 0.1 telle
quelle (voix grave a son octave, pas de section `roles.basse` dans la recette du chef ; le jeu `motif` du moteur, qui
transpose au registre, n'est pas propose) ; la sortie garde ses deux valeurs, "Les quatre voix" = basse (sa ligne si
elle est posee) et accords, sans l'arpege (question 7) ; l'arpege joue toujours les voix du haut ; les lignes se
calculent sur la grille de la mesure de l'hote ; borne de la table : 1 024 notes par ligne ; les reglages des roles
sont des parametres de l'hote (comme les autres reglages du chef) ; la table role vers canal reste fixe (basse 1,
accords 2, arpege 3, melodie 4) ; le modele "Compost quatre roles" est decrit dans `../NOTES.md`, a monter avec Fx.

Contenu : reglage `partie` (quatre valeurs, Melodie muette jusqu'a P), conversion de `role`, reglages de la basse et
de l'arpege, page "Roles", diffusion aux pupitres, lignes dans la table (4.5), table role vers canal, glisser-deposer
par role, device Max a quatre roles, modele "Compost quatre roles" decrit.

C'est fait quand :

- un chef Accords et deux pupitres (Basse, Arpege) jouent ensemble, cales, sans note pendue au changement de
  progression, d'emplacement ou de jeu, en lecture (tests du plugin a 32 et 512 echantillons) ;
- un Set 0.1.0 rouvert sonne pareil, avec le device Max ancien comme avec le natif : un etat ancien est converti en
  jeu de basse "suivre le motif", quelle que soit la valeur par defaut choisie a la question 3 (test d'etat, et
  verification a la main dans Live du modele "Compost deux roles") ;
- aucune allocation ni verrou bloquant dans `processBlock` (tests communs) ; pluginval niveau 5 ; Verdict vert ;
- capture de l'interface regardee et comparee a `docs/habillage.png` ; rendu sec en MP3 ; FICHE.md a jour (reglages
  presents dans le plugin).

### O : melodie dans le moteur (branche `fx/compost-melodie-moteur`)

Fait le 2026-12-03 (0.1.4, moteur 0.15.0). Ecarts au plan, notes : les six points sont codes dans
`composerMelodie` (lignes.cpp) ; la recherche sous contraintes (point 6) porte le squelette des le point 1 (chaine du
second ordre, pour que le retour apres un saut soit une contrainte et pas un souhait) ; la reprise aa' se raccourcit
par la fin avant de tomber ; les contraintes se relachent dans l'ordre reprise, critique, cadence, retour apres saut,
et le rapport le dit ; densites `blanches`, `noires`, `croches` (question 5, choix a) ; registre do4 a sol5 sans lien
avec la voix haute des accords (question 2, choix a) ; la note repetee pese 1/16 dans l'attraction (a 1/4, la ligne
pietinait) ; regles en plus : `melodie-notes-guides` (C), `melodie-rythme` et `melodie-registre` (I),
`melodie-critique` (C, Open Music Theory, deuxieme espece, lu le 2026-12-03 : "Do not begin two consecutive bars
with the same perfect interval") ; hasard : usages 6 a 9, role 3. Echappee et anticipation ne sont pas posees (pas
dans le plan ; une echappee cree un saut que le retour apres saut ne sait pas encore suivre sur la ligne entiere).

Premier algorithme, la melodie "logique", "naturelle", dans cet ordre (une fonction finie a la fois) :

1. squelette : un son de l'accord par temps fort, choisi par proximite et attraction (Lerdahl), notes guides
   conjointes quand l'accord a une septieme ;
2. cadences : fin de phrase de 4 mesures sur 2 ou 7 quand l'accord est V, fin de section sur 1, longue ;
3. remplissage des temps faibles par des notes etrangeres typees (passage, broderie, puis appoggiature et retard sur
   temps fort, avec un reglage de densite) ;
4. contour et ambitus : biais d'arche, ambitus 12 demi-tons par defaut, retour apres un saut, pas plus d'une octave ;
5. repetition aa' : la phrase 2 reprend le rythme et le contour de la phrase 1, la fin change ;
6. notes imposees garanties par la methode de Pachet, Roy et Barbieri (pas de boucle d'essais).

C'est fait quand : chaque note de la melodie porte une regle (rapport : "temps 1, mi4, tierce de l'accord,
melodie-squelette") ; tests : aucune note etrangere hors des types definis, aucune note de temps fort hors de l'accord
sauf appoggiature ou retard, ambitus respecte, fin de section sur la tonique, meme graine = meme melodie ; quintes et
octaves paralleles basse contre melodie comptees par le critique ; rendus MP3 de trois recettes (pop, jazz, fx-mineur-
plus) et ordre d'ecoute dans NOTES.md.

### P : melodie dans le plugin (branche `fx/compost-melodie-plugin`)

Fait le 2026-12-03 (0.1.5). Ecarts au plan, notes : les reglages de la melodie (densite, ambitus 11 a 19, phrase,
ornements) sont une rangee a part du cadre secondaire, sur le chef seulement (le pupitre qui force, reponse 1 c,
vient avec la chaine 4) ; la portee montre la melodie seulement sur une piste Melodie (tetes noires a leur date, sans
rythme ecrit, accords en gris), pas sur les autres ; "Les quatre voix" reste sans melodie (question 7) ; a deux
mesures par accord, la composition est doublee case par case pour le moteur ; fenetre de 690 pixels de haut au moins.
Note d'ecoute : sur un cycle de 4 accords, la melodie est une seule phrase et tourne souvent autour de deux notes
(rendu `p-eolien-quatre-roles`) ; a juger par Fx (question 9).

Valeur Melodie de `partie` rendue active, reglages de la melodie dans la page Roles, melodie sur la portee, canal 4,
glisser-deposer. C'est fait quand (memes exigences que N) : quatre pistes jouent ensemble, calees, sans note pendue au
changement de progression, d'emplacement ou de reglage (tests a 32 et 512 echantillons) ; un Set 0.1.x rouvert sonne
pareil ; aucune allocation ni verrou bloquant dans `processBlock` ; pluginval niveau 5 ; Verdict vert ; capture
regardee et comparee a `docs/habillage.png` ; rendu sec en MP3 ; FICHE.md a jour. Fin de chaine : cadrer et planifier la chaine 4 (section 8).

## 7. Hors perimetre du palier 3

Batterie et rythmique de percussion (chaine 4) ; nombre de voix elastique (chaine 4) ; melodie apprise sur un corpus
(tables mesurees : plus tard, MPB en CC BY 4.0 d'abord) ; contrechant ; paroles ; humanisation (rappel du plan : elle
n'apporte pas de groove) ; ecriture des clips dans le Set ; page Partition.

## 8. Annonce de la chaine 4 (a cadrer a la fin de P)

Ordre voulu par Fx (2026-12-03) : roles et voix elastiques d'abord, puis la rythmique.

- Roles et voix elastiques : le nombre de voix de la conduite suit les roles poses (une melodie posee : les accords
  passent a trois voix sous elle, ou deux ; une basse marchante : la voix grave des accords se libere), la conduite et
  le critique s'y adaptent ; autres roles de la palette (nappe, contrechant, voix doublees), registres et plages
  spectrales par role (souhait de Fx : faciliter le mix en amont).
- Rythmique : la batterie, distincte du strumming (decision du 2026-12-02) ; sources deja relevees au palier 1
  (rythmes euclidiens de Toussaint, syncope de Witek 2014 : la syncope moyenne plait le plus, four-on-the-floor) ; la
  coherence rythmee entre les voix (critere de Fx) : grille commune, accents partages entre basse, accords et
  batterie.

## 9. Questions pour Fx

A choix, option recommandee en premier. Chaque recommandation est suivie en SUPPOSE jusqu'a la reponse.

Reponses de Fx du 2026-12-03 : `../DECISIONS.md`, "Reponses au cadrage du palier 3" (elles font foi). En bref : 1 c
(le chef propose, le pupitre force ; une portee par voix) ; 2 non tranchee (voir ci-dessous) ; 3 basse par defaut =
tonique en contretemps, puis curseurs du simple au charge ; 4 recommandation de style neutre, couleur toujours au
choix ; 5 a, influence par le motif d'accords ; 6 une portee par piste dont on choisit le role (registre et fonction) ;
7 sorties combinables (un canal, par roles avec 2 a 4 voix d'accord, ou tout separe en voix monophoniques).

Pour l'etape P et la chaine 4, ce qui en decoule : le role Melodie se regle sur le chef et peut etre force sur le
pupitre (1) ; la basse "tonique en contretemps" devient le jeu par defaut d'une nouvelle basse posee, un Set 0.1.x
gardant "Suivre le motif" (3, la conversion d'etat ne change pas le son) ; la cellule de la melodie suit la grille du
motif d'accords quand il y en a un (5) ; la table de sortie combinable vient avec la chaine 4 (7).

Proposition de Claude pour la question 2 (validee par Fx le 2026-12-03, `../DECISIONS.md`) : garder trois familles separees, basse, accords (au moins 3
sons) et melodie, et ajouter au critique une passe "melodie contre accords" qui ne corrige rien d'office mais signale
et propose. Ce qu'elle compterait, par temps fort et par note longue : (a) unisson ou octave entre la melodie et la
voix haute des accords (doublure qui efface la melodie) ; (b) croisement, la melodie sous la voix haute ; (c) seconde
mineure ou septieme majeure entre une note de la melodie et une voix d'accord tenue (par exemple une appoggiature
contre sa note de resolution deja jouee par les accords) ; (d) densite, plus de cinq notes attaquees ensemble dans
moins d'une octave et demie. Ce qu'elle proposerait, du plus simple au plus fort : baisser les accords d'une octave,
retirer la voix haute des accords sous la melodie (4 voix vers 3), passer les accords en motif plus leger, ou baisser
la densite de la melodie. Chaque proposition s'affiche avec ce qu'elle change, Fx choisit. C'est une fonction du
moteur (critique) et une ligne d'avis dans le plugin ; a placer en tete de la chaine 4 (voix elastiques).

1. Ou se reglent les roles (jeu de basse, ordre d'arpege, densite de melodie) ?
   a) sur le chef, dans une page "Roles", ranges dans la recette et les emplacements ; le pupitre les montre
      (recommande : une seule source de verite, la melodie et la basse se composent ensemble) ;
   b) sur chaque pupitre, dans sa fenetre ;
   c) les deux : le chef propose, le pupitre peut forcer.
2. La melodie et les voix d'accord :
   a) la melodie s'ajoute au-dessus des trois voix d'accord, le critique juge basse contre melodie (recommande au
      palier 3 ; la chaine 4 rendra le nombre de voix elastique) ;
   b) la melodie remplace la voix du haut des accords (les accords passent a deux voix) ;
   c) la melodie est libre, sans lien de registre avec les accords.
3. Jeu de basse par defaut :
   a) "suivre le motif" : la basse fait ce qu'elle fait en 0.1.0, un Set ancien ne change pas (recommande) ;
   b) fondamentale-quinte ;
   c) suivant le style (marchante pour le jazz, pulsee pour le rock...).
4. Approches de la basse (et notes etrangeres de la melodie) :
   a) suivant les poids de styles deja en place (chromatique pour jazz et blues, diatonique pour pop, folk,
      classique), avec un reglage pour forcer (recommande) ;
   b) un seul reglage manuel, sans lien au style ;
   c) toujours diatoniques au palier 3.
5. Rythme de la melodie tant que la rythmique n'existe pas :
   a) cellules simples sur la grille de la mesure (noires et croches, longues en fin de phrase), un reglage de densite
      (recommande) ;
   b) reprendre la grille du motif d'accords ;
   c) noires seulement jusqu'a la chaine 4.
6. Choisir le role d'une piste (Basse, Accords, Arpege, Melodie) :
   a) un nouveau reglage `partie`, `role` garde comme alias pour les Sets 0.1.0 et l'ancien device Max (recommande :
      rien ne change dans un Set existant) ;
   b) etendre `role` a quatre valeurs et corriger le device Max (un Set qui garde l'ancien device bascule en Melodie,
      une automation de `role` se decale).
7. Sortie "Les quatre voix" d'un chef seul (hors Live, ou port MIDI) maintenant que l'arpege existe :
   a) elle reste basse et accords (canaux 1 et 2) ; l'arpege se sort par une instance en role Arpege (recommande au
      0.1.3 : un Set existant ne gagne pas d'arpege) ;
   b) elle devient "Tous les roles" : basse 1, accords 2, arpege 3 (melodie 4 a l'etape P) ;
   c) une troisieme valeur "Tous les roles", "Les quatre voix" gardee telle quelle.

8. Melodie, etape O (a choix, recommandation suivie en SUPPOSE) : la melodie doit-elle rester au-dessus de la voix
   haute des accords ?
   a) non au palier 3, registre fixe do4 a sol5, la chaine 4 (voix elastiques) reglera le partage (recommande : une
      contrainte de plus vide souvent les domaines) ;
   b) oui, toujours au-dessus (la melodie monte avec les accords) ;
   c) oui, et les accords passent sous elle (deja la chaine 4).

9. [Tranchee le 2026-12-03 : a) d'abord, puis longueur et forme du motif en reglages, voir DECISIONS.md] Melodie dans le plugin, etape P (a choix, recommandation suivie en SUPPOSE) : sur un cycle court (4 accords), la
   melodie est une seule phrase qui revient a chaque tour, souvent autour de deux notes voisines. Que faire ?
   a) composer la melodie sur deux tours du cycle (8 mesures, deux phrases aa'), la table la joue sur deux cycles
      (recommande : la reprise et la cadence existent deja dans le moteur, aucun reglage de plus) ;
   b) garder une phrase par cycle et elargir l'ambitus par defaut (15) ;
   c) laisser tel quel, la phrase de 2 mesures sert deja a cela.

## 10. Questions ouvertes et suppositions

- SUPPOSE : role 1 basse, 2 arpege, 3 melodie dans la cle du hasard ; nouveaux usages a la suite.
- SUPPOSE : table role vers canal basse 1, accords 2, arpege 3, melodie 4 (en place depuis 0.1.3).
- SUPPOSE (etape N) : l'arpege du plugin joue les voix du haut, jamais la voix grave ; "Les quatre voix" sans arpege (question 7).
- SUPPOSE : registre de la basse mi1 a sol3 (MIDI 28 a 55) par defaut, plus bas que la borne de Dias et Guedes (sol4) ; arpege au-dessus de do3 ; melodie do4 a sol5 par defaut.
- SUPPOSE : poids des approches de la basse en jazz pris tels quels de FiloBass ; pour les autres styles, sans
  chromatique, a regler a l'oreille (aucun corpus ouvert lu).
- SUPPOSE : enchainement des arpeges au plus proche (aucune source ouverte trouvee).
- SUPPOSE : part des sons de l'accord dans la melodie autour de 80 % pour la chanson (TAVERN, MPB) ; a mesurer sur
  CoCoPops ou MPB par position metrique avant d'en faire une table. Mesure sur les rendus de l'etape O (en duree) :
  73 % (pop), 75 % (jazz), 84 % (fx-mineur-plus) ; rien ne la vise directement, elle decoule de l'attraction.
- SUPPOSE (etape O, a regler a l'oreille) : poids d'une note repetee 1/16 ; arche du quart aux trois quarts de
  l'ambitus ; notes guides x4 ; degre 3 en debut de phrase x2 ; racine carree des poids en debut de phrase ;
  ornements 0,2 par defaut ; densite `croches` par defaut.
- A verifier avant la 1.0.0 : licences de CoCoPops, POP909, TAVERN si on en tire des tables.
- Limites de la recherche : en.wikipedia.org refuse a l'outil pour certaines pages ce jour-la (miroirs lus, notes dans les releves) ; les
  pages sont lues par un outil qui resume, les chiffres sont ceux qu'il a rendus ; article de Huron 1996 et parametres
  de Temperley non ouverts.
