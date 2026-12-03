# Melody research - chord-linked melody for Compost (2026-12-03)

Scope: this fills gaps in `recherche/passe2-D-melodie-rythme-forme-genre.md` section 2.1 and does not repeat what is already confirmed there (Schellenberg 1997, von Hippel & Huron 2000, Vos & Troost 1989, von Hippel 2002, Lerdahl attraction, Pearce & Wiggins 2007, Temperley 2008 structure).
Method: WebSearch, then WebFetch of each page cited. The fetch tool summarises pages; numbers are what it reported from the opened text. Every URL below was opened on 2026-12-03 unless it is marked NOT VERIFIED.
Levels: A = empirical or corpus, B = widely taught convention, C = a single page or theory.

## 1. Chord tones and non-chord tones by metric position

- CONFIRMED (B). Open Music Theory, "Embellishing tones" (Gotham et al., OMT 2e). Approach and leave for each type:
  - Passing: "approached by step and left by step in the same direction". No metric position stated.
  - Neighbor: "approached by step and left by step in the opposite direction".
  - Appoggiatura: approached by leap, left by step in the opposite direction; "typically occurs on a stronger part of the beat than its surrounding notes".
  - Escape tone: approached by step, left by leap in the opposite direction; "typically occurs on a weaker part of the beat".
  - Suspension: held (static) note, resolved by step down. Retardation: held note, resolved by step up. Both are "always on a stronger part of the beat".
  - Anticipation: a two-note gesture, "a chord tone heard early as a non-chord tone"; unaccented; left by static note.
  - Pedal: static notes below changing chords.
  - The page states no general rule that strong beats carry chord tones. Text licence not stated; only an image is marked CC BY-SA.
  - https://viva.pressbooks.pub/openmusictheory/chapter/embellishing-tones/
- CONFIRMED (B). Integrated Music Theory, Lesson 9a (S. Butterfield, CC BY-NC-SA 4.0, adapted from OMT). Defines accented NCT = strong metric position ("on the beat") and unaccented = weak. Neighbor: "unaccented is more common". Passing tone "usually filling in a third between two chord tones". Suspension: accented, on the chord change. https://intmus.github.io/inttheory/09-non-chord-tones/a1-nonchordtonespt1.html
- NOT VERIFIED. Wikipedia "Nonchord tone": the fetch was blocked (no permission given). No content is claimed from it.
- NOT VERIFIED. Incomplete-neighbor definition and a stated rule "chord tones on strong beats". Neither opened page states that rule outright. It is only implied by the types that are explicitly accented: appoggiatura, suspension and retardation are the accented dissonances, while the others are unaccented or carry no stated position.

## 2. Corpus statistics: chord tones versus non-chord tones

- CONFIRMED (A). Classical themes. Hu & Arthur (Georgia Tech, 2022), "A Statistical Model for Melody Reduction", TAVERN corpus (Mozart and Beethoven theme-and-variation sets, 27 sets).
  - Full corpus: about 72% chord tones and 28% NCT, on 45,299 notes.
  - Themes only: 81% chord tones and 19% NCT, on 2,039 notes (also attributed to Arthur 2016).
  - On-beat/off-beat is used as a predictor, but no per-position percentages are reported.
  - Licence of TAVERN not stated on the page.
  - https://ccml.gtcmt.gatech.edu/projects/Hu_MelodyReduction.html ; https://arxiv.org/pdf/2105.05385v1.pdf
- CONFIRMED (A). Brazilian popular song. Almada, de Carvalho & Martins, "The MPB Corpus" (arXiv, dataset v1.1, CC-BY-4.0).
  - 23,447 notes. Non-harmonic "inflections" are "on average one-fifth of the melodic notes".
  - Stepwise motion is preferred everywhere; the descending step is the most frequent interval in 8 of 10 composer corpora.
  - No breakdown by metric position appears in the text. It would be computable from the dataset's note-function files.
  - https://arxiv.org/pdf/2608.13842
- CONFIRMED (A, different genre). Bebop improvisation. Bunks, Dixon & Di Giorgi, "Analysis of Improvised Jazz Melodies Using Harmonic Tags" (QMUL, 2025).
  - Corpus: 325 solos, 314,371 notes (Christian, Parker Omnibook, Filosax).
  - Chord tones are 58% of notes (rests excluded). Other classes: colour tones 14.4%, tension 11.7%, altered 5.1% of symbols.
  - Chord tones are used "at nearly uniform rates across beats", and slightly MORE on upbeats than on downbeats.
  - Caveat: this result holds for improvised jazz lines, not for song melodies. Licence not stated.
  - https://webspace.eecs.qmul.ac.uk/s.e.dixon/pub/2025/BunksEtAl-ICME-HarmonicTags.pdf
