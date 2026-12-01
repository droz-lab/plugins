# Second pass E - market, plugin technique (Ableton Live first), datasets and licences

## 1. Scope and method

- Date: 1 Dec 2026. Scope: first-pass open points of dossier1 (market), dossier2 (datasets), dossier5 (plugin technique), dossier6 (assistant), items A to D of the task. Target host: Ableton Live 12 on Windows.
- Method: pages fetched and read today (Ableton help centre, Live 12 manual and release notes, Live 13 beta notes, JUCE source and git tags, Cycling '74 docs, vendor pages, licence files read from the repositories, Zenodo and Hugging Face record metadata). Release notes were scanned with a keyword filter (MIDI out, MIDI From, sandbox, separate process, multi-bus, chord track, Extensions), so "nothing found" means "no line matched".
- Budget: about 68 tool calls (above the 25-45 target; the scope had about 80 items). Search kept working. Items not reached are in section 4. Licence remarks are a reading, not legal advice.

Status key: CONFIRMED / CORRECTED / STILL NOT VERIFIED (SNV). Evidence level given only where a point could become an engine or design rule.

## 2. Findings

### A. Ableton Live and MIDI-generating VST3 plugins

#### A1. Where the plugin must sit, and what Live lists as a MIDI source

- CONFIRMED - Ableton's own recipe: load the VST on a MIDI track, create a second MIDI track, set its "MIDI From" type to the plugin's track and the lower chooser to the plugin, set Monitor to In. The article is marked for all Live versions and all operating systems. AU plugins cannot do this (no direct MIDI out in that format as Live hosts it). The article does not distinguish VST2 from VST3 and does not say whether the plugin must be an instrument - https://help.ableton.com/hc/en-us/articles/209070189-Accessing-the-MIDI-output-of-a-VST-plug-in
- STILL NOT VERIFIED (from Ableton text) - whether Live 12 lists the MIDI output of a VST3 loaded as an AUDIO EFFECT. No Ableton page says either way. Two pieces of indirect evidence, both pointing to "instrument only":
  - Scaler forum, 21 Jul 2025: the person answering for Scaler says to use the Scaler 3 VST instrument, because the AU and the audio-effect build have no MIDI output in Live; the plugin then appears in the lower chooser of the destination track (which otherwise shows Post FX) - https://forum.scalermusic.com/t/scaler-3-as-plug-in-within-live-12/23270 . Caveat: this may describe Scaler's own audio-effect build (which may not declare a MIDI output) rather than a Live rule.
  - JUCE forum, 5 Mar 2023 (JUCE 7.0.3, Live 11, macOS): a MIDI-only VST3 did not show up in Live until a stereo input bus was added next to the output bus, only when the host is Live; Live then treated it as an audio effect (audio routing choosers). The thread does not confirm that MIDI could be tapped from it - https://forum.juce.com/t/vst3-midi-plugins-wont-load-in-ableton-live/36323?page=2
- CONFIRMED (developer and user sources, not Ableton) - Live has no slot for a third-party "MIDI effect" plugin in front of an instrument on the same track. Xfer's developer wrote in Dec 2020 that this works in Bitwig or Logic but not in Live, the VST format having no MIDI-effect type that Live honours; JUCE forum users said the same in Aug 2021 (only Live's native devices and Max for Live devices can sit before an instrument), and one reports that a MIDI-effect build may instantiate but no synth can be placed after it - https://xferrecords.com/forums/posts/75836 ; https://forum.juce.com/t/vst3-midi-plugins-wont-load-in-ableton-live/36323?page=2
- CONFIRMED - same thread, Sep 2022: enabling plugin MIDI input and MIDI output WITHOUT the "MIDI effect" flag is what worked for one developer in Live - https://forum.juce.com/t/vst3-midi-plugins-wont-load-in-ableton-live/36323?page=2
- STILL NOT VERIFIED - behaviour of the "Fx|Instrument" VST3 sub-category in Live: no source mentions it.

Vendor-stated Live setups (what each source actually says):

