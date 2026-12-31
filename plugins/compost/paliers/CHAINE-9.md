# Compost : chaine 9 (cadree le 30/12/2026, etape DA)

Redigee par Claude dans le fil DROZ LAB "Lancer la chaine 9 de Compost", a partir du brouillon du 10/12 et des reponses
de Fx du 16/12 (boucle Regis). Etat de depart : chaine 8 finie, Compost 0.1.50, moteur 0.37.0 (PR 227). Un retour de Fx
qui arrive avant ou pendant la chaine fait foi sur cette consigne.

Premiers retours de Fx sur la 0.1.50 recus le 30/12 (R1 a R4 ci-dessous) ; d'autres peuvent suivre apres son essai sur
M2 (`Compost test 0.1.50.als`). La tranche 1 n'en depend pas.

## Reponses de Fx deja donnees (16/12, boucle Regis ; detail dans `DECISIONS.md`)

Elles font foi et entrent dans la chaine :

- G1. Grille d'accords : pas de saisie en texte, seulement le selecteur. Le champ Grille (BB, 0.1.37, panneau flottant
  depuis CB) est a retirer du plugin et de l'application. Le moteur garde la lecture d'une grille (recettes,
  `compost grille`). Les questions 11 et 12 de la fiche tombent.
- G2. Glisse de la melodie (pitch bend, AM) : duree reglable par un curseur aimante aux valeurs rythmiques. Question 1
  de la fiche tranchee (b).
- G3. Ducking (AK) : plus fin, a la double croche pour les rolling basses. Question 2 de la fiche tranchee (b :
  reglable, la double croche parmi les valeurs).
- G4. Controleur et macros : les deux facons (MIDI Map de Live sur les macros, et apprentissage MIDI dans le plugin).
  Question 5 de la fiche tranchee.
- G5. Relacher S (solo) rend les muets d'avant le solo. Question 6 de la fiche tranchee (b).
- G6. Contrechant : couleur "sable" ajoutee a `droz::ui`. Question 7 de la fiche tranchee (b ; PR `commun:`).
- G7. Fonds de la charte commune tires des peintures d'une artiste du Droz. PR `commun:`. Accord de l'artiste pour le
  depot public confirme par Fx le 30/12 (fil du Software Center).
- G8. Styles de la banque sur une instance neuve : tous allumes. Question 10 de la fiche tranchee (b). Verifie le
  30/12 : le reglage existe toujours dans la 0.1.50 (poids des styles, pop rock seul a 100 %).
- G9. Application autonome : Fx avait choisi le format Standalone de JUCE ; le 30/12 il garde l'appli Compost.exe
  livree en BC (reponse 19).

Fx croit perimees, verifie dans la 0.1.50 le 30/12 :

- Rythme harmonique par defaut (question 3 de la fiche) : perimee. Fx a repondu le 05/12 (3 a, reprises d'accord
  mesurees par style) et le defaut est "Style" depuis la 0.1.22.
- Titre de l'en-tete (question 9) : perimee. Depuis CE2 (0.1.46) le titre au centre est le bouton de la banque
  principale.
- Nappe et Contrechant sur une instance neuve (question 4) : encore vraie. Ils sont poses et sonores en "Tous les
  roles", les FX aussi (question 20). On garde l'actuel ; a reposer au point d'essai seulement si ca gene a l'ecoute.

## Reponses de Fx du 30/12 (page cliquable, 17 h 18, fil DROZ LAB)

Les numeros sont ceux du brouillon du 10/12. Elles font foi.

1. Ordre : a) retours d'interface d'abord, puis nouvelles fonctions.
2. Methode pour l'interface : a) maquette revisee a annoter avant le code.
3. Fonctions abandonnees : a) retirees du code et de l'interface. Fx : "peu importe les anciens sets, on est toujours
   en developpement" (confirme la continuite des Sets du 04/12 : pas de conversion pour garder un son ; un etat d'avant
   se relit sans planter, identifiants jamais reutilises). A ce jour une seule fonction est abandonnee : le champ Grille
   (G1) ; la maquette DE propose les autres retraits, Fx tranche dessus.
