# Compost : consigne de la chaine 4 (palier 4 : roles et voix elastiques, puis rythmique)

Chaine 4 de Compost (droz-lab/plugins, plugins/compost). Consigne ecrite par Claude le 03/12/2026, a la fin de la
chaine 3 (etape P, tache planifiee), sur le modele de `CHAINE-3.md` et d'apres `PALIER-3.md` (sections 8 et 9) et
`../DECISIONS.md`. Fx n'est pas derriere l'ecran. Aucune reponse nouvelle de Fx dans la boucle au moment d'ecrire
(lue le 03/12/2026 vers 13 h). Fx a dit le 03/12 (DECISIONS.md, fin des reponses au cadrage du palier 3) qu'apres P il
ferait "un retour detaille sur l'etat et les perspectives" : ce retour, s'il arrive, fait foi sur cette consigne.

DECISIONS DE FX DEJA PRISES (DECISIONS.md, qui fait foi) : ordre voulu "roles et voix elastiques, puis rythmique" ;
reponses au cadrage du palier 3 : 1 c (le chef propose, le pupitre peut forcer ; "une partition ou le nombre de portees
= le nombre de voix") ; 2 : trois familles separees (basse ; accords d'au moins 3 sons : keys, plucks, pads, arps ;
melodie : leads) et une passe du critique "melodie contre accords" qui signale et propose, en tete de la chaine 4 ;
3 : basse par defaut "tonique en contretemps", puis curseurs du simple au charge ; 4 : recommandation par style
neutre, couleur toujours au choix ; 5 : rythme de la melodie influence par le motif d'accords ; 6 : une portee par
piste dont on choisit le role (registre et fonction) ; 7 : sorties combinables (un canal, par roles avec 2 a 4 voix
d'accord, ou tout separe en voix monophoniques). Batterie distincte du strumming (decision du 2026-12-02).

AUTORISATIONS DE FX (instructions du projet DROZ LAB et message du 03/12 : "je te donne l'autorisation explicite
d'ecrire dans les depots, creer/modifier des taches planifiees et les executer pour enchainer apres leur fin") :
ajouter le depot droz-lab/plugins a la session en ecriture, pousser sur fx/compost-<sujet> (jamais main), ouvrir la
PR (gh api repos/droz-lab/plugins/pulls ; gh pr ne marche pas), relancer une fois un job en echec, fusionner des que le
Verdict est vert (gh api -X PUT .../pulls/<n>/merge -f merge_method=squash), mettre a jour la fiche Regis
"generateur-harmonique" (connecteur hamcat-mcp, outil chantier), declencher ou modifier les taches planifiees de
cette chaine.

AVANT TOUT (chaque etape) : lis les reponses de Fx depuis la veille (hamcat-mcp, lire_reponses, avec le vrac), la
section "Questions pour Fx" de PALIER-3.md et PALIER-4.md, et DECISIONS.md. Une reponse nouvelle se recopie dans
DECISIONS.md (section datee, source "boucle" ou "conv."), dans la PR de l'etape, et les SUPPOSE qu'elle tranche sont
retires. Un retour de Fx qui change le cap (ordre, contenu) prime sur cette consigne : l'etape le suit et le note.

METHODE COMMUNE : celle de `CHAINE-3.md` (contexte dans l'ordre : DECISIONS.md, paliers/PALIER-4.md s'il existe, il
fait foi pour les etapes, PALIER-3.md, NOTES.md, FICHE.md, savoir/FORMAT.md, le moteur, CLAUDE.md, docs/METHODE.md,
docs/PIEGES.md, docs/HABILLAGE.md, libs/droz_ui, memoire du projet DROZ LAB : critere numero 1 de Fx = la beaute,
tension, relachement, surprises phrasees, chemins les plus simples, coherence rythmee entre les voix ; pas de slop,
pas d'hallucination, pas de choix arbitraire). Sources ouvertes reellement lues, chaque fait avec son adresse et sa
date de lecture, rien de memoire. Une fonction finie plutot que plusieurs a moitie. Chaque regle nouvelle du moteur
avec identifiant, source, niveau, test. Regles processBlock, droz::ui seul, aucune couleur en dur, etat versionne et
tolerant, identifiants de parametres stables (nouveau reglage = nouvel identifiant, declare apres tous les autres :
`partie` reste le 33e). Tests verts en local (cmake + ctest du moteur et du plugin ; sous Linux il faut les paquets
de la CI : xvfb libasound2-dev libx11-dev libxrandr-dev ... et xvfb-run pour les captures), tests communs de l'outil
et pluginval niveau 5 quand le plugin change. "Meme recette + meme graine = meme fichier" intact pour les recettes
existantes (seule la ligne de version des rapports monte). Un Set 0.1.x rouvert sonne pareil (test d'etat). Relecture
par un second agent avant fusion, corrections faites. NOTES.md, FICHE.md, PALIER-4.md a jour dans la meme PR. Quand le
son change : rendu sec en MP3 (recette, ligne de commande compost, `outils/rendu/rendre_mp3.py`, `--tours 2` pour un
cycle du plugin), ordre d'ecoute dans NOTES.md pour le recap du matin. Quand l'interface change : capture (variable
COMPOST_CAPTURE des tests, sous xvfb-run) regardee et comparee a docs/habillage.png. Version : patch suivant dans
plugin.json (0.1.x). Sans tiret long dans les documents. Commits termines par "Co-Authored-By: Claude Opus 5.5
<noreply@anthropic.com>".
DECISIONS : s'il faut trancher, ecris la question a choix (option recommandee en premier) dans PALIER-4.md section
"Questions pour Fx" et continue sur la recommandation notee SUPPOSE, sauf si la decision ne se rattrape pas. Pas de
notification pour une question : le recap du matin les regroupe.
REFUS : action refusee par la session (fusion comprise) : ne la contourne pas ; note-le dans NOTES.md, notification
push courte a Fx avec le lien de la PR, puis passe au point FIN.
LANCEMENT : si une PR de ta branche est deja fusionnee dans main, ou si ta branche a ete poussee il y a moins de 2
heures avec une PR ouverte (une autre session y travaille), arrete-toi tout de suite sans rien faire ni notifier.
Sinon verifie que l'etape precedente est fusionnee ; sinon reprends sa branche ou sa PR, termine-la et fusionne-la
d'abord.

SESSION DE TEST (decision de Fx du 2026-12-03) : Fx ecoute dans Live, dans un seul Set tenu a jour,
`C:\PROJETS\0_TOOLS\Compost test Project\Compost test.als` (ESSAI-LIVE.md, "Session de test"). Quand une etape
ajoute un role ou un reglage a ecouter et que le M2 est joignable (AbletonLiveMCP), elle met ce Set a jour ; sinon
elle ecrit dans NOTES.md ce qu'il faut y changer. Les MP3 restent pour la trace. Le Software Center doit aussi poser
`m4l/Compost.amxd` dans la User Library (a glisser dans l'etape S ou une etape dediee).
QUESTION 9 (tranchee) : melodie sur deux tours, aa', puis longueur de phrase et forme du motif en reglages, choisis
d'apres les formes documentees et les generateurs existants (a cadrer dans Q).

## Etapes de la chaine 4

Chaque etape est une tache planifiee qui declenche la suivante (fire_trigger) des sa fin, meme si sa PR n'a pas pu
etre fusionnee (le dire dans le texte passe). L'heure prevue n'est qu'un secours. Si PALIER-4.md (ecrit par Q) change
le decoupage, il fait foi : chaque etape fait l'etape de PALIER-4.md qui porte sa lettre.

- Q, branche fx/compost-palier4-cadrage : cadrage du palier 4, document seul (paliers/PALIER-4.md), sur le modele de
  PALIER-3.md. Roles et voix elastiques : nombre de voix de la conduite qui suit les roles poses (une melodie posee :
  accords a trois voix sous elle, ou deux ; une basse posee : la voix grave des accords se libere), passe du critique
  "melodie contre accords" validee par Fx (doublure, croisement, seconde mineure, densite ; signale et propose, ne
  corrige rien d'office), le pupitre qui force ses reglages (reponse 1 c), la portee par piste (reponse 6), les
  sorties combinables (reponse 7), la basse par defaut "tonique en contretemps" pour une basse nouvellement posee
  (reponse 3, un Set 0.1.x garde "Suivre le motif"), la melodie influencee par le motif d'accords (reponse 5), la
  melodie d'un cycle court (question 9 de PALIER-3.md), autres roles de la palette (nappe, contrechant, voix
  doublees), registres et plages spectrales par role (souhait de Fx : faciliter le mix en amont). Rythmique : la
  batterie (sources deja relevees au palier 1 : rythmes euclidiens de Toussaint, syncope de Witek 2014,
  four-on-the-floor ; a completer sur sources ouvertes : patrons par style, General MIDI percussions canal 10,
  remplissages de fin de phrase), la coherence rythmee entre les voix (grille commune, accents partages entre basse,
  accords et batterie). Recherche sur sources ouvertes (agents en parallele), ordre de construction choisi et justifie,
  criteres "c'est fait quand" par etape, questions pour Fx. Dette laissee par P a planifier : la recherche des temps
  faibles de la melodie reste exponentielle dans le moteur (le plugin borne la grille a 4 temps) ; a deux mesures par
  accord, la deuxieme mesure compte comme un changement pour les ornements.
- R, branche fx/compost-voix-elastiques-moteur : voix elastiques et critique "melodie contre accords" dans le moteur
  (regles sourcees, tests, ligne de commande et MCP, exports), version 0.1.x.
- S, branche fx/compost-voix-elastiques-plugin : voix elastiques dans le plugin (avis du critique en une ligne et ses
  propositions, pupitre qui force, sorties combinables selon PALIER-4.md), capture et rendu.
- T, branche fx/compost-rythmique-moteur : la batterie dans le moteur (patrons sources, grille commune avec la basse
  et les accords, export canal 10), regles sourcees, tests, rendu.
- U, branche fx/compost-rythmique-plugin : role Batterie dans le plugin, capture, rendu. FIN de chaine : cadrer et
  planifier la chaine 5 (d'apres PALIER-4.md, NOTES.md "Paliers" et les reponses de Fx), taches planifiees du meme
  modele, la premiere au lendemain 7 h 13 heure de Paris si Fx n'a pas repondu entre temps.

## Recap quotidien

La tache planifiee "Compost recap du matin" envoie chaque matin une notification a Fx : ce qui a ete fusionne depuis
la veille, quoi ecouter et dans quel ordre, les questions ouvertes regroupees (PALIER-3.md et PALIER-4.md), ce qui
bloque.

## Taches planifiees de la chaine 4 (a creer)

Le 03/12/2026, la session de l'etape P n'a pas pu les creer : une tache planifiee qui tourne seule ne peut pas creer
d'autre tache sans l'accord de Fx dans un message direct. A creer depuis une conversation avec Fx (ou par Fx dans la
liste de ses taches planifiees), la derniere d'abord pour connaitre les identifiants. Une tache par etape, chacune
declenche la suivante avec fire_trigger. Heure de Paris, les heures ne sont qu'un secours :

| Etape | Nom de la tache | Branche | Heure prevue |
|---|---|---|---|
| Q | Compost chaine 4, etape Q : cadrage du palier 4 | fx/compost-palier4-cadrage | 04/12 07:13 |
| R | Compost chaine 4, etape R : voix elastiques dans le moteur | fx/compost-voix-elastiques-moteur | 04/12 11:13 |
| S | Compost chaine 4, etape S : voix elastiques dans le plugin | fx/compost-voix-elastiques-plugin | 04/12 15:13 |
| T | Compost chaine 4, etape T : batterie dans le moteur | fx/compost-rythmique-moteur | 04/12 19:13 |
| U | Compost chaine 4, etape U : role Batterie dans le plugin, puis chaine 5 | fx/compost-rythmique-plugin | 04/12 23:13 |

Texte de chaque tache (modele de la chaine 3) : "Chaine 4 de Compost (droz-lab/plugins, plugins/compost), etape X.
[Autorisations de Fx du 03/12, comme en tete de ce fichier.] 1. Clone le depot. Lis plugins/compost/paliers/CHAINE-4.md
sur main et suis-la ; avec DECISIONS.md, elle fait foi. Lis aussi paliers/PALIER-4.md. 2. TACHE : etape X (branche
...) telle que PALIER-4.md la decrit ; PR, Verdict vert, fusion (et Release verifiee quand le plugin change). 3. FIN :
fiche Regis "generateur-harmonique" a jour (prochaine etape), puis fire_trigger de l'etape suivante, meme si la PR n'a
pas pu etre fusionnee (le dire). Pas de notification sauf echec." Pour U, le point 3 est la fin de chaine ci-dessus
(consigne de la chaine 5 et ses taches).
