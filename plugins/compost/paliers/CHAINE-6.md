# Compost : consigne de la chaine 6 (rythme, expression MIDI, deux roles de plus)

Ecrite par Claude le 04/12/2026 a la fin de la chaine 5 (etape ZM, Compost 0.1.18), sur le modele de `CHAINE-5.md`,
d'apres la liste que la chaine 5 laissait a la suivante (etape ZM : "sidechain / ducking MIDI, courbes de messages MIDI,
grooves, accords sur les accents de la batterie, Nappe, Contrechant, batterie hors 4/4, pitch bend") et les restes des
etapes. A relire et lancer par Fx depuis la conversation DROZ LAB : rien ne part tout seul.

Ou en est Compost (0.1.18) : l'interface refondue (bandeau superieur, macros, forme du morceau, banque de progressions,
partition d'orchestre, selecteur en bandeau, bandeau des motifs), duree et motif par case, accords de 4 mesures, seize
jeux de basse, vitesse de la batterie, notes imposees dans la portee, melodie (rondes a croches, forme de la phrase,
notes de passage, silences, notes liees, glide, etendue en notes).

## A trancher par Fx avant de lancer (PALIER-4.md, section 12 ; option recommandee en premier, suivie en SUPPOSE)

- 21 a 23 (ornements d'accords : lesquels, gate au-dela de 100 %, accord de plusieurs cases et jeux qui repartent).
- 24 a 27 (batterie : Swing et Force des fantomes ; Ternaire pour toute la piste ; deux jeux de basse de plus ; rythmes
  deduits a garder).
- 28 et 29 (notes glissees dans la portee), 30 a 32 (forme de la phrase, glide, etendue), 10 et 11 (charley, basse et
  kick).
- La fiche d'essai des 5 taches (`../docs/FICHE-ESSAI.md`) : a faire passer avant AG, ses retours font foi sur
  l'interface des deux nouveaux roles.

## Regles, methode, autorisations

Celles de `CHAINE-5.md` restent en vigueur, a l'identique : regles d'enchainement 1 a 16 (taches sans heure, verrou,
garde d'ordre, veilleur qui lance la premiere etape sans PR fusionnee, une seule etape a la fois, fusion automatique
activee des la PR ouverte, notes de Fx sur Regis lues en AVANT TOUT), section "Methode, autorisations, decisions,
refus" (contexte, sources lues et datees, droz::ui seul, etat versionne et tolerant, identifiants stables, tests,
pluginval niveau 5, captures comparees a `docs/habillage.png`, MP3 quand le son change, relecture par un second agent,
FICHE.md et NOTES.md dans la meme PR, version au patch suivant). Continuite des Sets : pas exigee (DECISIONS.md,
04/12). Le "Reste de l'etape X" eventuel en tete de NOTES.md passe avant tout.

## Etapes

- **AA** (fx/compost-ornements-accords) : le reste de l'etape Y. Ornements d'accords (PALIER-4.md 4.6, questions 21 a
  23) : appoggiature de la voix du haut, note ajoutee (add9, add6), anticipation de l'accord suivant ; un curseur 0 a
  100 %, 0 par defaut ; une ligne d'ornements a part dans la table (comme l'arpege), jouee avec les accords. Moteur puis
  plugin. MP3 avant / apres.
- **AB** (fx/compost-ternaire-swing) : Ternaire et reglages pratiques de la batterie (PALIER-4.md 7.3, questions 24 et
  25 ; retour 19 de Fx). Un reglage "Ternaire" pour toute la piste (les secondes croches au tiers du temps, dans tous les
  roles, la batterie en patrons ternaires), Swing (0 a 100 %, d'apres le swing des boites a rythmes, sources lues) et
  Force des fantomes. MP3 par reglage.
- **AC** (fx/compost-batterie-mesures) : batterie hors 4/4. Patrons en 3/4, 6/8, 12/8, 5/4 et 7/8 (sources : patrons
  documentes par style), lecture de la mesure de l'hote, refus clair d'une mesure sans patron. La basse et kick suit.
  MP3 par mesure.
- **AD** (fx/compost-grooves-accents) : grooves et accents. Grooves : decalages et forces par pas de double croche,
  appliques a tous les roles d'une piste (gabarits d'apres des grooves publies, sources lues ; un menu et une quantite).
  Accords sur les accents de la batterie (question 9 b et c, a revoir apres ecoute) : le motif d'accords qui prend les
  accents de la caisse claire ou du clap, en option par piste. MP3 avant / apres.
- **AE** (fx/compost-messages-midi) : expression MIDI. Courbes de messages MIDI (CC) par role : formes (rampe, sinus,
  marches, enveloppe par accord), calees sur la mesure ou la case, numero de CC au choix, sorties sur le canal du role.
  Sidechain / ducking MIDI : une courbe de CC qui creuse a chaque kick (profondeur, relache), pour piloter un volume ou
  un filtre dans le DAW. Rien d'alloue dans processBlock ; les courbes viennent de la table. Essai dans Live (un CC mappe
  sur un volume) avant de dire fait.
- **AF** (fx/compost-pitch-bend) : la suite du glide (question 31). Pitch bend sur la melodie (et la basse si simple) :
  une glissade en pitch bend d'une note a la suivante pour un synthe sans portamento, etendue de bend reglable (2 ou 12
  demi-tons), remise a zero garantie (arret, saut, boucle). Dessin des lettres de la forme de la phrase (a a b a) au-dessus
  de la portee de la melodie (PALIER-4.md 4.9, laisse par ZM). MP3 sur un synthe interne simple.
- **AG** (fx/compost-nappe) : role Nappe (pad) : les accords tenus en notes longues, voix larges, au-dessus ou autour des
  accords, conduite douce ; portee, muet, motif (tenue, enveloppe par accord, reattaque a la case). Canal propre ; le
  device Max refait. Retours de la fiche d'essai d'abord.
- **AH** (fx/compost-contrechant) : role Contrechant : une seconde ligne melodique qui repond a la melodie (mouvement
  contraire, notes longues quand elle bouge, questions-reponses), jugee par le critique contre melodie et basse. Moteur
  puis plugin. FIN DE CHAINE : bilan des questions, CHAINE-7.md, fiche Regis, notification a Fx (trois lignes, dont :
  couper le veilleur).

## Taches planifiees de la chaine 6

A creer par Fx depuis la conversation DROZ LAB (une session lancee par une tache ne peut ni creer ni modifier une tache,
regles 1 et 6 de CHAINE-5.md), sans heure, en "Approuver automatiquement" (regle 7), avec la garde d'ordre (regle 9),
le verrou (regle 2) et la fusion automatique (regle 16) dans le texte de chacune, plus un veilleur toutes les heures.

| Etape | Tache | Branche |
|---|---|---|
| AA | a creer | fx/compost-ornements-accords |
| AB | a creer | fx/compost-ternaire-swing |
| AC | a creer | fx/compost-batterie-mesures |
| AD | a creer | fx/compost-grooves-accents |
| AE | a creer | fx/compost-messages-midi |
| AF | a creer | fx/compost-pitch-bend |
| AG | a creer | fx/compost-nappe |
| AH | a creer | fx/compost-contrechant |
| veilleur | a creer (toutes les heures) | - |
