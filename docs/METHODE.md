# La methode Droz

Comment on fabrique un plugin ici, de l'idee a la version publiee. Elle vaut pour tout le monde et pour tout assistant de code.

Le but : qu'une demande d'une phrase donne quand meme un plugin reflechi, et que nos plugins tiennent a cote de ceux qu'on utilise tous les jours. Ce qui peut se verifier tout seul est verifie par le controle **Verdict**. Le reste est une liste courte, a cocher a la main avant une version 1.0.0.

Etat de l'art releve le 27/11/2026. Chaque choix technique dit ce qu'on a retenu, ce qu'on a ecarte et pourquoi, avec sa source (partie 5).

## 1. Le chemin d'un plugin

| Etape | Ce qu'on produit | Qui bloque si c'est rate |
|---|---|---|
| 1. Idee | une phrase : le son voulu, pour quoi faire | personne |
| 2. Fiche | `plugins/<dossier>/FICHE.md` remplie | Verdict |
| 3. Squelette | `python tools/droz.py nouveau ...`, PR ouverte, Verdict vert sur le modele | Verdict |
| 4. Son | le traitement, sans interface soignee. Une brique utile a d'autres va dans `libs/droz_dsp` avec son test | Verdict |
| 5. Ecoute | rendus WAV sec et traite sur les boucles du plugin, ecoutes par le responsable | le responsable |
| 6. Interface | habillage Droz (`docs/HABILLAGE.md`), un visuel anime qui montre ce que fait le son | Verdict (charte), le responsable (gout) |
| 7. Sortie | `version` montee, fusion : la publication part seule | Verdict |

Le son passe avant l'interface : un plugin qui sonne avec trois potards bruts vaut mieux qu'une belle fenetre sur un traitement pas fini. Une fonction a la fois, finie.

Interface nouvelle ou refaite en grand : une maquette cliquable d'abord (une page HTML suffit), avec les vrais noms et les vraies listes. Le responsable l'essaie et l'annote, puis on code. Une retouche n'en a pas besoin. Decide sur Compost (03/12/2026), ou l'interface a ete refaite d'apres une maquette annotee.

### Ou essayer

Trois endroits, du plus leger au plus lourd. On va dans Live quand il est le seul a pouvoir repondre. Decide par Fx le 31/12/2026.

| Ce qu'on regle | Ou on l'essaie |
|---|---|
| l'interface : disposition, noms, gestes | une maquette cliquable, avant de coder |
| les presets, les sons, l'equilibre des voix | le banc d'essai (`tools/banc/LISEZMOI.md`) : le vrai moteur dans une page, depuis la branche en cours, avant toute sortie |
| le tempo, l'automation, la charge du processeur, la reouverture d'un Set | Live, avec la version sortie. Un plugin pas encore dans `main` y est aussi a l'essai, par le Droz Software Center |

Le banc d'essai couvre Compost et Humus. Pour un autre plugin, les rendus WAV de l'etape 5 en tiennent lieu tant qu'il n'y est pas.

### Avant l'etape 1 : le bilan

`python tools/droz.py bilan` ouvre chaque session. Il ne modifie rien. Il dit a l'assistant :

- ce qu'il doit regler seul : branche en retard sur `main` (donc regles anciennes), fiche absente ou incomplete ;
- ce qu'il doit demander a la personne, en un seul message : son contexte la premiere fois (`carnet/<prenom>/PROFIL.md`), un acces qui manque pour pousser ou lire les journaux, des boucles pour les rendus.

Regle generale : quand il manque quelque chose a l'assistant pour bien faire, il le dit et le demande. Il ne devine pas en silence.

## 2. La fiche

La fiche tient en une page. Elle s'ecrit avant le code et fait foi : quand le plugin change, la fiche change dans la meme PR. Modele : `plugins/_modele/FICHE.md`.

