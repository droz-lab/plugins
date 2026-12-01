# Recherche de Compost

Notes de la seconde passe de recherche (1er decembre 2026), en anglais, un fichier par dossier. Chaque point porte
un statut (CONFIRMED, CORRECTED, STILL NOT VERIFIED) et l'adresse de la page ouverte. La premiere passe (six
dossiers) et le plan d'architecture sont dans le Drive de Fx.

Regle : un point "STILL NOT VERIFIED" ne devient jamais une regle du moteur. Les lectures de licences et de brevet
sont des lectures, pas un avis juridique.

| Fichier | Contenu | Confirmes | Corriges | Restent ouverts |
|---|---|---|---|---|
| `passe2-A-systemes-occidentaux.md` | 13 fiches de systemes theoriques occidentaux, brevet US 12198663 | 35 | 4 | 5 |
| `passe2-B-systemes-non-occidentaux.md` | raga, maqam, makam, dastgah, gamelan, intonation juste, accordages, MTS et MPE | 33 | 3 | 9 |
| `passe2-C-harmonie-constantes.md` | constantes et formules : profils de tonalite, rugosite, consonance, tension, regles de Huron | 38 | 4 | 11 |
| `passe2-D-melodie-rythme-forme-genre.md` | melodie, rythme, forme, emotion, genres, electronique | 63 | 3 | 21 |
| `passe2-E-marche-technique-donnees.md` | Live et le MIDI des plugins, marche, licences des corpus, assistant | 45 env. | 3 | 25 env. |

## Ce que la seconde passe change

### Le modele du moteur

Le modele generique (systeme de hauteurs + fonction par style) tient pour les systemes a syntaxe : Rameau, Riemann,
chiffrage romain, accord-gamme du jazz, boucles rock. Il ne suffit pas pour les autres. A prevoir des le palier 1
dans les structures, sans les remplir :

