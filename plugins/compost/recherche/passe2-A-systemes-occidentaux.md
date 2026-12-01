# Pass 2 - A - Catalogue of Western theoretical systems of pitch and harmony

## 1. Scope and method

- Scope: 13 Western systems of pitch/harmony as "system cards" for the Compost engine, plus the NOT VERIFIED items of dossier3 that fall in this scope (Tymoczko map, modulation taxonomy, Lerdahl distances, Messiaen, Forte, Xenakis, spectral, chord-scale, negative harmony, Cohn) and US patent 12198663. Date: 1 Dec 2026.
- Method: web search + page fetch + direct download and text extraction of PDFs. About 47 tool calls (slightly over the 45 target). Every URL below was opened in this session unless the line says "seen in search only".
- Limits: most primary books (Schoenberg, Levy, Russell, Messiaen, Forte, Lerdahl 2001, Cohn, Tymoczko 2011, Biamonte, Doll) are not openly readable; their content is confirmed through open secondary sources, and each such line says so. Lines marked "computed here" are mathematical facts I checked with a short script (exhaustive enumeration mod 12), not readings of a source.

Status vocabulary: CONFIRMED / CORRECTED / STILL NOT VERIFIED. "CONFIRMED (secondary)" = confirmed by an opened source that reports the primary text, primary not opened.

## 2. Findings

### 2.1 US patent 12198663 (factual reading only, no legal conclusion)

- CONFIRMED - Title: "Computer-based systems, devices, and methods for generating aesthetic chord progressions and key modulations in musical compositions". Assignee (original and current): Obeebo Labs Ltd. Inventor: Colin P. Williams. Application US 17/361,414 filed 2021-06-29, granted 2025-01-14 as US12198663B2. Priority date 2020-06-29 (provisional 63/045,780). Status shown by Google Patents: active, adjusted expiration 2043-10-07 (Google states this is an assumption, not a legal conclusion) - https://patents.google.com/patent/US12198663B2/en
- CONFIRMED - 4 claims, only claim 1 is independent. Claim 1 in one paraphrased sentence: a computer-implemented method that makes a variation of an existing composition containing a key modulation by (a) cutting the piece into segments, (b) automatically clustering similar segments, (c) solving a constraint satisfaction problem in which every segment gets a key, segments of one cluster get the same key, adjacent segments get keys linked by a transition allowed by a key-progression model, and at least one adjacent pair gets a key-to-key transition different from the original, then (d) generating the variation - https://patents.google.com/patent/US12198663B2/en
- CONFIRMED - Dependent claims 2-4 narrow "allowed transition" to: keys adjacent in a key graph (2), keys sharing a pivot-chord relationship (3), keys sharing a common chord (4) - https://patents.google.com/patent/US12198663B2/en
- CORRECTED - The first pass described it as a patent "on generating chord progressions and key modulations". The granted claims are narrower than the title: they cover re-keying the segments of an existing composition through segmentation + clustering + CSP. No granted claim reads on a chord-progression generator as such. The related family member US 17/361,594 (music synchronised to video) is listed as abandoned - same URL.

### 2.2 Tymoczko's chord map by descending thirds

- CONFIRMED (secondary) - The model is Figure 7.1.1, p. 227 of A Geometry of Music. Chords are laid out so that they descend by third from left to right, with V at the far right; a progression may move right by any distance but may come back left only along the drawn arrows; a secondary dominant may be inserted before any major or minor triad and a root-position V may be preceded by a cadential six-four. Tymoczko treats falling thirds as more basic than falling fifths (a falling fifth = two falling thirds) - Hasegawa, "New Approaches to Tonal Theory", Music & Letters 93/4, author copy: https://hasegawa.research.mcgill.ca/pdf/Hasegawa-New_Approaches_to_Tonal_Theory_2013.pdf
- CONFIRMED (secondary) - Hook's MTO review describes chapter 7 as a grammar of functional harmony built on the diatonic circle of thirds - https://mtosmt.org/issues/mto.11.17.3/mto.11.17.3.hook.php
- STILL NOT VERIFIED - The exact left-to-right order "I - vi - IV - ii - vii° - V" and the exact set of leftward arrows. The order follows arithmetically from "descending thirds, V last" if the chain starts on I, but the figure itself was not seen. Tried: Hook review, Hasegawa review, Tymoczko's site pages, a Tymoczko lecture PDF (image-only).
- Hasegawa also notes a limit: unlimited rightward jumps do not guarantee close voice leading, so the map is a syntax model, not a voice-leading model (same URL).

### 2.3 Textbook taxonomy of modulation

