# Compost

Responsable : fx


> Chaine 7 au 08/12 : BA1, BA2, BA3 et BB (grille texte, 0.1.37, moteur 0.34.0) faites ; suite BC (application
> autonome). Quoi essayer : taper une grille sous la partition du chef ("i VI | III VII | iv | V", Entree) ; en ligne de
> commande `compost grille recettes/electro.json`. Le son ne change pas (memes fichiers MIDI, a l'octet).
>
> Ou en est la chaine 6 (fin de chaine, 06/12, Compost 0.1.33, moteur 0.33.0). Etapes faites : AA (correctifs de l'audit),
> AB (proposition d'epuration), AB2 (interface epuree, 1re tranche), AC (melodie au-dessus des accords), AD (cadences),
> AE (tension et forme), AF (ornements d'accords), AG (ternaire, swing, jeux de basse), AH (grooves, accents), AI
> (modulation), AJ (critique visible), AK (messages MIDI, ducking), AL (batterie hors 4/4), AM (pitch bend, lettres de la
> forme), AN (Nappe), AO (Contrechant). Version a installer : la derniere Release `compost-v0.1.33` (sinon 0.1.32).
> Quoi ecouter : `recettes/ecoute/mp3/ao-contrechant.mp3` (1 : basse, accords, melodie seule ; puis contrechant Notes
> longues, Complementaire, Reponse, Dessus), `an-nappe.mp3`, `am-bend.mp3`. Essais dans Live : `ESSAI-LIVE.md`, etapes AK
> a AO. Questions ouvertes : duree de la glissade (boucle) ; retour du ducking (boucle) ; epuration de l'interface
> (`paliers/PALIER-5.md` section 6, maquette https://claude.ai/artifact/CPAo5yVtzpdeW29pxGAAYK ) ; SUPPOSE de la Nappe
> et du Contrechant (FICHE.md, Questions ouvertes). Suite : `paliers/CHAINE-7.md` (application autonome, grille texte
> en degres, retouches faites dans Live, palier 6), a lancer quand Fx le dit depuis la conversation DROZ LAB.
>
> Etape AO faite (06/12, 0.1.33, moteur 0.33.0) : role Contrechant, canal 6. Une seconde ligne qui repond a la melodie :
> jeu Notes longues, Complementaire (defaut : il bouge quand elle tient), Reponse (dans ses silences et notes longues) ;
> Place Dessous ou Dessus ; Contraire 0 a 100 %. Notes guides (tierce, septieme), mouvement contraire, jamais de quintes
> ni d'octaves paralleles contre la melodie et la basse ; critique et voyants sur sa portee. Portee sous la Melodie,
> colonne "Contrechant : jeu" et Clip, "Contrechant" dans le menu "joue" et le device Max (106e reglage). Mesure (toutes
> les recettes, Complementaire) : fautes 6,1 -> 0,3 pour 100 attaques, mouvement contraire 34 % -> 83 %, notes guides
> 57 % -> 65 %, intervalles d'au plus un ton 74 % -> 78 %.

## But

Generateur MIDI harmonique multipistes : la fonction harmonique comme moteur de plusieurs pistes coordonnees
(progressions, voix, melodie, rythme, forme), avec une critique d'ecriture qui explique ses remarques.
Projet de Fx, heberge au Droz Lab pour la methode, les sorties et la relecture a trois. Il ne depend d'aucun autre
plugin du depot et ne pose pas de brique commune pour l'instant.

Le nom n'est pas tranche (Compost, Conductor ou autre). `code` (Com1) et `cible` (Compost) sont figes a la 0.0.1.

## Paliers

| Palier | Contenu | Etat |
|---|---|---|
| 0. Cadrage | decisions, plugin d'essai de routage, fiche du palier 1 | fait le 2026-12-01 : la forme chef et pupitres tient dans Live |
| 1. Noyau harmonique | bibliotheque + ligne de commande, sans plugin (`paliers/PALIER-1.md`) | etapes 1 a 8 faites le 2026-12-01 (squelette ; hauteurs, gammes, modes, accords en degres ; tables de comptage ; accords sans tierce ; fonctions, profils, progressions, Surprise, hasard ; conduite des voix et critique ; recette, ligne de commande, exports MIDI et MusicXML ; serveur MCP et skill "theorie Fx" ; ecoute de dix progressions dans Live). Clos le 2026-12-01 |
| 2. Premier plugin 0.1 | chef et pupitre, progression, voicings, basse, glisser-deposer (`paliers/PALIER-2.md`) | clos le 2026-12-03 (0.1.0, etape K) |
| 3. Basse, arpeges, melodie | lies aux accords (`paliers/PALIER-3.md`) | fait le 2026-12-03 (etapes L a P, 0.1.2 a 0.1.5) ; suite en chaines 4 et 5 |
| 4. Forme et espace | gabarits de forme, modulation, tension, vues (`paliers/PALIER-4.md`) | en cours : batterie, partition d'orchestre, formes et parties, macros, duree par case, edition des notes, melodie phrasee (chaines 4 et 5, 0.1.6 a 0.1.18) ; correctifs de l'audit (AA, 0.1.19) ; courbe de tension et forme qui pilote la musique (AE, 0.1.23) ; ornements d'accords (AF, 0.1.24) ; ternaire, swing, reglages de la batterie, jeux de basse (AG, 0.1.25) ; grooves et accents (AH, 0.1.26) ; modulation (AI, 0.1.27) |
| 5. Critique et assistant | profils par traite, citations, serveur MCP complet | commence : critique visible dans le plugin et outil MCP critiquer_composition (AJ, 0.1.28) ; messages de controle et ducking MIDI (AK, 0.1.29) ; batterie hors 4/4 (AL, 0.1.30) ; pitch bend de la melodie et lettres de la forme (AM, 0.1.31) ; role Nappe (AN, 0.1.32) ; role Contrechant (AO, 0.1.33), fin de la chaine 6 |
| 6. Finitions | presets, OSC vers VJ et lumiere, micro-tonalite, autres systemes | - |

## Etat

- v0.0.1 (2026-12-01) : plugin d'essai de routage. Aucune theorie : progression fixe i, iv, V, i, quatre roles
  ecrits en dur (`src/Motifs.h`). Chef et pupitres partagent la tonique par une variable commune au processus.
  Sortie MIDI calee a la position de l'hote, note-off garanti (arret, saut, boucle, contournement).
  Temoin sonore interne, muet par defaut. Bouton qui depose un clip MIDI de 4 mesures par glisser-deposer.
- Tests : `compost_routage` (plugin entier) et tests communs.
- v0.1.11 (2026-12-04) : etape W de la chaine 5 (bandeau superieur, partition d'orchestre, muets, redemarrage,
  batterie dans l'Ecoute). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.12 (2026-12-04) : etape WB de la chaine 5 (bandeau des motifs, selecteur d'accords en bandeau, glisser un
  accord sur une case, nouveaux defauts des instances neuves). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.13 (2026-12-04) : etape X de la chaine 5 (forme du morceau et bande des parties a la place des emplacements,
  Enchainer, tonalite et mode sur leur ligne, banque de progressions : etiquettes de style, recherche). Detail dans
  `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.14 (2026-12-04) : etape XM de la chaine 5 (bandeau des 8 macros, pages, apprentissage, de seme et annulable).
  Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.15 (2026-12-04) : etape Y de la chaine 5 (duree et motif par case, accords de 4 mesures par defaut, gate des
  accords ; ornements d'accords reportes). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.16 (2026-12-04) : etape YB de la chaine 5 (dix jeux de basse, vitesse de la batterie /4 a x4 ; reglages
  pratiques de la batterie et Ternaire cadres, a trancher). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.17 (2026-12-04) : etape Z de la chaine 5 (edition des notes dans la portee : une note des Accords glissee
  devient une note imposee, la conduite se refait autour ; annuler, liberer). Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.18 (2026-12-04) : etape ZM de la chaine 5, la derniere (melodie : rondes, forme de la phrase, notes de passage,
  silences, notes liees, glide, etendue en notes). Fin de la chaine 5. Detail dans `JOURNAL-ETAPES-W-ZM.md`.
- v0.1.19 (2026-12-05) : etape AA de la chaine 6 (correctifs de l'audit du 05/12, sans changer la mise en page).
  Detail en fin de fichier.
- v0.1.20 (2026-12-05) : etape AB2 de la chaine 6 (premiere tranche de l'interface epuree). Detail en fin de fichier.
- v0.1.21 (2026-12-05) : etape AC de la chaine 6 (la melodie chante au-dessus des accords, moteur 0.21.0). Detail en fin
  de fichier.
- v0.1.22 (2026-12-05) : etape AD de la chaine 6 (cadences en fin de phrase, reprises d'accord mesurees, reglage Rythme
  harmonique, moteur 0.22.0). Detail en fin de fichier.
- v0.1.23 (2026-12-05) : etape AE de la chaine 6 (courbe de tension, profils des parties de la forme, reglage Energie de
  cette partie, moteur 0.23.0). Detail en fin de fichier.
- v0.1.24 (2026-12-05) : etape AF de la chaine 6 (ornements d'accords : appoggiature, note ajoutee, anticipation, moteur
  0.24.0). Detail en fin de fichier.
- v0.1.25 (2026-12-05) : etape AG de la chaine 6 (ternaire de toute la piste, swing, fantomes et charley ouvert de la
  batterie, dix jeux de basse, moteur 0.25.0). Detail en fin de fichier.
- v0.1.26 (2026-12-05) : etape AH de la chaine 6 (grooves, accords et melodie sur les accents de la batterie ou des
  accords, moteur 0.26.0). Detail en fin de fichier.
- v0.1.27 (2026-12-05) : etape AI de la chaine 6 (modulation : tonalite et passage de la partie, tons voisins, pivot,
  dominante du nouveau ton, retour ; moteur 0.27.0). Detail en fin de fichier.
- v0.1.28 (2026-12-05) : etape AJ de la chaine 6 (critique visible : voyants, info-bulle avec niveau et source, reglage
  Critique ; outil MCP critiquer_composition ; moteur 0.28.0). Detail en fin de fichier.
- v0.1.29 (2026-12-05) : etape AK de la chaine 6 (messages de controle par role : courbes et ducking sur la grosse caisse,
  bouton Regler derriere Plus, l'Ecoute suit les CC 7 et 11 ; moteur 0.29.0). Detail en fin de fichier.
- v0.1.30 a v0.1.32 (2026-12-05 et 06) : etapes AL (batterie hors 4/4), AM (pitch bend, lettres de la forme), AN (role
  Nappe, moteur 0.32.0). Detail en fin de fichier.
- v0.1.33 (2026-12-06) : etape AO de la chaine 6, la derniere (role Contrechant, moteur 0.33.0). Fin de la chaine 6.
- v0.1.37 (2026-12-08) : etape BB de la chaine 7 (grille texte en degres : moteur 0.34.0, champ "grille" des recettes,
  `compost grille` et `--grille`, champ Grille sous la partition du chef). Detail en fin de fichier.
- v0.1.36 (2026-12-08) : etape BA3 de la chaine 7 (lignes Morceau et Parties, banque et case en panneaux flottants,
  Presets "n / N", palette toujours depliee, voix crantees en couleur, pupitre aligne). Detail en fin de fichier.
- v0.1.35 (2026-12-08) : etape BA2 de la chaine 7 (partition classique, voix par registre et en couleur, voix seule, M S,
  Clip au bout de la portee, fond Noir ou Papier). Detail en fin de fichier.
- v0.1.34 (2026-12-08) : etape BA1 de la chaine 7 (en-tete d'une ligne, Preferences, macros, mode Assigner, curseurs a
  cases, menus en colonnes). Detail en fin de fichier.
  Detail en fin de fichier.
- v0.0.2 (2026-12-01) : le clip depose porte son nom (role et tonique) au lieu de "Track 0".
- v0.0.3 (2026-12-02) : retouches apres l'ecoute du 0.1 (etape A de la chaine des retours, voir le journal).
- Essaye dans Live 12.4.16 le 2026-12-01 : voir "Ce que le palier 0 a appris".

## Decisions (Fx, 2026-12-01)

La liste complete, datee et sourcee, qui fait foi : `DECISIONS.md`. Resume des decisions de depart ci-dessous ; depuis :
partition d'orchestre et pupitres (03/12), palier 4 et chaine 5 (04/12 : batterie, macros, formes, duree par case,
edition des notes, melodie phrasee), continuite des Sets non exigee (04/12), retours sur la 0.1.18 et audit (05/12 :
interface a epurer d'apres le retour de Fx du 06/12, beaute musicale d'abord, `paliers/CHAINE-6.md`).


- Forme dans Live : un chef et des pupitres, une instance par piste. Live seul pour l'instant (pas de Bitwig).
- Le moteur de theorie s'ecrit d'abord comme une bibliotheque C++ sans JUCE, ecoutee par des clips dans Live.
  Il vit dans `plugins/compost/moteur/`, pas dans `libs/` : pas de brique commune tant que le projet est personnel.
- Pas de mini-DAW ni d'editeur interne : le piano roll de Live suffit. Cible : des clips generes par piste, en
  Session ou en Arrangement, qui s'adaptent aux retouches faites a la main (conflits detectes, reparations proposees).
- Methode Droz : on garde les regles d'etat de l'art (temps reel, etat, tests, Verdict). La limite de reglages en
  facade n'est pas une contrainte de conception pour Compost. Plafond du depot porte a 8 (PR `commun:` 56).
- Trois niveaux de savoir affiches separement : prouve, convention, imaginaire personnel.
- Regles d'ecriture : separer ce qui vient de la perception (actif par defaut, debrayable) des conventions d'une
  tradition (profils nommes d'apres leur source).
- Assistant : critique deterministe + citations + Claude par MCP. Pas de modele local.
- Licence : gratuit avant tout. Retenu par Claude a la demande de Fx : moteur et recettes en MIT, donnees en CC BY
  (tables issues de sources a partage a l'identique dans des fichiers separes, avec leur notice), plugin en AGPLv3
  (JUCE gratuit). La licence du depot reste a trancher a trois (docs/METHODE.md, 5.10).
- Styles : quatre familles (classique et savante, rock pop folk, jazz funk hip-hop, electro) et un profil
  personnalise. Mode de creation du profil personnalise a determiner : pas un entretien.
- Mode `fx-mineur-plus` confirme : mineur naturel + sensible.
- Chiffrage des accords : classique par defaut, lu dans le mode (VII = sol majeur en la mineur, I7 = do mi sol si en
  do) ; reglage d'affichage classique / moderne depuis la 0.0.3.
- Les accords sans tierce entrent dans le vocabulaire (quinte a vide, sus4, sus2, 7sus4).
- Nombre de voix elastique selon le morceau, propose par Compost avec sa raison.
- Voulu : composer hors du DAW dans un outil relie a Compost, rendu de partition complet, composition en notation.
  Cadre le 2026-12-02 dans `paliers/CADRAGE-PARTITION.md`, cinq questions a trancher par Fx.
- Mode jam : hors de Compost (projet Maraboulegue), qui pourra s'appuyer sur le meme moteur.

## Ce que le palier 0 a appris

Essai du 2026-12-01 sur le poste de Fx : Ableton Live 12.4.16, Windows, Compost 0.0.1. Constate par Fx a l'ecran et
par Claude en relisant des clips enregistres dans Live.

| Question | Reponse |
|---|---|
| Le plugin se charge, joue, se restaure avec le Set | Oui |
| La sortie MIDI apparait dans "MIDI From" | Oui : piste Compost, puis "Compost" dans la seconde liste |
| Un synthe d'une autre piste joue les notes en direct | Oui, des que la seconde liste est sur "Compost". Sur "Post FX" (le choix par defaut) : rien n'arrive, sans message |
| Precision des notes | Au plus un echantillon apres la grille (releve dans le clip enregistre, 144 BPM, 44,1 kHz, tampon de 32) |
| "Tous les roles" sur une seule piste | Les quatre roles arrivent melanges, canaux fusionnes. Deux roles sur la meme note au meme instant : Live n'en garde qu'une (3 notes de melodie perdues par mesure) |
| Chef et pupitre partagent leur etat | Oui : le pupitre joue la tonique du chef, et suit un changement de tonique a la double croche suivante |
| Glisser-deposer vers la Session | Oui : clip de 4 mesures, notes justes. Le clip s'appelait "Track 0" (corrige en 0.0.2) |

Conclusion : la forme "un chef et des pupitres, une instance par piste" tient dans Live. Une instance qui sort
plusieurs roles ne sert a rien dans Live.

Pas encore essaye : glisser-deposer vers l'Arrangement, geler ou exporter une piste pupitre seule, plus de trois
instances, beta de Live 13, reouverture du Set avec verification que le chef revoit ses pupitres.

Incident : Live a plante (violation d'acces) pendant un script de pilotage (AbletonLiveMCP) qui creait une piste MIDI
et changeait deux fois son entree vers les pistes Compost dans le meme appel. Le meme routage fait a la main, puis
par des appels separes (LiveMCP), ne plante pas. Cause non etablie ; rien n'indique Compost a ce stade. A surveiller.

Les lecons utiles a tous sont dans `docs/PIEGES.md`.

## Pieges rencontres

- `juce::MidiBuffer::addEvent` peut allouer. Le plugin ecrit dans son propre tampon, reserve dans `prepareToPlay`
  (`ensureSize`), puis le recopie dans celui de l'hote. Ne pas les echanger (`swapWith`) : on recupere alors le
  tampon de l'hote, sans reserve. Reste une alerte "temps reel" dans les tests communs : leur tampon MIDI part vide
  et grandit a la premiere note. Le wrapper VST3 de JUCE reserve le sien, donc pas d'allocation dans un vrai hote
  tant qu'un bloc reste sous environ 200 evenements.
- Date d'un evenement dans le bloc : premier echantillon a la date ou juste apres ; s'il tombe apres le bloc, il
  attend le suivant. La date absolue ne depend alors plus de la taille de bloc.

## Palier 1, journal

Deplace dans `JOURNAL-PALIER-1.md` (le 2026-12-03 : la Release reprend NOTES.md, limite de 125 000 caracteres).

## Cadrage de la partition (2026-12-02)

- `paliers/CADRAGE-PARTITION.md`, document seul, aucun code. Reprend la section "Ecrire hors du DAW" de
  `PALIER-1.md`. Recherche lue le 2026-12-02, sources dans le document.
- Recommande : la partition est une vue de la recette (le duplex passe par la recette, pas par un moteur de
  gravure) ; grille texte en degres facon RomanText ; Compost en application autonome pour l'atelier hors DAW ;
  dessin maison `droz::ui` + police SMuFL OFL au 0.x, puis Verovio (LGPL v3, bibliotheque partagee) apres un essai
  mesure, quand rythme et melodie arrivent. Pas de vue web (bug d'echelle WebView dans Live, juin 2026).
- Non verifie : taille de Verovio compile, prise en charge de son SVG par le lecteur SVG de JUCE, licence d'OSMD,
  activite de Lomse, lecture de `<numeral>` par MuseScore, desactivation de l'echelle auto dans Live 13.
- Questions pour Fx (section 7) : ou composer hors DAW, quelle ecriture texte, quoi editer d'abord, ou vit la
  partition, et comment accorder "pas d'editeur interne" (decision Produit) avec la partition en duplex.
- Relecture par un second agent (2026-12-02) : corrige la tension avec "pas d'editeur interne" (nommee, question 5),
  les phrases attribuees a Fx sans source, un exemple de grille qui ne passait pas le format, `A:` ambigu avec
  RomanText, le Standalone qui demande une PR `commun:`, le chargement d'une bibliotheque partagee non verifie,
  `<numeral>` garde avec `<words>`.

## Etapes A a K (2026-12-02 et 2026-12-03)

Deplace dans `JOURNAL-ETAPES-A-K.md` (le 2026-12-04, etape X : limite de taille de la Release).

## Etapes L a V (2026-12-03)

Deplacees dans `JOURNAL-ETAPES-L-V.md` (le 2026-12-05, etape AD : limite de la Release).

## Etapes W a ZM (2026-12-04)

Deplacees dans `JOURNAL-ETAPES-W-ZM.md` (le 2026-12-05, etape AK : limite de la Release).

## Etape AA : correctifs de l'audit du 05/12 (2026-12-05), version 0.1.19, moteur 0.20.0

Chaine 6, `paliers/CHAINE-6.md`. Les reponses de Fx (DECISIONS.md, 05/12 3 h 43) sont arrivees sur main pendant l'etape :
questions 1 a, 2 a, 9 a suivies ; question 8 b (Ecoute a 0 %) appliquee. Restent pour AB2 (CHAINE-6.md) : le
selecteur du role joue dans le bandeau superieur (question 1 : le double-clic sur le nom d'une portee, provisoire,
disparait) et les autres portees repliees sur un pupitre (nuance de la question 2).

- Cache de la table dans l'interface (`rafraichirTableAffichee`, `tableAffichee`) : copiee seulement quand son numero
  ou sa source change (avant : 160 Ko copies sous verrou a chaque evenement souris, 15 appels dont deux par mouseMove).
- Macros en rendu hors temps reel : processBlock les applique en tete de bloc quand `isNonRealtime()`
  (`Macros::suivreHorsTempsReel`, plan des cibles en atomiques, drapeau d'ecriture a part ; la minuterie ne s'en mele
  plus pendant l'export). Limite notee : un reglage lu par le chef s'entend quand le chef a recompose (comme une
  automation directe).
- Question 1 (SUPPOSE a) : un clic sur une portee ou le nom d'un role l'AFFICHE (ses reglages), le role JOUE ne change
  que par un double-clic sur le nom (barre orange = role joue). Question 2 (SUPPOSE a) : un pupitre ne montre que sa
  portee ; un clic sur son nom ouvre le menu des roles. Question 8 (b) : Ecoute a 0 %, inchangee. Question 9 (a) : la sortie "Les quatre voix" devient "Tous les roles" (chaque role pose et non muet
  sur son canal ; lecteur de lignes a plusieurs curseurs). Un Set sauve en "4 voix" joue maintenant tous les roles.
- Crans : Duree des accords (reordonnee 1/2, 1, 2, 4 ; etat 10, conversion de l'etat et des emplacements ; une
  automation ou une plage de macro enregistree avant echange 2 mesures et 1/2 mesure, continuite des Sets non
  exigee), Duree de cet accord (crans compacts sur la rangee du selecteur), Phrase (crans 1 a 16).
- Bandeau des macros en 12 points (noms en bas de casse sur deux lignes). Noms vus par l'hote alignes sur l'interface
  ("Melodie : etendue" avec la valeur en notes, "Accords : duree", "Basse : jeu"...). role, style, surprise, rythme :
  plus automatisables (identifiants gardes).
- reglagesDuRole complet (Y, YB, ZM) ; un seul releverEntrees ; versionMoteur 0.20.0 (0.19 pour Z, 0.20 pour ZM ; les
  56 rapports de reference ne changent que de premiere ligne) ; tableau des paliers et resume des decisions a jour.
- Decoupe sans changement de comportement : PluginEditor.cpp en Cycle, Selecteur, ListeProgressions, BandeParties,
  Crans, BandeMacros (+ EditeurCommun.h) ; l'etat dans Etat.cpp (+ ProcesseurCommun.h). Relecture : le decoupage
  compare ligne a ligne ne perd rien.
- Tests : etapeAA (cache, macros hors temps reel, propriete des assignations de macros sur 40 tirages, defauts et
  noms, etat 9 converti, reglagesDuRole, roles affiche et joue, Tous les roles) ; proprietes RapidCheck du moteur pour
  la melodie ZM (forme, passage, silences, liees, glide), les 16 jeux de basse, la vitesse de la batterie, les notes
  imposees. Tests d'avant adaptes (double-clic, menu du pupitre, rangs de duree, Banc garde l'ancienne "4 voix").
- Mesures (regle 17) : l'etape ne change pas ce que compose le moteur (references identiques a la premiere ligne
  pres) : pas de tableau avant / apres. Pas de MP3 (le son par defaut ne change pas ; "Tous les roles" est un choix).
- PR 107 et 126 fermees avec un mot. Leurs branches n'ont pas pu etre supprimees (refus de la session) : a supprimer a
  la main sur GitHub (fx/compost-session-test-q9, fx/compost-chaine5-taches-v2).
- Relecture par un second agent : drapeau d'ecriture partage entre fils (corrige), plan des macros lu dechire
  (corrige), table perimee au lacher d'un glisser (corrige) ; automations de duree_accord non converties (assume,
  note ci-dessus).
- Verifie : ctest 8/8 (Linux, local), `droz.py fiche-params`, captures regardees (chef 100 %, pupitre, melodie,
  selecteur) contre `docs/habillage.png`.

## Etape AB : proposition d'epuration de l'interface (2026-12-05), document et maquette, version inchangee (0.1.19)

Chaine 6, `paliers/CHAINE-6.md`. Pas de code du plugin, pas de nouvelle version. Reponses de Fx relues en AVANT TOUT
(DECISIONS.md du 05/12 ; boucle : rien de neuf depuis le 05/12 0 h ; fiche Regis : aucune note non lue).

- Inventaire de la 0.1.19, ecran par ecran : `paliers/PALIER-5.md` section 2 (environ 95 controles visibles sur un
  chef ; partition 290 points sur 880 ; pupitre vide a 60 % ; doublons de noms ; vocabulaire ; libelles de 11 points).
  Captures : `docs/inventaire-0.1.19/` (chef 100 % accords, melodie, batterie ; chef 75 % ; pupitre 100 % melodie,
  batterie ; pupitre 75 % basse).
- Outil de capture local (`docs/inventaire-0.1.19/capture_ab.cpp`, pas compile par le depot) : un chef avec les cinq
  portees posees et la basse en Fondamentale-quinte, chaque role affiche, 1100 x 880 et 825 x 660, puis un pupitre de
  chaque role ; avec un argument, il ecrit les vraies listes du plugin (choix des reglages, motifs, jeux de basse,
  rythmes par familles, modes, formes et leurs parties, styles, 24 premieres progressions de la banque). Construit par
  un `add_executable` ajoute a un plugin.cmake local, retire avant le commit ; lance sous xvfb-run.
- Proposition (PALIER-5.md sections 3 a 5) : une zone principale (la partition passe d'environ 290 a 420 points),
  quatre reglages au plus par role et "Plus" pour le reste, trois niveaux de texte (titres en capitales 12, libelles en
  minuscules 12, valeurs 14), une grille de 12 colonnes, l'orange pour ce qui joue seulement, un mot par idee, aide du
  controle survole dans le pied.
- Maquette cliquable, canvas Design prive : https://claude.ai/artifact/CPAo5yVtzpdeW29pxGAAYK (ecran "Apres", chef et
  pupitre, avec les vrais noms ; ecran "Avant" : deux captures numerotees). Copie : `docs/maquette-epuree/`.
- Dix questions a choix pour Fx (PALIER-5.md section 6) ; reponses a recopier dans DECISIONS.md. Ce que AB2 prend sans
  attendre : PALIER-5.md section 5 (role joue en haut, clic = afficher, portees repliees du pupitre, "Plus" par role,
  hierarchie de texte et grille, info-bulles devenues fausses depuis AA : partition, portees, Mode, Port MIDI).
- References lues le 05/12 (Scaler 3, Cthulhu, Captain Chords, Live 12, Ozone, ShaperBox 3, NN/g, IxDF, Apple HIG) :
  PALIER-5.md section 7, avec ce qui n'a pas pu etre lu.
- Relecture par un second agent : hauteurs du tableau 2.1 corrigees, questions 1, 4 et 5 signalent ce qui contredit
  les retours du 04/12, questions 2 et 7 disent que AB2 applique deja l'option a, gestes qui changent encore le role
  joue (double-clic, menu du pupitre) ajoutes a AB2 ; maquette : portee repliee du pupitre qui ne se repliait plus,
  saisie du chiffrage seulement case ouverte, ordre de Notes repetees, plages des gates, croix et "+ role", textes a 12.
- Mesures (regle 17) : sans objet (pas de musique touchee). Pas de MP3.

## Etape AB2 : premiere tranche de l'interface epuree (2026-12-05), version 0.1.20

Chaine 6, `paliers/CHAINE-6.md`, d'apres `paliers/PALIER-5.md` section 5 et les reponses de Fx du 05/12 (questions 1 a
et 2 a). AVANT TOUT : boucle (rien depuis le 05/12 0 h), commentaires de la maquette (aucun), notes Regis (aucune).

- Role joue : un menu "joue" dans l'en-tete, a droite du titre (chef et pupitre ; sur un chef, un role sans portee y est
  grise). C'est le seul geste qui le change. Le double-clic sur un nom de portee ou de role (provisoire depuis AA) et le
  menu des roles du pupitre sont retires (Cycle.cpp, PluginEditor.cpp).
- Clic sur une portee : l'affiche (ses reglages en bas), sur un chef comme sur un pupitre (`roleAfficheVu` ne depend
  plus du mode). Un pupitre renvoie au chef ce qu'on regle (synchroniserRoles, deja la depuis R).
- Pupitre : toutes les portees du chef (`porteesAffichees` = `porteesVues`), l'affichee ouverte, les autres repliees en
  26 points (nom, haut-parleur, filet ; `Rangee::repliee`). Un clic sur une repliee l'ouvre. Les notes MIDI entrantes ne
  vont jamais sur une portee repliee.
- "Plus" par role (PALIER-5.md 3.2, question 2 a) : quatre reglages au plus en facade, le reste derriere "Plus" (bouton
  sous le nom du role, "Moins" ouvert, sans orange). Les reglages avances prennent les demi-colonnes libres de la
  rangee quand ils y tiennent (Arpege, Batterie, Accords d'un pupitre), sinon une rangee dessous (Melodie, Accords d'un
  chef : la partition perd 58 points, la batterie tient encore, test). Etat : `plus_ouverts` (bit r), lu a 0 si absent
  ou illisible, sans monter version_etat (propriete ajoutee). Repartition : FICHE.md, bandeau du bas.
- Grille : les reglages du role sur les cinq colonnes des roles coupees en demi-colonnes (93 points), la premiere pour
  le nom et "Plus" ; meme chose sur un pupitre (la colonne du motif du role affiche seule au-dessus).
- Texte (PALIER-5.md 3.3, question 7 a appliquee d'avance) : libelles en Hanken 12 gris, tels qu'ecrits (majuscule
  initiale, plus de capitales) ; titres de zone en capitales 12 (noms des roles en bas, selecteur). Pas fait : valeurs
  en 14 (la taille des menus vient de droz::ui, PR `commun:` a proposer si Fx la veut), pads des parties (caps 10).
- Info-bulles corrigees : partition, portees, noms des roles, Mode, Port MIDI (canaux de "Tous les roles") ; crans de
  Sortie : "Tous les roles" en toutes lettres (question 9 a).
- Questions 1, 2, 8, 9 contre DECISIONS.md : 1 a et 2 a faites ici ; 8 b (Ecoute a 0 % par defaut) et 9 a (sortie
  "Tous les roles", tous les roles poses) deja justes depuis AA, verifies.
- Tests : etapeW (clic, double-clic sans effet, menu joue), pupitre (portees repliees, clic sur une repliee), role
  affiche sur un pupitre, nouveau test AB2 (Plus par role, meme rangee pour l'arpege, partition qui tient avec Plus
  ouvert, etat garde et tolerant, menu joue et roles grises), ZM (Plus ouvert pour les huit reglages). ctest 8/8 local.
- Captures avant / apres (chef et pupitre Melodie, 75, 100, 150 %, plus chef Melodie avec Plus ouvert, pupitre qui
  affiche la batterie) : `docs/captures-ab2/` ; outil `capture_ab2.cpp` (pas compile par le depot, mode d'emploi en
  tete). Comparees a `docs/habillage.png` : couleurs, polices et controles de droz::ui seulement.
- Relecture par un second agent : partition trop courte avec Plus ouvert (corrige : meme rangee quand ca tient, test de
  hauteur), menu joue pas regrise apres une automation du role (corrige), commentaires perimes (corriges), membre
  doubleClic mort (retire), notes entrantes sur une portee repliee (corrige). Assume : libelles a majuscule initiale.
- Mesures (regle 17) : sans objet, le moteur et le son ne changent pas. Pas de MP3.
- Reste pour dimanche (reponses de Fx a PALIER-5.md section 6) : bandeau de l'instance compact, macros repliables,
  ligne Morceau, selecteur d'une rangee, banque, vocabulaire, pied d'aide, point orange du role joue.

## Etape AC : la melodie chante au-dessus des accords (2026-12-05), version 0.1.21, moteur 0.21.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 151 (AB2) fusionnee a
06:26 UTC ; verrou pose a 06:42 UTC.

- Moteur (`composerMelodie`, regles `melodie-registre` refaite, `melodie-contour` refaite, `melodie-dynamique` neuve) :
  - registre par defaut do4 a do6 (avant do4 a sol5, SUPPOSE) ; fenetre de "ambitus" demi-tons qui commence sur la
    tonique ou la dominante, la plus basse au-dessus du quartile haut des voix hautes REALISEES des accords (sans la
    basse posee), ramenee sous le haut du registre s'il le faut (remarque) ;
  - squelette : seulement des sons de l'accord strictement au-dessus de sa voix haute (sinon jusqu'au haut du registre,
    sinon la fenetre et une remarque "croise") ; jamais deux notes jugees de suite a l'octave de la voix haute (critique-
    doublure), entre phrases aussi ; temps faibles d'au moins un temps au-dessus, et tous entre les notes du squelette
    qui les entourent a un ton pres ; appoggiature, retard, notes de passage, notes liees : au-dessus aussi ;
  - cadence : tonique au-dessus de la voix haute (jusqu'au haut du registre) ; sinon cadence relachee (remarque), la
    melodie reste au-dessus plutot que de croiser ;
  - arche : du bas de la fenetre au haut aux deux tiers des mesures qui chantent (la derniere, fin longue, compte comme
    la fin), puis retour en bas ; poids au carre ; un seul sommet impose (la note du squelette la plus proche des deux
    tiers porte la plus haute hauteur de la phrase, essais du plus haut au plus bas, puis sans sommet) ; temps faibles
    et ornements sous le sommet ; sur une phrase courte ou le sommet tombe dans la reprise aa', c'est la note reprise ;
  - dynamique : velocite = 90 x 10^(dB/40), 66 a 110 ; parabole -4 dB aux bords, 0 au sommet (Phrase arch, KTH) ;
    +3 dB par octave (High loud, Friberg 1991) ; +1,5 dB sur un temps fort ; sans hasard (calcul.h, pas de libm).
- Sources lues le 2026-12-05 : Music Theory, University of Queensland (sommet "reached once") ; Ewer, Secrets of
  Songwriting 2012 (sommet plutot tard) ; KTH, Phrase Arch ("crescendos and diminuendos", "parabolic function") ;
  Friberg 1991, Generative Rules for Music Performance (High Loud 3 dB/octave). Pas trouve de source chiffree pour les
  deux tiers ni pour les amplitudes : SUPPOSE, notes dans `savoir/regles/lignes.json`.
- Essaye et change : arche au milieu, quart et trois quarts (avant) -> sommet aux deux tiers, depart au tiers bas :
  sommet moyen a 0,24 (la melodie partait haut et repetait le sommet) -> sommet unique impose, depart et fin en bas ;
  sigma 1/6, 1/5, 1/4 de l'ambitus : sans effet mesurable (garde 1/4) ; cadence : tonique de la fenetre en dernier
  recours (croisait la voix haute) -> cadence relachee.
- Plugin : l'etendue se dit en intervalle ("Septieme majeure", "Octave"... "Douzieme", `nomEtendueMelodie`), menu, info-
  bulle et texte vu par l'hote (la fenetre n'a plus de notes fixes). Rien d'autre ne bouge dans l'interface (regle 18).
  Captures (outil `docs/captures-ab2/capture_ab2.cpp`, prefixe ac-) : `docs/captures-ac/` (chef Melodie, pupitre),
  comparees a `docs/habillage.png` : couleurs, polices et controles de droz::ui seulement ; la portee Melodie passe
  au-dessus de celle des accords.
- Mesures (regle 17) : `compost_moteur_mesures` (nouveau test, `moteur/tests/mesures.cpp`) sur les 76 recettes de
  `recettes/` et `recettes/ecoute/` (melodie par defaut posee si absente) ; tableaux complets :
  `recettes/ecoute/mesures-ac-avant.md` et `mesures-ac-apres.md`. Objectifs verifies a chaque PR (zero sur les temps
  forts, etendue >= 70 %, sommet moyen 0,40 a 0,80, sommet unique >= 75 %, au moins 4 velocites).

| Recette | Etendue / ambitus | Hauteurs | Sommet (place) | Sommet unique | Doubl. + crois. temps forts | Velocites |
|---|---|---|---|---|---|---|
| p-eolien-quatre-roles (audit) | 0,25 -> 0,67 | 3 -> 6 | 0,00 -> 0,50 | 0 -> 100 % | 7 -> 0 | 1 -> 15 |
| o-pop | 0,71 -> 0,46 | 7 -> 5 | 0,12 -> 0,50 | 50 -> 100 % | 30 -> 0 | 1 -> 19 |
| o-jazz | 0,73 -> 0,69 | 7 -> 7 | 0,21 -> 0,44 | 25 -> 75 % | 28 -> 0 | 1 -> 22 |
| k2-electro | 0,42 -> 0,83 | 5 -> 7 | 0,12 -> 0,50 | 0 -> 100 % | 27 -> 0 | 1 -> 24 |
| **76 recettes (moyenne / total)** | **0,59 -> 0,74** | **5,6 -> 6,6** | **0,21 -> 0,46** | **23 -> 85 %** | **617 -> 0** | **1 -> 17** |

  Sommet 0,5 = deux tiers des 3 mesures qui chantent d'une phrase de 4. Hors temps forts : 984 -> 1 avis (une doublure).
  Limite : quand les accords montent haut (voix haute vers do5), la fenetre est ramenee sous do6 et le bas de la fenetre
  sert peu (o-pop 0,46) : la proposition "accords-octave-bas" du critique ou les voix elastiques laissent la place.
- MP3 : `recettes/ecoute/mp3/ac-avant-apres.mp3` (100 BPM, rendu sec, avant puis apres : p-eolien-quatre-roles, o-pop,
  o-jazz, p-ionien-deux-phrases). Ecouter : la melodie au-dessus des accords, la montee vers un sommet puis la
  descente, les nuances (plus fort au sommet).
- References refaites (`recettes/reference`, `recettes/ecoute/reference`, moteur 0.21.0). Les recettes de base n'ont pas
  de melodie : seules leurs premieres lignes changent.
- Tests : `compost_moteur` (temps forts au-dessus dans chaque cas melodie, registre), proprietes RapidCheck (AC :
  temps forts au-dessus ou remarque, velocites 66..110 et variees, determinisme ; ZM : registre), `compost_mcp` (plus
  de croisement ni de doublure a quatre voix), `compost_moteur_mesures`, routage `etapeAC` et etapes P, AA, ZM adaptees.
- Relecture par un second agent (lecture seule), corrections faites : velocite centree sur 100 alors que le plugin la
  rapporte a 85 (melodie +18 %, sommets ecretes a 127) -> centree sur 90, bornee a 110, arche de -4 dB (a -6 dB, une phrase courte en rondes restait collee au plancher 66 : propriete RapidCheck) ; retard prepare par un temps
  faible court sous les accords, et notes liees qui deviennent longues sous eux -> refuses ; sommet impose qui coupait
  la reprise aa' sur les phrases courtes -> le sommet prend la note reprise ; domaine etendu reduit a une seule note
  au-dessus de la fenetre -> tous les sons au-dessus ; fiche de regle `melodie-registre` perimee -> refaite. Laisse
  (note) : les tests ne bornent plus l'ecart grave-aigu a l'ambitus (la melodie peut depasser le haut de la fenetre
  quand l'accord l'y pousse) ; repli "note repetee" des temps faibles qui peut redire le sommet ; un echec total reste
  possible si un saut de plus d'une octave est force (jamais vu sur 76 recettes et 600 tirages).

## Etape AD : les progressions savent ou est la cadence (2026-12-05), version 0.1.22, moteur 0.22.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 153 (AC) fusionnee a
07:48 UTC ; verrou pose a 08:42 UTC. Question 3 de Fx (05/12) : a, la reprise d'un accord est permise avec sa
probabilite mesuree par style.

- Moteur (`progression.cpp`, regles `progression-cadence` et `progression-repetition` neuves, `progression-contraintes`
  et `surprise-inclinaison` remises au propre) :
  - cadence : en fin de phrase (4 cases dans un cycle de 8 ou plus multiple de 4, sinon tout le cycle ; champ
    `phrase`), chaque accord libre pese en plus (P(tonique | accord) / P(tonique))^cadence, lu a l'ordre 1 dans le
    modele du style (borne x0,22 a x7,4) ; une progression jouee une fois finit sur la tonique (x3, SUPPOSE) apres un
    accord qui y mene ; sans table : V x2 (SUPPOSE). Le facteur est garde avec l'evenement (`Evenement::place`), ajoute
    a `poids` hors des caches, sous l'exposant b : generateur, suggestions, catalogue et queue le voient ;
  - reprises : une case libre peut reprendre l'accord de la case libre d'avant (le meme accord tenu), jamais au debut
    d'une phrase ni contre une case imposee ; probabilite repetition x (1 + acceleration x (1 - 2x)). Le generateur
    tire un motif de reprises (cle `Usage::tenue`), le refait si le motif n'est pas admis (moins de deux accords, ou un
    evenement libre sans accord possible), puis tire la progression ; a Surprise 0, le motif admis le plus probable. Le
    catalogue est le melange des motifs les plus probables (12 en triades, 6 en quatre sons ou avec emprunts, masse
    0,995), chaque progression pesant P(motif) x sa part dans son motif, renormalise sur les motifs admis ; la queue
    tire un motif par essai ; les scores de style lisent la suite des accords nouveaux (une boucle qui finit sur son
    accord de depart n'est plus notee 0 partout) ;
  - Demande : `cadence` (0 par defaut = avant), `phrase`, `repetition` (0 par defaut, -1 = du style),
    `acceleration` ; recette : `harmonie.cadence` (1 par defaut), `harmonie.phrase`, `harmonie.repetition` et
    `harmonie.acceleration` ("style" par defaut) ; profil : `repetition`, `acceleration` (pop rock 0,356 et 0,15).
- Mesures dans les corpus (`outils/donnees/repetitions.py`, archives de `sources.json`, empreintes verifiees) : reprises
  par case 0,363 (Billboard), 0,344 (Rock Corpus), 0,356 ensemble ; Billboard 0,395 en premiere moitie de ligne, 0,340
  en seconde (acceleration 2(d - f)/(d + f) = 0,15) ; fins de ligne en fin de section : V 0,34, I 0,32, IV 0,13, bVII
  0,06 ; part des fins sur une cadence (V, I apres V/IV/bVII, IV ou bVII puis I) : 0,72 en fin de section, 0,63 au
  milieu. Reprise selon la duree de la case (Billboard) : 0,60 a 1/2 mesure, 0,38 a 1, 0,41 a 2 : pas de baisse avec la
  duree, la meme repetition vaut pour toutes les durees. ChoCo et Chordonomicon n'ont pas de durees : les autres styles
  gardent l'interdiction (aucune reprise), comme CHAINE-6.md le demande.
- Plugin : reglage "Rythme harmonique" (`rythme_harmonique`, 73e, en fin de liste ; Style, Par case, Accelere ; defaut
  Style), derriere "Plus" des Accords sur le chef (regle 18), range dans les emplacements ; il entre dans le contexte
  du choix et la cle de la liste. Un etat d'avant le rang (heritage) recompose sans cadence ni reprise.
  Captures (outil `docs/captures-ad/capture_ad.cpp`) : `docs/captures-ad/` (bandeau des Accords, Plus ouvert, 75, 100
  et 150 %), comparees a `docs/habillage.png` : crans de droz::ui, couleurs et polices de la charte, rien d'autre ne
  bouge.
- Mesures (regle 17) : `compost_moteur_cadences` (nouveau test, `moteur/tests/cadences.cpp`, objectifs verifies a
  chaque PR) ; tableaux complets : `recettes/ecoute/mesures-ad.md`. Extrait (120 tirages, ionien, en boucle) :

| Style, 8 cases | Fin du cycle : cadence | Milieu : cadence | Milieu : sur V (demi-cadence) | Reprises (1re / 2e moitie) |
|---|---|---|---|---|
| Pop rock | 0,93 -> 0,97 | 0,69 -> 0,72 | 0,23 -> 0,38 | 0 -> 0,335 (0,375 / 0,315) |
| Jazz | 0,91 -> 0,99 | 0,72 -> 0,83 | 0,38 -> 0,71 | 0 -> 0 |
| Latin et bresil | 0,94 -> 1,00 | 0,66 -> 0,89 | 0,34 -> 0,70 | 0 -> 0 |
| Classique | 0,82 -> 0,85 | 0,69 -> 0,83 | 0,45 -> 0,73 | 0 -> 0 |
| Electro | 0,93 -> 0,97 | 0,71 -> 0,69 | 0,26 -> 0,31 | 0 -> 0 |
| **Corpus (Billboard)** | 0,72 (fin de section) | 0,63 | 0,25 (0,34 en fin de section) | 0,356 (0,395 / 0,340) |

  Les boucles qui partent de la tonique finissent deja souvent sur un accord qui y ramene (le modele lit la fin de la
  boucle) : la cadence de fin de cycle bouge peu ; ce qui change, c'est la demi-cadence au milieu, et les styles ou V
  mene a la tonique (jazz, latin, classique) la marquent le plus ; l'electro, le metal, le hip-hop, dont les tables ne
  font pas de V un chemin vers la tonique, bougent peu (d'apres le style). Recettes : 0,73 -> 0,75 de fins sur une
  cadence, 0,04 de reprises (la plupart des recettes imposent leurs accords).
- MP3 : `recettes/ecoute/mp3/ad-avant-apres.mp3` (100 BPM, rendu sec, deux tours chacun ; recettes de 8 accords libres,
  do ionien, basse et melodie, ecrites pour l'ecoute) : pop rock avant (I vi I vi IV V I vi) puis apres (I I IV V | I I I
  V : reprises en debut de phrase, V a la fin de chaque phrase), jazz avant (I IV I IV iii vi ii V) puis apres (I IV I V
  | I vi ii V : demi-cadence au milieu). Ecouter : la fin de la premiere phrase qui suspend sur V, l'accord qui dure
  deux cases en debut de phrase en pop.
- Tests : `compost_moteur` (`cadencesEtReprises` : demande par defaut = generateur d'avant, reprises jamais en debut de
  phrase ni sur une case imposee, deterministes, jazz sans reprise, catalogue melange ordonne et sans doublon, queue
  hors de la tete, demi-cadence a la case 4, progression jouee une fois finie sur I, bornes), `compost_moteur_cadences`,
  `compost_mcp` (catalogue de 4 cases : 294 progressions avec les reprises, 186 sans), routage `etapeAD` ; essais
  d'avant adaptes la ou ils supposaient un accord nouveau par case (Par case pose dans le Banc : saisie, strumming,
  etape W, etape Z, notes liees ; positions du rang dans la masse listee ; etats d'avant le rang ; pentatonique
  impaire : composee avec une reprise, refusee en Par case). `COMPOST_ROUTAGE="etape4 rangG"` lance seulement ces
  groupes du test de routage.
- Relecture par un second agent (lecture seule), corrections faites : un motif qui collait le depart sur la tonique
  contre une tonique imposee faisait echouer le generateur (76 graines sur 200 pour "? ? I ?") -> motifs admis
  verifies, retires sinon ; la masse des motifs sans progression perdue dans le catalogue -> renormalisee ; generateur
  et queue qui retombaient sur "aucune reprise" au lieu de retirer -> retirent ; Surprise 0 qui variait avec la graine ->
  motif le plus probable ; le reglage pas range dans les emplacements (choix perdu) -> range ; les etats d'avant le rang
  qui ne redonnaient plus leur progression -> sans cadence ni reprise ; cout du catalogue (8 cases, quatre sons :
  268 ms avec 16 motifs) -> 6 motifs en quatre sons ; un evenement qui couvre deux fins de phrase compte une fois ;
  arrondi au pair de Python dans le script -> au plus proche. Laisse (note) : les suggestions ignorent les reprises
  (marges exactes sans repetition) ; la part d'une progression tiree dans la queue n'est pas renormalisee.
- Limites et a decider :
  - le cycle par defaut d'une instance neuve (la eolien, 4 cases, pop rock, rang 50 %) devient i i i iv : la liste
    melangee met en tete les progressions a reprises (moins d'accords, chacun plus probable) ; question posee a Fx
    (garder Style par defaut ou Par case) ;
  - sur 8 cases en quatre sons, les 500 progressions listees couvrent environ 16 % du style (52 % avant) : au-dela, le
    curseur Commune -> Rare tire dans la queue (au poids du style, pas a la rarete) ;
  - un accord repris est tenu a la lecture, mais rejoue dans le clip et par compost::rythmer avec Notes communes
    "Rejouees" (deja vrai pour deux cases imposees au meme accord) : a unifier ;
  - Rock Corpus compte aussi les frontieres de debut de phrase (il ne marque pas les phrases), Billboard seulement
    l'interieur des lignes ; les deux sont fondus dans 0,356.

## Etape AE : courbe de tension et forme qui pilote la musique (2026-12-05), version 0.1.23, moteur 0.23.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 155 (AD) fusionnee a
10:17 UTC ; verrou pose vers 10:35 UTC.

- Sources lues le 05/12 : Farbood 2012 (modele de tension, Music Perception 29(4) : nuance et hauteur de la melodie
  pesent 3, densite d'attaques et tempo 2, harmonie, basse et voix interieures 1 ; 2661 auditeurs) ; Van Balen,
  Burgoyne, Wiering et Veltkamp 2013 (ISMIR, 6462 sections de Billboard : le refrain un peu plus aigu, plus rugueux,
  timbre plus varie, plage dynamique plus etroite ; sonie seule non significative) ; regle "Harmonic Charge" de KTH
  (Friberg, Sundberg : accords eloignes de la tonique plus forts, sans valeur chiffree sur la page). Deja lues le 01/12 :
  Lerdahl via Henry 2017 et Wagner 2014 (delta = i + j + k, surface), Herremans et Chew 2016, Solberg 2014 et Raveform
  (sections de l'electro). Toutes dans `savoir/regles/navigateur-formes.json` (regles `tension-harmonique`,
  `tension-courbe`, `tension-roles`, `forme-profil`).
- Moteur (`compost/tension.h`, `tension.cpp`) : distance de Lerdahl (12 pas ; la sensible d'un mode mineur reste dans
  sa region, SUPPOSE), tension harmonique par case (delta depuis la tonique + surface), courbe de tension par case (0 a
  1 : energie + 0,35 x ecart harmonique / 12 + 0,1 x arche + pente x place), profils des 18 parties connues,
  `profilSelon` (une energie donnee : densite et registre suivent l'ecart), outils des roles (nuance 0,7 + 0,6 t,
  eclaircir batterie et arpege, densite de la melodie d'un cran, registre et elevation de la melodie, octave de plus a
  l'arpege). Recette : `"tension": true`, `sections[].partie`, `sections[].energie` ; `harmonie.cadence` multipliee par
  le facteur de la partie ; `ReglagesMelodie::elevation` (la fenetre de la melodie part plus haut au-dessus des
  accords). Sans "tension" : les fichiers d'avant a l'octet (fichiers de reference inchanges, seule la ligne de version
  des rapports change).
- Plugin : reglage "Energie de cette partie" (`energie_partie`, 74e, en fin de liste : Auto, Sans, Nue, Calme, Moyenne,
  Haute, Pleine ; defaut Auto), crans sur une rangee dans la rangee de la forme (regle 18), range par emplacement ; la
  partie de chaque emplacement vient de la forme (`partiesDesFormes`, calcule a la construction, lu sans verrou par le
  fil du chef). La recette du chef porte la tension, la partie et l'energie donnee ; `Table::nuance` (velocite des
  accords par case, lue par `frapper` et le clip) ; les lignes recoivent la courbe (basse, arpege, melodie, batterie) et
  le profil (registre, densite, ouverture). Etat d'avant (sans le reglage) : Sans, lui et ses emplacements. Le facteur de
  cadence entre dans le contexte du choix (`Contexte::cadence`) : la liste change avec la partie.
- Mesures (regle 17) : `compost_moteur_tension` (nouveau test, objectifs verifies a chaque PR) ; tableau complet :
  `recettes/ecoute/mesures-ae.md`. Ensemble des 71 recettes d'ecoute, chacune jouee en intro, couplet, refrain :

| Partie | Velocite moyenne | Ecart type dans la partie | Attaques par mesure (lignes) |
|---|---|---|---|
| Avant (sans tension) | 83,2 | 7,0 | 13,2 |
| Intro | 74,2 | 9,2 | 8,7 |
| Couplet | 80,7 | 9,7 | 13,2 |
| Refrain | 97,5 | 10,1 | 13,2 |

  Melodie du refrain 1,81 demi-ton plus haut que celle du couplet en moyenne (9 recettes avec melodie) ; correlation
  tension harmonique / velocite des accords de 0,89 a 0,99 (0 avant : velocite fixe). Distances : I -> V 5, IV 5, vi 7
  (Henry 2017), ii 8, iii 7, viio 8, bVII 10, bVI 14 ; i -> V en mineur 6.
- MP3 : `recettes/ecoute/mp3/ae-forme-avant-apres.mp3` (110 BPM, rendu sec, 52 s chacune) : une forme couplet-refrain
  entiere (intro, couplet, refrain, couplet, refrain, outro, 4 mesures chacune ; la eolien, pop rock, basse en croches,
  arpege, melodie, batterie rock), une recette par partie comme le plugin les compose (`recettes/ecoute/ae-forme/`, la
  version "avant" = les memes sans "tension" ni "partie"), enchainees par `outils/rendu/enchainer_midi.py`. Avant :
  six fois la meme chose. Apres : intro nue (arpege en croches une sur deux, batterie sans charleston hors des temps,
  melodie plus clairsemee, plus douce), refrain plus fort, plus aigu, melodie plus dense, arpege sur deux octaves,
  outro qui retombe. Ecouter : le passage couplet -> refrain, et les accords tendus (V, ii) un peu plus appuyes.
- Captures : `docs/captures-ae/` (rangee de la forme, couplet-refrain, Refrain, 75, 100 et 150 %), comparees a
  `docs/habillage.png`.
- Tests : `compost_moteur` (groupe "tension" : distances de Henry, i -> V en mineur, courbe bornee et deterministe, V plus
  tendu que I, roles qui la lisent, refrain plus fort et plus aigu que le couplet, intro eclaircie, champs refuses hors
  bornes, profils complets), `compost_moteur_tension`, routage `etapeAE` (reglage, recette, table, clip, etat d'avant) ;
  `tests/chef-defaut.json` porte la tension et la partie.
- Relecture par un second agent (lecture seule), corrections faites : la courbe appliquee a la batterie avant
  `basseSurKick` faisait passer des kicks fantomes (30) au-dessus du seuil -> courbe sur une copie ; la liste changeait
  avec la partie sans que le choix le sache -> `Contexte::cadence` (et la partie passee a `reglagesDe` pour les
  emplacements, a l'ecriture et a la lecture de l'etat) ; le V du mineur sortait a 11 (changement de region) -> la
  sensible reste dans la region (6) ; l'arche se decalait quand la phrase ne divise pas le cycle -> comptee dans le
  cycle. Laisse (note) : au changement d'emplacement, une table peut etre calculee une fois avec la partie nouvelle et
  les reglages d'avant (recalculee aussitot).
- Limites et a decider : les valeurs des profils, des poids et des seuils sont SUPPOSE (seul le sens des ecarts est
  source) ; une recette de plusieurs parties (ligne de commande) garde registre et densite de la melodie pour toute la
  piece ; l'ouverture des voix des accords eux-memes n'est pas faite (seul l'arpege s'ouvre) ; le tempo, autre indice de
  Farbood, n'est pas touche (c'est l'hote qui le donne).

## Etape AF : ornements d'accords (2026-12-05), version 0.1.24, moteur 0.24.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 159 (AE) fusionnee a
11:42 UTC ; verrou pose vers 12:15 UTC. Reponse de Fx suivie : question 5 b (menu du type et curseur de quantite).

- Sources : Wikipedia "Nonchord tone" et "Added tone chord" (lues le 04/12, cadrage de l'etape Y) ; J. Peterson,
  "Embellishing Tones", Open Music Theory (lu le 05/12) : appoggiature "usually on a strong part of the beat", quittee
  par degre, "more common ... left by motion downward" ; anticipation "a chord tone heard early", "usually on a weaker
  part of the beat", quittee par la meme note. Regle `accords-ornements` (`savoir/regles/motifs.json`).
- Moteur (`compost/ornements.h`, `ornements.cpp`) : `orner` pose les ornements sur des notes deja rythmees
  (`rythmerAccords`), voix du haut seulement ; un tirage par accord (`Usage::accordOrnement`, nouveau numero 14) compare
  a la quantite ; le type de chaque accord est choisi d'abord, une appoggiature et l'anticipation de l'accord suivant
  (meme voix) gardent celle dont le tirage est le plus petit : plus de quantite garde les ornements d'avant.
  Appoggiature : degre de la gamme au-dessus (1 ou 2 demi-tons), la moitie de la premiere frappe (une noire au plus),
  resolution a 0,8 de la force ; une frappe de moins d'une croche est remplacee, la suivante resout. Note ajoutee : add9
  (2 fois sur 3) ou add6 d'une triade majeure ou mineure, dans la gamme, placee entre les voix au plus loin des notes de
  l'accord, pas sous le sol 3, suit les frappes du haut a 0,85. Anticipation : la note du haut de l'accord suivant, une
  croche avant, si elle n'est pas deja dans l'accord d'avant ; la voix du haut d'avant (et une note ajoutee de meme
  hauteur) s'arrete la. Recette : `harmonie.ornements` { type, quantite } ; l'export MIDI les pose (un plaque fusionne
  les accords repetes, comme avant ; quantite 0 : l'export d'avant a l'octet).
- Plugin : reglages `accords_ornement` (75e, Appoggiature / Note ajoutee / Anticipation / Les trois) et
  `accords_ornements` (76e, 0 a 100 %, defaut 0), en fin de liste, ranges dans les emplacements, suivis par les pupitres
  (reglages des Accords, `nbReglagesRoles` 31) ; menu sur une demi-colonne et curseur derriere "Plus" des Accords (regle
  18). `ecrireOrnements` (Chef.cpp) appelle `orner` sur les notes que la lecture joue (motifs, durees, gate), puis remplit
  `Table::sansVoix` (la voix du haut des accords dont le haut change) et la ligne `Table::ornements` (partie 5, canal des
  accords, nuance de la case a la lecture). `frapper` saute les voix de `sansVoix` ; la ligne joue avec les Accords
  (`lignesMax` 5) ; `notesDuRole` (clip, portee) fait le meme calcul (hauteur hors bornes pour les voix laissees, puis la
  ligne). `memeJeu` compare aussi `sansVoix` et la ligne ; une nouvelle table prise au milieu d'un accord rattaque la
  voix du haut de la ligne comme ses frappes (`reprendreOrnements`). Recette du plugin : `harmonie.ornements` quand la
  quantite est au-dessus de 0. Etat inchange (version 10) : un etat d'avant prend 0 %.
- Mesures (regle 17) : `compost_moteur_ornements --verifier` (nouveau test), tableau complet :
  `recettes/ecoute/mesures-af.md`. 71 recettes d'ecoute, accords seuls avec leur motif :

| Type | Quantite | Accords ornes | Voix du haut etrangere aux changements | Attaques du haut par accord | Appoggiatures resolues par degre | Notes ajoutees dans la gamme / doublees / ecart moyen | Anticipations a la croche |
|---|---|---|---|---|---|---|---|
| avant (aucun) | 0 % | 0.00 | 0.00 | 1.84 | - | - | - |
| appoggiature | 30 % | 0.35 | 0.32 | 2.17 | 169 / 169 | - | - |
| appoggiature | 60 % | 0.57 | 0.52 | 2.39 | 277 / 277 | - | - |
| appoggiature | 100 % | 1.00 | 0.91 | 2.79 | 485 / 485 | - | - |
| note ajoutee | 30 % | 0.26 | 0.00 | 1.84 | - | 125 / 0 / 1.94 | - |
| note ajoutee | 60 % | 0.42 | 0.00 | 1.84 | - | 203 / 0 / 2.19 | - |
| note ajoutee | 100 % | 0.72 | 0.00 | 1.84 | - | 347 / 0 / 2.12 | - |
| anticipation | 30 % | 0.21 | 0.00 | 2.03 | - | - | 103 / 103 |
| anticipation | 60 % | 0.34 | 0.00 | 2.14 | - | - | 166 / 166 |
| anticipation | 100 % | 0.56 | 0.00 | 2.33 | - | - | 273 / 273 |
| les trois | 30 % | 0.21 | 0.03 | 1.94 | 13 / 13 | 50 / 0 / 2.10 | 41 / 41 |
| les trois | 60 % | 0.33 | 0.05 | 2.02 | 29 / 29 | 66 / 0 / 2.26 | 67 / 67 |
| les trois | 100 % | 0.62 | 0.20 | 2.20 | 100 / 100 | 109 / 0 / 2.14 | 94 / 94 |

  "Voix du haut etrangere aux changements" : part des attaques de la voix du haut au debut d'un accord qui ne sont pas
  une note de l'accord (0 avant : aucune tension melodique dans les accords). La part d'accords ornes reste sous la
  quantite pour la note ajoutee (pas sur les accords de septieme ni diminues) et l'anticipation (pas sur le premier
  accord, ni quand la note est deja la).
- MP3 : `recettes/ecoute/mp3/af-ornements.mp3` (90 BPM, rendu sec, accords et basse pulsee, la eolien, i VI III VII i
  iv VII III, 21 s chacun) : avant, appoggiature 60 %, note ajoutee 100 %, anticipation 100 %, les trois 60 %
  (recettes `recettes/ecoute/af-ornements/`). Ecouter : la voix du haut qui attaque un ton au-dessus puis se pose ; la
  couleur add9 ; la note du haut qui arrive en avance sur le temps faible.
- Captures : `docs/captures-af/` (chef a 75, 100 et 150 %, pupitre Accords a 100 %, "Plus" ouvert), comparees a
  `docs/habillage.png` : menu et curseur de droz::ui, orange seulement pour la valeur reglee.
- Tests : `compost_moteur` (groupe "ornements"), `compost_moteur_ornements`, routage `etapeAF` (reglages, recette,
  table, la lecture joue le clip pour les quatre types en plaque et en gallop sans note pendue, etat).
- Relecture par un second agent (lecture seule), corrections faites : en Instantane, changer seulement les ornements
  passait par `memeJeu` (la voix du haut se taisait) -> `sansVoix` et la ligne compares ; table prise au milieu d'un
  accord : la voix du haut ne se rattaquait pas -> `reprendreOrnements` ; anticipation sur une note ajoutee de meme
  hauteur -> la note ajoutee s'arrete ; plus de quantite pouvait retirer une anticipation -> choix des types d'abord,
  conflit tranche par le tirage ; quantite ecrite par `std::to_string` (separateur de la langue) -> `centiemes` ;
  velocite de la ligne arrondie en deux temps -> un seul, comme le clip. Laisse (note) : la ligne de commande fusionne
  les accords repetes d'un plaque, le plugin non (memes regles, pas forcement les memes accords ornes) ; en export
  une piste par voix, une quantite au-dessus de 0 fusionne les unissons entre voix.
- Limites et a decider : forces (0,8, 0,85), proportion add9 / add6, appoggiature toujours par-dessus, anticipation
  rejouee plutot que liee : SUPPOSE. Pas de retard (note de l'accord d'avant tenue puis resolue) : a proposer a Fx si
  le reste plait.

## Etape AG : ternaire, swing, reglages de la batterie, jeux de basse (2026-12-05), version 0.1.25, moteur 0.25.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 161 (AF) fusionnee a
13:07 UTC ; verrou pose a la suite. Reponses de Fx suivies : 6 b (Swing, Force des fantomes, Ouverture du charley ;
Ternaire pour toute la piste) et 7 a "et plus" (inventaire large de jeux de basse).

- Sources lues le 05/12 (liste dans les regles `basse-jeu-dessins`, `rythme-ternaire`, `batterie-fantomes`,
  `batterie-ouverture`) : LANDR "10 bassline styles" ; Attack Magazine "Warehouse rolling techno bass" ; Bonedo
  "Psytrance produzieren #1" ; Wikipedia "Heavy metal gallop" et "Dub music" ; Talkingbass "Bossa nova bass lines" ;
  Splice "How to write a bassline for different genres" ; Soundfly (afrobeat) ; Open Music Theory "Swing rhythms" et
  Yamaha (lus le 04/12, PALIER-4.md 7.3). Aucune source ne donne de grille pour pointee, slap, dub, drum and bass,
  hip-hop, afrobeat : dates deduites, SUPPOSE.
- Moteur : `compost/ternaire.h` (`placerTernaire`, `ternariser`, `finTernaire`) : un seul calcul, pose au dernier moment
  (export MIDI ; table du plugin) sur des notes ecrites droit ; dans chaque temps la seconde croche passe a 1/2 + swing/6,
  lineaire par morceaux ; attaques hors de la grille des doubles croches et fins sur la grille des triolets immobiles
  (jamais applique deux fois, le shuffle reste juste). Recette : `"ternaire": true` (racine), `roles.batterie.swing`,
  `fantomes`, `ouverture` ; `swingDesRoles` (la basse calee sur le kick prend le swing de la batterie) ; `reglerBatterie`
  (charley ouvert dans l'ordre et du 4, du 2, du 3, du 1 ; fantomes = fantomes x 85, 0,35 donne 30) apres l'eclaircie et
  avant la courbe. La partition MusicXML et le rapport restent ecrits droit (comme une partition de jazz "swing").
  `JeuBasse` : roulante, psytrance, pointee, galop, slap, dub, drumAndBass, hipHop, bossa, afrobeat au bout de la liste.
- Plugin : `ternaire` (77e reglage, crans "Croches" Droites / Ternaires dans le bandeau superieur du chef ; colonnes
  du bandeau resserrees pour garder l'etat a droite), `batterie_swing` (78e, en facade de la Batterie),
  `batterie_fantomes` (79e, 35 %) et `batterie_ouverture` (80e) derriere "Plus" de la Batterie ; ranges dans les
  emplacements (`reglagesDe` lit le ternaire, qui change la table des accords), les trois de la batterie suivis par les
  pupitres (`nbReglagesRoles` 34). `basse_jeu` a 26 valeurs (menu : familles Electro, Rock et funk, Reggae latin afro ;
  echelle du plus simple au plus dense d'apres les mesures). `appliquerTernaire` (Chef.cpp) en fin de `composerTable` :
  lignes (tolerance d'un millieme de noire, dates en float) et frappes des motifs, retriees par insertion. Etat
  inchange (version 10) : un etat d'avant prend les defauts.
- Mesures (regle 17) : `compost_moteur_rythme --verifier` (nouveau test), tableau complet `recettes/ecoute/mesures-ag.md`.
  Ternaire sur 61 recettes avec des roles : rapport longue / courte des croches 1,00 -> 2,00 (accords, arpege, melodie,
  basse), 1,08 -> 1,99 (batterie : shuffle et jazz deja ternaires) ; plus aucun contretemps droit ; attaques sur les temps
  inchangees ; sans ternaire, 61 exports identiques a l'octet. Swing de la batterie 0 / 50 / 100 % : 1,08 / 1,44 / 1,99.
  Fantomes 0 / 35 / 70 / 100 % : 0 / 152 / 152 / 152 notes, force 30 / 59 / 85. Charley ouvert 0 / 25 / 50 / 100 % :
  0,71 / 1,19 / 1,83 / 3,04 ouverts par mesure, aucun doublon. Jeux (attaques par mesure) : drum and bass 2, dub et
  hip-hop 3, bossa 4, pointee 5, afrobeat 6, slap 9, galop et psytrance 12, roulante 16.
- MP3 (100 BPM, la eolien, i VI III VII, deux tours de 4 mesures, recettes `recettes/ecoute/ag-rythme/`) :
  `ag-ternaire.mp3` (tous les roles en croches, droit puis ternaire) ; `ag-batterie-reglages.mp3` (funk : swing 0, 50,
  100 % ; fantomes 0 et 100 % ; charley ouvert 25 et 100 %) ; `ag-basse-jeux.mp3` (les dix jeux, chacun sous une
  batterie de son style). Ecouter : le balancement du ternaire, la caisse claire fantome du funk, l'ouvert du "et" du 4,
  et juger les jeux deduits (slap, dub, afrobeat).
- Captures : `docs/captures-ag/` (chef a 75, 100 et 150 %, pupitre Batterie a 100 %, "Plus" ouvert), comparees a
  `docs/habillage.png` : crans et curseurs de droz::ui, orange pour la valeur reglee ; l'etat du bandeau superieur
  ("Lecture, 120 BPM") tient encore a 100 %.
- Tests : `compost_moteur` (groupe "ternaire", jeux de basse dans "lignes"), `compost_moteur_rythme`, routage `etapeAG` ;
  `etapeV` compte 8 reglages "batterie..." retires, `etapeAF` accepte plus de 76 reglages ; essais MCP : jeu refuse
  "zouk" (slap existe). pluginval niveau 5 : SUCCESS. `droz.py fiche-params` : vert.
- Relecture par un second agent (lecture seule), corrections faites : la fin d'une note de shuffle (2/3) etait deplacee
  en ternaire et mordait sur la courte suivante -> `finTernaire` laisse les fins sur la grille des triolets ; tolerance
  trop serree pour les dates en float de la table (3/4, 5/4, cycles longs) -> un millieme de noire ; frappes des motifs
  retriees apres deplacement.
- Limites et a decider : doubles croches en ternaire placees lineairement (1/3, 5/6) ; swing a la croche seulement (pas
  de "swing 16") ; ordre du charley ouvert ; forces douces de roulante et psytrance : SUPPOSE. Les grooves par pas et
  les accents partages sont l'etape AH.

## Etape AH : grooves et grille rythmique commune (2026-12-05), version 0.1.26, moteur 0.26.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 163 (AG) fusionnee a
14:02 UTC ; verrou pose a 14:42 UTC. Decision suivie : "humaniser n'apporte pas de groove" (01/12) : des gabarits
publies, pas du hasard.

- Sources lues le 05/12 (regles `groove-gabarits`, `accents-grille-commune`, `melodie-caisse-claire`) : Attack Magazine,
  entretien avec Roger Linn sur le swing de la MPC (seconde double croche de chaque croche retardee ; 50 % droit, 54 %
  detend sans sonner swing, 66 % triolet parfait, reglages utiles jusqu'a environ 70 %) ; Biamonte, "Formal functions
  of metric dissonance in rock music" (Routledge Companion to Popular Music Analysis, 2018, p. 192-194 : la melodie fait
  contrepoint au backbeat en appuyant 1 et 3 ou les contretemps, les couches se rejoignent en fin de phrase ; le kick et
  la basse coincident souvent) ; Berklee Online, "Singers: how to talk to your band about grooves". Non lu (page
  refusee) : Camara et al. (RITMO, Oslo) sur le jeu laid-back et pushed : amplitudes de En arriere / En avant SUPPOSE.
- Moteur : `compost/groove.h` (gabarits, `placerGroove`, `forceGroove`, `grooverForces`, `grooverDates`,
  `accentsBatterie`, `caisseClaire`, `backbeat`, `motifDesAccents`, `attaquesAccords`, `calerMelodie`) ; recette :
  `"groove"` (racine), `harmonie.accents` ("motif", "batterie"), `roles.melodie.accents` ("libre", "batterie",
  "accords") ; `motifDesAccords` (recette.h) donne le motif que les accords jouent, lu par l'export et par la grille de
  la melodie. Le groove se pose a l'export : forces sur les dates droites, ternaire, puis decalages sur les notes restees
  sur la grille des doubles croches. La melodie se cale dans `composer`, avant le critique.
- Plugin : `groove` (81e reglage, menu dans le bandeau superieur du chef, a cote des Croches), `accords_accents` (82e,
  derriere "Plus" des Accords : chez le chef, une rangee de plus, les reglages avances passent a la ligne au-dela de
  9 demi-colonnes), `melodie_accents` (83e, en facade de la Melodie, la place libre de la rangee). Ranges dans les
  emplacements ; les deux accents suivis par les pupitres (`nbReglagesRoles` 36). Table : `grooverForcesTable` avant
  `appliquerTernaire`, `grooverDatesTable` apres ; accords sur la batterie dans `ecrireLignes` (frappes de la premiere
  mesure, gate pose) ; melodie calee dans `ecrireMelodie` (batterie de la table, frappes de la table). Etat inchange
  (version 10) : un etat d'avant prend les defauts.
- Mesures (regle 17) : `compost_moteur_accents --verifier` (nouveau test), tableau `recettes/ecoute/mesures-ah.md`. Neuf
  recettes avec une melodie, chacune sur cinq batteries (45 pieces). Melodie sur la caisse claire, styles a backbeat :
  33 % -> 0 % (calee sur la batterie ou sur les accords). Melodie sur un accent permis (kick) : rock 42 -> 54 %, funk
  47 -> 55 %, boom bap 34 -> 55 %, house 42 -> 42 %, reggae 20 -> 20 % (une seule frappe, au 3). Attaques deplacees : 33
  a 46 %. Aucune note perdue. Accords sur les accents de la batterie : 76 % (motif) -> 100 %. Grooves sur l'export :
  seconde double croche a 54,2 / 57,9 / 62,1 / 66,7 / 70,8 % de la croche ; temps 2 et 4 a +14,6 ms (En arriere) et
  -10,4 ms (En avant) a 120 BPM ; Accents : forces 92 / 85 / 86 / 72 / 28 (1, 3, 2 et 4, contretemps, doubles) contre
  84 / 82 / 86 / 80 / 35. Groove aucun et melodie libre : exports identiques a l'octet.
- MP3 (100 BPM, la eolien, i VI III VII, deux tours de 4 mesures, recettes `recettes/ecoute/ah-grooves/`) :
  `ah-grooves.mp3` (batterie funk, basse funk, arpege en doubles croches : aucun, MPC 54, 62, 66, 71, En arriere,
  Accents) ; `ah-accents.mp3` (batterie rock : melodie libre, calee sur la batterie, sur les accords en tresillo ; puis
  batterie funk : accords en croches, puis sur les accents de la batterie). Ecouter : le balancement des doubles croches
  de 54 a 71 %, la caisse claire un peu en retard de En arriere, la melodie qui quitte les temps 2 et 4, les accords qui
  frappent avec le kick et la caisse claire.
- Captures : `docs/captures-ah/` (chef a 75, 100 et 150 %, Accords avec "Plus" ouvert ; chef Melodie et pupitre Melodie a
  100 %), comparees a `docs/habillage.png`.
- Relecture par un second agent (lecture seule), corrections faites : le motif des accents des accords etait lu sur la
  batterie finale (fantomes rendus plus forts par le reglage ou la tension comptes comme accents) -> pris sur le patron,
  avant les reglages de jeu (`Composition::motifAccents`) ; En arriere, En avant et Accents lisaient la mesure de 4 temps
  en toute mesure -> seulement en 4/4 (`grooveSelonMesure`) ; une note a l'attaque hors grille (ternaire) gardait sa fin
  et chevauchait la suivante avancee -> la fin suit ; `calerMelodie` : la note d'avant suivie d'un court silence n'etait
  pas raccourcie -> elle s'arrete avant l'attaque avancee ; batterie sans accent : le motif choisi (comme le plugin).
  Reste noté (mineur) : un motif de 3 noires lit les pas du groove dans le motif.
- Tests : `compost_moteur` (groupe "groove"), `compost_moteur_accents`, routage `etapeAH` ; `etapeAG` accepte plus de 80
  reglages ; `etapeAA` : moteur 0.26.0, dix reglages a la Melodie.
- Limites et a decider : amplitudes de En arriere / En avant et facteurs des Accents (SUPPOSE) ; un seul groove pour
  toute la piste (pas un par role) ; grooves extraits d'enregistrements (Groove MIDI Dataset) pas faits ; calage de la
  melodie a une double croche au plus ; la grille "Accords" ignore les motifs propres aux cases.

## Etape AI : modulation et emprunts phrases (2026-12-05), version 0.1.27, moteur 0.27.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 165 (AH) fusionnee a
15:52 UTC ; verrou pose a 16:42 UTC.

- Sources lues le 05/12 (regles `modulation-tons-voisins`, `modulation-pivot`, `modulation-retour`, `modulation-directe`
  de `savoir/regles/progressions.json`) : Open Music Theory (Gotham et al.), "Extended Tonicization and Modulation to
  Closely Related Keys" (tons voisins = une alteration d'ecart ; en majeur I -> V et I -> vi les plus courants, en mineur
  i -> III et i -> v ; meilleur pivot : sous-dominante dans les deux tons, puis l'ancienne tonique devenue
  sous-dominante ; "V becomes I" est un mauvais pivot ; la cadence etablit le ton) ; NPR 2022 d'apres Chris Dalla Riva
  (un quart des numeros un du Billboard des annees 1960 a 1990 changent de ton, souvent d'un demi-ton ou d'un ton vers le
  haut, au dernier refrain) ; Griffiths 2015, Popular Music 34(1) (resume seul : la modulation "truck-driver"). Non lus
  (pages refusees) : Griffiths en entier, Hanenberg (MTO 22.2, "Rock Modulation and Narrative").
- Moteur : `compost/modulation.h` (`TonVoisin`, `Passage`, `tonDe`, `pivotEntre`, `casesDePassage`, `modeMajeur`) ;
  recette : `sections[].modulation` (`depuis` : le ton principal ; `passage` ; `retour` ; `garder` : cases dont l'accord
  ecrit l'emporte). La section est composee dans le ton de la recette ; les cases de passage, calculees a la lecture,
  remplacent celles du cycle dans `demandeDe` (imposees : le style choisit le reste autour d'elles). Pivot : accord
  commun, sans fonction de dominante (V ou sensible) dans l'un ou l'autre ton, ni tonique du ton d'arrivee ; puis
  V(7)/I et I ; retour : V(7)/x (x = la tonique principale lue dans le ton de la partie, alteree si besoin : V/bVII),
  precede d'un pivot de retour (ayant une fonction de sous-dominante) a partir de 6 cases. Triades : V ; quatre sons :
  V7. Rapport : une ligne "modulation". Sans "modulation" : les fichiers d'avant (references : seule la ligne de version
  change).
- Plugin : `tonalite_partie` (84e reglage) et `passage_partie` (85e), menus sur la ligne Tonique et Mode du chef (regle
  18), ranges dans les emplacements. Le ton principal = l'emplacement de la premiere partie de la forme, releve par la
  minuterie (`releverPrincipal`, atomiques) et a la lecture de l'etat ; `reglagesParametres` applique le ton voisin
  (`appliquerTonalite`, table calculee une fois : `tonaliteDeLaPartie`) : tout le plugin (selecteur, saisie, clip,
  orthographe) voit le ton de la partie. La premiere partie reste Reglee (menu grise). `recetteDe` ecrit la modulation
  (cases fixees a la main en `garder` ; demi-ton et ton sans retour : le changement de ton du pop). Le contexte de la
  progression choisie et la cle des notes imposees portent la modulation. Interface : Tonique et Mode grises quand un
  ton voisin decide, le libelle dit le ton ("Tonalite de cette partie : Do ionien (majeur)"), Passage actif seulement
  quand la partie module. Etat inchange (version 10) : un etat d'avant prend Reglee et Pivot.
- Mesures (regle 17) : `compost_moteur_modulation --verifier` (nouveau test), tableau `recettes/ecoute/mesures-ai.md`.
  71 recettes d'ecoute, chacune rejouee dans les 8 tons voisins de son ton (568 parties par maniere) :

| Maniere | Notes hors du ton principal au 1er accord | 1er accord commun aux deux tons | Nouveau ton etabli (V -> I) | Retour (derniere case = V du ton principal) |
|---|---|---|---|---|
| Avant (ton change sans passage) | 0,72 | 36 % | 7 % | 10 % |
| Pivot | 0,20 | 76 % (100 % des cycles de 4 cases et plus quand un pivot existe) | 100 % | 100 % |
| Dominante secondaire | 1,07 | 18 % | 100 % | 100 % |

  Sans accord commun (homonyme, demi-ton : 0 a 1 %) le pivot devient la dominante du nouveau ton. La dominante
  secondaire entre volontairement par une note etrangere (la sensible du nouveau ton).
- MP3 (110 BPM, rendu sec, recettes `recettes/ecoute/ai-modulation/`, enchainees par `outils/rendu/enchainer_midi.py`,
  qui accepte maintenant une longueur par fichier, `b.mid@8`) : `ai-pivot.mp3` : couplet en la mineur, pont de 8 mesures
  en do majeur, refrain en la, dernier refrain un ton plus haut (directe) ; d'abord AVANT (le pont simplement regle en
  do), puis APRES (pivot : ii, V/I, I ... ii, V/vi = re mineur, sol, do ... re mineur, mi majeur). `ai-dominante.mp3` :
  couplet en la, pont en fa majeur (relatif de la sous-dominante), refrain ; avant, puis dominante secondaire (V/I, I ...
  V/iii = do, fa ... mi majeur). Ecouter : l'entree du pont qui glisse au lieu de sauter, et le mi majeur final du pont
  qui ramene le refrain en la.
- Captures : `docs/captures-ai/` (chef a 75, 100 et 150 %, pupitre a 100 % ; Partie 2 en Relatif, Pivot, cycle de 8),
  comparees a `docs/habillage.png` (couleurs, polices, menus de droz::ui ; menus grises en gris attenue). Outil :
  `docs/captures-ai/capture_ai.cpp`.
- Tests : `compost_moteur` (groupe "modulation"), `compost_moteur_modulation`, routage `etapeAI` ; `etapeAH` accepte plus
  de 83 reglages ; `etapeAA` : moteur 0.27.0. pluginval niveau 5 : SUCCESS (Linux, local).
- Relecture par un second agent (lecture seule), corrections faites : la progression choisie gardait les accords de
  passage quand on changeait Tonalite ou Passage -> la modulation entre dans le `Contexte` ; une case fixee a la main
  sur une case de passage rendait la liste inutilisable -> `garder` ; une note imposee survivait a un changement de
  passage et faisait echouer la composition -> la cle de la note porte la modulation ; la premiere partie pouvait
  prendre un ton voisin d'elle-meme -> toujours Reglee ; le selecteur lisait le mode regle au lieu du mode applique ->
  mode de la partie ; pivot de retour sans fonction accepte -> refuse ; demi-ton et ton revenaient a chaque tour -> sans
  retour dans le plugin. Laisse (note dans FICHE.md, Questions ouvertes) : une partie qui boucle sur elle-meme rejoue
  entree et retour a chaque tour ; deux accords par mesure et cycle impair ; pentatoniques sans passage.
- Limites et a decider : le ton principal est celui de la premiere partie de la forme (SUPPOSE) ; les emprunts d'un
  seul accord dans la phrase (tonicisation breve) restent a la main (selecteur : dominantes secondaires, emprunts) ; pas
  de reglage "Tonalite" sur un pupitre (il suit la table du chef).

## Etape AJ : critique visible et reparation par MCP (2026-12-05), version 0.1.28, moteur 0.28.0

Chaine 6, `paliers/CHAINE-6.md`. AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 167 (AI) fusionnee a
17:47 UTC ; verrou pose a 18:43 UTC.

- Pas de source nouvelle : le critique ne cree aucune regle, il rassemble les verdicts que le moteur rend deja (conduite
  des voix, Huron 2001 ; basse posee ; melodie contre basse ; avis melodie contre accords) et montre la notice de chaque
  regle (niveau P, C, I et source, deja dans la base). Regles nouvelles, niveau I signe Claude : `critique-piece`,
  `critique-reparation`, `critique-voyants` (`savoir/regles/lignes.json`), `mcp-critiquer` (`mcp.json`).
- Moteur : `compost/critique.h` (`Remarque`, `critiquerPiece`, `Bilan`, `noticeDe`, `Reparation`, `reparer`).
  Reparations, chacune mesuree en refaisant la piece : accords une octave plus bas (geste dans le DAW ; refusee si une
  voix passerait sous la basse), voix elastiques, autre graine (la meilleure de 8 ; les cases ecrites restent), conduite
  en bloc (seulement s'il reste des erreurs ; listee, jamais conseillee : elle change la regle), laisser. Gardee si elle
  retire une remarque sans ajouter d'erreur. `Composition::lue` : la recette telle que lue (composer y pose les reglages
  de la partie, etape AE, une seule fois : refaire depuis `recette` les aurait poses deux fois ; `proposer` corrige
  aussi). Ligne de commande : `compost critique <recette.json>` (JSON : accords, bilan, remarques avec niveau, titre et
  source, reparations et champs de la recette a changer). References : seule la ligne de version change.
- MCP : `critiquer_composition` (recette ou chemin ; texte par role et par case ; `appliquer` : la conseillee, ou
  `reparation`, ecrite dans `<nom>-reparee.json/.mid/.musicxml/.rapport.txt` ; la recette donnee n'est jamais modifiee).
- Plugin : la table porte au plus 48 remarques (`RemarqueTable` : role, case, voix, gravite, regle, texte de 160 octets
  coupe sans casser l'UTF-8), une par regle, case et role (la plus grave l'emporte), rangees par le fil du chef :
  Accords a la premiere case de l'accord (a chaque tour d'un cycle joue deux fois), Basse (ligne posee), Melodie
  (refaite sur la melodie jouee, apres le calage sur les accents). Le fil audio ne les lit pas (table un peu plus grosse,
  meme copie). Voyants dans `Cycle` : point plein ou cercle orange (droz::ui accent), diametre d'un interligne, en haut a
  droite de la case ; sur le filet d'une portee repliee. Info-bulle : case et accord, chaque remarque, regle, niveau et
  lettre, source (240 caracteres au plus), puis "Rien n'est corrige d'office". Reglage `critique` (86e, non
  automatisable, propre a l'instance, hors emplacements) ; bandeau superieur resserre pour lui faire place (l'etat
  garde sa colonne a droite). Etat inchange (version 10) : un etat d'avant prend Visible.
- Mesures (regle 17) : `compost_moteur_critique --verifier` (nouveau test), tableau `recettes/ecoute/mesures-aj.md`.

| 71 recettes d'ecoute | Avant l'etape | Apres |
|---|---|---|
| Remarques visibles dans le plugin, avec niveau et source | 0 % (rien n'etait montre) | 100 % (134 sur 134, toutes C) |
| Remarques (erreurs) avant / apres la reparation conseillee | - | 134 (23) -> 53 (23) |
| Recettes a remarques ameliorees par la reparation conseillee | - | 18 sur 34 (53 %, toutes par une autre graine) |

  Par role : Accords 94, Basse 27, Melodie 13. Les 23 erreurs sont des paralleles dans des progressions ecrites a la
  main (aucune graine n'y change rien) ; la conduite en bloc les ferait devenir des licences, ce n'est pas une correction.
- Son : inchange (affichage seulement) : pas de MP3.
- Captures : `docs/captures-aj/` (chef a 75, 100 et 150 %, Critique masquee, pupitre a 100 % : voyant sur la portee
  repliee de la Basse ; graine 1, la dorien, basse fondamentale-quinte : une quinte parallele a la case 3), comparees a
  `docs/habillage.png` (seule couleur vive : l'accent orange ; polices et curseurs a crans de droz::ui). Le numero de
  version de la capture est celui du dossier de compilation local (0.1.27) : la Release dira 0.1.28.
- Tests : `compost_moteur` (groupe "critique", dont une recette avec tension), `compost_moteur_critique`, `compost_mcp`
  et `compost_mcp_sdk` (outil nouveau), routage `etapeAJ` (reglage, remarques rangees, 7 modes x 6 graines x trois
  grilles dont deux mesures par accord et des durees de case differentes, voyants, info-bulle, Masquee, pupitre) ;
  `etapeAI` accepte plus de 85 reglages ; `etapeAA` : moteur 0.28.0. pluginval niveau 5 : SUCCESS (Linux, local, sans
  les essais d'interface).
- Relecture par un second agent (lecture seule), corrections faites : bilans faux avec "tension" (refaire depuis la
  recette lue) ; "accords une octave plus bas" ne recalculait que les avis (refusee maintenant si une voix passe sous la
  basse) ; conduite en bloc conseillee alors qu'elle ne corrige rien (jamais conseillee) ; un avertissement pouvait
  cacher une erreur de la meme regle (la plus grave l'emporte) ; second tour d'un cycle decoupe sans remarque Accords ;
  info-bulle d'un voyant figee apres une nouvelle table ou Masquee (effacee au dessin) ; tests sans decoupe ni deux
  mesures par accord (ajoutes) ; commentaire deplace dans la ligne de commande. Laisse : la colonne Sortie passe de 112 a
  100 (« Tous les roles » tient encore a 75 et 100 %, verifie sur les captures).
- Limites et a decider : 48 remarques au plus dans la table (le reste compte, l'info-bulle renvoie a l'outil MCP) ;
  pas de voyant sur l'Arpege ni la Batterie (aucune regle ne les juge) ; pas de reparation proposee dans le plugin lui-meme
  (Claude par MCP, comme decide le 01/12 : "critique deterministe + citations + Claude par MCP").

## Etape AK : messages MIDI de controle et ducking (2026-12-05), version 0.1.29, moteur 0.29.0

Chaine 6, `paliers/CHAINE-6.md` (retour 18 de Fx du 03/12 : "sidechain / ducking MIDI ; courbes de messages MIDI").
AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis "generateur-harmonique" (aucune note non
lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 169 (AJ) fusionnee a 19:40 UTC ; verrou pose a 19:43 UTC.

- Sources lues le 05/12 : table des CC de MIDI 1.0 (MIDI Association : 1 molette, 7 volume du canal, 11 expression,
  71 timbre, 74 brillance ; 32 a 63 = LSB) ; Sweetwater (CC 7 = niveau du canal, CC 11 = crescendos du jeu) ; Ableton
  (Sidechain compression part 1 : le ducking ; aide "Using MIDI CC in Live" : les instruments de Live ne repondent pas
  aux CC d'une piste, des plugins tiers oui, enveloppe "MIDI Ctrl") ; MusicRadar (attaque la plus rapide, le retour fixe
  le temps de la pompe) ; Reason Sidechain Tool (courbe et profondeur dessinees). Aucune ne chiffre la forme du
  retour : croche et (1 - t / L)^2 sont SUPPOSE. Regles nouvelles : `messages-courbes` (I), `messages-ducking` (C),
  `messages-sortie` (I) dans `savoir/regles/lignes.json`.
- Moteur : `compost/messages.h` (Courbe, ReglagesMessages, ContexteMessages, niveauCourbe, gainDucking, valeurMessage,
  prochaineDateMessage, messagesDuCycle, datesDesKicks ; aucune allocation dans les fonctions de valeur). Grille d'un 32e
  de noire, plus la date exacte de chaque kick (un kick hors grille, ternaire ou groove, a sa descente a sa date) ; un
  message seulement quand la valeur change. Recette : `"messages": { "accords": { "courbe", "cc", "ducking" } }`, roles
  tons poses seulement, ducking avec une batterie, sorties "roles" ; export MIDI : CC sur la piste du role (la premiere
  piste en pistes par voix), avant les notes a la meme date ; rapport : une ligne par role. Sans messages : export et
  rapport d'avant a l'octet (references : seule la ligne de version change).
- Plugin : 12 reglages en fin de liste (rangs 86 a 97 : `<role>_cc_courbe`, `<role>_cc_numero`, `<role>_ducking`),
  suivis par les pupitres (idsRoles 36 a 47), pas dans les emplacements (SUPPOSE). Fil audio : contexte de taille fixe
  rempli a chaque table adoptee (`src/Messages.h` : kicks de la ligne de batterie, tension relue dans la nuance des
  cases, phrases comme les progressions) ; evenement "message" dans la boucle de processBlock, avant les notes a la meme
  date, sauf a une fin de case ou une nouvelle table est prise (elle d'abord) ; curseur jamais plus d'un pas derriere
  le bloc. A l'arret, au saut, au changement de role ou de numero, a un role muet ou remis a rien : le CC envoye revient
  a 127. Clip glisse : les CC du role, avant les notes. Ecoute : gain par canal sur les CC 7 et 11, lisse en 3 ms.
  Interface : bouton "Regler" (libelle Messages) a la fin des reglages avances de chaque role ton ; ouvert, Courbe CC,
  CC et Ducking a la place des autres avances ("Retour"). La basse a maintenant un "Plus". Partition : portee de
  batterie a 56 points au plus serre (68), pour que deux rangees de reglages ouvertes sur un chef ne coupent rien.
- Mesures (regle 17) : `compost_moteur_messages --verifier`, `recettes/ecoute/mesures-ak.md`.

| 85 recettes d'ecoute avec batterie | Avant (0.1.28) | Apres |
|---|---|---|
| Kicks ou le CC de chaque role ton descend (ducking 60 %, CC 11) | 0 % (aucun message) | 100 % (3146 sur 3146) |
| Retours complets a 127 avant le kick suivant (ecart d'une croche au moins) | - | 100 % (2572 sur 2572) |
| Messages par noire et par role (moyenne / plus) | 0 | ducking 11,5 / 32 ; tension 4,4 / 18 ; arche 15,6 / 32 ; montee 6,7 / 9 ; vague 29,1 / 30 |
| Correlation CC moyen par case / tension de la case | - | 0,999 au plus faible |

- Son : `recettes/ecoute/mp3/ak-ducking.mp3` (sans, 60 %, 100 % ; house a 124 BPM, la eolien, basse contretemps,
  arpege 1/16), `ak-courbes.mp3` (tension, arche, montee + ducking 50 %, vague sur l'arpege), CC 11 rendus en gain
  (`outils/rendu/rendre_mp3.py` suit les CC 7 et 11) ; recettes `recettes/ecoute/ak-messages/`.
- Captures : `docs/captures-ak/` (chef Melodie, Regler ouvert, a 75, 100 et 150 % ; chef Accords, Plus ouvert ; pupitre
  Basse), comparees a `docs/habillage.png` : panneaux, menus, curseur et bouton de droz::ui, seul l'orange en accent. La
  version affichee est celle du dossier de compilation local (0.1.28) : la Release dira 0.1.29.
- Tests : `compost_moteur` (groupe "messages"), `compost_moteur_messages`, routage `etapeAK` (reglages, defauts, suivis,
  etat ; aucun message par defaut ; descente a chaque kick et retour ; memes messages en blocs de 512 et 97 ; 32 par
  noire ; 127 a l'arret ; clip ; active en lecture sans rafale ; changement de numero ; batterie muette ; Vague ; Tous
  les roles ; bouton Regler sur chaque role ton et un pupitre ; l'Ecoute suit le CC 11). `etapeAA` et `etapeAB2`
  adaptes (moteur 0.29.0, la melodie a 13 reglages de role, la basse a "Plus"), `etapeAJ` accepte plus de 86 reglages.
- Relecture par un second agent (lecture seule), corrections faites : curseur fige quand rien n'etait actif (rafale de
  points passes a l'activation : borne au bloc) ; message calcule avec l'ancienne table a un changement de table ; CC
  laisse baisse a l'arret, au changement de numero ou de role (rendu a 127) ; CC apres les notes dans le clip ; arche
  sur des phrases differentes du moteur ; copie de ContexteTable interdite ; CC repetes sur chaque piste "Voix n" de
  l'export ; nom du bouton (deux "CC" de suite : "Regler"). Laisse : avant le premier kick d'un depart, la valeur suit le
  dernier kick du tour d'avant (un kick en fin de cycle fait commencer baisse) ; un depart hors grille envoie son premier
  CC au point suivant (au plus un 32e de noire) ; la tension relue dans la nuance au centieme (1 a 2 de difference avec
  l'export).
- Limites et a decider : retour du ducking fixe (croche) : question posee a Fx dans sa boucle ; la batterie ne sort pas
  de messages ; pas de reglage de plage (0 a 127, a regler a l'arrivee) ; pas encore essaye dans Live (protocole ecrit).

## Etape AL : batterie hors 4/4, signature de l'hote, basse et kick (2026-12-05), version 0.1.30, moteur 0.30.0

Chaine 6, `paliers/CHAINE-6.md` (ancienne AC du 04/12). AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac
compris), fiche Regis "generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 171
(AK) fusionnee a 20:51 UTC ; verrou pose a 21:43 UTC.

- Sources lues le 05/12 : Bax Music, Drumming in irregular time signatures (6/8 "ONE two three FOUR five six", 7/8 en
  2 + 2 + 3, 12/8 en quatre noires de trois, 3/4 = un patron de 4/4 avec un temps de moins) ; bonedo, Schlagzeug-Workshop
  ungerade Metren (5/4 et 7/8 tires du 4/4 en gardant le backbeat, Take Five et Morning Bell en 3 + 2, Sound of Muzak en
  3 + 2 + 2) ; drumscore (valse : kick sur 1, caisses claires sur 2 et 3) ; Soundbrenner (6/8 : kick 1, caisse 4,
  croches continues ; slow blues 12/8 : ride sur le 1 et le 3e triolet, kick 1 et 3, caisse 2 et 4) ; Native
  Instruments (6/8 balance : kick et caisse sur les deux temps) ; Online Drummer (7/8 = 4/4 sans la derniere croche).
  Les pages donnent les grilles en images : les placements ecrits du texte seulement ; ceux qui en sont deduits sont
  marques SUPPOSE dans le titre du patron (kick du 5 en 5/4 rock, placements du 5/4 en 3 + 2 et du 7/8 en 3 + 2 + 2,
  rock 3/4). Regle nouvelle : `batterie-mesures` (C) dans `savoir/regles/batterie.json`.
- Moteur : patrons avec `mesure` (dix nouveaux : valse et rock en 3/4, deux 6/8, deux 12/8, rock et jazz 3 + 2 en 5/4,
  deux 7/8) ; `patronPourMesure` (equivalent : style, debit, densite par noire) ; recette `"mesure"` en 5/4, 6/8, 7/8,
  12/8 : composee sur une grille (5, 2, 4 et 4 temps ; 6/8 et 12/8 en noires pointees, 7/8 etire), exportee a la vraie
  duree (`facteurMesure` : 1 en 5/4, sur sa grille de 5 ; 6/8 et 12/8 : 1,5 ; 7/8 : 0,875), signature MIDI
  num/den ; la batterie se lit a la duree reelle puis se ramene sur la grille, la basse Suit/Evite la compare donc sur
  la meme echelle. Ternaire et groove refuses en 6/8, 7/8, 12/8 ; ouverture du charley seulement aux mesures a la noire
  (ordre : et du dernier temps, du 2, du 3, du 1, puis les suivants ; 4/4 inchange). Messages CC : grille d'un 32e de
  noire REELLE en 6/8, 7/8, 12/8 ; une date de la grille qui tombe sur un kick a l'arrondi pres compte comme le kick.
  Rapport : mesure reelle et grille, grille du patron joue, remarque sur la partition MusicXML (ecrite sur la grille).
  Export 4/4 : identique a l'octet (references : seule la ligne de version change).
- Plugin : le processeur lit numerateur et denominateur (un seul atomique, lu d'un coup par le chef) ; la table garde
  la signature (`memeJeu` la compare : 3/4 -> 6/8 recompose et se prend) ; grille de l'hote `tempsGrilleHote` pour les
  lignes, la melodie, le ternaire et le groove (coupes sur une grille etiree) ; batterie dans la vraie mesure,
  `infoBatterie` dessinee au-dessus de la portee de batterie. 2/2, 8/8 (quatre noires) : joues comme 4/4 ; 2/4, 9/8... :
  batterie muette, le pupitre le dit. Reglage `batterie_patron` : 30 valeurs (les 20 d'avant a leur rang ; une
  automation normalisee d'un Set d'avant tomberait sur un autre patron, sans importance : continuite non exigee).
- Mesures (regle 17) : `compost_moteur_batterie_mesures --verifier`, `recettes/ecoute/mesures-al.md`.

| 7 recettes d'ecoute hors 4/4 avec batterie | Avant (0.1.29) | Apres |
|---|---|---|
| Recettes composees | 0 (5/4, 6/8, 7/8, 12/8 refusees ; 3/4 : batterie refusee) | 7 |
| Frappes de batterie par mesure | 0 | 6 a 12 |
| Frappes sur la grille du patron dans la vraie mesure | - | 100 % |
| Mesures dont le temps 1 porte un kick | 0 % | 100 % |
| Kicks portant une attaque de basse (Suit) | 0 % | 100 % (6 recettes en Suit) |
| Signature MIDI et duree a la vraie mesure | - | 100 % |
| 85 recettes 4/4 avec batterie : patron joue tel quel | 100 % | 100 % (export identique) |

- Son : `recettes/ecoute/mp3/al-mesures.mp3`, `al-basse-kick.mp3` ; recettes `recettes/ecoute/al-mesures/`.
- Captures : `docs/captures-al/` (pupitre Batterie en 7/8 a 75, 100, 150 % ; chef en 7/8), comparees a
  `docs/habillage.png` : rien de nouveau hors droz::ui, le texte "Mesure 7/8 : joue ..." en gris 12 points au-dessus de
  la portee. La version affichee est celle du dossier local (0.1.29) : la Release dira 0.1.30.
- Tests : `compost_moteur` (groupe batterie, 11 : patrons par mesure, equivalents, kicks a la duree reelle, basse sur
  kick, signature et duree de l'export, rapport, determinisme ; recettes 9/8 et 6/8 + ternaire refusees),
  `compost_moteur_batterie_mesures`, `compost_moteur_messages` (tension relue en temps reel), routage `etapeAL` (menu de
  30 patrons ; table pour chaque signature et 1 ou 2 mesures par accord ; valse telle quelle ; 6/8 differe de 3/4 ;
  accents de la batterie en vraie mesure, 2/2 comme 4/4 ; pupitre Batterie en 7/8, 6/8, 5/4 a l'echantillon, sans
  allocation, arret sans note pendue ; captures) ; `etapeV` (2/4 se tait) et `etapeAA` (moteur 0.30.0) adaptes.
- Relecture par un second agent (lecture seule), corrections faites : accords sur les accents de la batterie et melodie
  sur les accents des accords hors 4/4 (motif en noires de grille au lieu de noires de l'hote) ; 2/2 et 8/8 rendus muets
  par erreur ; signature et duree lues en deux fois par le chef ; curseur Patron trie par attaques par mesure (par noire
  maintenant). Laisse, a ecouter : en 7/8 les lignes sont sur une grille de 4 temps etires (seule la basse en Suit suit
  les vraies croches ; deux accords par mesure tombent entre deux croches) ; energie basse en 7/8 : l'eclaircie du
  charley garde peu de frappes ; `backbeat` jamais vrai en 7/8 (la melodie n'evite pas la caisse) ; retour du ducking
  en noires de grille a l'export (0,75 noire en 6/8) ; en 9/8, 3/8, 5/8 le swing est coupe ; partition MusicXML ecrite
  sur la grille ; le menu Patron range par style, mesures melangees (nom avec la mesure).
- Limites et a decider : pas de remplissage hors 4/4 (aucun source) ; melodie en 5/4 toujours sur 4 temps etires dans le
  plugin (le moteur la compose sur 5) ; pas encore essaye dans Live (protocole ecrit).

## Etape AM : pitch bend de la melodie, lettres de la forme (2026-12-06), version 0.1.31, moteur 0.31.0

Chaine 6, `paliers/CHAINE-6.md` (ancienne AF du 04/12 ; question 31 c de PALIER-4.md ; PALIER-4.md 4.9 pour les lettres).
AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis "generateur-harmonique" (aucune note non
lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 173 (AL) fusionnee a 22:56 UTC le 05/12 ; verrou pose a 23:42 UTC.

- Sources lues le 05/12 : Sound On Sound, "How can I use MIDI to specify the way in which one note glides to another?"
  (le pitch bend donne la main sur le temps et la forme de la glissade, l'etendue du synthe reglee sur l'intervalle ; pas
  de message MIDI pour le temps du portamento) ; Dobrian, Max Cookbook, MIDI glissando (etendue d'ordinaire ±2, reglable
  par RPN, que certains synthes comprennent) ; forum de la MIDI Association, "When did pitch bend become 14 bits" (14 bits
  depuis MIDI 1.0, ±2 d'ordinaire, deux octaves au plus chez Roland) ; CCRMA, Common Music, MIDI controllers (RPN Pitch
  Bend Sensitivity, RPN Reset). SUPPOSE : double croche, ligne droite en demi-tons, un message par 128e de noire,
  premiere note du cycle sans glissade. Regles nouvelles : `melodie-bend` (C), `melodie-forme-lettres` (C) dans
  `savoir/regles/lignes.json`.
- Moteur : `compost/bend.h` (ReglagesBend, Glissade, calculerGlissades en gabarit sans allocation, valeurBend,
  valeurBendA, prochaineDateBend, messagesBend, octetsRpnEtendue) ; recette `roles.melodie.bend` (`etendue` 1 a 96,
  `duree` 1/32 a 1 noire) ; export : RPN 0 a la date 0 puis la molette sur la piste de la melodie, apres les fins de notes
  et avant les attaques, en vraies noires hors 4/4 ; rien en sortie un canal ; rapport : une ligne, seulement si la
  molette sert. Lettres : `lettresDeForme`, `partDeMesure` (la formule de ZM sortie de composerMelodie, a l'identique :
  toutes les references MIDI et MusicXML inchangees, seule la ligne de version des rapports change), `reperesForme`.
- Plugin : reglage `melodie_bend` (99e, rang 48 des reglages de role, suivi par les pupitres, pas dans les
  emplacements). Fil audio : glissades de la table jouee (ecart entier, borne a l'etendue du moment a la lecture),
  evenement "molette" dans la boucle de processBlock (avant les notes a la meme date ; la note de la melodie qui finit la
  s'arrete d'abord), curseur borne au bloc, valeur renvoyee tout de suite si elle n'est pas celle du moment (nouvelle
  table en pleine glissade, etendue changee). Centre a l'arret, au saut, au contournement (et les CC de l'etape AK a 127,
  qui manquaient au contournement), molette eteinte, melodie muette ou plus jouee. Clip de la melodie : RPN, molette,
  fini au centre (fins de notes, molette, attaques a la meme date). Ecoute : facteur de frequence par canal. Table :
  `reperes` (128 au plus) ; partition : bande de 14 points au-dessus de la melodie, A / A' et filet a chaque phrase, a b c
  en italique a chaque part. Menu Pitch bend dans "Regler" de la Melodie (9 demi-colonnes avec le bouton).
- Mesures (regle 17) : `compost_moteur_bend_mesures --verifier`, `recettes/ecoute/mesures-am.md` (35 recettes d'ecoute
  avec melodie, chacune exportee sans puis avec bend ±12).

| Mesure (toutes les recettes) | Avant (0.1.30) | Apres (bend +/-12) |
|---|---|---|
| Glissades a la molette | 0 (aucune molette) | 754 |
| Liaisons (attaque sans silence, autre hauteur) qui glissent, a la valeur juste | 0 % | 100 % (754 sur 754) |
| Autres attaques parties molette au centre | 100 % | 100 % (202 sur 202) |
| Glissades revenues au centre en une double croche | - | 100 % |
| Pieces finies molette au centre | - | 100 % |
| Notes identiques avec et sans molette | - | 100 % |
| Messages de molette par noire (au plus) | 0 | 74 |
| Liaisons plus larges que +/-2 (partent de 2 demi-tons a l'etendue par defaut) | - | 17 % |
| Reperes de la forme : phrases, parts (lettres) | aucun dessin | 60 phrases, 30 parts, 100 % justes |

- Son : `recettes/ecoute/mp3/am-bend.mp3` (la eolien, 100 BPM, basse tenue, melodie en noires aaba : sans molette, ±2,
  ±12, glissade d'une croche, ±12 avec le glide ; deux tours chacun) ; recettes `recettes/ecoute/am-bend/`.
  `outils/rendu/rendre_mp3.py` suit maintenant la molette (etendue du RPN 0). Verifie sur le rendu : do5 -> re5 passe de
  528 a 587 Hz en 0,15 s.
- Captures : `docs/captures-am/` (chef, Melodie affichee, "Regler" ouvert, forme aaba, a 75, 100 et 150 %), comparees a
  `docs/habillage.png` : menu et texte de droz::ui, lettres en blanc et gris, filet gris, rien d'autre. La version
  affichee est celle du dossier local (0.1.30) : la Release dira 0.1.31.
- Tests : `compost_moteur` (bend : valeurs, glissades, grille, cycle, RPN, recette, export, rapport, erreurs ; lettres),
  `compost_moteur_bend_mesures`, routage `etapeAM` (reglage, defaut sans molette, chaque attaque juste, retour au centre,
  blocs de 512 et 97, RPN une fois, aucune allocation, clip, remise au centre en pleine glissade a l'arret, molette
  eteinte, melodie muette, contournement, Ecoute, reperes de la table, lettres dessinees et menu) ; `etapeAA` (moteur
  0.31.0, la melodie a 14 reglages de role) et `etapeAK` (99 reglages) adaptes.
- Relecture par un second agent (lecture seule), corrections faites : ecart non borne a la lecture (la molette restait
  au plafond puis tombait, pas comme l'export) ; molette restee tournee si une nouvelle table est prise en pleine
  glissade ; ordre fin de note / molette / attaque aligne entre lecture, clip et export ; temoin initialise au centre ;
  continuation d'une sentence de 8 mesures ecrite une fois. Laisse : a un depart ou un saut, une note reprise en route
  attaque au meme echantillon que la valeur de molette (avant elle) ; le rapport compte les glissades sur la grille de
  composition hors 4/4 (une de plus ou de moins possible en fin de piece).
- Limites et a decider : duree de la glissade fixe (question posee a Fx dans sa boucle) ; la molette tourne tout le
  canal (pour un synthe mono ou en legato) ; pas de molette en sortie un canal ; pas encore essaye dans Live (protocole
  ecrit).

## Etape AN : role Nappe (2026-12-06), version 0.1.32, moteur 0.32.0

Chaine 6, `paliers/CHAINE-6.md` (ancienne AG du 04/12 : "accords tenus en notes longues, voix larges, au-dessus ou autour
des accords, conduite douce ; portee, muet, motif (tenue, enveloppe par accord, reattaque a la case). Canal propre ; le
device Max refait"). AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis
"generateur-harmonique" (aucune note non lue), "Reste de l'etape" : aucun, retours de la fiche d'essai : aucun. Garde
d'ordre : PR 175 (AM) fusionnee a 00:57 UTC ; verrou pose a 01:43 UTC.

- Sources lues le 06/12 : Robin Hoffmann, "Drop 2 and Drop 2+4" (definitions depuis une position serree ; plus de place
  pour la voix du haut ; les notes descendues peuvent faire des neuviemes mineures) ; Sweetwater InSync, "Open Voicing /
  Spread Voicing" (sons sur plus d'une octave, do2-sol2-mi3-do4 ; en big band ces dispositions s'appelaient des pads) ;
  Sound On Sound, "Perfect Pads" (au moins trois notes, triades deplacees d'accord en accord, progressions lentes, sustain
  plein, attaque et relachement lents). Regles nouvelles dans `savoir/regles/lignes.json` : `nappe-disposition` (C),
  `nappe-conduite` (C), `nappe-motif` (I), `nappe-registre` (I).
- Moteur : `composerNappe`, `dispositionsNappe` (lignes.cpp) : par accord, positions serrees a partir de chaque son et a
  chaque octave, ouvertes (drop 2 ; drop 2 + 4, a 3 voix 1 et 3 ; avec plus de voix que de sons, la voix suivante vers le
  bas quand la doublure retomberait a l'unisson), dans [43, 88] (Autour) ou +12 (Au-dessus) ; plus court chemin exact,
  cout 4 x deplacement des voix triees + ecart au centre, retour au debut en boucle. Motifs : Tenue (une voix qui garde sa
  hauteur tient), Par accord, Par mesure (respiration d'une triple croche). Pour le plugin : `ReglagesNappe::mesure` (une
  case peut durer 2 ou 4 mesures) et `suite` (un accord de plusieurs cases ne se reattaque pas). Recette `roles.nappe`
  (`voix`, `ouverture`, `motif`, `place`) ; export : piste Nappe canal 5, une par voix en sorties separees (en-tete du
  fichier corrige pour elles), fusionnee en un canal ; rapport ; nuancee par la courbe de tension.
- Plugin : `partieNappe` = 5, `nbRoles` 6 (`partieOrnements` passe a 6, rang garde nulle part) ; table : ligne `nappe`
  (1024 notes). Six reglages en fin de liste (100 a 105) : `nappe` (comme `batterie` : hors de `partie`, exclusifs, un
  changement de `partie` les eteint), `muet_nappe`, `nappe_voix`, `nappe_ouverture`, `nappe_motif`, `nappe_place` ; suivis
  par les pupitres (rangs 49 a 53 des reglages de role), hors emplacements. Lecture : canal 5, force 72, "Tous les roles"
  la joue ; Ecoute a 12 voix (8 avant). Clip. Interface : portee sous les Accords (interligne au plus serre 2,8 au lieu de
  3,5, pour six portees), colonne de motif, Voix / Ouverture / Place en facade. Device Max : sixieme choix Nappe ("100 1."
  puis "48" puis "33"). Un etat d'avant la nappe la garde muette et sans portee (un Set ne se met pas a jouer au canal 5).
- Mesures (regle 17) : `compost_moteur_nappe_mesures --verifier`, `recettes/ecoute/mesures-an.md` (145 recettes d'ecoute).

| Mesure (toutes les recettes) | Avant : les accords tenus (0.1.31) | Apres : nappe 4 voix ouverte tenue | Nappe serree | Nappe large |
|---|---|---|---|---|
| Ecart moyen voix du haut - voix du bas (demi-tons) | 13.0 | 15.8 | 11.7 | 23.7 |
| Deplacement moyen par voix et par changement (demi-tons) | 1.5 | 0.9 | 0.9 | 0.9 |
| Cases ou sonnent tous les sons de l'accord | 73 % | 100 % | 100 % | 100 % |
| Voix qui gardent leur note d'un accord au suivant | 35 % | 42 % | 41 % | 41 % |
| ... tenues sans etre rejouees | 0 % (rejouees) | 38 % | 38 % | 37 % |
| Duree moyenne d'une note (noires) | 4.0 | 6.4 | 6.4 | 6.3 |
| Notes entre sol2 et mi6 | 100 % | 100 % | 100 % | 100 % |
| Cases dont la voix du bas est sous sol2 | 1 % | 0 % | 0 % | 0 % |

- Son : `recettes/ecoute/mp3/an-nappe.mp3` (la eolien, 90 BPM, basse tenue ; 1 : basse et accords plaques ; 2 a 6 : basse
  et nappe seules, accords retires du rendu : ouverte, serree, large a 6 voix, par accord, au-dessus a 5 voix) ; recettes
  `recettes/ecoute/an-nappe/`. `outils/rendu/rendre_mp3.py` : timbre de pad pour le canal 5 (attaque 0,25 s, tenu).
- Captures : `docs/captures-an/` (chef, Nappe affichee, a 75, 100 et 150 %), comparees a `docs/habillage.png` : portee,
  crans, menu et boutons de droz::ui, rien d'autre. Les titres des six colonnes du bandeau des motifs se coupent ("ACCORDS :
  MO...") : a reprendre avec l'epuration (PALIER-5.md).
- Tests : `compost_moteur` (test "nappe"), `compost_moteur_nappe_mesures`, routage `etapeAN` (reglages, exclusion
  Nappe / Batterie, table, canal 5 seul, blocs de 512 et 97, aucune note pendue, aucune allocation, Tous les roles et muet,
  clip, interface). Adaptes : `etapeW` (cinq muets aux rangs 49 a 53, etat 0.1.10 : nappe muette et retiree, retirer les
  portees), `etapeWB`, `etapeAA` (canal 5, muet_nappe hors des roles, moteur 0.32.0), `etapeAK` (pas de CC pour la
  nappe), `etapeAM` (melodie_bend au 99e, plus le dernier) ; le banc fait taire la nappe en "Tous les roles" pour les tests
  d'avant. Rapports de reference regeneres (seule la ligne de version change).
- Relecture par un second agent (lecture seule), corrections faites : rapports de reference a regenerer ; en-tete MIDI
  faux en sorties separees avec une nappe ; Par mesure sans effet (une case du moteur dure une mesure : mesure passee par
  le plugin) ; Par accord qui reattaquait a chaque case d'un accord long (suite des cases) ; ancien Set qui jouait la nappe
  (muette et retiree a la relecture) ; synchroniserPartie qui pouvait eteindre une nappe juste allumee.
- Limites et a decider : pas de messages de controle (CC, ducking) ni de partie MusicXML pour la nappe ; reglages communs
  a toutes les parties de la forme ; outil MCP sans option nappe (une recette avec `roles.nappe` passe) ; pas encore
  essaye dans Live (protocole ecrit).

## Etape AO : role Contrechant (2026-12-06), version 0.1.33, moteur 0.33.0

Chaine 6, `paliers/CHAINE-6.md` (ancienne AH du 04/12 : "une seconde ligne melodique qui repond a la melodie (mouvement
contraire, notes longues quand elle bouge, questions-reponses), jugee par le critique contre melodie et basse. Moteur puis
plugin"). AVANT TOUT : boucle de Fx (rien depuis le 05/12 0 h, vrac compris), fiche Regis "generateur-harmonique" (aucune
note non lue), "Reste de l'etape" : aucun. Garde d'ordre : PR 177 (AN) fusionnee a 03:24 UTC ; verrou pose ensuite.

- Sources lues le 06/12 : Nick Ess, "A beginner's guide to counter-melodies" (Medium : rythme complementaire, "just one
  long note" quand la melodie bouge, une octave sous la melodie, "counter means opposite") ; Open Music Theory, "First-species
  counterpoint" (mouvement contraire de preference, pas de quintes ni d'octaves paralleles ou directes, pas de croisement,
  pas de sauts de triton ni de septieme) ; LearnJazzStandards, "How to Use Guide-Tones" (tierces et septiemes, la septieme
  qui descend sur la tierce suivante). Regles nouvelles dans `savoir/regles/lignes.json` : `contrechant-rythme` (C),
  `contrechant-mouvement` (C), `contrechant-notes-guides` (C), `contrechant-registre` (I), `contrechant-critique` (C).
- Moteur : `composerContrechant`, `critiquerContrechant` (lignes.cpp). Attaques selon le jeu (Longues : chaque accord ;
  Complementaire : chaque temps sans attaque de la melodie, et chaque accord ; Reponse : les temps des zones de silence et
  de notes longues, repli sur Longues s'il n'y en a pas). Hauteurs : Viterbi sur toutes les attaques, couts nommes (sons de
  l'accord sur les temps forts, notes guides, registre, cote de la melodie, dissonances dures, sauts, mouvement contraire
  pondere, fautes paralleles contre melodie et basse a 30, repetition hors changement d'accord payee). Recette
  `roles.contrechant` (`jeu`, `place`, `contraire`) ; export : piste Contrechant canal 6 ; rapport et critique ;
  `critiquerPiece` : role "contrechant" ; nuance par la tension.
- Plugin : `partieContrechant` = 6, `nbRoles` 7 (`partieOrnements` 7) ; table : ligne `contrechant` (512 notes). Cinq
  reglages en fin de liste (106 a 110) : `contrechant` (hors de `partie` ; batterie, nappe et contrechant s'excluent, logique
  generalisee dans synchroniserPartie et processBlock), `muet_contrechant`, `contrechant_jeu`, `contrechant_place`,
  `contrechant_contraire` ; suivis par les pupitres (rangs 54 a 57), hors emplacements. Compose dans `ecrireMelodie` sur la
  grille de la melodie, remarques du critique dans la table (voyants). Lecture canal 6, Ecoute a 13 voix, clip. Interface :
  portee sous la Melodie ; sept portees : si elles ne tiennent pas, les bandes des noms de notes tombent, interligne jusqu'a
  2,4 ; colonne de jeu, Place et Contraire en facade. Device Max : septieme choix ("106 1."). Un etat d'avant le garde muet
  et sans portee.
- Mesures (regle 17) : `compost_moteur_contrechant_mesures --verifier`, `recettes/ecoute/mesures-ao.md` (145 recettes) :

| Mesure (toutes les recettes) | Avant : voix haute des accords (0.1.32) | Longues | Complementaire | Reponse | Complementaire dessus |
|---|---|---|---|---|---|
| Fautes contre melodie ou basse (quintes, octaves, unissons), pour 100 attaques | 6.1 | 0.5 | 0.3 | 0.0 | 0.6 |
| Croisements et unissons avec la melodie, pour 100 attaques | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| Mouvement contraire (quand les deux lignes bougent) | 34 % | 83 % | 83 % | 99 % | 79 % |
| Attaques en meme temps que la melodie, hors changements d'accord | 0 % | 0 % | 0 % | 0 % | 0 % |
| Notes guides (tierce, septieme) sur les temps forts | 57 % | 65 % | 65 % | 100 % | 63 % |
| Intervalles d'au plus un ton | 74 % | 57 % | 78 % | 86 % | 76 % |
| Attaques | 621 | 806 | 1438 | 634 | 1452 |

- Son : `recettes/ecoute/mp3/ao-contrechant.mp3` (la eolien, 90 BPM, basse tenue, melodie en blanches, forme periode,
  deux tours par extrait ; 1 : sans contrechant ; 2 a 5 : Notes longues, Complementaire, Reponse, Dessus) ; recettes
  `recettes/ecoute/ao-contrechant/`. `outils/rendu/rendre_mp3.py` : timbre de cor doux pour le canal 6.
- Captures : `docs/captures-ao/` (chef, Contrechant affiche, 75, 100 et 150 %), comparees a `docs/habillage.png` : portees,
  crans, menu, curseur de droz::ui, rien d'autre. Les sept titres du bandeau des motifs se coupent ("CONTRECH...") : a
  reprendre avec l'epuration.
- Tests : `compost_moteur` (test "contrechant"), `compost_moteur_contrechant_mesures`, routage `etapeAO`. Adaptes : etapeW
  (muet_contrechant retire d'un etat 0.1.10, portees), etapeAA (canal 6, moteur 0.33.0, rang 54), etapeAJ (role a portee),
  etapeAK (pas de CC pour le contrechant), etapeAN (nombre de reglages au moins 105). Rapports de reference regeneres
  (seule la ligne de version change). Un essai de `rangG` ("liste : fx-mineur-plus") a echoue une fois sous charge (attente
  de 20 s) et passe seul.
- Relecture par un second agent (lecture seule), corrections faites : cinq tests de routage restes a l'etat de la Nappe ;
  refus du contrechant jamais affiche (alerte maintenant remontee comme celle de la nappe) ; garde contre une liste de
  candidats vide dans le Viterbi. Note : apres un etat relu avec batterie et nappe allumees, eteindre la batterie seule
  laisse jouer la nappe (cas negligeable, garde tel quel).
- Limites et a decider : pas de messages de controle ni de partie MusicXML ; reglages communs a toutes les parties ; pas
  d'imitation de la melodie (reprise de son motif decale) ; en Complementaire sur une melodie en croches, il ne bouge
  qu'aux accords (voulu : il tient quand elle bouge) ; pas encore essaye dans Live (protocole ecrit).

## Etape BA1 : en-tete d'une ligne, Preferences, macros, Assigner (2026-12-08, 0.1.34)

Chaine 7, `paliers/CHAINE-7.md` ; fait foi : `paliers/PALIER-5.md` section 8 (annotations de Fx). AVANT TOUT : PR 196
fusionnee ; fiche Regis "generateur-harmonique" : aucune note non lue ; boucle (lire_reponses depuis le 07/12) : rien ;
commentaires de la maquette : tous deja repris dans la section 8. Pas de son change (pas de MP3 ni de mesure).

- En-tete d'une ligne, le second bandeau disparait : Instance (Chef | Pupitre en cases, bulle du nombre de pupitres),
  Joue (les roles puis "Tous les roles" = reglage `sortie`), au centre COMPOST (charte), a droite Changements (Direct |
  Mesure | Cycle = `redemarrage`), Taille % (100 | 125 | 150 | 200 ; le coin regle le reste, aucune case allumee entre deux
  paliers), Ecoute (casque, petit curseur, valeur en bulle), roue des Preferences. Intitules Hanken 11 centres au-dessus.
- Preferences : panneau flottant sous la roue (Assigner, Port MIDI, Chiffrage, Critique ; Croches et Groove sur un chef),
  version dans son titre ; un clic ailleurs le ferme (ecouteur de souris sur toute la page).
- Curseurs a cases : `Crans` compact redessine (cases jointives, la choisie sur fond de filet, soulignee d'orange) ; un
  curseur a crans dont les options tiennent dans sa place passe en cases (Duree, Sons, Conduite des voix, Energie...),
  sinon il garde son curseur. Double-clic = defaut aussi en cases (relecture).
- Menus : `LookCompost` (derive de droz::ui::LookAndFeel, sans dessin) ouvre un menu de plus de 10 choix en colonnes
  (une par dizaine, 6 au plus). A verser a droz::ui si un autre plugin en a besoin.
- Macros : 76 points, potard puis nom (12) et valeur (13) dessous, 8 colonnes ; repli en une ligne par "MACROS" ; de sans
  texte, fleche de retour a la place d'"Annuler" (grisee a 35 % sans tirage) ; page Libre pour une instance neuve
  (`Macros::pageLibre`) ; une macro a plusieurs reglages s'appelle "Premier +n".
- Mode Assigner (cadre ici, regle `assigner` : SUPPOSE option a, FICHE.md Questions ouvertes) : le plugin donne a la
  prochaine macro libre de la page Libre le prochain reglage touche, la macro prend son nom ; le controleur se relie a la
  macro dans l'hote (MIDI Map de Live). Un reglage deja pilote par une autre macro de la page n'est plus repris par
  l'apprentissage (relecture : sinon retoucher un reglage le doublait).
- Tests : `etapeBA1` (8 verifications : colonnes des menus, en-tete d'une ligne, Joue et Tous les roles, Preferences,
  macros, Assigner, Taille, pupitre) ; `etapeW` (Taille en cases) et `etapeXM` (page Libre d'une instance neuve, nom sous
  le potard) adaptes. ctest : 21 sur 21 sans COMPOST_CAPTURE (comme le Verdict). pluginval niveau 5 : SUCCESS (Linux,
  local). Deja present sur main, hors BA1 : avec COMPOST_CAPTURE seulement, "liste : fx-mineur-plus, 8 cases en quatre
  sons, la jouee reperee" echoue (verifie sur la 0.1.33 : meme echec ; le bloc ne tourne qu'avec les captures).
- Captures : `docs/captures-ba1/` (chef et pupitre a 75, 100, 150 %, Preferences ouvertes, Assigner, macros repliees ;
  avant : captures de la 0.1.33 dans `docs/captures-ba1/avant/`), comparees a la maquette et a `docs/habillage.png`.
- Relecture par un second agent : doublon d'apprentissage, double-clic en cases, fermeture des Preferences, bulle de
  l'Ecoute dans la page, fleche grisee, repeints inutiles, bulle des pupitres figee : corriges.
- Ecarts a la maquette, voulus : logo Droz a gauche et COMPOST au centre (charte : "COMPOST a gauche" demande une PR
  `commun:` sur `drawHeader`) ; Croches, Groove et Critique dans les Preferences ; fond Noir | Papier et ordre des voix
  par registre (menu Joue compris) viennent avec la partition (BA2) ; reglages des roles et bandeau des voix (BA3).

## Etape BA2 : partition classique, voix en couleur (2026-12-08, 0.1.35)

Chaine 7, enchainee par Fx dans la conversation DROZ LAB apres la fusion de BA1 (« enchaine une fois que c'est passe »),
dans la meme session. Fait foi : `paliers/PALIER-5.md` section 8 (copie de la maquette rafraichie a BA1). AVANT TOUT :
rien de neuf (boucle, notes Regis). Pas de son change (pas de MP3 ni de mesure).

- Figures (Portee.h, `valeurDe`, `dessinerTete`, `dessinerCrochet`, `dessinerMesure` ; glyphes SMuFL de Leland mesures
  au fontTools : tete blanche, crochets, chiffres de mesure) ; hampes et ligatures dans `Cycle::dessinerFigures` ;
  batterie : cle, hampes, ligatures par temps. Chiffre de mesure : la signature de l'hote (`vuSignature`).
- Voix : `Cycle::ordre` par registre ; `Cycle::couleurVoix` ; croix, M (BoutonSon redessine en "M"), S
  (`basculerSolo`, par les muets) ; Clip au bout (`Cycle::placerClip`, l'editeur place ses boutons) ; voix seule
  (`montrerSeule`, chef) ; decoupe par rangee (les notes restent dans leur portee, hampes bornees).
- Fond Noir | Papier : `processor.partitionPapier` (etat `partition_papier`, absent = Noir), "Partition" dans les
  Preferences ; `Cycle::encre`.
- Tests : `etapeBA2` (8 verifications : figures, ordre et couleurs, etat du papier, portees et boutons, voix seule, solo,
  papier, pupitre) ; `etapeW` (clic sur le nom = voix seule puis reclic ; la piste passe a la premiere voix qui reste,
  par registre : Melodie) et `etapeBA1` (7 controles dans les Preferences) adaptes. ctest : 21 sur 21 sans
  COMPOST_CAPTURE (avec : l'echec connu de la liste fx-mineur-plus, deja sur la 0.1.33). pluginval niveau 5 : SUCCESS (Linux, local).
- Captures : `docs/captures-ba2/` (chef 75, 100, 150 %, voix seule, solo de la basse, papier ; pupitre 75, 100, 150 %).
- Relecture par un second agent : texte de la batterie et "Rien a jouer" coupes par la decoupe, hampes hors de la
  rangee, Clip passes devant les Preferences, retrait d'une voix en solo (tout muet), chiffre de mesure en /8, Noir |
  Papier pas resynchronise, aide de la partition : corriges. Ecarts notes en SUPPOSE (FICHE.md) : papier et charte,
  Contrechant lavande, seconde a hampe en bas.
- Test des 5 taches (PALIER-5.md section 8) : pas fait, personne de disponible cette nuit. Reste a faire avant BA3 si
  possible (Fx ou une personne qui compose sans DAW, sur la maquette).
- Interligne : 6 au plus (au lieu de 8) : sur un chef avec sept voix rien ne change (2,4 a 4) ; une voix seule ou un
  pupitre gardent des signes de taille normale, la place restante en marge.

## Tri des SUPPOSE de FICHE.md (2026-12-08, apres BA2, version inchangee 0.1.35)

Demande de Fx (conversation DROZ LAB, reponse a : juste apres BA2, PR a part). Une soixantaine de SUPPOSE accumules
depuis la 0.0.3, jamais relus. "Questions ouvertes" ne garde que 9 vrais choix (3 deja dans la boucle : glissade, ducking,
rythme harmonique ; 6 poses le 08/12 : q691 Nappe et Contrechant sur une instance neuve, q692 controleur et macros, q693
relacher S, q694 couleur du Contrechant, q695 fond Papier, q696 titre de l'en-tete) et un point a verifier (partage
d'etat sous Mac). Les reglages fins passent dans "Choix faits" (une ligne par etape). Retires car remplaces : notation
proportionnelle et ordre des portees (BA2), clic dans une case qui change le role (AB2), Clip pres du nom (BA2), page
1100 x 880 et partition qui cede 64 points (XM), "Les quatre voix" (AA), melodie reglee sur le chef seulement et son
registre (chaine 4, AC), questions 24 a 27 de PALIER-4.md (tranchees le 05/12, 6 b). Dans le corps de la fiche, les
mentions restantes deviennent "choix fait". Une reponse de Fx se recopie dans DECISIONS.md et met la fiche a jour.

## Etape BA3 : lignes Morceau et Parties, panneaux flottants (2026-12-08, 0.1.36)

Chaine 7, lancee par le veilleur (tache "Compost chaine 7, etape"). Fait foi : `paliers/PALIER-5.md` section 8 et la
maquette (copie dans `docs/maquette-epuree/`). AVANT TOUT : boucle (lire_reponses depuis le 08/12) : rien ; fiche Regis
"generateur-harmonique" : aucune note non lue ; "droz-lab" : notes de Claude seulement (sans lien avec Compost). Pas de
son change (pas de MP3 ni de mesure). Test des 5 taches : toujours pas fait (personne de disponible la nuit).

- Ligne MORCEAU (repliable, `morceau_replie` dans l'etat) : Tonalite (tonique et mode), Progression (`BoutonMenu`, la
  grille jouee, `Cycle::grilleAffichee`), Presets (curseur, un cran par ligne de la banque, "n / N" ; `choisirPreset` =
  `ListeProgressions::choisir`, graine a 0), de ; a droite ton de la partie et Passage. Le curseur `rang` n'est plus en
  facade (reglage de l'hote garde, pose par Presets). Replie : resume (tonalite, grille, forme, partie).
- Ligne PARTIES : titre, Forme, cases a la largeur de leur nom (`BandeParties::largeurNaturelle`, texte 13, prorata et 11
  si trop longues), Energie, Enchainer. Pour tenir les 8 "Partie n" : colonne des titres 88, marge des cases 18.
- Banque flottante (`PanneauFlottant`, enfant du contenu ajoute apres la partition) : 380 points a droite de la partition,
  toute sa hauteur ; ouverte par Progression, fermee par un clic ailleurs (`Fermeur::surClicBanque`) ou par Progression ;
  pastilles (`Pastille`) a la largeur de leur nom, eteinte barree ; liste d'une ligne (24 points) : n, grille, fonctions,
  Part et sa barre (relative a la plus courante, `partMax`) ; "Fonctions : toutes".
- Case flottante : `Selecteur::panneauCase` (duree, motif, saisie, x), pose par `placerPanneauCase` sous
  `Cycle::zoneChiffrageDe` ; passe devant une seule fois a l'ouverture (les Preferences restent au-dessus).
- Palette : 110 points (intitules au-dessus des groupes : "Dans la gamme · La eolien", "Hors gamme · dominantes
  secondaires et emprunts" ; colonne du titre 150, "PALETTE D'ACCORDS").
- Bandeau des voix : `LookCompost::drawLinearSlider` (propriete "voix" : couleur ARGB ; un trait par cran, 64 au plus),
  menus "abrege" (texte 12, "..." au lieu d'ecraser) ; titre "NOM · jeu" (nom ellipse d'abord).
- Pupitre : cadre de 2 points dans la couleur de sa voix, ligne "Pupitre de <voix> · suit le chef · <tonalite>".
- Tests : `etapeBA3` (8 verifications : etat du repli, deux lignes et partition pleine largeur, Presets, banque flottante,
  case flottante, voix crantees, repli au clic, pupitre) ; `etapeX` adapte (la Tonalite au-dessus de la Forme, la banque
  flotte dans la partition : l'ancienne attente "banque a droite de la partition" est remplacee). Routage complet : 0
  echec ; ctest : 20 sur 20 ; pluginval niveau 5 : SUCCESS (Linux, local).
- Captures : `docs/captures-ba3/` (chef 75, 100, 150 %, banque ouverte, case ouverte, morceau replie ; pupitre 75, 100,
  150 %). Avant : `docs/captures-ba2/` (meme 0.1.35). Comparees a la maquette : memes zones et ordre ; ecarts voulus :
  logo et COMPOST au centre (question 9), ton de la partie et Passage gardes sur la ligne Morceau (absents de la maquette,
  reglages de l'etape AI), Energie sur la ligne Parties.
- Relecture par un second agent : etapeX casse (adapte), place de la ligne Morceau non bornee (bouton Progression borne
  par la place restante), panneaux repasses devant les Preferences a chaque placement, placer() a chaque changement de
  grille (seulement si la largeur du bouton change), double-clic et graine de Presets, ombre hors droz::ui : corriges.
- Question posee (FICHE.md, 10) : styles allumes sur une instance neuve (Pop rock seul garde : le son ne change pas).

## Etape BB : grille texte en degres (2026-12-08, 0.1.37, moteur 0.34.0)

Consigne : `paliers/CHAINE-7.md`, BB (question 2, option a, sans reponse de Fx : SUPPOSE note dans FICHE.md, questions
11 et 12). Regle `grille-texte` (savoir/regles/chiffrage.json), format : `savoir/FORMAT.md`, "La grille texte".

- Moteur (`compost/grille.h`, `src/grille.cpp`) : `lireGrille` (barres "|" ou retours a la ligne ; sans barre un accord
  par mesure ; "." tenu, "%" mesure repetee (tenue apres un seul accord, rejouee sinon), "?" libre ; classique ou
  moderne, l'autre en repli ; chiffrages rendus classiques par le moteur ; erreur : caractere UTF-8 depuis 1, mesure,
  attendu), `ecrireGrille` (le moins d'accords par mesure, "%", " |" final pour une seule mesure de plusieurs accords),
  `accordsDeGrille` / `grilleDAccords` (durees en pas), `progressionDeGrille` / `grilleDeProgression` (cycle de recette,
  tenue repetee).
- Recette : `sections[].grille` a la place de `progression` (et `accords`) ; `mesures` facultatif avec elle (celles de la
  grille ; donne : le cycle s'y repete). `poserGrille` (section qui module refusee) et `grillesDe` (la grille jouee de
  chaque section). Ligne de commande : `compost grille <recette> [--moderne]`, `compost <recette> --grille "..."
  [--section n]`.
- Plugin : `grilleDuCycle` / `lireGrilleCycle` (Chef), `grilleTexte` / `appliquerGrille` (processeur, fil de message,
  cases et durees sous `verrouCases`, reglage `accords` par geste) ; champ `grilleTexte` sous la partition (chef),
  intitule au-dessus, message de refus a droite, Echap et perte du focus : retour au cycle joue ; Entree sur le texte
  joue : rien ; filtre (retour a la ligne -> barre, espace insecable -> espace). Rien de nouveau dans l'etat ni dans
  processBlock.
- Mesures (regle 21, aller-retour) : toutes les recettes du depot et d'ecoute qui composent (une cinquantaine) : la
  grille de chaque section relue redonne ses accords, en classique et en moderne ; chaque section ecrite en
  "progression" posee en grille redonne le meme fichier MIDI, a l'octet. Le son ne change pas : pas de MP3 (rien a
  entendre de different).
- Tests : moteur, test "grille" ; plugin, `etapeBB` (grille -> cycle, refus, moderne, aller-retour avec le cycle joue,
  case changee, refus sans effet, Chiffrage, champ, Entree, message, Echap, Entree sans changement, pupitre) ; `etapeAA`
  attend le moteur 0.34.0 ; la partition garde ses 280 points en 100 % (`etapeX`) : 4 points seulement entre elle et
  l'intitule de la grille. ctest : 20 sur 20 ; pluginval niveau 5 : SUCCESS (Linux, local).
- Captures : `docs/captures-bb/` (chef 75, 100, 150 %, refus ; pupitre 75, 100, 150 %). Avant : `docs/captures-ba3/`.
  Maquette : la grille texte n'y figure pas (fonction de BB) ; elle prend une rangee entre partition et palette, le reste
  ne bouge pas ; le pupitre est inchange.
- Relecture par un second agent : Entree sur la grille affichee figeait les cases libres et allongeait un cycle impair
  (corrige : rien n'est pose si le texte n'a pas change) ; texte tape non pose laisse affiche (retour au cycle a la perte
  du focus) ; retour a la ligne colle lu comme espace (filtre) ; erreur de recette nommee "progression" au lieu de
  "grille" (corrige). Notes dans FICHE.md : retards refuses en case, cases au-dela du cycle effacees, partie qui module.

