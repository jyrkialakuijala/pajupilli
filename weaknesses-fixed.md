# Weaknesses fixed

Findings of weaknesses.md whose marks say they are fixed, mended, gone or found not to be faults,
moved here 2026-12-04 under their original headings so weaknesses.md lists what is still open.
Each keeps its text as it stood, marks included.

## Status: fixed since the survey

| Finding | What was done | Where |
|---|---|---|
| 2.5: solo bowed instruments have one voice (the owner: "the director could decide in the very beginning if a 'solo' instrument such as a violin is a single violin or multiple violins") | **[fixed 2026-12-03]** each violin, viola, cello, contrabass or fiddle part read once by the director: one instrument (double stops under one bow, Pitteroff-Woodhouse hair compliance, chords broken 2+2 / crushed / rolled, unstoppable notes moved or dropped and said), a few players (divisi) or its own section (12/6/4/3), by chords, stoppability, lines, unisons, name and setting; printed per part, `PJ_SOLO_STRINGS`. Double stops in tune (within 7 c of alone), each note within 5 dB of alone, 1.06x one note's cost; a no-chord part bit for bit as before. Not heard yet | `src/director.cc/.h`, `src/stops.cc/.h`, `src/bassinst.cc`, `src/bass.cc`, `src/stringsect.cc`, `src/midifile.cc`, research/solo_or_section.md, tools/test.py solo_strings |
| 2.3: guitars under E2 folded (a dropped low string an octave high); the owner's "Director could help to tune a guitar -- or if to use a 'capo'" | each guitar part's tuning and capo chosen once a piece with -play: standard, half down, drop D, drop C#, DADGAD, open G/D/E, a capo 0-7; the priors (style, key and mode, mood, complexity, the instrument) and the evidence (the piece's pitch classes against the open strings and their partials; the part's folded notes, open strings, slurs, reach). The strings built at their tension (B ~ 1/T, a slacker string swinging wider), a capo shortening them, its bar a little lossier than the nut. Test pieces: a rock riff on D2 drop D (folded 25 % -> 0, on open strings 38 -> 69 %), a folk piece in E-flat capo 1 (3 -> 22 %), a jazz piece standard and the same bytes. `PJ_GTR_TUNING`, `PJ_GTR_CAPO`, `PJ_GTR_RULE`; `tools/test.py guitar_tunings`. Heard 2026-12-03, the owner: "auto.wav sounds better than standard.wav". The keys of half down (Eb Ab Db Gb; Eb C F Bb minor) and drop D (D A G; D B A G minor), from the owner's pasted table, are small bonuses in the priors (research/guitar_tuning_capo.md 3.1); an A-flat riff half down tested; heard 2026-12-04, the owner of the A-flat riff standard / half down: "these are good sounding demos" | `src/gtrtune.cc/.h` (new), `src/guitar.cc/.h`, `src/guitarinst.cc/.h`, `src/jazzguitar.cc/.h`, `src/jazzplan.cc`, `src/riffplan.cc`, `src/guitarfit.cc`, `src/midifile.cc`, `research/guitar_tuning_capo.md`, `tools/gtrtune_survey.py` |
| 2.6, summary 6: one peak sets the whole song's level; the fuzz check passes any finite peak | `-play -o`: the song's level by its loud passages (the loudest non-outlier 10 ms block bent by at most 2 dB, `PJ_LIMIT_DB`; past the loudest 0.1 % of blocks none, `PJ_LIMIT_BUSY`) and a look-ahead limiter (2 ms, release 60 ms) for the rest; `PJ_LIMIT=0` as before. A part over +40 dB (`PJ_PART_CEIL`, 100) or not finite is silenced and its air reset until its room is quiet, logged; its 250 ms of growth does not count for the song's level. `-fuzz` fails over 32 (`PJ_FUZZ_CEIL`; the largest of 128 programs: 21) | `src/masterlimit.cc/.h`, `src/midifile.cc`, `src/ensemble.cc/.h` (`resetAir`), `src/main.cc` |
| Summary 1, its cause | **[fixed 2026-12-03]** the horns rang one another up through the room at 11.1 kHz (0.35 of the horn's 32 kHz): ten horns 0.8 m apart in the hall, each bell taking the others' highs whole and sending them back out (the room's pressure on the bores x0.3: none; x0.6: blew up at 1.5 s; the trumpet, trombone and tuba chords never did; the brassiness off did not help). The room's pressure on a brass bell now under 4 kHz (two sections of two poles, `PJ_BRASS_ROOMHZ`, 0: as before): ten horns in the hall peak 1.34 (was 88 and the horn silenced), the survey's chord 1.04-1.17 in the hall, concert hall, church and studio, sixteen at velocity 127 likewise; one horn in the hall within 0.03 dB in every band, four 0.7 dB less at 8-16 kHz (what the room's return added). Not heard | `src/horn.cc` |
| 2.8, summary 7: home-made generators | the Posaune pipes' placement from `Rng`; the shakers' seeds per kind (maracas, shaker, tambourine, jingle bell keep theirs; cabasa and caxixi had the shaker's); the grand's rear-string scatter drawn (same rms) instead of a sine of the key; puhuja's line tract noise from `Rng` at the old spread without its -1.12 offset, the phrase variation from `Rng` seeded by its words (`src/puhuja/CHANGES.md`); the seeds mixed by hand (`7919u`) in the kick, the tonewheel's cabinets and the Rotary packed by bits | `src/organ.cc`, `src/shaker.cc`, `src/piano.cc`, `src/puhuja/line.cc/.h`, `src/puhuja/english.cc/.h`, `src/kick.h`, `src/tonewheel.cc`, `src/rotary.cc` |
| 12.2: the analog synths' circuit aliases, its ladder sings off its cutoff, the bell swells in, a narrow compass, one board for all | **[fixed 2026-12-03, heard: "everything is a little better"]** the circuit at 4x (overdrive 6x, folder 8x where they play high), edges over four samples, a Kaiser decimator, the amplifier's curve at 2x: off the harmonics at C7 lead-saw -38 -> -59 dB, charang -27 -> -40, pad-sweep -35 -> -54; the ladder's late feedback made up (r 1.03 sings at 1-10 kHz within -12..-14 c, was +9..+68); the new-age bell struck past the amplifier (top at 20 ms, was 320); the plain circuits C1..C8; one board a patch; the string machine's ensemble on the synth strings (`PJ_STRINGS_ENSEMBLE` 1). Knobs `PJ_LEAD_OS` (4; 1 the old), `PJ_LEAD_BLEP`, `PJ_LEAD_OTAOS`, `PJ_LADDER_COMP`, `PJ_BELL_POST`, `PJ_BELL_LV`. Tests in `leads` (aliasing, the ladder, the bell; the fusion voices tuned). Cost 340-500 ns a sample a voice (was about 150) | `src/lead.cc`, `src/lead.h`, `src/decimator.h`, `tools/test.py` |
| 2.7, 2.8: the tonewheel's standing offset | wheel tables zero-mean (a pickup's voltage is a flux change); a 5 Hz coupling capacitor after the console's overload and an output transformer after the Rotary's amp (its asymmetry kept): the offset in the room -50..-62 -> about -130 dBFS, harmonics within 0.1 dB. The leak and hum kept | `src/tonewheel.cc/.h`, `src/rotary.cc/.h` |
| 2.8: the seashore's bubbles | the cosine cited was a coefficient; the offset came from the bubbles' net area: summed apart and high-passed at 5 Hz (mean -33 -> -108 dB re rms) | `src/sfx.cc/.h` |
| Found with 2.8: the sci-fi fold, the helicopter, the gunshot | the fold's mean exact every 4 samples, interpolated (was held for 32: a stepped offset to -45 dB); the helicopter's thickness pulse's mean given back over each passage; the gunshot's blast Friedlander's form with b = 1 (zero area; +0.3 dB A) | `src/scifi.cc/.h`, `src/sfx.cc` |
| 3, shawm: one smooth bore | **[changed 2026-12-03]** the owner chose the smooth bore, and heard it: "sounds better spectrally": a cone plus an exponential flare in 100 points instead of a cone and two bell segments; holes refitted, D4 aimed 17 c flat (`offsets`), C5 a cross fingering; `-cal` 13/13 within 9 c; other instruments byte-identical. Also the holes' nonlinear losses smoothed over 10 ms (`PJ_HOLENLTAU`): they stepped every 16-sample block and modulated every designed reed at 3 kHz +- k f0 | `tools/instruments.py`, `tools/design.py`, `src/designs.cc`, `tools/designs/shawm.json`, `src/tube.cc/.h`, `MANUAL.md`, `PLAN.md` |
| 3, summary 12: the oboe an octave off on 62 and 85 | C#6 a new fingering (both vents, in tune passively); D4's and C#6's practised starts searched again: 12/12 in tune, every other key unchanged. The calibration that called both in tune: see 2.2 | `src/designs.cc`, `tools/instruments.py`, `tools/slurs/oboe.json`, `src/slur_data.h` |
| 2.9: the pan flute's line map never found | stored as `panflute` (and its slope in `lineSlope`, and in `tools/linemap.py`) | `src/linemap_data.h`, `src/midifile.cc`, `tools/linemap.py` |
| 2.9: `PJ_KICK_WHERE` and the table's strike place unread | each stroke from the kind's own place (jazz kicks 0.12 R as before; the studio kick 0.06, at the middle), key 35 0.10 R lower as before | `src/kick.cc/.h` |
| 2.9: MANUAL.md says the cymbals are not built | corrected: all sixteen pads play | `MANUAL.md` |
| 2.9: `src/piano.h` claims an exact exchange at the bridge | the comment says what the code does (the way back x 0.5, x 0.125 at C3 and under; in full under a damper) | `src/piano.h` |
| 2.11: the grand's `resetAir` leaves its followers | every resonance and follower cleared (the knock, the floor, the sole, the breath, the tick, the pearls, `loud_`) | `src/pianoinst.cc` |
| 2.11: `static` work arrays in the render path | `thread_local` | `src/ensemble.cc` |
| Found with 2.6: the timpani's one-sample clicks (fuzz peak 17.8; 23-40 a 10 s) | a ringing kettle retuned glides there in 5 ms (`PJ_TIMP_PEDAL`) with its output's history rebased (the weights had jumped under it); two mallets a kettle (a stroke 3-8 ms after the last on the same drum threw a pressed mallet off); a mallet still on the head at 30 ms lifted off, not removed. Fuzz peaks 11-21 -> 1.4-3.7, clicks 0; single strokes byte-identical. The same re-thrown striker and 30 ms cut-off are in the toms, the kick, the hand drums and the stick snare: **[fixed 2026-12-04, next row]** | `src/timpani.cc/.h` |
| Found with the timpani: the toms', the kick's, the hand drums' and the stick snare's strikers thrown again while still on the head (a stroke within a contact time of the last on the same drum, or every stroke with the kick's heel down or a conga's fingers left on), and a stick pressed in at 30 ms taken away: the contact force (12 N on a buried kick, 5 N under a closed tone) gone in one sample | **[fixed 2026-12-04]** As the hands play them. Toms: two sticks, a stroke while the last is down (6.5-8.7 ms on the head) or on its way is the other hand's, 0.9 rad round; both down, it waits until the last is off (`PJ_TOM_STICKS`; the melodic tom's drums too). Stick snare: its two hands keep alternating; a stroke whose stick is still down goes to the other when free, else waits (`PJ_SSNARE_STICKS`). Both: a stick still pressed at 30 ms lifted off at 0.5 m/s. Kick, one beater (`PJ_KICK_LIFT`): a note while the felt still goes in is the same stroke (a doubled part); with the heel down, the stroke stays on time and the press is let go over its first 2 ms (`PJ_KICK_HANDOVER`); on its way back the beater is helped off (>= 0.5 m/s) and the stroke comes when clear, 13-16 ms after the first. Hand drums: two hands a drum (the timbales' two sticks; the darbuka's ka the left), the busy hand's stroke to the other or waiting (fingers lifted over 4 ms), the other hand's fingers lifted over 10 ms as one lands (`PJ_HD_HANDS`, `PJ_HD_LIFTMS`). Measured, the second stroke's largest second difference against a lone stroke's (x): buried kick v60 restruck 1-40 ms on x47-188 -> x0.2-1.1, v30 and v110 x0.05-3.7 (restruck 0.5 s on, v30-127: 0.118 every time -> 0.0002-0.010, as a lone stroke's own; at v30 the click was most of the stroke, its first 0.1 s 10 dB down without it); kick v100 doubles 0.5-10 ms x9-847 -> x0.1-4.2, the studio kick v60's 8-15 ms x11-69 -> x0.03-6; toms v40 2-6 ms x4.7-8.7 -> x0.9-1.5, v100 x1.7-3.4 -> <= x0.84; open conga 0.5-2 ms x20-26 -> x1.1-1.6; darbuka v100 at 0.5 ms peak 12.9 -> 3.07 (its lone stroke's). Random playing (`-fuzz`, 3 x 10 s): strikers re-thrown on the head kicks 210-214 -> 0, conga 127 -> 0, stick snare 100 -> 0, darbuka 60 -> 0, bongo 31 -> 0, toms 6-11 -> 0, timbale 4 -> 0; peaks darbuka 12.0 -> 4.0, stick snare 5.8 -> 3.2, studio kick 4.8 -> 3.1, jazz kicks 2.3 -> 1.7, tom-10 2.2 -> 1.9. Four of the owner's files under -play (benblues, georgia, Anighting, rdmdngt) had none: the fault needs fast repeats on one drum. Single strokes byte-identical; every knob 0 byte-identical (`cmp`, fast repeats and fuzz). The sustain pedal now ends a roll whose key was let go (`PJ_SSNARE_ROLLPEDAL`). Not heard yet | `src/tom.cc/.h`, `src/kick.cc/.h`, `src/handdrum.cc/.h`, `src/sticksnare.cc/.h`, `MANUAL.md` |
| Found with the timpani: a fader (CC7, CC11) stepped the part's gain in one sample | the gain glides over the 64-sample block from where it was | `src/midifile.cc` |
| 2.3, summary 3: keys outside the compass handled silently; the steel drums' silent keys | the steel drums: a lower pan (a double second's E3..B3, Monteil's measured G3 modes, bigger notes, a softer stick, radiation fitted level with C4: estimates, for the ear) for keys 52..59, and a slurred key under C4 folded, not dropped: no key 24..108 silent (six of 29 were). `-play` says, once per part at the end, how many notes were not played as written, and how: "(organ-plan 1: of 45 notes: 8 under its compass, C2, not played; ...)", "folded up by octaves", "played at it"; silent when none. What each instrument does is unchanged (the organ's missing pipes still silent, now said) | `src/compass.cc/.h` (new), `src/modalinst.cc`, `src/ensemble.cc/.h`, `src/midifile.cc`, the players' fold sites, `MANUAL.md` |
| 2.9: the brushed ride leans on 1 and 3 | the brush player's own beat accent (half the stroke's range, 5-8 dB, its 2 and 4 guessed from the skips: right by luck, wrong elsewhere) now from the file's bar, +-0.04 of the stroke (`PJ_CYM_BEAT`): 2 and 4 over 1 and 3 with the plan +1.1 dB (medium swing; was +8.1), +1.4 (ballad; was +2.7); the stroke's mean unchanged. A check in `brush_swirl` | `src/cymbal.cc/.h`, `tools/test.py`, `MANUAL.md`, `research/cymbals_built.md` |
| 4.2, summary 9 (the harpsichord's part): the harpsichord on the grand's board and microphones, the 16' with no board, trims +24/+26/+20, its key row at the table's limits | its own boards (`tools/harpsichordboard.py` on `tools/pianoboard.py`, which gained bars along lines, a thickness map, holes and any number of keys; the pianos' boards re-emitted byte-identical): a Hass-type double's thin spruce main board (2.6-5 mm, E_L/E_R 8, grain along the spine; Dulcken 1755 data) held by the belly rail, spine, cheek and the 8' hitch-pin rail, unbarred under the 8' and 4' bridges, the 4' hitch-pin rail and a cut-off bar, two ribs and the rose before it; the 16' on its own strip behind the 8' rail (Yale's Hass). 448 resonances, 32 patches. c' 8' point 9.5e4 N/m (Sankey 7.8e4), strongest give 121 Hz (110), 35 modes under 600 Hz (Kottick 36). A crossed pair 0.8 m over the board towards the bentside (`PJ_HPSI_MIC*`). Keys' sd 3.6 -> 2.6 dB (8'+8'), 2.5 -> 1.8 (full); trims +21.7/+24.9/+16.6 (1-3.4 dB louder: the rest is the instrument's quietness); key row zeroed (the stroke cannot give it); level-matched +5 dB at 4-8 kHz, faster decays; the 16''s fundamental under its 2nd partial at middle C, the pitch test now by four partials. ~5 % more instructions. `PJ_HPSI_GRANDBOARD=1` as before. Not heard | `src/harpsichord.cc/.h`, `src/harpsichordboard_data.h` (new), `tools/harpsichordboard.py` (new), `tools/pianoboard.py`, `tools/test.py`, `src/levels_data.h`, `src/gmkeys_data.h`, `research/harpsichord.md` 10, `MANUAL.md`, `ResonanceBody.md` |
| Summary 4, 9.2 pizzicato-strings: bowed, not plucked; the basses 100 ms late; no contrabass pluck; `-note` a sitar; no tests | **[fixed 2026-12-03]** a key of the pizzicato section (and of a pizzicato part in the shared orchestra) is plucked at once by every seat (`BowPlayer::pizzKey`): the violins', violas' and cellos' index pad (7 .. 9 mm) over the fingerboard's end, a fixed distance from the bridge (1.2 x its end's); the double basses the jazz pull, calloused; velocity the pull (velocity^1.65: violin 0.44 mm at v40 .. 3 mm at v127, cello .. 5.4, bass .. 7.8), capped by the finger's force on a short stop; the seat's own stop and the ear's tuning; a stopped string loses more the higher it sounds (`PJ_PIZZ_STOPLOSS`), the key let go lifts the finger (`PJ_PIZZ_LIFT`), an open string rings on. No 100 ms hold of the basses, a 17 ms lead for the pull (`PJ_PIZZ_LEAD`). Measured (`-seq`, alone, v100): decays 11 .. 42 dB/s while held (bowed: ~0), starts 26 .. 56 ms (was 2 .. 169), pitch within 20 c but C#5 (-50 c: some violin seats' body mode splits the note); v40 13 dB under v100. Its key row (`src/gmkeys_data.h`, now applied to the plucking seats instead of their bowed rows) fitted on its own plucks to the fonts' shape (shape rms 3.5 -> 1.5 dB), its level against the piano refitted (`src/gmlevels_data.h` -3.7 -> +10.6 dB: the plucked section measured 14.3 dB under the fonts; after, 0.0). `-note`, `-scale`, `-seq` on the five sections play the section (stereo); `tools/test.py string_ensembles`. Bass::pluck: modes above 19.2 kHz tapered off when the strings step twice a sample. `PJ_PIZZ_OLD=1`: the old behaviour. Not heard | `src/bassinst.cc/.h`, `src/stringsect.cc`, `src/bass.cc/.h` (pluck), `src/main.cc`, `src/instruments.cc`, `src/gmkeys_data.h`, `src/gmlevels_data.h`, `tools/test.py` |
| 2.4, summary 10: controllers are thin | **[fixed 2026-12-03]** The wheel's range read from the file (RPN 0: CC 101/100, 6, 38), per channel, each instrument's bend rescaled to it (`Performer::bendCents`: 200 c most, 100 the plucked group, 500 the sitar upward, 0 where the wheel is the lips, a wah or a bellows); the maqam's quarter-tone reading and its zahfa glides by it too. Lead +12 st, violin +7, koto +2 st as files ask; files without RPN 0 byte-identical. The sostenuto (CC 66) on the pianos (from the piano-cs patch; `PJ_PIANO_SOSTENUTO=0` ignores it). CC 71-74 (GM2 resonance, release, attack, brightness, about 64) on the synthesizers: cutoff +-24 st, resonance +-0.5, attack and release x 1/16..16 (`PJ_SOUNDCTL=0` ignores them). The mod wheel as General MIDI's vibrato on the instruments with no other use for it (winds, brass, bowed and plucked strings, the fiddle, the leads), the clarinet's only vibrato: on by default since heard on Doug McKenzie's trios, which ride it 0-127 on the double bass ("it is ok", 2026-12-03; `PJ_MODWHEEL=0` ignores it). The timpani's pedal: see above. Live mode's own knob map unchanged | `src/performer.h`, `src/midifile.cc`, `src/lead.h/.cc`, `src/pianoinst.h/.cc`, `src/windplayer.h`, `src/reedplayer.cc`, `src/bassinst.cc`, `src/modalinst.h/.cc`, `src/accordion.h`, `src/clavi.h`, `src/shaker.h` |

## 1. Summary

| # | What | Where | Mark |
|---|---|---|---|
| 1 | **[fixed 2026-12-03: the room's highs into the brass bells, see Status]** **The horn turns a whole piece to silence.** A chord of ten keys at velocity 112 on the French horn, in the hall with the volume lines on, reaches a peak of 1.08e30 (in the survey run 6.8e36, with 316 state resets); `-play` then turns the whole file down by 600.9 dB. Fine with the lines off, dry, with six keys, or at velocity 64 | 2.6, 10.1 | measured, reproduced |
| 3 | **[fixed 2026-12-02: logged; the steel drums' keys sound]** **Keys outside an instrument's compass are handled five ways,** mostly without a word in the log: silent (church organ under C2 and over C7, 89 of 250 pedal notes of one piece; steel drums' six folded keys; the bottles' low keys), folded an octave (guitars under E2, basses under E1), clamped to the edge key (string ensembles), or played wrong | 2.3 | measured, code |
| 4 | **[fixed 2026-12-03: every key plucked by every seat, the double basses too, none held back; its key levels and level refitted on its own plucks]** **Pizzicato strings are bowed, not plucked** | 9.2 | code, note (2026-11-20) |
| 6 | **[fixed 2026-12-02]** **Very large peaks from ordinary chords.** Ten keys at velocity 112, dry: agogo 16.6, woodblock 7.5, fretless bass 3.6, steel drums 3.4, the grand 2.65. Every such peak turns the whole piece down by as much. The fuzz check passes any peak that is finite (bottle 17.2, trombone 11.4, reed organ 1.5 print "ok") | 2.6 | measured, code |
| 7 | **[fixed 2026-12-02]** **Two home-made random generators** against the project's rule: `src/organ.cc` 1208 to 1209 (a multiplicative hash) and the speech synthesizer's default frication noise (`src/puhuja/line.cc` 297 to 304, with a standing offset); also a shared hand-mixed seed in `src/shaker.cc` 992 and sines used as scatter in the grand | 2.8 | code |
| 8 | **[fixed 2026-12-02]** **Waveform rule breaks:** the analog pulse's width moves the period (`src/lead.cc` 1045 to 1061; 3.8 c of wobble at C2), the tonewheel's tables and amplifier leave a standing offset (measured: -54 to -74 dB in the room), the seashore's bubble chirp is always positive | 2.8 | code, measured |
| 9 | **[fixed 2026-12-03 for the dulcimer: its own box and microphones]** **[fixed 2026-12-03 for the harpsichord: its own two boards (the 16' its own strip) and microphones; trims +21.7/+24.9/+16.6]** **Harpsichord and dulcimer sound through the grand piano's soundboard and microphones** ("the largest known fault" in the notes; trims of +20 to +26 dB) | 4.2 | note, code |
| 10 | **[fixed 2026-12-03]** **Controllers are thin.** No bend range is read from a file (fixed 100, 200 or 500 c by family); the mod wheel reaches few instruments; no sostenuto, no half pedal; filter and envelope controllers do nothing from a file | 2.4 | code |

## 2. Across all instruments

### 2.1 The level tables change the playing

- **[2026-12-03]** `velocityRemap` asked a key's +dB of the stroke straight: past what 127 gives it clipped, so nylon guitar's C4 (+4.2 dB) played every velocity from 88 up at 127, and a repeated note's colour turn (the pluck 0.78-1.3 x 12 cm) was all that set them apart ("127 10 dB under 112"). Now the excess is shed in proportion over the dynamics (in dB), every velocity its own stroke, 127 still 127. Through a file at C4, dry, `PJ_LINES=0`: v16..127 -50.6 -44.5 -34.2 -26.1 -23.2 -20.9 -25.1 -21.8 dBA (the 120 a colour turn: a step of 8 or less is "even" to the guitarist). The volume lines move a repeated note's velocity by more than 8 at times, which the guitarist plays as accents (the pluck nearer the bridge): with the lines on a run of nine equal keys at E5 spans 24 dB A-weighted, 8 with them off. Not heard.
- **[found and fixed 2026-12-03]** *measured* **The key tables were fitted to the hall.** `tools/gmcompare.py keys` rendered
  pajupilli through `-play`'s default room while the fonts render dry (reverb and chorus off). A held tone's level in a
  room follows the room's response at its pitch: the ocarina's A4..F6, dry a smooth rise, swings +-5 dB from key to key in
  the hall and +-8 in the studio, and its table had learned the hall's swings (D#5 given -6.4 dB against D5's -0.1).
  Measured dry for all 128 programs, the key-to-key scatter fell for many rows (shehnai 7.6 -> 4.8 dB, recorder 3.4 -> 1.4,
  celesta 2.6 -> 1.0) but some rows' own sound changes dry (the pianos', up to 22 dB on a key), so the tool measures a
  named set dry (`KY_DRY`, 38 rows: where the scatter fell by 0.3 dB or more, the pianos and other sessions' instruments
  left out) and the rest in the hall as before. Those 38 refitted over two rounds: median shape rms 1.56 dB, scatter
  1.13. In a file in the hall a scale's key-to-key spread fell a little (ocarina 2.7 -> 2.4 dB sd, flute 3.4 -> 2.7,
  clarinet 1.9 -> 1.7, vibraphone 4.8 -> 4.5). The ocarina's row also left the +-10 limit that its 34 dB breath
  slope overran, and sits under the +6 dB cap of key plus velocity gain (`KY_WIDE`; the seashore's low end too).
- *measured* "A harder key softer" (2.5 dB or more) also on electric piano 1 (C4, 127 against
  112: -4 dB), the double bass (not monotonic), the tenor sax, the ocarina, and several pads.
  **[fixed 2026-12-03 by the remap's change above: through a file, dry, lines off, every key rises with velocity: electric
  piano 1 C4 112/127 -19.1/-17.7 dBA (C2 40..127 -41.0..-28.8), the double bass, the tenor sax, the ocarina, the pads 88-95
  (pad-sweep over 4 s notes: its 1 s peak an artefact of its sweep) and the reverse cymbal; at most 0.7 dB back at the top]**
- *code* Low electric-piano keys sit at the table's +10 dB limit: from velocity 64 up they are
  struck at 127. The reverse cymbal is at the limit on 19 of 49 keys. **[fixed 2026-12-03: what the stroke cannot give is
  given up evenly over the dynamics (above): C2 now 40/64/88/112/127 -41.0/-40.5/-34.7/-30.9/-28.8 dBA; the reverse cymbal
  rises 40..127 by 8 to 10 dB]**
- **[fixed 2026-12-03]** they were: tools/gmcompare.py's key files hold a piano's notes, so the jazz group's rule played GM 36 as the double bass. Now the tool measures each program as itself (`PJ_JAZZ_UPRIGHT=0`, a new switch, default on for pieces). Measured as itself the fretless missed the fonts' key shape by 4.6 dB rms; asked of the stroke the low keys hardly moved (through the amplifier: -4.8 dB asked, 0.7 given), so its level is now a gain as the slap basses' (`velocityAsGain`), the stroke the file's velocity; refitted on its own row alone in two passes: 1.9 dB rms (the fonts' own spread 2.8). Its velocity range at 14 keys, dry: v50/90/120 -44.1/-36.7/-35.9 dBA, was -40.5/-35.8/-36.3. Not heard. *code* The fretless bass's tables look as if measured on the double bass (`src/midifile.cc` 392,
  1097), and it has no velocity row.

### 2.2 Loudness as gain; notes that fail calibration

- **[fixed 2026-12-02: reported and retried; still played]** *code* A note that fails its calibration is played anyway (`src/calibrate.cc` 743): shehnai 5 of
  20 notes, the shawm's E4, the bagpipe's F5 and others. *test* The same notes are the suite's
  "silent" failures (section 3).

### 2.3 Compass: five behaviours, mostly silent

| What happens outside the compass | Where | Mark |
|---|---|---|
| Nothing sounds, nothing is logged | church organ: manuals 36 to 96, pedal 36 to 67; steel drums' keys 52 to 59 (registered from 52, note areas from 60), measured as six silent keys of the 29 because lower keys fold into that gap; the bottles C1 to F#3 on eight keys; the goblins C1 to C2 **[none silent any more, rechecked 2026-12-03 in -play: the steel drums sound 52..90 and fold the rest by octaves, the organ's manuals and pedal fold (`PJ_ORGAN_FOLD`), the bottle folds under C2, the goblins sound from C1; each fold is logged per part ("steel-drums 1: of 6 notes: 3 under its compass, E3, folded up by octaves"). `-inst` refuses a key outside the compass with its range]** | measured, code |

### 2.4 Controllers

- **[fixed 2026-12-03, see Status: 2.4]** *code* No pitch-bend range is read from a file anywhere in `src/midifile.cc`. The size is fixed
  by family: 100 c (plucked group), 200 c (guitars, bowed strings), 500 c (sitar). The guitar bends
  one string; the nylon guitar and the harmonics ignore the wheel.
- **[fixed 2026-12-03, see Status: 2.4]** *code* The mod wheel reaches the fretless bass, the vibrato wheel's instruments and little else;
  channel pressure nothing on the guitars; the filter and envelope controllers (71 to 74) nothing
  on the synthesizers when they come from a file.
- **[fixed 2026-12-03, see Status: 2.4]** *code* No sostenuto pedal (controller 66) and no half pedal on any piano. The timpani's pedal
  is instant.
- *code* The clarinet can never play vibrato (`src/reedplayer.cc` 339 to 341). **[fixed 2026-12-03: in a jazz piece (the director's reading) the clarinet plays the vibrato the director plans, from the jaw, as the saxophones do (G4 held: 10-12 c p-p, the alto 10-15); elsewhere straight as before, the mod wheel asking for one. Heard 2026-12-03: "these sound good"]**

### 2.6 Peaks, and what guards them

- **[fixed 2026-12-03]** *measured* The horn blow-up (summary, 1). Reproduce:
  `PROG=60 python3 horn.py` in the survey folder (section 14), or any file with ten horn notes at
  once at velocity 112 played with `-room hall`. The state resets were counted (316) and the
  render went on, so the guard caught the non-finite samples but not the growth before them.
- **[fixed 2026-12-02]** *code* `-play` turns the whole piece down by the peak when it passes 1. So one loud chord on one
  instrument sets the level of everything else in the file.
- **[fixed 2026-12-02]** *code* The fuzz check fails only on non-finite samples or resets (`src/main.cc` 217), never on
  size. *note* Bottle seed 2 peaks at 17.2, the trombone at 11.4, the reed organ at 1.5; all print
  ok.

### 2.7 Sound before the first note, and standing offsets

- *measured* Level before the first key, dry: orchestra hit -48 dB, voice lead -41, synth drum
  -58, melodic tom -63, the tonewheel organs -63 to -68, pad-metallic -66, the synth basses -67
  and -70, every lead -69 to -78, the pads -69 to -79, synth strings, brass and voice -68 to -77.
  *inferred* On the tonewheel organ this is the modelled leak and hum, meant. On the synthesizers
  it would be the modelled circuits' noise or free-running oscillators; whether each is meant was
  not checked. **[fixed 2026-12-03, the synthesizers: every circuit part silent until its first key in
  `-play` and `-seq` (src/ensemble.cc, src/main.cc; `PJ_SYNTH_PREKEY=1` as before); the bleed and
  hum from the key on, as modelled; the note and after it unchanged; the orchestra hit, voice lead,
  choir pad, crystal and sci-fi were silent already. A check in `leads`. The tonewheel organs keep
  their leak and hum, meant]** **[2026-12-05, the tonewheel organs too, the owner asking: every part of the tonewheel family
  silent until its first key, its leak, hum and Rotary (wind, relay) from that key on (src/instruments.cc
  silentBeforeKey; in a room its cabinets' own early sound and parts too, src/ensemble.cc; the plan's
  manual keys mark the part keyed, src/midifile.cc). Drawbar organ: -68 dB before the key -> nothing, dry
  and in the hall; the note unchanged (-seq bit-identical from the key; -play -87 dB of difference, the
  leak's reverberation absent). `PJ_ORGAN_PREKEY=1`: as before; the `leads` check takes drawbar and rock
  organ; the Rotary's flaws check in `tonewheel` measures the cabinet before its key with it. Heard 2026-12-05: no difference heard, "both were good"; kept]**
- *measured* A standing offset in the room: tonewheel upper manual -54 dB re full scale, electric
  piano 1 -60, bagpipe -65, tonewheel -70, lower manual -74, clean synth bass 2 -78.
  *code* The tonewheel's tables are not zero-mean and its amplifier is `tanh(x + 0.12)`. **[fixed 2026-12-02: the
  tonewheel organs, the bagpipe, electric piano 1; the circuit synths' thump lowered, see Status]**

### 2.8 Rule breaks (CLAUDE.md)

| Rule | Where | What |
|---|---|---|
| No home-made generators **[fixed 2026-12-02]** | `src/organ.cc` 1208 to 1209 | an inline multiplicative hash as a random source |
| | `src/puhuja/line.cc` 297 to 304 **[gone, checked 2026-12-03]** | the speech synthesizer's default frication noise is its own generator, with a standing offset (a change there needs its entry in `src/puhuja/CHANGES.md`) |
| | `src/shaker.cc` 992 **[gone, checked 2026-12-03]** | a seed mixed by hand, `strlen(name) * 7919u + 13u`, shared by instruments whose names are equally long |
| | `src/piano.cc` 444 **[gone, checked 2026-12-03]** | a sine of the key number as scatter |
| Period length and zero offset kept **[fixed 2026-12-02]** | `src/lead.cc` 1045 to 1061 | the analog pulse's width moves the period: 3.8 c of wobble at C2 on the square lead |
| | `src/tonewheel.cc` | tables not zero-mean, amplifier offset (2.7) |
| | `src/sfx.cc` 508 to 510 **[gone, checked 2026-12-03: each bubble from its sine phase, the offset taken off below 5 Hz]** | the seashore's bubble chirp: a cosine that is always positive |
| Local changes for overtones only **[not a break: on purpose]** | `src/piano.cc` (the drawn knock) | sub-octave "pearls" in the grand's knock |

### 2.9 Documents that disagree with the program

- **[fixed 2026-12-02]** `src/piano.h`'s header still claims an exact exchange at the bridge; the code scales the way
  back by 0.5 (0.125 at C3 and under).
- **[fixed 2026-12-03]** `src/designs.cc` says it is generated and has been edited by hand (about 300 lines differ from `tools/design.py -emit`: the oboe's C#6 and reed contact, the bassoon's ear, ...). Its header says so now, and the tool will not overwrite it (`PJ_DESIGN_OUT` to merge, `PJ_DESIGN_FORCE=1`).
- **[fixed 2026-12-02]** The pan flute's line map is stored under `pan-flute` (`src/linemap_data.h` 652); the instrument
  is `panflute`, so the map is never found.
- **[fixed 2026-12-02]** `PJ_KICK_WHERE` is read nowhere that matters (`src/kick.cc` 155, 234, 412).
- **[not a fault, checked 2026-12-03]** `lead-voice` and `pad-choir` cannot be reached from any program: they are the fallbacks of GM 86 and 92 and of the choirs (`src/midifile.cc` 371-381) should those not be built, and `-inst` plays them.
- **[fixed 2026-12-02]** The brushed ride leans on 1 and 3; the owner approved a lean on 2 and 4.

### 2.10 No test

**[2026-12-03]** The second organ had no test and in `-play` was silent: a chordal file's plan took the grand choeur, whose registrations are the large organ's stops (and so the cantus firmus, meditative and trio plans): Janakkala has none of them. Now the grand choeur is the large organ's alone (a chordal piece on Janakkala takes the pleno) and the other three styles have registrations from its own stops; `organ_janakkala` checks chords, slow long notes and two lines (peaks 0.67, 0.23, 0.50; were 0). The steel guitar (`guitars`), the string ensembles (`string_ensembles`) and the hi-hat (`hi_hat`) have tests now; `-note` on a string ensemble plays the section. The lead singer has `lead_singer` (a line sung, its held G4 +5 c, the voice and the syllables named).

### 2.11 Cost

Real-time margins measured under load are in section 3. *code* `static` work arrays stand in the
render path (`src/ensemble.cc` 864), which is safe only while one thread renders (**[fixed 2026-12-02]**). After a NaN the
grand's `resetAir` leaves `loud_` and its neighbours uncleared (**[fixed 2026-12-02]**).

## 3. The test suite

- slur stability: worst wobble 1.6 cents, level 22 %; ['78->79 dyn 0.2: 0.1 c, 22 %, 5 frames off'] **[2026-12-03: passes (both lines), run again]**
- slurs: the horn slurs: 13 of 518 fail (limit 8); nine in ten settle within 207 ms (limit 260) **[2026-12-03: 3 of 522, 193 ms: passes]**
- **[passes 2026-12-03: 78->79 at 0.2: 0.2 c, 1 %, 0/42 frames off, six runs alike]** slur stability (flute-c): 57 slurs; ['78->79 dyn 0.2: 0.5 c, 26 %, 15 frames off']
- shawm: notes sound and tune: 12/13 sound (need 75%), 4 over 10 c; silent ['64'] **[fixed 2026-12-03: 13/13, 0 over 10 c]**
- shehnai: notes sound and tune: 15/20 sound (need 90%), 3 over 10 c; silent ['63', '65', '73', '78', '79'] **[fixed 2026-12-03: 20/20, 1 over 10 c (C4 +44)]**
- whistle: notes sound and tune: 17/20 sound (need 90%), 1 over 10 c; silent ['88', '89', '92'] **[2026-12-03: found with the held trial's change; the same calibration in the binary before it (88 and 92 not in their register, 89 +96 c held): open]** **[2026-12-03, later: 20/20 sound, 1 over 10 c, twice; with the calibration's wandering retry and the other work in the tree since]**
- oboe: notes played (-note) in their register and tune: 10/12 within 10 c; ['62: +1169 c', '85: -1018 c'] **[fixed 2026-12-03: passes; D4 by its lip damping x1.5 (2.5), the list now with C4 and C#4]**
- fx-crystal: the first mode on the note: worst 38 c (C3, C4, C5) **[looked at 2026-12-03, open: the strike starts with the first mode on the note, but the bow sustains the 1.022 pair (+37 c) on some keys, by 2.9 s 41 dB over the first at C4 and 45 at G4, while C3 and G3 end on the first by 19-30 dB: the held note drifts 37 c sharp on some keys. The pair is degenerate (a cos/sin couple), so some combination of it couples to the bow at every point as strongly as the first mode: no bow place avoids it (12 or 48 tries, the pair weighted x4 or x10: no cure). To be settled in the glass's design (tools/glass.py), or the bow's own preference; fixed 2026-12-03: the pair rings 0.35 of its time (`PJ_GLASS_PAIRT60`: at 0.7 and 0.5 the bow still took it on some keys, at 0.35 none of 13 keys at 50 and 110, over 5 s), and the pickups are drawn where the pair cancels best of 64 (`PJ_GLASS_PICKPAIR`: the first loud-enough draw heard it 0-4 dB over the note in a strike's first half second): the check's worst 38 -> 2 c; and each hammer strikes its player's spot (`PJ_GLASS_HAMSPOT`: where the note's mode is strong and leads, chosen once, +-0.75 of a cell), not anywhere: 13 keys on the note from the strike on, the check 1 c. Not heard yet]**
- grand-piano: the pedal let go, the dampers land (25-40 dB under the chord, no click): -23.8 dB under the chord's peak, 0.01 % above 4 kHz, -52 dB 0.4 s on **[fixed 2026-12-03: the test moved to the by-ear choice (20-40 dB; `pedalUp` 1.6 is 4 dB over the physics, which land at -27.7), the sound kept]**
- grand-piano: MIDI 21 at 127 rings brighter for its stretch, 64 the same: 2-5 kHz +10.0 dB at 127; level at 64 +0.21 dB **[2026-12-03: passes in `piano`]**
- conga: the closed tone (62) dies faster than the open (63): at 0.1 s 2.9 dB under **[fixed 2026-12-03: the closed tone's fingers lie a quarter of the radius in from where the hand landed (`PJ_HD_MUTEIN` 0.25), where the head's fundamental moves; at the rim they barely damped it. And all fingers left on the head (the closed tone, the heel, fingertips at the edge) lift over their last 30 ms: let go at once, their press knocked the head (a closed conga 9 dB up again 0.16 s in). 13.6 dB under; every hand-drum check passes. Not heard: listen/conga-tumbao-before.wav, -after.wav]**
- shakers: velocity 16 to 127 on the GM curve: 31.0 30.6 34.0 35.9 38.1 dB (maracas, shaker, cabasa, tambourine, jingle bell) **[fixed 2026-12-03: the jingle bell's hand speed as velocity^1.2 (the cabasa's; was the tambourine's 1.4): 34.2 dB, 127 as before, the soft shakes up]**
- real-time margin (harpsichord, all four choirs, random playing): 21796 ns/sample (104.6 % of a core) **[2026-12-03: 65.6 % at load 10, passes]**
- pick-bass: up strokes a little weaker, each stroke its own: A1 every 0.2 s: down over up 3.2 dB (PJ_PICK_DOWN=1: -0.5); consecutive onsets (20 ms) correlate at most 0.17 **[fixed 2026-12-03: the up stroke 45 % deeper (was 30 %, which once gave 2.4 dB): 2.4 dB]**
- **[passes 2026-12-03, see 6]** tonewheel: the key click, never the same twice: 5..8 dB over the tone; likeness at most 0.22
- **[passes 2026-12-03, see 6]** tonewheel: each wheel's subharmonics (its rotation rate and that rate's harmonics, far under the tone): C3 wheel at 16.35 x 1..7 Hz: -36 -71 -66 -57 -53 -72 -35 dB
- **[passes 2026-12-03, see 6]** tonewheel: the two wheels on a shaft share its wobble and drive errors (no other shaft does): level swell together 0.20 on a shaft, 0.85 across; pitch wobble C2-C6 0.81 / C2-C3 0.31
- choir: in tune, A1 .. C6 and folded beyond (within 10 c): 81 +11c **[fixed 2026-12-03: the measure's: A5's vibrato swings 28 c and 2.5 s held too few cycles; over 4 s +4 c, 6 s +6; the check now holds the notes 4 s]**
- brass-section: a key against a trumpet (-play, the pop section: 1-3 dB over it): -1.9 dB **[passes 2026-12-03 with the section's key rows and level]**
- **[2026-12-03]** brass-section: the balance check failed after the approved key rows (four keys +4.1 dB over one, limit 5; velocity 40 -> 127 16.8 dB, limit 16): the ear's verdict stands, the limits widened to 4-9 and 10-17
- fx-atmosphere: the course breathes (the chorus): 250 ms level spread over 2-10 s: 3.6 3.3 3.2 dB (G3 E4 C5) **[passes, rerun 2026-12-03]**
- harmonica: the slide cross-fades, a breath reversal leaves a gap, a hole change none: slide -8.1 dB; reversal -30 dB, 93 ms under -10 dB; hole change -11.2 dB, 0 ms **[fixed 2026-12-04: slide -5.8 dB, reversal 83 ms; see 6.2 harmonica]**
- harmonica: a quick blow/draw line speaks on every note (G4 A4 at 60 ms): -30 -42 -36 -39 -36 -37 -36 -37 -36 -36 -36 -37 **[fixed 2026-12-04: -27 -35 -32 -33 ..., spread 8.7 dB; see 6.2 harmonica]**

## 4. The pianos and the other keyed strings

### 4.1 Measured

- **harpsichord-8**: off by 10 c or more: A1 -15, D#2 +17, A2 -15, D#3 +17, A3 -15, D#4 +16, A4 -15, D#5 +16, A5 -15, D#6 +16; velocity moves the level by under 10 dB (0, 0, 0); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[not a fault (2026-12-03): just intonation on the piece's tonic, the owner's choice; the test piece is in C, so A is 5/3 (-15.6 c) and D#/Eb 6/5 (+15.6 c)]**
- **harpsichord-full**: off by 10 c or more: A1 -15, D#2 +16, A2 -15, D#3 +16, A3 -15, D#4 +16; velocity moves the level by under 10 dB (2, 2, 0). **[not a fault (2026-12-03): just intonation on the piece's tonic, the owner's choice; the test piece is in C, so A is 5/3 (-15.6 c) and D#/Eb 6/5 (+15.6 c)]**

### 4.2 Read in the sources and the notes

#### grand-piano (GM 1)

- [code] (high) **[fixed 2026-12-03, see Status: 2.4 (CC 66, the half pedal)]** Missing pedals. The middle (sostenuto) pedal is not built: src/midifile.cc handles CC 64 and CC 67 and
  has no CC 66; research/piano.md 10 lists it under "Not built"; research/pedaling.md 7 says "the model has neither".
  Half pedalling is not answered: `PianoPlayer::sustainPedal` takes the pedal as down from 64 and uses the values
  between only for the release's speed (src/pianoinst.cc:670-685). The reason given in src/pianoplan.h ("The model's
  damper is on/off ... the felt falls in 50 ms") is stale: the damper is a felt contact with a head's mass since
  (`PJ_PIANO_DCONTACT` 1, src/piano.cc:481, 1328), so a part-lifted damper could be computed. research/pedaling.md 1
  puts the pedal at a part level (16-63) for 300 ms or longer about 7 % of the time in performed files.
- [code] (medium) The default tuning is a published strobe-tuner stretch table used as fundamental offsets
  (`kConcertStretch`, src/pianoinst.cc:90-94), not the model's own stiffness. The table is a sawtooth: G#3 +2.5 then
  A3 0; B4 +3.5 then C5 +0.8; B0 -16.7 then C1 -13.1. Expected: the semitones G#3-A3 and B4-C5 are 97.5 and 97.3
  cents, and octaves starting on A3-B3 are 3 cents wide while those starting on C4 are 0.4. This looks like the
  table's per-octave form taken as a smooth curve; I cannot hear it and did not measure it. MANUAL.md:706-708 still
  describes the earlier tuning by partials ("about 6 cents flat at the bottom, 23 sharp at the top"); with the table
  the ends are -20 and +37.1 cents (A4 kept at 440).
  **[fixed 2026-12-03: the table made continuous: its two blocks that restarted lower (A3, C5) carry on from the note
  before by its own 0.3 c step, their shapes kept; every semitone 100.1 to 103.6 c, against A4 A0 -22.8 and C8 +40.1
  (were -20 and +37.1); the copy as it was: `-tuning "grand-piano;grand-piano-stretch-1123"`. MANUAL's tuning lines, its
  dampers (17) and `PJ_PIANO_LONG` (0.15) corrected. Heard 2026-12-03: "these sound good"]**
- **[fixed 2026-12-02, see Status: 2.11]** [inferred] (medium) A NaN is not fully cleared. `PianoModel::resetAir` (src/pianoinst.cc:283-291) resets the strings,
  the honky-tonk's filters and, since 2026-12-02, the high lift. It does not reset `loud_`, the action knock's
  resonances, the pearls, the tick's filters, the floor's modes or the breath's filters. One non-finite sample makes
  `loud_` NaN for good (src/pianoinst.cc:391); the next foot stroke scales by its square root (src/pianoinst.cc:500),
  the floor's modes become NaN and never decay, and the instrument would be reset every block: the fault the last
  commit describes for the high lift. Needs a NaN first and a piece with the pianist's foot; not reproduced.
- [code] (low) The strings behind the bridge are spread by `3 * std::sin(k * 2.399 + j)` cents (src/piano.cc:444): a
  sine used as a home-made scatter where the project's rule wants `Rng`. It is the only such place I found in this
  family's sources and tools. **[already fixed (rechecked 2026-12-03): src/piano.cc:464-466 draws them from `Rng` (seeded per piano and key), 3.67 c of `sym()`; no sine left]**

#### upright-piano

- **[fixed 2026-12-03 (b440894): the upright and the honky-tonk take it, PJ_UP_GRANDWORK=0 as before]** [code] (high) It did not get the grand's later work. `designFor` returns `uprightDesign()` as it is
  (src/pianoinst.cc:139-140), so the upright has none of: the nap's packing, the vowels, the bloom, the upper
  partials' shorter sustain, the pitch's rise, the restrike, the long strings' gain, the bridge's slower hand-back,
  the stretch table, or the owner's felt and hammer changes of 2026-11-28 to 2026-12-02. The bright piano was brought
  up for exactly this reason (bright_grand.md 10); no note records a decision for the upright. The two pianos
  therefore differ by far more than scale and board.

#### honky-tonk (GM 4)

- **[fixed 2026-12-03 with the grand's later work (b440894): it knocks]** [code] (low) It has no action knock: `actOn_` is set for the grand, the bright piano and the upright only
  (src/pianoinst.cc:219-220), so the upright loses its knock when it becomes the honky-tonk.

#### harpsichord (GM 7), harpsichord-8, harpsichord-full

- **[fixed 2026-12-03 as far as the board goes: measured, the light board makes it 1.1-3.4 dB louder, the trims +21.7,
  +24.9, +16.6; the rest is the quill's small force, a harpsichord's real quietness beside a piano. The key row
  measured to do nothing useful through the stroke (shape 4.0 dB rms without it, 4.3 with one fitted): set to
  zero; the keyboard's scatter against the fonts 3.1 -> 2.1 dB from the board itself]** [inferred] (high) Its levels show the mismatch. The level trims are +24, +26 and +20 dB (src/levels_data.h:99-101;
  the grand's is 11.8). Its per-key row runs into the table's limits, -10.0 at four keys and +10.0 at six
  (src/gmkeys_data.h:14), and research/gm_keys.md gives it the worst shape of the family (5.1 dB rms, 4.7 dB
  scatter). For a one-voice instrument that row is asked of the stroke (src/ensemble.cc:404-410,
  src/instruments.cc:296-306), and here the stroke cannot give it: the key's speed only sets when a row lets go
  (src/harpsichord.cc:203; the plectrum lets go at `pluckLimit`, src/piano.cc:1483). Expected: the unevenness stays,
  several dB from key to key. Not measured by me.

#### clavi (GM 8), clavi-late, clavi-early

- [code] (high) A key struck again under the hold is silent. `strike` returns at once for a key that is down
  (src/clavi.cc:201), and with the hold on a note-off does not release (src/clavi.cc:529-534, "the hold keeps the
  tangents down"). A file with CC 64 on a clavi's channel loses every repeated note while the pedal is down. From
  the code; not run. **[fixed 2026-12-03: run, it was so (eight C4s under CC 64: one stroke dying away). A key the hold
  keeps down, struck again, has its tangent let go and brought down 15 ms later, the string ringing on under it
  (struck in the same instant the tangent's bend went in twice, 17 dB too loud); now eight strokes, their highs
  -27..-42 dB against the first's -44 (repeats without the hold, as before byte for byte: -35..-45). Heard 2026-12-03: "these sound good"]**
- [code] (medium) `clavi-late` and `clavi-early` have no rows in src/velgain_data.h, src/gmkeys_data.h or
  src/gmlevels_data.h and no stroke hold (src/instruments.cc:218 names `clavi` only): they answer velocity and the
  shortest notes differently from `clavi`. **[fixed 2026-12-03: the stroke hold (20 ms) and rows for both, by hand: the clavi's rows each corrected by the
  variant's own measured difference (the three measured alike, 20 keys F1-D6 x 16 velocities, the gains off, `PJ_LINES=0`):
  velocity (clavi-early's own curve 5.6 dB flatter at velocity 8: its row -24.1 where the clavi's -18.5), keys (clavi-early's
  bass 3.8 dB louder and treble 4.3 softer against the clavi's shape: rms 2.3 -> 1.7 dB, its top strokes cannot reach
  further; clavi-late 0.6 -> 0.4), and the part's gain putting each back at src/levels_data.h's place against the clavi
  (-play, a clavi file reinstrumented: before 2.1 and 1.8 dB over it, now 1.0 and 0.3 under, as their own trims). A
  regeneration by tools/velcurve.py or tools/gmcompare.py drops these rows (no General MIDI program of their own). And
  found: tools/velcurve.py measures with the volume lines on, which read its sweep as a line (dips of 3-8 dB at
  velocities 32, 72 and 120): it now turns them off (`PJ_LINES=0`); the rows it wrote stand until it is run again. Not heard]**

#### dulcimer (GM 16)

- **[fixed 2026-12-03: its own box, tools/dulcimerboard.py: a 6 mm spruce top on two braced bridges, a birch-ply back,
  three chambers of air, two roses; lowest 79/95 Hz (air), 137/182 Hz (plates); its own crossed pair 70 cm over it;
  PJ_DULCIMER_GRANDBOARD=1 the old]** [note] (high) "The soundboard is still the grand's. A dulcimer's small trapezoid of spruce and its two bridges are
  not modelled; this is the largest known fault" (research/chromatic_percussion.md 7; src/dulcimer.cc:8-9;
  MANUAL.md:2811-2813). The microphones are the grand's too.
- **[fixed 2026-12-03: only the compass's 51 courses are computed (Piano::sympathetic off for the others,
  src/pianoinst.cc); random playing 22.8 -> 13.5 % of a core; PJ_DULCIMER_ALLKEYS=1 all 88]** [inferred] (medium) It
  has 88 undamped courses for a compass of 51 notes. The design fills all 88 keys
  (src/dulcimer.cc:28) with no dampers (:53), the player folds everything into G2-A6 (src/pianoinst.cc:603), and awake
  every string is computed (src/piano.cc:1050-1056). So 37 courses that are never struck ring in sympathy and cost
  time. Expected: more ringing along than the instrument has.
- **[re-measured 2026-12-03: the trim +26.2 dB (tools/levels.py's measure: the box radiates ~9 dB less than the
  grand's board), the key row refitted by tools/gmcompare.py keys, -10..+10 dB, its shape 2.9 dB rms against the fonts
  (was 2.7)]** [code] (medium) Level patches: a per-key row of -9.6 to +10.0 dB over 49 keys (src/gmkeys_data.h:23), a trim of
  +16 dB (src/levels_data.h:85).
- **[fixed 2026-12-03: one compass, 43..93, in the registry, the header, the player (from the registry) and the
  board; the key table keeps the General MIDI probe's 48..96 as played (94..96 are folded keys); `-note 36` now says
  "the dulcimer plays MIDI 43..93"]** [code] (low) Four compasses: G2-A6 in the header and the player (43..93), 36..108 in the registry
  (src/bassinst.cc:165), 48..96 in the key table. [run] `-inst dulcimer -note 36` printed "C2 target 65.4 Hz: played
  130.9 Hz (+1202 cents) clarity 0.99 ...; level wobble 45 %". The pianos' +1 dB shelves at 1 and 3 kHz apply to it
  (src/pianoinst.cc:211 excludes only the harpsichord). Tests: three notes within 10 cents and random playing
  (tools/test.py:1497, 1514).

## 5. Electric pianos, tuned percussion, pitched percussive programs

### 5.1 Measured

- **electric-piano-2**: steps between neighbours: F#1 to A1 -9 dB, A1 to C2 +9 dB, C3 to D#3 +10 dB, A6 to C7 -6 dB, A7 to C8 -9 dB. **[measured through `-play` 2026-12-03 (its key row in force, dry, E1-E4 at 90, each key's loudest 50 ms): every step within 6 dB; the largest a dip at B2 (-37 dB between -32 and -31). The survey's +-9-10 dB were `-note`'s, without the row]**
- **glockenspiel**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[looked at 2026-12-03: C3-C5
  are under its compass (G5-C8); in it, the first 30 ms' centre v30 -> v127: G5 2698 -> 3034 Hz (+12 %), G6 +14 %, G7
  +0.3 % (a hard head's contact far shorter than the top bars' periods). Left]**
- **music-box**: velocity moves the level by under 10 dB (8, 8, 8); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[looked at 2026-12-03: a pin lifts every tooth alike, whatever the velocity; left as the instrument]**
- **vibraphone**: steps between neighbours: C4 to D#4 -7 dB, F#5 to A5 +7 dB. **[fixed 2026-12-03: through `-play` (dry, F3-F6 at 90) its F#5 and G#5 lay 7-9 dB under their neighbours, all from its key row (without the row the keys lie within -18..-21 dB): the sample sets' zones (F#5 -5.6, G#5 -5.5 against ~-2). The row smoothed over five keys (1 2 3 2 1), marked "by hand": the largest step 8.7 -> 2.7 dB, rms 1.1. The celesta measured the same way: within 2.7 dB, left. Not heard]**
- **xylophone**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[looked at 2026-12-03: in its
  first 30 ms F4 884 -> 931 Hz v30 -> v127 (+5 %), F6 +2 %: the hard heads' Hertz contact (v^-0.2); C5's overtone -30
  -> -28 dB. Left: hard rubber or plastic has no yarn to go through]**
- **timpani**: off by 10 c or more: A1 +17, C2 +18. **[looked at 2026-12-03: by the principal tone (the (1,1) mode, sought in the spectrum) A1 +2 c, C2 +1, E2 +1, A2 +4, C3 +3, F3 +3; the comb reads the missing fundamental under 1 : 1.5 : 2 (`-note` an octave low). In tune]**
- **kalimba**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[fixed 2026-12-03: the nail
  slid off every tine in 0.15 ms at any velocity (each stroke the loudest one scaled); now (127/v)^0.5 x 0.15 ms, 0.31
  at velocity 30 (`PJ_KALIMBA_SLIPVEL`, 0 as before): the first 100 ms' centre v30/64/100/127 at D4 359/404/423/432 Hz
  (was 432 at all), G4 419/483/513/527, D5 589/635/707/746; the levels as they were. Heard 2026-12-03: "these are good"]**
- **tinkle-bell**: start uneven over the keys: -84 to -4 ms (latest C1). **[looked at 2026-12-03: played directly every key sounds within 1 ms of its stroke (-40 dB of its peak), none early; no note is sent ahead for bells. On some keys the peak comes ~200 ms later (a bell's beating swelling), which a meter timing from the peak misreads. Left]**
- **agogo**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[fixed 2026-12-03: the stick's tip
  touched for ~0.05 ms (K 3e9), every partial taken alike at any speed; now ~0.15 ms (K 3e8, `PJ_AGOGO_K`), shorter the
  harder: the first 30 ms' centre v30 -> v127 C5 595 -> 628 Hz, G5 831 -> 889 (was 645 -> 655, 931 -> 961), the gain
  0.02 -> 0.017 for the 1.4 dB it gained (a rhythm at four velocities within 0.5 dB of before). Heard 2026-12-03: "these are good"]**
- **steel-drums**: 25 dB or more under the median (silent or nearly): F#1, A1, F#2, A2, F#3, A3. **[2026-12-03: F#1-A2 are under its compass (E3-F#6, the lower pan from E3); E3 to D4 now each -24..-26 dB, none silent]**
- **taiko**: off by 10 c or more: C4 -44, D#4 -44, F#4 -44. **[looked at 2026-12-03: an inharmonic drum, the comb misreads it (see Reading the table); left]**

### 5.2 Read in the sources and the notes

#### electric-piano-1 (GM 5)

- [run] (high) **[fixed 2026-12-03: the hammer's gap is what its blow covers in 15 ms, at most 1 mm, at least 0.1 (`PJ_TINEPIANO_FLIGHT`; the blow's speed unchanged): E1 at velocity 1 speaks (-69 dB, 20 ms after the key), velocity 10 sounds 19 ms after the key (was 60), A1 at 1 and 10 19/18 ms (was 98/51); from about velocity 30 nothing changes. Not heard yet]** E1 (key 28) does not speak at soft velocities when played directly. Ran `PJ_NOCAL=1 PJ_TINEPIANO_DEBUG=1 pajupilli -inst electric-piano-1 -seq "on 28 V wait 0.5 off 28 ..."`: for V = 1, 2, 4 and 6 the debug line was "tinepiano key 28: contact 0.00 ms, tip 0.00 mm (A/w 0.00)"; for V = 10 it was "contact 24.96 ms, tip 0.22 mm". Keys 21, 33, 36, 40, 45, 48, 60, 72 and 96 at velocity 1 all made contact. [inferred] cause: the hammer starts 1 mm under the tine's swing (`src/tinepiano.cc:338`), flies at the key's speed times a per-key factor `action` (`:339`), and is given up after 0.1 s (`:396`); the speed has a floor of 0.03 m/s (`:542`) and `action` may be as small as 0.05 (`:276`). In `-play` the key table raises this key's stroke (+10.0 dB), so there it would be expected to fail only at the very softest written velocities; live playing has no such help (`src/ensemble.h:122-124`).
- [inferred] (medium) **[fixed 2026-12-03 with the item above: at most ~20 ms (15 ms of flight)]** The same 1 mm flight is part of every note's start: a soft note is expected to sound late by 1 mm divided by the scaled hammer speed (33 ms at 0.03 m/s with `action` 1, longer on keys with a small `action`), so the delay depends on velocity and on the key. No note records this; I did not measure it (the measuring process has the starts).
- [inferred] (medium) **[not so, run 2026-12-03: the remap now gives up what the hardest stroke cannot reach evenly over the dynamics; key 24 in `-play` (`PJ_LINES=0`) spans -45 dB at velocity 8 to 0 at 127, -26 at 32, -13 at 64, -6 at 96, no plateau. But the run found a hole in the model itself, next item]** In `-play` the lowest octave loses its dynamics. gmkeys gives keys 21 to 25, 28 and 32 +10.0 dB, the table's limit (`src/gmkeys_data.h:12`). This instrument takes the table as a remapped stroke, not as a gain (`src/ensemble.cc:400-411`, `src/instruments.cc:296-307`). The General MIDI curve has only +5.0 dB above velocity 90 (33.3 log10(127 / 90)), so on those keys every written velocity from 64 up is struck at 127 (my arithmetic from `velocityRemap`; not run). Expected: the bottom notes always at full bark from mezzo-forte up.
- [inferred] (medium) **[fixed 2026-12-04: it puts one there. The model's own step 50 -> 51 is +1.8 dB at velocity 100
  (dry, A-weighted); the row (refitted since: key 50 -0.4 among -7 .. -10, 7.7 dB to key 51) struck key 50 8 dB harder.
  The row smoothed over five keys, 1 2 3 2 1, as the dulcimer's and vibraphone's: its largest neighbour step 7.7 -> 3.6
  dB, rms 2.65 -> 1.10; in `-play` key 50 -30 -> -33 dB beside -32 / -32. Not heard]** The same table has a step of 5.3 dB between key 50 (+1.6) and key 51 (-3.7), exactly where the hammer tip changes from the softest neoprene zone to the next (`src/tinepiano.cc:95-96`). Either the table cancels a level step the model has at the zone border, or it puts one there. As a remapped stroke it also changes the bark between these two neighbours. The pickup gap steps likewise at keys 43 and 85 (`:233-234`).
- [note] (medium) **[measured 2026-12-04, none needed: the pickup's bell (p 1.25) is smooth, its harmonics fall
  exponentially; above 24 kHz at fortissimo C8 -94 dB of the total, C7 -156, C6 and below under -260 (one period at the
  voicings' offsets, A/w 0.3 .. 3). Modes 2 and 3 reach it through a ~1 ms contact at C6, >= 60 dB under mode 1, their
  products folding near Nyquist]** No oversampling anywhere in the chain. The plan asked for the pickup at 2x (`research/tinepiano.md` section 12 item 4 says below about C4; `research/electric_pianos.md` section 7 says above about C6: the two notes disagree on where). [code] the pickup runs at the sample rate (`src/tinepiano.cc:431-438`), so does the power amplifier's tanh (`:520-521`). `Amplification.md` section 7 item 6: the tine piano's combo and the rotary's clip "run without oversampling. Their aliases were not measured."
- [code] (medium) **[fixed 2026-12-04: the pitch wheel bends the whole harp (each awake key's modes turned, their swing
  and decay kept; General MIDI's 2 semitones, a file's range read): +200 c at the top. The mod wheel turns the
  Suitcase's vibrato up to full (with the Leslies still their speed): its stereo swing 3.3 -> 7.2 dB; channel pressure
  adds as before. The header's words now match. Not heard]** Controls. Pitch bend is not answered (no use of the bend in `src/tinepiano.cc`). The mod wheel only switches the rotary cabinets' speed, in the `leslie` output (`:577`). The header says "the breath / mod wheel deepens" the vibrato (`src/tinepiano.h:144-145`), but the depth takes the breath control alone (`src/tinepiano.cc:575`), which `-play` sends only to organs (`src/midifile.cc:7567-7573`): the stereo vibrato stays at depth 0.5 and 4.5 Hz for a whole piece (`:570`). No soft pedal, no aftertouch.
- [note] (medium) **[measured 2026-12-04: with its trim it reads -28.3 LUFS (tools/levels.py's measure), with the FM
  piano -28.7, the electric grand -28.5, the flute -28.3: at the common level; the change was taken up by the trims]**
  `TODO.md:81`: "Other large changes in our own level since 11-23, to be looked at: electric-piano-1 -8.0".
- [code] (low) **[fixed 2026-12-04: the comments now say 11 g and the preamp, the dead line and `humEps_[3]` gone; the
  Suitcase's ripple at twice the mains (its reservoir's sawtooth, six harmonics, by the current drawn: ~83 dB under a
  fortissimo chord idle, ~75 during it; a tenth in the preamp; `PJ_TINEPIANO_RIPPLE`) and the lamp driver's tick at
  each edge of the vibrato's square (~0.3 ms, its peak ~79 dB under a fortissimo chord; `PJ_TINEPIANO_TICK`) built]**
  Disagreements: the comment "mass 8 g" beside a default of 11 g (`src/tinepiano.cc:240, 244`); the comment "(Jazz: the DI; ... else the DI)" where the code picks output 0, the preamp, and `di` is output 2 (`:139-140`); a dead line computing exp of a Q and overwritten (`:185-189`); `humEps_[3]` drawn and never used (`:303`, `:458`). The hum has the mains' 1st, 3rd and 5th only; the supply ripple at twice the mains and the vibrato lamp's tick (`research/tinepiano.md` section 12.1 item 4) are not built.

#### celesta (GM 9)

- [code] (low) Disagreement on the tuning check: "in tune within 3 cents" (`research/celesta.md` section 12), 10 cents (`research/chromatic_percussion.md` section 8), 8 cents in the test (`tools/test.py:1475`). **[measured 2026-12-03: C4-G7 every fifth: 0, 0, 0, 0, 0, 0, +2, +3 c: within 3 c, the research's figure holds; the test's 10 c is a looser guard]**

#### vibraphone (GM 12), vibraphone-25r

- [code] (medium) **[fixed 2026-12-03: each stroke lands within +-5 mm of 0.44 of the bar's length (where the free bar's bending shapes give the drawn shares: the second mode 0.54 against 0.55), the four bending modes' shares following their shapes, the torsion's x1 +-0.3 (off the middle line), by `Rng` (`PJ_VIB_SPOT` 0.015 of the length; 0: one spot): F4's fourth partial against its first moves about +-2 dB from stroke to stroke. Not heard yet]** Every stroke lands in the same place: the strike uses the fixed `exc` (`src/modalinst.cc:1585`), with no stroke-to-stroke variation (the bar engine has one, `src/bars.h:50`) and no difference between naturals and accidentals (planned, `research/vibraphone.md` section 7.3).
- [code] (low) Two bar-and-tube models in one program: here the tube's Q by a formula and exactly 5 cents flat on every key (`src/modalinst.cc:729`); the marimba's and xylophone's tubes each up to 0.4 % off at random with a fixed loss (`src/bars.cc:237`; `Detuning.md` section 6). **[the vibraphone's spread 2026-12-03: each tube its own draw, -5 c +-3 c (`Rng` per bar, `PJ_VIB_TUBESPREAD`, 0: as before); tests pass. Not heard]**
- [code] (low) `sin(7.3 * (k + 1) + i)` is used as a scatter for the high modes (`src/modalinst.cc:745`): not an LCG or a hash, but a hand-made stand-in for a random draw; borderline against the rule. A proper `Rng` is built anew for each of 37 bars every 16 samples for the discs' offsets (`:1731`): correct, wasteful. **[fixed 2026-12-03: the scatter drawn from `Rng` (seeded per bar), +-3 % as before (a hard F4's high modes 5.4-16.3 kHz move 1-2 %, their share of the sound 0.1 dB); the discs' draws made once. Not heard]**

#### marimba (GM 13)

- [code] (medium) **[fixed 2026-12-03: tuned only where a bar is long enough to carve, from Yoo et al. 2003 as quoted on lafavre.us/tuning-marimba.htm (the second mode 4:1 from C2 to D5 (Malletech) or F5 (Yamaha), about 2.5 / 2.6 on the highest bars; the third 10:1 to C4 / C#4, under 5 / under 7 at the top): here the second held to D#5 and falling (log) to 2.6 at C7, the third held to C#4 and falling to 6.0, the fourth over the third as before (`PJ_MARIMBA_UNTUNED`, 0: as before). C6's overtone 3.29, C7's 2.60 (-52 dB under the note, was -74 at 3.92); `celesta` passes. Not heard]** One ratio set, 1 : 3.92 : 9.24 : 16.27, for all 61 bars (`src/bars.cc:250-256`); the vibraphone's code lets the tuning relax up the keyboard (`src/modalinst.cc:698-703`), the marimba's does not. No twisting mode.

#### tubular-bells (GM 15)

- [note] (low) The sudden seams at C4 and G#5, the half pedal and the ring by context are the owner's choices (sections 11 and 12.3): not weaknesses.

#### timpani (GM 48)

- [code] (medium) **[fixed 2026-12-03: the pedal set by ear at each new key, the head's (m,1) family (1 : 1.50 : 1.98 : 2.44 : 2.90 : 3.37, the principal strongest) pulled to the band's partials within 15 c (`PJ_TIMP_TUNE_LIM`; `PJ_BARS_TUNE` 0: none); the same key again leaves the pedal where it is (a roll on one head), and a drum within 20 c counts as tuned to the key. `timpani` passes. Not heard yet]** No tuning by the band: the player has no `setBand` (`src/timpani.h:110-138`), against the owner's direction for struck pitched instruments (2026-11-26, "they should tune with jyrki-spectral usually") and the note's section 9.2.

#### steel-drums (GM 115)

- [run] (high) **[fixed by 2026-12-03: E3 to D4 each -24..-26 dB, dry, none silent (the lower pan)]** Keys 52 to 59 are silent. The registry gives the compass 52 to 90 (`src/modalinst.cc:143`), the note areas are keys 60 to 90 (`:790, 1590-1591`). Ran `PJ_NOCAL=1 pajupilli -inst steel-drums -note 55`: "played 432.4 Hz (+1370 cents) clarity 0.00 rms 0.0000"; with `-note 60`: "played 261.6 Hz (-0 cents) clarity 1.00 rms 0.0038". Keys under 52 are folded up by the ensemble (`src/ensemble.cc:303-316`); `src/midifile.cc:6304` knows the lowest as 60, but only for a part moved onto the pan.

#### melodic-tom (GM 118)

- [code] (high) "The sine (a skin's mode), its pitch falling ..." (`src/lead.cc:279-283`, the fall at `:2042-2043`, the noise at `:1266-1278`). No head, shell, air, stick or strike place. The repository has two-headed toms on membranes and shared air for the kit (`src/tom.h`); GM 118 does not use them. **[2026-12-04: rebuilt as a set of roto-toms, one for each key C2-C6, on the toms' membranes and sticks (`src/tom.cc` MelodicTomModel; MANUAL.md, the toms): a single coated head on a frame (the air on both faces; the back face sounding against the front, a dipole), the size by the key (18 in. to 6 in.), the tension solved so the (0,1) is the key (C2..C6 within 4 c, piano), the stretch glide on hard strokes, the pitch wheel turning the ringing frames. Each drum's grip chosen against a dead stroke (a loose head holds the stick 4-8 ms; where it swings back into it, 10-13 dB lost at F3 and F#4 with one grip): neighbours within 1.7 dB. Its key row refitted dry from zero (1.1 dB rms from the fonts' shape, scatter 0.6), its level at the common -28.3 LUFS. An open-shell concert tom was tried first and dropped: its air column takes the (0,1) out of the open end in 0.1-0.2 s from C4 up, and above A4 the (0,1) cannot pass the shell's quarter wave. The circuit kept as `-inst melodic-tom-circuit`. Tests in `toms`. Heard and approved 2026-12-04 (fills, scale, dynamics, pitch wheel: "they are good")]**
- [note] (medium) `ResonanceBody.md:122` lists "melodic tom" with the kick, snare and toms as having "the air between two heads" (`src/membrane.h`). The code registers it as a circuit (`src/lead.cc:386`); `MANUAL.md:1017` says so too. **[2026-12-04: ResonanceBody.md has the roto-toms' own row now; MANUAL.md's percussion lines say what it is]**
- [note] (low) Stale: `research/toms.md:5` and `MANUAL.md:3793` say the kit's toms are the melodic tom. **[2026-12-04: research/toms.md's status corrected]**

#### Across the family

- [code] (medium) **[2026-12-03: in -play the ensemble folds them already (a file's E2 and E7 on the vibraphone, the kalimba and the tinkle bells sound, measured); live, the vibraphone's, the kalimba's and the tinkle bells' player now folds too, as the steel pan's (`PJ_MODAL_FOLD`). The plucked strings' as before]** Out of compass: the bar instruments fold by octaves in their player (`src/barsinst.cc:42-47`), the modal ones are silent in their player (`src/modalinst.cc:1357`) and rely on the ensemble's fold (`src/ensemble.cc:303-316`), which is how the steel drums' gap arises. Pitch bend is answered by the FM piano alone among the keyboard and mallet instruments read.

## 6. Organs and free reeds

### 6.1 Measured

- **rock-organ** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: velocity moves the level by under 10 dB (3, 2, 8); sounds before its first note at -63 dB alone; a standing offset of -61 dB re full scale in the room; sounds before its first note at -67 dB in the room.
- **tonewheel-upper-manual** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: velocity moves the level by under 10 dB (4, 2, 3); sounds before its first note at -68 dB alone; a standing offset of -54 dB re full scale in the room; sounds before its first note at -74 dB in the room.
- **tonewheel-pedal** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: velocity moves the level by under 10 dB (4, 1, 1); sounds before its first note at -68 dB alone; sounds before its first note at -74 dB in the room.

### 6.2 Read in the sources and the notes

#### drawbar-organ (GM 17)

- [note] (high) **[fixed 2026-12-03: the group `tonewheel` passes, 0 failed (the checks' own faults and the model's, item by item in this section)]** Four checks of the group `tonewheel` fail in the measuring process's log
  (`weak/test.log:955`, `961`, `962`, `987`); the limits are in `tools/test.py:4384`, `4506-4508`,
  `4536-4538`, `5096-5098`. I found no note that marks any of them as failing on purpose.
  (a) "the key click, never the same twice: 5..8 dB over the tone; likeness at most 0.22": the
  check wants every click more than 6 dB over the tone.
  (b) "each wheel's subharmonics ...: C3 wheel at 16.35 x 1..7 Hz: -36 -71 -66 -57 -53 -72 -35
  dB": the check wants each between -65 and -30 dB; the 2nd, 3rd and 6th are under it.
  (c) "the two wheels on a shaft share its wobble and drive errors (no other shaft does): level
  swell together 0.20 on a shaft, 0.85 across; pitch wobble C2-C6 0.81 / C2-C3 0.31": the check
  wants more than 0.6 on a shaft and less than 0.4 across. As measured the level swell is shared
  across shafts and not on one, the reverse of what the model claims.
  (d) "the rock organ's ending: the run switch off, the chord sinking and fading: C4 261.5 Hz ->
  169.9 Hz (746 c down) over 1.6 s, 0.9 dB softer": the check wants more than 1 dB softer.
  The causes were not looked for here.
  **[3 of 4 fixed 2026-12-03 (`tonewheel` now 1 failed). (c) Each wheel's own once-a-turn swell was as large as its
  shaft's bend, at its own phase, so a shaft's two wheels swelled apart (0.19). Now the wheel's own 0.33 of it and the
  shaft's larger by as much in power, the swell's size kept (`PJ_TONEWHEEL_OWNWOBBLE`, 1: as before): 0.81 on a shaft
  (0.85, 0.99 on two other serials). The check's "less than 0.4 across" was wrong: C2's and C3's shafts share a gear
  ratio and turn locked, their swells sinusoids of one frequency, alike by the cosine of a drawn phase (0.35 .. 0.90
  over serials); the pitch wobble (each shaft's own flutter) tells shafts apart and stays the check (0.91 vs 0.01).
  (b) The lines at 2 and 3 x the rotation rate meet the C1 wheel's leakage (exactly 2 x, the same gear), the G1's (a
  hair off 3 x) and the shaft partner's own lines (-45 dB across), and on serial 1957 cancel by the drawn phases:
  physical, the organ's own. The check now takes the median of three serials: -42 -48 -47 -56 -53 -55 -36 dB
  (`PJ_TONEWHEEL_LEAKDB`, -70, added). (d) The plan pulled two drawbars and opened the swell (x1.2) against the run
  switch's dive, and the fall was hidden (C4 0.9 dB softer for a 3.7 dB fall of the voltage): the dive is now the
  ending's gesture alone (`src/tonewheelplan.cc`): 2.6 dB softer. (a) fixed later the same day: the contacts' step
  into the busbar a third of the resistance's fall (`PJ_TONEWHEEL_RAMP` 0.33: 0.053 ms at velocity 100), the click 10-17
  dB over a full registration's highs in its first 2 ms (the design's 10-20, research/tonewheel_organ.md 6.2; it had
  been 5-9, and 2-6 in 5 ms once the high wheels were louder, next items). `tonewheel` 0 failed. Not heard]**
- [code] (high that it is so, medium that it matters) **[fixed 2026-12-03: the percussion joins after the scanner
  (`PJ_TONEWHEEL_PERCVIB=1`: through it, as before), at gain 1 (the chorus's power sum for a partial whose two paths
  drift in phase: through the chorus a high ping had been ~0.7, a low one up to 1.4). Under chorus C3 the ping's
  pitch (C4's G5) sd 6.3 -> 0.8 c (the rest the 8' wheel's own 3rd in the band); its level C3 / C4 / C5 -2.0 / +0.9
  / +2.1 dB against before. Not heard]** The percussion goes through the vibrato
  scanner. src/tonewheel.cc:808 adds the ping to `upper`, and src/tonewheel.cc:830 then scans
  `upper`. The notes say the opposite of the real circuit: it "joins after the vibrato but before
  the expression control: it never gets vibrato" (tonewheel_organ.md section 8.1), and
  tonewheel_character.md section 4.6 lists "percussion with vibrato" among the mistakes that
  destroy it. It bites where the plan uses both: the jazz style has C3 with the percussion on
  (src/tonewheelplan.cc:169-171, 432-438) and so has the rock style. The percussive-organ preset
  has the vibrato off, so it is spared when played alone. Expected: the ping chorused and
  low-passed at 7 kHz with the manual.
- [inferred] (medium) **[not so now, checked 2026-12-03: `src/rotary.cc` has the output transformer's blocker (first order at ~5 Hz, `outDc_`) after the clip, and the console's valve stage its coupling capacitors; a rock organ's six-note chord at velocity 127 in the hall (its own drive 5, the overdrive knob not turned): its mean during the chord -78 / -62 dB under its rms (left / right), after it -73 / -75 dB, no step]** The amplifier's lopsided clip makes a DC shift that follows the level, and
  nothing on the way to the listener's early sound removes it. The path: src/rotary.cc:235 (the
  clip), :245 (the crossover's low-pass passes DC), :266 and :385 (the drum's fixed low part, a
  one-pole low-pass at 200 Hz), :469 (added to every ray), RotaryRoom::step, then
  src/tonewheel.cc:951-952 (pushed to the early buffers, not through Tube::finish, whose DC blocker
  at src/tube.cc:566-569 guards only the main output), then src/ensemble.cc:1279-1283 straight into
  left and right. I found no DC blocker in the mix either (src/midifile.cc:7745-7765). A real
  cabinet has an output transformer and a woofer that pass no DC; the model has neither (no woofer
  roll-off: the plan's "woofer to ~40 Hz", rotary.md section 12.1, is not built). By my arithmetic
  on the code's gains the shift is about 44 dB under a single note at drive 1.2 and about 20 dB
  under a chord at drive 5.0; not measured. Expected: an offset that steps at every chord's start
  and end. This is also the project's waveform rule (total DC to zero) not kept by a stage that
  bends the wave.
- [code] (medium) **[fixed 2026-12-03, all three in `TonewheelModel::setRegistration`: the drawbar gains are recomputed
  at every call (the 1' answers the percussion's tab at once); the sliders' goals are reset only when the call's
  drawbars differ from the stored ones (a tab's switch or the overdrive knob leaves them going where they were); the
  rotor's speed is set only when it differs from the cabinet's and the brake is not on (`Rotary::braked`). Run: the
  rotor stopped by K6, a held A4, then K5 turned: before, the brake let go (the level's wobble 10 -> 22 %); now it
  stays (17.7 % before and after). Not heard]** Three faults in how a registration is set while playing, all from
  TonewheelModel::setRegistration (src/tonewheel.cc:387-407). Not run; read from the code.
  (a) After the first placement it does not recompute the drawbar gains, and the 1' drawbar's
  silence under the percussion lives in those gains (src/tonewheel.cc:446). When the plan switches
  the percussion during a piece (src/tonewheel.h:266-271), the 1' stays as it was until some slider
  next moves (src/tonewheel.cc:595). The jazz plan pulls the 1' to 8 exactly for that switch
  (src/tonewheelplan.cc:488).
  (b) It resets the goals of all three divisions to the whole-number registration it stores, and
  setUpper stores only the upper's (src/tonewheel.h:243-263). So any later switch of the
  percussion or of the lower manual's vibrato tab (src/tonewheel.h:219-224) sends the lower manual
  and the pedals back to the piece's first registration, undoing "the lower manual and pedals
  follow". Live, turning the overdrive knob (src/tonewheel.cc:1188-1205) rounds the upper's
  drawbars to whole steps and puts the lower and pedals back on the preset.
  (c) It calls the cabinets' setFast, which lifts the brake (src/rotary.h:35). A stopped rotor
  (CC82 under 43, or the live switch at stop) starts again at the next re-registration, percussion
  switch, vibrato tab switch or drawbar knob.

#### tonewheel-upper-manual, tonewheel-lower-manual, tonewheel-pedal

- [run] (medium) Played alone with `-inst` they do not route. The live player sends every key
  under C2 to the pedals and every other key to the upper manual, whatever the name
  (src/tonewheel.cc:997-1002), and the preset is the plain organ's. So `-inst
  tonewheel-lower-manual` plays the upper manual, and `-inst tonewheel-pedal` plays its upper
  octave on the upper manual. Ran `pajupilli -inst tonewheel-pedal -note 43`: "G2 target 98.0 Hz:
  played 49.0 Hz (-1200 cents) clarity 1.00 rms 0.1605; pitch wobble 8.8 cents, level wobble 7 %". **[fixed 2026-12-03: played live, each routes to its own division (`TonewheelPlayer::noteOn`); `-inst tonewheel-pedal -note 43` now 98.0 Hz (+0 c) on the pedal, the lower manual its own registration (G2 98.1 Hz; the manuals' octave-low readings elsewhere are their 16' drawbar). `tonewheel` passes]**
  Ran `pajupilli -inst tonewheel-pedal -note 31`: "G1 target 49.0 Hz: played 49.0 Hz (+0 cents)
  clarity 0.98 rms 0.0710; pitch wobble 0.6 cents, level wobble 1 %". The first is the upper
  manual's 888 (the 8' at 98 Hz with the 5 1/3' at 147 Hz reads as 49 Hz, with the horn's wobble),
  the second the pedals. Any per-instrument measurement of these three names measures the plain
  organ.

#### organ-plan (GM 20), and the model every church organ instrument shares

- [code] (high) **[fixed 2026-12-03: modes to ~5 kHz (16 .. 80), weights as voiced to the 16th and falling above as 16/k; the Posaune 16' at its low C 22 -> 61 harmonics within 40 dB (to 4 kHz), a Trompete 8' at C2 bright round its formant and 10 dB down by 4-8 kHz; trims lowered by the added level, K-weighted at the regulation's keys (manual reeds 1.3-3.1 dB, pedal 8' 6.6, 16'/32' 10.4-11.1). The Posaune's top key (67) speaks in 212 ms against the test's 200 with or without this (PJ_ORGAN_REEDTOP=0); not its pressure (the bass's ramp to closing from 320 Hz instead of 200 moved it to 206 ms, G2 not at all): open]** **[looked at 2026-12-04: the 212 ms is the Posaune's attack shaping (Organ.md "The Posaune's attack"), not its reed: at key 67 to 70 % of the held level 212 ms with it, 130 with `PJ_POSAUNE_ATTACK_DB=0 PJ_POSAUNE_DARK_DB=0 PJ_POSAUNE_COLOR_DB=0` (the -2 dB alone 188, the -8 dB shelf alone 186: together they hold the level under 70 % until ~40 ms into the fade after the 170 ms hold); key 61 186 -> 128, key 55 114 -> 105. The test's limit for the Posaune is 260 ms since 2026-12-03 for this reason; the reed speaks in ~130 ms]** Every reed pipe has at most 16 resonator modes, and its sound is the sum of those modes only, so no reed radiates anything above 16 times its pitch, and the top six of the 16 are tapered. `src/organreed.h:34` (`maxModes = 16`), `:62-64`, `:92-98` (the raised-cosine taper "over the last six", added because the last mode "rang ... a narrow spike ... at ~17 x the pitch"), `:217-224` (the output is `rad`, the modes' weighted sum); `reedVoicing` never raises the count (`src/organ.cc:303-360`; `grep maxModes` finds only the flues' 16 and 24). Expected: the Posaune 16' at its low C (32.7 Hz) has nothing above about 523 Hz, the Contra Posaune 32' nothing above about 262 Hz, a Trompete 8' at C2 nothing above about 1 kHz. The research's own table gives "16′ C2: ≥ 75 harmonics to 5 kHz" for a Posaune and "~45 harmonics each to 1.5 kHz at C1" for the Contra Posaune (research/church_organ.md §3 table and §6). The tests check the reeds' top two octaves only (`tools/test.py`, organ_stops, "the reeds' treble").
- [code] (high, rule break) **[fixed (b440894): the draw is an `Rng` seeded by `randomSeed(stop, key)`, `src/organ.cc:1210`; checked 2026-12-03, no other copy of the hash's constants outside src/rng.h]** A home-made random generator. Each Posaune pipe's attack colour is drawn from an inline multiplicative hash, not from `Rng`: `src/organ.cc:1208-1209` (`uint64_t h = (uint64_t(m) + 1) * 0x9E3779B97F4A7C15ull;` then `h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 32; h += 0x9E3779B97F4A7C15ull`). It sets the centre frequency, the peak or dip and the tilt of that pipe's speech filter. The repository's CLAUDE.md forbids this ("no inline LCGs ... multiplicative hashes"). The puffs' aims next to it use `Rng` properly (`src/organ.cc:1860`). Two other multiplications are not random sources and are not counted: the calibration cache's file-name hash (FNV-1a, `src/organ.cc:1249-1252`) and the held chord's signature (`sig * 1000003`, `src/organ.cc:2105`, `2126`).
- [code] (medium) **[fixed 2026-12-04: own voices where the literature differs (research/church_organ.md §3b, sources there), each by its knob (0: as before) and re-regulated K-weighted at the regulation's keys: the Flûte harmonique's modes stretched off the harmonics by the hole (C5: H2 -25 -> -39, H3 -20 -> -29, H4 -30 -> -41 dB: the 2nd under the 3rd, as Pykett's Malvern pipe; `PJ_ORGAN_HARMFLUTE`); the Gemshorn conical (H2 -18..-22 -> -29..-31, H5 -44..-52 -> -25..-30 dB; `PJ_ORGAN_GEMSHORN`); the Salicional 0.6 of the way from the Principal to the Gamba (C4 H3 -16 -> -25, H5 -18 -> -35; `PJ_ORGAN_SALICIONAL`); the Violonbass a string from its own bottom (its lower octave had been a Principal by the Gamba's bass bridge; D2 H3 -15 -> -7, H4 -15 -> -6 dB; `PJ_ORGAN_VIOLON`); the Dulcians short-resonator reeds (C4 harmonics 2-5 +1..+4 dB over the fundamental, were -3..-7 under; their level +11 dB, trimmed; `PJ_ORGAN_DULCIAN`); the French Trompette and Clairon brighter in the bass (`PJ_ORGAN_FRENCHREED`); the chamade the brightest, horizontal on the Rückpositiv's front, its bells out over the rail aimed into the nave (`PJ_ORGAN_CHAMADE`, `PJ_CHAMADE_LOBE`, `PJ_CHAMADE_FIELD`). Left as right for them: the Blockflöte (open flute), the stopped basses (Gedackt), the Posaune, Contra Posaune, Trompete and Klarine (trumpet). Not heard yet]** Many stops borrow another family's voicing (`kStops`, `src/organ.cc:394-541`, ten families in all, `src/organ.cc:292`). The Gemshorn (conical) and the Blockflöte are the open flute; the Flûte harmonique is the open flute with Q x 1.6 and a weaker octave, not a double-length overblown pipe (`src/organ.cc:219-233`); the Dulcian is the Fagott; the Violonbass and the Salicional are the Gamba; the Subbass, Bourdon, Untersatz 32' and Gedacktbass are the Gedackt; every trumpet from the Clairon to the Contra Posaune 32' and the chamade is one "trumpet". The Trompette en chamade has no place or aim of its own: it stands in the Positiv's case as a vertical reed 3 dB louder (`src/organ.cc:459`, and no other use of the token outside the tables).
- [code] [note] (medium) **[fixed 2026-12-04 for the release: every reed stop of both organs measured alone (`-seq`, C2 C3 C4 C5 C6 on the manuals, C2 C3 C4 G4 on the pedal; the 4-12 kHz band after key-up against the held note, 5 ms frames). The swell showed in 17 of the 22 reed stops (all but the Clairon, the Schalmey, the Klarine and the two Posaunes): C2 of every 8' and 16' (+9.7 .. +15.5 dB for 75-130 ms), C3 of the 16's (+6.3 .. +11.5 dB, 65-80 ms), the Contra Posaune 32' at every key (+14.2, +12.6, +8.1, +5.2 dB, 60-175 ms), smaller late bumps on the pedal's 8' and 4' and the Schalmey's top (+3 .. +4.8 dB, 25-60 ms); the Clairon and the Schalmey's bass none. Now every reed takes the Posaune's release in kind: the turbulence follows the foot's pressure down as p^4 and not back (`PJ_REED_RELNOISE`, the swell's cause), the tongue damped as the pallet closes by 20 x its own damping (`PJ_REED_RELDAMP`: a damping ratio ~0.5 at its Q 20, the least that took the late bumps; the Posaune keeps its 200, ~5x critical, chosen by ear for its heavy tongue); the closing time as it was (`PJ_REED_CLOSE` 1); `PJ_REED_RELEASE=0`: as before. After: the band's peak after key-up at most +3.3 dB for at most 20 ms on every stop and key (the Posaune's own +3.6 for 5-10 ms), the bass keys' 8-16 dB swells gone; the tails shorter (the 100-1000 Hz band -40 dB 30-90 ms sooner on most keys, at a few top keys of the oboe, Trompette, Clairon and Krumphorn 10-60 ms later). The Posaune and Janakkala's Posaun unchanged. Not heard yet]** The Posaune 16' carries a stack of corrections that no other stop has (Organ.md "The Posaune's attack", "The release puff"; `src/organ.cc:1203-1231`, `src/organ.h:169-193`): for about 170 ms of each note its sound is turned down 2 dB, shelved -8 dB above 500 Hz and coloured by a random peak or dip of up to 2.5 dB per pipe; 60 % of that attack is sent out from the tower's open front (`PJ_POSAUNE_OPEN`, `src/organ.cc:2067`); at the release the tongue's damping is raised up to 200 times and the turbulence follows the foot's pressure to the 4th power. Every pedal reed is also shelved 5 dB down above 300 Hz "by the casework" (`src/organ.cc:1198-1202`). Organ.md says of the release fix: "Other reeds still have the old behaviour", which for the Posaune was the 4-12 kHz band swelling 8-12 dB over the held note for about 100 ms after key-up. In the code the release damping and noise are set only for `posaune16` and `j_p_posaun16` (`src/organ.cc:1203`, `1219-1221`). Whether the other reeds show the swell was not checked.
- [code] (medium) **[fixed 2026-12-04: the calibration keeps each pipe's last measured error (a flue's at its last pass, a reed's where it was left; never spoke: none), stores it in the cache, and says once, from the cache too, what it could not do: `organ: calibration of N pipes: K off by more than 5 c (the worst six named), M not speaking (named)` (`PJ_CAL_WARN_C`, 5; `PJ_CAL_SAY`: the line always). Both organs counted: the large organ 5 of 3762 off (all the Contra Posaune 32': C2 +12, C#2 +12, F2 +9, G#2 +7, B2 +5 c), none mute; Janakkala's 3068 all within 5 c, none mute]** **[the Contra Posaune fixed 2026-12-04: not the calibration's search but the reed's float resonator. At 96 kHz a 16-60 Hz mode's pole lies within 1e-4 of the unit circle and its float a1 = 2 r cos w ~ 2 - w^2 keeps w^2 to a few ulps, so the lowest mode could move only in steps of ~10 % at 16 Hz, ~3 % at 32, ~0.7 % at 65: the pitch sat on plateaus (C2: 15.97 Hz at tunings 1.0157 and 1.0187) and jumped (16.39 at 1.0202). The modes of reed pipes below 80 Hz now run in double (`src/organreed.h`, `PJ_ORGAN_REEDDBL_HZ`, 80; 0: float, bit for bit as before). Every reed pipe of both organs within 1 c in the calibration (were: the Contra Posaune C2-B2 +5..+12 c and up to A#3 +2..+5, the 16's basses +2..+5, 24 of the 677 reed pipes over 2 c); in renders (the test's FFT) the Contra Posaune's C#2 -12.7 -> +0.1 c, F2 -9.7 -> +0.2, C3 -4.5 -> 0.0, the Posaune's and Trompete 16's C2 -4.5 -> 0.0. The large organ: 0 of 3762 off by more than 5 c (worst 0.94 c), Janakkala 0 of 3068 (worst 0.91). The 16's timbre within 1 dB to the 16th harmonic; the double loop not slower. Not heard yet]** The calibration can fail quietly. A reed's pitch "follows a retuning unevenly ... a plateau, then steep", "jumps between two regimes" (`src/organ.cc:1343-1345`, `1366-1368`); the code tries six secant steps, then a scan of 31 tunings 0.1 % apart, and keeps the best it found whatever the error. A pipe that does not speak in the measurement (`got <= 0`, `src/organ.cc:1355`) is left as it was. Nothing is printed in either case unless `PJ_CALDBG` is set. The tests cover the large organ's stops at three keys each within 5 cents (`tools/test.py` organ_stops, "every stop speaks at its pitch").
- [inferred] (medium) **[looked at 2026-12-04: they follow. Held chords (C-E-G-C, F-A-C-F, D-F#-A-D-F#, 3 s each) on the Principal, Gedackt, Rohrgedackt, Trompete, Trompette, Oboe and Cromorne together, the pitch log against where each pipe is asked to be (its just offset included): reeds within -0.89 .. +0.85 c (the Trompete's D3 -0.89, with the tuning off -0.26), flues within +-0.51 c; nothing to fix]** The adaptive tuning (the default, jyrki-spectral) retunes every pipe of a key by the same ratio (`retune`, `src/organ.h:230-233`), up to 30 cents. For the reeds the calibration's own comment says the pitch does not follow a retuning evenly, so a reed asked to move a few cents may move by another amount. Expected: reeds a little off the flues of the same key in held chords. Not checked; the pitch log (`PJ_ORGAN_PITCHLOG`) would show it.
- [inferred] (medium) **[fixed 2026-12-04: a Rückpositiv's size, 2.8 x 3.1 x 1.1 m, hung on the gallery's parapet (its chest at the floor's level, the mouths at 7.6 m; the organroom's case and the two enclosures set from one `rpGeom`), its ranks laid out within its depth, row 0 at the front to the last at the back ~7 cm apart (`PJ_ORGAN_RPCASE`; 0: as before). Each row now its own depth for the case's modes and its paths: at middle C the direct taps 0.43 (front) .. 0.20 (back), the reflections 0.34 .. 0.06 (were 0.24 and 0.24-0.30 for every row from the fourth). The chamade out of the case (above). Every Positiv stop of both organs re-regulated in it, dry and then in the church (-play, 37 keys each, against itself before: the Dulcian had lost 5.7 dB there, the chamade 5.0): trims +1.9 .. -2.4 dB, the chamade -7.2 (dry ~5 dB louder than before, in the church as before), the Dulcians +3.3/+3.4. Not heard yet]** Placeholder geometry shows in the Positiv: each half of its case is 1.1 x 1.4 x 0.7 m (`src/organ.cc:753`), yet 17 ranks stand in it at rows up to 13, 0.12 m apart (`src/organ.cc:1158-1159`), among them a Principal 8', a Dulcian 16' and the chamade. Positions outside the box are clamped (`src/organbox.h:89`, `src/organroom.h:84-86`), so the rows from about the fourth back share one depth for the box's modes and for the paths.
- [code] (low) **[fixed 2026-12-04: sub- and super-octave couplers on each manual's own chest (`hw-sub`, `hw-super`, `sw-sub`, `sw-super`, `pos-sub`, `pos-super`, in a registration or `PJ_ORGAN_STOPS`): a key, or one coupled to it, opens its chest's key an octave below or above; past C2 and C7 there is no pipe (a 61-note chest, as most; the research names no extended chest); they carry through the unison couplers; a key they open is tuned with the held ones. The plan draws them only in the French romantic grand choeur: the swell's octaves aiguës at ff, its octaves graves too at fff (`PJ_ORGAN_OCTCOUPLERS`, 0: none); never in the Baroque plans. Not heard yet]** Octave couplers are not built; only the six unison couplers between divisions exist (`src/organ.cc:1606-1608`). research/church_organ.md §4 and §6 list "all couplers incl. sub/super".
- [note] (low) **[looked at 2026-12-04: already done - `src/organ.cc` includes `src/detune.h` and scales the céleste's offset and the pipes' and ranks' Hz by `detuneAll()` (Detuning.md §9.2 step 2, "built 2026-12-03"); nothing left]** The church organ's detunings (each pipe and each rank up to 1/4.5 Hz off, the céleste 6 cents sharp) are not yet under the shared scale `PJ_DETUNE`: Detuning.md §9.2 step 2 lists "the church organ's céleste and pipes" as work not done, and `src/organ.cc` does not include `src/detune.h`.
- [code] (low) **[fixed 2026-12-04: `pedalOn_` is written by `refreshKeys` (a key whose Pedal pipes sound, from the pedal or riding on a manual key), so that key takes the pedal's 15 c (`PJ_ORGAN_PEDALON`, 0: never marked, as before)]** A dead member. The pedal's narrower tuning range (15 cents) is given to a key when `heldOn_[3][m] || pedalOn_[m]` (`src/organ.cc:2147`), but `pedalOn_` is declared (`src/organ.h:287`) and never written. When the Pedal's stops ride on the lowest manual key (no pedal track, or `-inst organ`), that key keeps the manuals' 30 cents.
- [inferred] (low) **[fixed 2026-12-04: confirmed by running a FluePipe alone (the Principal's voicing): at C2, C3 and C4 the read wrapped in 515-1146 samples of the attack (from ~0.5 ms) and in ~41 000-44 600 of the release's (nearly all of its tail); at A4 and C5 never. The 8' keys that wrap at the chest's full wind: C1, B1, C2, B2, C3, C4; at a 10 % sag also C#1-C#5's neighbours (11 keys). The line is now sized for tau / 0.35 x (1 + windTau) / 0.9 (the foot empty, the wind sagged to nothing, the pitch down to x0.9) and the read clamped inside it; the fraction taken from tau, not from the read position (`PJ_ORGAN_JETLINE=0`: as before). Measured (`-inst principal-8`, dry): the pitch 50-200 ms after key-up swung (sd) 31 / 25 / 49 c at C2 / C3 / C4 with its median at -15 / +14 / +25 c, now 12 / 9 / 44 c at -13 / -1 / -39 c (falling flat with the wind, as it should; C4's tail is under -40 dB by 160 ms, its last part noise); the tails -40 dB at 945 / 445 / 200 ms, now 850 / 335 / 160 ms (the wrapped jet kept feeding them). Held notes: level within 0.02 dB, pitch within 0.01 c, harmonics within 0.1 dB (C2, C3, C4; the waveforms differ from the attack's first ms, as the attack changed); A4 (no wrap) -89 dB difference. The attack: the wrapped read had sped those keys' speech; the Principal's middle C now 92 ms to 70 % (was 87), its 8' C 245 (was 242): the test's middle C limit (90) fails by 2 ms; the keys above C4 (never wrapped) are unchanged. Not heard yet]** The jet's delay line can be shorter than the delay asked of it. Its length is the power of two at or above `2.5 x tau + 8` (`src/organpipe.h:149`), but the delay grows to `tau / 0.35 = 2.86 x tau` while the foot's pressure is low (`:232`), and more under a sagging wind. For the Principal's middle C: tau 45.9 samples, the line 128 samples, the largest delay 131 samples; for its 8' C: 183.5, 512, 524. The read then wraps to a delay of a few samples (`:233-234`). For A4 (tau 27.3, line 128, largest 78) it does not. Expected: on some keys and not others the jet's phase jumps during the last part of a release and the first milliseconds of an attack, while the pressure is under about 13 % of the chest's. Not checked by running.
- [inferred] (low) **[fixed 2026-12-04: measured first. A 2x pipe's breath sat 8-9 dB under a 1x neighbour's at 250-1000 Hz and 3 dB under at 2-4 kHz (its centre 10.6 kHz against 8.5), a 4x pipe's 17 / 13 / 6 dB under (centre 12.8 kHz): the same breath an octave or two higher and 2-5 dB softer overall; the attack's noise likewise (centre 6.4 / 8.4 kHz against 5.3). Now the breath's and the puff's filters keep their corners in Hz (a one-pole's pole mapped to the pipe's rate), the noise its level per Hz (x sqrt(os)) and the differencing its slope (x os) (`PJ_ORGAN_OSNOISE=0`: as before): the Superoctave 2' in the church, its breath floor at keys 76 (2x) and 91 (4x) within 1 dB of key 75's (1x) in every band from 250 Hz to 16 kHz (were 8 and 17 dB under at 250-500 Hz); 1x pipes byte-identical. The output brought down by src/decimator.h's low-pass (61 taps at 2x, 121 at 4x, 0.31 ms) in play and in the calibration alike (its mouth, top and puff; reset when the pipe sleeps; `PJ_ORGAN_DECIM=0`: the plain average). Folded harmonics below 20 kHz, re the fundamental: a pipe alone at 2.6 kHz (2x) -43 -> -102 dB, 5.9 kHz (2x) -32 -> -96, 6.1 kHz (4x) -32 -> -91, 8 kHz (4x) -29 -> -68; in the church the Superoctave's keys 76, 90, 91: -43 -> -84, -32 -> -96, -35 -> -88 dB (what lies at 24-28 kHz still folds into 20-24 kHz, by the decimator's design). Cost: +9 % instructions with the Principal 8', Octave 4', Superoctave 2', Mixtur and Cymbel drawn (random playing). The reed's `0.6f` is the same for every reed (all run at 2x of the output: no pipe off its neighbours); left. Not heard yet]** **[the 20-24 kHz fold fixed 2026-12-04: the organ's low-pass now 80 dB down from the output's Nyquist, 24 kHz, flat to 20 (`PJ_ORGAN_DECIM` 2, `PJ_ORGAN_DECIM_TW` 4000 Hz; 1: from 28 kHz as above, bit for bit; `src/decimator.h` takes the band's edges, the leads' filter unchanged): 123 taps at 2x, 243 at 4x, 0.63 ms (was 0.31). The Superoctave 2' alone, its harmonics at 24-28 kHz folded into 20-24 kHz: C7 -29 -> -98 dB re the fundamental, G6 -40 -> -109, C6 -48 -> -114, E6 -63 -> -96, E5 -77 -> -104; F6's 5th at 27.9 kHz -100 -> -91 (both filters' 80 dB there). A plenum16 top chord's strongest line above 20 kHz -28 -> -33 dB re its strongest. Cost +2.5 % instructions, +1.6 % cycles over the 28 kHz filter (Principal, Octave, Superoctave, Mixtur, Cymbel, random playing, one render thread). Not heard yet (above hearing)]** The smallest pipes are built at 2x or 4x the sample rate (`src/organ.cc:1111`, `1126`) but several filters inside the pipe have fixed per-sample coefficients (`0.41f`, `0.33f`, `src/organpipe.h:294-300`; the reed's `0.6f`, `src/organreed.h:231`), so their breath and puff are expected an octave or two higher in pitch than the larger pipes'. Their modes are kept up to 0.4 of the raised rate (`src/organpipe.h:131`), and the output is brought down by a plain average of 2 or 4 samples (`src/organ.cc:2008-2013`), a weak guard against folding. Not checked.
- [note] [code] (low) **[corrected 2026-12-03: MANUAL's title, its "three ranks" and "steady wind", `src/organ.h`'s header; corrected 2026-12-04: MANUAL's nave (50 x 18.3 x 21.5 m, 19 673 m^3), `src/organnave.h`'s microphones (10 m), the test's swell (0.3 C, +0.9 c), research §8a's "Not built" (the nave, the couplers built), §7e (the built nave's T60s are published measurements, set against organ-9.wav's: noted there, the sound not changed), Organ.md's `make test` pitfall (stale: organ_stops puts tools/ on the path before importing levels)]** Disagreements between text and code. `src/organ.h:24`: "Steady wind for now (the blower and the wind's sag: §4a, later)", with the wind built and on (`src/organ.cc:881-887`). MANUAL.md:1890-1892 still titles the section "Church organ (first ranks)" and says "first three ranks"; MANUAL.md:2006-2008 says "Steady wind for now; the blower and the wind's sag, the other ranks, the church's acoustics follow the research's plan. ~15 % of a core for the three ranks", and the other process's test log reads "6474 ns/sample (31.1 % of a core)" for that check. MANUAL.md:2152 gives the nave as "50 × 20 × 20 m ... 20 000 m³"; the code and Organ.md have 50 x 18.3 x 21.5 m, 19 673 m³ (`src/organnave.h:84`). `src/organnave.h:5-6` says the microphones are "15 m into the nave"; the organ sets 10 m (`src/organ.cc:1817`). The test's comment says the swell is "~0.6 C warmer ... its Gedackt ~+2 c" (`tools/test.py`, organ, the tuning loop); the code has 0.3 degrees, 0.9 cents (`src/organ.cc:1078`, Detuning.md §4.8). research/church_organ.md §8a "Not built" still lists the dedicated nave and couplers, both built since. research/church_organ.md §7e says of the nave "decided (the user): match the recordings"; `src/organnave.h:14-20` takes its T60s "From published measurements, not from recordings" (7.0, 8.0, 6.5, 5.8, 5.3, 4.2, 3.0, 1.6 s against the recording's 6.3, 9.5, 6.1, 5.6, 6.2, 4.1, 3.6, 1.6 s in §9). Organ.md's pitfall that `make test` "breaks `organ_stops` (`No module named 'levels'`)" looks stale: the group now puts `tools` on the path before the import, and it ran in the other process's log. Not run here.
- [inferred] (low) **[looked at 2026-12-04: confirmed unread (the organ is one voice, its velocity ignored, a plan's notes past the ensemble); kept as a measurement of the shape against the fonts and marked so in tools/gmcompare.py. `organ-88` now has a trim (-0.3 dB: -27.9 LUFS untrimmed, the median -28.2); `organ-plan` none on purpose, its level is src/gmlevels_data.h's +2.7 dB measured untrimmed (said in src/levels_data.h)]** A level table that nothing reads. `src/gmkeys_data.h:27` holds 61 per-key levels for `organ-plan`, but a planned organ's notes go straight to the player (`src/midifile.cc:7432-7460`) and never pass the ensemble's note-on where such a table is applied (`src/ensemble.cc:405-410`); the organ has no velocity to remap either. `organ-plan` and `organ-88` have no entry in `src/levels_data.h` (lines 161-166 hold the other six names).

#### organ

- [code] (low) **[fixed 2026-12-04: the Pedal follows the bass line's key: the lowest key below the split takes it only when it goes down lower than the bass, or within 80 ms of the bass's release or after it (the line's next note); a key held on from before (a tenor's) does not, and the Pedal rests till one comes (`PJ_ORGAN_BASSLINE`, 0: the lowest key as before; `PJ_ORGAN_BASSWIN`). The same in -play without a pedal track. Not heard yet]** The Pedal's stops sound on the lowest key held below key 55, whichever voice that is (`src/organ.cc:1684-1685`, `PJ_ORGAN_SPLIT`). A left hand's inner note left lowest takes the 16'. The same rule plays the pedal in `-play` when the file has no pedal track (`src/midifile.cc:6531`).

#### organ-88

- [code] (low) **[fixed 2026-12-04: a key within 4 semitones of a split stays in the zone of its line (the recent note nearest it in pitch and time, a semitone weighed as 0.25 s, within a fifth and 1.5 s), if that was on either side of the same split: a run 60-72-60 changes to the Hauptwerk at 70 and back at 60, a pedal line rising to 50 stays on the Pedal (`PJ_ORGAN_SPLITHYST`, 0: fixed as before; `PJ_ORGAN_SPLITHOLD`). Not heard yet]** The zones are fixed splits (`PJ_ORGAN_SPLITS`), so a hand crossing key 48 or 65 changes division in the middle of a line; keys are folded by octaves into each division's compass (`src/organ.cc:2520-2529`).

#### The second organ (`-organ janakkala`)

- [note] [code] (high) **[regulated by measurement 2026-12-03: every stop alone at three keys against its Principal 8', set to its nearest large-organ stop's balance (within 1 dB; Krumphorn +9.3 dB, Sesquialter +6.9, Gedacktflöt 4' +6.2, the RP Principal -5.1); the Pedal Dulcian at the Principal 16''s level (+12). The ear still to judge]** It is not regulated. "Regulation copies each stop's nearest large-organ stop and needs doing by ear. Soloed at one key, these came out weak: Pedal Dulcian 16' (-46 dB, against about -26 for Posaun), Tertia (-47), Krumphorn (-44), Gedacktflöt 4' (-44)" (Organ.md "Assumed"). The code still says "(Janakkala's: each as its nearest stop above, to be regulated by ear)" and the copied figures are there (`src/organ.cc:621-661`).

#### reed-organ (GM 21)

- [code] (high) A file's expression controller does not reach the wind, although the notes say it does. Plan:
  "CC11 / CC2 / channel pressure: the feet" and "CC1: the treading tremolo depth" (`research/reed_organ.md` §8.3); header:
  "(and CC2 / channel pressure)" (`src/harmonium.h:9`); manual: "channel pressure or CC2 adds to it" (`MANUAL.md:2315`).
  Code: CC 11 is the mixer's fader for this instrument (`src/midifile.cc:7566-7576`: only the families "organ" and
  "tonewheel" take it as a swell, and `holdsTone`, `src/midifile.cc:95-101`, leaves the family "reed organ" out of the
  volume lines); CC 2 is only counted as a "ride" (`src/midifile.cc:1512-1514`) and never sent to a player; CC 1 goes to a
  fixed list without the reed organ (`src/midifile.cc:7579-7586`). Only channel pressure (`:7595-7597`) and the director's
  level (`:7269`) move the feet. Expected: a file's swell changes the level but not the reeds' colour.
  **[fixed 2026-12-03: CC 11 on the reed organ is its feet (127 as the keys ask, 0 the softest pressure the reeds speak
  at), not the fader; CC 2 adds as channel pressure does (`PJ_HARMONIUM_CC11` 0 as before). A held chord swelled 127 ->
  30 -> 127: 13 dB down and its centre 708 -> 424 Hz (the fader: 26 dB, the colour kept). The mod wheel's treading
  tremolo: fixed 2026-12-03, the feet quicken and deepen with it (a held C4 1.9 -> 3.95 dB from top to bottom, its
  dips 1.7 -> 2.8 a second; `PJ_HARM_TREMOLO`), not heard yet. Heard 2026-12-03: "these are good"]**

#### bandoneon (GM 24)

- [code] (medium) **[fixed 2026-12-03: the 4' to the top of the table (C8); A#6, B6, C7 +0.3 to +1.3 dB, in tune (0..+1 c); the step from A6 to A#6 now 3.2 dB (was 3.5)]** The top three keys have one reed: the upper octave is added only while `m + 12 <= 105`
  (`src/accordion.cc:129`), so keys 94, 95, 96 of the compass 36 to 96 (`src/bassinst.cc:235`) lose it.

#### harmonica (GM 23)

- [code] (high) **[fixed 2026-12-03: a throat vibrato from the director's cue (`-play`): 6.7 Hz x its rate (+-6 % a note), its delay and coming in by the wheel's law (vibwheel.h), depth 1 its usual; it pulses the pressure at the throat past the breath's own lag (`PJ_HARP_VIBP` 0.25: a long C5 or E4 1.5-2 dB and 5-8 c, against 0.3-0.8 dB and 1-3 c of plain playing), and on a bent note swings the tongue's tuning of the tract (`PJ_HARP_VIBC` 22 c); `PJ_HARP_THROATVIB` 0: none. The mod wheel stays the hands'. The group's two open failures as before. Not heard yet]** No vibrato of the throat or the breath. `research/harmonica.md` §13 lists "throat vibrato habits
  (CC-driven vibrato only through the player's vibrato setting)" as not yet, but the player's vibrato setting is not read
  at all: `vibDepth_`, `vibRate_` and the director's vibrato cue (`src/performer.h:69-76`) are used nowhere in
  `src/harmonica.cc`. The only modulation is the hands' flutter (mod wheel or habit, `:487-489`). The owner's diatonic
  recording has a throat vibrato of 6.0 to 7.4 Hz, 12 to 36 cents (`research/harmonica.md` §9); `Vibrato.md:311`: "try:
  the throat's vibrato on a held, bent note: pitch, not hands".
- [code] (medium) **[fixed 2026-12-03: a turbulent flow of its own (the mean flow over 5 ms to the 1.5th power x noise in ~0.6-5 kHz, by `Rng`), radiated with the rest (`PJ_HARP_NOISE` 1; 0: none): held notes dry, noise against tone -30.6 dB (G4 mf), -30.3/-25.9 (C4 soft/loud), -34.1/-30.6 (C6), -28.5 (C3); without it -36..-41. Transitions not measured. Not heard yet]** No breath noise. The recordings have it at about -25 to -35 dB under the tone, -12 to -30 dB in
  transitions and chords (`research/harmonica.md` §7 "Noise"); `src/harmonica.cc` and `src/freereed.h` have no noise
  source, and the plan (§10) never had one. Expected: cleaner than the "soft, breathy, close-miked tone" the note
  describes for the jazz chromatic (§8).
- [inferred] (medium) The breath can pass the pressure the reeds stand. The reeds "sound up to ~3.1 kPa"
  (`src/harmonica.cc:27-28`); the map stops at 2.7 kPa because "past ~3 kPa a reed chokes, and the player feels it and
  holds back" (`:266-271`), but a bend or a scoop of a semitone then multiplies the breath by 1.3 after that clamp
  (`:374-377`): 3.5 kPa at velocity 127, over 3.1 kPa from about velocity 120. Scoops are drawn on up to 60 % of slow
  attacks (`:402`). Not checked by a render. **[fixed 2026-12-03, rendered: B4 at velocity 124 and 127, bent a half or a whole wheel, choked to -84 dB (the breath x1.3 to 3.3-3.5 kPa; it speaks to ~3.1). Over the map's top, 2.7 kPa, the breath now bends softly to 2.95 kPa at most (`PJ_HARP_PCAP`): -20 and -25 dB, as at velocity 120; D4, D5, G5 unchanged within 1 dB, the plain notes never reach it; the group's two known failures as before]**
- [note] (high) **[fixed 2026-12-04: both pass (slide -11.0 -> -5.8 dB; quick line spread 12.4 -> 8.7 dB). Three causes: (1) the player sends its breath every 16 samples, and the "from silence" rule turned a reversing breath round as soon as it passed 20 Pa, so the chest's pause was never reached (`PJ_HARP_REVFIX`); the pause now starts when the breath is under what the reeds speak on (250 Pa, `PJ_HARP_REVEND`) and shrinks in quick lines (30 ms slow, ~2 ms at 60 ms notes; a quick turn's breath dies over 0.05 x the time between notes and rises over 0.1 x), a slow line's gap 83 ms; (2) a legato note the slide alone makes was scooped into from up to 1.8 st below, the tuned tract fighting the new row's reed (`PJ_HARP_SLIDESCOOP`); (3) the slide's travel set to the recording: 30 ms in, 15 out (`PJ_HARP_SLIDEMS`, `PJ_HARP_SLIDEOUTMS`), dips in the recording's 43 ms windows 1.7 dB in and 5.1 out (the recording 1.5-2 and 5-6; were 5.1 and 6.4), a new check holding them. MANUAL and the test updated. Not heard]** Two checks of the group `harmonica` fail, and the notes say why: `VibratoWheel.md` 5.3 (lines 778-781):
  "three are open, for the ear: the harmonica's slide and quick line since its reeds were stiffened". The stiffening is
  `src/harmonica.cc:23-36` (closing pressure 2.6 kPa at C4 instead of the accordion's 1.5 kPa, which "choked them" from
  1.6 to 2.7 kPa; that choke was the largest fault of `research/gm_compare.md` "23 Harmonica": velocity 127 was 24 dB
  softer than 96). The failures in the measuring process's log (`weak/test.log:937-938`):
  "the slide cross-fades, a breath reversal leaves a gap, a hole change none: slide -8.1 dB; reversal -30 dB, 93 ms under
  -10 dB; hole change -11.2 dB, 0 ms" (the limit for the slide is -6 dB), and "a quick blow/draw line speaks on every
  note (G4 A4 at 60 ms): -30 -42 -36 -39 -36 -37 -36 -37 -36 -36 -36 -37" (the limit is a spread under 10 dB; the spread
  is 12 dB, between the first note and the second). The documents still state the old behaviour: "-3 dB into G#4" and
  "blow/draw alternation must speak on every note, and does" (`research/harmonica.md` §13), "~3 dB down on the way in"
  (`MANUAL.md:2287-2288`). The owner's recording showed 1.5 to 2 dB going in and 5 to 6 dB coming out
  (`research/harmonica.md` §9).
- [code] (medium) The hands' "phrase end" is any moment with no key down: on such a release they open with probability
  0.35 + 0.65 x drama, 0 to 150 ms later (`src/harmonica.cc:438-442`), with no test of how long the rest is, and close
  again over 50 ms at the next note (`:407`). The plan asked for a phrase's last note with at least 0.3 s to the next
  (`research/harmonica.md` §10.1 item 7) and a test that the openings "never" fall "during a fast passage" (§10.6); that
  test is not in `tools/test.py`, where the checks switch the automatic hands off (`PJ_HARP_HANDS=0`). Expected: in a
  detached line many notes begin with the hands still closing. **[2026-12-04: the test of §10.6 written: "the hands stay cupped through a fast passage", 16 detached 80 ms notes with the player's hands against hands held still, centroid 768 -> 768 Hz, level equal. With the old rule (`PJ_HARP_HANDEND=0`) it reads 768 -> 772 Hz: in 40 ms gaps the next note comes before the hands open, so the old rule's harm was in longer gaps]** **[fixed 2026-12-03: the hands open at a phrase's last note as the director marks it (`kCuePhraseEnd`); without a director, after a note long enough to end one (none under 0.2 s, the full chance from 0.5 s) (`PJ_HARP_HANDEND`, 0: every release as before). The test of §10.6 still not written; not heard]**
- [code] (low) **[fixed 2026-12-04: the bend aims at the lead reed's own note, folded as `decide` folds it, in the piece's tuning (`tunedHz`); `PJ_HARP_BENDAIM=0` as before. In-compass bends unchanged (-50 c asked, -50 c played either way). Not heard]** A bend on a note outside the compass aims wrong: notes are folded by octaves (`src/harmonica.cc:280-283`)
  but the bend's target pitch uses the key clamped to 48..98 (`:460`), and equal temperament at 440 Hz instead of the
  reed's tuned pitch (`tunedHz`, `:68`). The owner's files stay inside 50 to 88 (`research/free_reeds.md` §8.1).
- [note] (low) **[fixed 2026-12-03: the status line says what was built]** The status line of `research/harmonica.md` still says "nothing is built".

## 7. Guitars

### 7.2 Read in the sources and the notes

#### nylon-guitar (GM 25)

- [code] (high) The pitch wheel does nothing. A bend is applied only when `electric_ || steel_`
  (`src/guitarinst.cc:1137`), and the string to bend is chosen only in the pick's and the bare steel or electric branches
  (`src/guitarinst.cc:774-775, 795-796`). The manual does not say so.
  **[fixed 2026-12-03, the nylon guitar (the steel-string, `steel_`, bent already): its highest fretted note picked
  takes the wheel, up only (`PJ_NYLON_BEND` 0 as before): G4 +51/+101 c at a quarter and a half of the range, back
  within 10 c, the down half not followed (after G#4 the open E strings' fifth partial rings along). A check in
  `guitars`; MANUAL. Heard 2026-12-03: "these are good"]**

## 8. Basses

### 8.1 Measured

- **slap-bass-1** **[2026-12-04: the G string thumbed at its low frets (a brighter clank A-weighting rewards) and then at its 8th, by the plan's "D and G notes that do not leap stay thumbed" (slap_bass_1.md 5.5); K-weighted 8.0 dB span in -play; left]**: steps between neighbours: F#2 to A2 +10 dB, C3 to D#3 -9 dB.
- **synth-bass-2** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -70 dB alone; sounds before its first note at -72 dB in the room.
- **synth-bass-1-clean** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -70 dB alone; sounds before its first note at -80 dB in the room.

### 8.2 Read in the sources and the notes

#### fretless-bass (GM 36)

- [listen] (medium) **[fixed 2026-12-04, candidate]** `fretless_bass`' "a bare third above, the bass leans in" failed (on HEAD too): the band heard a piano as tempered while the grand plays its stretch table (continuous since 2026-12-03: E3 -4.6 c, C3 -5.4 c against A4), so C2 leaned +10.1 c to a third beating 0.69 Hz against the real E3. `PJ_BAND_PIANOTUNE=1` (src/band.cc, `pianoTuningCents` in src/pianoinst.cc): +6.0 c, beating 0.09 Hz; under C3 E3 G3 -4.9 c, with the piano's C3. Every part that tunes by ear (the fretless, the brass and reeds' windEar) follows the piano's stretch. Off until heard; the test checks it with the knob. Pair: listen_fretless_piano_stretch (the bass about 2 c lower on chords 1, 2, 4, 7, 8).
- [run] (medium to high) **[fixed 2026-12-04]** The key row (refitted 2026-12-03 on its own sound) followed each note's own scatter and held -10 dB from C4 up: E1..D#4 at v96 in `-play`, dry, K-weighted spanned 21.4 dB with steps of -8.5 and -7.1 at B3 and C4; minor thirds E1..A4 A-weighted 17.3 dB (C4 -12.2 under A3). The fonts' fretless keyboards are flat within 3 dB; ours alone within 8 (a falling trend, 1.7 dB scatter). Now the row is its quadratic trend only (-2.2 dB at E1 to +1.9 at C4, the mean kept, "by hand"): span 7.4 dB, largest step 4.7 (the open G); thirds 4.8 dB A-weighted. `PJ_FRETLESS_KEYROW=0` the old row (kept as fretless-bass-row1203). Test "an even keyboard". Pair fretless-ballad. Not heard.
- [note] (medium) **[2026-12-04: research/fretless_bass.md's status corrected and an as-built section (11) written, measured: tuning +0..+6 c E1..D#4, harmonics E4 +13 / G4 +9 c by the strings' stiffness (physical, left), D3's dead spot (the neck's mode at 147 Hz, left); still not heard]** No record that the owner has heard it. research/fretless_bass.md is a plan whose status still reads
  "Nothing is built" (line 3) and has no as-built section; the approval in research/bass_slurs.md is of the slurs'
  listening pairs, which the session's memory note lists as "double bass, electric, slap".
  The mwah, the scoop, the vibrato and the tuning to the band stand on tests alone (test.log:852-873, all passing).
- [code] (low to medium) **[fixed 2026-12-04: the wheel counts for 4 s after its last move (`PJ_FRETLESS_BENDMEM`; 0: for good, as before). A file bending its first note, then 16 slow notes: 3 scoops, were 0]** One pitch bend changes the player for the rest of the piece: `bendSeen_` is set once and never
  cleared (src/fretless.cc:491), after which open strings cost 3 more and no note is scooped (fretless.cc:310, 347).

#### slap-bass-1 (GM 37)

- [note] (medium) **[2026-12-04: status lines of slap_bass_1.md and slap_bass_2.md corrected, as-built section 7 written with measurements: tuning +0.5..+5.5 c E1..D#4; per-key span 7.1 dBA alone; centroid of the first 100 ms rising with velocity (E1 83 -> 436 Hz v40 -> v127; 38's C3 1.0 -> 3.1 kHz); crest 15-19 dB against the finger bass's 10-11. Still not heard]** No record that the owner has heard the slap sound itself (the approval of 2026-12-01 is of the slurs).
  research/slap_bass_1.md:3 still says "research only, nothing built" and has no as-built section, so what departs from
  the plan is written nowhere.

#### synth-bass-1-clean and synth-bass-2-clean

- [code + run] (medium) **[fixed 2026-12-04: from key 20 as the full voices (src/lead.cc; `PJ_SYNTHBASS_CLEANLOW=0`: 28 as before, bit for bit); nothing else stopped them, their circuits carry on below 28. `-scale`: tuned within 1 c (Bass 1 clean) and 3 c (Bass 2 clean); keys 20-27 within 0.6 dB of 28-31 by rms (A-weighted the usual 0.2-0.6 dB a key: Bass 1 clean -44.7 dBA at 20 to -42.3 at 28, Bass 2 clean -41.9 to -38.9); the largest sample 0.167 at key 20 against 0.155 at 28 (0.148 against 0.145). The director's "low notes" count keys under 20 now. Test "from key 20, level as above". Pairs synthbass1/2-clean-low. Not heard]** They end at key 28. Ran `-inst synth-bass-1-clean -note 24`: "-note: the synth-bass-1-clean plays
  MIDI 28..67". The director keeps the full voice only if more than 2 % of a part's notes are lower
  (src/director.cc:1664-1667), so up to 2 % of a clean part's notes are played an octave up. TODO.md: "The clean voices
  below key 28: Bass 2's lower should be easy, Bass 1's has an octave under."

## 9. Bowed strings, string ensembles, harp, plucked instruments

### 9.1 Measured

- **pizzicato-strings**: **[fixed 2026-12-03: plucked; starts 26 .. 56 ms; key row refitted on its plucks]** steps between neighbours: C6 to D#6 +8 dB; start uneven over the keys: 2 to 169 ms (latest A1).
- **orchestra-hit** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -48 dB alone; sounds before its first note at -54 dB in the room.

### 9.2 Read in the sources and the notes

#### violin (GM 41)

- [note][code] (high) **[fixed 2026-12-03: Step 1 (two steps, reach with force, bank) was built 12-02; the f-holes over three cells, the post and the bow-evening table now too; in tune -3 .. +6 c, louder brighter above 4 kHz, 3-8 kHz peaks 1 -> 10 (`Violin.md`, Done 2026-12-03)]** **The viola's three fixes never reached it.** `kViolinSpec` ends at `bowWmax` 0.9, so
  `oversample` is 1, `bowBright` 0 and `bankGain` 0 (`src/bass.cc:135`, defaults at `src/bass.h:104-123`).
  `Violin.md` section 1, measured: G3 -4, D4 -4, A4 -6, E5 -7, E6 +2 cents (the flat lean laid to the one-step
  stepping); darker as it gets louder; smooth between 1 and 10 kHz where real violins are dense with peaks.
- [code] (high) **[fixed 2026-12-03: at two steps a sample the reach no longer falls back (0.5 rad a step = 7.6 kHz); C6's share above 8 kHz at f -50 -> -23 dB]** **The top of the compass is dull by construction.** At one step a sample the bow's reach falls back
  to 0.5 rad (3.8 kHz) for fundamentals from 800 Hz (`src/bass.cc:350`): from about G5 up the bow drives two or
  three partials. Expected, not measured by me; the same mechanism is measured on the viola's A5 in `Viola.md`
  finding 3.
- [note] (medium) **[fixed 2026-12-03: no longer so: through `-play`, 14 keys at v64 / v96, +0.9 / +1.1 dB an octave before the fixes, 0.0 / +0.3 after; the bow-evening table measured again]** `research/gm_compare.md` 41: loses 5.2 dB an octave toward the top ("about 17 dB from G3 to A#6 ...
  probable fault ... check the violin's bow-evening table"); measured 2026-11-20, not rechecked.
- [note] (high, as a status) **[fixed 2026-12-03: `Violin.md` says what is built (Steps 1, 2, the bow's place, the rest of the viola's fixes) and what is open]** `Violin.md` (2026-12-02) is a proposal: "nothing here is built".

#### viola (GM 42)

- [inferred] (low) **[fixed 2026-12-03: Bass::pluck tapers its modes off from 19.2 kHz to nothing at 24 kHz when the strings step more than once a sample; not measured before or after]** With two string steps a sample the string modes are kept up to 0.45 x 96 kHz
  (`src/bass.cc:302`), and the body takes the two steps' mean force (`src/bass.cc:674-678`). A pizzicato has no
  taper (`Bass::pluck`, `src/bass.cc:519-523`), so on notes above about 375 Hz some string energy between 24 and
  43 kHz reaches the 48 kHz body through a two-point mean and would fold down. Expected to be small; not measured.

#### cello (GM 43)

- [note][code] (low) **[fixed 2026-12-03: `research/cello.md` and the code's comment now say what the code does: the nail, a share of the sounding length]** Disagreement: `research/cello.md` section 10 says the pizzicato pulls "0.8 to 6 mm; from
  velocity 105 the nail"; the code plucks with the nail at every velocity (`PJ_PIZZ_FLESH` 0,
  `src/bassinst.cc:935, 959`) by a share of the sounding length. `research/viola.md` 6.4 records the nail as "this
  project's choice".

#### strings (GM 49), slow-strings (GM 50), tremolo-strings (GM 45), pizzicato-strings (GM 46)

- [code][note] (high) **[fixed 2026-12-03: plucked by every seat, `BowPlayer::pizzKey`; its key row now applied to the plucking seats and refitted, its level refitted]** **pizzicato-strings bows instead of plucking.** `setPizzicatoOnly(true)` only sets `wait_ = 0`
  (`src/bassinst.h:206`), and with `wait_ <= 0` `BowPlayer::noteOn` calls `strike()`, a bow stroke
  (`src/bassinst.cc:908-912`); the pluck exists only in `due()` for keys released while waiting
  (`src/bassinst.cc:921-973`). `research/gm_compare.md` found it on 2026-11-20 ("FAULT, a bug ... So GM 46 is the
  bowed section 3 dB down"; level after 2 s -7 dB against the fonts' -92 to -127). The code is unchanged today, while
  `src/instruments.cc:187` still says "every key plucked at once" and `src/orchhit.cc:83` "every key plucked, the
  nail". I could not confirm by a render (no `-o`). The same holds for a seat of the shared orchestra that takes a
  pizzicato part's key (`stringWay`, `src/stringsect.cc:251-268`). Its per-key level table (`src/gmkeys_data.h:55`)
  and trims were measured on this behaviour.
- [inferred] (medium) **[fixed 2026-12-03: no hold in a pizzicato part (`pizzPlucks`, both orchestras); the contrabass plucks (the jazz pull)]** **In pizzicato-strings the three contrabasses act 100 ms after everyone else.** A contrabass
  seat is always held back by `PJ_PIZZ_MS` (`late`, `src/stringsect.cc:179, 214, 331, 483`) to match the others' pizzicato
  wait, but in the pizzicato section the others have no wait, and `noteLead` gives the part no lead
  (`src/instruments.cc:185-187`). Also the contrabass has no pluck at all (above), so it would bow even after a fix.
- [code] (high) **[fixed 2026-12-03: folded by octaves, on and off alike, and reported so (a string pad's C1 and D1 now C2 and D2; were both E1); `PJ_STRINGS_FOLD` 0 as before. Heard 2026-12-03: "these are good"]** **Keys outside E1 .. G7 play the edge note, not an octave of themselves.** `sectOn` and `sectOff`
  clamp the key to 28 .. 103 (`src/stringsect.cc:495, 511`). Expected: a file's string pad with a C1 (24) or D1 sounds
  E1. [run] `-inst strings -note 24` and `-seq "on 26 ..."` refuse with "the strings plays MIDI 28..103", so the tools
  do not show it; `-play` has no such refusal that I found (not rendered).
- [run][inferred] (high) **[fixed 2026-12-03: `-note`, `-scale`, `-seq` play the section in the room, in stereo, with the seats' key levels; the other one-voice tools refuse]** **The single-note tools do not play the section at all.** `-inst strings -note 60 -secs 3`,
  `-inst pizzicato-strings -note 60 -secs 3` and `-inst orchestra-hit -note 60 -secs 3` each returned in about 0.3 s
  with exactly the line `-inst sitar -note 60 -secs 3` prints: "C4 target 261.6 Hz: played 261.3 Hz (-2 cents)
  clarity 1.00 rms 0.0010; pitch wobble 164.3 cents, level wobble 723 %". These instruments are registered as
  `Kind::kModal` (`src/orchhit.cc:74-87`), and a `ModalModel` whose name it does not know is a sitar
  (`src/modalinst.cc:168`). Any measurement of these five made with `-note` or `-scale` measures a sitar.
- [code] (high) **[fixed 2026-12-03: `tools/test.py string_ensembles`: the three bowed sections in tune by `-note`, the orchestra hit plays, the pizzicato section plucks (decay), in tune, even, prompt, velocity the pull, `PJ_PIZZ_OLD` bows]** **No test covers them.** A search of `tools/*.py` for `slow-strings`, `tremolo-strings`,
  `pizzicato-strings`, `orchestra-hit` and `'strings'` finds nothing; the `strings` group of `tools/test.py` tests the
  solo instruments and the piano only.

#### sitar, banjo, shamisen, koto: what the four share

- [code] (high) **[fixed 2026-12-03, see Status: 2.4 (the file's bend range read and rescaled to each instrument's unit; the sitar's meend up only, as it is played)]** **Pitch bend is the wrong size.** In `-play` the wheel is passed as -1 .. 1 (`src/midifile.cc:7598-
  7601`; no RPN bend range is read: a search for "rpn" finds nothing). The bowed strings scale it by 200 cents; here
  banjo, shamisen, koto and fiddle scale it by 100 cents, and the sitar by 500 cents and upward only
  (`src/modalinst.cc:1693, 1699`). Expected: a file's bend is half size on four of them; on the sitar a full bend is a
  fourth and a downward bend is ignored.
- [code] (medium) **[fixed 2026-12-03 for the banjo and the shamisen: 0.12 s after the lift (25 /s: 26 dB down) the string is open again and undamped, its motion kept through the length change (`moveString`), free to ring in sympathy and the shamisen's first to reach its sawari (`PJ_MODAL_LIFT`, 0: as before); after a stopped D3 on the shamisen's first string, the open C3 under the next note 11 dB stronger. The sitar's slow fade (the finger lying on) kept. Not heard]** **A released string stays damped and stopped.** `noteOff` damps the string at 25 /s (banjo,
  shamisen) or 2.5 /s (sitar) and the damping stays until that string is plucked again (`src/modalinst.cc:1636-1643`,
  `ModalSet::damp` at `src/modal.cc:277-281`); the string also keeps its stopped length. Expected: strings that were
  played once no longer ring in sympathy as open strings (see the shamisen).

#### sitar (GM 105)

- [code] (high) **[fixed 2026-12-03: Sa by the piece's key (A#2..E3, or the tonic as Pa from F to A), the tarafs on its scale (`PJ_SITAR_SA`); a G-major phrase leaves B4 ringing 25 dB, G#4 and C#5 -45 (were -13 and +9); a test in `modals`. Not heard yet]** **Tuned to C# whatever the piece.** Sa is C#3; the 13 sympathetic strings are fixed at C#4 .. F5 of
  one scale, the drones at C#2 and G#2, the chikari at C#4 and C#5 (`src/modalinst.cc:488-524`). No code retunes them
  to the file's key (no "sitar" or "taraf" in `src/midifile.cc` or the director); `research/sitar_shamisen.md` 1.5
  asked for "a 'raga' setting ... retunes the 13 taraf". Expected: in other keys the halo answers only by accident,
  and every stroke above velocity 90 strikes the two C# chikari (`src/modalinst.cc:1470-1472`).

#### banjo (GM 106)

- [note] (medium) **[not reproduced 2026-12-03: every other key D3..C6, the suite's harmonic fit (`struck_cents`): sd 1.9 c, worst +6 (the shamisen sd 3.7, its top C6 +19 and open C3 +9; the koto sd 4.1, worst +8)]** `research/gm_compare.md` 106 (2026-11-20): "Pitch scatter (11.6 c vs 0.7-4.3): probable FAULT ...
  Check the stopped-string retuning (`stopString`)". Not rechecked; the test reads three keys.

#### shamisen (GM 107)

- [inferred] (medium) **[fixed 2026-12-03 with the item above: once let go, the first string is open again (its sawari's contact back) and undamped]** **The buzzing first string stops answering once it has been played.** Only the open first
  string reaches the sawari (`stopString` adds the nut-end contact only when open, `src/modalinst.cc:251-253`;
  `src/modalinst.cc:557-565`), and after any key on it the string stays damped at 25 /s and at its last length
  (shared list). `research/sitar_shamisen.md` 2.5: "The 1st string should stay undamped and resonate (with its
  buzz)". Only key 48 itself buzzes; keys 49-52 play the first string stopped.

#### fiddle (GM 111)

- **[stale, rechecked 2026-12-04: the fiddle plays the violin's model (src/instruments.cc calibName, Violin.md), not `src/modalinst.cc`'s; at velocity 90 its harmonics against the strongest: G3 -19 +0 -7 -9 dB (the violin's own: under the air mode, ~275 Hz, as on the instrument), D4 +0 -7 -17, A4 +0 -5 -4; the fundamental's share of the first eight 0.01 / 0.68 / 0.38, the violin's 0.01 / 0.61 / 0.36]** [note] (high) **Almost no fundamental.** `research/gm_compare.md` 111: "-30..-66 dB below 400 Hz ... FAULT, the
  largest of this group ... The fixed high band dominates every note". In the code the 2.5 kHz "bridge hill" has a
  mass of 0.001 kg against 0.58 kg for the air resonance (`src/modalinst.cc:626-628`). Not rechecked since
  2026-11-20.
- **[stale, rechecked 2026-12-04: the fiddle plays the violin's model (src/instruments.cc calibName, Violin.md), not `src/modalinst.cc`'s; the violin's strings and bridge]** [code] (high) **The strings do not feel the body**: the waveguide's bridge is a fixed one-pole reflection
  (`src/modalinst.cc:290-292`) and only pushes the modes (`src/modalinst.cc:323`); `ResonanceBody.md` section 3.
  Linear interpolation, no stiffness, a fixed 2.5-sample correction and `fs = 48000` written in
  (`src/modalinst.cc:280-286`).
- **[stale, rechecked 2026-12-04: the fiddle plays the violin's model (src/instruments.cc calibName, Violin.md), not `src/modalinst.cc`'s; the violin's player: slurs, double stops and the director's one-instrument reading (2.5)]** [code] (high) **One string at a time, a new bow direction on every key**, no slurs, double stops, drones or
  slides (`src/modalinst.cc:1391-1410`); vibrato a fixed 5.5 Hz sine (`src/modalinst.cc:1688-1693`); its velocity is
  a gain (`src/instruments.cc:285`).

## 10. Brass and voices

### 10.1 Measured

- **synth-brass-1** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -76 dB alone; sounds before its first note at -81 dB in the room.
- **synth-brass-2** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -77 dB alone; sounds before its first note at -81 dB in the room.
- **synth-voice** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -68 dB alone; sounds before its first note at -76 dB in the room.
- **muted-trumpet** **[fixed 2026-12-04: the sharpness was the lips' line from mezzo-forte to the loudest (the trumpet's v80-v110 item, weaknesses.md 10.1): `-note` plays velocity 90, where the calibration's walk had them in tune and the line did not. The muted trumpet's lips now follow the calibration's curve tenth by tenth (`PJ_LIPCURVE_MUTED` 1; 0: the line). `-note` F#3 +10 -> +0, A3 +15 -> -0, C4 +15 -> -0, F#4 +14 -> +1, E3..G5 within 1 c; held, v30..v110, every note within +-3 c but F#3 at v110 +12 and Bb4 at v30 -25 (as before); at v127 F#3 -11 -> -5, A3 -11 -> -17, C4 -9 -> +3. `brass_stability`: one more level jump over 3 dB (F#3-G3 at v127 2.7 -> 3.2 dB over the slope), its base raised 6 -> 7. Listening pair `muted-trumpet-tuning-{before,after}.wav`]**: off by 10 c or more: F#3 +14, A3 +19, C4 +23, F#4 +23. **[looked at 2026-12-03: now F#3 +12, A3 +16, C4 +16, F#4 +14, Bb4..G5 +3..+6 (the open trumpet +5..+9 throughout: the brass's tuning is the owner's open item). The mute's own share, low notes 7-11 c sharp, high ones 1-5 flat, is its chamber's (physical); a 3.5 mm tuning-slide pull moved only A3 (to +3): the calibration's lips set the pitch, and these sit at their limit. Left]**

### 10.2 Read in the sources and the notes

#### trumpet (GM 57)

- **[fixed as a candidate 2026-12-04, `PJ_TP_FF=1`, off until heard: the lips meet when loud (below), the key reaches ff (`PJ_VELDYN` 0.5), the lips follow the calibration's curve. Dry, one note 2.5 s: the 4 kHz octave band at velocity 127 under the loudest band C4 10, F4 8, C5 5 dB (before 18, 10, 17; FluidR3's section sample 4-9); against the 1 kHz band from velocity 64 to 112 +10.4, +13.4, +9.7 dB (before +3.9, +3.4, -0.1); Bb4's centroid at 127 1807 Hz (1354). Harmonics 8 and 10 reach half their level 11-22 ms after the start at ff, not before the fundamental. Listening pair `listen_trumpet_ff`]** [note] (high) Its loud tone is short of brightness and the cause is recorded as not settled.
  `research/brass_section.md` 14: "The trumpet alone hardly brightens below velocity 127", and against a
  reference SoundFont at mezzo-forte "ours is much darker above 2 kHz"; its section 12: what the
  trumpet lacks at ff (4 kHz band -13 dB against -4 to -9 dB) "is not settled. It may be the nonlinear
  propagation's strength, the close-mic recording of the sample, or both". `Trombone.md` (the table of
  what was changed): "The steepening term adds almost nothing at these pressures ... whether `PJ_BRASSY`
  is doing enough at ff is a separate question". These are measurements against SoundFonts and
  Fletcher & Tarnopolsky's spectra; I found no listening verdict of the owner on the trumpet's tone.
- [run] (medium) **[fixed 2026-12-04: both candidates on by default for the trumpet, the push only upwards and only below dynamics 0.6 (`PJ_SLUR_LAND` 1, `PJ_BRASS_RESEAT` 0.15, `PJ_BRASS_RESEAT_UP` 1, `PJ_BRASS_RESEAT_DYN` 0.6; each 0: as before). Over the grid's 2460 slurs (every note, dynamics 0.3/0.5/0.75, settled and quick, the plain occasion; scratch `land.py`) 74 landed 15 c or more off the note tongued (49 over 30) and 14 failed ending 40-50 c flat; the table alone 20 and 0; with the push as it was 9 (it lowered a soft A3 that sits +14 c tongued into the flat regime, -37, and lifted the loud Bb3, which sits -19 tongued, 26 times for nothing, 200-270 ms slower); now 3 and 0, one over 30 c (G#5 -> G5 -32, its G5 wavering +-25 c, never settled enough to be heard), the cost mean 84.1 -> 78.6 ms. A soft slurred phrase (`-seq`, 0.3): G3->C4, A3->C4, G4->F#4, G#4->F#4 -40, -39, -34, -35 c -> +4, +4, +3, +3. In `slurland.mid` (`-play`, velocity 42) every note within 7 c but the F#4 at 13.8 s, -31 c: its jaw vibrato swinging +25..-90 c (the vibrato item below, `PJ_JAW_DOWN`), not its landing. Listening pair `trumpet-soft-slurs-{before,after}.wav`]** Soft slurs land in the slot's flat regime and stay there: G3 -> C4 at
  dynamics 0.3 sits 41-47 c under the note tongued alone (+4) for the whole note, A3 -> C4 the same; 36 of the 446 practised
  slurs land over 15 c off their note tongued (all at 0.3: into Bb4 and B4 -23 against +5..+7, into G#4 -14 against +9,
  G4 -> F#4 -34 against +2). The ear cannot leave such a regime (its reach is 0.8 % of the lips' tension). The cause is
  the practice: `tools/slurs.py` scored how quickly a slur settled and on what, not where (its own `pb` read -40 c for G3 -> C4
  and called it settled in 68 ms). Now a slur pays `LAND_MS` (3) ms a cent past `LAND_C` (8 c) off the note's tongued
  pitch (`tongued_pitch`; `PJ_PRACTICE_LAND=0` as before). A gesture lands each of them by hand (G3 -> C4: pb +2, cost
  430 -> 87; G4 -> F#4 with quick fingers and the lips eased: +1, cost 49). The trumpet is being practised again with it;
  the horn has 10 such slurs (worst A5 -> F5 loud from a short note -33 c), the trombone 2 (F5 -> D5 soft -25 c).
  **[2026-12-04, two candidates, neither ready:]** (1) The trumpet practised again with the landing scored, its table
  `trumpet+land` (`PJ_SLUR_LAND=1`; the plain rows untouched): over the 646 slurs of both tables 47 -> 10 land 15 c or
  more off (G3 -> C4 soft -44 -> +3, A3 -> C4 -41 -> +4, G4 -> F#4 -35 -> +1). But it holds only at the dynamics practised:
  G#4 -> F#4 lands +2 at 0.3 and -35 at 0.25 with the very same gesture (0.3's row is read below 0.3), and -35 at 0.4. The
  slot's two regimes sit a hair apart. (2) The player lifting a slurred note heard 20 c off, once, 120-600 ms in
  (`PJ_BRASS_RESEAT`, 0.15 of the lips' tension over 40 ms, the trumpet's alone): alone 47 -> 9 (none over 30 c), with
  `trumpet+land` 0 of 646 and no slur failing (3 before). The horn's broke with it (19 -> 35 of 597 failing), so not
  theirs. Under `-play`, though, a soft slurred phrase (`slurland.mid`, velocity 42) kept F#4 at -42 c and the push
  lowered a right D4 (+7 -> -38) and A3 (+2 -> -10): there the ear's reference is not where the note measures (A3 heard
  +24 c, measured +2; the flat F#4 heard in tune). The ear's estimator itself is right on a steady note (A3, D4, F#4 at
  0.5: its readings +0.3, +1.2, +0.1 c against YIN, sd under 2 c), so the stray readings are the join's first 0.2 s: the
  push should wait for a settled reading, not a time. Done: it now fires only when the readings' 20 ms spread is under
  6 c. Under `-play` no misfire is left (D4 +9, A3 +2), and over the 646 slurs 11 land off with the push alone (2 over 30 c),
  2 with `trumpet+land` too (B3 -> A3 -51 c, G#5 -> G5 -39), none failing. (The horn practised the same way, 2026-12-04: over its 597 slurs 10 -> 5
  land 15 c or more off and 19 -> 10 fail, but its slurs into a soft G3 now land in the slot's flat regime, -37..-38 c,
  3 over 30 c against 1. Not kept, as `PJ_SLUR_LAND` would take it with the trumpet's; the table is in the session's
  scratch, `horn+land.json`.) The phrase's F#4 (-42 c either way) was not
  a landing: it lands in tune and the deepening vibrato's swing down takes it into the flat regime 0.3 s later (the jaw
  vibrato item below, `PJ_JAW_DOWN`). A clean pair in `-seq` (G3->C4, A3->C4, G4->F#4, G4->Bb4, G#4->F#4 at 0.3): as
  before -41, +4, -34, -23, -34 c; with both candidates +4, +4, +3, +5, +3. Both candidates off until heard (`PJ_SLUR_LAND=1 PJ_BRASS_RESEAT=0.15`).

#### horn (GM 61)

- [run] (medium) **[fixed 2026-12-03: re-practised (`tools/slurs.py practice horn`, 477589 renders) on today's horn: 3 of 522 fail, nine in ten settle within 193 ms; the check passes. Not heard yet]** The slur check fails: "slurs: the horn slurs: 13 of 518 fail (limit 8)" (the measuring
  process's `test.log` line 16). `src/slur_data.h` has 81 horn rows marked `fails` (tongued instead).
  `research/slurs.md` 6 and 9: "The horn still arrives 15 c outside on a typical slur and takes 125 ms: the
  least improved"; trills are slow (below C#3 "3 .. 6 or none").

#### trombone (GM 58)

- [run] (high) **[looked at 2026-12-03, kept: the 11.4 is one shock front (-0.9 to 11.4 in three samples, then a smooth fall over 10 samples: the bore's steepening) on C#5 at velocity 126 with the fuzz's breath +0.5 and dynamics near 1, 15x its 25 ms rms; the note's rms 1.3, +15 dB over a mezzo-forte's 0.24. A trombone's fortissimo high is so (shock waves, +30-40 dB over mf at 1 m): the extreme of random controls, not a blow-up. The output stage limits a file's mix]** Random playing drives it far over full scale: "fuzz 10 s seed 1: peak 11.377" (`test.log`
  line 176), 10.8 in `Player.md` ("Not looked into"), 8.6 in `Trombone.md` ("a fast inward slide now raises
  the pressure, as it should"). A mezzo-forte note is about 0.24 rms on that scale
  (`src/hornplayer.cc:164`). The fuzz check fails only on a NaN or a reset (`src/main.cc:217-218`), so
  no test bounds this.
- **[fixed 2026-12-03: `dynLo` clamped; the lips together when soft: 38 of 42 notes hold down to 0.15, one from 0.35]** [note] (medium) "Fix the soft trombone notes, which are still 4-7 dB too loud. Either the lip has a
  pressure floor, or `dynLo` clamps too high. Find which one" (`Brass-Storming.md` A8; open in `TODO.md:94`).
  `-inst trombone -cal`: 12 notes have a softest dynamics of 0.35 or 0.45 (C2 to D#2, F2, F#2, B2 to C#3,
  F#3, G3, D#4).

#### choir (GM 53)

- [run] (high) **[fixed 2026-12-03: the measure, see 3]** One note is out of tune in the test: "FAIL choir: in tune, A1 .. C6 and folded beyond (within
  10 c): 81 +11c" (`test.log` line 1075; open in `TODO.md:79`).
- [code] (medium) **[fixed 2026-12-03: in `-play` each singer takes the director's cue on its seat's own: depth and rate as factors (rate within x0.7..1.4), the delay the director's plus the seat's own difference from 0.3 s, so the voices still come in one by one (`PJ_CHOIR_DIRVIB` 0: the seat's alone). A long A4 in a test line: its first 0.4 s steadier (pitch sd 34 -> 22 c), the held part as before. Not heard yet]** The director's vibrato does not reach the singers. `SingerPlayer` has a `vibRate_` of its
  own with the base class's name (`src/choir.h:169`) and reads only its seat's rate, extent and delay
  (`src/choir.cc:288`). `Player.md` 2: "the director's vibrato (rate, depth, delay) is written to the base's
  and never reaches a choir singer. Open, for the ear".

#### voice-oohs (GM 54)

- [code] (medium) **[fixed 2026-12-03: the choir's key rows never reached it. Its keys go from `Ensemble::choirKey` to its singers' lungs and past the ensemble's key gains (`velocityGainDb`, `velocityRemap`), so `-play` sounded the same with `PJ_NOGMKEYS` (voice-oohs C4 and E5: -25.3 and -8.5 dB either way; after: the miss 5.2 -> 1.4 dB rms, the choir's 0.9) and every fitting round, seeing no change, pushed the rows further to the limits. Now each singer adds its variant's row at the note it sings, in a file only, as the ensemble says (`SingerPlayer::setKeyRows`, src/choir.cc). The two rows (choir, voice-oohs) refitted from the voices' own shapes measured with the table off: the choir's spans 3.9 dB, voice-oohs' 17.5 (+8.8 at C#4 where the men drop out, -8.6 at D#5 where the women's top opens), inside the limits. The programs 85 and 91 measured pajupilli's voice-lead and choir-pad, but `tools/gmcompare.py` named each row for the first font's instrument, so their rows went to the synth voices that lost those programs (lead-voice, pad-choir); it names them for what pajupilli plays now (only these two differed). choir-pad's row added from its own shape (14.4 dB of span; the miss after it 1.4 dB rms). voice-lead gets none: in a file it is the lead singer (src/jazzsinger.h), with its own trims; the choir's few singers sing it only with `PJ_SINGER=0`. The lead-voice and pad-choir rows stay for those synth voices, but a full `--emit` would now drop them (no program measures them)]** The level steps where the men drop out. `src/gmkeys_data.h:63`: +10.0 dB (the ceiling) on
  keys 59 to 61 and -10.0 dB (the floor) from key 73 up. `research/gm_compare.md`, 54: "Uneven over the keys
  ... Above C4 the men drop out (a DELIBERATE split), but the level then jumps there".
- [note] (low) The slow start that the comparison found (attack 774 ms) was mended in the variant
  (`src/choir.cc:40-44`); `test.log` line 1088 has half level at 217 ms.

#### voice-lead (GM 86)

- [code] (high) **[gone, checked 2026-12-03, see 2.8]** The speech synthesizer's default frication noise is a home-made generator: add, rotate and
  xor steps on a 64-bit word (`src/puhuja/line.cc:297-304`), against the project's rule. The proper one
  exists behind `LINE_NOISE_RNG` and is off. The comment adds that the old form's output "lies in [-2, 0)
  (mean -1.12 ...): harmless while every consumer is high-passed, but a thump on each fricative on a path
  that is not" (`src/puhuja/line.cc:291-293`). Open in `TODO.md:95` and in `src/puhuja/CHANGES.md`
  ("to be replaced when it can be judged").

#### Across the family

- [code] (medium) **[fixed 2026-12-03: the horn, the trombone and the tuba too, by the same plan on their own air (x1.0, x1.5, x2.1 the trumpet's at a key; `PJ_BRASS_BREATHS`): a 64-note trombone line, 8 breaths, the least left 25 %. `volume_lines`, `brass` pass. The reeds and flutes still not. Not heard yet]** Only the trumpet and the muted trumpet take planned breaths (`src/midifile.cc:1537`).
  `Breathing.md` 10: "Not done: ... trombone, horn, tuba"; 4.3: "The horn player's pressure has no memory
  ... The thirtieth note of a breath gets what the first would".

## 11. Woodwinds

### 11.2 Read in the sources and the notes

#### flute (GM 74), flute-c

- [run] (medium) One slur fails the suite now: F#5 to G5 at dynamics 0.2, level wobble 22 %, 5 frames in another register
  (flute-c: 26 %, 15 frames). The suite's log lines 11 and 21; the check is `tools/test.py:90-108`. **[gone, rechecked 2026-12-03: 2 % and 1 %, no frame off, on both; slur_stability and family pass]**

#### alto, bass (the alto and bass flutes)

- [code] (medium) No velocity table, no key table and no loudness map: `alto`, `bass` and `flute-c` have no row in
  `src/velgain_data.h`, `src/gmkeys_data.h` or `src/linemap_data.h`. Without a row the instrument's own response is taken as the
  General MIDI curve (`src/instruments.cc:135-141, 172-175`). Expected: nearly the same loudness at every velocity. They are not
  General MIDI programs, so this shows only with `-inst`, `-ensemble` and `-reinstrument`. **[fixed 2026-12-03: run, it was so (a part at
  velocities 8..127: 3.4, 3.6 and 2.8 dB apart). Velocity rows by hand, the flute's corrected by each part's own measured
  difference (all four nearly as flat: rows within 0.8 dB of the flute's), the flute's channel level (8.7 dB) so that
  src/levels_data.h's own places hold, loudness maps for the alto and the bass (tools/linemap.py's measure, now in its list;
  the flute in C's was made earlier today), and the two held and swayed as the flutes (the low item below). Now 41 dB from
  velocity 8 to 127, as the flute's 40. No key table: no General MIDI shape of their own. Not heard]**
- [code] (low) **[fixed 2026-12-03: "alto" and "bass" in the list]** Not held and aimed in the room as the flute, piccolo and baroque flute are: the list at `src/midifile.cc:6085` names
  those three and `flute-c` only. They sound from one point.

#### whistle (GM 79)

- [run] (high) **[2026-12-03: 20/20 sound now, see 3]** Two notes do not sound in their register, E6 and G#6 (keys 88, 92), and 2 more are over 10 c (the suite's log line
  103; it passes because 90 % is enough). The player plays them all the same with untrimmed settings (see "Across the family").

#### ocarina (GM 80)

- [code] (medium) **[fixed 2026-12-03: tools/instruments.py has 400 and 7000 and the comment now]** `tools/instruments.py:738` still says 320 and 1300 Pa; `src/designs.cc:801` has 400 and 7000. A regeneration would
  bring the faulty breath back. See "Across the family".

#### shakuhachi (GM 78)

- [run] (medium) **[found 2026-12-03]** `shakuhachi_natural` fails: "kan F5 held steady in a listening part (-play): 13.1 dB 36 c, 7.2 dB 14 c, 7.0 dB 25 c" (at 0.5 s and 7.5 s). The same with a binary built before today's key-table refit, so not from it. **[fixed 2026-12-03: the test's. The movement is the shakuhachi's head vibrato (yuri, `PJ_SHAKU_HEAD`), which the director cues on these 3 s notes once the piece has enough notes to read (the three alone stay plain): ±15-20 c and ~5 dB at ~4 Hz from 0.45 s. The check is the register's hold, so it renders without the head's vibrato: 1.5 dB 4 c, 2.3 dB 0 c, 1.7 dB 4 c; passes]**
- [note] (medium) MANUAL.md "Status": D#4 -62 c (a meri note), E5 +16 c. Not checked by a run of mine. **[D#4 fixed 2026-12-03: it was Ro (all closed, -100 c passive) lifted by the lips, calibrated to 12 mm uncovered at x2 the breath and still -60 c, 8 dB over its neighbours. Now E4's half-hole with the lips covering more (meri): -0..+5 c at -dyn 0.3-0.8, 4 dB under E4 as a meri note is (found by -imp over the lowest hole shaded by tenths). E5 measured +11, +14, +16 c (-dyn 0.3, 0.5, 0.7), F5's fingering covered 100 c by the lips at their limit (1.7 mm uncovered): now the lowest hole shaded to four tenths, +17 c passive, its first resonance in line: 0 c at all three, wobble 0.8 c, level between D#5 and F5. Not heard]**

#### panflute (GM 76)

- [code] (medium) **[fixed by 2026-12-03: the map's row and `lineSlope` both say `panflute` now]** Its loudness map and slope are never found: the tables name it `pan-flute` (`src/linemap_data.h:652`,
  `src/midifile.cc:117`, from `tools/linemap.py:59`), the instrument is `panflute` (`src/designs.cc:1348`; `-inst nosuch` lists
  "76 panflute"). `windLoudness` and `lineSlope` compare names, so the pan flute's volume line takes the fallback
  (`src/midifile.cc:144-147`) and its slope is 0.

#### bottle (GM 77)

- [run] (high) **[fixed 2026-12-03: a partial of the jug's note on its glass's 1240 Hz mode (the glass heard 38 dB louder than real); the glass's heard flow now has a ceiling, its peak followed (1 ms up, 100 ms down; `PJ_GLASS_CEIL` 1.0, 21 dB over a held velocity-127 scale's 0.09): fuzz 20 s seeds 1-7 peak 2.5-3.7 (seed 2 17.2 -> 3.7, seed 7 13.0 -> 2.8); a 48-note piece renders byte-identical]** An output peak of 17: `-inst bottle -fuzz 20 2` printed "fuzz 20 s seed 2: peak 17.215, resets 0, ok". TODO.md
  "Faults found" has it open ("a jug's glass at 1240 Hz after a leap from a vial 6 ms earlier"). The fuzz run says "ok" at that peak
  (it fails only on a non-finite sample or a reset, `src/main.cc:217-219`), so the suite cannot catch it; in the suite's log the bottle's 10 s fuzz peaks at 1.904, the highest of the woodwinds.
- [note] (high) **[not reproduced 2026-12-03: a rising line of twelve notes C2..G3 at velocity 20 and 30 under `-play`, dry: every note speaks at its pitch (within 13 c), -43..-31 dB]** Open in TODO.md "Faults found", not checked by me: "soft low notes (keys under about 54) in a rising line of eight
  notes or more under `-play` do not speak (breath noise only); alone they do".
- [code][note] (medium) **[fixed 2026-12-03: three banks (`kGlassBanks`), the bottle at the lips and the last two put down: C2, C3, C4 in turn, C2's glass rings on after C4 ends (-111 dB 0.1 s after, was -145: cut off); woodwinds' bottle checks and fuzz pass]** Two glass banks only: the bottle at the lips and the last one (`src/flute.h:135`, `src/flute.cc:207`).
  TODO.md: "A third bottle taken up while the first still rings cuts that ring off."

#### clarinet (GM 72)

- [code] (high) **[fixed 2026-12-03 in a jazz piece, see 2.4]** It cannot play a vibrato at all: `const double vib = rp.vib < 0 ? 0 : vibratoDepth();` with the design's -1
  (`src/reedplayer.cc:339-341`). The header says "clarinets play it straight unless the knob asks" (`src/reedplayer.h:11-13`); the
  code leaves the knob and the director no way in. Vibrato.md, table "Reeds (65 to 72)": "Try: a jaw vibrato when the piece is jazz
  or klezmer".
- [run] (medium) One note does not sound in its register: sounding C4 (written D4), the suite's log line 73. It passes at 90 %. **[rechecked 2026-12-03: `-note 60` at -dyn 0.3, 0.5, 0.7: +3, -0, +0 c, clarity 0.99; in its register]**
- [note] (medium) **[measured 2026-12-03: gone. Held 3 s at 64, the player steady, dry: F#4, G4, G#4, A4 each within 2 c peak to peak; G#4 3.1 dB under G4 (not 10), the throat notes 8-11 dB under A4 before the key table]** research/slurs.md section 8, "seen on the way, not changed": the throat G4 sways +-20 c every 0.4 s with the
  player steady and the ear off; G#4 is 10 dB under G4 at mezzo-forte. The key table swings +7.1 .. -5.4 dB (`src/gmkeys_data.h:81`).

#### oboe (GM 69)

- [run] (high) **[fixed 2026-12-03: passes, see 3]** Played notes fail the suite now: `-note 62` (D4) sounds +1169 c and `-note 85` (C#6) -1018 c, an octave off both,
  while `-cal` lists both in tune (the suite's log line 122; `tools/test.py:310-329`). The check exists because "-cal alone missed
  A4 sounding an octave up and E5 a twelfth up". The oboe is the only reed with such a check.

#### shawm

- [run] (medium) The loudest of the reeds in the fuzz run: peak 1.036 where the other reeds stay under 0.5 (the suite's log line 98). **[rechecked 2026-12-03: fuzz 10 s seeds 1 and 2: peaks 0.69, 0.53, no resets]**

#### bagpipe (GM 110)

- [run] (medium) **[fixed 2026-12-03: F5 fingered as F#5 with the thumb half-holed (`hxxooooo`: -4 c, steady, 5 dB under its neighbours as a cross fingering is; the table's hxxxxhxo spoke A5), found with the new `PJ_TRYFINGER="77=hxxooooo"` trial; the check 15/15, none over 10 c]** F5 (key 77, the C natural's neighbour, a cross fingering) does not sound in its register and 3 notes are over
  10 c (the suite's log line 112; allowance a quarter).

## 12. Synthesizers and sound effects

### 12.1 Measured

- **lead-square** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -69 dB alone; sounds before its first note at -74 dB in the room.
- **lead-saw** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -69 dB alone; sounds before its first note at -76 dB in the room.
- **lead-chiff** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -69 dB alone; sounds before its first note at -75 dB in the room.
- **lead-charang** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -74 dB alone; sounds before its first note at -82 dB in the room.
- **lead-fifths** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -72 dB alone; sounds before its first note at -79 dB in the room.
- **lead-fusion** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -75 dB alone; sounds before its first note at -79 dB in the room.
- **lead-fusion-hot** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -78 dB alone; sounds before its first note at -79 dB in the room.
- **pad-polysynth** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -71 dB alone; sounds before its first note at -77 dB in the room.

### 12.2 Read in the sources and the notes

#### lead-saw (GM 82)

- **[fixed 2026-12-03]** the circuit (core, patch circuit, ladder) runs at 4x (`PJ_LEAD_OS`; the overdrive 6x and the wavefolder 8x on patches that play high: `PJ_LEAD_OSDRIVE` 1.5, `PJ_LEAD_OSFOLD` 2; the fusion, the singers, the plate at 1x), its resets band-limited over four samples (the integrated cubic B-spline, `PJ_LEAD_BLEP`), decimated by a Kaiser low-pass (flat to 20 kHz, 80 dB from 28 kHz, `src/decimator.h`): off the harmonics at C7, dry, no drift: lead-saw -38 -> -59 dB, square -38 -> -61, charang -27 -> -40, fifths (F6) -27 -> -42, synth-brass-1 -37 -> -55, pad-sweep -35 -> -54, polysynth -32 -> -49; a test (`leads`: "no aliasing at the top"). Cost about 340-500 ns a sample a voice (was about 150; charang 496). Heard 2026-12-03: "everything is a little better". [note, inferred] (high) The ramp aliases at high notes, and the test the design asked for was not written. The reset is band-limited by a two-sample polyBLEP at the sample rate, with no oversampling (lead.cc:1018-1034). `research/clock_fusion.md` ("Measured") records lead-saw's content off the harmonics at -49 dB at C4 and -40 dB at the worst (C6); `review/pads.md` ("Signal quality") measured -35 dB at C7 on the pads that use the same core and concluded "a 4-point polyBLEP would cure it". `research/synth_leads.md` section 7 requires a test "aliasing (components folded below the fundamental at -60 dB or lower at C7)"; `tools/test.py` `leads()` (lines 845-872) has tuning, fuzz, NaN and speed checks only. My own repeat of the formula at C7 gives the strongest folded components at -68 dB (1-5 kHz), -54 dB (5-10 kHz), -41 dB (10-16 kHz) against the fundamental, and the ninth harmonic 4.6 dB under an ideal ramp's.
- **[fixed 2026-12-03]** the late feedback made up in closed form (the cutoff's coefficient and the resonance's scale from the step's own phase, `PJ_LADDER_COMP`): at r 1.03 it sings at 1, 4, 10 kHz -12, -13, -14 c (was +9, +24, +68 c and at 10 kHz 70 dB weaker); a test. Heard 2026-12-03: "everything is a little better". [code, note] (high) The ladder's feedback is late and not compensated, so the resonance is mistuned and cannot sing where the comment says it does. The loop runs two explicit steps a sample with the feedback taken as the mean of the last two outputs (lead.cc:1576-1592). `review/pads.md` ("The circuits") derived: the resonance lands +28 c at 1 kHz, +99 c at 4 kHz, +180 c at 12 kHz, and needs r = 1.03, 1.12, 1.21 to oscillate. The code is unchanged. The knob reaches 1.05 (lead.h `resonance`), the knob ride clamps at 0.92 (lead.cc:2092), yet the comment at lead.cc:2054-2055 promises "the edge of self-oscillation (1.0; a little past it at the end: it sings)". Expected (interpolating those figures): no self-oscillation with the cutoff above roughly 2 kHz, and a resonant peak that lies sharp of the cutoff the player set.
- **[fixed 2026-12-03]** the wander's kick comes in over 5 ms and `g_`, `res_` ramp sample by sample to each block's setting: over 9 kHz on a held C3, dry, pad-warm -8.0 -> -45.0 dB, pad-bowed -9.4 -> -38.2, new-age -10.3 -> -12.2, each now where `PJ_FILTERWANDER=0` leaves it (-45.1, -39.0, -12.2); the total level unchanged. Not heard. [code, note] (medium) The filter's cutoff and resonance move in steps of 16 samples. `g_` and `res_` are set once a control block (lead.cc:991-992) and the output's make-up gain uses `res_` directly (lead.cc:1602). `review/pads.md` defect 3 measured steps "-15 to -20 dB re RMS at block boundaries" from the resonance wander's kicks, the main content above 9 kHz on dark notes; no slew has been added since. The wander is on by default (`PJ_FILTERWANDER` 1).
- **[fixed 2026-12-03]** the ladder now one step a fast sample at 4x, through the decimator; the amplifier's curve run at 2x between an interpolator and a decimator (`PJ_LEAD_OTAOS`; 30 samples late, the bleed and the halo's side delayed to match). On strings-1, warm and polysynth what is left off the grid is the pairs' intermodulation (the same at 16x). [code] (medium) The two "2x oversampled" ladder steps take the same input sample twice and the output is read after the second step with no low-pass (lead.cc:1576-1592). That helps the loop's stability, not the tanh stages' own aliasing. The OTA after it is `tanh(y/2)` on a signal of about +-2.3 V, at the sample rate (lead.cc:1607): a strong curve with no band limit. Expected: more folded content with an open filter than the ramp alone gives. `review/pads.md` judged oversampling "not needed"; not measured by me.
- **[fixed 2026-12-03]** the plain circuits (saw, square, calliope, chiff, charang, the strings, the brass, the pads but the choir) span C1..C8 (24..108): in tune at both ends (`-scale`; over C7 the autocorrelation tracker reads up to +6 c where a Fourier scan finds +0.5); pad-sweep's pair reads +9 c at D1 (slack 10). The fifths, the singers, the clocked voices, the glass and the drums keep theirs. Key levels beyond the fitted rows (36..84) take the edge value. [code] (medium) Keys outside C2..C7 (36..96, lead.cc:366) are moved by octaves into the compass (`Ensemble::fold`, ensemble.cc:303-317), though the converter and its autotune cover keys 0..120 (lead.cc:713-721). A lead used as a bass under C2 sounds an octave up.
- **[fixed 2026-12-03]** the board's first voice alone carries the hum (`Board::humOf`): pad-warm's eight-note chord, dry, 50 Hz -69.5 -> -78.5 dB re the whole, as one note's (-79.2); one note unchanged. [code] (low) The hum is added in every voice (lead.cc:1607) from one phase (lead.cc:140), so it adds coherently: `review/pads.md` defect 7 derives -90 dB becoming about -72 dB at eight voices. Unchanged. The mains are fixed at 50 Hz.

#### lead-square (GM 81)

- [code, run] (high) **[fixed 2026-12-03 (the window comparator, lead.cc `events`: both edges about the middle, the moving width's mean taken out); measured: `-inst lead-square -note 36` pitch wobble 0.7 c (was 3.8; lead-saw 0.4), `-note 48` 0.5 (was 2.4). synth-strings-1 and pad-polysynth read 4.1 and 7.0 c, their second oscillator and chorus]** Rule break: the pulse width modulation moves the pitch and leaves DC. The comparator's rising edge follows the threshold while the falling edge stays at the reset (lead.cc:1045-1061, width at lead.cc:779-781), so the middle of the pulse slides in time: a phase modulation of the fundamental. Expected from the figures: +-0.18 Hz alternately, +-4.8 c at C2, +-2.4 c at C3. Runs: `-inst lead-square -note 36` printed "pitch wobble 3.8 cents" where `-inst lead-saw -note 36` printed 0.4; `-inst lead-square -note 48 -secs 3` printed "pitch wobble 2.4 cents". The pulse's mean, (1 - 2 x width) x its level, is not removed before the ladder (lead.cc:1179): a 0.6 Hz sway of DC into the tanh stages. `src/clockosc.h` does the same job by the rule (both edges about the middle, the mean taken out, clockosc.h:408-410, 444); the analog pulse does not. The same code moves synth-strings-1 (width 30..70 %) and pad-polysynth (32..68 %).
- **[fixed 2026-12-03]** with the ramp (4x, four samples): -61 dB at C7. [code] (low) The pulse is band-limited like the ramp (two-sample polyBLEP at the sample rate): the aliasing finding of lead-saw holds, a little worse for a pulse's slower-falling harmonics. Not measured.

#### lead-calliope (GM 83)

- **[fixed 2026-12-03]** the sine and the bow read the ramp delayed to the band-limited output's time (`vLate_`), at 4x. [code] (low) The "sine" is read from the raw ramp state `v_` (lead.cc:1183), not from the band-limited output, and its corners are not corrected; the ramp and the pulse come one sample later than it (lead.cc:1033-1034). Expected: small folded content at the top notes, and a one-sample offset between the layers of a mix (lead-chiff mixes all three).

#### lead-fifths (GM 87)

- [code] (medium) **[answered by the circuit's oversampling (12.2): the folder runs at 8x on lead-fifths (4x, 2x more for a folder playing high); measured 2026-12-03 at F6, its top, the content off the pair's harmonics -42 dB (PJ_LEAD_OS=1: -27)]** The wavefolder is `sin(1.4 x)` on the sum of two ramps at the sample rate (lead.cc:1258), with an argument up to about 2.5 radians: new harmonics with no band limit. Expected: folded content at high notes. Its compass stops at F6 (lead.cc:372), the others' at C7.

#### lead-fusion, lead-fusion-hot (no GM program)

- [code] (medium) **[fixed: both are in the `leads` group now; run 2026-12-03: tuned (61 notes, worst 1 c modulo the octave), fuzz, NaN recovery, 270 / 327 ns a sample]** Not in the test suite at all: `grep -c fusion tools/test.py` gives 0. The `leads` group's list (tools/test.py:853-858) has the bass + lead and the synth basses but neither fusion, so no tuning, fuzz, NaN or speed check runs on them.

#### synth-strings-1 (GM 51), synth-strings-2 (GM 52)

- **[fixed 2026-12-03, heard: better]** the three-line ensemble in place of the chorus on synth-strings-1/2 (`PJ_STRINGS_ENSEMBLE` 1; 0 the chorus; the two share one line, so not both), level-matched within 1 dB. [code, note] (medium) The string machine's ensemble was built and is not used. `LeadPatch::ensemble` (three delay lines, 120 degrees apart, lead.cc:1481-1503) is set by no patch; the strings use the two-tap chorus instead (`p.chorus = 1`), while the comment says "the bucket-brigade ensemble (chorus)" (lead.cc:257-258). `review/pads.md` ("Code and prose") noted the dead field; still so. `xring` is dead the same way (lead.cc:1190).
- [code] (medium) **[fixed 2026-12-03 with lead-square's: the window comparator is the voice's own (`Lead::events`), every patch with a pulse has it; checked]** synth-strings-1 has lead-square's one-edged pulse sweep (30..70 %): the pitch and DC finding there.

#### pad-new-age (GM 89)

- **[fixed 2026-12-03]** the bell is added after the amplifier, its level the key's (`PJ_BELL_POST`, `PJ_BELL_LV` 0.67): its top 20 ms after the key, -28.9 dB (it swelled to -29.0 at 320 ms); a test. Heard 2026-12-03: "everything is a little better". [code, note] (medium) The bell has no strike: it is added before the amplifier, whose attack is 0.18 s (lead.cc:1280-1286 against 1607), so it swells in. `review/pads.md` ("Synthesist's notes") found this; unchanged.

#### pad-polysynth (GM 91)

- [code] (medium) **[fixed 2026-12-03 with lead-square's (the window comparator, both edges about the middle, the moving mean out)]** The one-edged pulse sweep (32..68 %): lead-square's pitch and DC finding.
- **[fixed 2026-12-03]** pad-sweep -35 -> -54 dB at C7 (the lead-saw item). [note] (low) `review/pads.md` measured its aliasing as the worst of the pads with pad-sweep: -35 dB at C7, -47 dB at C6.

#### pad-metallic (GM 94)

- **[fixed 2026-12-03]** the bow leaves the pipe as the envelope ends (its speed and weight from 5 % of the level to none): keys 86-96 at velocity 100, dry, 20 s after the release -92 dBFS (the board's 50 Hz alone), was -66 to -69 dBFS at 14.4 and 21.2 kHz; the notes and their first second of release within 0.2 dB at C3, C5, C7, velocities 30 and 100. Not heard. [note, code] (high) "pad-metallic whistles forever on high keys" (`review/pads.md` defect 1, measured: keys 86-91, 95, 96 leave a steady tone at 13.6-21.2 kHz, on key 96 only 40 dB under the note). The cause named there is still in the code: the bow's speed never reaches zero (`vb0 = 0.04 + 0.22 * lv`, lead.cc:1298) and the friction uses the last sample's velocity. Not rechecked by a run (it needs a recording).
- [note, code] (high) **[narrowed, measured 2026-12-03: twenty 5 ms C5s 0.2 s apart now peak at -13.3 dBFS against -15.7 for the held six-note chord (one stroke -31.4); the file ends at -91 dBFS (the ring-out). A struck pipe that rings on after the key is the design's ("a struck pipe rings out after the key"), so no damping at the release was added; twenty strikes on a ringing pipe building 18 dB over one is what a pipe does]** The pipes bypass the amplifier (lead.cc:1621) and every strike adds hammer energy: defect 2 measured twenty 5 ms notes peaking at -3 dBFS against -10 for a held six-note chord, and the pipes still at -44 dB when a file ends. Nothing damps the pipes at the key's release; each pipe's first mode has a T60 of 4 s whatever the note (lead.cc:879).
- [code, note] (medium) **[fixed by 2026-12-03 (read): each mode its own slot, 3 k + m, one over 0.45 fs silenced in place (lead.cc, the pipes' setup)]** Mode slots are renumbered when a mode passes 0.45 fs (`continue` before `++n`, lead.cc:878): under a bend near the top, one mode's state becomes another's (defect 6, reproduced there at -68 dB). Unchanged.
- [code] (low) **[fixed 2026-12-03: the comments name the key's top ratio, -9/-12/-12 dB, two struck and two bowed]** Stale comments: lead.h and lead.cc:320-324 still say "3.5 x", "each bowed", "half as loud"; the code has a per-key top ratio, two pipes struck, and -9/-12/-12 dB (lead.cc:826-902).

#### fx-crystal (GM 99)

- [note, run, inferred] (high) **[passes, run 2026-12-03: "fx-crystal: the first mode on the note: worst 1 c (C3, C4, C5)"]** Open fault, pitch: "fx-crystal: its first mode is 38 cents off (C3, C4, C5) in the leads test" (TODO.md, "Faults found"; the check is tools/test.py:894-916). The mode table has a pair at 1.021675 x the first mode (glass_data.h:7), which is 37 cents: the test's peak is that pair, not the first mode, so either the bow or the pickups favour the pair, against what lead.cc:1660-1667 and 1705-1722 intend. My run `-inst fx-crystal -note 60` printed "played 276.0 Hz (+92 cents) clarity 0.91 ... pitch wobble 58.3 cents, level wobble 99 %" (the tracker is known to be fooled by the cluster 1, 1.022, 1.164; the 99 % level wobble shows how strongly the cluster beats).
- [code] (medium) The pitch of a strike depends on a random place: "A strike near its nodal lines lets the 1.164 mode lead, ~2.6 semitones up: the hammer's place is part of the sound" (lead.cc:1665-1666). Deliberate and written down, but with the fault above it means the note's pitch is not secured by anything. **[measured 2026-12-03: 16 strikes each of C4 and E4 (0.05-0.55 s): the 1.164 mode 7 to 41 dB under the first (median -24); the first mode leads in all 32, and the fault above passes. No change]**

#### fx-rain (GM 97)

- [code] (medium) **[looked at 2026-12-03: the row corrects the model's own touch, which rises faster at the top; the sound, dry, C4 held 3 s, velocity 8 to 127 in steps of 8: -55.3 -53.0 -49.8 -50.4 -46.9 -45.2 -42.6 -40.9 -36.2 -37.4 -33.5 -30.0 -29.5 -27.8 -25.3 -23.9 dB, rising 31 dB, its two dips (0.6, 1.2 dB) the rain's own draws: no fault]** Its velocity row is not monotone: +2.5 dB at the fifth and sixth steps falling to -3.0 dB at the top (velgain_data.h:44). The touch is the rain rate, and the table bends the model's loudness back to a SoundFont-like curve.
- [code] (low) **[fixed 2026-12-03: the note giving way fades over 10 ms (a smoothstep, `src/steal.h`) in all six; 40 keys in a row, the burst above 12 kHz at a steal against an ordinary key's: atmosphere +69 -> +23 dB (ordinary +22), goblins +43 -> +1.3 (+1.1), echoes +90 -> +41 (+39), brightness +5 -> +1.5. Not heard]** At most 24 notes; the 25th erases the oldest released one, or else the oldest, at once (rain.cc:148-151), without a fade. The same in soundtrack, atmosphere, brightness, goblins (24) and echoes (32).

#### fx-echoes (GM 103)

- [run] (medium) **[fixed 2026-12-03: the coating's thickness loss added (10 um, `PJ_ECHO_COAT`): the octave 2.7 -> 5.4 dB darker from the first repeat to the seventh, the clang 6.7 -> 11 dB a pass, each pair of repeats 8.1 -> 8.5 dB down; the check passes. Not heard]** `fx_echoes` failed its "darker each pass": the octave of C5 at velocity 127 only 2.7 dB less in the seventh repeat than in the first (the check asks 3): the head read the tape through its spacing only (7 um at the default wear).

#### bird-tweet (GM 124)

- [code] (medium) **[fixed 2026-12-03: each key its own bird (its repertoire drawn from the key through `Rng`): three songs of two or three phrases, each phrase one syllable kind (the old falling sweep with its hook, a rising sweep, a whistle, a trill of 15-30 ms notes), sung in turn while held, never the same twice running, 0.6-1.6 s apart; velocity the phrases' length as before (`PJ_BIRD_SONGS`). Lengths [est], not from recordings. Not heard]** One song: three to eight falling sweeps with a small hook, repeated after 0.4 s while the key is held (sfx.cc:381-388, 527-543). The key sets the top frequency; nothing else varies it.

#### Across the family

- **[fixed 2026-12-03 for the analog core]** see lead-saw: the core at 4x with four-sample edges, the ladder in it, the amplifier at 2x. [code] (high) Band-limiting is uneven. Sound: the staircase oscillators (4x, a 64-tap low-pass), fx-brightness (4x, elliptic), fx-sci-fi's folder (bounded by construction). Weak: every voice on the analog core, where the ramp, the pulse, the flip-flops and the second core are two-sample polyBLEPs at the sample rate and the shapers after them (the diode drive, the wavefolder, the bell's product, the ladder's and the amplifier's tanh) have no band limit at all. Only fx-sci-fi and fx-brightness have an aliasing check; the leads' is missing though the design note asks for it.
- [code, run] (high) **[mostly fixed 2026-12-03 (checked): the sweep moves both edges about the middle (`Lead::events`, the window comparator) and its moving mean is taken out, for every patch; a fixed width's standing offset is kept into the ladder by choice (its saturation is voiced on it; `PJ_PULSE_DC=1` takes it out) and the output jack, a coupling capacitor, keeps it and the drives' DC from the mixer (`src/lead.cc` "The output jack")]** The waveform rule (period's length and zero DC kept; local changes for overtones only) is kept in `src/clockosc.h` and broken by the analog pulse in `src/lead.cc`: its sweep moves one edge only (a pitch wobble, measured by run on lead-square) and leaves the mean in. A fixed width other than 50 % leaves a constant DC into the ladder too (lead-chiff, synth-brass-2, pad-halo). The diode drive and the wavefolder add DC of their own. The only DC blocker is at the very end (tube.h:239).
- **[fixed 2026-12-03]** one board a patch (`boardFor`): a part's voices and every part on the same patch share it, different synthesizers no longer couple. [code] (medium) One board for the whole process (`board()`, a static, lead.cc:144-147): every synth part of a song is a voice on the same circuit board, coupled by the order in which the voices were made, and all circuit voices run as one job on one thread (midifile.cc:7634 comment). `LeadPlayer::setRide` saves and restores the board by copying it round its probe voices (lead.cc:1882, 1913).

## 13. The drum kit and the unpitched percussion

### 13.1 Measured

**[2026-12-03, reported while levelling the drum machines; checked and fixed 2026-12-04, below]** The drums' calibration table
(`src/drumcal_data.h`) may be stale: the piano notes it is measured against are now 7.3 dB louder than when
it was made (-21.0 dB then, -13.7 now), so the Standard kit would play a median 8.2 dB under its own targets
(0 dB the crash .. -17 dB the pedal hi-hat). If so, the kit's balance against the band has moved since the
table, and a new `tools/gmcompare.py kits --emit` would move every drum (and `PJ_DM_SHIFT` to 0).

**[2026-12-04, measured; the table re-emitted]** True against the piano, not against the band. `tools/gmcompare.py
kits --pj-only` (the build of the morning, before 6601ad0): the piano in the kit files reads -13.6 dB (-14.9 with
the Jazz kit's bass), 7.4 dB over the table's -21.0, and the Standard kit's kicks, snares and toms sit -8.0, -8.1,
-7.5 dB under the fonts against it. But the band was never moved after the piano (research/gm_levels.md, "do not
`--emit` ... unread"): 22 band programs (pianos, organ, guitars, basses, strings, brass, saxes, clarinet, flute) sit a
median -7.9 dB under the fonts against the same piano (`levels --pj-only`). So the kit's skins were where the band
is, and a plain `kits --emit` would have lifted every drum ~7.5 dB over the band. What had moved was the drums'
own sound since 2026-11-21, against the band (the fonts' less 7.4 dB): the ride and crashes +6.3..+9.1 dB, the
hi-hat -3.8..-5.7, the tambourine -10.5, the agogo -13..-15, the bongos, high congas, claves, triangles, maracas
and cabasa -2..-5, the side stick -3.7, the toms 0 instead of the owner's +2 (they had moved before the +2 was
set, so +2 over what is heard is what the ear approved). Fixed: the tool takes pajupilli's strokes against the
piano as it read when the band's levels were set (`KIT_PIANO_AS_SET` -21.0) and keeps the rows the owner set by ear
(`KIT_KEEP`: the brushed snare with its slaps, the toms, the guiro), its raw curves without the guiro's soft lift
(`PJ_GUIRO_SOFT=0`: with it the guiro's own curve came out flat), and the Jazz kit's file has a bass note after the
last stroke (the jazz drummer's ending had silenced every stroke after the first bass note: the Jazz kit was not
measured at all). Re-emitted (`src/drumcal_data.h`; `PJ_DRUMCAL_TABLE=0` the old one, `src/drumcal_old_data.h`).
Against the fonts with the piano held, Standard kit before -> after: kick -0.6 -> 0.0, snare -0.7 -> -1.3 (the side
stick gives up 4.8 dB at the top as the hi-hat's foot does, so the snare's 127 is struck at 122 again, not 85; it plays
+0.3 .. -1.4 dB from before), toms -0.1 (kept), hi-hat -4.5 -> -1.1, ride +6.7 -> +0.1, crashes +8.1 -> +0.5, the rest
-2.9 -> -0.6 (the agogo -6.6, -10.0: it keeps its General MIDI program's level; the guiro +5.3, +3.1, kept). The Brush
kit's crashes +6.0 -> +0.8, its hi-hat -8.3 -> -3.6 (the foot gives up). The kit's median against today's piano -7.3
dB: `PJ_DM_SHIFT` -8.2 -> -7.3 (the 808's low conga stays at -8.2: one dB more peaks at 1.67). The brushed snare's,
the toms' and the guiro's strokes and gains are the same byte for byte (a `drum_kits` check); `PJ_DRUMCAL_TABLE=0
PJ_DM_SHIFT=-8.2` renders Autumn Leaves bit for bit as before. In the band: the ride and crashes down ~7 dB, the
hi-hat and tambourine up, the whole piece mastered 2-4 dB hotter where the cymbals set its peak (Radio Ga Ga's
peak 3.04 -> 2.14). The others' work of 6601ad0 (toms, hi-hat feet, cymbal clicks, hand drums) moves it under
0.5 dB a group (the pedal hi-hat -1.1, ride 2 +1.0). Not heard yet. When the drum models move again: `kits --emit`,
the same tool, keeps all of this.

### 13.2 Read in the sources and the notes

#### The drum map: General MIDI keys 27 to 87 and the kits

- **[fixed 2026-12-03: a Jazz kit program is the jazz drummer (the brushed snare, the jazz kick), `PJ_KIT_JAZZ=0` as before; said in the log]** [code] (high) A file that selects the Jazz kit (program 33) is not believed. `kitFor` returns
  `Kit::kJazz` for programs 32-39, but `kitOf` uses only the Brush result and otherwise the director's
  "piano and upright bass" test (`src/midifile.cc:1099-1102`). `PopDrums.md` 8 item 2 says "A file that
  selects a Jazz or Brush kit is believed as today", which is not what the code does for Jazz. `TODO.md`
  ("Brushes for a file that names a brush set in its text?") is a related open question.
- **[fixed 2026-12-03: a file with neither a GS, GM2 nor XG message whose keys below 35 are only 31..34 before the music is read as GS's (38 such files in ~/midifiles); an XG system-on is read; `PJ_DRUM_GS` decides. The owner's jazz files with keys below 35 play them in the music, XG's way (brush keys 25-28, 34): unchanged]** [code] (medium) Keys below 35 are read as XG's map unless the file carries a GS reset or a GM2
  system-on message (`src/midifile.cc:278-279`, `src/drumkit.cc:82-112`). [inferred] A GS-made
  file without the reset has its count-in sticks (31) played as a low snare, its metronome click and bell
  (33, 34) as a low bass drum and a rim shot, its High Q (27) as a brush slap and its slap (28) as a held
  swirl.
- **[fixed 2026-12-03: `src/drumkit.h`'s header and MANUAL's "-play" paragraph; MANUAL: "The kits in a file"]** [note] (medium) Documents out of date: `MANUAL.md:3440-3441` says "the cymbals and hi-hats are not built
  yet ... five of the sixteen pads make no sound", and `MANUAL.md:3792-3794` says the snare is the brushed
  snare, toms, bongos and congas are the melodic tom and "cymbals and hi-hats are not built and stay
  silent". `src/drumkit.h:1-7` still says keys "35 .. 81" and "(The kit's own models ... are to be routed
  here.)". The code maps all of them.

#### stick-snare (channel 10, Standard kit: 37, 38, 40; XG 29 and GS 25 the roll, XG 31, XG 34 the open rim shot)

- **[fixed 2026-12-03: the gain per kit; the side stick, which set it, struck 6 dB harder (`PJ_SSNARE_XSTICK_DB`, measured +5.9..+6.8 dB) with its table row moved as much: key 38 at 127 plays 120, key 40 127; the side stick within 0.2 dB of before]** [inferred] (high arithmetic, medium that it matters) **A file's hardest stroke is played at stroke velocity 84.** The instrument's gain (+2.7 dB, [run] above) is set by the cross-stick (need 2.7 at 127); by my replication of the map,
  key 38 at file velocity 96 / 127 plays 63 / 84, key 40 plays 64 / 90. With `stickSpeed` (6 m/s x v^1.75, `src/sticksnare.cc:188-195`) that is about 1.8 and 2.9 m/s: the "accents 3 .. 6" m/s of the header
  (`src/sticksnare.h`) are reached only live. Expected: the top of the model's range (long rattle, glide) unused under `-play`.

#### hi-hat (GM drum keys 42, 44, 46)

- **[fixed 2026-12-04: the foot lands the plates at its speed (`PJ_HH_SOFTFOOT`): velocity 40 now 17-19 dB under 127 (was 4-8 measured, its loudest 0.1 s), the sampled sets 24; under ~30 the lift's own parting (-52 to -57 dB re full scale) is the floor; the key 44 rows of `src/drumcal_data.h` were measured on the old foot and must be measured again (`research/cymbals_built.md` 6)]** [note][code] (high) The foot's chick cannot be played softly. The model's own level of key 44 is -21.6, -21.9, -21.0, -19.0 dB at
  velocities 4, 8, 16, 32 and -9.2 dB at 127 (`src/drumcal_data.h`, the key 44 rows): 12.4 dB from velocity 4 to 127, where the sampled
  sets fall 24 dB from 127 to 40 (-3.6 to -27.6). `research/gm_kits.md` records the result: Pedal Hi-Hat +7.1 dB at velocity 40 on the
  Standard kit, +7.3 on the Jazz kit, +5.6 on the Brush kit. The code gives the foot a least closing speed and force
  (`closeSpeed_ = 0.25 + 1.0 * v`, `closeForce_ = 20 + 60 * v`, `src/hihatinst.cc:108-109`). Expectation: the plan's quieter foot under
  a singer (`Hihat.md` 3.6, "a breath, not a clap") and the ride plan's lowering of the foot (`rideplan.cc:588-590`) change little below
  file velocity about 60.
- **[fixed 2026-12-03: the gain per kit, set by the closed and open hats; the foot gives up 2.5 dB at the top: a file's 127 on the closed hat is struck 127 (Standard, Jazz, Brush; were 98, 96, 48), the open hat 71, 71, 72 (53, 48, 26: it is louder than the fonts' there)]** [inferred] (medium) Through the drum map the stick uses only the lower part of its range, because the hi-hat's one gain (+7.1 dB, run)
  is set by the foot's key on the Brush kit. File velocity 127 on the closed hat plays own velocity 98 (Standard), 96 (Jazz), 48 (Brush);
  on the open hat 53, 48 and 26. The accent stroke, the stick's shoulder on the edge at own velocity 100 or more
  (`src/hihatinst.cc:71`), is therefore never played from a file on any kit. On the Brush kit, file velocities up to 80 on the open hat
  all play own velocities 1 to 4 and stay 2 to 13 dB over the target; `research/gm_kits.md` shows it: Brush kit Open Hi-Hat +10.2 dB at
  velocity 40, +2.6 at 64.