- CONFIRMED (A). Rock. Temperley & de Clercq (2013), "Statistical Analysis of Harmony and Melody in Rock Music", JNMR 42(3), 187-204.
  - 200 songs, of which 194 have a melody transcription.
  - Melodic scale degrees: 1 is the most frequent, then 5. b7 is more common than 7. b2 and #4 are the rarest.
  - Melodic and harmonic mode agree in 144 of 194 songs (74%). The largest mismatch group is "melodically minor, harmonically major" (41 songs).
  - The article gives NO chord-tone proportion and NO melody-by-beat statistics. The strong/weak analysis concerns harmony only.
  - https://www.midside.com/publications/temperley_declercq_2013.pdf
- CONFIRMED (A, scope only). CoCoPops (Arthur & Condit-Schultz, ISMIR 2023) merges the McGill Billboard and RS200 corpora: 398 songs and 145,822 note onsets with chords. It is the natural source for measuring chord-tone rate by beat in pop, but the paper reports no such figure. Licence not captured. https://archives.ismir.net/ismir2023/paper/000027.pdf
- CONFIRMED (A, dataset licence). HookTheory, as used by Donahue et al. 2022 ("Melody transcription via generative pre-training"):
  - About 22k segments and 13k recordings, with melody and chords annotated relative to the key; skewed toward pop and rock.
  - Quoted: "HookTheory annotations are published under a CC BY-NC-SA 3.0 license". This is NON-COMMERCIAL and share-alike, so check it before deriving shipped tables from it.
  - https://arxiv.org/pdf/2212.01884
- NOT VERIFIED. Any published percentage of chord tones on strong beats versus weak beats in pop or song melodies. Several searches and the papers above did not find one. It has to be measured: candidates are CoCoPops/RS200, MPB (CC-BY-4.0) or HookTheory (NC).

## 3. Contour, range, phrase, cadence, repetition

- CONFIRMED (A, partial). Huron's melodic arch.
  - Reference: Huron, D. (1996), "The Melodic Arch in Western Folksongs", Computing in Musicology 10, 3-23 (bibbase record). https://bibbase.org/network/publication/huron-themelodicarchinwesternfolksongs-1996
  - Method, as described in a course page: about twenty thousand phrases of 7, 8 and 9 notes, with pitch height averaged at each note position. The averages are "consistent with the notion of a general melodic-arch tendency", with "plenty of individual exceptions". https://shanahdt.github.io/mus-345-445/emp_methods_workshop/quantitative.html
  - NOT VERIFIED: the proportion of convex or arch-shaped phrases. The primary paper was not opened.
- CONFIRMED (B). Cadences, melody line (OMT, "Intro to harmony / cadences"):
  - PAC: V-I with both chords in root position and do (1) in the melody, approached by re-do (2-1) or ti-do (7-1).
  - IAC: melody ends on mi (3) or sol (5), or a chord is inverted.
  - HC: the phrase ends on V, with melody do-ti (1-7) or mi-re (3-2).
  - https://viva.pressbooks.pub/openmusictheory/chapter/intro-to-harmony/
- CONFIRMED (B). Sentence and period (OMT, "Phrase archetypes"):
  - Sentence = presentation (a basic idea "often two measures" plus its repetition, often varied) followed by a continuation that drives to a cadence.
  - Period = antecedent (often 4 bars, weak cadence, most often HC) followed by a consequent (same length or longer, usually restarting with the same basic idea, stronger cadence, most often PAC). This is the question-answer pattern.
  - https://viva.pressbooks.pub/openmusictheory/chapter/phrase-archetypes-unique-forms/
- CONFIRMED (B). Pop phrasing (Hughes & Lavengood, OMT "Melody and phrasing"):
  - A phrase "typically lasts for four bars and corresponds to one line of the lyrics".
  - Section shapes: aa' (antecedent-consequent), aa'b (12-bar blues), and srdc (statement, restatement, departure, conclusion; from Everett 2001), which "tends to divide neatly into halves: sr and dc".
  - https://viva.pressbooks.pub/openmusictheory/chapter/melody-and-phrasing/