| Section | A quoi elle sert |
|---|---|
| Intention | savoir quand s'arreter |
| References d'ecoute | donner une cible a l'oreille, et dire ce qu'on ne copie pas |
| Signal | l'ordre des traitements, la latence, le lien au tempo : decides, pas decouverts en route |
| Reglages en facade | 8 au plus, avec ce qu'on entend en tournant chacun. Les identifiants sont ceux du code. D'autres jeux de controles : d'autres pages, de 8 au plus |
| Cas limites | silence, niveau maximal, transport arrete, boucle, saut de tempo, automation rapide, 192 kHz, mono |
| Qualite attendue | repliement, charge, latence, transparence en position neutre |
| Comment on verifie | quoi ecouter, sur quelle boucle, quoi mesurer |
| Hors perimetre | ce qu'on ne commence pas |
| Questions ouvertes | les suppositions de l'assistant, a faire valider |

### Quand la demande tient en une phrase

L'assistant ne demande pas a la personne de remplir la fiche. Il la remplit lui-meme :

1. Il reformule l'idee en une phrase et la fait confirmer.
2. Il ecrit la fiche avec ce qui a ete dit. Ce qu'il ne sait pas, il le suppose, et l'ecrit `SUPPOSE : ...` dans "Questions ouvertes".
3. Il pose au plus trois questions a choix, seulement sur ce qui change le son ou les reglages en facade. Sans reponse, il garde ses suppositions.
4. Il resume la fiche en cinq lignes, puis il code.

Exemple. Demande : "fais-moi un gate rythmique qui respire". L'assistant suppose : effet stereo cale au tempo, motif de 16 pas, attaque et relachement reglables pour eviter les clics, pas de sidechain, latence nulle, reference ShaperBox Volume pour la forme et un tremolo doux pour le caractere. Il demande : motif fixe ou dessine a la main ? swing ou non ? un mode qui suit l'enveloppe de l'entree ? Puis il avance.

### Ce que le Verdict refuse

- une fiche incomplete : section absente, ou ligne `A REMPLIR` encore la ;
- un tableau de reglages vide, ou plus de 8 reglages en facade ;
- un reglage de la fiche qui n'existe pas dans le plugin compile ;
- a partir de la 1.0.0 : pas de fiche du tout.

Un nouveau plugin nait avec sa fiche a remplir (`tools/droz.py nouveau` la cree) : il est donc tenu de la remplir. Un plugin d'avant la methode n'en a pas : en 0.x c'est une alerte, rien ne bloque, et le bilan de session demande a l'assistant de l'ecrire.

## 3. Deux paliers

Le numero de version dit ou en est le plugin. On ne monte pas en 1.0.0 par habitude.

| | Chantier (0.x) | Pro (1.0.0 et plus) |
|---|---|---|
| Esprit | on cherche, on s'amuse, on publie vite pour essayer a trois | on le pose sur un master ou dans un live sans y penser |
| Principe | la methode guide : ses controles alertent | la methode bloque |
| Fiche | remplie si elle existe ; absente = alerte | obligatoire |
| Tests communs | les tests d'origine bloquent ; temps reel, transport et reprise alertent | tout bloque |
| pluginval | niveau 5 bloquant, niveau 10 lance pour information | niveau 10 bloquant |
| Liste a la main (3.2) | non | oui, cochee dans la PR qui monte en 1.0.0 |

### 3.1 Ce que le Verdict verifie