4. Rythme : a) deux tranches avec un essai de Fx entre les deux.
5. Avant les retours : a) lancer tout de suite ce qui n'en depend pas.
10. FX / Transitions : a) reglages actuels gardes, juges a l'oreille.
11. Suite des FX : a) dans la chaine 9.
12. Repoussees : aucune n'entre (Mac, critique par traite, 19 / 31 pas, OSC en reception, 1.0.0 restent repoussees).
13. Petits choix deja en place : a) valides en bloc, sauf ceux cites dans les retours.
14. Profil "fx" : a) comparaisons d'ecoute A/B.
15. Assistant : a) critique deterministe + Claude par MCP ; le modele fine-tune est abandonne.
16. Maraboulegue : a) dans Compost (application autonome + OSC).
17. Markov et Courbes : a) apres la 1.0.0.
18. Fichier commun : a) revue dans la chaine 9. Fx : "a mettre a jour avec la base des tableaux" de l'artiste du Droz
    (G7 : ils sont la base de toute la charte).
19. Application autonome : a) on garde Compost.exe deja livree (remplace le choix du 16/12, G9).

Retours de Fx sur la 0.1.50 (question 20) :

- R1. La fenetre est carree : la proportion de base doit etre celle d'un ecran standard.
- R2. Le detail des reglages par role ne doit plus etre cache derriere la roue (CC, 0.1.48) : tout visible au maximum,
  sans sous-page. "On doit trouver mieux."
- R3. La voix FX passe au-dessus de la Melodie, plus sous la Batterie.
- R4. Commencer a adapter Compost au synthe Humus (`plugins/humus`), qui lui sera lie.

## Etapes (dans l'ordre, chacune une PR, memes regles)

Tranche 1 (lancee le 30/12 sur le "envoye" de Fx) :

- **DA** (fx/compost-chaine-9-cadrage, PR 402, faite) : cette consigne, `DECISIONS.md`, questions de la fiche triees,
  inventaire des controles ci-dessous. Pas de code.
- **DT** (fx/compost-temoins) : temoins musicaux du moteur (regle 26). Grilles, basses et melodies de reference tirees
  de recettes fixes, comparees note a note ; test lance aussi par Orbiter et Cosmogony. Aucun changement de son.
  Passe avant toute etape qui touche `moteur/` ou `savoir/`.
- **DB** (fx/compost-fx-suite) : echos et envois de delai, coupures avant le refrain, descente de 808,
  balayage toutes les 8 mesures. Chacun en option, l'ancien jeu reste le defaut. Mesures et MP3 avant / apres.
- **DD** (PR `commun:`) : `droz::ui` revu a partir des tableaux de l'artiste du Droz : sable (G6), fonds (G7), fond Papier
  (question 8 de la fiche). Les autres membres sont prevenus. PR 417.
- **Lien avec Humus, premiere partie** (R4, fx/compost-lien-humus, 0.1.52, PR 419) : avancee ici parce que Humus 0.5.0
  l'attendait. Le numero d'esthetique du preset principal part en CC 119 sur le canal de chaque role.

FIN DE TRANCHE 1 : pas d'etape suivante lancee ; fiche Regis a jour ; trois lignes a Fx ; point d'essai.

