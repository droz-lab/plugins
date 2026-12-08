# Compost : chaine 8 (redigee le 08/12 a la fin de la chaine 7, etape BH)

Redigee par Claude a la fin de l'etape BH (Compost 0.1.43, moteur 0.36.0), comme le demandait `CHAINE-7.md`. A relire
et lancer par Fx depuis la conversation DROZ LAB : rien ne part tout seul. Un retour de Fx qui arrive avant ou pendant
la chaine fait foi sur cette consigne.

## Bilan des questions a la fin de la chaine 7

Faites (chaine 7, 08/12) : BA1 a BA3 (interface epuree selon les annotations de Fx, `PALIER-5.md` section 8), tri des
SUPPOSE (PR 200), BB grille texte, BC application autonome, BD grille et recette dans l'application, BE retouches faites
dans Live, BF presets, BG sortie OSC, BH micro-tonalite. Le palier 6 (presets, OSC, micro-tonalite) est fait.

Suivies sur la recommandation (aucune reponse de Fx) : les cinq questions de `CHAINE-7.md` (application JUCE autonome,
grille texte en zone de texte, clip relu en notes imposees, ordre presets puis OSC puis micro-tonalite, pause pour tester).

Encore ouvertes : `FICHE.md`, "Questions ouvertes", 1 a 18. Les plus neuves : 16 (presets d'usine), 17 (OSC : prefixe,
bundles, reception), 18 (micro-tonalite : juste adaptative, fichiers Scala, clip MPE, vrai systeme a 19 ou 31 pas).

Essais dans Live pas encore faits : `ESSAI-LIVE.md`, etapes AK a AO et BH ; et toute la chaine 7 (interface epuree,
application, presets, OSC). C'est ce qui manque le plus : la chaine 7 a ete faite sans retour d'ecoute.

## Questions pour Fx (option recommandee en premier, suivie en SUPPOSE jusqu'a la reponse)

1. Avant la chaine 8 : a) une pause, Fx essaie la 0.1.43 dans Live (ESSAI-LIVE.md, puis ses retours font la premiere
   etape) ; b) on enchaine sans essai.
2. Compost sous Mac ("Bus error" des tests depuis le 07/12, aucun zip Mac recent) : a) une etape au debut de la chaine
   (CA) ; b) plus tard ; c) Windows seulement.
3. Suite de la micro-tonalite (question 18 de la fiche) : a) rien de plus tant que l'essai dans Live n'a pas parle ;
   b) juste intonation adaptative (chaque accord juste sur sa fondamentale) ; c) composer vraiment en 19 ou 31 pas
   (format 2 de la base : une alteration de plusieurs pas, tierces neutres) ; d) accordages Scala (.scl) de Fx.
4. Palier 5 (critique et assistant : profils par traite, citations, serveur MCP complet) : a) apres les retours d'essai ;
   b) tout de suite.
5. Version 1.0.0 (palier pro, pluginval niveau 10, alertes bloquantes) : a) apres l'essai dans Live et le Mac (liste de
   `docs/METHODE.md`) ; b) des que possible.

## Etapes proposees (dans l'ordre, chacune une PR, memes regles)

- **CA** (fx/compost-mac) : tests Compost sous Mac (Bus error), zip Mac a la sortie (question 2 a).
- **CB** (fx/compost-retours-essai) : les retours de Fx sur l'essai de la 0.1.43 (question 1 a), s'il y en a.
- **CC** (fx/compost-allegement) : `NOTES.md` et `FICHE.md` raccourcis (journaux des chaines 6 et 7 sortis en fichiers a
  part, comme les etapes A a AO), `PluginEditor.cpp` decoupe par panneau ; aucun changement de son.
- **CD** (fx/compost-critique-profils) : palier 5, profils de critique par traite et citations (question 4).
- **CE** (fx/compost-osc-reception) : question 17 b, si Fx le veut (prefixe par instance, bundles, reception).
- **CF** (fx/compost-micro-suite) : question 3 b, c ou d, si Fx le veut.

## Regles, methode, autorisations

Celles de `CHAINE-7.md` restent en vigueur a l'identique (regles 1 a 23 : verrou, garde d'ordre, une etape a la fois,
fusion automatique, notes de Fx lues en AVANT TOUT, mesures avant / apres, relecture par un second agent, captures a 75,
100 et 150 % comparees a la maquette, MP3 quand le son change, FICHE.md et NOTES.md dans la meme PR, version au patch
suivant, aller-retour teste pour tout format de sortie, rien qui demande un compte ou un service en ligne).

Taches planifiees : aucune creee pour la chaine 8. Celles de la chaine 7 ("Compost chaine 7, etape" et "Compost chaine 7,
veilleur") sont a couper par Fx : la chaine 7 est finie.