| Controle | Ce qu'il attrape | Depuis |
|---|---|---|
| registre | deux plugins avec le meme code : le DAW les confond | depart |
| fiche | fiche incomplete, reglage absent du plugin, plugin sans fiche (alerte en chantier) | cette methode |
| robustesse | NaN ou explosion a 44,1, 48 et 96 kHz, blocs de 16 a 1024, blocs irreguliers, reglages au hasard | depart |
| silence | bruit de fond ou oscillation apres la fin du son (instrument qui joue seul, comme la Drum Machine : apres l'arret de la lecture ; `target_compile_definitions (${cible} PRIVATE DROZ_JOUE_SEUL=1)` dans son `plugin.cmake`) | depart |
| etat | reglages perdus au rechargement du projet, plantage sur un etat corrompu | depart |
| determinisme, taille de bloc | export different de l'ecoute (alerte) | depart |
| clics | parametre continu non lisse | depart |
| interface | plantage a la reouverture, taille de fenetre perdue | depart |
| temps reel | allocation ou liberation memoire dans `processBlock`, tous reglages en mouvement (alerte en chantier) | cette methode |
| transport | NaN ou explosion quand l'hote ne donne aucune position, est a l'arret, boucle, ou change de tempo (20 a 999) (alerte en chantier) | cette methode |
| reprise | meme instance repreparee a 96 et 192 kHz puis a 44,1 (alerte en chantier) | cette methode |
| charge | plus de 25 % d'un coeur (alerte) | depart |
| pluginval | ce qu'un vrai hote fait subir au plugin : automation, etats, bus, fils d'execution | depart |
| installeur Windows | installeur qui ne pose pas le plugin au bon endroit | depart |

Le controle "temps reel" compte les `malloc` et `free` pendant `processBlock`. Il tourne sous Linux. Il ne voit ni les verrous ni les appels systeme : voir RealtimeSanitizer en partie 6.

### 3.2 Avant une 1.0.0 : ce qu'aucune machine ne verifie

A cocher dans la PR, par le responsable et un autre membre :

- [ ] Ecoute sur enceintes et au casque, sur trois sources : batterie, basse, voix ou nappe. Rien de genant aux extremes de chaque reglage.
- [ ] Compare a la reference de la fiche, a niveau egal.
- [ ] Un projet complet joue 10 minutes dans Ableton Live et dans Bitwig : pas de decrochage, pas de derive par rapport au tempo, export identique a l'ecoute.
- [ ] Boucle, saut de position et changement de tempo pendant la lecture : le plugin reste cale.
- [ ] Automation de chaque reglage dessinee dans le DAW : pas de clic, pas d'escalier audible.
- [ ] Un projet enregistre avec la version precedente se rouvre avec le meme son.
- [ ] Si le plugin est cale au tempo : compare a un clic du DAW sur 64 mesures, aucun glissement. Reouverture du projet dans Bitwig : toujours cale.
- [ ] Fenetre a 100, 125 et 150 % d'echelle Windows, et redimensionnee : lisible, fluide.
- [ ] Essaye sur une deuxieme machine que celle du responsable.
- [ ] Presets d'usine : 8 au moins, nommes, qui montrent l'etendue du plugin.
- [ ] La fiche n'a plus aucun `SUPPOSE`.

## 4. Regles de code

Elles sont dans `CLAUDE.md` (section "Regles de code") et ne sont pas recopiees ici. Les trois qui comptent le plus :

1. Dans `processBlock`, rien qui puisse attendre : pas d'allocation, pas de verrou, pas de fichier, pas de reseau. Tout se reserve dans `prepareToPlay`.
2. Ce qu'un projet enregistre ne casse jamais : identifiants de parametres, `code` et `cible` sont figes a la premiere sortie, l'etat est versionne et les anciens formats sont convertis.
3. L'export sonne comme l'ecoute : rendu deterministe, independant de la taille de bloc, latence annoncee.

### 4.1 Moteurs partages

Decide par Fx le 23/12/2026, sur une demande de Zomban. On partage les moteurs (harmonie, generateurs, Boson, presets), pas les plugins : l'interface, la facon de jouer et le choix des styles restent a chacun.

1. Un responsable par moteur : la personne qui l'a ecrit. Elle tranche. Le moteur de Compost (`plugins/compost/moteur`, `plugins/compost/savoir`) est a Fx ; `libs/droz_live` (Boson) et `libs/droz_gen` sont a Zomban.
2. Toucher un moteur relance les tests de tous les plugins qui l'utilisent. C'est automatique : `python tools/droz.py modifies` lit les chemins dans leur `plugin.cmake`, et `python tools/droz.py verifier` affiche qui utilise quoi, pour les moteurs restes dans un plugin (un changement dans `libs/` relance tout le monde). On utilise le moteur d'un autre par son chemin, pas en copie : une copie echappe a ce controle. Copies qui existent deja : les dossiers `shared/` des trois plugins CCB, et `Clave.h` et `StylesDS.h` de Cosmogony, repris du Drum Sequencer.
3. Un changement du resultat musical doit se voir avant la fusion : grilles et melodies temoins, comparees note a note. Branche pour Compost depuis la PR 406 (`plugins/compost/recettes/temoins/`, test `compost_moteur_temoins`), a faire pour les autres (partie 6). La PR dit en clair si, a reglages egaux, le moteur joue autre chose qu'avant.
4. Un nouveau comportement arrive en option, l'ancien reste le defaut. Sinon, prevenir avant la fusion les responsables des plugins qui l'utilisent.
5. Chaque plugin marche seul. Suivre un autre plugin (Cosmogony, Boson) est une option, jamais une condition.

Une correction du moteur n'arrive chez les gens qu'a la prochaine version de chaque plugin qui l'utilise : son responsable monte sa `version`.

Un moteur qui bouge encore beaucoup reste dans le dossier de son plugin. Il passe dans `libs/` une fois stable : la, chaque retouche recompile tous les plugins.

## 5. Choix techniques et sources

### 5.1 Framework : JUCE 9, on reste

- Retenu : JUCE 9 (9.0.6 epingle), C++20, CMake. C'est la voie la plus eprouvee, celle qui sort tous les formats, et celle pour laquelle un assistant de code a le plus d'exemples publics. Contenu de la version 9 : https://forum.juce.com/t/juce-9-is-available-now/69175
- Ecarte, iPlug2 : licence plus souple et CLAP natif, mais petite equipe, pas de versions publiees, et son auteur a lance un successeur. https://github.com/iPlug2/iPlug2
- Ecarte, Rust (nih-plug) : annonce en maintenance, ni AU ni AAX, beaucoup moins d'exemples. https://github.com/robbert-vdh/nih-plug
- Ecarte, CLAP d'abord avec clap-wrapper : propre, mais interface, parametres et etat sont a assembler soi-meme. https://github.com/free-audio/clap-wrapper
- Ecarte pour l'instant, iPlug3, YUP, RAVET : pas encore de version stable. A regarder de nouveau dans un an.
- En appoint, Faust et gen~ / RNBO (Max 9) : bons pour prototyper un traitement, qu'on recrit ou qu'on integre ensuite dans le plugin JUCE. Pas une chaine complete. https://faustdoc.grame.fr/manual/faq

### 5.2 Formats : VST3 seul, CLAP ensuite

- Retenu : VST3, le seul format commun a Ableton Live et Bitwig sur Windows et Mac.
- Le SDK VST3 est sous licence MIT depuis sa version 3.8 : ni contrat ni frais, il ne pese plus sur notre choix de licence. https://steinbergmedia.github.io/vst3_dev_portal/pages/VST+3+Licensing/VST3+License
- CLAP : toujours pas dans JUCE, repousse a une refonte ulterieure. La voie pratique est clap-juce-extensions (MIT), qui annonce JUCE 6 a 8 ; Pamplejuce l'emploie avec JUCE 9. A essayer sur le modele avant de le promettre. https://github.com/free-audio/clap-juce-extensions

### 5.3 Validation : pluginval, niveau 5 puis 10

- Retenu : pluginval 1.0.4. Son auteur donne le niveau 5 comme minimum de compatibilite avec les hotes ; le gabarit de reference Pamplejuce le lance au niveau 10. D'ou nos deux paliers. https://github.com/Tracktion/pluginval
- Ce que les niveaux ajoutent, lu dans ses sources : au niveau 6 le changement de frequence sans liberation, la restauration de l'etat parametre par parametre et le stress de l'editeur ; au 7 l'etat charge depuis un autre fil ; au 8 la comparaison exacte de l'etat et les parametres discrets. https://github.com/Tracktion/pluginval
- Constate ici le 27/11/2026 : le modele passe deja le niveau 10.
- Deux trous de la 1.0.4, constates dans nos journaux : le validateur VST3 de Steinberg est saute tant qu'on ne lui donne pas son chemin ("Skipping vst3 validator"), et le test d'allocations n'y est pas compile. Notre sonde couvre le second, le premier est en tete de la partie 6.
- A suivre : pluginval 2.0.0 est en beta. Il integre le validateur Steinberg, le test d'allocations, des rapports lisibles par une machine et la comparaison a un WAV de reference. On y passe quand il est stable. https://github.com/Tracktion/pluginval/blob/develop/CHANGELIST.md

### 5.4 Temps reel

- La regle vient de l'article de Ross Bencina : le fil audio ne doit rien faire dont la duree n'est pas bornee, donc ni allocation, ni verrou, ni entree-sortie. http://www.rossbencina.com/code/real-time-audio-programming-101-time-waits-for-nothing
- Retenu aujourd'hui : notre sonde d'allocation dans les tests communs. Elle ne demande aucun outil en plus et tourne a chaque PR.
- Verrous : pas de `std::mutex` cote audio, meme en essai de prise, car le relacher peut couter un appel systeme. Si un verrou est inevitable : verrou tournant, essai de prise seul cote audio, et on garde les dernieres valeurs connues s'il est pris. C'est la regle `SpinLock` de `CLAUDE.md`. https://timur.audio/using-locks-in-real-time-audio-processing-safely
- Retenu pour la suite : RealtimeSanitizer de clang. Une fonction marquee non bloquante est surveillee a l'execution, et toute allocation, tout verrou ou appel systeme y est signale. Il demande clang 20, absent des machines Linux de GitHub (clang 16 a 18) et present sur leur image macOS 26. Pas de version Windows. https://clang.llvm.org/docs/RealtimeSanitizer.html et https://github.com/actions/runner-images

### 5.5 Synchronisation au tempo

Nos premiers plugins sont cales au tempo. Regles a suivre, a ecrire dans la section "Cas limites" de la fiche :

- La position de l'hote se lit seulement dans `processBlock`, et tout peut manquer : la position entiere, le tempo, le temps musical. Prevoir un repli (tempo par defaut, mode libre). https://docs.juce.com/master/classAudioPlayHead.html
- La phase d'un effet rythmique se deduit du temps musical de l'hote a chaque bloc, pas d'un compteur qui tourne tout seul. On compare la position attendue a la position recue : un ecart est un saut (boucle, deplacement) et se traite par recalage avec un court fondu. https://forum.juce.com/t/syncing-to-getposition-issue/56030
- La position donnee vaut pour le debut du bloc. Certains hotes coupent le bloc au point de boucle, d'autres non : ne pas en dependre. https://forum.juce.com/t/can-a-daw-loop-within-a-sample-buffer-block-in-processblock/56372
- Pieges d'hotes rapportes : Bitwig peut donner un temps musical faux apres reouverture du projet, FL Studio envoie des blocs de tailles irregulieres, certains hotes des blocs vides. https://forum.juce.com/t/what-daws-have-a-unique-way-of-doing-things-and-deserve-special-scrutiny-when-testing-before-plugin-release/57443
- Le test "transport" verifie qu'on ne plante pas. Il ne verifie pas encore qu'on reste cale a l'echantillon : partie 6.

### 5.6 Qualite du son

- Toute non-linearite (saturation, ecretage, repli) cree du repliement. Parade : surechantillonnage, ou antiderivee (ADAA) combinee a un surechantillonnage 2x. La latence ajoutee s'annonce a l'hote. https://ccrma.stanford.edu/~jatin/Notebooks/adaa.html et https://docs.juce.com/master/classdsp_1_1Oversampling.html
- Filtre module vite : forme a variables d'etat trapezoidale plutot qu'un biquad direct, qui peut partir en vrille quand la coupure bouge. http://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf
- Contournement (bypass) : sans clic, et si le plugin a de la latence, le signal contourne sort retarde d'autant. https://steinbergmedia.github.io/vst3_dev_portal/pages/FAQ/Processing.html
- Un seul `juce::ScopedNoDenormals`, en tete de `processBlock`.

### 5.7 Etat et automation

- Apres une sortie, on ajoute des parametres en fin de liste et on n'en retire pas : beaucoup d'hotes rangent l'automation par position, et retirer un parametre perd celle des projets existants. https://forum.juce.com/t/daws-not-remembering-parameter-automation-properly/62520
- Changer le nombre de choix d'un `AudioParameterChoice` decale l'automation deja dessinee : l'hote range une valeur de 0 a 1, et le meme 0,33 ne tombe plus sur le meme choix. Libre en 0.x. Avant une 1.0.0 : liste figee, ou places reservees des le depart. Constate sur Compost (02/12/2026).
- Un parametre ajoute prend, pour un ancien projet, une valeur qui ne change pas le son.
- L'hote peut lire ou ecrire l'etat pendant que le son tourne, depuis un autre fil.

### 5.8 Interface

- Retenu : interface JUCE native avec `droz::ui`. Meme rendu partout, testable sans DAW, capture automatique.
- Ecarte pour l'instant, interface web (WebView de JUCE) : rechargement a chaud et beaucoup d'exemples, mais un affichage casse a ete signale dans Ableton Live 12.4.1 a 125 % d'echelle, et le rendu depend du navigateur du systeme. https://forum.juce.com/t/juce-webviewplugindemo-not-showing-properly-in-ableton-live/68963
- A suivre : Visage (auteur de Vital, MIT), rendu par la carte graphique avec flou et halo en temps reel. Pas d'integration JUCE documentee. https://github.com/VitalAudio/visage
- A mesurer : le rendu Direct2D de JUCE sous Windows a connu des lenteurs. Tout visuel anime se chronometre sur une machine modeste avant une 1.0.0. https://forum.juce.com/t/direct2d-performance-update/65008
- Utile : melatonin_blur (MIT) pour ombres et flous avec cache, melatonin_inspector (MIT) pour inspecter une interface en Debug. https://github.com/sudara/melatonin_blur

### 5.9 Chaine de reference

- Pamplejuce (MIT) est le gabarit le plus suivi : JUCE 9, tests Catch2 et mesures de performance, pluginval niveau 10, signature Windows et notarisation Mac, installeurs. On ne le copie pas, notre chaine fait deja l'essentiel ; on s'y compare a chaque evolution. https://github.com/sudara/pamplejuce
- Ce qu'il a et qu'on n'a pas : signature, notarisation, mesures de performance en integration continue, format CLAP.

### 5.10 Licence : AGPLv3

- Tranche le 07/12/2026, avec l'accord des trois membres : le depot est sous AGPLv3 (`LICENSE`). C'est la voie gratuite de JUCE pour du code ouvert. https://juce.com/get-juce/
- Ecarte : le palier Starter de JUCE (code ferme, revenus annuels sous 20 000 $), inutile pour un depot public.
- Les modules GPLv3 sont donc permis (une partie de chowdsp_utils), figes a une version et leur licence notee dans la PR. https://github.com/Chowdhury-DSP/chowdsp_utils
- Une partie du depot peut porter une licence plus souple si elle le dit elle-meme et ne depend pas de JUCE. Un plugin compile, lui, est distribue sous AGPLv3.
- Les donnees embarquees dans un plugin gardent la licence de leur source, notee a cote d'elles. Exception connue : les tables Chordonomicon de Compost sont en CC BY-NC (pas d'usage commercial). L'AGPLv3, elle, permet a qui reprend le code d'en faire un usage commercial : les deux s'accordent mal. Fx les garde (23/12/2026), Compost est gratuit et aucun usage commercial n'est prevu. A rouvrir si Compost devient payant, passe en 1.0.0 ou si un auteur le demande. Qui reprend Compost pour un usage commercial retire ces tables (`plugins/compost/savoir/tables/NOTICE.md`).

