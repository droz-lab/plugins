# Compost - fiche du palier 1 : le noyau harmonique

Statut : a valider par Fx. Ecrite le 2026-12-01 a partir du plan d'architecture annote par Fx et des deux passes
de recherche. Une session neuve doit pouvoir partir de cette fiche seule.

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
| 5 | Tables de transition | recalculees par nous sur McGill Billboard (CC0) et Rock Corpus (licence a relire), en degres | les deux corpus | P (comptage) |
| 6 | Elaboration | sous-ensemble des regles de Rohrmeier : dominantes secondaires, substitution tritonique, emprunts ; en generation seulement | Rohrmeier 2020 | C (theorie explicite) |
| 7 | Progressions et Surprise | tirage dans la table du style ; le reglage Surprise choisit la bande de contenu d'information ; contraintes dures d'abord | Cheung et al. 2019 ; Gold et al. 2019 | P pour la mesure, preuves mitigees pour l'effet |
| 8 | Conduite des voix | plus court chemin dans un graphe en couches (un accord = une couche de voicings candidats) | Tymoczko 2008 ; Pachet et Roy 2001 | P (algorithme), couts = voir plus bas |
| 9 | Critique minimale | verdicts finis : identifiant de regle, endroit, voix, gravite, reference | regles SATB d'Open Music Theory ; Huron 2001 | selon la regle |
| 10 | Recette et hasard | fichier texte ; hasard a compteur : tirage = fonction de (graine, role, section, mesure, pas, usage) | principe du plan d'architecture | P (propriete testee) |
| 11 | Export MIDI | un fichier par role, ou un fichier multipiste | format Standard MIDI File | - |

### Deux familles de regles d'ecriture

Demande de Fx : ne pas confondre les regles strictes d'une tradition avec ce qui vient de l'oreille.

- Regles perceptives : celles que Huron 2001 derive de principes d'ecoute (proximite des hauteurs, fusion tonale,
  masquage, independance des voix). Actives par defaut, debrayables une a une.
- Regles stylistiques : conventions d'un traite ou d'un repertoire. Rangees par profils nommes d'apres leur source
  ("ecriture a quatre voix d'apres Open Music Theory", "boucle modale Fx"). Aucune n'est active hors de son profil.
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

- `fx-mineur-plus` : SUPPOSE : mineur naturel + sensible, soit les degres 1, 2, b3, 4, 5, b6, b7, 7
  (0 2 3 5 7 8 10 11). Il donne a la fois v et V7 sur le cinquieme degre. Niveau I, signe Fx. A confirmer par Fx.
- Tri des modes : par famille et par brillance (calculable). Par frequence d'usage seulement la ou une mesure existe.

### Styles livres au palier 1

Trois terrains en parallele, un profil chacun :

| Profil | Etiquettes de fonction | Table de transition | Niveau |
|---|---|---|---|
| `classique-choral` | tonique, predominante, dominante | Tymoczko 2003 (chorals de Bach) | C + donnees publiees |
| `rock-pop` | categories de de Clercq et Temperley | recalculee sur Rock Corpus et Billboard | P (comptage) |
| `boucle-modale-fx` | ecrites par Fx : boucles mineures modales, psytrance, techno, chillout | ecrite par Fx, a la main | I, signe Fx |

Il n'existe aucun corpus ouvert annote pour l'electronique : le troisieme profil est du savoir de Fx, affiche comme tel.

## La recette

Un fichier texte, lisible, comparable d'une version a l'autre, que Claude peut ecrire. Exemple indicatif :

```json
{
  "recette": 1,
  "tonique": "la",
  "mode": "fx-mineur-plus",
  "style": "boucle-modale-fx",
  "tempo": 145,
  "graine": 20261201,
  "sections": [
    { "nom": "A", "mesures": 8, "progression": "auto", "surprise": 0.3 },
    { "nom": "B", "mesures": 8, "progression": ["i", "iv", "V7", "i"], "surprise": 0.0 }
  ],
  "voix": { "nombre": 4, "tessitures": "defaut", "regles": { "perceptives": true, "profil": "aucun" } }
}
```

