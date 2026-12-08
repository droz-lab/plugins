# Compost : chaine 8 (redigee le 08/12 a la fin de la chaine 7, revue le 09/12 avec les retours de Fx)

Premiere version : Claude, fin de l'etape BH (Compost 0.1.43). Revue le 09/12 (conversation DROZ LAB) avec les retours
de Fx sur l'essai de la 0.1.44 : ils passent en premier. A lancer par Fx depuis la conversation DROZ LAB : rien ne part
tout seul. Un retour de Fx qui arrive avant ou pendant la chaine fait foi sur cette consigne.

Chaine courte voulue (quota de la semaine) : six etapes, la derniere selon la reponse a la question 1.

## Retours de Fx du 09/12 (essai de la 0.1.44 dans Live)

Ajouts :
- R1. Une 8e voix de base. Laquelle : question 1.
- R2. Bandeau du haut : la Taille devient un menu deroulant, avec des valeurs sous 100 % ; une roue crantee remplace le
  soleil pour les Preferences.
- R3. Macros : un preset pour les curseurs de changement de motif par voix.
- R4. Morceau : le curseur Presets devient la "banque principale". Un clic sur le titre (en haut au centre) l'ouvre en
  grand menu deroulant classe par categories. Un preset principal change les presets de motifs de chaque voix (ceux qui
  existent deja) de facon coherente. Le curseur ordonne change de style et de forme a chaque cran. Cadenas par role :
  un role verrouille garde son motif. Le repertoire (liens de coherence entre motifs des roles, esthetiques couvertes)
  s'etudie a part, avec Fx, avant d'etre rempli.
- R5. Parties : ajouter ou supprimer des parties dans la forme. Le preset de parties devient alors un preset utilisateur,
  sauvable d'un clic sur une case vide marquee d'une disquette dans le menu des sous-presets de parties. Meme
  fonctionnement pour chaque sous-preset de motifs des voix, des qu'un motif est modifie ou recree.
- R6. Partition : les chiffrages d'accords principaux, tout en haut, plus gros.
- R7. Suggestion de cases plus discrete, qui ne cache plus les notes ; a fusionner avec le selecteur (palette d'accords,
  qui change selon le role : accords, notes de l'instrument, frappes de batterie).
- R8. Menus de motifs des voix : les fusionner avec le selecteur ou avec le titre de chaque voix, pour laisser la place a
  la partition et avoir tous les reglages d'une voix sur sa ligne (plus de va-et-vient entre portee et bandeau du dessous).
- R9. Hampes de la batterie moins hautes (plus de chevauchement) ; toutes les voix a la meme hauteur.

Problemes :
- P1. Interface pas encore assez compacte : boutons et texte encore trop petits, trop de vide.
- P2. Bouton Grille : fonctionnement a revoir (question 2).
- P3. Le nom des notes en texte s'affiche sur la portee de la Nappe.

Question de Fx : Tonalite et Passage grises, c'est pour plus tard ? Reponse (code, `releverTonalite`) : non, c'est voulu.
Tonalite est grisee sur la partie principale (c'est elle qui donne le ton du morceau) ; Passage n'est actif que sur une
partie qui module (il dit comment on change de ton). A rendre lisible en CB : infobulle et etat dits sur le controle.

## Questions pour Fx (option recommandee en premier, suivie en SUPPOSE jusqu'a la reponse)

1. 8e voix : a) FX / Transitions (montees, impacts, balayages de bruit, en notes et en courbes MIDI calees sur la forme :
   fin de partie, break, drop ; c'est la 4e fonction voulue depuis le debut : harmonique, melodique, rythmique, fx) ;
   b) Percussions (seconde couche : shakers, congas, toms) ; c) un second lead ou arpege ; d) une voix libre dont on
   choisit le role.
2. Bouton Grille : a) il bascule la ligne des chiffrages en texte editable sur place (memes cases, toujours a jour, Entree
   valide, Echap annule) ; b) un panneau flottant comme les Preferences ; c) la grille seulement dans l'application.
3. Banque principale : a) dans cette chaine la mecanique (menu, curseur, cadenas) avec une premiere banque d'un preset
   par style d'usine, et un cadrage ecrit du repertoire ; le vrai repertoire ensuite, avec Fx ; b) rien avant que le
   repertoire soit etudie.