| Vendor / tool | Tracks | Receiving track settings | Channels | Status and source |
| :- | :- | :- | :- | :- |
| Scaler 3 (routing guide) | 2 MIDI tracks minimum: one hosts Scaler 3 (VST2/VST3, not AU), one hosts the target instrument | MIDI From type = Scaler track, channel chooser = "Scaler 3"; Monitor In, or Auto with the track armed | Live merges everything: the receiver gets all Scaler tracks whatever their output channel. Advice: set every Scaler track but one to "None". For several targets: one Scaler instance per target, kept together by the 3.1 multi-instance sync | CONFIRMED - https://scalermusic.com/wp-content/uploads/2025/06/Scaler-3-MIDI-Output-DAW-Routing-Guide.pdf |
| Cthulhu (Xfer) | Cthulhu on its own track, instrument on another | Monitor In on the instrument track (Auto still needed to hear recorded playback, per a user) | Not discussed | CONFIRMED (forum answers by the developer, Dec 2020) - https://xferrecords.com/forums/posts/75836 |
| RapidComposer / Melodya | 2 tracks | Input = "n-RapidComposer", chooser below = "RapidComposer" (not Pre/Post FX), Monitor In | A user's question about separate channels has no answer in the thread | CONFIRMED (vendor forum on KVR, post date not shown) - https://www.kvraudio.com/forum/viewtopic.php?p=8039167 |
| HY-SEQ32 (user workaround) | Sequencer hosted inside Blue Cat PatchWork; one Blue Cat Connector per channel sending to a receiving Live track | Network or "App" transport between Connector instances | User states all plugin MIDI lands on channel 1 in the receiving Live track; workaround costs CPU, needs paid plugins, less stable | CONFIRMED (user report, 23 Jun 2022) - https://www.kvraudio.com/forum/viewtopic.php?p=8643659 |
| Captain Plugins 8 | Not given | Page only says a "MIDI OUT" route exists for instruments outside the built-in ones, and that Melody and Deep follow Chords | Not given | Partly CONFIRMED - https://mixedinkey.com/captain-plugins/ |
| LANDR Composer | Not given | Page only describes dragging the generated MIDI onto a DAW track | Not given | Partly CONFIRMED - https://www.landr.com/plugins/landr-composer |
| InstaChord 2 | Not given | Page says it works in hosts with MIDI routing; Live 9 and newer listed as tested | Not given | Partly CONFIRMED - https://www.waproduction.com/plugins/view/instachord-2 |
| Stochas | Not given | README only lists Ableton among tested hosts | Not given | Partly CONFIRMED - https://raw.githubusercontent.com/surge-synthesizer/stochas/main/README.md |

