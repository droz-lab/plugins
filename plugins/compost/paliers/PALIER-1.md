# Compost - fiche du palier 1 : le noyau harmonique

Statut : relue par Fx le 2026-12-01 (familles de styles, mode fx-mineur-plus, voix elastiques, partition).
Ecrite a partir du plan d'architecture annote par Fx et des deux passes de recherche. Une session neuve doit pouvoir partir de cette fiche seule.

## Intention

Ecrire le coeur de Compost sans plugin : une bibliotheque qui, a partir d'une recette (tonique, mode, style,
reglages, graine), produit une progression d'accords et sa realisation a plusieurs voix, et l'exporte en fichier
MIDI qu'on ecoute dans Live. Chaque regle porte un identifiant, une source et un niveau de preuve.
On s'arrete quand dix progressions ont ete ecoutees par Fx dans Live et que la meme recette redonne le meme fichier.

## Ce qu'on livre

| Brique | Ou | Depend de |
|---|---|---|
| Moteur de theorie, C++20 pur, sans JUCE | `plugins/compost/moteur/` | rien |
| Base de connaissances : regles, tables, profils de style, en JSON | `plugins/compost/savoir/` | pipeline de donnees |
| Ligne de commande `compost` : recette en entree, fichiers MIDI et rapport en sortie | `plugins/compost/outils/cli/` | moteur |
| Serveur MCP minimal : generer, analyser, expliquer une regle | `plugins/compost/outils/mcp/` | ligne de commande |
| Pipeline Python de preparation des donnees (jamais embarque) | `plugins/compost/outils/donnees/` | music21 et autres, hors compilation |
| Tests : unitaires, de proprietes, fichiers de reference, oracle music21 | `plugins/compost/moteur/tests/` | moteur |

Le plugin 0.0.x (essai de routage) ne change pas pendant ce palier. Aucune interface.

## Les modules

Niveaux : P = prouve (mesure ou mathematique), C = convention d'une tradition nommee, I = imaginaire personnel
(signe, remplacable). Une regle sans source porte "choix Fx" et le niveau I.

| # | Module | Modele retenu | Source | Niveau |
|---|---|---|---|---|
| 1 | Systeme de hauteurs | accordage + gamme + poids des degres + regle de construction d'accords, ecrit modulo N. Au palier 1 : N = 12, temperament egal, mais aucun "12" en dur | proposition de conception ; fichiers Scala pour plus tard | I |
| 2 | Gammes et modes | masque de bits, modes par rotation, brillance et symetries calculees ; les modes a transpositions limitees en sortent sans cas particulier | Ian Ring, etude des gammes | P (mathematique) |
| 3 | Accords | symbole relatif au degre (chiffrage romain), noms de notes produits a l'affichage seulement | format RomanText ; pratique de Hookpad | C |
| 4 | Fonction | un objet interchangeable par style : etiquettes par contenu en degres + table de transition | Open Music Theory (Quinn) ; Tymoczko 2003 ; de Clercq et Temperley 2011 | C + donnees |
| 5 | Tables de transition | recalculees par nous sur McGill Billboard (CC0) et Rock Corpus (CC BY 4.0), en degres | les deux corpus | P (comptage) |
| 6 | Elaboration | sous-ensemble des regles de Rohrmeier : dominantes secondaires, substitution tritonique, emprunts ; en generation seulement | Rohrmeier 2020 | C (theorie explicite) |
| 7 | Progressions et Surprise | tirage dans la table du style ; le reglage Surprise choisit la bande de contenu d'information ; contraintes dures d'abord | Cheung et al. 2019 ; Gold et al. 2019 | P pour la mesure, preuves mitigees pour l'effet |
| 8 | Conduite des voix | plus court chemin dans un graphe en couches (un accord = une couche de voicings candidats) | Tymoczko 2008 ; Pachet et Roy 2001 | P (algorithme), couts = voir plus bas |
| 9 | Critique minimale | verdicts finis : identifiant de regle, endroit, voix, gravite, reference | regles SATB d'Open Music Theory ; Huron 2001 | selon la regle |
| 10 | Recette et hasard | fichier texte ; hasard a compteur (Philox4x32-10) : tirage = fonction de (graine, role, section, mesure, pas, usage) | principe du plan d'architecture ; Salmon et al. 2011 | P (vecteurs de reference) |
| 11 | Export | MIDI (un fichier par role, ou multipiste) et MusicXML (partition, notes orthographiees d'apres la tonalite) | Standard MIDI File ; MusicXML | - |

### Deux familles de regles d'ecriture

Demande de Fx : ne pas confondre les regles strictes d'une tradition avec ce qui vient de l'oreille.

- Regles perceptives : celles que Huron 2001 derive de principes d'ecoute (proximite des hauteurs, fusion tonale,
  masquage, independance des voix). Actives par defaut, debrayables une a une.