4. Lancement : a) apres le renouvellement du quota de la semaine (vendredi 11/12), une etape a la fois ; b) tout de suite.

## Etapes (dans l'ordre, chacune une PR, memes regles)

- **CA** (fx/compost-allegement) : `NOTES.md` et `FICHE.md` raccourcis (journaux des chaines 6 et 7 sortis en fichiers a
  part, comme les etapes A a AO) ; `PluginEditor.cpp` (2 843 lignes) decoupe par panneau (en-tete, macros, morceau,
  parties, voix, selecteur). Aucun changement de son ni d'interface. Pourquoi d'abord : chaque etape suivante relit ces
  fichiers, c'est moins cher et moins risque.
- **CB** (fx/compost-compacite) : P1, P3, R2, R6, R9, P2 selon la question 2, et la lisibilite de Tonalite et Passage.
  Mesures avant / apres : taille des textes et des boutons, part de vide, hauteur de chaque portee. Cible : intitules 13
  au moins, menus et boutons 14, chiffrages du haut 18 ; Taille = menu 50, 67, 75, 85, 100, 125, 150, 200 % ; toutes les
  portees de meme hauteur, batterie comprise (hampes raccourcies, test de non-chevauchement garde) ; plus aucun nom de
  note sur une portee (test).
- **CC** (fx/compost-voix-en-ligne) : R8 et R7. Le titre de chaque voix devient son menu de motifs (et ses reglages
  propres), le bandeau des motifs sous la partition disparait, la place va a la partition. Les suggestions deviennent un
  contour ou une pastille qui ne couvre aucune note, et le selecteur sous la partition les montre en tete, selon le role
  (accords, notes, frappes). Test des 5 taches de `PALIER-5.md` section 8 refait avant / apres.
- **CD** (fx/compost-presets-utilisateur) : R5, R3 et les cadenas de R4. Parties : ajouter, supprimer. Tout sous-preset
  modifie devient "<nom> (modifie)" ; une case vide avec une disquette en bas de chaque menu le sauve d'un clic. Preset
  de macros pour les curseurs de motif par voix. Cadenas par role (garde dans l'etat). Aller-retour teste (sauver,
  relire, meme resultat).
- **CE** (fx/compost-banque-principale) : R4 selon la question 3. Titre au centre = bouton qui ouvre la banque en grand
  menu classe ; curseur Morceau ordonne, un cran = un preset principal qui pose les presets de motifs de chaque voix non
  verrouillee. Premiere banque : un preset par style d'usine. Cadrage ecrit `paliers/CADRAGE-BANQUE.md` : quels motifs
  de chaque role vont ensemble par esthetique, d'ou vient chaque lien (sources, analyses), classement propose, questions
  pour Fx. MP3 : la meme forme sur plusieurs crans.
- **CF** (fx/compost-huitieme-voix) : R1 selon la question 1 (SUPPOSE : FX / Transitions, canal 8, portee en notes
  rythmiques, courbes MIDI par les messages de controle de l'etape AK). Mesure et MP3.

Repoussees (CHAINE-8 du 08/12, questions toujours ouvertes) : Mac (Bus error des tests), palier 5 (critique par traite),
suite de la micro-tonalite, OSC en reception, version 1.0.0. Elles reviennent apres l'essai de cette chaine.

## Regles, methode, autorisations

Celles de `CHAINE-7.md` restent en vigueur a l'identique (regles 1 a 23 : verrou, garde d'ordre, une etape a la fois,
fusion automatique, notes de Fx lues en AVANT TOUT, mesures avant / apres, relecture par un second agent, captures a 75,
100 et 150 % comparees a la maquette, MP3 quand le son change, FICHE.md et NOTES.md dans la meme PR, version au patch
suivant, aller-retour teste pour tout format de sortie, rien qui demande un compte ou un service en ligne). Ajout :
24. Avant la PR, verifier la version de `main` (deux sessions ont deja sorti la meme 0.1.43, voir NOTES.md, 0.1.44).

Taches planifiees : creees au lancement par Fx (question 4). Celles de la chaine 7 ("Compost chaine 7, etape" et
"Compost chaine 7, veilleur") sont a couper : la chaine 7 est finie.
