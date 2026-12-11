# Compost : chaine 8 (redigee le 08/12 a la fin de la chaine 7, revue le 09/12 avec les retours de Fx)

Premiere version : Claude, fin de l'etape BH (Compost 0.1.43). Revue le 09/12 (conversation DROZ LAB) avec les retours
de Fx sur l'essai de la 0.1.44 : ils passent en premier. A lancer par Fx depuis la conversation DROZ LAB : rien ne part
tout seul. Un retour de Fx qui arrive avant ou pendant la chaine fait foi sur cette consigne.

Chaine courte voulue (quota de la semaine) : deux etapes ce soir, la suite apres le renouvellement.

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
- R10 (09/12, 1 h 01, priorite) : une fonction de zoom sur la partition.

Question de Fx : Tonalite et Passage grises, c'est pour plus tard ? Reponse (code, `releverTonalite`) : non, c'est voulu.
Tonalite est grisee sur la partie principale (c'est elle qui donne le ton du morceau) ; Passage n'est actif que sur une
partie qui module (il dit comment on change de ton). A rendre lisible en CB : infobulle et etat dits sur le controle.

## Reponses de Fx (09/12, 0 h 58, conversation DROZ LAB)

1. 8e voix : a) FX / Transitions.
2. Bouton Grille : b) un panneau flottant, comme les Preferences.
3. Banque principale : priorite a la construction du repertoire et de la banque principale (pas seulement la
   mecanique).
4. Lancement : une courte chaine ce soir avec l'essentiel (CE1 puis CB), la suite apres le renouvellement du quota de la
   semaine (vendredi 11/12).
Mac : plus tard.

## Reponses de Fx aux questions de CE1 (09/12, conversation DROZ LAB, avant la tranche 2)

Elles font foi pour CE2 (`paliers/CADRAGE-BANQUE.md`, section 6) :

1. Nombre de presets principaux : c) environ 45 (trois par esthetique). CE2 complete `recettes/banque/repertoire.json`
   jusqu'a environ 45 ; un lien sans source reste marque I (choix de Claude) et le test le laisse passer s'il le dit.
2. Ordre du curseur Morceau : b) par tempo croissant (a tempo egal : l'ordre du grand menu).
3. Salsa : b) le patron bossa en attendant un patron de salsa (le dire dans la fiche et l'info-bulle du preset).
4. Gamme de la psytrance et de la Goa : b) le ton mineur+ (`fx-mineur-plus`, mode perso de Fx) pour les deux.
5. Rangement du repertoire : a) il reste dans `recettes/banque/`, embarque a part par le plugin.

Lancement : la tranche 2 part la nuit du 09/12, les cinq etapes a la suite (CE2, CA, CC, CD, CF), la tache d'etape se
relancant apres chaque fusion.

## Etapes (dans l'ordre, chacune une PR, memes regles)

Ce soir (09/12), tranche 1 :

- **CE1** (fx/compost-repertoire) : le repertoire de la banque principale, sans code de plugin. `paliers/CADRAGE-BANQUE.md`
  et les donnees dans la base (`savoir/` ou `recettes/`, format a choisir et a justifier) :
  - pour chaque esthetique visee (au moins les etiquettes de style deja dans la banque : Pop rock, Jazz, Blues, Latin et
    Bresil, Folk et country, Soul et funk, Classique, Electro, Hip-hop, Reggae, Metal, Punk, plus Psytrance et Goa,
    Techno, Chillout et Downtempo), quels motifs de chaque role (Accords, Basse, Arpege, Melodie, Contrechant, Nappe,
    Batterie, et FX a venir) vont ensemble, avec la forme, le tempo, le mode et la progression typiques ;
  - d'ou vient chaque lien : sources lues (adresse et date), analyses de morceaux, regle de la base ; niveau (prouve,
    convention, imaginaire perso) ; rien d'invente sans le dire ;
  - classement propose pour le grand menu (familles, puis ordre du curseur Morceau : chaque cran change de style et de
    forme de facon progressive), et les questions a choix pour Fx ;
  - test : chaque preset principal ne nomme que des motifs qui existent dans le plugin ; les rendre en MP3 (un extrait
    par esthetique) pour juger a l'oreille.
