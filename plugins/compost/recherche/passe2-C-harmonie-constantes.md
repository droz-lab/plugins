# Second pass C - harmony, consonance, key and tension: constants and claims

## 1. Scope and method

- Scope: verify the numbers, formulas and claims on harmony, consonance, key finding and tension that the first pass (dossier3.md, nv.txt) recalled from memory, so they can become traceable constants in the C++ engine. Date: 1 Dec 2026.
- Method: web search, page fetch, and local text extraction (pdftotext) of open PDFs and source files. 46 tool calls. Each fact below carries the URL actually opened. "Secondary" means a later paper or source code restating the original, not the original itself.
- Blocked or unreachable this session: pmc.ncbi.nlm.nih.gov (browser check; worked around through the Europe PMC full-text API), web.archive.org (connection reset), Huron's Ohio State pages (TLS failure), journals.sagepub.com full text, the OJS mirror of Empirical Musicology Review (401), a Princeton-hosted Tymoczko PDF (403), the GitHub API for third-party repos (raw files were readable).

## 2. Findings

### 2.1 Key profiles (Krumhansl-Kessler and the others)

- CONFIRMED (secondary, source code) - the 24 Krumhansl-Kessler values recalled by the first pass are exactly those in music21: major 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88; minor 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 (class `KrumhanslSchmuckler`, alias `KrumhanslKessler`, method `getWeights`). Evidence A. https://raw.githubusercontent.com/cuthbertLab/music21/master/music21/analysis/discrete.py
- CONFIRMED - music21 states it took all its profiles from the Humdrum `keycor` manual page; that page attributes the default profile to the Krumhansl-Kessler probe-tone ratings and cites Krumhansl 1990 (Cognitive Foundations of Musical Pitch). https://extras.humdrum.org/man/keycor/
- STILL NOT VERIFIED against the primary table - the copy of Krumhansl and Kessler 1982 (Psychological Review 89(4), 334-368) that I opened shows the profiles as a graph (Figure 2, p. 343) in the part read (first 100,000 characters of 149,351); no numeric table was seen. Krumhansl 1990 was not opened. https://static1.squarespace.com/static/61509123dbba3159acb3709f/t/615093380580ec0880020ca5/1380667475029/KrumhanslKessler1982TracingPerceviedTonalOrg-SpatialRep-Keys.pdf
- CONFIRMED - other profiles shipped in the same file (same URL as first bullet), each as a `getWeights` method of a class:
  - `AardenEssen`: major 17.7661, 0.145624, 14.9265, 0.160186, 19.8049, 11.3587, 0.291248, 22.062, 0.145624, 8.15494, 0.232998, 4.95122; minor 18.2648, 0.737619, 14.0499, 16.8599, 0.702494, 14.4362, 0.702494, 18.6161, 4.56621, 1.93186, 7.37619, 1.75623. keycor cites Aarden's 2003 dissertation.
  - `BellmanBudge`: major 16.80, 0.86, 12.95, 1.41, 13.49, 11.93, 1.25, 20.28, 1.80, 8.04, 0.62, 10.57; minor 18.16, 0.69, 12.99, 13.34, 1.07, 11.15, 1.38, 21.07, 7.49, 1.53, 0.92, 10.21. keycor cites Bellman 2005 (CMMR).
  - `TemperleyKostkaPayne`: major 0.748, 0.060, 0.488, 0.082, 0.670, 0.460, 0.096, 0.715, 0.104, 0.366, 0.057, 0.400; minor 0.712, 0.084, 0.474, 0.618, 0.049, 0.460, 0.105, 0.747, 0.404, 0.067, 0.133, 0.330. keycor cites Temperley 2007, Music and Probability, p. 85.
  - `SimpleWeights` (Craig Sapp): major 2, 0, 1, 0, 1, 1, 0, 2, 0, 1, 0, 1; minor 2, 0, 1, 1, 0, 1, 0, 2, 1, 0, 0.5, 0.5.
- CONFIRMED - music21 is under a BSD-style licence (copyright Michael Scott Asato Cuthbert, redistribution in source and binary allowed with notice retained); I read only the head of the file, not the clause count. https://raw.githubusercontent.com/cuthbertLab/music21/master/LICENSE
- Note: a code comment in `BellmanBudge` says only one value differs from Krumhansl-Schmuckler; that comment is stale (all values differ). Do not rely on comments in that file.