- Les accords se stockent en degres : changer de tonique est une simple relecture.
- `progression` : une liste ecrite a la main, ou "auto" (tirage dans la table du style).
- Une suggestion acceptee s'enregistre comme reglages et graine, jamais comme "redemander au modele".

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
- Fichiers de reference : une recette par profil, le fichier MIDI garde dans le depot, compare a chaque PR.
- Oracle music21 (hors compilation, dans le pipeline Python) : memes hauteurs pour gammes, modes et accords
  chiffres ; le critique retrouve les quintes et octaves paralleles que music21 signale sur les memes exemples.
- Tables : le script de comptage est dans le depot, avec la licence, l'adresse, la version et la date de
  recuperation de chaque corpus. Les proportions publiees par de Clercq et Temperley 2011 doivent etre retrouvees.
- Ecoute par Fx dans Live : dix progressions, reparties sur les trois profils (4 boucle modale, 3 rock-pop,
  3 choral), deposees en clips. Verdict note dans `NOTES.md`.

## C'est fait quand

- [ ] Dix progressions ecoutees dans Live par Fx, verdict note.
- [ ] Meme recette et meme graine : meme fichier (test automatique).
- [ ] Tests verts, oracle music21 compris.
- [ ] Chaque regle de la base a son identifiant, sa source, son niveau et son test.
- [ ] Le serveur MCP repond a : generer une progression, analyser une suite d'accords, expliquer une regle.
- [ ] Verdict vert sur la PR. Relecture par un second agent avant fusion.

## Hors perimetre

Plugin, interface, melodie, rythme, roles instrumentaux, forme, modulation, vecteur de tension complet, courbes de CC,
analyse automatique d'un MIDI quelconque, micro-tonalite et autres systemes theoriques (le modele de hauteurs les
prevoit, la seconde passe de recherche les catalogue), ecriture directe de clips dans le Set, modele de langage
embarque.

## Ordre de travail

Une PR par etape, chacune avec ses tests.

1. Squelette : dossiers, CMake du moteur (compile sans JUCE, teste par `ctest`), format des fichiers de la base.
2. Hauteurs, gammes, modes, accords en degres. Oracle music21.
3. Pipeline de donnees : tables Rock Corpus et Billboard, notices de licence.
4. Fonction par style, generateur de progressions, Surprise, hasard a compteur.
5. Conduite des voix et critique minimale.
6. Recette, ligne de commande, export MIDI, fichiers de reference.
7. Serveur MCP minimal. Skill "theorie Fx" : protocole d'ajout d'une regle et d'un profil.
8. Ecoute des dix progressions dans Live (M2 allume).

## Dependances

| Besoin | Choix | Licence |
|---|---|---|
| JSON et fichiers MIDI | choc (Tracktion), fige a un commit | ISC |
| Tests de proprietes | RapidCheck, fige a un commit | BSD-2 |
| Plus court chemin (voix) | Viterbi maison | a nous |
| Preparation des donnees, oracle | music21 (BSD-3), harte-library (MIT), jams (ISC), hors compilation | - |

Licences du palier : moteur et recettes en MIT, donnees en CC BY, tables tirees de sources a partage a l'identique
dans des fichiers separes avec leur notice. Corpus interdits pour ce projet : Hooktheory, Chordonomicon, The Session,
corpus non commerciaux. Lecture de licences, pas un avis juridique.

## Machines

Compilation et tests : sur GitHub, rien a installer. Ecoute (etape 8) : M2 allume, avec Live.

## Questions ouvertes

- SUPPOSE : `fx-mineur-plus` = mineur naturel + sensible (voir plus haut).
- SUPPOSE : la recette est en JSON. Autre format si Fx prefere l'ecrire a la main.
- SUPPOSE : quatre voix par defaut pour la realisation, trois possibles.
- SUPPOSE : le profil `boucle-modale-fx` commence par une seance d'une demi-heure ou Fx dicte ses boucles et ce
  qu'il y entend ; Claude les ecrit en degres.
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
- Rock Corpus : http://rockcorpus.midside.com/
- McGill Billboard : https://ddmal.music.mcgill.ca/research/The_McGill_Billboard_Project_(Chord_Analysis_Dataset)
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
- Avant l'etape 3 : relire la licence de Rock Corpus (deux lectures contradictoires). Billboard (CC0) est sur.
- L'oracle music21 sert aux hauteurs et aux detections de paralleles ; il n'explique rien.