Tranche 2 (apres le point d'essai) :

- **DE** maquette revisee : artefact a annoter, avec les retraits et G1 a G5 dessines, et les retours R1 a R3 :
  fenetre en proportion d'ecran (16:10 et 16:9 a comparer), reglages de chaque role visibles sans roue ni sous-page
  (plusieurs dispositions a choisir), FX au-dessus de la Melodie. Suivre `docs/HABILLAGE.md` : "Tout sur un ecran"
  (PR 413, boutons a la place des listes) et "Les tableaux" (fond commun, PR 417).
- **DF** retraits (G1, question 3) et allegement, sans changement de son. Identifiants de reglages reserves, etat
  d'avant relu sans planter.
- **DG1 a DG3** refonte selon la maquette : en-tete et ligne Morceau ; partition et lignes de voix ; selecteur,
  palette et panneaux. G4, G5 et G8 y entrent. Captures a 75, 100 et 150 %, test des 5 taches de `PALIER-5.md`.
  **Faite en une seule etape, DG (0.1.57, 31/12)**, avec DE (maquette annotee par Fx le 30/12) et les retraits de DF visibles
  dans la fenetre. Reportes : G1 cote application (.txt), G4, G5 et G8.
- **DH1 a DHn** fonctions, une etape chacune : G2 (curseur du glisse), G3 (ducking a la double croche), puis R4 :
  la suite du lien avec Humus, le jeu de sons etant fait en 0.1.52 (ce que Compost envoie a une instance Humus par role : role, 8 macros fixes, ducking ; a cadrer
  avec `plugins/humus/FICHE.md` et ses paliers, question a choix a Fx avant le code).
- **DZ** fin : bilan dans `NOTES.md`, fiche a jour, `CHAINE-10.md`, trois lignes a Fx.

## Inventaire des controles de la 0.1.50 (sort propose ; la maquette DE le fait valider)

113 reglages dans l'hote, plus les controles d'interface sans reglage. Par zone, de haut en bas :

| Zone | Controles | Sort |
|---|---|---|
| En-tete | Instance (Chef / Pupitre), Joue (role, Tous les roles), titre = banque principale, Preset, Changements, Taille, roue des Preferences | garder ; a juger par Fx : place de Preset a cote du titre |
| Macros | 8 macros, pages (Libre, Motifs...), de, retour, mode Assigner | garder ; G4 ajoute l'apprentissage MIDI |
| Ligne Morceau | Tonique, Gamme, curseur Banque principale, Commune -> Rare, de des progressions, etiquettes de styles | garder ; G8 change le defaut des styles |
| Ligne Parties | Forme, cases des parties, bouton "±", Enchainer, Energie, Tonalite et Passage de la partie | garder |
| Partition | zoom (- / + / Ajuster), voix (nom, menu de motifs, roue, cadenas, M / S), fond Noir / Papier, Clip | garder ; G5 change le relacher de S |
| Panneau d'une voix | curseur de motif, Plus, facade, avances, messages CC (ducking, pitch bend) | a refondre (R2 : visible sans roue) ; G2 et G3 y ajoutent un curseur chacun |
| Selecteur | suggestions de la case, duree, motif, saisie, palette d'accords | garder |
| Grille texte | bouton Grille et son panneau | retirer (G1) |
| Preferences | Assigner, Port MIDI, OSC et son adresse, Chiffrage, Critique, Croches, Groove, Accordage, Sortie micro-tonale | a juger par Fx (ce qui remonte en facade, ce qui sort) |
| Application | Lecture, Tempo, Mesure, Sortie MIDI, Carte son, Ouvrir / Enregistrer, Export | garder ; Ouvrir une grille .txt part avec G1 |
| Reglages muets | `role` (alias), `rythme`, `style`, `surprise` | deja caches ; identifiants reserves, jamais reutilises |

Le detail par reglage reste dans `FICHE.md` ("Reglages en facade", "Autres reglages").

## Regles, methode, autorisations

Celles de `CHAINE-7.md` (1 a 23) et la regle 24 de `CHAINE-8.md` restent en vigueur. Ajouts :

25. Une tranche a la fois, un point d'essai de Fx entre deux tranches.
26. Moteur partage (`docs/METHODE.md`, 4.1 ; PR 327) : Orbiter et Cosmogony utilisent `moteur/` et `savoir/`. Toute PR
    qui y touche teste les trois plugins ; un nouveau comportement arrive en option, l'ancien reste le defaut ; la PR
    dit si le resultat musical change a reglages egaux ; Zomban est prevenu avant la fusion. Les temoins (DT) passent
    en premier.
27. Questions a Fx : dans le fil du projet, en page cliquable (reponse conseillee cochee), pas dans un document a
    annoter.

Taches planifiees : aucune n'est active pour Compost ("Compost chaine 8, etape (tranche 2)" est en pause depuis le
23/12). Rien ne part tout seul : chaque tranche se lance sur le feu vert de Fx dans le fil.
