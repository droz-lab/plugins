# Compost : consigne de la chaine 5 (palier 4 suite : refonte de l'interface, puis edition fine)

Ecrite par Claude le 03/12/2026 a la fin de la chaine 4 (etape V, tache planifiee, Fx pas derriere l'ecran), sur le
modele de `CHAINE-4.md`, d'apres `PALIER-4.md` (sections 4, 9 a 12), `../DECISIONS.md` (retours de Fx sur la 0.1.5,
"Maquette du palier 4") et `../NOTES.md` (etapes R a V). Aucune reponse nouvelle de Fx dans la boucle ni commentaire sur
l'artefact de la maquette au moment d'ecrire (03/12 vers 23 h). Un retour de Fx qui arrive avant ou pendant la chaine
fait foi sur cette consigne : l'etape le suit et le note.

Decisions du 04/12 (DECISIONS.md, "Questions de PALIER-4.md tranchees avant la chaine 5") : la chaine part apres les
reviews detaillees de Fx sur la 0.1.10 (il dit "go" dans la conversation DROZ LAB ; ses reviews sont recopiees dans
DECISIONS.md et l'etape W les integre d'abord) ; geste unique, pupitre synchro avec le chef, menu des modes et "Ecoute"
gardes ; muet par role mappable ; forme : a la main ou par pad, plus un interrupteur "enchainer" ; duree et motif par
case avant l'edition des notes ; accords hors de la grille de la batterie pour l'instant ; device Max refait avec un
choix Batterie ; reglages de la batterie dans les emplacements ; test final par une personne choisie par Fx.

Ou en est Compost (0.1.10) : moteur complet pour les accords, la basse, l'arpege, la melodie, les voix elastiques, la
batterie, le navigateur unifie et les formes ; le plugin joue cinq roles (Basse, Accords, Arpege, Melodie, Batterie)
avec l'interface d'avant la refonte. Fx a valide la direction de la maquette
(https://claude.ai/artifact/9gKbrwidX4Lq57eeiwr61a, source `../docs/maquette/Main.dc.html`) : portees par role empilees,
panneau lateral, navigateur unifie, forme en bande de parties. La chaine 5 la construit, puis l'edition fine.

## Regles d'enchainement des taches planifiees (valent pour chaque tache de la chaine 5)

1. Au demarrage, avant toute autre action, le VERROU ANTI-DOUBLON : (a) la tache se desactive elle-meme
   (update_trigger, son identifiant, enabled=false ; ToolSearch "update_trigger" s'il le faut), pour que son heure de
   secours ne relance pas une seconde session ; si c'est refuse, continuer (la branche fait verrou) et le noter dans
   NOTES.md ; (b) `git ls-remote https://github.com/droz-lab/plugins` : si la branche de l'etape existe deja, ou si une
   PR de cette branche est ouverte ou fusionnee, une autre session fait ou a fait l'etape : s'arreter sans rien faire
   ni notifier ; (c) sinon pousser tout de suite la branche depuis main avec un commit vide "verrou etape X" ; si ce
   push est refuse parce que la branche existe deja, s'arreter de la meme facon.
2. En fin d'etape (meme si la PR n'a pas pu etre fusionnee : le dire dans le texte passe), declencher l'etape suivante
   avec fire_trigger, puis juste apres la desactiver (update_trigger enabled=false) pour que son heure de secours ne
   lance pas une seconde session. Si cette desactivation est refusee : notification push a Fx (PushNotification,
   une ligne : quelle tache desactiver a la main).
3. Une tache lancee a la main depuis une conversation est desactivee par cette conversation juste apres le lancement.

## Methode, autorisations, decisions, refus

Ceux de l'en-tete de `CHAINE-4.md` ("En-tete d'origine"), inchanges : contexte dans l'ordre (DECISIONS.md, PALIER-4.md
qui fait foi pour le contenu, NOTES.md, FICHE.md, savoir/FORMAT.md, le moteur, CLAUDE.md, docs/METHODE.md,
docs/PIEGES.md, docs/HABILLAGE.md, libs/droz_ui), sources ouvertes reellement lues et datees, une fonction finie
plutot que plusieurs a moitie, regles processBlock, droz::ui seul, etat versionne et tolerant, identifiants stables
(nouveau reglage = nouvel identifiant, declare apres tous les autres ; `partie` reste le 33e), tests verts en local
(cmake, ctest, xvfb-run), pluginval niveau 5, capture comparee a `docs/habillage.png` et envoyee, rendu MP3 quand le son
change, relecture par un second agent avant fusion, NOTES.md, FICHE.md et PALIER-4.md a jour dans la meme PR, version
au patch suivant (0.1.x), commits termines par "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>".
Autorisations de Fx (projet DROZ LAB, message du 03/12) : add_repo droz-lab/plugins en ecriture, pousser sur
fx/compost-<sujet> (jamais main), ouvrir la PR (gh api), relancer une fois un job en echec, fusionner des que le Verdict
est vert, mettre a jour la fiche Regis "generateur-harmonique" (hamcat-mcp, outil chantier), declencher et desactiver
les taches de cette chaine.
AVANT TOUT (chaque etape) : reponses de Fx depuis la veille (hamcat-mcp lire_reponses, avec le vrac), commentaires de
l'artefact de la maquette (ArtifactComments, action read), questions de PALIER-4.md section 12 ; une reponse se
recopie dans DECISIONS.md et retire le SUPPOSE qu'elle tranche.
DECISIONS : question a choix dans PALIER-4.md section 12 (recommandee en premier), on avance sur la recommandation
notee SUPPOSE, sauf si la decision ne se rattrape pas. REFUS : ne pas contourner ; noter dans NOTES.md, notification
courte a Fx avec le lien de la PR, puis passer a la fin de l'etape. Notifications : seulement un echec ou un refus, et
la fin de la chaine ; le recap du matin fait le reste.

