# Compost : consigne de la chaine 3 (palier 3)

Chaîne 3 de Compost (droz-lab/plugins, plugins/compost) : palier 3. Consigne écrite par Claude le 03/12/2026 vers 2 h dans la conversation DROZ LAB, à la demande de Fx (« avance en autonomie, enchaîne, replanifie si tu vas au bout ; je ferai des retours par gros blocs »). Fx n'est pas derrière l'écran.

DÉCISIONS DE FX DU 03/12/2026 (à recopier dans plugins/compost/DECISIONS.md par l'étape L si elles n'y sont pas, source « conv. ») : palier 2 clos en 0.1.0 (son écoute du modèle « Compost deux roles » viendra en 0.1.x) ; chaîne 3 = palier 3 d'abord ; premier module : « Mélodie + basse et arpèges, liés aux accords ! rôles et voix élastiques en découleront rapidement pour compléter la palette, après dans quel ordre construire ça à toi de voir. Ensuite viendra rythmique » ; retours : un récap par jour, une alerte seulement si quelque chose bloque. Pistes par rôle : device Max for Live « Compost » (m4l/), groupes repliés et option port, les trois gardés.

AUTORISATIONS DE FX (instructions du projet DROZ LAB et message du 03/12 : « je te donne l'autorisation explicite d'écrire dans les dépôts, créer/modifier des tâches planifiées et les exécuter pour enchaîner après leur fin ») : ajouter le dépôt droz-lab/plugins à la session en écriture, pousser sur fx/compost-<sujet> (jamais main), ouvrir la PR (gh api repos/droz-lab/plugins/pulls ; gh pr ne marche pas), relancer une fois un job en échec, fusionner dès que le Verdict est vert (gh api -X PUT .../pulls/<n>/merge -f merge_method=squash), mettre à jour la fiche Régis "generateur-harmonique" (connecteur hamcat-mcp, outil chantier), déclencher ou modifier les tâches planifiées de cette chaîne.

MÉTHODE COMMUNE : contexte dans cet ordre : plugins/compost/DECISIONS.md (fait foi, sauf sécurité et code temps réel de CLAUDE.md), paliers/PALIER-3.md (s'il existe : il fait foi pour les étapes), PALIER-2.md, NOTES.md, FICHE.md, savoir/FORMAT.md, le moteur (moteur/include/compost), CLAUDE.md, docs/METHODE.md, docs/PIEGES.md, docs/HABILLAGE.md, libs/droz_ui, mémoire du projet DROZ LAB (areas/generateur-harmonique.md : critère numéro 1 de Fx = la beauté, tension, relâchement, surprises phrasées, chemins les plus simples, cohérence rythmée entre les voix ; pas de slop, pas d'hallucination, pas de choix arbitraire). Sources ouvertes réellement lues, chaque fait avec son adresse et sa date de lecture, rien de mémoire (agents en parallèle pour les lectures longues). Une fonction finie plutôt que plusieurs à moitié. Chaque règle nouvelle du moteur avec identifiant, source, niveau, test. Règles processBlock (aucune allocation, aucun verrou bloquant), droz::ui seul, aucune couleur en dur, état versionné et tolérant, identifiants de paramètres stables (nouveau réglage = nouvel identifiant). Tests verts en local (cmake + ctest du moteur et du plugin), pluginval niveau 5 quand le plugin change. « Même recette + même graine = même fichier » intact pour les recettes existantes (seule la ligne de version des rapports monte). Relecture par un second agent avant fusion, corrections faites. NOTES.md, FICHE.md, PALIER-3.md à jour dans la même PR. Quand le son change : rendu sec en MP3 (recette, ligne de commande compost, synthèse simple) rangé dans la PR ou en pièce jointe de la Release, et ordre d'écoute noté dans NOTES.md pour le récap du matin. Version : patch suivant dans plugin.json (0.1.x). Sans tiret long dans les documents. Commits terminés par « Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com> ».
DÉCISIONS : s'il faut trancher, écris la question à choix (option recommandée en premier) dans PALIER-3.md section « Questions pour Fx » et continue sur la recommandation notée SUPPOSE, sauf si la décision ne se rattrape pas. Pas de notification pour une question : le récap du matin les regroupe.
REFUS : action refusée par la session (fusion comprise) : ne la contourne pas ; note-le dans NOTES.md, notification push courte à Fx avec le lien de la PR, puis passe au point FIN.
LANCEMENT : si une PR de ta branche est déjà fusionnée dans main, ou si ta branche a été poussée il y a moins de 2 heures avec une PR ouverte (une autre session y travaille), arrête-toi tout de suite sans rien faire ni notifier. Sinon vérifie que l'étape précédente est fusionnée ; sinon reprends sa branche ou sa PR, termine-la et fusionne-la d'abord.

## Etapes de la chaine 3

Chaque etape est une tache planifiee qui declenche la suivante (fire_trigger) des sa fin, meme si sa PR n'a pas pu
etre fusionnee (le dire dans le texte passe). L'heure prevue de chaque tache n'est qu'un secours. Si PALIER-3.md
(ecrit par L) change le decoupage, il fait foi : chaque etape fait l'etape de PALIER-3.md qui porte sa lettre.

- L, branche fx/compost-palier3-cadrage : cadrage du palier 3, document seul (paliers/PALIER-3.md) : melodie, basse
  et arpeges lies aux accords ; recherche sur sources ouvertes (lignes de basse : fondamentales, notes de passage,
  approches chromatiques et diatoniques, walking bass ; arpeges : motifs, renversements, registre ; melodie "logique" :
  notes d'accord sur les temps forts, notes de passage et broderies, contour, ambitus, cadence melodique, modeles
  statistiques publies) ; ordre de construction choisi et justifie (Fx laisse le choix) ; interface et routage (un
  role par pupitre, device Max, groupes) ; criteres "c'est fait quand" par etape ; questions pour Fx ; decisions du
  03/12 recopiees dans DECISIONS.md.
- M, branche fx/compost-basse-arpeges-moteur : basse et arpeges dans le moteur (regles sourcees, tests, ligne de
  commande et MCP, export MIDI et MusicXML), version 0.1.x.
- N, branche fx/compost-basse-arpeges-plugin : basse et arpeges dans le plugin (roles des pupitres, reglages,
  interface droz::ui, device Max mis a jour si le role s'y choisit), capture et rendu.
- O, branche fx/compost-melodie-moteur : melodie liee aux accords dans le moteur (premier algorithme, la melodie
  "logique", "naturelle"), regles sourcees, tests, rendu.
- P, branche fx/compost-melodie-plugin : role Melodie dans le plugin, capture, rendu. FIN de chaine : cadrer et
  planifier la chaine 4 (roles et voix elastiques, puis rythmique, selon PALIER-3.md et les reponses de Fx s'il y en a)
  en taches planifiees du meme modele, la premiere au lendemain 7 h 13 heure de Paris si Fx n'a pas repondu entre
  temps.

## Recap quotidien

Une tache planifiee "Compost recap du matin" envoie chaque matin une notification a Fx : ce qui a ete fusionne
depuis la veille (versions, PR), quoi ecouter et dans quel ordre, les questions ouvertes regroupees (PALIER-3.md),
ce qui bloque.
