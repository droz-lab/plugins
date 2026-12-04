# Compost : consigne de la chaine 5 (refonte de l'interface selon les retours de Fx sur la 0.1.10, puis edition fine)

Revisee par Claude le 04/12/2026 dans la conversation DROZ LAB, a la demande de Fx, apres ses retours sur la 0.1.10
(`../DECISIONS.md`, "Retours de Fx sur la 0.1.10" et "Questions de PALIER-4.md tranchees avant la chaine 5"). Ces
retours font foi sur `PALIER-4.md` section 4 et sur la maquette la ou ils different. Un retour de Fx qui arrive pendant
la chaine fait foi sur cette consigne : l'etape le suit et le note.

Ou en est Compost (0.1.10) : moteur complet (accords, basse, arpege, melodie, voix elastiques, batterie, navigateur
unifie, formes) ; le plugin joue cinq roles avec l'interface d'avant la refonte. Maquette validee comme direction :
https://claude.ai/artifact/9gKbrwidX4Lq57eeiwr61a (source `../docs/maquette/Main.dc.html`).

## Mise en page cible (retours du 04/12), de haut en bas, une seule fenetre

1. Bandeau superieur, discret : Chef / Pupitre ; Sortie (Son role / 4 voix) ; Chiffrage ; Port MIDI ; Redemarrage
   (quand un changement s'entend : Instantane par defaut, Mesure, Cycle) ; Ecoute avec un
   casque (volume du son interne, simple pre-ecoute) ; taille (50, 75, 100, 125, 150, 200 % dans un petit menu, plus
   le coin) ; etat (lecture, BPM, pupitres vus).
2. Bandeau des macros : 8 controles mappables sur n'importe quel reglage, pages, de qui tire leurs valeurs (etape XM).
3. Formes du morceau : la bande des parties (Intro, Couplet, Refrain...) remplace les 8 emplacements (etape X).
4. Tonalite et mode.
5. Banque de progressions : une liste, les styles en etiquettes de filtre ("Style" et "Un peu de" fusionnes), 🎲 des
   progressions (etape X).
6. Partition d'orchestre : une portee par role, qui montre ce que le role joue vraiment (notes, rythmes, silences) ;
   cliquer une portee choisit le role (plus de curseur Role) ; + / x ; muet par role (etape W).
7. Bandeau du selecteur d'accords, sous la partition : suggestions, accords du mode, emprunts ; on glisse un accord
   sur une case (etape WB).
8. Bandeau du bas, reserve aux motifs : pour chaque role, au meme niveau visuel, un controle glissant qui change de
   motif et un petit menu par categories ; les autres reglages du role selectionne a cote (etape WB).
Plus de cadre "Cycle, roles et sortie" ni de panneau "Case n" a part.

## Regles d'enchainement des taches planifiees (methode du 04/12 : sans refus, sans doublon)

Ce qui a ete appris : dans une session lancee par une tache, modifier ou creer une tache planifiee est refuse
(update_trigger, create_trigger) ; fire_trigger passe. Donc :
1. Les taches d'etape n'ont pas d'heure : elles ne partent que par fire_trigger. Rien a desactiver, aucune heure de
   secours qui relance en double. Une etape ne modifie jamais une tache planifiee.
2. VERROU au demarrage de chaque etape (ecrit dans le texte de chaque tache) : PR de la branche fusionnee = etape
   faite, arret sans rien faire ; branche dont le dernier commit a moins de 4 heures = une session y travaille, arret ;
   branche plus ancienne sans PR fusionnee = session tombee, reprise apres un commit vide "reprise etape X" ; pas de
   branche = la reserver tout de suite par un commit vide "verrou etape X". Un push refuse = arret (une autre session
   vient de la prendre). Le push est le verrou : deux sessions ne peuvent pas le gagner toutes les deux.
3. Une etape pousse son travail sur sa branche au moins une fois par heure (c'est ce qui dit au veilleur qu'elle vit).
4. En fin d'etape : fire_trigger de l'etape suivante (identifiant dans le texte de la tache), meme si la PR n'a pas pu
   etre fusionnee (le dire dans le texte passe).
5. Le veilleur ("Compost chaine 5, veilleur", toutes les 2 heures, trig_01QWynhKH4HppM4VgEtPqvcj) remplace les heures
   de secours : il cherche la premiere etape sans PR fusionnee ; branche absente = il la declenche ; branche sans
   commit depuis 4 heures = il la redeclenche (reprise) ; deux reprises deja faites = il previent Fx au lieu de
   relancer. Il ne code rien et ne modifie aucune tache. A couper par Fx a la fin de la chaine (la notification de fin
   le rappelle).
6. Creer ou modifier les taches se fait dans la conversation DROZ LAB, en reponse a un message de Fx.

### Incident du 04/12 : la chaine s'est arretee 8 heures apres W (analyse du recap du matin, avec Fx)

Ce qui s'est passe (heures UTC) : W a tourne de 02:07 a 02:59 et a fusionne (PR 122), mais n'a jamais declenche WB
(la tache WB n'a aucun passage avant 11:20). Le veilleur n'a pas pris le relais : son passage de 06:41 etait encore
"en attente" a 07:42, celui de 10:41 a dure 38 minutes pour une simple lecture. WB n'a demarre qu'a 11:19 (commit
"verrou etape WB"), apres que Fx a lance a la main toutes les etapes en meme temps.
Cause la plus probable : les taches de la chaine 5 et le veilleur ont ete creees sans "approbation automatique" (le
champ permission_mode est vide, alors qu'il vaut "auto" pour les taches de la chaine 4 qui s'enchainaient bien et
pour le recap du matin). Sans elle, une session lancee par une tache s'arrete a la premiere action qui demande un
accord (ici fire_trigger) et attend quelqu'un qui n'est pas la. Le refus de update_trigger note plus haut vient, lui,
du filtre du mode automatique : il reste vrai.
Regles ajoutees :
7. Toute tache de chaine (etapes et veilleur) est en "Approuver automatiquement" (reglage de la tache dans l'appli,
   a activer par Fx : une session ne peut pas le demander). A verifier avant de lancer une chaine : list_triggers doit
   montrer permission_mode "auto" pour chacune.
8. Une seule etape a la fois. Les etapes ne sont pas independantes : chacune part du main laisse par la precedente
   (memes fichiers, meme NOTES.md, version au patch suivant). Lancer toutes les taches en meme temps fait partir X, XM,
   Y... d'un main sans WB : conflits, versions en double, fusions qui cassent. Le verrou empeche deux sessions sur la
   meme etape, pas deux etapes en meme temps. Pour relancer une chaine arretee : declencher seulement la premiere
   etape sans PR fusionnee (ou laisser le veilleur le faire).
9. GARDE D'ORDRE (a ajouter au texte de chaque tache d'etape, depuis la conversation DROZ LAB) : avant le verrou,
   verifier que la PR de l'etape precedente est fusionnee ; sinon s'arreter sans rien pousser.
10. Si fire_trigger est refuse ou reste en attente en fin d'etape : l'ecrire en tete de NOTES.md et notifier Fx (une
   ligne), au lieu de finir en silence. Le recap du matin compare l'heure de fin d'une etape et le premier passage de
   la suivante : un ecart de plus de 2 heures est un blocage a signaler.

### Relais revu le 04/12 au soir, avec Fx (apres XM)

Ce qui s'est passe : en fin d'etape X puis XM, `fire_trigger` de l'etape suivante a ete refuse par le filtre du mode
automatique de la session d'etape (motifs donnes : "Unsanctioned Communication", "Undermining Oversight"), meme avec
"Approuver automatiquement" ; il a fallu une demande explicite de Fx dans la conversation pour lancer Y. Le veilleur, lui,
declenche sans refus. Regles qui remplacent 4, 5 et 10 :
11. Les etapes ne declenchent plus rien. Le veilleur passe toutes les heures (le plus court permis) et lance la premiere
    etape sans PR fusionnee : l'attente entre deux etapes est d'une heure au plus.
12. Une etape qui n'a pas pu fusionner l'ecrit en tete de NOTES.md sur sa branche ("Reste de l'etape X") et notifie Fx ;
    sinon, aucune notification.
13. La sortie se fait sans Mac (decision de Fx du 30/11 : priorite Windows ; PR `commun:` 133) : le 04/12, un job Mac
    annule faute de machine a bloque la sortie 0.1.14 et le menage a retire la 0.1.13.

### Notes de Fx au fil de l'eau (ajoute le 04/12 au soir, a la demande de Fx)

Fx note ses petites idees sur Regis, dans les notes de la fiche "generateur-harmonique" (Compost) ou "droz-lab"
(l'atelier). Pas urgent, mais a prendre en compte dans les heures qui suivent, a l'occasion d'une mise a jour.
14. Chaque etape, dans AVANT TOUT : lit les notes non lues de "generateur-harmonique" (hamcat-mcp, outil chantier avec
    l'id seul). Une note qui tient dans l'etape (petite, sans decision a prendre) se fait dans la PR de l'etape. Une note
    plus grosse se recopie dans DECISIONS.md ("Notes de Fx a placer") et se range dans l'etape qui lui correspond ou en
    tete de CHAINE-6.md. Une note qui demande un choix de Fx : question a choix dans sa boucle (poser_question). Dans
    tous les cas, reponse sous la note (outil noter, champ repondre : ce qui a ete fait ou decide, lien de la PR).
15. Tache "Notes de Fx (Compost et atelier)", toutes les 3 heures : si une etape de chaine travaille (branche de moins
    de 4 heures sans PR fusionnee), elle laisse les notes Compost a cette etape. Sinon elle traite les notes non lues
    des deux fiches : petites corrections Compost groupees sur une branche fx/compost-notes-AAAA-MM-JJ, version au
    patch suivant, memes regles que les etapes (tests, relecture, Verdict, fusion). Une note qui touche au commun :
    PR `commun:` ouverte, pas fusionnee (relecture d'un autre membre). Une note sans code (une personne a relancer, une
    idee a garder) : reponse sous la note et fiche Regis mise a jour. Aucune note non lue : arret sans rien faire.

### Fusion automatique (ajoute le 04/12 au soir, a la demande de Fx)

16. Fusion automatique allumee sur le depot (04/12, Fx) : chaque etape l'active des sa PR ouverte
    (`gh api -X PUT repos/droz-lab/plugins/pulls/<n>/ccr/auto_merge -f merge_method=squash`) ; GitHub fusionne seul
    quand le Verdict est vert, meme apres une correction poussee. Activation refusee : fusion a la main des le Verdict
    vert, comme avant. Le veilleur passe toutes les 20 minutes (ou le minimum permis) : 20 minutes refuse le 04/12
    (minimum 1 heure), il reste donc a la 41e minute de chaque heure.

## Methode, autorisations, decisions, refus

Ceux de l'en-tete de `CHAINE-4.md` ("En-tete d'origine"), sauf l'enchainement ci-dessus : contexte dans l'ordre
(DECISIONS.md, cette consigne, PALIER-4.md, NOTES.md, FICHE.md, savoir/FORMAT.md, le moteur, CLAUDE.md,
docs/METHODE.md, docs/PIEGES.md, docs/HABILLAGE.md, libs/droz_ui), sources ouvertes reellement lues et datees, une
fonction finie plutot que plusieurs a moitie, regles processBlock, droz::ui seul (un controle qui manque a l'habillage
commun : PR `commun:` a part, dite a Fx), etat versionne et tolerant, identifiants stables (nouveau reglage = nouvel
identifiant declare apres tous les autres ; `partie` reste le 33e), [04/12, Fx : plus de continuite du son exigee,
DECISIONS.md "Continuite des Sets" ; un etat d'avant se relit seulement sans planter] un Set 0.1.x rouvert sonne pareil (les nouveaux
defauts ne valent que pour une instance neuve), tests verts en local (cmake, ctest, xvfb-run), pluginval niveau 5,
capture comparee a `docs/habillage.png` et envoyee, rendu MP3 quand le son change, relecture par un second agent avant
fusion, NOTES.md, FICHE.md a jour dans la meme PR (8 reglages au plus dans le tableau "Reglages en facade" de la
fiche), version au patch suivant (0.1.x), commits termines par la ligne Co-Authored-By de la session.
Autorisations de Fx (projet DROZ LAB, messages du 03/12 et du 04/12) : add_repo droz-lab/plugins en ecriture, pousser
sur la branche de l'etape (jamais main), ouvrir la PR (gh api), relancer une fois un job en echec, fusionner des que le
Verdict est vert, mettre a jour la fiche Regis "generateur-harmonique" (hamcat-mcp, outil chantier), declencher la
tache suivante.
AVANT TOUT (chaque etape) : reponses de Fx depuis la veille (hamcat-mcp lire_reponses, avec le vrac), commentaires de
l'artefact de la maquette (ArtifactComments, action read), DECISIONS.md ; une reponse se recopie dans DECISIONS.md et
retire le SUPPOSE qu'elle tranche.
DECISIONS : question a choix dans PALIER-4.md section 12 (recommandee en premier), on avance sur la recommandation
notee SUPPOSE, sauf si la decision ne se rattrape pas. REFUS : ne pas contourner ; noter dans NOTES.md, notification
courte a Fx avec le lien de la PR, puis passer a la fin de l'etape. Notifications : seulement un echec ou un refus, et
la fin de la chaine ; le recap du matin fait le reste.
Chaque etape est grosse : si elle ne tient pas, finir et fusionner ce qui est fini (rien a moitie dans l'interface),
ecrire le reste en tete de NOTES.md ("Reste de l'etape X") : l'etape suivante le prend d'abord.

## Etapes

- **W** (fx/compost-refonte-portees) : bandeau superieur et partition d'orchestre.
  Bandeau superieur (mise en page cible, 1) : Chef / Pupitre, Sortie, Chiffrage, Port MIDI, Redemarrage (nouveau
  reglage : Instantane, defaut des instances neuves, la table adoptee tout de suite avec les notes en cours coupees
  proprement ; Mesure, le comportement d'avant, que garde un Set 0.1.x ; Cycle), Ecoute au casque, taille
  en petit menu avec 50 et 75 % (retours 1 et 2) ; textes lisibles a 100 %. Partition d'orchestre (retour 7) : une
  portee par role empilee (Accords, Basse, Arpege, Melodie, Batterie en portee de percussion), chacune montre ce que le
  role joue vraiment sur le cycle (les notes de sa ligne ou de son motif, a leur date, avec leur duree : pas seulement
  l'accord en rondes), chiffrage au-dessus de la premiere, case jouee surlignee ; cliquer une portee ou son nom la
  selectionne : c'est le role de la piste (le curseur Role disparait ; `partie` et `batterie` restent les reglages) ;
  "+" ajoute une portee, "x" la retire (reglages gardes) ; un reglage "muet" par role, automatisable et mappable,
  commande par le haut-parleur de la portee (decision du 04/12). Pupitre : sa portee en clair, les autres visibles en
  gris (SUPPOSE : voir le contexte aide ; un pupitre ne joue que son role). Batterie audible sans synthe (retour 16) :
  l'Ecoute joue le canal 10 avec une petite synthese (kick, caisse claire, charleys, toms, cymbales ; bruit seme, sans
  allocation). Reglages de la batterie ranges dans les emplacements (decision du 04/12). Device Max refait
  (`m4l/build.py`) avec le choix Batterie relie au reglage `batterie`. Le cadre du bas et le selecteur restent comme en
  0.1.10 (etape WB). Fait quand : captures chef et pupitre a 100 % et 150 % comparees a la maquette et a
  `docs/habillage.png`, un Set 0.1.10 rouvert sonne pareil, tests et pluginval verts, MP3 de l'Ecoute avec batterie.
- **WB** (fx/compost-refonte-motifs) : bandeau des motifs, selecteur d'accords en bandeau, nouveaux defauts.
  Bandeau du bas reserve aux motifs (retours 9 et 10) : pour chaque role, au meme niveau visuel, un controle glissant
  (curseur ou bouton rotatif de droz::ui) qui passe d'un motif au suivant dans l'ordre du simple au dense, le nom du
  motif en clair, et un petit menu par categories : motif d'accords, jeu de basse, ordre d'arpege, densite de melodie,
  patron de batterie. Les autres reglages du role selectionne a cote, sans changer de fenetre. Selecteur d'accords
  (retour 8) : un bandeau sous la partition, toujours la quand une case est selectionnee ; glisser un accord sur une
  case de la partition le pose (le clic garde le geste unique) ; rafraichissement des suggestions sans clignotement
  (les anciennes restent affichees, attenuees, jusqu'a l'arrivee des nouvelles ; pas de saut de mise en page). Plus de
  cadre "Cycle, roles et sortie" ni de panneau "Case n". "Conduite des voix" (retour 11) : rendre l'effet evident (une
  phrase sous le controle : "Classique : chaque voix a son chemin, comme un choeur" / "En bloc : les voix bougent
  ensemble, comme un pad ou un power chord"), ou un autre nom propose a Fx. Nouveaux defauts des instances neuves
  (retours 12 a 15, ce qui existe deja) : arpege 1/4, 1 octave, gate 10 % (confirme par Fx le 04/12) ; notes communes
  rejouees pour la basse ; melodie : ornements 0 %, ambitus au plus bas. Les defauts qui demandent du moteur (ronde,
  4 mesures, liee) viennent aux etapes Y et ZM. Fait quand : captures, un Set 0.1.x rouvert sonne pareil, tests.
- **X** (fx/compost-refonte-navigateur-forme) : banque de progressions, formes, tonalite et mode (retours 4, 5, 6).
  Banque de progressions en facade (moteur de l'etape U, PALIER-4.md 4.4) : une liste de la plus commune a la plus
  rare, chiffrage en grand, les 12 styles en etiquettes de filtre qui remplacent "Style" et "Un peu de" (une allumee =
  100 %, plusieurs se melangent, aucune = tous), filtre par famille garde, recherche rapide (taper un chiffrage),
  🎲 pres de la position, `rang` mappable, graine hors facade. Formes du morceau (PALIER-4.md 6) : parametre `forme`,
  presets de formes a la place des 8 emplacements (un etat 0.1.x garde ses emplacements : la forme "boucle" a 8
  parties), bande des parties, partie choisie a la main ou par pad, interrupteur "enchainer" (decision du 04/12).
  Tonalite et mode sur leur ligne. Fait quand : la liste est celle de la 0.1.9 ligne a ligne, un etat 0.1.x retrouve
  sa progression et ses emplacements, captures.
- **XM** (fx/compost-macros) : bandeau de 8 macros (retour 3). 8 reglages `macro_1` a `macro_8` (0 a 100 %,
  automatisables, mappables dans Live) ; chaque macro pilote un ou plusieurs reglages du plugin choisis par un geste
  simple (bouton "assigner" puis toucher un controle ; plage min / max), assignations gardees dans l'etat ; pages de
  presets de macros (au moins "Jeu", "Rythme", "Melodie", proposees par defaut) ; un de qui tire les 8 valeurs
  (seme, annulable). Regles : une macro ecrit dans les reglages sur le fil de message, jamais dans processBlock ; un
  reglage pilote par une macro et automatise par l'hote : l'hote gagne. Lire d'abord comment font les macros
  d'Ableton (Rack) et de plugins connus, sources notees. Fait quand : tests (assignation, etat, de deterministe),
  capture.
- **Y** (fx/compost-cases-duree-motif) : duree et motif par case, accords (retours 14 ; PALIER-4.md 4.6). Moteur : deux
  champs par case (duree, motif), duree d'accord jusqu'a 4 mesures (nouvelle valeur de `duree_accord`, defaut des
  instances neuves), gate des accords (part de la duree de chaque frappe), ornements d'accords (a cadrer sur sources :
  appoggiatures, notes ajoutees, anticipations ; un curseur 0 a 100 %, 0 par defaut). Plugin : dans le bandeau du
  selecteur, "Duree de cet accord" et "Motif de cet accord", marque sur la portee ; version_etat montee. MP3 avant /
  apres.
- **YB** (fx/compost-basse-batterie) : basse et batterie (retours 13 et 16). Basse : inventaire sur sources des motifs
  de basse classiques par style (pedale, croches, fondamentale-octave, arpege 1-3-5, 1-5-8, shuffle, reggae, disco,
  funk syncope, tumbao, walking deja la, 808 tenue...) ; ajouter ceux qui manquent comme jeux sources et testes, au
  bout de la liste (valeurs existantes inchangees). Batterie : vitesse x4, x2, x1, /2, /4 (le patron lu plus vite ou
  plus lentement, d'apres le patch Max "cliprate" : `plugins/` ou le Drive DROZ, a retrouver ; sinon le principe :
  multiplier la vitesse de lecture du patron en restant cale sur la mesure), et quelques reglages pratiques a choisir
  sur sources et a proposer a Fx (candidats : densite, swing, force des fantomes, ouverture du charley, variation
  toutes les n mesures). Hors 4/4 : toujours muette (chaine 6). MP3 par jeu et par vitesse.
  Ternaire (retour 19) : cadrer sur sources un bouton "Ternaire" qui fait passer le morceau en triolets avec une
  repartition intelligente entre les roles (par exemple : batterie en shuffle ou patrons a douze pas, basse et arpege en
  croches ternaires, accords en motif ternaire, melodie qui garde des durees longues) ; ecrire la proposition et ses
  questions dans PALIER-4.md ; le construire si ca tient dans l'etape, sinon en tete de la chaine 6.
- **Z** (fx/compost-notes-portee) : edition des notes dans la portee (PALIER-4.md 4.7 volet 3) : glisser une tete de
  note d'un degre, la note devient une contrainte, la conduite se refait autour ; annuler. Moteur puis plugin. MP3.
- **ZM** (fx/compost-melodie-phrase) : melodie (retour 15 ; PALIER-4.md 4.9). Densite etendue jusqu'a la ronde
  (defaut des instances neuves) ; "phrase" qui alterne des durees de notes (formes de phrase aa', ab, aaba... et
  rythmes melanges, d'apres les formes documentees, sources lues avant) ; curseur notes de passage ; curseur silences ;
  "liee" a la place de "tenue" (deux memes notes qui se suivent sont liees au lieu d'etre rejouees ; defaut de la
  melodie) ; glide (notes liees qui se chevauchent, pour le portamento d'un synthe mono ; pitch bend : chaine 6) ;
  etendue montree en notes, du bas vers le haut (defaut bas). Moteur puis plugin, MP3 par reglage.
  FIN DE CHAINE : fiche d'essai imprimable des 5 taches de compo (PALIER-4.md section 11) dans `docs/`, pour une
  personne choisie par Fx ; CHAINE-6.md (sidechain / ducking MIDI, courbes de messages MIDI, grooves, accords sur les
  accents de la batterie, Nappe, Contrechant, batterie hors 4/4, pitch bend) ; notification push a Fx (trois lignes,
  dont : couper le veilleur).

## Taches planifiees de la chaine 5 (v2, recreees le 04/12 depuis la conversation DROZ LAB, sans heure)

| Etape | Tache | Branche |
|---|---|---|
| W | (faite, PR 122) | fx/compost-refonte-portees |
| WB | trig_01V2sHJqHM5X7aGeLMVeiNmC | fx/compost-refonte-motifs |
| X | trig_01F9WH9Kdzi3h7Z5gUBVsbqY | fx/compost-refonte-navigateur-forme |
| XM | trig_01FKU3tiKwHuxV1nCmYxG6YX | fx/compost-macros |
| Y | trig_016QSEs3mwq8KAjB6dCPuRuH | fx/compost-cases-duree-motif |
| YB | trig_01VVTv5BA7eaGndiuT5SbhQg | fx/compost-basse-batterie |
| Z | trig_01VtSmub92DN5ebWBkkgvZhu (fusion automatique, regle 16) | fx/compost-notes-portee |
| ZM | trig_01DmVrif4iEBw1VaNWCwaTcL (fusion automatique, regle 16) | fx/compost-melodie-phrase |
| veilleur | trig_016pSzMJjNi22J32xZAfNgUY (toutes les heures, a la 41e minute : minimum permis ; regle 16) | - |
| notes de Fx | trig_01T6J2sFTNS9tFaRsyJAUGTW (toutes les 3 heures a la 17e minute, heure de Paris ; regle 15) | fx/compost-notes-AAAA-MM-JJ |

W lancee le 04/12 par la conversation, apres la fusion de cette revision.
