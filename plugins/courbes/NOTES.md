# Droz Biocycles (ex Droz Courbes)

Responsable : Zomban (Bitwig, doit aussi marcher dans Ableton ; Windows seulement sauf demande).

## But

(v0.5 : Courbes héberge le synthé et ses effets et pilote directement leurs réglages, voir plus bas.)

Generateur de courbes synchronisees au tempo, rangees par familles (comme les familles de formes
de ShaperBox, mais avec notre propre look), envoyees en MIDI CC pour moduler n'importe quel parametre
de Bitwig ou d'un autre plugin. Un bouton "Generer" invente de nouvelles formes dans une famille.

## Etat

- 27/12, 0.18.1 (relecture de solidite, aucune nouveaute) : un plugin a sorties separees (Droz Drum Machine : 18 canaux) charge
  dans la chaine ecrivait au-dela du tampon de travail (16) et pouvait faire planter l'hote. Il est charge avec sa sortie
  principale seule ; s'il depasse encore, il est refuse avec un message. Essai : `DROZ_VST3_SORTIES=<.vst3>` sur `tests/fx.cpp`.
- 26/12, 0.18.0 (Zomban) : tablette, notes propres 100 / 101 = ensemble précédent / suivant (usine puis les miens), étiquette 8 = son nom. Même code dans Biocycles FX.
- 25/12, 0.16.0 (Zomban) : pilotable depuis TouchOSC par Cosmogony 0.11 (`droz/telecommande.h`). Étiquettes 0 à 7 = ce que pilote chaque courbe. `memoireCommandee` est atomique : la note et la tablette l'écrivent.
- v0.1.0 (2026-11-27) : premiere version.
  - Courbe editable : points, segments "courbe" (tension), "en S" et "marche" ; jusqu'a 64 points.
  - 8 familles x 8 formes : Rampes, Ondes, Pompes, Marches, Rebonds, Portes, Hasard, Enveloppes.
    "Generer" tire 3 variations + une graine au hasard dans la famille.
  - Sortie : un CC (numero 0-127, canal 1-16, defaut CC 20 canal 1), plage min/max, lissage.
    Reevalue tous les 32 echantillons, envoye seulement quand la valeur change.
  - Synchro : position du DAW quand il joue ; horloge interne au meme tempo quand il est arrete.
  - "Ecoute" : son test 220 Hz dont le volume suit la courbe (0 par defaut = muet).
  - Verifie : tests communs 9/9, pluginval niveau 5 (Linux), verification CC a part
    (calage tempo, plage, canal, transport arrete, etat).
  - Pas encore ecoute / teste dans un DAW.

- 2026-11-27 (suite) : retours de Zomban.
  - Slider "Longueur" (1/32 a 16 mesures) + bouton "Ternaire" pour inclure ou non les T.
  - Grille 1/4 a 1/32 + bouton "Ternaire" + "Aimant" (Maj = inverse).
  - Decalage, Minimum, Maximum, Lissage en sliders. "Ecoute" en On/Off.
  - 16 familles (dont Gates, Gates euclidiens, Gates nuances, Hasard lisse / brutal / nerveux,
    Derive, Harmoniques, Pulsations, Arpeges), 4 reglages par famille qui refont la forme en direct,
    "Relancer" (nouveau tirage) et "Generer" (tout au hasard).
  - Evolution : a chaque cycle (ou tous les N), tirage Garder / Revenir / Varier / Changer, avec
    Intensite et chances par famille. Tirage seme par la position : meme endroit = meme suite.
    Lecture relancee ailleurs : repart de la courbe de base.
  - Verifie : tests communs 9/9, pluginval 5, test a part (ternaire, evolution, etat).
  - Identite visuelle "Zomban" : rien trouve d'exploitable en ligne (SoundCloud djzomban inaccessible
    d'ici). En attente d'images / couleurs de Zomban.