- CONFIRMED (A). Dai, Zhang & Dannenberg 2020 (POP909, 909 Chinese pop songs):
  - "The majority of melodic phrases have 4 or 8 measures". Repeated phrases cover about 50-90% of most songs.
  - At phrase ends, P(V->I) = 0.89 (0.94 at section ends), against 0.47 elsewhere.
  - Scale degree 1 is common at section ends but not at phrase starts. Degree 3 is common at phrase starts.
  - Notes of a whole note or longer end 72% of section-final phrases, against 6.4% of mid-section phrase ends.
  - Dataset terms: authors' copyright, "not for redistribution" on the paper; annotations are on GitHub (licence not checked).
  - https://arxiv.org/pdf/2010.07518
- CONFIRMED (A). Dai, Yu & Dannenberg 2022 (ISMIR; POP909 and PDSA, 348 American songs):
  - Over 50% of phrases repeat immediately. In 79% of songs, 15-35% of the duration is new material.
  - The tonic occurs on 35% of phrase-end notes, against about 20% elsewhere.
  - Information content (cross-entropy) is highest at section starts (about 3.5 bits) and lowest mid-phrase (about 2.6). Surprise is therefore placed at boundaries.
  - https://arxiv.org/pdf/2209.00182
- CONFIRMED (A, qualitative). Duane, "Repetition and Prominence", Music Perception: melodies (prominent lines) have lower note probability, so they are less repetitive than accompaniment lines. No numbers on the page. https://music.washu.edu/node/13934
- STILL NOT VERIFIED. Temperley's numeric parameters (central-pitch mean and variance, range and proximity variances).
  - The EMR review of Music and Probability confirms they were estimated from Essen but gives no values; they are in chapter 4 of the book. https://core.ac.uk/download/159560081.pdf
  - One more search found no open source for the values.
- Already confirmed in passe2-D: range of 11.8 semitones (chorales) and 13.6 (Essen).

## 4. Chord-conditioned or interpretable generation

- CONFIRMED (C, method). Pachet & Roy, "Markov constraints: steerable generation of Markov sequences", Constraints 16, 148-172 (2011):
  - Markov generation is cast as a constraint problem. Control comes from extra constraints: anchors (fixed first and last notes), cardinality, AllDifferent, contour.
  - Real-time only for short melodies ("up to 14" notes).
  - No evaluation of chord-to-melody generation.
  - https://www.francoispachet.fr/wp-content/uploads/2021/01/pachet-09c.pdf
- CONFIRMED (C, method). Pachet, Roy & Barbieri, "Finite-Length Markov Processes with Constraints", IJCAI 2011:
  - Unary constraints (for example "last note terminal", "answer ends on the question's first note") are compiled by arc-consistency, then renormalised backward. The result is a non-homogeneous Markov chain that satisfies the constraints exactly while keeping the original distribution.
  - Cost: O(L·n²) to build, O(L·n) per sequence.
  - Harmony is handled with one transition model per chord context (Virtuoso demo).
  - https://ijcai.org/proceedings/2011/0113.pdf
- CONFIRMED (C). Roy, Papadopoulos & Pachet, "Sampling Variations of Lead Sheets" (arXiv 2017):
  - FlowComposer-style melody = Markov model (style) × automaton (fixed durations and metre), plus a learned harmonic model p(note | chord, position).
  - Sampled by belief propagation.
  - Corpora are private lead sheets (Miles Davis 29, Beatles 45/201); no licence given.
  - https://arxiv.org/pdf/1703.00760
- NOT VERIFIED. Other rule-based or statistical "melody given harmony" papers with open PDFs. Not searched further (budget).

## 5. Guide-tone lines

- CONFIRMED (B, quoted pedagogy). Smither, "Guide-Tone Space", Music Theory Online 25(2), 2019, DOI 10.30535/mto.25.2.4 (copyright Society for Music Theory, no open licence seen):
  - Guide tones = the chord's 3rd and 7th, "often used to connect consecutive chords through efficient voice leading".
  - Quotes Nettles (1987): guide-tone lines are "single lines which are developed by the voice leading of the essential chord tones".
  - Quotes Levine (1995): in ii-V-I, "the 7th of each chord resolves down a half step and becomes the 3rd of the next chord". In minor this is often a whole step. The same holds for all falling-fifth root motion.
  - The author's own smoothness bound: no guide tone moves more than a whole step.
  - No corpus data: the argument is analytical.
  - https://www.mtosmt.org/ojs/index.php/mto/article/view/339/45

