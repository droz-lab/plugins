# Pass 2 - B - Non-Western and microtonal systems, tuning infrastructure

## 1. Scope and method

- Scope: system cards for raga/melakarta, maqam/makam, dastgah, gamelan, Chinese/Japanese pentatonic, JI/Partch/Bohlen-Pierce/EDO/regular temperament, barbershop; plus the tuning infrastructure items left NOT VERIFIED in dossier3 (MTS, MPE, MTS-ESP, tuning-library, Scala archive, Xenharmonic Wiki, Arabic intonation). Date: 1 Dec 2026.
- Method: about 47 tool calls. Licence files and headers read from the repositories themselves (raw files, shallow clone in /tmp, nothing touched in the user's repos); spec PDF and Scala archive downloaded to /tmp only to read them; Zenodo licences read through the Zenodo API; theory through open-access papers where one opened, otherwise Wikipedia (flagged "secondary").
- Limits: several primary pages were blocked to automated reading (Xenharmonic Wiki, IYTE repository, GitHub HTML, KTH PDF, Bohlen-Pierce site frames). Those points stay STILL NOT VERIFIED. No number below comes from memory unless marked "computed (M)".

Status counts for the tagged bullets of section 2: CONFIRMED 33 - CORRECTED 3 - STILL NOT VERIFIED 9. Section 4 consolidates 16 open items, counting those raised inside the system cards.

## 2. Findings

### 2.1 MIDI Tuning Standard (MTS)

- CONFIRMED - The official text is "MIDI Tuning (Updated Specification)", posted on midi.org on 17 Jan 2024, filed under Addenda; it merges the original tuning messages with Bank/Dump Extensions (CA-020) and Scale/Octave Extensions (CA-021/RP-020) - https://midi.org/midi-tuning-updated-specification
- CONFIRMED - Free to read: the page's Download button points to a public Google Drive file that came down without login (8-page PDF, 72,967 bytes). The page also shows a "Join Us to Download" button, so the access policy is not stated in words; what is confirmed is that the file is reachable today without an account - https://drive.google.com/file/d/1aSEsFSZMEsnF0LP93ZhD-yUbTmfcHWHA/view
- CONFIRMED - Frequency word = 3 bytes: byte 1 = equal-tempered semitone at or below the target (MIDI note number), bytes 2-3 = 14-bit fraction of 100 cents above it. Resolution = 100 / 2^14 = 0.0061 cent. Range starts at note 0 = 8.1758 Hz - spec PDF, same Drive URL
- CONFIRMED - Message list as printed in the spec (all Universal SysEx, sub-ID#1 = 08):
  - 08 00 Bulk Tuning Dump Request (non-real-time, F0 7E)
  - 08 01 Bulk Tuning Dump (non-real-time; 128 x 3-byte words + 16-char name + checksum)
  - 08 02 Single Note Tuning Change (real-time, F0 7F; any number of [key, 3-byte word] pairs)
  - 08 03 Bulk Tuning Dump Request with bank
  - 08 04 Key-Based Tuning Dump with bank (the renamed bulk dump)
  - 08 05 Scale/Octave Tuning Dump, 1-byte form (12 bytes; 00h = -64 cents, 40h = 0, 7Fh = +63 cents)
  - 08 06 Scale/Octave Tuning Dump, 2-byte form (24 bytes; about +/-100 cents, step 0.012207 cent)
  - 08 07 Single Note Tuning Change with bank, in real-time (F0 7F) and non-real-time (F0 7E) versions
  - 08 08 Scale/Octave Tuning 1-byte form, real-time and non-real-time, with a 3-byte channel bitmap (one bit per MIDI channel)
  - 08 09 Scale/Octave Tuning 2-byte form, real-time and non-real-time, same channel bitmap
  - spec PDF, same Drive URL
- CONFIRMED - Tuning Program Select = RPN 03, Tuning Bank Select = RPN 04 - spec PDF, same Drive URL
- CONFIRMED - Checksum of the original 08 01 dump was implemented inconsistently by manufacturers; the spec now lets receivers ignore it. Other dumps: XOR of all bytes except F0, F7 and the checksum, masked to 7 bits - spec PDF, same Drive URL
- CONFIRMED - Scale/octave messages are offsets from 12-TET per pitch class repeating every octave; they cannot express a non-octave period or more than 12 classes. Only the key-based forms (08 01/02/04/07) can - spec PDF, same Drive URL
- STILL NOT VERIFIED - Year of first ratification of MTS (the page read gives only the 2024 repost date).

### 2.2 MPE

- CONFIRMED - Current official document: M1-100-UM, "MIDI Polyphonic Expression", version 1.1, described as editorial clarification with no technical change, replacing RP-053 - https://midi.org/mpe-midi-polyphonic-expression
- STILL NOT VERIFIED - Whether the v1.1 PDF downloads without an account (same two-button page layout as MTS; the Drive link was not tested for MPE).
- CONFIRMED (on RP-053 v1.0 text, 12 March 2018, MMA; read on an unofficial mirror, so re-check against v1.1 before coding) - https://midimpe.neocities.org/rp53spec.pdf
  - Lower Zone: Master Channel 1, Member Channels upward from 2. Upper Zone: Master Channel 16, Members downward from 15. One zone alone can take 15 Member Channels.
  - MPE Configuration Message = RPN 6 sent on the Master Channel: Bn 64 06, Bn 65 00, Bn 06 mm, with n = 0 (lower) or F (upper), mm = number of Member Channels, 0 = zone off.
  - Default pitch bend sensitivity: Master +/-2 semitones, Member +/-48 semitones; changeable by RPN 0 up to +/-96.
  - Per-note dimensions on the Member Channel: Pitch Bend, Channel Pressure, CC74. Polyphonic Key Pressure must not be sent on Member Channels.
  - One note per channel "wherever possible", not mandatory; when notes share a channel they share its bend.
  - A note's starting pitch is fixed by the last Pitch Bend received on its channel before Note On.
- Consequence (M): with a 14-bit bend over +/-48 semitones, one bend unit = 9600 / 16384 = 0.586 cent, so MPE retuning is about 100 times coarser than an MTS frequency word (0.0061 cent). Computed, not quoted.

### 2.3 MTS-ESP (ODDSound)

- CONFIRMED - Repository licence file: copyright ODDSound Ltd 2021, permission to use, copy, modify, distribute for any purpose with or without fee, no conditions; the wording is the zero-clause BSD text, though the file does not carry an SPDX name - https://raw.githubusercontent.com/ODDSound/MTS-ESP/main/LICENSE
- CORRECTED (first pass: "libMTS binary licence may differ from the 0BSD source") - What the repo actually holds: Client/ and Master/ contain C++ sources (libMTSClient.h/.cpp, libMTSMaster.h/.cpp) each with the ODDSound copyright header; libMTS/ contains only binaries (LIBMTS.dll 32/64, libMTS.dylib, libMTS.so for x86_64/arm64/arm32hf, Windows and macOS installers v1.03), a changelog and MTS-ESP.conf. There is no source for libMTS and no separate licence or EULA file in that folder; the single top-level LICENSE is the only licence text. So: client source = permissive, confirmed; libMTS = closed-source binary whose redistribution terms are only implied by the top-level file and by the README inviting developers to bundle the installers - https://github.com/ODDSound/MTS-ESP (shallow clone, commit f214739, 4 Feb 2026)
- CONFIRMED - A client plugin needs only the two Client files compiled in; it does not link libMTS at build time. Only a master plugin must ship libMTS, at fixed system paths (Windows Common Files\MTS-ESP, macOS /Library/Application Support/MTS-ESP, Linux /usr/local/lib) - https://raw.githubusercontent.com/ODDSound/MTS-ESP/main/README.md
- CONFIRMED - Client API function names (first pass could not confirm them) - https://raw.githubusercontent.com/ODDSound/MTS-ESP/main/Client/libMTSClient.h
  - MTS_RegisterClient, MTS_DeregisterClient, MTS_HasMaster, MTS_Client_ShouldUpdateLibrary
  - MTS_ShouldFilterNote(client, midinote, midichannel)
  - MTS_NoteToFrequency, MTS_RetuningInSemitones, MTS_RetuningAsRatio (same three arguments)
  - MTS_FrequencyToNote, MTS_FrequencyToNoteAndChannel
  - MTS_GetScaleName, MTS_GetPeriodRatio, MTS_GetPeriodSemitones, MTS_GetMapSize, MTS_GetMapStartKey, MTS_GetRefKey
  - MTS_ParseMIDIData / MTS_ParseMIDIDataU, MTS_HasReceivedMTSSysEx
- CONFIRMED - Master API: MTS_RegisterMaster, MTS_DeregisterMaster, MTS_CanRegisterMaster, MTS_HasIPC, MTS_Reinitialize, MTS_GetNumClients, MTS_SetNoteTunings(128 doubles in Hz), MTS_SetNoteTuning, MTS_SetScaleName, MTS_SetPeriodRatio, MTS_SetMapSize, MTS_SetMapStartKey, MTS_SetRefKey, MTS_FilterNote, MTS_ClearNoteFilter, MTS_SetMultiChannel, MTS_SetMultiChannelNoteTunings, MTS_SetMultiChannelNoteTuning, MTS_FilterNoteMultiChannel, MTS_ClearNoteFilterMultiChannel - https://raw.githubusercontent.com/ODDSound/MTS-ESP/main/Master/libMTSMaster.h
- CONFIRMED - Only one master per session; a master must test MTS_CanRegisterMaster first. Multi-channel tables exist for controllers with more than 128 keys; clients should pass the MIDI channel. Without a master a client keeps a local 12-TET table that MTS SysEx can update; the client parser has cases for request, bulk, single-note, and scale/octave 1- and 2-byte forms including the extended ones - README and Client/libMTSClient.cpp, same repo
- CONFIRMED - IPC between processes is supported and on by default; a crashed host can leave a stale master flag, hence MTS_Reinitialize - README, same repo
- CONFIRMED - Free master plugin "MTS-ESP Mini" loads .scl, .kbm, .tun and MTS SysEx files (stated in the README; vendor page not opened) - README, same repo
- CONFIRMED - Max for Live client objects exist in a separate ODDSound package; a Python wrapper (mtsespy) exists under the same zero-clause wording - README, and https://raw.githubusercontent.com/narenratan/mtsespy/main/LICENSE
- STILL NOT VERIFIED - Per-host support notes (which DAWs break MTS-ESP, sandboxing issues): not stated in the repo beyond the macOS note that standalone apps need the "disable library validation" entitlement to load libMTS. ODDSound's own site was not opened.

### 2.4 Surge tuning-library

- CONFIRMED - MIT licence, copyright Paul Walker 2019-2020; the README says the Surge microtuning code was relicensed from GPL3 by its authors for this library only - https://raw.githubusercontent.com/surge-synthesizer/tuning-library/main/LICENSE.md and .../main/README.md
- CORRECTED (detail) - It is a header-only C++20 library (first pass said only "header-only C++"); JUCE projects must build with C++20 to include it - README, same URL
- CONFIRMED - Capabilities read in include/Tunings.h: parse .scl (file, stream or string), parse .kbm, parse Ableton .ascl; Tone keeps cents or integer ratio; KeyboardMapping keeps first/last MIDI note, middle note, reference note and frequency, octave degrees, and key list with -1 for unmapped keys; helpers evenDivisionOfSpanByM (equal division of any span, so non-octave) and evenDivisionOfCentsByM; Tuning gives frequencyForMidiNote, retuningFromEqualInCents/SemitonesForMidiNote, scalePositionForMidiNote, isMidiNoteMapped, withSkippedNotesInterpolated - https://raw.githubusercontent.com/surge-synthesizer/tuning-library/main/include/Tunings.h
- CONFIRMED - No MTS SysEx generation and no MTS-ESP code in that header (searched for "MTS" and "sysex": no hit). Emitting MTS or MPE bends is left to the caller.
- CONFIRMED - Ports: Go (chinenual/go-scala), Python bindings - README, same URL

### 2.5 Scala archive and Xenharmonic Wiki

- CORRECTED (first pass: "over 4,000 scales") - The downloads page now says over 5,350 scale files, archive version 94, March 2026; the zip read today has 5,401 entries, all .scl - https://www.huygens-fokker.org/scala/downloads.html and https://www.huygens-fokker.org/docs/scales.zip
- STILL NOT VERIFIED (and probably not resolvable by reading) - Licence of the archive: the downloads page states none, and no file in the zip contains the words licence, copyright, permission or non-commercial; there is no readme in the zip. Status = no stated licence. Individual tunings are numbers (facts), but the collection and its descriptions have no grant. Do not bundle the zip; let users point to their own copy, and ship only a small set of tunings re-entered from their original published sources.
- STILL NOT VERIFIED - Xenharmonic Wiki licence. Tried: Xenharmonic_Wiki:Copyrights (client error, then HTTP 403 Cloudflare challenge by direct request), Main_Page and Xenharmonic_Wiki:About (pages opened, no licence text in the readable body), one web search. Treat as unknown: cite it, do not copy tables from it.

### 2.6 Datasets and their licences

- CONFIRMED - CompMusic corpora page: Carnatic 2,380 recordings (about 500 h, 227 ragas); Hindustani 1,124 recordings (about 305 h, 195 ragas); Turkish makam 6,601 recordings and 2,200 MusicXML scores (111 makams); jingju 864 recordings; Arab-Andalusian 338 recordings (about 112 h) with 165 score transcriptions. Audio is mostly commercial; access goes through Dunya, metadata through MusicBrainz - https://compmusic.upf.edu/corpora
- CONFIRMED - Site-wide footer licence of compmusic.upf.edu: CC BY-NC-ND 3.0 Spain "unless otherwise specified"; the datasets page gives no per-dataset licence - https://compmusic.upf.edu/datasets
- CONFIRMED - SymbTr (2,200 pieces, 155 makams, 88 usuls, about 865,000 notes; txt, MusicXML, MIDI, mu2): CC BY-NC-SA 4.0. Non-commercial and share-alike - https://raw.githubusercontent.com/MTG/SymbTr/master/README.md
- CONFIRMED with a discrepancy to flag - Saraga (Carnatic + Hindustani; audio, pitch, tonic, sections, melodic phrase annotations): the repo licence file says data = CC BY-NC 4.0 and code = AGPL-3.0, while the Zenodo record 4301737 is tagged cc-by-nc-sa-4.0. Non-commercial either way; share-alike unclear. Download needs a Dunya API token - https://raw.githubusercontent.com/MTG/saraga/master/LICENSE.md and https://zenodo.org/api/records/4301737
- CONFIRMED - Arab-Andalusian music corpus (Zenodo 1291776): CC BY-NC 4.0; Arab-Andalusian metadata set (Zenodo 1299215): CC BY 4.0; lyrics dataset (3337623): CC BY-NC 4.0 - https://zenodo.org/api/records?q=%22Arab-Andalusian%22
- CONFIRMED - Jingju a cappella datasets (Zenodo 1245942, 832736): CC BY-NC 4.0 - https://zenodo.org/api/records/1245942
- CONFIRMED - Ottoman-Turkish makam recognition (58413), tonic (260038) and composition identification (163472) datasets: Zenodo licence field = "other-open", i.e. open but terms not named in the metadata. Unclear; read the files' own readme before use - https://zenodo.org/api/records/58413
- CONFIRMED - tomato (Turkish makam analysis toolbox, score and audio): AGPL-3.0, so behavioural reference only for a non-AGPL plugin - https://raw.githubusercontent.com/sertansenturk/tomato/master/LICENSE
- CONFIRMED - mirdata (dataset loaders): BSD-style permissive text - https://raw.githubusercontent.com/mir-dataset-loaders/mirdata/master/LICENSE
- CONFIRMED - MaqamWorld: "© 2001-2018 MaqamWorld, All rights reserved"; no open licence. Usable as a reading source, not as data to copy - https://www.maqamworld.com/en/index.php
- STILL NOT VERIFIED - Dunya terms-of-use page (not located); licence of the raga recognition datasets on Zenodo (records 7278505, 7278510) and of the Indian tonic dataset (1257113): the Zenodo API returned empty bodies for these three on two attempts.
- Overall reading: every CompMusic-family corpus read is non-commercial, several are share-alike, none is CC0/CC BY except the Arab-Andalusian metadata set. None of them carries an anti-ML clause in what was read. A free plugin may use them offline to derive statistics only if "non-commercial" is acceptable for the project and the derived tables are not themselves a redistribution of the data; that is a judgement the project owner must make.

### 2.7 Arabic intonation (first-pass open question)

- CONFIRMED - Abu Shumays (Music Theory Spectrum 35/2, 2013, pp. 235-255) uses the 24-tone symbols for notation and naming only; he states that Arabic music does not use an equal-tempered 24-tone system, that the idea was refuted at the 1932 Cairo congress, that the size of the "quarter-tone" notes differs from one scale to another, that even notes written E-flat or F-sharp move with the scale, and he counts about 12 distinct pitches between his lowest E-flat and highest E natural (p. 236). No cents values in that article; it points to Marcus 1993 and to a separate intonation paper - https://music.arts.uci.edu/abauer/6.2/readings/Maqam_analysis.pdf
- CONFIRMED (secondary) - Wikipedia gives the same position, cites Touma 1996 pp. 38-39 for the non-equal point, and gives rough Saba steps of about 160, 140 and 95 cents as an example (that example is uncited there, level unknown) - https://en.wikipedia.org/wiki/Arabic_maqam
- Answer to the modelling question: 24-EDO is the notation grid and a legitimate default, but intonation must be an offset table attached to the jins (and selectable by regional preset), not a property of the note name. Evidence level B for "per-jins offsets exist", no A-level numbers obtained in this pass.
- STILL NOT VERIFIED - Any measured cents table for Arabic ajnas (Marcus 1993, Abu Shumays' intonation paper: neither opened).

## 3. System cards

Common legend for "engine mapping": T = tuning (period + step list), S = scale (subset of T + tonic), W = degree weights, C = chord rule.

### Card 1a - Hindustani raga

- Sources opened: Ganguli and Rao, "On the Distributional Representation of Ragas", TISMIR 1(1), 2018, CC BY 4.0 - https://transactions.ismir.net/articles/10.5334/tismir.11 ; Thaat (secondary) - https://en.wikipedia.org/wiki/Thaat ; Saraga repo - https://github.com/MTG/saraga
- Primitive objects: svara (7 names, 12 positions: Sa and Pa fixed, Re Ga Dha Ni natural or komal, Ma natural or tivra); thaat (7-note parent scale, classification only); raga = svara set + aroha/avaroha (ascending and descending sequences, possibly different and non-linear) + vadi and samvadi (two most prominent svaras) + anuvadi (allowed) and vivadi/varjit (excluded) notes + characteristic phrases (pakad; chalan = way of moving) + per-raga intonation of some degrees (shruti) + weak notes + time of day.
- Rules a programmer can implement:
  - Thaat space: 2^5 = 32 seven-note scales (five mutable degrees with two states each); Bhatkhande kept 10: Bilawal (none altered), Kalyan (Ma+), Khamaj (ni), Bhairav (re, dha), Kafi (ga, ni), Asavari (ga, dha, ni), Bhairavi (re, ga, dha, ni), Poorvi (Ma+, re, dha), Marva (Ma+, re), Todi (Ma+, re, ga, dha). Level B, with M for the count - Thaat URL above.
  - A thaat has no separate ascent/descent and never both forms of a note; a raga may break both conditions (omit thaat notes, add foreign ones, use both forms of Ni as in Jaijaiwanti). Level B - same URL.
  - Raga identity is not the scale: allied pairs (Deshkar/Bhupali, Puriya/Marwa, Multani/Todi) share the same note set and differ in tonal hierarchy and phrases. Level A: on 55 concerts (about 21.5 h, 26 artists), fine pitch histograms separated the pairs with AUC about 0.98-0.99, while 12- or 24-bin histograms degraded sharply - TISMIR URL above.
  - Engine reading of that result: a 12-value weight vector per raga captures part of the identity, but intonation finer than 12 bins carries information, and phrases were explicitly left out of that model.
- Grammar vs repertoire: computable = thaat combinatorics, note set, aroha/avaroha as two ordered paths, weights (vadi/samvadi), forbidden notes. Corpus or teacher needed = pakad/chalan phrase inventory, ornament shapes (the svara symbol is only a mnemonic for a continuous contour, per the paper), time-of-day assignment (the Wikipedia article gives no rule, only that Bhatkhande tied it to thaat and vadi, and that some authors deny its importance).
- Evidence: thaat scheme B; distributional identity A; time theory B and contested.
- Data: Saraga (CC BY-NC 4.0 per repo, NC-SA per Zenodo tag); CompMusic Hindustani corpus (commercial audio, Dunya token).
- Open implementations: Saraga notebooks and Dunya client (AGPL-3.0 code); mirdata loaders (BSD-style).
- Engine mapping: T = 12 positions with optional per-raga cent offsets on some degrees; S = note set, but needs TWO ordered degree paths (up, down) instead of one set; W = vadi/samvadi/anuvadi/varjit as weights with a hard zero; C = none (drone on Sa, plus Pa or Ma).
- What breaks: (1) ascending and descending forms differ, and paths can be crooked (vakra), so "scale = set" is insufficient; (2) phrases are part of identity, so a raga needs a phrase lexicon and a rule "prefer these n-grams"; (3) ornament contour is identity, which a note-on/note-off MIDI stream cannot carry without bend curves; (4) no functional harmony, chord rule must be able to return "none"; (5) tonic is free and set per performer (hence the tonic datasets).
- STILL NOT VERIFIED in this card: definitions of pakad, chalan and nyas from a primary treatise; 22-shruti numbers; explicit samay rules (sandhiprakash, komal re/dha, tivra Ma).

### Card 1b - Carnatic melakarta

- Source opened (secondary): https://en.wikipedia.org/wiki/Melakarta
- Primitive objects: 16 svara names on 12 positions: S; R1 R2 R3; G1 G2 G3; M1 M2; P; D1 D2 D3; N1 N2 N3, with R2 = G1, R3 = G2, D2 = N1, D3 = N2 as the same pitch.
- Construction rule (M for the combinatorics, B for the conventions):
  - A melakarta has all seven svaras, the same in ascent and descent, in order, with S and P fixed and the upper S included.
  - Choose Ma (2 ways) x a Ri-Ga pair (6 ways: R1G1, R1G2, R1G3, R2G2, R2G3, R3G3) x a Dha-Ni pair (6 ways: D1N1, D1N2, D1N3, D2N2, D2N3, D3N3) = 72.
  - Numbering: 1-36 use M1, 37-72 use M2; 12 chakras of 6; inside a chakra only Dha-Ni changes.
  - Implementable index (derived from the three statements above): for n in 1..72, k = n-1; ma = k div 36; rg = (k mod 36) div 6; dn = k mod 6, with the pair lists in the order given. Semitone positions: R1=1 R2=2 R3=3 G1=2 G2=3 G3=4 M1=5 M2=6 P=7 D1=8 D2=9 D3=10 N1=9 N2=10 N3=11.
  - Test vector from the source: Harikambhoji = number 28, giving ma = M1, rg = R2G3, dn = D2N2.
  - Katapayadi: the first two syllables of the name encode two digits which, reversed, give the number (Ha = 8, ri = 2, so 28). The consonant-digit table was not in the page read.
- History as stated there: Ramamatya proposed melas about 1550; Venkatamakhin set out the 72 in the 17th century; Govindacharya standardised the present sampurna set (no date given); the Dikshitar school uses a different 72 with incomplete scales.
- Grammar vs repertoire: the 72 parents are pure combinatorics. Janya ragas (subsets, zigzag orders, foreign notes) and gamakas are repertoire; the parent of a janya is partly a matter of convention (Hindolam example).
- Evidence: M (count, index), B (naming, conditions).
- Data: Saraga Carnatic; Carnatic Varnam dataset (28 recordings with svara notation, Zenodo 1257117, licence not read); CompMusic Carnatic corpus.
- Engine mapping: fits the generic model exactly as S over N = 12 with a generator function melakarta(n). The enharmonic naming (R3 vs G2 on the same key) needs a "degree name" attribute separate from pitch.
- What breaks: vivadi melas (those with R3 or D3, or G1 or N1) put two "different" degrees a semitone apart with a gap after, which a diatonic-minded chord rule will mis-stack; gamaka is identity; janya ragas reintroduce the up/down asymmetry of card 1a.

### Card 2a - Arabic maqam

- Sources opened: Abu Shumays 2013 (see 2.7); MaqamWorld jins page - https://www.maqamworld.com/en/jins.php ; Wikipedia (secondary) - https://en.wikipedia.org/wiki/Arabic_maqam
- Primitive objects: jins = 3-, 4- or 5-note fragment with fixed intervals under transposition; its tonic; its ghammaz (second emphasis note, usual junction to the next jins); leading tone below the tonic; "baggage" notes above and below that belong to its vocabulary, sometimes with alternatives; maqam = pathway through several ajnas; sayr = habitual route; modulation.
- Rules:
  - A jins is defined by intervals plus behaviour around the tonic, not by absolute pitch. B - MaqamWorld URL.
  - Sizes listed by MaqamWorld: 3 notes (Sikah, Musta'ar); 4 (Bayati, Hijaz, Kurd, Upper Rast, Upper Ajam, Lami, Hijaz Murassa); 5 (Rast, Nahawand, Nikriz, Ajam, Jiharkah, Athar Kurd, Sazkar, Ajam Murassa); others with no fixed size (Saba and its variants, Hijazkar, Sikah Baladi, Mukhalif Sharqi, Nahawand Murassa). B - same URL.
  - Ajnas are joined conjunctly or overlapping, never disjunct. B (Abu Shumays p. 237).
  - Modulation normally pivots on the ghammaz. B - MaqamWorld URL.
  - Three levels of change: accidental inside a jins; jins-to-jins move inside the maqam (the common case); true maqam-to-maqam modulation (rare before 1950 in his corpus). B/C (Abu Shumays pp. 251-252; he notes Marcus describes modulation between whole maqamat instead).
  - A maqam is a network of ajnas and paths, densely connected ("small-world"), rather than one octave scale. C (one author's model, argued from repertoire) - Abu Shumays pp. 244-253.
  - Many maqamat do not repeat at the octave, not only Saba; in one Bayati Shuri path the upper tonic lies a seventh above the root. B/C (p. 235 fn. 4, p. 246).
  - Sayr: start low, middle or high; formalised by him as most frequent ajnas and their order (p. 242).
  - Intonation: see 2.7.
- Grammar vs repertoire: computable = jins catalogue (intervals, tonic, ghammaz, baggage), junction rule, graph of allowed moves. Repertoire = edge weights of that graph (which path is typical for which maqam), exact intonation, phrase vocabulary; all learned by ear.
- Evidence: B for the catalogue, C for the network model, no A obtained.
- Data: MaqamWorld is all rights reserved; Arab-Andalusian corpus (CC BY-NC 4.0) covers the Moroccan nawba tradition, a different repertoire from Eastern maqam; no open Eastern-maqam symbolic corpus was found in this pass.
- Open implementations: none verified in this pass (Leimma/Apotome and similar tools were not opened) - STILL NOT VERIFIED.
- Engine mapping: T = 24 steps per octave as the naming grid plus a per-jins offset table in cents; S = ordered list of jins instances (jins id, start degree) rather than a bitmask; W = tonic and ghammaz of the active jins, re-evaluated when the active jins changes; C = none.
- What breaks: (1) octave equivalence cannot be assumed, the scale object must be allowed a span other than the period or no period at all; (2) the "current tonic" is local to a jins and moves during a phrase; (3) the same note name has different pitch in different ajnas, so pitch = f(degree, jins), not f(degree); (4) different jins choice going up and coming down is reported by some theorists (Al-Hilu, cited p. 242 fn. 18); (5) no harmony.

### Card 2b - Turkish makam

- Sources opened: Wikipedia (secondary, built on Signell 1977) - https://en.wikipedia.org/wiki/Turkish_makam ; SymbTr README (see 2.6).
- Primitive objects: koma (1/53 octave); interval names by comma count; tetrachord and pentachord genera; durak (final), guclu (dominant, start of the second genus), yeden (leading tone); seyir (melodic direction); genisleme (extension beyond the octave frame).
- Rules (B, Arel-Ezgi-Uzdilek convention):
  - Octave = 53 equal commas; whole tone = 9. Intervals: koma 1, eksik bakiye 3, bakiye 4, kucuk mucenneb 5, buyuk mucenneb 8, tanini 9, artik ikili 12-13.
  - Only 24 of the 53 positions are named and used in notation; accidentals of 1, 4, 5, 8, 9 commas.
  - A makam = one tetrachord + one pentachord in either order; six basic genera (Cargah, Buselik, Kurdi, Ussak, Hicaz, Rast), transposable.
  - Guclu is usually degree 5, sometimes 4 or 3; it acts as a temporary tonic.
  - Seyir has three values: ascending, descending, descending-ascending. Two makams with the same pitch set can differ only by seyir.
  - Some makams change a degree by direction (Rast lowers its leading tone by 4 commas in descent).
  - Computed (M): one comma = 1200/53 = 22.64 cents.
- Grammar vs repertoire: genus arithmetic and seyir class are computable; characteristic phrases and actual intonation are repertoire.
- Evidence: B. The claim that measured practice departs from AEU (Bozkurt, Yarman, Karaosmanoglu, Akkoc, J. New Music Research 2009) could not be opened - STILL NOT VERIFIED (tried the IYTE repository page: bot wall; METU page: URL too long for the fetcher).
- Data: SymbTr CC BY-NC-SA 4.0 (scores carry AEU accidentals); CompMusic makam corpus; OTMM datasets "other-open".
- Open implementations: tomato (AGPL-3.0); adaptive-tuning package named in the SymbTr README for synthesising a score in AEU or in the tuning measured from a recording (licence not read).
- Engine mapping: the cleanest fit of all non-Western cards. T = 53-EDO; S = 7-of-53 subset built from two genera; W = durak, guclu, yeden; plus one extra scale attribute "seyir" in {up, down, down-up}; C = none.
- What breaks: direction-dependent degrees (needs the two-path scale of card 1a); 24 named pitches out of 53 means a note-name layer distinct from T; practice vs theory gap means T should be swappable per performance.

### Card 3 - Persian dastgah (brief)

- Source opened (secondary, built on Farhat 1990 and Nettl 1987): https://en.wikipedia.org/wiki/Dastgah
- Primitive objects: gusheh (one of about 365 model melodies); dastgah = ordered collection of gushehs; radif = the whole repertoire, codified in the 19th century (Mirza Abdollah); per-gusheh functional notes: finalis, opening pitch, secondary stopping pitch, emphasised pitch, variable note (two alternative pitches chosen by context); koron = half-flat sign.
- Rules: 12 commonly played systems, usually grouped as 7 dastgahs with the others as dependent avaz (Abu-ata, Dashti, Afshari, Bayat-e-Tork under Shur; Bayat-e-Esfahan under Homayun). A performance moves through gushehs and returns. B.
- Grammar vs repertoire: almost entirely repertoire. The radif is a memorised corpus; the computable part is only per-gusheh note set and functional notes.
- Evidence: B. STILL NOT VERIFIED: Farhat's interval sizes in cents, Vaziri's 24-quarter-tone proposal, the terms shahed/ist/moteghayyer/forud (not in the page read), any open radif dataset.
- Engine mapping: treat a gusheh as a jins-like object (note subset + four functional-note weights + optional variable degree); a dastgah as an ordered graph of gushehs. Same breakages as maqam, plus the "variable note" needs a degree with two selectable tunings.

### Card 4 - Javanese and Balinese gamelan

- Sources opened: Pathet (secondary; Lindsay 1992, Kunst 1949, Hood 1977) - https://en.wikipedia.org/wiki/Pathet ; Slendro (secondary) - https://en.wikipedia.org/wiki/Slendro ; Alves, "Graphic Representation of Some Gamelan Tunings" - https://pages.hmc.edu/alves/laras.html ; Scala archive files read directly - https://www.huygens-fokker.org/docs/scales.zip
- Primitive objects: laras (tuning system): slendro, 5 tones numbered 1 2 3 5 6; pelog, 7 tones 1-7 of which 5 are used at a time; pathet (modal category inside a laras); seleh (phrase-final tone); balungan (skeleton melody); paired detuned instruments in Bali.
- Tuning facts:
  - No two gamelans share a tuning, in pitch or in interval structure; instruments inside one gamelan agree. B (Lindsay 1992 pp. 39-41, via Slendro URL).
  - Measured-tuning source: Surjodiningrat, Sudarjana, Susanto (1972, 2nd ed. 1993) measured the central-octave saron of 76 Central Javanese gamelans and whole ensembles for a few; Hood (1966) measured every instrument of Kyahi Mendung. Alves did not reprint the numbers because the books are under copyright - Alves URL.
  - Numbers readable today in the Scala archive (A, second-hand; each file's description names its source). Cents from degree 1:
    - Slendro, average of 30 gamelans (Surjodiningrat et al. 1993): 231, 474, 717, 955, 1208
    - Slendro, average of 28 (van Zanten 1980): 233, 472, 718, 961, 1213
    - Slendro, Kyahi Kanyut Mesem, Solo: 223, 476, 712, 937, 1200
    - Pelog, Kyahi Kanyut Mesem: 125, 271, 523, 688, 788, 955, 1200
    - Pelog, Kantjilbelik, Yogya (Surjodiningrat 1972): 125, 256, 523, 668, 788, 934, 1200
    - Pelog, "normalised" average of 39 Javanese gamelans (Kunst 1949): 120, 270, 540, 670, 785, 950, 1200
    - Balinese gamelan gong, Pliatan (McPhee 1966), 5-tone: 148, 269, 639, 763, 1200
    - Balinese kebyar, three tuning types (Toth 1993), 5-tone: begbeg 120, 234, 666, 747; sedung 136, 291, 670, 804; tirus 197, 377, 724, 828
  - The two slendro averages close at 1208 and 1213 cents, not 1200: measured octave stretch. A.
  - The archive holds 61 scale files described as slendro, 70 as pelog, 76 as gamelan (counted on descriptions).
- Pathet rules (B, with a caveat stated by the source):
  - Slendro: nem, sanga, manyura. Pelog: lima, nem, barang (and pelog manyura, rare).
  - Stressed / strong / avoided tone: nem (pelog lima) 2 / 5 / avoids 1; sanga (pelog nem) 5 / 1 / avoids 3; manyura (pelog barang) 6 / 2 / avoids 5. In pelog the rare tone is 7 for lima and nem, 1 for barang.
  - Pelog bem = pathet built on 1 2 3 5 6 (covers lima and nem); barang replaces 1 by 7.
  - Cadence formulas attributed to Hood's early work (slendro nem 6-5-3-2, sanga 2-1-6-5, manyura 3-2-1-6; pelog lima 5-3-2-1, nem 2-1-6-5, barang 3-2-7-6) are described by the same page as largely disproven: do not hard-code them as rules; level C.
  - Pathet also constrains which elaboration patterns (cengkok) are allowed; many pieces mix pathets.
- Grammar vs repertoire: computable = laras as a per-ensemble tuning table, pathet as weight vector + avoided tone + seleh preference. Repertoire = cengkok vocabularies per instrument, which piece is in which pathet.
- Evidence: tunings A; pathet weights B; cadence formulas C.
- Engine mapping: T = per-ensemble table with a period that is itself a parameter (1208 cents is a legitimate period); S = 5-of-7 subset for pelog, full set for slendro; W = pathet weights with a hard "avoid"; C = none (stratified heterophony around the balungan, to be handled by a texture rule, not a chord rule).
- What breaks: (1) no canonical T, a preset must be named after an ensemble; (2) stretched and unequal octaves, so "degree + k periods" is only approximate and a full per-key table (as MTS key-based dumps allow) is the faithful representation; (3) Balinese paired tuning needs two tunings sounding at once, a few hertz apart, which is a synthesis-side property that a single MIDI stream expresses only with two channels; (4) inharmonic bar spectra are part of why the tunings work (Sethares, dossier3), so a preset played on a harmonic synth will not sound "in tune".
- STILL NOT VERIFIED: an open-access article reprinting the full Surjodiningrat table (Rahn's York University PDF returned as unreadable binary); typical beat rate of Balinese paired tuning.

### Card 5 - Chinese and Japanese pentatonic (brief)

- Source opened (secondary): https://en.wikipedia.org/wiki/Pentatonic_scale
- Chinese: five mode names gong, shang, jue, zhi, yu = the five rotations of the anhemitonic pentatonic set. On C: gong C D E G A; shang C D F G Bb; jue C Eb F Ab Bb; zhi C D F G A; yu C Eb F G Bb. B. Derived (M): step patterns in semitones gong 2-2-3-2-3, shang 2-3-2-3-2, jue 3-2-3-2-2, zhi 2-3-2-2-3, yu 3-2-2-3-2.
- Japanese: yo scale = anhemitonic pentatonic (shomyo, gagaku); in scale = its hemitonic counterpart. B. The page gives no interval list for in, hirajoshi or miyako-bushi - STILL NOT VERIFIED, together with the sanfen-sunyi (stacked fifths, 3:2 up and 4:3 down) derivation and the 12 lu.
- Grammar vs repertoire: mode = rotation is fully computable; which tone is final and how auxiliary tones (bian) are used is repertoire.
- Engine mapping: fits with no change: S = 5-of-12 bitmask, mode = rotation, W = final-tone weight. With a Pythagorean T the same S gives the historical tuning.
- What breaks: nothing structural. Japanese scales reported with different ascending and descending forms would need the two-path scale; not confirmed in the page read.
- Data: jingju corpus (CC BY-NC 4.0 parts), 92 jingju scores in MusicXML on the CompMusic site (licence not stated per dataset).

### Card 6 - West African / Afro-Cuban pitch-related concepts

- Not researched in this pass (budget spent on the items above). STILL NOT VERIFIED: the structural isomorphism between the 12-pulse "standard pattern" (2-2-1-2-2-2-1) and the diatonic scale (Pressing 1983; Toussaint), equidistant heptatonic tunings (the Scala archive does cite van Zanten 1980 on the Malawi asena scale and holds 13 files described as African), and equi-pentatonic/heptatonic xylophone tunings. Nothing here should enter the engine yet. The only design note that can be made safely (M): if rhythm and pitch both use "k-of-N cyclic subset" objects, the same data structure serves both.

### Card 7 - Just intonation, Partch, Bohlen-Pierce, EDOs, regular temperaments

- Sources opened (all secondary): https://en.wikipedia.org/wiki/Tonality_diamond ; https://en.wikipedia.org/wiki/Bohlen%E2%80%93Pierce_scale ; https://en.wikipedia.org/wiki/Regular_temperament . Partch's Genesis of a Music was not opened: no page reference is given here.
- Tonality diamond (M for the construction, C for its musical use):
  - n-limit diamond = all ratios a/b with a, b odd numbers up to n, reduced to one octave.
  - Rows with a fixed denominator are otonalities (segments of a harmonic series); rows with a fixed numerator are utonalities (segments of a subharmonic series); the shared number is the numerary nexus.
  - Sizes: 5-limit 7 pitches, 7-limit 13, 9-limit 19, 11-limit 29, 13-limit 41, 15-limit 49.
  - Partch used the 11-limit diamond (identities 1 3 5 7 9 11); the idea is credited first to Max F. Meyer, 1929.
  - STILL NOT VERIFIED: Partch's 43-tone scale and how it fills the 29-pitch diamond; any page of Genesis of a Music.
- Bohlen-Pierce (M for the numbers):
  - Period 3:1 = 1901.955 cents (the "tritave"), 13 equal steps of about 146.30 cents.
  - Just version, cents from 1/1: 27/25 133.24; 25/21 301.85; 9/7 435.08; 7/5 582.51; 75/49 736.93; 5/3 884.36; 9/5 1017.60; 49/25 1165.02; 15/7 1319.44; 7/3 1466.87; 63/25 1600.11; 25/9 1768.72; 3/1 1901.96.
  - Reference chord 3:5:7 = steps 0, 6, 10; "minor" 0, 4, 10.
  - Lambda scale: 9 of the 13 steps, step pattern (in BP steps, derived from the ratios) 2-1-1-2-1-2-1-2-1.
  - Published independently by Bohlen (1978), van Prooijen (1978) and Mathews, Roberts, Pierce (1984).
- Equal divisions (computed, M): step = 1200/N cents: 19-EDO 63.16; 22-EDO 54.55; 31-EDO 38.71; 53-EDO 22.64. The page read confirms only that 31-EDO extends quarter-comma meantone and 53-EDO extends Pythagorean tuning. Best approximations of 3/2 and 5/4 in each EDO are a one-line computation and should be generated, not hard-coded.
- Regular temperament (B/M, thin source): tuning generated by a period (usually the octave) and a small number of generators (usually a tempered fifth); meantone flattens the fifth so the syntonic comma vanishes; 12-TET makes the Pythagorean comma vanish. STILL NOT VERIFIED from an authoritative text: rank, mapping (val), MOS scales, fractional-octave periods (Xenharmonic Wiki blocked; Milne-Sethares-Plamondon and Erlich not opened).
- What "modulo N" must support, as a requirement list derived from the above:
  - period as a ratio or cents value, not hard-wired to 2/1 (BP: 3/1; gamelan: about 1208 cents);
  - N steps either equal (EDO, ED3) or an explicit list (JI, measured sets);
  - optional "generated" description: period + generator + count (produces meantone, Pythagorean, MOS-type scales); stored alongside, never instead of, the explicit step list;
  - pitches kept as exact ratios when the source is rational, so otonal/utonal chord rules can test harmonic-series membership exactly;
  - chord rule pluggable: "stack every second scale degree" is meaningless in the diamond and in BP; needed alternatives are "harmonics a:b:c of a virtual fundamental, quantised to T" and "fixed step pattern" (0-6-10 in BP);
  - interval-class arithmetic must take N and the period from the tuning: inversion in BP is about 3/1, not 2/1.
- What breaks: MTS scale/octave messages and any "12 offsets per octave" transport cannot carry BP, 19/22/31/53-EDO or stretched tunings; only key-based MTS, MTS-ESP or per-note bend can. Note names stop being unique (31-EDO distinguishes C sharp from D flat), so spelling needs a per-tuning naming table.
- Evidence: M throughout for arithmetic; C for claims that otonal = consonant.

### Card 8 - Barbershop / a cappella adaptive tuning (brief)

- No source with numbers could be opened: Hagerman and Sundberg, "Fundamental frequency adjustment in barbershop singing" (KTH STL-QPSR 1980) exists in library catalogues, but the KTH PDF address tried returned a server error; Dai and Dixon (JASA 2019, SATB quartets, accepted version on the QMUL site) was found by search and not read. STILL NOT VERIFIED. No rule proposed.
- Design placeholder only: adaptive tuning = per-chord retuning of each voice toward small-integer ratios against the chord root, with a drift policy. It needs the per-note channel of MPE or MTS single-note messages; it must not be given numeric targets until a measured source is read.

## 4. Still not verified

1. Xenharmonic Wiki licence - Copyrights page blocked (client error, then 403 challenge), Main_Page and About readable but without licence text, one search.
2. Scala archive licence - no statement on the downloads page or in any of the 5,401 files; Scala home page and program licence not read.
3. MPE v1.1 PDF free download - page read, Drive link not tested; technical facts taken from RP-053 v1.0 on an unofficial mirror.
4. MTS first ratification year.
5. Host-specific MTS-ESP support notes - not in the repo; ODDSound site not opened.
6. Measured cents for Arabic ajnas - Marcus 1993 and Abu Shumays' intonation paper not opened.
7. Bozkurt et al. 2009 (theory vs measured Turkish intonation) - two repository pages unreachable.
8. Open Eastern-Arabic maqam corpus or open maqam software (Leimma, Apotome) - not searched to conclusion.
9. Hindustani: primary definitions of pakad, chalan, nyas; 22 shrutis; samay rules.
10. Katapayadi consonant table; date of Govindacharya.
11. Persian: Farhat's interval sizes, Vaziri's quarter-tone scheme, shahed/ist/moteghayyer/forud, any radif dataset.
12. Gamelan: full Surjodiningrat tables in an open paper (Rahn PDF unreadable); Balinese beat rates.
13. Japanese in, hirajoshi, miyako-bushi intervals; Chinese sanfen-sunyi derivation and the 12 lu.
14. West African / Afro-Cuban pitch-related concepts - not researched.
15. Partch, Genesis of a Music (43-tone scale, page references); rank, val, MOS, fractional periods from an authoritative regular-temperament text.
16. Barbershop measured intervals; plus Dunya terms of use and three Zenodo licences (7278505, 7278510, 1257113: API returned nothing twice).

## 5. What this changes for the engine

1. Scale must be an ordered structure, not a set: allow two degree paths (up, down) and per-direction alterations. Raga, makam (Rast), melodic minor and some maqam descriptions all need it; a bitmask alone cannot hold any of them.
2. Add a "fragment" level between tuning and scale: jins / tetrachord-pentachord / gusheh = interval list + local tonic + junction note + neighbour notes. Maqam, makam and dastgah then load as lists of fragments; the active fragment, not the scale, supplies the current tonic and weights.
3. Tuning offsets must be attachable to the fragment or the mode, not only to the pitch class: pitch = f(degree, active fragment, preset). 24-EDO and 53-EDO stay as naming grids.
4. Period is a parameter and may be unequal per register: support ratio or cents periods (3/1, about 1208 cents) and, for measured ensembles, a full per-key table. Octave equivalence must be a property a system declares, not an assumption of the interval arithmetic.
5. Weights need a hard "forbidden" value and a "phrase-final" role besides tonic/dominant-like emphasis (varjit notes, pathet avoided tone, seleh, durak/guclu/yeden, finalis/stopping note).
6. Chord rule must be able to return nothing, and texture must then come from another rule (drone, heterophony). For JI and BP, add "harmonic-series segment" and "fixed step pattern" chord builders; keep ratios exact where the tuning is rational.
7. Output path, in order of fidelity: MTS-ESP master (needs shipping the closed libMTS binary and being the only master in the session), MTS single-note or key-based SysEx (0.0061-cent resolution, any tuning), MPE per-note bend (about 0.59 cent per unit at the default +/-48 range, one note per channel), MTS scale/octave (12-class, octave-repeating only: unusable for cards 4 and 7). Being an MTS-ESP client as well costs two source files under a no-conditions licence.
8. Tuning I/O: tuning-library (MIT) covers .scl, .kbm and .ascl and equal divisions of any span, but forces C++20 and has no MTS output; the SysEx writer is the project's own job, and the byte layouts in 2.1 are enough to write it.
9. Data policy: no open, permissive corpus exists for any of these traditions in what was read. Everything is non-commercial, often share-alike, or unlicensed (Scala archive, MaqamWorld, Xenharmonic Wiki). Ship only rules re-derived from cited sources and a handful of tunings re-entered from their original publications with the citation in the preset; never bundle the Scala zip or SymbTr.
10. Rule metadata: mark thaat/melakarta combinatorics and EDO/JI arithmetic M; catalogue conventions B; the maqam network model and Hood's pathet cadences C; gamelan tunings and the allied-raga result A. Add a per-rule field "repertoire needed" so the UI can say honestly when a system is loaded as scale + weights only.