- CONFIRMED - Closely related keys = signatures within one accidental (plus relatives). Tonicization vs modulation: a modulation is longer-term and is clearest when confirmed by a cadence in the new key; "extended tonicization" is the grey zone. Pivot-chord procedure: list the triads of both keys, intersect, prefer pivots that are predominant in both keys. Direct modulation = phrase modulation (no pivot, typically at a phrase boundary) - Open Music Theory 2e, chapter by John Peterson: https://viva.pressbooks.pub/openmusictheory/chapter/extended-tonicization-and-modulation-to-closely-related-keys/
- CONFIRMED - Chromatic types named by OMT 2e: pivot via mode mixture (borrowed chord as pivot), diatonic chord reinterpreted as a mixture chord of the new key, common-tone modulation (one held pitch, typically between keys a third apart), enharmonic reinterpretation of a dominant seventh as a German augmented sixth (shift by a half step), reinterpretation of a diminished seventh (any member can act as root). Licence CC BY-SA 4.0 - https://human.libretexts.org/Bookshelves/Music/Music_Theory/Open_Music_Theory_2e_(Gotham_et_al.)/05%3A_Chromaticism/5.06%3A_Chromatic_Modulation
- CONFIRMED - A second textbook names three types without pivot chord: direct (phrase), common-tone, sequential - Hutchinson, Music Theory for the 21st-Century Classroom: https://musictheory.pugetsound.edu/mt21c/ModulationsWithoutPivotChords.html (licence: the table of contents lists a GNU FDL appendix; not read, treat as unclear).
- CORRECTED - The first pass listed "chromatic mediant" as a modulation type. In the sources opened it is a key relation (keys a third apart) reached by common-tone modulation, not a technique of its own. Sourced list for the engine: pivot chord (diatonic), pivot via mixture, common-tone, enharmonic (V7 = Ger+6; dim7), sequential, direct/phrase. Evidence level B.

### 2.4 Lerdahl: chord distance and regional distance

- CONFIRMED (secondary) - Full rule: delta(x, y) = i + j + k, with i = steps between the two regions on the chromatic circle of fifths, j = steps between the two chords on the diatonic circle of fifths, k = number of pitch classes in the basic space of y that are distinct from those of x; basic space levels = chromatic, diatonic, triadic, fifth, root. Source cites Lerdahl and Krumhansl 2007 pp. 330-331 - E. Wagner, "Cognitive Models of Tonal Tension" (2014 student paper, Univ. of Amsterdam): https://zenodo.org/records/887020/files/11799349_Modeling_Musical_Tension.pdf
- CORRECTED - That Zenodo file is NOT Lerdahl and Krumhansl 2007 as the first pass assumed; it is Wagner's survey. The primary article and Lerdahl 2001 remain unopened.
- CONFIRMED (secondary) - Regional distance = shortest arc on the regional circle of fifths, after converting a minor key to its relative major (or the reverse) so both keys are of the same mode. The sum delta = region + chord + basic-space applies directly only between "related" keys: from a major key {I, i, ii, iii, IV, V, vi}, from a minor key {i, I, bIII, iv, v, bVI, bVII}. Distant keys are handled as a chain of moves through related keys (e.g. C major to D major via G major) - Yamamoto, master's thesis, JAIST, "Harmony Analysis based on Tonal Pitch Space": https://dspace.jaist.ac.jp/dspace/bitstream/10119/17164/5/paper.pdf
- CONFIRMED (secondary) - Surface tension rule reported from Lerdahl and Krumhansl 2007 p. 334: T_diss = f + g + h, f = 1 if the melody note is not the chord root, g = 2 if the chord is inverted, h = sum over non-harmonic tones (seventh 1, diatonic non-chord tone 3, chromatic non-chord tone 4) - Wagner, same URL.
- STILL NOT VERIFIED - "I to V = 5" as a printed example. It follows from the rule (i = 0, j = 1, k = 4; my calculation) but I did not read it in a source. Reported fits to listener data also not read.
- CONFIRMED - de Haas, Veltkamp and Wiering 2008 use the within-key form d(x, y) = j + k - https://zenodo.org/records/1418069/files/HaasVW08.pdf

### 2.5 Messiaen, Forte, Xenakis, spectral, chord-scale, negative harmony, Cohn

