# Compost : chaine 7 (redigee le 06/12 a la fin de la chaine 6, etape AO)

Redigee par Claude a la fin de l'etape AO (Compost 0.1.33, moteur 0.33.0), comme le demandait `CHAINE-6.md` : application
autonome et grille texte en degres, retouches faites dans Live, palier 6. A relire et lancer par Fx depuis la
conversation DROZ LAB : rien ne part tout seul. Un retour de Fx qui arrive avant ou pendant la chaine fait foi sur cette
consigne (son retour detaille sur l'interface, annonce pour le dimanche 06/12, passe en premier).

## Bilan des questions a la fin de la chaine 6

Tranchees (DECISIONS.md, "Reponses de Fx aux questions de CHAINE-6.md", 05/12) : les dix questions de CHAINE-6.md
(clic sur une portee, pupitre, accord repete, priorite, ornements, batterie, basse, Ecoute, Sortie, pause).

Encore ouvertes :
1. Duree de la glissade du pitch bend (etape AM ; posee dans la boucle).
2. Retour du ducking, croche fixe ou reglable (etape AK ; posee dans la boucle).
3. Epuration de l'interface : la maquette annotee (`paliers/PALIER-5.md` section 6,
   https://claude.ai/artifact/CPAo5yVtzpdeW29pxGAAYK ). Les titres coupes du bandeau des motifs (sept colonnes) en font
   partie.
4. SUPPOSE de la Nappe (AN) et du Contrechant (AO) : FICHE.md, "Questions ouvertes" (defauts, forces, registres,
   reglages communs a toutes les parties de la forme, pas de CC ni de MusicXML pour ces deux roles).
5. Les essais dans Live des etapes AK a AO (`ESSAI-LIVE.md`) : pas encore faits.

## Questions pour Fx (option recommandee en premier, suivie en SUPPOSE jusqu'a la reponse)

1. Application autonome : a) un format Standalone de JUCE (la meme fenetre, sortie MIDI vers un port et un petit synthe
   interne pour ecouter), Windows d'abord ; b) une application a part (sans JUCE pour l'interface) ; c) plus tard.
2. Grille texte : a) une zone de texte dans le plugin et dans l'application ("i VI III VII | iv V", une barre = une
   mesure, "." = l'accord d'avant, "%" = la mesure d'avant), aller-retour avec la partition ; b) seulement a l'import
   (coller une grille, elle remplace les cases).
3. Retouches faites dans Live : a) Compost relit un clip MIDI qu'on lui redonne (glisse sur sa fenetre, ou joue sur son
   entree MIDI pendant un tour) et en fait des notes imposees pour le role choisi, le reste se recompose autour ; b)
   seulement les accords (il reconnait les accords du clip et les pose dans les cases) ; c) ne pas le faire.
4. Palier 6, ordre : a) presets (sauver, rappeler, partager des jeux de reglages), puis OSC vers VJ et lumiere, puis
   micro-tonalite ; b) OSC d'abord (pour un live) ; c) micro-tonalite d'abord.
5. Pause pour tester : a) comme la chaine 6, le veilleur ne lance plus d'etape a une heure dite par Fx ; b) pas de
   pause.

## Regles, methode, autorisations

Celles de `CHAINE-6.md` restent en vigueur a l'identique (regles 1 a 20, dont : verrou, garde d'ordre, une etape a la
fois, fusion automatique des la PR ouverte, notes de Fx sur Regis et boucle lues en AVANT TOUT, mesures avant / apres
dans chaque etape qui touche la musique, relecture par un second agent, captures comparees a `docs/habillage.png`, MP3
quand le son change, FICHE.md et NOTES.md dans la meme PR, version au patch suivant). Ajouts :
21. Une etape qui ajoute un format de sortie (application, fichier texte) ajoute un test qui fait l'aller-retour (ecrire,
    relire, meme resultat).
22. Avant toute etape d'interface : le retour de Fx sur la maquette epuree, s'il est arrive, est applique d'abord (etape
    BA) ; sinon BA attend et la chaine commence a BB.
23. Rien qui demande un compte, un paiement ou un service en ligne (l'application reste locale).

## Etapes (dans l'ordre)

- **BA** (revise le 08/12 : le retour de Fx est arrive, `PALIER-5.md` section 8 ; la refonte est decoupee en trois
  etapes, une PR chacune, captures avant / apres a 75, 100, 150 %, chef et pupitre, comparees a la maquette) :
  - **BA1** (fx/compost-epuration-entete) : en-tete d'une ligne (Chef | Pupitre + bulle, Joue avec "Tous les roles",
    Changements, Taille, Ecoute, Preferences), intitules au-dessus, curseurs a cases, menus a fleche en colonnes au-dela
    de 10 choix, macros (page Libre, de, annuler), mode Assigner (MIDI learn : cadrer hote ou plugin, ecrire la regle),
    tailles de texte (11 points au moins).
  - **BA2** (fx/compost-epuration-partition) : partition (figures, hampes et ligatures, cle, armure, 4/4, fond noir ou
    papier), code couleur des sept voix, voix seule en grand, M / S, croix a gauche, Ajouter une voix, Clip au bout de
    la portee, notes contenues dans leur portee. Le test des 5 taches (section 8) passe avant si une personne est
    disponible ; sinon noter qu'il reste a faire.
  - **BA3** (fx/compost-epuration-panneaux) : ligne Morceau (Tonalite, Progression) et ligne Parties (Forme a gauche),
    banque en panneau flottant (Presets "n / N", Part), case en panneau flottant, palette toujours depliee, bandeau des
    sept voix crante, pupitre aligne sur le chef.
