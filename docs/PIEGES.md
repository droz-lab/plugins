# Pieges et lecons

Une entree par lecon : date, prenom, le piege, la parade. Ajout libre par PR, sans relecture obligatoire.
"Verifie" = constate dans ce depot. "Rapporte" = vecu ailleurs par un membre, pas encore reproduit ici.

## Compilation

- 2026-11-27, Fx, verifie. JUCE 9 sous Linux demande aussi `libxi-dev`, `libxrender-dev` et `libxcomposite-dev`, absents des listes qu'on trouve partout. Sans eux : `X11/extensions/XInput2.h: No such file`. La liste complete est dans `compilation.yml`.
- 2026-11-27, Fx, verifie. JUCE 9.0.6 ne produit pas de CLAP : aucune trace dans son CMake. Pour Bitwig en CLAP il faudra clap-juce-extensions, compatibilite JUCE 9 a verifier.
- 2026-11-27, Fx, verifie. Premiere compilation verte sur Linux, Windows et Mac (run 1, plugin modele), environ 12 minutes.
- 2026-11-27, Fx, non verifie. `tools/installer.ps1` et `tools/installer.sh` n'ont pas encore tourne sur une vraie machine Windows ou Mac. Au premier souci : corriger et noter ici. Depuis le 2026-12-04 les sorties n'ont plus de zip Mac : `installer.sh` ne trouve rien pour les versions recentes.
- 2026-11-27, YoY, rapporte. Chez lui la compilation Mac n'avait jamais tourne non plus, seule la Windows etait eprouvee.

