# Compost : cadrage de l'editeur de partition

Cadrage seul, aucun code. Ecrit le 2026-12-02 par Claude (tache planifiee de la nuit, Fx absent). Il reprend et
remplace la section "Ecrire hors du DAW, et la partition" de `PALIER-1.md`, et la ligne "Apres le palier 2" de
`PALIER-2.md`. `DECISIONS.md` fait foi ; rien d'ici n'y entre tant que Fx n'a pas tranche. Une tension avec une
decision existante est nommee plus bas (section 1) et posee a Fx (question 5).

## 1. Intention

Demandes de Fx, conversation du 2026-12-01 (`DECISIONS.md` : "Composer hors du DAW, rendu de partition complet,
composition en notation : voulu, a cadrer" et "Rendu de partition en duplex integral, qui sert aussi d'editeur") :

- composer hors du DAW, dans un outil relie a Compost, avec un format d'ecriture a determiner ;
- un rendu de partition complet ;
- composer en notation : la partition en duplex integral, elle se lit et s'ecrit. "Et pilote le chef" est la
  reformulation de `PALIER-2.md` (section "Apres le palier 2"), pas un mot de Fx.

Pourquoi, d'apres Fx (memoire du projet DROZ LAB, 2026-12-01, et `PALIER-1.md`) : il est forme au solfege, prefere la
notation classique "sur tous les aspects" ; la notation contourne la limite du piano roll de JUCE et va vite pour qui
lit la musique.

Ce que le cadrage garde des decisions deja prises :

- `DECISIONS.md`, Produit : "Pas de mini-DAW ni d'editeur interne : le piano roll de Live suffit." Tension : la
  partition en duplex, voulue plus tard par Fx (section "Plugin 0.1"), est un editeur interne, et la premiere
  decision n'est pas barree. Lecture proposee par Claude, a confirmer (question 5) : pas de piano roll ni de
  sequenceur general dans Compost ; la partition montre et edite seulement ce que Compost compose (sections, cycle
  d'accords, voix, plus tard rythme et melodie), et le piano roll de Live reste l'outil des retouches libres.
- La recette reste le format d'echange unique : plugin, ligne de commande, serveur MCP et atelier hors DAW lisent et
  ecrivent le meme fichier (`PALIER-1.md`, `savoir/FORMAT.md`).
- Le moteur stocke les accords en degres : l'orthographe des notes se deduit de la tonalite (deja fait a l'export
  MusicXML, regle `export-orthographe`).
- Chiffrage tout classique, lu dans le mode ; armature modale pour les modes d'eglise (`DECISIONS.md`, Notation).

## 2. Le principe du duplex

La partition est une vue de la recette, pas un document a part. Tout geste sur la partition devient une action sur
la recette (fixer un accord dans une case, liberer une case, imposer une note a une voix, changer la mesure) ; le
chef recompose hors du fil audio, publie sa table, et la partition se redessine depuis cette table. Le moteur de
gravure ne porte donc jamais l'edition : il dessine, et chaque objet dessine porte l'adresse de ce qu'il represente
(section, case, voix). Consequence : on n'a pas besoin d'un moteur de gravure qui sache editer, seulement d'un moteur
qui sache dire "ce point de l'ecran, c'est la voix 2 de la case 5".

C'est aussi ce qui permet le duplex avec un fichier texte : la recette editee a la main dans un editeur de texte, ou
par Claude via MCP, se recharge et la partition suit ; un geste sur la partition reecrit la recette.

## 3. Ce que la recherche a trouve

Lu le 2026-12-02. Chaque fait a sa source ; ce qui n'a pas pu etre verifie est dit.

### 3.1 Moteurs de gravure

Verovio (la piste a verifier en premier) :

- Licence LGPL v3 : le README dit "available under the LGPL license (see COPYING and COPYING.LESSER)", PyPI donne
  `LGPL-3.0-only`. https://raw.githubusercontent.com/rism-digital/verovio/develop/README.md et
  https://pypi.org/project/verovio/ . Le fichier COPYING lui-meme n'a pas pu etre ouvert.
- Version 6.4.1 du 3 novembre 2026 (PyPI, meme lien). C++20, comme le depot (`CMakeLists.txt`). Dependances toutes
  incluses dans son depot (humlib, pugixml, MidiFile, miniz...). Polices SMuFL, Leipzig par defaut. (README)
- Lit MEI (natif), MusicXML et .mxl simple, Humdrum, PAE, ABC (sans n-olets ni voix multiples), CMME.
  https://book.verovio.org/toolkit-reference/input-formats.html
- Ecrit SVG, MEI, MIDI basique, PAE, Humdrum (seulement depuis MusicXML), timemap JSON.
  https://book.verovio.org/toolkit-reference/output-formats.html
- Rendu `renderToSVG(page)` en chaine, `redoLayout()` apres changement de taille. Edition par `edit(action JSON)`,
  que sa propre doc qualifie de "experimental code not to rely on".
  https://book.verovio.org/toolkit-reference/toolkit-methods.html
- Le SVG reprend l'arbre MEI : chaque element devient un `<g>` dont la classe est le nom de l'element et l'`id` celui
  du MEI (`<g class="chord" id="c1">`). C'est exactement l'adressage dont le duplex a besoin.
  https://book.verovio.org/interactive-notation/css-and-svg.html
- LGPL v3, article 4(d) : en liaison statique, fournir le code de l'application sous une forme qui permet de la
  relier a une version modifiee de la bibliotheque (fichiers objets) ; ou utiliser une bibliotheque partagee chargee a
  l'execution. https://spdx.org/licenses/LGPL-3.0.html . Lecture de Claude, pas d'un juriste : le depot etant public,
  le code de Compost est de toute facon disponible ; une bibliotheque partagee dans le bundle VST3 semble la voie la
  plus nette, mais son chargement depuis le bundle (chemin de recherche de l'hote sous Windows, Mac) n'est pas
  verifie : c'est un critere de l'etape 5.
- Aucune integration publiee dans JUCE trouvee ; un fil du forum JUCE (2015-2016) n'en rapporte aucune reussie, un
  autre (2020) cite un usage via Qt. https://forum.juce.com/t/music-score-rendering-library/15969 et
  https://forum.juce.com/t/music-score-reader-and-player-flutter-plugin-in-c-juce/38092
- Non verifie : taille de la bibliotheque compilee ; si son SVG (glyphes en `<use>`/`<defs>` ?) passe dans le lecteur
  SVG de JUCE, dont aucune liste des fonctions prises en charge n'a ete trouvee (une demande de liste reste sans
  reponse, 2024 : https://forum.juce.com/t/list-of-supported-svg-features/62803).

Les autres :

- Lomse : licence MIT, C++, lit et ecrit MusicXML et LDP, edition avec annuler et retablir, rendu en SVG texte ou dans
  un tampon bitmap fourni par l'application, polices SMuFL. https://github.com/lenmus/lomse et
  https://lenmus.github.io/lomse/page-introduction.html (doc 0.30.0 generee en octobre 2022). Activite recente et
  dependances non verifiees.
- Guido Engine : MPL-2.0, bibliotheque C avec interfaces C++ et WebAssembly, lit son format texte GMN.
  https://github.com/grame-cncm/guidolib et https://guido.grame.fr/api/overview/ . Import MusicXML non verifie.
- VexFlow : MIT, TypeScript, rendu Canvas ou SVG, sans format d'entree ni edition.
  https://app.unpkg.com/vexflow@5.0.0/files/README.md
- OpenSheetMusicDisplay : lit MusicXML et dessine avec VexFlow ; afficheur, pas editeur ; lent sur les longues
  partitions. https://unpkg.com/opensheetmusicdisplay@2.0.0/README.md . Licence non verifiee.
- abcjs : MIT, rend l'ABC ; "it does not provide a visual editor". https://docs.abcjs.net/overview/purpose
- alphaTab : MPL-2.0, JS, .NET et Android, pas de C++. https://github.com/CoderLine/alphaTab
- MuseScore Studio : GPL v3, utilisable seulement en programme externe ; conversion en ligne de commande
  (`mscore -o sortie.pdf entree.musicxml`). https://raw.githubusercontent.com/musescore/MuseScore/main/README.md et
  https://handbook.musescore.org/appendix/command-line-usage
- LilyPond : GPL, programme externe, gravure seulement. https://lilypond.org/freedom.html
- Polices SMuFL libres : Bravura (SIL OFL 1.1, nom reserve), Leland (SIL OFL 1.1), Petaluma, Leipzig et d'autres sous
  OFL. https://fontsource.org/fonts/bravura/about ,
  https://raw.githubusercontent.com/MuseScoreFonts/Leland/HEAD/README.md , https://www.smufl.org/fonts/ . La regle du
  depot (polices SIL OFL via `juce_add_binary_data`) les permet.

### 3.2 Formats d'ecriture en texte

- MusicXML 4.0 (juin 2021), libre d'usage, lu par plus de 270 logiciels, verbeux a la main.
  https://en.wikipedia.org/wiki/MusicXML . Depuis la 4.0, `<numeral>` porte les degres romains dans `<harmony>`
  (`<numeral-root>` 1 a 7, `<numeral-alter>`, `<numeral-key>`), et remplace `<function>`.
  https://www.w3.org/2021/06/musicxml40/musicxml-reference/elements/numeral et
  https://www.w3.org/2021/06/musicxml40/version-history/40 . Compost exporte aujourd'hui son
  chiffrage en `<words>` sous la basse (`moteur/src/export.cpp`), pas en `<numeral>`. Statut de MusicXML 4.1 non
  verifie.
- MEI 5.1 (janvier 2025), XML, usage savant ; c'est le format natif de Verovio.
  https://music-encoding.org/update/2025/01/23/MEI-51-released.html
- ABC 2.1 : chiffrage d'accord entre guillemets devant la note (`"Am7"A2D2`), tres lisible a la main.
  https://abcnotation.com/wiki/abc:standard et https://trillian.mit.edu/~jc/doc/abc/ABCtut_Chords.html . Mais un
  chiffrage ABC est un nom d'accord, pas un degre.
- LilyPond : `\relative` et `\chordmode` (`c2:m f4:aug g:dim`, `c'/e`), compact et puissant, mais des noms d'accords,
  pas des degres. https://lilypond.org/doc/v2.25/Documentation/notation/chord-mode
- Humdrum : `**kern` une colonne par voix, peu lisible ; `**harm` des degres romains (`V7c`).
  https://www.ccarh.org/publications/data/humdrum/vivaldi-op8/files/kern_hlp.txt et
  https://humdrumr.ccml.gtcmt.gatech.edu/reference/harm.html
- RomanText (music21) : une ligne par mesure, degres romains et temps (`m14 IV6 b2 V b4 V2`), `V/V`, tonalite
  `C:` ou `c:`. Le plus proche d'une grille en degres pour qui a fait du solfege.
  https://www.trecento.com/research/Tymoczko_Gotham_Cuthbert_Ariza_RomanText.pdf

### 3.3 Comment editent les logiciels de notation

- MuseScore : `N` pour saisir, lettres `A` a `G`, `Shift+lettre` ajoute a l'accord, chiffres pour les durees
  (`5` = noire), fleches pour le demi-ton, `Ctrl+fleche` pour l'octave, `Ctrl+K` pour un chiffrage.
  https://handbook.musescore.org/en_gb/basics/default-keyboard-shortcuts
- Dorico : `Shift+Q` ouvre une petite fenetre ou l'on tape `C7`, `G7/D` ; `Espace` passe au temps suivant.
  https://steinberg.help/dorico_first_steps/v5/en/dorico_first_steps/topics/first_steps_further_notations/first_steps_chord_symbols_adding_t.html
- Sibelius : `N`, lettres, durees au pave numerique. https://libguides.library.nd.edu/notation/sibelius-shortcuts
- Flat.io : lettres, durees en chiffres (`3` = noire), `Ctrl+K` pour les accords.
  https://help.flat.io/en/music-notation-software/keyboard-shortcuts
- Commun a tous (synthese de Claude) : un curseur qui avance seul ; la duree choisie avant la note ; la lettre donne
  la hauteur au plus pres de la precedente ; fleches pour corriger ; une petite fenetre texte pour les chiffrages. Les
  chiffres des durees different d'un logiciel a l'autre : aucun standard a reprendre tel quel.

### 3.4 Vue web dans Live

- Bug ouvert : JUCE 8.0.13, Live 12.4.1, Windows 11 a 125 % avec HiDPI, la demo WebView s'affiche a la mauvaise
  echelle, seulement dans Live (10 juin 2026). Contournement cote utilisateur seulement (decocher "Auto-Scale Plug-in
  Window"). https://forum.juce.com/t/juce-webviewplugindemo-not-showing-properly-in-ableton-live/68963
- WebView2 dans Live ne demarre pas a une echelle personnalisee (2023, sans reponse).
  https://forum.juce.com/t/bug-7-0-3-win-ableton-webview2-and-custom-scaling-issue-high-dpi/55606
- Contraintes : dossier de donnees WebView2 a fixer (`withUserDataFolder`), sinon "Access Denied" a cote de l'hote.
  https://docs.juce.com/develop/classWebBrowserComponent_1_1Options_1_1WinWebView2.html et
  https://learn.microsoft.com/microsoft-edge/webview2/concepts/user-data-folder
- Le plan d'architecture dit que Live 13 desactive cette echelle automatique par defaut : non reverifie ici (les
  annonces de la beta de Live 13 du 10 novembre 2026 lues n'en parlent pas,
  https://sonicstate.com/news/2026/11/10/ableton-live-13-beta-many-new-features-soniclab/). Le plan disait deja :
  pas d'interface web pour l'instant.

## 4. Options comparees

| Option | Integration | Licence | Edition possible | Cout |
|---|---|---|---|---|
| A. Dessin maison `droz::ui` + police SMuFL (Leland ou Bravura) | dans le plugin, dessin JUCE, rien d'externe | OFL pour la police, rien d'autre | totale : chaque objet connait sa case et sa voix | faible pour des accords tenus sur deux portees ; monte vite avec le rythme, les liaisons, les n-olets, plusieurs systemes |
| B. Verovio en bibliotheque partagee, SVG dessine par JUCE | a cote du plugin (dll/dylib dans le bundle), la recette produit du MEI | LGPL v3, sans GPL | par adressage : les `id` du SVG ramenent a la case et a la voix ; son `edit()` n'est pas utilise | moyen : MEI a ecrire, compilation, lecteur SVG de JUCE a eprouver, taille non mesuree |
| C. Verovio dans l'atelier hors DAW seulement | dans l'application autonome ou en ligne de commande | LGPL v3 | idem B | moindre que B (pas de contraintes de plugin) |
| D. Lomse | C++ dans le plugin, rendu bitmap ou SVG | MIT | API d'edition a lui (curseur, annuler) | moyen a eleve ; activite du projet non verifiee ; deux modeles a synchroniser (le sien et la recette) |
| E. Vue web (WebView) + Verovio wasm, VexFlow ou abcjs | page dans le plugin | MIT ou LGPL selon la bibliotheque | oui, en JavaScript | eleve, et bug d'echelle ouvert dans Live sous Windows ; ecarte par le plan |
| F. MuseScore en programme externe | via l'export MusicXML (deja fait) | GPL v3, separe, rien dans Compost | dans MuseScore seulement, pas de retour vers la recette | nul aujourd'hui ; aucun duplex |
| G. LilyPond en externe | via un export `.ly` a ecrire | GPL, separe | non | faible ; gravure PDF seulement |
| H. Guido | C++ | MPL-2.0 | non verifie | non mesure |

## 5. Recommandation

1. Le modele du duplex est celui de Compost (section 2), pas celui d'un moteur de gravure. Ca exclut D comme socle
   (deux modeles a tenir d'accord) et rend l'edition de Verovio inutile.
2. Pour l'ecriture hors DAW : une grille texte en degres, a nous, dans la recette, inspiree de RomanText (une ligne
   par section, mesures separees par `|`, chiffrage classique de Compost). Exemple suppose :
   `[A] i | iv | V7 | i` et `[B] VI | iv | V54 | i` (crochets pour la section : dans RomanText, `A:` voudrait dire la
   majeur). C'est ce que Fx lit deja ; MusicXML, ABC et LilyPond nomment des accords, pas des degres. Le JSON reste
   l'enveloppe ; la grille remplace le tableau `progression` quand on ecrit a la main. Elle respecte le format actuel
   (un seul nombre d'accords par mesure pour la recette, cycle diviseur de la section) ; des mesures a densite
   variable changeraient le format et demanderaient une decision de Fx. L'export MusicXML ajoute le chiffrage en
   `<harmony>` avec `<numeral>`, en gardant les `<words>` tant que la lecture par MuseScore n'est pas constatee.
3. Pour l'atelier hors DAW : Compost en application autonome (format Standalone de JUCE ; le depot sait le produire,
   mais `DROZ_FORMATS` vaut `VST3` pour tous les plugins, donc il faut une PR `commun:`), meme code et meme interface que le plugin, qui ouvre et enregistre une recette et la recharge
   quand le fichier change (edition au clavier dans n'importe quel editeur, ou par Claude via MCP). Pas de page web.
4. Pour la gravure : commencer par A pour ce que Compost produit au 0.x (accords tenus, deux portees, chiffrage
   sous la basse, case jouee en orange), puis passer a B quand le rythme et la melodie (paliers 3 et 4) rendent le
   dessin maison trop couteux. Avant de choisir B, un essai mesure de Verovio hors du plugin tranche les inconnues
   (taille, lecteur SVG de JUCE, temps de rendu). Si l'essai echoue, B se fait avec un petit lecteur des chemins SVG
   de Verovio ecrit pour nous, ou on reste sur A plus loin.
5. Toujours disponible, sans rien coder : F (ouvrir l'export MusicXML dans MuseScore) pour une partition complete
   imprimable en attendant.

Pourquoi A avant B : au 0.x la partition n'a que des accords tenus ; A demande une police OFL et du dessin `droz::ui`
(regle du depot : rien dessine hors de `droz::ui`), aucune dependance, aucune question de licence, et les clics
tombent directement sur la case et la voix. B devient rentable quand il faut graver ce que A ne sait pas (rythmes
fins, liaisons, n-olets, plusieurs systemes, mise en page) ; le passage ne touche pas au modele (section 2), seulement
au dessin.

## 6. Etapes

Apres le 0.1 (palier 2, etape 6, ecoute dans Live). Chaque etape est une PR qui passe le Verdict.

1. Grille texte en degres. Le moteur lit et ecrit la grille dans la recette ; la ligne de commande et le serveur MCP
   aussi ; refus avec le champ et la mesure fautive. Export MusicXML : chiffrage en `<harmony>`/`<numeral>` en plus
   des `<words>`. C'est fait quand : une recette ecrite en grille donne les memes `.mid` et `.musicxml` que sa version
   en tableau ; aller-retour grille vers recette vers grille identique a l'octet ; le `.musicxml` passe le schema XSD
   4.0 ; chaque chiffrage affiche est celui du rapport (y compris `V54`, `V4-3`, `V6sus4` et les deux septiemes
   degres de `fx-mineur-plus`) ; ce que MuseScore lit de `<numeral>` est constate et note.
2. Vue partition en lecture (option A). Une page "Partition" du plugin : deux portees, armature, mesure, accords
   tenus orthographies par le moteur, chiffrage classique, case jouee en orange, police SMuFL OFL embarquee. C'est fait
   quand : pour les recettes de `recettes/reference/`, chaque note dessinee est celle du `.musicxml` de reference
   (test sur le modele de dessin, pas sur des pixels) ; capture comparee a `docs/habillage.png` ; tests communs et
   pluginval niveau 5 verts ; rien n'est calcule dans `processBlock`.
3. Edition par la partition. Clic sur un chiffrage : le selecteur d'accords du palier 2. Clavier : fleches de case en
   case, une petite fenetre texte ouverte par une touche pour taper un chiffrage (comme `Ctrl+K` ou `Shift+Q`),
   `Entree` fixe, `Suppr` libere. Clic sur une note : la voix s'impose (fleches haut et bas au demi-ton ou au degre),
   ce qui demande au moteur une "note imposee" dans la conduite des voix (nouvelle regle, avec son test). Annuler et
   retablir. C'est fait quand : tout geste se retrouve dans la recette sauvegardee, recharge identique ; aucune note
   pendue en changeant une case en lecture ; une note imposee impossible est refusee avec la regle en cause.
4. Atelier hors DAW. Activer le format Standalone pour Compost (PR `commun:` : un reglage de formats par plugin dans
   `cmake/DrozPlugin.cmake`, dite clairement a Fx). Compost autonome : ouvrir, enregistrer, recharger la recette quand le fichier change, exporter
   `.mid` et `.musicxml`, ecouter sur un instrument General MIDI ou une sortie MIDI. C'est fait quand : sur M2, une
   recette modifiee dans un editeur de texte se redessine en moins d'une seconde ; la meme recette ouverte dans le
   plugin dans Live donne les memes notes.
5. Essai Verovio (option B), hors du plugin. Construire Verovio en bibliotheque partagee, generer du MEI depuis la
   recette avec des `xml:id` stables (section, case, voix), rendre en SVG, le dessiner par JUCE. C'est fait quand :
   taille de la bibliotheque, temps de rendu d'une page et rendu des recettes de reference mesures et notes dans
   `NOTES.md` ; chaque `<g>` de note ou d'accord du SVG ramene a sa case et a sa voix ; la bibliotheque se charge
   depuis le bundle VST3 dans Live sous Windows et sur Mac (Actions > Compilation, case "mac") ; decision A ou B
   ecrite avec ces chiffres.
6. Gravure complete (si l'essai le dit) : Verovio dans le plugin et l'atelier, quand le rythme et la melodie arrivent.
   C'est fait quand : memes criteres qu'a l'etape 2, plus les rythmes du palier 3 ; notice LGPL dans
   `moteur/NOTICE.md` et licence notee dans la PR ; compilation Mac lancee avant fusion.

## 7. Questions pour Fx

Option recommandee en premier.

1. Ou composer hors du DAW ?
   a. Compost en application autonome, meme interface que le plugin, qui ouvre la recette (recommande)
   b. un editeur de texte seul, la partition rendue a cote
   c. une page web
   d. MuseScore, en important l'export MusicXML
2. Quelle ecriture en texte ?
   a. une grille en degres a nous, facon RomanText : `A: i | iv | V7 | i` (recommande)
   b. ABC, avec des noms d'accords (`"Am7"`)
   c. LilyPond
   d. pas de texte, tout a la souris et au clavier dans la partition
3. Que doit editer la partition en premier ?
   a. les accords (chiffrage, case par case), puis les notes des voix (recommande)
   b. les notes des voix tout de suite
   c. seulement les accords
4. Ou vit la partition dans le plugin ?
   a. une page "Partition" de la fenetre du plugin (recommande)
   b. une fenetre separee
   c. seulement dans l'application autonome
5. "Pas de mini-DAW ni d'editeur interne" (decision Produit) et la partition en duplex : comment les accorder ?
   a. pas de piano roll ni de sequenceur general ; la partition edite seulement ce que Compost compose (recommande)
   b. la partition remplace l'ancienne decision : editeur interne complet
   c. garder l'ancienne decision : partition en lecture seule dans le plugin, edition seulement hors DAW

Reponses de Fx (2026-12-02, recopiees dans `DECISIONS.md`) : 1 a (application autonome) ; 2 a (grille en degres,
ABC essaye mais pas intuitif pour lui) ; 3 a (accords puis notes des voix) ; 4 a, et la page est aussi agrandissable
et detachable dans sa propre fenetre ; 5 entre a et b : un editeur proche du complet, sans tasser l'interface, le
piano roll et le sequenceur general restant a Live. Les etapes de la section 6 sont a revoir en ce sens avant de
coder.

## 8. Suppositions

- SUPPOSE : la partition commence apres le 0.1, et ne bloque aucune etape du palier 2.
- SUPPOSE : syntaxe de la grille (`[A]` pour la section, `|` entre mesures, espace entre deux accords d'une mesure,
  `?` pour une case libre, comme dans `progression`) ; a fixer a l'etape 1.
- SUPPOSE : une note imposee par la partition est une contrainte de la conduite des voix, pas une ecriture directe
  dans la table (sinon la critique ne pourrait plus juger).
- SUPPOSE : la police SMuFL sera Leland ou Bravura (OFL toutes deux) ; choix a l'oeil a l'etape 2.
- SUPPOSE : MuseScore lit `<numeral>` ; non verifie, a constater a l'etape 1 (sinon garder aussi les `<words>`).
- SUPPOSE : l'application autonome sort du MIDI vers un instrument ou un synthe General MIDI du systeme ; a verifier
  sur M2.
- Lecture de Claude, pas d'un juriste : Verovio en bibliotheque partagee respecte la LGPL v3 sans changer la licence
  de Compost ; a confirmer quand la licence du depot sera tranchee (`docs/METHODE.md` 5.10).