- Regles stylistiques : conventions d'un traite ou d'un repertoire. Rangees par profils nommes d'apres leur source
  ("ecriture a quatre voix d'apres Open Music Theory"). Aucune n'est active hors de son profil.
- Dans les musiques ou le mouvement parallele soude les voix en un seul timbre (psytrance, rock, EDM), une regle
  perceptive d'independance devient une observation, pas une faute. Le critique dit donc : erreur, avertissement de
  style, ou licence.

Le classement regle par regle se fait a partir du tableau de la seconde passe de recherche (dossier C), relu par Fx.

### Le critere de Fx, en termes de moteur

"Beaute = tension, relachement et surprise phrases ; chemins simples ; coherence rythmee entre voix."

| Critere | Ce que le moteur calcule au palier 1 | Remis a plus tard |
|---|---|---|
| Tension et relachement phrases | distance a la tonalite et contenu d'information par accord, tracee par phrase de 4 ou 8 mesures ; la cadence ramene les deux vers le bas | rugosite, registre, densite (palier 4 : vecteur de tension) |
| Surprise | contenu d'information dans la table du style, regle par le reglage Surprise | surprise melodique et rythmique (palier 3) |
| Chemins simples | cout de conduite des voix = somme des deplacements, notes communes tenues | - |
| Coherence rythmee entre voix | rien au palier 1 (rythme harmonique seulement : un accord par mesure ou demi-mesure) | palier 3 |

### Modes livres au palier 1

Les sept modes diatoniques, mineur harmonique et mineur melodique avec leurs modes, pentatoniques majeure et mineure,
et le mode a huit sons de Fx.

- `fx-mineur-plus` : mineur naturel + sensible, soit les degres 1, 2, b3, 4, 5, b6, b7, 7 (0 2 3 5 7 8 10 11).
  Il donne a la fois v et V7 sur le cinquieme degre. Niveau I, signe Fx. Confirme par Fx le 2026-12-01.
- Tri des modes : par famille et par brillance (calculable). Par frequence d'usage seulement la ou une mesure existe.

### Styles : quatre familles et un profil personnalise

Decision de Fx (2026-12-01) : les profils suivent les grandes familles de classification, plus un profil a soi.
Une famille est un profil par defaut ; les styles plus fins viendront comme variantes a l'interieur (etiquettes
multiples, pas d'arbre).

| Profil | Ce qui l'appuie aujourd'hui | Ce qui manque | Niveau au palier 1 |
|---|---|---|---|
| `classique-savante` | Tymoczko 2003 (chorals de Bach), regles d'Open Music Theory, TAVERN | tables par epoque | C + donnees publiees |
| `rock-pop-folk` | McGill Billboard (CC0), Rock Corpus (CC BY 4.0), de Clercq et Temperley 2011 | rien d'ouvert pour le folk : memes tables au depart | P (comptage) |
| `jazz-funk-hiphop` | Rohrmeier 2020 (regles), Weimar Jazz Database (ODbL, solos avec accords) | aucun corpus ouvert d'accords pour le funk et le hip-hop | C pour le jazz, I pour le reste |
| `electro` | Raveform 2026 (forme), Agres et al. 2017 (boucles de trance) | aucun corpus ouvert d'accords ; psytrance et techno = conventions de praticiens | C, affiche comme tel |
| `perso` | part d'une famille choisie, puis ecarts enregistres | voir "Le profil personnalise" | I, signe par son auteur |

SUPPOSE : "Hops" dans la note de Fx = hip-hop.

Chaque profil dit lui-meme ce qui est mesure et ce qui ne l'est pas : une table recalculee sur un corpus n'a pas le
meme poids qu'une table ecrite a la main, et l'interface devra le montrer.