## Etapes

- **W** (fx/compost-refonte-portees) : la mise en page de la maquette (PALIER-4.md 4.1 a 4.3). Une seule vue : une
  portee par role empilee (cle selon le registre, portee de percussion pour la Batterie, celle de l'etape V), nom du
  role a gauche cliquable, "+" sous la derniere portee (menu des roles), "x" sur une portee (le role ne joue plus, ses
  reglages gardes), haut-parleur muet par portee ; panneau a droite qui montre les reglages complets de ce qu'on clique
  (role, case, progression), titre en clair et phrase d'aide sous chaque reglage ; le selecteur d'accords passe dans le
  panneau ; plus de cadre secondaire. Pupitre : sa seule portee et son panneau. Un reglage "muet" par role (decision
  du 04/12, question 7), automatisable et mappable, commande par le haut-parleur de la portee. D'abord : les reviews de
  Fx sur la 0.1.10 (DECISIONS.md) qui touchent ce qui existe. Aussi : device Max refait (`m4l/build.py`, Compost.amxd)
  avec un choix Batterie au menu Role, relie au reglage `batterie` (le choix d'un autre role l'eteint) ; reglages de la
  batterie ranges dans les emplacements (etat : un emplacement d'avant les lit a leur defaut). Fait quand : capture chef et pupitre a 100 % et
  150 % comparee a la maquette et a `docs/habillage.png`, un Set 0.1.10 rouvert sonne pareil, tests et pluginval verts.
- **X** (fx/compost-refonte-navigateur-forme) : le navigateur unifie en facade (4.4 : liste commune -> rare, chiffrage
  en grand, etiquettes de style en filtre sur les 12 poids, 🎲 pres de la position, `rang` mappable, graine hors facade)
  et la forme du morceau (section 6 : parametre `forme`, bande de parties au-dessus des portees, partie choisie a la
  main ou par pad, plus un interrupteur "enchainer" mappable qui fait enchainer seul les parties de la forme en
  lecture, changement au debut de la mesure suivante : decision du 04/12, question 5 c), moteur de l'etape U. Fait quand : la liste est celle de la 0.1.9 ligne a ligne,
  un etat 0.1.x retrouve sa progression et ses emplacements, capture.
- **Y** (fx/compost-cases-duree-motif) : duree et motif par case (4.6, retour 12) : moteur (deux champs par case dans
  la recette, regles et tests), plugin (panneau de la case : "Duree de cet accord", "Motif de cet accord", marque sur la
  portee), version_etat montee (un etat ancien lit "comme la progression"). Rendu MP3 avant / apres.
- **Z** (fx/compost-notes-portee) : edition des notes dans la portee (4.7 volet 3, retour 11) : glisser une tete de
  note d'un degre, la note devient une contrainte, la conduite se refait autour (decision du 02/12 sur la Partition) ;
  annuler. Moteur (contraintes de voix) puis plugin. Rendu MP3.
- **ZM** (fx/compost-melodie-phrase) : melodie, ambitus et phrase (4.9, retour 16, question 9 de PALIER-3.md) : etendue
  montree en notes (deux poignees, "de Mi4 a Mi5"), phrase en crans 1, 2, 4, 8, 16, forme de la phrase (aa' puis ab,
  aaba, abac, periode, phrase-sentence) d'apres les formes documentees et les generateurs existants (sources lues
  avant), lettres au-dessus de la portee de la melodie ; densite en 3 crans. Moteur puis plugin, rendu MP3 par forme.
  FIN DE CHAINE : test final des 5 taches de compo (PALIER-4.md section 11) : fiche d'essai imprimable (5 taches, ce
  qu'on observe, ou ca bloque) dans `docs/`, que Fx fait passer a une personne de son choix qui n'a jamais touche un VST, CHAINE-6.md (plus tard du retour 18 : sidechain / ducking MIDI, courbes
  de messages MIDI, grooves ; accords sur les accents de la batterie, question 9 ; Nappe, Contrechant ; batterie hors
  4/4), notification push a Fx.

Plus tard (chaine 6, retour 18) : option sidechain / ducking MIDI (la basse ou les nappes baissent au kick, en
velocite ou en CC), courbes de messages MIDI (CC dessines par partie de la forme), grooves (decalages et accents
sources, swing chiffre). Hors perimetre de la chaine 5.

## Taches planifiees de la chaine 5 (a creer depuis la conversation DROZ LAB)

Creees le 04/12 depuis la conversation DROZ LAB, sans heure (elles ne partent que par fire_trigger : pas d'heure de
secours, donc pas de double lancement) ; les identifiants sont dans le tableau. Au "go" de Fx, la conversation lance W
(fire_trigger). Chaque tache declenche la suivante (regle 2 : la desactivation qui suit reste utile si une heure est
ajoutee plus tard). Colonne heure : celle qu'on pourrait ajouter comme secours, comptee depuis le lancement de W (T0) :

| Etape | Nom de la tache | Branche | Heure de secours |
|---|---|---|---|
| W | Compost chaine 5, etape W : portees par role et panneau lateral | fx/compost-refonte-portees | T0 + 5 h (tache a creer : refusee le 04/12 dans la conversation, a demander dans un nouveau message) |
| X | Compost chaine 5, etape X : navigateur et forme en facade (trig_016M2rvMbC5vgEDYbCfMy8TJ) | fx/compost-refonte-navigateur-forme | T0 + 10 h |
| Y | Compost chaine 5, etape Y : duree et motif par case (trig_01GFB6jfALgpjf6ZJU1XpD6L) | fx/compost-cases-duree-motif | T0 + 15 h |
| Z | Compost chaine 5, etape Z : edition des notes dans la portee (trig_011u5Liarop89JyQYJpK97sy) | fx/compost-notes-portee | T0 + 20 h |
| ZM | Compost chaine 5, etape ZM : melodie, etendue et phrase, puis chaine 6 (trig_01NXuNHM9iYjDkgHqTaAPBLp) | fx/compost-melodie-phrase | T0 + 25 h |

Texte de chaque tache (modele) : "VERROU ANTI-DOUBLON : [regle 1 de CHAINE-5.md, avec l'identifiant de la tache et la
branche]. Chaine 5 de Compost (droz-lab/plugins, plugins/compost), etape X. [Autorisations de Fx du 03/12, comme dans
CHAINE-5.md.] 1. Clone le depot. Lis plugins/compost/paliers/CHAINE-5.md sur main et suis-la ; avec DECISIONS.md et
PALIER-4.md, elle fait foi. 2. TACHE : etape X (branche ...) telle que CHAINE-5.md la decrit ; PR, Verdict vert, fusion,
Release verifiee quand le plugin change. 3. FIN : fiche Regis "generateur-harmonique" a jour (prochaine etape), puis
regle 2 de CHAINE-5.md (fire_trigger de l'etape suivante, identifiant ..., puis la desactiver). Pas de notification
sauf echec ou refus." Pour ZM, le point 3 est la fin de chaine ci-dessus.