### 5.11 Signature (rien n'est signe, a rouvrir)

- Etat au 08/12/2026 : SignPath Foundation a refuse la candidature, le projet n'est pas encore assez connu publiquement. On peut recandidater plus tard. Le branchement reste en place, inactif (`docs/SIGNATURE.md`). En attendant, Windows signale un editeur inconnu.
- Windows : Azure Artifact Signing, a partir de 9,99 $ par mois. En Europe il n'accepte que les organisations. Une association loi 1901 est une personne morale, mais le cas n'est documente nulle part : a tenter au nom de Droz RecordZ, avec SIREN, site et adresse mail sur son domaine. https://learn.microsoft.com/en-us/azure/artifact-signing/quickstart
- Windows, sinon : SignPath Foundation, gratuit pour un projet a licence libre et deja visible (l'editeur affiche est SignPath Foundation), ou Certum Open Source, 49 EUR au nom d'une personne. https://signpath.org/terms et https://shop.certum.eu/open-source-code-signing-on-simplysign.html
- Mac : compte developpeur Apple, 99 USD par an, avec un numero D-U-N-S pour une organisation. Une exemption existe pour certains organismes sans but lucratif, sans garantie pour une association simplement declaree. https://developer.apple.com/help/account/membership/program-enrollment/

### 5.12 Travailler avec un assistant de code

- Ce que les projets de reference ecrivent dans leurs regles : lire avant de modifier, faire valider le plan avant un gros changement, changements minimaux, ne rien affirmer sur du code non lu. https://raw.githubusercontent.com/Tracktion/pluginval/develop/CLAUDE.md
- Pieges rapportes par ceux qui l'ont fait : architecture qui part en spaghetti, traitement du signal naif qui "marche" mais sonne mal, premier diagnostic de l'assistant faux. La parade commune : des tests ecrits, et la comparaison a une reference sur de vrais fichiers. https://forum.juce.com/t/how-can-i-best-use-ai-to-co-develop-my-plugin-with-juce/67558
- Chez nous : la fiche avant le code, le Verdict, et l'ecoute des rendus WAV par un humain.
- Avant d'ouvrir la PR, un second agent qui n'a pas ecrit le code relit le diff (`CLAUDE.md`). Sur Compost, cette relecture a trouve un defaut bloquant avant la fusion (01/12/2026).
- Relire le plugin d'un autre en 0.x : d'abord l'idee et les fonctions (bien pense, mal pense, en double, manquant, a ameliorer). La technique vient ensuite, quand le plugin se stabilise. Un plantage ou un projet abime se signale tout de suite.

## 6. Ce qui reste a brancher

Par ordre de rendement. Chaque point est une PR `commun:`.

1. Validateur VST3 de Steinberg : aujourd'hui saute par pluginval. Le compiler et le donner a pluginval, ou passer a pluginval 2 des qu'il est stable.
2. Tete de lecture de test plus exigeante : un effet cale au tempo doit donner la meme forme, a l'echantillon, quelle que soit la taille de bloc, et se recaler apres une boucle ou un saut.
3. Latence et contournement : une impulsion ressort a la latence annoncee, le signal contourne s'annule contre l'entree retardee.
4. Photo des parametres (identifiant, position, plage, defaut) gardee dans le depot : un parametre publie qui change fait rougir la PR. Et rechargement des etats de chaque version publiee.
5. Rendus de reference : un WAV de sortie garde par plugin et par boucle, compare a chaque PR. Un son qui change sans qu'on l'ait voulu fait rougir la PR.
6. RealtimeSanitizer (verrous et appels systeme, que la sonde ne voit pas), sur l'image macOS 26 ou avec clang 20 installe sous Linux.
7. Mesure de repliement pour tout plugin non lineaire (sinus a fort gain, spectre, tout pic hors harmoniques sous un seuil).
8. Charge mesuree et comparee d'une version a l'autre, plutot qu'un seuil fixe. Les machines partagees varient de 10 a 20 % : seuil large.
9. Format CLAP sur le modele, valide par clap-validator.
10. Signature Windows, puis notarisation Mac.
11. Presets : format commun et presets d'usine embarques, dans `libs/`.
12. Temoins musicaux des moteurs partages : des recettes figees (graine, style, mode) et leurs notes attendues, gardees dans le depot. Un accord ou une note qui change fait rougir la PR, sauf si les temoins sont refaits expres dans la meme PR (partie 4.1). Fait pour Compost (PR 406) ; reste `libs/droz_live` et `libs/droz_gen`.

## 7. Faire evoluer la methode

- Une lecon : une ligne dans `docs/PIEGES.md`, tout de suite.
- Une regle ou un controle : PR `commun:`. La relecture d'un autre membre est bienvenue, pas obligatoire.
- Un choix de la partie 5 se rouvre avec une source datee, pas avec une impression.