- v0.2.0 (2026-11-27) : retours de Zomban.
  - 8 onglets (couleur + insecte dessine), chacun sa courbe, son CC (20 a 27 par defaut), Actif on/off.
    Parametres "o1_..." a "o8_..." (pas de reprise des reglages v0.1 : Zomban s'en fiche).
  - Affichage "Toutes les courbes" : onglets allumes superposes, points selectionnables sur plusieurs courbes.
  - Selection multiple facon Ableton : cadre, deplacer, poignees pour etirer, Suppr, Ctrl+A.
  - Annuler / Retablir (tous les onglets), Inverser, Retourner, x2, /2, Copier / Coller, Mes courbes
    (fichier mes-courbes.xml dans le dossier de donnees utilisateur), Swing, Depart Tempo / Note.
  - Evolution : prochaine courbe tiree a l'avance et affichee ; rythme "chaque iteration" ou
    "toutes les N mesures" (toutes les courbes ensemble) ; styles Stable / Evolutif / Chaotique ;
    vraies chances en % ; familles par groupes (Tout / Rien / seule) ; onglets lies (reglages communs,
    tirage commun par mesure + Coherence) ou propres ; "Nouvelle suite" / suite precedente.
  - Verifie : tests communs 9/9, pluginval 5, test a part (8 CC, ternaire, N mesures synchro,
    prochaine = jouee, depart Note, etat, transformations).

- v0.3.0 (2026-11-27) : retours de Zomban sur la v0.2.0.
  - Evolution revue : la courbe qui evolue remplace la courbe affichee (et se modifie) ; l'evolution
    repart de la courbe modifiee. Seed = point de depart (relecture = repart de la seed) ; "Revenir a la
    seed", "Garder comme seed", seeds stockees dans le projet. Evolution eteinte : la seed suit la courbe.
  - Multi-solo des familles (S) a la place de "seule" + "Aucun solo". Tirage toutes les 1/4, 1/2, 1... 32 mesures.
  - Mode Crayon (trace simplifie par Douglas-Peucker, tolerance montee si > 128 points).
  - Insectes qui suivent la lecture sur leur courbe (bouton Insectes), panneau Evolution masquable,
    Visible par onglet (allumer un onglet le rend visible), fleches Annuler / Retablir.
  - Retourner reecrit (segments vraiment joues a l'envers, marches comprises) ; Relancer seulement Hasard / Gates.
  - Longueur : 2 mesures par defaut, jusqu'a 32 mesures.
  - Verifie : tests communs 9/9, pluginval 5, test a part (seed, solo, 1/4 de mesure, retourner sur les 128 formes).

- v0.4.0 (2026-11-27) : evolution reparee et testee a fond.
  - Bug v0.3 : a chaque retour de boucle du DAW, l'evolution repartait de la seed (courbe figee si la
    boucle est plus courte que la courbe). Maintenant : boucles et sauts = nouvelles iterations, plus de
    retour a la seed sauf option "Seed a chaque lecture" (eteinte par defaut). N mesures verifie en continu
    (aussi au milieu d'une courbe longue). Variante identique a la courbe en cours : on retire.
  - DAW a l'arret : rien ne joue (ni CC ni evolution), la prochaine courbe s'affiche quand meme.
  - Fondu entre courbes (defaut 50 % d'un cycle), Cadenas par onglet, Historique des 8 dernieres courbes.
  - Onglets : V / S / M (visible, solo, mute) dans chaque onglet, Dé-mute / Dé-solo, mini-barre de valeur ;
    "Actif" supprime (Mute le remplace). Full random = familles a chances egales. Ternaire eteint par defaut.
  - Logo DROZ COURBES (O en planete, etoiles, insecte sur une vague).
  - Tests : tests/evolution.cpp, 664 verifications (216 scenarios transport x rythme x longueur + arret,
    determinisme, seed, modification, fondu, onglets lies, multi-solo, mute/solo, depart note).

- 2026-11-30 : `FICHE.md` ecrite apres coup par Fx a partir du code et de ces notes. Suppositions a valider par Zomban en bas de la fiche. La branche a beaucoup de retard sur `main` et modifie des fichiers communs (workflows, cmake pour la sortie MIDI) : a remettre a jour avant de fusionner, conflits a prevoir dans `.github/workflows/`.

- v0.5.0 (2026-12-07) : "V1" pour Zomban, inspirée de Stride.
  - Décisions de Zomban : Courbes devient un hôte (comme Stride) et la sortie CC devient une option par courbe ;
    instrument seul (les effets se chargent dans la chaîne) ; 1 courbe au départ, + jusqu'à 8 ; nouvelles familles
    et outils inspirés de Stride ; l'évolution reste dans sa famille (bouton « Autre famille ») ; générations plus
    longues, grand visuel où la génération en cours se dessine, nombre de générations visibles réglable ; une couleur
    par courbe au plus près de la charte ; sortie en 0.5.0, 1.0.0 après essais dans Bitwig et Ableton.
  - Chaîne : 4 emplacements VST3 (1 instrument + 3 effets), `src/Hote.*`. Fenêtre de chaque plugin à part.
    Traitée par tranches de 64 échantillons ; chaque réglage mappé reçoit la valeur de sa courbe au début de la tranche.
  - Map : un début de geste sur un réglage d'un plugin chargé (beginEdit VST3) est noté par l'hôte, l'interface le
    donne à une courbe (`PluginProcessor::mapper`) : la courbe affichée si elle est libre, sinon la première libre,
    sinon une nouvelle. Une courbe = un réglage.
  - Familles 17 à 21 : Organique, Saccades, Échantillonné, Glissés acides, Glitch. Poids "poids_16" à "poids_20"
    ajoutés (inutilisés tant que l'évolution ne change plus de famille).
  - Nouveaux paramètres en fin de liste : `o1_sortie_cc` à `o8_sortie_cc`. Défauts changés pour les nouvelles
    instances : mute Non, rythme « toutes les N mesures », 4 mesures, intensité 25 %.
  - État v4 : chaîne (description + état de chaque plugin), cibles, nombre de courbes, générations visibles.
    Projet v0.4 : les courbes jouées restent ouvertes, Sortie CC allumée (il sonne pareil).
  - Interface passée à la charte Droz : en-tête et pied communs, `droz::ui::LookAndFeel`, plus d'insectes ni de logo
    propre ; couleurs de pistes `droz::ui::colours::track` (PR commune #186).
  - Vérifié : tests communs (une alerte temps réel déjà présente en 0.4 : la sortie CC fait grandir le MidiBuffer de
    l'outil de test), pluginval 5 et 10 (Linux), `tests/evolution.cpp` 684 vérifications dont l'hébergement du plugin
    modèle compilé (`DROZ_VST3_ESSAI=<chemin .vst3>`). `tests/apercu.cpp` : capture de démonstration.
  - Pas encore essayé dans un DAW : à faire par Zomban (Bitwig puis Ableton, Windows).

- v0.6.0 (2026-12-07) : mémoire et rôles. Choix de Zomban sur la proposition « évolution intelligente »
  (Claude Doc) : mémoire et rôles d'abord, écosystèmes (Lotka-Volterra, ronde, synchronisation...) en 0.7.
  - `src/Memoire.h` (C++ pur, sans allocation) : mutation douce par champ de cosinus (`muter`, le Grain choisit les
    harmoniques), `melanger` (points des deux courbes, valeurs mélangées), rôles (`appliquerRole`), mémoire des 32
    dernières générations, `souvenir` pour « Revenir ».
  - « Varier » sur une courbe dessinée ou retouchée (elle n'est plus ce que sa famille donne) la déforme en gardant
    ses points au lieu de tirer une courbe de sa famille. « Revenir » rejoue un motif épinglé, une ancienne
    génération ou la seed.
  - Rôles : Libre, Unisson, Suiveuse, Réponse, Contraire, Canon, Écho ; une référence par courbe (Précédente ou
    Courbe 1 à 8), Couplage 0 à 100 %. Le grand visuel marque la courbe écoutée et l'écrit dans sa couleur.
  - Motifs épinglés (4 au plus) gardés dans l'état (enfants "EPINGLE", version_etat 5) ; la mémoire des 32
    générations ne l'est pas (elle se refait en jouant). « Oublier » vide les deux.
  - Glisser un `.vst3` ou un `.vstpreset` sur la fenêtre : le plugin se charge dans le premier emplacement libre ;
    un preset est appliqué au plugin déjà chargé qui le reconnaît, sinon son plugin est cherché dans les dossiers
    VST3 habituels (identifiant lu dans l'en-tête du preset, même hachage que JUCE). Glisser un plugin déjà ouvert
    dans le DAW est impossible en VST3. Pas vérifié : quels DAW savent enregistrer un `.vstpreset`.
  - Nouveaux paramètres en fin de liste : `oN_role`, `oN_reference`, `oN_couplage`, `oN_grain`.
  - Vérifié : tests communs (même alerte temps réel qu'en 0.5), pluginval 5 et 10 (Linux), `tests/evolution.cpp`
    698 vérifications (dont dessin qui varie, épingle, rôle Contraire, preset réel du plugin modèle).

- v0.7.0 (2026-12-08) : demandes de Zomban (tilt, parties, fin seule, famille, ALL, undo, ensembles, Bitwig).
  - Changements de famille « surprise » en 0.6 : l'évolution ne changeait jamais de famille, mais « Revenir » pouvait
    rejouer un souvenir ou un motif d'avant « Autre famille », un rôle à fort couplage copiait une courbe d'une autre
    famille, et une courbe mélangée par un rôle était vue comme « dessinée » puis dérivait. Corrigé : souvenirs et
    motifs marqués de leur famille (`Souvenir`), mémoire vidée quand la famille change, drapeau « dessinée » explicite.
    Seuls « Autre famille » et la liste des familles changent de famille.
  - Tilt (`oN_tilt`, lissé) : appliqué à la valeur de la courbe avant Minimum / Maximum ; 0 et 1 restent en place.
  - Varier (`oN_zone`) : `varierSurLaFin` garde exactement le début de la seed (segments coupés recalculés : une
    tension coupée = tension x fraction gardée, un « S » échantillonné) et ne garde que la fin de la courbe tirée.
  - Parties A à D (`partie`, automatisable) : instantané des courbes jouées ; appliqué par le fil audio au bloc
    suivant (copie sous TryLock), l'interface suit (courbe et seed de chaque courbe). Gardées dans l'état (enfants
    "PARTIE", version_etat 6). Boutons A B C D : vide = enregistrer, pleine = y aller, clic droit = menu.
  - ALL MUTE / ALL SOLO / ALL ÉVOL remplacent Dé-mute / Dé-solo : barrés quand ce n'est pas le cas partout. Le
    bouton du panneau s'appelle « Panneau » (il ne fait qu'afficher les réglages d'évolution).
  - Annuler / Rétablir déplacés dans le processeur : instantané de l'« ensemble » (état sans chaîne ni fenêtre)
    toutes les 0,4 s quand quelque chose a changé, jamais pendant un geste à la souris ; 60 pas ; survit à la
    fermeture de la fenêtre. Une courbe identique n'est pas rechargée en annulant (son évolution continue).
  - Ensembles : 7 points de départ Droz (construits en code) + fichiers `.courbes` (XML de l'état sans chaîne) dans
    `Droz/Droz Courbes/Ensembles`. Charger garde la chaîne, les cibles, la Sortie CC, le numéro et le canal de CC.
  - Ordre corrigé dans processBlock : la seed est lue avant la courbe (sinon la première génération après un
    changement des deux partait de l'ancienne seed).
  - Appareils natifs de Bitwig (Tool...) : impossible directement depuis un VST3. Chemin : Sortie CC + modulateur
    « MIDI » de Bitwig sur l'appareil (son apprentissage accepte un CC venant d'un autre plugin). Pas vérifié en vrai.

- v0.7.1 (2026-12-08) : Zomban ne trouvait pas tous ses VST3 (ceux de Droz Lab notamment) dans Courbes.
  Courbes ne fouillait que les dossiers VST3 par défaut de JUCE ; le Software Center peut installer ailleurs.
  Ajouté : dossier du Software Center (DrozSoftwareCenter.settings, clé dossierVst3, et registre
  HKLM\Software\DrozLab\DossierVST3), dossiers ajoutés à la main (Droz/DrozCourbes.settings, clé dossiers_vst3),
  « Chercher à nouveau ». Le binaire rangé dans un paquet n'est plus compté comme un plugin de plus.

- v0.8.0 (2026-12-08) : retours de Zomban sur la 0.7 et choix 1A 2B 3A 4A (la 0.7.1 n'a pas été publiée seule).
  - Éditeur : un 2e trait clair montre ce qui sort vraiment (décalage, tilt, min / max en pointillés, lissage à un pôle
    calculé sur le cycle au tempo courant). La courbe dessinée reste éditable dessous.
  - Annuler / Rétablir montés dans la barre du haut (ils valent pour tout Courbes).
  - Bouton « ? » sur Mémoire et rôle (bulle d'explication) ; infobulles de Couplage et Grain détaillées.
  - Modes d'évolution (9) à la place de Stable / Évolutif / Chaotique : chances + rôles + couplage + grain + zone pour
    toutes les courbes ouvertes, évolution allumée, Changer à 0. `modeEvolution` gardé dans l'état (et les ensembles).
  - Écosystèmes (`src/Ecosysteme.h`) : Proie-prédateur (orbite de Lotka-Volterra intégrée une fois en RK4 et tabulée,
    paires proie / prédatrice décalées de 0,37 tour), Ronde (la tête tourne entre les courbes ouvertes, plateau puis
    passage rapide), Synchronisation (décalage de lecture qui se resserre à l'unisson à mi-tour puis s'ouvre).
    Position en tours = temps musical / (durée de génération de la courbe 1 x Cycle) : déterministe et juste après un saut.
    Nouveaux paramètres en fin de liste : `eco_type`, `eco_cycle`, `eco_vie`. Lissés (80 ms).
  - Fenêtre redimensionnable d'un bloc : mise en page faite pour au moins 1400 x 1000, puis échelle (`zoom`) sur chaque
    enfant (sauf le coin de redimensionnement et la fenêtre d'infobulles) et sur le dessin du fond. 60 % à 200 %.


- v0.9.0 (2026-12-08) : la "V1" de Zomban (retours sur la 0.8, faits d'un coup) et nouveau nom **Droz Biocycles**.
  - Nom : "Droz Biocycles" dans plugin.json et l'en-tete. Code Dro1, cible DrozCourbes et dossier `plugins/courbes`
    inchanges : les projets rouvrent tels quels. Risque : l'ancien "Droz Courbes.vst3" reste installe a cote (meme
    identifiant) : le supprimer. L'hote ignore aussi "Biocycles" dans sa liste (pas de Biocycles dans Biocycles).
  - Ecosystemes : Nuee, Chaos doux (table de Lorenz precalculee), Ressort, Contagion, Tension ; fiche detaillee pour
    chacun (bouton "?", noms des chercheurs) ; n'agissent que sur les courbes avec E ; Cycle de 1 a 64 generations ;
    Densite (`eco_densite`, paliers quand une courbe se retire).
  - Evolution "Chaque iteration" par defaut (demande Zomban) ; mode Chaotique : garder 0 %.
  - Export MIDI hors temps reel (copie du processeur + AudioPlayHead maison, 960 ticks / noire), bouton a glisser ;
    "Sorties automatisables" ecrit `sortie_1..8` (setValueNotifyingHost depuis le fil audio, seulement en lecture
    et si la valeur bouge de plus de 1/512).
  - Interface (maquette "Interface V1", une colonne, plus de panneau a droite) : 5 tiroirs en bas, un ouvert a la fois (bit masque `tiroirs` garde avec le projet, pas dans les ensembles ; Parties A-D et ALL MUTE/SOLO/EVOL dans le 5e), Map orange qui clignote,
    double-clic sur un emplacement = fenetre du plugin, E et famille sur chaque onglet, nombre de pas (gates, arpeges,
    sequences), plus de bouton "Toutes les courbes", specimens (8 insectes horizontaux) sur le grand visuel, trait
    plus epais quand l'energie monte. Cle a molette (9 reglages du poste, Preferences.h, fichier
    "Droz/DrozCourbes.settings") et tuto de premier lancement (Panneaux.h).
  - Verifie : tests/evolution 720/720, ctest, pluginval 10 (sans tests d'interface), captures. Pas encore dans un DAW.
  - Pourquoi 0.9 et pas 1.0 : 1.0.0 = palier pro (liste de docs/METHODE.md + essais Bitwig/Ableton par Zomban).

- v0.9.1 (2026-12-08) : retouches de Zomban sur la 0.9. Parties A-D + ALL en haut (plus de tiroir Parties),
  3 tiroirs (Forme, Evolution, Memoire), Sortie CC dans une carte (icone prise MIDI en bas a droite, bit `sortie`
  independant des autres tiroirs), outils d'edition toujours visibles pres du Crayon, macros de la famille dans
  leur cadre (couleur de la courbe, "MACROS · famille") a part des reglages generaux, tiroir Evolution agrandi,
  schemas animes (EmblemeEco dans Panneaux.h) pour l'ecosysteme, Cycle, Vie, Densite. 40 ensembles de depart en
  5 groupes (table `ensemblesDepart()`, les 7 premiers gardent leurs numeros de la 0.7).
  Puis (retours du soir) : macros dans la ligne des familles, bouton Fleche/Crayon dessine, ALL MUTE/SOLO/EVOL
  pleins quand tout est allume, tiroirs animes (BoutonTiroir), panneau "Fiches" des 8 ecosystemes.
  Retirer un mapping (demande Zomban 2026-12-11) : clic droit sur l'onglet (menu Retirer le mapping / Ouvrir le
  plugin vise) ou bouton dans la carte Sortie CC ; appelle `oublierCible(t)`.
  Tiroir "Memoire · Role" renomme "Heritage" (choix Zomban 2026-12-11).
  Biocycles FX (2026-12-11) : les sources servent aussi a plugins/biocycles-fx (BIOCYCLES_FX=1, `Variante.h`) :
  entree audio, la chaine traite le son de la piste (`Hote::Session::traiter (..., effet)`), sans chaine il passe tel quel.
  Test : tests/fx.cpp. Toute correction ici vaut pour les deux plugins.
  Plantage signale (Tension, cycle 1, Pigments / Acid V, Bitwig) : non reproduit ici (ASan + UBSan, 8 ecosystemes,
  cycle 1). Garde-fous : ecosysteme sans NaN, valeur envoyee au plugin heberge finie, bornee, et seulement si elle
  change (moins d'appels setValue). A confirmer par Zomban.
- v0.10.0 (2026-12-11) : suit Cosmogony par Boson (ligne « Cosmogony » de la carte Sortie : énergie générale ou d'un bus, course des courbes x0,2 à x1,8, drop compris). Sans Cosmogony, rien ne change. Publiée sur le go de Zomban.

- 21/12 : 0.14.2 (Biocycles + FX) : Zomban signale que dans Bitwig (Windows), Orbiter 0.5.1 + Biocycles 0.14.1 sur la
  meme piste = aucune des deux fenetres ne s'ouvre, puis les plugins Droz plantent (chacun seul : OK). Pas reproduit
  sous Linux ni sous Windows dans un hote d'essai qui charge les deux (lien trouve, fenetres ouvertes). En attendant :
  « Suivre Orbiter » eteint par defaut (nouvelle cle `suit_orbiter_2`, l'ancienne est ignoree) et journal du lien
  dans Documents/Droz/Journal/lien.txt (liaison, ouverture de la fenetre).

- 21/12 : 0.14.3 (Biocycles + FX) : cause trouvee grace a l'Observateur d'evenements de Zomban : Biocycles SEUL
  plante dans Bitwig (BitwigPluginHost, 0xc0000005 dans juce::Path::lineTo, memoire epuisee). Le grand visuel trace
  en pointilles (createDashedStroke) : un chemin aux coordonnees non finies ou immenses fabrique des tirets sans fin.
  Gardes : temps non fini = rien dessine, points non finis sautes, pointilles seulement sur un chemin sain, apercu borne
  a 4000 points, 12000 points au plus par courbe, horloge commune remise a 0 si elle devient non finie. Le lien avec
  Orbiter n'etait pas en cause (il reste eteint par defaut depuis la 0.14.2).

- 22/12 : la 0.14.3 plante encore chez Zomban, meme decalage (0x144285, juce::Path::lineTo, code 0xc000041d). Un
  Biocycles NEUF (et un Biocycles FX) plante dans un projet vide, sans ouvrir ni jouer, processeur a 100 % : la cause
  n'est donc ni l'etat d'un projet ni le grand visuel seul. La CI Windows (tests, pluginval) passe. 0.14.4 = journal de
  diagnostic (src/Diagnostic.cpp, Windows seulement) : a un plantage dans le module, et quand le fil de l'interface ne
  bat plus depuis 4 s, la pile (module + decalage) va dans Documents/Droz/Journal/plantage.txt. Les decalages se lisent
  en desassemblant le .vst3 de la release courbes-v0.14.4 (objdump), cf. memoire du projet.
- 22/12 : CAUSE TROUVEE grace au journal de la 0.14.4 (interface bloquee, pile -> juce::Path::addCentredArc appele
  par l'embleme Cycle). L'angle de l'embleme valait t x vitesse x 2 pi avec t = secondes depuis le demarrage du PC
  (getMillisecondCounterHiRes). Apres quelques jours sans redemarrer, cet angle en float est si grand qu'y ajouter le pas
  de 0,05 d'addCentredArc ne le change plus : boucle sans fin, processeur a 100 %, chemin qui epuise la memoire. La CI
  (machines neuves) ne pouvait pas le voir. 0.14.5 : angle ramene dans un tour (fmod en double), temps d'animation
  modulo une heure partout. Le journal (Diagnostic.cpp) reste en place : a retirer quand Zomban confirme.

## A faire / idees

- Essayer dans Bitwig et Ableton : chargement d'un synthé, Map, fenêtres, réouverture du projet.
- Courbe qui pilote plusieurs réglages (aujourd'hui une courbe = un réglage).

- Tester dans Bitwig et Ableton le routage du CC (voir "Utilisation" ci-dessous) et noter ce qui marche.
- CC 14 bits pour les parametres qui demandent de la finesse.
- Affichage multicourbe : les courbes de longueurs differentes sont dessinees chacune sur sa propre longueur (a revoir si genant).

## Utilisation (a confirmer en vrai)

- Bitwig : sur une piste instrument, ou en Note FX avant l'instrument vise. Le CC sort dans la chaine ;
  un modulateur "MIDI" (CC 20) sur l'appareil suivant le mappe sur n'importe quel parametre.
- Ableton : sur une piste MIDI. Une autre piste choisit "MIDI From : <piste> / Courbes" ;
  le plugin vise doit savoir apprendre un CC (MIDI learn). Mapper un parametre Ableton natif
  demande Max for Live.

## Decisions et lecons

- Parametres abandonnes (ne jamais reutiliser) : "vitesse", "ecoute", et les identifiants v0.1 sans prefixe d'onglet.
- Interrupteurs en AudioParameterChoice Non/Oui, pas AudioParameterBool (voir PIEGES).
- Evolution calculee dans le fil audio : generer() et trier() sont sans allocation (tri par insertion).

- 2026-11-27 : nom "Courbes" (plus "Droz Courbes"). Fichiers a telecharger au nom du plugin
  (Courbes-Windows), pas de zip dans un zip, Windows seulement sauf demande de Zomban.

- Type "instrument" (pas effet) : Ableton ne laisse router la sortie MIDI que des instruments.
- Sortie MIDI : JUCE la decide a la compilation (JucePlugin_ProducesMidiOutput). Ajout commun
  `"midi_sortie": true` dans plugin.json (PR `commun:` separee, branche zomban/commun-midi-sortie).
- Courbe partagee interface -> audio : copie fixe sous SpinLock, le fil audio fait un TryLock et garde
  l'ancienne si le verrou est pris (regle commune).
- Courbe gardee dans l'etat (enfant "COURBE", points en texte) ; un etat sans courbe garde la courbe courante.

- 11/12/2026 (PR commun: droz_live) : le moteur de courbes (Courbe.h, Ecosysteme.h) part dans
  `libs/droz_live/include/droz/courbes/` (namespace `droz::courbes`) pour que tous les plugins Droz l'embarquent.
  `src/Courbe.h` et `src/Ecosysteme.h` ne font plus que l'inclure (alias `courbes = droz::courbes`) : aucun changement de son.
- v0.9.2 (2026-12-11) : retours Zomban apres la 0.9.1. La carte Sortie CC ne s'ouvre plus toute seule (ni avec Map, ni a
  la relecture du projet). Changer d'ensemble garde le nombre de courbes ouvertes (les courbes en plus reprennent celles
  de l'ensemble, membre suivant de la famille). Points « i » comme dans Drum Sequencer (chaine, ecosysteme, generations,
  famille, editeur, tiroir ouvert, carte Sortie). Tiroir "Heritage" -> "Legacy". Courbe 1 un peu plus ambre que
  l'orange general. Program Change : 128 programmes (1-40 ensembles Droz, 41-128 Mes ensembles), par MIDI ou par le
  DAW ; le meme programme redonne par le DAW (relecture de projet) ne recharge rien ; le PC n'est pas transmis a la chaine.
- 2026-12-11 (Cosmogony) : branche zomban/courbes-boson (PR commun #234 fusionnée). Ligne « Cosmogony » dans la carte Sortie : l'énergie générale ou d'un bus (Boson) multiplie la course de toutes les courbes (0,2 à 1,8, lissé 80 ms, rampe sur le bloc). Mesuré (tests/cosmogony.cpp) : moyenne 0,52 à 50 %, 0,75 à 100 %, 0,10 à 0 %. Version non montée : sortie groupée avec Cosmogony V1. Attention : tests/CMakeLists.txt ne se configure plus (DrozPlugin.cmake prend tools/outil depuis CMAKE_SOURCE_DIR) ; essai fait en ajoutant la cible au build principal. Alerte temps réel « 4 allocations » déjà là avant ce changement. Le drop de Cosmogony passe déjà par son énergie (montée qui pousse, respiration qui creuse, impact) : rien de plus à faire pour la V1. Reste : partie -> ensemble, snapshot -> ensemble.

## 2026-12-12 : voyant Boson et presence
- Voyant `droz::ui::VoyantBoson` (orbites liees, idee de Zomban) dans l'en-tete ; presence Boson envoyee chaque seconde depuis processBlock (sans allocation). Depend de la PR commune 243. Version pas encore montee (sortie avec Cosmogony).
- 0.11.0 (2026-12-12, demande Zomban « les 16 memoires pour sync avec la Galaxie ») : parties A-D -> 16 memoires par
  Galaxie (16 Galaxies, comme Cosmogony / Drum Sequencer). Reglage `memoire` (nouveau) ; `partie` garde pour les anciens
  projets (= memoires 1-4, Galaxie 1). Toutes les memoires (256) cote interface ; le fil audio n'a que les 16 de la
  Galaxie partagee. Boson : snapshotArme -> la Galaxie est preparee (minuteur), snapshotTombe -> la case bascule a
  positionNoires (deja passee : tout de suite ; Galaxie pas prete 4 noires apres : oubliee) ; snapshotGarde
  -> enregistrerDans (g, c). Curseur Boson parti de la tete a l'ouverture (pas de vieilles commandes rejouees).
  « Suivre les snapshots de Cosmogony » : clic droit sur une memoire, garde dans le projet. Tests : evolution.cpp (737).
  Biocycles FX monte aussi en 0.11.0 (memes sources).
- v0.12.0 (2026-12-12) : branché sur le looper de Cosmogony (droz::boson::Mappeur, PR commun 248) : gestes de la main envoyés, prises rejouées comme une automation, identifiant `instance_mappage` (hexa) gardé dans l'état du projet (pas dans les ensembles). 253 réglages : la limite commune est passée de 192 à 512 pour tout annoncer. Pas d'arc propre : arcPhase/styleGeneral non utilisés.
  Potard par courbe (demande Zomban 18h) : Slider sur chaque carte, `tenirMain`/`bougerMain` sur « Sortie N » (geste -> Mappeur), relais = main tenue OU ligne Reglages de Cosmogony sur l'index de sortie_N (lu dans processBlock, sans verrou) ; v.sortie.setTarget prend alors la valeur de Sortie N, et Sortie N n'est plus ecrite par la courbe.

## 2026-12-18 : nom de piste pour Cosmogony
- updateTrackProperties pose le nom de la piste dans la zone Pistes (Qui ecoute de Cosmogony), libere a la destruction.
- Alerte temps reel des tests communs (4 allocations, reglages en mouvement) : deja presente sur main, pas liee.

## 2026-12-18 : 0.12.1, apercu en pointilles et courbe muette (retours Zomban)
- Apercu pas synchro : l'editeur calculait la phase depuis `tempsAffiche` (horloge interne, partie de 0 a la premiere lecture, qui ne suit pas les sauts ni les boucles) alors que l'audio lit `ppq / cycle`. Il oubliait aussi swing, tilt, ecosysteme (energie, decalage, densite), energie Cosmogony, et repetait la courbe en cours apres le prochain changement. Le processeur publie maintenant `positionAffichee` (position lue au debut du bloc, decalage compris ; a l'arret, celle du DAW), `decalageEcoAffiche`, `densiteAffichee`, `facteurCosmoAffiche` ; l'apercu bascule sur `prochaine` au cycle floor(pos)+cyclesAvant, avec le fondu.
- Courbe muette (choix Zomban : potard manuel) : avant, le potard d'une courbe muette suivait la courbe cachee et ne pilotait rien (module coupe), mais ecrivait Sortie N (hote : reprise en main, automation grisee ; Rec Cosmogony : prise qui boucle). Maintenant `mainMuette[t]` (pose par tenirMain pendant le mute, efface au de-mute) garde la sortie a la valeur de Sortie N et rouvre l'envoi (chaine, CC) ; `valeurTenue[t]` = derniere valeur envoyee, montree par le potard (`valeurPotard`) et point de depart de la prise (pas de saut). Sorties automatisables n'ecrit pas la sortie d'une courbe muette. Tests evolution.cpp : 745 (tests/CMakeLists.txt ne se configure toujours pas : cible ajoutee temporairement au build principal).

- 0.14.0 (2026-12-21) : lien avec l'Orbiter de la même piste (demande Zomban du 18/12, go du 20/12). Zone partagée
  Liens (libs/droz_live liens.h, PR commun) : `chercherOrbiter` (minuteur 10 Hz du processeur, fil de l'interface)
  retrouve l'Orbiter vivant dont le nom de piste est le nôtre (`Pistes::chercher`), signe dans sa case (Orbiter cache
  alors ses courbes) et publie le pointeur au fil audio (`lienOrbiter`). processBlock : énergie d'Orbiter à la place
  de Cosmogony, `cycleOrbiter` remplace « Évolution tous les N mesures » (processBlock, preparerProchaine,
  dureeGeneration), impact numéroté = repartirDeLaSeed de toutes les courbes au bloc qui contient l'impact. Case
  « Suivre Orbiter » (`suit_orbiter`, défaut oui). Test : tests/orbiter.cpp (cible ajoutée temporairement au build
  principal, comme les autres). Alerte « 4 allocations » des tests communs : toujours la même, déjà sur main.
- 0.13.0 (2026-12-18) : bibliothèque de presets commune (fiche « Architecture des presets Droz », docs/BIBLIOTHEQUE.md).
  Le bouton Ensembles ouvre le navigateur commun sur les Kits. Les 40 ensembles Droz sont des kits d'usine (lecture
  seule, ids b10c...), les ensembles de l'utilisateur des Kits Biocycles (Program Change 41-128, ordre alphabétique).
  Les fichiers .courbes et le menu Ensembles disparaissent (aucun ensemble enregistré chez Zomban : rien à convertir).
  Courbe et Faisceau au format neutre droz-courbe-1, Évolution = paramètres p_/intensite/evol_/poids_/eco_, chaîne = Hote::versArbre.

- 0.14.1 (2026-12-21, fil presets) : publierScenes() (minuteur, toutes les secondes) écrit les mémoires dans droz/scenes.h (PR commun #288) ; nom = nombre de courbes.
- 0.13.1 (2026-12-20, fil presets) : pré-écoute branchée (presets::preecoute, commun #273), sauf Sons (chaîne hébergée trop lourde à recharger).

- 0.15.0 (2026-12-24) : homogénéisation de la série du live (choix de Zomban : point lumineux, choix allumé façon Biocycles, mémoires façon DS
  en réduit, dessin annuler / rétablir d'Orbiter, PR commune #343). BoutonFleche, BoutonPartie, BoutonTiroir, PointInfo et BoutonIcone locaux
  remplacés par droz::ui (icones.h, controles.h, panneaux.h). « Générer » s'appelle « Varier », « Ensembles » « Bibliothèque », « Legacy »
  « Interactions ». Une seule page du bas ouverte à la fois (Alt + clic pour tout ouvrir retiré). Notes de commande : `commandeNote` (fil
  audio) relève, `demandesDuFilAudio` (minuteur) fait Varier et Garder. Diagnostic.cpp/.h retirés (le plantage est trouvé depuis la 0.14.5).
  tests/evolution.cpp : partie « fichiers d'ensembles » retirée (ces fonctions n'existent plus depuis la 0.13, le test ne compilait plus).
  Les 2 échecs de tests/orbiter.cpp (grille d'Orbiter, drop d'Orbiter) venaient du test, pas du plugin (25/12) : il n'allumait pas
  « Suivre Orbiter », éteint par défaut depuis la 0.14.2. Test corrigé, tout passe ; le code du plugin n'a pas changé.
- 0.17.0 (26/12) : courbes partagées avec l'Orbiter de la piste (PR commune « courbes_partagees.h »). chercherOrbiter
  cherche aussi quand `partageCourbes` est allumé ; `lienOrbiter` est posé dans les deux cas mais le fil audio ne le suit
  qu'avec Suivre Orbiter ; `orbiterLie` = lié ET suivi (voyant), `orbiterPartage` = lié pour les courbes.
  synchroniserCourbes (minuteur) : remplir = paramètres oN_ + getCourbe ; appliquer = ajouter/retirer des courbes,
  paramètres, setCourbe + setSeed (l'évolution repart de la courbe reprise). Le canal MIDI des courbes n'est pas partagé
  (Biocycles garde le sien). Test : tests/orbiter.cpp (hors CI ; tests/CMakeLists.txt ne se configure plus seul, le
  chemin tools/outil y manque : compiler orbiter.cpp contre DrozCourbes depuis un CMakeLists à la racine).

- 0.19.0 (02/01/2027, demandes Zomban) : courbes relatives au potard et courbes qui pilotent une autre courbe (calculs dans src/Relatif.h, sans
  JUCE ; règle accordée avec Droz Riff). `oN_min` / `oN_max` (absolus) remplacés par `oN_moins` / `oN_plus` (même place dans la liste), plus
  `oN_potard`, `oN_amount`, `oN_vers`, `oN_vers_reglage` en fin de liste. État v7 : ancien projet -> potard = ancien minimum, course d'un seul
  côté : même son, écosystème et Cosmogony compris. L'automation DAW d'anciens min / max est perdue (compatibilité cassable, Zomban 24/12).
  Le potard de la carte n'écrase plus la courbe (0.12) et ne la suit plus : la petite barre montre plage, potard et valeur.
  Hote::onPotard n'écoute que pendant un geste (un plugin peut renvoyer les valeurs qu'on lui pousse) ; prise gardée jusqu'au relâchement (plusieurs à la fois : pad XY), ou fenêtre fermée / plugin retiré.
  Relu par un second agent : prises, chargement à l'arrêt, fondu avec macro pilotée, liaisons gardées au changement d'ensemble.
  Limite : une courbe qui pilote sa courbe de référence (rôle Unisson, Suiveuse...) la suit avec une génération de retard.
  Fil audio : ordre de calcul par dépendances, écarts des sources par échantillon ; Swing, Lissage, Fondu, Couplage, Grain, Cohérence et
  macros lus au début du bloc. Limite : une macro pilotée refait la forme de la famille, sans le rôle ni la zone « Varier ».
  Limite : changer de preset dans le plugin chargé ne déplace pas le potard (aucun geste de la main).
  Corrigé au passage : l'aperçu en pointillés ne se dessinait plus (juce::Path::isEmpty reste vrai après un simple départ).
  Tests : tests/relatif.cpp (hors CI). tests/evolution.cpp demande `ulimit -s unlimited` (sessions sur la pile).