- 2026-11-27, Fx. Ecarts voulus avec le setup de YoY : JUCE 9.0.6 au lieu de 8.0.9, VST3 seul (pas d'AU ni de Standalone, pour compiler plus vite : `-DDROZ_FORMATS="VST3;AU"` si besoin), pluginval fige en v1.0.4, Linux compile aussi, travail par PR.

- 2026-11-27, Fx, verifie. pluginval 1.0.4 saute le validateur VST3 de Steinberg si on ne lui donne pas son chemin (`--vst3validator`) : le journal dit "Skipping vst3 validator". Un pluginval vert ne veut donc pas dire que ce validateur est passe. Suite dans `docs/METHODE.md`, partie 6.
- 2026-11-30, Fx, verifie. Sur Mac, `major` et `minor` existent deja (fonctions de `sys/types.h`). Un `enum` qui a ces noms compile sous Linux et Windows, puis casse sur Mac avec `reference to 'major' is ambiguous` des qu'on l'utilise sans son espace de noms. Ecrire `markov::major`, ou choisir un autre nom. Vu a la premiere sortie de Markov : le Mac n'est pas compile sur les PR, l'erreur n'apparait qu'a la publication.
- 2026-11-30, Fx. Le Mac ne bloque plus une sortie : priorite a Windows, ou tout le collectif travaille. Un job Mac rouge (erreur de compilation, ou aucune machine Mac libre chez GitHub : la premiere sortie de Markov a attendu 15 minutes pour rien) laisse passer le Verdict, et la Release sort sans zip Mac. A regarder quand meme avant un palier 1.0.0. Depuis le 2026-12-04, plus de Mac du tout a la sortie : a la demande seulement.

## Son

- 2026-11-27, YoY, verifie. `juce::AudioParameterBool` garde la valeur brute envoyee par l'hote (0,37 par ex.) mais n'en sauvegarde que 0 ou 1 : le test "etat" echoue au rechargement. Parade : declarer les interrupteurs en `AudioParameterChoice` a deux choix (Eteint / Allume), `ButtonAttachment` marche pareil. Voir `plugins/master/src/Parametres.cpp`.
- 2026-11-27, YoY, verifie. Les tests communs ne testent que les reglages par defaut (sauf "robustesse") : un module eteint par defaut n'est pas verifie contre les clics. Pour un plugin a modules, relancer les tests en local avec tout allume.
- 2026-11-27, Fx, verifie. Un lissage un pole calcule en `float` se fige a environ 3e-5 de sa cible pres de 1.0 : le pas devient plus petit que la precision. Le gain n'arrive jamais a l'unite. `droz::Smoother` garde son etat en `double`, et son test le verifie.
- 2026-11-27, Fx, a retenir. Faire dialoguer plusieurs instances par une variable partagee ne marche que si le DAW les charge dans le meme processus. Bitwig en mode d'hebergement "Individually" (ou plugin coche dans les exceptions) et Reaper en processus separes les isolent. Dans Bitwig, "Together" (le defaut), "By manufacturer" ou "By plug-in" conviennent. Parade durable : memoire partagee nommee ou canal entre processus.
- 2026-11-27, Fx, a retenir. Freeze, Flatten ou export d'une seule piste : les autres pistes ne tournent pas. Un plugin qui depend d'une autre piste doit l'afficher clairement.

## Interface

- 2026-11-27, YoY rapporte, Fx verifie. La taille de fenetre doit etre gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture. Piege dans le piege : `setResizeLimits` appele avant `setSize` ramene la fenetre au minimum et `resized()` ecrase la taille gardee. La premiere version du modele avait ce defaut, le test "interface" l'a attrape.
- 2026-11-27, Fx, verifie. JUCE 9 : `createEditor()` est prive vu de l'exterieur. Un hote passe par `createEditorAndMakeActive()` et appelle `editorBeingDeleted()` avant de detruire l'editeur.
- 2026-11-27, YoY, rapporte. Les accents cassent si la chaine passe brute dans `juce::String`. Parade : `juce::String::fromUTF8`, et `/utf-8` sous MSVC (deja dans le CMake racine).

- 2026-11-27, YoY, rapporte. Ne donner une taille a un composant qu'apres avoir cree tous ses enfants : sinon `resized()` touche des pointeurs nuls et plante.
- 2026-11-27, YoY, rapporte. Interface redimensionnable a ratio fixe : un composant contenu dessine a une taille de base, mis a l'echelle par `setTransform (AffineTransform::scale (s))`.
- 2026-11-27, YoY, rapporte. Ajouter `using AudioProcessor::processBlock;` dans le processeur, sinon avertissement "hidden". Ne pas redefinir `JUCE_STANDALONE_APPLICATION`.

## Distribution

- 2026-11-27, Fx. Installeur Windows (`tools/installeur.iss`, Inno Setup) : construit et essaye en installation silencieuse a chaque compilation Windows. Non signe, donc avertissement SmartScreen au premier lancement.
- 2026-11-27, Fx, verifie. PowerShell : `BaseName` d'un dossier garde son extension (`Droz Modele.vst3`). Le premier installeur posait `Droz Modele.vst3.vst3`, l'essai automatique l'a attrape. Retirer l'extension a la main.

- 2026-11-27, Fx, verifie. Depuis une session distante, pousser une etiquette git est refuse (HTTP 403), seules les branches passent. Publier par le bouton : Actions > Sortie > Run workflow.

- 2026-11-27, Fx, verifie. Un tiret long ou un caractere special dans un nom de fichier zippe casse la decompression sur certains systemes (`mapname: conversion failed` sous Linux). Noms de fichiers en ASCII, tirets simples.
- 2026-11-27, Fx, verifie. Les Artifacts d'Actions demandent un compte GitHub et expirent (30 jours ici). Pour donner un plugin a quelqu'un : une Release (etiquette `<dossier>-v<version>`).
- 2026-11-27, Fx, a retenir. Deux plugins avec le meme couple (code fabricant, code) sont confondus par le DAW. `tools/droz.py verifier` bloque les doublons. Un plugin deja sorti ailleurs garde ses codes d'origine via `fabricant` et `code_fabricant` dans son `plugin.json`.

- 2026-11-27, Fx, verifie. Depuis une session distante, supprimer une Release ou une etiquette est refuse aussi (HTTP 403). Le menage est fait par `sortie.yml` : une seule version publiee par plugin, les autres sont retirees a chaque passage.

- 2026-11-27, Fx. Le centre (`centre.yml`) ecrit sa page dans le texte de la Release `dernier`, pas dans le depot : `main` est protegee, un robot ne peut pas y pousser, et une page dans le depot demanderait une PR a chaque mise a jour. Depasse pour le README, voir 2026-12-08.

- 2026-11-27, Fx. Droz Software Center : un programme lance par `CreateProcess` (donc `juce::ChildProcess`) ne peut pas demander les droits d'administrateur, l'appel echoue. Passer par `ShellExecuteEx` : verbe `open` pour un installeur qui les demande lui-meme, `runas` pour les forcer. Voir `apps/centre/src/Systeme.cpp`.
- 2026-11-27, Fx. Un plugin charge dans un DAW se lit encore tres bien : ouvrir son fichier en lecture ne dit rien. Pour savoir s'il est verrouille : le gestionnaire de redemarrage de Windows (`RmGetList`, qui donne aussi le nom du programme), ou une ouverture en ecriture qui echoue avec une erreur de partage.
- 2026-11-27, Fx. Un workflow lance par `pull_request` n'a pas le droit d'ecrire une Release. Pour publier a partir d'un run de PR (les essais) : un second workflow lance par `workflow_run`, qui tourne avec le code de `main`. Il ne doit rien executer de la branche, et ignorer les PR venues d'un autre depot.
- 2026-11-27, Fx, non verifie. Une appli fenetree lancee depuis PowerShell rend la main tout de suite et n'affiche rien dans la console : `Start-Process -Wait -PassThru` pour attendre et lire son code de sortie, et un fichier journal pour son texte (`--journal`).

- 2026-11-27, Fx. Un workflow ne peut pas pousser dans `main` protegee, et un push fait avec son jeton ne lance aucun autre workflow. Pour qu'un robot range un fichier dans `main` (le README) : il pousse une branche, ouvre une PR, lance lui-meme le Verdict par `workflow_dispatch` (la seule chose que son jeton peut declencher), et fusionne quand c'est vert. Voir `centre.yml`. Depasse pour le README, voir 2026-12-08.
- 2026-11-30, Fx, verifie. Suite du precedent : ce Verdict lance par `workflow_dispatch` s'affiche vert sur le commit, mais la protection de `main` ne le compte pas pour la PR du robot. Sa fusion est refusee (`Required status check "Verdict" is expected`, HTTP 405) et le run Centre echouait toutes les heures. Parade actuelle : le run le dit sans echouer, un membre fusionne la PR du robot. Parade durable : le robot pousse avec le jeton d'une application GitHub, son push lance alors le Verdict comme celui d'un membre. Depuis le 2026-12-08 le robot ne passe plus par une PR (voir plus bas).

- 2026-11-27, Fx. PowerShell : `BaseName` d'un dossier garde l'extension (`Droz Courbes.vst3`), contrairement a un fichier. Pour le nom d'un paquet `.vst3` : `[System.IO.Path]::GetFileNameWithoutExtension($dossier.Name)`.

- 2026-11-27, Fx. Tests communs, deux faux positifs corriges dans `tools/outil/outil.cpp`. "etat" : un `juce::AudioParameterBool` garde la valeur brute qu'on lui envoie (0,37) mais se sauve en 0 ou 1 ; le test envoie maintenant un cran entier aux interrupteurs et aux listes, comme un hote. "clics" : un son a fronts raides (feedback sature, boucle tres courte) depassait le seuil sans qu'on touche au reglage ; le test compare maintenant au meme reglage tenu a chaque extreme.

- 2026-12-01, Fx, verifie. Un essai et le plugin publie portent le meme nom d'installeur (`<Nom>-Setup.exe`). Le menage des essais retirait donc l'installeur publie des que le plugin arrivait dans `main` : Courbes et Master ont disparu du Droz Software Center. Parade : `tools/droz.py essais` ne retire plus un fichier d'un plugin de `main`, et `centre.yml` remet un installeur manquant depuis la Release du plugin.

- 2026-12-03, Fx, verifie. Droz Software Center 0.3.0 ne relit le catalogue qu'a son lancement : ouvert avant une sortie, il ne propose pas la mise a jour. Le fermer et le rouvrir.

## Habillage

- 2026-11-27, Fx, verifie. `setLookAndFeel` appele avant `addAndMakeVisible` : les zones de texte des potards gardent l'ancien style (cadre gris). L'appeler apres avoir ajoute tous les controles.
- 2026-11-27, Fx, verifie. `juce::String::toUpperCase` laisse les lettres accentuees en minuscule sous Linux. Utiliser `droz::ui::upper`.
- 2026-11-27, Fx. Durees relevees sur les trois premiers runs : Linux 7 a 8 min, Windows 6 a 12 min, Mac 2 a 10 min, en parallele. Retirer le Mac des PR ne raccourcit pas l'attente, ca economise seulement du calcul.

## MIDI

- 2026-11-27, Zomban, verifie. JUCE decide a la compilation si un VST3 envoie du MIDI (`JucePlugin_ProducesMidiOutput`) : `producesMidi()` a `true` ne suffit pas. Le modele commun la laisse eteinte : l'allumer dans le `plugin.cmake` du plugin avec `set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE)`, comme Markov et Courbes. Les CC partent vers le DAW en `LegacyMIDICCOutEvent`.
- 2026-11-27, Zomban, a retenir. Ableton ne route la sortie MIDI que des instruments, pas des effets audio : un plugin qui envoie du MIDI doit etre de type `instrument`.
- 2026-12-01, Fx, verifie (Live 12.4.16, Compost). Live fusionne tous les canaux MIDI en un seul quand une piste en ecoute une autre ("MIDI From"). Un plugin qui sort "piste n = canal n" (Markov) n'alimente donc qu'une seule piste dans Live, et deux roles qui jouent la meme note au meme instant n'en donnent qu'une. Bitwig, Reaper et Cubase gardent les canaux. Parade : une instance par piste, qui partagent leur etat. https://help.ableton.com/hc/en-us/articles/209070189-Accessing-the-MIDI-output-of-a-VST-plug-in
- 2026-12-01, Fx, verifie. Pour recevoir le MIDI d'un plugin dans Live : "MIDI From" = sa piste, puis choisir le nom du plugin dans la seconde liste. Live y met "Post FX" par defaut, et avec ce choix rien n'arrive, sans aucun message. A ecrire dans l'aide de tout plugin qui envoie du MIDI.
- 2026-12-01, Fx, verifie (Live 12.4.16, Windows). Plusieurs instances d'un meme VST3 sont dans le meme processus et peuvent partager un etat par une variable statique (Compost : le pupitre suit le chef a la double croche suivante). Pas verifie sur Mac.
- 2026-12-01, Fx, a retenir. Piloter Live par un script : ne pas creer une piste et changer son routage dans le meme appel. Live a plante une fois ainsi (violation d'acces) ; les memes gestes en appels separes passent.
- 2026-12-01, Fx, revu le 2026-12-23. `juce::MidiBuffer::addEvent` peut allouer dans `processBlock`. Ecrire dans un tampon du plugin, reserve dans `prepareToPlay` (`ensureSize`). Pour le rendre a l'hote, la regle : `midi.swapWith (sortie)` avec un second tampon reserve, pris au premier bloc (voir l'entree du 2026-12-09, et `livrer` dans `drum-sequencer`). Un `swapWith` seul est le piege : on garde le tampon de l'hote, sans reserve. Recopier par `addEvents` marche aussi, mais alloue si le tampon de l'hote est trop petit.
- 2026-12-01, Fx, verifie. `choc::midi::File::save` (choc, commit 8af031c) ecrit les meta-evenements avec le "running status" : le second de deux meta qui se suivent perd son octet FF (`ff 03 01 41 00 51 03 ...`), alors que la norme dit que les meta annulent le statut courant. Le lecteur de choc relit ce fichier, d'autres non. Il passe aussi en format 0 avec une seule piste. Pour ecrire un fichier MIDI : un octet de statut a chaque evenement (Compost, `moteur/src/export.cpp`).
- 2026-12-03, Fx, verifie (Live 12.4.16 Suite, Windows, Compost). Dans Live, une chaine ne tient qu'un instrument : un instrument charge apres un autre le remplace. Un plugin qui sort du MIDI (donc de type instrument) ne peut pas etre suivi de son synthe dans la meme piste ni dans un rack. Parade : un device Max for Live MIDI qui heberge le plugin dans `vst~` et envoie sa sortie MIDI (4e sortie de `vst~`) vers `midiout` ; le synthe suit sur la meme piste. Max for Live tourne dans le processus de Live : les instances hebergees partagent leur etat avec les autres. `vst~` garde l'etat du plugin dans le Set. Exemple : `plugins/compost/m4l/`. Demande Live Suite (ou Max for Live).
- 2026-12-03, Fx, verifie. "MIDI From" = une piste dont la chaine commence par un device Max for Live : seuls "Pre FX" et "Post FX" sont proposes (un VST3 qui sort du MIDI apparait, lui, par son nom). "Post FX" donne le MIDI apres les effets MIDI, avant l'instrument : c'est ce qui sert a enregistrer la sortie du device.
- 2026-12-03, Fx, verifie. Piloter Live par script (AbletonLiveMCP) : un appel tient le fil principal de Live, les vu-metres et le transport ne bougent pas pendant un `time.sleep` dans le meme appel. Lire un niveau ou attendre la lecture : appels separes. Apres l'ouverture d'un autre Set, ce script peut rester hors service (`Scope unavailable`) ; LiveMCP continue de repondre.
- 2026-12-03, fx (Claude), verifie. La Release d'un plugin prend `NOTES.md` comme texte : au-dela de 125 000 caracteres, GitHub refuse (HTTP 422, "body is too long") et la Publication echoue, sans Release ni catalogue (Compost 0.1.4 et 0.1.5). Garder NOTES.md sous cette taille : sortir les vieux journaux dans un fichier a part du plugin.

- 2026-12-04, fx (Claude) : sortie bloquee par le Mac. Aucune machine Mac libre : le job Mac de la Sortie est annule
  au bout de 15 minutes, le Verdict le compte comme abandonne (le `continue-on-error` ne couvre pas l'annulation), la
  publication est sautee et le menage retirait quand meme l'ancienne version. Corrige : pas de Mac a la sortie, pas de
  menage sans publication.
- 2026-12-07, Fx, decide. Le README ne se refait plus : il est fixe et renvoie vers la page `dernier`. Plus de PR du robot (`robot/accueil`) ni de run en plus a chaque fusion. Les entrees ci-dessus sur le robot du README sont donc historiques. Remplace le lendemain, voir l'entree suivante.
- 2026-12-08, Fx, decide. La grille des plugins revient sur le README (plus lisible que la page `dernier`). Cette fois sans PR : `centre.yml` pousse le README directement sur `main`, en `[skip ci]`, seulement s'il a change. Le pousseur (application du robot, sinon jeton du workflow) doit etre dans la liste de contournement de la regle de `main`. `ROBOT_CLIENT_ID` et `ROBOT_CLE` servent donc de nouveau : ne pas les supprimer.
- 2026-12-08, Fx. Le catalogue annoncait la version de `main` des la fusion, alors que l'installeur de la page `dernier` etait encore l'ancien (compilation en cours, 10 a 20 min). Le Software Center installait l'ancienne version et affichait "Version posee : 0.7.0, attendue : 0.8.0". Corrige : le catalogue n'annonce une version qu'une fois sa Release `<dossier>-v<version>` creee (`droz.py version_sortie`), et `sortie.yml` pose l'installeur sur `dernier` avant de creer la Release.
- 2026-12-09, zomban. Instrument qui sort du MIDI : `midi.addEvents(...)` dans le tampon de l'hote alloue quand il grossit (alerte "temps reel" de l'outil). Solution : remplir un tampon reserve a soi puis `midi.swapWith(sortie)`, avec un second tampon reserve pris au premier bloc (voir `drum-sequencer`, `livrer`). Autre piege : decider si une note tombe dans le bloc sur l'echantillon arrondi, pas sur la position en ppq, sinon blocs de 64 et 512 different d'un echantillon.
- 2026-12-22, zomban (Claude), verifie. Une animation dont l'angle vient de `juce::Time::getMillisecondCounterHiRes()` (temps depuis le demarrage du PC) devient un float immense apres quelques jours. `juce::Path::addCentredArc` avance par pas de 0,05 rad : a partir d'environ 1e6, `angle + 0.05f == angle`, la boucle ne finit jamais et le chemin epuise la memoire (Biocycles 0.14.x : processeur a 100 %, plantage dans `Path::lineTo` sous Bitwig, invisible en CI sur des machines neuves). Ramener un temps d'animation dans une petite plage (`std::fmod (t, 3600.0)`) et un angle dans un tour (fmod en double) avant de le passer en float.
- 2026-12-22 (zomban) : `__builtin_popcount` et les autres `__builtin_*` de GCC/Clang n'existent pas sous MSVC : la compilation Windows casse. Utiliser `std::popcount` (`<bit>`, C++20).
- 2026-12-23, Fx, verifie le 2026-12-02 sur Compost. `strtod`, et tout lecteur JSON qui s'en sert (celui de choc), suit la langue du programme hote. En francais, "0.50" est refuse, donc un plugin peut marcher chez l'un et pas chez l'autre. Parade : passer en langue "C" pour les nombres pendant la lecture, sur le fil qui lit, puis remettre l'ancienne (`LocaleC` dans `plugins/cosmogony/src/LienCompost.cpp`). Tester avec une langue francaise.
- 2026-12-23, Fx, verifie. Deux sessions sur le meme plugin ont ouvert deux PR avec la meme version (Compost 0.1.43, 2026-12-08) : la sortie ne contenait que la premiere fusionnee. Il a fallu une 0.1.44 pour publier les deux. Parade : relire la `version` de `main` juste avant la PR.
- 2026-12-23, Fx, verifie. Depuis une session distante, `gh pr create` peut echouer alors que `gh api repos/droz-lab/plugins/pulls -f title=... -f head=... -f base=main -F body=@fichier` passe. Autre piege : une branche poussee depuis un clone partiel (`--depth`) est arrivee sans lien avec `main`. Faire `git fetch --unshallow origin main` avant de fusionner ou de rebaser, et verifier le parent du commit apres le push.
- 2026-12-23, Fx, verifie. Pour savoir quelle version d'un plugin est installee sous Windows, regarder le fichier dans `<Nom>.vst3\Contents\x86_64-win\`, pas la date du dossier `.vst3` : elle peut rester ancienne apres une mise a jour.
- 2026-12-27, zomban (Claude), verifie. `Slider::setSkewFactorFromMidPoint (milieu)` avec un milieu pose sur le maximum donne une courbe infinie ; `NormalisableRange` ne borne pas le resultat, l'angle du potard devient infini, `addCentredArc` ajoute des points jusqu'a remplir la memoire et l'hote tombe (Droz Drum Machine 0.1 a 0.7.0, Bitwig et Live). Le defaut ne se voit pas tant que la valeur est au maximum. Parade : milieu strictement entre les deux bouts. `droz::ui` borne maintenant la position. Lire un rapport Windows : le "fault offset" se retrouve dans le `.vst3` publie, les registres dans le `.dmp` d'Ableton.