### Le profil personnalise

Fx ne veut pas d'un entretien ou il fouille sa memoire : c'est long et peu fiable. Mode de creation a determiner.
Trois pistes, par ordre de preference de Claude :

1. Ecoute comparee. Compost genere deux versions d'un meme passage qui different sur un seul reglage ; Fx choisit
   a l'oreille, sans voir lequel. Les poids du profil s'ajustent, chaque choix est enregistre (recette, graine,
   reglage compare). Deterministe, reproductible, et ca mesure la perception au lieu de la raconter.
2. Analyse de reference. Fx donne des morceaux qu'il aime, ecrits en degres par lui ou par Claude ; le profil en
   tire ses tables. Limite : peu de donnees, et l'analyse automatique d'un MIDI quelconque n'est pas fiable.
3. Dictee. Fx decrit ses boucles et ce qu'il y entend. Garde comme appoint, pas comme methode.

Au palier 1 : le profil `perso` existe (copie d'une famille + ecarts ecrits a la main dans son fichier). L'outil
d'ecoute comparee se cadre a part, une fois le generateur de progressions en place (etape 4).

### Nombre de voix

Decision de Fx : elastique selon le morceau, et Compost guide le choix.

- Le nombre de voix est un reglage par section : un chiffre, ou "auto".
- "auto" propose un nombre et dit pourquoi, a partir de ce qui est calculable : nombre de sons des accords de la
  section, tessiture disponible, but de texture (voix independantes ou fusion), habitudes du profil de style.
- La proposition est un conseil affiche dans le rapport, jamais une contrainte. Niveau C ou I selon la regle.
- La conduite des voix accepte un nombre de voix qui change d'une section a l'autre (voix qui entre, voix qui se tait).

## La recette

Un fichier texte, lisible, comparable d'une version a l'autre, que Claude peut ecrire. Exemple indicatif :

```json
{
  "recette": 1,
  "tonique": "la",
  "mode": "fx-mineur-plus",
  "style": "electro",
  "tempo": 145,
  "graine": 20261201,
  "sections": [
    { "nom": "A", "mesures": 8, "progression": "auto", "accords": 4, "surprise": 0.3 },
    { "nom": "B", "mesures": 8, "progression": ["i", "iv", "V7", "i"] }
  ],
  "voix": { "nombre": "auto", "tessitures": [["la2", "mi5"]], "texture": "fusion", "ecriture": "ecriture-libre" }
}
```

Format complet (etape 6) : `../savoir/FORMAT.md`, "La recette". Exemples : `../recettes/`.

- Les accords se stockent en degres : changer de tonique est une simple relecture.
- `progression` : une liste ecrite a la main, ou "auto" (tirage dans la table du style).
- Une suggestion acceptee s'enregistre comme reglages et graine, jamais comme "redemander au modele".

## Ecrire hors du DAW, et la partition

Demande de Fx (2026-12-01), a determiner : un moyen efficace de composer sans ouvrir le plugin dans un DAW, relie
a Compost ; un rendu de partition complet ; et si possible un mode de composition en notation. La notation
contourne l'absence de piano roll dans JUCE et va vite pour qui lit la musique.

Ce que le palier 1 pose pour ca, sans rien trancher :

- La recette reste le format d'echange unique : le plugin, la ligne de commande et un futur atelier hors DAW lisent
  et ecrivent le meme fichier.
- Le moteur stocke les accords en degres : l'orthographe des notes (do diese ou re bemol) se deduit de la tonalite.
  C'est ce qui manque au MIDI pour faire une partition propre.
- Export MusicXML en plus du MIDI (fait a l'etape 6) : la partition s'ouvre tout de suite dans MuseScore, sans
  attendre un rendu maison. Notes orthographiees d'apres leur degre dans l'accord, chiffrage sous la basse.

A etudier dans un cadrage a part, avant le palier 2 :

- Format d'ecriture en texte : ABC, LilyPond, Humdrum, MusicXML, MEI, ou une ecriture a nous en degres.
- Rendu : une bibliotheque de gravure a integrer (Verovio est la piste a verifier en premier : formats lus,
  licence) ou un rendu confie a un logiciel de notation.
- Forme de l'atelier : application a part, page web, ou extension de la ligne de commande.

Rien de ceci n'a ete verifie : ce sont des pistes, pas des choix.

## Cas limites

- Gamme sans quinte juste sur un degre, mode a moins de cinq sons, gamme chromatique : l'accord se construit quand
  meme par la regle du systeme, ou le degre est refuse avec un message.
- Table de transition avec une ligne vide : repli uniforme sur les accords de la gamme, signale dans le rapport.
- Surprise a 0 : le chemin le plus probable, toujours le meme. Surprise a 1 : borne par les contraintes dures.
- Aucune realisation a quatre voix sans faute : le moteur rend la moins couteuse et liste les regles enfreintes.
- Recette illisible ou champ inconnu : message qui nomme le champ, aucun fichier ecrit.
- Meme recette, meme graine, meme version de la base : meme fichier MIDI, a l'octet.

## Comment on verifie

- Tests unitaires par module, et tests de proprietes sur des graines au hasard : toute note a son note-off ; aucune
  note hors de la gamme sauf accord d'emprunt declare ; partir de la mesure k donne la meme chose que partir de zero.
- Fichiers de reference : une recette par famille, le fichier MIDI garde dans le depot, compare a chaque PR.
- Oracle music21 (hors compilation, dans le pipeline Python) : memes hauteurs pour gammes, modes et accords
  chiffres ; le critique retrouve les quintes et octaves paralleles que music21 signale sur les memes exemples.
- Tables : le script de comptage est dans le depot, avec la licence, l'adresse, la version et la date de
  recuperation de chaque corpus. Les proportions publiees par de Clercq et Temperley 2011 doivent etre retrouvees.
- Ecoute par Fx dans Live : dix progressions, reparties sur les quatre familles et le profil perso (2 chacune),
  deposees en clips. Verdict note dans `NOTES.md`.

## C'est fait quand

- [x] Dix progressions ecoutees dans Live par Fx, verdict note (etape 8, 2026-12-01 : `../NOTES.md`).
- [x] Meme recette et meme graine : meme fichier (test automatique, fichiers de reference : etape 6).
- [x] Tests verts, oracle music21 compris.
- [x] Chaque regle de la base a son identifiant, sa source, son niveau et son test (verifie par le test `compost_moteur`).
- [x] Le serveur MCP repond a : generer une progression, analyser une suite d'accords, expliquer une regle (etape 7).
- [x] Verdict vert sur la PR. Relecture par un second agent avant fusion (etapes 1 a 7).

## Hors perimetre

Plugin, interface, melodie, rythme, roles instrumentaux, forme, modulation, vecteur de tension complet, courbes de CC,
analyse automatique d'un MIDI quelconque, micro-tonalite et autres systemes theoriques (le modele de hauteurs les
prevoit, la seconde passe de recherche les catalogue), ecriture directe de clips dans le Set, modele de langage
embarque.

## Ordre de travail

Une PR par etape, chacune avec ses tests. Fait : etapes 1 a 8, palier clos le 2026-12-01 (journal dans `../NOTES.md`).

1. Squelette : dossiers, CMake du moteur (compile sans JUCE, teste par `ctest`), format des fichiers de la base.
2. Hauteurs, gammes, modes, accords en degres. Oracle music21.
3. Pipeline de donnees : tables Rock Corpus et Billboard, notices de licence.
4. Fonction par style, generateur de progressions, Surprise, hasard a compteur.
5. Conduite des voix et critique minimale.
6. Recette, ligne de commande, export MIDI et MusicXML, fichiers de reference.
7. Serveur MCP minimal (`../outils/mcp/`). Skill "theorie Fx" : protocole d'ajout d'une regle et d'un profil
   (`../skills/theorie-fx/SKILL.md`, proposee a Fx seul).
8. Ecoute des dix progressions dans Live (M2 allume). Recettes : `../recettes/` et `../recettes/ecoute/`.

## Dependances

| Besoin | Choix | Licence |
|---|---|---|
| JSON et fichiers MIDI | choc (Tracktion), fige a un commit | ISC |
| Tests de proprietes | RapidCheck, fige a un commit | BSD-2 |
| Plus court chemin (voix) | Viterbi maison | a nous |
| Hasard a compteur | Philox4x32-10 ecrit dans le moteur, vecteurs de reference de Random123 | BSD 3 clauses (notice) |
| Oracle (hors compilation) | music21, fige a une version | BSD-3 |
| Serveur MCP (hors compilation) | SDK officiel `mcp` 2.3.0, Python 3.10 au moins | MIT |
| Tables de comptage (hors compilation) | bibliotheque standard de Python ; harte-library et jams, prevus, n'ont pas servi | - |

Licences du palier : moteur et recettes en MIT, donnees en CC BY, tables tirees de sources a partage a l'identique
dans des fichiers separes avec leur notice. Corpus interdits pour ce projet : Hooktheory, Chordonomicon, The Session,
corpus non commerciaux. Lecture de licences, pas un avis juridique.

## Machines

Compilation et tests : sur GitHub, rien a installer. Ecoute (etape 8) : M2 allume, avec Live.

## Questions ouvertes

- SUPPOSE : la recette est en JSON pour l'echange entre outils. Le format dans lequel Fx ecrit a la main reste a
  determiner (voir "Ecrire hors du DAW, et la partition").
- SUPPOSE : "Hops" = hip-hop.
- Tranche par Fx (etape 2) : chiffrage classique, lu dans le mode, et ses cas particuliers (deux degres du meme
  chiffre dans `fx-mineur-plus`, mineur naturel sans hausse de la sensible, mode sans le degre) : valides le
  2026-12-01. Reste a valider : le vocabulaire d'accords (regle `chiffrage-vocabulaire`).
- Tranche par Fx le 2026-12-01 : les accords sans tierce entrent dans le vocabulaire. Quatre qualites de plus dans
  le systeme (quinte a vide `V5`, `Vsus4`, `Vsus2`, `V7sus4`), tables refaites. Notation classique decidee par Fx : `V54`, `V74`, `V4-3`. Renversements en
  ecriture moderne (`V6sus4`) valides par Fx le 2026-12-01. Reste a valider : le choix de ces quatre (regle
  `chiffrage-sans-tierce`), et le reste de la regle `table-vocabulaires`.
  Restent hors des tables de triades et d'accords : la basse seule de Billboard (2 % de ses accords) et, dans le
  Rock Corpus, `V11` (0,3 %) et les ecritures que ses auteurs ne documentent pas (0,8 % : `IV9`, `V+11`, `Id9`...).
- Valide par Fx le 2026-12-01 (etape 4) : `progression-contraintes` (une progression part d'un accord sur la
  tonique et se rejoue en boucle, sauf demande contraire) et `surprise-inclinaison` (0 = la plus probable, 0,5 = le
  style mesure, 1 = tout a egalite). Reste a valider : `hasard-cle`. Deux manques de donnees pesent sur le resultat : les tables
  ne trient pas par mode et ne disent pas ou commencent les sections. Le module 6 (elaboration) n'a pas d'etape.
- A valider par Fx (etape 5) : `voix-gravites` (erreur pour un interdit de la tradition, avertissement pour une
  preference, licence en texture fusion), `voix-plus-court-chemin` (ordre du cout : erreurs, avertissements,
  deplacement, registre), `voix-sons` (quinte omise seulement faute de voix), `voix-nombre-auto` (quatre voix au
  moins si elles doivent etre independantes, une par son en fusion).
- Pas code a l'etape 5, faute de seuil publie : l'espacement minimal entre voix graves (Huron D4 et D5 ne chiffrent
  rien). Pas code non plus, a faire avec les profils de traite : resolution de la sensible et de la septieme,
  doublures preferees, intervalles melodiques interdits, regles non traditionnelles de Huron (D7 a D9, D16 a D20,
  D23), restriction des directes aux voix extremes.
- Tranche par Fx le 2026-12-01 : pas de contrainte "accords tous differents" (pas besoin). La progression la plus
  probable de quatre accords reste une alternance de deux, ce que disent les comptes.
- Tranche par Fx le 2026-12-01 (choix A) : `export-armature`, les modes d'eglise prennent l'armature modale (re
  dorien sans alteration) ; les autres modes, celle du majeur ou du mineur de la tonique. Fichiers de reference
  inchanges. Reste a valider (etape 6) : `recette-cycle` (une section = un cycle repete),
  `export-portees` (moitie grave des voix en cle de fa), `export-midi` (une piste Harmonie par defaut, velocite 80).
- SUPPOSE (etape 6) : tempo entier, mesures 2/4, 3/4 et 4/4 seulement, un accord ou deux par mesure, un seul nombre
  de voix pour toute la recette (les voix qui entrent ou se taisent d'une section a l'autre restent a faire).
- A valider par Fx (etape 7) : `mcp-generer` (la recette gardee a cote des fichiers), `mcp-analyser` (une suite
  analysee sans boucle par defaut, un accord par mesure, `sons` a choisir : 3 ou 4), `mcp-expliquer`.
- SUPPOSE (etape 7) : les fichiers du serveur MCP vont dans `~/Compost` par defaut (`COMPOST_SORTIE`) ; le serveur
  tourne en Python avec le SDK officiel, dans un environnement a part (`outils/mcp/LISEZMOI.md`).
- A determiner : mode de creation du profil personnalise (ecoute comparee proposee).
- A determiner : atelier hors DAW, rendu de partition, composition en notation.
- A lire avant de publier les routes de modulation (palier 4) : brevet US 12198663.
- Points de la recherche a verifier avant de coder une regle : voir "Seconde passe de recherche" ci-dessous.

## Sources

- Fonctions : https://human.libretexts.org/Bookshelves/Music/Open_Music_Theory_1e/03:_Harmony/3.02:_Harmonic_Functions
- Ecriture a quatre voix : https://viva.pressbooks.pub/openmusictheory/chapter/chords-in-satb-style/
- Tymoczko 2003 : https://dmitri.mycpanel.princeton.edu/files/publications/tonaltheories.pdf
- Tymoczko 2008 : https://dmitri.mycpanel.princeton.edu/files/publications/scalesarrays.pdf
- de Clercq et Temperley 2011 : https://rockcorpus.midside.com/2011_paper/declercq_temperley_2011.pdf
- Rohrmeier 2020 : https://music.arts.uci.edu/abauer/4.3/readings/Rohrmeier_Syntax_Jazz_Harmony.pdf
- Pachet et Roy 2001 : https://www.francoispachet.fr/wp-content/uploads/2021/01/pachet-01-Musical_Harmonization_with_Constraints.pdf
- Cheung et al. 2019 : https://cms.mus.cam.ac.uk/publications/cheung-uncertainty-surprise/
- Gold et al. 2019 : https://pmc.ncbi.nlm.nih.gov/articles/PMC6867811
- Ian Ring, gammes : https://ianring.com/musictheory/scales/
- Rock Corpus : https://rockcorpus.midside.com/
- McGill Billboard : https://ddmal.ca/research/The_McGill_Billboard_Project_(Chord_Analysis_Dataset)/
- choc : https://github.com/Tracktion/choc - RapidCheck : https://github.com/emil-e/rapidcheck

## Seconde passe de recherche

Faite le 2026-12-01 : `../recherche/LISEZMOI.md` (synthese) et cinq dossiers. Ce qu'elle impose a ce palier :

- Structures a prevoir sans les remplir : gamme ordonnee (montante et descendante), periode en parametre, poids des
  degres facultatifs et separes melodie / harmonie, fondamentale facultative, plusieurs etiquettes de fonction
  possibles par accord, champ "licence des donnees" a cote de la source et du niveau.
- Regles d'ecriture : l'interrupteur principal est le but de texture (voix independantes ou fusion). Trois groupes
  de regles d'apres Huron 2001, listes dans la synthese.
- Gammes en plus : l'union pentatonique du rock (1, 2, b3, 3, 4, 5, 6, b7), mesuree dans Rock Corpus.
- Brillance des modes : ordre mathematique. Les jugements de gaite de Temperley et Tan (17 auditeurs) se rangent a
  part, niveau P, et ne suivent pas le meme ordre pour le lydien.
- Constantes : celles de la synthese, avec leur source. Rien de ce qui reste "STILL NOT VERIFIED" ne devient regle.
- Fait a l'etape 3 : licence du Rock Corpus relue sur la page des auteurs le 2026-12-01, c'est CC BY 4.0.
  Billboard : CC0. Notices dans `../savoir/tables/NOTICE.md`.
- L'oracle music21 sert aux hauteurs et aux detections de paralleles ; il n'explique rien.