- **CB** (fx/compost-compacite) : R10 en premier (zoom de la partition seule, independant de la Taille de la fenetre :
  molette avec Ctrl et boutons - / + / ajuster, horizontal et vertical, garde dans l'etat ; les mesures defilent quand
  la partition depasse), puis P1, P3, R2, R6, R9, la Grille en panneau flottant (question 2 b) et la lisibilite de
  Tonalite et Passage. Mesures avant / apres : taille des textes et des boutons, part de vide, hauteur de chaque portee.
  Cible : intitules 13 au moins, menus et boutons 14, chiffrages du haut 18 ; Taille = menu 50, 67, 75, 85, 100, 125,
  150, 200 % ; toutes les portees de meme hauteur, batterie comprise (hampes raccourcies, test de non-chevauchement
  garde) ; plus aucun nom de note sur une portee (test).

FIN DE TRANCHE 1 apres CB : pas d'etape suivante lancee ; fiche Regis a jour ; notification a Fx (trois lignes).

Apres le renouvellement (tranche 2, lancee par Fx) :

- **CE2** (fx/compost-banque-principale) : R4. Titre au centre = bouton qui ouvre la banque en grand menu classe ;
  curseur Morceau ordonne, un cran = un preset principal qui pose les presets de motifs de chaque voix non verrouillee ;
  banque remplie avec le repertoire de CE1 (reponses de Fx comprises). MP3 : la meme forme sur plusieurs crans.
- **CA** (fx/compost-allegement) : `NOTES.md` et `FICHE.md` raccourcis (journaux des chaines 6 et 7 sortis en fichiers a
  part), `PluginEditor.cpp` decoupe par panneau. Aucun changement de son ni d'interface.
- **CC** (fx/compost-voix-en-ligne) : R8 et R7. Le titre de chaque voix devient son menu de motifs (et ses reglages
  propres), le bandeau des motifs sous la partition disparait. Les suggestions deviennent un contour ou une pastille qui
  ne couvre aucune note, et le selecteur les montre en tete, selon le role (accords, notes, frappes). Test des 5 taches
  de `PALIER-5.md` section 8 refait avant / apres.
- **CD** (fx/compost-presets-utilisateur) : R5, R3 et les cadenas de R4. Parties : ajouter, supprimer. Tout sous-preset
  modifie devient "<nom> (modifie)" ; une case vide avec une disquette en bas de chaque menu le sauve d'un clic. Preset
  de macros pour les curseurs de motif par voix. Cadenas par role (garde dans l'etat). Aller-retour teste.
- **CF** (fx/compost-fx-transitions) : R1, 8e voix FX / Transitions : montees, impacts, balayages de bruit, en notes et
  en courbes MIDI (messages de controle de l'etape AK), calees sur la forme (fin de partie, break, drop). Canal 8,
  portee rythmique. Mesure et MP3.

Repoussees (CHAINE-8 du 08/12, questions toujours ouvertes) : Mac (Bus error des tests), palier 5 (critique par traite),
suite de la micro-tonalite, OSC en reception, version 1.0.0. Elles reviennent apres l'essai de cette chaine.

## Regles, methode, autorisations

Celles de `CHAINE-7.md` restent en vigueur a l'identique (regles 1 a 23 : verrou, garde d'ordre, une etape a la fois,
fusion automatique, notes de Fx lues en AVANT TOUT, mesures avant / apres, relecture par un second agent, captures a 75,
100 et 150 % comparees a la maquette, MP3 quand le son change, FICHE.md et NOTES.md dans la meme PR, version au patch
suivant, aller-retour teste pour tout format de sortie, rien qui demande un compte ou un service en ligne). Ajout :
24. Avant la PR, verifier la version de `main` (deux sessions ont deja sorti la meme 0.1.43, voir NOTES.md, 0.1.44).

Taches planifiees : celles de la chaine 7 sont coupees le 09/12 (veilleur supprime). La tache d'etape est reprise et
renommee "Compost chaine 8, etape" (trig_01459FzXLAdNEHFi1AFvZh61) sur le feu vert de Fx du 09/12 a 1 h 01 ("lance la
chaine 8 avec tous les droits d'ecriture dans le depot et de creation, modification, execution des taches planifiees") :
sans heure, premiere etape sans PR fusionnee, verrou, garde d'ordre, relance apres chaque fusion ; pas de veilleur pour
la tranche 1.