- **BB** (fx/compost-grille-texte) : grille texte en degres (question 2). Moteur : lire et ecrire une grille ("i VI III
  VII | iv V", barres, "." et "%", chiffrage classique et moderne, emprunts "V/V", renversements), erreurs nommees
  (position, attendu) ; recette : champ `grille` equivalent a `sections[].progression` ; ligne de commande `--grille`.
  Plugin : une zone de texte sous la partition (chef), aller-retour avec les cases (ecrire la grille pose les cases ; une
  case changee reecrit la grille). Tests d'aller-retour sur toutes les recettes d'ecoute.
- **BC** (fx/compost-application) : application autonome (question 1). Format Standalone de JUCE pour Compost (CMake :
  `DROZ_FORMATS` du plugin), la meme fenetre ; un chef seul ; sortie MIDI vers un port du systeme (choix dans la
  fenetre) et l'Ecoute comme son interne ; un transport interne (lecture, arret, tempo, mesure) puisqu'il n'y a pas
  d'hote ; export du cycle en fichier MIDI (tous les roles). Release : l'installeur Windows propose l'application.
  Verifier sur Actions (Windows, et Mac avec la case "mac").
- **BD** (fx/compost-grille-application) : dans l'application, ouvrir et enregistrer une grille texte (.txt) et une
  recette (.json) ; glisser-deposer d'un fichier sur la fenetre. Test d'aller-retour.
- **BE** (fx/compost-retouches-live) : retouches faites dans Live (question 3). Relire un clip MIDI redonne (glisse sur
  la fenetre, ou capture d'un tour sur l'entree MIDI d'un pupitre) : par role, ses notes deviennent des notes imposees
  (comme l'etape Z pour les accords, etendu aux autres roles), la conduite et les autres roles se refont autour ; pour
  les accords, reconnaissance de l'accord de chaque case (sons presents, basse) et chiffrage dans le mode. Moteur puis
  plugin. Mesure : part des notes du clip retrouvees, part des accords reconnus sur les recettes d'ecoute exportees puis
  relues. MP3 avant / apres une retouche.
- **BF** (fx/compost-presets) : palier 6, presets (question 4 a). Sauver, rappeler, renommer un jeu de reglages (tous
  les roles, ou un role) dans un dossier de l'utilisateur ; presets d'usine par style (un par etiquette de la banque) ;
  identifiants stables ; etat tolerant (un preset d'une version d'avant se relit). Pas de reseau.
- **BG** (fx/compost-osc) : palier 6, OSC vers VJ et lumiere. Envoi (UDP, adresse et port reglables, coupe par defaut)
  de la position (mesure, temps), de l'accord en cours (degre, fonction, tension), de chaque note par role ; documentation
  des adresses ; essai avec un recepteur de test. Aucun envoi dans processBlock (file sans allocation vers un fil).
- **BH** (fx/compost-microtonal) : palier 6, micro-tonalite et autres systemes (le moteur connait deja des systemes
  autres que douze pas pour les accords). Sortie MPE ou pitch bend par note pour les hauteurs hors du tempere ; un
  systeme de la base au choix (19 et 31 pas, juste intonation) ; les roles qui ne savent pas encore (lignes) le disent.
  FIN DE CHAINE : bilan des questions, CHAINE-8.md, fiche Regis, notification a Fx (trois lignes, dont : couper le
  veilleur).

## Ajout du 08/12 (Fx, conversation, apres BA1)

- Tri des SUPPOSE de FICHE.md (60 occurrences) juste apres BA2, en PR a part (fx/compost-tri-suppose) : rayer ceux deja
  tranches (DECISIONS.md, etapes suivantes), ranger les reglages fins sans enjeu dans "Choix faits", envoyer les vrais
  choix musicaux a Fx en questions a choix dans sa boucle (poser_question). Reponse de Fx : a (apres BA2).

## Taches planifiees de la chaine 7 (creees le 08/12 vers 0 h 50 depuis la conversation DROZ LAB)

Deux taches, en approbation automatique : "Compost chaine 7, etape" (trig_01459FzXLAdNEHFi1AFvZh61, sans heure : elle
prend la premiere etape sans PR fusionnee, BA1 a BH, avec verrou et garde d'ordre) et "Compost chaine 7, veilleur"
(trig_01BrQWnB8NYYnFRbzDvwQEku, toutes les heures a la 51e minute : il declenche la tache d'etape quand la premiere
etape sans PR fusionnee n'a pas de branche ou plus de commit depuis 4 heures ; deux reprises = notification a Fx).
Plus de veilleur de la chaine 6 a couper : il n'existait plus. A couper par Fx a la fin de la chaine (BH le rappelle).

## Fin de chaine (08/12, etape BH)

BH faite (0.1.43). Bilan des questions et suite : `CHAINE-8.md`. Taches "Compost chaine 7, etape" et "Compost chaine 7,
veilleur" a couper par Fx.