### 2.2 Lerdahl: chord distance, basic space, tension rules

- CONFIRMED (two secondary restatements) - chord distance rule delta(x->y) = i + j + k, with i = number of regional circle-of-fifths steps needed to move the diatonic collection supporting x onto the one supporting y, j = number of chordal circle-of-fifths steps from x to y, k = number of distinctive pitch classes in the basic space of y compared with that of x. Evidence C (one author's theory) for the rule; partly A for its tested predictions. https://yorkspace.library.yorku.ca/xmlui/bitstream/10315/33626/2/Henry_Deborah_L_2017_PhD.pdf and https://zenodo.org/records/887020/files/11799349_Modeling_Musical_Tension.pdf
- CONFIRMED - worked values in that thesis: within a key, delta(I->V) = 1 + 4 = 5 and delta(I->vi) = 3 + 4 = 7; IV is also at 5 from I; with a change of region, delta(I/C -> i/d) = 1 + 2 + 7 = 10 and delta(ii/C -> i/d) = 1 + 0 + 1 = 2. The first pass's "I->V = 5" holds. (Same thesis URL.)
- CONFIRMED - basic space: five levels (chromatic, diatonic, triadic, fifth, root). For melodic attraction, anchoring strengths are 4 (root), 3 (other triad tones), 2 (other diatonic tones), 1 (chromatic tones), in the current configuration of the space. (Both URLs above.)
- CORRECTION OF PROVENANCE - the Zenodo file the first pass listed as "copy seen, binary, not parsed" is not the Lerdahl-Krumhansl article. It is a 2014 student paper, "Cognitive Models of Tonal Tension" (Eileen Wagner, University of Amsterdam), which restates the model with page references to the 2007 article. https://zenodo.org/records/887020/files/11799349_Modeling_Musical_Tension.pdf
- CONFIRMED (secondary) - surface tension rule: T_diss = +1 if the melody note is the 3rd or 5th of the chord (not the root), +2 if the chord is inverted (3rd or 5th in the bass), plus, per nonharmonic tone, +1 for a seventh, +3 for a diatonic nonharmonic tone, +4 for a chromatic nonharmonic tone. Evidence C; the thesis that restates it tested the inversion and melody values with 82 listeners. (Thesis URL above; the Wagner paper gives the same values and locates the rule at p. 334 of the 2007 article.)
- CONFIRMED (secondary) - melodic attraction: alpha(p1->p2) = (s2/s1) x (1/n^2), s = anchoring strengths, n = distance in semitones, p1 != p2 (undefined for n = 0). Worked values in the thesis: F->E 1.5, F->G 0.375, D->C 0.5, D->E 0.375 in I/C. Voice-leading attraction between two chords = sum of the attractions of the individual voices; the harmonic attraction rule divides that sum by the chord distance. (Thesis URL; Wagner paper for the harmonic attraction paraphrase.)
- CONFIRMED (secondary) - sequential tension T_seq(y) = delta(x_prec -> y); hierarchical tension T_loc(y) = delta(x_dom -> y), T_glob(y) = T_loc(y) + T_inh(x_dom), x_dom being the event that dominates y in the prolongational tree; surface tension is added to either. (Thesis URL.)
- STILL NOT VERIFIED - the fits (R2 per excerpt) reported by Lerdahl and Krumhansl 2007. The Wagner paper only says, without figures, that predictions and data overlapped well, that listeners heard tension more hierarchically than sequentially, and that attraction had to be included.
- CONFIRMED, with an inconsistency to flag - a later open-access model (Navarro-Caceres et al. 2020, tonal tension in the Tonal Interval Space) reports weights dissonance 0.402, hierarchical tension 0.246, tonal distance 0.202, voice leading 0.193 and says they sum to one; they sum to 1.043. Do not copy these as normalised weights. https://www.ebi.ac.uk/europepmc/webservices/rest/PMC7712964/fullTextXML

### 2.3 Tonal Interval Space

- CONFIRMED (authors' code) - symbolic weights {2, 11, 17, 16, 19, 7} and audio weights {3, 8, 11.5, 15, 14.5, 7.5}, for DFT coefficients k = 1..6 (`weight_sets` in class `TIV`; default data type is "audio"). Evidence: weights were tuned to empirical consonance and relatedness ratings, so A for the fit, C for the space. https://raw.githubusercontent.com/aframires/TIVlib/master/TIVlib/tiv.py
- CONFIRMED - the audio weights also appear in the TIV.lib paper, which defines the TIV as an L1-normalised, weighted DFT of the 12-bin chroma vector, keeping k = 1..6. https://arxiv.org/pdf/2008.11529
- CONFIRMED - TIV.lib licence: MIT, copyright 2019 Antonio Ramires. https://raw.githubusercontent.com/aframires/TIVlib/master/LICENSE
- STILL NOT VERIFIED in the 2016 JNMR article itself (Bernardes et al.), which was not opened; the symbolic weights are confirmed only through the authors' library.

### 2.4 Sethares dissonance curve; Plomp and Levelt

- CORRECTED - Sethares's own code uses, for each pair of partials: d = min(a1, a2) x [5 exp(-3.51 s df) - 5 exp(-5.75 s df)], with s = 0.24 / (0.0207 f_min + 18.96), f_min the lower frequency and df the difference. Three differences from the recalled form: the first exponent is -3.51 (not -3.5); the amplitude term is the minimum of the two amplitudes (not the product); both exponentials carry a factor 5 (C1 = 5, C2 = -5). The scaling s was recalled correctly. Evidence A (parametric fit of Plomp-Levelt data). https://sethares.engr.wisc.edu/comprog.html
- Mathematical consequence (M, my own calculation from those constants): the curve peaks at s df = ln(5.75/3.51)/(5.75 - 3.51) = 0.2203, where the bracket equals 0.899 for unit amplitudes. The nominal constant 0.24 is therefore not exactly the abscissa of the maximum.
- CONFIRMED - the demo on that page builds a dissonance curve from a 7-partial harmonic spectrum at 500 Hz with unit amplitudes, over ratios 1.01 to 2.3 in steps of 0.01. (Same URL.)
- Note: the amplitude term differs between Sethares's 1993 article, his book and his web code according to later literature; Harrison and Pearce describe Vassilakis 2001 and Weisser and Lartillot 2013 as having changed the amplitude dependence of Sethares's model. Decide one variant and name it. https://www.ebi.ac.uk/europepmc/webservices/rest/PMC7032667/fullTextXML
- STILL NOT VERIFIED - Plomp and Levelt 1965, maximum roughness near a quarter of the critical bandwidth. Sethares's two pages describe the experiment (sine pairs rated for consonance; dissonance zero at unison, rising to a maximum, then falling) without giving the fraction. https://sethares.engr.wisc.edu/consemi.html

### 2.5 Harrison and Pearce 2020, incon, Hutchinson-Knopoff, Milne

- CONFIRMED - the article groups consonance theories into interference between partials, periodicity/harmonicity, and cultural familiarity, and argues consonance comes from all three. Evidence A. https://www.ebi.ac.uk/europepmc/webservices/rest/PMC7032667/fullTextXML
- CORRECTED - the composite model has four terms, not three, and its harmonicity component is Harrison and Pearce's own 2018 model, not Milne's. Unstandardised coefficients (their Table 3): intercept 0.628434666589357; number of notes 0.422267698605598; interference (Hutchinson-Knopoff 1978 roughness) -1.62001025973261; periodicity/harmonicity (Harrison-Pearce 2018) 1.77992362857478; culture (corpus unfamiliarity) -0.0892234643584134. Consonance = intercept + sum of feature x coefficient. The authors advise setting the number-of-notes coefficient to zero outside the Bowling et al. 2018 dataset, and say rounding to about 3 significant figures is reasonable. (Same URL.)
- CONFIRMED - performance on the Bowling et al. 2018 chord ratings: composite r = .88 (95% CI .85 to .90); best single models, as partial correlations controlling for number of notes: interference .77, periodicity/harmonicity .72, cultural familiarity .72. On the dyad data compiled from seven historic studies the composite reaches r = .87 (CI .59 to .96). The model was fitted on the Bowling data, so the .88 is in-sample. (Same URL.)
- CONFIRMED - cultural model: chord types (pitch-class set relative to the bass) counted in the Billboard corpus (Hot 100 songs, 1958-1991, Burgoyne 2011); unfamiliarity = negative natural log of the chord type's count. (Same URL.)
- CONFIRMED - incon lists 17 models: gill_09_harmonicity, har_18_harmonicity, milne_13_harmonicity, parn_88_root_ambig, parn_94_complex, stolz_15_periodicity (periodicity/harmonicity); bowl_18_min_freq_dist, huron_94_dyadic, hutch_78_roughness, parn_94_pure, seth_93_roughness, vass_01_roughness, wang_13_roughness (interference); jl_12_tonal, har_19_corpus (culture); parn_94_mult (numerosity); har_19_composite. Default model is Hutchinson-Knopoff; example outputs: major triad 60-64-67 gives 0.1202426. https://raw.githubusercontent.com/pmcharrison/incon/master/README.md
- CONFIRMED - incon licence: MIT (DESCRIPTION says "MIT + file LICENSE", version 0.5.0; LICENSE.md is the MIT text, copyright 2018 Peter M. C. Harrison). The corpus package hcorp is a separate dependency whose licence I did not read. https://raw.githubusercontent.com/pmcharrison/incon/master/DESCRIPTION and https://raw.githubusercontent.com/pmcharrison/incon/master/LICENSE.md
- CONFIRMED (description only) - Hutchinson-Knopoff roughness: a pure-dyad interference model in the Plomp-Levelt line that sums contributions over all pairs of partials (not only neighbours); the original relies on a graph, and incon uses the algebraic approximation by Bigand, Parncutt and Lerdahl 1996. (Europe PMC URL above.) STILL NOT VERIFIED: the closed-form expression and its critical-bandwidth formula, which I did not extract.
- CONFIRMED (description only) - Milne's harmonicity model as implemented in incon: each pitch class is expanded to an idealised harmonic spectrum, spectra are added, blurred by a Gaussian (pitch uncertainty), then a harmonic template is swept across the result and the cosine similarity is taken at each position; the peak value is the harmonicity. incon calls it with method "peak" and roll-off parameter rho = roll_off x 0.75. https://raw.githubusercontent.com/pmcharrison/incon/master/R/models.R (description: Europe PMC URL above)
- STILL NOT VERIFIED - Milne, Sethares, Laney and Sharp 2011: the definition of spectral pitch-class similarity between two chords and its fitted parameters (number of harmonics, roll-off, smoothing width). The primary paper was not opened.

### 2.6 Huron 2001, "Tone and Voice" (Music Perception 19(1))

Open copy read in full for the derivation section: https://www.musanim.com/articles/Huron.ToneAndVoice.2001.pdf

- CONFIRMED - six core principles: (1) toneness, (2) temporal continuity, (3) minimum masking, (4) tonal fusion, (5) pitch proximity, (6) pitch co-modulation. Four auxiliary principles, presented as genre-defining options: (7) onset synchrony, (8) limited density, (9) timbral differentiation, (10) source location.
- CONFIRMED - the paper numbers its derived rules D1 to D23 and marks the non-traditional ones with square brackets. Thirteen traditional rules are reviewed at the start.
- CORRECTED versus the first-pass recall: (a) "avoid unisons more than octaves more than fifths" (D9) is a non-traditional rule in Huron's list; only "avoid unisons" (D6) is traditional. (b) The preference against similar and parallel motion in general (D16, D17) is non-traditional and comes from co-modulation alone. (c) The ban on parallel unisons, octaves and fifths (D21) needs tonal fusion AND co-modulation together. (d) The exposed/hidden intervals rule (D22) needs three principles: fusion, proximity and co-modulation.
- CONFIRMED - what the paper says it does NOT derive: chord-tone doubling rules (for example not doubling the leading tone), the ban on melodic augmented intervals, the ban on false relations (left to Huron 1993b); the usual restriction of the hidden-octaves rule to outer voices; and the sense of direction of tendency tones, since the account predicts voice leading would work equally well played backwards.

Table - traditional rule -> perceptual basis per Huron 2001 (rule numbers are Huron's)

| Voice-leading rule | Traditional? | Principle(s) | Suggested default |
|---|---|---|---|
| Registral compass F2-G5, centred near D4 (D2) | yes | Toneness (pitch clearest for complex tones roughly 80-800 Hz) | natural, on |
| Wider intervals between lower voices (D4) | yes | Minimum masking (critical bands) | natural, on |
| Spacing rule matters more when the whole chord is low (D5) | no | Minimum masking; Huron cites Huron and Sellmer 1992 as corpus support | natural, on |
| Avoid unisons between voices (D6) | yes | Tonal fusion | natural, on (for independent parts) |
| Avoid static octaves, then fifths (D7, D8, D9) | no | Tonal fusion, graded unison > octave > fifth | natural but weak; weight, not ban |
| Keep common tones in the same voice (D10) | yes | Pitch proximity | natural, on |
| Move by step when a tone cannot be held (D11); avoid wide leaps (C3) | yes | Pitch proximity (fission boundary about 2 semitones) | natural, on |
| Lengthen notes around a wide leap (D12) | no | Pitch proximity (temporal coherence boundary) | natural, optional |
| Move to the nearest chord tone (D13) | yes | Pitch proximity (competition between streams) | natural, on |
| No part crossing (D14) | yes | Pitch proximity; Huron cites his 1991 study of 105 Bach works | natural, on |
| No overlap (D15) | yes | Pitch proximity | natural, on |
| Avoid similar motion, and parallel more than similar (D16, D17) | no | Pitch co-modulation | natural, weak preference |
| Approach unison/octave/fifth by oblique motion, else by step (D18, D19) | no | Fusion + proximity | natural, weak preference |
| Avoid similar motion between two fused intervals (D20) | no | Fusion + co-modulation | natural, weak preference |
| No parallel unisons, octaves, fifths (D21) | yes | Fusion + co-modulation | natural IF the goal is independent voices |
| Hidden/direct octaves and fifths: one voice must step (D22) | yes | Fusion + proximity + co-modulation | natural IF the goal is independent voices |
| Hidden-octave rule applied only to outer voices | yes | not accounted for by the principles | stylistic, switchable |
| Stagger onsets when approaching a fused interval (D23) | no | Onset synchrony (auxiliary) + fusion | genre option |
| Use sustained tones with few gaps (D3); use pitched harmonic tones (D1) | no | Temporal continuity; toneness | natural, informational |
| Textural density (three or more parts, four typical) | yes | Linked to limited density (auxiliary): tracking errors rise beyond three voices of similar timbre. I did not read the numbered derivation | genre option |
| Consecutive (non-parallel) unisons, fifths, octaves | yes | Listed among the 13 traditional rules; derivation not located in the pages I read | unknown - check before classifying |
| Doubling rules (leading tone, chromatic tones) | yes | no perceptual derivation offered | stylistic, switchable |
| No melodic augmented intervals | yes | no perceptual derivation offered | stylistic, switchable |
| No false relations | yes | no perceptual derivation offered | stylistic, switchable |
| Resolution direction of tendency tones (leading tone up, seventh down) | yes | explicitly outside the account (no directionality) | stylistic or expectation-based, switchable |

- Evidence level: each principle rests on psychoacoustic experiments (A); the mapping principle -> rule is one author's deduction, supported by his own corpus checks on Bach (C, with A support for individual steps). Important condition stated by Huron: every rule is conditional on the goal of keeping parts perceptually independent; he says the paper is not meant to vindicate the traditional rules nor to restrict composition. If the goal is fusion (pads, power chords, planing), D6-D9 and D16-D22 invert.
- STILL NOT VERIFIED - later empirical work: Arthur and Huron 2016, "The direct octaves rule: testing a scene-analysis interpretation" (title seen in a search listing only), and Huron 2016, Voice Leading: The Science Behind a Musical Art (MIT Press; publisher listing seen only). Neither was opened, so no result is reported. No experiment on parallel fifths and fusion was found in the calls available.

### 2.7 Modes: statistics and affect

- CONFIRMED - Temperley and de Clercq 2013 (JNMR 42(3)): 200 songs from the Rolling Stone "500 Greatest Songs" list, harmonic analyses by both authors (93.3% agreement on root and key), melodic transcriptions for 194. Evidence A. https://www.midside.com/publications/temperley_declercq_2013.pdf
- CONFIRMED - melodic "binary scale vectors": major scale is the most common (24 songs); second is 1-2-b3-3-4-5-6-b7, which they name the "pentatonic union" scale (18 songs); pure Mixolydian, Dorian and Aeolian account for 2, 3 and 2 songs. The ten most common vectors cover only slightly more than half the corpus. (Same URL.)
- CONFIRMED - the "supermode": all twelve scale degrees except b2 and #4, the two least frequent degrees in both the melodic and harmonic rock distributions. (Same URL.)
- CONFIRMED - K-means with two categories on scale-degree distributions gives a major-like and a minor-like cluster; the rock minor profile favours b7 over 7 and 6 over b6, unlike classical minor. Cross-classification of the 194 songs: melodic major + harmonic major 98; melodic major + harmonic minor 9; melodic minor + harmonic major 41; melodic minor + harmonic minor 46. The 41 "minor melody over major harmony" songs are mostly 1950s and blues-influenced rock. (Same URL.)
- CONFIRMED - Temperley and Tan 2013 (Music Perception): 17 non-musician undergraduates; six melodies each set in six modes on tonic C (Lydian, Ionian, Mixolydian, Dorian, Aeolian, Phrygian; no Locrian); forced choice of the happier of two versions, all 15 mode pairs. Proportion of trials in which each mode was chosen: Ionian .83, Mixolydian .64, Lydian .58, Dorian .40, Aeolian .34, Phrygian .21; effect of mode F(5, 75) = 50.73, p < .001. Pairs not significantly different: Lydian/Mixolydian, Lydian/Dorian, Dorian/Aeolian. The recalled ranking is right. Evidence A, small sample. http://davidtemperley.com/wp-content/uploads/2015/11/temperley-tan.pdf
- CONFIRMED - their reading: happiness rises as scale degrees are raised, except that Lydian falls below Ionian; familiarity (distance from Ionian) explains most of it, and "sharpness" on the line of fifths explains why nearly half the listeners put Lydian above Mixolydian. (Same URL.)
- CONFIRMED (as a citable ordering) - the same paper numbers the modes along the line of fifths, Lydian = 1, Ionian = 2, and so on to Phrygian, which is the usual brightness order. It does not include Locrian. Evidence M for the ordering itself (count of raised degrees), B for calling it "brightness". (Same URL.)
- STILL NOT VERIFIED / none found - a corpus study ranking all seven diatonic modes by frequency of use. The only counts found are the rock ones above; Temperley and Tan state, citing Everett 2004 and Moore 2001, that Ionian, Mixolydian, Dorian and Aeolian are the common rock modes and that Phrygian appears in heavy metal.

### 2.8 Chord-transition tables; Yale-Classical Archives Corpus

- CONFIRMED - YCAC size, from the authors' ICMPC 2014 poster: 505 composers, 8,980 pieces or movements, 12,415,229 chords (salami slices), 3,818,712 quarter notes; built from MIDI files contributed by users of classicalarchives.com; per-slice data (offset, chord, normal form, scale degrees, local tonic) and per-piece metadata. https://ycac.yale.edu/sites/default/files/files/YCAC-ICMPC-Poster.pdf
- CONFIRMED - distribution: four zip files of CSV (66 Mb, 24 Mb, 66 Mb, and 225 Kb of metadata). https://ycac.yale.edu/downloads
- UNCLEAR LICENCE (flag) - neither the home page nor the downloads page states a licence; the only notice is the Yale copyright footer. The source MIDI files come from a commercial site's user uploads. Treat as "no licence granted" until the EMR article or the authors say otherwise; derived statistics computed by us are a different matter from redistributing the data. https://ycac.yale.edu/
- STILL NOT VERIFIED - White and Quinn 2016 (Empirical Musicology Review) itself: the mirror returned 401.
- STILL NOT VERIFIED - Tymoczko's and Huron's chord-transition tables for common-practice music. One Princeton-hosted PDF returned 403; I ran no further search for these within the budget. The 2003 Tymoczko matrix verified in the first pass remains the only sourced table.

### 2.9 Spiral array and tension ribbons

- CONFIRMED - Herremans and Chew (TENOR 2016) define three measures over a sliding window of notes placed in the spiral array: cloud diameter = largest distance between any two notes of the window; cloud momentum = Euclidean distance between the centres of effect of successive windows; tensile strain = Euclidean distance between the window's centre of effect and the centre of effect of the global key. Example ranges printed: diameter 2.3 (C major triad) to 3.0 (C diminished triad). Evidence C for the model; the paper compares against Farbood's listener data. https://www.dorienherremans.com/sites/default/files/paper_tenor_dh_preprint_small.pdf
- PARTLY CONFIRMED - pitch-class helix in that paper: x = r sin(t), y = r cos(t), z = a t, with r = 1 and a built from sqrt(2/15) and pi/2. The factor sqrt(2/15) recalled by the first pass is there. The PDF text extraction breaks the fraction, and I could not tell whether a = sqrt(2/15) x pi/2 or sqrt(2/15) divided by pi/2. Read the formula on the page image before coding it. Chew's original thesis or papers were not opened. (Same URL.)
- CONFIRMED - MorpheuS (Herremans and Chew) uses these three measures as its tension profile; repository licence MIT, copyright 2024; distributed as Java executables plus a shell script, input MusicXML and MIDI. https://raw.githubusercontent.com/dorienh/MorpheuS/master/LICENSE and https://raw.githubusercontent.com/dorienh/MorpheuS/master/README.md
- STILL NOT VERIFIED - licence of the stand-alone tension-ribbon tool. The paper only says the Java implementation is available online.

### 2.10 Harmonic function and affect

- CONFIRMED - Kaminska and Woolf 2000 (Psychology of Music) tested Cooke's "basic terms" (melodic lines, not harmonic functions): listeners agreed with one another on four bipolar emotion dimensions, broadly in the predicted direction, and the authors themselves conclude the support for Cooke's theory is limited. Abstract only; N not given there. Evidence A, weak. https://journals.sagepub.com/doi/abs/10.1177/0305735600282003
- CONFIRMED - Albrecht 2018 (Music Theory Online 24.3): 110 music majors rated emotions for 5-second segments of the Pathetique slow movement; regression links minor mode to sad and lonely ratings, major mode to happy, dense harmony to anxious, tendency tones to "weighty"; the most extreme ratings fall where the return to the tonic is delayed. Correlational, one piece, and no test of tonic/subdominant/dominant as categories. https://mtosmt.org/issues/mto.18.24.3/mto.18.24.3.albrecht.html
- FOUND, NOT OPENED - Smit, Dobrowohl, Schaal, Milne and Herff 2020, "Perceived Emotions of Harmonic Cadences" (Music and Science). This is the closest thing to a direct test of function-level affect (cadence types). The publisher page failed to load; its results are STILL NOT VERIFIED. https://journals.sagepub.com/doi/10.1177/2059204320938635
- FOUND, NOT OPENED - Lahdelma and Eerola 2016, "Single chords convey distinct emotional qualities to both naive and expert listeners" (Psychology of Music); chord quality, not function. Its rating data are one of the datasets Harrison and Pearce reanalyse. STILL NOT VERIFIED for results and print issue.
- STILL NOT VERIFIED - Murphy's transformational film-music lexicon, Lehman's Hollywood Harmony, Tagg's musemes: not searched or opened within the budget.
- Conclusion on the first-pass statement: on what I could open, "no study links tonic / subdominant / dominant function to a specific emotion or image beyond stability and tension" still holds. Evidence exists for mode, chord quality, density, tendency tones and delayed resolution, not for function labels as such. The conclusion is provisional on one unread paper (Smit et al. 2020 on cadences) and on the film-music literature, which associates specific chromatic progressions (not functions) with meanings on analytical rather than experimental grounds, from background knowledge only.

## 3. System cards

Not applicable to this scope (no theory system was assigned).

## 4. Still not verified

| Point | What was tried |
|---|---|
| KK numeric table in Krumhansl-Kessler 1982 or Krumhansl 1990 | 1982 PDF opened (first 100,000 characters): profiles appear as a figure only. 1990 book not opened. Values match music21 and the keycor attribution. |
| Lerdahl-Krumhansl 2007 fits (R2) | Zenodo file turned out to be a different paper; Scribd copies not usable; York thesis and Wagner paper give no figures. |
| TIS symbolic weights in the 2016 JNMR article | Only the authors' library and the TIV.lib paper were opened. |
| Plomp-Levelt "quarter of a critical band" | Two Sethares pages opened; neither states the fraction. |
| Hutchinson-Knopoff closed form; Milne et al. 2011 parameters | Only the Harrison-Pearce description and incon's model registry were read; incon's R source for these functions was not located by file name. |
| Huron: derivation for "consecutive fifths/octaves" and the numbered density rule | Derivation section read to D23; these two were not located. |
| Arthur and Huron 2016; Huron 2016 book; any experiment on parallel fifths | Search listings only. |
| Corpus ranking of all seven modes | Not found; only rock counts from Temperley and de Clercq. |
| YCAC licence; White and Quinn 2016 article | Site pages state no licence; EMR mirror returned 401. |
| Tymoczko and Huron transition tables | One PDF returned 403; no further search. |
| Spiral array constant a (exact form); Chew's originals | Formula garbled in text extraction of the TENOR paper. |
| Tension-ribbon tool licence | Paper footnote URL not extracted. |
| Smit et al. 2020; Lahdelma and Eerola 2016; Murphy; Lehman; Tagg | Publisher page failed for Smit; the others not reached. |

## 5. What this changes for the engine

- Key profiles: ship the five profile sets of section 2.1 as data, each with source = music21 `analysis/discrete.py` (values) + keycor (attribution), evidence A, and a flag "primary table not checked" on Krumhansl-Kessler.
- Sethares roughness: use exponents -3.51 and -5.75, scale s = 0.24 / (0.0207 f_min + 18.96), pair weight min(a1, a2), factor 5. Record that the peak sits at s df = 0.2203. Do not hard-code "quarter of a critical band" as a sourced constant yet.
- Consonance: if a composite score is wanted, the Harrison-Pearce coefficients are usable as published (MIT code), with number-of-notes set to 0 as the authors advise; the harmonicity term is their 2018 model, and the culture term needs a chord-type count table (Billboard-derived, licence of hcorp to check).
- Lerdahl tension: the rule set is now fully specified from restatements (distance i + j + k, surface values 1 / 2 / 1-3-4, attraction (s2/s1)/n^2, anchoring 4-3-2-1, sequential and hierarchical sums). Tag it evidence C, source "Lerdahl 2001 / Lerdahl and Krumhansl 2007 via Henry 2017 and Wagner 2014", and guard n = 0 in the attraction formula.
- Voice leading: split rules into three sets using the table in 2.6 - (1) on by default, perceptual, single principle (compass, low-register spacing, common tones, steps, nearest tone, no crossing, no overlap); (2) on only when the texture goal is "independent voices" (unisons, parallel and hidden perfect intervals, similar motion); (3) off by default, stylistic (doubling, augmented melodic intervals, false relations, tendency-tone direction, outer-voice restriction). Expose the texture goal as the switch, since Huron's rules invert when fusion is wanted.
- Implement graded penalties rather than bans for fused intervals: unison > octave > fifth > other, with extra penalty for similar motion and a discount when one voice steps or holds.
- Modes: store the brightness order Lydian > Ionian > Mixolydian > Dorian > Aeolian > Phrygian as a mathematical ordering (raised degrees), and store the Temperley-Tan happiness proportions (.58, .83, .64, .40, .34, .21) separately as evidence A with N = 17; the two orders differ at Lydian. No Locrian data.
- Pop/rock scale model: add the "pentatonic union" scale (1-2-b3-3-4-5-6-b7) and the supermode (all but b2 and #4) as first-class collections, and allow a minor-leaning melody over major harmony as a normal state (41 of 194 songs).
- Tension display: the three spiral-array measures are simple to compute (max pairwise distance, distance between successive centres, distance to key centre), but do not code the helix pitch constant until the formula has been read from the page image.
- Function -> affect: keep function labels free of emotion tags. Attach affect metadata only to mode, chord quality, density and delayed resolution, each with its own evidence note; leave a placeholder for cadence-level affect pending Smit et al. 2020.
- Data hygiene: do not bundle YCAC (no licence stated); do not treat the Navarro-Caceres tension weights as normalised (they sum to 1.043).