## What a first rule-based algorithm can take from this

Each rule points to a bullet above (§section). Tag [SET BY EAR] = no measured value is available; [MEASURE] = it can be counted later from an open corpus.

1. Skeleton first (§5, §1): for each chord, choose one structural note per chord span, preferring the 3rd or 7th. Link the skeleton notes by common tone or step (at most a whole step, per Smither), with the 7th resolving down by step to the next 3rd on falling fifths.
   - In a triadic pop context, use chord tones (root, 3rd, 5th) with the same smallest-move rule. Compost's voice-leading engine already does this for the inner voices.
2. Strong beats carry structural notes (§1 OMT): put the skeleton note on the chord-change beat.
   - The only dissonances allowed there are the accented types: appoggiatura (leap in, step out the other way), suspension (held over, then step down) and retardation (held, then step up).
   - Accented dissonance rate per chord [SET BY EAR; MEASURE on CoCoPops/MPB]. Start low.
   - Do NOT cite a "chord tones on strong beats" percentage: none was found (§2), and in bebop it does not even hold (Bunks et al.). Keep this as a style switch.
3. Weak positions are filled by the OMT taxonomy only (§1):
   - passing (step, step, same direction, fills a third);
   - neighbor (step out, step back);
   - escape (step in, leap out the other way);
   - anticipation (the next chord's tone, early, on a weak position).
   - Because every NCT has a defined way in and out, no note is arbitrary.
4. Overall chord-tone rate as a target band (§2): about 80% for song or theme melodies (TAVERN themes 81%, MPB about 80%), lower for "jazzy" (58% bebop). Treat these as genre presets, not constants.
5. Phrase grid (§3): 4-bar phrases inside 8-bar units (POP909 "4 or 8 measures"; OMT pop "typically four bars").
   - Shape each 8 bars as a period: the antecedent ends on scale degree 2 or 7 over V (HC), and the consequent repeats the opening basic idea and ends 2-1 or 7-1 on I (PAC).
   - Alternatives: srdc for 16 bars, or a sentence (2-bar idea, its varied repeat, then a continuation to the cadence).
   - This connects to Compost's existing cadence data: P(V->I) at phrase end is 0.89 (Dai 2020).
6. Endings (§3): make the final note of a section degree 1 and long (POP909: 72% of section-final phrases end on a whole note or longer). Mid-section phrase ends should be shorter and less often the tonic (tonic 35% at phrase ends against about 20% elsewhere).
   - Phrase starts favour degree 3 (Dai 2020, qualitative).
7. Repetition as the main source of coherence (§3):
   - Reuse the phrase-1 rhythm and contour in phrase 2 (aa'), changing only the ending.
   - Aim for roughly 15-35% new material per song (POP909: 79% of songs).
   - Prefer transposing or varying a motif over generating fresh notes.
   - Repetition amount [SET BY EAR within that band].
8. Surprise placement (§3, Dai 2022): allow higher-information choices (leap, non-diatonic tone, unexpected degree) at phrase or section starts. Keep mid-phrase choices predictable and cadences most predictable.
9. Contour (§3 Huron; passe2-D): bias each phrase toward an arch.
   - The peak position and height have no measured value here [SET BY EAR; MEASURE on Essen].
   - Combine with the already confirmed rules: steps dominate, post-leap reversal (regression to the mean), leaps mostly upward and steps mostly downward, range around 12-14 semitones, no interval above an octave and rarely above a fifth.
10. Search method (§4): for exact constraints (first note, cadence note on the last strong beat, the skeleton notes from rule 1), use the Pachet-Roy-Barbieri method instead of retry loops. Prune the candidate domains backward with arc-consistency, renormalise, then sample forward.
    - Each position's domain = notes allowed by rules 2-3 under the current chord.
    - Transition weights = proximity and Lerdahl attraction (passe2-D).
    - The result is deterministic given the seed, exact, and runs in O(L·n²).
11. Rhythm coherence: no rhythm-specific source was opened in this pass beyond the long-note endings in rule 6.
    - Tie onsets to the existing groove grid: chord changes are forced onsets, the rest comes from a repeated rhythm cell (rule 7).
    - Density [SET BY EAR].

Data for later statistics:
- MPB corpus: CC-BY-4.0, the safest licence.
- HookTheory: CC BY-NC-SA 3.0, non-commercial.
- CoCoPops/RS200, POP909, TAVERN: licence not verified.