- Trois sortes de systemes, donc trois sortes de modules : styles a syntaxe (table de transition), generateurs de
  materiau (modes de Messiaen, cribles, formules spectrales), operateurs sur les accords (P, L, R, harmonie
  negative, classes d'ensembles).
- Une gamme est une structure ordonnee, pas un ensemble : chemin montant et chemin descendant (raga, makam, mineur
  melodique). Le masque de bits seul ne suffit pas.
- Un niveau "fragment" entre l'accordage et la gamme (jins, tetracorde) qui porte sa tonique locale.
- La periode est un parametre (octave, 3/1, 1208 cents) : l'equivalence d'octave se declare, elle ne se suppose pas.
- Poids des degres facultatifs, et separes entre melodie et harmonie (Rock Corpus : 41 morceaux sur 194 ont une
  melodie mineure sur une harmonie majeure).
- La regle de construction d'accords peut ne rien rendre (musiques sans accords). La fondamentale est facultative.
- Une couche "tonalites et regions" separee de la fonction (Schoenberg, Lerdahl) pour les modulations.
- Plusieurs etiquettes de fonction possibles par accord, tranchees par le contexte.

### Les regles d'ecriture (demande de Fx : naturel contre conventionnel)

Huron 2001 lu en copie ouverte. Toutes ses regles valent pour un but : des voix independantes. Le bon interrupteur
est donc le but de texture, pas chaque regle. Trois groupes :

1. Actives par defaut, un seul principe perceptif : tessiture, espacement large dans le grave, notes communes tenues,
   mouvement conjoint, note la plus proche, pas de croisement, pas de chevauchement.
2. Actives seulement si le but est "voix independantes" : unissons, quintes et octaves paralleles et cachees,
   mouvement semblable. Si le but est la fusion (psytrance, rock, EDM), elles s'inversent.
3. Eteintes par defaut, stylistiques, que Huron ne derive pas : doublures, intervalles melodiques augmentes, fausses
   relations, direction des notes a tendance, restriction aux voix extremes.

Deux lignes de son tableau restent a relire. Les travaux empiriques posterieurs n'ont pas ete ouverts.

### Constantes corrigees

- Rugosite de Sethares : la premiere passe se trompait a trois endroits. Son code utilise le minimum des amplitudes
  (pas le produit), un facteur 5 et l'exposant -3,51.
- Modele de consonance de Harrison et Pearce : quatre termes, coefficients releves ; l'harmonicite est leur modele
  de 2018, pas celui de Milne.
- Profils de Krumhansl et Kessler : les 24 valeurs rappelees sont celles du code de music21. Table d'origine non vue.
- Regles de Lerdahl (distance entre accords, tension de surface, attraction melodique) : completes, mais lues dans
  des reprises, pas dans le livre. Niveau "theorie d'un auteur".
- Brevet US 12198663 : une seule revendication independante, qui porte sur la variation modulee d'un morceau
  existant (decoupage, regroupement, affectation de tonalites par contraintes). Plus etroit que son titre. Un graphe
  de tonalites ou une recherche d'accords pivots n'est pas ce qu'elle decrit. Lecture factuelle.

### Fonction et emotion

La conclusion de la premiere passe tient, a titre provisoire : aucun lien etabli entre tonique, sous-dominante ou
dominante et une emotion precise. Une etude sur les cadences (Smit et al. 2020) n'a pas pu etre ouverte. Les
etiquettes de fonction restent sans etiquette d'emotion.

### Musiques electroniques

- Forme : premiere source mesuree, Raveform (2026, 1 423 morceaux) : intro, montee, drop, breakdown, cooldown, outro ;
  section type de 16 mesures ; frontieres sur des multiples de 4 ou 8 mesures.
- Trance : Agres et al. 2017, boucles de 8 accords sur 16 mesures, plaisir en U inverse selon la surprise. C'est le
  seul appui mesure du critere "tension et surprise" pour l'electronique.
- Psytrance : aucune mesure de corpus trouvee. Tout est convention de praticiens (basse sur les trois doubles entre
  les kicks, phrygien et phrygien majeur pour la Goa ancienne, 130 a 160 BPM selon les sources). Le profil de Fx
  reste donc du savoir de Fx, affiche comme tel.

### Live

- Confirme par l'aide d'Ableton : deux pistes, "MIDI From" = piste du plugin, seconde liste = nom du plugin,
  Monitor In. Live fusionne les canaux. Rien de nouveau dans les notes de Live 12 ni de la beta de Live 13.
- Live n'a pas d'emplacement pour un effet MIDI tiers avant un instrument : Compost reste un instrument.
- "Toutes les instances dans le meme processus" ne repose sur aucun texte d'Ableton : c'est ce que l'essai verifie.
- Clips adaptatifs : possible par le Live Object Model. Les notes d'un clip sont observables et ont des identifiants
  stables (Live 11 et plus). Un petit device Max for Live peut surveiller les clips generes, signaler les retouches
  a la main et appliquer les reparations. Le SDK d'extensions d'Ableton ne convient pas (beta, Suite, pas de
  surveillance).

### Donnees et licences

- Utilisables pour des tables livrees : McGill Billboard (CC0), Groove MIDI (CC BY 4.0).
- Rock Corpus : CC BY 4.0. Les dossiers A et E se contredisaient ; tranche le 2026-12-01 en relisant la page
  d'accueil du corpus (fin de la section "The Corpus"). Le dossier A avait manque la phrase.
- Exclus : Jazz Harmony Treebank, Dilemmadata, RWC (non commerciaux), Distant Listening Corpus (licences
  contradictoires), BiMMuDa et Yale-Classical Archives Corpus (aucune licence), The Session (interdit tout
  traitement par un modele de langage), archive Scala (aucune licence), SymbTr et corpus CompMusic (non commerciaux).
- music21 n'a plus de module de critique expliquee : il ne donne que des detections. Les explications sont a nous.

## Ce qui reste a lire

Huron (les cinq regularites melodiques, Sweet Anticipation), Temperley 2008 (parametres), la regle exacte de syncope
de Longuet-Higgins et Lee, Smit et al. 2020, les tables de transition de Tymoczko et Huron, Aittoniemi 2012 et
Charles 2020 sur la psytrance, les textes sous droits (Cohn, Forte, Messiaen, Russell, Levy, Schoenberg, Lerdahl),
les prix de plusieurs outils, le glisser-deposer vers la Session et l'Arrangement sous Windows.