- CONFIRMED (secondary) - Messiaen's seven modes as semitone patterns: 1 = 2-2-2-2-2-2; 2 = 1-2 x4; 3 = 2-1-1 x3; 4 = 1-1-3-1 x2; 5 = 1-4-1 x2; 6 = 2-2-1-1 x2; 7 = 1-1-1-2-1 x2. Reference given: Technique of my Musical Language, Satterfield translation, Leduc 1956, p. 58 - https://en.wikipedia.org/wiki/Mode_of_limited_transposition
- CONFIRMED (M, computed here) - Sizes 6, 8, 9, 8, 6, 8, 10 notes; distinct transpositions 2, 3, 4, 6, 6, 6, 6. All seven patterns sum to 12.
- CONFIRMED (secondary) - Forte number = (cardinality)-(rank in Forte's list) assigned to the prime form of each set of 3+ pitch classes in The Structure of Atonal Music (1973); sets with the same Forte number share an interval vector, and Z-related sets share a vector while being different classes; two prime-form algorithms exist (Forte's and Rahn's) and disagree on a few sets (e.g. 6-31) - Wikipedia "Forte number" (raw wikitext opened): https://en.wikipedia.org/w/index.php?title=Forte_number&action=raw
- CONFIRMED - Interval-class vector procedure (normal form, tally the interval class of every pair, six entries in angle brackets; check total = number of pairs) and set class = sets related by transposition or inversion, named by prime form - Open Music Theory 2e, Hughes and Lavengood: https://viva.pressbooks.pub/openmusictheory/chapter/interval-class-vectors/
- CONFIRMED (M, computed here) - Under transposition + inversion there are 224 set classes for cardinalities 0-12 and 208 for cardinalities 3-9 (12, 29, 38, 50, 38, 29, 12). Diatonic vector = <254361> (also given by Wikipedia "Interval vector"). There are 23 groups of Z-related classes in cardinalities 3-9 (1 tetrachord pair: 4-Z15/4-Z29, both <111111>; 3 pentachord, 15 hexachord, 3 heptachord, 1 octachord).
- CONFIRMED - Xenakis sieve: residual class = modulus + shift, written M@S in Ariza's notation (3@0 = ..., 0, 3, 6, ...); classes are combined with union (|), intersection (&) and complement (-), with brace groups; example given for the major scale: {-3@2&4}|{-3@1&4@1}|{3@2&4@2}|{-3@0&4@3}; Xenakis described sieves in at least six texts between 1965 and 1990 and applied them to pitch and rhythm; reference implementation sieve.py in athenaCL - Ariza's own MIT OpenCourseWare lecture notes (21M.380, 2010): https://ocw.mit.edu/courses/21m-380-music-and-technology-algorithmic-and-generative-music-spring-2010/a2cee3d433c13ac541764ac0c7802497_MIT21M_380S10_lec13.pdf
- CONFIRMED - music21.sieve is an object model of the Xenakis sieve: Sieve, Residual, CompressionSegment (point set to sieve string), PitchSieve, output formats integer / binary / width / unit, period() - https://www.music21.org/music21docs/moduleReference/moduleSieve.html
- STILL NOT VERIFIED - Ariza 2005 article itself (Computer Music Journal 29(2)): the author's PDF link failed and the Project MUSE copy is paywalled (seen in search only). Page range not confirmed.
- CONFIRMED - Fineberg, "Guide to the Basic Concepts and Techniques of Spectral Music", Contemporary Music Review 19(2), 2000, pp. 81-113. Formulas: harmonic partial f(n) = n*f0; distorted spectrum f(n) = f0 * n^x (x > 1 stretched, x < 1 compressed); frequency shifting f(n) = n*f0 + s; FM f = c +/- i*m for i = 0..index, negative results folded to positive; ring modulation = all sums and differences of the partials of two spectra (2*n1*n2 tones); rounding to the 24- or 48-step octave (quarter tones by default, eighth tones in slow tempo, semitones in fast tempo or for keyboards); virtual fundamental = approximate greatest common divisor of the partials within a tolerance, used as an informal harmonicity measure - https://music.arts.uci.edu/abauer/5.4/readings/Fineberg_Basics_Spectral.pdf (course-reading copy of a copyrighted article; cite the journal, do not redistribute).
- CONFIRMED - Chord-scale theory as taught: each chord of a progression is paired with a scale; mapping given: m7 = dorian / phrygian / aeolian, maj7 = ionian / lydian, 7 = mixolydian, m7b5 = locrian; the Roman numeral (role in the key) picks among candidates. Basis credited to Russell's Lydian Chromatic Concept (1953/2001); popularised by Aebersold, Baker, Coker. Stated limits: no voice leading between chords, no account of bebop/blues chromaticism, anachronistic for 1920-50 repertoire - Open Music Theory 2e, John Kocur: https://viva.pressbooks.pub/openmusictheory/chapter/chord-scale-theory/
- CONFIRMED (secondary) - Russell derives the Lydian scale by stacking six fifths above the "Lydian tonic" (C G D A E B F#) and builds the system on its "tonal gravity" - https://en.wikipedia.org/w/index.php?title=Lydian_Chromatic_Concept_of_Tonal_Organization&action=raw
- CORRECTED - Nettles and Graf: the OMT chapter cites "The Chord Scale Theory & Jazz Harmony" with the date 2015; the 1997 date of the first pass was not confirmed by any page opened. "Avoid notes" are not defined on the OMT page; that rule stays unsourced.
- CONFIRMED (secondary) - Negative harmony: reflection of every pitch about an axis tied to tonic and dominant; in C the reflection point lies between Eb and E; major becomes minor and rising becomes falling. Levy's book does not use the term "negative harmony"; the name comes from Steve Coleman and was popularised by Jacob Collier. Lineage: Zarlino, Tartini, Riemann's dualism; the undertone grounding is contested. No empirical study is cited - https://en.wikipedia.org/wiki/Negative_harmony
- CONFIRMED (M, computed here) - "Axis between tonic and dominant" and "midpoint between Eb and E in C" are the same map: p -> (2t + 7 - p) mod 12 for tonic pitch class t. In C: C<->G, D<->F, E<->Eb, A<->Bb, B<->Ab, F#<->Db. C major scale -> {G, F, Eb, D, C, Bb, Ab}, i.e. the notes of C natural minor (Aeolian); C major triad -> C minor triad; G7 -> {C, D, F, Ab} (Dm7b5 = Fm6). The Wikipedia article leaves the two descriptions unreconciled; they agree.
- CONFIRMED - Levy, A Theory of Harmony, ed. Siegmund Levarie, SUNY Press; current edition January 2024 with a new introduction by Paul Wilkinson; chapters include Polarity, The Triad, Tonal Functions of Triads. Sold, not open access - https://sunypress.edu/Books/A/A-Theory-of-Harmony3
- CONFIRMED - P, L, R: each keeps two common tones and flips mode; P and L move one voice by a semitone, R by a whole tone. Tonnetz: fifths on one axis, major thirds and minor thirds on the two diagonals; each operation flips a triangle about one edge. PL cycle closes after 6 chords (hexatonic), RP cycle after 8 (octatonic). S (slide, C to C#m), N (Nebenverwandt, C to Fm), H (hexatonic pole, C to Abm). Any two triads are at most 5 steps apart - Open Music Theory 2e, Bryn Hughes, CC BY-SA 4.0: https://viva.pressbooks.pub/openmusictheory/chapter/neo-riemannian-triadic-progressions/
- CONFIRMED (secondary) - Bibliography: Cohn, "Maximally Smooth Cycles, Hexatonic Systems...", Music Analysis 15(1), 1996, 9-40; Cohn, "Neo-Riemannian Operations, Parsimonious Trichords, and their Tonnetz Representations", Journal of Music Theory 41(1), 1997, 1-66; Cohn, "An Introduction to Neo-Riemannian Theory", JMT 42(2), 1998, 167-180; S attributed to Lewin 1987, N to Cohn 2000 - https://en.wikipedia.org/w/index.php?title=Neo-Riemannian_theory&action=raw and the music21 source docstring: https://raw.githubusercontent.com/cuthbertLab/music21/master/music21/analysis/neoRiemannian.py
- CONFIRMED (M, computed here) - With a triad written (root r, quality): P(r,M) = (r,m); R(r,M) = (r+9,m), R(r,m) = (r+3,M); L(r,M) = (r+4,m), L(r,m) = (r+8,M). S = LPR, N = RLP, H = PLP = LPL (the two sources give different words for H; both give C -> Abm). LR cycle has length 24 (all triads).
- STILL NOT VERIFIED - Cohn 1997 and Audacious Euphony (OUP 2012) themselves: paywalled, not opened.

### 2.6 Licences and openness (reading, not legal advice)

- CONFIRMED - music21: BSD 3-Clause, copyright Michael Scott Asato Cuthbert 2006-2026 - https://raw.githubusercontent.com/cuthbertLab/music21/master/LICENSE
- CONFIRMED - OpenMusic: GPL v3 (LICENSE file and README); built with LispWorks, a commercial Lisp, so the sources are GPL but the toolchain is not free - https://raw.githubusercontent.com/openmusic-project/openmusic/master/LICENSE and https://raw.githubusercontent.com/openmusic-project/openmusic/master/README.md . FLAG: GPL v3 is copyleft; reading the code for ideas is fine, copying code into Compost would bind Compost to GPL-compatible terms.
- CONFIRMED - Open Music Theory 2e: CC BY-SA 4.0 (share-alike: FLAG if text or figures are copied into the plugin's documentation) - https://viva.pressbooks.pub/openmusictheory/chapter/neo-riemannian-triadic-progressions/
- CONFIRMED - Temperley and de Clercq rock corpus site (RS 200, versioned annotations, downloadable files) shows no licence or terms statement on its front page - http://rockcorpus.midside.com/ . FLAG: unclear, ask the authors before bundling data.
- CONFIRMED - Tagg, Everyday Tonality II (Mass Media Scholars Press, 2014-21, 600 pp.): PDF delivered against a donation (minimum 5.95 GBP). Not openly readable - https://tagg.org/mmmsp/EverydayTonalityInfo.htm
- CONFIRMED - Public-domain scans exist on archive.org for Rameau's Traité (1722; items traitdelharmon00rame, traitdelharmonie00rame), Riemann's Harmony Simplified (English edition, 1896; item cu31924022305357) and Fux's Gradus (1725 Latin, 1742 German). Listing opened through the archive.org search API; the scans were not paged through - https://archive.org/advancedsearch.php?q=title%3A%28harmony+simplified%29+AND+creator%3Ariemann&fl%5B%5D=identifier&fl%5B%5D=year&rows=5&output=json (my query was a longer OR of five titles; item pages: https://archive.org/details/cu31924022305357 etc. not opened one by one).
- CONFIRMED - Schoenberg's Structural Functions of Harmony (1954; rev. 1969) and Mann's Fux translation (1971) appear on archive.org only as lending-library items (same listing). Xenakis's Formalized Music has one upload tagged "public domain mark", which is doubtful for a 1971/1992 book: FLAG, do not rely on it.
- STILL NOT VERIFIED - Open-access status of Doll, Hearing Harmony (Univ. of Michigan Press, 2017): the Fulcrum page opened (https://fulcrum.org/concern/monographs/5h73px11w?locale=en) and carries an open-access feedback banner, but I could not read a licence line. Biamonte 2010: the McGill repository link returned an application shell, not the paper. Nobile's articles: not opened.

## 3. System cards

Generic model referred to below (from dossier3, section 8): pitch system = tuning + scale + degree weights + chord-building rule; per-style "function" object = labels by scale-degree content + transition table.

### Card 1 - Rameau, basse fondamentale

- Source: Traité de l'harmonie réduite à ses principes naturels, 1722. Public-domain scans on archive.org (listing opened, see 2.6). Rules below come from the modern computational reading already verified in the first pass (Tymoczko 2003 after Meeus: https://dmitri.mycpanel.princeton.edu/files/publications/tonaltheories.pdf), not from the Traité itself.
- Primitives: chord = stack of thirds reduced to a root (inversions are the same chord); fundamental bass = the sequence of roots, distinct from the sounding bass; relation = interval between successive roots.
- Rules (computable): (1) root-finding = reorder chord tones into thirds, lowest is the root; (2) progression filter on root motion: "dominant" motions = down a fifth, down a third, up a second; the reverse motions are marked/penalised.
- Explains well: inversion equivalence, cadence as falling-fifth root motion. Silent or weak: I-V-I and I-IV-I both being normal (the first-pass source finds the pure root-motion model too restrictive), chromaticism, voice leading, rhythm.
- Computability: trivially computable once the root-finding rule for ambiguous chords (added sixth, sevenths) is chosen.
- Evidence: B (named tradition); the root-motion asymmetry has corpus support, level A, in Tymoczko 2003 (74% "dominant" motions in Bach chorales, already in dossier3).
- Implementations: music21 chord root(), roman module (BSD-3) - https://www.music21.org/music21docs/moduleReference/moduleRoman.html (page fetched; root algorithm not reviewed).
- Fit: fits fully. Chord-building rule = stacked thirds; transition table indexed by root interval instead of by chord pair (a 7-entry vector, cheaper than a 7x7 matrix). Needs: a "root" attribute on every chord object.

### Card 2 - Riemann and Funktionstheorie

- Source: Vereinfachte Harmonielehre, 1893; English "Harmony Simplified", 1896, public-domain scan (archive.org item cu31924022305357, listing opened). Modern German practice: de la Motte, Harmonielehre 1976 (not open). Facts below from https://en.wikipedia.org/w/index.php?title=Function_(music)&action=raw
- Primitives: three functions T, S, D (capital = major, lower case = minor); each function has a main triad plus two substitutes a third below and a third above: Parallel (p/P = the relative triad) and Gegenklang or Leittonwechselklang (g/G).
- Rules (computable): label(chord) = function letter of the primary triad it derives from + suffix. In neo-Riemannian terms Parallel = R, Gegenklang = L (my mapping, M): in C major T = C, Tp = Am, Tg = Em; S = F, Sp = Dm, Sg = Am; D = G, Dp = Em, Dg = Bm (not diatonic). So vi and iii are each ambiguous (Tp/Sg, Tg/Dp); the source also notes VI in minor is sP or tG. Riemann's own dualism (minor as inverted major) has been dropped by recent German theorists (same source).
- Explains well: substitution classes, mixture as change of letter case, why I-IV-V-I is the model progression. Silent: order of chords inside a function, sequences by fifths (the Stufentheorie strength), anything non-triadic. First-pass corpus evidence: V/vii and ii/IV group well, iii and vi do not fit Riemann's placement.
- Computability: computable with choices (the ambiguous labels need context: previous/next function).
- Evidence: B; dualism C.
- Implementations: music21 roman module exposes a functionalityScore and Roman numerals but no T/S/D label object that I could see on the page (https://www.music21.org/music21docs/moduleReference/moduleRoman.html). No open Funktionstheorie labeller verified.
- Fit: fits the "function object" exactly, with one extension: a label is (function, variant, mode-case), and one chord may carry several candidate labels. The transition table should be over functions (3x3) with a second-level choice of variant.

### Card 3 - Roman numerals / Stufentheorie

- Source: Kirnberger 1774 (earliest use), Vogler, Gottfried Weber, Versuch einer geordneten Theorie der Tonsetzkunst, 1817-21 (upper/lower case for major/minor, degree sign for diminished); Viennese line Sechter - Schenker - Schoenberg. Open summary: https://en.wikipedia.org/w/index.php?title=Roman_numeral_analysis&action=raw and the Function article above. Weber's text is public domain by age; no scan was opened.
- Primitives: scale degree as chord root (I..VII), quality by case, figures for inversion, applied chords (V/x).
- Rules (computable): numeral = (root pc - tonic pc) mapped to scale degree + alteration + quality + inversion figure. Stufentheorie model progression = the cycle of descending fifths I-IV-VII-III-VI-II-V-I (Agmon, quoted in the Function article).
- Explains well: sequences, per-degree behaviour, portability across keys. Silent: why chords group, chromatic chords without a clear root, non-tertian chords.
- Computability: trivially computable given key and chord; key finding is the hard part (handled elsewhere in the engine).
- Evidence: B; per-degree transition frequencies are A where a corpus exists.
- Implementations: music21.roman (romanNumeralFromChord, secondary numerals, Neapolitan test), BSD-3 - https://www.music21.org/music21docs/moduleReference/moduleRoman.html ; RomanText format (first pass).
- Fit: this is the native symbol layer of the generic model (degree-relative symbols). Nothing missing.

### Card 4 - Schoenberg, regions and monotonality

- Source: Structural Functions of Harmony, 1954, rev. ed. Stein 1969 (Norton). Not open (archive.org lending only). Facts from Fernandes, arXiv 2501.02642: https://arxiv.org/pdf/2501.02642 and https://en.wikipedia.org/w/index.php?title=Monotonality&action=raw (cites p. 19).
- Primitives: one tonality per piece; what others call keys are "regions" of it, named relative to the tonic (T, D, SD; relative-minor side sm, m, dor; parallel-minor side t, v, sd; more remote ones further out).
- Rules (computable): the chart of regions is a 2-D grid - one axis is the circle of fifths, the other goes relative minor / major / parallel minor. Region distance = grid distance; a move between regions needs at least one chord common to both (reported from p. 22). Single horizontal or vertical steps are the smooth moves.
- Explains well: long-range key planning, why tonicizations do not destroy the home key, distance between keys. Silent: chord-to-chord syntax inside a region (he uses root progressions - "strong / ascending, descending, superstrong" - NOT VERIFIED here), rhythm, non-tonal music.
- Computability: computable with choices (grid weights; the five classes of relationship were not confirmed in an opened page).
- Evidence: B/C (one author's systematisation, widely taught).
- Implementations: Fernandes's "Harmonizer" uses the chart as a 2-D array (paper opened; code and licence not checked).
- Fit: outside the function object, inside the key layer: region = (tonic offset, mode) relative to the home tonic. Requires the engine to keep a persistent home tonic and express every local key relative to it - a "key graph" object beside the per-style function object. Close cousin of Lerdahl's regional space (2.4).

### Card 5 - Neo-Riemannian theory

- Source: Cohn 1996, 1997, 1998; Audacious Euphony 2012 (all paywalled). Open teaching text: OMT 2e (CC BY-SA), see 2.5.
- Primitives: the 24 major/minor triads as objects; relation = operation on a triad, no tonic.
- Rules: P, L, R as maps on (root, quality) - formulas in 2.5; compounds S, N, H; cycles PL (6, hexatonic), RP (8, octatonic), LR (24); Tonnetz = lattice with axes fifth / major third / minor third; distance = shortest word in {P, L, R}, at most 5.
- Explains well: chromatic third relations, film-music and late-Romantic progressions, smooth voice leading between triads. Silent: tonic, function, cadence, seventh chords (extensions exist but are not standard), rhythm.
- Computability: trivially computable. One real choice: the cost metric. Counting common tones makes R closer than S or N; summing semitone motion ranks them differently (Wikipedia NRT page, 2.5).
- Evidence: M for the algebra; C/B as a theory of what composers do; no perceptual data read here.
- Implementations: music21.analysis.neoRiemannian (L, R, P, S, N, isNeoR, LRP_combinations, hexatonicSystem, chromatic mediants), BSD-3 - https://www.music21.org/music21docs/moduleReference/moduleAnalysisNeoRiemannian.html . A Rust path finder was seen in the first pass (not examined).
- Fit: does NOT fit "labels by scale-degree content" - there is no scale and no tonic. It fits as a second kind of transition model: a graph over chord objects with operation-labelled edges. The engine's function object therefore needs a variant "transition by operation" next to "transition by table". Mod-N generalisation needs a definition of "triad" in the tuning; not automatic.

### Card 6 - Jazz chord-scale theory

- Source: Russell, Lydian Chromatic Concept of Tonal Organization, 1953 (commercial, not open); Nettles and Graf, The Chord Scale Theory & Jazz Harmony (not open). Open teaching text: OMT 2e chapter by Kocur (2.5).
- Primitives: chord symbol (root + quality + tensions); scale = the pool of notes usable over that chord; relation chord -> list of candidate scales.
- Rules (computable): lookup table quality -> candidate scales (2.5), disambiguated by the chord's Roman numeral in the key (e.g. m7 as ii = dorian, as vi = aeolian, as iii = phrygian). Russell's ordering principle: scales ranked by distance from the Lydian scale built as a stack of fifths (2.5); the detailed "tonal order" list was not read.
- Explains well: note choice over a static chord, tensions, modal jazz. Silent (stated by the source): voice leading across chords, bebop/blues chromaticism, pre-1950 practice.
- Computability: trivially computable as a table; choices to make for ambiguous chords and for avoid notes (unsourced).
- Evidence: B (pedagogical convention); Russell's "tonal gravity" claim C.
- Implementations: music21.scale has concrete classes for the modes and symmetric scales (Dorian, Lydian, Octatonic, WholeTone, Scala import) - https://www.music21.org/music21docs/moduleReference/moduleScale.html ; no chord-to-scale table verified in an open library.
- Fit: fits well and adds one thing: the scale becomes a property of the chord event, not of the section. Model change: "scale" must be allowed at two levels (key-level and chord-level), and degree weights may be given per chord (chord tones > tensions > avoid).

### Card 7 - Negative harmony (Levy)

- Source: Levy, A Theory of Harmony, SUNY Press (first edition 1985 per first pass - date not re-read; current edition 2024). Not open. Facts from Wikipedia and my computation (2.5).
- Primitives: pitch class; tonic t; one involution.
- Rule: p -> (2t + 7 - p) mod 12 applied to every note of a chord or melody. Major <-> minor, V7 -> iv6-type chord, ascending <-> descending. In scale-degree terms it maps Ionian to Aeolian of the same tonic.
- Explains well: a systematic way to derive plagal/minor-subdominant substitutes. Silent: when to apply it, voice leading, which transformed chords work; no empirical support cited anywhere I opened.
- Computability: trivially computable.
- Evidence: M for the map; C for any claim that the result "functions" like the original.
- Implementations: none verified. It is a one-line function.
- Fit: it is a transformation of material, not a system: implement as an operator on (chord | melody, tonic). In mod-N: p -> (2t + g - p) mod N where g is the generator standing for the fifth; requires the tuning to name its "fifth". The function object can derive a "negative" transition table by relabelling degrees.

### Card 8 - Messiaen, modes of limited transposition

- Source: Technique de mon langage musical, Leduc 1944 (English 1956). In copyright, not open. Patterns from Wikipedia + computed check (2.5).
- Primitives: scale as a cyclic interval pattern that repeats inside the octave; transposition count.
- Rules: the seven patterns of 2.5; a mode is "of limited transposition" iff its pattern has a period dividing 12 other than 12 itself (M); number of transpositions = period in semitones. Generator for mod N: all step patterns whose period divides N properly.
- Explains well: colour pools with built-in symmetry, no leading tone, no single tonic. Silent: chord progression (Messiaen's own chord vocabulary is separate and was not opened), function.
- Computability: trivially computable.
- Evidence: M for the property; C/B for usage.
- Implementations: music21.scale WholeToneScale and OctatonicScale cover modes 1 and 2 (page above); modes 3-7 as custom interval lists. OpenMusic (GPL v3) has scale tools, not checked.
- Fit: fits "scale" directly (bitmask + period). Does not fit "degree weights": symmetry means no privileged degree, so weights must be allowed to be flat or user-set. No function object.

### Card 9 - Pitch-class set theory (Forte)

- Source: Forte, The Structure of Atonal Music, Yale 1973 (not open). Open: OMT 2e set-theory chapters (CC BY-SA), Wikipedia (2.5).
- Primitives: pitch class 0-11; unordered pc set; operations Tn (add n) and In (negate then add n); set class = orbit under Tn/In.
- Rules: normal form (most compact rotation), prime form (Forte or Rahn tie-break - they differ on a few classes, choose one and say which), interval-class vector (six counts), Z-relation (same vector, different class). Counts in 2.5: 208 classes for 3-9 notes, 23 Z groups.
- Explains well: classifying any sonority, similarity by interval content, complement relations. Silent: order in time, register, root, function, anything about what follows what.
- Computability: trivially computable (and exhaustively testable).
- Evidence: M; Forte numbering itself is a B convention (a naming table).
- Implementations: music21.chord.tables (Forte name, prime form, interval vector, Z partner, common names), BSD-3 - https://www.music21.org/music21docs/moduleReference/moduleChordTables.html . Note music21 names inversionally distinct forms with A/B suffixes by default.
- Fit: it is a descriptor layer, not a style. It fits the "chord" object as computed attributes and generalises to mod N (vector length = floor(N/2)); the DFT descriptors of the first pass are its continuous cousin. No transition table. Ship the class table generated by code, not copied from the book.

### Card 10 - Xenakis sieves

- Source: Xenakis, Formalized Music (1971; rev. 1992), in copyright; Ariza 2005 (CMJ, paywalled). Open: Ariza's MIT OCW notes and music21.sieve docs (2.5).
- Primitives: integer line (any unit: semitone, quarter tone, time unit); residual class M@S; sieve = logical expression over residual classes.
- Rules: evaluate the expression over an integer range z; period = lcm of the moduli involved; outputs as integer list, binary mask, widths (step sizes) or unit-interval floats; inverse problem (points -> sieve expression) is "compression" and has no unique answer.
- Explains well: non-octave-repeating scales, scales with very long periods, rhythmic patterns from the same object. Silent: hierarchy among the selected points, chords, progression.
- Computability: trivially computable forward; compression needs a heuristic.
- Evidence: M.
- Implementations: music21.sieve (BSD-3); athenaCL sieve.py (licence not checked).
- Fit: fits as a scale generator, and it breaks one assumption of the generic model: the scale's period need not be the octave (the tuning's period). The scale object needs its own period, independent from the tuning period. The same object should feed the rhythm engine.

### Card 11 - Spectral techniques

- Source: Grisey and Murail's own writings (not opened); Fineberg 2000 guide (copyrighted; course copy opened, 2.5).
- Primitives: frequency in Hz (not pitch class); spectrum = list of (frequency, amplitude); chord = a spectrum rounded to the playable grid.
- Rules: the formulas of 2.5 (harmonic, stretched/compressed, shifted, FM, ring modulation), then quantise to 12/24/48 steps per octave; virtual fundamental by approximate GCD as a harmonicity ordering; interpolation between two spectra as a process.
- Explains well: chord colour from acoustics, graded harmonicity/inharmonicity, slow transformations. Silent: syntax (it is described by its own practitioners as an attitude, not a closed technique - Wikipedia "Spectral music"), counterpoint, metre.
- Computability: trivially computable generators; choice of partials, register and rounding needs judgement.
- Evidence: M for the formulas; A for the acoustics behind harmonicity; C/B for compositional use.
- Implementations: OpenMusic (GPL v3, LispWorks toolchain) and its libraries (Esquisse etc. not checked).
- Fit: fits the "chord-building rule" slot (generator = function of a fundamental and parameters) and needs the non-12 output path (MTS-ESP / pitch bend) already planned. Does not fit degree-based labels: chords are not subsets of a scale. Needs frequency-domain chord objects next to degree-domain ones.

### Card 12 - Modes, hexachords, species counterpoint (brief)

- Source: Fux, Gradus ad Parnassum, 1725 (public-domain Latin and German scans on archive.org, listing opened; Mann's English translation 1971 is in copyright). Summary: https://en.wikipedia.org/w/index.php?title=Gradus_ad_Parnassum&action=raw
- Primitives: mode = final + ambitus + diatonic collection; interval classes consonant (perfect / imperfect) vs dissonant; a cantus firmus and added voices.
- Rules: five species as constraint sets on note-against-note ratios, dissonance treatment and motion types. The rule lists themselves were not re-read this pass (OMT's counterpoint chapters refused direct download); hexachord solmisation not covered.
- Explains well: line-against-line writing, dissonance as a controlled event. Silent: chords as objects, function, modulation.
- Computability: computable with choices (hard rules vs preferences; first pass covers the solver side).
- Evidence: B.
- Implementations: not checked this pass.
- Fit: scale + degree weights (final, reciting tone) fit; "chord-building rule = none"; the function object is replaced by cadence formulas (clausulae) and interval-succession constraints. Confirms that the transition model must be optional.

### Card 13 - Rock/pop modal and loop-based harmony

- Source: Temperley and de Clercq 2013, JNMR 42(3), 187-204 (author PDF opened: https://www.midside.com/publications/temperley_declercq_2013.pdf). Tagg, Everyday Tonality II (paid PDF). Biamonte 2010, Doll 2017, Nobile: not opened. OMT 2e has pop-harmony chapters (pentatonic harmony etc., seen in search only).
- Primitives: tonic + a pool of triads on modal degrees (bVII, bVI, bIII beside IV, V); the loop (a short chord cycle repeated) as the formal unit; melody may use a different scale than the chords.
- Rules with data (A): corpus of 200 songs from the Rolling Stone list, harmonic analyses by both authors (93.3% agreement); after I, the most frequent roots are IV, then V, bVII, VI; root motion is far less directional than in common-practice music; b7 is more frequent than 7 in melodies; two-cluster k-means gives a "major" and a "minor" profile, the minor one favouring b7 and 6 over 7 and b6; 41 of 194 songs are minor in melody but major in harmony; the union of the two pentatonics (1 2 b3 3 4 5 6 b7) is the second most common melodic collection; major/minor behaves as a continuum.
- Explains well: loops, plagal and bVII motion, modal mixture as the normal state. Silent: psytrance/EDM specifically (no corpus found, as in the first pass), production-driven harmony.
- Computability: trivially computable as tables; the tables are style data.
- Evidence: A for the statistics; B/C for the named theories (Tagg, Doll, Biamonte) which were not read.
- Implementations: rock corpus data (licence unclear, 2.6).
- Fit: fits the generic model best of all (per-style transition table + degree weights), with two additions: (1) separate degree weights for melody and for harmony ("melodic-harmonic divorce" is measurable: 41/194), (2) transition tables must not assume direction - a symmetric or loop-based model (set of loops + probabilities) is closer to the data than a T-S-D chain.

## 4. Still not verified

- Tymoczko Figure 7.1.1: exact chord order and arrow set (tried: two reviews, author site, lecture PDF).
- Lerdahl 2001 and Lerdahl and Krumhansl 2007 primary texts; the printed I-V = 5 example; fit statistics (tried: Zenodo copy = different paper; de Haas 2008; SMC 2021 paper; JAIST thesis).
- Ariza 2005 article text and page range (author PDF link failed; MUSE paywalled). athenaCL licence.
- Cohn 1997 and Audacious Euphony; Forte 1973; Messiaen 1944; Russell 1953; Nettles and Graf (date and content); Levy's own wording and first-edition date; Schoenberg's five classes of region relationship and his root-progression classes. All in copyright, none opened; only secondary confirmation.
- "Avoid note" definition in chord-scale theory: no opened source defines it.
- Rameau's and Riemann's rules against their own texts (scans exist, not read page by page). Weber/Vogler scans not opened.
- Fux species rule lists and hexachord system: not re-read (OMT pages returned HTTP 403 to direct download; only three OMT chapters were fetched through the page tool).
- Biamonte 2010, Doll 2017 (open-access status), Nobile: not opened. Tagg's content: behind donation.
- Rock corpus licence: no statement found on the site's front page.
- Tonnetz tools and OpenMusic library licences (Esquisse etc.), licence of Hutchinson's textbook: not read.
- Wikipedia throttled several requests (HTTP 429); "Chart of regions", "Tonnetz" and "Structural Functions of Harmony" pages were not obtained.

## 5. What this changes for the engine

1. Three kinds of "system" exist and should be three plug-in types, not one: (a) styles with syntax (Rameau, Riemann, Roman numerals, rock loops, chord-scale) -> function object; (b) generators of material (Messiaen modes, sieves, spectral formulas) -> scale/chord generators; (c) operators and descriptors (PLR, negative harmony, set classes, interval vectors) -> pure functions on chords. Only (a) needs a transition table.
2. The function object needs two transition back-ends: table over degree-relative symbols, and graph over chord objects with operation-labelled edges (neo-Riemannian). A third, "set of loops", is the natural form for rock/pop data.
3. Function labels must allow several candidates per chord with a suffix (Riemann: Tp/Sg, Tg/Dp); resolve by context, do not hard-code vi = T.
4. Add a key-layer object separate from the function object: home tonic + regions expressed relative to it, distance = grid/circle distance (Schoenberg chart, Lerdahl regional circle), "related keys" sets as given in 2.4, pivot = non-empty intersection of chord inventories. Modulation types to expose as tagged rules (B): diatonic pivot, mixture pivot, common-tone, enharmonic V7/Ger+6, enharmonic dim7, sequential, direct.
5. Scale needs its own period, independent of the tuning period (sieves), and may be attached to a chord event as well as to a section (chord-scale theory).
6. Degree weights must be optional/flat (Messiaen, sieves) and split into melodic weights and harmonic weights (rock corpus: 41 of 194 songs disagree in mode between melody and harmony).
7. Chord objects need two domains: degree-domain (subset of the scale) and frequency-domain (spectral generators, then quantised to the tuning). Root is an attribute required by Rameau-type rules and absent in set-theoretic ones: make it nullable.
8. Everything of level M (PLR maps, inversion map p -> 2t + g - p, set classes, interval vectors, limited-transposition test, sieve evaluation) should be generated by code and unit-tested by exhaustive enumeration, with music21 (BSD-3) as an oracle; do not copy tables from the copyrighted books. Declare which prime-form algorithm (Forte or Rahn) is used.
9. Patent 12198663: the only independent claim describes re-keying an existing piece via segmentation + clustering + constraint solving with a key-transition model. A feature of that exact shape (automatic "modulated variation" of a user's whole piece) is the one to show to someone qualified before building; a key graph or pivot-chord finder by itself is not what claim 1 recites. Factual reading only.
10. Licence hygiene: music21 BSD-3 is safe to use as test oracle or reference; OpenMusic is GPL v3; OMT is CC BY-SA (share-alike on copied text/figures); the rock corpus has no stated licence; Fineberg's PDF is a course copy of a copyrighted article.