- STILL NOT VERIFIED - Riffer, Sugar Bytes (Nest, Thesys), InstaComposer, Orb, Synfire Drones manual: not opened (the KVR thread on Nest and Live failed to load; its title says Nest's separate voices cannot be routed into Live).

#### A2. Channel merging; Live 12.x and Live 13 beta

- CONFIRMED - Ableton's text: on internal track-to-track routing Live merges all MIDI channels into one, so one plugin cannot feed separate tracks by channel - https://help.ableton.com/hc/en-us/articles/209070189-Accessing-the-MIDI-output-of-a-VST-plug-in
- CONFIRMED - the reverse direction keeps channels: a track's "MIDI To" can address a plugin on a chosen MIDI channel (multi-timbral instruments) - same article, and Live 12 manual, section 17.5.2.6 - https://www.ableton.com/en/live-manual/12/routing-and-i-o/
- CONFIRMED (by keyword filter) - Live 12 release notes contain no change to plugin MIDI output routing or per-channel input from a plugin; the only plugin-MIDI items are VST3 program change support and fixes - https://www.ableton.com/en/release-notes/live-12/
- CONFIRMED (by keyword filter, notes up to 13.0b28) - Live 13 beta notes contain nothing on plugin MIDI out, several event buses, per-channel plugin sources, a chord track, or plugin sandboxing. Plugin-related items are ARA in Arrangement (VST3 only), Device Slots in the mixer, Auto-Scale Plug-in Window off by default with a legacy DPI launch option, and one Extensions SDK line - https://www.ableton.com/en/release-notes/live-13-beta/

#### A3. Several event output buses

- CONFIRMED - JUCE VST3 wrapper (master = 9.0.6): getBusCount returns exactly 1 for event outputs when the plugin produces MIDI, 1 for event inputs when it wants MIDI; the single output bus is named "MIDI Output" - https://raw.githubusercontent.com/juce-framework/JUCE/master/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp (function getBusCount, around line 3187)
- CONFIRMED - the JUCE forum request for several VST3 event output buses (27 Apr 2017) got no JUCE team answer and no patch - https://forum.juce.com/t/implementing-multiple-vst3-event-output-buses-midi/22023
- STILL NOT VERIFIED - how Live shows a VST3 with two or more event output buses. No source found. Needs a bench test with a non-JUCE or patched build.

#### A4. Drag and drop of a MIDI file from a JUCE plugin into Live

- CONFIRMED - historic Windows crash: with JUCE 5.4.1 on Windows 10, performExternalDragDropOfFiles crashed in Studio One 4, Live and Reaper after a session was closed and reopened; a JUCE engineer pointed to a fixing commit (4cef024) on 6 Feb 2019 and the reporter confirmed - https://forum.juce.com/t/external-drag-and-drop-problem-in-plugin-with-some-daws/31380
- First-pass points stand (file must still exist when Live reads it; 2025 crash when the drag starts right after a focus change) - not re-read today.
- STILL NOT VERIFIED - Session slot versus Arrangement behaviour on Windows, and administrator/UIPI or DPI pitfalls: no JUCE forum thread found that documents them. One adjacent data point only: a Scaler user reported plugin scanning working only when run as Administrator (not a drag report) - https://forum.scalermusic.com/t/scaler-3-user-feedback-suggestions/20730?page=11

#### A5. One process or several (shared state between instances)

- STILL NOT VERIFIED (no Ableton statement) - Ableton's plugin troubleshooting article says nothing on process model, isolation or sandboxing - https://help.ableton.com/hc/en-us/articles/5232428442002 ; neither do the Live 12 and Live 13 beta notes (keyword filter).
- CONFIRMED as developer opinion only (level: forum, not vendor): June 2020, JUCE forum - static data is shared between instances loaded in one process; one developer had not yet met a DAW where his plugins did not share singletons; Live appeared to keep plugins in the host process; Bitwig runs plugins as separate processes when its hosting setting says so - https://forum.juce.com/t/singleton-instance-shared-between-plugin-instances/39867
- CONFIRMED as user opinion: May 2025, Ableton forum - a user argues sandboxing would need a major re-architecture of Live; no staff reply in the thread - https://forum.ableton.com/viewtopic.php?p=1818161
- STILL NOT VERIFIED - Reaper, FL Studio, Cubase, Logic process models (not researched today; an Apple developer forum thread on sharing between AU MIDI FX instances in Logic appeared in results but was not opened).

#### A6. JUCE 9.0.6 and controller output

- CONFIRMED - tag 9.0.6 exists; its commit ("JUCE version 9.0.6") is dated 19 Nov 2026, and CMakeLists at that tag declares 9.0.6. Read through git (ls-remote and a shallow clone of the tag); the GitHub releases web page was not readable from here - https://github.com/juce-framework/JUCE (tag 9.0.6, commit 654bdbc)
- CONFIRMED (user-level evidence, A for the observed behaviour) - CC output from a JUCE VST3 in Live: in 2022-2023 Live 11 passed some CC numbers (1, 2, 4) and dropped CC numbers that MIDI 1.0 leaves undefined (3, 20-22), while the VST2 build passed them; on 3 Jul 2024 a user reported undefined CCs working in Live 11.3.25 and 12.0.10 on Windows and macOS for VST2 and VST3. No Ableton or JUCE team statement. Pitch bend and program change output are not covered - https://forum.juce.com/t/midi-cc-from-vst3-in-ableton-live-11/51107

#### A7. Writing clips into a Set, and detecting hand edits

- CONFIRMED (key point) - the Live Object Model makes Clip.notes an observable property: the observer fires when the clip's note list changes (MIDI clips only). Notes carry stable note_id values; get_notes_extended and get_all_notes_extended return them, apply_note_modifications edits existing notes in place, remove_notes_by_id deletes by id (Live 11.0 and later) - https://docs.cycling74.com/apiref/lom/clip/ . So a Max for Live device or a Remote Script CAN be told that a clip was edited by hand, then diff the notes by id.
- CONFIRMED - AbletonOSC: MIT licence (copyright Daniel John Jones and contributors); OSC commands to get, add and remove notes in a clip; the README's clip listener list shows playing position, and no notes listener appears there - https://raw.githubusercontent.com/ideoforms/AbletonOSC/master/README.md ; https://raw.githubusercontent.com/ideoforms/AbletonOSC/master/LICENSE.md . A notes listener would have to be added to the script (the LOM supports it, see above) - inference.
- CONFIRMED - ableton-mcp (ahujasid): MIT licence - https://raw.githubusercontent.com/ahujasid/ableton-mcp/main/LICENSE
- CONFIRMED - Extensions SDK: still beta; needs Live 12.4.5 beta or later, Suite only; the SDK is free of charge; third parties may sell Extensions; an Extension runs once from a context-menu action and stops; Ableton says it is not meant for real-time MIDI monitoring or for reacting to playback - https://help.ableton.com/hc/en-us/articles/27303428331420 ; https://ableton.github.io/extensions-sdk/
- CONFIRMED (third-party cheatsheet, not Ableton's reference) - API shape: commands registered by id, context-menu actions per scope (MIDI clip, clip slot selection, track), synchronous getters (tempo, scale, grid, tracks, clip slots, a clip's notes), clip notes writable through a setter, writes grouped in a transaction that forms one undo step, create/delete/duplicate asynchronous - https://othmanadi.github.io/loophole/build-your-own/api-cheatsheet/
- CONFIRMED - the SDK is carried into Live 13 beta (13.0b26 note: step sequencer clips no longer count as MIDI clips for the Extensions SDK) - https://www.ableton.com/en/release-notes/live-13-beta/
- STILL NOT VERIFIED - Extensions SDK licence text and any change-listener API: the reference documentation and SDK download sit behind the Centercode beta login. Nothing readable today documents listeners; the FAQ's "runs once" model argues against them.
- CONFIRMED - Max for Live MIDI Tools: the guide's Limitations section lists only three things - audio (MSP) objects do not work, node.script is unsuitable because it answers asynchronously from another process, and the transport object reports unreliable values. It does not restrict js/v8, externals or network objects - https://docs.cycling74.com/userguide/m4l/live_miditools/ . Live 12 notes mention the v8 object (bundled Max) - https://www.ableton.com/en/release-notes/live-12/ . Whether a MIDI Tool can hold an observer on clip notes between two Apply actions: SNV.

### B. Market

- CORRECTED - RapidComposer: version 6 was released 8 Oct 2025 and v6.3 on 9 Nov 2026 (first pass only had v5 data); a 40 % sale ran 20-30 Nov 2026 - https://www.musicdevelopments.com/ . New-licence price for v6: STILL NOT VERIFIED (not on the pages read; the shop page was not reached).
- CONFIRMED - LANDR Composer: included in LANDR Studio, advertised from 8.25 USD per month; a one-off price is not displayed before checkout; macOS VST3/AU/AAX, Windows VST3/AAX - https://www.landr.com/plugins/landr-composer
- CONFIRMED - Captain Plugins: current headline version is 8; VST/AU, Windows and Mac. Price: STILL NOT VERIFIED (not on the product page) - https://mixedinkey.com/captain-plugins/
- CONFIRMED - InstaChord 2: list price 89 USD, 35.60 USD on the day read; latest version 2.0.8 dated 5 May 2024; VST, VST3, AU, AAX; MIDI drag and drop; AI chord-sequence generation - https://www.waproduction.com/plugins/view/instachord-2
- CONFIRMED - Scaler 3: 3.3.0 released 16 Jul 2026 (Motion workflow with Multi-Bind, timeline visible on all pages, detection history, preset import/export, automatic update checks); a forum topic announcing 3.4 was active on 16 Nov 2026; no version after 3.4 seen - https://forum.scalermusic.com/t/scaler-3-latest-version/20939/13
- CONFIRMED - Hookpad 3: two plans, Creator (59 USD per year or 84.15 USD once) and Producer (89 USD per year or 126.65 USD once); MIDI export, the DAW plugin, drag to track and live MIDI out are Producer-only; Aria (AI suggestions) is a 14.99 USD per month add-on; 7-day trial, no free tier listed - https://www.hooktheory.com/hookpad/pricing
- STILL NOT VERIFIED - Synfire 3 prices (shop URL returned 404; cognitone.com is up with a 2026 copyright line - https://www.cognitone.com/ ), Band-in-a-Box plugin formats and price, Scaler 3 price.
- STILL NOT VERIFIED - Liquid Notes status: re-compose.com answers HTTP 200 but its content was not read; retailers still list the product. Harmony Builder: musilogic.com is up, footer copyright range ends in 2024 - https://www.musilogic.com/ ; product state not read.
- STILL NOT VERIFIED - explicit T/S/D labels in Scaler 3. Only a KVR forum member says Scaler 3 displays chord functions while one builds harmony; nobody in that thread says it explains why a chord works - https://www.kvraudio.com/forum/viewtopic.php?p=9106523
- STILL NOT VERIFIED - depth of tonica fugata's error explanations (not opened).
- New tools since early 2026 (one search only, weak coverage): SongEngine by FeelYourSound, free, v1.0.0 announced 26 Mar 2026, VST2/VST3/AU, generates arpeggios, basslines and piano phrases that follow a chord progression (imported, dragged from chord pads, or produced by one of 30+ generators), output by dragging MIDI into the DAW; no mention of harmonic functions or of multi-channel output - https://www.kvraudio.com/news/feelyoursound-releases-free-songengine-midi-generator-plug-in-66487 . FantaMIDI 2.0 and InstaComposer 3 appeared in results but were not opened. No tool combining function-driven multi-track generation with an explaining voice-leading critic was found - SNV as a negative.

User opinion digest, Scaler 3 (themes, paraphrased):
- Useful for learning while writing, but several users advise working out why a suggestion fits, since the tool shows results and not reasons; a long-time member doubts software-led theory as a foundation; one notes that taught theory is mostly about harmonising with good voice leading and is unsure Scaler covers that - https://www.kvraudio.com/forum/viewtopic.php?p=9106523
- Interface felt as busier and less intuitive than Scaler 2, with some users going back to version 2; chord drag-and-replace unreliable (a bug acknowledged by staff in Apr 2026); occasional crashes in Live reported as improving; requests for MIDI recording into the chord track, chord tones shown across octaves, faster MIDI editing, linked scenes - https://forum.scalermusic.com/t/scaler-3-user-feedback-suggestions/20730?page=11
- RapidComposer and Synfire opinion threads: STILL NOT VERIFIED (not opened).

### C. Datasets and licences

"Derived tables" = transition counts or similar aggregates shipped in an MIT or CC BY repository. Each line gives my reading of the text, not legal advice.

| Corpus | Status | Size / licence as read | Derived tables in an MIT / CC BY repo (reading) | Source |
| :- | :- | :- | :- | :- |
| Rock Corpus (Temperley, de Clercq) | CONFIRMED | 200 songs, version 2.1; site states all data, transcriptions and programs are usable under CC BY 4.0 | Looks permitted with attribution (keep the table file marked CC BY 4.0 and cite) | http://rockcorpus.midside.com/ |
| McGill Billboard | CONFIRMED | Version 2.0; annotations for 890 chart slots = 740 distinct songs; released under CC0 | Looks permitted, no condition (citation is courtesy) | https://ddmal.music.mcgill.ca/research/The_McGill_Billboard_Project_(Chord_Analysis_Dataset)/ |
| Jazz Harmony Treebank | CONFIRMED | treebank.json holds 1,170 tune entries, 150 of them with tree analyses (my count); LICENSE.md is CC BY-NC-SA 4.0; chords come from the iRealPro corpus of Shanahan et al. on Zenodo; last commit 28 Jun 2021 | Not safe: NC and SA would follow an adaptation into the repo, and neither fits MIT or CC BY. Flag NC + SA | https://raw.githubusercontent.com/DCMLab/JazzHarmonyTreebank/master/LICENSE.md ; https://raw.githubusercontent.com/DCMLab/JazzHarmonyTreebank/master/readme.md |
| Distant Listening Corpus | CONFIRMED (conflict still there) | Repository README on main: CC BY-NC-SA 4.0 (badge and License section). Zenodo record 15150283 (v3.1, 15 Mar 2025): cc-by-4.0. README build instructions already mention v3.2. Piece count not stated in the lines read | Unclear until the authors answer; treat as NC-SA (the stricter one) and keep tables out of the repo. Flag NC + SA + unclear | https://raw.githubusercontent.com/DCMLab/distant_listening_corpus/main/README.md ; https://zenodo.org/api/records/15150283 |
| Yale-Classical Archives Corpus | STILL NOT VERIFIED (licence, size) | Downloads page gives no licence and no piece count, only zipped CSV sizes (66 MB, 24 MB, 66 MB, metadata 225 KB); site footer reserves all rights to Yale | No permission text found: do not redistribute tables. Flag unclear | https://ycac.yale.edu/downloads |
| RWC Music Database | CORRECTED | Re-released on Zenodo on 1 Feb 2026 under CC BY-NC 4.0, open access ("RWC 2.0"); that record holds audio only (13.4 GB zip); annotations (incl. AIST) are maintained separately, their licence not read | NC: not for an MIT / CC BY repo. Flag NC | https://zenodo.org/api/records/17177919 |
| KernScores | STILL NOT VERIFIED | kern.humdrum.org gave an 854-byte page, kernscores.stanford.edu did not load | - | tried https://kern.humdrum.org/ and https://kernscores.stanford.edu |
| music21 bundled corpus | CONFIRMED | master is 11.0.0b18; about 3,190 score files by extension under music21/corpus (my count, 36 collection folders incl. bach, essenFolksong, nottingham-dataset, oneills1850, ryansMammoth, palestrina, trecento); README: scores keep their own copyrights and licences, outside the BSD 3-clause; a no-corpus build exists | Per collection: check each source before deriving. Flag unclear per file | https://raw.githubusercontent.com/cuthbertLab/music21/master/README.md |
| OpenEWLD | CONFIRMED | 486 .mxl files in the repository tree (my count); MusicXML and lyrics intended to be public-domain only; software and database info MIT; genre data from Discogs CC0; author/work/date data from secondhandsongs CC BY-NC 3.0 | Tables from the scores themselves look permitted; do not derive from the secondhandsongs fields (NC) | https://raw.githubusercontent.com/00sapo/OpenEWLD/master/README.md |
| BiMMuDa | CONFIRMED (no licence) | Top-five Billboard year-end singles 1950-2022; 375 "_full.mid" files (my count; some singles have no main melody); no LICENSE file in the repository root and none mentioned in the README; last commit 31 Mar 2026 | No grant at all, and the songs are under copyright: keep out. Flag unclear | https://raw.githubusercontent.com/madelinehamilton/BiMMuDa/main/README.md |
| The Session data dump | CONFIRMED | LICENSE.md: sharing and adaptation allowed, even commercially, but any use, adaptation or processing with large language models is prohibited (training, LLM tools, LLM applications), except for accessibility; then the ODbL text. CSV and JSON files for tunes, sets, recordings, sessions, aliases, popularity; last commit 29 Nov 2026; total size not measured | Two blockers: (1) the anti-LLM clause covers processing with LLM tools, so an AI assistant must not touch this data, even to count; (2) ODbL share-alike on derived databases. Flag anti-ML + share-alike | https://raw.githubusercontent.com/adactio/TheSession-data/main/LICENSE.md |
| GiantMIDI-Piano | CONFIRMED | 10,855 MIDI files, 2,786 composers; curated subset 7,236 files, 1,787 composers; transcribed automatically from recordings; README licence section: CC BY 4.0 | Looks permitted with attribution (transcription noise is the real issue) | https://raw.githubusercontent.com/bytedance/GiantMIDI-Piano/master/README.md |
| EMOPIA+ | CONFIRMED | 1,071 processed MIDI files with lead sheets (melody + chords) and two event representations; key signatures hand-corrected for 367 clips; 14.8 MB zip; CC BY 4.0; published 29 Jul 2024 | Looks permitted with attribution; underlying pop piano covers are a provenance risk | https://zenodo.org/api/records/13122742 |
| Groove MIDI Dataset | CONFIRMED | Primary genre list: afrobeat, afrocuban, blues, country, dance, funk, gospel, highlife, hiphop, jazz, latin, middleeastern, neworleans, pop, punk, reggae, rock, soul. Electronic styles are only "dance" and "hiphop"; no techno, house or trance label. CC BY 4.0 | Looks permitted with attribution | https://magenta.tensorflow.org/datasets/groove |
| AugmentedNet (code and dataset) | CONFIRMED (code) / SNV (dataset) | Repository LICENSE: MIT (2021). The dataset zip in the releases aggregates third-party corpora pulled in as submodules (BPS, WiR, ABC, TAVERN, Haydn "Sun", WTC appear in the results table); no single dataset licence statement in the README lines read | Each source corpus keeps its own licence: unclear as a whole | https://raw.githubusercontent.com/napulen/AugmentedNet/main/LICENSE ; https://raw.githubusercontent.com/napulen/AugmentedNet/main/README.md |
| Dilemmadata | CONFIRMED | Zenodo record 19661299, v1.0, 4 Feb 2026: CC BY-NC-SA 4.0 | Not for an MIT / CC BY repo. Flag NC + SA | https://zenodo.org/api/records?q=dilemmadata |
| iReal Pro corpus terms | STILL NOT VERIFIED | The terms-of-use URL returned a 404 page (site footer: 2026 Technimo LLC); no terms text read | Unknown; JHT and ChoCo inherit this uncertainty | tried https://www.irealpro.com/terms-of-use |

### D. Assistant side

- CORRECTED - music21 no longer has alpha/theoryAnalysis: the master tree (11.0.0b18) contains music21/alpha/analysis (aligner, fixer, hasher, ornamentRecognizer, search) and no theoryAnalyzer module. The release in which it was removed was not established - https://github.com/cuthbertLab/music21 (tree listing by git)
- CONFIRMED - what remains for voice-leading feedback:
  - music21/voiceLeading.py, class VoiceLeadingQuartet (two voices, two moments): motionType, parallelMotion, contraryMotion, obliqueMotion, similarMotion, antiParallelMotion, parallelFifth, parallelOctave, parallelUnison, hiddenFifth, hiddenOctave, voiceCrossing, voiceOverlap, isProperResolution, leapNotSetWithStep, opensIncorrectly, closesIncorrectly; plus Verticality (isConsonant), VerticalityTriplet (hasPassingTone, hasNeighborTone) and ThreeNoteLinearSegment - https://raw.githubusercontent.com/cuthbertLab/music21/master/music21/voiceLeading.py
  - music21/figuredBass/checker.py: getVoiceLeadingMoments, checkSinglePossibilities, checkConsecutivePossibilities, voiceCrossing, parallelFifths, hiddenFifths, parallelOctaves, hiddenOctaves - https://raw.githubusercontent.com/cuthbertLab/music21/master/music21/figuredBass/checker.py
  - These return booleans or part pairs, not explanatory text: the wording of feedback has to be written by the project (inference from the signatures).
- CONFIRMED (absence) - no ONNX mention in the READMEs of AugmentedNet (TensorFlow 2.5), ChordGNN (PyTorch) or RNBert (fairseq / MusicBERT): no official ONNX export - https://raw.githubusercontent.com/napulen/AugmentedNet/main/README.md ; https://raw.githubusercontent.com/manoskary/ChordGNN/main/README.md ; https://raw.githubusercontent.com/malcolmsailor/rnbert/main/README.md
- CONFIRMED - licences: ChordGNN MIT (2023); AnalysisGNN MIT (2025); RNBert has no licence file at the repository root (unclear) - https://raw.githubusercontent.com/manoskary/ChordGNN/main/LICENSE ; https://raw.githubusercontent.com/manoskary/analysisGNN/main/LICENSE
- CONFIRMED - MIDI-GPT: code repository MIT (copyright 2026 Metacreation Lab), but the model card on Hugging Face is CC BY-NC 4.0 (weights non-commercial) - https://raw.githubusercontent.com/Metacreation-Lab/MIDI-GPT/main/LICENSE ; https://huggingface.co/api/models/Metacreation/MIDI-GPT
- CONFIRMED - MuPT (m-a-p/MuPT-v1-8192-190M): Apache 2.0 - https://huggingface.co/api/models/m-a-p/MuPT-v1-8192-190M
- CONFIRMED - MIDI-LLM: Llama 3.2 Community License (repository LICENSE.md and model tag), i.e. Meta's custom terms, not an open-source licence - https://raw.githubusercontent.com/slSeanWU/MIDI-LLM/main/LICENSE.md ; https://huggingface.co/api/models/slseanwu/MIDI-LLM_Llama-3.2-1B
- CONFIRMED - CLaMP 2: MIT (repository and model card) - https://raw.githubusercontent.com/sanderwood/clamp2/main/LICENSE ; https://huggingface.co/api/models/sander-wood/clamp2

## 3. System cards

Not applicable to this scope (no theory system).

## 4. Still not verified

- Live 12 and a VST3 loaded as audio effect as MIDI source: no Ableton text; tried the help article, the manual's routing chapter, release notes, two forum threads. Indirect evidence says "use an instrument".
- "Fx|Instrument" category behaviour in Live: no source.
- Live with a VST3 exposing several event output buses: no source (JUCE cannot build one unpatched).
- Drag and drop on Windows: Session slot vs Arrangement, administrator/UIPI, DPI: no thread found (one search, two threads read).
- Process model: no Ableton statement for Live 12 or 13; Reaper, FL Studio, Cubase, Logic not researched.
- Extensions SDK licence text and listener API: reference docs behind the beta login.
- Whether a MIDI Tool can keep an observer alive between Apply actions.
- Vendor Live guides for Riffer, Sugar Bytes, InstaComposer, Orb, Synfire Drones (KVR Nest thread failed to load).
- Prices: RapidComposer 6, Captain Plugins 8, Synfire 3 (shop URL 404), Scaler 3, Band-in-a-Box plugin (and its formats).
- Liquid Notes and Harmony Builder product state; Scaler 3 T/S/D labelling (one forum remark only); tonica fugata's explanation depth.
- A new function-driven multi-track generator or explaining critic: one search only; negative result is weak.
- RapidComposer and Synfire user opinions: not gathered.
- KernScores (both hosts unreachable), iReal Pro terms (404), YCAC licence and size (not on the page), AugmentedNet dataset licence, RWC annotation licence, The Session dump size, DLC piece count.
- Parameter counts of MIDI-GPT and MuPT checkpoints, GigaMIDI provenance, ONNX Runtime and llama.cpp binary sizes: not researched.

## 5. What this changes for the engine

1. Build the Live target as a VST3 instrument (IS_SYNTH on, MIDI in and out on, NOT flagged MIDI effect), with an audio output bus. Every source that gets MIDI out of a plugin in Live uses an instrument; the audio-effect route stays unproven and the one vendor statement found says it does not work.
2. In Live, one instance = one MIDI stream. Keep "conductor plus satellites": Scaler's own guide prescribes one instance per target track with instance sync, and tells users to silence every internal track but one. A per-role "None" output option is needed.
3. Document the Live recipe exactly as Ableton and three vendors state it: receiving track "MIDI From" = plugin track, lower chooser = plugin name (not Pre/Post FX), Monitor In (or Auto + armed).
4. Adaptive clips are feasible through the Live Object Model, not through the plugin API: Clip.notes is observable and notes have ids. A small Max for Live device (or a Remote Script such as an AbletonOSC fork, MIT) can watch generated clips, report hand edits to the engine, and apply repairs with apply_note_modifications. Store the note ids of what the engine wrote, so a diff tells engine notes from user notes.
5. Do not plan the adaptive loop on the Extensions SDK: beta, Suite only, one-shot from a context menu, no monitoring. It can serve as a "write this proposal into the selected clip" command (one undo step per transaction).
6. Shared state between instances: treat "same process in Live" as an assumption to test at start-up (registry handshake), with a fallback channel; no vendor guarantees it.
7. CC and modulation output: avoid CC numbers that MIDI 1.0 leaves undefined as defaults (older Live 11 builds dropped them from VST3); state Live 11.3.25 / 12.0.10 as the minimum for free CC choice.
8. Data policy for shipped statistics: allowed sources today are McGill Billboard (CC0), Rock Corpus (CC BY 4.0), OpenEWLD scores (public domain intent), Groove (CC BY 4.0), GiantMIDI-Piano and EMOPIA+ (CC BY 4.0, with provenance caveats). Excluded: JHT, DLC (until clarified), Dilemmadata, RWC (all NC), BiMMuDa and YCAC (no licence), and The Session, which must not even be processed by an AI assistant.
9. Rule provenance field: add "data licence" next to "source" and "evidence level", since half of the candidate corpora are NC or unclear.
10. Assistant critic: music21 offers detection primitives only (VoiceLeadingQuartet, figuredBass.checker); the explanatory layer and the rule identifiers are the project's own work. No ready ONNX model exists for Roman-numeral analysis; MIDI-GPT weights are non-commercial and MIDI-LLM is under Meta's Llama terms, so neither should be a dependency of an MIT project.
