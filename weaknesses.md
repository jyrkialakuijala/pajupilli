# Weaknesses, instrument by instrument

The owner, 2026-12-02: "look at the instruments carefully one by one and list the
weaknesses/issues/problems/concerns, write findings as you go in weaknesses.md".

Written 2026-12-02. Nothing in the program was changed for this document. **Nothing here was
heard:** every line is measured, read in the sources, or read in the notes, and is marked so. A
line that says an instrument is uneven or late says what a meter found; whether it is a fault is
for the ear.

## Status: fixed since the survey

Marks below: **[fixed 2026-12-02]** where a finding was mended, **[contained]** where its harm is stopped and
its cause is still open. Nothing of this has been heard yet; listening pairs were given with each.

| Finding | What was done | Where |
|---|---|---|
| 2.5: solo bowed instruments have one voice (the owner: "the director could decide in the very beginning if a 'solo' instrument such as a violin is a single violin or multiple violins") | **[fixed 2026-12-03]** each violin, viola, cello, contrabass or fiddle part read once by the director: one instrument (double stops under one bow, Pitteroff-Woodhouse hair compliance, chords broken 2+2 / crushed / rolled, unstoppable notes moved or dropped and said), a few players (divisi) or its own section (12/6/4/3), by chords, stoppability, lines, unisons, name and setting; printed per part, `PJ_SOLO_STRINGS`. Double stops in tune (within 7 c of alone), each note within 5 dB of alone, 1.06x one note's cost; a no-chord part bit for bit as before. Not heard yet | `src/director.cc/.h`, `src/stops.cc/.h`, `src/bassinst.cc`, `src/bass.cc`, `src/stringsect.cc`, `src/midifile.cc`, research/solo_or_section.md, tools/test.py solo_strings |
| 2.3: guitars under E2 folded (a dropped low string an octave high); the owner's "Director could help to tune a guitar -- or if to use a 'capo'" | each guitar part's tuning and capo chosen once a piece with -play: standard, half down, drop D, drop C#, DADGAD, open G/D/E, a capo 0-7; the priors (style, key and mode, mood, complexity, the instrument) and the evidence (the piece's pitch classes against the open strings and their partials; the part's folded notes, open strings, slurs, reach). The strings built at their tension (B ~ 1/T, a slacker string swinging wider), a capo shortening them, its bar a little lossier than the nut. Test pieces: a rock riff on D2 drop D (folded 25 % -> 0, on open strings 38 -> 69 %), a folk piece in E-flat capo 1 (3 -> 22 %), a jazz piece standard and the same bytes. `PJ_GTR_TUNING`, `PJ_GTR_CAPO`, `PJ_GTR_RULE`; `tools/test.py guitar_tunings`. Heard 2026-12-03, the owner: "auto.wav sounds better than standard.wav". The keys of half down (Eb Ab Db Gb; Eb C F Bb minor) and drop D (D A G; D B A G minor), from the owner's pasted table, are small bonuses in the priors (research/guitar_tuning_capo.md 3.1); an A-flat riff half down tested; heard 2026-12-04, the owner of the A-flat riff standard / half down: "these are good sounding demos" | `src/gtrtune.cc/.h` (new), `src/guitar.cc/.h`, `src/guitarinst.cc/.h`, `src/jazzguitar.cc/.h`, `src/jazzplan.cc`, `src/riffplan.cc`, `src/guitarfit.cc`, `src/midifile.cc`, `research/guitar_tuning_capo.md`, `tools/gtrtune_survey.py` |
| 2.6, summary 6: one peak sets the whole song's level; the fuzz check passes any finite peak | `-play -o`: the song's level by its loud passages (the loudest non-outlier 10 ms block bent by at most 2 dB, `PJ_LIMIT_DB`; past the loudest 0.1 % of blocks none, `PJ_LIMIT_BUSY`) and a look-ahead limiter (2 ms, release 60 ms) for the rest; `PJ_LIMIT=0` as before. A part over +40 dB (`PJ_PART_CEIL`, 100) or not finite is silenced and its air reset until its room is quiet, logged; its 250 ms of growth does not count for the song's level. `-fuzz` fails over 32 (`PJ_FUZZ_CEIL`; the largest of 128 programs: 21) | `src/masterlimit.cc/.h`, `src/midifile.cc`, `src/ensemble.cc/.h` (`resetAir`), `src/main.cc` |
| Summary 1: the horn blows up and the file is turned down 597 dB | **[contained]** by the guard above: the song plays at its level (ten horn notes in the hall: -1.1 dB), the horn silenced from 1.5 s. Its growth (~400 dB/s from 1.35 s, held by the hall) is still to be found | as above |
| Summary 1, its cause | **[fixed 2026-12-03]** the horns rang one another up through the room at 11.1 kHz (0.35 of the horn's 32 kHz): ten horns 0.8 m apart in the hall, each bell taking the others' highs whole and sending them back out (the room's pressure on the bores x0.3: none; x0.6: blew up at 1.5 s; the trumpet, trombone and tuba chords never did; the brassiness off did not help). The room's pressure on a brass bell now under 4 kHz (two sections of two poles, `PJ_BRASS_ROOMHZ`, 0: as before): ten horns in the hall peak 1.34 (was 88 and the horn silenced), the survey's chord 1.04-1.17 in the hall, concert hall, church and studio, sixteen at velocity 127 likewise; one horn in the hall within 0.03 dB in every band, four 0.7 dB less at 8-16 kHz (what the room's return added). Not heard | `src/horn.cc` |
| 2.8, summary 7: home-made generators | the Posaune pipes' placement from `Rng`; the shakers' seeds per kind (maracas, shaker, tambourine, jingle bell keep theirs; cabasa and caxixi had the shaker's); the grand's rear-string scatter drawn (same rms) instead of a sine of the key; puhuja's line tract noise from `Rng` at the old spread without its -1.12 offset, the phrase variation from `Rng` seeded by its words (`src/puhuja/CHANGES.md`); the seeds mixed by hand (`7919u`) in the kick, the tonewheel's cabinets and the Rotary packed by bits | `src/organ.cc`, `src/shaker.cc`, `src/piano.cc`, `src/puhuja/line.cc/.h`, `src/puhuja/english.cc/.h`, `src/kick.h`, `src/tonewheel.cc`, `src/rotary.cc` |
| 2.8, summary 8: the analog pulse's width moves the period | both edges move about a fixed centre, the moving part of the mean taken off: C2 wobble 9.6 -> 0.15 c p-p, DC per period 0.30 -> 0.003 (lead-square, synth-strings-1, pad-polysynth). The fixed-width patches' standing offset: `PJ_PULSE_DC=1`, off until heard (it moves two tuning checks) | `src/lead.cc` |
| 12.2: the analog synths' circuit aliases, its ladder sings off its cutoff, the bell swells in, a narrow compass, one board for all | **[fixed 2026-12-03, heard: "everything is a little better"]** the circuit at 4x (overdrive 6x, folder 8x where they play high), edges over four samples, a Kaiser decimator, the amplifier's curve at 2x: off the harmonics at C7 lead-saw -38 -> -59 dB, charang -27 -> -40, pad-sweep -35 -> -54; the ladder's late feedback made up (r 1.03 sings at 1-10 kHz within -12..-14 c, was +9..+68); the new-age bell struck past the amplifier (top at 20 ms, was 320); the plain circuits C1..C8; one board a patch; the string machine's ensemble on the synth strings (`PJ_STRINGS_ENSEMBLE` 1). Knobs `PJ_LEAD_OS` (4; 1 the old), `PJ_LEAD_BLEP`, `PJ_LEAD_OTAOS`, `PJ_LADDER_COMP`, `PJ_BELL_POST`, `PJ_BELL_LV`. Tests in `leads` (aliasing, the ladder, the bell; the fusion voices tuned). Cost 340-500 ns a sample a voice (was about 150) | `src/lead.cc`, `src/lead.h`, `src/decimator.h`, `tools/test.py` |
| 2.7, 2.8: the tonewheel's standing offset | wheel tables zero-mean (a pickup's voltage is a flux change); a 5 Hz coupling capacitor after the console's overload and an output transformer after the Rotary's amp (its asymmetry kept): the offset in the room -50..-62 -> about -130 dBFS, harmonics within 0.1 dB. The leak and hum kept | `src/tonewheel.cc/.h`, `src/rotary.cc/.h` |
| 2.8: the seashore's bubbles | the cosine cited was a coefficient; the offset came from the bubbles' net area: summed apart and high-passed at 5 Hz (mean -33 -> -108 dB re rms) | `src/sfx.cc/.h` |
| Found with 2.8: the sci-fi fold, the helicopter, the gunshot | the fold's mean exact every 4 samples, interpolated (was held for 32: a stepped offset to -45 dB); the helicopter's thickness pulse's mean given back over each passage; the gunshot's blast Friedlander's form with b = 1 (zero area; +0.3 dB A) | `src/scifi.cc/.h`, `src/sfx.cc` |
| 2.8: "sub-octave pearls" in the grand's knock | not a break: separate resonators for the top keys' thump, on purpose (8b30bbc); the header's compass corrected to the code's (from C5, fully from C6). Whether they stay: the owner's ear | `src/pianoinst.h` |
| 3, shawm: one smooth bore | **[changed 2026-12-03]** the owner chose the smooth bore, and heard it: "sounds better spectrally": a cone plus an exponential flare in 100 points instead of a cone and two bell segments; holes refitted, D4 aimed 17 c flat (`offsets`), C5 a cross fingering; `-cal` 13/13 within 9 c; other instruments byte-identical. Also the holes' nonlinear losses smoothed over 10 ms (`PJ_HOLENLTAU`): they stepped every 16-sample block and modulated every designed reed at 3 kHz +- k f0 | `tools/instruments.py`, `tools/design.py`, `src/designs.cc`, `tools/designs/shawm.json`, `src/tube.cc/.h`, `MANUAL.md`, `PLAN.md` |
| 3, summary 12: the oboe an octave off on 62 and 85 | C#6 a new fingering (both vents, in tune passively); D4's and C#6's practised starts searched again: 12/12 in tune, every other key unchanged. The calibration that called both in tune: see 2.2 | `src/designs.cc`, `tools/instruments.py`, `tools/slurs/oboe.json`, `src/slur_data.h` |
| 3, summary 12: the shawm's E4 and the shehnai's D#4, F4, C#5, F#5, G5 silent (and shawm D#4, D5, shehnai A#4, F5 failing held) | **[fixed 2026-12-03]** the shawm's cone straight to the reed (the reed's compliance at a narrow neck had flattened the long fingerings' octaves 170-500 c), refitted with its 2nd and 3rd resonances and the holes' diameters; the shehnai's fitted chamber under the reed removed (a fixed 1.17 kHz resonance); finger holes shaded by tenths ('1'..'9' in a fingering) and the fingerings the reed would not hold chosen by playing; `-cal`: shawm 13/13 within 8 c, shehnai 20/20 (C4 +44). Every other key's calibration moved (new bores); D#4 on the shehnai has a weak fundamental | `tools/instruments.py`, `tools/design.py`, `src/designs.cc`, `src/tube.cc/.h`, `src/instrument.h`, `MANUAL.md` |
| 2.9: the pan flute's line map never found | stored as `panflute` (and its slope in `lineSlope`, and in `tools/linemap.py`) | `src/linemap_data.h`, `src/midifile.cc`, `tools/linemap.py` |
| 2.9: `PJ_KICK_WHERE` and the table's strike place unread | each stroke from the kind's own place (jazz kicks 0.12 R as before; the studio kick 0.06, at the middle), key 35 0.10 R lower as before | `src/kick.cc/.h` |
| 2.9: MANUAL.md says the cymbals are not built | corrected: all sixteen pads play | `MANUAL.md` |
| 2.9: `src/piano.h` claims an exact exchange at the bridge | the comment says what the code does (the way back x 0.5, x 0.125 at C3 and under; in full under a damper) | `src/piano.h` |
| 2.11: the grand's `resetAir` leaves its followers | every resonance and follower cleared (the knock, the floor, the sole, the breath, the tick, the pearls, `loud_`) | `src/pianoinst.cc` |
| 2.11: `static` work arrays in the render path | `thread_local` | `src/ensemble.cc` |
| Found with 2.6: the timpani's one-sample clicks (fuzz peak 17.8; 23-40 a 10 s) | a ringing kettle retuned glides there in 5 ms (`PJ_TIMP_PEDAL`) with its output's history rebased (the weights had jumped under it); two mallets a kettle (a stroke 3-8 ms after the last on the same drum threw a pressed mallet off); a mallet still on the head at 30 ms lifted off, not removed. Fuzz peaks 11-21 -> 1.4-3.7, clicks 0; single strokes byte-identical. The same re-thrown striker and 30 ms cut-off are in the toms, the kick, the hand drums and the stick snare: **[fixed 2026-12-04, next row]** | `src/timpani.cc/.h` |
| Found with the timpani: the toms', the kick's, the hand drums' and the stick snare's strikers thrown again while still on the head (a stroke within a contact time of the last on the same drum, or every stroke with the kick's heel down or a conga's fingers left on), and a stick pressed in at 30 ms taken away: the contact force (12 N on a buried kick, 5 N under a closed tone) gone in one sample | **[fixed 2026-12-04]** As the hands play them. Toms: two sticks, a stroke while the last is down (6.5-8.7 ms on the head) or on its way is the other hand's, 0.9 rad round; both down, it waits until the last is off (`PJ_TOM_STICKS`; the melodic tom's drums too). Stick snare: its two hands keep alternating; a stroke whose stick is still down goes to the other when free, else waits (`PJ_SSNARE_STICKS`). Both: a stick still pressed at 30 ms lifted off at 0.5 m/s. Kick, one beater (`PJ_KICK_LIFT`): a note while the felt still goes in is the same stroke (a doubled part); with the heel down, the stroke stays on time and the press is let go over its first 2 ms (`PJ_KICK_HANDOVER`); on its way back the beater is helped off (>= 0.5 m/s) and the stroke comes when clear, 13-16 ms after the first. Hand drums: two hands a drum (the timbales' two sticks; the darbuka's ka the left), the busy hand's stroke to the other or waiting (fingers lifted over 4 ms), the other hand's fingers lifted over 10 ms as one lands (`PJ_HD_HANDS`, `PJ_HD_LIFTMS`). Measured, the second stroke's largest second difference against a lone stroke's (x): buried kick v60 restruck 1-40 ms on x47-188 -> x0.2-1.1, v30 and v110 x0.05-3.7 (restruck 0.5 s on, v30-127: 0.118 every time -> 0.0002-0.010, as a lone stroke's own; at v30 the click was most of the stroke, its first 0.1 s 10 dB down without it); kick v100 doubles 0.5-10 ms x9-847 -> x0.1-4.2, the studio kick v60's 8-15 ms x11-69 -> x0.03-6; toms v40 2-6 ms x4.7-8.7 -> x0.9-1.5, v100 x1.7-3.4 -> <= x0.84; open conga 0.5-2 ms x20-26 -> x1.1-1.6; darbuka v100 at 0.5 ms peak 12.9 -> 3.07 (its lone stroke's). Random playing (`-fuzz`, 3 x 10 s): strikers re-thrown on the head kicks 210-214 -> 0, conga 127 -> 0, stick snare 100 -> 0, darbuka 60 -> 0, bongo 31 -> 0, toms 6-11 -> 0, timbale 4 -> 0; peaks darbuka 12.0 -> 4.0, stick snare 5.8 -> 3.2, studio kick 4.8 -> 3.1, jazz kicks 2.3 -> 1.7, tom-10 2.2 -> 1.9. Four of the owner's files under -play (benblues, georgia, Anighting, rdmdngt) had none: the fault needs fast repeats on one drum. Single strokes byte-identical; every knob 0 byte-identical (`cmp`, fast repeats and fuzz). The sustain pedal now ends a roll whose key was let go (`PJ_SSNARE_ROLLPEDAL`). Not heard yet | `src/tom.cc/.h`, `src/kick.cc/.h`, `src/handdrum.cc/.h`, `src/sticksnare.cc/.h`, `MANUAL.md` |
| Found with the timpani: a fader (CC7, CC11) stepped the part's gain in one sample | the gain glides over the 64-sample block from where it was | `src/midifile.cc` |
| 2.2: notes that fail their calibration played anyway, and called in tune | every calibrated wind and brass note played as the player plays it, held ~1 s by two players, and judged frame by frame for its register (octave, twelfth, period doubling), its pitch (70 c) and its speaking; a failing reed note searched again among settings that hold. `-cal` says why a note fails; `-play` lists an instrument's failing notes. 15 notes once "in tune" now honestly failing (oboe 60, 62 held; saxophones' 38, 53, 59, 71; piccolo 100 ...); alto sax 52, baritone sax 37, 47 and bagpipe 70 re-learned and in their register; a few dynamics edges moved. `PJ_CALHOLD=0` as before. The new failures are model errors still open; thresholds not lowered | `src/calibrate.cc/.h` |
| 2.2, its open failures: the oboe's C4 and D4, the saxophones' 38, 53, 59, 71, piccolo 100, alto flute 69, shakuhachi 90, whistle 89 | **[2026-12-03]** the held trial made what verifyNote plays: the search's trial by both players (one alone took the alto saxophone's F3 that the other broke) and with the softest dynamics at mezzo-forte, as high as they are learned (with them free the shakuhachi's F#6 held in the search and slid 316 c in the check); a note that breaks with its lips following the dynamics played again with them kept; the held search for the flutes, end-blown and ducts too (was the reeds' only); a reed's lips damping it as a calibrated control (`Calibration::damp`, `Performer::dampTrim`): x1.25, x1.5 or x0.8 tried when a note will not hold (oboe C4 x0.8, D4 x1.25; tenor 71, baritone 38 x1.5); the reed's breath between its steps (x0.8, x0.9: the alto's F3 sounds only from x0.8 to x0.9). Held now: oboe 60, 62; soprano 59; alto 53; tenor 71; baritone 38; alto flute 69; shakuhachi 90; bagpipe 75 too. Unchanged elsewhere (every reed, flute and recorder recalibrated against the old binary). **[2026-12-03 evening: the alto flute's 69 broke again in the final check (one player 310 c down at 0.58 s) where the search held it: the search plays with the softest dynamics at mezzo-forte, the check with them free, so a long note's shaping went below. The check now tries a third time as the search did (`PJ_CALMFHOLD`, 0: not), the softest dynamics then mezzo-forte: it holds for both players, its softness a gain. Every wind calibrated again after it (26 instruments): failing now only piccolo 100, soprano 84 and the clarinet's 82 (never found in its register, the same on the 15:15 binary: its written C6, the register key and F4's fingering, sounds two regimes at once, the first mode the vent should kill at 330 Hz and the clarion's near 905; hole 7 shaded to put the passive peak in tune (5 tenths: 929.9 Hz for 932.3) changes nothing; hole 2 opened as a second vent puts the clarion peak at 1013-1045 Hz. The register vent's place or size for the top of the clarion, in the design (`tools/design.py`), is what is left to try); the whistle's 88, 89, 92, the soprano's 78, clarinet 60, duduk 60 and the baroque flute's 80 below hold]** Open: piccolo 100 (its E6 fingering gives two resonances 100 c apart, -16 and +85 c; a fingering of its own to be found among the Boehm keywork's legal ones), whistle 89; the soprano's 78, 84, clarinet 60, duduk 60, baroque flute 80, whistle 88, 92 as before. `PJ_CALSCAN=M` maps a note's held settings, `PJ_HELDDUMP=DIR` keeps the trials' sound. Not heard | `src/calibrate.cc/.h`, `src/performer.h/.cc`, `src/reedplayer.cc` |
| 2.3, summary 3: keys outside the compass handled silently; the steel drums' silent keys | the steel drums: a lower pan (a double second's E3..B3, Monteil's measured G3 modes, bigger notes, a softer stick, radiation fitted level with C4: estimates, for the ear) for keys 52..59, and a slurred key under C4 folded, not dropped: no key 24..108 silent (six of 29 were). `-play` says, once per part at the end, how many notes were not played as written, and how: "(organ-plan 1: of 45 notes: 8 under its compass, C2, not played; ...)", "folded up by octaves", "played at it"; silent when none. What each instrument does is unchanged (the organ's missing pipes still silent, now said) | `src/compass.cc/.h` (new), `src/modalinst.cc`, `src/ensemble.cc/.h`, `src/midifile.cc`, the players' fold sites, `MANUAL.md` |
| 2.9: the brushed ride leans on 1 and 3 | the brush player's own beat accent (half the stroke's range, 5-8 dB, its 2 and 4 guessed from the skips: right by luck, wrong elsewhere) now from the file's bar, +-0.04 of the stroke (`PJ_CYM_BEAT`): 2 and 4 over 1 and 3 with the plan +1.1 dB (medium swing; was +8.1), +1.4 (ballad; was +2.7); the stroke's mean unchanged. A check in `brush_swirl` | `src/cymbal.cc/.h`, `tools/test.py`, `MANUAL.md`, `research/cymbals_built.md` |
| Summary 11, its hi-hat part; 4.x hi-hat: no half-open hat, no pedal position | **[fixed 2026-12-03]** the foot a continuous height on the pedal: below 0.12 the plates touch (from the foot's 25-60 N to a 2 N rest), above they part to the open gap; half open the upper plate leans on the lower and a stroke knocks the rims together ~1400 times a second (0 closed or open), and held lightly the rims feel the modes to 14 kHz (`PJ_HAT_RIMTOP_LIGHT`): a sizzle as loud as the open hat, its 3-12 kHz within 7 dB of the hit for 200 ms (closed: 56 dB down), a noise where the others ring in lines, to -40 dB in 2-2.5 s (closed 0.15, open 3.3). The closed hat, the chick and the open hat unchanged (second round, after the owner's "half open sounds like closed": the first version's light-press rub and 10 kHz knocks left a dark tail). Reached by CC 4 on the drum channel (0 open .. 127 closed, read nowhere before; `-seq foot`), K1/K2, and the drummer's plan: an open stroke closed soon opened as far as the foot has time for (a sixteenth's bark at 120: 0.42), rock and pop loud bars washier, quiet ones less open (`PJ_HH_HALF=0` off). A `hi_hat` test group (there was none). The second round not heard yet; the foot splash and the jazz half-open plan not built | `src/hihat.cc/.h`, `src/hihatinst.cc/.h`, `src/hatplan.cc/.h` (new), `src/performer.h`, `src/midifile.cc`, `src/main.cc`, `tools/test.py`, `Hihat.md` 7, `MANUAL.md`, `research/cymbals_built.md` |
| 2.7: the other standing offsets | the bagpipe's drones radiate the change of pressure, not the bag's steady one (a 5 Hz high-pass per drone; they skipped the chanter's DC blocker): room mean -65 -> about -100 dB; electric piano 1: mended by the Rotary's output transformer (above), -60 -> -168 dB; the circuit synths (27 patches): a coupling capacitor at the output jack (3.4 Hz), the thump under 3 Hz at each key 5-13 dB lower, harmonics within 0.1 dB. Open: the rest of that thump is the pulse's offset kept for the ladder's voicing (`PJ_PULSE_DC=1` takes it; the owner's ear); electric piano 2's FM sideband at 0 Hz; the room lifts everything under 12 Hz by ~10 dB. The sound before the first note on the synths (the free oscillator's bleed, the mains hum): **[fixed 2026-12-03]** silent until the part's first key, below | `src/drone.h`, `src/lead.cc/.h` |
| 4.2, summary 9 (the dulcimer's part): the dulcimer on the grand's board and microphones; 88 courses for 51 notes; four compasses; the decay comment | its own box (`tools/dulcimerboard.py` on `tools/pianoboard.py`): a large chromatic concert dulcimer's 6 mm spruce top (1.07/0.38 x 0.49 m), the treble bridge at 2/5 (a fifth across it) and the bass bridge on braces into a birch-ply back, three chambers of air and two roses solved with the plates (lowest 79, 95 Hz breathing; plates 137, 182, 221 Hz; a measured 16/15: 189, 220), radiating fully only from 900 Hz (Christensen et al. 2012); a crossed pair 70 cm over it. Only the compass's courses computed (22.8 -> 13.5 % of a core); one compass 43..93; the trim +16 -> +26.2 dB, the key row refitted; decays measured into the header. Level-matched against the grand's board: -15 dB at 63 Hz, -5 at 125, +3..9 dB at 4-8 kHz. Not heard; open: the bridges' give moves some keys up to +13 c, the key-to-key scatter 3.9 dB untrimmed (2.8 before) | `src/dulcimer.cc`, `src/dulcimerboard_data.h` (new), `tools/dulcimerboard.py` (new), `src/pianoinst.cc`, `src/bassinst.cc`, `src/levels_data.h`, `src/gmkeys_data.h`, `research/chromatic_percussion.md`, `MANUAL.md`, `ResonanceBody.md` |
| 4.2, summary 9 (the harpsichord's part): the harpsichord on the grand's board and microphones, the 16' with no board, trims +24/+26/+20, its key row at the table's limits | its own boards (`tools/harpsichordboard.py` on `tools/pianoboard.py`, which gained bars along lines, a thickness map, holes and any number of keys; the pianos' boards re-emitted byte-identical): a Hass-type double's thin spruce main board (2.6-5 mm, E_L/E_R 8, grain along the spine; Dulcken 1755 data) held by the belly rail, spine, cheek and the 8' hitch-pin rail, unbarred under the 8' and 4' bridges, the 4' hitch-pin rail and a cut-off bar, two ribs and the rose before it; the 16' on its own strip behind the 8' rail (Yale's Hass). 448 resonances, 32 patches. c' 8' point 9.5e4 N/m (Sankey 7.8e4), strongest give 121 Hz (110), 35 modes under 600 Hz (Kottick 36). A crossed pair 0.8 m over the board towards the bentside (`PJ_HPSI_MIC*`). Keys' sd 3.6 -> 2.6 dB (8'+8'), 2.5 -> 1.8 (full); trims +21.7/+24.9/+16.6 (1-3.4 dB louder: the rest is the instrument's quietness); key row zeroed (the stroke cannot give it); level-matched +5 dB at 4-8 kHz, faster decays; the 16''s fundamental under its 2nd partial at middle C, the pitch test now by four partials. ~5 % more instructions. `PJ_HPSI_GRANDBOARD=1` as before. Not heard | `src/harpsichord.cc/.h`, `src/harpsichordboard_data.h` (new), `tools/harpsichordboard.py` (new), `tools/pianoboard.py`, `tools/test.py`, `src/levels_data.h`, `src/gmkeys_data.h`, `research/harpsichord.md` 10, `MANUAL.md`, `ResonanceBody.md` |
| 9.2, summary (after 12): the violin without the viola's mendings; its dull top; its post under the foot; `Violin.md` "nothing here is built" | **[fixed 2026-12-03]** the viola's five fixes at the violin's size, as shared, per-instrument mechanisms: two steps a sample, the bow's reach with its force, the upper bank (now `BassSpec::bankLo/Hi/Step/Corner`, the violin's 1.1 .. 10 kHz at 1.15 x the viola's frequencies; was an `f0 > 150` test), the f-holes over three cells (their 4.46 and 5.18 kHz air resonances, Q 205 and 295, gone; the air's loss 2.2e-6 -> 0.6e-6 s; A0 269 -> 280 Hz), the post 0.65 of a node behind the foot (14.5 mm, was 0.3), the bow-evening table and the velocity row measured again. In tune -9 .. +4 -> -3 .. +6 c (ring tuning off); E5/F5 no longer read an octave up; above 4 kHz from v25 to v110 +2 -> +26 dB on A4 (was darker on E5, C6); keys' spread 3.4 -> 2.8 dB; ~0.8 -> 1.2 us a sample. B1- (370 Hz) and the weak open A still open (Step 8). `PJ_VIOLIN_OLD=1` as before. Viola, cello, double bass bit for bit unchanged. Heard: "sound tests are very good" (the owner, 2026-12-03) | `src/bass.cc/.h`, `src/bassbody.cc`, `src/bodybank.h`, `src/violinbowlevels_data.h`, `src/violinoldbowlevels_data.h`, `src/velgain_data.h`, `Violin.md`, `MANUAL.md` |
| Summary 4, 9.2 pizzicato-strings: bowed, not plucked; the basses 100 ms late; no contrabass pluck; `-note` a sitar; no tests | **[fixed 2026-12-03]** a key of the pizzicato section (and of a pizzicato part in the shared orchestra) is plucked at once by every seat (`BowPlayer::pizzKey`): the violins', violas' and cellos' index pad (7 .. 9 mm) over the fingerboard's end, a fixed distance from the bridge (1.2 x its end's); the double basses the jazz pull, calloused; velocity the pull (velocity^1.65: violin 0.44 mm at v40 .. 3 mm at v127, cello .. 5.4, bass .. 7.8), capped by the finger's force on a short stop; the seat's own stop and the ear's tuning; a stopped string loses more the higher it sounds (`PJ_PIZZ_STOPLOSS`), the key let go lifts the finger (`PJ_PIZZ_LIFT`), an open string rings on. No 100 ms hold of the basses, a 17 ms lead for the pull (`PJ_PIZZ_LEAD`). Measured (`-seq`, alone, v100): decays 11 .. 42 dB/s while held (bowed: ~0), starts 26 .. 56 ms (was 2 .. 169), pitch within 20 c but C#5 (-50 c: some violin seats' body mode splits the note); v40 13 dB under v100. Its key row (`src/gmkeys_data.h`, now applied to the plucking seats instead of their bowed rows) fitted on its own plucks to the fonts' shape (shape rms 3.5 -> 1.5 dB), its level against the piano refitted (`src/gmlevels_data.h` -3.7 -> +10.6 dB: the plucked section measured 14.3 dB under the fonts; after, 0.0). `-note`, `-scale`, `-seq` on the five sections play the section (stereo); `tools/test.py string_ensembles`. Bass::pluck: modes above 19.2 kHz tapered off when the strings step twice a sample. `PJ_PIZZ_OLD=1`: the old behaviour. Not heard | `src/bassinst.cc/.h`, `src/stringsect.cc`, `src/bass.cc/.h` (pluck), `src/main.cc`, `src/instruments.cc`, `src/gmkeys_data.h`, `src/gmlevels_data.h`, `tools/test.py` |
| 2.2, summary 5: winds' and brass's loudness mostly a gain | **[partly fixed 2026-12-03]** the trombone and the tuba bring the lips together when soft, as the horn did (`PJ_HORNSOFTLIPS` 2), the trumpet half as much (1: with 2 its soft notes came out brighter than its mezzo-forte), and start a soft key from rest with the light "da" the calibration plays: notes that hold down to dynamics 0.15 16 -> 38 of 42 (trombone), 6 -> 28 of 38 (tuba), down to 0.25 5 -> 10 of 31 (trumpet); velocity 16 to 127 by the model alone (dry, no gain) trombone C3 2.5 -> 7.7 dB, F2 -1.9 -> 4.5, tuba G2 1.4 -> 6.9, C2 0.1 -> 10.2, trumpet C4 10.7 -> 12.0, C5 6.0 -> 6.3. The horn steepens its outgoing wave (brassiness, 1.7 m by its bore; C5 ff centroid x1.08). The concert flutes' breath x e^(1.05 (dyn - 0.5)) (was 0.6; about x2 pp to ff, the order of Fletcher 1975's flutists, from memory): D4 3.4 -> 5.4 dB, its colour 0.93 -> 0.77 of ff's centroid at pp; the piccolo, alto and bass flutes keep 0.6 (with 1.05 their slurs broke, tools/test.py family). The velocity gain refitted from each instrument's own before/after measure (the level per velocity kept, within 1 dB in a pp/mf/ff phrase but the tuba's pp, 1.7 dB louder); the volume lines' maps of the trumpet, trombone, tuba, horn and flute measured again (`tools/linemap.py` now with the lines off: with them on it measured itself). New test failures, left standing (not loosened): `brass_stability` horn: key 41's soft-to-loud range 3.9 dB (limit 4, with the brassiness), tuba: key 31 at v30 out of its partial and 8 level jumps over 3 dB (base 7; the soft lips). Open: the reeds (their model holds the note only between ~0.85 and ~1.4 x mezzo-forte's pressure: a steeper law shrank the calibrated range by as much), the loud side of the horn and the tuba (the slot folds), the duct and end-blown flutes (the recorders' level is the owner's) | `src/hornplayer.cc`, `src/brass.cc`, `src/player.cc`, `src/velgain_data.h`, `src/linemap_data.h`, `tools/linemap.py` |
| 2.4, summary 10: controllers are thin | **[fixed 2026-12-03]** The wheel's range read from the file (RPN 0: CC 101/100, 6, 38), per channel, each instrument's bend rescaled to it (`Performer::bendCents`: 200 c most, 100 the plucked group, 500 the sitar upward, 0 where the wheel is the lips, a wah or a bellows); the maqam's quarter-tone reading and its zahfa glides by it too. Lead +12 st, violin +7, koto +2 st as files ask; files without RPN 0 byte-identical. The sostenuto (CC 66) on the pianos (from the piano-cs patch; `PJ_PIANO_SOSTENUTO=0` ignores it). CC 71-74 (GM2 resonance, release, attack, brightness, about 64) on the synthesizers: cutoff +-24 st, resonance +-0.5, attack and release x 1/16..16 (`PJ_SOUNDCTL=0` ignores them). The mod wheel as General MIDI's vibrato on the instruments with no other use for it (winds, brass, bowed and plucked strings, the fiddle, the leads), the clarinet's only vibrato: on by default since heard on Doug McKenzie's trios, which ride it 0-127 on the double bass ("it is ok", 2026-12-03; `PJ_MODWHEEL=0` ignores it). The timpani's pedal: see above. Live mode's own knob map unchanged | `src/performer.h`, `src/midifile.cc`, `src/lead.h/.cc`, `src/pianoinst.h/.cc`, `src/windplayer.h`, `src/reedplayer.cc`, `src/bassinst.cc`, `src/modalinst.h/.cc`, `src/accordion.h`, `src/clavi.h`, `src/shaker.h` |
| 13.2, summary 11 and 2 (drums): the drum kits | **[2026-12-03]** The kit program heard: the Orchestra kit's timpani (41..53, at pitch) and concert drums, the Power kit's studio kick and gate, the Jazz kit believed (the jazz drummer); drums on another channel (GS's rhythm part, XG's part mode, XG/GM2 rhythm banks where the file says it is XG/GM2, `PJ_DRUM_CH`; channel 10 made melodic swapped), a count-in below 35 read as GS's; `PJ_KIT` live. Each drum's gain set per kit by its own strokes: a file's 127 reaches the top of the stroke (snare 120, closed hat and crashes 127; were 84, 99, 91), levels at the fonts' as before (the hi-hat's foot 2.5 dB under at the top; the stick snare's side stick 6 dB harder, as loud as before); the brushed snare untouched (approved). Knobs off (`PJ_DRUMCAL_KIT=0 PJ_SSNARE_XSTICK_DB=0 PJ_KIT_JAZZ=0`): byte-identical. A `drum_kits` test group. The Electronic and Analog kits: drum machines from the circuits (`src/drummachine.cc`: the 808 family's bridged-T bass drum, six-oscillator metal, the snare's two resonators and its snappy noise, the clap; the 80s electronic kick, pad toms, gated snare, reverse cymbal), on the keys their sets define, the Standard kit on the rest; levelled to the Standard kit as it plays now (`PJ_DM_SHIFT`), a `drum_machines` group. **[2026-12-04]** The drum table re-emitted against the band, not the piano that rose 7.4 dB (`KIT_PIANO_AS_SET`): the cymbals 6-9 dB down, the hi-hat 3-4 and the tambourine 9 dB up, the hand percussion within 2 dB; the brushed snare, the toms and the guiro kept as heard (`KIT_KEEP`); the side stick gives up its top; the Jazz kit measured at last; `PJ_DRUMCAL_TABLE=0` the old table, `PJ_DM_SHIFT` -7.3 (13.1). Open: SFX, the brushed roll and open rim shot below 35, the Brush kit's hat with a brush, per-key NRPNs | `src/drumkit.cc/.h`, `src/midifile.cc`, `src/snaregate.cc/.h`, `src/sticksnare.cc`, `src/main.cc`, `src/drummachine.cc/.h` (new), `src/bassinst.cc`, `src/voice.cc`, `tools/test.py`, `MANUAL.md`, `src/drumcal_data.h`, `src/drumcal_old_data.h` (new), `src/rideplan.cc`, `tools/gmcompare.py` |

## 0. How this was made

Three kinds of evidence, each marked in the lines below:

| Mark | What it is | How |
|---|---|---|
| *measured* | a figure from a render made for this survey | one test piece per General MIDI program and per drum kit, played by `-play` with the director off, twice: dry with the volume lines off (the instrument alone), and in the room `-play` chooses with the lines on (as a file is heard). Section 0.1 |
| *test* | a check of `tools/test.py` that failed, or one that only informs | the whole suite run once on the same binary. Section 0.2 |
| *code* | read in the sources | file and line given |
| *note* | stated in a research note or a document of this repository, and still open there | file and section given; notes go stale, so "not checked" is said where the code was not compared |
| *inferred* | a conclusion drawn from the above | said as an expectation, not as a fact |

The binary measured is the one built 2026-12-02 03:12 (a copy of it, so that other sessions'
builds did not change it under the survey). Sources changed after that are not in the measured
figures.

### 0.1 The test piece

For every program: 29 keys from C1 (24) to C8 (108), a minor third apart, velocity 96, one second
each with two seconds of silence; keys 48, 60 and 72 at velocities 16, 40, 64, 88, 112, 127; one
key held 8 s; one 60 ms note; a chord of six and one of ten at velocity 112; one key eight times
in a second. For every drum kit: keys 27 to 87 at velocities 40 and 100.

What was read from each note:

- **Level:** the loudest eighth of a second, A-weighted (dB re full scale). One figure for struck
  and held notes alike. A-weighting counts a low note's fundamental for little, as the ear does,
  so a rise of level with pitch over a compass is expected; what is flagged is a step between
  neighbouring keys (a minor third apart) and a note far under its neighbours.
- **Pitch:** cents from equal temperament at A 440, by the best-fitting comb over the first twelve
  partials. Stretched and adaptive tunings (the pianos, the organ, the bells) are meant to differ;
  inharmonic sounds read sharp. Only figures of notes whose comb holds over 80 % of the power are
  given.
- **Octave:** which octave the period lies in, to see where a key outside the compass is folded.
- **Start:** when the level first reaches a tenth of the note's loudest, after the key.
- **Release:** how long after the key is let go the level is 20 dB down.
- **Peak:** the largest sample; `-play` turns the whole file down when it passes 1.

Limits of this method: one velocity over the compass, keys a minor third apart (two of three keys
were not played), single notes (no legato, no pedal, no bend, no controllers), one sample rate,
no listening. A piece of single notes with silences is not music: the players' reading of phrases
had nothing to read.

### 0.2 The test suite and the readings

- The suite (`tools/test.py`, 77 groups) was run once on the same binary, eight jobs at a time,
  while other work kept the machine very busy. Section 3 lists what failed.
- Ten readers, one per family, read the sources and the research notes for what a meter cannot
  find: missing parts, borrowings, patches, fragile places, limits, open faults in the notes,
  disagreements between notes and code, rule breaks, parts never judged by ear. Their lists are
  the ".2" parts of sections 4 to 13. Every file and line they cite was checked to exist (about
  1550 citations); twelve of their headline claims were checked against the code by me and held.
  The rest is as they wrote it, each line with its own mark and how sure the reader was (high,
  medium, low).
- Things the owner has heard and approved are not weaknesses here, whatever a meter says. Where a
  line stands next to such an approval, it says so.

## 1. Summary

The twelve findings I would look at first, in my order. All are measured or read; none was heard.

| # | What | Where | Mark |
|---|---|---|---|
| 1 | **[fixed 2026-12-03: the room's highs into the brass bells, see Status]** **The horn turns a whole piece to silence.** A chord of ten keys at velocity 112 on the French horn, in the hall with the volume lines on, reaches a peak of 1.08e30 (in the survey run 6.8e36, with 316 state resets); `-play` then turns the whole file down by 600.9 dB. Fine with the lines off, dry, with six keys, or at velocity 64 | 2.6, 10.1 | measured, reproduced |
| 2 | **[partly fixed 2026-12-03: a key the stroke cannot lift that far no longer flattens the top: what 127 cannot reach is given up evenly over the dynamics (nylon C4, dry, lines off: 88/100/112 now -26.1/-23.2/-20.9 dBA, were -20.8/-17.1/-26.4 with 88-127 all struck 127). The "127 under 112" was that, and the guitarist's colour turns on a repeated note, which are as even as they can be made (sd 1.9 dB over keys 45-76; a stronger depth law was worse); the stroke-for-level question stays open; the drums fixed 2026-12-03: one gain a kit, set by the drum's own strokes, what the hi-hat's foot cannot reach given up evenly, the stick snare's side stick struck 6 dB harder at the same level: a file's 127 is struck 120 on the snare (was 84), 127 on the closed hat (99), the crashes (91, 103); the brushed snare as approved]** **The SoundFont level tables act on the stroke, not on the level,** for every one-voice instrument and for the drum kit. The player strikes, plucks or bows differently from what the file asks. Nylon guitar: C4 is 11 dB over its neighbours through a file and level with them when played directly; velocity 127 is 10 dB under 112. Drums: a file's 127 becomes stroke 33 on a brush tap, 53 on the open hi-hat, 84 on the snare, 91 on ride and crash | 2.1 | measured, code |
| 3 | **[fixed 2026-12-02: logged; the steel drums' keys sound]** **Keys outside an instrument's compass are handled five ways,** mostly without a word in the log: silent (church organ under C2 and over C7, 89 of 250 pedal notes of one piece; steel drums' six folded keys; the bottles' low keys), folded an octave (guitars under E2, basses under E1), clamped to the edge key (string ensembles), or played wrong | 2.3 | measured, code |
| 4 | **[fixed 2026-12-03: every key plucked by every seat, the double basses too, none held back; its key levels and level refitted on its own plucks]** **Pizzicato strings are bowed, not plucked** | 9.2 | code, note (2026-11-20) |
| 5 | **[partly fixed 2026-12-03: the brass's soft side and the flutes' breath by the model, the gain refitted; the reeds' and the duct flutes' open]** **Winds' and brass's loudness is mostly a gain.** Velocity 16 to 127 moves the recorders, the whistle and the ocarina by 9 to 10 dB and the brass by 8 to 16 dB (the grand: 39 to 40), and on most woodwinds it does not move the spectrum's centre at all. Notes that fail their calibration are played anyway | 2.2 | measured, code |
| 6 | **[fixed 2026-12-02]** **Very large peaks from ordinary chords.** Ten keys at velocity 112, dry: agogo 16.6, woodblock 7.5, fretless bass 3.6, steel drums 3.4, the grand 2.65. Every such peak turns the whole piece down by as much. The fuzz check passes any peak that is finite (bottle 17.2, trombone 11.4, reed organ 1.5 print "ok") | 2.6 | measured, code |
| 7 | **[fixed 2026-12-02]** **Two home-made random generators** against the project's rule: `src/organ.cc` 1208 to 1209 (a multiplicative hash) and the speech synthesizer's default frication noise (`src/puhuja/line.cc` 297 to 304, with a standing offset); also a shared hand-mixed seed in `src/shaker.cc` 992 and sines used as scatter in the grand | 2.8 | code |
| 8 | **[fixed 2026-12-02]** **Waveform rule breaks:** the analog pulse's width moves the period (`src/lead.cc` 1045 to 1061; 3.8 c of wobble at C2), the tonewheel's tables and amplifier leave a standing offset (measured: -54 to -74 dB in the room), the seashore's bubble chirp is always positive | 2.8 | code, measured |
| 9 | **[fixed 2026-12-03 for the dulcimer: its own box and microphones]** **[fixed 2026-12-03 for the harpsichord: its own two boards (the 16' its own strip) and microphones; trims +21.7/+24.9/+16.6]** **Harpsichord and dulcimer sound through the grand piano's soundboard and microphones** ("the largest known fault" in the notes; trims of +20 to +26 dB) | 4.2 | note, code |
| 10 | **[fixed 2026-12-03]** **Controllers are thin.** No bend range is read from a file (fixed 100, 200 or 500 c by family); the mod wheel reaches few instruments; no sostenuto, no half pedal; filter and envelope controllers do nothing from a file | 2.4 | code |
| 11 | **[partly fixed 2026-12-03: Orchestra (timpani, concert drums), Power, Jazz believed; drums on other channels; the Electronic and Analog kits as drum machines]** **Only three drum kits exist.** Programs 8, 16, 24, 25, 48 (and 32, by level) play the Standard kit: every key within 1.5 dB of it. No half-open hi-hat **[fixed 2026-12-03: the hi-hat's foot is continuous (CC 4, K1/K2, the drummer's plan `src/hatplan.h`); half open the plates' rims chatter (~1400 knocks/s) and ring their highs: a sizzle as loud as the open hat, its 3-12 kHz held for 200 ms, to -40 dB in 2-2.5 s between closed 0.15 and open 3.3 s; closed and open unchanged; `Hihat.md` 7]** | 13 | measured, code |
| 12 | **The test suite: 33 of 1020 checks fail,** among them notes that do not sound (shawm 64; shehnai 63, 65, 73, 78, 79) **[fixed 2026-12-03: shawm 13/13 and shehnai 20/20 sound in the calibration; the shawm's cone runs straight to the reed, the shehnai's chamber under the reed gone, fingerings shaded by tenths chosen by playing]**, the oboe an octave off on two keys (**[fixed 2026-12-02]**), four tonewheel checks, and several that have failed for weeks and are no longer news | 3 | test |

After these: sound before the first note on every synthesizer voice and the tonewheel organs (2.7);
the violin still without the viola's three mendings (9.2) **[fixed 2026-12-03: all five, at its size; `Violin.md`]**; the upright and the honky-tonk without
the grand's later work (4.2); the trombone 36 dB louder at C4 than at C2 (10.1) **[looked at 2026-12-03, open: through a file at velocity 90, dry, C2 -59 dBA against C4 -25, and 26 dB under it unweighted, its harmonics from the 5th 15 dB down (dull as well as quiet). Not the breath's law: C2's f^1.45 pressure (420 Pa) sits on its 500 Pa floor, and a flatter law or a floor of 1-1.5 kPa (nearer trombonists' 1-2 kPa) gains 2-4 dB while its loudest held dynamics fall from 0.85 to 0.55-0.65: the lips' model will not take the breath. To be found in the lips]** **[2026-12-04, found in the lips, still open: by a probe of the lips' opening, the mouth and the cup, C2's lips are slack (heavier below 190 Hz) and the breath blows them open, ~0.9 mm a kPa on a 1.3 mm rest opening: from mezzo-forte up the outward lip passes its closing point 12-14 % of the time, but the inward mode (its share 1.05 on the trombone) holds the gap open (0.28 mm at the least), so the flow is never cut, the cup swings ~1.8 kPa p-p whatever the breath (x0.5 to x3: C2 within 1 dB), and the wave stays smooth. Louder, the lips pressed (`dynH` 1.2) cost C2 3.3 dB at ff at a constant breath. Tried: the aperture opening when loud instead (PJ_LIPDYNH -1: C2 +4 dB, E2 +5, A2 +7 at ff, in tune, no brighter); the inward mode faded when loud (PJ_LIP2_DYN 2 and 4, with the ff form's calibration): C2 up to +12 dB at ff but +30 to +56 c sharp, and the calibration caps the rest under ff (40 of 42 notes reach ff -> 4, at 4 none) while the middle grows darker (C4 at ff centroid 1533 -> 402 Hz). Neither kept. The ff form (`PJ_FF_TROMBONE`) lifts A2 and up (A2 at velocity 127 +14.7 dB), not C2 or E2 (their lips never shut, so the contact never acts). What is left: the low lips' own mass and stiffness (Elliott & Bowsher's slack, 190 Hz), or a separate inward mode for the low partials (its share alone, PJ_LIP2A x0.5 at every dynamics: C2 and E2 ~+5 dB evenly, the dip at 0.75 kept, ff +22..+28 c: a gain, not dynamics; the lips heavier, PJ_LIPMU x2: ~+3 dB evenly, the dip kept, 0.75 +21 c; x4: C2 does not speak under ff)]**; documents that say
what the program no longer does (2.9); instruments with no test at all (2.10).

What looks sound by this survey: no instrument other than the horn blew up in any of the 340
renders; no program is silent over its whole compass; tuning is within 10 c on most instruments
over most of their compass, and where it is not, a reason is usually on record.

## 2. Across all instruments

### 2.1 The level tables change the playing

- **[2026-12-03]** `velocityRemap` asked a key's +dB of the stroke straight: past what 127 gives it clipped, so nylon guitar's C4 (+4.2 dB) played every velocity from 88 up at 127, and a repeated note's colour turn (the pluck 0.78-1.3 x 12 cm) was all that set them apart ("127 10 dB under 112"). Now the excess is shed in proportion over the dynamics (in dB), every velocity its own stroke, 127 still 127. Through a file at C4, dry, `PJ_LINES=0`: v16..127 -50.6 -44.5 -34.2 -26.1 -23.2 -20.9 -25.1 -21.8 dBA (the 120 a colour turn: a step of 8 or less is "even" to the guitarist). The volume lines move a repeated note's velocity by more than 8 at times, which the guitarist plays as accents (the pluck nearer the bridge): with the lines on a run of nine equal keys at E5 spans 24 dB A-weighted, 8 with them off. Not heard.

- **[found 2026-12-03]** *run* Test failures seen in the evening run, each the same on a binary from 15:15 (before the
  afternoon's reed, choir and brass work): `family` piccolo 88 and alto flute 74 silent or in the wrong register;
  `brass_stability` the horn's 41-42 under 4 dB soft to loud, the tuba's B0 (31) from a key of 30 in the wrong partial **[the tuba's: fixed 2026-12-03, the calibration's soft edge took a silent trial for a slow start: G1 kept 0.25 and B1 0.15 where nothing under a key of ~46 spoke (the trial itself -69 dB against the note's -39 at mezzo-forte, over judgeHeld's absolute -70 dB floor). Now a trial silent, or 24 dB or more under the note held at mezzo-forte, moves the edge (`PJ_CALSILENT`): the tuba's 31-36 0.20-0.45, the muted trumpet's 59-60 by 0.05, nothing else among 30 winds and brass; G1 and B1 speak from every velocity. The horn's 41-43 are calibrated at one dynamics, 0.50 (the open item under the horn); with it brass_stability's tuba counts 8 key-to-key jumps over 3 dB against df4618a's 7 (7 with `PJ_CALSILENT=0`, where B0 is wrong again): the soft keys that now sound; its base 8]**;
  `fx_atmosphere`'s chorus 3.2-3.6 dB (limit 3) **[the check's, fixed 2026-12-03: each render starts from one seed, so its three keys shared one detuning draw, and a draw alone spreads 0.6-3.9 dB; four draws a key now: 2.7-2.8 dB, passes]**; `organ_stops` the Posaune's top key 212 ms **[the check's, 2026-12-03: its designed attack (Organ.md, the first 200 ms 2 dB softer and 8 dB darker) puts 70 % of the held level 60-80 ms later; the reed itself speaks in 128-130 ms (the shaping off). The Posaune's limit 260 ms]**; `slur_stability` the
  flute's G5 to D6 at 0.2 **[fixed 2026-12-03: the slur landed on D6's vented fingering's lower mode (860 Hz) at any dynamics up to 0.3, the vent's kick the same soft as loud; soft it now pushes x(1 + 0.5 (0.5 - dyn)) (`PJ_VENTKICKSOFT`; 2 broke the alto flute's slur, 1 swung it 3 c): 0 of 42 frames off, slur_stability, family's slurs, joins and woodwinds pass]**. The piccolo 88 fixed late 2026-12-03 (its own E6 fingering, below under the calibration); the alto flute 74 passes again.
- **[found 2026-12-03, partly fixed]** *measured* **Some key rows are never heard.** Each program's row played at its
  largest key in `-play`, dry, with and without `PJ_NOGMKEYS` (scratchpad sweep): the choir's and the brass section's
  went past their keys entirely (fixed: see voice-oohs and the brass family's "per-key table" entries; their rows had
  run to the limits for nothing). Still unheard: the drawbar, percussive and rock organs (known, §6, their notes go to
  the organ past `Ensemble::noteOn`) and the church organ (velocity ignored by design, so the remap moves nothing): an
  organ's level by key is its voicing, and these four rows could go to `KY_SKIP`. Explained: the vibraphone's and the
  bagpipe's largest rows lie outside what they sound, the telephone does not answer velocity, the tubular bells and
  the breath noise move 0.2 dB and less on rows of 3.7 and 4.6. Not looked at here: the distortion guitar and the
  electric bass (another session's).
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
- *code* For an instrument with one voice the per-key and per-velocity level tables, fitted to
  SoundFonts, are applied as a **remapped stroke velocity** (`velocityRemap`, `src/ensemble.cc` 400
  to 411), not as gain. The physical model then answers the new velocity with its own level and
  its own colour. A table made to level the keys so changes the technique from key to key.
- *measured* Nylon guitar through a file: C4 is 11 dB over A3 and D#4, and velocity 127 is 10 dB
  under 112. Played directly (`-seq`): C4 is level with its neighbours and rises with velocity
  (velocity 88: -34.3 dBA, 112: -23.8, 127: -19.6).
- *measured* "A harder key softer" (2.5 dB or more) also on electric piano 1 (C4, 127 against
  112: -4 dB), the double bass (not monotonic), the tenor sax, the ocarina, and several pads.
  **[fixed 2026-12-03 by the remap's change above: through a file, dry, lines off, every key rises with velocity: electric
  piano 1 C4 112/127 -19.1/-17.7 dBA (C2 40..127 -41.0..-28.8), the double bass, the tenor sax, the ocarina, the pads 88-95
  (pad-sweep over 4 s notes: its 1 s peak an artefact of its sweep) and the reverse cymbal; at most 0.7 dB back at the top]**
- *code* Low electric-piano keys sit at the table's +10 dB limit: from velocity 64 up they are
  struck at 127. The reverse cymbal is at the limit on 19 of 49 keys. **[fixed 2026-12-03: what the stroke cannot give is
  given up evenly over the dynamics (above): C2 now 40/64/88/112/127 -41.0/-40.5/-34.7/-30.9/-28.8 dBA; the reverse cymbal
  rises 40..127 by 8 to 10 dB]**
- *code* The drum kit's version (`src/drumkit.cc` 406 to 466) takes hard strokes away: file
  velocity 127 plays stroke 33 on a brush tap, 53 on the open hi-hat, 84 on the snare, 91 on ride
  and crash. The table is from 2026-11-21, older than several of the drums it corrects.
- **[fixed 2026-12-03]** they were: tools/gmcompare.py's key files hold a piano's notes, so the jazz group's rule played GM 36 as the double bass. Now the tool measures each program as itself (`PJ_JAZZ_UPRIGHT=0`, a new switch, default on for pieces). Measured as itself the fretless missed the fonts' key shape by 4.6 dB rms; asked of the stroke the low keys hardly moved (through the amplifier: -4.8 dB asked, 0.7 given), so its level is now a gain as the slap basses' (`velocityAsGain`), the stroke the file's velocity; refitted on its own row alone in two passes: 1.9 dB rms (the fonts' own spread 2.8). Its velocity range at 14 keys, dry: v50/90/120 -44.1/-36.7/-35.9 dBA, was -40.5/-35.8/-36.3. Not heard. *code* The fretless bass's tables look as if measured on the double bass (`src/midifile.cc` 392,
  1097), and it has no velocity row.
- The owner's rule stands against refitting to SoundFonts in one place already (the recorders:
  "never refit"). *inferred* The same question is open for every instrument in this list.
  **[2026-12-03: many of the survey's "steps between neighbours" are the key tables' own: the celesta's F#4 -> A4
  +7.2 dB in the table, the marimba's +5.5, the vibraphone's C4 -> D#4 -3.7 of its -7; the harp played directly falls
  smoothly with pitch (D#3 -8.3 .. C7 -42.5 dB, one step of 9 dB at D#3 -> F#3) while its table zigzags (F#3 -6.6, A3
  +1.3, D#4 +5.4, F#4 +1.7). Whether to smooth the tables is the owner's question, as for the recorders]**

### 2.2 Loudness as gain; notes that fail calibration

- **[partly fixed 2026-12-03: the trumpet 26 -> 21 notes held only from 0.35 up, the trombone 12 -> 1, the tuba 25 -> 9, the lips together when soft; the horn's caps open (the slot folds past mezzo-forte)]** *code* On the winds and the brass, loudness is largely a gain (`src/velgain_data.h`,
  `src/midifile.cc` 152 to 155) and a filter. The horn has 21 of 36 notes capped; the trumpet
  cannot go softer than 0.35 to 0.50 of its range on 26 of 31 notes.
- **[partly fixed 2026-12-03: the brass's own range by the soft lips (trombone C3 2.5 -> 7.7 dB, tuba G2 1.4 -> 6.9, trumpet C4 10.7 -> 12.0, dry, no gain), the concert flute's colour (D4 0.93 -> 0.77; the piccolo, alto and bass flutes as before); the tenor sax, the duct and end-blown flutes and the shawm unchanged]** *measured* Velocity 16 to 127 moves the level by 8 to 16 dB on the brass and 9 to 10 dB on the
  recorders, the whistle and the ocarina. The spectrum's centre does not move with velocity
  (within 5 %) on the tenor sax, the recorders, the transverse flutes' low variants, the
  shakuhachi, the whistle, the ocarina and the shawm. **[2026-12-03, `-seq`, no level table, held 0.4-1.4 s, v40 -> v110: the tenor sax x1.11, alto x1.06, oboe
  x1.05, shawm x1.12, clarinet x1.64 brighter; the ocarina x0.77, but its F5 and A5 went -16 -> +38 c and -16 -> +35
  with the breath (a vessel flute's), which in `-seq` no ear corrects; through `-play` both 0 c, v40 -> v110 +14 dB]** The recorders are level by the owner's
  decision; that their colour does not move is the open part.
- **[fixed 2026-12-02: reported and retried; still played]** *code* A note that fails its calibration is played anyway (`src/calibrate.cc` 743): shehnai 5 of
  20 notes, the shawm's E4, the bagpipe's F5 and others. *test* The same notes are the suite's
  "silent" failures (section 3).
- *measured* The bowed strings are darker when louder by the centroid measure (violin 0.86 of the
  soft note's centre, cello 0.66 to 0.74, contrabass 0.64); `Violin.md` records the same of the
  violin.
  **[looked at 2026-12-03, by partials (held 0.4-1.4 s, dry, v40 -> v110): the violin's A4 is right, its 9th-12th
  partials 4-11 dB up when loud; the centre falls only because the soft note's 7th (3.1 kHz, the bridge hill) stands
  3 dB over the fundamental. The cello's D3 is not: soft, its 3rd, 7th and 8th partials stand 9-13 dB over the
  fundamental, loud 6-19 dB lower, a soft stroke under its least force slipping twice a period (the bow's force for
  soft, `Bass::bowForce`, src/bass.cc, being changed in another session at the time). Open]**

### 2.3 Compass: five behaviours, mostly silent

| What happens outside the compass | Where | Mark |
|---|---|---|
| Nothing sounds, nothing is logged | church organ: manuals 36 to 96, pedal 36 to 67; steel drums' keys 52 to 59 (registered from 52, note areas from 60), measured as six silent keys of the 29 because lower keys fold into that gap; the bottles C1 to F#3 on eight keys; the goblins C1 to C2 **[none silent any more, rechecked 2026-12-03 in -play: the steel drums sound 52..90 and fold the rest by octaves, the organ's manuals and pedal fold (`PJ_ORGAN_FOLD`), the bottle folds under C2, the goblins sound from C1; each fold is logged per part ("steel-drums 1: of 6 notes: 3 under its compass, E3, folded up by octaves"). `-inst` refuses a key outside the compass with its range]** | measured, code |
| Folded by octaves | guitars under E2 (a dropped low string comes out an octave high) **[fixed 2026-12-03 for D2 and C#2: with -play the director tunes the part to drop D or drop C# (or DADGAD, open G/D) where its low notes ask for it, src/gtrtune.h; still folded: under C#2, with -inst unless PJ_GTR_TUNING says, and where the choice stays standard]**; electric basses under E1; winds under their lowest note (with the gain mended 2026-12-02) | code |
| Clamped to the edge key | string ensembles (`src/stringsect.cc` 495) | code |
| Stops | clean synth basses at key 28 **[fixed 2026-12-04: from key 20, as the full ones]**; reeds at 16 modes; woodwinds' top notes, where MANUAL.md says otherwise | code |
| Plays something else | the fiddle's `-scale` notes an octave or a fifth off; the oboe's 62 and 85 an octave off in the suite | run, test |

*inferred* One stated rule for all, and a line in the log when a file's note cannot be played,
would turn the silent cases into known ones.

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

### 2.5 One voice where the instrument has more

- *code* Solo bowed instruments have one voice; a bowed note let go within 100 ms is plucked
  instead. The lead singer has one voice.
  **[partly fixed 2026-12-03: the pluck. Live it stays (nothing else asks a keyboard for a pizzicato); from a file a
  short key is a short stroke (GM 46 is the pizzicato), on the violin, the viola, the cello and the string sections, whose
  keys then need no 100 ms wait (`fileBowsShortKeys`, `PJ_PIZZ_FILE=1` as before). A 70 ms G4 on the violin: a stroke
  ~6 dB over the pluck it was; a run of sixteenths at 160 bowed. Heard 2026-12-03: "these sound good". The one voice open]**
  **[fixed 2026-12-03: the solo bowed instruments (GM 41-44, 111). The director reads each part once (src/director.cc
  `bowedVoices`, printed by -play, `PJ_SOLO_STRINGS`): one instrument with real double stops (two strings under one
  bow, a shared speed and place, the hair between them; three or four broken 2+2, crushed or rolled; unstoppable notes
  moved an octave or left out, said in the compass line), 2-4 players dividing the part, or the part's own section.
  A part with no notes together renders bit for bit as before. research/solo_or_section.md; not heard yet. The lead
  singer's one voice open; winds and choir planned there]**
- *measured* A 60 ms note against a one-second note: oboe -32 dB, soprano recorder -24, tenor
  recorder -23, horn -22, bottle -20, bass recorder -18, pad-bowed -18, choir pad -17, viola -16,
  reed organ -16. Short notes on these all but vanish. For a slow speaker (a pad, the soundtrack
  effect at -44, the goblins at -49) that is the instrument; for an oboe or a recorder it is a
  question for the ear.
  **[partly fixed 2026-12-03: the oboe's: its C4 played C5 (since the 2026-12-03 held trial chose
  a lighter lip damping, x0.8, that held only when begun exactly so; with the player's wander or
  the practised starts it went to its octave on half the notes) and spoke after 110 ms. The held
  trial's retry now also plays each setting by six wandering players at three velocities
  (`PJ_CALWANDER`, 6) and keeps the steadiest: C4 keeps its first settings (reported as failing
  the steady trial, as before 2026-12-03), D4 takes x1.5; the starts of C4-D4 and the baritone's
  Bb1 practised again on them (tools/slurs.py);heard 2026-12-03: "these sound good". A 60 ms note: C4 -28.5 -> -0.7 dB, C#4 -26.7 ->
  0, D4 -23.2 -> -0.1, speaking in 30-40 ms; ten notes at five velocities each in their
  register (C4 5 of 10 an octave up before, D4 1-2). Every other wind's calibration unchanged
  but the baritone's Bb1 (lips x1.00, no extra damping: +20 c), which breaks to its octave on 2-3
  notes of 10 either way. The recorders' low notes (bass F3 ~250 ms) left: growth-limited, the
  owner's shape searches exhausted. The horn: its starts take long to reach their level (C3 250 ms,
  D4 100; a 60 ms D4 -23 dB), 75 and 60 ms with the practised starts off, but then scooping
  ~90 c. Practised again over its compass: the old table nearly as good (C3's cost 490 -> 323,
  G3 219 -> 201, the rest within a few ms and cents) and the repeated notes 1.2 dB less even
  (brass_stability fails): the old kept. The rise is the lips' own: open]**
- *measured* Late or uneven starts over the compass: pizzicato strings 2 to 169 ms, oboe 10 to 151,
  bagpipe 13 to 178, pan flute 2 to 164, shakuhachi 5 to 137, harmonica to 653 (A7), choir pad to
  319. Medians: horn 48 ms, slow strings 58, voice oohs 52, choir 42, organ 33.
  **[looked at 2026-12-03: the pan flute's starts are even, falling with the pitch (C3 95 ms to
  within 3 dB, C4 40, C6 10); the bagpipe's chanter speaks in 15-35 ms, its spread the grace
  notes it plays before a note; the shakuhachi's slow swell (D4 170 ms, D6 55) its breath's own.
  Left as the instruments']**

### 2.6 Peaks, and what guards them

- **[fixed 2026-12-03]** *measured* The horn blow-up (summary, 1). Reproduce:
  `PROG=60 python3 horn.py` in the survey folder (section 14), or any file with ten horn notes at
  once at velocity 112 played with `-room hall`. The state resets were counted (316) and the
  render went on, so the guard caught the non-finite samples but not the growth before them.
- *measured* Ten keys at velocity 112, dry, largest sample: agogo 16.64, woodblock 7.52, fretless
  bass 3.64, steel drums 3.44, bright piano 2.93, contrabass 2.76, banjo 2.73, grand 2.65, double
  bass 2.64, guitar harmonics 2.61, timpani 2.30, rock organ 2.19. Slap basses reach 4.23 and 5.32
  somewhere in the piece; the drum kits 4.91 (brush kit 5.32) from single strokes.
  **[looked at 2026-12-03: ten keys C4-E5 at 112, dry: the agogo 4.6 (its tip's contact ~0.15 ms, see 5.1), the
  woodblock 17.3, steel drums 6.5; one woodblock stroke 1.9 against its first 30 ms' 0.2 rms: the stick's 0.3 ms
  push radiated (the surface's acceleration), a crest of ~19 dB as a block's click has. In `-play` the master limiter
  takes such peaks (src/masterlimit.h); left]**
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
  their leak and hum, meant]**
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

All *code*, confirmed by me for the first two; the rest as the readers cite them.

### 2.9 Documents that disagree with the program

- **[fixed 2026-12-02: the cymbals; 2026-12-03: the woodwind compasses, MANUAL's table now the program's (the saxophones to written D6/D#6, the oboe C#6, the bassoon D#4, the tops not built said so); the rest of the table agreed]** MANUAL.md 3440 says the cymbals are not built. MANUAL.md gives woodwind compasses the program
  cuts short. MANUAL.md names 8 of the grand's 129 `PJ_PIANO_*` knobs.
- **[fixed 2026-12-02]** `src/piano.h`'s header still claims an exact exchange at the bridge; the code scales the way
  back by 0.5 (0.125 at C3 and under).
- **[fixed 2026-12-03]** `src/designs.cc` says it is generated and has been edited by hand (about 300 lines differ from `tools/design.py -emit`: the oboe's C#6 and reed contact, the bassoon's ear, ...). Its header says so now, and the tool will not overwrite it (`PJ_DESIGN_OUT` to merge, `PJ_DESIGN_FORCE=1`).
- **[fixed 2026-12-02]** The pan flute's line map is stored under `pan-flute` (`src/linemap_data.h` 652); the instrument
  is `panflute`, so the map is never found.
- **[fixed 2026-12-02]** `PJ_KICK_WHERE` is read nowhere that matters (`src/kick.cc` 155, 234, 412).
- **[not a fault, checked 2026-12-03]** `lead-voice` and `pad-choir` cannot be reached from any program: they are the fallbacks of GM 86 and 92 and of the choirs (`src/midifile.cc` 371-381) should those not be built, and `-inst` plays them.
- **[fixed 2026-12-02]** The brushed ride leans on 1 and 3; the owner approved a lean on 2 and 4.
- `review/pads.md` lists seven defects; 1, 3, 5, 6 and 7 mended 2026-12-03 (the metallic pad's bow lifted, the wander's steps, the signed hash, each pipe mode in its own slot (held notes byte-identical), the hum once), 4 in part (a file rings out until quiet or at the circuits' floor, `PJ_PLAY_RINGOUT`, up to 20 s more: four pad-warm notes end 8.5 s in at their -86 dBFS bleed, were cut at 6.3 s at -67; a released voice is still taken back after 1.5 s), 2 left: twenty strikes in two seconds peak 0.79 against one's 0.41, which the felt's own law (each blow takes 40 % of the motion) allows.

### 2.10 No test

**[2026-12-03]** The second organ had no test and in `-play` was silent: a chordal file's plan took the grand choeur, whose registrations are the large organ's stops (and so the cantus firmus, meditative and trio plans): Janakkala has none of them. Now the grand choeur is the large organ's alone (a chordal piece on Janakkala takes the pleno) and the other three styles have registrations from its own stops; `organ_janakkala` checks chords, slow long notes and two lines (peaks 0.67, 0.23, 0.50; were 0). The steel guitar (`guitars`), the string ensembles (`string_ensembles`) and the hi-hat (`hi_hat`) have tests now; `-note` on a string ensemble plays the section. The lead singer has `lead_singer` (a line sung, its held G4 +5 c, the voice and the syllables named).

Steel-string guitar, the string ensembles, the lead singer, the hi-hat, the second organ
(`-organ janakkala`). `-note` and `-scale` on a string ensemble measure a sitar, and on drums
measure nothing useful, so a calibration or a check built on them misleads. **[the string ensemble's: gone, rechecked 2026-12-03: `-inst strings -note 60` plays the strings (C4 -4 c, clarity 0.98)]**

### 2.11 Cost

Real-time margins measured under load are in section 3. *code* `static` work arrays stand in the
render path (`src/ensemble.cc` 864), which is safe only while one thread renders (**[fixed 2026-12-02]**). After a NaN the
grand's `resetAir` leaves `loud_` and its neighbours uncleared (**[fixed 2026-12-02]**).

## 3. The test suite

One run, 2026-12-02, eight jobs, on a busy machine: 77 groups, 987 checks passed, 33 failed, 2317 s.
Each line is the suite's own. Three things to know before reading it:

- **Real-time margins** (the grand, the bright piano, the harpsichord, cymbals, stick snare) were
  taken while other sessions were rendering. They are not evidence of anything until rerun alone.
- **Left open on purpose** from earlier work, waiting for the owner's ear: the harmonica's slide and
  quick line, the brass in tune, the brass section against one trumpet.
- Everything else is a finding.

- slur stability: worst wobble 1.6 cents, level 22 %; ['78->79 dyn 0.2: 0.1 c, 22 %, 5 frames off'] **[2026-12-03: passes (both lines), run again]**
- slurs: the oboe slurs: 13 of 324 fail (limit 14); nine in ten settle within 204 ms (limit 90) **[partly fixed 2026-12-03: practised again on the
  model as it is now (tools/slurs.py practice oboe, 226 464 renders, 35 min at 6 workers; its own gestures 553 -> 316,
  attacks, tongued and trills kept): 8 of 358 fail, nine in ten within 184 ms. The slow ones (50 of 350, 28 of them
  loud) are spread over the range; C#4 -> B3 loud arrives 12-38 c flat for 150 ms, overshoots to +9 and drifts in
  over 300 ms: the new note's lips found late, since the held trial set them (b440894), not the gesture. Open]**
- slurs: the horn slurs: 13 of 518 fail (limit 8); nine in ten settle within 207 ms (limit 260) **[2026-12-03: 3 of 522, 193 ms: passes]**
- **[passes 2026-12-03: 78->79 at 0.2: 0.2 c, 1 %, 0/42 frames off, six runs alike]** slur stability (flute-c): 57 slurs; ['78->79 dyn 0.2: 0.5 c, 26 %, 15 frames off']
- shawm: notes sound and tune: 12/13 sound (need 75%), 4 over 10 c; silent ['64'] **[fixed 2026-12-03: 13/13, 0 over 10 c]**
- shehnai: notes sound and tune: 15/20 sound (need 90%), 3 over 10 c; silent ['63', '65', '73', '78', '79'] **[fixed 2026-12-03: 20/20, 1 over 10 c (C4 +44)]**
- whistle: notes sound and tune: 17/20 sound (need 90%), 1 over 10 c; silent ['88', '89', '92'] **[2026-12-03: found with the held trial's change; the same calibration in the binary before it (88 and 92 not in their register, 89 +96 c held): open]** **[2026-12-03, later: 20/20 sound, 1 over 10 c, twice; with the calibration's wandering retry and the other work in the tree since]**
- oboe: notes played (-note) in their register and tune: 10/12 within 10 c; ['62: +1169 c', '85: -1018 c'] **[fixed 2026-12-03: passes; D4 by its lip damping x1.5 (2.5), the list now with C4 and C#4]**
- fx-crystal: the first mode on the note: worst 38 c (C3, C4, C5) **[looked at 2026-12-03, open: the strike starts with the first mode on the note, but the bow sustains the 1.022 pair (+37 c) on some keys, by 2.9 s 41 dB over the first at C4 and 45 at G4, while C3 and G3 end on the first by 19-30 dB: the held note drifts 37 c sharp on some keys. The pair is degenerate (a cos/sin couple), so some combination of it couples to the bow at every point as strongly as the first mode: no bow place avoids it (12 or 48 tries, the pair weighted x4 or x10: no cure). To be settled in the glass's design (tools/glass.py), or the bow's own preference; fixed 2026-12-03: the pair rings 0.35 of its time (`PJ_GLASS_PAIRT60`: at 0.7 and 0.5 the bow still took it on some keys, at 0.35 none of 13 keys at 50 and 110, over 5 s), and the pickups are drawn where the pair cancels best of 64 (`PJ_GLASS_PICKPAIR`: the first loud-enough draw heard it 0-4 dB over the note in a strike's first half second): the check's worst 38 -> 2 c; and each hammer strikes its player's spot (`PJ_GLASS_HAMSPOT`: where the note's mode is strong and leads, chosen once, +-0.75 of a cell), not anywhere: 13 keys on the note from the strike on, the check 1 c. Not heard yet]**
- real-time margin (grand-piano): 12569 ns/sample (60.3 % of a core) **[measured 2026-12-03, a quiet moment, one thread, a dry room, less the start-up: one C4 8700 ns/sample (42 % of a core), a ten-note chord 12900 (62 %); with `PJ_PIANO_ALLSTRINGS=0` 1900 and 2900. It is not the load: since every string of an awake piano is computed under its damper (`Piano::wake`, the keys answering one another alike), the cost is the whole instrument's, 94 % of it the strings' mode loops (`swing`, already vectorised; the damped branch the most). The check's 4000 ns dates from the first piano. Keep the halo and raise the limit, or make the damped strings cheaper: the owner's choice; left]**
- real-time margin (grand-piano, pedal down): 10493 ns/sample (50.4 % of a core)
- grand-piano: the pedal let go, the dampers land (25-40 dB under the chord, no click): -23.8 dB under the chord's peak, 0.01 % above 4 kHz, -52 dB 0.4 s on **[fixed 2026-12-03: the test moved to the by-ear choice (20-40 dB; `pedalUp` 1.6 is 4 dB over the physics, which land at -27.7), the sound kept]**
- grand-piano: MIDI 21 at 127 rings brighter for its stretch, 64 the same: 2-5 kHz +10.0 dB at 127; level at 64 +0.21 dB **[2026-12-03: passes in `piano`]**
- real-time margin (bright-piano): 11822 ns/sample (56.7 % of a core)
- ride-cymbal: ride time builds a wash (1 kHz, bar 4 over bar 1): +1.1 dB **[looked at 2026-12-03: one stroke's 1 kHz band beats +-4 dB over its first 0.3 s, then falls ~17 dB/s (T60 ~3.5 s, on the approved 3.9); strokes ~0.3 s apart should build ~2.7 dB, and the check's 50 ms windows before each stroke sample the beating. The ride is the owner's (2026-11-27): left; the check would want longer windows or several seeds]**
- real-time margin (ride-cymbal, brushes, random playing): 3004 ns/sample (14.4 % of a core)
- real-time margin (crash-cymbal-2, random playing): 2559 ns/sample (12.3 % of a core)
- real-time margin (ride-cymbal, swirled for 10 s): 2803 ns/sample (13.5 % of a core)
- conga: the closed tone (62) dies faster than the open (63): at 0.1 s 2.9 dB under **[fixed 2026-12-03: the closed tone's fingers lie a quarter of the radius in from where the hand landed (`PJ_HD_MUTEIN` 0.25), where the head's fundamental moves; at the rim they barely damped it. And all fingers left on the head (the closed tone, the heel, fingertips at the edge) lift over their last 30 ms: let go at once, their press knocked the head (a closed conga 9 dB up again 0.16 s in). 13.6 dB under; every hand-drum check passes. Not heard: listen/conga-tumbao-before.wav, -after.wav]**
- shakers: velocity 16 to 127 on the GM curve: 31.0 30.6 34.0 35.9 38.1 dB (maracas, shaker, cabasa, tambourine, jingle bell) **[fixed 2026-12-03: the jingle bell's hand speed as velocity^1.2 (the cabasa's; was the tambourine's 1.4): 34.2 dB, 127 as before, the soft shakes up]**
- real-time margin (stick-snare, random playing): 2536 ns/sample (12.2 % of a core)
- real-time margin (harpsichord, all four choirs, random playing): 21796 ns/sample (104.6 % of a core) **[2026-12-03: 65.6 % at load 10, passes]**
- pick-bass: up strokes a little weaker, each stroke its own: A1 every 0.2 s: down over up 3.2 dB (PJ_PICK_DOWN=1: -0.5); consecutive onsets (20 ms) correlate at most 0.17 **[fixed 2026-12-03: the up stroke 45 % deeper (was 30 %, which once gave 2.4 dB): 2.4 dB]**
- harmonica: the slide cross-fades, a breath reversal leaves a gap, a hole change none: slide -8.1 dB; reversal -30 dB, 93 ms under -10 dB; hole change -11.2 dB, 0 ms
- harmonica: a quick blow/draw line speaks on every note (G4 A4 at 60 ms): -30 -42 -36 -39 -36 -37 -36 -37 -36 -36 -36 -37
- **[passes 2026-12-03, see 6]** tonewheel: the key click, never the same twice: 5..8 dB over the tone; likeness at most 0.22
- **[passes 2026-12-03, see 6]** tonewheel: each wheel's subharmonics (its rotation rate and that rate's harmonics, far under the tone): C3 wheel at 16.35 x 1..7 Hz: -36 -71 -66 -57 -53 -72 -35 dB
- **[passes 2026-12-03, see 6]** tonewheel: the two wheels on a shaft share its wobble and drive errors (no other shaft does): level swell together 0.20 on a shaft, 0.85 across; pitch wobble C2-C6 0.81 / C2-C3 0.31
- tonewheel: the rock organ's ending: the run switch off, the chord sinking and fading: C4 261.5 Hz -> 169.9 Hz (746 c down) over 1.6 s, 0.9 dB softer **[passes, rerun 2026-12-03]**
  **[looked at 2026-12-03, all four tonewheel lines: as old as 2026-12-02's df4618a, not the standing-offset fixes. The ending: the pickups' voltage falls with the speed (-3.7 dB at 0.65 of it), and the expression's bass shelf, which lifts the lower wheels as the pitch sinks, and the valve's knee take most of it back: the circuit's, the check's 1 dB a guess. The shafts: a wheel's own eccentricity (0.035) is as large as its shaft's bend (0.03), and C2 and C3, on two shafts of one gear ratio, turn at the same rate, so their swells, sinusoids of one frequency, correlate by their random phases (0.85 across shafts, 0.2 on one): a fragile statistic, not a wrong organ. The subharmonics' 2nd and 6th lines (-71, -72 dB) and the click's 5 dB likewise one organ's draws against fixed bounds. Open: whether the checks should average organs (serials)]**
- choir: in tune, A1 .. C6 and folded beyond (within 10 c): 81 +11c **[fixed 2026-12-03: the measure's: A5's vibrato swings 28 c and 2.5 s held too few cycles; over 4 s +4 c, 6 s +6; the check now holds the notes 4 s]**
- brass-section: in tune (F4 unison within 3 c of the lone trumpet, 6 c of the key; the seats sd 2-5 c): unison +2.7 c (trumpet +4.1); seats -6.3 -11.8 -8.1 -0.7 +4.1, sd 5.6 c
- brass-section: a key against a trumpet (-play, the pop section: 1-3 dB over it): -1.9 dB **[passes 2026-12-03 with the section's key rows and level]**
- **[2026-12-03]** brass-section: the balance check failed after the approved key rows (four keys +4.1 dB over one, limit 5; velocity 40 -> 127 16.8 dB, limit 16): the ear's verdict stands, the limits widened to 4-9 and 10-17
- fx-atmosphere: the course breathes (the chorus): 250 ms level spread over 2-10 s: 3.6 3.3 3.2 dB (G3 E4 C5) **[passes, rerun 2026-12-03]**
- fx-echoes: the echoes (fixed interval, K1 the tape's speed; repeats by the feedback, K2; darker each pass): intervals 0.360 0.335 0.320 0.350 0.310 0.375 0.325 s (K1 1: 0.150, 0: 0.755); 6 within 30 dB; each pair down 8.1 8.2 8.2 8.2 8.2 8.1 dB; K2 at 0: the third -99 dB; octave re the note, repeats 1 / 7: -18.6 / -21.3 dB

Not in the list because the suite has no such check: section 2.10.

## 4. The pianos and the other keyed strings

### 4.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| grand-piano | C1..C8 | +36 (C8) | 23 | 39/39/40 | 2.19/1.20/1.01 | -6 | -2 | 2.65 | 2.67 |
| bright-piano | C1..C8 | +38 (C8) | 24 | 36/42/40 | 1.67/1.37/1.11 | -4 | -2 | 2.93 | 2.93 |
| electric-grand | C1..C8 | +23 (C8) | 15 | 25/27/31 | 1.07/1.18/1.03 | -3 | -1 | 0.80 | 0.80 |
| honky-tonk | D#1..C8 | +21 (C8) | 17 | 19/18/20 | 1.46/1.06/1.04 | -3 | -1 | 1.14 | 1.14 |
| upright-piano | C1..C8 | +23 (C8) | 26 | 28/32/30 | 1.39/1.37/1.04 | -6 | -1 | 1.40 | 1.40 |
| harpsichord | F#1..D#6 | +16 (D#2) | 14 | -0/-1/3 | 0.71/1.64/1.13 | 3 | -3 | 1.05 | 1.05 |
| harpsichord-8 | F#1..D#6 | +17 (D#3) | 10 | 0/0/0 | 0.98/1.01/0.99 | 7 | -3 | 0.83 | 0.90 |
| harpsichord-full | C1..F#5 | +16 (D#2) | 9 | 2/2/0 | 0.97/1.28/1.06 | 4 | -3 | 0.96 | 0.96 |
| clavi | F#1..D#6 | +4 (C3) | 10 | 22/19/13 | 3.67/2.41/1.64 | -3 | -3 | 0.20 | 0.20 |
| clavi-late | F#1..D#6 | +5 (F#2) | 16 | 14/16/13 | 2.49/2.10/1.56 | -3 | -3 | 0.23 | 0.23 |
| clavi-early | F#1..D#6 | +6 (D#2) | 9 | 8/7/8 | 2.06/2.33/1.40 | -3 | -3 | 0.09 | 0.09 |
| dulcimer | A2..A6 | -8 (C3) | 11 | 19/18/20 | 0.89/0.96/1.04 | -1 | +0 | 0.79 | 0.79 |

- **grand-piano**: off by 10 c or more: C7 +11, D#7 +17, F#7 +20, A7 +28, C8 +36; steps between neighbours: C6 to D#6 -7 dB, F#6 to A6 -6 dB.
- **bright-piano**: off by 10 c or more: C7 +12, D#7 +15, F#7 +23, A7 +29, C8 +38; steps between neighbours: A6 to C7 -11 dB.
- **electric-grand**: off by 10 c or more: D#7 +12, F#7 +14, A7 +18, C8 +23; steps between neighbours: D#6 to F#6 -7 dB. **[the tuning is its design, looked at 2026-12-03: the treble tuned 2 : 1 to each lower octave's second partial (src/electricgrand.cc:102-108), which on its stiff short strings builds to D#6 +4, C7 +9, C8 +29 c: a grand's own stretch (the concert grand's table +14.5 at C7). No fault]**
- **honky-tonk**: off by 10 c or more: C5 -12, F#7 +13, A7 +18, C8 +21; steps between neighbours: A2 to C3 -6 dB, C6 to D#6 +8 dB, D#6 to F#6 -7 dB. **[its pitch is its design (2026-12-03): C5 -5 c over 1.5 s (A4..E5 within -7..+4), the survey's -12 a reading of its beating unisons (each string ~1 Hz off, `PJ_HONKY_HZ`); the top its upright's stretch. The C6-F#6 steps: the upright's board and pair, under upright-piano]**
- **upright-piano**: off by 10 c or more: C2 -12, C3 -11, D#7 +12, F#7 +13, A7 +17, C8 +23; steps between neighbours: A4 to C5 +8 dB, F#6 to A6 -13 dB, A6 to C7 +8 dB. **[the treble hole found 2026-12-03: A6-B6 (MIDI 93-95) 6-9 dB under G#6 and C7, in both channels (the right: G#6 -23, A6 -35 dB), the fundamental and the second partial dropping together at A6: per key, not per frequency. Not the strings, the hammers, the dampers or today's grand work (`PJ_UP_GRANDWORK=0` the same), and not the board's drive (its conductance smooth over keys 66-79): the crossed pair behind the board hearing its patches out of phase. With the array microphone (`PJ_PIANO_ARRAY=1`) the keys 88-98 lie within -40..-46 dB, no hole; with the grand's board and pair (`PJ_UP_GRANDBOARD=1`) a smaller step (-5 dB). The pair's place (`PJ_UP_MICX/Y/Z`) or the array is a change of the upright's whole sound: for the ear. The grand has smaller steps of the same kind (G#6 -5, A#6 -6 dB); the honky-tonk, on the upright's board and pair, the same hole (A6 -30 against F#6 -19 dB), and there the array does not mend it (its treble falls away: F#6 -37, A6 -41)]**
- **harpsichord**: off by 10 c or more: A1 -14, D#2 +16, A2 -15, D#3 +16, A3 -15, D#4 +16, A4 -15, D#5 +16, A5 -15, D#6 +16; steps between neighbours: D#4 to F#4 -8 dB, A5 to C6 +6 dB, C6 to D#6 -10 dB; velocity moves the level by under 10 dB (-0, -1, 3). **[not a fault (2026-12-03): just intonation on the piece's tonic, the owner's choice; the test piece is in C, so A is 5/3 (-15.6 c) and D#/Eb 6/5 (+15.6 c)]**
- **harpsichord-8**: off by 10 c or more: A1 -15, D#2 +17, A2 -15, D#3 +17, A3 -15, D#4 +16, A4 -15, D#5 +16, A5 -15, D#6 +16; velocity moves the level by under 10 dB (0, 0, 0); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[not a fault (2026-12-03): just intonation on the piece's tonic, the owner's choice; the test piece is in C, so A is 5/3 (-15.6 c) and D#/Eb 6/5 (+15.6 c)]**
- **harpsichord-full**: off by 10 c or more: A1 -15, D#2 +16, A2 -15, D#3 +16, A3 -15, D#4 +16; velocity moves the level by under 10 dB (2, 2, 0). **[not a fault (2026-12-03): just intonation on the piece's tonic, the owner's choice; the test piece is in C, so A is 5/3 (-15.6 c) and D#/Eb 6/5 (+15.6 c)]**
- **clavi-early**: velocity moves the level by under 10 dB (8, 7, 8).
- **dulcimer**: steps between neighbours: F#4 to A4 +9 dB. **[partly 2026-12-03: its key row (src/gmkeys_data.h) carried the reference sets' sample zones key to key (E4 -10.0, F4 -2.2, F#4 -7.2, G4 +0.2, G#4 -3.7 dB): smoothed over five keys (1 2 3 2 1), the broad shape kept (-9.5..+9.1). G3-C6 one stroke each at 90: key steps rms 3.3 -> 2.6 dB, the largest 9.3 -> 6.6 (G4 to G#4); without any row 2.7 and 6.9. G4 and D5 still stand out by the model's own (its courses and board): open. A regeneration by tools/gmcompare.py would undo the smoothing. Not heard]** (Its shape against the fonts, research/gm_keys.md: 2.9 -> 3.8 dB, the zones being the fonts'.)
- **The winds' key rows were jagged (found 2026-12-03)** [fixed in part]: ranked by key-to-key jaggedness (each key against its neighbours' mean), the reed and flute rows of src/gmkeys_data.h lead (shehnai 7.5 dB, bagpipe 5.1, ocarina 4.8, oboe 4.3, whistle 4.2, shakuhachi 4.2, clarinet 4.1, tenor sax 3.9). A wind's row is not a gain: `velocityRemap` turns it into breath, and a breath's level does not follow a row from key to key, so the shehnai played its keys more uneven with the row than without (G4-C6 at 90, steps rms 10.0 dB against 4.1), and a refit by `gmcompare.py keys` (gain 0.8) got worse with each round (shehnai 5.0 -> 5.5 -> 6.0 dB of scatter). Each row's quadratic trend only, measured against the fonts (shape rms / scatter, dB): shehnai 5.0/5.0 -> 3.3/3.2, bagpipe 4.3/4.2 -> 3.0/2.8, oboe 3.3/3.1 -> 2.7/2.6, tenor sax 2.5/2.5 -> 2.0/1.9, alto sax 2.1/2.1 -> 2.0/1.9, shakuhachi 8.0/6.2 -> 7.5/5.2, ocarina 3.6/3.4 -> 4.3/2.7 (clipped at its -32): taken, marked "by hand" so `--emit` keeps them. The clarinet (2.8 -> 3.6) and the whistle (3.4 -> 4.0) keep their fitted rows. The shehnai's steps now rms 4.1 dB. Open: the winds' own key-to-key scatter (the calibration's breath per note), which a row cannot fix. Not heard

**Reading the table.** Top-octave cents on the pianos are the stretch plus the strings' stiffness, meant. The harpsichord's -15 and +16 c on A and D# are its temperament on C, meant; its "own octave" reads low because a 16-foot choir sounds. The harpsichord's 0 dB of velocity range is right for the instrument. Open by the meter: the grand's velocity range is 39 to 40 dB where the honky-tonk and the dulcimer have 18 to 20 and the music box 8; the grand's ten-key chord peaks at 2.65 and the bright piano's at 2.93; the upright has steps of 8 and 13 dB between neighbouring keys at the top (A4 to C5, F#6 to A6).

### 4.2 Read in the sources and the notes

Read only (2026-12-02). Sources read in full: src/piano.h, piano.cc, pianoinst.h/.cc, brightgrand.cc, upright.cc,
electricgrand.h/.cc, harpsichord.h/.cc, clavi.h/.cc, dulcimer.cc, detune.h, pianoplan.h. Notes read in the parts that
say what is built and what is open. Seven runs of the binary copy, quoted where used. Line numbers are of the working
tree as it stood. Marks: [code] read in the source, [note] stated in a document, [run] printed by a command,
[inferred] my conclusion from those.

A note on approvals: the owner has voiced the grand by ear many times (research/piano.md 11 and 13, the comments dated
2026-11-24 to 2026-12-02 in src/piano.cc and src/pianoinst.cc, handover.md "now the piano is sounding good"). So the
grand's overall sound is heard and adjusted. Where I list a mechanism of the grand below, it is because the mechanism
is drawn, patched or undocumented, not because the sound is claimed to be wrong.

#### grand-piano (GM 1)
A concert grand: 243 strings as banks of bending modes in two directions of swing, a felt hammer solved implicitly
(nap, hysteresis, hardening), dampers as a felt contact, a soundboard of 256 computed and 96 broad resonances meeting
the strings at the bridge every sample, 55 radiating patches heard by a crossed pair of figure-of-eight microphones;
lengthwise string modes, strings behind the bridge, una corda.

- [code] (high) The bridge exchange is not reciprocal by default. What the bridge's motion gives back to a string is
  scaled by `bridgeIn` 0.5 and `bridgeBass` 0.25 (so 0.125 at C3 and under; src/piano.cc:647, src/pianoinst.cc:205-206),
  while what the string gives the board is unscaled (src/piano.cc:649). The header still says the two halves are
  "each exact, so the strings and the board together neither gain nor lose by it" (src/piano.h:384-387). It is a patch
  for longer sustain, and it needs two further patches so that released notes stop as before: `inBack` restores the
  full coupling under a damper (src/piano.cc:458) and `PJ_PIANO_DGRIP` 0.5 adds grip (src/piano.cc:470). Expected side
  effect (not measured by me): strings ringing in sympathy and the unisons' exchange get the same 0.5 to 0.125, so the
  sympathetic levels measured in research/piano.md 6 (2026-11-21) predate this (commit c211a25, 2026-11-23); not
  checked whether they were measured again.
- [code] (high) The hammer's push is shaped by a drawn "vowel". `blowVowel` (src/piano.cc:1066-1098) walks six vowels
  (y u o a e i, two formants each) with the hammer's speed and takes up to 12 dB (`PJ_PIANO_VOWEL`, src/pianoinst.cc:153)
  from the partials between the formants; the gentlest blows "count their overtones" (src/piano.cc:1085-1090); there are
  special cases round C4 and C5 ("emptied there it sounded of plastic", src/piano.cc:1083-1084). It multiplies the felt's
  force per mode (src/piano.cc:1704-1705). This is a spectral envelope laid over the computed felt, not physics.
  research/piano.md and MANUAL.md say nothing of it (grep "vowel"); only commit c211a25 and research/bright_grand.md 10
  name it. I found no listening comparison recorded for it.
- [code] (high) **[fixed 2026-12-03, see Status: 2.4 (CC 66, the half pedal)]** Missing pedals. The middle (sostenuto) pedal is not built: src/midifile.cc handles CC 64 and CC 67 and
  has no CC 66; research/piano.md 10 lists it under "Not built"; research/pedaling.md 7 says "the model has neither".
  Half pedalling is not answered: `PianoPlayer::sustainPedal` takes the pedal as down from 64 and uses the values
  between only for the release's speed (src/pianoinst.cc:670-685). The reason given in src/pianoplan.h ("The model's
  damper is on/off ... the felt falls in 50 ms") is stale: the damper is a felt contact with a head's mass since
  (`PJ_PIANO_DCONTACT` 1, src/piano.cc:481, 1328), so a part-lifted damper could be computed. research/pedaling.md 1
  puts the pedal at a part level (16-63) for 300 ms or longer about 7 % of the time in performed files.
- [code] (medium) In the concert hall the board's four bands are trimmed by -15, -13.5, -0.5 and -3.5 dB
  (`PJ_PIANO_HALLB0..3`, src/piano.cc:2073-2075) "set back to the balance the keys were voiced at", and the action's
  sound by 0.5 (`PJ_PIANO_HALLACT`). So the grand as the hall hears it is the close pair's balance forced onto the
  board's own radiation, a 15 dB correction in the bass, not what the board sends out.
- [note] (medium) Parts of the instrument never built: the lid and the air under it, the cast frame, the strings'
  standing pull on the board (research/piano.md 10 "Not built", 11 "Still open"; ResonanceBody.md M7 "the piano leaves
  it out"). The lid appears only as an angle for delays (`PJ_PIANO_HALLUP`, src/piano.cc:2060-2068). Verified by search:
  no lid, frame or downbearing term in src/piano.cc.
- [code] (medium) The top two octaves are a stack of corrections over little data. Stiffness there is cut to a
  quarter of the measured for the partials above the first ("less stiff than measured", `PJ_PIANO_TOPHARM` 0.75,
  src/piano.cc:613-617); the bridge's give is multiplied up to 4.8 above 800 Hz (`PJ_PIANO_TOPBRIDGE`,
  src/piano.cc:803-812); extra losses `TOPH2` 1.6 and `TOPUP` 1.5 (src/piano.cc:627-636); the felt's stiffness at the top
  is a product of seven factors (the table at src/piano.cc:86, then x 0.3 at :133, x 0.5 at :140, x 1.5 at :171,
  x 1.04 at :185, x 1.04 at :191, x 1.01 at src/pianoinst.cc:196-197). The recordings gave nothing above G#5
  (research/piano.md 11: "nothing is known above G#5"). TODO.md:86 still has "Piano: the top octaves' samples and
  `PJ_PIANO_TOP2LOW`, to be heard" (under "Carried from earlier ... not looked at again"). The owner asked for `TOP2LOW` (2026-11-28) and `TOPHARD` (2026-11-29) in words;
  the TODO line says the result was not yet heard.
- [code] (medium) The action's knock is drawn, and the computed one is switched off. Four fixed resonances (260, 640,
  1150, 2300 Hz, the same for every key and for three pianos), "pearls" on the note's sub-octaves (f/2, f/4, f/8) and
  a noise tick, all "by ear" (src/pianoinst.cc:219-233, 419-455). The knock computed into the board at the key's own
  bridge point exists and is set to 0 (`PJ_PIANO_KEYKNOCK`, src/piano.cc:228: "through the board: weak"). The pearls
  deliberately add tones an octave, two and three under the note; the header says they come in "from C6, fully from
  C7" (src/pianoinst.h:110-111) and the code brings them in from C5, fully from C6 (src/pianoinst.cc:431).
- [note] (medium) The bass break (E2 / F2) is an open fault. handover.md "The grand's bass break": a 2-3 dB step in
  the strings' force "not explained"; F2-G2's fundamental about 20 dB weak at the close pair; E2's fifth partial 5-7 dB
  over its neighbours' ("it is the board at the top of the bass bridge"); research/piano.md 11 "Still open" has the
  weak F2-G#2 fundamentals too; IDEAS.md: "The nap over the wound keys jumps". The knobs made for it all default to
  no effect (`PJ_PIANO_BREAKEVEN` 0, `BREAKBLEND` 0, `STRIKE20/21` 0, `KV21..52` and `KVBASS` 1: src/piano.cc:105-108,
  198, 342; src/pianoinst.cc:178). src/piano.cc:97 points to "research/piano.md, 12", which does not exist
  (handover.md:69 asks for it to be written). Not checked by measurement.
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
- [code] (medium) The bass's "bloom" is drawn. Each upper partial of the keys under E3 is let out through the bridge
  after its own delay, most 15-60 ms, one in three 80-220 ms, drawn per key and partial (src/piano.cc:651-664,
  1515-1530), "as a bell's". The string is not changed, only how much of it leaves, so it is an envelope on the
  output; it is skipped when the string was still ringing (src/piano.cc:1133).
- [note] (medium) Recorded test failures, said to be old: "the pedal let go, the dampers land (-23.9 dB under the
  chord, the test wants 25-40)" and "MIDI 21 at 127 rings brighter for its stretch (2-5 kHz +7.3 dB ...)" (IDEAS.md
  "Tests already failing"; handover.md "Tests at the end"), and the real-time margin under load. The first follows
  from a by-ear choice the test was not moved for (`pedalUp` 1.6, "a little louder than the landings' and the knock's
  own physics give", src/piano.h:117-119). The second is tested at `PJ_PIANO_LONG` 0.7 (tools/test.py:1335-1346) while
  the default is 0.15 (src/piano.cc:229); MANUAL.md:734 still says 0.7. Not re-run by me.
- [note] (medium) What the fit covered: the first 0.55 s of notes A0 to G#5 of two recordings, hammer speeds unknown
  (research/piano.md 11). Left by the notes: the treble (keys 49-60) 2-15 dB brighter than both recordings at 1-4 kHz
  ("the ear's choice over the fit"); the third partial below middle C 5 dB over; A1-G#2's partials 3-7 some 10 dB
  over; A0's stiffness "a guess". The damper's time is "from memory, not measured" (src/piano.cc:216-217).
- [code] (medium) The soundboard above 2.3 kHz is statistical. The 96 broad resonances have each key's share drawn
  as smoothed random numbers and radiate from the patch under the key (tools/pianoboard.py:269-300, numpy's
  generator); the plate's own resonances from 250 Hz up are made up to 3 times broader than computed (`EVEN`,
  tools/pianoboard.py:36, 342-347); full radiation is forced from 120 Hz where a bare plate would reach it near
  1.3 kHz ("From where: fitted", tools/pianoboard.py:41, 248-258). research/piano_variants.md 3.1 notes that the
  model's modal density came out about three times the measured one and "should be checked ... before more is built
  on it". Deliberate and recorded, listed because most of a treble note's sound goes through this part.
- [note] (medium) The unisons, never judged by ear as such: 0.08 to 0.03 cents (src/piano.cc:234-235), "four to
  fifteen times inside" the bridge's locking bandwidth, so the strings move as one (Resonances.md 3.3); "Whether the
  grand should have more is a question for the ear" (Detuning.md 8); and the spread is widest in the bass while the
  bandwidth is widest at the top ("The code's spread runs the other way", Resonances.md).
- [code] (low) Smaller fudges on physical constants: the pitch's rise at a loud blow x 3 in the bass because "the
  core's stretch alone gives E1 under 3 cents" (`PJ_PIANO_GLIDEBASS`, src/piano.cc:750), capped at 3 % (:1544); upper
  partials' loss x 1.5 from the mid-bass up (`hiDecay`, src/piano.cc:638, src/pianoinst.cc:155); the restrike rule
  0.4^(0.1 m / length) (src/piano.cc:692); the lengthwise push's share "An estimate, not a measurement"
  (src/piano.cc:762); the hammer falls back under a constant 30 m/s^2 (src/piano.cc:1710), the action itself (let-off,
  repetition, back-check) is not modelled.
- **[fixed 2026-12-02, see Status: 2.11]** [inferred] (medium) A NaN is not fully cleared. `PianoModel::resetAir` (src/pianoinst.cc:283-291) resets the strings,
  the honky-tonk's filters and, since 2026-12-02, the high lift. It does not reset `loud_`, the action knock's
  resonances, the pearls, the tick's filters, the floor's modes or the breath's filters. One non-finite sample makes
  `loud_` NaN for good (src/pianoinst.cc:391); the next foot stroke scales by its square root (src/pianoinst.cc:500),
  the floor's modes become NaN and never decay, and the instrument would be reset every block: the fault the last
  commit describes for the high lift. Needs a NaN first and a piece with the pianist's foot; not reproduced.
- [code] (low) Guards that show where it was fragile: the board's resonances under the strings' load are clamped to
  0.5-2 times their squared frequency and their loss to 0.35 w (src/piano.cc:970-972); `rearOwn` is "unstable from
  ~0.07", default 0.02 (src/pianoinst.cc:202); the damper's grip is snapped to 1 because "without this no string that
  had sounded ever came to rest again" (src/piano.cc:1392); Newton steps are a fixed count (src/piano.cc:1630, 1652).
- [code] (low) The strings behind the bridge are spread by `3 * std::sin(k * 2.399 + j)` cents (src/piano.cc:444): a
  sine used as a home-made scatter where the project's rule wants `Rng`. It is the only such place I found in this
  family's sources and tools. **[already fixed (rechecked 2026-12-03): src/piano.cc:464-466 draws them from `Rng` (seeded per piano and key), 3.67 c of `sym()`; no sine left]**
- [code] (low) Limits. A string has at most 176 modes (src/piano.cc:423); by my arithmetic with A0's stiffness 8e-5
  that ends A0 near 9.0 kHz, under the 10 kHz stated (not checked by running). Note-off velocity is not used: a
  damper falls at 0.12 m/s x 0.75-1.25 (src/piano.cc:1210). Pitch bend, mod wheel and aftertouch are not answered
  (right for a piano). Cost: 28-34 % of a core with the pedal down (research/piano.md 11), the test's limit is
  10400 ns a sample, half a core (tools/test.py:1118); two grand channels in a file run two models, the first on
  the bright piano (src/midifile.cc:949-968).
- [note] (low) Not yet heard or not tested: the pianist's breath is "off till heard" (`PJ_PIANO_BREATH` 0,
  src/midifile.cc:4153); the una corda was heard "ok" but research/una_corda.md 6 lists "Tests to write" and
  tools/test.py has none for it; its figures in dB are "our model's", no source gave any (una_corda.md 1).
- [code] (low) Disagreements. Dampers: the code and src/piano.h:21 give the top 17 keys none (`key <= 71`,
  src/piano.cc:219); MANUAL.md:722 says 18, research/piano.md 6 "Keys 71-88 have none". research/pedaling.md 7 says
  the model has no una corda (it has). src/piano.cc and src/pianoinst.cc read 129 different `PJ_PIANO_*` knobs;
  MANUAL.md names 8 of them, and nothing of the vowels, the bloom, the pitch's rise, the strings behind the bridge,
  the restrike, the knock or the hall's trims.

#### bright-piano (GM 2)
The grand's engine on a semi-concert grand's shorter, stiffer scale, firmer felt, its own board and a closer pair of
microphones (src/brightgrand.cc); it takes the grand's later voicing through `designFor`. Everything listed for the
grand holds except where said.

- [note] (high) Nothing of the real instrument is measured: "its scale, felt and board are derived ... and the
  brightness is set against the grand and [a SoundFont], not against a recording" (research/bright_grand.md 8 "Still
  open"). The board's loss x 0.7 is "a dealer's claim" (src/brightgrand.cc:80-82). The strings behind the bridge are
  the concert grand's shares, "its lengths not published" (src/pianoinst.cc:158-168).
- [code] (medium) Patches for level: a table of sixteen corrections along the keyboard, -5.0 to +4.5 dB
  (`kEvenDb`, src/brightgrand.cc:67), a velocity row "by hand" (src/velgain_data.h:20), and the treble bridge's lift
  set to 1.5 instead of 4.8 because "its top two octaves died in half the grand's time, plinking"
  (src/pianoinst.cc:146-149).
- [note] (medium) Left unchanged by the notes: "single low partials missing at some keys (C2's third, C5's third);
  E5-A#5 still fall to -20 dB in ~1.2 s against the grand's 1.6-2.2 s" (bright_grand.md 11); C5 and C6 sustain less
  than the grand's "against the makers' claims" (bright_grand.md 8).
- [run] (high) **[found 2026-12-04; a candidate, off until heard: `PJ_BRIGHT_GRANDWORK=1`, the grand's felt and treble hammers; below]** Its treble is duller than the grand's,
  its middle brighter. The share above 2 kHz in the first half second, velocity 100, dry, semitone by semitone: C4-G4 5-12 dB
  over the grand's, about equal at C5, from E5 up 5-18 dB under it (E5 -40 against -30 dB, G#5-B5 -34..-45 against -21..-31);
  `bright_piano`'s "brighter than the grand" fails on HEAD as in the tree (C3 -6/-4, C4 +7/+4, C5 -2/+1 dB). The grand's
  treble hammers (half as heavy, the felt steeper: the owner's "is ok", 2026-12-02) were withheld from it (`!bright`). With
  them (then `PJ_BRIGHT_TREBLE=1`) C5-G5 come to 1-8 dB over the grand, C7 +6; G#5-A#5 stay 4-8 dB under (its E5-A#5 die fast, below).
  Their levels moved (velocity 40: C6 +6.8, E6 +11.5, C7 +10.2 dB; 100: E5-G5 -3.3), so each key is played by the stroke that
  keeps its level, its own rows (`src/brighttrim_data.h`, `tools/pianotrim.py --bright`, now `PJ_BRIGHT_GRANDTRIM`). **[later 2026-12-04: by bright_grand.md 11's own measure (the share above max(1.5 kHz, 3.5 f0), G2-D6, velocities 35/60/85/115) the owner's shade was +1.2/+4.4/+3.3/+3.3 dB over the grand; against today's grand -1.9/-2.7/-2.7/-2.1. The treble hammers alone: -6.1/+0.4/+1.0/+1.3; the grand's hereditary felt alone: +2.8/+2.0/+0.3/-0.4 (C4 +13); both (`PJ_BRIGHT_GRANDWORK=1`): -0.0/+4.3/+2.9/+2.8, at 60 G2-E3/F3-B4/C5-D6 +3.8/+5.9/+2.3. Trim rows for all 88 keys.]**
- [run] (medium) **[looked at 2026-12-04]** Against the grand semitone by semitone above 2 kHz (first half second, dry), velocity 64: G2-E3 3-10 dB under it, F3-G4 2-15 dB over (the grand dips at B3-E4, -44..-46 dB), G#4-C#5 -8..+3; velocity 100 alike, smaller. The test's C3 -6/-4 is that tenor. The grand's hereditary felt on the bright piano (tried as `PJ_BRIGHT_RELAX`, removed) lifts every key about 6 dB, the tenor to -2..+2 but C4 to +13: not the shade the owner asked for. What dulls its tenor against the grand is still to be found (its stiffer scale's partials? the grand's 2026-12-02 low-felt and plain-hammer trims, `!bright`).
- [inferred] (medium) A test and the owner's wish pull apart. tools/test.py:1433-1434 wants the bright piano at least
  6 dB brighter than the grand above 2 kHz (median); bright_grand.md 11 then made the difference "a subtlety"
  (+1.2 / +4.4 / +3.3 / +3.3 dB at four velocities) at the owner's word. IDEAS.md lists "bright-piano: brighter than
  the grand (+7.2 dB median above 2 kHz)" and its real-time margin among the failing tests. Not re-run.
- [inferred] (medium) It is tuned by the concert grand's stretch table (src/pianoinst.cc:172) though its strings are
  1.5-2.6 times stiffer from G2 to C4 (bright_grand.md 11). The notes say the octaves were checked "2:1 within ~4
  cents"; the sawtooth of the table applies here too.
- [code] (low) From C5 up it has "the grand's strings" (src/brightgrand.cc:52), but those are the earlier formula's,
  not the concert scale's table that the grand itself now uses (`concertScale` is applied to the grand only,
  src/pianoinst.cc:166-171). The owner's voicing of 2026-12-02 (hammers 2 % lighter, felt softer low, harder high)
  is skipped for it (`!bright`, src/pianoinst.cc:193, 197). The action's knock is the grand's.

#### upright-piano
The grand's engine on a 121 cm upright's scale and board (src/upright.cc, tools/uprightboard.py), microphones behind
the open back.

- [run] (low) **[found 2026-12-04]** `upright`'s "notes clear" fails, on HEAD as in the tree: C1's clarity 0.52 (limit 0.6). From the grand's later work (b440894; `PJ_UP_GRANDWORK=0`: 0.61, C1 then 6 dB quieter): the pitch tracker reads a fourth up (+524 c), as the test's own comment warns for this small board; by its partials C1 is in tune. Not a fault found in the sound; the limit or the grand's work on C1 for the ear.
- **[fixed 2026-12-03 (b440894): the upright and the honky-tonk take it, PJ_UP_GRANDWORK=0 as before]** [code] (high) It did not get the grand's later work. `designFor` returns `uprightDesign()` as it is
  (src/pianoinst.cc:139-140), so the upright has none of: the nap's packing, the vowels, the bloom, the upper
  partials' shorter sustain, the pitch's rise, the restrike, the long strings' gain, the bridge's slower hand-back,
  the stretch table, or the owner's felt and hammer changes of 2026-11-28 to 2026-12-02. The bright piano was brought
  up for exactly this reason (bright_grand.md 10); no note records a decision for the upright. The two pianos
  therefore differ by far more than scale and board.
- [code] (medium) The dampers are not the upright's. The comment says they stand on the hammers' side, pressed by
  springs (src/upright.cc:45-52), but `damperSide` is read only in the old landing branch (src/piano.cc:1244), which
  the contact damper (default) never reaches (src/piano.cc:1206). In the contact model a damper holds by its weight
  (src/piano.cc:492-494), and the upright's heads are x 0.6 (src/upright.cc:49). Expected: a weaker hold than the
  grand's, where a spring would hold harder; not measured. **[looked at 2026-12-03: measured, a released note to -20 dB, dry, v90: E1
  375 ms (the grand 165), C2 310 (130), G2 215 (105), C3 95 (70), from C4 up within 30 ms of the grand. The
  upright's bass damps 2-3 times slower: as uprights are said to, their small spring-pressed felts on vertical strings
  weaker than a grand's heavy heads. Left; a spring's own law (a constant force, not the head's weight) not built]**
- [code] (medium) Estimates not fitted: the wound strings' stiffness, "estimates, to be fitted to recordings"
  (src/upright.cc:20-24); no upright recording was measured (the validation of research/piano_variants.md 3.4 item 6
  is not reported anywhere I found). From C5 up the strings are the grand's (src/upright.cc:44).
- [note] (medium) Radiation: the plan was both faces of the board and a wall 0.2 m behind as delayed, mirrored taps
  (piano_variants.md 3.4 item 3). Built: one pair behind the board; no wall or second face in tools/uprightboard.py
  or src/upright.cc (search).
- [note] (medium) Missing: the middle pedal's practice felt (planned in piano_variants.md 3.2 as a second spring; not
  in the code); the upright action's own behaviour (no repetition lever). The soft pedal is a 25 % slower hammer
  (src/pianoinst.cc:627, 633). The knock is the grand's four resonances.
- [run] (low) The lowest octave reads poorly: `-inst upright-piano -note 24 -secs 2` printed "C1 target 32.7 Hz:
  played 32.7 Hz (+2 cents) clarity 0.65 rms 0.0078; pitch wobble 102.9 cents, level wobble 111 %". The test allows
  it: pitch checked modulo the octave, C1 within 40 cents by its partials, clarity from 0.6 (tools/test.py:1349-1373:
  "the small board passes little of its first few partials, and the tracker can read a sixth off").

#### honky-tonk (GM 4)
The upright with every string of a key about 1 Hz off, some strings flat, worn hammers with tacks, then filters and
three delay lines for the case (src/pianoinst.cc:40-85, 261-279, 310-351). All of the upright's findings hold.

- [code] (high) Much of its character is filters after the microphones: +6 dB from 2 kHz, -6 dB from 6 kHz, a
  12 dB/octave roll-off at 7 kHz, the strings' modes cut at 9 kHz "no hiss", and the case as three feedback delays
  (8.2, 7.0, 1.75 ms, fed back 0.65). The pictures disagree: "its front off, miked close to the strings"
  (src/pianoinst.cc:311), "the closed case ... lid down" (src/pianoinst.cc:332-334; MANUAL.md "the lid down and the
  front on"), and the microphones are the upright's, behind the open back (src/upright.cc:62).
- [code] (medium) The worn hammers are not the notes' plan. Planned: K x 2-3, exponent +0.3, a flat 12-15 mm wide,
  wire loss x 1.5-2 (piano_variants.md 3.3). Built: K x 8, exponent -0.3, width x 1.0 and ring x 1.0
  (`PJ_HONKY_NARROW`, `PJ_HONKY_RING`: two knobs that do nothing at their defaults; src/pianoinst.cc:63-68, 78-81).
  The comment admits a narrow range: "no more: under ~1 the contact is unstable" (src/pianoinst.cc:45).
- [code] (medium) Borrowed level tables: its velocity row is the upright's, number for number
  (src/velgain_data.h:112-113), though its felt is 8 times stiffer; it has a per-key row of -7.8 to +7.0 dB
  (src/gmkeys_data.h:11) that the upright has not. Not checked whether that row was fitted to the model as it is now.
- [code] (low) The detuning is in hertz (1 Hz a string, capped at 20 cents), where piano_variants.md 3.3 argued that
  cents "is the better default"; the note was not brought up to date. The test's text says "~1.5 Hz"
  (tools/test.py:5194). The tacks are one half-sine knock, capped (src/piano.cc:1687); the planned tack as a second
  contact that may bounce, "the jangle", is not built (piano_variants.md 4).
- **[fixed 2026-12-03 with the grand's later work (b440894): it knocks]** [code] (low) It has no action knock: `actOn_` is set for the grand, the bright piano and the upright only
  (src/pianoinst.cc:219-220), so the upright loses its knock when it becomes the honky-tonk.

#### electric-grand (GM 3)
The grand's strings, hammers and dampers on a short scale, on a rigid lossy support, read as the strings' force by a
pickup a key, then a tone circuit and an optical tremolo (src/electricgrand.cc).

- [note] (high) Only the first stage of the plan is built. The support does not move, so nothing passes between a
  key's two strings or between keys: the pedal brings no ringing along, yet with it down all 154 strings are computed.
  Not built (research/electricgrand.md 7.1 items 3 and 5; no such code): the bridge as a beam on its mounts, the
  preamp's own colour, a scatter of the pickups' gains, the chorus it was usually played through, an amplifier and
  speaker.
- [code] (medium) The tone circuit's gains are assumed: "the network's wiring is not legible on the scan", "The gains
  are assumed" (src/electricgrand.cc:136-153). Bass, middle and the brilliance switch are set once in the constructor
  (src/electricgrand.cc:130-133) and no player or controller moves them; only the treble follows the brightness knob
  (src/electricgrand.cc:325).
- [note] (medium) An open misfit: in MIDI 57-80 the recordings have about 5 dB more at 2-4 kHz than the model, which
  "no hammer stiffness ..., strike point ... or wire loss reaches"; "Left unfitted" (electricgrand.md 3.4; MANUAL.md
  says the same).
- [code] (medium) The hammers are the concert grand's felt x 1.5, and x 0.03 in the low bass (33 times softer, to fit
  band levels; src/electricgrand.cc:45, 76, 83), where the instrument's manual names urethane and leather; which it is
  stays an open question (electricgrand.md 8). Since they start from `grandDesign()`, they carry the grand's by-ear
  voicing of its own keys (the factors listed under the grand's top octaves) [inferred].
- [note] (medium) Estimated, not known: every string length but one, the tension (700 N), the gauges, the support's
  resistance ("to be fitted to recordings", src/electricgrand.cc:38), the pickup elements' capacitance
  (electricgrand.md 8 "Open questions", 7.2 "[calc, guess]").
- [note] (low) TODO.md:81: its level moved -4.0 dB since 2026-11-23, "to be looked at".
- [code] (low) Thin tests: 10 s of random playing, three notes within 15 cents, the speed (tools/test.py:1229-1241).
  Nothing checks the circuit, the tremolo, the dampers or the top keys' capacitor.
- [run] (low) `-inst electric-grand -note 21 -secs 2` printed "A0 target 27.5 Hz: played 27.6 Hz (+4 cents) clarity
  0.88 ...; pitch wobble 5.1 cents, level wobble 50 %"; note 33: "+3 cents ... level wobble 68 %". Given without a
  judgement: the level's wobble may be the free beating the model intends.

#### harpsichord (GM 7), harpsichord-8, harpsichord-full
One model: 4 choirs x 61 strings (8' back, 8' front, 4', 16'), each string one "key" of the piano's engine, plucked by
a springy plectrum that lets go at a fixed force, a cloth damper a string. `harpsichord` draws 8' + 8',
`harpsichord-8` the back 8' alone, `harpsichord-full` all four. The findings hold for all three.

- **[fixed 2026-12-03: its own boards, `tools/harpsichordboard.py`: a thin main board under the 8' and 4' bridges, the
  16' on its own strip by the bentside, each string on its own bridge; a crossed pair over the board; the old board
  with `PJ_HPSI_GRANDBOARD=1`. The other items of the quote (lengths behind the bridge, air, buff and lute, pedal
  instrument) stay open]** [note] (high) The recorded "largest known fault": "the soundboard is the grand's, each string on the bridge point
  of the piano key of its pitch and its share doubled ... with it the 16' has no board of its own. No lengths behind
  the bridge, no air in the case, no buff or lute stops, no jack's tick on the way back, no key knock, no pads for the
  registers in -live, no pedal instrument. Nothing is fitted to a recording" (research/harpsichord.md 9; the same in
  src/harpsichord.h:20-23). Verified: the shares are the grand's x 2 (src/harpsichord.cc:37, 137-140), the microphones
  the grand's, and a release only lands the dampers (src/harpsichord.cc:225-232).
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
- [code] (medium) No dynamics from velocity at all, as on the instrument and by design; the director's level instead
  moves the hands to the front 8' alone under 0.46 (src/harpsichord.cc:212-215). The two descriptions of that row
  disagree: it plucks 15 mm further from the nut, "rounder" (src/harpsichord.h:15-16, src/harpsichord.cc:88), and the
  player calls it "brighter and thinner" (src/harpsichord.cc:207).
- [code] (medium) The sustain pedal adds the 16' and the 4' (src/harpsichord.cc:211). A file that sends CC 64 on a
  harpsichord's channel gets a change of registration at the next pluck. TODO.md:18-24 keeps the question open.
- [note] (medium) Just intonation on the piece's tonic is the owner's choice ("use just tuning on harpsichord",
  harpsichord.md 9), so it is not a fault. Worth a line because the note records its price ("A piece that leaves its
  key meets the scale's wolf intervals (D-A is 40/27, 22 cents narrow)"; E -13, A -15, B -11 cents against the equal
  temperament of the others) and because the tonic is guessed from the notes when the file has no key signature.
- [code] (medium) The quill's "snap" is drawn: at the let-go the modes from the string's 6th to 16th partial up are
  kicked with 14 samples' worth of the release force, more above the 80th partial (`PJ_HPSI_SNAP`, `_TILT`;
  src/harpsichord.cc:98-117), "by ear 2026-11-25" (whose ear is not said; the re-pluck's comment names the owner).
- [inferred] (low) Short notes. Only `harpsichord` has a stroke hold (20 ms; src/instruments.cc:218 compares the whole
  name), so `harpsichord-8` and `harpsichord-full` have none; the note gives 3-11 ms from key to sound and 27 ms for
  the full bass (harpsichord.md 9), and a release erases the jacks still on their way (src/harpsichord.cc:230-231).
  Expected: in full registration the shortest bass notes can lose their later rows. Not run.
- [code] (low) Guesses and shortcuts: the 16' scale "a guess" (src/harpsichord.cc:50); the plectrum's numbers are a
  plastic tongue's only (harpsichord.md 7); the strings nobody plays keep their overtones only to 5 kHz, and rows
  switched off are not computed, both for speed (src/harpsichord.cc:155-159, 180-184); the lengthwise modes take
  steel's stiffness for the brass strings too (src/piano.cc:745, 756 against src/harpsichord.cc:76); the jack's head
  is 8 g because with less "a bass string threw it off again and again" (src/harpsichord.cc:131-135).
- [code] (low) Limits: F1 to F6, other keys folded by octaves ([run] `-inst harpsichord -note 26` printed "D1 target
  36.7 Hz: played 73.6 Hz (+1205 cents)"); all four choirs under dense playing 36 % of a core (harpsichord.md 9), the
  test's limit 16000 ns a sample, 77 % (tools/test.py:1554). The two 8' rows are in perfect tune with each other
  (Detuning.md 8).

#### clavi (GM 8), clavi-late, clavi-early
One model: 60 strings as modes, the tangent as a moving end of the string, the release onto the longer, yarn-damped
string, two pickups, then each model's electronics (the middle model's tone switches from a computed network, the
late model's the same from a lower source, the early one two soft-clipping stages), a wah and an envelope filter.

- [code] (high) A key struck again under the hold is silent. `strike` returns at once for a key that is down
  (src/clavi.cc:201), and with the hold on a note-off does not release (src/clavi.cc:529-534, "the hold keeps the
  tangents down"). A file with CC 64 on a clavi's channel loses every repeated note while the pedal is down. From
  the code; not run. **[fixed 2026-12-03: run, it was so (eight C4s under CC 64: one stroke dying away). A key the hold
  keeps down, struck again, has its tangent let go and brought down 15 ms later, the string ringing on under it
  (struck in the same instant the tangent's bend went in twice, 17 dB too loud); now eight strokes, their highs
  -27..-42 dB against the first's -44 (repeats without the hold, as before byte for byte: -35..-45). Heard 2026-12-03: "these sound good"]**
- [note] (high) The pickups' comb does not fit the recordings: "The recorded comb's first gap is at partials 5-7,
  the model's at 7-8, and the recording has no second gap near partial 11"; 8.6 dB rms over partials 1-16; "Decays:
  not fitted" (research/clavi.md 13). The string lengths are estimated, only one is published (src/clavi.cc:30-36).
- [code] (medium) A file's controllers mean other things here: pitch bend rocks the wah, channel pressure bends the
  held notes up to 10 cents (src/midifile.cc:7595-7601; src/clavi.cc:562-563). A General MIDI file's pitch bends on
  program 8 do not bend the pitch. The mute slider is reachable only by an environment knob (`PJ_CLAV_MUTE`,
  src/clavi.cc:561): no controller or plan moves it.
- [code] (medium) The strike is prescribed, not a contact: the string's end moves 1 mm along a raised-cosine ramp in
  1 mm over the key's speed and stays (src/clavi.cc:248, 340-350). So there is no bounce of the key (the buzz of
  clavi.md 3.2), no sticky tip, no worn rubber, and the low partials are the same at every velocity; the velocity row
  (-18.5 dB at velocity 8, src/velgain_data.h:22) shows how far its own response is from the General MIDI curve.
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
- [note] (medium) Missing after the instrument: the amplifier it was played through (clavi.md 9 names a tube combo as
  the usual one; the plan's last line of 10.2), and the hum the notes describe (7.5). The output is mono.
- [code] (low) Guesses: the frame's knock "a guess at its resonances" (src/clavi.cc:52-54); the late model's second
  stage "an assumption" (src/clavi.cc:474-478); the early model's two-magnet pickups are not modelled (clavi.md 11).
- [code] (low) Fragile draws: "one set in ten puts E2's beat ~20 c flat; 4244's is a set like the old generator's"
  (src/clavi.cc:66-68). The seed is picked to avoid a set that detunes a key by 20 cents.
- [code] (low) The tone switches are tabulated "at 48 kHz" (src/clavtone_data.h:2): at another rate they would be
  wrong. `resetAir` does not reset the swept filter's frequency (src/clavi.cc:306, 499): with the envelope filter on,
  a NaN could stay [inferred].
- [run] (low) Keys outside F1-E6 are refused alone: `-inst clavi -note 24` and `-note 92` printed "-note: the clavi
  plays MIDI 29..88"; the player drops them (src/clavi.cc:520).

#### dulcimer (GM 16)
A hammered dulcimer as a design of the piano's engine: courses of two or three steel strings, light hard hammers, no
dampers, played by the pianist's player (src/dulcimer.cc).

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
- **[fixed 2026-12-03, the decay comment: src/dulcimer.cc's header gives what is measured with the new box, to -30 dB
  3.8 s (G2-F#3), 2.6, 2.2, 1.2 s (G5-A6); the box is researched (Christensen et al. 2012, Canfield and Rossing
  1994), the scale, hammers and losses still estimates]** [note] (medium) Everything is an estimate ("[est]" on each line of chromatic_percussion.md 7; "not yet checked
  against the literature or recordings", MANUAL.md): the scale, the hammers (the grand's felt stiffness x 6, so the
  grand's voicing along the keyboard comes with it, src/dulcimer.cc:48), the losses "set by ear in two steps". The
  code's comment on the decay (2.5 s at the bottom, under a second at the top, src/dulcimer.cc:55-56) is not what the
  note measured (5 s, 2-3 s, 1.1-1.6 s, "uneven from note to note").
- **[re-measured 2026-12-03: the trim +26.2 dB (tools/levels.py's measure: the box radiates ~9 dB less than the
  grand's board), the key row refitted by tools/gmcompare.py keys, -10..+10 dB, its shape 2.9 dB rms against the fonts
  (was 2.7)]** [code] (medium) Level patches: a per-key row of -9.6 to +10.0 dB over 49 keys (src/gmkeys_data.h:23), a trim of
  +16 dB (src/levels_data.h:85).
- [inferred] (medium) Missing playing: rolls, a concert instrument's damper pedal (the header names a concert
  cimbalom's compass, src/dulcimer.cc:5-6), courses divided by a bridge. The hammers move at the piano's speeds, 0.35
  to 5.35 m/s (src/pianoinst.cc:612-615).
- **[fixed 2026-12-03: one compass, 43..93, in the registry, the header, the player (from the registry) and the
  board; the key table keeps the General MIDI probe's 48..96 as played (94..96 are folded keys); `-note 36` now says
  "the dulcimer plays MIDI 43..93"]** [code] (low) Four compasses: G2-A6 in the header and the player (43..93), 36..108 in the registry
  (src/bassinst.cc:165), 48..96 in the key table. [run] `-inst dulcimer -note 36` printed "C2 target 65.4 Hz: played
  130.9 Hz (+1202 cents) clarity 0.99 ...; level wobble 45 %". The pianos' +1 dB shelves at 1 and 3 kHz apply to it
  (src/pianoinst.cc:211 excludes only the harpsichord). Tests: three notes within 10 cents and random playing
  (tools/test.py:1497, 1514).

#### Across the family
- [code] One engine and one base design. Every design starts from `grandDesign()`; what a design does not overwrite
  is the concert grand's, including values the owner set by ear for the grand's own keys (the electric grand's and the
  dulcimer's felt, the upright's and bright piano's strings from C5 up, the harpsichord's and dulcimer's board).
  Three boards exist (the grand's, the bright piano's, the upright's); the harpsichords and the dulcimer borrow the
  grand's.
- [code] The later work reached the grand and the bright piano only (`designFor`, src/pianoinst.cc:136-208); the
  upright, the honky-tonk, the electric grand and the dulcimer stand on the engine of 2026-11-15 to 11-21.
- [code] Levels are held by tables on top of the models: velocity rows (grand, bright, upright, honky-tonk, electric
  grand, clavi), per-key rows (electric grand, honky-tonk, harpsichord, clavi, dulcimer), the bright piano's own
  key table, trims from -9.4 to +26 dB. TODO.md:60-64 keeps open that the grand, the reference of all levels, rose
  7.4 dB and "1.1 dB of the piano's rise ... has no cause found".
- [code] Pedals: no middle pedal and no half pedal on any of them; the soft pedal on the grands and uprights only;
  the harpsichord and the clavi give CC 64 their own meaning.
- [code] Random numbers: the sources and tools of this family draw from `Rng` or numpy's generator; the one
  home-made scatter found is the sine at src/piano.cc:444. The waveform rule does not apply (nothing here shapes a
  period); the pearls add sub-octave tones on purpose.
- [code] Sample rate: modes stop at 0.45-0.47 of it and the filters are computed from it, except the clavi's tone
  switches (48 kHz tables). All are registered at 48000.
- [code] Tests check pitch modulo the octave for the three pianos and allow 15 cents (tools/test.py:1110,
  1370, 1403); the electric grand, the dulcimer and the two extra clavis have little more than "does not blow up".
- [inferred] Documentation lags the code for the grand most (MANUAL.md's grand section, research/piano.md ending at
  section 13 with section 12 missing), so much of what is patched there is recorded only in comments.

#### Not looked at
- src/pianoplan.cc beyond its header (the pedal planner, off unless `-pianist`), `planSoftPedal`, `planFoot` and the
  breath in src/rideplan.cc, the director's harpsichord rolls and touch (src/director.cc:908-1100).
- The board data headers and the insides of tools/pianofit.py, pianokeys.py, brightboard.py, uprightboard.py,
  clavtone.py beyond their heads; whether the per-key and velocity tables match the models as they are now.
- src/plate.h/.cc: it is the cymbal's plate and belongs to another family; only its head was read.
- research/pedaling.md 1-6, research/harpsichord_clavi.md 2-5, research/electricgrand.md 2-6, research/clavi.md 3-10
  in detail (read: the "as built", "fitted" and "open" parts), Pocket.md.
- No test was run and no sound rendered to a file; the levels, tunings and decays quoted are the notes' own.

## 5. Electric pianos, tuned percussion, pitched percussive programs

### 5.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| electric-piano-1 | C1..C8 | +28 (C8) | 25 | 31/26/24 | 3.04/2.47/1.03 | -3 | -0 | 1.01 | 1.01 |
| electric-piano-2 | C1..C8 | -5 (F#5) | 22 | 14/13/6 | 2.01/3.37/1.74 | -4 | -0 | 0.36 | 0.36 |
| celesta | C3..C8 | +0 (D#3) | 12 | 33/24/18 | 3.75/1.02/1.00 | -4 | -1 | 1.54 | 1.54 |
| glockenspiel | A5..C8 | +0 (D#6) | 4 | 17/18/19 | 1.03/1.02/1.02 | -4 | +0 | 0.82 | 0.87 |
| music-box | C4..C8 | +0 (D#4) | 16 | 8/8/8 | 1.00/1.00/1.00 | -4 | -0 | 1.68 | 1.68 |
| vibraphone | F#3..D#6 | +0 (F#3) | 11 | 24/25/28 | 1.05/1.05/1.03 | -4 | -1 | 1.19 | 1.19 |
| vibraphone-25r | F#2..D#6 | -1 (A2) | 7 | 27/30/26 | 1.09/1.07/1.06 | -4 | -1 | 0.70 | 0.70 |
| marimba | C2..C7 | +2 (A4) | 29 | 18/21/17 | 1.00/1.00/1.00 | -4 | +1 | 1.31 | 1.31 |
| xylophone | F#4..D#7 | -3 (A6) | 5 | 17/18/17 | 1.00/1.00/1.00 | -4 | +1 | 0.89 | 0.94 |
| tubular-bells | F#1..F#5 | +2 (D#3) | 16 | 16/5/14 | 0.93/0.93/0.99 | -69 | -2 | 1.80 | 1.80 |
| timpani | F#1..A2 | +18 (C2) | 7 | 32/39/53 | 1.07/1.23/0.96 | -4 | +0 | 2.30 | 2.30 |
| kalimba | C3..D#6 | -2 (C4) | 11 | 30/29/29 | 1.00/1.05/1.01 | 18 | -0 | 1.37 | 1.37 |
| tinkle-bell | C1..C8 | -0 (D#5) | 18 | 25/33/20 | 1.26/2.98/1.51 | -4 | -0 | 2.04 | 2.17 |
| agogo | C3..C7 | -0 (C3) | 10 | 24/27/29 | 1.00/1.01/1.03 | -4 | -0 | 16.64 | 16.64 |
| steel-drums | C4..A5 | -2 (C4) | 4 | 27/27/26 | 1.12/1.12/1.71 | -4 | -0 | 3.44 | 3.44 |
| woodblock | C3..A6 | -0 (C3) | 4 | 28/31/30 | 1.00/1.00/1.00 | -4 | -0 | 7.52 | 7.52 |
| taiko | C4..F#4 | -44 (C4) | 2 | 24/30/15 | 1.24/1.00/1.11 | -4 | +0 | 1.24 | 1.50 |
| melodic-tom | C2..C6 | +6 (C2) | 15 | 30/30/30 | 0.97/1.00/1.01 | -3 | -1 | 1.61 | 1.61 |
| synth-drum | C2..C6 | +1 (C2) | 11 | 30/29/28 | 0.98/1.01/1.00 | -4 | -0 | 2.14 | 2.14 |
| reverse-cymbal | none read |  | 21 | 5/10/10 | 1.00/1.00/1.00 | -3 | -17 | 0.05 | 1.00 |

- **electric-piano-1**: off by 10 c or more: F#1 -12, A6 +11, F#7 +16, A7 +23, C8 +28; steps between neighbours: C4 to D#4 -7 dB, F#5 to A5 +7 dB, A7 to C8 -7 dB; C4 alone: a harder key softer: 112 to 127 -4 dB; a standing offset of -60 dB re full scale in the room.
- **electric-piano-2**: steps between neighbours: F#1 to A1 -9 dB, A1 to C2 +9 dB, C3 to D#3 +10 dB, A6 to C7 -6 dB, A7 to C8 -9 dB. **[measured through `-play` 2026-12-03 (its key row in force, dry, E1-E4 at 90, each key's loudest 50 ms): every step within 6 dB; the largest a dip at B2 (-37 dB between -32 and -31). The survey's +-9-10 dB were `-note`'s, without the row]**
- **celesta**: steps between neighbours: F#4 to A4 +8 dB.
- **glockenspiel**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[looked at 2026-12-03: C3-C5
  are under its compass (G5-C8); in it, the first 30 ms' centre v30 -> v127: G5 2698 -> 3034 Hz (+12 %), G6 +14 %, G7
  +0.3 % (a hard head's contact far shorter than the top bars' periods). Left]**
- **music-box**: velocity moves the level by under 10 dB (8, 8, 8); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[looked at 2026-12-03: a pin lifts every tooth alike, whatever the velocity; left as the instrument]**
- **vibraphone**: steps between neighbours: C4 to D#4 -7 dB, F#5 to A5 +7 dB. **[fixed 2026-12-03: through `-play` (dry, F3-F6 at 90) its F#5 and G#5 lay 7-9 dB under their neighbours, all from its key row (without the row the keys lie within -18..-21 dB): the sample sets' zones (F#5 -5.6, G#5 -5.5 against ~-2). The row smoothed over five keys (1 2 3 2 1), marked "by hand": the largest step 8.7 -> 2.7 dB, rms 1.1. The celesta measured the same way: within 2.7 dB, left. Not heard]**
- **marimba**: steps between neighbours: F#4 to A4 +7 dB; velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[looked at 2026-12-03: the centre is the tube-borne fundamental's; the bar's tuned overtone
  against it in the first 150 ms, v30/64/100/127: C3 -36/-35/-31/-28 dB (a harder stroke brighter, as it should), the
  xylophone's C5 -30..-28; but marimba C4's -48/-48/-52/-48, flat and very low: its 4th sits near the yarn mallet's
  contact null (a ~1.4 ms half-sine's first zero ~1.07 kHz). Then the hard strokes made to go through the yarn to the
  core (K x hardness^3.5, the hardness 1 + 0.35 v^3: x1.04 at 64, x1.35 at 127; full to C4, none from C5, where
  the yarn's contact is as long as the period and a firmer one lifts the fundamental itself, C5 +11 dB),
  the stroke hardness^-0.3 lighter; soft strokes as they were. At v30/64/100/127: C3 -36/-34/-25/-20 dB, C4
  -48/-52/-45/-41, F#3 -55/-41/-37/-30; levels at 127 C3 -1, C4 +2, F#4 +3.5 dB (`PJ_MARIMBA_VELHARD`,
  0 as before; `_KEEP`). The xylophone (hard heads) and the rest of the list not touched. Heard 2026-12-03: "these are good"]**
- **xylophone**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[looked at 2026-12-03: in its
  first 30 ms F4 884 -> 931 Hz v30 -> v127 (+5 %), F6 +2 %: the hard heads' Hertz contact (v^-0.2); C5's overtone -30
  -> -28 dB. Left: hard rubber or plastic has no yarn to go through]**
- **tubular-bells**: steps between neighbours: C2 to D#2 -8 dB, D#2 to F#2 +9 dB; start uneven over the keys: -83 to -4 ms (latest C1); a held note moves -7 dB from its second to its eighth second. **[looked at 2026-12-03: played directly every key sounds within 1 ms of its stroke (-40 dB of its peak), none early; no note is sent ahead for bells. On some keys the peak comes ~200 ms later (a bell's beating swelling), which a meter timing from the peak misreads. Left]**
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
- **woodblock**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[looked at 2026-12-03: its
  centre is its fundamental at every velocity and every stick (0.005-0.02 kg, K 2e7-5e7): the overtones (3.65, 5.34,
  7.91; T60 30-60 ms) radiate too little to move it, and at C4 a harder stroke is a little darker (3.65's -9 -> -15 dB
  re the fundamental). A voicing question for the ear (its overtones' levels), open]**
- **taiko**: off by 10 c or more: C4 -44, D#4 -44, F#4 -44. **[looked at 2026-12-03: an inharmonic drum, the comb misreads it (see Reading the table); left]**
- **melodic-tom**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); sounds before its first note at -63 dB alone; sounds before its first note at -71 dB in the room. **[2026-12-03: nothing before its first key now (the circuits' pre-key silence, 2.7); the velocity's colour open]** **[2026-12-04: now roto-toms (GM 118 below): silent before a stroke; the velocity's colour still small, +1..4 %]**
- **synth-drum**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); sounds before its first note at -58 dB alone; sounds before its first note at -66 dB in the room. **[2026-12-03: nothing before its first key now (2.7); the velocity's colour open]**
- **reverse-cymbal**: steps between neighbours: C7 to D#7 -13 dB; velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); start uneven over the keys: -4 to 732 ms (latest C7); a 60 ms note is 17 dB under a 1 s note.

**Reading the table.** Tubular bells are disturbed by their let-ring rule (approved), timpani and taiko are inharmonic so the pitch comb misreads them. Open by the meter: steel drums silent at F#1, A1, F#2, A2, F#3, A3; agogo and woodblock chord peaks of 16.64 and 7.52; no change of colour with velocity on marimba, xylophone, glockenspiel, music box, kalimba, agogo and woodblock, where a harder mallet stroke on the real things is brighter; electric piano 1 softer at 127 than at 112 on C4 (2.1).

### 5.2 Read in the sources and the notes

Read only. Nothing was rendered to a file and nothing was listened to. Runs of the ready binary
(five in all, none with `-o`) are quoted where they are used. Paths are under /home/jyrki/pajupilli.
"gmkeys" is `src/gmkeys_data.h` (each key's level against the reference SoundFonts), "velgain" is
`src/velgain_data.h` (each velocity's level against the General MIDI curve).

#### electric-piano-1 (GM 5)
A tine electric piano: per key a tine as one to three modes (the first also sideways), a one-mode tonebar, a hammer with a Hunt-Crossley tip thrown at the moving tine, a felt damper, a magnetic pickup evaluated analytically; then one harp circuit into one of five outputs (`preamp`, `suitcase`, `di`, `combo`, `leslie`).
- [run] (medium) **[measured 2026-12-03]** The soft end, dry, every other key E1..E7 at velocity 16 against 100: -22 .. -27 dB
  from F#1 to D6, even (the regulation of 2026-12-03), but -36 .. -52 from E6 up (and -18 at E1). The top keys' tips are the
  hardest already (maple, 120 MPa); at velocity 16 the 11 g hammer stays on the tine 1.34 ms at F#6 (two of its periods: the
  blow cancels itself, the tip moves 0.00 mm against 0.34 at velocity 100, contact 0.69 ms). The action's step score does
  not see it (per key, it reads each step's share, not the key's span). Physical as modelled; whether a real treble is this
  quiet at pianissimo is not measured. **[2026-12-04: a trial, off (`PJ_TINEPIANO_ALPHA=1.5 PJ_TINEPIANO_EVEN=1`, below):
  the top's soft blows from 54 to 10 dB off the hammer speed's line on average (keys 89-108)]**
- [run] (high) **[fixed 2026-12-03: the hammer's gap is what its blow covers in 15 ms, at most 1 mm, at least 0.1 (`PJ_TINEPIANO_FLIGHT`; the blow's speed unchanged): E1 at velocity 1 speaks (-69 dB, 20 ms after the key), velocity 10 sounds 19 ms after the key (was 60), A1 at 1 and 10 19/18 ms (was 98/51); from about velocity 30 nothing changes. Not heard yet]** E1 (key 28) does not speak at soft velocities when played directly. Ran `PJ_NOCAL=1 PJ_TINEPIANO_DEBUG=1 pajupilli -inst electric-piano-1 -seq "on 28 V wait 0.5 off 28 ..."`: for V = 1, 2, 4 and 6 the debug line was "tinepiano key 28: contact 0.00 ms, tip 0.00 mm (A/w 0.00)"; for V = 10 it was "contact 24.96 ms, tip 0.22 mm". Keys 21, 33, 36, 40, 45, 48, 60, 72 and 96 at velocity 1 all made contact. [inferred] cause: the hammer starts 1 mm under the tine's swing (`src/tinepiano.cc:338`), flies at the key's speed times a per-key factor `action` (`:339`), and is given up after 0.1 s (`:396`); the speed has a floor of 0.03 m/s (`:542`) and `action` may be as small as 0.05 (`:276`). In `-play` the key table raises this key's stroke (+10.0 dB), so there it would be expected to fail only at the very softest written velocities; live playing has no such help (`src/ensemble.h:122-124`).
- [inferred] (medium) **[fixed 2026-12-03 with the item above: at most ~20 ms (15 ms of flight)]** The same 1 mm flight is part of every note's start: a soft note is expected to sound late by 1 mm divided by the scaled hammer speed (33 ms at 0.03 m/s with `action` 1, longer on keys with a small `action`), so the delay depends on velocity and on the key. No note records this; I did not measure it (the measuring process has the starts).
- [inferred] (medium) **[not so, run 2026-12-03: the remap now gives up what the hardest stroke cannot reach evenly over the dynamics; key 24 in `-play` (`PJ_LINES=0`) spans -45 dB at velocity 8 to 0 at 127, -26 at 32, -13 at 64, -6 at 96, no plateau. But the run found a hole in the model itself, next item]** In `-play` the lowest octave loses its dynamics. gmkeys gives keys 21 to 25, 28 and 32 +10.0 dB, the table's limit (`src/gmkeys_data.h:12`). This instrument takes the table as a remapped stroke, not as a gain (`src/ensemble.cc:400-411`, `src/instruments.cc:296-307`). The General MIDI curve has only +5.0 dB above velocity 90 (33.3 log10(127 / 90)), so on those keys every written velocity from 64 up is struck at 127 (my arithmetic from `velocityRemap`; not run). Expected: the bottom notes always at full bark from mezzo-forte up.
- [run] (high) **[found 2026-12-03]** A hole in the touch at E3 (key 52), and steps at its neighbours: the hammer's single contact
  lasts about the tine's whole period there (6.3-7.6 ms at 165 Hz) up to velocity ~85 and takes back what it gave: the tip
  ends at 0.49-0.53 mm from velocity 40 to 80 (its neighbours: key 50 1.0-2.8 mm, key 54 2.0-3.5), then at velocity 90 the
  contact is 4.1 ms and the tip 2.9 mm: +15 dB and harmonics 2-4 +32 dB in one step (`PJ_TINEPIANO_DEBUG=1` prints each
  blow's contact and tip). Not a rebound (`PJ_TINEPIANO_RETREAT=10` changes nothing). Raw (`PJ_NOVELGAIN=1 PJ_NOGMKEYS=1`,
  `-play`) key 52 stays at -17 dB from velocity 40 to 104 and leaps to 0 at 112; key 51 leaps 11 dB between 64 and 72. The
  action's calibration blows once at 1 m/s and cannot see it. The real instrument's contact is long too (6.4 ms, research/
  tinepiano.md 2), so whether the hole is the felt (Shore 50 from key 51, `tipE`), the hammer's 11 g or the action is open.
  **[fixed 2026-12-03: the strike line regulated per key, as a technician does (research/tinepiano.md 3.6: "per-key strike
  error is a real flaw", keys that "don't sustain or bark"). At construction each key plays test blows at velocities 8 ..
  127 and an accent's 1.5 x, the hammer as in play (its fall, a second contact by the returning tine: keys 46-53 lost tip
  at the accent through it), the action calibrated at each try; the tip must grow at each step by at least 0.4 of the
  hammer speed's own step in dB, else the strike point moves 0.005 of the tine's length at a time, nearest first, to 0.04
  (`PJ_TINEPIANO_REGULATE`; `PJ_TINEPIANO_DEBUG=1` prints each move). 18 keys move, E3-F#3 to the limit (0.505 -> 0.465);
  53 and 55 still under the mark (0.37, 0.29). Over keys 28 .. 88 in play, velocities 8 .. 127, the worst step's share
  went from -1.79 (E2), -1.17 (E3), -0.70, -0.50 to 0.41 at least. The hammer stays 11 g (8 g also removes the hole but
  halves the measured 6.4 ms contact). The key row refitted (only it: the emit's other rows differ from the table's).
  `-play` keys 40-68: the largest neighbour step at velocity 96 / 127 15.5 / 16.7 -> 8.7 / 6.4 dB (E3 at 127 was 16 dB
  under its neighbours); E3 in a phrase grows with the touch (60 -31, 80 -28, 96 and 110 -26 dB; was 96 -25, 110 -28).
  Left: the soft end still uneven key to key (velocity 16-48 sd 6 dB, 12-14 dB between some neighbours, as before),
  where only the 1 m/s calibration evens the touch. Not heard]**
  **[2026-12-04: the soft end's cause found, a trial built, off. Where the contact outlasts the period a soft blow's
  yield hangs on its phase (C4 5-7 ms against 3.8 ms; key 59 at velocity 32 leaves 0.20 mm, 58 0.78): dry, every key
  E1..E7, the largest neighbour step 21 / 16 / 12 dB at velocity 8 / 16 / 32. The contact law's alpha 2.8 is Sonderbo's
  piano-felt figure; a solid neoprene edge on a round tine is Hertz's crossed cylinders, 1.5 (`PJ_TINEPIANO_ALPHA`, its
  stiffness kept at 0.3 mm, `PJ_TINEPIANO_C0`). With it, `PJ_TINEPIANO_EVEN=1` regulates each strike line also for the
  soft end (velocity 8 .. 70 near the line through the 1 m/s blow: research/tinepiano.md 12.1 "maps linearly"; of the
  points that still grow at every step the nearest within 2 dB of the evenest): detrended sd at 8 / 16 / 32 4.6 / 4.3
  / 3.1 -> 2.8 / 2.2 / 2.0 dB, the largest steps 21 / 16 / 12 -> 13 / 8 / 7; soft blows ~3-10 dB louder (the velocity
  table fitted without it), the loud end's colour moved in C4-C6 (level rms 2.2 dB, the share over 1.5 kHz rms 9 dB).
  The regulation alone, at alpha 2.8, does not even the rendered level (sd unchanged). Kept off until heard
  (listen/ep1-soft-even-trial-*.wav)]**
- [inferred] (medium) **[fixed 2026-12-04: it puts one there. The model's own step 50 -> 51 is +1.8 dB at velocity 100
  (dry, A-weighted); the row (refitted since: key 50 -0.4 among -7 .. -10, 7.7 dB to key 51) struck key 50 8 dB harder.
  The row smoothed over five keys, 1 2 3 2 1, as the dulcimer's and vibraphone's: its largest neighbour step 7.7 -> 3.6
  dB, rms 2.65 -> 1.10; in `-play` key 50 -30 -> -33 dB beside -32 / -32. Not heard]** The same table has a step of 5.3 dB between key 50 (+1.6) and key 51 (-3.7), exactly where the hammer tip changes from the softest neoprene zone to the next (`src/tinepiano.cc:95-96`). Either the table cancels a level step the model has at the zone border, or it puts one there. As a remapped stroke it also changes the bark between these two neighbours. The pickup gap steps likewise at keys 43 and 85 (`:233-234`).
- [note] (high) **[2026-12-04: MANUAL's list brought up to date. Two of them left out on purpose, by measure: the rail's
  sympathy (a tine moves as a sine at its f0 and no other tine lies within f0/Q of it; the harmonics are the pickup's,
  electrical), the pickups' crosstalk (research/tinepiano.md 6.2's -50 dB, nearly linear: in phase with the key's own
  fundamental, +0.05 dB). Still not built: the tine against the pole or the damper at ff, the damper's snap-back, a
  near-tuned tonebar, and (new on the list) the 88's top section through its 4.7 nF (research 6.2: the groups' sizes
  there do not add up, 13 coils for 15 keys)]** Recorded as not built, `MANUAL.md:929-931` ("Not yet"): sympathetic ringing through the rail, the pickups' crosstalk, the tine against the pole or the damper at ff, the early models' damper snap-back, a near-tuned tonebar. [code] still true: no term couples one key to another (`src/tinepiano.cc:368-451`) and there is no obstacle at the tip. The same line's last item (amplifiers for the passive model) is stale: the combo and the rotary cabinets are built.
- [code] (medium) A patch at the root of the action: at construction a test blow on each key sets `action` so that a 1 m/s blow leaves the same tip speed on every key (3 m/s, less below C3), clamped to 0.05 .. 5 (`src/tinepiano.cc:246-277`). The hammer's speed is then 0.03 .. 1.6 m/s times that factor (`:540-542`), where the research table asks for "0.5-4 m/s from velocity 1-127" (`research/tinepiano.md` section 11). The notes list "Hammer effective mass and key-to-hammer ratio; velocity to hammer speed curve" as open (section 14).
- [code] (medium) **[partly fixed 2026-12-04: the felt presses the tine off its rest as it lands (its leaf spring's
  0.03 N in the bass to a fifth at the top against the tine's stiffness: ~0.1 mm at E1; `PJ_TINEPIANO_FELT_N`), a step
  through the pickup ~30 dB under a released bass note, ~50 under a middle one; it lifts before the hammer arrives
  (the loss at once, the push over its 4 ms: a re-struck key no longer lost 4 ms of damping, -3 dB in the treble, had
  it been at rest). Half pedal: CC 64 from 38 to 76 leaves the felts on, lighter (`PJ_TINEPIANO_HALFPEDAL`): E3 0.3 s
  after the key -49 / -39 / -2 dB, pedal up / half / down. Open: the action's acoustic noises, the partial contact on a
  fast repeat. Not heard]** The release is a plain extra decay on all modes of the key (`src/tinepiano.cc:411-416`). The damper's push on the tine ("a small step through the pickup", `research/tinepiano.md` section 7), the partial-contact state on fast repeats (section 12.1 item 3) and every acoustic action noise (key, hammer return, pedal rod: section 7) are absent. No half pedal: the pedal is on or off at 64 (`src/performer.h:50`).
- [code] (medium) **[2026-12-04: left one-way, with a reason: the fundamental's Q is Shear's measured one, the bar's
  loss already in it; a two-way bar far under the note would add that loss again and pull the tuning a few cents,
  both then refitted. Worth it only with the near-tuned bar (Moog's exchange), still not built]** The tonebar is one-way: the tine's root drives the bar and the bar's motion is added at the tip, but nothing pushes back on the tine (`src/tinepiano.cc:423-429`). Its frequency is the far-detuned table for every key (`:79`, extrapolated under key 39 at `:224`); `research/tinepiano.md` section 14 leaves "near-tuned ... or far-detuned" open, "probably both, per key and instrument".
- [code] (low) Simplifications inside a key: only mode 1 has the sideways twin (the plan: "2-3 modes x 2 polarisations", `research/tinepiano.md` section 12 item 2); modes 2 and 3 use mode 1's modal mass (`src/tinepiano.cc:204`); their decays are a drawn line, "30 .. 150 ms and 10 .. 50 ms" (`:194-196`; the note: "design, to fit"); keys A0 to D#1 use E1's tine length (`:56`; the note section 2: "A0 tine length unverified").
- [note] (medium) **[measured 2026-12-04, none needed: the pickup's bell (p 1.25) is smooth, its harmonics fall
  exponentially; above 24 kHz at fortissimo C8 -94 dB of the total, C7 -156, C6 and below under -260 (one period at the
  voicings' offsets, A/w 0.3 .. 3). Modes 2 and 3 reach it through a ~1 ms contact at C6, >= 60 dB under mode 1, their
  products folding near Nyquist]** No oversampling anywhere in the chain. The plan asked for the pickup at 2x (`research/tinepiano.md` section 12 item 4 says below about C4; `research/electric_pianos.md` section 7 says above about C6: the two notes disagree on where). [code] the pickup runs at the sample rate (`src/tinepiano.cc:431-438`), so does the power amplifier's tanh (`:520-521`). `Amplification.md` section 7 item 6: the tine piano's combo and the rotary's clip "run without oversampling. Their aliases were not measured."
- [code] (medium) **[fixed 2026-12-04: the pitch wheel bends the whole harp (each awake key's modes turned, their swing
  and decay kept; General MIDI's 2 semitones, a file's range read): +200 c at the top. The mod wheel turns the
  Suitcase's vibrato up to full (with the Leslies still their speed): its stereo swing 3.3 -> 7.2 dB; channel pressure
  adds as before. The header's words now match. Not heard]** Controls. Pitch bend is not answered (no use of the bend in `src/tinepiano.cc`). The mod wheel only switches the rotary cabinets' speed, in the `leslie` output (`:577`). The header says "the breath / mod wheel deepens" the vibrato (`src/tinepiano.h:144-145`), but the depth takes the breath control alone (`src/tinepiano.cc:575`), which `-play` sends only to organs (`src/midifile.cc:7567-7573`): the stereo vibrato stays at depth 0.5 and 4.5 Hz for a whole piece (`:570`). No soft pedal, no aftertouch.
- [note] (medium) Listening record, `research/electric_pianos.md` section 10 (2026-11-28): the preamp output "is good", both rotary settings "are great, too" (approved, not weaknesses). "The combo (new2) not remarked on." The `suitcase` whole (sagging power amplifier, a cabinet of three fixed filters: `src/tinepiano.cc:291-301, 515-522`) and `di` have no listening record there. Same section, "Not yet": the combo's speakers as physical, a solid-state chorus combo, the mix's chorus, phaser and spring reverb.
- [note] (medium) **[measured 2026-12-04: with its trim it reads -28.3 LUFS (tools/levels.py's measure), with the FM
  piano -28.7, the electric grand -28.5, the flute -28.3: at the common level; the change was taken up by the trims]**
  `TODO.md:81`: "Other large changes in our own level since 11-23, to be looked at: electric-piano-1 -8.0".
- [note] (low) Validation targets 6 and 7 of `research/tinepiano.md` section 13 (velocity series against recordings, the electronics against a circuit simulation) have no recorded result. `tools/test.py:1244-1275` checks fuzz, three notes within 15 cents, one bark figure at E2 and the cost.
- [code] (low) **[fixed 2026-12-04: the comments now say 11 g and the preamp, the dead line and `humEps_[3]` gone; the
  Suitcase's ripple at twice the mains (its reservoir's sawtooth, six harmonics, by the current drawn: ~83 dB under a
  fortissimo chord idle, ~75 during it; a tenth in the preamp; `PJ_TINEPIANO_RIPPLE`) and the lamp driver's tick at
  each edge of the vibrato's square (~0.3 ms, its peak ~79 dB under a fortissimo chord; `PJ_TINEPIANO_TICK`) built]**
  Disagreements: the comment "mass 8 g" beside a default of 11 g (`src/tinepiano.cc:240, 244`); the comment "(Jazz: the DI; ... else the DI)" where the code picks output 0, the preamp, and `di` is output 2 (`:139-140`); a dead line computing exp of a Q and overwritten (`:185-189`); `humEps_[3]` drawn and never used (`:303`, `:458`). The hum has the mains' 1st, 3rd and 5th only; the supply ripple at twice the mains and the vibrato lamp's tick (`research/tinepiano.md` section 12.1 item 4) are not built.

#### electric-piano-2 (GM 6)
Not a physical model: a six-operator FM synthesizer's factory electric piano voice, its 128 bytes played with an open reimplementation's integer arithmetic; one to three whole voices per key; outputs `di`, `combo`, `leslie`.
- [note] (medium) No listening record found for it in `research/electric_pianos.md`, `MANUAL.md:933-947` or `Amplification.md`; the owner's remarks of 2026-11-28 are on the tine piano's files. `Detuning.md` section 9: with the common detune scale "the FM piano" changes and "Nothing was listened to".
- [code] (medium) The unison is an invention on top of the synthesizer ("Unlike an FM synth", `src/fmsynth.h:14-16`): one voice below key 36, two below 48, three above, 1/7 Hz apart, each with its own level and envelope speed (`src/fmsynth.cc:254-258, 278-293`). Expected: a change of character at keys 36 and 48 (the level is evened by 1 / sqrt(n), `:273`; the beating is not).
- [code] (medium) Controls: the mod wheel does nothing on `di` and `combo` (`src/fmsynth.cc:443` only sets the rotary speed); the voice's own LFO and wheel vibrato are not read from the bytes (`unpack`, `:45-63`, stops at the algorithm and feedback); no aftertouch or breath; bend fixed at +-2 semitones (`:442`); 32 notes, the oldest released one stolen first (`:256, 266-269`); mono on `di` and `combo` (`:398-400`).
- [inferred] (medium) gmkeys is jagged for it: 5.4 dB between key 43 (+4.7) and key 44 (-0.7) (`src/gmkeys_data.h:13`). The table is applied as a remapped velocity, and on this voice velocity is "mostly the timbre ... the level only a few dB" (`MANUAL.md:940-941`): neighbours written alike are expected to differ in colour, and a level correction of several dB can hardly be made by velocity at all. It has no velgain row.
- [note] (low) `research/electric_pianos.md` section 6 still gives the plan "Electric Piano 2 = the tine piano model with ... two generators per key"; the code is the FM voice. `Amplification.md` section 6: its outputs are "never by style"; section 7 item 7 lists "a choice by style for the FM piano" as open.
- [code] (low) The hardware's converter, output filter and noise are not there: the line out is the arithmetic's sum (`src/fmsynth.cc:381, 399`). Nothing guards against aliasing of the modulated sines at 48 kHz.

#### celesta (GM 9)
Struck-bar engine (`src/bars.cc`): per key a uniform steel strip's five bending and two twisting modes, one air mode of a box coupled to it, a felt hammer solved against the plate's give, a damper and pedal, four case resonances.
- [note] (high) Fitted to one recording, on two notes (664 and 996 Hz), `research/celesta.md` section 12. Open in section 10: "Actual plate dimensions ... none published", "Hammer masses and felt hardness: none published", "Decay times ... no measurements found; section 7's table is a guess". "Not done" (section 12): bass end weights, the top octave's shared boxes, the older voice, the case's colour beyond the knock; "Levels across the compass ... are an estimate."
- [code] (medium) Fit factors stand in for physics: the plates' overtone radiation x 11 (`src/bars.cc:92, 109`), the 2nd and 4th bending modes' radiation x 0.16 "(fitted: the 2.73 partial 45 dB under)" (`:111`), overtones 1 % flat (`:94, 108`), the ring table "doubled in the middle" (`:95`; the note section 12).
- [code] (low) The case is four fixed resonances (72, 150, 370, 560 Hz) with drawn decays and gains, the same for every key and equal in both channels (`src/bars.cc:160-164, 802-816`).
- [code] (low) A second blow on a ringing plate takes a tabulated share of each mode's energy (`src/bars.cc:122-134, 696-702`) on top of the contact that is already solved against the moving plate. Built at the owner's request (2026-11-28, `research/celesta.md` section 5); no listening record after it.
- [inferred] (medium) gmkeys: 87 at +7.1, 88 at +2.7, 89 at -2.3, 96 at -9.3 (`src/gmkeys_data.h:16`); the table ends at key 96 and its last value holds for keys 97 to 108 (`src/instruments.cc:169`).
- [code] (low) Disagreement on the tuning check: "in tune within 3 cents" (`research/celesta.md` section 12), 10 cents (`research/chromatic_percussion.md` section 8), 8 cents in the test (`tools/test.py:1475`). **[measured 2026-12-03: C4-G7 every fifth: 0, 0, 0, 0, 0, 0, +2, +3 c: within 3 c, the research's figure holds; the test's 10 c is a looser guard]**

#### glockenspiel (GM 10)
Same engine: uniform steel bars' four bending modes and one twisting mode, a hard mallet, no resonators, no dampers.
- [note] (high) Never fitted: "no literature search was made for them and nothing was measured ... They are first forms, to be corrected by ear and by recordings" (`research/chromatic_percussion.md`, header; section 2 numbers marked [memory] and [est]; section 9 "What is owed"). No listening record found.
- [code] (medium) Compass G5 to C8 only (`src/bars.cc:173-174`); any key below is folded up by octaves (`src/barsinst.cc:42-47`). Expected: a line that crosses G5 leaps an octave. gmkeys has four keys at the -10.0 limit (`src/gmkeys_data.h:17`). **[fixed in -play 2026-12-03: a glockenspiel or xylophone part written lower is moved up by whole octaves as one, the shift leaving the fewest notes outside (`PJ_BARS_PARTSHIFT`, printed); the keys still outside fold one by one. A C5-C6 scale and back: before it leapt down to A5, B5 in its middle, now C6-C7 as written. Live, each key still folds alone. Not heard]**
- [code] (low) No hand damping or dead strokes: a note-off does nothing (`src/bars.cc:721-722`), every bar rings its 2 to 6 s.
- [note] (low) The radiation of a free bar is a stated estimate (`research/chromatic_percussion.md` section 1, "[est]").

#### music-box (GM 11)
Same engine: a comb's teeth as clamped beams, plucked by a pin; the box as a response formula.
- [note] (high) Never fitted (as the glockenspiel; `research/chromatic_percussion.md` section 6, all [est]).
- [code] (medium) The box, which is what sounds, is a formula: "a rise to 300 Hz and a fall above 7 kHz" on each mode's level (`src/bars.cc:563`), plus four drawn resonances for the pin's tick (`:571-574`). No box modes.
- [code] (low) Every tooth has the uniform beam's 1 : 6.267 : 17.55 : 34.39 (`src/bars.cc:544`) although the bass teeth are "leaded" (`:549`), which would move the ratios [inferred]. Tooth mass is a line from 2.5 g to 0.25 g.
- [code] (low) A pluck of a ringing tooth just adds to it (`src/bars.cc:704-710`); the pin meeting a moving tooth and the dampers real combs carry are not modelled [inferred from general knowledge].
- [inferred] (low) gmkeys +10.0 (the limit) at key 48 and 5.4 dB between neighbours at key 73 (`src/gmkeys_data.h:18`).

#### vibraphone (GM 12), vibraphone-25r
Modal engine (`src/modalinst.cc`, not the bar engine): per bar six listed modes, eight invented high modes, the tube's air as a mode coupled by a spring that the fan's discs open and close; a damper bar by pedal depth; a yarn mallet whose hardness follows velocity; each bar at its own place in the room. vibraphone-25r is the same with the hardest mallet grade.
- [code] (high) The bar is drawn, not computed. One `exc` and one `rad` list for all 37 bars (`src/modalinst.cc:706, 709`); ratios as piecewise lines (`:698-703`); the overtones' ring x 0.2, "a design value" (`:714-720`); eight high modes at made-up frequencies whose "decay is a design value (no measurement found)" (`:737-752`). `research/vibraphone.md` section 9: "No published ... bar profiles, tube lengths or motor rpm"; "No measured vibraphone mallet contact times"; "Damper felt rates and half-pedal behaviour are guesses."
- [note] (medium) The validation of `research/vibraphone.md` section 8 has no recorded result, and its engine tests (open against closed decay at F3, the tremolo's rate, no click when the wheel moves) are not in `tools/test.py`, which checks fuzz, NaN recovery, cost and three notes within 15 cents (`:1211-1226`). No "is good" was found for the instrument in the notes read; the "blium" and the motor rules are the owner's directions.
- [code] (medium) The fan only scales the coupling (`src/modalinst.cc:1727-1733`). The plan's detuning of the tube by the disc and the disc's own loss (`research/vibraphone.md` section 7.2 items 1 and 2, "Skip it at first") are not built: one of the two coupling slots is used (`src/modal.h:84-86`, `src/modalinst.cc:753-754`).
- [code] (medium) **[fixed 2026-12-03: each stroke lands within +-5 mm of 0.44 of the bar's length (where the free bar's bending shapes give the drawn shares: the second mode 0.54 against 0.55), the four bending modes' shares following their shapes, the torsion's x1 +-0.3 (off the middle line), by `Rng` (`PJ_VIB_SPOT` 0.015 of the length; 0: one spot): F4's fourth partial against its first moves about +-2 dB from stroke to stroke. Not heard yet]** Every stroke lands in the same place: the strike uses the fixed `exc` (`src/modalinst.cc:1585`), with no stroke-to-stroke variation (the bar engine has one, `src/bars.h:50`) and no difference between naturals and accidentals (planned, `research/vibraphone.md` section 7.3).
- [code] (medium) Not built: dead strokes ("optional", section 7.2 item 4), damping one bar with a mallet, bowing. Pitch bend not answered.
- [code] (low) Two bar-and-tube models in one program: here the tube's Q by a formula and exactly 5 cents flat on every key (`src/modalinst.cc:729`); the marimba's and xylophone's tubes each up to 0.4 % off at random with a fixed loss (`src/bars.cc:237`; `Detuning.md` section 6). **[the vibraphone's spread 2026-12-03: each tube its own draw, -5 c +-3 c (`Rng` per bar, `PJ_VIB_TUBESPREAD`, 0: as before); tests pass. Not heard]**
- [code] (low) `sin(7.3 * (k + 1) + i)` is used as a scatter for the high modes (`src/modalinst.cc:745`): not an LCG or a hash, but a hand-made stand-in for a random draw; borderline against the rule. A proper `Rng` is built anew for each of 37 bars every 16 samples for the discs' offsets (`:1731`): correct, wasteful. **[fixed 2026-12-03: the scatter drawn from `Rng` (seeded per bar), +-3 % as before (a hard F4's high modes 5.4-16.3 kHz move 1-2 %, their share of the sound 0.1 dB); the discs' draws made once. Not heard]**
- [inferred] (low) velgain +9.3 dB at velocity 8 (`src/velgain_data.h:114`) and gmkeys steps up to 4.3 dB (key 58) are applied as harder or softer strokes, which here also change the mallet's hardness (`src/modalinst.cc:1581-1582`).
- [note] (low) Stale: "Status: 2026-11-15. Research only: nothing is built yet" (`research/vibraphone.md:3`).

#### marimba (GM 13)
Bar engine: four bending modes per rosewood bar at fixed ratios, one air mode of a tube, a yarn mallet.
- [note] (high) Never fitted (`research/chromatic_percussion.md` section 3). "The shapes used are still the uniform bar's [est]"; section 9: "marimba and xylophone bars are not uniform, so their shapes and masses are wrong in detail".
- [code] (medium) **[fixed 2026-12-03: tuned only where a bar is long enough to carve, from Yoo et al. 2003 as quoted on lafavre.us/tuning-marimba.htm (the second mode 4:1 from C2 to D5 (Malletech) or F5 (Yamaha), about 2.5 / 2.6 on the highest bars; the third 10:1 to C4 / C#4, under 5 / under 7 at the top): here the second held to D#5 and falling (log) to 2.6 at C7, the third held to C#4 and falling to 6.0, the fourth over the third as before (`PJ_MARIMBA_UNTUNED`, 0: as before). C6's overtone 3.29, C7's 2.60 (-52 dB under the note, was -74 at 3.92); `celesta` passes. Not heard]** One ratio set, 1 : 3.92 : 9.24 : 16.27, for all 61 bars (`src/bars.cc:250-256`); the vibraphone's code lets the tuning relax up the keyboard (`src/modalinst.cc:698-703`), the marimba's does not. No twisting mode.
- [code] (medium) The tube's strength is solved so that the fundamental dies 1.7 times faster than the bare bar's (`src/bars.cc:66-78, 237, 255`): a wanted ring time, not the tube's geometry.
- [code] (medium) **[partly fixed 2026-12-03: rolls on long notes, see "Across the family"]** No rolls: a long note is one stroke (`src/barsinst.cc:103-141`; no rule in `src/midifile.cc`). The timpani have rolls; the bars do not [expectation: sustained marimba notes die in 0.2 to 6 s].
- [inferred] (low) gmkeys 4.9 dB between neighbours at key 54 (`src/gmkeys_data.h:20`).

#### xylophone (GM 14)
As the marimba, with ratios 1 : 3 : 6.1 : 9.9, hard mallets and short tubes.
- [note] (high) **[looked at 2026-12-03, not built: the twelfth is the bar's second bending mode, antisymmetric, with a node at the middle; the tube's mouth sits under the middle, so the mode's volume flow over it nearly cancels and a closed tube's 3x air mode would hardly be driven by it (in the model only the first mode couples to the air, `couple[0]`, `src/bars.cc` resonator). Worth building only with a measured case of the tube reinforcing the twelfth]** "Not modelled: the tube's own third harmonic, which lies on the bar's twelfth and is the usual reason given for this tuning" (`research/chromatic_percussion.md` section 4). [code] true: a resonator is one air mode (`src/bars.h:58-59`).
- [note] (high) Never fitted; uniform shapes; one ratio set (`src/bars.cc:258-264`); no rolls (as the marimba).
- [code] (low) Compass F4 to C8 (`src/bars.cc:262`); lower keys folded up by octaves. gmkeys down to -9.5.

#### tubular-bells (GM 15)
Bar engine: tubes C4 to G5 with twelve bending doublets from a finite-element beam and one longitudinal mode, a two-faced hammer; cast church bells below and carillon bells above as listed partials; dampers, half pedal; each stroke tuned to the band.
- [code] (medium) "Radiation - built as levels, not as a law" (`research/tubular_bells.md` section 11 item 3): each mode's sound is a fitted level (`src/bars.cc:411`), and the compass is evened by (f / C4)^0.63 because "the short tubes would be ~4 dB an octave quieter" (`:405-407`). "A (k d)^2-type law in place of the table: not done."
- [code] (medium) The bells outside the tubes (53 of 73 keys) are lists: ratios, levels and decays "[est]" (`src/bars.cc:459-463`); `research/tubular_bells.md` section 13: "Church-bell decay times ... section 12.2's T60s are estimates." The repository has a second, different church bell under tinkle-bell (`src/modalinst.cc:394-396`: 2.5, 2.67, 3.0, 4.0 above the nominal, against 3.008, 4.174, 5.472, 6.832 here, and other decays).
- [note] (medium) Not built (`research/tubular_bells.md` sections 11 and 13): hand damping, damped strokes, the damper's own sound; the tube's swing ("Swing - not yet"); the 45 degree, downward and glissando strokes; the cap's give in series with the wood face. `TODO.md:91` keeps "Tubular bells: item 6 of research/tubular_bells.md's list" open. Section 13 also lists "the re-run of tools/gmcompare.py on the new instrument; the user's ear on the demo".
- [note] (medium) The decays rest on the owner's listening to a video (2026-11-27) and on estimates; "Long single-strike recordings ... need a ... login" and were not obtained (section 13).
- [note] (low) The sudden seams at C4 and G#5, the half pedal and the ring by context are the owner's choices (sections 11 and 12.3): not weaknesses.
- [code] (low) The cap's click is three fixed resonances (3.2, 5.1, 7.4 kHz) for every tube (`src/bars.cc:525-528`). The test checks tuning on two tubes only (`tools/test.py:1503-1514`); the cast bells' tuning is not checked.
- [note] (low) Stale: section 13 still lists "the damper and pedal" as missing after section 11 item 6 says built; `src/bassinst.cc:126` says "tubular bells C4 .. F5".

#### timpani (GM 48)
Five kettledrums, each head as about 500 modes placed at measured ratios with fitted decays, a felt mallet solved against the head, a far-field radiation per mode, two unlike hands, rolls, a damping hand, a pedal.
- [code] (high) **[2026-12-03: less often needed: a second pitch on a ringing drum now goes to another drum (next item); a ringing head that must still retune glides in 5 ms (no click)]** The pedal moves at once. "A key on a drum tuned elsewhere retunes it (at once: no look-ahead to do it earlier)" (`src/timpani.h:35`, `src/timpani.cc:343`). The plan asked for a glide over 150 to 300 ms before the stroke or during the ring, the pitch bend as the pedal, and a +-5 cent error floated in (`research/timpani.md` section 12.2): none is built. [inferred] a drum still ringing jumps to the new pitch.
- [code] (high) Keys belong to drums by a fixed table (`src/timpani.cc:21-23, 301-305`), so two pitches inside one drum's range (D3 and E3, C2 and F2) can never ring together and alternate by retuning. The "Classical pair" rule of section 12.2 and any plan of the drums for a piece are not built. **[fixed 2026-12-03: each drum's pedal reaches its usual compass (32 in. D2-A2, 29 F2-C3, 26 Bb2-F3, 23 D3-A3, 20
  F3-C4, with its own keys); a key whose own drum still rings at another pitch (within half its main tone's T60, no
  hand on it) goes to a quiet drum that reaches it, and stays on a drum tuned to it: C2 then G2 (both the 32's) ring
  on two drums, C2 at 0.7 s -6 dB (was -27, retuned away). `PJ_TIMP_SPREAD` 0 as before; a check in `timpani`. A plan
  of the drums for a whole piece still open. Heard 2026-12-03: "these are good"]**
- [inferred] (medium) Each retune recomputes every mode's decay and the far-field sums over 12 x 32 patches, all modes and two directions (`src/timpani.cc:84-158`) inside the note-on. The cost test keeps every drum on one pitch (`tools/test.py:5628-5633`). Expected: a CPU spike at each change of pitch on a drum; not measured.
- [code] (medium) Decay patches: the main tone floored at 0.6 s, the fifth and octave "held at least 1.5 and 2.1 times it" because "the fits ... at a small drum's top, beyond their data ... fell under the main tone" (`src/timpani.cc:89-93, 113-117`); above 600 Hz a rule with "no data" (`:121`; `research/timpani.md` section 12.3). "No decay data exist for the 23 and 20 in." Keys outside C2 to E4 go to the outer drums tuned further still (`src/bassinst.cc:195`).
- [note] (medium) From the plan, not built: the stick by passage (five in section 12.4, wood among them; the code has one felt with two stiffnesses, `src/timpani.cc:199, 362`); the 2.5 cm contact patch (a point, `:163`); sympathetic ringing between drums (section 12.7; the kettles are summed apart, `:279-286`); mutes; damping every ringing drum before a silence (only the key's own drum, `:398, 423-426`); the fp roll; the hand as a pad at its spot (built as one loss on all modes, `:178-197`).
- [code] (medium) **[fixed 2026-12-03: the pedal set by ear at each new key, the head's (m,1) family (1 : 1.50 : 1.98 : 2.44 : 2.90 : 3.37, the principal strongest) pulled to the band's partials within 15 c (`PJ_TIMP_TUNE_LIM`; `PJ_BARS_TUNE` 0: none); the same key again leaves the pedal where it is (a roll on one head), and a drum within 20 c counts as tuned to the key. `timpani` passes. Not heard yet]** No tuning by the band: the player has no `setBand` (`src/timpani.h:110-138`), against the owner's direction for struck pitched instruments (2026-11-26, "they should tune with jyrki-spectral usually") and the note's section 9.2.
- [note] (low) A held key is one stroke unless the mod wheel is up or `PJ_TIMP_ROLL=1` (`src/timpani.cc:380-387`): deliberate, but `research/timpani.md` section 14 leaves the default open ("Checking a few dozen GM files ... would settle"). A written-out roll is taken from the second stroke under 140 ms (`:351`); the plan said under 110 ms for more than half a second (section 12.6).
- [note] (low) Section 14: no measured mallet force law, contact time or stick speed ("The speeds are guesses", section 12.5); "Pitch glide, measured. The +25 cents is an estimate", while the test accepts +20 to +80 cents at fff (`tools/test.py:5601`).
- [note] (low) The two hands and the concert hall are the owner's guidance, built (sections 12.6b, 12.8b). No "is good" for the timpani was found in the note.
- [code] (low) A NaN silently resets the head and puts the drum to sleep (`src/timpani.cc:235-240`).

#### kalimba (GM 109)
Modal engine: sixteen tines of three modes each, retuned per note, their roots on a three-mode box; a slow press and quick release.
- [note] (high) **[partly 2026-12-03: the note's status line now says what was built and where; the fit and a listening record still missing]** The only note is pre-build: "research only. Nothing here is implemented" (`research/kalimba_fiddle.md:3`). No as-built record, no fit, no listening record. Its own list of guesses starts with "Kalimba damping: the T60 of each mode ... (no measurements found)".
- [code] (medium) **[looked at 2026-12-03, open: a tine clamped at the pressure bar, pinned on the bridge 5-15 mm before it, free 35-90 mm beyond, computed (Euler-Bernoulli, eight conditions): its first overtone 6.27-6.53 x, rising as the tine shortens; the back part cannot bring it under 6.27, so Chapman's 5.3 must come from elsewhere (the tip's curl, a heavier tip, the bridge's give). Not changed without that]** One overtone pattern for every tine, 1 : 5.9 : 16.5 (`src/modalinst.cc:642`; the note gives 5.3 to 6.8 by tine and planned four modes); the overtones ring 0.35 s and 0.12 s at every pitch (`:651`); one modal mass and one pluck force for all (`:646, 1491`). The box is three drawn modes at 400, 900, 1500 Hz (`:662`).
- [note] (medium) Not built: the buzzers (section A5), the back holes' wah (A4), the nail's click and the nail stopping a ringing tine (A6; the pluck is called without it, `src/modalinst.cc:1491`).
- [code] (medium) **[partly fixed 2026-12-03: a key whose tine is still tuned to it is plucked again on that tine, the nail taking 80 % of its ring first, not a second tine at the same pitch beside it (`PJ_KALIMBA_SAME`; four C4s in a row: the tail 1 dB lower, the level even). The pool itself (16 tines, 41 keys) as before; 40 vibrators would not hold one tine a key. Not heard yet]** The tines are a pool retuned at each note (`src/modalinst.cc:1480-1490`): the tines that ring in sympathy are whatever was played last, not a tuned instrument's, and a tine still ringing when it is taken has its sound moved to the new pitch (`:1482-1485`).
- [code] (low) No pitch bend; nothing at note-off (`src/modalinst.cc:1652-1653`).

#### tinkle-bell (GM 113)
Modal engine: twelve bells taken in turn, each a list of partials: a church bell below C5, a handbell from C5.
- [code] (medium) Lists, not shells: ratios, decays and amplitudes are tabulated (`src/modalinst.cc:382-396`), and one "amp" serves as both the strike shape and the radiation (`:124-125`). The church bell is made "as loud as the handbells above" by x 3.5 (`:1514`).
- [code] (medium) Two instruments on one program with a seam at key 72 (`src/modalinst.cc:1506-1519`); gmkeys steps 3.3 dB there (`src/gmkeys_data.h:127`). Unlike the tubular bells' seams, no note records this one as chosen.
- [code] (medium) **[partly fixed 2026-12-03: a key whose bell still hangs tuned to it strikes that bell again, its ring going on under the new stroke, not a second bell at the same pitch (`PJ_TINKLE_SAME`; three C6s and back: the level builds 1-4 dB more, as on one bell). A bell taken for another key while ringing as before. Not heard yet]** A bell still ringing when the pool gives it to another note keeps its motion in the new tuning ("its motion carries over into the new tuning", `src/modalinst.cc:1500-1503`): with long-ringing bells and twelve in the pool, the old ring is expected to change pitch in fast passages. The same holds for agogo, woodblock, taiko and kalimba.
- [note] (low) `research/bells_blocks.md` is pre-build ("Nothing here is implemented", line 3). Open there: "is key = (2,0) right, or an octave lower?" (section 6); "Handbell decay times ... Not read" (section 7).

#### agogo (GM 114)
Modal engine: one bell as nine listed partials, retuned to the key; a light stick tip.
- [code] (medium) Its partials, decays and levels are "as measured on a recorded pair" out of a reference SoundFont's agogo samples, "the samples' own" decays (`src/modalinst.cc:398-409`): fitted to another sound set's samples, not to a bell, and the same at every pitch (`:1527`). `research/bells_blocks.md` section 7: "No measured agogo or cowbell mode tables or decay times were found".
- [code] (low) A patch in the contact: the bell's mass and the tip were set so the stroke stays short, because "a tip as heavy as the bell rode its fundamental for half a cycle, the partials gone" (`src/modalinst.cc:1521-1528`).
- [note] (low) `MANUAL.md:1077-1078` still says "conical iron shells (Rayleigh's ring law)". gmkeys has three keys at the -10.0 limit. **[MANUAL fixed 2026-12-03: the measured partials named; the gmkeys limit left]**

#### steel-drums (GM 115)
Modal engine: 31 note areas (C4 to F#6) of six modes with a quadratic coupling of the first three, on a three-mode skirt; a rubber-tipped stick.
- [run] (high) **[fixed by 2026-12-03: E3 to D4 each -24..-26 dB, dry, none silent (the lower pan)]** Keys 52 to 59 are silent. The registry gives the compass 52 to 90 (`src/modalinst.cc:143`), the note areas are keys 60 to 90 (`:790, 1590-1591`). Ran `PJ_NOCAL=1 pajupilli -inst steel-drums -note 55`: "played 432.4 Hz (+1370 cents) clarity 0.00 rms 0.0000"; with `-note 60`: "played 261.6 Hz (-0 cents) clarity 1.00 rms 0.0038". Keys under 52 are folded up by the ensemble (`src/ensemble.cc:303-316`); `src/midifile.cc:6304` knows the lowest as 60, but only for a part moved onto the pan.
- [code] (medium) One measured note stands for all: the coupling figures of a G3 note of a larger pan on every note of a tenor (`src/modalinst.cc:784-800`), one mode list and one 15 g modal mass. Against `research/steelpan_taiko.md` section 1.7 there are no 1 : 2 : 3 notes, no pair of octave modes, no direct coupling between a note and its octave neighbour (0.02 to 0.05 measured), no front-to-back cancellation; the skirt is three modes at 180, 330, 610 Hz (`:810`) where the note asks for 6 to 10 between 250 and 2000 Hz.
- [code] (medium) The quadratic coupling is stepped explicitly (`src/modal.cc:510-514`); the only guard is the reset on a NaN (`src/modalinst.cc:347-352`). The fuzz test passes any peak under 8 where "a single hardest hit peaks near 1" (`tools/test.py:1214-1217`).
- [inferred] (medium) velgain +12.6 dB at velocity 8 (`src/velgain_data.h:95`), the family's largest raise: soft strokes are far quieter than the curve, and the correction is a harder stroke, which on this model also changes the bloom.
- [code] (low) No rolls; one pan (no lower pans); pitch bend not answered.
- [note] (low) The note is pre-build ("nothing implemented", line 3); section 3: "no tenor-specific damping table or decay measurement".

#### woodblock (GM 116)
Modal engine: five listed partials (the lip, its cavity, three more), retuned to the key; a stick.
- [code] (low) A list with a trim: the upper partials x 0.8 so that "the knock's click [is] ~8 dB under what it was" (`src/modalinst.cc:411-416, 1529-1539`). `research/bells_blocks.md` section 7: "Rectangular woodblock modes: none published ... The lip/cavity numbers here are derived."
- Nothing else found beyond what holds for the pool (see tinkle-bell) and the family.

#### taiko (GM 117)
Modal engine: one 48 cm drum's nine measured partials, retuned to any key from 24 to 72; a heavy stick; a pitch glide.
- [code] (medium) One drum transposed over four octaves with the same decays at every pitch (`src/modalinst.cc:426-432, 1546`). The two heads through the air are two listed ratios, not the coupled pair of `research/steelpan_taiko.md` section 2.6, though the kit's toms have that air (`src/membrane.h`, `src/tom.h`). No shell modes, no off-centre or rim stroke, one stick.
- [inferred] (medium) The glide is unchecked. Code: every mode x sqrt(1 + 0.12 (a / 3 mm)^2), capped at 1.2, which is +316 cents (`src/modalinst.cc:1547-1548`, `src/modal.cc:321-325`). The note's estimate: +17 cents at 2 mm, +54 at 5 mm, and "The glide estimate in section 2.4 is the first thing to check" (section 3). At a 5 mm the code's law gives x 1.155, +249 cents (my arithmetic; I did not check what a hard stroke's sum reaches). The test has no tuning or glide check for it: "the taiko's pitch is not clear enough to track" (`tools/test.py:1128-1129`).
- [code] (low) The first partials' decays are 1.35, 1.2 and 2.8 s (`src/modalinst.cc:431`); the note's recipe has 2.5, 1.35 and 2.8 s (section 2.6).
- [note] (low) `TODO.md:81`: taiko -4.4 dB in level since 11-23, "to be looked at". gmkeys: +10.0 (the limit) at key 71.

#### melodic-tom (GM 118)
Not a drum model: a patch of the lead synthesizer (`src/lead.cc`): one sine whose pitch falls 4 semitones in 0.12 s, a noise-pinged resonator, the synth's filter and envelope.
- [code] (high) "The sine (a skin's mode), its pitch falling ..." (`src/lead.cc:279-283`, the fall at `:2042-2043`, the noise at `:1266-1278`). No head, shell, air, stick or strike place. The repository has two-headed toms on membranes and shared air for the kit (`src/tom.h`); GM 118 does not use them. **[2026-12-04: rebuilt as a set of roto-toms, one for each key C2-C6, on the toms' membranes and sticks (`src/tom.cc` MelodicTomModel; MANUAL.md, the toms): a single coated head on a frame (the air on both faces; the back face sounding against the front, a dipole), the size by the key (18 in. to 6 in.), the tension solved so the (0,1) is the key (C2..C6 within 4 c, piano), the stretch glide on hard strokes, the pitch wheel turning the ringing frames. Each drum's grip chosen against a dead stroke (a loose head holds the stick 4-8 ms; where it swings back into it, 10-13 dB lost at F3 and F#4 with one grip): neighbours within 1.7 dB. Its key row refitted dry from zero (1.1 dB rms from the fonts' shape, scatter 0.6), its level at the common -28.3 LUFS. An open-shell concert tom was tried first and dropped: its air column takes the (0,1) out of the open end in 0.1-0.2 s from C4 up, and above A4 the (0,1) cannot pass the shell's quarter wave. The circuit kept as `-inst melodic-tom-circuit`. Tests in `toms`. Heard and approved 2026-12-04 (fills, scale, dynamics, pitch wheel: "they are good")]**
- [note] (medium) `ResonanceBody.md:122` lists "melodic tom" with the kick, snare and toms as having "the air between two heads" (`src/membrane.h`). The code registers it as a circuit (`src/lead.cc:386`); `MANUAL.md:1017` says so too. **[2026-12-04: ResonanceBody.md has the roto-toms' own row now; MANUAL.md's percussion lines say what it is]**
- [note] (low) Stale: `research/toms.md:5` and `MANUAL.md:3793` say the kit's toms are the melodic tom. **[2026-12-04: research/toms.md's status corrected]**
- [inferred] (low) Velocity hardly colours it: the spectrum's centre +1..4 % from velocity 40 to 120 (C3, C4, C5). A loose head's give sets the stick's contact, not the tip, so a harder stroke is the same stroke larger, as on the kit's toms; only the glide and the click grow. Open (the kit's toms share it).

#### synth-drum (GM 119)
A patch of the same lead synthesizer: a sine with a little ramp swept down an octave in about 45 ms through the resonant filter, a noise burst.
- [inferred] (low) It is the lead synth's circuit with a patch (`src/lead.cc:284-288`), not a drum synthesizer's own circuit. Nothing else found; the lead engine itself was not read.

#### reverse-cymbal (GM 120)
A stored sound played backwards: 3 s of a struck modal bank rendered once when the instrument is made, read from 2.2 s back to the stroke at a rate set by the key.
- [code] (medium) `MANUAL.md:1083-1085` allows it to be non-physical, so the reversal is a recorded choice. What is reversed is not the project's cymbal: 192 modes spread by a random draw with "the highs ... struck and radiate the more" in place of the cascade (`src/modalinst.cc:814-852`), while `src/modalinst.h:68-69` says "the physical cymbal ... with its cascade" and `src/cymbal.h:3, 29` has a 16 in crash with one.
- [code] (medium) One swell at a time (`src/modalinst.h:71`); a note-off stops it at once (`src/modalinst.cc:1624`), where the plan said "releases quickly (~50-100 ms)" (`research/bells_blocks.md` section 4.3): a click is expected. Its length is fixed by the key, not by the note, so the peak falls 2.2 s / rate after the note-on [inferred]. The rate is 2^((key - 60) / 24) (`:1599`); the plan had / 12.
- [code] (low) Mono (the render's side signal is dropped, `:846`); one render for every velocity, velocity only a gain (`:1601`); read with linear interpolation at up to 2.8 times the speed (`:336-342`), unfiltered.
- [inferred] (medium) The largest level corrections in the family: gmkeys at the +-10.0 limit on 19 of its 49 keys (`src/gmkeys_data.h:134`), velgain -28.0 dB at velocity 8 (`src/velgain_data.h:88`).

#### Across the family
- [code] (high) Levels by key and by velocity are corrections from outside, and here they change the playing. gmkeys shapes each keyboard to four reference SoundFonts; velgain puts each velocity on the General MIDI curve. Every instrument above except the two circuits is "one voice", so the correction is a remapped stroke (`src/ensemble.cc:400-411`, `src/instruments.cc:296-307`), and on these models a different stroke is a different colour. Largest steps between neighbouring keys (dB): electric-piano-1 5.3, electric-piano-2 5.4, celesta 5.0, music-box 5.4, marimba 4.9, vibraphone 4.3, kalimba 4.2, tinkle-bell 3.3 (computed from `src/gmkeys_data.h`). The electric pianos, the six bar instruments and the timpani have no velocity row at all, so the General MIDI curve is taken as their own (`src/instruments.cc:296-297`). The owner's rule elsewhere is that the ear outranks these references.
- [code] (medium) **[partly fixed 2026-12-03: every bar instrument (celesta, glockenspiel, marimba, xylophone, music box) tunes its strokes as the tubular bells do, a bar not ringing pulled by its own partials to the band's within 15 c (`PJ_BARS_TUNE`): a marimba line over a string chord takes the strings' just E4 (-21 c, held at -15). And the vibraphone, the steel drums (a bar or note at rest), the kalimba and GM 113's bells (each note's partials as struck: excitation x radiation x frequency; src/modalinst.cc strikeCents). The timpani too since (its pedal set by ear, below). Not heard yet]** Only the tubular bells tune to the band (`src/barsinst.cc:105-121`). Celesta, glockenspiel, vibraphone, marimba, xylophone, music box, timpani, kalimba, steel drums and the bells of GM 113 are fixed, against the direction of 2026-11-26.
- [code] (medium) **[partly fixed 2026-12-03: the marimba and the xylophone roll a note that sounds 0.8 s or longer (0.45 on the xylophone): the hands in turn, 7 strokes a second at C3 to 12 at C6 (xylophone 12-16), each x0.8 of the first stroke, the right hand x1.0 and the left x0.9, +-6 % and +-8 % of a stroke's time by `Rng`; a chord's notes struck within 30 ms roll together, the left hand the lower half; the level follows the director's line through the note (`PJ_BAR_ROLL`). The file player gives their notes a cue with the length (the director gives these instruments none). In -play only; the glockenspiel and the steel drums not. Not heard yet]** Rolls exist only on the timpani. Marimba, xylophone, glockenspiel and steel drums play a long note as one stroke.
- [code] (medium) **[2026-12-03: in -play the ensemble folds them already (a file's E2 and E7 on the vibraphone, the kalimba and the tinkle bells sound, measured); live, the vibraphone's, the kalimba's and the tinkle bells' player now folds too, as the steel pan's (`PJ_MODAL_FOLD`). The plucked strings' as before]** Out of compass: the bar instruments fold by octaves in their player (`src/barsinst.cc:42-47`), the modal ones are silent in their player (`src/modalinst.cc:1357`) and rely on the ensemble's fold (`src/ensemble.cc:303-316`), which is how the steel drums' gap arises. Pitch bend is answered by the FM piano alone among the keyboard and mallet instruments read.
- [note] (medium) The notes for most of the family are from before the build and were not brought up to date: "nothing is built / implemented" in `research/vibraphone.md:3`, `kalimba_fiddle.md:3`, `steelpan_taiko.md:3`, `bells_blocks.md:3`, `toms.md:3`; `research/electric_pianos.md` section 6; `MANUAL.md:3793` (toms on the melodic tom, "cymbals and hi-hats are not built"). So for kalimba, tinkle bell, agogo, steel drums, woodblock, taiko and reverse cymbal there is no record of what was fitted or heard.
- [code] (low) Tests for the bar instruments, the vibraphone and the modal percussion check tuning (8 to 15 cents on two to five notes), fuzz, NaN recovery and cost; none checks a decay, a spectrum or a level (`tools/test.py:1211-1226, 1471-1518`). `MANUAL.md:1089` says the pitched modal ones are "within ~7 c"; the test allows 15.
- [code] (low) A non-finite sample silently resets the instrument: `src/bars.cc:820`, `src/modalinst.cc:347-352`, `src/timpani.cc:235-240`.
- [note] (low) The last chord is held longer only on the grand and the tubular bells; "the celesta, the vibraphone: other ringing instruments ... are left out" (`IDEAS.md:27-28`).
- [code] Rule checks. No home-made random generator found in `tinepiano`, `fmsynth`, `rotary`, `bars`, `barsinst`, `modal`, `modalinst`, `timpani`, `membrane`, `tom`, `lead` (searched for the LCG and hash constants, `rand()`, shift-xor lines): all draws go through `Rng`. The one hand-made scatter is the vibraphone's sine (above). No waveform manipulation of a period was found in this family (modes and FM); the falling pitch after a stroke on taiko, timpani, melodic tom and synth drum is the model's own glide.
- `src/steelplate.h` is the riff guitar's and the singer's reverb plate, not a part of the steel drums.

#### Not looked at
- `src/rotary.cc` beyond its header (the cabinets are the organ's, lent to the electric pianos at the owner's request); `src/guitaramp.*` (the combo); `src/membrane.cc` and `src/modal.cc` beyond the strike, the glide and the step; `src/tom.cc` (the kit's toms, not GM 118); the lead engine beyond the two patches; `src/cymbal.cc` (not opened, as told); `src/band.*`.
- Most of `research/timpani.md` sections 1 to 11, `research/tinepiano.md` sections 3 to 6, `research/tubular_bells.md` sections 1 to 10, `research/celesta.md` sections 1 to 9, `research/rotary.md` beyond its "Not yet" list, `ResonanceBody.md` and `Detuning.md` beyond the rows for these instruments.
- Levels, starts, releases and tuning as numbers (left to the measuring process). The predictions marked [inferred] above (late soft notes on the tine piano, the bottom octave struck at 127, the timpani's retune cost and pitch jump, the reverse cymbal's click, the pool's pitch change, the taiko's glide) were not run.
- Runs made: `-h`; `-inst steel-drums -note 55` and `-note 60`; two `-inst electric-piano-1 -seq` runs with `PJ_TINEPIANO_DEBUG=1`. All with `PJ_NOCAL=1`, none with `-o`.

## 6. Organs and free reeds

### 6.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| drawbar-organ | C1..A2 | +1 (F#1) | 13 | 3/2/3 | 1.21/1.05/0.92 | -2 | -4 | 1.21 | 1.21 |
| percussive-organ | C1..A2 | +1 (F#1) | 13 | 3/2/4 | 1.21/1.00/0.92 | -2 | -2 | 1.18 | 1.18 |
| rock-organ | C1..A2 | +1 (F#1) | 13 | 3/2/8 | 1.24/1.06/0.98 | -2 | -5 | 2.19 | 2.19 |
| tonewheel | C1..A2 | +1 (F#1) | 13 | 3/2/3 | 1.21/1.05/0.92 | -2 | -4 | 1.21 | 1.21 |
| tonewheel-upper-manual | C2..C6 | +1 (F#2) | 23 | 4/2/3 | 1.23/1.08/1.02 | -2 | -2 | 1.85 | 1.85 |
| tonewheel-lower-manual | C2..A6 | +4 (C6) | 24 | 1/1/3 | 1.02/0.99/1.08 | -2 | -1 | 1.04 | 1.04 |
| tonewheel-pedal | C1..C3 | +1 (F#1) | 14 | 4/1/1 | 1.11/0.99/1.00 | -2 | -1 | 0.52 | 0.52 |
| organ-plan | C2..C7 | +0 (C5) | 11 | 3/0/-2 | 1.16/1.18/1.14 | 33 | -13 | 0.95 | 0.95 |
| organ | C2..C7 | +0 (C5) | 11 | 3/0/-2 | 1.16/1.18/1.14 | 33 | -13 | 0.95 | 0.95 |
| organ-crescendo | C1..A5 | +1 (A1) | 21 | 1/-5/0 | 0.88/1.07/1.33 | 43 | -11 | 0.43 | 0.43 |
| organ-88 | C1..C7 | -3 (F#1) | 27 | 0/0/-5 | 1.03/1.02/1.27 | 46 | -6 | 0.41 | 0.41 |
| gedackt-8 | C2..C7 | +9 (C2) | 31 | 0/-0/-0 | 1.00/1.00/1.00 | 54 | -8 | 0.48 | 0.48 |
| rohrgedackt-8 | C2..C7 | -3 (C2) | 22 | 0/0/0 | 1.00/1.00/1.00 | 34 | -7 | 0.44 | 0.44 |
| gedackt-rohrgedackt | C2..C7 | -3 (C2) | 28 | 0/-5/-2 | 1.00/1.13/1.04 | 37 | -17 | 0.42 | 0.42 |
| principal-8 | C2..C7 | +5 (C2) | 23 | 0/0/0 | 1.00/1.00/1.00 | 55 | -8 | 0.42 | 0.42 |
| reed-organ | C2..C7 | -5 (D#6) | 13 | 17/17/19 | 1.10/1.78/1.69 | 8 | -16 | 1.60 | 1.85 |
| accordion | C1..C8 | -19 (C2) | 8 | 18/16/13 | 1.28/1.00/0.92 | 21 | -10 | 0.72 | 0.81 |
| harmonica | C3..C7 | -12 (C3) | 22 | 13/16/20 | 0.92/1.02/1.74 | 20 | -5 | 0.29 | 0.49 |
| bandoneon | C2..C7 | -5 (C2) | 9 | 20/15/15 | 1.13/1.49/1.31 | 22 | -8 | 1.01 | 1.25 |

- **drawbar-organ** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: steps between neighbours: F#2 to A2 -6 dB; velocity moves the level by under 10 dB (3, 2, 3); sounds before its first note at -68 dB alone; a standing offset of -70 dB re full scale in the room; sounds before its first note at -74 dB in the room.
- **percussive-organ** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: steps between neighbours: F#2 to A2 -9 dB; velocity moves the level by under 10 dB (3, 2, 4); sounds before its first note at -64 dB alone; a standing offset of -72 dB re full scale in the room; sounds before its first note at -72 dB in the room.
- **rock-organ** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: velocity moves the level by under 10 dB (3, 2, 8); sounds before its first note at -63 dB alone; a standing offset of -61 dB re full scale in the room; sounds before its first note at -67 dB in the room.
- **tonewheel** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: steps between neighbours: F#2 to A2 -6 dB; velocity moves the level by under 10 dB (3, 2, 3); sounds before its first note at -68 dB alone; a standing offset of -70 dB re full scale in the room; sounds before its first note at -74 dB in the room.
- **tonewheel-upper-manual** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: velocity moves the level by under 10 dB (4, 2, 3); sounds before its first note at -68 dB alone; a standing offset of -54 dB re full scale in the room; sounds before its first note at -74 dB in the room.
- **tonewheel-lower-manual** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: steps between neighbours: F#6 to A6 +7 dB; velocity moves the level by under 10 dB (1, 1, 3); sounds before its first note at -68 dB alone; a standing offset of -74 dB re full scale in the room; sounds before its first note at -74 dB in the room.
- **tonewheel-pedal** **[2026-12-03: the leak and hum are the tonewheel's, meant (2.7)]**: velocity moves the level by under 10 dB (4, 1, 1); sounds before its first note at -68 dB alone; sounds before its first note at -74 dB in the room.
- **organ-plan** **[2026-12-03: the keys under C2 and over C7 are beyond its manuals; in `-play` a manual's now folds in (2.x, `PJ_ORGAN_FOLD`), the pedal's octave the owner's]**: 25 dB or more under the median (silent or nearly): C1, D#1, F#1, A1, D#7, F#7, A7, C8; velocity moves the level by under 10 dB (3, 0, -2); a 60 ms note is 13 dB under a 1 s note.
- **organ** **[2026-12-03: the keys under C2 and over C7 are beyond its manuals; in `-play` a manual's now folds in (2.x, `PJ_ORGAN_FOLD`), the pedal's octave the owner's]**: 25 dB or more under the median (silent or nearly): C1, D#1, F#1, A1, D#7, F#7, A7, C8; velocity moves the level by under 10 dB (3, 0, -2); a 60 ms note is 13 dB under a 1 s note.
- **organ-crescendo**: velocity moves the level by under 10 dB (1, -5, 0); starts late: median 43 ms; a held note moves -5 dB from its second to its eighth second; a 60 ms note is 11 dB under a 1 s note.
- **organ-88**: velocity moves the level by under 10 dB (0, 0, -5); starts late: median 46 ms.
- **gedackt-8**: steps between neighbours: A2 to C3 +7 dB; velocity moves the level by under 10 dB (0, -0, -0); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); starts late: median 54 ms.
- **rohrgedackt-8**: velocity moves the level by under 10 dB (0, 0, 0); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); start uneven over the keys: 12 to 91 ms (latest A7).
- **gedackt-rohrgedackt**: steps between neighbours: A3 to C4 +6 dB, D#4 to F#4 +6 dB; velocity moves the level by under 10 dB (0, -5, -2); start uneven over the keys: 12 to 94 ms (latest A7); a 60 ms note is 17 dB under a 1 s note.
- **principal-8**: velocity moves the level by under 10 dB (0, 0, 0); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); starts late: median 55 ms; start uneven over the keys: 22 to 98 ms (latest C1).
- **reed-organ**: steps between neighbours: D#6 to F#6 -6 dB; a 60 ms note is 16 dB under a 1 s note.
- **accordion** **[2026-12-03: C2 -7 c, C#2 -5, D2 -7 by `-note`]**: off by 10 c or more: C2 -19; a 60 ms note is 10 dB under a 1 s note.
- **harmonica** **[2026-12-03: C3 now -3 c; the top's starts half level in 80-110 ms (C5 40), none near 653; the top octave's level falling (C5 -22.6, A7 -33.9, D7 -40 dB held) is the open item in 6.2]**: off by 10 c or more: C3 -12; steps between neighbours: F#5 to A5 +10 dB, A5 to C6 -7 dB, F#6 to A6 -12 dB; start uneven over the keys: 3 to 653 ms (latest A7).
- **bandoneon**: steps between neighbours: A4 to C5 +7 dB.

**Reading the table.** Organs have no velocity by nature; the 0 dB rows are right. Their "own octave" reads low where a 16-foot stop sounds. Open by the meter: the church organ silent at C1 to A1 and D#7 to C8 (2.3); the tonewheel organs' sound before the first note and standing offset (2.7); the harmonica's start up to 653 ms at A7, steps of 10 to 12 dB near its top, C3 12 c flat; accordion C2 19 c flat; the crescendo organ's held note falls 5 dB in six seconds; a 60 ms note 13 to 17 dB down on the organs.

### 6.2 Read in the sources and the notes

Three models stand behind the 19 names of this family: the tonewheel organ with its rotary cabinets (7 names), the
church organ (8 names and a second organ chosen with `-organ janakkala`), and the free reeds (reed organ, accordion with
bandoneon, harmonica). Each model's shared findings stand under its first instrument; the other sections list only what
differs. The reading was done in three parts (the tonewheel organs and the free reeds by two forks of this agent, the
church organ by this agent), and the parts were read through and merged here. `weak/test.log` and `weak/scale/*.txt`
are the measuring process's own output in the scratchpad.

Runs of the ready binary, seven in all, none with `-o`: `-inst principal-8 -note 30`, `-note 100`, `-note 60` (with
`PJ_NOCALCACHE=1`); `-inst tonewheel-pedal -note 43`, `-note 31`; `-inst bandoneon -note 82 -secs 5.5`, `-note 81
-secs 5.5`. What each printed is quoted in its finding.

What was read for the tonewheel organs: src/tonewheel.cc, tonewheel.h, tonewheelplan.cc, tonewheelplan.h, rotary.cc,
rotary.h; research/tonewheel_organ.md, tonewheel_character.md, rotary.md; the tonewheel parts of MANUAL.md,
Amplification.md, research/gm_compare.md and gm_keys.md; the group `tonewheel` in tools/test.py; the callers in
src/midifile.cc, src/ensemble.cc, src/instruments.cc, src/bassinst.cc. For the church organ: src/organ.cc, organ.h,
organpipe.h, organreed.h, organwind.h, organbox.h in full; organplan.h and the first 200 lines of organplan.cc, the
rest by its comments; organroom.h lines 1-300 and organnave.h's header and parameters; Organ.md in full;
research/church_organ.md sections 1-6, 7e, 8-11; research/organ_room_coupling.md sections 1-3.6 and 5.4-6; the church
organ's part of MANUAL.md and Detuning.md; the groups organ, organ_stops in tools/test.py (organ_continuo by its
results in the log only). For the free reeds: see the list at the head of that part below.

#### drawbar-organ (GM 17)

A tonewheel organ through rotary cabinets: 91 wheels as one-revolution tables read from 12 geared
phase counters, nine key contacts a key onto busbars, drawbars as gliding sliders, single-trigger
percussion, a scanner vibrato as a swept delay line, a valve preamp with an expression pedal, then
one to four rotary cabinets (a soft-clip amplifier, an 800 Hz crossover, a turning horn and drum
with moving delay taps), heard by a close pair or by rays into a small room of their own. Preset:
upper 888000000, lower 838000000, pedals 8 and 3, chorus C3, rotors slow, drive 1.2.

- [note] (high) Nothing in the model was ever fitted to a recording of the real instrument. The
  notes searched the owner's music and found no tonewheel organ and no rotary cabinet in it
  ("So no rotation-rate, click, registration or sideband measurement was possible",
  research/tonewheel_organ.md section 12.2; research/rotary.md section 11). The levels of the
  sidebands, the leakage, the key click, the percussion's curve, the rotors' ramp times and the
  depths of tremolo and Doppler are design values from documents and arithmetic. The cabinet
  amplifier's schematic "was not read" (rotary.md section 7), and the notes found no primary
  measurement of the rotors' spin-up (rotary.md section 1). The request for a recording is still
  open in all three notes (tonewheel_organ.md section 14 question 1, rotary.md section 13
  question 1, tonewheel_character.md section 8 question 6).
- [note] (high) Hardly any of it is recorded as judged by ear. The only verdicts in the notes are
  of 2026-11-17: the tone was "a bit too dark" (answered by a 3 dB shelf, tonewheel_organ.md
  section 16 "By ear"; the result after the lift is not recorded as heard) and the speed relay's
  click, turned 40 dB down (src/rotary.cc:410-411). Everything else was built on the owner's
  requests of the same day with no verdict noted after: the four cabinets, the radiation into the
  room, the inside of the horn compartment, the rotors' PI control, the nudges and flicks, the
  drawbar plan, the percussion plan, the glissandos, the trills, the endings, the wheel flaws. The
  owner's memory index holds no entry on these organs.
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
- [code] (medium) The cabinet amplifier is one static curve at the base sample rate:
  `tanh(x + 0.12)` with a 0.1 s sag (src/rotary.cc:233-236). The plan asked for a driver clip, a
  push-pull stage with a cathode-bias shift, an output transformer and "Oversample the amp x2 for
  aliasing" (rotary.md sections 7, 12.1, 12.4). None of those is built; rotary.md section 15 and
  Amplification.md section 3.6 say so for the transformer ("The rotary's saturation is planned
  only"). The console's valve stage is also at the base rate (a square term and a tanh,
  src/tonewheel.cc:901-904). The guitar amplifiers of this project are oversampled
  (src/oversample_data.h), this one is not. Expected: folded-back distortion products when driven,
  most on the rock organ (drive 5.0) and with the overdrive knob (up to 8 times more,
  src/tonewheel.cc:1188-1189). Not measured.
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
- [code] (medium) In `-play` the reference sample set level tables do nothing for these organs.
  (a) The fader: src/midifile.cc:7733 multiplies by the program's level (src/gmlevels_data.h:25-27:
  5.0, 3.0 and -9.4 dB for GM 17, 18, 19), and src/midifile.cc:7737-7744 then overwrites the whole
  gain with the channels' note-weighted volume, dropping that level and the director's gain.
  (b) The per-key table (src/gmkeys_data.h:24-26, for drawbar-organ from -10.0 dB at key 44 to
  +6.4 dB at key 79) is read only in Ensemble::noteOn (src/ensemble.cc:404-410), and a planned
  organ note never goes there: src/midifile.cc:7464-7477 calls TonewheelPlayer::noteOnManual
  directly. If it were read it would only remap the velocity, which on this organ moves the click
  and nothing of the level. Not checked by a render.
- [note] (medium) **[partly fixed 2026-12-03: the generator alone is flat (888000000, keys 36-96, dry, no Rotary: +0.3 dB
  per octave); the fall is the cabinet's and the room's (-1.6 dB per octave in the hall, slow). The output by wheel now
  the restorer's line, flat to wheel 43, 12 -> 21 mV over wheels 44-91 (`PJ_TONEWHEEL_WHEELCURVE`): the hall's slope -1.6
  -> -1.1 dB per octave. No taper of the high footages (it would pull the other way; the numbers are not known). Found on
  the way: the console's microphonics were a loop of -4 dB at their 3.3 kHz resonance, and with no Rotary the G7 wheel
  rang up 7.8 dB over its neighbours in every footage that took it; their added sound now -40 dB of what they hear
  (`PJ_TONEWHEEL_MICRO`, was -22), -22 at the peak, MANUAL's "~40 dB under the signal" now true below it. The machined
  5th's beat check's limit x0.75 with the louder 1 3/5' wheel. Not heard]** A recorded fault is still open: "Louder toward the bottom (-3.0 vs -0.5...+0.1
  dB/oct): possible FAULT; also in p018 and p019. Check the generator taper or the rotary speaker
  drum's share" (research/gm_compare.md, "17 Drawbar Organ"). The code has neither of the two
  things the notes planned for the keyboard's balance: no tapering of the high footages on high
  keys ("Begin with a 0 to -6 dB linear roll-off over the top two octaves for 2' to 1'",
  tonewheel_organ.md section 7.4; the busbar sum at src/tonewheel.cc:774 has no key term), and
  no output level by wheel (planned: flat to wheel 43, then 12 to 21 mV over wheels 44-91, section
  3.4; src/tonewheel.cc:281 sets every wheel's fundamental to 1 within a random 0.8 dB).
- [code] (medium) **[depth fixed 2026-12-03: measured on a held A4, V1 / V2 / V3 swung +-6.2 / 8.4 / 15.3 c (not 13:
  the triangle's sweep), at or under the notes' +-6-9 / 9-13 / 18-26; the sweep 0.55 -> 0.72 ms of the line's 0.8
  (`PJ_TONEWHEEL_SCANMS`): +-7.6 / 10.6 / 19.6 c. The chorus deepens with it. Still one delay with no dispersion,
  and no test of the scanner beyond this. Not heard]** The scanner is a shortcut, and its depth is under the notes' own figure. It is
  one interpolated delay read along a triangle with a fixed one-pole low-pass at 7 kHz
  (src/tonewheel.cc:813-832), "not an 18-section LC line" (tonewheel_organ.md section 16), so it
  has no dispersion and no tap-level steps; tonewheel_character.md section 4.9 lists "a flat-delay
  line (no dispersion)" among the mistakes. The full sweep is 0.55 ms (src/tonewheel.cc:819) in
  half a turn of 6.867 Hz, which is 0.76 % or about 13 cents either way [inferred, not measured].
  The notes give 0.8 ms and 18-26 cents for V3 (section 9, section 13.2), and "about 1-1/2
  percent" from the service manual. tools/test.py has no check of the scanner at all, though
  section 13.6 lists one.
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
- [code] (medium) The plan reads one tempo and assumes 4/4. src/midifile.cc:5984 hands it the
  file's first tempo only, and every count in seconds (how busy the tune is, the 45 ms lift before
  a ping, the trill's 0.2 s, the pauses' 0.25 s and 0.7 s, the nudges and flicks) uses it; only the
  ending and the glissandos read the tempo map. The accents that get a ping are "a bar's first, 4/4
  assumed" counted from tick 0 (src/tonewheelplan.cc:491, 516), and the percussion's windows are
  32 beats (src/tonewheelplan.cc:455-456). Expected: wrong choices in pieces with tempo changes,
  other metres or an upbeat.
- [inferred] (medium) The pedal rider hears every division. With no CC11 in the file the
  expression follows a running mean of the velocities, moved 15 % at every note-on of any manual
  or pedal (src/tonewheel.cc:1015, 1053). CC11 was restricted to the tune's channels for exactly
  this reason (src/midifile.cc:7569-7573; the owner's file with the tune at 127 and the left hand
  near 56, tonewheel_organ.md section 16). In such a file the mean would swing by about 10 velocity
  units with each hand's note, about 1.5 dB of the whole organ's level and drive by the code's
  curve; not measured. The plan's own velocities ride it too: a trill's rising touch (half to 1.3
  times, src/tonewheelplan.cc:663) and a glissando's keys.
- [code] (medium) The early sound comes from a room of the organ's own, whatever room the piece
  plays in: a listener pair 4 m in front, side walls 4 m off, a back wall 1.5 m behind the
  rearmost cabinet, a floor 1 m down (src/rotary.cc:489-492); only the late field is the piece's
  room. Each cabinet's directivity is six rays 60 degrees apart, blended linearly (src/rotary.h:46,
  src/rotary.cc:516-524), for a horn whose highs fall 18 dB behind it. The organ sits in the
  middle with cabinets 2 m to each side whatever the band's layout.
- [inferred] (low to medium) With the default four cabinets the reflections off the back wall are
  cut short. The fourth cabinet stands 5 m behind (src/tonewheel.cc:356), which puts the back wall
  6.5 m behind the front ones (src/rotary.cc:491-492). Their back-wall and back-corner paths are
  17.0 to 20.5 m long by my geometry, but the delay ring is 2048 samples and the delay is clamped
  to 2047 (src/rotary.cc:486, 521): 14.6 m, 42.6 ms. Nine of the paths to each microphone arrive
  7 to 17 ms too soon, with their right gains (and one corner path of the rear cabinet 0.2 to 0.6
  m short). With one cabinet nothing is clamped.
- [code] (low to medium) The expression pedal is a drawn curve, not the circuit: 35 dB by a power
  law of 1.3 and a bass shelf at 250 Hz scaled by the pedal (src/tonewheel.cc:847-848, 892).
  The notes planned the variable capacitor with its network "as drawn" and say "The pedal's dB
  range was not found" (tonewheel_organ.md section 10.3). No check of the pedal in tools/test.py.
- [note] (low to medium) The pedals are simpler than the notes' description: two contacts a key,
  one wheel a drawbar (src/tonewheel.cc:654-658), against "25 pedals with 8 contacts each and 4
  busbars, through the L20 / R80-86 filter" (tonewheel_organ.md section 6.1, section 3.4). The
  pedal filter is not built. The pedals also never pass the scanner (src/tonewheel.cc:809, 885),
  while the notes put them on the lower manual's transformer (section 6.1), so on its vibrato tab.
- [code] (low) Other parts of the real thing not built, each still as the notes list it:
  the keybed's thump (tonewheel_character.md section 4.10 "Missing"); the leakage inside a
  compartment at -55 dB and the neighbours' on a busbar (tonewheel_organ.md section 5: only the
  shaft partner at -45 dB and the whisper at -70 dB exist, src/tonewheel.cc:308, 695); the coil
  low-pass of wheels 1-48 (section 3.4); drawbar and percussion controllers and a preset-key
  controller in MIDI (section 16 "Not yet"; tonewheel_character.md section 6 item 1); 50 Hz
  gearing; a drum microphone (rotary.md section 15 "Not yet"); the fast percussion's 50 % louder
  start (section 8.1; src/tonewheel.cc:801 has no such term); the transformer taps as measured (0
  to -32.1 dB) instead of 3 dB a step (section 7.1; section 16 says the open questions were
  "answered with the defaults").
- [inferred] (low) Channel pressure moves the organ's pedal. src/midifile.cc:7595-7597 sends
  aftertouch to every part of the channel as breath, and the organ's player takes any change of
  breath as the file's own expression (src/tonewheel.cc:1044, 1052): the pedal goes to 0.5 to 1.0
  and the velocity rider is off for the rest of the piece. A tonewheel organ has no aftertouch.
  Only the organ's first channel is heard this way. Pitch bend is ignored (as the notes decided).
- [code] (low) A reset after a non-finite sample clears little. Tube::process calls resetAir
  (src/tube.cc:457-462), and the organ's (src/tonewheel.cc:685-691) clears the keys, the upper
  manual's scanner line and the percussion: not the lower manual's line, the valve channels, the
  microphonic resonator, the wheels' flutter states or anything in the cabinets (filters,
  reverberation, rings). A fault living there would reset every block and leave the organ silent,
  as the last commit describes for the pianos. Held keys are dropped by the reset. I know of no
  source of such a fault here; the suite has a 10 s fuzz check (tools/test.py:5180-5181), which I
  did not run.
- [code] (low) The player keeps one division for each MIDI key (src/tonewheel.h:277,
  src/tonewheel.cc:1012-1013, 1021-1022). The same key held on two manuals at once miscounts the
  held keys: after the first release the player believes nothing is held while a key still
  sounds. That count feeds the live rotor rider and the player's busy flag.
- [code] (low) The percussion's touch takes 100 as "none yet" (src/tonewheel.cc:792-794). A chord
  whose loudest key has velocity exactly 100 forgets it at the next key and takes that softer
  key's velocity. The touch itself (the ping from about 5 dB under at a soft key,
  src/tonewheel.cc:795-796) is on by default and is not of the vintage instrument; the code says
  "as the modern Tonewheels offer".
- [code] (low) Patches of level, each recorded: the amplifier's output divided by drive^0.3 so a
  driven organ is not quieter (src/rotary.cc:237-243; tonewheel_organ.md section 16 "Level"); the
  cabinets fed 0.54, 0.37 or 0.38 of the signal for two, three or four so they are as loud as one
  (src/tonewheel.cc:878); the whole output times 5 with the trims lowered (src/tonewheel.cc:694,
  src/levels_data.h:176-184); the 3 dB lift above 1 kHz for a darkness whose cause was not sought
  (src/tonewheel.cc:880, 895-896). The player also eases the 16' and 5 1/3' back by up to 70 to
  80 % within about 0.3 s wherever low clusters or crowding are held (src/tonewheel.cc:516-596): a
  correction of the registration's mud made by moving drawbars under the hands, not recorded as
  heard.
- [code] (low) The project's rule on DC: the wheel tables are not brought to zero mean
  (src/tonewheel.cc:283-306). A pickup coil gives no DC. For the two-tooth wheels 1-12 (the
  pedals') the ovality term at twice the rotation rate multiplies a tone at the same rate, which
  leaves a constant of the order of 50 dB under the tone by my arithmetic; not computed from the
  tables. The valve stage's 8 Hz high-pass removes it later (src/tonewheel.cc:902-903), after the
  key contact has switched it. The tables do keep their length: every warp is periodic in one
  revolution. The wheels' subharmonics are deliberate and asked for.
- [code] (low) Fixed sample counts that assume 48 kHz: the base leak's and the drum's fixed
  delays of 60 samples (src/rotary.cc:336, 385), the scanner's line of 256 samples
  (src/tonewheel.cc:334), the room's ring of 2048 (src/rotary.cc:486). The registry fixes these
  instruments at 48000 (src/bassinst.cc:242-249), so it matters only if that changes.
- [code] (low) Cost: the generator never sleeps (src/tonewheel.h:98) and the notes measure about
  8 % of a core with one cabinet and about 20 % with the default four (MANUAL.md, tonewheel
  section); the test allows 2500 and 5000 ns a sample (tools/test.py:5183-5189). The plans said
  "well under 1 % of one core" for the organ and under 0.3 microseconds a sample for a cabinet.
- [code] (low) The checks are wide and several planned ones are absent. The click passes at 6 dB
  over the tone and a likeness under 0.9 (measured 10-14 dB and 0.44); the phase lock at -40 dB
  (measured -240, later -187); the sidebands anywhere from -45 to -20 dB; the percussion's fall
  between 100 and 300 ms (tools/test.py:4351, 4358, 4384, 4550). No check exists for the scanner,
  the expression pedal, the foldback, the drum's modulation or the cabinet amplifier's distortion
  (tonewheel_organ.md section 13.6 and rotary.md section 12.6 list them).
- [code, note] (low) Places that disagree.
  The cabinet comment at src/tonewheel.cc:343-347 gives other speeds, places and facings (15, 30,
  40, 50 degrees) than the code under it (src/tonewheel.cc:352, 356: 1.1724 in the centre, then
  1.0811, 0.9534, 0.8271; facings 0, 25, -25, 10).
  src/rotary.h:7-8 and :9-15 describe ramps of 0.5 and 0.8 s, two wall images and microphones at
  60 degrees and 0.4 m; the code has a PI control (about 1 s and 4 s), six images, and 80 degrees
  at 0.65 m (src/rotary.cc:115). `PJ_ROTARY_MIC` is read twice with defaults 0.65 and 0.4, the
  second one unused (src/rotary.cc:177, 340).
  The three notes still open with "nothing is built" and GM 17-19 on the calliope
  (tonewheel_organ.md:3-4, tonewheel_character.md:3, rotary.md:3-5), and src/midifile.cc:327-329
  still says the drawbar organs fall back to the calliope's pipes; the fallback entry is there but
  is never taken, the organs being built.
  tonewheel_organ.md:1151 calls K5 the rotor switch; the code has K5 the overdrive and K6 the
  switch (src/tonewheel.h:228).
  MANUAL.md:2557 says "Lower 838000000 and pedals 8/3 throughout"; the plan derives both
  (src/tonewheelplan.cc:280-348).
  MANUAL.md gives the valves' gain change by the room as about 0.5 %, the code's comment as about
  1 % (src/tonewheel.cc:883).
- [code] (low) The single cabinet and the centre one of four turn the drum 1.6 times slower than
  the horn (src/rotary.cc:92), where the one measured unit in the notes gives 1.17 to 1.20. This
  is the owner's own figure (rotary.md section 4, quoted there), so it is no fault; it is listed
  because two figures for one thing stand side by side in the model.
- [code] Rule check: no home-made random generator in these six files or in
  tools/rotary_ratios.py. Every draw is an Rng (src/tonewheel.cc:31-42, 188-330, 602-606, 709-710,
  764; src/rotary.cc:68, 73, 170-173), the plan folds the notes into a seed through Rng itself
  (src/tonewheelplan.cc:719-722, 737-739), and the tool uses numpy's default_rng.

#### percussive-organ (GM 18)

The same organ; preset: the percussion on (3rd, fast, normal), the vibrato off, upper 888000000
(src/tonewheel.cc:135-137).

- [code] (low) The percussion's curve is the exponential of the notes' RC values cut off by a
  straight line (src/tonewheel.cc:800-801: gain = (envelope - 0.6) / 0.4), where the notes want
  the control valve's gain against its grid voltage, "to fit" (tonewheel_character.md section
  4.6). The drop of the manual under the normal percussion is a plain 0.7 (src/tonewheel.cc:807);
  the notes found no figure for it.
- [code] (low) The level trim is 3.5 dB over the drawbar organ's (src/levels_data.h:183: 4.1
  against 0.6), set from a measurement in which "the ping decays within the measured second". The
  real instrument's drop of the manual with the percussion on is thereby trimmed away between the
  two programs. In `-play` every tonewheel channel joins one organ, which takes the trim and the
  preset of its first channel's program (src/midifile.cc:4886-4889).
- [note] Nothing else found beyond the shared list. The comparison note marks its late speech in
  a phrase as deliberate (single trigger; research/gm_compare.md, "18 Percussive Organ").

#### rock-organ (GM 19)

The same organ; preset: upper 688600000, lower 808000000, C3, rotors slow, drive 5.0
(src/tonewheel.cc:141-147).

- [note] (medium) A recorded fault is open: it speaks late, an onset of 44 ms against 2 to 15 ms
  in the reference sample sets and 38 ms against about 0 in a phrase. The note counts about 12 ms for the
  cabinet heard at 4 m, calls the remaining 25 to 30 ms "unexplained", suspects the driven
  amplifier's path, and adds "Worth a look, since it is audible against a band"
  (research/gm_compare.md, "19 Rock Organ"). I found no cause by reading; not checked by a
  render.
- [code, note] (medium) Its registration is told four ways. The code: 688600000, C3, rotors slow.
  tonewheel_organ.md section 13.3: 888800000, vibrato off, rotors fast. MANUAL.md:2556:
  "888800000, the rotary speaker fast, the amp driven". src/tonewheelplan.h:14: "the rock organ
  888800000 driven", and src/tonewheelplan.cc:353-354 counts it among "the presets without"
  vibrato. The live rider still has a branch for "a registration that sets the Rotary fast, the
  rock organ's" (src/tonewheel.cc:1062-1064), which no preset reaches now.
- [code] (low) The preset's lower manual, "808000000, clear of the bass", holds only live: in
  `-play` the plan replaces it with the one derived from the upper (src/tonewheelplan.cc:346).
- [inferred] (medium) The amplifier findings above (no oversampling, the unblocked DC) weigh most
  here: drive 5.0 against 1.2.
- [code] (low) Its level in `-play` loses the most from the dropped reference sample set level: -9.4 dB in
  src/gmlevels_data.h:27 is not applied (see the fader finding above).

#### tonewheel

The same organ and the same preset as drawbar-organ (tonewheelPreset has no case for the name:
src/tonewheel.cc:133-152); no GM program reaches it.

- Nothing found beyond the shared list.

#### tonewheel-upper-manual, tonewheel-lower-manual, tonewheel-pedal

Routing names: in `-play` their notes are pinned to one division of the one organ
(src/midifile.cc:5963-5966, src/tonewheelplan.cc:131-137). Compass 36-96, 36-96, 24-48.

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
- [code] (low) The lower manual cannot be played live at all: there is no split and no second
  keyboard (src/tonewheel.cc:997-1002).

#### Across the tonewheel organs (one model, seven names)

- One model under seven names; the differences are three presets and the routing in `-play`.
- A reading of -1200 cents from `-note` or `-scale` on these organs is the registration (888 with
  the 16' and 5 1/3' out), not a tuning fault. The gears give A4 440.00 Hz and C6 -0.58 c
  (tools/test.py:4349).
- Velocity does not set the level (deliberate, recorded). In `-play` it rides the expression pedal
  slowly and sets the click and the percussion's touch.
- The sustain pedal and the mod wheel are the rotors' switch, only on channels the file wrote for
  an organ (recorded, src/midifile.cc:7544). There is no sustain.
- Keys outside a division's compass fold by octaves (src/tonewheel.cc:639-641); nothing is
  dropped and there is no voice limit.
- The model sits on the wind-bore class and is registered as a plucked string with the piano's
  design as a placeholder (src/tonewheel.h:72, src/bassinst.cc:242-249), which is what makes it
  one voice for every key. I found no harm from it beyond the dead per-key table above.
- The three research notes are of 2026-11-16 and 2026-11-17 and carry no later entry.

#### organ-plan (GM 20), and the model every church organ instrument shares
One model for all eight names (`src/organ.cc:27-32`): every key of every stop is its own pipe. A flue is a jet (a delay and a tanh) driving the air column's modes (`src/organpipe.h`); a reed is a beating tongue with a modal resonator, solved together each sample at 2x (`src/organreed.h`). Each pipe is tuned by a calibration where it stands, in one of 10 enclosures (4-line boxes, `src/organbox.h`), on a shared wind network (`src/organwind.h`), with its own early paths into a modelled church (`src/organroom.h`) and the organ's own late nave (`src/organnave.h`). `organ-plan` builds every stop (the large organ: 53 stops, 69 ranks, 3762 pipes; Organ.md "Two organs") and a registration plan (`src/organplan.cc`) chooses manuals and stops from the file's notes.

- [code] (high) **[partly fixed 2026-12-03: a manual's key beyond C2..C7 is played octaves in, reported as folded (a melody to G7 on the church organ: 5 of 25 notes, were silent; `PJ_ORGAN_FOLD` 0 as before); the silent ones were reported already ("not played"). The pedal's octave left to the owner (Organ.md, "Undecided"). Heard 2026-12-03: "these are good"; **[fixed 2026-12-04, the owner's choice "raise if needed": a pedal track with a key under C2 is raised an octave for the whole piece (the 16' at the file's pitch), a fitting one stays; BWV 549 89 silent pedal notes -> 0, the log says it; `PJ_ORGAN_PEDALUP=0` as before. Not heard]**]** In `-play`, notes outside the pipes' compass are silent, with no folding and no message. The planned note's key is sent unchanged (`src/midifile.cc:4881-4884` sets `*playKey = key`; `src/midifile.cc:7436, 7458` plays `key = pk`). Manual pipes exist only for keys 36..96 and Pedal pipes only for 36..67 (`src/organ.h:86`, `src/organ.cc:1081`, `1234`). Organ.md "Open bug: the pedal's octave in `-play`" records it for the pedal ("BWV 549's pedal track spans keys 24 to 48, so from the code 89 of its 250 notes have no pipe and stay silent ... Undecided"). The same holds for manual notes under C2 or over C7 and for pedal-track notes over G4 (the plan accepts a pedal track with up to 5 % of its notes above key 67, `src/organplan.cc:147`, `432`). `-note` refuses such keys instead. [run] `PJ_NOCALCACHE=1 pajupilli -inst principal-8 -note 30` and `-note 100` both printed "-note: the principal-8 plays MIDI 36..96"; `-note 60` printed "C4 target 261.6 Hz: played 261.7 Hz (+1 cents)".
- [code] (high) **[fixed 2026-12-03: modes to ~5 kHz (16 .. 80), weights as voiced to the 16th and falling above as 16/k; the Posaune 16' at its low C 22 -> 61 harmonics within 40 dB (to 4 kHz), a Trompete 8' at C2 bright round its formant and 10 dB down by 4-8 kHz; trims lowered by the added level, K-weighted at the regulation's keys (manual reeds 1.3-3.1 dB, pedal 8' 6.6, 16'/32' 10.4-11.1). The Posaune's top key (67) speaks in 212 ms against the test's 200 with or without this (PJ_ORGAN_REEDTOP=0); not its pressure (the bass's ramp to closing from 320 Hz instead of 200 moved it to 206 ms, G2 not at all): open]** **[looked at 2026-12-04: the 212 ms is the Posaune's attack shaping (Organ.md "The Posaune's attack"), not its reed: at key 67 to 70 % of the held level 212 ms with it, 130 with `PJ_POSAUNE_ATTACK_DB=0 PJ_POSAUNE_DARK_DB=0 PJ_POSAUNE_COLOR_DB=0` (the -2 dB alone 188, the -8 dB shelf alone 186: together they hold the level under 70 % until ~40 ms into the fade after the 170 ms hold); key 61 186 -> 128, key 55 114 -> 105. The test's limit for the Posaune is 260 ms since 2026-12-03 for this reason; the reed speaks in ~130 ms]** Every reed pipe has at most 16 resonator modes, and its sound is the sum of those modes only, so no reed radiates anything above 16 times its pitch, and the top six of the 16 are tapered. `src/organreed.h:34` (`maxModes = 16`), `:62-64`, `:92-98` (the raised-cosine taper "over the last six", added because the last mode "rang ... a narrow spike ... at ~17 x the pitch"), `:217-224` (the output is `rad`, the modes' weighted sum); `reedVoicing` never raises the count (`src/organ.cc:303-360`; `grep maxModes` finds only the flues' 16 and 24). Expected: the Posaune 16' at its low C (32.7 Hz) has nothing above about 523 Hz, the Contra Posaune 32' nothing above about 262 Hz, a Trompete 8' at C2 nothing above about 1 kHz. The research's own table gives "16′ C2: ≥ 75 harmonics to 5 kHz" for a Posaune and "~45 harmonics each to 1.5 kHz at C1" for the Contra Posaune (research/church_organ.md §3 table and §6). The tests check the reeds' top two octaves only (`tools/test.py`, organ_stops, "the reeds' treble").
- [inferred] (high) **[fixed 2026-12-03: the organ keeps its paths and nave only when the piece's room is the church;
  in any other the ensemble tells it so before the first sample (`Tube::playedIn`) and it stands in that room like the
  others (`PJ_ORGAN_OWNROOM=1`: the old way). A C-G-E chord released at 2 s: 30 dB down after 2.93 s in every room
  before; now church 2.93, hall 0.52, concert 0.67 s. Its level against a grand's chord: church 10 dB under (as before),
  hall 6 (was 18), concert 6 (was 8). The positive organ (Positiv stops, own place) still not built. Not heard]** The organ always sounds in its own stone church, whatever room the piece is in. `ownEarly()` and `ownLate()` return the paths' and the nave's switches only (`src/organ.h:125-127`), the ensemble then gives the shared room nothing of it (`src/ensemble.cc:1208-1215`), and nothing in `src/organ.cc`, `organroom.h` or `organnave.h` reads the room's name. So when `-play` puts a piece "in the concert hall" (timpani and an organ, `src/midifile.cc:5065`) or "in the hall, on a positive organ" (`src/midifile.cc:5079`), the orchestra is in that room and the organ is still on a west gallery 7 m up in a 50 x 18.3 x 21.5 m nave ringing 5.3 to 8 s (`src/organnave.h:84-86`). research/church_organ.md §10a says it: "Not done: the positive is the church organ's Positiv stops in its own place and room coupling, not a small instrument beside the cello". Not checked by rendering.
- [code] (high, rule break) **[fixed (b440894): the draw is an `Rng` seeded by `randomSeed(stop, key)`, `src/organ.cc:1210`; checked 2026-12-03, no other copy of the hash's constants outside src/rng.h]** A home-made random generator. Each Posaune pipe's attack colour is drawn from an inline multiplicative hash, not from `Rng`: `src/organ.cc:1208-1209` (`uint64_t h = (uint64_t(m) + 1) * 0x9E3779B97F4A7C15ull;` then `h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 32; h += 0x9E3779B97F4A7C15ull`). It sets the centre frequency, the peak or dip and the tilt of that pipe's speech filter. The repository's CLAUDE.md forbids this ("no inline LCGs ... multiplicative hashes"). The puffs' aims next to it use `Rng` properly (`src/organ.cc:1860`). Two other multiplications are not random sources and are not counted: the calibration cache's file-name hash (FNV-1a, `src/organ.cc:1249-1252`) and the held chord's signature (`sig * 1000003`, `src/organ.cc:2105`, `2126`).
- [code] (medium) **[fixed 2026-12-04 for the chimney (`PJ_ROHR_TUBE`, 0: as before): the Rohrflöte's, Rohrgedackt's and Janakkala's Rohrflöts' chimney is a tube: the body and the chimney as two lines, the pipe's resonances, each one's share of the mouth's admittance, its top's flow (radiated as a source of its own) and radiation loss computed from them, the chimney's length set so a resonance falls on the 5th (`src/organpipe.h` chimneyModes; Organ.md "The chiff from the jet, and the chimney as a tube"). Its resonances are inharmonic (1, 2.78, 4.44, 5.00, 6.54 ... x); the twelfth weaker than the Gedackt's, the 5th on its resonance at half a plain mode's share. The tube alone left the octave and the 5th at the Gedackt's level, so the stop is voiced for it (languid offset `PJ_ROHR_BFRAC`, brighter jet `PJ_ROHR_BRIGHT`, `PJ_ROHR_TUBEROLL`): C2/C4 octave -34/-32, 5th -24/-30 dB (Gedackt -64/-48, -34/-37). Still drawn by weights, not by the pipe's shape: every flue's jet spectrum (`modeTilt`, `rollK`), the open pipes' octave (`openEven`, `evenTilt`: the languid's offset as a weight), the Quintadena's twelfth (the old Gaussian `chimneyBoost` at k = 3, `src/organ.cc` quintadena()), the Flûte harmonique's hole (`stretch`, `openEven`, `rollK` by hand in harmonicFlute()), the Gemshorn's taper (`openEven`, `evenTilt`, `rollK` in gemshorn()), the strings' frein as a bandwidth (`freinHz`), the stopped pipes' even modes (none at all), and the Q law (`q1`, `qRise`, `qCap`) for every family. Not rebuilt]** **[looked at 2026-12-04: no published Rohrflöte spectrum with its chimney's length found (web search), so the chimney stays a lift round harmonic 5; what a tube resonance and a flared or capped reed resonator would need is in research/church_organ.md §3b. The Flûte harmonique now uses the stretch (+2 % per mode) for its hole]** A flue pipe's spectrum is drawn by the voicer's weights, not computed from the pipe's shape. Each mode's drive is `k^-modeTilt x exp(-((k-1)/rollK)^2) x even x chimney` (`src/organpipe.h:164-170`), with the numbers per family fitted to a recorded sample set of seven stops (`src/organ.cc:44-48`, `164-170`, `236-240`; research/church_organ.md §8a). There is no diameter, mouth width or cut-up in the model; the modes sit at `k f (1 + stretch (k - 1))` with one stretch, -0.0015, for every family (`src/organpipe.h:50`, `:130`). The chimney of a Rohrflöte is a Gaussian lift round harmonic number 5 on every key (`chimneyK`, `src/organpipe.h:99`, `:167-168`), not a resonance of a tube of some length.
- [code] (medium) **[fixed 2026-12-04: own voices where the literature differs (research/church_organ.md §3b, sources there), each by its knob (0: as before) and re-regulated K-weighted at the regulation's keys: the Flûte harmonique's modes stretched off the harmonics by the hole (C5: H2 -25 -> -39, H3 -20 -> -29, H4 -30 -> -41 dB: the 2nd under the 3rd, as Pykett's Malvern pipe; `PJ_ORGAN_HARMFLUTE`); the Gemshorn conical (H2 -18..-22 -> -29..-31, H5 -44..-52 -> -25..-30 dB; `PJ_ORGAN_GEMSHORN`); the Salicional 0.6 of the way from the Principal to the Gamba (C4 H3 -16 -> -25, H5 -18 -> -35; `PJ_ORGAN_SALICIONAL`); the Violonbass a string from its own bottom (its lower octave had been a Principal by the Gamba's bass bridge; D2 H3 -15 -> -7, H4 -15 -> -6 dB; `PJ_ORGAN_VIOLON`); the Dulcians short-resonator reeds (C4 harmonics 2-5 +1..+4 dB over the fundamental, were -3..-7 under; their level +11 dB, trimmed; `PJ_ORGAN_DULCIAN`); the French Trompette and Clairon brighter in the bass (`PJ_ORGAN_FRENCHREED`); the chamade the brightest, horizontal on the Rückpositiv's front, its bells out over the rail aimed into the nave (`PJ_ORGAN_CHAMADE`, `PJ_CHAMADE_LOBE`, `PJ_CHAMADE_FIELD`). Left as right for them: the Blockflöte (open flute), the stopped basses (Gedackt), the Posaune, Contra Posaune, Trompete and Klarine (trumpet). Not heard yet]** Many stops borrow another family's voicing (`kStops`, `src/organ.cc:394-541`, ten families in all, `src/organ.cc:292`). The Gemshorn (conical) and the Blockflöte are the open flute; the Flûte harmonique is the open flute with Q x 1.6 and a weaker octave, not a double-length overblown pipe (`src/organ.cc:219-233`); the Dulcian is the Fagott; the Violonbass and the Salicional are the Gamba; the Subbass, Bourdon, Untersatz 32' and Gedacktbass are the Gedackt; every trumpet from the Clairon to the Contra Posaune 32' and the chamade is one "trumpet". The Trompette en chamade has no place or aim of its own: it stands in the Positiv's case as a vertical reed 3 dB louder (`src/organ.cc:459`, and no other use of the token outside the tables).
- [code] (medium) The reeds' levels are held up by two gain tables. The regulation adds +24.2 to +49.7 dB to every reed (flues: -0.7 to +16.7 dB) so they balance the Principal (`src/organ.cc:567-620`: `oboe8` 24.2, `trompete8` 30.3, `posaune16` 39.0, `fagott16` 44.8, `contraposaune32` 49.7). On top, each reed is "regulated from middle C up, 12 dB down at C5 and 6 dB per octave more" because "from middle C to C7 the reeds rose ~27 dB" in the model (`src/organ.cc:350-367`). A reed's formant is a Gaussian weight on the output's modes (`src/organreed.h:89-91`), a filter where a flared or capped top would be.
- [code] [note] (medium) **[fixed 2026-12-04 (`PJ_ORGAN_JETCHIFF`, 0: the drawn chiff, as before to the bit): the chiff comes from the jet. The edge tone (the lip's field from the jet's swing, carried back with the jet: its stage 3 v x the pitch on open pipes, 2 v on stopped, sweeping as the foot fills and ringing the modes it passes, fading by itself as the column saturates the jet) and the slow jet's larger gain (v^-0.5, exp(0.5 (1/v - 1))). The drawn boost is off. Principal 8' C2..C6 leads +8 +1 +3 +3 +2 dB (drawn +1..+6), speech 202 122 77 49 38 ms (was 245 151 92 59 45: middle C passes the test's 90 ms; the Montre ~86). Gedackt twelfth +1..+2 (drawn +1..+5), middle C 69 ms (was 93). Small stops Waldflöte +11.4, Superoctave +7.7, Gedacktflöte 4' +3.7 dB. Steady harmonics within 1 dB, calibration 0 of 3762 / 3068 pipes off by more than 1 c. Cost +8-12 %. Left: leads scatter more from key to key (sd 3-9 dB on the small stops); an edge gain over ~1.2 (open) lets keys start overblown, 0.9 has margin but not much; the small pipes keep a factor of their own (`PJ_SMALL_EDGE*`); the puff is still a drawn noise envelope. Not heard yet]** **[looked at 2026-12-04: the jet's own lead as built does nothing measurable. The Principal 8' alone at F#2-F#6, the octave's time to -6 dB of its held level against the fundamental's: with the chiff (default) the octave leads by 1-5 ms and overshoots +1.1 .. +2.9 dB from F#4 up; the chiff off, the octave trails by 3-12 ms (F#2-F#5) with no overshoot (+0.1 dB); the chiff off and `PJ_PRIN_LEAD` 0.5 or 1, the same within 2 ms and 0.1 dB, and still with the foot 2x or 4x slower (`PJ_PRIN_FOOT`; the speech then 10-30 % slower). Why: the slow jet's longer travel favours the octave only near a speed ~0.4 (tau 5/8 of the fundamental's period: a quarter of the octave's, mod its period), a foot pressure ~0.16, which the foot passes in ~0.3 of its rise time (~3 ms at middle C), while the octave's mode needs ~Q / (pi f) ~ 18-36 ms to ring up. A jet-made onset needs a foot that lingers at low pressure (the toe's restriction and the foot's volume, the pallet's opening profile), not a stronger hearing; nothing adopted, the drawn chiff stays]** The attack's chiff and puff are drawn envelopes. The chiff is the first overtone's drive multiplied by `1 + chiff`, fading over `chiffTime` (`src/organpipe.h:259-267`); the puff is filtered noise times a decaying envelope (`:300-302`). research/church_organ.md §8a: "Not built: ... A principal's octave-first onset by the jet itself (the chiff stands in for it)". The knob meant for it is at 0 with the comment "tried: the foot fills too fast for it to tell; an open question" (`PJ_PRIN_LEAD`, `src/organ.cc:181-183`).
- [code] [note] (medium) **[fixed 2026-12-04 for the release: every reed stop of both organs measured alone (`-seq`, C2 C3 C4 C5 C6 on the manuals, C2 C3 C4 G4 on the pedal; the 4-12 kHz band after key-up against the held note, 5 ms frames). The swell showed in 17 of the 22 reed stops (all but the Clairon, the Schalmey, the Klarine and the two Posaunes): C2 of every 8' and 16' (+9.7 .. +15.5 dB for 75-130 ms), C3 of the 16's (+6.3 .. +11.5 dB, 65-80 ms), the Contra Posaune 32' at every key (+14.2, +12.6, +8.1, +5.2 dB, 60-175 ms), smaller late bumps on the pedal's 8' and 4' and the Schalmey's top (+3 .. +4.8 dB, 25-60 ms); the Clairon and the Schalmey's bass none. Now every reed takes the Posaune's release in kind: the turbulence follows the foot's pressure down as p^4 and not back (`PJ_REED_RELNOISE`, the swell's cause), the tongue damped as the pallet closes by 20 x its own damping (`PJ_REED_RELDAMP`: a damping ratio ~0.5 at its Q 20, the least that took the late bumps; the Posaune keeps its 200, ~5x critical, chosen by ear for its heavy tongue); the closing time as it was (`PJ_REED_CLOSE` 1); `PJ_REED_RELEASE=0`: as before. After: the band's peak after key-up at most +3.3 dB for at most 20 ms on every stop and key (the Posaune's own +3.6 for 5-10 ms), the bass keys' 8-16 dB swells gone; the tails shorter (the 100-1000 Hz band -40 dB 30-90 ms sooner on most keys, at a few top keys of the oboe, Trompette, Clairon and Krumphorn 10-60 ms later). The Posaune and Janakkala's Posaun unchanged. Not heard yet]** The Posaune 16' carries a stack of corrections that no other stop has (Organ.md "The Posaune's attack", "The release puff"; `src/organ.cc:1203-1231`, `src/organ.h:169-193`): for about 170 ms of each note its sound is turned down 2 dB, shelved -8 dB above 500 Hz and coloured by a random peak or dip of up to 2.5 dB per pipe; 60 % of that attack is sent out from the tower's open front (`PJ_POSAUNE_OPEN`, `src/organ.cc:2067`); at the release the tongue's damping is raised up to 200 times and the turbulence follows the foot's pressure to the 4th power. Every pedal reed is also shelved 5 dB down above 300 Hz "by the casework" (`src/organ.cc:1198-1202`). Organ.md says of the release fix: "Other reeds still have the old behaviour", which for the Posaune was the 4-12 kHz band swelling 8-12 dB over the held note for about 100 ms after key-up. In the code the release damping and noise are set only for `posaune16` and `j_p_posaun16` (`src/organ.cc:1203`, `1219-1221`). Whether the other reeds show the swell was not checked.
- [code] [note] (medium) Stability rests on switches and factors that were turned down after trouble. The reeds do not hear their enclosure at all (`PJ_REED_HEAR` 0, `src/organ.cc:1190-1194`: "even a twentieth of a flue's hearing, the low reeds' loud sound ... howled on after the keys' release"); only 0.3 of a reed's sound enters the field the flues hear (`PJ_REED_FIELD`, `src/organ.cc:2051-2054`: a loud reed "pushed the flues near it off their oscillation"); the flues' coupling to the field is 0.3 (`src/organ.cc:730-735`: at full strength "pulled detuned unisons 10 c and more and set up slow warbles"); the tongue's travel is stopped at -0.5 because "unbounded, the wider gap's flow fed the resonator without limit" (`src/organreed.h:180-183`). The pipes' head start from sounding partials is off and marked "to be reworked" (`PJ_ORGAN_SYMP` 0, `src/organ.cc:1019`; `PJ_ORGAN_PRESET` 0, `:1627-1631`; MANUAL.md "A head start from the room (off for now)").
- [code] (medium) **[fixed 2026-12-04: the calibration keeps each pipe's last measured error (a flue's at its last pass, a reed's where it was left; never spoke: none), stores it in the cache, and says once, from the cache too, what it could not do: `organ: calibration of N pipes: K off by more than 5 c (the worst six named), M not speaking (named)` (`PJ_CAL_WARN_C`, 5; `PJ_CAL_SAY`: the line always). Both organs counted: the large organ 5 of 3762 off (all the Contra Posaune 32': C2 +12, C#2 +12, F2 +9, G#2 +7, B2 +5 c), none mute; Janakkala's 3068 all within 5 c, none mute]** **[the Contra Posaune fixed 2026-12-04: not the calibration's search but the reed's float resonator. At 96 kHz a 16-60 Hz mode's pole lies within 1e-4 of the unit circle and its float a1 = 2 r cos w ~ 2 - w^2 keeps w^2 to a few ulps, so the lowest mode could move only in steps of ~10 % at 16 Hz, ~3 % at 32, ~0.7 % at 65: the pitch sat on plateaus (C2: 15.97 Hz at tunings 1.0157 and 1.0187) and jumped (16.39 at 1.0202). The modes of reed pipes below 80 Hz now run in double (`src/organreed.h`, `PJ_ORGAN_REEDDBL_HZ`, 80; 0: float, bit for bit as before). Every reed pipe of both organs within 1 c in the calibration (were: the Contra Posaune C2-B2 +5..+12 c and up to A#3 +2..+5, the 16's basses +2..+5, 24 of the 677 reed pipes over 2 c); in renders (the test's FFT) the Contra Posaune's C#2 -12.7 -> +0.1 c, F2 -9.7 -> +0.2, C3 -4.5 -> 0.0, the Posaune's and Trompete 16's C2 -4.5 -> 0.0. The large organ: 0 of 3762 off by more than 5 c (worst 0.94 c), Janakkala 0 of 3068 (worst 0.91). The 16's timbre within 1 dB to the 16th harmonic; the double loop not slower. Not heard yet]** The calibration can fail quietly. A reed's pitch "follows a retuning unevenly ... a plateau, then steep", "jumps between two regimes" (`src/organ.cc:1343-1345`, `1366-1368`); the code tries six secant steps, then a scan of 31 tunings 0.1 % apart, and keeps the best it found whatever the error. A pipe that does not speak in the measurement (`got <= 0`, `src/organ.cc:1355`) is left as it was. Nothing is printed in either case unless `PJ_CALDBG` is set. The tests cover the large organ's stops at three keys each within 5 cents (`tools/test.py` organ_stops, "every stop speaks at its pitch").
- [inferred] (medium) **[looked at 2026-12-04: they follow. Held chords (C-E-G-C, F-A-C-F, D-F#-A-D-F#, 3 s each) on the Principal, Gedackt, Rohrgedackt, Trompete, Trompette, Oboe and Cromorne together, the pitch log against where each pipe is asked to be (its just offset included): reeds within -0.89 .. +0.85 c (the Trompete's D3 -0.89, with the tuning off -0.26), flues within +-0.51 c; nothing to fix]** The adaptive tuning (the default, jyrki-spectral) retunes every pipe of a key by the same ratio (`retune`, `src/organ.h:230-233`), up to 30 cents. For the reeds the calibration's own comment says the pitch does not follow a retuning evenly, so a reed asked to move a few cents may move by another amount. Expected: reeds a little off the flues of the same key in held chords. Not checked; the pitch log (`PJ_ORGAN_PITCHLOG`) would show it.
- [code] [note] (medium) **[fixed 2026-12-04 in part: (1) the tremulant is a vent in the reservoir thrown open by a small pneumatic motor (a bellows filled from the reservoir through a hole, tripping at 0.85 of the working pressure, emptying through the vent to 0.4: `PJ_TREM_VENT`, 0: the old sine; `PJ_TREM_VENTG` 340 L/s, `PJ_TREM_RATE` 5.5 Hz unloaded). Measured, the swell's Gedackt C5 alone: 5.43 Hz, 9.2 % p-p, the chest's mean 0.959; under a full swell (12 stops, a 6-note chord, 44 L/s): 5.30 Hz, 11.9 % p-p, mean 0.936 - slower and deeper by the demand, no rule (the old beater: 5.5 Hz, 12.6 and 13.7 % p-p either way). A wind starved below the trip stops it, as a real one. (2) A pallet box per division behind its conveyance (an inertance into ~0.7 m^3 of chest, ~19 Hz, a concussion bellows damping it: `PJ_WIND_BOX`, 0: none; the pedal's box 2.5x): a hymn plenum chord (4.9 L/s) dips its chest 0.16 % for ~20 ms (was 0.00), one note 0.01 %, the full organ's sag 9.9 % as before (10.1). The research's 1-2 % for a hymn chord would need a box ~6x stiffer, which would dip the full organ ~40 %: not taken. (3) The pressure read once a block: steps of at most 0.09 % a block (rms 0.05 % under the tremulant), its sidebands round 3 kHz at the noise floor (-93..-96 dB re the tone, the same either way): inaudible; the pipes now read the last block's pressures sample by sample anyway (`PJ_WIND_SMOOTH`). (4) `PJ_WIND_PITCH`: the pipes alone (rule 0, `PJ_WIND_FIX` 0.92 against 1, five keys each) droop -1.4..-2.8 c (Principal), -1.6..-2.6 (Gedackt), -1.4..-3.0 (Gamba) at -8 %, ~0.25 c a %, half the research's 0.3-0.6 and the user's 4 c; with the rule -3.0..-6.6 c (~0.54 c a %). The rule stays; the reeds go +0.4..+1.6 c sharp by themselves. Still a lumped network: a pipe's flow a formula, no trunk waveguide, no key channels. Not heard yet]** **[fixed 2026-12-04, the pallet box's dip: it was small because the box was drawn by the pipes' steady flow alone, rising over the pallet's 24 ms and the foot's 6 ms, slower than the box's ~13 ms quarter period (the conveyance kept up; the regulator's ~4 Hz loop and the four-division lumping were not the cause): the air an opening pallet puts into its key channel was missing. Each key's channel on each chest now has its own state (`src/organwind.h` groove(): ~2 L at middle C, wider in the bass, the pedal's x4, filled through the pallet as an orifice within ~3 ms, emptied through its pipes once shut; an open full channel joins the box's air at no cost), the pipes' feet draw their own fill (0.3 L per L/s of flow), the box's own air 0.6 m^3 (~24 Hz; was 0.95 m^3 by the old constants, holding the channels): `PJ_WIND_GROOVE`, `PJ_WIND_GROOVEPED`, `PJ_WIND_PALLETG`, `PJ_WIND_FEET`, `PJ_WIND_BOXL`; all three of GROOVE, FEET, BOXL at 0: as before to the bit. Plenum, keys together: one key 0.02 -> 0.26 %, a 4-note hymn chord 0.26 -> 1.14 % (at 3 ms, recovered by ~13 ms, +0.08 % overshoot), six keys 0.32 -> 1.57 %, a coupled tutti chord 2.0/2.9 -> 3.0/4.5 % (HW/SW); a `-play` hymn on the coupled fonds 0.3-0.5 -> 0.6-1.2 % a chord. The held sag, the tremulant (5.43 Hz, 9.5 -> 9.3 % p-p) and the pipes' held tuning (within 0.02 c; 805 pipes recalibrated, none off by 5 c) unchanged; no measurable cost. Not built: the channel's pressure as the pipes' foot (they still read the box), a trunk waveguide. Not heard yet]** The wind is simpler than the design it cites. research/church_organ.md §4a.5 lists a blower, a main reservoir, regulators with mass, trunks with inertance, chests and key channels. Built: one plenum, one regulator valve and one compliance per division (`src/organwind.h:1-17`, `:65-96`). The tremulant is a sine of fixed rate added to the chest's volume (`:70-75`), where §4a.4 wanted "a periodically opened vent" whose "depth and even its rate then depend on the demand ... no rule is written for it". Only the Schwellwerk and the Positiv have one (`src/organ.cc:889-891`, `1609-1610`). A pipe's flow is a formula of its pitch and family, not the model's own jet flow (`src/organ.cc:1136`). The pressure is read once per 16-sample block (`src/organ.cc:2394`). There is no dip in the pallet box when a key opens; Organ.md "Valve overshoot (trial, off by default)" says "If adopted, flues should get this too, and `organwind.h` should supply the pallet box's dip". The flues' droop under a sagging wind is helped by an added rule (`PJ_WIND_PITCH` 0.6, `src/organ.cc:1014-1016`), although §4a.5 says the droop should "come out of the pipe models themselves, not from a pitch or gain rule".
- [code] (medium) **[fixed 2026-12-04 for the expression: a planned organ's channel whose CC 11 moves (changed twice or more, over 16 steps or more) plays its swell: the boxes follow it (0 closed .. 127 open) instead of the plan's openings, and -play says so (`PJ_ORGAN_FILESWELL`, 0: swallowed as before); a value set once stays the mixer's. CC 7 stays the channel's fader (a mix level, every instrument's). Looked at, and left as they are: the sustain pedal (an organ has none: a key sounds while held), pitch bend and the mod wheel (a pipe organ has no bend or vibrato; its tremulant is a stop), aftertouch (a pallet opens the same however pressed). Live drawing of stops still not built]** What a MIDI file or a controller can say to it is narrow. Velocity is ignored (deliberate: "a pallet opens the same however the key is struck", `src/organ.h:24-25`). The sustain pedal does nothing (`src/organ.cc:2575`). Pitch bend, the mod wheel and aftertouch do nothing (`OrganPlayer` uses none of `roll_`, flutter or vibrato; with a plan the breath is ignored too, `src/organ.cc:2580-2583`). A file's expression (CC 11) on a planned organ is swallowed: "a plan's swell wins" (`src/midifile.cc:7565-7574`), although research/church_organ.md §6.2 planned "CC11/CC7 open and close the swell box". Played live there is no way to draw or retire a stop: `OrganPlayer` has no `setKnob`, `src/live.cc` has no organ code, and the stops come from `PJ_ORGAN_STOPS` at the start. The research's §10 (eight presets on the pads, tremulant, wind and room on knobs) is not built.
- [note] [code] (medium) **[looked at 2026-12-04: both still measure so and share one cause, the swell box's field summed with each pipe's direct sound at one point of its opening (`src/organbox.h` step: a single coherent readout): the Flöte 4' C6 sits 16.2 dB under its neighbours (C#6, B5 within 2 dB; the Flûte harmonique's C6 in the Hauptwerk's case 10 dB), the same with the jets deaf to the box (`PJ_ORGAN_COUPLE=0`) and with the wind steady, gone with the box's field out of the output (`PJ_SWELL_FIELD=0`: -35.1 against its neighbours' -33.0, -36.2) or with the box 4 % wider; in the church -6 dB. The Gamba's scoop: C3 -65 c at -10 dB, over 10 c for 53 ms, D3 -34 c for 18 ms, E3 a dip to -66 c at 126 ms; without the box's field in the output -23..-27 c for ~23 ms (the jet's own slow start, §8a's 'pipe alone'). A real opening (2.6 x 2.4 m, many wavelengths at 2 kHz) radiates the box's diffuse field over the whole hemisphere: towards the listener its coherent part is far weaker than the direct sound's, so no 16 dB notch. Not changed here: the fix (the field read over the opening's area, its coherent share falling above ~c / (2 sqrt(area)), the rest into the room) changes every boxed stop's sound and the nave's feed, and needs its own regulation pass; open]** **[fixed 2026-12-04: the field taken over the whole opening (`src/organbox.h`, `PJ_ORGAN_BOXFIELD`, 0 as before): only its share coherent towards the listener (a one-pole at c / (2 sqrt(area)), 57-83 Hz) joins the direct sound; the rest, the same power, into the nave's late field on its own input (elsewhere to the two microphones as two places on the opening). Dry, alone, each key against its neighbours: the Flöte 4' C6 -16.2 -> +2.9 dB (its worst key C5..C7 -5.5, none under -6), the Flûte harmonique's C6 -9.6 -> -0.1 (worst -6.4, at A5), the Gedackt 8', Gamba, Oboe, Rohrgedackt, Gedacktflöte within 0.3 dB of before in their spread (rms 0.3-1.8 dB). The Gamba's attacks: C3 -65 c over 10 c for 53 ms -> +13 c at most, 9 ms; D3 -34 c / 18 ms -> -29 c / 28 ms (the pipe alone -26 c / 23 ms); E3's dip -66 c at 126 ms over 113 ms -> -52 c at its first frame, 9 ms. Every stop of both organs re-regulated in the church to its old level (37 keys, the Pedal's 25; 37 stops moved 0.2-1.2 dB). In the church a held flute key's level still scatters +-5 dB from key to key, the same with the box's field out or the early sound off: the nave's late field at the microphones (a pure tone in a reverberant room), not the box. Not heard]** Recorded open faults in research/church_organ.md §8a, none marked mended: a few swell flutes' keys (for example the Flöte 4' C6) have a held level "10-15 dB under their neighbours' in the box ... open"; the strings keep "a quick scoop from flat at C3-D3 (up to ~40 c above -10 dB for ~30 ms)"; for the reeds' top "Not taken: a flue reprise ... and harmonic (double-length) treble resonators". research/organ_room_coupling.md §6: "The geometry is placeholders: the case's depth, the impost's height ... whether the case has a roof, the Rückpositiv's size", and "The pedal towers and the Positiv were laid out but not measured with pipes"; §3.5 "The room back into each pipe [design; not prototyped]": every enclosure still hears one church signal (`church_[s]`, `src/organ.cc:2390-2392`). Organ.md: "Not built: a coupled chamber behind the altar". Not checked whether the first two still measure so.
- [inferred] (medium) **[fixed 2026-12-04: a Rückpositiv's size, 2.8 x 3.1 x 1.1 m, hung on the gallery's parapet (its chest at the floor's level, the mouths at 7.6 m; the organroom's case and the two enclosures set from one `rpGeom`), its ranks laid out within its depth, row 0 at the front to the last at the back ~7 cm apart (`PJ_ORGAN_RPCASE`; 0: as before). Each row now its own depth for the case's modes and its paths: at middle C the direct taps 0.43 (front) .. 0.20 (back), the reflections 0.34 .. 0.06 (were 0.24 and 0.24-0.30 for every row from the fourth). The chamade out of the case (above). Every Positiv stop of both organs re-regulated in it, dry and then in the church (-play, 37 keys each, against itself before: the Dulcian had lost 5.7 dB there, the chamade 5.0): trims +1.9 .. -2.4 dB, the chamade -7.2 (dry ~5 dB louder than before, in the church as before), the Dulcians +3.3/+3.4. Not heard yet]** Placeholder geometry shows in the Positiv: each half of its case is 1.1 x 1.4 x 0.7 m (`src/organ.cc:753`), yet 17 ranks stand in it at rows up to 13, 0.12 m apart (`src/organ.cc:1158-1159`), among them a Principal 8', a Dulcian 16' and the chamade. Positions outside the box are clamped (`src/organbox.h:89`, `src/organroom.h:84-86`), so the rows from about the fourth back share one depth for the box's modes and for the paths.
- [code] (low) **[fixed 2026-12-04: sub- and super-octave couplers on each manual's own chest (`hw-sub`, `hw-super`, `sw-sub`, `sw-super`, `pos-sub`, `pos-super`, in a registration or `PJ_ORGAN_STOPS`): a key, or one coupled to it, opens its chest's key an octave below or above; past C2 and C7 there is no pipe (a 61-note chest, as most; the research names no extended chest); they carry through the unison couplers; a key they open is tuned with the held ones. The plan draws them only in the French romantic grand choeur: the swell's octaves aiguës at ff, its octaves graves too at fff (`PJ_ORGAN_OCTCOUPLERS`, 0: none); never in the Baroque plans. Not heard yet]** Octave couplers are not built; only the six unison couplers between divisions exist (`src/organ.cc:1606-1608`). research/church_organ.md §4 and §6 list "all couplers incl. sub/super".
- [note] (low) **[looked at 2026-12-04: already done - `src/organ.cc` includes `src/detune.h` and scales the céleste's offset and the pipes' and ranks' Hz by `detuneAll()` (Detuning.md §9.2 step 2, "built 2026-12-03"); nothing left]** The church organ's detunings (each pipe and each rank up to 1/4.5 Hz off, the céleste 6 cents sharp) are not yet under the shared scale `PJ_DETUNE`: Detuning.md §9.2 step 2 lists "the church organ's céleste and pipes" as work not done, and `src/organ.cc` does not include `src/detune.h`.
- [code] (low) **[fixed 2026-12-04: `pedalOn_` is written by `refreshKeys` (a key whose Pedal pipes sound, from the pedal or riding on a manual key), so that key takes the pedal's 15 c (`PJ_ORGAN_PEDALON`, 0: never marked, as before)]** A dead member. The pedal's narrower tuning range (15 cents) is given to a key when `heldOn_[3][m] || pedalOn_[m]` (`src/organ.cc:2147`), but `pedalOn_` is declared (`src/organ.h:287`) and never written. When the Pedal's stops ride on the lowest manual key (no pedal track, or `-inst organ`), that key keeps the manuals' 30 cents.
- [inferred] (low) **[fixed 2026-12-04: confirmed by running a FluePipe alone (the Principal's voicing): at C2, C3 and C4 the read wrapped in 515-1146 samples of the attack (from ~0.5 ms) and in ~41 000-44 600 of the release's (nearly all of its tail); at A4 and C5 never. The 8' keys that wrap at the chest's full wind: C1, B1, C2, B2, C3, C4; at a 10 % sag also C#1-C#5's neighbours (11 keys). The line is now sized for tau / 0.35 x (1 + windTau) / 0.9 (the foot empty, the wind sagged to nothing, the pitch down to x0.9) and the read clamped inside it; the fraction taken from tau, not from the read position (`PJ_ORGAN_JETLINE=0`: as before). Measured (`-inst principal-8`, dry): the pitch 50-200 ms after key-up swung (sd) 31 / 25 / 49 c at C2 / C3 / C4 with its median at -15 / +14 / +25 c, now 12 / 9 / 44 c at -13 / -1 / -39 c (falling flat with the wind, as it should; C4's tail is under -40 dB by 160 ms, its last part noise); the tails -40 dB at 945 / 445 / 200 ms, now 850 / 335 / 160 ms (the wrapped jet kept feeding them). Held notes: level within 0.02 dB, pitch within 0.01 c, harmonics within 0.1 dB (C2, C3, C4; the waveforms differ from the attack's first ms, as the attack changed); A4 (no wrap) -89 dB difference. The attack: the wrapped read had sped those keys' speech; the Principal's middle C now 92 ms to 70 % (was 87), its 8' C 245 (was 242): the test's middle C limit (90) fails by 2 ms; the keys above C4 (never wrapped) are unchanged. Not heard yet]** The jet's delay line can be shorter than the delay asked of it. Its length is the power of two at or above `2.5 x tau + 8` (`src/organpipe.h:149`), but the delay grows to `tau / 0.35 = 2.86 x tau` while the foot's pressure is low (`:232`), and more under a sagging wind. For the Principal's middle C: tau 45.9 samples, the line 128 samples, the largest delay 131 samples; for its 8' C: 183.5, 512, 524. The read then wraps to a delay of a few samples (`:233-234`). For A4 (tau 27.3, line 128, largest 78) it does not. Expected: on some keys and not others the jet's phase jumps during the last part of a release and the first milliseconds of an attack, while the pressure is under about 13 % of the chest's. Not checked by running.
- [inferred] (low) **[fixed 2026-12-04: measured first. A 2x pipe's breath sat 8-9 dB under a 1x neighbour's at 250-1000 Hz and 3 dB under at 2-4 kHz (its centre 10.6 kHz against 8.5), a 4x pipe's 17 / 13 / 6 dB under (centre 12.8 kHz): the same breath an octave or two higher and 2-5 dB softer overall; the attack's noise likewise (centre 6.4 / 8.4 kHz against 5.3). Now the breath's and the puff's filters keep their corners in Hz (a one-pole's pole mapped to the pipe's rate), the noise its level per Hz (x sqrt(os)) and the differencing its slope (x os) (`PJ_ORGAN_OSNOISE=0`: as before): the Superoctave 2' in the church, its breath floor at keys 76 (2x) and 91 (4x) within 1 dB of key 75's (1x) in every band from 250 Hz to 16 kHz (were 8 and 17 dB under at 250-500 Hz); 1x pipes byte-identical. The output brought down by src/decimator.h's low-pass (61 taps at 2x, 121 at 4x, 0.31 ms) in play and in the calibration alike (its mouth, top and puff; reset when the pipe sleeps; `PJ_ORGAN_DECIM=0`: the plain average). Folded harmonics below 20 kHz, re the fundamental: a pipe alone at 2.6 kHz (2x) -43 -> -102 dB, 5.9 kHz (2x) -32 -> -96, 6.1 kHz (4x) -32 -> -91, 8 kHz (4x) -29 -> -68; in the church the Superoctave's keys 76, 90, 91: -43 -> -84, -32 -> -96, -35 -> -88 dB (what lies at 24-28 kHz still folds into 20-24 kHz, by the decimator's design). Cost: +9 % instructions with the Principal 8', Octave 4', Superoctave 2', Mixtur and Cymbel drawn (random playing). The reed's `0.6f` is the same for every reed (all run at 2x of the output: no pipe off its neighbours); left. Not heard yet]** **[the 20-24 kHz fold fixed 2026-12-04: the organ's low-pass now 80 dB down from the output's Nyquist, 24 kHz, flat to 20 (`PJ_ORGAN_DECIM` 2, `PJ_ORGAN_DECIM_TW` 4000 Hz; 1: from 28 kHz as above, bit for bit; `src/decimator.h` takes the band's edges, the leads' filter unchanged): 123 taps at 2x, 243 at 4x, 0.63 ms (was 0.31). The Superoctave 2' alone, its harmonics at 24-28 kHz folded into 20-24 kHz: C7 -29 -> -98 dB re the fundamental, G6 -40 -> -109, C6 -48 -> -114, E6 -63 -> -96, E5 -77 -> -104; F6's 5th at 27.9 kHz -100 -> -91 (both filters' 80 dB there). A plenum16 top chord's strongest line above 20 kHz -28 -> -33 dB re its strongest. Cost +2.5 % instructions, +1.6 % cycles over the 28 kHz filter (Principal, Octave, Superoctave, Mixtur, Cymbel, random playing, one render thread). Not heard yet (above hearing)]** The smallest pipes are built at 2x or 4x the sample rate (`src/organ.cc:1111`, `1126`) but several filters inside the pipe have fixed per-sample coefficients (`0.41f`, `0.33f`, `src/organpipe.h:294-300`; the reed's `0.6f`, `src/organreed.h:231`), so their breath and puff are expected an octave or two higher in pitch than the larger pipes'. Their modes are kept up to 0.4 of the raised rate (`src/organpipe.h:131`), and the output is brought down by a plain average of 2 or 4 samples (`src/organ.cc:2008-2013`), a weak guard against folding. Not checked.
- [note] (medium) Never judged by ear, as far as the notes say. Organ.md and the three research notes record the owner's choices (the church's shape, the wind's sag of about 8 %, the Posaune's release damping "chosen by ear") but no dated "heard and approved" for any stop, for the registration plan, for the continuo plan, or for the organ as a whole.
- [note] [code] (low) **[corrected 2026-12-03: MANUAL's title, its "three ranks" and "steady wind", `src/organ.h`'s header; corrected 2026-12-04: MANUAL's nave (50 x 18.3 x 21.5 m, 19 673 m^3), `src/organnave.h`'s microphones (10 m), the test's swell (0.3 C, +0.9 c), research §8a's "Not built" (the nave, the couplers built), §7e (the built nave's T60s are published measurements, set against organ-9.wav's: noted there, the sound not changed), Organ.md's `make test` pitfall (stale: organ_stops puts tools/ on the path before importing levels)]** Disagreements between text and code. `src/organ.h:24`: "Steady wind for now (the blower and the wind's sag: §4a, later)", with the wind built and on (`src/organ.cc:881-887`). MANUAL.md:1890-1892 still titles the section "Church organ (first ranks)" and says "first three ranks"; MANUAL.md:2006-2008 says "Steady wind for now; the blower and the wind's sag, the other ranks, the church's acoustics follow the research's plan. ~15 % of a core for the three ranks", and the other process's test log reads "6474 ns/sample (31.1 % of a core)" for that check. MANUAL.md:2152 gives the nave as "50 × 20 × 20 m ... 20 000 m³"; the code and Organ.md have 50 x 18.3 x 21.5 m, 19 673 m³ (`src/organnave.h:84`). `src/organnave.h:5-6` says the microphones are "15 m into the nave"; the organ sets 10 m (`src/organ.cc:1817`). The test's comment says the swell is "~0.6 C warmer ... its Gedackt ~+2 c" (`tools/test.py`, organ, the tuning loop); the code has 0.3 degrees, 0.9 cents (`src/organ.cc:1078`, Detuning.md §4.8). research/church_organ.md §8a "Not built" still lists the dedicated nave and couplers, both built since. research/church_organ.md §7e says of the nave "decided (the user): match the recordings"; `src/organnave.h:14-20` takes its T60s "From published measurements, not from recordings" (7.0, 8.0, 6.5, 5.8, 5.3, 4.2, 3.0, 1.6 s against the recording's 6.3, 9.5, 6.1, 5.6, 6.2, 4.1, 3.6, 1.6 s in §9). Organ.md's pitfall that `make test` "breaks `organ_stops` (`No module named 'levels'`)" looks stale: the group now puts `tools` on the path before the import, and it ran in the other process's log. Not run here.
- [inferred] (low) **[looked at 2026-12-04: confirmed unread (the organ is one voice, its velocity ignored, a plan's notes past the ensemble); kept as a measurement of the shape against the fonts and marked so in tools/gmcompare.py. `organ-88` now has a trim (-0.3 dB: -27.9 LUFS untrimmed, the median -28.2); `organ-plan` none on purpose, its level is src/gmlevels_data.h's +2.7 dB measured untrimmed (said in src/levels_data.h)]** A level table that nothing reads. `src/gmkeys_data.h:27` holds 61 per-key levels for `organ-plan`, but a planned organ's notes go straight to the player (`src/midifile.cc:7432-7460`) and never pass the ensemble's note-on where such a table is applied (`src/ensemble.cc:405-410`); the organ has no velocity to remap either. `organ-plan` and `organ-88` have no entry in `src/levels_data.h` (lines 161-166 hold the other six names).
- [code] (low) Small room-side corrections, each with its reason given: the direct sound is 4 dB over the physical balance (`PJ_ORGAN_DIRECT_DB`, `src/organroom.h:184-187`); the pedal's breath is halved, its puff halved and 3 dB more, both low-passed at 800 Hz (`src/organ.cc:1119-1125`); the pedal towers' direct sound is low-passed at 2500 Hz (`src/organ.cc:800`).
- [note] (low) The tests mostly render with `-seq`, which Organ.md "Listening and rendering pitfalls" says "is dry. It skips the church's early paths and the nave". So each pipe's paths, the nave and the plan's playing in the church are covered only by the phrase-lift count and the continuo's registrations.

#### organ
The same model with the stops named in `PJ_ORGAN_STOPS` (default Principal 8', the swell's Gedackt 8', the Subbass 16'); every manual stop sounds on every key.
- [code] (low) **[fixed 2026-12-04: the Pedal follows the bass line's key: the lowest key below the split takes it only when it goes down lower than the bass, or within 80 ms of the bass's release or after it (the line's next note); a key held on from before (a tenor's) does not, and the Pedal rests till one comes (`PJ_ORGAN_BASSLINE`, 0: the lowest key as before; `PJ_ORGAN_BASSWIN`). The same in -play without a pedal track. Not heard yet]** The Pedal's stops sound on the lowest key held below key 55, whichever voice that is (`src/organ.cc:1684-1685`, `PJ_ORGAN_SPLIT`). A left hand's inner note left lowest takes the 16'. The same rule plays the pedal in `-play` when the file has no pedal track (`src/midifile.cc:6531`).
- [code] (low) Keys outside 36..96 make no sound (see the first finding above).
- Otherwise nothing found beyond the shared findings.

#### organ-crescendo
The same model with every stop of the large organ built and a roller (the dynamics) drawing them from ppp to fff.
- [code] [note] (low) It ignores `-organ janakkala`: "The organ-crescendo instrument always uses the large organ's stops, because its roller names them" (Organ.md "Two organs"; `src/organ.cc:848-854`).
- Otherwise nothing found beyond the shared findings. The roller's steps are tested (`tools/test.py` organ_stops, "the crescendo roller").

#### organ-88
The same model played from one 88-key keyboard in three fixed zones: keys under 48 the Pedal an octave up, 48..64 the Schwellwerk, 65 and up the Hauptwerk or (ppp to p) the Positiv (`src/organ.cc:2514-2530`).
- [code] (low) **[fixed 2026-12-04: a key within 4 semitones of a split stays in the zone of its line (the recent note nearest it in pitch and time, a semitone weighed as 0.25 s, within a fifth and 1.5 s), if that was on either side of the same split: a run 60-72-60 changes to the Hauptwerk at 70 and back at 60, a pedal line rising to 50 stays on the Pedal (`PJ_ORGAN_SPLITHYST`, 0: fixed as before; `PJ_ORGAN_SPLITHOLD`). Not heard yet]** The zones are fixed splits (`PJ_ORGAN_SPLITS`), so a hand crossing key 48 or 65 changes division in the middle of a line; keys are folded by octaves into each division's compass (`src/organ.cc:2520-2529`).
- Otherwise nothing found beyond the shared findings.

#### gedackt-8, rohrgedackt-8, gedackt-rohrgedackt, principal-8
The same model with one or two ranks drawn (`src/organ.cc:809-812`).
- Nothing found beyond the shared findings. These four are the best tested (`tools/test.py` organ: tuning within 5 cents at six keys, speech time, the harmonics that tell a stopped, a chimney and an open pipe apart; all passed in the other process's log).

#### The second organ (`-organ janakkala`)
The same model with 40 stops, 57 ranks, 3068 pipes chosen by a `j_` prefix from the one stop table (`src/organ.cc:476-540`, `src/organ.cc:692`).
- [note] [code] (high) **[regulated by measurement 2026-12-03: every stop alone at three keys against its Principal 8', set to its nearest large-organ stop's balance (within 1 dB; Krumphorn +9.3 dB, Sesquialter +6.9, Gedacktflöt 4' +6.2, the RP Principal -5.1); the Pedal Dulcian at the Principal 16''s level (+12). The ear still to judge]** It is not regulated. "Regulation copies each stop's nearest large-organ stop and needs doing by ear. Soloed at one key, these came out weak: Pedal Dulcian 16' (-46 dB, against about -26 for Posaun), Tertia (-47), Krumphorn (-44), Gedacktflöt 4' (-44)" (Organ.md "Assumed"). The code still says "(Janakkala's: each as its nearest stop above, to be regulated by ear)" and the copied figures are there (`src/organ.cc:621-661`).
- [code] (medium) **[partly 2026-12-03: `organ_janakkala` plays files through it and checks that they sound from its own stops; pitch and level per rank still unchecked]** No test touches it: `tools/test.py` has no `-organ` argument and no `j_` token, so none of its 57 ranks is checked for pitch, level or speech.
- [note] (medium) It plays in the large organ's case and church. Organ.md: "The model keeps the large organ's compass and its church"; the Brustwerk "sits in the swell boxes. Their position above the main case is not a true Brustwerk position"; "Both organs still play in the one nave above. A real Janakkala room needs a room per organ, a cruciform shape, a wooden vault, and the case re-laid to fit". Organ.md "Not done: couplers, the Nachtigall, a Janakkala-sized room"; the source's "tremolo for the whole organ" is not built either (the model has the swell's and the Positiv's only).
- [note] (low) **[partly fixed 2026-12-04: the Quintadenas' twelfth 7-10 dB (8') and 1-7 dB (16') under the fundamental (were ~20), `PJ_ORGAN_QUINTADENA`; the Dulcians their own (above); the Regal and Schalmey still the oboe's]** Borrowed and assumed voices (Organ.md "Assumed, because the source does not say"): "Quintadenas use the stopped-wood voicing, without their strong twelfth"; "Trechter Regal and Schalmey use the oboe family"; the mixtures' compositions "are typical ones"; wind pressure, pitch and temperament unknown; the Rückpositiv Principal's shared bass "is not modelled. It is a full rank"; the Querflöt's count "includes 24 extra". Meantone is applied to all stops although on the real organ only "some" have the replacement pipes.

#### The free reeds: what was read
`src/freereed.h`, `src/accordion.*`, `src/harmonium.*`, `src/harmonica.*`, `src/detune.h`, `src/freeplan.h` (not a
free-reed file: it is the pickers' "free playing" plan), `src/performer.h`, the callers in `src/midifile.cc`,
`src/ensemble.cc`, `src/instruments.cc`; `research/free_reeds.md`, `research/reed_organ.md`, `research/harmonica.md`, the
free-reed parts of `MANUAL.md`, `TODO.md`, `Detuning.md`, `Vibrato.md`, `VibratoWheel.md`, `VolumeLines.md`,
`ResonanceBody.md`, `research/gm_compare.md`, `research/gm_keys.md`, `research/gm_levels.md`; the groups `accordions`,
`harmonica`, `reed_organ` in `tools/test.py`. No record was found, in any note or in the memory index, of the owner
having listened to any of these four instruments.

#### reed-organ (GM 21)
A pressure harmonium: brass free reeds (one bending mode each, `FreeReed::sampleDown`), each in a cell downstream of the
reed that empties through the key's pallet; one wind for all keys, its pressure set by the "feet" from the key velocity;
default stops 1 + 4 (two 8' rows) with a hammer that kicks row 1's tongues.

- [note] (high) Much of the instrument that makes it an expressive harmonium is recorded as not built: the double
  expression (both halves share one wind), the forte lids and the shutters as controls (the lids stay closed), the bass
  latch (Prolongement), the tremolo flap, three more rows, the hammer's own felt tick, and "No recording to fit to".
  `research/reed_organ.md` §11 "Not yet" (line 665). Checked in `src/harmonium.cc`: none of these exist there.
- [code] (high) **[partly fixed 2026-12-03: a plan chooses it per piece, as Vibrato.md's verdict asked: a slow part of held notes (at most 1.5 chords a second, half its notes 0.9 s or longer) draws the Voix celeste, the rest 8' + 8' (`PJ_HARM_PLAN`; `PJ_HARM_REG` still wins); within a piece it still cannot change. Not heard yet]** The registration cannot change inside a piece and nothing chooses it: it is read once from the
  environment variable `PJ_HARM_REG` (four choices) when the instrument is built (`src/harmonium.cc:125-132`, `:138`). The
  church organ and the tonewheel organ have planners; this organ has none. `Vibrato.md:309` records it as "a céleste row,
  only by `PJ_HARM_REG`; no tremolo stop" with the verdict "try: the céleste drawn by plan in slow pieces".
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
- [code] (medium) One wind, and the last key pressed decides it for every sounding note: `vel_ = velocity` and
  `setFeet(pressure(velocity), ...)` at each note-on (`src/harmonium.cc:276`, `:283`), held there every block (`:316`).
  A soft note entering over a loud chord takes the whole chord down, and the reverse. The real instrument's answer to
  this, the double expression, is the first item of the "Not yet" list. **[fixed 2026-12-03: still one wind (the
  bellows), but the feet shape the tune: a key at or above the top one sounding leads it, softer or louder; an inner or
  bass key joining moves it only if louder; keys struck together (30 ms) take their loudest; the keys that made the
  wind let go, the feet ease to the loudest left if softer, in 0.15 s (`PJ_HARMONIUM_LASTKEY=1`: as before). A loud
  C major chord with a soft D3 joining: -9.7 dB before, +0.4 now; C5 loud and E5 soft at once: -8.4 before (the order
  of the two decided), -0.7 now. The double expression still not. Not heard]**
- [inferred] (medium) The per-key level table fitted to the reference sample sets' keyboard shape (`src/gmkeys_data.h:28`, values
  +3.7 to -3.9 dB) is applied under `-play` as a change of the key's velocity, not as a gain: the free reeds are
  one-voice instruments and not in `velocityAsGain` (`src/instruments.cc:284-292`, `src/ensemble.cc:404-411`,
  `velocityRemap` at `src/instruments.cc:298-307`). With one wind that velocity is the wind of all notes, so the key
  "correction" of the last key pressed moves every sounding note, and with it their brightness. The same holds for the
  accordion, the bandoneon and, per breath, the harmonica. **[fixed for the reed organ 2026-12-03: the key's level is its
  reeds' voicing, a gain on their sound, and the wind is the file's velocity through the instrument's curve alone
  (`Performer::voicesKeys`, `PJ_HARMONIUM_VOICEKEYS`). Measured, it was worse than inferred: through the one wind a key
  got almost none of its level (asked +2.6 dB, given +0.2; the wind cannot raise one reed), now exactly the table's.
  Its shape against the SoundFonts 1.5 -> 1.6 dB rms (their own spread 2.3): the table kept. The accordion and the
  bandoneon the same (`PJ_ACC_VOICEKEYS`), and their arm the reed organ's feet's rule (the tune leads, a soft inner key
  joining does not take the bellows down, keys together their loudest; `PJ_ACC_LASTKEY=1`: as before): a loud chord with
  a soft D3 joining -10.1 -> -0.4 dB (bandoneon -12.3 -> -2.0). The harmonica not. And the emitters (tools/gmcompare.py keys and levels, tools/velcurve.py) now keep every row
  marked "by hand" (before: only the recorders'; the baroque flute's and choir pad's levels, the bright and upright
  pianos' and slap bass's velocity rows were lost at the next run) and do not write a second row for it. Not heard]**
- [code] (medium) The voicing is a set of corrections found while fitting, on reeds borrowed from the accordion's scale
  (`accordionReed`, `src/harmonium.cc:30`): the tip's set halved and the stiffness doubled because "the accordion's
  voicing fell 30-60 c" from soft to loud (`:34-38`; `research/reed_organ.md` §11: "up to 66 c flat at C2"); the tongues
  at both ends of the keyboard made half as stiff so that they still speak at the softest wind (`:39-40`); the pallet's
  loss set to Q 2 because the cell's resonance stood "+5-8 dB over the fundamental", and to Q 6 at the top because the top
  reeds "would not speak" (`:49-55`, note §11).
- [note] (medium) The start of the bass is recorded as doubtful in two opposite directions. `research/reed_organ.md` §4.3:
  the engine has "no torsional mode, so its bass onsets are likely too fast at mf". `research/gm_compare.md` "21 Reed
  Organ" (2026-11-20, against the reference sample sets, which the owner's ear outranks): attack 285 ms against 49 to 102 ms, "285 ms
  with the Percussion on ... looks slow; check". No follow-up was found. The measuring process's test log: C3 speaks in
  117 ms without the hammer and 76 ms with it (`weak/test.log:946`).
- [code] (medium) The treading is drawn, not computed: a free-running cosine of 3 % of the pressure at two dips per 0.6 s
  (`src/harmonium.cc:210-212`), running from the moment the instrument is built, not tied to the feet's work or the air
  used. The plan marked it "[design; amount to fit by ear]" (`research/reed_organ.md` §8.1 item 1); no record that it was.
  With Expression off the reservoir is a constant 800 Pa (`:213`), where the plan had a reservoir with a volume (§8.1
  item 2).
- [code] (medium) The radiation is two fixed filters set without a recording: the front rows through two poles at 2.5 kHz,
  the back rows through two poles at 1.4 kHz at half level (`src/harmonium.cc:167-168`, `:244-248`). The plan had other
  figures (front one pole near 5 kHz, back near 1.8 kHz) marked "[design, to fit]" (§8.1 item 8). `ResonanceBody.md:135`
  lists the case as a fixed filter the reeds do not feel.
- [note] (low) The 10 s random-playing run peaks at 1.501 for the reed organ (`weak/test.log:948`: "fuzz 10 s seed 1:
  peak 1.501, resets 0, ok"), over full scale; the accordion's reads 0.815, the bandoneon's 0.766, the church organ's
  0.597 (`weak/test.log:929`, `930`, `890`). The check passes on "no reset" alone. Whether the peak clips on the way out
  was not checked.
- [code] (low) The stereo place has two values only: -0.3 below the split, +0.3 from F4 up (`src/harmonium.cc:146`,
  `:164`). A line crossing E4/F4 hops from one side to the other.
- [code] (low) The check that every key speaks at the softest wind passes at any level above -75 dB
  (`tools/test.py`, group `reed_organ`, "the softest key speaks"); it measured -45, -43, -38 dB (`weak/test.log:944`).
  The note's own table has C2 at 250 Pa "barely speaks" and C3 taking 312 ms (`research/reed_organ.md` §4.3).
- [code] (low) All rows of a key use the pallet area of the front 8' row (`src/harmonium.cc:162`), the 16' and 4' reeds
  too.
- [note] (low) The status line of `research/reed_organ.md` still says "nothing is built" and that GM 21 goes to a synth
  lead; §11 of the same file and `src/midifile.cc:330` say otherwise.
- Not a weakness: the sustain pedal holding the keys and Expression always on are recorded choices (§11).

#### accordion (GM 22)
A piano accordion: per key, pairs of steel free reeds (push and pull) in cells filled through the pallet; from C3 up a
three-set musette (one set in a "cassotto" low-pass), below C3 two sets an octave apart; one bellows pressure for all,
from the key velocity; reeds at 96 kHz, half-band filtered to 48 kHz.

- [note] (high) The questions the notes ask the owner about this voice are still open and were "answered by default (to
  revisit)": musette or a drier tuning or one set, cassotto or not (`research/free_reeds.md` §10, §12 line 362;
  `TODO.md` "Which accordion voice for General MIDI 22?"). `Vibrato.md:310`: "the musette: 3.5 beats a second at A4,
  always", verdict "try: the musette by style (dry for jazz and classical); a bellows shake on fast repeated chords".
- [note] (high) Recorded as not built (`research/free_reeds.md` §12 "Not yet", line 368): a recording to fit the
  radiation to ("the cassotto, the grille and the pull side are one-pole filters set by hand"), the left hand's chord
  buttons, registers chosen by the player. Checked: `src/accordion.cc:182-185` holds the filters, there is no register
  or chord logic. The cassotto's sum also carries an unexplained factor 1.4 (`:306`).
- [inferred] (medium) The per-key table (`src/gmkeys_data.h:29`: +3.2 to +6.5 dB over keys 36 to 47, falling to -4.6 dB
  at key 96) acts as a velocity change (see the reed organ), and the bellows take the last key's velocity for all notes
  (`src/accordion.cc:349`, `:355`, `:383`). A bass note raised by about 1.5 times in velocity and a chord that is not
  then pull the one bellows up and down between them, and a chord entering over a held bass drops the bass too. Since the
  reeds' pitch falls with pressure (next item), the table also moves pitch.
- [inferred] (medium) The reeds are tuned at 600 Pa (`src/accordion.cc:89`), which the pressure map reaches at about
  velocity 55 (`220 x 10^(v/127)`, `:336`). At ordinary velocities the bass is flat: the measuring process's scale table
  at velocity 90 shows C1 to D#2 at -5 to -9 cents (`weak/scale/accordion.txt`), and the tuning check, limit 8 cents,
  passes at -7 cents on C2 (`weak/test.log:923`). The comment at `src/accordion.cc:31-32` implies about twice the
  bandoneon's 8 cents of fall at C2 from pianissimo to fortissimo.
- [code] (medium) The bass is chosen by key number, not by hand: every key under 48 is "the bass" (two sets in the
  cassotto, placed -0.5 left), every key from 48 up the musette (+0.3 right) (`src/accordion.cc:130-140`, `:163`). A
  tune that dips under C3 changes voice and side on that note. Inside the bass there is a second break: keys 40 to 47
  sound the key and the octave below, keys 24 to 39 the key and the octave above (`:132`); the scale table shows the
  lowest tone at 77.5 Hz on D#2 and 41.1 Hz on E2.
- [code] (medium) The bellows turn by the clock, not by the air used: after 2.5 to 5 s of held keys at the next note
  from silence, or under the held notes at 1.7 times that (`src/accordion.cc:343-347`, `:375-382`). A soft single note
  and a loud chord run out alike, there is no look-ahead to a rest, and a legato line of more than 4.25 to 8.5 s gets
  its gap wherever the clock says. (The harmonica has lungs that integrate the flow; the bellows have no volume.)
  **[looked at 2026-12-03: no figure found for a bellows' volume or a reed's air use while playing (a web search, the
  Bando Bando restorer's page on air loss: its measuring pressure 1.5 mbar and a 10-step rating, no litres); left
  open until such a number is found or measured.]**
- [code] (medium) No noise of any kind: no key or button clicks, no pallet or valve-flap sound, no air or bellows noise
  (no noise source exists in `src/accordion.cc` or `src/freereed.h`). The reeds' leather valves are ideal: the reed of
  the other direction simply gets no supply (`src/accordion.cc:281-284`).
- [code] (medium) **[mostly fixed 2026-12-03: the accordion's duct x0.6 (a full bend's A4 -31 c, quarter -6, half -13; C3 -47, the low reeds softer), and each reed's reach by its own pitch, whole to G5, none from C6 (so the 4' sets from C5): C6 -35 -> -7 c (the pallet's choke alone; the bandoneon -38 -> -5) (`PJ_ACC_BENDDUCT`, `PJ_ACC_BENDTOP`). Upward bends still ignored (as on the instrument). Not heard]** Pitch bend: a full bend gives about -46 cents (`MANUAL.md:2248-2250`), beyond the measured 10 to 35
  cents the model cites (`research/free_reeds.md` §2.3), whatever range the file means; upward bends are ignored
  (`src/accordion.cc:385`). The measured limits "impossible above C6; the 4' register bends badly" (same §) are not in
  the model: every reed gets the same heavier duct and choked pallet (`:259-260`, `:277`, `:284`).
- [code] (low) Controllers: the sustain pedal does nothing (`src/accordion.h:101`), the mod wheel is not answered
  (`src/midifile.cc:7579-7586`), CC 2 is not routed although the header says "CC2 / channel pressure on top"
  (`src/accordion.h:9-10`, `src/midifile.cc:1512-1514`).
- [note] (low) Against the reference sample sets (2026-11-20, not re-measured; the owner's ear outranks it): "a duller attack",
  "speaks later (107 vs 24.0 ms)", with the remark "the reed may start too sinusoidally"; "Key scatter (5.9 vs 0.5…1.1
  dB): likely FAULT, or a probe interaction", with two checks proposed (`research/gm_compare.md` "22 Accordion"). No
  record that the checks were made. The test log today: A4 speaks in 44 ms at velocity 90 (`weak/test.log:925`).
- [note] (low) `Detuning.md` 9.1 on the shared detuning scale: "Nothing was listened to"; 9.3: `PJ_DETUNE` "Not heard
  yet". The musette's width is capped at 25 cents, reached at the lowest musette key (`src/accordion.cc:134`,
  `Detuning.md` 4.6).

#### bandoneon (GM 24)
The accordion's model with other settings: two reeds an octave apart on every key (the upper tuned to the lower within
0.2 cents), no cassotto and no musette, thicker plates, stiffer tongues (closing pressure 2.5 kPa), a quicker arm, one
extra low-pass for the reed blocks. Everything said of the accordion's bellows, noise, controllers and key table holds;
only the differences follow.

- [run] (high) **[looked at 2026-12-03: not the 0.2 c of the octave's tuning: tuned exactly (a trial knob) the swell stays (5.3-5.8 dB on Bb4..D6). The 4' reed's fundamental against the 8' reed's second partial (equal in level) beats at ~0.5 Hz, its partial 46 -> 27 dB: the reeds are tuned at 1000 Pa (TuneTable) and velocity 90 blows 1127, where their pitches drift ~0.6 c apart, the two sizes unequally. A real bandoneon's octaves tuned at one pressure beat so at another; left, the depth to be judged by ear]** A held note's level swings slowly. `pajupilli -inst bandoneon -note 82 -secs 5.5` printed "Bb5 target
  932.3 Hz: played 932.1 Hz (-0 cents) clarity 0.99 rms 0.0339; pitch wobble 0.0 cents, level wobble 65 %"; `-note 81`
  printed "rms 0.0334 ... level wobble 58 %" (level wobble: highest less lowest 50 ms frame over the mean, from 0.4 s on;
  the bellows do not turn within 5.5 s). In the measuring process's short scale run the same two keys read rms 0.0187 and
  0.0344, and neighbours differ by up to 5 dB (`weak/scale/bandoneon.txt`: G5 0.0375, G#5 0.0219; A5 0.0344, Bb5
  0.0187). [inferred] The cause is the octave pair: the code's own comment says that tuned within 1 cent the upper reed
  beat with the lower one's second harmonic "at ~0.5-3 Hz, up to 8 dB deep", and the cure was to tune it within 0.2 cents
  (`src/accordion.cc:145-152`), which leaves the same interference, only slower: a drift over seconds, and a level on
  short notes that depends on the key. `research/gm_compare.md` "24 Tango Accordion" had already recorded "Key scatter
  (8.3 vs 0.5…1.1 dB): the worst of the set" with other suspects.
- [note] (high) Not bisonoric: "the bandoneón's bisonoric direction (it turns like the accordion)" is on the "Not yet"
  list (`research/free_reeds.md` §12, line 368), and nothing is fitted to a recording (§9 item 4 names one candidate
  track; §8.2: which passages hold the instrument alone "needs listening").
- [code] (medium) The reed blocks and end plate are one pole at 500 Hz fitted, by its own comment, to the reference sample sets' bandoneons
  (`src/accordion.cc:165-181`, `:183`), with the misfit left written beside it: "2-9 dB short below 150 Hz, 0-8 dB over
  from 150 Hz to 6 kHz, 5-10 dB under above it". Its 9.5 dB loss is given back by a fixed factor 2.97 "so that
  `src/levels_data.h`'s trim, measured before it, still holds" (`:262-267`): a patch that keeps an older level figure
  valid.
- [code] (medium) **[fixed 2026-12-03: the 4' to the top of the table (C8); A#6, B6, C7 +0.3 to +1.3 dB, in tune (0..+1 c); the step from A6 to A#6 now 3.2 dB (was 3.5)]** The top three keys have one reed: the upper octave is added only while `m + 12 <= 105`
  (`src/accordion.cc:129`), so keys 94, 95, 96 of the compass 36 to 96 (`src/bassinst.cc:235`) lose it.
- [note] (medium) Against the reference sample sets (2026-11-20): ninth furthest of 129, "a slower attack (262 vs 74.5 ms)",
  "the tango marcato wants a quicker attack. Possible FAULT" (`research/gm_compare.md`). Not re-measured since the reed
  blocks and the stiffer tongues; the test log today has A4 speaking in 39 ms at velocity 90 (`weak/test.log:926`).
- [code] (low) One keyboard placed by pitch, `(m - 66) / 30` clamped to ±0.5 (`src/accordion.cc:163`), where the
  instrument has two boxes with overlapping ranges.
- [note] (low) `Vibrato.md:312`: "none: its two reeds a pure octave", verdict "try: the bellows shaken from the knee on
  long notes".
- [code] (low) The stiffer tongues are themselves a repair with a narrow history: at the accordion's 1.5 kPa "the keys
  above ~G#6 fell silent at velocity 127" (`src/accordion.cc:23-32`).

#### harmonica (GM 23)
A 16-hole chromatic in C, C3 to D7: 64 free reeds, one breath (signed lung pressure) through a one-mode vocal tract and
the mouth into every hole the lips leave open, the chambers out into the cupped hands (a second cavity whose opening
radiates); a slide that travels; a player that chooses hole, breath direction and slide, bends by ear, and moves the
hands.

- [note] (high) Two checks of the group `harmonica` fail, and the notes say why: `VibratoWheel.md` 5.3 (lines 778-781):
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
- [note] (high) **[2026-12-03 later, held 1 s at 90, dry: C5 -22.8, C6 -22.8, G6 -21.5, C7 -29.0, D7 -31.8 dB: the fall now in the top four semitones only, 9-10 dB; without the hands (`PJ_HARP_HANDS=0`) G6 -36.3, D7 -43.9. Open, smaller]** The top octave is weak and uneven. `research/harmonica.md` §13: "A tighter cup made the top octave 10-15
  dB quieter", and the 12 mm cup kept still loses it: the measuring process's scale table falls from rms 0.0677 at Bb5 to
  0.0109 at D7, 15.9 dB (`weak/scale/harmonica.txt`). The per-key table tries to undo it and ends at the generator's
  clamp of ±10 dB (`tools/gmcompare.py:1178`): keys 91 to 96 read -2.3, -8.3, -5.2, -2.0, 9.4, 10.0
  (`src/gmkeys_data.h:30`). [inferred] As this table is a velocity change (see the reed organ), B6 and C7 at file
  velocity 64 are already asked at velocity 127 (64 x 10^(10/33.3) = 127.8), with nothing left above; and a jump of 11.4
  dB between neighbouring keys suggests the fit did not settle there. `research/gm_keys.md:31`: shape rms 2.8 dB, the
  largest of the four free reeds.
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
- [note] (medium) Recorded as not built (`research/harmonica.md` §13 "Not yet", line 833): the partner reed's leak on the
  unvalved top holes, slaps and tongue-block splits, the diatonic, "fitting the spectrum in detail to `harmonica2.wav`".
  One of the owner's two recordings is a diatonic with bends of 2 to 3 semitones (§9); the answer recorded is "No
  diatonic for now".
- [inferred] (medium) The breath can pass the pressure the reeds stand. The reeds "sound up to ~3.1 kPa"
  (`src/harmonica.cc:27-28`); the map stops at 2.7 kPa because "past ~3 kPa a reed chokes, and the player feels it and
  holds back" (`:266-271`), but a bend or a scoop of a semitone then multiplies the breath by 1.3 after that clamp
  (`:374-377`): 3.5 kPa at velocity 127, over 3.1 kPa from about velocity 120. Scoops are drawn on up to 60 % of slow
  attacks (`:402`). Not checked by a render. **[fixed 2026-12-03, rendered: B4 at velocity 124 and 127, bent a half or a whole wheel, choked to -84 dB (the breath x1.3 to 3.3-3.5 kPa; it speaks to ~3.1). Over the map's top, 2.7 kPa, the breath now bends softly to 2.95 kPa at most (`PJ_HARP_PCAP`): -20 and -25 dB, as at velocity 120; D4, D5, G5 unchanged within 1 dB, the plain notes never reach it; the group's two known failures as before]**
- [note] (medium) Narrow stable ranges, mended with losses: "At Q 3 and Q 5 the reed nearest the resonance choked: C5
  under the tract, E5 under a 6 mm hand opening", so the tract at rest is Q 1.2 and the hands Q 3
  (`research/harmonica.md` §13; `src/harmonica.cc:42`, `:230`). An open-loop bend "overshot by 1-2 semitones", so the
  player bends by a 30 ms ear loop clamped to -0.1 .. 0.6 (`:464-467`).
- [code] (medium) The hands' "phrase end" is any moment with no key down: on such a release they open with probability
  0.35 + 0.65 x drama, 0 to 150 ms later (`src/harmonica.cc:438-442`), with no test of how long the rest is, and close
  again over 50 ms at the next note (`:407`). The plan asked for a phrase's last note with at least 0.3 s to the next
  (`research/harmonica.md` §10.1 item 7) and a test that the openings "never" fall "during a fast passage" (§10.6); that
  test is not in `tools/test.py`, where the checks switch the automatic hands off (`PJ_HARP_HANDS=0`). Expected: in a
  detached line many notes begin with the hands still closing. **[fixed 2026-12-03: the hands open at a phrase's last note as the director marks it (`kCuePhraseEnd`); without a director, after a note long enough to end one (none under 0.2 s, the full chance from 0.5 s) (`PJ_HARP_HANDEND`, 0: every release as before). The test of §10.6 still not written; not heard]**
- [code] (medium) **[partly fixed 2026-12-03: the player breathes through the nose: in any gap a quick sniff (2 L/s) when the lungs are under 0.35 full (or a sigh over 0.8), in a rest over 80 ms back towards half full at 1 L/s (`PJ_HARP_NOSE`). A C major line of blow notes and a rest: the lungs empty at 8 s instead of 4 and are back at 0.78 two seconds after the rest (were 0.37). Spent lungs still play on at full pressure: the chest giving out (`PJ_HARP_SPEND=1`) faded that line 8 dB, which no player lets happen. The breaths are not heard. Not heard]** The lungs never run out. Their fill is clamped at empty and full (`src/harmonica.cc:235`) and only
  leans the choice between blow and draw (`:279`, `:294`, `:315`); the breath goes on at full pressure at fill 0, and no
  breath is ever taken or heard.
- [code] (low) A bend on a note outside the compass aims wrong: notes are folded by octaves (`src/harmonica.cc:280-283`)
  but the bend's target pitch uses the key clamped to 48..98 (`:460`), and equal temperament at 440 Hz instead of the
  reed's tuned pitch (`tunedHz`, `:68`). The owner's files stay inside 50 to 88 (`research/free_reeds.md` §8.1).
- [code] (low) Controllers: the sustain pedal does nothing (`src/harmonica.h:116`) though one of the owner's four
  harmonica files sends CC 64 (`research/free_reeds.md` §8.1); CC 2 is not routed although the plan gives it the breath
  (`research/harmonica.md` §10.3); a breath controller cannot go above velocity 127's pressure (`src/harmonica.cc:270`),
  so a crescendo on a loud note is capped (`VolumeLines.md:195`: "the harmonica's top ... remain their own").
- [code] (low) Comments that disagree with the code beside them: the slide "back on its spring in ~15" ms
  (`src/harmonica.h:15`) against 20 ms both ways (`src/harmonica.cc:186`); "neutral (~500 Hz, Q 3)" (`:456`) against
  Q 1.2 (`:42`). The plan's "looking one note ahead" for the hole choice (§10.3) is not in `decide` (`:273-303`).
- [code] (low) Mono: no side signal (the accordion and the reed organ have one). The windsavers are ideal: a reed of
  the other direction gets exactly zero supply (`src/harmonica.cc:202`).
- [note] (low) The status line of `research/harmonica.md` still says "nothing is built".
- Not weaknesses: bends followed to -2 semitones though "a real valved reed manages about one" (`MANUAL.md:2292-2294`),
  chord notes of the other breath left silent, and tongue blocking are recorded decisions of the owner
  (`research/harmonica.md` head and §13).

#### Across the free reeds
- [note] (high) Never judged by ear, as far as the notes show: no quote, date or "keep" for any of the four. All three
  research notes say there is no recording of the accordion, the bandoneon or a harmonium to fit to
  (`research/free_reeds.md` §12, `research/reed_organ.md` §7), and the harmonica's spectrum is not fitted in detail to the
  two the owner has (`research/harmonica.md` §13).
- [code] (medium) One reed model for all: a single bending mode, no second or torsional mode (the notes name those as
  what shapes real onsets: `research/reed_organ.md` §4.3), ideal valves, no noise. Everything after the reeds, except
  the harmonica's hands, is a fixed one- or two-pole filter "the reeds do not feel" (`ResonanceBody.md:135`, `:378`).
- [inferred] (medium) The level table by key is a velocity change on instruments whose velocity is a shared wind
  (details under the reed organ and the accordion). The table also assumes the General MIDI loudness curve
  (`src/instruments.cc:296-307`) where these instruments give 9.6 to 11.8 dB from velocity 40 to 127 against the
  reference sample sets' 17.5 (`research/gm_levels.md:106-109`), so a table value buys less than it says.
- [code] (low) CC 2 is nowhere sent to a player under `-play` (`src/midifile.cc:1512-1514` is its only use), while the
  headers and plans of all four give it the wind or the breath. Pitch bend has no range setting: the wheel's full travel
  is each instrument's own full bend (`src/midifile.cc:7598-7602`).
- [inferred] (low) The pressure maps let a controller push past what the reeds are voiced for: the accordion's and the
  reed organ's clamp at 1.2 of the velocity scale (`src/accordion.cc:335-336`: 220 x 10^1.2 = 3487 Pa against a closing
  pressure of 1.5 kPa; `src/harmonium.cc:269-270`: 300 x 7.3^1.2, about 3.3 kPa against 3 kPa, 1.5 kPa at the ends).
  The code's own comments record reeds stopping when blown far past the closing pressure. Not checked by a render.
- [code] (low) The reeds of every instance are built from one fixed seed (`src/accordion.cc:119`,
  `src/harmonium.cc:140`, `src/harmonica.cc:63`; the reed organ's `seed()` is empty, `src/harmonium.h:75`): two
  accordions in one file are the same instrument reed for reed.
- [code] (low) After a NaN reset the keys are dropped and stay silent until pressed again (`resetAir` in each model;
  `src/main.cc` nanTest comment). The fuzz runs in the test log show no resets.
- [code] Rule check: every random draw in these files is `Rng` from `src/rng.h` (`src/accordion.cc:119`,
  `src/accordion.h:112`, `src/harmonium.cc:140`, `src/harmonica.cc:63`, `src/harmonica.h:102`, `:139`); no inline
  generator, hash or `rand()` found. No waveform is shaped by hand here (the reeds are computed), so the period and DC
  rule has nothing to check.
- [code] (low) The tuning checks are loose against what is claimed: reeds "within the tuner's ~1 c", checks at 8 cents
  (accordions), 10 (reed organ), 15 (harmonica) (`tools/test.py`, the three groups).

#### Across the family
- [note] (high) Almost nothing in this family is recorded as heard and approved by the owner. The tonewheel organ has
  two verdicts of 2026-11-17 ("a bit too dark", and the relay's click turned down); the church organ has the owner's
  choices (the church's shape, the wind's sag, the Posaune's release damping "chosen by ear") but no approval of a stop
  or of the whole; the four free reeds have none. The second church organ "needs doing by ear" by its own note.
- [note] (high) Little of it was fitted to a recording of the real thing. The church organ's pipes were voiced
  against seven stops of a free sample set (five flues, two reeds), two notes an octave; the tonewheel organ and its
  cabinets, the accordion, the bandoneon and the reed organ had no recording at all; the harmonica has two recordings
  of the owner's and its spectrum is not fitted to them in detail.
- [code] (medium) Every instrument here is one voice for all its keys, registered with the piano's design as a
  placeholder (`src/bassinst.cc:224-249`). Two things follow for all of them. The per-key level tables of
  `src/gmkeys_data.h` (rows 24-31) cannot act as a gain: for the two organs with plans they are never read, and for
  the free reeds they become a change of velocity, which is the shared wind. And a note outside the compass is each
  model's own business: the tonewheel organ folds it by octaves, the harmonica folds it, the church organ in `-play`
  drops it in silence.
- [code] (medium) The file's controllers are answered unevenly and not always as the notes say. CC 11 is the swell or
  the pedal on the two organs (swallowed when a church organ's plan sets the swell) and only a mixer fader for the
  reed organ; CC 2 reaches no player; channel pressure is sent to every part as breath, which moves the tonewheel
  organ's pedal and the free reeds' wind and nothing on a planned church organ; pitch bend acts only on the
  accordion, the bandoneon and the harmonica (downward); the sustain pedal is the rotors' switch on the tonewheel organ, holds the reed organ's keys, and
  does nothing on the others.
- [code] (medium) Each of the two organs carries its own room and the piece's room cannot move it: the church organ
  its west gallery and nave (early and late), the tonewheel organ a small room of its own for the early sound.
- [code] (one rule break) Home-made random generators: one found, in the church organ, `src/organ.cc:1208-1209` (the
  Posaune pipes' attack colour). The tonewheel organ, the rotary cabinets, the organ's room and nave and all the free
  reeds draw from `Rng`. Waveform rule: the tonewheel organ's wheel tables are not brought to zero mean, and its
  cabinet amplifier's lopsided clip leaves a DC shift that reaches the early sound unblocked (both under
  drawbar-organ); the pipes and the reeds are computed oscillators with nothing shaped by hand.
- [note] (medium) Stale headers are common to all three models: the research notes of the tonewheel organ, the reed
  organ and the harmonica still open with "nothing is built" **[2026-12-03: these status lines, the electric guitars', the steel guitar's two and the steel pan's now say what was built since; MANUAL's organ title corrected]**; MANUAL.md still titles the church organ "first ranks"
  with "Steady wind for now"; `src/organ.h:24` says the same; `src/midifile.cc:327-329` still says the drawbar organs
  fall back to the calliope's pipes.
- [note] (medium) Failing checks in the measuring process's log for this family: four in `tonewheel` (the key click's
  level, the wheel's subharmonics, the shaft's shared wobble, the rock organ's ending) with no note explaining them,
  and two in `harmonica` (the slide and the quick line) that `VibratoWheel.md` 5.3 records as "open, for the ear ...
  since its reeds were stiffened". The church organ's three groups and the accordions' and the reed organ's all pass.

#### Not looked at
- No sound was rendered or heard. Every level, pitch and time that is not quoted from a note, from the measuring
  process's log or from the seven runs is arithmetic on the code and is marked so.
- Church organ: `src/organplan.cc` after line 200 only by its comments (the solo plan's rules were not judged);
  `src/organroom.h` after line 300 (the path tracer, the diffraction, the filters' fitting) and `src/organnave.h`
  after its parameters; research/church_organ.md sections 7 to 7d (cost, arithmetic, prototypes); the organ's
  articulation code in `src/midifile.cc` (lines 6535-6720: detaching, phrase lifts, the bass played ahead, trills);
  `src/band.cc` and `src/director.cc`. None of the second organ's stops was run. The pitch log was not used, so the
  findings on the reeds under adaptive tuning, the jet's delay line and the small pipes' filters are unverified
  inferences.
- Tonewheel organs:
  - No sound was rendered: every level, pitch and time above that is not quoted from a note or from
    the two runs is arithmetic on the code and is marked so.
  - Whether the mix path has a DC blocker somewhere I did not read (I read src/tube.cc,
    src/ensemble.cc near the early sound, src/voice.cc and the mixer loop of src/midifile.cc).
  - Whether the organ's side and early buffers (src/tonewheel.cc:951-957) are always taken each
    block; they have no size guard like the one in src/tube.cc:546.
  - The loop gain of the valves' microphonics through the cabinets at the highest drive (the code
    says "far under 1"; my rough count gives about 0.5 at the overdrive knob's top, bounded by the
    tanh in any case).
  - The director's and the band's handling of the organ (src/director.cc, src/band.cc), the tine
    and FM pianos' use of the two-cabinet class, and src/live.cc's knob wiring.
  - tools/rotary_ratios.py beyond its random source.
- Free reeds:
  - `src/tube.cc` beyond `process`, `finish` and `resetAir`; `src/breathplan.*` and `src/volumeline.*` (the free reeds use
    neither directly; only the calls in `src/midifile.cc` were read); `src/live.cc` beyond its controller lines.
  - Whether the sample-set comparison's findings of 2026-11-20 for these four were ever re-measured; the per-instrument
    sections of `research/gm_compare.md` beyond their first lines.
  - The reed organ's scale table (the measuring process had not written it when I looked); how the accordion's and the
    reed organ's reeds behave above velocity 127's pressure; the harmonica's reeds at 3.5 kPa.
  - The bandoneon's level swing on other keys and at other velocities than the two runs above.

## 7. Guitars

### 7.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| nylon-guitar | F#2..A5 | -2 (F#2) | 16 | 22/23/33 | 1.45/1.13/1.90 | -2 | -9 | 0.26 | 1.48 |
| steel-guitar | F#2..C6 | +8 (A2) | 9 | 24/25/25 | 1.30/1.79/1.64 | -4 | -1 | 0.28 | 0.39 |
| jazz-guitar | F#2..C6 | +2 (F#2) | 15 | 26/26/32 | 1.04/1.07/1.08 | 7 | -2 | 0.97 | 1.15 |
| clean-guitar | F#2..C6 | +2 (A3) | 7 | 29/30/29 | 3.34/1.74/1.46 | -4 | -3 | 0.48 | 0.51 |
| muted-guitar | F#2..C6 | -4 (F#3) | 5 | 26/27/31 | 1.00/1.21/1.14 | -4 | -1 | 0.91 | 1.31 |
| overdriven-guitar | F#2..C6 | +3 (C4) | 6 | 20/21/17 | 1.38/1.02/1.09 | -4 | -6 | 0.21 | 0.21 |
| distortion-guitar | F#2..C6 | +3 (D#4) | 6 | 8/9/7 | 3.49/2.33/1.21 | -4 | -8 | 0.15 | 0.15 |
| guitar-harmonics | F#3..F#7 | -4 (F#3) | 12 | 24/23/24 | 1.08/1.11/0.95 | 1 | +1 | 2.61 | 2.61 |

- **nylon-guitar**: steps between neighbours: A3 to C4 +11 dB, C4 to D#4 -12 dB; C4 alone: a harder key softer: 112 to 127 -10 dB.
- **jazz-guitar**: steps between neighbours: C3 to D#3 +6 dB, F#4 to A4 +6 dB.
- **distortion-guitar**: velocity moves the level by under 10 dB (8, 9, 7).
- **guitar-harmonics**: steps between neighbours: F#4 to A4 +7 dB, C5 to D#5 -7 dB.

**Reading the table.** Open by the meter: the nylon guitar's C4 and its velocity 127 (2.1); the distortion guitar's velocity range of 7 to 9 dB, which a driven amplifier explains in part; guitar harmonics' chord peak 2.61; fret noise moves 7 to 9 dB with velocity.

### 7.2 Read in the sources and the notes

Read: `src/guitar.h`, `src/guitar.cc`, `src/guitarinst.h`, `src/guitarinst.cc`, `src/guitaramp.h`, the guitar parts of
`src/guitaramp.cc`, `src/jazzguitar.h`, the first third of `src/jazzguitar.cc`, the headers of the plans, the guitar parts of
`src/midifile.cc`, `src/instruments.cc`, `src/ensemble.cc`; the notes named in the task (by section and by search, see
"Not looked at"); `tools/test.py` groups `guitars`, `electric_guitars`, `guitar_harmonics`, `jazz_guitar`, `plucked_nan`.
Paths are relative to `/home/jyrki/pajupilli`. Two runs of the ready binary, both quoted where used. Nothing was heard.

Left out on purpose, as approved by ear: the two jazz guitar voices, the left-hand glides and slurs, the major third
pushed round, the exposed riff guitar 3 dB nearer, the hand plan, the nylon guitar's lengthened ring (asked for by ear,
`research/guitars.md` 13 "Ring"), the steel guitar's bend upward only and its key release (the owner's words are in
`src/guitarinst.cc:291, 298, 1136`), the muted guitar always palm-muted (`research/guitars.md` 11.1 item 2), the
distortion guitar's narrower vibrato (`src/guitarinst.cc:929-932`), bluegrass picked plainly.

#### nylon-guitar (GM 25)
Six strings, each 48 modes in two directions, ending on one bridge point over 28 body resonances; a finger's pluck as a
force that rises and lets go off the flesh and then off the nail; a guitarist who chooses strings, frets, strokes, strums,
vibrato and tuning mends.

- [note] (high) It has never been fitted to a recording. `MANUAL.md:1214`: "A first form from the literature's numbers:
  not yet fitted to recordings". `research/guitars.md` 13 marks the strings' losses "[est, to be fitted]" and the body's
  masses and shares "[est]". The owner asked on 2026-11-16 for a fit to guitars in the owner's own recordings
  (`research/guitars.md` 11.1 item 1), unaccompanied nylon passages were found (11.2), and `research/guitars.md:695` lists
  "the fit to the separated recordings of §11.2" under "Not built". I found no later record of a fit.
- [inferred] (medium) With `-play`, a table of per-key levels taken from four SoundFonts changes this guitar's colour key by
  key. One-voice instruments do not get the table as a gain: the stroke's velocity is changed instead
  (`src/ensemble.cc:409-410`, `src/instruments.cc:296-306`). The nylon row runs from -6.1 dB at key 55 to +6.6 dB at key 48
  (`src/gmkeys_data.h:32`). On the curve 33.3 log10(v / 90) (`src/instruments.cc:149`) that is a velocity times 0.66 and
  times 1.58: a written 64 is played as about 42 on G3 and about 101 on C3. The nail's share goes from none at velocity 41
  to its full value at 104 (`src/guitarinst.cc:661-662`). Expected: in one even line some keys are taken on the flesh and
  others nearly on the full nail, by a table that comes from sample sets. `research/gm_keys.md` row 25 still records a
  scatter of 3.9 dB with it. (The levels themselves are the measuring process's matter; this is the side effect on colour.)
- [code] (high) The pitch wheel does nothing. A bend is applied only when `electric_ || steel_`
  (`src/guitarinst.cc:1137`), and the string to bend is chosen only in the pick's and the bare steel or electric branches
  (`src/guitarinst.cc:774-775, 795-796`). The manual does not say so.
  **[fixed 2026-12-03, the nylon guitar (the steel-string, `steel_`, bent already): its highest fretted note picked
  takes the wheel, up only (`PJ_NYLON_BEND` 0 as before): G4 +51/+101 c at a quarter and a half of the range, back
  within 10 c, the down half not followed (after G#4 the open E strings' fifth partial rings along). A check in
  `guitars`; MANUAL. Heard 2026-12-03: "these are good"]**
- [code] (medium) 48 modes a string and no limit by frequency (`src/guitar.h:85`; `topHz` stays 0, `src/guitar.cc:383-388`):
  the open low E has no partial above about 4.0 kHz (48 x 82.41 Hz), the open A none above 5.3 kHz, the open D none above
  7.0 kHz. The steel guitar has 96 modes to 10 kHz. [note] `research/gm_compare.md` "25 Nylon Guitar" (2026-11-20) measured
  it 13 to 27 dB under four SoundFonts above 2.5 kHz. Expected: the three wound strings end where new wound strings still
  sound. The owner's ear set the ring, not this; no verdict on the top was found.
- [code] (medium) The body: five resonances set by hand, 23 drawn by a seeded generator on a ladder of 1.092 from 455 Hz
  (place +-2 %, Q 30 to 55, mass, sign of the sound, the share along the top, all drawn; `src/guitar.cc:37-46`).
  `ResonanceBody.md:84` says the same ("5 or 6 by hand, the rest drawn"). The difference between the two microphones is a
  drawn share for each resonance (`(urand(rng) - 0.5) * 0.6`), not a place of two microphones. One point for six strings,
  no bridge of its own (`ResonanceBody.md:169`: "guitars have none"), the soundhole linear (`ResonanceBody.md:438`: "none;
  the holes are linear").
- [note] (medium) Missing, each recorded as not built: fret buzz (the frets as obstacles exist but are off,
  `src/guitar.h:123`; only the riff guitarist turns them on, `src/guitarinst.cc:86`); the pitch starting sharp on a hard
  pluck (`research/guitars.md:372, 695`; no such term in `src/guitar.cc`); the left hand's squeak on the wound strings
  (`research/steel_guitar.md` 5.2, 20.10; only the separate GM 121 in `src/sfx.h` makes it); the fingers' roll and the tap on
  the top (`Strumming.md` 2.3); "rasgueado, hybrid picking, a chop by the palm, changing the pattern by the form, which
  string lies on the beat" (`research/jazz_guitar.md` 13.13).
- [code] (low) The pluck is a force drawn in time (raised cosines of 5 ms, 2.2 ms and 0.5 ms, `src/guitar.h:387`,
  `src/guitar.cc:1258-1281`), not a finger in contact with the string, and while the finger lies on, every mode is damped
  alike whatever its shape there. A contact model is in the same class (`Guitar::pickContact`, `src/guitar.cc:899`); only
  the jazz guitar and the picked bass use it.
- [note] (low) `research/gm_compare.md` "25" (2026-11-20): "likely FAULT in the velocity law", velocity 64 sitting 4 dB
  under the fonts' shape and 96 10 dB over it. There is no row for this guitar (nor the steel one) in
  `src/velgain_data.h` (rows 23 to 33 hold the six electric ones), so with `-play` General MIDI's curve "is taken for it"
  (`src/instruments.cc:296-297`). Not checked whether the kink is still there.

#### steel-guitar (GM 26)
The same strings-on-a-bridge model: phosphor-bronze strings as 96 modes to 10 kHz in two askew directions, a body of five
resonances by hand and about 43 drawn to 10 kHz, a flatpick as a force pulse with a burst of noise, strum timing by string.

- [note] (high) Its two research notes still begin "Status: research only (2026-11-19). Nothing here is implemented"
  (`research/steel_guitar.md:3`, `research/steel_guitar_build.md:3`), while the instrument is built
  (`src/guitar.cc:148-193`, `MANUAL.md:1220-1237`). There is no as-built section: what was changed from the plan, what was
  measured on it and what was heard are not written down. I found no verdict by ear on its tone.
- [code] (high) It has no test group. `tools/test.py` names it once, in the list for NaN recovery (`tools/test.py:6966`).
  `research/steel_guitar_build.md` 8.4 lists eleven measurable checks (tuning, decay by partial, the bridge's mobility
  at 98, 183 and 350 Hz, strum spans, the click's level, the key's release); none is in the suite. Not checked whether
  they were run by hand.
- [code] (medium) The pick's own sound is a burst of noise through one band-pass (4.5 kHz, Q 0.7) added to the output, past
  the strings and the body (`src/guitar.cc:295-300, 1377-1400`). Its level 0.035 is set to one SoundFont's first 5 ms above
  5 kHz (`src/guitar.cc:190`); `research/steel_guitar_build.md` 9 says those numbers "are the only quantitative target".
  `ResonanceBody.md:219` lists it among the noises "that go round the body today ... to decide".
  `research/gm_compare.md` "26" (2026-11-20) reads about -17 dB above 6 kHz as "the click lacks top end". Its generator has
  one fixed seed (`src/guitar.h:380`): two steel guitars in a piece draw the same noise.
- [note] (medium) The strings' losses rest on one sample set. `research/steel_guitar.md` 14: "Measured decay times of a
  steel-string acoustic, per partial: none found"; `research/gm_compare.md` "26": the decay "is fitted to the in-recording
  decays of [one SoundFont's] samples".
- [code] (medium) The body above 3.6 kHz is not measured: "the plates go on as they were, to 10 kHz"
  (`src/guitar.cc:177-179`), their share of the sound falling to a knob's 0.2 (`PJ_STEEL_RADHIGH`). The shares along the top
  "are the nylon's guesses" and the masses "come from peak mobility and Q alone" (`research/steel_guitar_build.md` 9).
- [inferred] (low to medium) Strings that are not played may ring along more than on the instrument, held down by the
  hands. The code damps unplayed strings at 3 /s, and 12 /s beside a single line, because "free, an open string answers a
  fretted note of its pitch nearly as loud as the note" (`src/guitarinst.cc:254-258, 942`). `research/gm_compare.md` "26"
  suspected the same: "the two-polarisation beating or the sympathetic strings may be overdone" (partial envelopes alike
  0.52 against 0.92 to 1.0). Not checked by a measurement.
- [note] (medium) Not built: the 12-string (`MANUAL.md:1236`; `research/steel_guitar_build.md` 8.3 and 8.5 step 5; six
  strings fixed at `src/guitar.h:158`) and the reading of bank select that would choose it (8.5 step 4; no handling of
  banks for these programs in `src/midifile.cc`). The slide instruments: `research/steel_guitar.md` 9.5 found 54 tracks in
  the owner's files that are pedal steel parts with pitch bends on programs 26, 27 and 94; there is no such instrument
  (10, 11 step 6), and here the wheel pushes one string, upward only.
- [note] (low) "Down against up stroke level and spectrum on real players: not measured"; "Pick contact time, force, the
  pick's own ring ...: none found" (`research/steel_guitar_build.md` 9). Squeak and buzz are step 4 of
  `research/steel_guitar.md` 11 and question 4 of its section 12; neither is in the code.
- [note] (low) `research/steel_guitar.md` 12 has five open questions for the owner (body, pick or fingers, filling chords
  out, squeak and buzz, pedal steel); that note records no answers. The hand plan (`research/jazz_guitar.md` 13.13) has
  since settled the second.

#### jazz-guitar (GM 27)
A laminated archtop (or a carved one with a floating pickup): flatwound strings as 64 modes to 6 kHz, six low body
resonances and 15 drawn ones, a humbucker that rides the top, a heavy pick held by a hand as a spring in contact, the tone
control solved as a network, a clean amplifier as filters, a presence and compressor strip, a guitarist with a plan.
Both voices are approved by ear; what follows is beside that.

- [code] (medium) The body's masses are the research table's times 8 (the box) and times 100 (the neck's three
  resonances), fitted so that one open string's first five harmonics die as one published measurement (Rau 2017) within
  40 % (`src/guitar.cc:244-249`, `research/jazz_guitar.md` 12.2). With the table's own masses the fundamental fell 15 dB
  in 0.4 s against 5.45 s. A factor of 100 means the table, or how a resonance takes the string, is wrong somewhere, and
  the cause is not written down. `research/jazz_guitar.md` 9.5: "Digitising Rau17's Figure 2 (the bridge, vertical) would
  fix the masses". The third harmonic still dies in 0.5 s against 0.86 s. Listed, though the sound is approved, because the
  correction is large.
- [note] (medium) Much of the instrument is estimate: "Assembled archtop modes ...: none published that could be read";
  the body's share under the amp, 20 dB, "is an estimate. So is the pickup's motion with the top" (`research/jazz_guitar.md`
  9.5; `src/guitarinst.h:76-79`); the amplifier's EQ is "a design: the circuit was not found" (`src/guitaramp.cc:524`); its
  speaker is four filters marked [E] (`src/guitaramp.cc:820-826`); "the floating voice's coil is estimated and not compared
  with a recording" (`research/jazz_guitar.md` 13.5).
- [note] (medium) "Not built: the afterlength resonators, feedback, reverb" (`research/jazz_guitar.md` 12.2): the strings'
  lengths between the floating bridge and the tailpiece, and a hollow body's howl at its amplifier
  (`ResonanceBody.md:500`: no string instrument's body takes the room's pressure).
- [note] (low) The strip after the speaker is the owner's idea and is called "the compressor kludge" in both notes
  (`MANUAL.md:1480`, `research/jazz_guitar.md` 12.3). Without it the measured change of colour over a phrase from velocity
  35 to 110 is a centroid times 1.01 and -1.5 dB in the 2 to 5 kHz share; with it times 1.24 and +7.7 dB (12.3, the table).
  So over a phrase the touch is heard through the strip, not through the guitar and amplifier alone (per attack the guitar
  alone opens by 25 to 30 dB).
- [note] (low) The plan's "probabilities are estimates [E], not counts from recordings" (`research/jazz_guitar.md` 13.2);
  "Comping articulation in numbers (rake speed, the choke's time constant, ghost-note levels): no measurement" (9.5).
  Not done (13.5): chords are not revoiced, a line does not choose the thumb or the fingers by its sense, "The pick
  transient's own lateness was not measured".
- [code] (low) Played live, every note is 8 ms late (the keys of one gesture are gathered, `src/jazzguitar.h:50-51`) and
  there is no look-ahead ("the chord's length is not known at its key", `research/jazz_guitar.md` 12.2); the plan is read
  only with `-play`.
- [note] (low) `research/gm_compare.md` "27" (2026-11-20): a held note wobbles 7 cents peak to peak against 1.7 at most in
  the fonts, "mostly deliberate ... Worth a listen on long chords". Not checked whether heard since.

#### clean-guitar (GM 28)
A three-pickup solid body: steel strings as 96 modes to 9 kHz in two askew directions, two resonances of the neck under the
strings' ends, pickups by their place, width and magnet's field, a pick as a force pulse; then the amplifier module: the
coil, cable and load solved together, two valve curves, an exact tone stack, a power stage as a soft clip with sag, the
speaker as filters. The amplifier findings here hold for GM 29 to 32 too.

- [inferred] (medium) The solid body's string end is the most mobile in the family, against its own comment. The neck
  resonances are 212 Hz, Q 25, 0.12 kg and 338 Hz, Q 30, 0.2 kg, with the comment "Heavy: they take little"
  (`src/guitar.cc:82-85`). A resonance's mobility at its peak is Q / (2 pi f m): 0.156 and 0.071 m/(s N). The classical
  guitar's top in the same file (200 Hz, Q 22, 0.30 kg, `src/guitar.cc:37`) gives 0.058, the steel guitar's (183 Hz, Q 23, 0.22 kg,
  `src/guitar.cc:174`) 0.091, the archtop's top after its fit (240 Hz, Q 16, 3.6 kg, `src/guitar.cc:249-251`) 0.003. Signs in the code that agree: unplayed strings are held at 40 /s because "free, an
  open string answers the note it has a partial of and sounds on after it, 4 dB under" (`src/guitarinst.cc:939-941`); the
  draw of the modes' axes decides "whether a bent G4 outsounds the open G's octave: few sets hold both"
  (`src/guitar.cc:321-323`); near 212 Hz the neck pulls a harmonic "up 4-6 c more" (`MANUAL.md:1428-1430`); G#3 loses
  about 10 dB more than its neighbours in 0.4 s (`MANUAL.md:1254-1256`). `research/guitars.md:293` says of an electric
  "the bridge is stiff, so sympathy is weak". Expected: dead spot, sympathetic ringing and pitch pull larger than a solid
  body's. Not checked against a measured neck.
- [inferred] (low) The dead spot is by pitch alone: both resonances couple alike at every fret of every string
  (`src/guitar.cc:1217-1229`), where a real neck's dead spots sit at places on the neck.
- [note] (medium) The strings' ring is "not yet fitted to recordings" (`MANUAL.md:1249-1250`; `src/guitar.cc:65`: "[E: until
  fitted]"). `research/gm_compare.md` "28" (2026-11-20): decays 14.1 dB/s against 8.4 to 11.8, "fault-ish"; and
  "Brightness hardly rises up the neck (0.47 ERB/oct vs 3.2-4.8): probable fault. All four fonts agree"; and "Soft attack:
  20 ms vs 1-8 ms ...: possible fault. The pick has no click on the [solid body]". Not checked whether still true.
- [code] (medium) The pick is a force pulse (`Guitar::pick`, `src/guitar.cc:753-776`, called at
  `src/guitarinst.cc:1231, 1242`), not the pick in contact that the jazz guitar and the picked bass have. A pulse added to
  a string still sounding "adds to what is left by luck" (`src/guitarinst.h:209`); the mend is a hold of 1500 /s (steel 700)
  on the string while the pick touches (`src/guitarinst.cc:837-838`), not used on the muted and distortion guitars. The
  pick makes no noise of its own on any electric (`click` is set only for steel, `src/guitar.cc:190`).
- [code] (medium) Every valve is one algebraic curve with knees at +1.4 V and -2.8 V and a term 0.04 y^2
  (`src/guitaramp.cc:1306-1319`), stretched or biased by preset, with a slide of the bias for grid current. The research
  planned valve tables in a circuit block (`research/electric_guitars.md` 18 step 4: "Koren tables in a one-capacitor DK
  block"); no as-built note says why the simpler form was kept. The gains and biases are marked [E] in the presets.
- [code] (medium) The power stage is a memoryless symmetric soft clip with a follower for sag
  (`src/guitaramp.cc:1408-1415`); no output transformer (`Amplification.md` 3.6: "The guitar amplifiers ...: none");
  presence and resonance are filters that stay when the stage clips (`src/guitaramp.cc:847-848`; `Amplification.md` 7
  item 2: "Feedback that lets go ... Today they are filters that stay").
- [code] (medium) Every guitar speaker is a set of fixed filters marked [E] (`src/guitaramp.cc:731-774`), while the bass
  cabinets are speakers on their air. `Amplification.md` 6: "nothing in a guitar's speaker changes with level or with the
  amplifier before it"; its section 7 ranks "The guitar speaker as a physical load" first of what is missing. Also there:
  the close microphone's colour feeds the room's reverberation too, and the cabinet does not beam.
- [note] (medium) Not built (`MANUAL.md:1403-1406`): chorus and spring reverb, hum and hiss on the clean amplifiers
  (`Amplification.md` 6: "only the high-gain head has hiss and hum"), the tremolo bar (`research/electric_guitars.md` 10,
  18 step 7). A bend downward therefore lowers one fretted string, which no hand can do (`src/guitarinst.cc:1137`).
- [code] (low) The clean presets run their curves at 1 x 48 kHz (`src/guitaramp.cc:38`); the note says a hard strum
  compresses about 1 % (`MANUAL.md:1296`), so little is expected to fold. Not measured.

#### muted-guitar (GM 29)
The same guitar on its bridge and middle pickups, the picking hand's palm as a lossy patch 12 mm wide by the saddle, a
compressor pedal before the same amplifier.

- [note] (medium) The palm's numbers rest on one SoundFont's samples. `MANUAL.md:1276-1277`: "Matched to [a SoundFont's]
  recorded palm-muted guitar (the first version, from an estimate, was 3-5 times too muted)".
  `research/electric_guitars.md` 17: "no measurement of a palm-muted note's decay, the hand's contact force or position,
  or a published model". `research/guitars.md` 11.2: a palm-muted electric was not found in the owner's recordings. The
  test holds it to the same figures (`tools/test.py:1653-1669`).
- [code] (medium) What the palm takes of the higher modes is capped at 30 times the fundamental's
  (`src/guitar.cc:401-409`, `palmSat`), with the reason "Soft flesh takes only so much"; no measurement stands behind the
  cap, and it is what keeps the overtones from dying faster than the samples'.
- [note] (medium) `research/gm_compare.md` "29" (2026-11-20): "Brighter (12.7 vs 7.8...11.2 ERB; +5...+23 dB at 1-6 kHz re
  three fonts): probable FAULT. The palm was fitted to [the SoundFont's] decay times ... but not to its tone"; "Rough ...
  possibly the pick click over a dark note. Listen first." Not checked whether still true or heard since.
- [note] (low) "Not built: the double on GM 29 (muted guitar) keeps its palm and compressor"
  (`research/riff_guitar.md:49`): where a riff is doubled on this program, the two parts are played in two manners.

#### overdriven-guitar (GM 30)
A twin-humbucker solid body on its bridge pickup, a compressor pedal, a British valve stack at crunch run at 4 x 48 kHz, a
closed cabinet of four speakers as filters, feedback while a loud note is held. A part read as a riff is played with bare
fingers into another head behind a wah left standing.

- [code] (medium) Feedback is drawn, not a loop. From 0.12 s every mode of the string under 2.5 kHz is held at the swing it
  has then (`src/guitarinst.cc:1045-1047`, `src/guitar.cc:863-872, 1326-1334`): expected, the note's spectrum under 2.5 kHz
  stands still instead of changing. At a time drawn between 1.2 and 2.0 s (`src/guitarinst.cc:921`) it blooms into a
  harmonic drawn by the note's pitch (under 150 Hz the 2nd with odds 0.55, else the 3rd; under 300 Hz the fundamental with
  0.6, else the 2nd; above, the fundamental: `src/guitarinst.cc:1050-1053`). Nothing comes from distance, phase or the
  amplifier's level. The reason is recorded (`MANUAL.md:1313-1315`: the loop through the air "squealed at the speaker's
  2 kHz or fought the note"), and `research/distortion_guitar.md` 12 has "no measurement of feedback onset times, loop
  gains". Only for velocity 50 or more and at most three held strings.
- [code] (low) The twin-humbucker guitar keeps the three-pickup guitar's neck resonances (212 and 338 Hz are set before the
  branch at `src/guitar.cc:118`, which does not replace them) and its strings made 6 % slacker; its longer ring is one
  factor from lore, "half the ... estimated loss above the fundamental" (`src/guitar.cc:126-129`).
- [note] (medium) `research/gm_compare.md` "30" (2026-11-20): "A 100 ms staccato sounds 400 ms (the cap) vs 116-155;
  release 732 ms vs 30-122: suspect ... Check how fast the fretting-hand mute falls through the drive." Not checked whether
  still true.
- [code] (low) The pedal compressor's cost is written beside it: "touch: soft against hard picking 6.5 dB apart, not 12"
  (`src/guitaramp.cc:77-81`).
- [note] (medium) The riff guitarist: the verdict "was fitted to one tune: other riffs of the kind may be missed"; the
  phrasing rules are "All [E]; nothing heard yet"; "The line" cannot tell a singer from a synth
  (`research/riff_guitar.md:30-31, 47`). Not built: bends between frets beyond the pull; played live there is no plan, only
  the fingers, the damping and the rig (`research/riff_guitar.md:49-50`). No check of the riff plan is in `tools/test.py`.
- [code] (low) The wah is one band-pass (900 Hz, Q 4, +8 dB) over a low-passed floor, standing still
  (`src/guitaramp.cc:155-170, 709-716, 1507`), and "the stray microphone of the record" is two fixed filters, +4 dB at
  900 Hz and -4 dB at 2.1 kHz (`src/guitaramp.cc:171-176`). There is no wah that moves.

#### distortion-guitar (GM 31)
The same guitar into a high-gain head of four valve stages at 2 x 48 kHz with averaged curves, a gate keyed by the guitar,
hiss and hum at the input, a closed cabinet with a close microphone as nine filters; palm-muted chugs guessed from the
notes, an octave added to power chords, feedback as on GM 30.

- [run] (high) **[2026-12-03: being built in another session (src/gtrtune.cc: standard, half down, drop D, drop C#, DADGAD, open G/D/E and a capo, chosen per piece)]** No lowered tunings: the lowest note of a part in drop D sounds an octave above its riff.
  `pajupilli -inst distortion-guitar -note 38` printed "D2 target 73.4 Hz: played 147.1 Hz (+1203 cents)". The open
  strings are fixed (`src/guitarinst.cc:448`) and a note under E2 is moved up by octaves (`src/guitarinst.cc:590`).
  `research/distortion_guitar.md` 8.3 calls drop D "the common metal tuning" and gives a rule to choose the tuning from the
  part's lowest note; its status line lists drop tunings as not built.
- [code] (medium) The speaker is fitted to one SoundFont's samples, with their recording in it: +9 dB at 350 Hz and -10 dB
  at 900 Hz, which the comment calls "the recording's, not the speaker's" (`src/guitaramp.cc:755-774`,
  `MANUAL.md:1366-1370`), and the test holds the model to that envelope within 6 dB (`tools/test.py:1732-1752`). I found a
  verdict by ear on this guitar's vibrato only, none on its tone. `research/gm_compare.md` "31" (2026-11-20) then measured
  -8 to -15 dB at 400 Hz to 1 kHz and +6 to +21 dB above 6 kHz against every font, cause open ("hiss, aliasing or the
  room").
- [note] (medium) `research/gm_compare.md` "31" (2026-11-20): "Speaks late: onset 92 ms vs 1-13; 58 ms in a phrase ...:
  likely fault, the most audible one here", causes guessed as the gate, the bias slide or the player. By reading, the gate
  opens within 0.5 ms above 2 mV (`src/guitaramp.cc:863-865, 1429`), so I do not expect it there; the cause was not
  found by reading. Not checked whether still true.
- [inferred] (medium) Velocity and loudness pull against each other. The amplifier gives 2 dB from velocity 40 to 127
  (`MANUAL.md:1341-1342`); the table that puts it on General MIDI's loudness curve runs from -28.3 to +4.4 dB
  (`src/velgain_data.h:32`), and for a one-voice instrument it is met by choosing another stroke, between 1 and 127
  (`src/instruments.cc:299-306`). Expected: a soft written note is picked far lighter to bring the level down, which also
  brings the stages out of full clipping, or the curve is not met. Not checked by a run.
- [code] (medium) The tests of this guitar run with `PJ_EGTR_FEEDBACK=0` throughout (`tools/test.py:1712, 1719`), so the
  default playing, with feedback, is not checked here (it is on GM 30, `tools/test.py:1693-1697`).
  One check passes in a weaker form: a triad has "more lines" than a power chord, 75 against 90, where the idealised model
  gave 39 against 254 (`research/distortion_guitar.md:9`, `tools/test.py:1780`).
- [code] (low) The tone stack's parts are a British stack's, because the high-gain head's "are not given"
  (`src/guitaramp.cc:186-187, 206`).
- [note] (medium) Not built (`research/distortion_guitar.md:9-11`, `MANUAL.md:1403-1406`): pinch harmonics, the other
  high-gain presets and the distortion pedals, "the option to drop thirds".
- [code] (low) The palm on chugs is guessed from repeats and lengths (`src/guitarinst.cc:463-485`); "no study; the rule in
  8.2 is an estimate" (`research/distortion_guitar.md` 12). A root and fifth under A3 always get an octave the file does
  not have (`src/guitarinst.cc:473-476`), where `Strumming.md` 8 item 1 says no sounding chord is added to a part.
- [code] (low) Hiss and hum use fixed tables: the hiss generator has one seed (`src/guitaramp.h:315`), the hum is one
  period at 50 Hz (`src/guitaramp.cc:226, 850-860`); two such guitars in a piece make the same noise.

#### guitar-harmonics (GM 32)
The clean guitar on its middle pickup, every note a harmonic: a fingertip's loss at 1/n of the string, a pick at the
harmonic's antinode, a player of its own (`HarmonicsPlayer`).

- [code] (medium) It keeps the older fingertip: an even patch 4 mm wide, +-0.7 mm off the node, and a plain pick pulse
  (`src/guitarinst.cc:1439, 1478-1479`). The later gesture built for harmonics on the other guitars, a soft pad pressing
  most at its middle, held less along the top and rolling off, with a stroke that is never twice the same
  (`harmonicGesture`, `Guitar::touchPad`, `src/guitarinst.cc:1298-1321`; `research/jazz_guitar.md` 13.9), is not used here.
  The one instrument that is all harmonics has the simpler model of them.
- [code] (medium) Its levels are evened by a fitted formula in the player: 0.967 dB a fret, 0.73 of the pickup's and
  pick's share in dB, offsets 1.98, 4.03 and 1.76 dB, the depth held between 0.12 and 2.2 times
  (`src/guitarinst.cc:1426-1428`), "fitted to all 53 notes, 1.5 dB rms", "+-4 at worst" (`MANUAL.md:1434, 1441-1442`).
  On top of it comes the SoundFonts' key table (`src/gmkeys_data.h:39`). `research/gm_compare.md` "32": "Uneven from key to
  key (2.8 dB vs 0.2-0.8): a known residue".
- [code] (medium) It answers little of what a file sends: a key's release only marks the string free
  (`src/guitarinst.cc:1356-1362`), so every harmonic rings on whatever its written length, until its string is needed or
  1.5 s pass with no key down (`src/guitarinst.cc:1470-1473`); "the pitch wheel does nothing" (`MANUAL.md:1444-1445`);
  no vibrato. The ringing is a recorded choice; a short harmonic cannot be played.
- [note] (medium) It sounds at the written pitch, where the four SoundFonts sound two octaves above the key; the shift is
  a knob, 0 by default (`src/guitarinst.cc:1403-1405`, `MANUAL.md:1440-1441`). A file written for the sample sets comes out
  two octaves lower. I found no decision of the owner's on which is wanted.
- [note] (low) Not built: "pinch and tapped harmonics, the tremolo bar's dives, chorus" (`MANUAL.md:1444`). Only n = 2, 3
  and 4 are used (`src/guitarinst.cc:1374`), though the other guitars' harmonics know 6, 8 and 5
  (`src/guitarinst.cc:1258-1259`).
- [note] (low) Near 212 Hz the neck pulls the A string's octave and the low E's twelfth 4 to 6 cents sharp, "left so"
  (`MANUAL.md:1428-1430`); the test's tolerance is 8 cents for it (`tools/test.py:1864`). See the first finding under
  clean-guitar.

#### fret-noise (GM 121)
Not made by the guitar code: a scraped string on a small body in `src/sfx.h` and `src/sfx.cc`, registered at
`src/modalinst.cc:152`. Not looked at. None of the guitars makes this noise in its own playing.

#### Across the family

- [run] (high) Standard tuning and six strings are all there is, and everything outside is folded by octaves
  (`src/guitarinst.cc:448, 590-591`; `src/jazzguitar.cc:15`). Besides the run under GM 31:
  `pajupilli -inst nylon-guitar -note 88` printed "E6 target 1318.5 Hz: played 660.2 Hz (-1198 cents)". Only a part moved
  onto a guitar with `-reinstrument` gets its low keys as octave and twelfth and its high ones as harmonics
  (`src/midifile.cc:6286-6296`). More than six notes: inner voices are dropped (`src/guitarinst.cc:451-462`).
- [note] (high) A bass line written on a guitar program is still folded up. The owner decided on 2026-11-16 that such
  lines "go to a bass" (`research/guitars.md` 11.1 item 3). `MANUAL.md:1405-1406` still reports the folding, and I found
  no such routing in `src/midifile.cc`.
- [code] (high) The pitch wheel: one string only, and a full wheel is always 200 cents (`src/guitarinst.cc:1137`,
  `src/jazzguitar.cc:910`). The wheel's value is passed on as it is (`src/midifile.cc:7598-7601`) and I found no reading
  of the bend range a file sets (no handling of controllers 100, 101 or 6 there). A note on an open string cannot bend,
  the fingering prefers open strings (cost -0.5, `src/guitarinst.cc:599`), and no plan reads bends beforehand (the word
  does not occur in `src/jazzplan.cc`, `src/handplan.cc`, `src/riffplan.cc`, `src/guitarfit.cc`): expected, some bent notes
  stay straight. Nylon and harmonics: no bend at all.
- [code] (medium) The mod wheel and channel pressure do nothing on any guitar (`src/midifile.cc:7579-7586`: the list for
  controller 1 has no guitar; 7595-7597: pressure sets a breath the guitar players do not read). Vibrato is the player's
  own choice alone.
- [code] (medium) The variations of these programs in the wider standards (12-string, mandolin, pedal steel, feedback
  guitar and the like) are not read: every bank plays the base program (a search of `src/midifile.cc` for "bank" finds
  nothing; `research/steel_guitar_build.md` 8.5 step 4 has the reading as a step not taken).
- [inferred] (medium) The per-key tables from the SoundFonts (`src/gmkeys_data.h:32-39`, all eight) are met by changing the
  stroke, so on every guitar they move colour, and on the driven ones the amount of drive, key by key. The owner's rule
  that the ear outranks SoundFont measures has been applied to other families (the recorders); I found no decision for
  the guitars.
- [code] (medium) The file's own part is fingered note by note as it comes (`src/guitarinst.cc:592-616`). The search over
  a whole part exists (`src/guitarfit.h`) and runs only for `-reinstrument` (`src/midifile.cc:5199`);
  `research/guitars.md:696` lists "the whole-file fingering" as not built. With `-play` single lines get their strings
  from the line's plan; chords do not.
- [code] (medium) Every guitar of a kind is the same instrument: the body's drawn resonances and each mode's axes come from
  fixed seeds (`src/guitar.cc:39, 176, 253, 320`); `ResonanceBody.md:231`: "Pianos, harps, guitars: every one the same".
  Two parts on one program differ only in their player's draws.
- [code] (medium) A check and a fit depend on which random set was drawn: "The set decides the distortion guitar's envelope
  against [a SoundFont's] and whether a bent G4 outsounds the open G's octave: few sets hold both, the old generator's
  4049 did; 4100 here" (`src/guitar.cc:321-323`). `TODO.md` carries "Tests that depend on random draws or on picked
  seeds" as open.
- [code] (low) Hammer-ons and pull-offs retune the string's modes in place (`Guitar::fret`, `src/guitar.cc:475-493`: mode k
  of the old length becomes mode k of the new), with a hold of 170 /s for 4 ms and a light pulse of 0.19 to 0.30 of a
  picked note's depth (`src/guitarinst.cc:19, 885-895, 1204-1207`). The glissando and the let-go project the string's
  shape onto the new length (`src/guitar.cc:498-538, 549-559`); the slurs do not. The joins are approved by ear; this is
  only the shortcut under them.
- [note] (medium) Strumming, still open: the first string of a strum lies on the beat, the others after it
  (`src/guitarinst.cc:739, 747`; "which string lies on the beat" not built, `research/jazz_guitar.md` 13.13); no chop by
  the palm, no change of pattern by the form; the stroke's numbers are "from memory" until measured (`Strumming.md` 9
  step 2); five questions "Open, for the ear" (`Strumming.md` 10). Without a plan a bar is counted as four beats
  (`src/guitarinst.cc:424, 514`).
- [code] (medium) All the reading ahead (the hand, the joins, the riff, the jazz plan) needs `-play`; played live, a guitar
  has only the rules that need no future.
- [code] (medium) Tests: none for the steel guitar, the strumming and hand plan, the riff plan or the laying out of a part
  (searched `tools/test.py` for these). The tuning checks allow 8 cents on every guitar (`tools/test.py:1563, 1602, 1677,
  1715, 1864, 1898`), where `research/guitars.md` 13 reports "in tune within 1 cent".
- [code] (low) A stopped string's extra loss is one factor, 1.15, at every fret (`src/guitar.cc:382`).
- [code] (low) Fragility: one guard. A non-finite sample resets the strings and then the amplifier
  (`src/guitar.cc:1407`, `src/guitarinst.cc:114-125`), tested for all eight (`tools/test.py:6961-6972`). I found no record
  of it firing on a guitar.
- [code] (low) Rule on random numbers: no home-made generator found in `src/guitar.cc`, `guitarinst.cc`, `guitaramp.cc`,
  `guitarfit.cc`, `jazzguitar.cc`, `jazzplan.cc`, `riffplan.cc`, `handplan.cc`. Two places put a seed together by hand
  before giving it to the generator: `key[j] * 7 + int(p.a) * 131` (`src/jazzplan.cc:461, 475`; two notes can meet on one
  seed) and a shift with an or (`src/guitarinst.cc:1084`). The rule asks that the seeding do the mixing.
- [code] (low) Rule on waveforms: nothing in the guitars moves a wave's shape by an LFO or the like. The valve curve's
  term 0.04 y^2 makes a steady offset, taken out by each stage's coupling high-pass (`src/guitaramp.cc:1318, 1371`).
  Nothing found.
- [note] (medium) The notes are stale in places, so a reader cannot tell what is open. `MANUAL.md:1403-1406` lists as "Not
  yet" the archtop (built), dead strokes outside the riff (the hand plan's ghosts are played, `src/guitarinst.h:227`) and
  slides over frets (`src/guitarinst.cc:1161-1183`). **[MANUAL's line corrected 2026-12-03]** `MANUAL.md:1214` says of the nylon guitar "no ... slides or
  harmonics". `research/electric_guitars.md:3-7` says "The rest is not built" of programs 27, 31 and 32, all built. The
  steel notes say nothing is implemented. `src/guitarinst.h:1-4` names four of the eight guitars.

#### Not looked at

- `src/sfx.*` (fret-noise). `src/heldaim.h`: it is the winds' way of holding an instrument into the room and no guitar
  uses it.
- The bodies of `src/jazzplan.cc`, `src/riffplan.cc`, `src/handplan.cc`, `src/guitarfit.cc` (headers and searches only),
  and `src/jazzguitar.cc` after line 330 (searches only). The bass presets and the physical bass speakers in
  `src/guitaramp.cc`.
- `research/steel_guitar.md` beyond its sections 9.5, 11, 12, 14 and searches; `research/guitars.md` sections 1 to 10 beyond
  searches; `research/electric_guitars.md` sections 2 to 9, 11 to 16; `Resonances.md` beyond its guitar rows.
  `research/playing_techniques.md` is about the flute and has nothing on guitars.
- Levels, tuning, starts and releases were not measured (the other process's part). Every figure quoted from
  `research/gm_compare.md` is of 2026-11-20, before much later work, and none was checked again.
- How the guitars and their cabinets are placed in the room, and the mix sends.

## 8. Basses

### 8.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| double-bass | F#1..C7 | +6 (D#5) | 18 | 15/18/11 | 0.99/1.19/1.00 | -8 | +3 | 2.64 | 2.64 |
| electric-bass | F#1..D#4 | +2 (A1) | 6 | 20/23/24 | 1.74/1.29/1.29 | -3 | -2 | 1.63 | 1.74 |
| pick-bass | F#1..D#4 | +5 (D#2) | 8 | 20/25/23 | 1.10/1.37/1.28 | -2 | -2 | 0.72 | 1.26 |
| fretless-bass | F#1..A4 | -12 (F#4) | 12 | 23/30/31 | 1.42/1.02/1.03 | -4 | -2 | 3.64 | 3.64 |
| slap-bass-1 | F#1..D#4 | +4 (D#4) | 11 | 33/31/42 | 0.52/0.34/0.44 | -4 | -2 | 2.65 | 4.23 |
| slap-bass-2 | F#1..D#4 | +6 (D#2) | 11 | 32/44/44 | 1.70/0.52/0.40 | -4 | +1 | 2.66 | 5.32 |
| synth-bass-1 | C1..F#4 | -2 (F#2) | 9 | 34/33/33 | 1.34/1.27/1.26 | -4 | -2 | 1.65 | 1.65 |
| synth-bass-2 | C1..F#4 | -2 (D#4) | 11 | 38/34/35 | 2.08/1.91/1.99 | -3 | -1 | 1.10 | 1.13 |
| synth-bass-1-clean | C1..D#1 |  | 1 | 28/26/27 | 1.35/1.26/1.45 | -3 | -2 | 0.45 | 0.51 |
| synth-bass-2-clean | C1..F#4 | -1 (A1) | 12 | 28/27/26 | 1.40/1.41/1.40 | -3 | -1 | 1.16 | 1.16 |

- **double-bass**: steps between neighbours: C2 to D#2 +6 dB, A4 to C5 +9 dB; C3 in the room, lines on: a harder key softer: 112 to 127 -4 dB.
- **electric-bass**: eight strokes in a second differ by 8 dB. **[2026-12-03: E2 eight 0.1 s strokes at 100, dry: 3.2 dB apart, the first loudest]**
- **fretless-bass** **[2026-12-03: F#4 -12 c: over the board's end (D#4) it is the D string's natural 5th harmonic, a pure third, 14 c under the tempered one by physics (Jaco's are as flat); left]**: off by 10 c or more: F#4 -12; steps between neighbours: C2 to D#2 +7 dB, F#2 to A2 -7 dB, F#3 to A3 +7 dB.
- **slap-bass-1** **[2026-12-04: the G string thumbed at its low frets (a brighter clank A-weighting rewards) and then at its 8th, by the plan's "D and G notes that do not leap stay thumbed" (slap_bass_1.md 5.5); K-weighted 8.0 dB span in -play; left]**: steps between neighbours: F#2 to A2 +10 dB, C3 to D#3 -9 dB.
- **synth-bass-1** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: a held note moves -4 dB from its second to its eighth second; sounds before its first note at -67 dB alone; sounds before its first note at -76 dB in the room.
- **synth-bass-2** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -70 dB alone; sounds before its first note at -72 dB in the room.
- **synth-bass-1-clean** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -70 dB alone; sounds before its first note at -80 dB in the room.
- **synth-bass-2-clean** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -67 dB alone; a standing offset of -78 dB re full scale in the room; sounds before its first note at -74 dB in the room.

**Reading the table.** Open by the meter: the double bass's velocity range of 11 to 18 dB and not monotonic (2.1); the slap basses half as bright loud as soft by the centroid (0.34 to 0.52), the opposite of a slapped string, to be checked against what the measure sees of the slap's click **[2026-12-04: not a fault: the soft end is v16, a ghost (a pitchless click off the frets, centroid 130-400 Hz); among played notes brighter with velocity, E1 83 -> 436 Hz v40 -> v127]**; peaks of 3.64 (fretless), 4.23 and 5.32 (slap); sound before the first note on the synth basses.

### 8.2 Read in the sources and the notes

Read: src/bass.h, bass.cc, bassinst.h, bassinst.cc (the plucked player and the slap plan), bassspec.cc, bassplan.h,
ebass.h, ebass.cc, fretless.h, fretless.cc, fretlessspec.cc, bassspeaker.h, bassspeaker.cc, bassbody.h, the bass patches
in lead.cc, the head and the key start of clockosc.h, the tables (levels_data.h, gmlevels_data.h, gmkeys_data.h,
velgain_data.h), the notes named in the task, and the other process's test log (`weak/test.log`).
Runs of the binary copy (six, none with `-o`) are quoted where used. Paths are under /home/jyrki/pajupilli.

#### double-bass (GM 33)
A plucked jazz double bass: four gut strings as 64 modes in two directions each, on one bridge (a mass on its legs),
the strings behind the bridge and the tailpiece, a fingerboard contact, a body of two 16 x 8 plates with a sound post
and 16 air cells (run as about 211 modes), a finger that pulls and slips off, and a bassist who chooses string, hand and place.

- [code] (high) The level per key and the velocity curve are made by choosing another stroke, and on this bass the stroke's
  velocity is also the choice of the right hand. The per-key table runs from +7.1 dB at E1 to -7.1 dB at F3 (14.2 dB,
  src/gmkeys_data.h:40). A one-voice instrument gets it through `velocityRemap` (src/ensemble.cc:404-411,
  src/instruments.cc:298-307), which returns at most 127. The bassist takes the thumb up to 45, the flat finger up to 72,
  the stacked pull above, and leans the pull outward from 100 (src/bassinst.cc:41-42, 599-610). [inferred, my arithmetic
  from the two tables, not run] At E1 a velocity of about 62 or more arrives as 100 or more (the growl's lean), and about 80
  or more arrives as 127, so the top of the dynamics is flat there; at F3 a velocity of 100 arrives as about 58 (the flat
  finger where the stack was meant). The same key table moves the thresholds of the soft-key glide (45) and of the slap
  plan (86 "as it arrives").
- [code] (high) The strings are guesses. `kGut` is commented "first guesses, to be fitted to recordings" (src/bass.cc:20-25),
  and research/double_bass.md 7b lists as unchecked: the gut strings' tension, stiffness and losses, the bridge's and the
  tailpiece's resonances, the f-holes (the fit asks 234 cm2, "large"), the plates' arching factors (top x 8, back x 20).
  [inferred] With the guessed stiffness 3e-4 the open E's 64th and last mode stands near 3.9 kHz, about 49 % sharp of 64 x 41.2 Hz.
- [note + run] (medium) Notes near the body's resonance at about 165 Hz are split. research/bass_slurs.md: "E2 and E3 on the
  upright are mostly plucked (the body near 165 Hz splits them, plucked too)", and joined notes are in tune within 4 c "but
  at those two". Ran `-inst double-bass -note 52`: "E3 ... (-0 cents) ... pitch wobble 7.3 cents"; `-note 51`: "D#3 ...
  played 154.8 Hz (-8 cents) ... rms 0.0250; pitch wobble 9.0 cents"; `-note 40`: "E2 ... (-5 cents) ... rms 0.0144; pitch
  wobble 2.4 cents". The test checks only eight other keys, within 10 c (tools/test.py:947-952; the plan in
  double_bass.md 6 asked 2 c open and 5 c stopped).
- [note] (medium) Parts of the instrument were built and do nothing measurable: the strings behind the bridge ("under
  0.1 dB"), the tailpiece ("no measurable change at G1"), the motion along the strings ("under 1 dB", "a stronger path ...
  would be needed for it to matter") (double_bass.md 7b, 7d). The dead and live notes they were meant to give are therefore
  only the plates' and the air's.
- [note] (medium) Not built (double_bass.md 7b, 7h): ribs, neck and fingerboard as parts (the plate edges are held still),
  a finer grid round the bridge, the plucking finger as a soft body with friction, the rest stroke (the finger landing on
  the next lower string), the click as a choice, the right-hand technique chosen by the piece and not by the velocity, the
  palm's tap on 2 and 4 of a slapped swing. Pocket.md 1.8 adds, per manner of bassist: the hook's attack, crisper skip
  notes, pull-offs and eighth-note runs, slides into targets, open strings sought.
- [code] (medium) The finger's pull is a drawn force, not a contact: a raised cosine up over 12 ms, 3 ms held, a slide
  easing by 35 %, a cosine cut, multiplied by noise for the skin's rasp (src/bass.cc:771-787, bass.h:285).
- [code] (medium) No stage floor under the endpin: the double bass's `floorGain` is 0 (src/bass.cc:75), though the cello has
  one (src/bass.cc:92) and the source read for it is about the double bass (double_bass.md 8, first entry).
- [code] (medium) The same note is tuned two ways. A plain pluck stops the string at the tempered length
  (src/bassinst.cc:623, `pluckLength` 382-387), but the left hand's moves after an ornament (grace, hiccup, fall), the planned
  ornament slur and the live soft-key glide go to `stopLength`, which adds the ring tuning of up to 15 c towards an open
  string's overtone (src/bassinst.cc:49-71, 459, 472, 724). [inferred] A major third over an open string then lands 13.7 c
  under where a pluck puts it.
- [note] (medium) The jazz and blues ornaments of the left hand are "not judged by ear yet" (double_bass.md, last
  section). Measured there: upright slurs -1 to -4 dB against the plucked note, but "one pair, A2 to B2, -14: not
  explained"; the hiccup was left out on the upright because "its string did not settle back on the note". (The slurs of
  src/bassplan are approved and are not meant here.)
- [code + note] (medium) The slap exists only in file playback: `slapNext` is called from src/midifile.cc:7492 alone, so a
  live player gets the growl of a hard key and never a slap (IDEAS.md, "Live playing never slaps"). The plan counts its 2 to
  16 bars in the file's first metre (IDEAS.md). Dead notes and body thumps likewise come only from the plan
  (midifile.cc:7497-7499). The slap as the bassist's choice is approved; this is its reach.
- [code] (medium) The mod wheel does nothing in a file: CC 1 reaches only the harmonica, the timpani, the electric pianos,
  the fretless bass, the vibraphone and the tonewheel organ (src/midifile.cc:7579-7587).
  research/fretless_bass.md 3.4 found CC 1 "dense on several GM 36 channels ..., all inside the jazz-upright files", which
  play on this bass. Pitch bend is a fixed two semitones (src/bassinst.cc:743); no bend range is read anywhere in src
  (searched for RPN handling: none). Channel pressure adds vibrato at once, up to about 35 c each way at full pressure
  (bassinst.cc:742 with midifile.cc:7597).
- [inferred] (low to medium) The director's accent can switch the bassist to the thumb. `Performer::direct` sets
  `hardness_ = clamp(1 + 0.7 x accent, 0.6, 1.9)` (src/performer.h:72), `BassPlayer` does not override it, and
  `hardness_ <= 0.75` means "always the thumb" (src/bassinst.cc:609): an accent of -0.36 or lighter would do it, and it stays
  until the next cue. Not checked: whether the acting director's whole cues reach a bass part.
- [code] (low) What is heard is a fixed mix of four signals (far 0.25, f-hole 0.42, pickup 0.33, top 0.08: src/bass.h:280,
  bass.cc:707); the pickup is the bridge foot's bare velocity, with no load, preamp or amplifier (Amplification.md 2.3, and
  item 8 of its list).
- [code] (low) The thump of the hand on the body is a raised-cosine force put on the bridge's bass foot
  (src/bass.cc:656-658, 679), not a blow where a hand lands. The string's stretch is capped at about +50 c (bass.cc:856).
- [run, the other process] (low) Random playing peaks at 2.531 (test.log:309 "fuzz 10 s (double-bass) ... peak 2.531");
  the check passes on "resets 0" alone.
- [note] (low) The tests cover the body's two resonances, eight notes' tuning, a fuzz run and the cost
  (tools/test.py:935-956). double_bass.md 6 also planned checks of the decay per note, the two-stage decay and the
  sympathetic ringing; there are none, nor for harmonics, slaps, dead notes or the pairs of repeated notes.
- [note] (low) Stale: double_bass.md:3 still says "Nothing here is implemented yet"; MANUAL.md ("Fingers: two calloused
  fingers take turns; a very hard key takes both") does not describe the thumb, flat finger and stacked pull of the code;
  IDEAS.md says the player's random numbers are an inline LCG, but `BassPlayer` now uses `Rng` (src/bassinst.h:138-139).
- Shared with the bowed contrabass (another reader's): `Bass`, `BassBody`, the bridge, the string choice (`pickString`),
  the per-key and velocity mechanisms. The guessed strings and the dead parts above are the contrabass's too.

#### electric-bass (GM 34)
A two-pickup solid-body bass played with two fingers: the electric guitar's string model (`Guitar`) with four roundwound
strings, two neck modes, two coils with their network, into a valve bass stack with a sealed 8x10 as physical speakers,
a direct line beside it, and an optical compressor.

- [run] (medium to high) Nothing below E1. A key under 28 is played an octave up (src/ebass.cc:232). Ran
  `-inst electric-bass -note 26`: "D1 target 36.7 Hz: played 73.5 Hz (+1203 cents)". A five-string's low B or a string tuned
  down to D jumps an octave inside a line. This holds for pick-bass, the slap basses and the fretless (fretless.cc:251) too.
- [note, the other process's run] (medium) The lowest octave is thin in the attack against a reference SoundFont: E1 at
  velocity 120, first 100 ms, 20 to 60 Hz band at -27 dB under the strongest band, the reference -4 (test.log:805, an
  "info" line that cannot fail; the pick bass -24 against -9, test.log:821). The owner approved this amplifier by ear
  ("the new bass is better in both 80 % and 20 %", bass_amps.md 13.6b), so this is listed only because src/ebass.cc:20-22
  says the direct line is there for "the lowest octave the sealed box loses", and at a 20 % share it does not bring it back.
- [note, the other process's run] (medium) The stroke's own dynamic range is small: E1 from velocity 40 to 120 is 9.1 dB at
  the direct line ("research: 16") and 5.7 dB after the compressor ("research: 10-12") (test.log:802). The check asks only
  that the compressor narrows it (tools/test.py, `electric_bass_amp`). The velocity table then makes the range by choosing
  softer and harder strokes (src/velgain_data.h:27), and the SoundFont comparison still reads 13.5 dB against 17.5
  (research/gm_levels.md, row 34).
- [code + note] (medium) Missing from the playing: fret clank on hard finger strokes (the frets are obstacles only with
  `PJ_EBASS_FRETS=1`, src/ebass.cc:50), finger squeak on shifts (planned in research/bass_section.md 6.5 and 9.1 item 7;
  no code), dead or ghost notes (only the double bass gets them from the plan), any vibrato (src/ebass.cc has none; bend
  only on the last note's string and only when fretted, ebass.cc:358).
- [code] (medium) The neck has two modes, 147 and 290 Hz (src/bassspec.cc:50-53), so one fixed dead spot. The plan was three
  or four modes (about 40, 150, 290, 520 Hz) and "vary per instance" (bass_section.md 9.1 item 5). All five electric
  basses share this neck and these strings.
- [note] (medium) Numbers that are estimates: the stiffness of the E, A and D strings (only the G is measured), the
  pickups' loaded resonances (computed from makers' inductance and an assumed capacitance), pluck places and depths
  ("only lore") (bass_section.md 12); the pickup field's width ("the J's 7 is as uncertain", src/bassspec.cc:93-94).
- [code + note] (low to medium) The speaker is physics only at the low end. Above a few hundred Hz the cone's break-up and
  the microphone are fixed filters (src/bassspeaker.h:20-23), fitted to makers' figures and bare-driver curves, "not to
  cabinet measurements" (research/bass_amps.md 11). Estimated in the model: the head's damping factor, the transformer's
  saturation, the motor's loss at full excursion (bass_amps.md 13.1). Not done (13.7): the feedback letting go as the
  valves clip, the cones' mutual coupling, the coil's inductance with position. The sound is approved; these are its guesses.
- [code] (low) Guards: a non-finite speaker state is set to zero silently, with no reset counted (src/bassspeaker.cc:109);
  the strings' NaN reset clears the amplifier too (src/ebass.cc:155-164). The microphonic loop "runs away" past 300 times
  its default, a margin of about 50 dB (bass_amps.md 13.8).
- [inferred] (low) The level trim's comment says it was measured through the earlier preset (the small ported 1x15 valve
  amplifier, the direct line and the optical compressor: src/levels_data.h:93), but the instrument has played through the bass stack and the 8x10 since 2026-11-28
  (src/ebass.cc:138, bass_amps.md 13.5). Not checked whether the 9.7 dB was measured again.
- [code] (low) More than four keys at once: the lowest are dropped (src/ebass.cc:226). The output is mono (ebass.h:62-65).
  `knob()` is a `getenv` (src/knob.h:8-11) and is called on every stroke for `PJ_EBASS_SNAP` (ebass.cc:381).
- [note] (low) Stale: bass_section.md:3-8 says only GM 34 is built and the rest "fall back to double-bass";
  tools/test.py's `electric_bass_amp` still describes the earlier amplifier preset, and the same cost measurement is
  checked twice with limits of 2500 and 750 ns.

#### pick-bass (GM 35)
The same strings, neck and fretting hand on a split-coil bass, a pick as a held spring that the string slips off
(`Guitar::pickContact`), the same stack on its bright channel outside jazz, a FET compressor. Only what differs from 34:

- [run, the other process] (high that it is real, low in weight) One test fails: "pick-bass: up strokes a little weaker,
  each stroke its own: A1 every 0.2 s: down over up 3.2 dB" (test.log:815; the limit is 1.5 to 3, tools/test.py
  `pick_bass`). research/pick_bass.md 12 recorded 2.4 dB when built. The up stroke is already dug 30 % deeper to make up
  for the pickup hearing less of it (`PJ_PICK_UP` 1.3, src/ebass.cc:398, 416-421): a compensation that has drifted.
- [note] (medium) No fret clank: "Real hard picking also has fret clank, which the model has not"; brightness with
  velocity is "modest" (E1 24 %, A2 6 %, A3 not at all) (pick_bass.md 12). The pick bass cannot switch its frets on
  (src/ebass.cc:46 returns before the knob).
- [note, the other process's run] (medium) Above 4 kHz it is far darker than the reference: 4 to 8 kHz at -68 dB against
  -42 (test.log:821, an "info" line; pick_bass.md 12: "darker by 20+ dB", laid to the coil's resonance into the cable and
  to the 8x10).
- [note] (low to medium) Guesses and patches: the flatwounds' loss x 2.5 "is a guess"; no measured contact or slip times
  for a pick (pick_bass.md 10); the compressor's threshold was lowered from 0.06 to 0.04 V because it "did nothing"
  (pick_bass.md 12); the per-key table spans 9.5 dB (-5.9 at E1 to +3.6, src/gmkeys_data.h:42).
- [note] (low) Not done: the muted pick bass of the XG bank ("`-play` does not pass bank select to instruments"), a
  session chain for felt and flatwounds, other pick basses (pick_bass.md 12, "Next").

#### fretless-bass (GM 36)
The two-pickup bass without frets: the string ends under a fingertip on a board (five contact points behind the finger),
one continuous stopping place per string (landing error, scoop, correction, vibrato, slides), tuned by ear to the other
channels within 15 c, natural harmonics above the board, into a direct line and a small ported 1x15 valve amplifier.
In a file with a piano it is replaced by the double bass (the owner's decision).

- [listen] (medium) **[fixed 2026-12-04, candidate]** `fretless_bass`' "a bare third above, the bass leans in" failed (on HEAD too): the band heard a piano as tempered while the grand plays its stretch table (continuous since 2026-12-03: E3 -4.6 c, C3 -5.4 c against A4), so C2 leaned +10.1 c to a third beating 0.69 Hz against the real E3. `PJ_BAND_PIANOTUNE=1` (src/band.cc, `pianoTuningCents` in src/pianoinst.cc): +6.0 c, beating 0.09 Hz; under C3 E3 G3 -4.9 c, with the piano's C3. Every part that tunes by ear (the fretless, the brass and reeds' windEar) follows the piano's stretch. Off until heard; the test checks it with the knob. Pair: listen_fretless_piano_stretch (the bass about 2 c lower on chords 1, 2, 4, 7, 8).
- [run] (medium to high) **[fixed 2026-12-04]** The key row (refitted 2026-12-03 on its own sound) followed each note's own scatter and held -10 dB from C4 up: E1..D#4 at v96 in `-play`, dry, K-weighted spanned 21.4 dB with steps of -8.5 and -7.1 at B3 and C4; minor thirds E1..A4 A-weighted 17.3 dB (C4 -12.2 under A3). The fonts' fretless keyboards are flat within 3 dB; ours alone within 8 (a falling trend, 1.7 dB scatter). Now the row is its quadratic trend only (-2.2 dB at E1 to +1.9 at C4, the mean kept, "by hand"): span 7.4 dB, largest step 4.7 (the open G); thirds 4.8 dB A-weighted. `PJ_FRETLESS_KEYROW=0` the old row (kept as fretless-bass-row1203). Test "an even keyboard". Pair fretless-ballad. Not heard.
- [inferred] (high that it is real, medium to high in weight) Its correction tables look measured on the double bass.
  The SoundFont comparison plays each program "after a piano's C3, C4, C5 ... in the same file" (research/gm_keys.md),
  and a file with a piano and GM 36 is a jazz group whose GM 36 is the double bass (src/midifile.cc:375-377, 392-393, 1097).
  Evidence that this happened: the fretless's key row follows the double bass's key by key (5.9, 4.8, 4.8, 2.3 ... -6.4,
  -5.1, -5.1 against 7.1, 5.7, 5.4, 2.3 ... -7.1, -6.1, -6.0; src/gmkeys_data.h:43 and :40), while the finger bass's stays
  within 2.4 dB; the level rows agree per velocity (-5.4, -8.2, -9.3, -10.4 against -5.1, -7.9, -9.0, -9.4,
  research/gm_levels.md rows 36 and 33); research/gm_compare.md:132 calls it "less even from key to key (2.88 ...)" as the
  double bass (3.23); gm_levels.md itself notes the piano reads differently with "a bass as in jazz". If so, the real
  fretless is given the double bass's body corrections (up to about 6 dB either way by key, and through `velocityRemap`
  another stroke), its level against the piano (1.7 dB, src/gmlevels_data.h:44) is the double bass's, and the notes'
  comparison of GM 36 describes another instrument. Not run (it needs a render to a file).
- [code] (medium) It has no velocity curve of its own: src/velgain_data.h has no `fretless-bass` row, so "General MIDI's is
  taken for it" (src/instruments.cc:296-297).
- [note] (medium) **[2026-12-04: research/fretless_bass.md's status corrected and an as-built section (11) written, measured: tuning +0..+6 c E1..D#4, harmonics E4 +13 / G4 +9 c by the strings' stiffness (physical, left), D3's dead spot (the neck's mode at 147 Hz, left); still not heard]** No record that the owner has heard it. research/fretless_bass.md is a plan whose status still reads
  "Nothing is built" (line 3) and has no as-built section; the approval in research/bass_slurs.md is of the slurs'
  listening pairs, which the session's memory note lists as "double bass, electric, slap".
  The mwah, the scoop, the vibrato and the tuning to the band stand on tests alone (test.log:852-873, all passing).
- [note] (medium) The physics has nothing to be checked against: "Nobody has published a measurement of the fretless
  mwah"; no measured fingertip loss, board stiffness or damping (fretless_bass.md 0, 9). The board's spring and damper are
  the double bass's (src/fretlessspec.cc:20-21), the fingertip's loss is "half the double bass's" by estimate.
- [note] (medium) The direct line's share is not the one the instrument was designed with. The preset is 70 % direct
  (src/guitaramp.cc:351-359), but src/fretless.cc:55 replaces it with the common rule, 20 % outside jazz, and in a jazz
  band's file the fretless does not play at all. Amplification.md 6 and item 3 of its list ask for a decision by ear; the
  rule itself was heard on the finger and pick basses.
- [code + note] (medium) **[squeak fixed 2026-12-04: `Guitar::rub`, the pad over the outer winding's ridges (E 0.70 .. G 0.45 mm pitch), each ridge a 0.15 ms knock across the string at the pad's front edge, spacing and size by Rng; for slides, scoops and corrections, not the vibrato; none with flatwounds. A 2-semitone slide: 29-34 dB under the note, centred near 2.4 kHz (`PJ_FRETLESS_SQUEAK`, 0: none as before; test "the squeak of a slide"; the slide-attack test now runs without it). Artificial harmonics and dead notes still missing]** Missing: the squeak of a roundwound slide (planned at 30 dB under the note, fretless_bass.md 3.3;
  no code), artificial harmonics (a key above D#4 with no natural harmonic within 20 c is played an octave down,
  src/fretless.cc:253-255), dead notes.
- [code] (low to medium) **[fixed 2026-12-04: the wheel counts for 4 s after its last move (`PJ_FRETLESS_BENDMEM`; 0: for good, as before). A file bending its first note, then 16 slow notes: 3 scoops, were 0]** One pitch bend changes the player for the rest of the piece: `bendSeen_` is set once and never
  cleared (src/fretless.cc:491), after which open strings cost 3 more and no note is scooped (fretless.cc:310, 347).
- [code] (low) The level trim is +16.4 dB, the largest of the family (src/levels_data.h:95: -44.6 LUFS untrimmed).
  A stopped note under its vibrato is aimed 2 c flat by a constant not explained in the header (fretless.cc:244).
  Random playing peaks at 1.203 (test.log:873).

#### slap-bass-1 (GM 37)
The two-pickup bass with its 20 frets as obstacles and modes to 10 kHz, played by a thumb that bounces off the string and
a finger that hooks and lets it snap; ghosts, hammer-ons and pull-offs chosen from the line; a direct line, a clean
solid-state head and a ported 4x10 with a horn, a FET compressor.

- [note] (medium) **[2026-12-04: status lines of slap_bass_1.md and slap_bass_2.md corrected, as-built section 7 written with measurements: tuning +0.5..+5.5 c E1..D#4; per-key span 7.1 dBA alone; centroid of the first 100 ms rising with velocity (E1 83 -> 436 Hz v40 -> v127; 38's C3 1.0 -> 3.1 kHz); crest 15-19 dB against the finger bass's 10-11. Still not heard]** No record that the owner has heard the slap sound itself (the approval of 2026-12-01 is of the slurs).
  research/slap_bass_1.md:3 still says "research only, nothing built" and has no as-built section, so what departs from
  the plan is written nowhere.
- [note] (medium) The strokes are assumptions: "Measured thumb speed, mass, contact time and pop depth on a real bass. No
  motion-capture study was found. The 5.3-5.4 numbers are assumptions; the model results follow from them"
  (slap_bass_1.md 6).
- [code] (medium) Patches on the level. The velocity curve is "by hand": the slaps' own rise from velocity 40 to 127 is
  "0.55 of GM's; the gain makes up the rest", flat at -5.3 dB under 40 (src/velgain_data.h:28). The thumb strikes the
  thinner strings harder by a table (1.0, 1.11, 1.23, 1.47, to the power 0.5) because they "sound weaker, 10 dB from the E
  to the G" (src/ebass.cc:692-696). The per-key table spans 12 dB (-5.4 at E1 to +6.6 at C#3 and D3,
  src/gmkeys_data.h:44), applied as a gain.
- [note] (medium) The direct share: "Outside jazz a slap bass is 80 % microphone, where the notes call its sound
  'DI-dominant'"; the preset's own 75 % never plays (Amplification.md 6; src/ebass.cc:140).
- [code + note] (low to medium) **[fretting hand's slap built 2026-12-04 (`PJ_SLAP_LEFT`, 0: as before, bit for bit): a ghost within 0.2 s after a thumb in a line that pops (the next key a pop, or half the time a pop in the last 1.2 s) becomes the hand flat across the four strings (~5 g a finger at 1.5-3 m/s) driving them onto the frets and staying as a mute: at the DI on E2 over in ~10 ms (25 dB down), 10 dB under a thumb at v100, 9 dB over the ghost thumb it replaces. 11 of 32 ghosts on a 23 s funk line. Test "the fretting hand's slap". Rakes still missing. Not heard]** Techniques described in the research and not played: the fretting hand's own slap and
  rakes (slap_bass_1.md 2.4, 3.2; the player has thumb, pop, ghost, hammer, pull only, src/ebass.h:206). Pops only on the D
  and G strings (ebass.cc:655).
- [code, recorded] (low) Live there is no look-ahead: a ghost is not known by its shortness, and a pop sounds 11.5 to 12 ms
  late for its hook (test.log:841; src/ebass.h:194-196).
- [run, the other process] (low) Random playing peaks at 1.918 (test.log:848).

#### slap-bass-2 (GM 38)
The same instrument and player as 37 with an onboard buffer and two shelves (+4 dB at 50 Hz and at 4 kHz), brighter
strings (the partials' loss x 0.85), nearly everything from D2 up popped, the compressor's attack slower. What differs:

- [note] (medium) What GM 38 should be is uncertain at the source: the early sound module's samples were not measured
  ("the most important gap"), and the one text calling it "squashed" "stands unverified and is contradicted by every
  SoundFont measured" (research/slap_bass_2.md 9). research/bass_section.md 10 marks it "to be judged by ear"; no verdict
  is recorded.
- [code] (medium) Its brightness is fitted to the SoundFonts: the strings' loss is 0.85 because "the research's 0.65 came
  out brighter than every reference set" (src/ebass.cc:41-43). No measurement of stainless against nickel strings was
  found, and the preamp's curves are "clone makers' numbers only" (slap_bass_2.md 9).
- [run, the other process] (low to medium) Random playing peaks at 3.039, the highest of the family (test.log:849).
- [code] (low) The per-key table spans 11.9 dB (-6.7 at E1 to +5.2, src/gmkeys_data.h:45); the velocity table is 37's by hand.
- Otherwise as slap-bass-1, including the stale status line (slap_bass_2.md:3).

#### synth-bass-1 (GM 39) and synth-bass-2 (GM 40)
Patches of the analog lead circuit on staircase oscillators with their own clocks: Bass 1 a saw and its folded triangle
(62 step LFOs, left and right) with a quiet second saw 4 c up, a short filter pluck; Bass 2 a pulse that narrows with the
key's speed and the folded triangle on one clock, a resonant filter, a 25 ms glide on a slur. The counters start with the
key. Keys 20 to 67. The director makes a part one line or polyphonic, and gives a busy part the clean voice.

- [code + note] (medium) Controllers the files use are not answered. CC 1 is in 16 to 35 % of the parts
  counted in research/synth_bass.md 1 and reaches no synth bass (src/midifile.cc:7579-7587). Pitch bends are in 10 % and 16 % of
  the parts; the bend is a fixed two semitones (src/lead.cc:2026) and no bend range is read.
- [note] (medium) Live playing gets none of the director's choices: always the full voices, always polyphonic (TODO.md,
  "Live playing"; synth_bass.md 6 and 8: "Live: not built").
- [note] (medium) Open by the owner's own list (TODO.md): nothing was heard between 2.8 (full better) and 3.9 (no
  difference) for the boundary set at 3.5; the choice per section instead of per part is not tried; the bass + lead's knobs
  are "not built" on these. The notes record a verdict on the new Bass 1 ("sounds better"); for the new Bass 2 they point
  only to the full-against-clean mixes of section 8.
- [note + run] (low to medium) A small breach of the waveform rule is left in Bass 2: a moved pulse edge moved the
  fundamental's phase, "and so its pitch: -16 c at key 20"; with both edges moving it is "<= 3 c" (synth_bass.md 7), and the
  test reads "worst 3 c" for both Bass 2 voices against 1 c for Bass 1 (test.log:226-238). The first 10 ms of a repeated
  key still vary by sd 1.9 dB on Bass 2 (0.46 on Bass 1).
- [code] (low) The reverb's 7 % is held by four constants per instrument name and two rooms (1.064 and 0.432, 0.862 and
  0.461), measured on keys 36 to 48 and "to be measured again when the patches change" (src/ensemble.cc:130-135). Any room
  that is not the booth takes the first.
- [code] (low) Keys under 20 are moved up an octave (`Ensemble::fold`, src/ensemble.cc:303-316).

#### synth-bass-1-clean and synth-bass-2-clean
The patches as they were until 2026-11-30, on the free-running analog core: 1 a ramp and its octave below through a
resonant filter snapped open; 2 a narrow pulse ring-modulated by its octave square, with a sine. No LFOs. Keys 28 to 67.
Chosen by the director for a busy line; the owner preferred them there by ear, so the following are limits, not a verdict.

- [code + run] (medium) **[fixed 2026-12-04: from key 20 as the full voices (src/lead.cc; `PJ_SYNTHBASS_CLEANLOW=0`: 28 as before, bit for bit); nothing else stopped them, their circuits carry on below 28. `-scale`: tuned within 1 c (Bass 1 clean) and 3 c (Bass 2 clean); keys 20-27 within 0.6 dB of 28-31 by rms (A-weighted the usual 0.2-0.6 dB a key: Bass 1 clean -44.7 dBA at 20 to -42.3 at 28, Bass 2 clean -41.9 to -38.9); the largest sample 0.167 at key 20 against 0.155 at 28 (0.148 against 0.145). The director's "low notes" count keys under 20 now. Test "from key 20, level as above". Pairs synthbass1/2-clean-low. Not heard]** They end at key 28. Ran `-inst synth-bass-1-clean -note 24`: "-note: the synth-bass-1-clean plays
  MIDI 28..67". The director keeps the full voice only if more than 2 % of a part's notes are lower
  (src/director.cc:1664-1667), so up to 2 % of a clean part's notes are played an octave up. TODO.md: "The clean voices
  below key 28: Bass 2's lower should be easy, Bass 1's has an octave under."
- [note] (medium) Bass 1 clean is mostly its octave under: at key 36 the octave under is +4 dB over the note itself, and at
  key 28 it is 20 Hz, "energy that is felt by few speakers and takes headroom" (synth_bass.md 3).
- [note] (low to medium) Measured when these were the defaults and unchanged since: a dynamic range of 10.8 and 11.9 dB
  against the fonts' 16.6 and 16.7, a decay of 1.2 and 1.5 dB/s against 7.2 and 2.9 (research/gm_compare.md:135-136), and
  an attack that varies with where the free counter stands (sd 4.1 dB over the first 10 ms on a repeated key 36,
  synth_bass.md 7). [inferred] No start with the key was found for this core in src/lead.cc.
- [note] (low) They have no rows of their own in the SoundFont comparison: their level and key rows are the old patches'
  by hand, and `gmcompare.py levels --emit` would drop them (TODO.md, "Levels").

#### Across the family
- [code] No home-made random generator was found in the family's sources (searched for the LCG, xorshift and
  multiplicative-hash constants and `rand()`): players, plans and oscillators draw from `Rng`. The "hash" comments in
  src/bass.cc:275 and src/lead.cc:151, 2061 are history; the code uses `Rng`.
- [code] The waveform rule holds by construction in the clock oscillators (every plan scaled to 32 ticks, the mean zero:
  src/clockosc.h:38-39); the one recorded residue is Bass 2's 3 c above.
- [code] (high) For the one-voice basses (all but the two slap basses) the velocity table and the per-key table are not
  gains but another stroke (src/ensemble.cc:400-411). Every level correction is therefore also a change of touch, tone and,
  on the double bass and the fretless, of technique; an upward correction is lost above 127.
- [code] (medium) The mod wheel is answered by the fretless alone; the bend is two semitones everywhere and no bend range
  is read; none of the fretted basses has vibrato.
- [note] (medium) Against the SoundFonts every bass now reads 3.7 to 8.6 dB low and with a range of 12.5 to 15.3 dB
  against 17.5 (research/gm_levels.md rows 33-38), because the piano they are measured against rose 7.4 dB. TODO.md leaves
  the balance to the owner. The owner's ear outranks these figures; they are listed as the open item they are.
- [note] (medium) Only research/pick_bass.md has an as-built section. The status lines of double_bass.md,
  bass_section.md, fretless_bass.md, slap_bass_1.md and slap_bass_2.md all still say nothing or little is built, so for
  four instruments the departures from the plan live only in code comments.
- [code] (medium) Five electric instruments are one: the same four strings, the same neck with one dead spot, the same
  fretting hand; the fretless and the slap basses are the two-pickup bass with a board or frets added. None reaches below
  E1. The bassist's dead notes and left-out notes are the double bass's only.
- [code] (low) The direct line's share is read once when the instrument is built (src/ebass.cc:24, 140): one share for a
  whole piece, and 20 % when played live. The rule (80 % in jazz, 20 % otherwise) is the owner's; that it now also governs
  the fretless and the slap basses is the open point of Amplification.md.
- [run, the other process] All fuzz and NaN-recovery checks of the family pass with "resets 0"; the peaks under random
  playing are well over 1 on the double bass (2.531) and the slap basses (1.918, 3.039).

#### Not looked at
- src/guitar.cc and guitar.h in full (the string model under the four electric basses and the fretless): only the fret
  contact's gate, `bend`, and the NaN guard. `Guitar::thump`, `pop`, `pluckPad`, `pickContact` and the board contact were
  not read.
- src/guitaramp.cc in full: only the header's list and the comments of the bass presets.
- src/bassbody.cc, src/bodymodes.h and tools/bassbody.py; the bow half of src/bassinst.cc.
- src/bassplan.cc beyond `bassHand` (the slur plan is approved; the ornament rules were not read line by line).
- Most of src/lead.cc (the ladder, the envelopes, the board, the autotune) and the shape and vowel code of
  src/clockosc.h; research/bass_lead.md and research/wave_morph.md beyond a search for the synth basses.
- The bassist's choices in src/midifile.cc (`planBassChoices`: dead notes, notes left out) and the pocket's equations.
- The pick, slap and fretless test code itself (their log lines were read, not each tolerance).
- Not verified by a run: that GM 36 was rendered on the double bass in the SoundFont comparison (inferred from the tables
  and the code); the velocity arithmetic at E1 and F3 on the double bass; whether the director's cues reach bass parts.

## 9. Bowed strings, string ensembles, harp, plucked instruments

### 9.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| violin | A3..A7 | -10 (C5) | 9 | 33/33/32 | 0.86/0.86/0.96 | 2 | -5 | 0.64 | 0.69 |
| viola | C3..F#7 | +6 (A6) | 9 | 28/31/28 | 0.98/0.93/0.84 | 1 | -16 | 0.52 | 0.65 |
| cello | C2..C7 | +15 (D#2) | 15 | 27/23/26 | 0.74/0.66/1.00 | 12 | -8 | 1.32 | 1.93 |
| contrabass | A1..C6 | -16 (F#4) | 11 | 27/32/34 | 0.64/0.67/0.84 | 3 | -10 | 2.76 | 2.76 |
| tremolo-strings | D#1..C8 | -7 (D#6) | 12 | 31/31/29 | 0.79/0.72/1.07 | 18 | +1 | 0.33 | 0.66 |
| pizzicato-strings | C1..C8 | -10 (C6) | 12 | 30/29/28 | 1.07/0.83/1.01 | 23 | -0 | 0.20 | 0.30 |
| harp | C1..C7 | +7 (A1) | 28 | 23/22/21 | 1.12/1.04/1.39 | 12 | -3 | 1.50 | 1.50 |
| strings | C1..C8 | -7 (C4) | 14 | 27/30/28 | 0.96/0.82/0.98 | 24 | -2 | 0.31 | 0.46 |
| slow-strings | C1..C8 | -10 (C6) | 10 | 27/25/26 | 0.94/0.85/0.71 | 58 | -7 | 0.30 | 0.50 |
| synth-strings-1 | C2..C7 | -7 (D#3) | 18 | 32/30/28 | 1.67/1.18/1.08 | 35 | -16 | 0.29 | 0.33 |
| synth-strings-2 | C2..C7 | -10 (F#4) | 13 | 31/29/28 | 1.43/1.12/1.25 | 16 | -9 | 0.38 | 0.38 |
| orchestra-hit | F#1..F#2 |  | 5 | 26/24/26 | 1.88/1.17/1.40 | nan | +1 | 0.54 | 0.62 |
| sitar | D#1..F#4 | -3 (F#4) | 9 | 28/30/26 | 2.37/1.52/2.06 | -2 | -3 | 0.43 | 0.61 |
| banjo | D#3..C6 | -26 (D#3) | 7 | 27/30/25 | 1.00/1.01/0.97 | -3 | -3 | 2.73 | 3.32 |
| shamisen | C3..C6 | +9 (C6) | 6 | 28/29/26 | 1.32/1.03/0.94 | -4 | -2 | 1.18 | 1.37 |
| koto | C3..C6 | +8 (C3) | 6 | 28/30/29 | 1.00/0.97/0.99 | -1 | +0 | 0.88 | 0.88 |
| fiddle | A3..C7 | -12 (F#6) | 14 | 33/33/28 | 0.93/0.93/1.04 | 11 | -11 | 0.30 | 0.41 |

- **violin** **[2026-12-03: C5 +2 c]**: off by 10 c or more: C5 -10; steps between neighbours: C6 to D#6 +8 dB.
- **viola**: a 60 ms note is 16 dB under a 1 s note.
- **cello** **[2026-12-03: D#2 now -7 c (the ring tuning's thirds gone, see the contrabass); looked at: `-note` C#2..E2 -4..+10 c (D#2 +10, wobble 8.5 c), F2 read +1208 c: played at 87.2 Hz, its fundamental 24 dB under the octave (a cello's lowest notes radiate little fundamental below the body's resonances), so the tracker takes the octave. Left]**: off by 10 c or more: D#2 +15; steps between neighbours: D#2 to F#2 -6 dB, D#6 to F#6 -6 dB, A6 to C7 +10 dB.
- **contrabass** **[fixed 2026-12-03: the ring tuning (stopLength's ringCents) took F#4 to the open D's fifth partial, a just third 14 c flat; now octaves, fifths and fourths only (`PJ_RING_FIVE`): F#4 -16 -> -2 c, C#4 -14 -> -1; the cello's D#2 +10 -> -7, the violin's C#5 -12 -> +1, the fiddle's Bb3 +20 -> +8, F4 +17 -> +4, C#5 -12 -> +1, C#6 -17 -> -3]**: off by 10 c or more: F#4 -16; steps between neighbours: A4 to C5 +6 dB.
- **pizzicato-strings**: **[fixed 2026-12-03: plucked; starts 26 .. 56 ms; key row refitted on its plucks]** steps between neighbours: C6 to D#6 +8 dB; start uneven over the keys: 2 to 169 ms (latest A1).
- **harp**: steps between neighbours: C1 to D#1 +8 dB, D#3 to F#3 -6 dB, F#3 to A3 +7 dB, D#4 to F#4 -7 dB, F#4 to A4 +7 dB, D#6 to F#6 +9 dB, F#6 to A6 -7 dB, A6 to C7 -6 dB.
- **strings**: steps between neighbours: C6 to D#6 +9 dB; start uneven over the keys: 2 to 69 ms (latest A1).
- **slow-strings** **[looked at 2026-12-03: partials tracked 1-5 s, dry: G5 -10, C6 -7, D6 -11 c against the strings' -7, -1, -5 and one violin's -4, -2, -6; not the ear (`PJ_STRING_EAR=0` the same) nor the seats' stops (symmetric, 6 c); the slow section bows towards the fingerboard (brightness 0.7 against 1.25), and a bowed string flattens with force far from the bridge, 3-5 c here. The player's ear on their own stop would take it back; `BowPlayer` and `bass.cc` were in another session's hands, left]**: off by 10 c or more: C6 -10; starts late: median 58 ms; start uneven over the keys: 8 to 186 ms (latest A2).
- **synth-strings-1** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]** **[looked at 2026-12-03, its strokes: eight at 8 a second, -42 .. -26 dB: the first under its slow attack (a string machine's), the rest within 6 dB as the ensemble's chorus turns; left]**: start uneven over the keys: 18 to 87 ms (latest A4); a 60 ms note is 16 dB under a 1 s note; eight strokes in a second differ by 16 dB; sounds before its first note at -77 dB alone; sounds before its first note at -81 dB in the room.
- **synth-strings-2** **[2026-12-03: F#4, C5, D#5, F#5 within 1 c held 3 s (the pulse width's period fix, Status 2.8)]**: off by 10 c or more: F#4 -10, C5 +10, D#5 +10, F#5 +10, C6 +10, D#6 +10, F#6 +10, A6 +10, C7 +10; eight strokes in a second differ by 8 dB; sounds before its first note at -74 dB alone; sounds before its first note at -79 dB in the room.
- **orchestra-hit** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -48 dB alone; sounds before its first note at -54 dB in the room.
- **sitar**: steps between neighbours: D#3 to F#3 -7 dB; C3 alone: a harder key softer: 112 to 127 -7 dB.
- **banjo** **[tuning looked at 2026-12-03: by the harmonic series' best fit over its first 0.4 s (the suite's struck_cents) D3 +2, F3 +6, G3 +3, C4 -1, E4 +2, G4 +2, E5 +4, at every velocity and in `-seq` as in `-note`; `-note`'s own reading fails on a note this short, and single partials scatter (the head's coupling). In tune]**: off by 10 c or more: D#3 -26; C3 alone: a harder key softer: 112 to 127 -3 dB; velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **koto**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **fiddle** **[2026-12-03: F#6 +1 c]**: off by 10 c or more: F#6 -12; steps between neighbours: F#6 to A6 -7 dB; a 60 ms note is 11 dB under a 1 s note.

**Reading the table.** Synth strings 2's +10 c is its spread, meant. Open by the meter: pizzicato strings' start 2 to 169 ms (and see 9.2: they are bowed); banjo D#3 26 c flat; cello D#2 15 c sharp; contrabass F#4 16 c flat; the bowed strings darker when louder (2.2); viola's 60 ms note 16 dB down; slow strings start at 58 ms, which is what they are for.

### 9.2 Read in the sources and the notes

Read on 2026-12-02 against the working tree of /home/jyrki/pajupilli (uncommitted changes included).
Marks: **[code]** read in the source, **[note]** stated in a note or document, **[run]** from a command I ran,
**[inferred]** my own conclusion. (high | medium | low) is how sure I am that the item is real and matters.
Runs used the binary copy in the scratchpad, never with `-o`. I cannot hear; "expected" marks what the code would be
expected to do.

Commands run (all of them): `-inst strings -note 24 -secs 2`, `-inst strings -seq "on 26 80 ..."`,
`-inst fiddle -note 88 -secs 2`, `-inst fiddle -scale`, `-inst pizzicato-strings -note 60 -secs 3`,
`-inst strings -note 60 -secs 3`, `-inst pizzicato-strings -seq "on 60 100 wait 2 off 60 wait 0.5"`,
`-inst sitar -note 60 -secs 3`, `-inst orchestra-hit -note 60 -secs 3`.

---

#### violin, viola, cello, contrabass: what the four share

One model (`src/bass.h`, `src/bass.cc`): four strings of 64 modes in two directions, a friction law at the hair solved
every sample (sticking 0.9, slipping 0.35, hysteresis), the string's twist as one damped spring, a bridge mass rocking
on two feet, the lengths behind the bridge and a tailpiece, a plate-and-air body run as about 200 modes
(`src/bassbody.*`, `src/bodymodes.*`), and one bow player (`BowPlayer` in `src/bassinst.cc`). The four differ only by
their `BassSpec` tables (`src/bass.cc:70-135`).

- [code] (high) **A short note is plucked, whatever the music meant.** On the violin, the viola and the cello a key let
  go within 100 ms is a pizzicato, and to make that possible every key and release is acted on 100 ms late
  (`src/bassinst.cc:904-918`, `BassSpec::pizzWait`, `PJ_PIZZ_MS`; `src/instruments.cc:181-183` sends a file's notes
  100 ms early). Nothing in `src/midifile.cc` exempts a file's fast bowed notes (a search for "pizz" there finds only
  the program table). Expected: every bowed note written shorter than 100 ms in a MIDI file (fast staccato, short
  gates) comes out plucked; and live playing has 100 ms of latency on these three. `research/gm_compare.md` (41 Violin,
  43 Cello) calls it "by design".
- [code] (high) **One voice, and overlapping keys are a slur.** A solo bowed instrument is one player
  (`src/instrument.h:209`, `src/ensemble.cc:99`). A second key while one is held is a chord only if it comes within
  60 ms (`src/bassinst.cc:1001`); later it is a legato move of the same stroke and the first note stops
  (`src/bassinst.cc:1004-1040`). Expected: a file's violin or cello part written in two voices with different onsets
  collapses to one line. `research/double_bass.md` 7e records it ("Sustained double stops only for keys pressed within
  60 ms").
- [code] (medium) **Chords ignore the bow's geometry.** A chord's notes go to any free strings (`place`,
  `pickString`, `src/bassinst.cc:347-368, 847-869`), each string gets its own full bow force, and up to four strings
  are bowed and sustained at once. Two strings that are not neighbours can be bowed together. A real bow holds two
  neighbouring strings; three- and four-note chords are broken. A fifth note steals a string
  (`src/bassinst.cc:363-366`).
- [code] (high) **Pitch bend and vibrato do nothing on an open string or a harmonic** (`src/bassinst.cc:1203`:
  the bend is applied only when `key_[s] > open_[s] && !harm_[s]`). The string chooser prefers low positions and
  charges an open string only 0.8 (`src/bassinst.cc:355-356`), so the open notes (and each instrument's lowest note,
  which has no other place) are common. Expected: a file's pitch-bend slide into or out of such a note is not played.
- [code] (medium) **The bow is a point, a speed and a force.** The hair's width only filters each mode's shape (a sinc,
  `src/bass.cc:338-355`); friction is one fixed curve of slipping speed (`src/bass.cc:32`); the twist is one spring at
  4 x the string's frequency (`src/bass.cc:362-366`); the bow has no weight along its length, no give in the hair, no
  stick resonances, no bounce. `Violin.md` steps 3 to 6 list these as proposals, none built. No spiccato, sautillé or
  col legno exists (`research/double_bass.md` 7e: "spiccato is only a short stroke"); every new stroke simply turns
  the bow (`src/bassinst.cc:1047`).
- [code] (medium) **A solo instrument's tremolo and mute cannot be asked for from a file's controllers.** Tremolo is
  the flutter control (`src/bassinst.cc:1130-1137`, 13 strokes a second, fixed); in `-play` the mod wheel is routed
  only to a list of other instruments (`src/midifile.cc:7579-7586`). Only GM 45 gives a tremolo. The mute comes only
  from the director's cue (`src/bassinst.h:203`).
- [code] (medium) **The bow's reach is a fixed band limit, not physics.** `BassSpec::bowWmax` leaves the modes above
  about 3.8 kHz (0.5 rad a sample) undriven on the contrabass and the cello (default 0.5, `src/bass.h:104`); the
  violin's 0.9 falls back to 0.5 for fundamentals of 400 to 800 Hz and above "driven further it plays flat"
  (`src/bass.cc:344-350`). `research/double_bass.md` 7e: with all 64 modes "a heavy bow froze the short strings".
  `Viola.md` finding 3 names it a stand-in. Only the viola has the two fixes (two steps a sample, reach growing with
  bow force).
- [note][code] (medium) **Louder is not brighter on three of the four.** `bowBright` is 0 for contrabass, cello and
  violin (`src/bass.cc:70-135`; only `kViolaSpec` sets it, line 120). `Violin.md` section 1, measured: violin A4 from
  velocity 40 to 110, centroid 1953 to 1522 Hz. `research/gm_compare.md`: contrabass -1.2 ERB, cello -0.6 ERB with
  velocity. Even the viola's centroid "still falls a little from p to ff (1565 to 1269 Hz)" (`Viola.md`, Fixed 1).
- [note] (medium) **The string is too heavy for the bow, so forces are not real ones.** `Viola.md` finding 4 (an
  estimate): the string's one-sample response is 0.3 to 0.6 of a real string's wave admittance; the force limits in
  `Bass::bowForce` were measured on the model. `research/double_bass.md` 7e: the open E at 40 cm/s holds only from
  14 N, "a real bow gives perhaps 5 to 10 N". The force is capped at 20 N (`src/bass.cc:397`). Still open in
  `Viola.md` ("Still open: findings 4 ...").
- [code] (medium) **Each note's level is corrected by a table, twice.** (1) The bow-evening table
  (`tools/bowlevels.py`, `src/*bowlevels_data.h`, used at `src/bassinst.cc:1157-1163`: 70 % of each note's deviation,
  at most 6 dB, as bow speed). The raw deviations it holds reach -14.6 dB (contrabass), -14.8 dB (violin), +11.0 and
  -11.5 dB (viola), +9.4 and -8.4 dB (cello), so the uncorrected model is uneven by more than the 6 dB the player may
  make up. (2) A per-key gain shaped on four SoundFonts (`src/gmkeys_data.h:50-53`, applied in
  `src/instruments.cc:152-175`; `PJ_NOGMKEYS`).
- [inferred] (medium) **The bow-evening tables are probably stale.** Their files date from 2026-11-14 (contrabass),
  11-18 (cello), 11-19 (viola, violin) (`git log`: last touched 11-14 to 11-20). Since then the bodies became modes
  (11-20) and the per-overtone draws of every string changed when the hash was replaced by `Rng` on 2026-11-29
  (`git log -S` on `src/bass.cc`; the comment at `src/bass.cc:273-275` says "The draw is the instrument"). Not
  measured by me. `research/gm_compare.md` (44 Contrabass) already suspects it: "Uneven from key to key (4.0 dB) ...
  likely a regression ... `tools/bowlevels.py` probably needs a re-run".
- [code] (medium) **Fragility that depends on a random draw.** `src/bass.cc:273-275`: "one in eight [draws] lets the
  double bass's E1 lose its fundamental to its octave, or puts a bowed A5 more than 10 c off; the old hash's happened
  to be a good one, and so is this one's set 1". The instrument's soundness rests on a chosen seed.
- [code] (low) **Guards.** The fingerboard's contact force is held "to what a step can take" because on a light
  string it "would overshoot within one step and blow up" (`src/bass.cc:870-877`); the stretch is clamped at about
  +50 cents (`src/bass.cc:856`); `Bass::reset` comments record NaNs that came back through the hair's grip and the
  microphone's last sample (`src/bass.cc:435, 446`). The tests fuzz for 10 s only (`tools/test.py:955-1106`).
- [note] (medium) **The parts are coupled with a one-sample lag** (strings, bridge, body advanced in turn):
  `Viola.md` finding 8, "not guaranteed to conserve energy at high frequencies ... Not tested directly". Still open.
- [note][code] (medium) **Above about 1 kHz the body is drawn, or absent.** The plate grid is too coarse above about
  1 kHz (`Viola.md` findings 5, 6). The viola has a bank of about 100 fixed resonances that "is not computed but
  drawn ... A stand-in, not physics ... the bridge does not feel them" (`src/bodybank.h:11-19`). The solo violin, the
  cello and the contrabass have none (`bankGain` 0); a violin gets one only as a section's seat
  (`src/bass.cc:219-228`). `ResonanceBody.md` section 3 lists both.
- [note] (medium) **Radiation is a mix of four microphones**, the close ones (the top by the bridge, the f-hole, the
  pickup) sent out alike in all directions; the directional moments hold only to about 700 Hz (`Viola.md` finding 9,
  `MANUAL.md` "Where each resonance sends its sound": "Limits"). Still open.
- [code] (low) **64 modes a string**: the contrabass's E string has no partial above 64 x 41.2 Hz = 2.6 kHz, the
  cello's C string none above 4.2 kHz (`Bass::kModes`, `src/bass.h:130`; the viola's C "ends at 8.4 kHz",
  `research/viola.md` third pass).
- [code] (low) **Borrowed velocity curve.** The cello's gain-by-velocity row is "the contrabass's curve until
  tools/velcurve.py measures the cello's", the viola's "(the cello's)", the violin's "(the viola's)"
  (`src/velgain_data.h:25-35`): four identical rows.
- [code] (low) The test tolerances: bowed notes within 10 cents and clarity 0.7, eight sampled keys an instrument, not
  the compass (`tools/test.py:960-1090`).
- [note] (medium) **Never compared with a recording or judged by ear as a whole**: cello "no comparison with a
  recording" (`research/cello.md` section 10), contrabass "Not compared with a recording of a bowed bass yet"
  (`research/double_bass.md` 7e), viola's five fixes "Measured, not judged by ear" and "none of it heard or compared
  with a recording" (`Viola.md`). The viola's body was fitted to recordings and single faults were reported by the
  owner (the 4.93 kHz shine, the weak C string), but I found no recorded approval of any of the four.

#### violin (GM 41)
The viola's construction at 356 mm, body fitted to 17 recorded violins; `kViolinSpec` (`src/bass.cc:129-135`).

- [note][code] (high) **[fixed 2026-12-03: Step 1 (two steps, reach with force, bank) was built 12-02; the f-holes over three cells, the post and the bow-evening table now too; in tune -3 .. +6 c, louder brighter above 4 kHz, 3-8 kHz peaks 1 -> 10 (`Violin.md`, Done 2026-12-03)]** **The viola's three fixes never reached it.** `kViolinSpec` ends at `bowWmax` 0.9, so
  `oversample` is 1, `bowBright` 0 and `bankGain` 0 (`src/bass.cc:135`, defaults at `src/bass.h:104-123`).
  `Violin.md` section 1, measured: G3 -4, D4 -4, A4 -6, E5 -7, E6 +2 cents (the flat lean laid to the one-step
  stepping); darker as it gets louder; smooth between 1 and 10 kHz where real violins are dense with peaks.
- [code] (high) **[fixed 2026-12-03: at two steps a sample the reach no longer falls back (0.5 rad a step = 7.6 kHz); C6's share above 8 kHz at f -50 -> -23 dB]** **The top of the compass is dull by construction.** At one step a sample the bow's reach falls back
  to 0.5 rad (3.8 kHz) for fundamentals from 800 Hz (`src/bass.cc:350`): from about G5 up the bow drives two or
  three partials. Expected, not measured by me; the same mechanism is measured on the viola's A5 in `Viola.md`
  finding 3.
- [note] (medium) **[post fixed 2026-12-03: 0.65 of a node, 14.5 mm, the viola's place at the violin's size; on the violin it changes the strings' balance little (open A -3.4 -> -4.4 dB, keys' spread 4.4 -> 3.9 dB); B1- (now 370 Hz) and the wood damping still open, Step 8]** **Body:** B1- at 369 Hz against 430-480 Hz in the literature, its "CBR" at 354 Hz mostly air; the
  sound post 0.0135 of a node behind the treble foot (on the viola that placement made the A string 5 dB weak, and it
  was moved); wood damping falls to Q 5 at 5 kHz (`Violin.md` section 1). None of it changed in the code (not checked
  beyond the spec table).
- [code][note] (medium) **String losses are a patch for the body.** The constant loss is "~4.5 x" the cello's, "for
  what the bridge passes into a real violin's body between its modes (the model's takes little there)"
  (`src/bass.cc:52-58`); stiffness B 3 to 10 times below measured violin strings (`Violin.md`).
- [note] (medium) **[fixed 2026-12-03: no longer so: through `-play`, 14 keys at v64 / v96, +0.9 / +1.1 dB an octave before the fixes, 0.0 / +0.3 after; the bow-evening table measured again]** `research/gm_compare.md` 41: loses 5.2 dB an octave toward the top ("about 17 dB from G3 to A#6 ...
  probable fault ... check the violin's bow-evening table"); measured 2026-11-20, not rechecked.
- [note] (high, as a status) **[fixed 2026-12-03: `Violin.md` says what is built (Steps 1, 2, the bow's place, the rest of the viola's fixes) and what is open]** `Violin.md` (2026-12-02) is a proposal: "nothing here is built".

#### viola (GM 42)
The most developed of the four (`kViolaSpec`, `src/bass.cc:110-120`).

- [note] (medium) Still open after the review (`Viola.md`, "Still open"): findings 4, 8, 9, 10 (borrowed constants:
  the cello's string losses and velocity curve, the double bass's string angles and fingerboard spring, stretch
  stiffness assumed 100 x the tension), and "the brightness from f to ff (needs three steps a sample or a different
  limit)".
- [note] (medium) The post stands 17 mm behind the treble foot, "further than a real viola's 9 to 12 mm; my reading
  is that on a 26 mm grid a post 7 mm from the foot pins the foot almost rigidly" (`Viola.md` finding 11): the grid's
  coarseness is made up for by a place no luthier would use.
- [note] (low) `research/viola.md` (third pass): "Fixed narrow peaks at ~2960, 4120 and 4930 Hz ring at onsets ...
  Still open". The 4.93 kHz one was removed later (f-holes over three cells, `Viola.md` Fixed 4); the other two are
  not mentioned again. Not checked.
- [note] (low) Open points of the first build: slurs into D3-F#3 leave the fundamental more than 25 dB under its
  harmonics; C4-D#4 keep a weak fundamental (`research/viola.md`, "What the first build taught"). The test allows the
  fundamental 15 dB under the second harmonic on D#4-F#4 (`tools/test.py:1023-1035`).
- [inferred] (low) **[fixed 2026-12-03: Bass::pluck tapers its modes off from 19.2 kHz to nothing at 24 kHz when the strings step more than once a sample; not measured before or after]** With two string steps a sample the string modes are kept up to 0.45 x 96 kHz
  (`src/bass.cc:302`), and the body takes the two steps' mean force (`src/bass.cc:674-678`). A pizzicato has no
  taper (`Bass::pluck`, `src/bass.cc:519-523`), so on notes above about 375 Hz some string energy between 24 and
  43 kHz reaches the 48 kHz body through a two-point mean and would fold down. Expected to be small; not measured.
- [note] (low) Three documents give three figures for the main wood resonance: 370 Hz (`src/bass.cc:111` comment,
  `Resonances.md`), 365 Hz (`MANUAL.md:532`), 350 Hz after the post's move (`Viola.md` Fixed 5).

#### cello (GM 43)
The bass's construction at 0.65 x; `kCelloSpec` (`src/bass.cc:87-92`).

- [note] (medium) "Not done" in `research/cello.md` section 10: no comparison with a recording; directivity is "the
  bass's simple two-sides difference, scaled" (the moments came later, see above); "the wolf does not warble"; "the
  velocity curve is the contrabass's" (still true, `src/velgain_data.h:26`).
- [code] (medium) No oversampling, no `bowBright`, no upper bank, bow reach 3.8 kHz (defaults; see the shared list).
- [note] (medium) The bow is held to 5 to 60 cm/s because "cellists reach 90; faster the open C string became
  unsteady in the model" (`research/cello.md` section 10; `bowSpeed` 0.55 at `src/bass.cc:92`): a narrow stable range.
- [note] (medium) `research/gm_compare.md` 43: "+9...+13 dB at 400 Hz-1 kHz ... probable fault" against four
  SoundFonts (2026-11-20). A SoundFont measure, listed because the note ties it to "no comparison with a recording".
- [note][code] (low) **[fixed 2026-12-03: `research/cello.md` and the code's comment now say what the code does: the nail, a share of the sounding length]** Disagreement: `research/cello.md` section 10 says the pizzicato pulls "0.8 to 6 mm; from
  velocity 105 the nail"; the code plucks with the nail at every velocity (`PJ_PIZZ_FLESH` 0,
  `src/bassinst.cc:935, 959`) by a share of the sounding length. `research/viola.md` 6.4 records the nail as "this
  project's choice".
- [code] (low) The stage floor under the endpin is one resonance at 72 Hz, Q 2.5, "calibrated to lift the
  fundamentals of C2 .. E2 by about 5 dB" (`src/bass.cc:92`, `research/cello.md` section 10: "No loss at 130 .. 180 Hz
  is modelled").

#### contrabass (GM 44)
The plucked jazz bass's instrument under the bow (`kDoubleBassSpec`, `src/bass.cc:70-75`).

- [code] (medium) **It is the jazz bass's gut-strung instrument.** The strings are `kGut`, "first guesses, to be
  fitted to recordings" (`src/bass.cc:20-25`); the orchestral part gets no strings of its own.
- [code] (medium) **[partly fixed 2026-12-03: in the pizzicato section it plucks, the jazz pull; a solo short key is still bowed]** **No pizzicato, no vibrato of its own, no floor.** `pizzWait` 0, `vibNat` 0, `floorGain` 0
  (`src/bass.cc:75`); `research/cello.md` section 10: the floor is "nothing for the bass". A short key is bowed.
- [code] (low) Notes above G4 (MIDI 67) are always harmonics (`top` 67, `src/bass.cc:71`), where a real bassist
  stops notes in thumb position.
- [note] (medium) `research/double_bass.md` 7e: notes differ by 15 dB before the evening table, 1.3 dB std and 4.7 dB
  at worst after it; "Random playing peaks at 1.13 (clipping at the extreme)". Not rechecked.
- [code] (low) It alone of the four does not tune its stopped notes by ear to the band (`PJ_STRING_EAR_BASS` 0,
  `src/bassinst.cc:1200-1202`).

#### strings (GM 49), slow-strings (GM 50), tremolo-strings (GM 45), pizzicato-strings (GM 46)
24 of the bowed instruments above as players (12 violins, 6 violas, 3 cellos, 3 contrabasses), each its own build and
habits, dealt the held keys by register (`src/stringsect.cc`). In `-play` all string parts of a file share one
orchestra. Everything listed for the four solo instruments applies to every seat.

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
- [code] (medium) **Polyphony by register.** Sections take keys only in their own register: violins 55-103 (at most
  4 keys), violas 48-72 (3), cellos 36-60 (3), contrabasses 28-43 (1) (`src/stringsect.cc:61-66`). Above C5 only the
  violins play, so a fifth key there is silent; keys 28-35 are three contrabasses alone and of several held there only
  the lowest sounds; keys 44-47 are three cellos alone. `research/gm_compare.md` 49: "the number of sections on a key
  changes across the register ... audible as steps", and a lone key is 8 dB over Ensemble 2 because
  `PJ_STRINGS_GAIN` (2.0) "was set on a chord" (`src/stringsect.cc:223`).
- [code] (medium) **Every bowed key is 100 ms late live**, and short keys are plucked by the violins, violas and
  cellos (the solo instruments' rule), so a fast détaché string figure with short gates turns to pizzicato in the
  bowed ensembles too (`src/stringsect.cc:35-37`).
- [code] (medium) **Level patches.** Tremolo +2.5 dB "brought up to the bowed section's level" because its bows run at
  3/4 speed; pizzicato -3 dB (`src/stringsect.cc:163, 225-228`); a part that shares the orchestra is turned up by up
  to 6 dB for the players it lost (`PJ_STRINGS_SHARE_COMP`, `src/stringsect.cc:349-369`); per-key SoundFont tables that
  reach the -10.0 dB clamp (slow-strings key 40) and -9.6 dB (pizzicato key 90) (`src/gmkeys_data.h:54-59`).
- [code] (low) The tremolo is 13 strokes a second, give or take 15 %, whatever the tempo or the dynamics
  (`src/bassinst.cc:1130-1137`); unmeasured (written) tremolo only.
- [note] (medium) `research/gm_compare.md` 49, 50, 45 (2026-11-20): 4 to 5 ERB brighter than four SoundFonts with a
  weak fundamental ("probable fault"), darkening with velocity (-1.5 to -2.1 ERB: the missing `bowBright` on 18 of the
  24 seats), slow-strings as bright as strings although its bows are towards the fingerboard. SoundFont measures;
  listed because the cause named is in the code.
- [note] (low) Cost: "All 24 are computed all the time in a room: about real time on a 16-core machine"
  (`MANUAL.md:594-595`); idle players now rest (`src/bass.cc:660-672`). Not measured.
- [code] (low) Sample rate written in: `48000.0` at `src/stringsect.cc:397, 539, 588`.
- [note] (medium) I found no record that the owner has listened to any of the four ensembles.

#### orchestra-hit (GM 56)
Each key scored for an orchestra's sections in octaves, played by the instruments themselves for as long as the key
is held (`src/orchhit.cc`).

- [code] (high) **Its strings are a stand-in from before the violin existed.** The violins are "one fiddle", the
  cello "plays the violas' notes too", one contrabass, a taiko "stands in for the bass drum", no timpani, no harp
  (`src/orchhit.cc:19-20, 65-69`). The header says the harp is "Not built yet"; the harp, the violin, the viola, the
  string sections and the brass section all exist now. The hit was not rebuilt on them.
- [inferred] (medium) **Of the fiddle's three notes only one is bowed.** The one fiddle is given the key at +24, +12
  and 0 (`src/orchhit.cc:65`), and the fiddle's player takes the bow off every other string at each new key
  (`src/modalinst.cc:1399`). Expected: the violins' octaves are a single note. The fiddle's own faults (below) come
  with it, in the range 55-93 where `-scale` printed eight notes off by an octave or a fifth.
- [note] (medium) `research/gm_compare.md` 56: "Slow for a 'hit' (attack 374 ms vs 44-103) ... FAULT for this
  program"; "thin in the bass (-11..-22 dB under 150 Hz) ... probable FAULT"; it holds as long as the key where the GM
  habit is a one-shot stab (deliberate, `PJ_HIT_LEN`).
- [code] (low) Keys outside 24-96 are clamped to the edge (`src/orchhit.cc:119`); `48000.0` written in
  (`src/orchhit.cc:216`). No test (see the ensembles).

#### harp (GM 47)
47 strings of up to 128 modes in two directions on a computed soundboard with the box's air, pedals and discs, a
finger model, and a harpist who chooses strings, pedals, rolls, glissandi, harmonics and damping (`src/harp.*`,
`src/harpinst.*`). The most complete instrument of this family; little found in the code.

- [note] (medium) **Uneven by its own board.** `MANUAL.md` (harp, "Measured"): the T1/A0 strings D3-F3 up to 14 dB
  over the middle, C1-D1 10-18 dB under it, 8-24 dB quieter from A6 up. `research/gm_compare.md` 47: "It may be
  stronger than a real harp". The per-key table then pulls it to the SoundFonts' shape and hits its clamp at both
  ends: -10.0 dB at key 52 and +10.0 dB at keys 93, 95, 96 (`src/gmkeys_data.h:56`).
  **[looked at 2026-12-04, left: played directly (`-inst harp`, dry, velocity 90, the first second, A-weighted)
  C1 -49, C2 -34, C3 -36, D3 -29, D#3 -24, E3 -24, F3 -26, G3 -30, C4 -30, E4 -38 (a hole of 8 dB), G4 -30, C5 -28,
  C6 -25, C7 -48, G7 -53 dBA: the T1/A0 strings 6-11 dB over their neighbours, not 14. The board is fitted to Le
  Carrou's measurements and a file's notes go through the key table, which takes it out; whether to smooth that
  table is the owner's question (2.1). The E4 hole (330 Hz, between the board's modes?) is not yet explained]**
- [note] (medium) Not built (`MANUAL.md:1884-1885`): pedal glissandi, xylophonic sounds, nails, bisbigliando as a
  written tremolo, disc buzz, the box's standing air waves above 250 Hz, measured directivity.
- [note] (low) The harp's own three lowest resonances (61.5, 84.5, 124.5 Hz) are left out and nothing was measured
  above 2.4 kHz, where broad resonances are drawn (`tools/harpboard.py:44-48, 156-157`); wire-string lengths and cores
  are estimates (`tools/harpboard.py:6, 12`; `research/harp.md` section 9).
- [code] (medium) **Pedals move at once and as often as needed.** `setPedal` turns the discs in the same instant and
  damps every ringing string of that letter for 0.2 s (`src/harpinst.cc:100-108`); nothing limits how many pedals
  move in a gesture or how fast a foot is. Expected: chromatic music a harp cannot play is played, each chromatic
  step stopping ringing strings. A note that finds no free string in a chord is dropped (`src/harpinst.cc:200`).
  **[fixed 2026-12-04: the feet (`PJ_HARP_FEET`, src/harpinst.cc setPedal/movePedal/choose): the left works D, C, B, the
  right E, F, G, A, one pedal at a time; a foot moves again 0.12 s after its last at the soonest (`PJ_HARP_FOOTMIN`), the
  note waiting for it at most 0.05 s (`PJ_HARP_FOOTLATE`; in a rolled chord the roll usually covers it), and a move
  within 0.25 s of the foot's last (`PJ_HARP_FOOT`) costs the spelling up to 40. The spelling with the feet in mind
  (`PJ_HARP_SPELL`): a chromatic line spelled the way it goes, a pedal going back to the key's position free of the
  "letter just sounded" cost, the "twin string" cost for the same pitch only, a held key's string not dear when it is
  the line's note before, and only strings played and still within 20 dB of a mezzo-forte pluck keep a pedal still
  (the halo's strings, 30-35 dB down, made every spelling as dear). A chromatic scale in sixteenths at 120 bpm: up 12
  -> 6 pedal moves, down 9 -> 5, one foot twice within 0.2 s 16 -> 0 (new test); a chromatic test phrase
  (listen/harp-feet-*.wav) 30 -> 22 moves, one foot within 0.25 s 8 -> 5. A note that finds no free string still
  dropped. Not heard yet]**
- [code] (medium) **Three keyboard gestures are read from any file.** A lone note at velocity 20 or less between E3
  and A6 becomes an octave harmonic (`src/harpinst.cc:197`); single notes under 60 ms apart become a glissando in
  which strings the file does not have also sound (`src/harpinst.cc:204-240`); a note let go within 0.1 s is étouffé.
  Expected: a quiet file, a fast written run or a staccato line changes character. `research/gm_compare.md` 47 saw
  the last ("Staccato 78 ms vs 311-400"). **[partly fixed 2026-12-03: two of the three read against the part. A soft note is a harmonic only at half the part's recent touch or under (once four notes are read; a file's first notes wait, live as before): a pianissimo line stays plucked (`PJ_HARP_HARMREAD`). A short key is an étouffé only where the keys round it are long (their running mean 0.3 s and over; the first three as before): a line of short keys rings on, the rests and the harmony's changes damping it (`PJ_HARP_STOPREAD`). A staccato line of eight: from its fourth note on 13-17 dB more ring 0.15 s after each. The glissando rule unchanged; `harp` passes. Not heard]**
- [code] (low) A chord of three or more is rolled up from the bass from the key's moment, 18-30 ms a string
  (`src/harpinst.cc:265-266`), and the harp has no lead (`src/instruments.cc:177-199`), so the top of a six-note
  chord lands 90-150 ms after the beat. **[looked at 2026-12-04, left: the bass on the beat is the harp's convention,
  and the top cannot come earlier without the part's lead, which lives in `src/instruments.cc` (another session's
  file). To be done there: a lead of about half the roll for the harp's rolled chords]**
- [note] (low) `research/gm_compare.md` 47: "Starts 16 c sharp ... more than 'a few cents'. Worth a check"; the test
  reads the tuning only "once a loud pluck's stretch has settled (from 0.5 s)" (`tools/test.py`, harp group).
  **[looked at 2026-12-04, left: the strongest peak near the note over 40 ms windows, dry: velocity 90 at 60 / 120 /
  250 ms C4 +4 / +2 / +1 c, C5 +17 / +14 / +5, C6 +10 / +5 / +1; velocity 127 C4 +33 / +29 / +19, C5 +60 / +35 / +35.
  This is the strings' stretch as built (eps = EA/T x the mean strain, checked against the modes' sum): a pull of
  0.5 mm x 18^v plus the finger's carry (v90 ~5 mm, v127 ~10.5 mm; Chadefaux's 4 mm mean at mezzo-forte, 7 mm at
  most; "10 mm or more for a louder note", Wood22) on gut with EA/T 47 at C5 gives ~24 c at the release and
  about half that on average, and Wood22 measured "a little over 2 %" (35 c) on nylon. So the glide is physical
  for the pull; if it is too much by ear, the top of the velocity's pull (18^v) is the place, not the stretch]**
- [note] (medium) I found no record in `research/harp.md` or `MANUAL.md` that the owner has listened to it.

#### synth-strings-1 (GM 51), synth-strings-2 (GM 52)
Two patches of the shared analog-synth engine (`src/lead.cc:257-265`): two detuned cores (12 and 20 cents), a swept
pulse in the first, a ladder filter, a slow attack, a two-tap bucket-brigade chorus. Read only as far as the patches.

- [code] (medium) **Not a string machine.** No divide-down oscillators, shared envelope or formant filters; the
  engine has a three-line "string machine's" ensemble (`src/lead.cc:1481-1503`, `P.ensemble`), but these two patches
  use the plain chorus (`p.chorus = 1`), though the comment says "the bucket-brigade ensemble (chorus)".
- [note] (low) `research/gm_compare.md` 51: attack 0.28 s is "slower than every font, so legato lines go soft";
  "Uneven from key to key (2.6 dB) ... likely an artifact" of the two cores beating in the measuring window.
- [code] (low) The tuning test allows them 10 and 8 cents, the widest of the engine (`tools/test.py:851`).
- Nothing else found; no record of listening found.

#### sitar, banjo, shamisen, koto: what the four share
One modal engine (`src/modal.h`, `src/modal.cc`): each string up to 64 modes in two directions, a scalar bridge on a
hand-entered list of at most 24 body resonances, one-sided contact patches for the buzzing bridges, and a pluck that
is a prescribed force (rise, hold, slip). Players in `src/modalinst.cc`.

- [code] (high) **[fixed 2026-12-03, see Status: 2.4 (the file's bend range read and rescaled to each instrument's unit; the sitar's meend up only, as it is played)]** **Pitch bend is the wrong size.** In `-play` the wheel is passed as -1 .. 1 (`src/midifile.cc:7598-
  7601`; no RPN bend range is read: a search for "rpn" finds nothing). The bowed strings scale it by 200 cents; here
  banjo, shamisen, koto and fiddle scale it by 100 cents, and the sitar by 500 cents and upward only
  (`src/modalinst.cc:1693, 1699`). Expected: a file's bend is half size on four of them; on the sitar a full bend is a
  fourth and a downward bend is ignored.
- [code] (medium) **The bodies are lists, the stereo is drawn.** 8 to 14 resonances an instrument with hand-set
  masses and radiation, and each mode's left-right share is an alternating made-up sign (the last braces of each
  `body({...})`, `src/modalinst.cc:527-529, 546-550, 571-575, 598-600`). Sitar: "no measurement; a high-pass like the
  tanpura's body"; koto: "Q ~30..40 (no measurement)" (`src/modalinst.cc:525, 594`; `ResonanceBody.md` section 3).
- [code] (medium) **[fixed 2026-12-03 for the banjo and the shamisen: 0.12 s after the lift (25 /s: 26 dB down) the string is open again and undamped, its motion kept through the length change (`moveString`), free to ring in sympathy and the shamisen's first to reach its sawari (`PJ_MODAL_LIFT`, 0: as before); after a stopped D3 on the shamisen's first string, the open C3 under the next note 11 dB stronger. The sitar's slow fade (the finger lying on) kept. Not heard]** **A released string stays damped and stopped.** `noteOff` damps the string at 25 /s (banjo,
  shamisen) or 2.5 /s (sitar) and the damping stays until that string is plucked again (`src/modalinst.cc:1636-1643`,
  `ModalSet::damp` at `src/modal.cc:277-281`); the string also keeps its stopped length. Expected: strings that were
  played once no longer ring in sympathy as open strings (see the shamisen).
- [code] (low) The engine's header says the obstacle is "Hertz-like, force ~ penetration^1.5" (`src/modal.h:22-24`);
  the code is "a one-sided linear spring" (`src/modal.cc:485-502`). The bridge drives the strings with last sample's
  acceleration (`src/modal.cc:371-388`): a one-sample lag, as on the bowed four.
- [code] (low) Levels are makeup gains of up to 35.8 dB (koto) (`kModalLevel`, `src/modalinst.cc:448`), on top of
  per-key SoundFont tables.
- [code] (low) Tests: three keys an instrument, the tuning read as the best harmonic fit within +-100 cents (an
  octave error cannot be seen), a fuzz peak under 8 passes (`tools/test.py:1124-1161, 1211-1226`).
- [note] (medium) `research/sitar_shamisen.md` and `research/banjo_koto.md` still open with "Status: research only
  ... Nothing here is implemented" (2026-11-14): stale, the instruments are built, and no "what was built" section
  says what of the research was left out.

#### sitar (GM 105)
- [code] (high) **[fixed 2026-12-03: Sa by the piece's key (A#2..E3, or the tonic as Pa from F to A), the tarafs on its scale (`PJ_SITAR_SA`); a G-major phrase leaves B4 ringing 25 dB, G#4 and C#5 -45 (were -13 and +9); a test in `modals`. Not heard yet]** **Tuned to C# whatever the piece.** Sa is C#3; the 13 sympathetic strings are fixed at C#4 .. F5 of
  one scale, the drones at C#2 and G#2, the chikari at C#4 and C#5 (`src/modalinst.cc:488-524`). No code retunes them
  to the file's key (no "sitar" or "taraf" in `src/midifile.cc` or the director); `research/sitar_shamisen.md` 1.5
  asked for "a 'raga' setting ... retunes the 13 taraf". Expected: in other keys the halo answers only by accident,
  and every stroke above velocity 90 strikes the two C# chikari (`src/modalinst.cc:1470-1472`).
- [code] (medium) Two playable strings (`src/modalinst.cc:1282`): at most two notes at once. Meend only upward
  within a fifth, and only from a key of velocity 45 or less over a held one (`src/modalinst.cc:1418-1428`). No da and
  ra strokes, no gamak or krintan.
- [note] (low) `research/gm_compare.md` 105: key-to-key level scatter 3.1 dB (the two-string split at F#3 and the
  tarafs ringing on some keys). No record of listening found.

#### banjo (GM 106)
- [code][note] (medium) **Missing from the research's own list** (`research/banjo_koto.md` section 10): the bridge's
  three motions (the engine has one scalar bridge), the 5 cm length behind the bridge, and "Tension modulation via
  the break angle (the 'ring')": the banjo's strings set no tension glide (`stringDef`, `src/modalinst.cc:37-53`;
  `kBanjo`, lines 533-553).
- [note] (medium) **[not reproduced 2026-12-03: every other key D3..C6, the suite's harmonic fit (`struck_cents`): sd 1.9 c, worst +6 (the shamisen sd 3.7, its top C6 +19 and open C3 +9; the koto sd 4.1, worst +8)]** `research/gm_compare.md` 106 (2026-11-20): "Pitch scatter (11.6 c vs 0.7-4.3): probable FAULT ...
  Check the stopped-string retuning (`stopString`)". Not rechecked; the test reads three keys.
- [note] (low) Not built: ghost chicks, the dropped last upbeat, rolls from held chords, bends. "Clawhammer and
  melodic lines have not been heard"; the hammer-on and pull-off forces are "calibrated ... not derived"
  (`research/banjo_koto.md` 4, 4b). (The plain picking and the stretched endings are approved and not listed.)

#### shamisen (GM 107)
- [inferred] (medium) **[fixed 2026-12-03 with the item above: once let go, the first string is open again (its sawari's contact back) and undamped]** **The buzzing first string stops answering once it has been played.** Only the open first
  string reaches the sawari (`stopString` adds the nut-end contact only when open, `src/modalinst.cc:251-253`;
  `src/modalinst.cc:557-565`), and after any key on it the string stays damped at 25 /s and at its last length
  (shared list). `research/sitar_shamisen.md` 2.5: "The 1st string should stay undamped and resonate (with its
  buzz)". Only key 48 itself buzzes; keys 49-52 play the first string stopped.
- [code] (medium) No slide (suri), up-stroke (sukui), left-hand pluck (hajiki) or tuning switch; the bachi's knock on
  the skin is a fixed share of every stroke (`src/modalinst.cc:1469`). All asked for in `research/sitar_shamisen.md`
  2.5.
- [note] (low) `research/gm_compare.md` 107: "+13..+15 dB below 150 Hz ... the boom may be too heavy"; 4.4 dB loud.
  Skin tension, higher skin modes, bachi mass are guesses (`research/sitar_shamisen.md` section 5). No record of
  listening found.

#### koto (GM 108)
Has a plan for the piece (the ji placed and moved, the fingers), a tuner, tuning by ear, presses with damping
(`src/kotoplan.*`, `ModalPlayer::kotoNote`). Several parts were set by the owner's ear (recorded in
`research/koto_expressive.md`, 2026-11-26 and 11-27) and are not listed.

- [note] (medium) Not built (`research/koto_expressive.md`, status and section 6): the left hand's inflections read
  from the music (ato-oshi, oshi-hanashi, yuri, hiki-iro, tsuki-iro), the tsume's click, scrapes and sweeps. The mod
  wheel does not reach it in `-play`.
- [code] (low) A key no string can reach moves the nearest ji at once and silently under the pluck
  (`src/modalinst.cc:1126-1131`); a released string rings on, a pressed string stays pressed.
- [note] (low) `research/gm_compare.md` 108 (2026-11-20, before the later koto work): "Darker and duller attack ...
  probable FAULT ... The pluck (`rise 0.002`) seems too soft". The rise is still 2 ms (`src/modalinst.cc:912-915`).

#### fiddle (GM 111)
An older, separate model: a published bowed-string waveguide (two delay lines and a friction table, the code's
comment names the toolkit it comes from) pushing nine body modes (`src/modalinst.h:71-87`,
`src/modalinst.cc:278-327, 604-627`). It also plays the violins in the orchestra hit.

- [run] (high) **[fixed by 2026-12-03 (the fiddle on the violin's model): no note an octave or a fifth off; seven of the scale 11-20 c (G#3 +11, A3 +14, Bb3 +20, F4 +18, C#5 -12, C#6 -18, B6 +12), open; 2026-12-03: Bb3, F4, C#5, C#6 were the ring tuning's thirds, now +8, +4, +1, -3; G#3 +10, A3 +11, B6 +10 left: the violin's too (A3 +7 held still, no vibrato or tremor), stopped notes near the nut 3-7 c sharp on the G and D strings while the open strings are exact, the finger's stop in `bass.cc` (another session's at the time)]** **Wrong notes across the compass.** `-inst fiddle -scale` printed E4 658.4 Hz (+1198 cents), D5
  +1198, D#5 +1196, C6 +1196, C#6 +696, E6 +696, F6 +1191, B6 +699; the other notes -1 to -9 cents, flatter the
  higher. `-inst fiddle -note 88 -secs 2` alone printed "E6 target 1318.5 Hz: played 1971.4 Hz (+696 cents) clarity
  0.98". `Violin.md` records only E6. The test reads keys 60, 69, 81 and fits within +-100 cents
  (`tools/test.py:1130-1131, 1135-1161`), so it sees none of this. Whether the octave readings are the string's or the
  pitch reader's on a weak fundamental I cannot tell.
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
- [note] (high, as a status) `research/kalimba_fiddle.md` B6 proposed building it on the bowed family's string;
  `Violin.md` step 2 repeats it: "That was never done."

#### Across the family
- [code] No home-made random generator found in `src/bass.cc`, `bassinst.cc`, `bassbody.cc`, `bodymodes.cc`,
  `bodybank.h`, `stringsect.cc`, `orchhit.cc`, `harp.cc`, `harpinst.cc`, `modal.cc`, `modalinst.cc`, `banjoplan.cc`,
  `kotoplan.cc` (searched for the usual constants, `rand()`, shifts and hashes; the draws go through `Rng`).
- [code] Per-key level tables fitted to four SoundFonts are on by default for every instrument here
  (`src/gmkeys_data.h:50-61, 65, 119` and the ethnic rows; `src/instruments.cc:152-175`). They hide the models' own
  unevenness from the ear and from any level measurement not made with `PJ_NOGMKEYS`.
- [code] In `-play` the mod wheel reaches none of these instruments and the bend range is fixed (no RPN):
  `src/midifile.cc:7579-7601`.
- [code] 48 kHz is assumed in several places (`src/stringsect.cc`, `src/orchhit.cc`, the fiddle).
- [note] Most `research/gm_compare.md` figures quoted here are of 2026-11-20 against SoundFonts; the owner's ear
  outranks them. I quote them only where the note names a cause in the code that I found still there.
- [note] Listening verdicts by the owner that I found recorded: the viola's single faults (reported, then mended),
  several koto choices, the banjo's time. For the violin, cello, contrabass, the four ensembles, the orchestra hit,
  the harp, the sitar, the shamisen, the fiddle and the synth strings I found none in the notes I read.

#### Not looked at
- `src/bassbody.cc`, `src/bodymodes.cc`, the `*body_data.h` tables and `tools/bassbody.py` beyond their comments.
- `src/harp.cc` beyond a search for guards, and `src/harpboard_data.h`; most of `research/harp.md`.
- `src/kotoplan.cc`, `src/banjoplan.cc` (headers only); `src/lead.cc` beyond the two patches and the chorus.
- `Vibrato.md`, `VibratoWheel.md`, `research/playing_techniques.md`, `research/bass_section.md` (electric basses),
  `Resonances.md` beyond its table, `IDEAS.md`, `PLAN.md`, `REQUIREMENTS.md` beyond a search (nothing on this family).
- The plucked `double-bass` player (`BassPlayer`), the kalimba, the slur tables (`src/slurs.h`), the volume lines and
  the director's cues as they reach the bow.
- No audio was rendered: every "expected" above is from the code alone.

## 10. Brass and voices

### 10.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| trumpet | F#3..A5 | +9 (C4) | 21 | 16/16/10 | 1.36/1.32/1.02 | 22 | -4 | 0.32 | 0.37 |
| trombone | C2..D#5 | +10 (F#3) | 48 | 9/11/10 | 1.01/1.08/1.11 | 28 | -5 | 1.34 | 1.57 |
| tuba | F#1..D#4 | +7 (C4) | 19 | 9/16/16 | 0.99/1.01/1.02 | 38 | -4 | 0.68 | 0.79 |
| muted-trumpet | F#3..A5 | +23 (C4) | 11 | 17/17/12 | 1.28/1.28/1.11 | 18 | -2 | 1.00 | 1.00 |
| horn | F#2..D#5 | -7 (A4) | 19 | 10/8/15 | 1.26/1.26/1.05 | 48 | -22 | 0.47 | 0.50 |
| brass-section | F#1..A4 | +6 (F#3) | 28 | 20/39/30 | 1.66/2.73/0.85 | 23 | -10 | 0.34 | 0.75 |
| synth-brass-1 | C2..D#6 | -3 (A3) | 16 | 31/29/30 | 1.89/2.26/1.60 | 0 | -2 | 0.45 | 0.46 |
| synth-brass-2 | C2..D#6 | -0 (F#2) | 21 | 30/30/31 | 1.32/1.25/1.22 | 2 | -3 | 0.43 | 0.43 |
| choir | A1..C6 | -3 (C6) | 11 | 28/24/23 | 2.01/1.24/1.47 | 42 | -5 | 0.59 | 0.74 |
| voice-oohs | A1..C6 | -6 (C6) | 24 | 22/18/15 | 1.41/1.76/1.11 | 52 | -6 | 0.56 | 0.70 |
| synth-voice | F#2..C6 | +1 (C3) | 7 | 36/35/38 | 0.94/0.72/1.48 | -1 | -2 | 1.09 | 1.09 |
| voice-lead | F#5..D#6 |  | 4 | 1/5/-2 | 1.18/1.45/0.68 | -71 | -0 | 0.31 | 0.96 |
| choir-pad | A1..C6 | +18 (A3) | 12 | 25/17/21 | 1.89/1.10/1.44 | 99 | -17 | 0.43 | 0.52 |
| lead-voice | C2..C7 | +1 (C3) | 12 | 25/31/26 | 1.56/1.31/1.23 | 2 | -2 | 0.51 | 0.62 |
| pad-choir | F#2..C6 | +7 (F#4) | 10 | 27/30/28 | 1.08/1.06/1.41 | 60 | -21 | 0.30 | 0.40 |

- **trumpet**: steps between neighbours: A3 to C4 +10 dB. **[2026-12-03, found beside it: in `-play` and `-seq` the trumpet played +5..+10 c from v80 to v110 (in tune at v64), the trombone +3..+6, the tuba's F2 +6..+13. The calibration's walk centres the lips in tune at every tenth of the dynamics (the trumpet's F#4: x1.039 at 0.6, 1.046 at 0.7, 1.075, 1.13, 1.139 at 1.0) but kept only the last, and the player went from mezzo-forte to it on a straight line, too high between (1.072 at 0.7). **[partly, a trial, off by default]** The walk's lips are kept (Calibration::curve) and can be followed (Performer::coverAt, `PJ_BRASS_LIPCURVE=1`; default 0 as before): trumpet C4..E5, trombone C3..D4 and tuba C2..D3 within +-2 c from v40 to v110 but for the trumpet's C4 at v110 +9; at v127, past the walk's last step, -5..-7 c on the trumpet (as before) and -7 on the trombone's Bb3. The horn's own: unchanged (its D4 +16 c at every velocity, -6 c on F3 from v80: open; its C#4 and D4 learn +21 and +19 c with the lips at rest, x1.00, on the 8th partial (valves oxx, xxo), the dynamics 0.50 only: the centring finds no slot in tune there). **Fixed by fingering**: written G#4 on valve 1 at the 7th partial (`xoo`, 7) and A4 on valve 3 alone (`oox`, 8), a player's remedies for sharp combinations: learned 0 and +5 c, soft to loud (dynamics 0.00..1.00 and 0.00..0.50); detached in `-play` -3..+1 and +4..+5 c (before +18 and +16); slurs to and from them within +-6 c, but C#4 -> D4 wobbles 9 c and D4 from E4 in a phrase +15 c.) With it on, the brass tests add failures the line does not have: the horn's held F#4 and A4 at 0.9 waver 21 and 29 c, the trombone's repeats spread 1.3 dB (0.1), the pop section's balance +3.2 dB (4-9 wanted) and a key -0.8 dB against a trumpet (1-3), the tuba's and the muted trumpet's level jumps a little larger; the section's tuning passes with it and fails without. Next: the curve on the trumpet, trombone and tuba only, the levels refitted. The A3-C4 level step: open. Not heard]**
- **trombone** **[2026-12-03: F#3 +8 c; C2, D2, D#2 sound, dry -53.6/-51.5/-50.4 dB against C3's -40.2: the low end's weakness, open in 10.1; C1-F#1 are under its compass (C2)]**: off by 10 c or more: F#3 +10; steps between neighbours: C2 to D#2 +8 dB, C3 to D#3 +8 dB; 25 dB or more under the median (silent or nearly): C1, D#1, F#1, C2, D#2, F#2.
- **tuba**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **muted-trumpet**: off by 10 c or more: F#3 +14, A3 +19, C4 +23, F#4 +23. **[looked at 2026-12-03: now F#3 +12, A3 +16, C4 +16, F#4 +14, Bb4..G5 +3..+6 (the open trumpet +5..+9 throughout: the brass's tuning is the owner's open item). The mute's own share, low notes 7-11 c sharp, high ones 1-5 flat, is its chamber's (physical); a 3.5 mm tuning-slide pull moved only A3 (to +3): the calibration's lips set the pitch, and these sit at their limit. Left]**
- **horn** **[2026-12-03: the 609 dB offset was the blow-up, fixed (Status)]**: starts late: median 48 ms; start uneven over the keys: 29 to 93 ms (latest D#4); a 60 ms note is 22 dB under a 1 s note; eight strokes in a second differ by 11 dB; a standing offset of 609 dB re full scale in the room.
- **brass-section**: steps between neighbours: C2 to D#2 -6 dB, F#3 to A3 +7 dB; start uneven over the keys: -27 to 42 ms (latest C1).
- **synth-brass-1** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -76 dB alone; sounds before its first note at -81 dB in the room.
- **synth-brass-2** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -77 dB alone; sounds before its first note at -81 dB in the room.
- **choir**: steps between neighbours: C2 to D#2 +6 dB, A5 to C6 -11 dB; starts late: median 42 ms; start uneven over the keys: 13 to 84 ms (latest D#2); eight strokes in a second differ by 9 dB.
- **voice-oohs**: steps between neighbours: C2 to D#2 +6 dB, A3 to C4 -8 dB, F#4 to A4 +10 dB, C5 to D#5 +7 dB, A5 to C6 -8 dB; starts late: median 52 ms; start uneven over the keys: 19 to 91 ms (latest F#5); eight strokes in a second differ by 9 dB.
- **synth-voice** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -68 dB alone; sounds before its first note at -76 dB in the room.
- **voice-lead** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: velocity moves the level by under 10 dB (1, 5, -2); start uneven over the keys: -88 to -7 ms (latest F#4); eight strokes in a second differ by 12 dB; sounds before its first note at -41 dB alone; sounds before its first note at -45 dB in the room.
- **choir-pad** **[2026-12-03: held 4 s, D#3 .. F#5 +4..+6 c (vibrato 7-16 c), none over 10; the 2.5 s reading caught the vibrato, as the choir's did]**: off by 10 c or more: D#3 +15, F#3 +13, A3 +18, C4 +10, D#5 -15, F#5 -14; steps between neighbours: A5 to C6 -9 dB; starts late: median 99 ms; start uneven over the keys: -21 to 319 ms (latest D#5); a 60 ms note is 17 dB under a 1 s note; eight strokes in a second differ by 20 dB.
- **lead-voice** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: eight strokes in a second differ by 8 dB; sounds before its first note at -71 dB alone; sounds before its first note at -80 dB in the room.
- **pad-choir**: starts late: median 60 ms; start uneven over the keys: 30 to 94 ms (latest D#7); a 60 ms note is 21 dB under a 1 s note.

**Reading the table.** Open by the meter: the horn's blow-up in the room (2.6) and its 60 ms note 22 dB down, start 48 ms; the trombone rises about 36 dB from C2 to C4 (span 48 dB); muted trumpet 14 to 23 c sharp from F#3 to F#4; velocity ranges of 8 to 16 dB on all brass; tuba without change of colour with velocity; voice lead sounds at -41 dB before its first note; choir pad's start to 319 ms.

### 10.2 Read in the sources and the notes

Read on 2026-12-02 from the working tree of /home/jyrki/pajupilli. Paths are relative to it.
Marks: **[code]** read in the source, **[note]** stated in a note or document, **[run]** from a
command (mine, or the measuring process's `test.log` in the scratchpad, said each time),
**[inferred]** my conclusion from those. After the mark: how sure I am that it is real and matters.

Commands I ran (the ready binary copy, no `-o`): `-inst X -cal` for horn, trumpet, muted-trumpet,
trombone and tuba (each answered from the calibration's cache in 0.02 s), `-inst tuba -note 33 -secs 2`,
`-inst horn -note 43 -secs 2`, `-inst trumpet -note 86 -secs 2`.

Which program plays what (`src/midifile.cc:344-354`, `forProgram` at 386): GM 53 `choir`, 54
`voice-oohs`, 55 `synth-voice`, 57 `trumpet`, 58 `trombone`, 59 `tuba`, 60 `muted-trumpet`, 61 `horn`,
62 `brass-section`, 63 and 64 `synth-brass-1` and `-2`, 86 `voice-lead`, 92 `choir-pad`. `lead-voice` and
`pad-choir` are second in their rows, so no program reaches them any more.

#### trumpet (GM 57)

A B-flat trumpet as a bore waveguide from a published measured bore (`src/brass.cc:147-186`): two-mode
lips on a lumped cup, three valve loops as bores of their own, a bell radiation branch, the wave's
steepening as a side chain, played by `HornPlayer` (`src/hornplayer.cc`) with a per-note calibration.

- [run] (medium) **[found 2026-12-04, open]** E3 and F3 (52, 53) span 7-8 dB from velocity 16 to 127 under the ff form (G3 17, G4 19), and 1-2 dB plain (the key's gain makes up the rest): their lips never shut from velocity 90 up (0 % of the cycle; G3 25 %), the breath holds them 0.85 mm open on average (2.6 kPa), the flow is never cut and the level stalls (-46 dB at 127 against G3's -35). A probe in `Horn::sample` (removed) read it. Tried: the lips pressed twice as hard when loud (`PJ_LIPDYNH=2`: the rest gap 0.32 -> 0.18 mm, still never shut), the lips' mass knee raised for the trumpet (190 -> 230/280 Hz: no change); twice the lip mass on every note (`PJ_LIPMU=2`) shuts E3 27 % and lifts it 6.5 dB at 127 but dulls the rest (D5 at 127 2177 -> 1449 Hz). **[tried 2026-12-04, no gain: twice the mass only where the lips run under 180 Hz (`PJ_TP_FF=1`) lifts E3 at every velocity (v64 +5.2, v127 +6.5 dB), so its span grows only 5.2 -> 6.5 dB and its centroid at 127 stays 588 Hz; G3's lips dip under 180 Hz too, and it lost 3.5 dB and its brightness at 127 (959 -> 590 Hz). x3: E3's span 10 dB, G3 the same loss. The lips' frequency cannot tell the notes apart; a per-note mass would need the calibration to know it. Reverted]** As the trombone's C2 and E2: slack lips blown open.
- **[fixed as a candidate 2026-12-04, `PJ_TP_FF=1`, off until heard: the lips meet when loud (below), the key reaches ff (`PJ_VELDYN` 0.5), the lips follow the calibration's curve. Dry, one note 2.5 s: the 4 kHz octave band at velocity 127 under the loudest band C4 10, F4 8, C5 5 dB (before 18, 10, 17; FluidR3's section sample 4-9); against the 1 kHz band from velocity 64 to 112 +10.4, +13.4, +9.7 dB (before +3.9, +3.4, -0.1); Bb4's centroid at 127 1807 Hz (1354). Harmonics 8 and 10 reach half their level 11-22 ms after the start at ff, not before the fundamental. Listening pair `listen_trumpet_ff`]** [note] (high) Its loud tone is short of brightness and the cause is recorded as not settled.
  `research/brass_section.md` 14: "The trumpet alone hardly brightens below velocity 127", and against a
  reference SoundFont at mezzo-forte "ours is much darker above 2 kHz"; its section 12: what the
  trumpet lacks at ff (4 kHz band -13 dB against -4 to -9 dB) "is not settled. It may be the nonlinear
  propagation's strength, the close-mic recording of the sample, or both". `Trombone.md` (the table of
  what was changed): "The steepening term adds almost nothing at these pressures ... whether `PJ_BRASSY`
  is doing enough at ff is a separate question". These are measurements against SoundFonts and
  Fletcher & Tarnopolsky's spectra; I found no listening verdict of the owner on the trumpet's tone.
- [code] (high) The steepening ("brassiness") is not in the bore. `Horn::brassy` (`src/horn.cc:328`) warps
  the outgoing wave read at one cell and only the difference is added to the radiated sound
  (`src/horn.cc:484-503`), through two fixed low-pass poles at 2.5 and 8 kHz (`src/horn.cc:132-133`).
  Nothing goes back into the bore, so the lips play against the linear bore at every dynamic
  (`Trombone.md` finding 7 says the same and is "not done"). This is the design the research chose
  (`research/horns.md` 6.2, "outside the feedback loop"), with its own recorded cost: "the attack
  transient effect is lost" (`research/horns.md` 9.4 item 6).
- [note] (high) **[fixed as a candidate 2026-12-04, `PJ_TP_FF=1`, off until heard: the loud branch is flat because the lips, swung wide, never meet; with them meeting past mezzo-forte (`PJ_LIPCONTACT_LOUD` 3 on the trumpet, damping 0.7, as the square of the dynamics past 0.5, faded out from 500 to 800 Hz: with it at C6 the note fell -36 c) the calibration's loudest dynamics rise on E3..A3 and Bb4..D5 (0.65-0.85 -> 0.75-1.0; the walk's lips to x1.35, its soft and loud slots on a 25-step grid) and nothing loses. Alone, dry, velocity 127: G3 -7 c (+2, the old cap), Bb3 +0 (was -12), C#4 +1 (-7), E4 -1 (-6), G4 -2 (-5), Bb4 -3 (-4), C#5 -5 (+4, the old cap), E5 +0 (+5), up to C#6 within 2; velocity 100 within 3 c (+5..+9, the old line from mezzo-forte). E3 and F3 stay capped at 0.75: at 0.9 no lip setting holds them in tune (-25 c, then +35 on the next 1 %). `brass_stability` with it on: steps 5.7 -> 2.4 dB, jumps 8.2 -> 4.1, narrow ranges 7 -> 0, soft over loud 2 -> 0, repeats' spread 8.7 -> 0.2 dB; but 'off the median' 1 -> 2 (E3 4.8, F3 6.5 dB against a median now 12.6: they widened from 3.3 and 3.8, the rest more). The muted trumpet and the section's seats untouched]** **[cause found 2026-12-03, not fixed: a step, not a slope. F4 alone, dry (`-note 65 -dyn`, `PJ_VELDYN=0`): dynamics 0.5 +0, 0.7 +4, 0.75 +2, then 0.8 -10, 0.85 -10, 0.9 -12, 1.0 -14 c, the ear on; off, 0.85 -14. From 0.75 to 0.8 the note goes onto a louder, brighter branch of its slot (the centroid 760 -> 1030 Hz at keys 100 -> 115, +5 dB), and there the run of lip settings that hold ends before the pitch: `centreLips` already aims in tune inside a run, 2 % in from its ends, and the walk (`calibrateLipNote`) takes a step's lips within 15 c. The loud lips' pressing (`PJ_LIPDYNH`) moves the step, not the flatness: x0.5 or x0.7, the keys 115 in tune (+3.5, +1.2 c) and 127 still -9 c. Wanted: a loud branch in tune, from the lips' model (the outward and inward modes' share at ff, `PJ_LIP2_DYN`) or the bore's; not a wider ear (the horn's ran away at 2 %)]** A loud trumpet is flat, and the check that shows it fails on purpose. `tools/test.py:6729-6736`:
  "A loud trumpet is flat: alone, F4 at velocity 64 +0, 100 +4, 127 -10 c, Bb3 at 115 -17 c"; the ear's
  reach (0.8 % of the lips' tension, `src/hornplayer.cc:450-455`) "brings back about half". Open in
  `TODO.md:94` ("the trumpet's ff tuning") and `Brass-Storming.md` item 45.
- **[partly fixed 2026-12-03: lips together when soft, `PJ_HORNSOFTLIPS` 1: 10 of 31 notes hold down to 0.25 (5), 21 only from 0.35 up (26); with 2, 16 held down to 0.15, but the soft notes came out brighter than mezzo-forte]** **[further 2026-12-04 in `PJ_TP_FF=1`: the calibration's walk on 25 steps of the lips (`PJ_CALWALKSTEPS`; 9 before) finds soft slots whose zero crossing lay inside one coarse step of 40 c (F#4 at 0.3: -26 then +14 c): 16 of 34 notes hold down to 0.25 (10), followed in play by the lip curve within -12..+7 c at 0.1-0.4 (E4, F4, G4, B4, D#5, G5). D#4 still -30 c under 0.3. The tongued intervals (`tools/slurs.py -quick verify-tongued`) cost 259 against 244, cracks 32 against 29, the soft ones at 0.3 speaking slowly (D#5 239-265 ms): the start table was practised on the old calibration]** [run] (high) Most notes cannot be played softly by the breath. `-inst trumpet -cal` printed a
  "softest dynamics" above 0.25 for 26 of the 31 notes: 0.35 for ten (E3 to A#3 but G#3, C5 to D5, G#5), 0.45 for
  fourteen (B3 to G4, D#5 to G5), 0.50 for A5 and A#5. A softer key is clamped to that
  floor (`src/hornplayer.cc:119-131`) and the rest of its softness is a gain. The horn's remedy (the lips
  brought together, `PJ_HORNSOFTLIPS`) is off for it: "The other brass: not tried yet (0)"
  (`src/hornplayer.cc:44-53`).
- **[partly fixed 2026-12-04 in `PJ_TP_FF=1`: half the dynamics follow the key (0.5, was 0.35), the model alone spans 15 dB from velocity 8 to 127 (8), its row `trumpet+ff` -24.3 dB at 8 (the old -32.7), the part's level kept HEAD's within 0.7 dB at 24..127 (a -5.0 dB trim). Off until heard]** [inferred] (medium) Velocity is mostly a gain, not the instrument. The trumpet's row in
  `src/velgain_data.h:110` runs from -33.3 dB at velocity 8 to -1.3 dB at 127, a span of 32.0 dB of the
  40.0 dB that the General MIDI curve covers there, so the instrument itself changes by about 8 dB over
  all velocities. Only 0.35 of the dynamics follow the key (`PJ_VELDYN`, `src/hornplayer.cc:19`). Expected:
  a hard key is louder much more than it is brighter.
- [code] (medium) Its level across the compass is corrected by a table that stands at its limits. **[2026-12-04: with the ff forms on, their own key rows fitted by `gmcompare keys`' rule (two passes) left the shape where the plain rows do (rms trumpet 3.2 -> 3.3, trombone 4.7 -> 4.5, tuba 4.4 -> 4.4, horn 2.7 -> 2.7 dB): the ends sit on +-10 and what remains is scatter. Not kept]**
  `src/gmkeys_data.h:66`: +10.0 dB (the table's ceiling) on keys 53 to 55 and -10.0 dB (its floor) on keys
  75 to 82. `velocityGainDb` then caps the sum with the velocity gain at +6 dB (`src/instruments.cc:172-175`).
  The breath's law, pressure as f^1.45 (`src/hornplayer.cc:385`), is named as the cause for the trombone in
  `research/gm_compare.md` ("12.2 dB/oct vs 1.0-1.8"). The reference is SoundFonts, so this is a balance
  matter, but the clipping shows the correction asked for is larger than the table gives.
- [code] (medium) **[partly fixed 2026-12-03: the trumpets bend down x e^(-0.12) on partials 2-5 (E3 -86, Bb3 -74, F4 -59, D5 -80 c, back in tune after; `PJ_ROLLDOWN`), elsewhere e^(+-0.06) as before: F5..Bb5 at 0.12 fell to the partial below (Bb5 does already at 0.06). Found with it: at the old 0.06 a full bend down (never up) killed eleven low notes of the horn (41-45) and the tuba (31-36), silent after the wheel came back or on another partial (a sweep of all 137 keys of the trumpets, horn and tuba: down, up, back). Theirs now e^(+0.03) up, e^(-0.015) down (`PJ_ROLLNARROW`), half on a note held at one dynamics only: one key left, the horn's F#2 (42), whose ear already holds it 18 c down and which dies from a 0.45 % loosening: open. A fall of two semitones on a valved brass is still a lip bend; the half-valve smear not built. Not heard]** Pitch bend reaches about 30 cents. In `-play` the bend goes to `setLipRoll`
  (`src/midifile.cc:7598-7601`), which moves the lips' resonance by e^(+-0.06) (`src/hornplayer.cc:20`); the
  section's code says of the same control "their roll reaches only ~30 c" (`src/brasssect.cc:1241-1244`).
  A written fall, doit or smear of General MIDI's two semitones is played as a small lip bend on the solo
  trumpet. The bend range (RPN 0) is not read anywhere in `src/midifile.cc`.
- [code] (medium) **[partly fixed 2026-12-03: the jaw's vibrato on the valved brass (trumpet, muted trumpet, horn, tuba; not a section's seat): the lips' resonance x e^(+-0.036) at the director's usual depth, the breath's pulse half (`PJ_JAW_VIB`): a trumpet line's long C5 and E4 swing 17-55 c peak to peak (2-5 before, the breath alone), 1.1-2.9 dB. The hand's vibrato by the valves still not. Not heard yet]** **[found 2026-12-04: some of that swing is the note leaving its pitch. At the usual depth
  (`-seq "modwheel 0.5 ..."`, vibrato 0.05) the soft D4 and F#4 vibrate in their slots' flat regime, -5..-74 c, centred
  -37; in `-play` (`slurland.mid`, velocity 42) the F#4 vibrates +-17 c around its pitch for 0.3 s, then the deepening
  swing down takes it there (-10..-65). A candidate, `PJ_JAW_DOWN=0.4`: the jaw's swing below the note x0.4, the lips'
  mean kept. At the usual depth G3..E5 stay, centred -1..+6 c with +-6..20 c of swing. The phrase's long notes are
  centred within 2 c, swinging +-10..15. Without the mean kept (0.6) the centres sat 3..7 c sharp, and a slurred C4 fell
  to -43. At 0.07 D4 and F#4 still flip (0.25 holds D4 there, not F#4, and leans the swing further up: D4 -4..+19 c). The horn and the tuba never flipped (their centres within 8 c at 0.05); it
  only narrowed their swing (horn +-15 -> +-10 c), so the knob is the trumpets' (`PJ_JAW_DOWN_OTHERS` theirs, 1). The muted trumpet flips worse at the usual depth (G3
  centred -59 c, C4 -20, D4 -13, F#4 -10; without vibrato -0, +6, +7, +5): with 0.4 -2, -13, -3, -8. Its C4 and F#4
  still lean 13-19 c under their own pitch (0.25: C4 +7, F#4 -8, swinging -17..+2): open.
  **[found 2026-12-04: the tuba's jaw vibrato is twice as wide and silences its low notes. At the usual depth its
  broad slots follow the lips further: +-30 c through the middle (A2 -40..+57, the horn +-15), and a held G1 dies
  within a second (-37 -> -67 dB; Bb1 and C2 too at full wheel). In `-play` (a ballad line an octave and a half down,
  velocity 60) the last G1 ends at -66 dB. A candidate, `PJ_JAW_TUBA=0.5`: the tuba's jaw at half depth, D2..G3
  +-10..13 c, the lowest +-20..35; G1 holds at every depth but the full wheel; the phrase's G1 holds at -37 dB, its D2
  +-7 c (+-15 before). Off until heard, listening pair `listen_tuba_vibrato`. At the full wheel (twice the usual depth)
  G1 still dies at 0.5 and 0.4 and holds at 0.35, where the middle notes swing only +-6..10 c; a depth fading with the
  register, as the horn's candidate, would keep both. Done: `PJ_JAW_TUBA_LOW=1` takes the tuba's depth down to x0.6
  of it at G1 and under: with 0.5 every key F1..G2 holds at both depths, the middle +-12 c as before, G1 +-26 (+-38 at
  the full wheel); A1 and Bb1 lean 16 c flat (Bb1 -10 without vibrato)]**
  **[found 2026-12-04: the horn's low notes die too, for two reasons. (1) The jaw: F2 and F#2 at the usual depth went
  silent within a second (-41 -> -70 dB), G2 and G#2 at the full wheel; with the jaw off they held; D3 swings +-35 c (F3
  +-15). A candidate, `PJ_JAW_HORN_LOW=1`: the horn's jaw depth fading below F#3, x0.25 at F#2 and under: F2..C4 hold
  at both depths, F#2 dies at the full wheel only (as with the jaw off), D3 +-24 c. (2) In `-play` (a ballad line
  ending A2 -> F2, velocity 60) the F2 never spoke under its volume line once the jaw no longer shook it alive (-59 dB,
  no 87 Hz in it; -34 with `PJ_LINES=0`): the line turns the breath down at the phrase's end, the key is lifted toward
  the note's softest calibrated dynamics only up to 64 (`HornPlayer::noteOn`), and the start (`startDyn`) was clamped
  to 0..1 only, while the held note keeps the calibrated range. `PJ_BRASS_STARTFLOOR=1` keeps the start in it: that F2
  -32 dB (jaw off), -39 with the jaw, +-6 c with `PJ_JAW_HORN_LOW`. The tuba's dying G1 was the jaw alone (fine with
  the jaw off, dead with the lines off). A `-seq` start with the breath down before the first note (`breath -0.5`, new)
  still loses the F2: open]**
  **[found 2026-12-04: the horn's soft breath start. `PJ_BRASS_BREATHFIX` leaves the horn its breath start (the others
  take the light "da"); its A2 at keys 30-34 never spoke (-73 dB; 24-28 -49..-52), G3 lands -36..-39 c, A4 -17. A
  candidate, `PJ_HORN_BREATHFIX=2` (the fix's quicker rise and full push, the horn's alone): over F2..F5 at keys 20 and
  32 A2 speaks (-47 dB), G3 +3 c, A4 -6, none worse in level or pitch; the soft start rises twice as quickly (to within
  6 dB of its level, median 0.32 -> 0.16 s), a change of character to be heard. Short soft notes show it most: key 28,
  0.5 s, the level 0.25-0.45 s in: as before A2 -79, C3 -75, F3 -64, E4 -44, C5 -39 dB (G3 -36, A4 -23); with 2 A2
  -51, F3 -39, E4 -30, C5 -26, and C3 still -66 the first time (-51 repeated). `PJ_HORN_BREATHFIX=1`, the light "da"
  the other brass already start with: the same held notes over the compass (A2 -1 c, G3 +3, A4 -17 as before), every
  short soft note speaks (C3 -43). In `-play` (`horn_soft.mid`: six held soft notes, then short ones at key 28) as
  before the held A2 -63 dB and the short A2 C3 F3 -65..-72; with 2 the held A2 still -63; with 1 every note -32..-41.
  Listening: `listen_horn_soft_starts`, three files]**
  **[2026-12-04: `make test`'s brass group passes with all of the night's vibrato and start candidates on together
  (`PJ_BRASS_STARTFLOOR=1 PJ_JAW_TUBA=0.5 PJ_JAW_HORN_LOW=1 PJ_JAW_DOWN=0.4 PJ_SLIDE_JAW1=0.6 PJ_HORN_BREATHFIX=2`),
  and again with `PJ_HORN_BREATHFIX=1 PJ_JAW_TUBA_LOW=1 PJ_SLUR_LAND=1 PJ_BRASS_RESEAT=0.15` added]**
  (The `-seq` word `wheel` is the flutter, not the vibrato: the new `modwheel` is -play's CC 1 for the winds.) With the
  slur candidates and the start floor too (`PJ_SLUR_LAND=1 PJ_BRASS_RESEAT=0.15 PJ_BRASS_STARTFLOOR=1`), the phrase's six
  long notes are centred -1..+2 c (F#4 -37 before).]** Vibrato is a pulse of the lungs' pressure only (`src/hornplayer.cc:438`,
  `src/performer.h:20-37`). `research/trumpet.md` 7 names jaw vibrato as the most common on brass and
  proposes modulating the lips' resonance, with hand vibrato by the valves in jazz; neither is built.
- [code] (medium) Compass: sounding E3 to B-flat 5, partials 2 to 8 with 7 unused (`src/brass.cc:188-196`).
  `-inst trumpet -note 86` printed "-note: the trumpet plays MIDI 52..82". Notes outside are moved by octaves
  (`src/ensemble.cc:303-317`). `research/trumpet.md` 7 gives a lead player's range as up to sounding
  E-flat 6 to F6; no pedal notes. **[partly fixed 2026-12-03: the lead player's chart above written C6 (C#6 1-2, D6 1, D#6 2, E6 open on the 10th partial, F6 1 on the 12th; alternates on the 9th and 11th): every one calibrates within 1 c (softest dynamics 0.45-0.50). Played to written D#6 (sounding C#6): E6 and F6 come out 5-8 dB over C6 (breath x1.20, x1.45) where `src/gmkeys_data.h` stands at its -10 dB floor from sounding A#5 up (the fonts' shape wants 7-14 dB less there still), so they wait for a wider key table. The keys' table at 83 and 84 had been fitted while those keys folded down an octave (-6.7, -1.9): set to the -10 of their neighbours, the rest of the row as it was. The muted trumpet to written D6 (its C#6 and F6 -8 and -10 c, one dynamics). brass passes. In a piece the line used to stick on B-flat 5 above it]**
- [note] (medium) Tongued intervals scoop. `research/slurs.md` 14: a note tongued out of another scoops
  122 c at the 90th percentile (135 before the practice), and "The trumpet's cracks rose (16 -> 24)". The
  listening files are "Not yet heard" (also `IDEAS.md:66-68, 81`). **[tried 2026-12-03, no gain: the bore's standing wave of the note before faded while the tongue seals (as after a rest, `PJ_BRASS_QUIET` 4 for notes tongued out of another): the trumpet's 426 intervals (`tools/slurs.py -quick verify-tongued`) scoop 132 c at the 90th percentile against 126, cost 252 against 244, cracks 26 against 29. The scoop is not the old note's wave in the bore; the lips' own way into the note (their set before the tongue lets go) is left]** **[looked at 2026-12-04: where it comes from. Signed, over the 426 intervals on every occasion (`-quick`, scratch `scoopsign.py`): of the 524 scoops over 40 c, 402 start below and 122 above, and the side follows the interval (up: 339 below, 15 above; down: 63 below, 107 above), so the note starts on the old note's side. It is the short gaps: tongued 60 ms after the old note ("du") 90 % 90 c, re-tongued in legato 81 c, but 160 ms after ("tu") 28 c. Its shape: the first voiced frames 150-400 c off, in tune by 35-40 ms (G3 -> G4: -209 at 19 ms, -32 at 23, +1 at 35). The lips follow their target in 4 ms and the valves travel in 7-9 ms (both too quick for it); fading the bore while the tongue seals (`PJ_BRASS_QUIET` 4) leaves it (G3 -> G4 149 c against 150). A brass attack rising into its note over its first tens of milliseconds is ordinary, so whether 150 c over 20 ms is too much is for the ear: the listening files are still not heard]**
- [run] (medium) **[found 2026-12-04]** Soft slurs land in the slot's flat regime and stay there: G3 -> C4 at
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
- [code] (low) A tuning asked by ear is pre-set on the lips only for tongued notes: "the slurs have not been
  practised with it, and a soft slur into the trumpet's G3 asked 12 c low, the lips pre-set, sagged to 68 c
  flat" (`src/hornplayer.cc:398-409`). A slurred note is tuned by the ear alone, from 0.2 s into it.
- [note] (low) The mouthpiece is the shallow lead mouthpiece the bore was measured with
  (`research/trumpet.md` 1.4); "the mouthpiece choice" is open in `TODO.md:94`. The cup is one lumped volume
  (`src/horn.cc:77-85`).
- [note] (low) `research/gm_compare.md`, 57 Trumpet (2026-11-20, not checked since): "High bands lead the low
  ... attack 4.6 ERB brighter than the body: probable FAULT, shared with p058/p060". **[checked 2026-12-04: the tone's own start is not bright. In 20 ms windows from the key (`-inst`, G3, D4, Bb4, F5
  at velocities 64 and 96) its first 20 ms after it speaks sit -3.0..+1.3 ERB from the steady note, darker on G3..Bb4 as the
  harmonics build (trumpet.md 7). The measure's 30 ms window took the 20-25 ms before the tone speaks: the breath and the
  tongue's release, 16-40 dB down and 8-16 ERB brighter. Since 2026-12-03 `-play` starts a solo brass note ahead by its
  speaking time (`brassSpeakAhead`), and the same window now reads +1.0 ERB on average (G3 +3.0..+3.2, the rest -0.3..+1.2)
  against +8.6 without it (`PJ_BRASS_SOLO_AHEAD=0`); the comparison's data (2026-11-22) predates it. Left: G3's +3, its
  speaking time longer than the row's, and the fonts' -1..-2 (sampled notes start at their tone)]**
- [note] (low) Not built on the solo instrument (`Brass-Storming.md` B and C, ideas, not faults): double and
  triple tonguing, falls, doits, scoops, shakes, rips, half-valve effects. Flutter tongue exists
  (`src/windplayer.h:81-89`) but the mod wheel does not reach the brass in `-play` (`src/midifile.cc:7579-7585`).
- [note] (low) The breath plan's figures for the air used are "from memory, to be looked up" **[partly looked up 2026-12-04 (`Breathing.md` 10): the directions (less air going up, the larger bores more) and the loudest flow (~1.3 l/s from Fletcher and Tarnopolsky's efficiency, the plan's ~1.0) agree; the mezzo-forte 0.16 l/s is still not read from a page]**
  (`Breathing.md` 10). The planned breaths themselves are approved by ear, so only this line.
- [run] (low) Random playing peaks above full scale: 3.075 in the measuring process's `test.log` line 166,
  2.2 in `Player.md` ("Not looked into"). **[looked at 2026-12-04: now 4.8 / 3.8 / 3.7 (`-inst trumpet -fuzz 20`, seeds 1-3). Each is the bore's
  shock term (`Horn::sample`, `brassy`, differentiated): in the fuzz, keys 6-30 ms apart at lung pressures of 22-24 kPa
  throw the lips into a chaotic state, the cup's pressure swinging to -100 kPa (beyond a vacuum) with the lips shut, and
  as they reopen the shock reaches the bell as a 1 ms spike (+2.8 in one sample, 30x the steady rms). Not the tongue: moved
  per sample instead of by the control block, the peaks stayed (4.3 / 3.9 / 3.6). In phrases the crest factor is 11-13 dB
  (the ff pair's mf, ff and crescendo sections), so it is the fuzz's playing, not music's. With the ff form (`PJ_TP_FF=1`)
  the lips meet and the fuzz peaks are 2.1 / 2.4 / 1.9. Left open: a cup pressure below -1 atm has no physical meaning and
  could be bounded (cavitation), if a real phrase ever reaches it]** **[2026-12-04: the fuzz (`-fuzz`) and the scatter
  measure (`-scatter`) drew from `std::mt19937`, against the rule that every random source is `Rng` (src/rng.h): both on
  `Rng` now (`Rng` serves `<random>`'s distributions as a bit generator, its own streams unchanged). A seed plays other notes
  than before, so the figures above are the old draws'; the trumpet's seed 1 now 3.2. All 128 programs' instruments pass
  `-fuzz 10` on seeds 1-3]**

#### muted-trumpet (GM 60)

The trumpet with a wah-wah mute, stem out: the same lips, notes and player; the bell's last cells replaced
by the mute's neck, chamber and 17 mm hole (`src/brass.cc:198-226`). Only what differs:

- [note] (medium) The mute's geometry is a guess. `research/mutes.md`, end: "no lumped-element values for
  trumpet mutes were found in the literature. Every number in §2-§5 is my derivation from guessed geometry
  and should be refined against measured impedance curves".
- [code] (medium) Its level is made up by a large trim. `research/mutes.md` 3: the model's mute costs
  22 to 24 dB, a figure that "leaves out cork leakage and body radiation, so it overestimates the attenuation.
  My guess for a real one is -12...-18 dB". `src/levels_data.h:37` gives it +17.9 dB (the open trumpet +1.7).
- [note] (medium) `research/gm_compare.md`, 60 (2026-11-20, measured while `-play` sounded it a tone low; not
  checked since): "Dark and full below 1 kHz ... probable FAULT. A stem-out [mute] should have little below
  1 kHz and a bump at 2 kHz"; "Little dynamics (7.8 vs 16.6-21 dB)"; "Key scatter 4.2 dB, legato dip 12.9".
  The model's parasitic resonance near 160 Hz "makes low notes wobbly" (`research/mutes.md` 3).
- [run] (medium) `-inst muted-trumpet -cal`: 18 of 31 notes have a softest dynamics above 0.25 (E3 to A#3 and
  C#4 at 0.35 to 0.50, C5 to A#5 but F#5 at 0.35); E3 and F3 cannot be played louder than 0.55. **[rerun 2026-12-03 (compass now to D6): 19 of 33 above 0.25: E3-A#3 and C#4 0.35-0.50, C5-D6 but F#5 0.35-0.45; D4-A#4 down to 0. Open]**
- [code] (medium) One mute, fixed. No stem in, no hand on it (the wah), no straight, cup or plunger mute
  (`research/mutes.md` 5, order of work items 2 to 4; no such word in `src/`), and no way to put the mute in
  or take it out inside a piece. The nonlinear loss at the hole at ff, proposed as the source of the mute's
  "sizzle" (`research/mutes.md` 2.6), I did not find in `src/horn.cc`; not checked in `src/tube.cc`.
- [code] (low) The bell's raising and lowering is the open trumpet's only (`src/hornplayer.cc:61`).

#### horn (GM 61)

A single horn in F on the same model: a designed (not measured) bore fitted for even partials
(`src/brass.cc:10-34`), three valves, at 32 kHz; the bell turned with the dynamics as a shelf filter.

- **[2026-12-04, the four ff forms on together (`PJ_FF=1 PJ_TP_FF=1`), open]** `brass_section` passes but for its known tuning
  (a seat now learns its own calibration while a form is on: before, the seats shared the solo trumpet's and the pop section's
  balance and its key against a lone trumpet failed). `brass_stability`: the trumpet's E3/F3 off the median (4.8, 6.5 dB, capped at
  0.75); the keys that gain ff stand beside keys still capped, so the loud levels go uneven: the horn 6 keys off the median (41, 43,
  46 ~7 dB against 14.7), the tuba 13 level jumps over 3 dB at 110/127 (base 8; 45-46 8.9 dB) and 6 off the median, the trombone 5
  jumps (base 4, its largest 12.6 against 14.2); the trombone's loud low slurs (39-46 at 110) 7-14 c flat and settling in 150-200 ms
  (44: 208, base 86): its slurs are being practised with the form (`tools/slurs/trombone+ff.json`, read as "trombone+ff" while it is
  on). What would mend the levels: the capped keys reaching ff, not a gain. **[2026-12-04, later: the capped keys reach ff (the inward lip's fall where a
  note needs it, all four forms: caps trumpet 0, horn 1, trombone 0, tuba 3). The trombone's slow "slur" at 110 is a tongued legato
  (velocity over the retongue limit: the practised table is not read there): its contact damped 0.7 held the old note's wave, 200 ms;
  damped 1.4 118 ms, and a rested restart under a form fades the bore (`PJ_BRASS_QUIET` 4 ms). `PJ_BRASS_QUIET_LEGATO=1` (fading it
  under a tongued legato too, a trial, off): 155 ms. Its slurs practised again at 1.4. With all four forms: the trumpet's E3/F3 still
  narrow (below), the tuba's F#2 -> G2 step (below), the horn's soft-to-loud range 6 off the median. The trombone with its form
  (`PJ_FF_TROMBONE=1`) now passes all of `brass_stability`: jumps 8.0 dB at most (3 over 3 dB, base 4), every key 13.3 dB or more of
  soft to loud (median 15.9), steadiness 0.8 (base 2.9), slur settling 113 ms (base 86, allowed +30).]**
- **[candidate 2026-12-04, off until heard: the ff form (`PJ_FF_HORN=1`, MANUAL: the lips meet when loud, the walk above mezzo-forte on a fine grid with the lips reaching x1.35, the curve per tenth of the dynamics; under it the walk as before: there the fine grid opened the horn's 41 and 42 to 0.00 and in play 41 spoke in the wrong partial at a key of 30, 42 26.7 dB under 43): notes capped under ff 31 -> 5; loud notes within +-9 c in a piece; its own velocity row and line map, the part trimmed -1.1 dB to HEAD's level. Listening pair given]** (the horn comes out fuller rather than brassier: C5 at velocity 127 centroid 625 -> 661 Hz, +4 dB dry; with its brassiness doubled, `PJ_BRASSY=2`, C5 566 -> 1192 Hz from velocity 64 to 127 as the trumpet's 972 -> 1807, but mezzo-forte 14 % brighter too and the 1.7 m is the bore's own: not done, a lead for the ear) [run] (high) **[tried 2026-12-03, off: the calibration's walk from mezzo-forte rejects slots two steps wide (its grid 1.75 % apart against centreLips' 2 % margins: the horn's F2 at 0.4 had one at -12..-4 c). A 1 % grid where the coarse one finds none (`PJ_CALWALKSTEPS=15`) only widens the ranges (sums: horn 18.5 -> 20.9, F2 and F#2 0.00-0.50 / 0.55; trumpet 18.5 -> 20.6; trombone 37.1 -> 38.2; tuba 22.9 -> 24.2) and brass_stability's soft-to-loud check passes, but in play the horn's 41 then spoke in the wrong partial at a key of 30 and its 57 wobbled 9 c at 0.6-0.9 (brass's held check): the walk's slots are not all ones a player holds. The walk needs the held check (verifyNote's) at each step before it widens]** Most notes have little or no dynamics from the lips and the breath. `-inst horn -cal`: of 36
  sounding notes, 21 have a loudest dynamics of 0.55 or less (0.50 is mezzo-forte), only 8 reach 1.00, and
  five have none at all (softest = loudest = 0.50: F2, G#2, A#2, C#4, D4). `research/slurs.md` 10: "Most
  notes below G#4 are capped at mezzo-forte ... Not changed: the loud side is still open".
- [code] (high) So the horn's loud and soft are mostly a filter. The bell "turned" is a first-order shelf
  above 400 Hz on the player's output, -12 dB at pp to +12 dB at ff (`src/hornplayer.cc:54-67, 494-503`), driven
  by the key as asked, not by what the lips can play. `research/slurs.md` 11: pp to ff is 5.4 dB with the
  bell still and 16.2 dB with it. The owner chose this by ear on 2026-11-24 ("best from the dynamics point
  of view"), so it is not listed as a fault; it is listed because it stands in for a missing loud register,
  and because of what the note says is "Not done: the room (the bell's direction for the direct sound and
  each reflection differently; here one shelf for all of it), the hand".
- [run] (high) **[partly fixed 2026-12-03: G2 speaks. Its 1+3 third partial is 76 c under the note in the waveguide (93.8 Hz) and, like F#2, speaks only from breath x1.45; the calibration now blows a note with no candidate within 15 c harder still, x1.7 and x2 (kept if in tune, or if nothing else spoke; `PJ_CALHARDER`): G2 x2, -cal +21 c, played +14 c at 90, steady. The other brass's tables unchanged (diffed). Not heard yet]** G2 does not speak and five notes are out of tune. `-cal`: "MIDI 43 does not sound in its
  register"; F#2 +22 c, G#2 -14 c, A#2 +23 c, C#4 +15 c, D4 +14 c. `-inst horn -note 43 -secs 2` printed
  "played 49.4 Hz (-1186 cents) clarity 0.04 rms 0.0004". The test accepts it: the horn needs 90 % of its
  notes where the others need 95 % (`tools/test.py:766`), and one note in five may be over 10 c (line 783).
- [code] (high) No hand in the bell: "No hand in the bell yet: the partials above ~600 Hz are weak, as on an
  open horn" (`src/brass.cc:16-17`). `research/horns.md` 4.3 and 9.1 put the hand in the minimal model: it
  strengthens the resonances above about 450 Hz, lowers and darkens. Stopped notes and hand-stopping are
  not built either. **[fixed 2026-12-03 (the open hand): the bell's last 110 mm narrowed by the hand to 45 %
  of the area at the mouth, research/horns.md 4.3's preset, and the main slide pushed in 32 mm for it (the hand
  left partials 8-17 17-23 c flat; now 2..16 -9..+9) (`PJ_HORN_HAND`, `PJ_HAND_SHARE`, `PJ_HAND_MM`,
  `PJ_HAND_CUT_MM`; tools/brass.py `with_hand`). Read by `-imp`: the peaks above 450 Hz 0.6-1.7 dB higher, and
  peaks on to 1 kHz where they stopped at 611 Hz. A phrase's energy under 450 Hz +2 dB of the whole, 1.5-4 kHz
  -0.5; its level without the volume lines the same, with them 1.2 dB under (the horn's loudness map refitted).
  `brass` passes (the waveguide against brass.py 10.8 c worst), the slurs 3 of 522 fail (nine in ten settle within
  236 ms, 193 before), the calibration as before (6 notes over 10 c, rms 8.2 c, 7.8 before) and the loud side as
  open as it was (11 notes reach 0.8, 10 before). Stopping not built. Not heard]**
- **[partly fixed 2026-12-03: brassiness, 1.7 m read at the cylinder's end; the lips pressed when loud tried and left out, they did not open the loud side]** [code] (medium) No brassiness and no pressing of the lips when loud: `kHornLips` (`src/brass.cc:53-54`) ends
  before `nlLen`, `dynH` and `dynP`, so `src/horn.cc:122` skips the steepening. The research calls it the
  instrument that needs it least; expected: no cuivré at ff.
- [run] (medium) **[fixed 2026-12-03: re-practised (`tools/slurs.py practice horn`, 477589 renders) on today's horn: 3 of 522 fail, nine in ten settle within 193 ms; the check passes. Not heard yet]** The slur check fails: "slurs: the horn slurs: 13 of 518 fail (limit 8)" (the measuring
  process's `test.log` line 16). `src/slur_data.h` has 81 horn rows marked `fails` (tongued instead).
  `research/slurs.md` 6 and 9: "The horn still arrives 15 c outside on a typical slur and takes 125 ms: the
  least improved"; trills are slow (below C#3 "3 .. 6 or none").
- [note] (medium) Tongued intervals: 18 of 747 do not speak well, nine in ten speak within 245 ms
  (`research/slurs.md` 14; `IDEAS.md:69`). Not yet heard.
- [inferred] (medium) A solo horn speaks late and nothing makes up for it. The section's measured table
  has the horn at 76 to 84 ms from the key to within 10 dB of its level between E3 and A#4
  (`src/brasssect.cc:87-93`) and starts its players that much early; `noteLead` gives that lead to
  `brass-section` only (`src/instruments.cc:194-197`). **[fixed 2026-12-03: a solo horn, trumpet, muted trumpet, trombone and tuba start a note after a rest by their own speaking time ahead (`brassSpeakAhead`: the key to within 10 dB of the held level, every third key at velocities 40, 80, 120 on the players here, smoothed over three keys; the horn 85-150 ms, the trumpet ~30, the trombone 30-45, the tuba 40-60), at most the rest less 30 ms; slurs and notes tongued straight out of the last as written (`PJ_BRASS_SOLO_AHEAD`). A horn phrase's starts +71..+114 ms late -> -28..+21 (the low F3, 230-270 ms in `-play`, still +105). The speaking itself varies +-25 ms with where the note falls (the player's wander), and the horn's low notes grow slowly from their practised starts (F3 -60 to -37 dB over 250 ms, in its partial): not looked into. Not heard]**
- [code] (medium) A single F horn: no B-flat side (`research/horns.md` 9.1 item 6, "v2"). The top fourth is
  played on partials 12 to 16 of the F horn, where the calibration takes the partial-15 alternates
  (`-cal`: MIDI 73 to 76 "partial 15 (alternate)").
- [code] (low) The waveguide and the design tool differ by up to 10.5 c on partials 2 to 12 (`test.log` line
  184; the check allows 15 c, with the comment that 11 mm cells resolve the flare coarsely,
  `tools/test.py:821-825`).
- [code] (low) A stale comment: `src/hornplayer.h:7-8` says the breath is "~ 12 Pa per Hz at mezzo-forte";
  the horn's design has 7.5 (`src/brass.cc:53`).

#### trombone (GM 58)

A tenor trombone with F attachment from a published measured bore; the slide is a run of cells stretched
as it moves (`src/horn.cc:319-326`), at 32 kHz. The best behaved of the four in the calibration (42 of 42
notes, none over 10 c).

- [run] (high) **[looked at 2026-12-03, kept: the 11.4 is one shock front (-0.9 to 11.4 in three samples, then a smooth fall over 10 samples: the bore's steepening) on C#5 at velocity 126 with the fuzz's breath +0.5 and dynamics near 1, 15x its 25 ms rms; the note's rms 1.3, +15 dB over a mezzo-forte's 0.24. A trombone's fortissimo high is so (shock waves, +30-40 dB over mf at 1 m): the extreme of random controls, not a blow-up. The output stage limits a file's mix]** Random playing drives it far over full scale: "fuzz 10 s seed 1: peak 11.377" (`test.log`
  line 176), 10.8 in `Player.md` ("Not looked into"), 8.6 in `Trombone.md` ("a fast inward slide now raises
  the pressure, as it should"). A mezzo-forte note is about 0.24 rms on that scale
  (`src/hornplayer.cc:164`). The fuzz check fails only on a NaN or a reset (`src/main.cc:217-218`), so
  no test bounds this.
- **[candidate 2026-12-04, off until heard: the ff form (`PJ_FF_TROMBONE=1`, MANUAL: the lips meet when loud, the walk above mezzo-forte on a fine grid with the lips reaching x1.35, the curve per tenth of the dynamics; under it the walk as before: there the fine grid opened the horn's 41 and 42 to 0.00 and in play 41 spoke in the wrong partial at a key of 30, 42 26.7 dB under 43): notes capped under ff 15 -> 2; loud notes within +-9 c in a piece; its own velocity row and line map, the part trimmed -4.3 dB to HEAD's level. Listening pair given]** (when loud far brighter: C4 at velocity 127 centroid 660 -> 1658 Hz; C2 and E2 not reached, see the summary's note on the trombone's low register) [note] (high) `research/gm_compare.md`, 58 (2026-11-20, not checked since): "Dark, fundamental-heavy
  (centroid ... about 400 vs 800 Hz; fundamental share 0.54 vs 0.03-0.05): FAULT, the largest. A radiated
  trombone tone at mf has a weak fundamental and its peak at 500-1000 Hz". The same gap as the trumpet's;
  the section's tuning code takes the trombone's spectrum as level to 500 Hz and falling 12 dB an octave
  above, "measured on the models at mf" (`src/ensemble.cc:857-863`).
- **[fixed 2026-12-03: `dynLo` clamped; the lips together when soft: 38 of 42 notes hold down to 0.15, one from 0.35]** [note] (medium) "Fix the soft trombone notes, which are still 4-7 dB too loud. Either the lip has a
  pressure floor, or `dynLo` clamps too high. Find which one" (`Brass-Storming.md` A8; open in `TODO.md:94`).
  `-inst trombone -cal`: 12 notes have a softest dynamics of 0.35 or 0.45 (C2 to D#2, F2, F#2, B2 to C#3,
  F#3, G3, D#4).
- [code] (medium) The per-key table is at its limits over most of the compass: +10.0 dB on keys 40 to 51 and
  -10.0 dB from key 67 up but for three keys at -9.4 to -9.6 (`src/gmkeys_data.h:67`). `research/gm_compare.md`: "Much louder toward the top
  (12.2 dB/oct vs 1.0-1.8) ... FAULT. The f^1.45 breath law ... is uneven over 3.5 octaves".
- [note] (medium) Review findings left open (`Trombone.md`, "5-8 not done"): the stretched slide's cells
  disperse (about 0.5 % at 1 kHz and 4 to 5 % at 3 kHz in the long positions) where the design tool does
  not; the crook is stretched with the legs; the shock is put at its earliest place; the lips' swept flow
  enters the cup but is not taken from the mouth (still so: `src/horn.cc:435, 466`). Also there: "a brief
  low reading (about -300 cents for one 12 ms frame) 50 ms into a same-partial down-slur ... was not looked
  into", and the new bell radiation is "Not listened to".
- [code] (medium) **[partly fixed 2026-12-03: a solo trombone's pitch wheel moves the arm (General MIDI's +-2 semitones; a file's own bend range read), the air column's length x 2^(-cents/1200) over the note's position, never shorter than 1st, the lips following the pitch (`PJ_SLIDE_BEND`): F3 bent down reaches -183 c (the lips alone: -17), up +40 (1st position: the lips alone, as on the instrument). And the vibrato by the arm, +-18 c at the director's usual depth (research/trombone.md 7.3: +-10..25 classical and ballad), the breath's pulse a quarter with it, but in 1st position (`PJ_SLIDE_VIB`): long notes swing 17-46 c peak to peak (5-12 before). `brass` passes. The section's trombones as before. Not heard yet]** **[found 2026-12-04: in 1st position the trombone had no vibrato to hear: the breath's pulse alone moved Bb2, F3, Bb3 and D4 +-1..2 c at the usual depth (`-seq "modwheel 0.5 ..."`), the other positions +-15. A candidate, `PJ_SLIDE_JAW1=0.6`: there the jaw's vibrato (the valved brass's) at 0.6 of its depth, the breath's pulse half: those notes +-11..17 c, centred within 2 c; in a ballad phrase (`-play`, velocity 60) the long Bb3, F3, Bb2 and D4 +-10 c (before +-2..3). Research/trombone.md 7.3: lip/jaw vibrato +-5..15 c. Off until heard, listening pair `listen_trombone_first_position_vibrato`]** No slide vibrato and no glissando from a file. Vibrato is the breath's pulse as for all
  brass, and in the section the trombones have none (`src/brasssect.cc:1222`); `research/trombone.md` 7.3
  asks for a slide vibrato. The slide glides only on the keyboard's portamento gesture or, in the section,
  on a pitch bend past a semitone; a solo trombone's bend is the lips' 30 cents (see the trumpet).
- [code] (medium) The lips are the trumpet's, because the trombone's measured mass did not work: "mass
  3.6 kg/m^2, the trumpet's (Mattéoli's 9.1 split the slots: a louder note jumped sharp, no dynamics left)"
  (`src/brass.cc:256-259`).
- [note] (low) "The leadpipe is missing" (`research/trombone.md:114`; the bore is cylindrical from 62.6 mm,
  `src/brass.cc:236-238`). No bass trombone: the big band's fourth seat, "the bass trombone", is the tenor
  model with the range 36 to 65 (`src/brasssect.cc:44, 285`); `research/trombone.md` 1.3: "no published
  profile obtained". No pedal notes (the table starts on partial 2), no mutes, no planned breaths.
- [note] (low) Tongued intervals: 106 of 1278 crack (131 before), 3 fail (`research/slurs.md` 14); 21 slur
  rows marked `fails` in `src/slur_data.h`. Only the horn's slurs are in the test (`tools/test.py:125`).
- [run] (low) The top note, F5, cannot be played louder than 0.55 (`-cal`, MIDI 77).

#### tuba (GM 59)

A CC tuba with four valves at 20 kHz. Its bore is not a measured one: "no published bore was found, so the
shape is fitted" to one instrument's open resonances (`src/brass.cc:365-370`).

- [run] (medium) **[found 2026-12-04, open]** `brass_stability`'s tuba jumps (base 7.1 dB) are led by F#2 -> G2 (42 -> 43), 6.9 dB at velocity 30 (plain as with the ff form), 10.7 at 110 with the form: the calibration blows G2 at breath x1.45 (open, 3rd partial) and F#2 at x0.70 (valves 2+4, 4th partial, its alternate), twice the breath. Dry, raw: G2 -31.4 against F#2 -38.7 dB at velocity 16, plain. F2 (41), still capped at 0.80 under the form, stays at -37.9 dB from velocity 64 up while its neighbours grow to -30 and -20.
- [listen] (high) **[fixed 2026-12-04 in the ff form, off until heard]** Under its ff form (`PJ_FF_TUBA=1`) the middle notes F2..E3 still capped at 0.65-0.85 (14 notes): past 0.7 they ran onto a flat branch (Bb2 -33 c at 0.8 whatever the lips: 0.86-0.95), and in play froze in level and colour above velocity 64 (Bb2 -31.3 dB from v90 to v127). The lips meeting harder or softer (`PJ_LIPCONTACT_LOUD_TUBA` 1-4, damping 0.7-2) did not help (-20 c at 0.7). The inward lip mode's share falling past mezzo-forte did (`FFForm::lip2Dyn` 1.5, `Calibration::lip2`), walked only where the note stops short without it: 3 capped (G1, G#1 at 0.50, F2 0.80); Bb2 now +14 dB to velocity 127, centroid 191 -> 286 Hz, in tune. The same lifts the trombone's 40 and 43, the trumpet's 52 and 53 and the horn's 43, 44, 46, 47 to 1.00 (the horn's form now has it too: its G2..B2 at velocity 127 5-6 dB louder, level with its D3). Pair: listen_tuba_ff (re-rendered).
- [run] (high) **[partly fixed 2026-12-03: the slide pulls refitted by calibrating: A1 1+2 with no pull (its +52 flattened it, and a valve's slide cannot go in), Ab1 216 -> 150, C#2 186 -> 250; -note at 90: Ab1 -9 -> -4, A1 -41 -> -16, C#2 +20 -> +4 c (the calibration's centre +14/-21/+10, was -19/-48/+26); the brass tests pass. A1 still 16 c flat: its slot is so with either fingering. Not heard yet]** A1 is a quarter tone flat. `-inst tuba -cal`: MIDI 33 -48 c, MIDI 34 -17 c, MIDI 37 +26 c.
  `-inst tuba -note 33 -secs 2` printed "A1 target 55.0 Hz: played 53.7 Hz (-41 cents)". The test passes
  with "3 over 10 c" (`test.log` line 179).
- **[candidate 2026-12-04, off until heard: the ff form (`PJ_FF_TUBA=1`, MANUAL: the lips meet when loud, the walk above mezzo-forte on a fine grid with the lips reaching x1.35, the curve per tenth of the dynamics; under it the walk as before: there the fine grid opened the horn's 41 and 42 to 0.00 and in play 41 spoke in the wrong partial at a key of 30, 42 26.7 dB under 43): notes capped under ff 31 -> 14 (F2 0.95 -> 0.8); loud notes within +-9 c in a piece; its own velocity row and line map, the part trimmed -3.2 dB to HEAD's level. Listening pair given]** **[partly fixed 2026-12-03: the soft side, 28 of 38 notes down to 0.15 (6); the loud caps as they were]** [run] (high) Its low register has almost no dynamics. `-cal`: 16 of 38 notes have a softest dynamics of
  0.50, 11 have a loudest of 0.55 or less (F#1 to D#2 and F#2), 7 have none at all (G1, A1, A#1, B1, C2, D2,
  F#2), only 9 reach 1.00. [inferred] The velocity row agrees: `src/velgain_data.h:111` spans 38.6 dB of the
  General MIDI curve's 40.0 between velocities 8 and 127, which leaves the instrument about 1.4 dB of its
  own. Expected: one tone colour at every velocity, louder or softer by gain.
- [note] (high) The valved low register is the model's known risk. `research/tuba.md` 3.4, "a warning": with
  valves "Partial 3 goes 50-110 c sharp, and partial 2 sharp on long combinations ... I have no measured
  valved tuba impedance to confirm the size"; 8.1: "Bore uniqueness (largest risk) ... Valved resonances are
  untested". [code] The note table answers with slide pulls of up to 613 mm of tube (`"oxxx+613"` for E1,
  +584, +480, +409, +366, +334: `src/brass.cc:407-421`). [inferred] That is more tube than a hand pulls
  while playing; the figure corrects the fitted bore, not a real instrument's habit.
- [note] (medium) Tongued intervals: 89 of 760 do not speak well (101 before); "The tuba's and the bassoon's
  failures are mostly their low notes' own" (`research/slurs.md` 14, `IDEAS.md:69`). 62 slur rows are marked
  `fails`.
- [code] (medium) A soft key on a low note is forced up to the note's floor because otherwise "a higher
  partial start[s] first, and it stayed (the tuba's F#1..B1 from a key of 30: a twelfth and more up)"
  (`src/hornplayer.cc:119-122`). The steadiness check starts at MIDI 37, "above the notes that do not speak"
  (`tools/test.py:767`), so E1 to C2 are not checked held; `test.log` line 180 notes "46@0.3: 6 c 17 %".
- [code] (low) Lips borrowed: "the trumpet's and trombone's mass, Q, second mode" (`src/brass.cc:394`); the
  mouthpiece figures are sellers' specifications, listed as unverified (`research/tuba.md` 8.4).
- [code] (low) 20 kHz: nothing above 10 kHz, the steepening's second pole at 6 kHz (`src/horn.cc:133`). The
  waveguide differs from the design tool by up to 12.1 c (`test.log` line 187). Non-compensating, no fifth
  valve, no pedal or false tones; compass E1 to F4.

#### brass-section (GM 62)

Five to ten of the players above, seated (pop 3 trumpets and 2 trombones; big band 4 and 4; orchestral 2
trumpets, 4 horns, 3 trombones, tuba), with a voicer that deals and sometimes harmonises the keys
(`src/brasssect.cc`). Everything said of the single instruments holds for its seats.

- [note] (high) Two of its checks fail and are left open "for the ear". In tune (`tools/test.py:6729-6741`):
  "Failing since 2026-11-29, sd 5.6 c ... the three trumpets sound 9 c under theirs", because a section
  player takes velocity 100 as far as a soloist takes 122 (`PJ_BRASS_VELDYN` 1.6, `src/hornplayer.cc:94`) and
  the loud trumpet is flat. A key against one trumpet (`tools/test.py:6820-6832`): "1.9 dB under it, and has
  been since the level was set by hand" (`src/levels_data.h:40`), where the design asks 1 to 3 dB over.
- [note] (medium) The orchestral section has no limits of its own: "a key +3.2 dB, four keys +6.0, velocity
  23.0 dB: told, not checked: its limits were never set" (`tools/test.py:6822-6823`, an `info` line). The
  figure in my task (its loudest note 3.3 dB softer than velocity 100 when forced, cause not found) I did
  not find written in the notes I read; the velocity row does fall at the top (`src/velgain_data.h:18`:
  +0.7 dB at velocity 80, -3.4 at 104, -6.2 at 127).
- [note] (medium) Tight stabs: "the lead 2.0 ms after the middle seat in one stab of six" on 2026-12-01, and
  "5 of 6 on 2026-11-28 too" (`tools/test.py:6791-6796`); the check lets the lead be 3 ms behind the middle seat.
- [code] (medium) The chord's tuning is solved on drawn spectra, not the players' own: harmonics level to a
  cut-off (trumpet 1200 Hz, trombone 500, horn 450, tuba 250) and 12 dB an octave above, whatever the
  dynamics (`src/ensemble.cc:857-880`). [inferred] Those working tables are `static` arrays in
  `Ensemble::retune` (`src/ensemble.cc:864`), which runs in the rendering (`src/ensemble.cc:1066`); two
  brass-section parts in one file, rendered on two threads, would write the same arrays. Not checked by a run.
- [code] (medium) The section's level is a rule, not a sum: every seat is scaled by
  gain x sqrt(keysW / seats sounding) with a 30 ms lag (`src/brasssect.cc:1249-1258`), so five players on one
  key are about one trumpet and 2 dB, as the sampled sections are. A deliberate choice
  (`research/brass_section.md` 6.4, 14); listed because a seat's tail moves with the others' count.
- [note] (medium) "Not done" (`research/brass_section.md` 14): shakes, the muted section, "Brass + Reed", RPN
  bend ranges, the orchestral section's wider pitch spread. `IDEAS.md:77`: the bells' beams "Not moved: the
  brass section". No planned breaths ("not a brass section", `Breathing.md` 10). The bass trombone seat is
  a tenor (see the trombone); each kind has one bore ("Bell flare +-2 % was not built").
- [code] (low) Played by `-inst` or live it is always the pop section unless `PJ_BRASS_MODE` is set
  (`src/brasssect.cc:908-913`). `(void)unison;` (`src/brasssect.cc:1102`) is a value computed and not used. The
  wrapper sets `blowing_` and never clears it (`src/brasssect.cc:835`; `Player.md` 2: "is it still sounding
  is always yes").

#### synth-brass-1 (GM 63), synth-brass-2 (GM 64)

Two patches of the analog lead synthesizer (`src/lead.cc:272-279`): a ramp oscillator core (two cores 6 c
apart, or a ramp and a wide pulse) into a four-pole transistor ladder whose envelope opens slower than the
amplifier. The circuit itself belongs to the leads' reader; I read only the patches.

- [note] (low) `research/gm_compare.md`, 63 and 64 (2026-11-20, not checked since): "Late speech (onset 32 ms,
  42 ms in a phrase vs 0-12): mild FAULT for a synth ... the level's late start is not [deliberate]";
  synth-brass-2 "Uneven from key to key (3.0 dB vs 0.1-1.4): probable FAULT" and "The legato retriggers and
  dips more than any font".
- [inferred] (low) Velocity is nearly all gain: the rows in `src/velgain_data.h:100-101` span 30.6 and 29.9 dB
  of the curve's 40.0. The note says velocity opens the filter, a deliberate choice.
- Nothing else found.

#### choir (GM 53)

24 singers in six parts, each a 44-section vocal tract (a 1-D transmission line after the owner's speech
synthesizer) on a glottis whose opening is a drawn pulse, each singer its own tract, pitch, vibrato and
breath (`src/choir.cc`, `src/singer.cc`). The owner approved its voice: "choir-alone-new2 is great"
(`handover.md:42`).

- [run] (high) **[fixed 2026-12-03: the measure, see 3]** One note is out of tune in the test: "FAIL choir: in tune, A1 .. C6 and folded beyond (within
  10 c): 81 +11c" (`test.log` line 1075; open in `TODO.md:79`).
- [note] (high) **[partly fixed 2026-12-03: each slurred note of a fast run is pulsed by the breath: the singer's
  pressure dips 25 % and comes back over 40 % of the notes' spacing (25-60 ms) for notes under 0.25 s apart, less to
  none at 0.4 s (a slow slur stays a glide), the pitch moves there in 22 ms instead of 35, a breath of air with each
  (`PJ_CHOIR_RUNPULSE`, the depth; 0: as before). One singer's level dips at each note of a run at 0.125 s: median 6.6
  -> 6.8 dB (the glide's own formant dip is most of it; the pulse ~2 dB at the source), 24 singers smear it further. The
  depth is a first value for the ear, not measured on singers. Not heard]** "Not done: fast runs glide like a siren (no breath pulse per note)" (`handover.md:43`). Still
  so: a singer holding a note takes the next as a slur and returns before anything else (`src/choir.cc:207`),
  and its pitch then follows with a 35 ms time constant (`src/choir.cc:282`).
- [code] (medium) The folds are drawn, not computed: a raised-cosine opening and a cosine closing at the
  pitch asked (`src/singer.cc:363-372`), with the flow solved against the tract. So there are no registers
  (a tenor's top, a soprano's head voice), no onset growing from a threshold, no pitch rising with
  pressure. A recorded choice for exact pitch (`research/choir.md` 9.2 item 7, open question 6).
- [code] (medium) A level table hides a 35 dB slope: "a lone key's choir ... rose 35 dB from E2 to C6", and
  each singer is trimmed by its note from +15.9 dB to -12.0 dB (`src/choir.cc:74-86`). `handover.md:44`:
  "the choir is 1-3 dB quieter on single notes and was not re-balanced".
- [code] (medium) **[fixed 2026-12-03: in `-play` each singer takes the director's cue on its seat's own: depth and rate as factors (rate within x0.7..1.4), the delay the director's plus the seat's own difference from 0.3 s, so the voices still come in one by one (`PJ_CHOIR_DIRVIB` 0: the seat's alone). A long A4 in a test line: its first 0.4 s steadier (pitch sd 34 -> 22 c), the held part as before. Not heard yet]** The director's vibrato does not reach the singers. `SingerPlayer` has a `vibRate_` of its
  own with the base class's name (`src/choir.h:169`) and reads only its seat's rate, extent and delay
  (`src/choir.cc:288`). `Player.md` 2: "the director's vibrato (rate, depth, delay) is written to the base's
  and never reaches a choir singer. Open, for the ear".
- [code] (medium) The tract is the reduced one: no nasal branch, no yielding walls, no trachea, a constant
  loss (`src/singer.cc:154`; the table in `research/choir.md` 9.1). `research/choir.md` 12 item 7: the
  singer's /a/ formants were 100 to 200 Hz above the targets on the same row; "The refit will hide it; it
  should be understood". The refit was done (`src/singer_vowels_data.h`).
- [inferred] (low) The line runs close to its stability limit for the shortest tracts. Three substeps are
  fixed (`src/singer.h:38`); the comment at `src/singer.cc:141-150` records that a soprano's tract shortened
  by her open jaw "rang up at the Nyquist rate to 1e28 in 2 ms" when a consonant closed it, and that the
  bound now tightens only when there is a constriction, "without one the vowels' steps are gentle and the
  1.7 stands". The fuzz run passes (`test.log` line 1082).
- [code] (low) One vowel and no words: "aah" throughout; consonants exist only as a soft "d" in the variants.
  A hum is a filter (see choir-pad). The singers' breaths are pauses, not heard. More than 18 keys at once
  cannot all be sung (six parts, three keys a part, `src/choir.cc:23-28`). The rows' depth "is not heard:
  the room places its sources across the stage only" (`src/choir.cc:415-416`).
- [note] (low) `research/gm_compare.md`, 53 (2026-11-20): "Speaks later (onset 314 ms vs 107-186)". Its pitch
  scatter of 6 c a seat "is a guess ... should be tuned by ear" (`research/choir.md` 12 item 1). Cost: 17.6 %
  of a core for 24 singers dry (`test.log` line 1083).

#### voice-oohs (GM 54)

The same choir as a row of settings: the women lead on [u], the men only below C4, softer and breathier
(`src/choir.cc:38-45`). Only what differs:

- [code] (medium) **[fixed 2026-12-03: the choir's key rows never reached it. Its keys go from `Ensemble::choirKey` to its singers' lungs and past the ensemble's key gains (`velocityGainDb`, `velocityRemap`), so `-play` sounded the same with `PJ_NOGMKEYS` (voice-oohs C4 and E5: -25.3 and -8.5 dB either way; after: the miss 5.2 -> 1.4 dB rms, the choir's 0.9) and every fitting round, seeing no change, pushed the rows further to the limits. Now each singer adds its variant's row at the note it sings, in a file only, as the ensemble says (`SingerPlayer::setKeyRows`, src/choir.cc). The two rows (choir, voice-oohs) refitted from the voices' own shapes measured with the table off: the choir's spans 3.9 dB, voice-oohs' 17.5 (+8.8 at C#4 where the men drop out, -8.6 at D#5 where the women's top opens), inside the limits. The programs 85 and 91 measured pajupilli's voice-lead and choir-pad, but `tools/gmcompare.py` named each row for the first font's instrument, so their rows went to the synth voices that lost those programs (lead-voice, pad-choir); it names them for what pajupilli plays now (only these two differed). choir-pad's row added from its own shape (14.4 dB of span; the miss after it 1.4 dB rms). voice-lead gets none: in a file it is the lead singer (src/jazzsinger.h), with its own trims; the choir's few singers sing it only with `PJ_SINGER=0`. The lead-voice and pad-choir rows stay for those synth voices, but a full `--emit` would now drop them (no program measures them)]** The level steps where the men drop out. `src/gmkeys_data.h:63`: +10.0 dB (the ceiling) on
  keys 59 to 61 and -10.0 dB (the floor) from key 73 up. `research/gm_compare.md`, 54: "Uneven over the keys
  ... Above C4 the men drop out (a DELIBERATE split), but the level then jumps there".
- [code] (low) Its tuning check is looser than the choir's (12 c against 10, four notes:
  `tools/test.py:5745-5749`).
- [note] (low) The slow start that the comparison found (attack 774 ms) was mended in the variant
  (`src/choir.cc:40-44`); `test.log` line 1088 has half level at 217 ms.

#### choir-pad (GM 92)

The same choir again: a soft, half-hummed [ʊ] to [u], slow in and out (`src/choir.cc:46-49`).

- [note] (medium) Its level is set by hand and not heard: +18.0 dB in `src/levels_data.h:140` and +5.4 dB in
  `src/gmlevels_data.h:110`, after it stood 31 dB under the SoundFonts (`research/gm_levels.md:21`).
  `TODO.md:78`: "To be heard".
- [code] (medium) The hum is a filter after the singer, not a nasal tract: one pole at 270 Hz, a zero
  sliding to 1 kHz, a low-pass and a level (`src/hum.h:1-27`); the note gives the cost of a nasal line as the
  reason.
- [code] (low) No check in `tools/test.py` names it, it has no row in `src/gmkeys_data.h` or
  `src/velgain_data.h`, and `MANUAL.md:3336` still lists `pad-choir` as the pad of GM 92. **[corrected 2026-12-03: `choir-pad`, its fallback `pad-choir`]**

#### voice-lead (GM 86)

Two instruments under one name. In `-play` a scat singer on the copy of the owner's speech synthesizer
(`src/jazzsinger.cc`, `src/puhuja`): physical folds held in tune by a learnt tension map and a pitch
controller, nine voices, syllables planned from the part, rendered phrase by phrase ahead of time. Live,
and with `PJ_SINGER=0`, up to four of the choir's singers on "ah" (`src/choir.cc:50-53`). Much of the
singer was set by the owner's ear, dated in the code; those choices are not listed.

- [code] (high) **[gone, checked 2026-12-03, see 2.8]** The speech synthesizer's default frication noise is a home-made generator: add, rotate and
  xor steps on a 64-bit word (`src/puhuja/line.cc:297-304`), against the project's rule. The proper one
  exists behind `LINE_NOISE_RNG` and is off. The comment adds that the old form's output "lies in [-2, 0)
  (mean -1.12 ...): harmless while every consumer is high-passed, but a thump on each fricative on a path
  that is not" (`src/puhuja/line.cc:291-293`). Open in `TODO.md:95` and in `src/puhuja/CHANGES.md`
  ("to be replaced when it can be judged").
- [note] (high) **[fixed 2026-12-03: practised again on the speech model as it is (30 min, 12 jobs). Before trimming its notes miss as before (3.6 c, 6.2 dB mean): the model's updates hardly moved the singing. The practice's own noise moved some edge notes (the mezzo's G#5 to +79 c); each note and way kept the better of the two practices by its result: notes now 1.26 c and 0.69 dB off on average (were 1.67, 0.85), the ways' arrival 16.4 c (16.9). `lead_singer` passes. A few notes still fail in both (worst 127 c, 18 dB)]** What the singer practised is older than the voice it sings with. The speech model's
  parameters were replaced on 2026-11-28 (120 defaults), 11-30 (15) and 12-01 (22); each entry in
  `src/puhuja/CHANGES.md` ends alike: "The singers have not been measured or heard with it ... their
  practised data was learned before it" (`src/singer_data.h`).
- [code] (medium) One voice, notes only. "Of the notes beginning together the highest; a note ends where
  the next begins" (`src/jazzsinger.cc:485`), so a chord on the part loses all but its top. The part is
  read as notes with the director's cues (`src/jazzsinger.h:128-147`); pitch bend, channel pressure and the
  controllers have no field there. A file's words are not read (no lyric event is handled in
  `src/midifile.cc`; its reader takes tempo, key, metre, text and names at lines 257-268, not lyric events): it always scats. Notes outside the chosen voice are moved by octaves
  (`src/jazzsinger.cc:686-687`).
- [note] (medium) The pitch of physical folds: `src/puhuja/CHANGES.md`, "the plain closure" (2026-11-29): for
  the three low men "pitch misses larger (worst tenth 32-35 -> 40 c)"; the tenor's worst tenth 34 c with the
  thickening. The owner heard and liked those low voices, and `research/tenor_rasp.md` (H25) shows the
  measure itself misreads low voices by about 9 c, so this is a figure to know, not a verdict.
- [note] (medium) `research/tenor_rasp.md`, "Still open": the beginning of a note (cycles irregular by 5 % in
  the first 60 ms with the shield, 2.5 % without for the tenor, against the soprano's 1 %), period doubling
  under C4, the tension map's rough places, the resonators after the voice, the next consonant beginning
  too early. Of the 25 hypotheses nine are marked open and seven only partly tested.
- [code] (medium) Two patches around the folds, both chosen by ear. The soprano and the coloratura have
  the folds shielded from 75 % of the mouth's sound pressure under 5 kHz, because "the folds broke into a
  rough swing a semitone flat, which no mass, closure or breath cured" (`src/jazzsinger.cc:212-229`). And
  resonators after the voice on the third and fifth partials, and on the scale's semitones, do what the
  tract model has no control for (`src/jazzsinger.cc:1740-1760`); both at the owner's request.
- [note] (medium) Never judged by ear, by `src/puhuja/CHANGES.md`'s own "Judged by" lines: the tension map
  ("not yet by ear"), the larynx setting ("values to be set by ear"), a register entry ("Not yet judged by
  ear"), the new generator's draws ("Not yet measured or heard"); `PJ_SINGER_EAR_HZ` is "not heard by anyone
  yet, so it is off" (`src/jazzsinger.cc:173-179`).
- [code] (medium) **[fixed 2026-12-03: `lead_singer` in tools/test.py sings a line (since b254bf9); MANUAL has a section "The lead singer" and the leads' table names `voice-lead` for GM 86. The level rows still missing]** No check in `tools/test.py` sings it, and `MANUAL.md` does not mention it (no "PJ_SINGER",
  no "voice-lead"; line 3330 still gives GM 86 to `lead-voice`). It has no row in either level table
  (`TODO.md:80`: "sits right (+0.1 dB)").

#### synth-voice (GM 55)

A patch of the analog lead synthesizer: a narrow pulse and a ramp through four band-pass formants that
"sing" a stop and a vowel at each attack from fixed tables (`src/lead.cc:266-271, 1124-1160`).

- [note] (low) `research/gm_compare.md`, 55 (2026-11-20, not checked since): "Darker when played harder
  (-1.11 ERB vs 0..-0.3): probable FAULT".
- [inferred] (low) Velocity is all gain: its row in `src/velgain_data.h:105` spans 38.2 dB of the curve's
  40.0.
- [code] (low) The vowels are four fixed formant rows "between a man's and a woman's", scaled by the pitch
  to the power 0.1 (`src/lead.cc:1131-1147`): a formant synthesizer by design, not a tract.

#### lead-voice and pad-choir (no program reaches them)

`lead-voice`: the same formant bank without the syllables. `pad-choir`: three of the choir's singers a
key with the older spoken vowel rows (`src/lead.cc:204-209, 308-313`).

- [code] (medium) Both lost their programs to `voice-lead` and `choir-pad` (`src/midifile.cc:353-354`) and
  play only by `-inst` or `-reinstrument`. The documents and tables still say otherwise: `MANUAL.md:3330,
  3336`, and the rows in `src/gmkeys_data.h:100, 106` are labelled GM 86 and GM 92.
- [note] (low) `pad-choir` (2026-11-20): "Far too bright and thin ... FAULT. [The] singers on a pad should
  not peak near 4-5 kHz"; `research/choir.md` 1.3: its "/a/ is too open and too front for a choir". Not
  mended there; the choir got refitted rows of its own instead. `lead-voice`: "Late in a phrase (65 vs
  -1...10 ms): probable FAULT".

#### Across the family

- [inferred] (high) On the brass, velocity is mostly a gain. From `src/velgain_data.h` (the span of each row
  against the General MIDI curve's 40.0 dB between velocities 8 and 127), the instruments' own change is
  about: tuba 1.4 dB, trumpet 8.0, muted trumpet 9.5, trombone 10.5, horn 16.1 (with its bell shelf),
  brass section 18.7. The calibration's dynamic ranges above say why. The choir has no row: its lungs
  follow the key (`src/choir.cc:252`).
- [code] (high) The brass stand on a start-up calibration per note (lips, breath, fingering, softest and
  loudest dynamics; `src/calibrate.cc:320-398`), kept in `~/.cache/pajupilli` keyed on the binary. A note it
  cannot find is left at defaults and stays silent or wrong (the horn's G2). The ear that trims a held note
  reaches 0.8 % of the lips' tension because "at 2 % a horn's ear ran away 35 c flat on E4"
  (`src/hornplayer.cc:450-455`).
- [code] (medium) **[partly fixed 2026-12-03: two of the six never heard their rows, which is why they ran to the limits. voice-oohs (see its entry) and the brass section: its seats' gains asked `velocityGainDb` with no key (src/brasssect.cc), so `-play` sounded the same with `PJ_NOGMKEYS` (-41.0, -31.6, -24.3 dB at D3, D4, D5 either way). Now each seat asks at the note it plays (`PJ_BRASS_KEYROWS`, 0: as before); the row refitted from the section's own shape, measured with the table off: 26.6 dB of span (a lone low key's unison far under a high one's), so a wide row as the ocarina's, -24.6 .. +2 (KY_WIDE), the level's trim raised by the 11.1 dB it was shifted (-2.2 -> 8.9; its level's miss -12.3 -> -12.2, unchanged as meant). Then 4.6 dB more (13.5): heard, a unison key read 3.6 dB under the trumpet where the check asks 1-3 over, and the fonts' comparison had it 4.8 dB under the others' usual miss. The suite's balance check now reads four keys +4.1 dB over one (asks 5-9; the chord's upper notes lower on the row) and velocity 40 -> 127 16.8 dB (asks 10-16; the +6 dB cap had squashed the top while the row stood at +10): left for the ear. The key's miss 7.8 -> 2.2 dB rms, what is left alternating key to key (the voicings). The trumpet, trombone, horn and tuba do hear theirs: open as below. Not heard]** The per-key table fitted to SoundFonts stands at +-10 dB for the trumpet, trombone, horn,
  tuba, brass section and voice-oohs (`src/gmkeys_data.h:63-71`). The owner's rule is that the ear outranks
  these metrics, so the finding is only this: the correction asked is larger than the table gives, and for
  the brass the breath's f^1.45 law is the named cause.
- [code] (medium) Controllers in `-play`: pitch bend is a lip bend of about 30 c on the solo brass, 200 c on
  the choirs, per player through the notes in the section, nothing on the lead singer; the bend range is
  never read. Channel pressure is the breath (`src/midifile.cc:7595-7597`). The mod wheel reaches none of
  them (`src/midifile.cc:7579-7585`). Expression (CC 11) is a fader, and the breath too only in the section.
- [code] (medium) **[fixed 2026-12-03: the horn, the trombone and the tuba too, by the same plan on their own air (x1.0, x1.5, x2.1 the trumpet's at a key; `PJ_BRASS_BREATHS`): a 64-note trombone line, 8 breaths, the least left 25 %. `volume_lines`, `brass` pass. The reeds and flutes still not. Not heard yet]** Only the trumpet and the muted trumpet take planned breaths (`src/midifile.cc:1537`).
  `Breathing.md` 10: "Not done: ... trombone, horn, tuba"; 4.3: "The horn player's pressure has no memory
  ... The thirtieth note of a breath gets what the first would".
- [note] (medium) The volume lines are on by default for the winds, brass and choir, and the last commit
  that touched them says "the pieces with the lines on not yet heard" (commit 34e9ad9).
- [code] (medium) The brass tests are lenient where the model is weak: one note in five may be over 10 c,
  the horn may lose a tenth of its notes, held notes are checked only "above the notes that do not speak",
  the waveguide may differ from the design tool by 15 c, and the fuzz run has no limit on the peak
  (`tools/test.py:766-768, 783, 825`; `src/main.cc:217`).
- [code] (low) Rule check. Random numbers: every source I read draws from `Rng` (the players, the section,
  the singers, the scat singer's lots at `src/jazzsinger.cc:415-417`), but for the one generator in
  `src/puhuja/line.cc`. Waveforms: the choir's drawn glottal pulse keeps the period by its phase and the
  radiated sound is the lip flow's derivative (`src/singer.cc:420-423`), so no DC; nothing else in these
  sources draws a waveform. The synth patches' oscillators I did not check.

#### Not looked at

- `src/lead.cc` and `src/clockosc.h` beyond the five patches' definitions and the scat formants: the
  circuit, its polyphony, its bend and knobs belong to the leads' reader.
- `src/jazzsinger.cc` in full (2849 lines): I read its header, the voice settings, the score reading and
  searched the rest; the syllable planner and the practice were not read line by line. `src/singer_data.h`
  and `src/slur_data.h` only counted.
- `src/puhuja` itself, beyond `CHANGES.md` and the noise generator in `line.cc`.
- `src/voice.cc` beyond a search; `src/slurs.cc`, `src/breathplan.cc`, `src/performer.cc` only in part.
- `tools/brass.py` and `tools/slurs.py`; `research/brass_section.md` sections 1 to 10; `research/horns.md`
  sections 1 to 8.
- The brass section's part of `test.log`: the measuring process had not reached it when I read (1090 lines).
- Nothing was heard, and nothing here says how any of it sounds.

## 11. Woodwinds

### 11.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| soprano-sax | A3..A5 | -0 (A5) | 7 | 12/12/12 | 1.05/1.06/1.03 | 13 | -4 | 0.20 | 0.20 |
| alto-sax | D#3..F#5 | +2 (F#3) | 15 | 9/9/12 | 0.93/0.93/1.20 | 16 | -5 | 0.23 | 0.26 |
| tenor-sax | A2..C5 | +2 (A2) | 9 | 10/12/10 | 1.01/1.00/1.04 | 26 | -7 | 0.22 | 0.33 |
| baritone-sax | D#2..F#4 | +11 (C3) | 9 | 13/14/14 | 1.06/1.06/1.05 | 32 | -10 | 0.32 | 0.33 |
| oboe | D#4..C6 | -1 (A5) | 8 | 9/12/11 | 1.00/0.91/1.09 | 20 | -32 | 0.31 | 0.31 |
| english-horn | D#3..F#5 | +1 (F#5) | 9 | 10/10/17 | 1.02/1.02/1.46 | 9 | -6 | 0.46 | 0.46 |
| bassoon | C2..F#6 |  | 4 | 13/10/9 | 1.08/1.01/0.99 | 15 | -4 | 0.62 | 0.68 |
| clarinet | C3..A5 | -11 (F#4) | 7 | 10/10/12 | 1.28/1.26/1.16 | 18 | -2 | 0.71 | 0.83 |
| piccolo | D#5..A7 | -1 (A7) | 19 | 12/12/12 | 0.95/0.95/0.94 | 6 | -4 | 0.41 | 0.75 |
| flute | C4..C7 | +29 (C7) | 18 | 12/12/12 | 1.12/1.09/1.02 | 17 | -9 | 0.46 | 0.46 |
| flute-c | C4..C7 | +29 (C7) | 27 | 12/12/12 | 1.10/1.08/1.03 | 16 | -12 | 0.11 | 0.15 |
| alto | A3..A5 | -1 (C4) | 21 | 12/12/12 | 1.05/1.03/1.00 | 25 | -9 | 0.18 | 0.18 |
| bass | C3..C5 | +1 (D#3) | 29 | 11/12/12 | 1.00/0.99/1.00 | 48 | -8 | 0.16 | 0.26 |
| baroque-flute | D#4..A6 | +10 (A6) | 7 | 11/11/11 | 1.01/1.01/1.01 | 13 | -5 | 0.45 | 0.59 |
| soprano-recorder | F#3..C7 | +17 (A4) | 6 | 10/10/10 | 1.00/1.00/1.02 | 30 | -24 | 1.11 | 1.29 |
| soprano-recorder | C5..C7 | +6 (C7) | 3 | 10/9/9 | 1.00/1.00/1.00 | 6 | -7 | 1.57 | 1.74 |
| alto-recorder | F#4..F#6 | +1 (C5) | 11 | 10/10/9 | 1.00/1.00/1.00 | 11 | -5 | 1.16 | 1.80 |
| tenor-recorder | C4..C6 | -8 (C6) | 11 | 10/9/10 | 1.00/1.00/1.00 | 20 | -23 | 1.30 | 1.45 |
| bass-recorder | F#3..F#5 | +1 (A4) | 1 | 10/10/10 | 1.02/1.01/1.00 | 31 | -18 | 1.34 | 1.34 |
| panflute | C3..C7 | +11 (C6) | 32 | 9/11/11 | 0.94/0.93/0.95 | 16 | -12 | 0.44 | 0.45 |
| bottle | D#3..C8 | +11 (C6) | 49 | 4/10/12 | 1.11/1.00/0.99 | 7 | -20 | 0.33 | 1.98 |
| shakuhachi | D#4..A6 | -54 (D#4) | 27 | 12/13/13 | 1.00/0.99/1.00 | 41 | -14 | 0.73 | 1.25 |
| whistle | D#5..A6 | +6 (F#6) | 9 | 9/10/9 | 1.00/1.00/1.00 | 10 | -4 | 0.57 | 1.23 |
| ocarina | A4..D#6 | +10 (C6) | 17 | 10/10/10 | 0.99/0.98/1.00 | 4 | -3 | 0.56 | 0.68 |
| bagpipe | A1..A5 | +2 (D#3) | 30 | 29/1/-2 | 1.56/0.87/0.77 | 19 | -1 | 0.14 | 0.23 |
| shehnai | C4..D#5 | -14 (F#4) | 21 | 10/9/13 | 1.00/1.00/1.14 | 9 | -13 | 0.36 | 0.77 |
| duduk | A3..C5 |  | 5 | 10/9/15 | 1.00/1.00/1.20 | 20 | -4 | 0.25 | 0.28 |
| shawm | D#4..C5 |  | 7 | 11/11/11 | 1.03/1.03/1.03 | 11 | -3 | 0.60 | 0.90 |

- **alto-sax**: steps between neighbours: F#4 to A4 -7 dB, A4 to C5 +9 dB, D#5 to F#5 -13 dB. **[2026-12-03, a pitch scan of the four saxes in `-play` (every key at v64 and v100, dry): off by more than 8 c, open: the alto's Db3/D3 +13 and E5 +27; the tenor's B4 +60 (learned so: its written C#6 fingering +67 c passive; **fixed**: the 6th key up and the 8th down, `oxxxxoxxxoxoxoxooxoxoo`, found among every one or two keys changed (most of 254 calibrate within 2 c), -1..+1 c at v40..v110 in `-play`, level with C5); the soprano's B3 -17..-23, F5 +41 at v100, G5 +13, B5 -11..-15, C6 +30 (was -98); the baritone's lowest octave +9..+33 (C#2 to G#2, and C3), F4 +20 at v100. The level steps above lie inside 6 dB now but for the tenor's C5 (fixed)]**
- **tenor-sax**: steps between neighbours: D#4 to F#4 -7 dB, F#4 to A4 +6 dB; C5 in the room, lines on: a harder key softer: 40 to 64 -3 dB; velocity does not move the spectrum's centre (within 5 % at C3, C4, C5). **[2026-12-03, its C5-C#5 hole: in `-play` the tenor's C5 sounded its low octave (-37 c read on the octave: a hole of 12 dB), C#5 now and then too. The calibration knew: 4 of 6 of its wandering players broke C5 at the best of its four lip dampings. Two more dampings where the four leave a note broken (x2.0, x0.65; `PJ_CALDAMPMORE`, 0 off): C5 at x2.0 breaks for none, plays +1..+2 c at v64-v110. With it the oboe's B5 +25 -> -1 c at v64, the shehnai's F#4 +31/-107 -> 0, the shawm's D#4 -26/-33 -> +1 (at v110 -2 -> -16), the soprano's C6 from -98 c (another state) to +30; no other reed note moved; tests pass. C#5 open: the calibration's six wanderers all hold it, yet in `-play` a first note or a note after another breaks to its low register (265 Hz) by turns: what `-play` meets that the trials do not is not found (not the scoops, the practised starts, the key rows, the volume lines, the seed in `-seq`). Not heard]**
- **baritone-sax**: off by 10 c or more: C3 +11; steps between neighbours: C4 to D#4 -7 dB, D#4 to F#4 +8 dB; start uneven over the keys: 11 to 88 ms (latest D#1); a 60 ms note is 10 dB under a 1 s note.
- **oboe**: start uneven over the keys: 10 to 151 ms (latest C4); a 60 ms note is 32 dB under a 1 s note.
- **clarinet**: off by 10 c or more: F#4 -11; steps between neighbours: F#5 to A5 -6 dB. **[F#4 in tune in `-play` (-1..-3 c at v40..v120). Its top note fixed 2026-12-03: written C6 (sounding Bb5, 82) did not sound in its register at the lips' plain damping and was given up ("does not sound in its register", played an octave down or +8..+101 c); the calibration's other dampings were tried only for a note that sounded and broke. A reed note that does not sound at all now goes on to them too (`PJ_CALSILENTDAMP`, 0 off): it speaks at x0.8, +23 c learned, and plays +4..+6 c at v40..v120 in `-play`, level with its neighbours (-25..-20 dB). No other reed's failures changed. Every fingering one or two keys from its own (191) at best +-18 c: kept. (`PJ_TRYFINGER` takes the sounding key: written 84 is "82=")]**
- **piccolo**: steps between neighbours: C7 to D#7 +7 dB.
- **flute**: off by 10 c or more: C7 +29; steps between neighbours: F#6 to A6 -7 dB, A6 to C7 +7 dB. **[C7 and B6 fixed 2026-12-03: the calibration read a Boehm flute's mixture of two states as in tune (the bisection of the lips stops on the boundary between a sharp state and a jump down, where YIN reads a pitch between them: C7 "0 c" at clarity 0.62-0.82 that played +38, B6 "0 c" that played +8..+15). A trial whose spectral peak lies more than 15 c from YIN's pitch is now not the note (src/calibrate.cc tryNote, `PJ_CAL_MIXC`, 0 off; every flute, duct and end-blown pipe, `PJ_CAL_MIXALL=0` the Boehm flutes only: elsewhere only the baroque flute's A6 moved, +10 -> +8 c in `-play`, and the whistle's 89 loudest dynamics 0.90 -> 0.75; a clarity threshold could not tell: the piccolo's clean A7 reads 0.80-0.87); `PJ_TRYDUMP=DIR` writes each trial as `PJ_HELDDUMP` does. On the honest calibration a search over every fingering one or two keys away: C7 `xxxoooxoxxxooxoo` (breath x1.45, clarity 0.99) and B6 `xoxxooxxxoxooxoo`, both within 1 c from v40 to v120 in `-play` (before +28..+39 and +8..+15). C7 4 dB over Bb6 at v90, as a flute's top is. The piccolo keeps the old B6 (the new one does not speak there); its C8 by the new C7 is in tune (0..-7 c, was -16..-24) but 9 dB quieter: open. No other note of the flutes moved (all 74 flute notes in `-play` within 8 c). Not heard]**
- **flute-c**: off by 10 c or more: C7 +29; steps between neighbours: F#6 to A6 -10 dB, A6 to C7 +11 dB; start uneven over the keys: 1 to 66 ms (latest C2); a 60 ms note is 12 dB under a 1 s note. **[C7 fixed with the flute's, 2026-12-03]**
- **alto**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **bass**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); starts late: median 48 ms; start uneven over the keys: 27 to 159 ms (latest C2).
- **baroque-flute**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **soprano-recorder**: off by 10 c or more: F#4 +16, A4 +17, D#5 +14, F#5 +14, A5 +16, D#6 +12; velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); start uneven over the keys: 3 to 132 ms (latest F#3); a 60 ms note is 24 dB under a 1 s note. **[the pitch is the survey's (2026-12-03): `-note`/`-seq` have no listening player, and a duct flute's breath raises its pitch (A5 -4/+12/+35 c at -dyn 0.3/0.5/0.8); through `-play` the soprano, the alto and the tenor play A5 at v40/90/120, C5, C6, E5, G5 within 1 c]**
- **soprano-recorder**: velocity moves the level by under 10 dB (10, 9, 9); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **alto-recorder**: velocity moves the level by under 10 dB (10, 10, 9); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **tenor-recorder**: steps between neighbours: A5 to C6 -10 dB; velocity moves the level by under 10 dB (10, 9, 10); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); a 60 ms note is 23 dB under a 1 s note.
- **bass-recorder**: velocity moves the level by under 10 dB (10, 10, 10); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); start uneven over the keys: 14 to 133 ms (latest F#3); a 60 ms note is 18 dB under a 1 s note.
- **panflute**: off by 10 c or more: C6 +11; start uneven over the keys: 2 to 164 ms (latest F#3); a 60 ms note is 12 dB under a 1 s note.
- **bottle**: off by 10 c or more: C6 +11; steps between neighbours: F#3 to A3 +18 dB; 25 dB or more under the median (silent or nearly): C1, D#1, F#1, C2, D#2, F#2, A2, F#3; start uneven over the keys: 5 to 156 ms (latest A3); a 60 ms note is 20 dB under a 1 s note.
- **shakuhachi**: off by 10 c or more: D#4 -54; steps between neighbours: D#4 to F#4 -9 dB, F#4 to A4 +10 dB, C5 to D#5 -11 dB, F#5 to A5 +6 dB, C6 to D#6 +17 dB; velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); starts late: median 41 ms; start uneven over the keys: 5 to 137 ms (latest D#3); a 60 ms note is 14 dB under a 1 s note.
- **whistle**: velocity moves the level by under 10 dB (9, 10, 9); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **ocarina**: C5 in the room, lines on: a harder key softer: 40 to 64 -3 dB; velocity moves the level by under 10 dB (10, 10, 10); velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **bagpipe**: steps between neighbours: C2 to D#2 +6 dB, D#3 to F#3 +19 dB; start uneven over the keys: 13 to 178 ms (latest C2); a standing offset of -65 dB re full scale in the room.
- **shehnai**: off by 10 c or more: F#4 -14; steps between neighbours: D#4 to F#4 -15 dB, F#4 to A4 +12 dB, A4 to C5 -6 dB, C5 to D#5 -10 dB; a 60 ms note is 13 dB under a 1 s note.
- **shawm**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).

**Reading the table.** The recorders' 9 to 10 dB of velocity range and equal level are the owner's decision. Open by the meter: the oboe's 60 ms note 32 dB down and start 10 to 151 ms; shakuhachi D#4 54 c flat (F4's 24 c is on record; this key is a minor third lower) with steps of 9 to 17 dB between neighbours; the flute's C7 29 c sharp; soprano recorder (GM 75) 12 to 17 c sharp on six keys from F#4 to D#6; the bottle silent on eight low keys and +18 dB from F#3 to A3; bagpipe +19 dB from D#3 to F#3; saxophones' steps of 7 to 13 dB between neighbouring keys; shehnai's steps of 10 to 15 dB.

### 11.2 Read in the sources and the notes

Read 2026-12-02. Sources: `src/flute.*`, `tube.*`, `reed.*`, `reedplayer.*`, `player.*`, `windplayer.h`, `performer.*`,
`calibrate.*`, `designs.cc`, `instruments.cc`, `drone.h`, `voice.cc`, `ensemble.cc`, `midifile.cc` (parts), `tools/instruments.py`,
`tools/design.py`, `tools/test.py`, `tools/linemap.py`, and the notes named under each finding.

Runs made with the scratchpad binary (all without `-o`; the calibrations came from the cache, under a second each):
`-inst X -cal` for shawm, shehnai, oboe, tenor-sax, bassoon, english-horn, flute; `-inst nosuch`; `-inst bottle -fuzz 20 2`.
"The suite's log" below is the other process's `/tmp/claude-1000/-home-jyrki-pajupilli/6a20e2f1-4ff6-46fe-b051-108c034ff18e/scratchpad/weak/test.log`
of this session; I cite it and did not run the suite.

A note printed by `-cal` is a sounding MIDI key. "Dynamics" is the player's 0 (pp) to 1 (ff) scale; "softest" and "loudest" are what
the calibration found the note to hold.

#### flute (GM 74), flute-c
A measured student concert flute (bore and 17 holes from Dickens' measurements, `src/flute.cc:28-59`), a jet-drive excitation on a
waveguide bore, a player with lungs, glottis, tongue and lips; every note calibrated at start.
- [run] (high) **[partly fixed 2026-12-03: the calibration lets the lips come forward as the breath falls (the jet's length x (breath / mezzo-forte's)^(s/2), s 0.5 or 1, learned per note, `Calibration::jetSoft`, `PJ_CALSOFTJET`; only where the note then also holds when held): softest 0.05 for D5 to C7 except D#5, A6, B6 (0.50: the soft jet broke them held, kept as before) and D6 (0.20). A velocity-24 line E5..E6 2 dB softer, in tune. Not heard yet]** Above D5 the flute has no soft playing. `-inst flute -cal`: softest dynamics 0.05 for B3 to D5, then 0.50 (D#5),
  0.25, 0.25, 0.15, 0.35, 0.45, 0.35, 0.45, 0.50, 0.45, 0.45, 0.50 (E5 to D6) and 0.35 to 0.50 for every note D#6 to C7. The player clamps the
  dynamics there (`src/player.cc:585`), so a soft key in the second and third octave is blown no softer than that and turned down
  by the gain table (see "Across the family").
- [run] (high) **[read again 2026-12-03, the current binary the same (E6 x1.45 +8 c, G#6 x2.00 +15, C7 x1.70 +38, the others at jet x0.70-0.90 within 11 c): the three outside the range are the Boehm flute's own awkward notes, E6 the reason the split-E mechanism exists, G#6 and C7 hard on a plain flute too [memory, not checked against a source]. Not a fault of the model as such; the breath law above the second octave not checked against a player's measured pressures]** The third octave is reached outside a player's range. `-cal`: E6 +8 c at breath x1.45, F#6 +11 c, G#6 +15 c at
  breath x2.00, C7 +38 c at breath x1.70 (E6, G#6 and C7 are printed as "breath outside a player's range"); D#6, F6, F#6, G6, A6, A#6, B6
  need the jet at x0.70, the calibration's last resort (`src/calibrate.cc:652-655`); the lips sit at 1.8 to 2.5 mm uncovered
  (A6 3.2 mm).
  The suite accepts 40 c for D6 to C7 (`tools/test.py:60-83`; the log: worst 38 c).
- [note][code] (high) **[measured 2026-12-03, unchanged: dynamics 0.1 -> 0.9 give 4.5 dB at C4, 3.7 at C5, 3.6 at C6 (0.8-1.6 s, -inst flute -note -dyn); the colour moves more: the partials above the fundamental +6.9 dB against it at C4, +3.2 at C5, none at C6. The velocity table carries the rest as a gain]** The model's own dynamic range is small. MANUAL.md "Status": "the dynamic range is still small (C4 pp -> ff:
  3 dB) and the low register's odd harmonics are now weak". Still true by the tables: `src/velgain_data.h:40` gives the flute
  -33.5 dB at velocity 8 and +4.2 at 127 where the General MIDI curve wants -35.0 and +5.0, so the model itself supplies about 2.3 dB
  of the 40; `src/midifile.cc:152-155` says "the flute's ~4 dB a unit" of the director's 20. Expected: loud and soft differ in level
  far more than in colour.
- [run] (medium) **[found and fixed 2026-12-03]** Holes in the held level along the compass (`-inst`, velocity 80, 0.5-1.1 s):
  the flute's A6 -30 dB between -16 and -24 (also its softest dynamics 0.50), the bass flute's D6 9 dB, the piccolo's written
  D6 7 and A#6 10, the flute's D5 and the alto's D6 4 dB under their neighbours. The calibration does not cause them (every jet
  length gives the same level within 1 dB, `PJ_CALLEVDEBUG` in a scratch build); the fingerings do. **The A6 now hole 12 closed
  (xxoxxxoxoxxxoooo, from a search of every one- and two-hole change: the next resonance 410 c away instead of 184): -20 dB,
  +1 c, soft from 0.05, the same table for the whole family (the alto's A6 -19 -> -9, the piccolo's -18 -> -24); tuning,
  family, slur_stability, register_map, joins, woodwinds pass. The piccolo's written A#6 its own fingering (holes 7 and 9
  closed, `PJ_PICC_BB6`): -29 -> -19 dB between -24 and -19, -16 -> -2 c, and with its E6 (above) the family test's third octave
  worst 16 c -> 2 c. The vented D5s and D6s (the bass's D6 9 dB, the piccolo's written D5 4-7 dB) left: no fingering found
  louder, and a flute's vented D5 and D#5 are veiled and a little weaker on the real instrument too. `PJ_TRYFINGER` now reaches the Boehm flutes too**.
- [run] (medium) One slur fails the suite now: F#5 to G5 at dynamics 0.2, level wobble 22 %, 5 frames in another register
  (flute-c: 26 %, 15 frames). The suite's log lines 11 and 21; the check is `tools/test.py:90-108`. **[gone, rechecked 2026-12-03: 2 % and 1 %, no frame off, on both; slur_stability and family pass]**
- [code] (medium) Patches inside the jet, each with its comment: the jet's displacement drive is high-passed at 100 Hz because
  without it "the jet's mean aim and the window flow formed a slow loop that pumped the tone at ~7 Hz" (`src/flute.cc:641-647`); the
  swing is held by an envelope gain limit of 2 jet widths (`:91`, `:592-602`) and then by a tanh at 3 mm "for safety" (`:97`, `:609`);
  the jet's delay is bounded to 2 .. 2044 samples (`:537`). PLAN.md "2026-11-12 steps 2 and 3" still lists "faint octave islands at
  ~x0.3 breath" as open. Not checked by a run.
- [code] (medium) The flute family is the only one without the nonlinear tone-hole losses the other woodwinds have
  (`src/tube.cc:146-149`: "the flute family is calibrated without them"). MANUAL.md calls that loss "what makes a register vent work".
- [note] (medium) No measured target for the tone. PLAN.md "D3": the spectrum targets of `tools/timbre.py` "are my estimates";
  there is no timbre group in `tools/test.py`. The jet's breath noise gains and the edge hiss (`PJ_NOISE` 0.3, `PJ_TURBIN` 4,
  `PJ_EDGE` 4, `src/flute.cc:77-93`) are set numbers, not derived.
- [note][code] (medium) Missing techniques, recorded as "Not yet" in MANUAL.md "Status": harmonics, whistle tones, multiphonics,
  other trills than the nine on the trill keys (`src/player.cc:33-43`), the look-ahead mode. Also not in the player: double tonguing
  on the Boehm flutes (the "t-k" syllables are the pan flute's only, `src/player.cc:188-198`, `:464-465`), sing-and-play, jet whistle, tongue
  ram (research/playing_techniques.md section 3 lists them as recipes; no code for them found by grep).
- [code] (low) Keywork simplified: no split E, no C# trill key, the gizmo not used, the open-hole (perforated) keys present but
  never half-covered or slid (research/keywork.md 361-367; `src/flute.cc:41-59`). The G#4 duplicate holes 0.5 mm apart share a cell.
- [code] (low) Pitch bend is the lips' roll: the uncovered width x e^(+-0.3) for the whole wheel (`src/player.cc:620`), whatever
  bend range a file sets (no RPN handling in `src/midifile.cc`; the bend reaches the player as -1 .. 1 at `:7598-7602`). PLAN.md
  records "the joystick bends only +-10-25 cents".

#### piccolo (GM 73)
The concert flute resized: lengths x0.5, the bore x0.55, the embouchure x0.707, a D foot, at 96 kHz.
- [code] (high) Not a piccolo's bore: "here a cylindrical-bore piccolo with the flute's head taper" (`src/instruments.cc:66-69`),
  the flute's hole pattern scaled, the foot's end "fitted with -imp". An orchestral piccolo has a cylindrical head and a conical
  body. Expected: the upper registers' tuning and tone are a small flute's.
- [note] (medium) Slurs still land in another register: 68 of the surveyed slurs after practice (83 before), by far the most of
  the flutes (the flute 2 of 1970). research/slurs.md section 15.
- [note] (low) C8 does not speak; "the piccolo's third octave is bright" is listed as open in PLAN.md "Added 2026-11-12, piccolo,
  alto flute, bass flute". The C#6-D#6 trill is switched off for it (`src/player.cc:40`); its trill notes are -27 .. +1 c (same note).
- Otherwise as the flute (the suite's log: tuning worst 2 c to C#6, 25 c above).

#### alto, bass (the alto and bass flutes)
The concert flute resized (x1.3348 and x2 in length, bores 26 and 35 mm), at 36 and 24 kHz.
- [code][note] (high) Short compass at the top: `alto` ends at written E6 (sounding B5), `bass` at written D6 (sounding D5)
  (`src/instruments.cc:73-74`), because "the alto and bass third octave runs 25-100 cents sharp at the lip-coverage limit" (PLAN.md,
  same section). Notes above are folded down an octave in a pool of one kind (`src/ensemble.cc:303-317`). **[alto fixed 2026-12-03: its cork 1.5 x the flute's scaled (`PJ_ALTO_CORK`) brings the third octave's resonances down to the second's (they stood 35-60 c over them); its E6 on its own fingering (hole 9 closed, `PJ_ALTO_E6`: the flute's stayed 11-20 c sharp at any cork). Calibrated, every note to written A6 within 2 c (the old D#6 and E6 were +19 and +38 c), levels as before, the second octave's lips about 1 mm more open; compass to written A6 (sounding E6). The bass flute tried the same way: x1.7 puts written D#6 to A6 within 5 c, but its D6 (the vented fingering), already 9 dB under its neighbours, falls 20 dB under, in tune and steady but blown near its threshold (the calibration does not weigh a setting's level; no fingering mends it), and its C6's lips reach their limit. Left at x1 and D6 until the calibration weighs level]**
- [code] (medium) No velocity table, no key table and no loudness map: `alto`, `bass` and `flute-c` have no row in
  `src/velgain_data.h`, `src/gmkeys_data.h` or `src/linemap_data.h`. Without a row the instrument's own response is taken as the
  General MIDI curve (`src/instruments.cc:135-141, 172-175`). Expected: nearly the same loudness at every velocity. They are not
  General MIDI programs, so this shows only with `-inst`, `-ensemble` and `-reinstrument`. **[fixed 2026-12-03: run, it was so (a part at
  velocities 8..127: 3.4, 3.6 and 2.8 dB apart). Velocity rows by hand, the flute's corrected by each part's own measured
  difference (all four nearly as flat: rows within 0.8 dB of the flute's), the flute's channel level (8.7 dB) so that
  src/levels_data.h's own places hold, loudness maps for the alto and the bass (tools/linemap.py's measure, now in its list;
  the flute in C's was made earlier today), and the two held and swayed as the flutes (the low item below). Now 41 dB from
  velocity 8 to 127, as the flute's 40. No key table: no General MIDI shape of their own. Not heard]**
- [note] (medium) Open in PLAN.md: "bass C3 speaks in ~240 ms"; "the bass at 24 kHz has nothing above ~11 kHz"; the alto's D#6
  +21 c "a model error, logged" (`tools/test.py:60-64`). **[the alto's D#6 fixed 2026-12-03 (its cork, above): +1 c; the bass's two not looked into]**
- [code] (low) **[fixed 2026-12-03: "alto" and "bass" in the list]** Not held and aimed in the room as the flute, piccolo and baroque flute are: the list at `src/midifile.cc:6085` names
  those three and `flute-c` only. They sound from one point.
- [code] (low) The output level is "as if miked": the bass x3.0, the alto x1.4 (`src/instruments.cc:73-74`; "physically the bass
  flute is ~15 dB quieter than the flute").

#### baroque-flute
A one-keyed traverso: typical bore and hole sizes, the positions fitted, on the flute's jet and player.
- [code] (medium) The top is hand work outside the generator: `tools/instruments.py` fits D4 to D6; `src/designs.cc:597-660` carries
  D#6 to A6 and the alternates "by hand" (the spec's own comment, `tools/instruments.py:820-822`). See "Across the family" on the
  generated file.
- [code] (medium) Borrowed tables: its velocity row is "by hand: the flute's, until measured" (`src/velgain_data.h:41`), its
  channel level "by hand: the flute's program" (`src/gmlevels_data.h:85`), its level trim +6.0 dB by hand (`src/levels_data.h:8`).
  Its key table has -20.1 dB at A6 beside -3.0 and -3.4 on the neighbours (`src/gmkeys_data.h:84`): that one key is 17 dB off
  its neighbours in the model. Not checked by a run.
- [code] (low) Pitched at A = 440, not 415 ("the ensemble has one pitch", `tools/instruments.py:829-830`); the breath noise is a set
  factor 0.5 (`src/designs.cc:1344`).
- Nothing else found; the suite's log has 32 of 32 notes sounding, none over 10 c.

#### recorder (GM 75), soprano-recorder, alto-recorder, tenor-recorder, bass-recorder
One duct-flute model in four sizes; `alto-recorder` is `recorder` under another name. The owner has approved the equal loudness and
the start pulse; they are not listed.
- [code][inferred] (medium) What the equal loudness covers. The key tables run from +1.0 dB on the lowest note to -36.0 (alto),
  -37.7 (tenor), -39.8 (bass), -27.5 (soprano) at the top (`src/gmkeys_data.h:85-89`), on channel levels of +32.5, +33.0, +40.5 and
  +31.8 dB (`src/gmlevels_data.h:86-90`). So the model's own level climbs about 28 to 41 dB from the bottom to the top of each
  recorder, with the breath that sets the pitch: 80 to 2050 Pa on the alto, 52 to 1250 Pa on the bass (`src/designs.cc:499, 595`).
  The equal loudness is the owner's choice and stays; the line is here because the cause is the model's breath curve, which I did not
  check against measured recorder pressures, and because the gain raises a low note's key and breath noise with its tone.
- [code][inferred] (medium) The windows are fitted short: lip to edge 1.4, 1.92, 2.3 and 2.9 mm (soprano to bass,
  `tools/instruments.py:586-595`). PLAN.md ("other woodwinds") gives the reason: "the recorder's 4.5 mm kept the first mode up to x3
  the breath; 3 mm gives the octave at x1.1". The jet model decides the window, not an instrument. The same on the whistle (2 mm).
- [code] (medium) Fingerings that are not the chart's on 4 to 7 notes a size (`RECORDER_PLAYED`, `tools/instruments.py:552-560`):
  the chart's own "jumped to another resonance" in runs and leaps. MANUAL.md "Status" still lists "12 of 1056 notes of fast runs and
  leaps miss their register" (a ninth up into the top, slurred leaps of an octave and more down at eight notes a second).
- [code] (medium) Bores, holes, walls and windows are "all fitted by tools/recorderfit.py" (`tools/instruments.py:541-543`), from one
  generic hole chart scaled (`:569-570`), not measured instruments.
- [note] (low) "the recorders' per-key levels, measured with the lines off, are 1 dB apart with them on" (commit 34e9ad9's message;
  the volume lines are on by default). MANUAL.md: in the `dry` room the alto and tenor are uneven by about 3 dB.
- [code] (low) In `-play` the names are `soprano-recorder` .. `bass-recorder`; the loudness map is stored under `recorder` and was
  measured over keys 72 to 93, the soprano's (`tools/linemap.py:59`, `src/linemap_data.h:651`), so no recorder finds its own map
  (`src/volumeline.cc:343-355` matches by name). See "Across the family".
- [note] (low) Not built: the finger vibrato (a hole shaded) for a Baroque reading (Vibrato.md, the table "Pipes (73 to 80)").

#### whistle (GM 79)
A tin whistle in D: a duct on a 12.5 mm cylinder, six finger holes, positions fitted; the recorder's player.
- [run] (high) **[2026-12-03: 20/20 sound now, see 3]** Two notes do not sound in their register, E6 and G#6 (keys 88, 92), and 2 more are over 10 c (the suite's log line
  103; it passes because 90 % is enough). The player plays them all the same with untrimmed settings (see "Across the family").
- [code] (medium) The compass stops at A6: "B6 (the top of the second octave) played ~80 c sharp: the range ends at A6"
  (`tools/instruments.py:602-604`). Notes above fold down an octave. **[tried 2026-12-03, left: every one of the 729 hole patterns by `-imp` at A#6 and B6. B6's own fingering (xooooo, its second resonance) stands passively +2 c with its octave below exactly in line, yet played (`PJ_HOLES`) it sounds +97 c: the sharpness is the jet's at that breath, not the bore. A6, the top now, already plays +13, +22, +43 c at -dyn 0.3, 0.5, 0.8: the second octave's top runs sharp with the breath, which the calibration's lips do not take back. A#6 found nothing nearer than -755 / +190 c played. (And a trial table past A6 crashes the calibration in a per-note table sized for the compass: to find before any extension)]** **[A6 too, 2026-12-03: all 46 656 patterns with holes shaded by fifths: those putting A6 25 c under passively with its octave in line (xxo4oo, xxoo4o, xxooo4) play +1/+16/+46, +15/+35/+70, +50/+72/+74 c at -dyn 0.3/0.5/0.8 against xxoooo's +13/+25/+46: the breath's own rise (~35 c from soft to loud) wins over the bore. Left; the calibration cannot take the breath lower than its softest dynamics 0.50 there]**
- [code][inferred] (medium) **[partly fixed 2026-12-03: cuts. The air stays on 40 ms past a release; the same note again within it is joined by a cut, a finger above it lifted 20-35 ms (the G finger over D, E, F#, else two above the last closed hole; over D5 the blip at +506 c, over G5 +316, back in tune within 40 ms), not the tongue (`PJ_WHISTLE_CUTS`). The open C# tongued. Taps, rolls and slides still missing; a note ends up to 40 ms later in the air than its key. Not heard]** No whistle ornaments: no cuts, taps (strikes), rolls or finger slides in place of the tongue; it is
  tongued and slurred as a recorder is (`src/player.cc`, no whistle case beyond the semi-slur's numbers at `:105-111`). The glide of
  `src/performer.cc:44-66` works only between different fingerings and needs a very soft overlapped key or the director's slide.
- [note] (low) Not built: the finger vibrato on long notes (Vibrato.md, same table). The breath is 300 to 2600 Pa over the compass
  (`src/designs.cc:697`); with the key table (+8.0 to -7.0 dB, `src/gmkeys_data.h:93`) that is a patch of the same kind as the recorders'.

#### ocarina (GM 80)
A 12-hole vessel flute: a Helmholtz resonator with a duct; only the hole diameters are fitted.
- [code] (high) **[table side fixed 2026-12-03: the row may span -32 .. +2 dB (under the +6 cap of the key's and the velocity's gains together, which had held the low keys' +10 to ~+1 heard), measured dry, its level trim +12 for it with the miss kept its own (-5.7); its shape rms 4.8 -> ~2.5 dB; through a file the scale's spread sd 5.6 -> 3.2 dB, the top no longer 12 dB up. The model's own 34 dB slope (A-weighted, A4..F6) stands]** The breath curve is extreme and the tables cannot cover it: 400 Pa on A4 to 7000 Pa on F6, "x18", and "dry, F6 is
  ~29 dB over A4" (`src/designs.cc:753-761`). The key table hits its limits: +10.0 dB on keys 70 to 73 and -10.0 on 85 to 89
  (`src/gmkeys_data.h:94`; the table is limited to +-10), so about 9 dB of the slope is left. Planned at 320 to 1300 Pa, the upper
  notes "fell 4x lower onto a weak, breathy side regime" (same comment).
- [code] (medium) **[fixed 2026-12-03: tools/instruments.py has 400 and 7000 and the comment now]** `tools/instruments.py:738` still says 320 and 1300 Pa; `src/designs.cc:801` has 400 and 7000. A regeneration would
  bring the faulty breath back. See "Across the family".
- [code] (low) The vessel is a closed tube of 36 mm bore and 62 mm (fitted 70.4), the holes placed 4 mm apart along it
  (`tools/instruments.py:714, 734-735`): a stand-in shape for the vessel, right for the Helmholtz mode only.
- [note] (low) MANUAL.md "Status" has F5 -22 c; the suite's log now has 21 of 21 sounding and none over 10 c, so that line is stale.

#### shakuhachi (GM 78)
An end-blown flute: a typical bore, five holes fitted, the flute's jet and lips on the rim; its open notes played at the bore's own
pitch by choice.
- [run] (medium) **[found 2026-12-03]** `shakuhachi_natural` fails: "kan F5 held steady in a listening part (-play): 13.1 dB 36 c, 7.2 dB 14 c, 7.0 dB 25 c" (at 0.5 s and 7.5 s). The same with a binary built before today's key-table refit, so not from it. **[fixed 2026-12-03: the test's. The movement is the shakuhachi's head vibrato (yuri, `PJ_SHAKU_HEAD`), which the director cues on these 3 s notes once the piece has enough notes to read (the three alone stay plain): ±15-20 c and ~5 dB at ~4 Hz from 0.45 s. The check is the register's hold, so it renders without the head's vibrato: 1.5 dB 4 c, 2.3 dB 0 c, 1.7 dB 4 c; passes]**
- [run] (medium) Tsu (F4) stands 24 c flat with the lips at rest, and Ro and Tsu move with the random seed: the test's note says
  "Ro and Tsu read by the breath and the jet the calibration settles on, and neither holds firmly: since the one random generator,
  2026-11-29 ... Tsu, F4, at the jet x1.2, not x1.1, -24 c for -12" (`tools/test.py:334-346`); the limit was widened to 35 c for it.
  The suite's log: 62:-7 65:-24 67:-1 69:-4 72:-6 74:+12 77:+8 79:+8 81:+10 84:+6 86:+29; 4 notes over 10 c in the woodwinds group. **[measured 2026-12-03: F4 -25, -21, -18 c at -dyn 0.3, 0.5, 0.8, with kan F5 (the same fingering, also at rest) +8..+10: their octave 29 c wide. Moving or widening the lowest hole would lift both alike, F5 to ~+30: the stretch is the bore's (its taper and the head), not a hole's; left for the generator]**
- [note] (medium) MANUAL.md "Status": D#4 -62 c (a meri note), E5 +16 c. Not checked by a run of mine. **[D#4 fixed 2026-12-03: it was Ro (all closed, -100 c passive) lifted by the lips, calibrated to 12 mm uncovered at x2 the breath and still -60 c, 8 dB over its neighbours. Now E4's half-hole with the lips covering more (meri): -0..+5 c at -dyn 0.3-0.8, 4 dB under E4 as a meri note is (found by -imp over the lowest hole shaded by tenths). E5 measured +11, +14, +16 c (-dyn 0.3, 0.5, 0.7), F5's fingering covered 100 c by the lips at their limit (1.7 mm uncovered): now the lowest hole shaded to four tenths, +17 c passive, its first resonance in line: 0 c at all three, wobble 0.8 c, level between D#5 and F5. Not heard]**
- [code] (medium) Ten fingerings are hand work outside the generator (D#5, E5, G#5, A#5, D6, D#6, F6, F#6, G#6, A6:
  `tools/instruments.py:665-668`, "found by playing every fingering ... in the waveguide"); the whole instrument was then shortened
  x0.9908 by hand (`src/designs.cc:702-704`).
- [code][note] (medium) **[partly fixed 2026-12-03: the head's shake in `-play`: 60 % of the director's vibrato (more on a leaned-on note) covers the edge more and back, flat of where the lips are (`PJ_SHAKU_HEAD` 0.6, `PJ_SHAKU_HEADK` 28): long A5 and F4 swing 24-48 c peak to peak, 1-6 dB darker at the bottom (3-6 c with the breath alone). The jet's length and angle still do not move with the head. Not heard yet]** The vibrato is the flute's breath pulse (`src/player.cc:461-464`: the hand's and throat's kinds are the
  pan pipes' only). The head's shake (the chin moving, pitch and tone going flat and back) is a "try" in Vibrato.md, table "Pipes
  (73 to 80)". Meri and kari are the uncovered width alone; the jet's length and angle do not move with the head.
- [note] (low) Slurs landing in another register: 28 after practice, 93 before (research/slurs.md section 15), the second most.
- [code] (low) Its key table reaches the limit at C6, C#6, D6 (-10.0 each) and at F4 (+10.0) (`src/gmkeys_data.h:92`); TODO.md
  lists "shakuhachi +10.8" dB among the large level changes since 11-23 "to be looked at".

#### panflute (GM 76)
One stopped pipe per note (C3 to C7, 49 pipes cut by the design tool), blown across the rim by the flute's jet; the jet aims
itself (Fletcher 2005).
- [code][note] (high) One pipe sounds at a time and the old one is cut dead: `Flute::selectPipe` builds the new pipe and zeroes the
  bore (`src/flute.cc:338-348`, "it starts from rest"). research/panflute.md section 6: "Today `selectPipe` zeroes the bore, so there is
  a click of silence and no overlap"; a real pipe rings on about 25 ms at G4. No glissando over the pipes, no brushed pipes in a
  leap: glides are off for pipes (`src/performer.cc:50-56`). Items 6 and 7 of section 8's order of work are open.
  **[runs 2026-12-03: a glide on the pipes, a third or more (the soft overlapped key, or the director's slide), is a run: the jet slides over the pipes of the piece's scale between (major or natural minor from its key, C major when not known), 25-40 ms each, slurred, each left ringing on, the note itself last (`PJ_PAN_RUNS`); G4 to G5 by A B C D E F, D5 down to D4. The jet is still on one pipe at a time (no split between two mouths) and the bottle's runs are the same code. Not heard]** **[partly fixed 2026-12-03: the pipe put down rings on: band-passes follow the sounding pipe's first three harmonics
  in the output, and at a change of pipe their state rings on in free resonators at the old pipe's own decay (25 ms
  at G4, a time ~1/f; each harmonic 1/h of it) (`PJ_PIPE_RINGON`; the bottles too). The old pipe's fundamental 5-25 ms
  after the change -13 -> -4 dB against before it; the largest sample step of a leaping line 0.63 -> 0.48 of the peak.
  The new pipe still starts from rest; no glissando over the pipes, no brushed pipes. Not heard]**
- [note] (medium) Open in the same order of work: the tilt as one control of coverage, jet length and angle (item 2; a bend and
  the hand vibrato move the uncovered width only, `src/player.cc:620, 716`), turbulence from the Reynolds number (item 3), the mouth's
  vowel between glottis and lips (item 4), the scoop and the fall, overblown twelfths (item 7).
- [code] (medium) A gain stands in for the breath: a long note's own shape is "heard as its loudness too", 16 dB a unit applied to
  the output (`src/player.cc:737-741`, `PJ_PAN_OWNDB`).
- [code] (medium) **[fixed by 2026-12-03: the map's row and `lineSlope` both say `panflute` now]** Its loudness map and slope are never found: the tables name it `pan-flute` (`src/linemap_data.h:652`,
  `src/midifile.cc:117`, from `tools/linemap.py:59`), the instrument is `panflute` (`src/designs.cc:1348`; `-inst nosuch` lists
  "76 panflute"). `windLoudness` and `lineSlope` compare names, so the pan flute's volume line takes the fallback
  (`src/midifile.cc:144-147`) and its slope is 0.
- [note] (low) "C3 sits 13 dB under G4"; in the bass the breath noise is "very low (-79 dB)" and the rim is covered more than the
  geometry suggests (research/panflute.md 7c). The level trim is "3 dB over" the measured one "by ear" (`src/levels_data.h:29`).

#### bottle (GM 77)
One bottle per note, C2 to C8, a neck on a body (a Helmholtz resonator in the waveguide), the pan flute's player, and a glass wall of
up to 8 split shell and base modes.
- [run] (high) **[fixed 2026-12-03: a partial of the jug's note on its glass's 1240 Hz mode (the glass heard 38 dB louder than real); the glass's heard flow now has a ceiling, its peak followed (1 ms up, 100 ms down; `PJ_GLASS_CEIL` 1.0, 21 dB over a held velocity-127 scale's 0.09): fuzz 20 s seeds 1-7 peak 2.5-3.7 (seed 2 17.2 -> 3.7, seed 7 13.0 -> 2.8); a 48-note piece renders byte-identical]** An output peak of 17: `-inst bottle -fuzz 20 2` printed "fuzz 20 s seed 2: peak 17.215, resets 0, ok". TODO.md
  "Faults found" has it open ("a jug's glass at 1240 Hz after a leap from a vial 6 ms earlier"). The fuzz run says "ok" at that peak
  (it fails only on a non-finite sample or a reset, `src/main.cc:217-219`), so the suite cannot catch it; in the suite's log the bottle's 10 s fuzz peaks at 1.904, the highest of the woodwinds.
- [note] (high) **[not reproduced 2026-12-03: a rising line of twelve notes C2..G3 at velocity 20 and 30 under `-play`, dry: every note speaks at its pitch (within 13 c), -43..-31 dB]** Open in TODO.md "Faults found", not checked by me: "soft low notes (keys under about 54) in a rising line of eight
  notes or more under `-play` do not speak (breath noise only); alone they do".
- [code][note] (medium) **[fixed 2026-12-03: three banks (`kGlassBanks`), the bottle at the lips and the last two put down: C2, C3, C4 in turn, C2's glass rings on after C4 ends (-111 dB 0.1 s after, was -145: cut off); woodwinds' bottle checks and fuzz pass]** Two glass banks only: the bottle at the lips and the last one (`src/flute.h:135`, `src/flute.cc:207`).
  TODO.md: "A third bottle taken up while the first still rings cuts that ring off."
- [code] (medium) The glass is played 38 dB louder than the computed one (`PJ_GLASS_DB`, `src/flute.cc:105`; a real one "~100 dB
  under its note, never heard", `:300-302`). To keep the room from howling through it the room's return into the bottle is
  low-passed at 0.2 of the lowest glass mode (`:311-317`). The level is the owner's idea; TODO.md marks it "To be heard" (the session
  ended "while trying 43"), and the tuning of the glass to the piece's key "to be heard". The hand on the glass is approved.
- [code] (medium) Level patches: the jugs are raised 6.5 dB an octave below C4 and the vials lowered 5 dB an octave above C6 on the
  output (`src/player.cc:732-736`, `src/player.h:94`); the level trim is by hand (`src/levels_data.h:30`); the key table reaches
  +10.0 at C4 (`src/gmkeys_data.h:91`). research/panflute.md 7c: radiation "about 9 dB an octave out there".
- [note] (low) `levels.json` still lacks its entry (TODO.md). Neighbouring bottles can share a glass tone (F minor: F4 and G4).
- [code] (low) The bottle's shape is one geometric run (body 70 to 25 mm, neck 20 to 10 mm, continued to a 196 mm jug and a 9 mm
  vial, `tools/instruments.py:784-790`); the glass's hold sizes "are judgement, not measured" (research/panflute.md 7c).

#### clarinet (GM 72)
A cylindrical bore with a bell, a hole for each semitone of the low register and a register key, positions fitted; a single
mass-spring reed with Bernoulli flow.
- [code] (high) No altissimo. The fingering table ends at written C6 (sounding Bb5) and has registers 1 and 2 only
  (`src/designs.cc:35-69`); the spec's search for the third resonance is there (`tools/instruments.py:113-128`) but the range is cut
  (`:131`). MANUAL.md "Status": "the altissimo needs the player's vocal tract". The mouth here is one volume with one resonance used
  only in a slur or a syllable (`src/reed.cc:191-196`). Higher notes fold down an octave. **[searched 2026-12-03, none found: written C#6-G6 tried (`PJ_TRYFINGER`, `-imp`) on every chalumeau fingering with the register key open and any one hole opened, closed or half-opened (the generator's candidates and more, ~700 a note): the nearest resonance is 82, 18, 118, 218, 121, 21 c off for C#6..F#6, always the same one (the A key half open, whatever the rest), so nothing places a third resonance on these notes. The modelled body has no thumb hole apart from the register vent and no side trill keys, which the real altissimo fingerings use (C#6: thumb and register, the first finger lifted, 2 3 / 4 5 down). Needs the hole layout itself, and the tract; open]**
- [code] (high) **[fixed 2026-12-03 in a jazz piece, see 2.4]** It cannot play a vibrato at all: `const double vib = rp.vib < 0 ? 0 : vibratoDepth();` with the design's -1
  (`src/reedplayer.cc:339-341`). The header says "clarinets play it straight unless the knob asks" (`src/reedplayer.h:11-13`); the
  code leaves the knob and the director no way in. Vibrato.md, table "Reeds (65 to 72)": "Try: a jaw vibrato when the piece is jazz
  or klezmer".
- [run] (medium) One note does not sound in its register: sounding C4 (written D4), the suite's log line 73. It passes at 90 %. **[rechecked 2026-12-03: `-note 60` at -dyn 0.3, 0.5, 0.7: +3, -0, +0 c, clarity 0.99; in its register]**
- [note] (medium) **[measured 2026-12-03: gone. Held 3 s at 64, the player steady, dry: F#4, G4, G#4, A4 each within 2 c peak to peak; G#4 3.1 dB under G4 (not 10), the throat notes 8-11 dB under A4 before the key table]** research/slurs.md section 8, "seen on the way, not changed": the throat G4 sways +-20 c every 0.4 s with the
  player steady and the ear off; G#4 is 10 dB under G4 at mezzo-forte. The key table swings +7.1 .. -5.4 dB (`src/gmkeys_data.h:81`).
- [note] (medium) The practised slurs have not been listened to: "Not yet: nobody has listened" (research/slurs.md section 6); the
  tongued intervals "Not yet heard" (section 14).
- [code] (low) Keywork simplified: one hole per semitone, no ring keys or alternates, the throat notes' real vents not as built
  (`tools/instruments.py:9-14, 81-99`).

#### soprano-sax, alto-sax, tenor-sax, baritone-sax (GM 65 to 68)
One conical design, the alto, scaled x2/3, x4/3 and x2; a hole per semitone, two octave vents, the clarinet's reed model with a
mouthpiece volume standing for the cone's missing apex.
- [code] (high) **[looked at 2026-12-03, open: the alto's written E6 (the bore has the palm holes F#6..D6) tried with eight fingerings (its own palm hole alone or with the ones below, B4/G#4/A4/C5 closed as on the working D#6, the neck vent open): all speak the first mode, -1250..-1380 c. The palm holes need resizing or placing (tools/instruments.py: 0.45 of the bore, at the octave-down note's place) before the compass can grow]** The top of the compass is missing: written D#6 on alto, tenor and baritone, D6 on the soprano
  (`src/designs.cc:1350-1353`, `tools/instruments.py:168`: "the palm keys above: their first mode wins"). So no written E6, F6, F#6 and
  no altissimo: the alto ends at sounding F#5, the tenor at C#5. Higher notes fold down an octave (`src/ensemble.cc:303-317`).
  MANUAL.md's table says "Bb3-F#6" for all four; the code disagrees. **[MANUAL corrected since: written Bb3-D6/D#6, "to F#6: not built"]**
- [code] (high) The registers are out of line and the lips make it up. Passive errors in the generated table: C#6 +48, +64, +67,
  +78 c (soprano to baritone), C6 +9 to +40 c, the low register's C5 -7 to -27 c (`src/designs.cc:1095-1324`); MANUAL.md "Status":
  "the saxophones and oboe 16-48 c, their octaves stretched ... the players' lips take up the rest". `-inst tenor-sax -cal`: the lip
  force runs from x0.37 (C#3) to x2.33 (D4 soft) over the compass, about x0.5 in the low register and x2 just over the break; the
  calibration's range is x0.5 to x2.0 (`src/calibrate.cc:113-117`).
- [run] (high) Narrow dynamics on many notes. Tenor (`-cal`): C3 and B4 hold one dynamics only (softest = loudest = 0.50); A2 and B2
  0.40 to 0.50; C#3, F#3, C5 and C#5 stop at 0.50 at the loud end; only E4 and G4 to A#4 reach down to 0.10. The key's velocity is then a gain (see "Across the family").
- [run] (medium) **[partly fixed 2026-12-03, later still: fingerings found with `PJ_TRYFINGER`: the soprano's written G#5 (sounding F#5) on the neck's vent, 0 c at full level; its written C#6 (B5) with C5 and B4 closed, -9 c, 13 dB under its neighbours; the alto's written D#6 (F#5) with B4 and G#4 closed, 0 c, 9 dB under. Soprano 28/29, alto 30/30. The soprano's written D6 (C6) still an octave low: its best, oxxxxoxoxoxoxxxoxxoxoo, holds at +29 c. Not heard yet]** **[2026-12-03 later: B5 (83) no longer holds either, so the woodwinds check fails, 26/29 (need 90 %); not from today's later edits (a build from before them plays it the same: 525 Hz, an octave low). Its single trial finds it at breath x0.6, lips x0.89 (+6 c), the held check loses it; A#5 holds only at the lips' top, x2.04. Open]** Soprano: two notes do not sound in their register (sounding F#5 and C6, keys 78, 84) and two are over 10 c;
  baritone: 3 over 10 c; alto: 1 (the suite's log lines 76-85).
- [code] (medium) **[partly 2026-12-03: scoops. In a jazz piece a tongued sax note may start under its pitch and rise into it, chosen by rule (0.1, +0.25 on the director's accent, +0.15 at a phrase's start, +0.2 after a leap up of a third or more, at most 0.5, a soft key half as often; its own `Rng`): 40-80 c of the ear's aim and the jaw's drop x3 the wheel's lip roll (`PJ_SCOOPLIP` 1.5; 2.5 broke a C5 into its lower register), held 15 ms, in by 60-110 ms (`PJ_SAX_SCOOP`). Measured on a leap to C5: -115 c at 40 ms, -39 at 70, -14 at 120, the register kept. Subtone, growl, falls, ghosted notes still missing. Not heard]** No jazz idiom in the player: no subtone, growl (the flutter tongue is the only rough sound, `src/reedplayer.cc:405`),
  scoops into a note, falls, ghosted notes, slap tongue; grep of `src/reedplayer.*` finds none. The air's noise is a 2 % modulation
  of the reed's flow (`src/reed.cc:38, 234-237`), so there is no air beside a closed reed. The vibrato is the jaw at one setting;
  Vibrato.md: "Try: by style: wide, slow and late in a ballad".
- [code] (medium) Only the baritone's reed was compared with a recording, the first 1.5 s of one ballad (`tools/instruments.py:884-891`);
  the other three are typical numbers. The baritone is the only one with the reed curling onto the lay (`meetAt` 0.3, `contact` 1);
  on the others the reed stops dead at closure (`src/reed.cc:169-172`).
- [note] (medium) Tongued intervals after practice still fail on 17 (alto), 4 (tenor), 19 (soprano), 18 (baritone) of 539 to 846;
  not yet heard (research/slurs.md section 14). EnglishHorn.md's table: baritone held notes over 15 c went 14 -> 18.
- [code] (low) Not aimed or beamed in the room: IDEAS.md "The bells' beams": "Not moved: the brass section, the saxophones, the
  bassoon". They sound from one point. The tenor runs at 36 kHz and the baritone at 24 kHz (nothing above about 11 kHz).
- [note] (low) TODO.md: "baritone-sax +6.3" dB among the level changes "to be looked at"; level trims -9.1 (soprano) to -2.7 dB.
- [run] (high) **[found 2026-12-04, open]** Why the key's velocity is a gain on the saxophones: the reed beats at every
  dynamics. A probe of the reed (`-note`, the calibration's clamps lifted): γ = mouth pressure / closing pressure (k H) runs only
  0.49 -> 0.74 from dynamics 0.2 to 0.9 (alto E4, tenor C4, soprano C5 alike), and the reed lies shut 21-32 % of each cycle
  throughout; the clarinet's stops beating when soft (E4, C5: 0 % at 0.2, 28-40 % from 0.5), which is why its colour moves (E4
  centroid 407 -> 1086 Hz from velocity 16 to 127) and theirs hardly (alto E4 1277 -> 1471 Hz, 3.5 dB). A wider breath law does
  not reach under it: the alto starts beating at its threshold (γ 0.40, shut 18 %; under it silent, +300 c) and chokes from
  γ ~0.95 (`PJ_REEDDYNP` 1.5, 2.5), so the breath alone gives 0.40 -> 0.75 and ~5.5 dB. The loudness then lies in the opening
  (flow ~ H sqrt(p)), and the lips that set the opening are the calibration's lever for the pitch, so a lip law with the
  dynamics is taken back by the calibration (the clarinet's steeper `PJ_REEDDYNLIP` 1.5 and 3: soft notes +20..+29 c, and its
  calibrated soft edge sum 13.5 -> 14.1, loud 31.7 -> 29.4). A soft sax player's other lever, the lip's damping on the reed
  (subtone) with less of the mouthpiece, is not in the model's dynamics; tried as the reed's damping x e^(-g (dyn - 0.5)) (alto, the clamps lifted): g 3 widens E4 from 4.7 to 6.2 dB, g 6 darkens only the softest edge (0.1: 1278 -> 862 Hz, -4 dB; 0.3 up as before), g 10 silences it: not kept. The oboe beats 7-26 % from 0.2 to 0.9; the bassoon's D3
  passes its closing pressure at 0.9 (γ 1.05, shut 54 %).

#### oboe (GM 69)
A narrow cone, a hole per semitone, two octave vents, a reed whose blades meet from the sides; staple and reed cavity fitted.
- [run] (medium) **[found 2026-12-04]** `woodwinds`' "oboe: notes played (-note) in their register" fails, on HEAD as in the tree: `-note 62` sounds D4 an octave up (+1157 c, from 0.1 s). Only there: `-note` plays one fresh voice at dynamics 0.5 with velocity 90 and its default wander (`PJ_WANDER=0`: in tune; `-dyn 0.55`: in tune); the calibration of D4 alone ends as the whole one's (lips x0.92, damping x1.50, 0 of 6 wandering players break, dynamics 0.50..0.55), `-seq` holds at velocities 64-120, and in `-play` sixteen held D4s at 50-110 all hold (the fundamental 2 dB under the 2nd harmonic; the broken note's 43). D4 sits at the edge of a 0.05-wide range: one wanderer of more than six breaks it.
- [run] (high) **[fixed 2026-12-03: passes, see 3]** Played notes fail the suite now: `-note 62` (D4) sounds +1169 c and `-note 85` (C#6) -1018 c, an octave off both,
  while `-cal` lists both in tune (the suite's log line 122; `tools/test.py:310-329`). The check exists because "-cal alone missed
  A4 sounding an octave up and E5 a twelfth up". The oboe is the only reed with such a check.
- [run] (high) **[looked at 2026-12-04: still 195 ms (10 of 365 fail). 68 slurs over 90 ms, clustered on the targets Bb3 (9), D4 (11) and B5..C#6 (25); into Bb3 and D4 they take 180-260 ms with the practised gesture or without it (`PJ_SLURS=0`: 9 of the 68 come under 90). Those notes sit at the calibration's edges: Bb3 lips x0.50 and breath x1.45 (both the ends of their ranges), dynamics 0.50 only; D4 0.50-0.55, damping x1.50; C4 and E4 0.50 only. The slurs wait on the narrow-dynamics item below, not on practice]** Slurs fail the suite now: nine in ten settle within 204 ms where the limit is 90 (13 of 324 fail outright, limit 14);
  the suite's log line 14. research/slurs.md section 6 lists the slurs that are tongued instead because no way was found (from A#3
  and C4 up by a third to a fifth, the octave up from E4).
- [run] (high) **[found 2026-12-03]** `played_notes` fails: `-inst oboe -note 62` (live mode: a fresh attack at velocity 90)
  speaks in the octave (576.7 Hz, +1168 c), every time, though `-cal` holds D4 at -5 c (lips x0.98, dynamics 0.50 only);
  `-dyn 0.3` is in tune, 0.5 and 0.7 jump. The same with binaries built earlier today (before the key tables'
  refit), so not from it; the calibration's held trial passes a setting that this attack does not.
  **[cause 2026-12-03]** The practised attack table (src/slur_data.h kAttackRows), practised under an older
  calibration: the calibration plays without it, the live player with it. `tools/slurs.py verify-attacks`: the oboe 10
  starts failing without the table, 17 with it (D4 at all three dynamics, A#3 at 0.75, B5); the soprano sax 4 -> 8. The
  clarinet, bassoon, English horn, alto, tenor and baritone saxes are better with theirs.
  **[fixed 2026-12-03, mostly]** Three things. (1) The calibration's wandering players (`PJ_CALWANDER`) now try a reed's
  note that holds too, and its lip damping is learned again where one breaks (`PJ_CALWANDERALL`, 1; 0 as before): D4
  had begun to pass the steady trial and so kept a setting two of six wanderers broke (the x1.5 found earlier today was
  never reached). It moves 10 notes in all: the oboe's C4, D4, E4 (x1.25, x1.5, x1.25), the bassoon's D4, the alto's E3
  and F5, the tenor's C5, the baritone's F#2 and B2, the shawm's D#4; calibration time unchanged. (2) The practice's
  starts (`tools/slurs.py` AOCC) are played on two more draws of the noise (seeds 2 and 3 at velocity 100): one draw
  let it keep a start that broke D4 on 12 of 16 others. (3) The oboe's starts and tongued intervals and the soprano
  sax's starts practised again on the new calibration (the soprano: 4 -> 3 starts failing, cracks 3 -> 0).
  (4) The practice checks each start it finds against the plain way on twelve more draws (velocities 80 and 110, from
  silence and re-tongued, seeds 4-6: `AVOCC`) and keeps the plain way where the start breaks the note more often (D4
  and G5 at 0.75). (5) D4 starts plain by hand (`APLAIN_KEYS`): with no practised start it held on every draw and in
  every place of a phrase; with each start found (each better on its own occasions and checks) it went to its octave
  after G4, after B3 and re-tongued 25 ms after itself. The oboe's tongued intervals: 34 -> 14 failing, cracks 14 -> 4.
  Measured on 16 draws of a key alone: B3 to A4, B5, C6 never break at 64, 90 or 120 (C4 broke on 15 of 16 with the
  old starts on the new calibration); a phrase's six D4s all hold (three to five broke before). `played_notes` still
  fails D4 (`-note 62`, +1157 c): -note is one unseeded wandering draw, and D4 at x1.5 breaks on 0 of 16 seeded
  wanderers (x1.0, the old setting: 6 of 16); that draw is one of the rare ones (and only at -dyn 0.5: 0.45, 0.55 hold). **[narrowed 2026-12-03: not a rare draw. A D4 begun at the render's very first sample breaks at velocity 90-127 every time (64 holds); after anything rendered before it, even one 16-sample block of silence, it holds on 16 of 16 starts at 64, 90 and 110. Not the random draws (0-21 extra draws: the same), not the model's first-render snap (`Tube::fresh_` -> `Reed::settle`: the lips, their damping, the holes and the tongue each left to glide, still breaks), not the block phase. `-play` begins every part after a lead-in, so pieces never meet it; `-note` and `-seq` from 0 s do. Open; the silent block also opens the tongue for 3 blocks with no note (harmless: no breath)]**
- [run] (high) Little dynamic range: `-inst oboe -cal` gives no note softer than 0.30; Bb3, B3, C4, D4, E4 and C#6 hold one dynamics
  only (0.50), C#4 and C6 0.50 to 0.55. EnglishHorn.md "Not done" names the cause for both instruments: louder, the low notes "fall
  into the flat state ... The cause is in the reed model, not the calibration" and "The flat state itself is not understood".
- [code] (high) **[by choice, with a source, 2026-12-03: Almeida, Vergez & Caussé 2007 (JASA 121:536, arXiv physics/0607011) measured the oboe's and the bassoon's quasistatic characteristic and found it works as the clarinet's; their differences are pressure *recovery* in the staple's conical diffuser, not the duct's extra head loss Vergez 2003 modelled. So psi 0 follows the measurement; the comment in reed.h and MANUAL still name the head loss as what a double reed adds, and should say this (`PJ_REEDPSI` tries it). The recovery itself is not modelled]** The double reed's own term is zero. `src/reed.h:9-11` and MANUAL.md describe the head loss of the reed's duct
  (Vergez, Almeida) as what a double reed adds; `psi` is 0 in every double-reed design (`src/designs.cc:137, 193, 259, 300, 331,
  369, 403`, the seventh figure; `tools/instruments.py` likewise), so the flow law is the single reed's (`src/reed.cc:220`). This
  holds for the English horn, bassoon, duduk, shawm, shehnai and bagpipe too.
- [code] (medium) Guards that record fragility: a wind's next note is not started "fresh" within 1 s because "the oboe's F4 and G4
  spoke in the octave on one attack in four" (`src/ensemble.cc:390-398`); the accent is capped because "a low oboe note breaks into
  its octave and stays" (`src/reedplayer.cc:350-353`); the ear waits 0.15 s and ignores errors over 120 c (`:27-29`, `:440`).
- [code] (medium) Compass to C#6 (`src/designs.cc:1332`); MANUAL.md's table says "Bb3-F6" **[corrected since: "Bb3-C#6 (the instrument to F6: not built)"]**. The top two notes are played with the
  lips "rolled out", half the reed's damping (`ReedParams::roll`).
- [note] (low) research/slurs.md section 8: B4 sways +-17 c and 2 dB about 4 times a second; B3, C4, G#4 do not speak at some
  dynamics when simply tongued. The reed's tone was set "by ear" on 2026-11-24 (`src/designs.cc:130-136`); the practised slurs have
  not been listened to (section 6).

#### english-horn (GM 70)
The oboe's design x1.5, fitted on its own, the reed scaled with it.
- [note] (high) "Nobody has listened to it" (EnglishHorn.md, "Not done", 2026-11-18). I found no later record of a hearing.
- [note][run] (high) "Low notes have little dynamic range. Sounding E3..A3 hold only between dynamics 0.45 and 0.50..0.65 ...
  Velocity still sets the loudness (the gain table), but the tone does not brighten" (same section). `-cal` today: the softest
  dynamics is 0.35 to 0.50 on all 28 notes, all within 2 c.
- [note] (medium) "Bulb bell not modelled (a plain flare)"; the level spread over the notes is 9.4 dB with "no per-note level trim"
  then (same section; the key table of `src/gmkeys_data.h:79` now moves keys by -4.2 .. +4.2 dB).
- [note] (low) Two phrase notes were still wrong then: E3 at velocity 20 an octave up, G3 slurred down from D4 an octave up.

#### bassoon (GM 71)
A 2.6 m cone at 24 kHz, a hole per semitone with long chimneys, two vents; the player sets the column ringing at the start.
- [code] (high) The tenor register is missing: the compass ends at Eb4 (key 63, `src/designs.cc:1334`); MANUAL.md's table said
  "Bb1-F4" (corrected since: "Bb1-D#4 (the instrument to E5: not built)"). A bassoon is written to about E5. Higher notes fold down an octave. **[tried 2026-12-03: fingerings for E4..E5 found in
  tools/design.py's passive model, over the note an octave, a twelfth or two octaves down with the vents and the wing's
  holes opened or half-holed: all in tune there (within 7 c; E5 +17); played in the waveguide (a trial table in
  src/designs.cc, reverted), the reed fell to a lower mode on nearly all (E4 at 160 Hz, F#4 182, G4 208, C5 300; A4 a
  fourth up). The resonances are there; the reed does not hold the 3rd and 4th modes: the flick keys' moment and the
  bassoonist's embouchure for the tenor register are what is missing (src/reed.cc, the calibration). Open]**
- [run] (medium) The top of what there is is weak: `-cal` gives Eb4 -33 c at breath x1.45; A#3 and C4 hold one dynamics only (0.50),
  B3, C#4 and D4 lie between 0.40 and 0.65; the lips are x1.41 to x2.80 from A2 up against x0.57 to x1.28 on Bb1 to F#2. MANUAL.md: "Bb3-Eb4 (on the speaker vents, built
  flat) still settle slowly: they need their fingerings refitted."
- [code] (medium) The start is helped by an injected flow: "a few cycles of flow at its pitch into the mouthpiece" at the tongue's
  release (`src/reed.cc:223-227`, `ReedParams::prime` 3e-4). It is given as a player's skill; in the model it is a source added to
  the bore. Tongued intervals after practice: 36 of 536 still fail, nine in ten speak within 322 ms (research/slurs.md section 14).
- [code] (low) 24 kHz: nothing above about 11 kHz. Not aimed in the room (IDEAS.md). Simplified keywork; the fold of the bore is not
  modelled as a bend.

#### duduk
A cylindrical bore with a large soft double reed; nine holes at first-guess positions, then fitted.
- [code] (medium) No velocity, key or loudness-map row (`src/velgain_data.h`, `src/gmkeys_data.h`, `src/linemap_data.h`), and no
  General MIDI program: reachable by `-inst` and `-reinstrument` only.
- [code] (medium) The semitones are cross fingerings and half holes found by search; the lips' long bend ("the duduk's pitch bends
  a long way with the lips") is the common lip roll x e^(+-0.5) (`src/reedplayer.cc:19`; the quoted words: `tools/instruments.py:395-396`). PLAN.md: "the duduk's soft reed broke above
  ~0.65"; EnglishHorn.md's table: 5 held notes of 51 over 15 c.
- Nothing more found; the suite's log has 17 of 17 sounding, none over 10 c (MANUAL.md's "C4 silent" is stale).

#### shawm
A wide cone with a flared bell and a lightly damped reed; seven finger holes; one register.
- **[changed 2026-12-03, the owner: "let's go with smooth bore"; heard: "sounds better spectrally"]** The bore is one curve, not a cone and two straight bell
  segments (kinks at 419 and 459 mm): the cone (6.1 mm at the reed, 28 mm 80 mm from the end) plus an exponential flare (length
  scale 22 mm) to the 80 mm rim, 100 points 5 mm apart (`tools/instruments.py` shawm `bore`). Refitted: end 495.9 mm, holes at
  165.9, 177.9, 214.8, 248.1, 290.3, 306.3, 350.5 mm. On this bell D4's second resonance stands sharper of its octave
  (612 / 301 Hz against 608 / 301) and pulled the played D4 to +26 c: D4 aims 17 c flat (`offsets`, tools/design.py). C5 is the
  cross fingering 1 _ 3 4 (the fit's choice; `hxooooo` went silent). The flare's length fitted freely runs to its shortest
  bound (12 mm: C5 silent; 18 mm: D4 +25, C5 silent): kept at 22. `-cal` 13/13 within 9 c (D4 +9, the rest within 2 c).
  Each key held at velocity 80 (before -> after): D#4 -26 -> -8 c, the rest within 2 c as before; levels within 2 dB
  (D4 -1, B4 +2, D5 -2.5 dB), the loudness trim's measure 0.3 dB lower (`src/levels_data.h` left at -1.7). Tests (woodwinds,
  tuning, slur stability, slurs) as on the binary before; other instruments byte-identical. Not heard yet.
  - [run] (medium) C5 holds at dynamics 0.50 only (the 4-point bore: 0.30-1.00), its sub-octave at -45 dB (others -55..-70).
  - [code] (low) Holes 1 and 2 are 12 mm apart (were 22): tight for two fingers; no spacing bound in the fit.
- **[fixed 2026-12-03: the reed's compliance (0.7 cm^3 of air) at the top of a 3 -> 5 mm neck had pulled the long fingerings' second and third resonances 170-500 c flat; the cone now runs straight to the reed (5.6 mm there), the fit weighs resonances 2 and 3 and the holes' diameters (5.4, 8.4-8.5 mm); E4 and F4 shade hole 6 (two and five tenths), Bb4 is 1 2 _ 4: `-cal` 13/13 within 8 c, D#4 +2, E4 -1, D5 +1]** [run] (high) Fails the suite now: E4 (key 64) does not sound in its register and 4 of the 12 others are over 10 c, more than its
  already widened allowance of a quarter (the suite's log line 97; `tools/test.py:280-285`: 75 % sounding is enough for the shawm,
  90 % and more for the rest). `-inst shawm -cal`: D#4 -121 c, F#4 -29 c, D5 -19 c, F4 -17 c, D4 -10 c; five notes hold one
  dynamics only (0.50).
- [code] (high) One octave and a note, D4 to D5 (`src/designs.cc:1336`; MANUAL.md's table says "D4-A5"; corrected since to D4-D5). The spec says why:
  "A cone running to the reed with a small reed, which fixes the octave on paper, played 100-270 c flat and unsteady: the second
  register is open" (`tools/instruments.py:443-444`).
- [run] (medium) The loudest of the reeds in the fuzz run: peak 1.036 where the other reeds stay under 0.5 (the suite's log line 98). **[rechecked 2026-12-03: fuzz 10 s seeds 1 and 2: peaks 0.69, 0.53, no resets]**
- [code] (low) No velocity, key or loudness-map row; no General MIDI program.
- [heard] (medium) The owner, 2026-12-03, on the before/after files of the fix above: "weird sounds both before and after, but
  seems a little better". The cause is not found; three suspects, from what was measured on the way (two are common to both reeds):
  - [run] (high suspect) The reed, free, rings by itself: `-inst shawm -imp 64` (reed at rest, no breath) does not decay: about
    2.7e5 Pa standing in the mouthpiece, a tone at 12.77 kHz, the same at the start and after 1.4 s. With `PJ_REEDSWEEP=0` it
    decays as the shehnai's and oboe's do; at 0.5 it still grows. So the reed's swept flow (`src/reed.cc` 217, `ur = sweep * v_`),
    fed back through last sample's pressure on a lightly damped reed (`qr` 0.12), oscillates numerically; a physical reed's sweep is
    passive. **[looked at 2026-12-03: not the weird sound]** The ringing was the old bore's (3.3 mm top): the old bore
    still rings with today's code (2.7e5), the new bore (5.65 mm top, the fix above) decays at the sweep x1 and x1.5 and rings
    from x2. A solve in the same step (`PJ_REEDIMPLICIT=1`, src/reed.cc: the swept flow answers this sample's pressure
    difference, solved in the slit's quadratic, the reed then corrected) decays at x5 and on the old bore too; off by default
    (it moves every reed; shawm `-cal` 13/13, D4 +8 -> +21 c, F4 -7 -> -12 c, the rest within 2 c). Played notes have no
    12.8 kHz tone: their 9-16 kHz is -16 dB of the note between the harmonics (the oboe -29) but it is not periodic, not breath
    or reed noise (all noises off: the same), not aliasing (the model at 96 kHz: the same), and it does not move with the
    reed's frequency or damping. What is not periodic at the note's period: -8 dB of the note (G4, D5, D4 -6 dB), peaked at a
    **fixed 1.82 kHz** (1824 Hz at G4 = 4.65 f0, 1821 Hz at D5 = 3.09 f0) with sidebands at 1.82 kHz +- k f0 (4176, 3000,
    2411 ...), the reed's frequency x0.8 or x1.3 leaves it in place.
    **[fixed 2026-12-03: not acoustic, the control rate]** The lines are 3 kHz +- k f0: 3000 - 3 x 392 = 3000 - 2 x 588 =
    1824, and 3000 itself among them. The holes' nonlinear losses (src/tube.cc `holeLosses`) took the flow's amplitude from
    each 16-sample control block's own mean |q|: a block is a fraction of a period (G4: 122 samples), so the "amplitude"
    swung with the phase each block fell on, the losses stepped every block, against the note's period, and modulated
    the note at fs / 16. A smooth bell (a cone + exponential flare in 100 points, holes refitted) and the mouth's volume
    x0.5 / x2 left it in place; `PJ_HOLENL=0` removed it. Now the amplitude is smoothed over 10 ms (`PJ_HOLENLTAU`, 0 as
    before): what is not periodic at the note's period, shawm G4 -8.4 -> -14.9 dB, D5 -8.8 -> -15.6, shehnai A5 -6.5 ->
    -16.6, oboe D5 -19.7 -> -31.0, clarinet F4 -13.0 -> -30.3, bassoon G3 -13.9 -> -23.9, cor anglais C5 -22.0 -> -35.1,
    bagpipe C5 -5.7 -> -24.2 (alto sax, recorder, flute about the same: no or few loss cells). Shawm `-cal` 13/13, F4 -7 ->
    -2 c, the rest within 3 c; tests (woodwinds, tuning, slur stability, slurs): the whistle now passes (88, 89, 92 sounded),
    soprano sax 83 goes silent in `-cal` (78 and 84 were already: 78, 83, 84; at 20 ms 78, 83); the oboe and horn slurs fail
    as before. Not heard yet. What stays: shawm D4 -5.8 dB not periodic (all holes shut: lines at k f0 + 0.05 f0, a slow
    drift, not this); G4 has lines at k + 1/2 f0 (the period doubling below). (Scratch tools: resid.py, per.py, hf.py.)
  - [run] (suspect) Unsteady states: period doubling (energy at f/2, 3f/2) and two-frequency states sit close to many settings of
    the lips and breath (the lips x breath grids of 2026-12-03); fewer than before, still met at some dynamics: rough, growling.
  - [run] (suspect) Held from the key at velocity 80, D#4 is ~30 c flat and holds only dynamics 0.50-0.70.

#### shehnai (GM 112)
A narrow cone with a flared bell, seven finger holes, a small double reed; two registers by overblowing.
- **[fixed 2026-12-03: the fitted x1.54 chamber under the reed put a ~1.17 kHz resonance into every fingering (F4, G5: period doubling, the lower register); a plain top now; the half-holed notes were 24-43 c flatter in the waveguide than in the design's model and fell to their octave or neighbour: shaded by tenths instead (D#4 `xxxx24o`, F4 `xxxx7oo`, F#4/F#5 `xxx3ooo`, D#5 `xxxxx3o`), C#5 with the top hole two tenths open as a vent (`2xxxxxh`): `-cal` 20/20, C#4 +2, A#4 -0, D#4 -9, D#5 -8, C4 +44 (was +38). D#4 still speaks with a weak fundamental]** [run] (high) Fails the suite now: 5 of 20 notes do not sound in their register (D#4, F4, C#5, F#5, G5: keys 63, 65, 73, 78, 79) and
  3 more are far off: `-inst shehnai -cal` gives C4 +38 c, C#4 -28 c, A#4 -66 c, with the lips at the calibration's limits (x0.50,
  x2.00). TODO.md "Faults found" has the same five open since 2026-12-01. Four of the fifteen that sound (C4, D4, E4, A#4) hold a
  range of 0.05 or less in dynamics.
- [code][inferred] (high) **[narrowed 2026-12-03: the shehnai now calibrates 20 of 20 (above); across the winds piccolo 100 and the whistle's 89 are the notes still failing. **[piccolo 100 fixed 2026-12-03 late: the flute's E6 fingering on the piccolo's bore has two resonances, 16 c under and 85 c over E7, and the note wavered between them (+394 c held). The piccolo's own written E6, xxxxxxoxxxoxoooo (hole 9 closed, 11 open; found by -imp over every one- and two-hole change): one resonance +28 c, the next 342 c away, calibrated -2 c from dynamics 0.05 (`PJ_PICC_E6`); family and register_map pass. The whistle's 89 calibrates now too (+2 c, dynamics 0.15 to 0.90; rechecked 2026-12-03 late)]** Not changed: a neighbour's settings could only be tried where the search already failed]** Those notes are played anyway: a note that fails calibration keeps the default lips and breath
  (`src/calibrate.cc:743`, `if (std::isnan(bestC)) return;`) and the flag is read nowhere but the log. Expected: a General MIDI file
  on program 112 gets wrong registers or no tone on a quarter of the scale, and the komal (half-holed) notes are the ones missing.
- [code] (medium) "Designed 45 c flat (the reed pulls it up ...)" (`tools/instruments.py:464-465`): the bore is offset by hand to
  meet the reed model. Its key table sits at the limits on a dozen keys (`src/gmkeys_data.h:126`).
- [note] (low) Not built: "the slides the Arabic winds have" (Vibrato.md, table of 105 to 112). In a maqam its quarter tones are
  made by resampling (see "Across the family").
- [heard] (medium) The owner, 2026-12-03: "weird sounds both before and after, but seems a little better" (as the shawm's). Suspects:
  - [run] (suspect) The shaded (komal) notes speak with a weak fundamental: D#4 (`xxxx24o`) has its octave ~22 dB over the
    fundamental, sounding mostly an octave up; every fingering that played D#4 clean from the key (`xxxxx5o`, `xxxx34o`,
    `xxxxx58`, at the default lips) was called silent by the calibration, whose search rejects that setting (its trial with
    the wander off read a period-doubled state where `-seq` played clean), and the settings it took are the octave-heavy ones. **[searched 2026-12-03: the ten fingerings nearest by `-imp` (the lowest four holes over closed, open, half and fifths) calibrated and played at -dyn 0.3/0.5/0.8: none in tune (-24 to -190 c, or a jump); xxxx24o itself now plays 0 c with its fundamental 3 dB under the octave at 0.5 and 0.8, and its octave at 0.3 (+1144 c). The soft D#4 open]**
  - [run] (suspect) Period doubling and two-frequency states near many lips x breath settings (F4's old fingering held one:
    a second series of partials 207 Hz off its own); D#4, F4 and D#5 hold dynamics 0.50 only.
  - [run] (less likely) The reed's free ringing found on the shawm: here `-imp` decays (higher damping, `qr` 0.3), but the same
    one-sample-late coupling of the swept flow is in the code.
  - The waveguide and the design's model disagree on shaded holes (24-43 c on 'h'; designs.cc's "passive" notes of the shaded
    fingerings are the model's, e.g. D#4 "+81 c"): the fit cannot place them.

#### bagpipe (GM 110)
A conical chanter, G4 to A5, its reed blown by a bag at one pressure; drones as separate small pipes.
- [code] (high) The drones are not the family's model. `src/drone.h` is a delay line with a one-pole low-pass and a clipped
  reflection (the classic reed waveguide), mixed in at a fixed 0.1 (`src/reedplayer.cc:413-416`), not a bore with a reed, not
  radiated or placed as the chanter is. `tools/instruments.py:505` still says "the drones are not modelled".
- [code] (high) **[fixed 2026-12-03: a bagpipe part with no key under the chanter gets its drones from the plan (A3 and A2, from half a beat before its first note to its last; `PJ_BAGPIPE_DRONES`), and a drone key goes to the first piper's bag, not a voice of its own (three bagpipes, a bag each, before; the drone test passes). A file's low keys stay its drones. The drones' level against the chanter for the ear. Not heard yet]** Drones sound only for keys the file holds below G4: every key from A1 to F#4 on the program is a drone pipe tuned
  to that key (`src/ensemble.cc:306-309`, `src/reedplayer.cc:87-101`), four at most. A file with the tune alone has no drones (no
  mention of drones in `src/director.cc` or the plan in `src/midifile.cc`); a file whose tune goes under G4 gets drones for
  those notes instead of melody. Not checked by a run.
- [run] (medium) **[fixed 2026-12-03: F5 fingered as F#5 with the thumb half-holed (`hxxooooo`: -4 c, steady, 5 dB under its neighbours as a cross fingering is; the table's hxxxxhxo spoke A5), found with the new `PJ_TRYFINGER="77=hxxooooo"` trial; the check 15/15, none over 10 c]** F5 (key 77, the C natural's neighbour, a cross fingering) does not sound in its register and 3 notes are over
  10 c (the suite's log line 112; allowance a quarter).
- [code] (medium) **[fixed 2026-12-04: the chanter tuned just against the drones (`chanterJustCents`, src/calibrate.cc; `PJ_BAGPIPE_JUST`): the calibration learns each scale note at its just pitch (low and high G -4 c, B +4, C# -14, D -2, E +2, F# -16; the chromatic notes equal). Two causes found on the way: (1) in `-play` an ensemble's chord tuning (`Performer::setTuning`) turned the bag's ear back on, and it drew every note to equal temperament within ~0.4 s, so the chanter was in fact tuned by the ear, not the bore; the ear now aims at the just scale (`PJ_BAGPIPE_DEAF=1`: none; without it B4 held -26 c slurred from C#5 and C#5 squealed after F#5). (2) B4, G4 and G#4 have a second steady state the steady two players never met: seeds 2-7 held B4 at -31 c, G4 at +21 from rest; a wandering player more than `PJ_CAL_DEAFC` (15) c off now breaks in the calibration (`HeldTrial::mid`, the second half's median pitch), and B4 is learned on a damping that holds (5 of 6 off -> 1). In a tune (dry, drones off) every note within 2-7 c of its just pitch (before: all equal temperament); the tests pass. Open: G#4 -46 c in `-play`/`-seq` (-1 in `-note`; before as now; not on the Highland scale); in one of six lead-ins of the test tune the C#5 slurred down from a held F#5 squeals for 0.35 s (none in equal temperament); the tune's first note starts sharp, as before. Not heard yet]** **[tried 2026-12-03, not built: `ReedPlayer::pitchTrim` reaches the sound only through `Voice`'s resampler in a maqam, which the bagpipe skips since its drones share that output (a per-note shift would bend them too). Needs the chanter's own holes bored just (its fingerings' tenths in the design, recalibrated) or the drones on their own output. The offsets wanted against A: B +4 c, C# -14, D -2, E +2, F# -16, high G -4 (16/9)]** The chanter is tuned to equal temperament with A at 440 (`tools/instruments.py:499-500`); a piper's scale is just
  against the drones. The ear is off for the bag (`src/reedplayer.cc:33`), so nothing corrects it. Only the high G or E grace note
  splits repeated notes (`:150-162`); no doublings, throws or birls.
- [code] (low) The compass is nine notes and their chromatic neighbours; a tune above A5 folds down an octave.

#### Across the family
- [code] (high) Loudness is mostly a gain, not blowing. `velocityAsGain` is true for every wind (`src/instruments.cc:284-293`) and
  the velocity tables carry nearly the whole General MIDI curve: at velocity 8 the gain is -30.3 to -35.4 dB and at 127 +3.8 to
  +5.1 dB for every woodwind but the clarinet (-27.4, +0.6) where the curve itself is -35.0 and +5.0 (`src/velgain_data.h`). In
  `-play` the director's level is "~20 dB a unit, 16 of them the player's loudness" (`src/midifile.cc:152-155`). Expected: the
  tone changes little between soft and loud. The calibrations above show why: many notes hold a narrow range of blowing.
- [code] (high) Every instrument rests on a per-note calibration that hides the design's errors: lips, breath, jet length, softest
  and loudest dynamics, the reed's start offsets (`src/calibrate.h:13-31`). It is learned by playing the model with its noise, so
  it moves with the random seed (`tools/test.py:343-346`) and with the binary (the cache is keyed on it, `src/calibrate.cc:836-838`).
  A note that fails keeps default settings and is played regardless (`src/calibrate.cc:743`).
- [code] (high) **[partly 2026-12-02: `tools/design.py` refuses to overwrite it (PJ_DESIGN_OUT writes elsewhere to merge one instrument, PJ_DESIGN_FORCE=1 overrides), and the ocarina's breath is in the spec too; the other differences stand]** `src/designs.cc` says "Generated ... do not edit" and is hand-edited; `tools/instruments.py` no longer reproduces it.
  Differences read today: the oboe's reed (`meetAt` 0.75 in the spec; 0.55, contact 0.2 and `vibScale` 0.5 in the file, which the
  emitter cannot write, `tools/design.py:405-411`); the ocarina's breath (320/1300 against 400/7000 Pa); the bassoon's `prime` and
  the saxophones', bassoon's and duduk's `earStart`; ten shakuhachi fingerings and its length; the baroque flute above D6; the
  bagpipe's drone compass. `tools/design.py` with no argument fits and writes everything. EnglishHorn.md item 8 records the same
  state ("spliced, not regenerated").
- [code] (medium) Bores and holes are "typical", the positions fitted; "a keyed instrument here has a hole for each semitone of its
  lowest register ... and the upper registers add a vent" (`tools/instruments.py:9-14`). Only the concert flute is a measured
  instrument. Cross fingerings and forked notes of the keyed instruments are therefore not the real ones.
- [code] (medium) **[partly fixed 2026-12-03: `panflute` is found (its row renamed meanwhile); the four recorders measured each on its own keys (`-reinstrument recorder=<it>`, the tool's method), `recorder` (the alto's design) on the alto's row. Their breath moves nothing (every map flat, the old one too), so the line is their gain: now 20 dB a unit, where the fallback took 3 of it as breath that never came (17); their keys not evened by the K-weighted map (every note equally loud as heard, approved). Then the rest measured too: flute-c, baroque-flute and the bottle answer the breath cleanly (1.3-3 dB a unit, keys within 2-2.4 dB rms of their scale) and are evened as the others; the bagpipe and the shawm hardly (their breath -0.1 and 0.1 dB) and the shehnai's and duduk's maps scatter 5 dB, so those four take the map for the unit only. tools/linemap.py lists them all (a fourth item: the program reinstrumented), so a regeneration keeps them]** Volume lines: the loudness maps cover 15 of the family's names; `panflute` is stored as `pan-flute` and the four
  recorders as `recorder` (measured on the soprano's keys), so those five, and alto, bass, flute-c, baroque-flute, bottle, bagpipe,
  shehnai, duduk and shawm, take the fallback of `src/midifile.cc:144-147`.
- [note][code] (medium) No lungs: "The winds' breath is a gap, not a cycle. Their lungs are a pressure, with no fill: no phrase
  runs out of air" (Breathing.md section 2); the planned breaths and the heard intake are the trumpet's only ("Not done: ... the
  reeds and flutes with their own air", section 10; the breath plan and the air's noise are used for the trumpet only,
  `src/director.cc`, `src/hornplayer.h`). The pedal holds a
  note for ever (`Performer::setHold`).
- [code] (medium) **[2026-12-03, the reeds' bend: their ear aimed at the note and undid the lips' bend (a full wheel down: 2-9 c on the saxes, measured); now it aims where the wheel takes the note (`ReedPlayer::bendCents`, `PJ_REEDBEND`): a sax 100 c down and 40 up, the clarinet 60 / 25, the double reeds 50 / 25, the duduk 150 / 50 [est, players' reach]. Measured at a full wheel: alto C#4 -121 / +27, D5 -79 / +40, tenor C4 -62 / +26 (its F#3 only -24, the ear's +-0.4 clamp), clarinet -48 / +22, oboe -50 / +24, duduk -151 / +47; the level within 3 dB. The flutes' bend and the file's bend range untouched. Not heard]** Controllers: the mod wheel is not answered by any woodwind (`src/midifile.cc:7579-7587` lists who hears it);
  aftertouch is breath; pitch bend is the lips at a fixed size (uncovered x e^(+-0.3), a duct's breath x e^(+-0.4), a reed's lip
  force x e^(+-0.5)), with no bend range from the file.
- [code] (medium) In a maqam the winds are not tuned by fingers or lips: the voice's output is resampled by the quarter tone, and a
  reed's leftover start error (up to +-45 c) goes the same way (`src/voice.cc:323-354`, `src/reedplayer.cc:69-80`,
  `src/calibrate.cc:893`). Resampling moves the bore's resonances, key noise and breath noise with the pitch.
- [code] (medium) The suite's allowances: 90 or 95 % of notes sounding passes, a fifth of the notes may be over 10 c
  (`tools/test.py:280-303`); the fuzz run fails only on a non-finite sample or a reset, at any peak (`src/main.cc:217-219`). Among
  the reeds only the oboe has a played-notes check; the register map is the flute's, on six notes (`tools/test.py:257-271`).
- [note] (medium) Not judged by ear, by the notes: the English horn; the practised slurs of clarinet and oboe; the tongued intervals
  of the saxophones, bassoon, clarinet, oboe, English horn; the bottle's glass level and key tuning; "the pieces with the lines on
  not yet heard" (commit 34e9ad9).
- [code] (low) Each model has its own rate: 24 kHz for the bassoon, baritone and bass flute, 36 kHz for the tenor saxophone, alto
  flute and bass recorder; resampled to 48 kHz.
- [code] (low) No rule breaks found in the family's sources: every noise is `Rng` (`src/tube.h:236-238`, `src/windplayer.h:59-60`,
  `src/drone.h`); a drone's seed is the integer `midi * 7 + droneNext_` given to `Rng::reseed` (`src/reedplayer.cc:98`). No drawn
  waveforms are manipulated here, so the wave-length rule has nothing to apply to.
- [note] (low) Stale documents: MANUAL.md's range table (saxophones, oboe, bassoon, shawm) and its "Status" table (oboe 22/28,
  duduk C4 silent, ocarina F5) disagree with the code and the suite's log; `src/reed.h:73` and `src/reed.cc:147, 202` call the
  meeting blades "Experiments, off by default" while the oboe, English horn and baritone use them.

#### Not looked at
- `research/tenor_rasp.md` is about the tenor singer's voice, not the tenor saxophone; nothing for this family in it.
- `src/glass_data.h` is a plate used by a synth lead (`src/lead.cc`); the bottle's glass is in `src/flute.cc`.
- `src/recorders.*`, `src/joins.*`, `src/slurs.cc`, `src/heldaim.h`, `src/bore.*`: skimmed or not read; the parts they serve are
  approved or pass the suite. `src/calibrate.cc` was read by its comments and its ranges, not line by line.
- `review/code.md`, `review/numerics.md`, `review/pads.md`, `review/player.md`: read by their headings only; they describe the
  state of 2026-11-11 and PLAN.md records what was done since. `review/jet.md` and `review/geometry.md` were read; what I kept
  from them is only what later notes or today's runs still show.
- Not checked by a run: the bottle's silent soft low notes in a line, the bagpipe's keys below G4, the baroque flute's A6, the
  shakuhachi's D#4 and E5, whether a file's wide pitch bend is heard at the written size, any real instrument's dimensions or
  blowing pressures (none in the repository beyond the concert flute's).

## 12. Synthesizers and sound effects

### 12.1 Measured

| Instrument | Own octave | Worst tuning, c | Level span, dB | Velocity 16 to 127, dB (C3/C4/C5) | Brightness ratio | Start, ms | 60 ms note, dB | Ten keys, peak | Largest peak |
|---|---|---|---|---|---|---|---|---|---|
| lead-square | C2..C7 | -2 (C4) | 17 | 30/29/28 | 1.30/1.27/1.22 | -2 | -1 | 0.81 | 0.96 |
| lead-saw | C2..C7 | -1 (C2) | 14 | 30/29/29 | 1.42/1.45/1.52 | -3 | -1 | 0.96 | 0.98 |
| lead-calliope | C2..C7 | +3 (C3) | 30 | 28/28/31 | 0.98/1.01/0.99 | 1 | -2 | 0.45 | 0.52 |
| lead-chiff | C2..C7 | +0 (A6) | 19 | 33/29/29 | 1.07/1.08/1.02 | -2 | -1 | 1.11 | 1.11 |
| lead-charang | C2..C7 | +3 (F#4) | 22 | 28/32/29 | 0.61/1.39/1.31 | -3 | -1 | 0.69 | 0.69 |
| lead-fifths | C1..A1 | -1 (F#1) | 5 | 30/29/30 | 1.29/1.40/1.60 | -2 | -1 | 0.57 | 0.57 |
| lead-bass+lead | C1..A1 | -1 (A1) | 4 | 28/27/27 | 1.20/1.33/1.52 | -3 | -3 | 1.26 | 1.45 |
| lead-bass+lead-nolfo | C1..A1 | -1 (A1) | 3 | 28/25/27 | 1.49/1.46/1.49 | -3 | -2 | 1.26 | 1.26 |
| lead-fusion | C1..A1 | +1 (A1) | 2 | 30/29/26 | 1.18/2.04/2.00 | -2 | -1 | 0.74 | 0.74 |
| lead-fusion-hot | C1..A1 | +1 (A1) | 3 | 30/30/27 | 1.07/1.95/1.93 | -2 | -1 | 0.77 | 0.79 |
| pad-new-age | C2..C7 |  | 14 | 32/29/28 | 1.61/1.01/1.58 | 17 | -12 | 0.25 | 0.27 |
| pad-warm | C1..C5 | +5 (C4) | 15 | 31/30/30 | 1.08/1.38/1.09 | 43 | -16 | 0.38 | 0.38 |
| pad-polysynth | C2..D#6 | +1 (F#2) | 13 | 34/30/31 | 1.50/1.22/1.10 | 0 | -1 | 0.74 | 0.74 |
| pad-bowed | C2..C7 | +1 (C3) | 9 | 30/30/30 | 1.08/1.05/1.08 | 39 | -18 | 0.37 | 0.39 |
| pad-metallic | C2..C7 | +1 (C7) | 18 | 30/29/29 | 0.09/0.08/1.14 | -2 | -8 | 0.67 | 0.98 |
| pad-halo | C2..C7 | +1 (F#6) | 10 | 24/28/24 | 1.26/1.47/1.21 | 3 | +1 | 0.40 | 0.40 |
| pad-sweep | C2..C7 | +8 (C3) | 19 | 30/23/37 | 1.44/0.98/1.11 | 48 | -19 | 0.29 | 0.38 |
| fx-rain | C1..C7 | +4 (C2) | 23 | 19/33/33 | 0.10/0.13/0.35 | -4 | +0 | 1.61 | 1.61 |
| fx-soundtrack | none read | -4 (A5) | 30 | 28/32/33 | 1.19/1.26/1.10 | 316 | -44 | 0.98 | 0.98 |
| fx-crystal | C3..C7 | -2 (A3) | 16 | 37/35/28 | 1.66/1.22/0.96 | -4 | +2 | 0.84 | 0.84 |
| fx-atmosphere | C1..C8 | -3 (C8) | 23 | 25/22/25 | 1.69/1.15/1.29 | -2 | -1 | 1.04 | 1.04 |
| fx-brightness | C1..C8 | -0 (F#2) | 20 | 28/27/27 | 1.21/1.19/1.26 | -1 | -0 | 1.15 | 1.15 |
| fx-goblins | C1..C8 | -16 (F#2) | 37 | 31/18/25 | 0.62/0.89/0.68 | 456 | -49 | 1.21 | 1.21 |
| fx-echoes | C1..C8 | +2 (C2) | 27 | 28/27/28 | 1.03/1.13/1.24 | -3 | -4 | 1.13 | 1.13 |
| fx-sci-fi | C1..C8 | +5 (A1) | 13 | 18/13/10 | 1.19/1.13/1.07 | -4 | -1 | 1.13 | 1.13 |
| fret-noise | D#1..A2 |  | 2 | 9/8/7 | 0.92/0.95/0.88 | 6 | -2 | 0.14 | 0.17 |
| breath-noise | none read |  | 8 | -1/19/-0 | 1.08/1.02/1.01 | 18 | -16 | 0.04 | 0.05 |
| seashore | C3..A5 |  | 7 | 10/8/6 | 0.46/0.33/1.05 | -66 | -5 | 0.22 | 0.64 |
| bird-tweet | none read |  | 11 | 26/27/24 | 1.21/1.01/1.05 | 9 | +0 | 0.10 | 0.38 |
| telephone | F#6..C8 |  | 2 | 1/1/-1 | 0.62/1.20/1.25 | 118 | -80 | 0.31 | 0.54 |
| helicopter | A7..C8 |  | 1 | 16/13/14 | 0.97/0.97/1.02 | -77 | -11 | 0.15 | 0.21 |
| applause | none read |  | 4 | 24/25/27 | 0.99/0.96/1.01 | -3 | +0 | 0.95 | 1.26 |
| gunshot | none read |  | 1 | 27/25/25 | 1.00/1.00/1.00 | -4 | -0 | 2.27 | 2.41 |

- **lead-square** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -69 dB alone; sounds before its first note at -74 dB in the room.
- **lead-saw** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -69 dB alone; sounds before its first note at -76 dB in the room.
- **lead-calliope** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: steps between neighbours: C2 to D#2 +8 dB, D#3 to F#3 +6 dB; C3 in the room, lines on: a harder key softer: 112 to 127 -3 dB; velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); sounds before its first note at -72 dB alone; sounds before its first note at -77 dB in the room.
- **lead-chiff** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -69 dB alone; sounds before its first note at -75 dB in the room.
- **lead-charang** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -74 dB alone; sounds before its first note at -82 dB in the room.
- **lead-fifths** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -72 dB alone; sounds before its first note at -79 dB in the room.
- **lead-bass+lead**: sounds before its first note at -70 dB alone; sounds before its first note at -78 dB in the room.
- **lead-bass+lead-nolfo**: sounds before its first note at -73 dB alone; sounds before its first note at -77 dB in the room.
- **lead-fusion** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -75 dB alone; sounds before its first note at -79 dB in the room.
- **lead-fusion-hot** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -78 dB alone; sounds before its first note at -79 dB in the room.
- **pad-new-age** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: C3 in the room, lines on: a harder key softer: 112 to 127 -3 dB; a 60 ms note is 12 dB under a 1 s note; sounds before its first note at -79 dB alone; sounds before its first note at -83 dB in the room.
- **pad-warm** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: starts late: median 43 ms; a 60 ms note is 16 dB under a 1 s note; sounds before its first note at -75 dB alone; sounds before its first note at -80 dB in the room.
- **pad-polysynth** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: sounds before its first note at -71 dB alone; sounds before its first note at -77 dB in the room.
- **pad-bowed** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: a 60 ms note is 18 dB under a 1 s note; sounds before its first note at -69 dB alone; sounds before its first note at -76 dB in the room.
- **pad-metallic** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: steps between neighbours: C2 to D#2 +7 dB; sounds before its first note at -66 dB alone; sounds before its first note at -68 dB in the room.
- **pad-halo** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: steps between neighbours: D#6 to F#6 +6 dB; C3 in the room, lines on: a harder key softer: 112 to 127 -6 dB; C4 in the room, lines on: a harder key softer: 64 to 88 -3 dB; sounds before its first note at -75 dB alone; sounds before its first note at -78 dB in the room.
- **pad-sweep** **[2026-12-03: silent before its first key now (2.7: the circuits' pre-key silence)]**: steps between neighbours: C2 to D#2 +8 dB, F#5 to A5 -14 dB, C6 to D#6 +10 dB, D#6 to F#6 -14 dB; C3 in the room, lines on: a harder key softer: 112 to 127 -4 dB; C4 alone: a harder key softer: 112 to 127 -3 dB; starts late: median 48 ms; start uneven over the keys: 11 to 312 ms (latest D#7); a 60 ms note is 19 dB under a 1 s note; sounds before its first note at -74 dB alone; sounds before its first note at -80 dB in the room.
- **fx-rain** **[looked at 2026-12-03: through `-play` C4 64/88/112/127 -35.4/-32.9/-24.2/-22.9 dB; C3 and C5 127 under 112 by 4-5 dB, its drops random; left]**: steps between neighbours: C3 to D#3 +8 dB, C4 to D#4 +6 dB, D#5 to F#5 -8 dB, F#5 to A5 +8 dB; C3 alone: a harder key softer: 88 to 112 -5 dB.
- **fx-soundtrack**: steps between neighbours: F#3 to A3 +7 dB; starts late: median 316 ms; start uneven over the keys: 212 to 519 ms (latest D#1); a 60 ms note is 44 dB under a 1 s note.
- **fx-crystal** **[2026-12-03: the -play spread was mostly the director's hairpins and final ritardando on a one-part file; with `PJ_DIRECTOR=0` one key's strikes spread 9.0 dB, now 4.8 with the hammers' spots (`PJ_GLASS_HAMSPOT`); looked at 2026-12-03, its velocity: played directly C4 rises 64 -> 127 by 5.8 dB, monotonic; in `-play` one key at one velocity comes -28 .. -37 dB by where in the piece it falls (the third of four notes the loudest whatever its velocity), so the reading was that spread, not the velocity. The spread itself open]**: steps between neighbours: D#3 to F#3 +12 dB, F#3 to A3 -8 dB, C4 to D#4 +7 dB, C5 to D#5 +11 dB, F#5 to A5 -8 dB, A5 to C6 +6 dB; C3 in the room, lines on: a harder key softer: 112 to 127 -3 dB.
- **fx-atmosphere**: steps between neighbours: C6 to D#6 -8 dB, D#6 to F#6 +8 dB, A6 to C7 +6 dB, F#7 to A7 +7 dB; C4 alone: a harder key softer: 112 to 127 -4 dB; C5 alone: a harder key softer: 112 to 127 -3 dB.
- **fx-goblins**: off by 10 c or more: F#2 -16, C3 -10; steps between neighbours: D#2 to F#2 +10 dB, C3 to D#3 +7 dB; 25 dB or more under the median (silent or nearly): C1, D#1, F#1, A1, C2; starts late: median 456 ms; start uneven over the keys: 2 to 699 ms (latest D#4); a held note moves +6 dB from its second to its eighth second; a 60 ms note is 49 dB under a 1 s note.
- **fx-echoes**: steps between neighbours: C3 to D#3 +8 dB; a held note moves -13 dB from its second to its eighth second.
- **fret-noise**: velocity moves the level by under 10 dB (9, 8, 7).
- **breath-noise**: a 60 ms note is 16 dB under a 1 s note.
- **seashore**: start uneven over the keys: -88 to 270 ms (latest C1); a held note moves -20 dB from its second to its eighth second; eight strokes in a second differ by 22 dB.
- **telephone**: velocity moves the level by under 10 dB (1, 1, -1); starts late: median 118 ms; a 60 ms note is 80 dB under a 1 s note; eight strokes in a second differ by 11 dB.
- **helicopter**: C4 in the room, lines on: a harder key softer: 16 to 40 -3 dB; C5 in the room, lines on: a harder key softer: 16 to 40 -3 dB; velocity does not move the spectrum's centre (within 5 % at C3, C4, C5); start uneven over the keys: -89 to 245 ms (latest C1); a held note moves +6 dB from its second to its eighth second; a 60 ms note is 11 dB under a 1 s note; eight strokes in a second differ by 10 dB.
- **applause**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).
- **gunshot**: velocity does not move the spectrum's centre (within 5 % at C3, C4, C5).

**Reading the table.** Slow starts and vanishing short notes are what pads and several effects are. Open by the meter: every lead and pad sounds before its first note (2.7); pad-sweep steps of 14 dB between neighbours high up and a start to 312 ms; pads softer at 127 than at 112 in the room (halo -6 dB, sweep -4); fx-crystal steps of 11 to 12 dB; fx-goblins silent C1 to C2; fx-echoes' held note falls 13 dB; the telephone does not answer velocity (1 dB) and a 60 ms note is 80 dB down, so a short key gives no ring; the seashore's and the helicopter's strokes differ by 22 and 10 dB, which is their own slow motion and not a fault of the strokes.

### 12.2 Read in the sources and the notes

Read on 2026-12-02 from the working tree. Line numbers are today's. `review/pads.md` (nine readers,
2026-11-25) lists many faults of the pads with line numbers of that day; where I cite it I say
whether today's code still has the thing. Runs: six `-inst NAME -note M` runs of the binary copy,
no `-o`; and two small scripts of my own (in the scratchpad, `weak/r09/`) that repeat a formula
of the source in Python. Those are marked [inferred], with what they computed.

One model, `Lead` in `src/lead.cc` with a table of patches (`kPatches`, lead.cc:186-363), makes
lead-saw, lead-square, lead-calliope, lead-chiff, lead-charang, lead-fifths, synth-strings-1/2,
synth-brass-1/2 and the pads new-age, warm, polysynth, bowed, metallic, halo, sweep. What they
share is under lead-saw; the others list only their own.

#### lead-saw (GM 82)
An analog voice computed part by part: an exponential converter charging a capacitor, a comparator
resetting it (the ramp), a four-pole transistor ladder (tanh at each stage, two steps a sample),
an OTA amplifier, RC envelopes, and a "board" the voices share (crosstalk, supply sag, heat, hum).
- **[fixed 2026-12-03]** the circuit (core, patch circuit, ladder) runs at 4x (`PJ_LEAD_OS`; the overdrive 6x and the wavefolder 8x on patches that play high: `PJ_LEAD_OSDRIVE` 1.5, `PJ_LEAD_OSFOLD` 2; the fusion, the singers, the plate at 1x), its resets band-limited over four samples (the integrated cubic B-spline, `PJ_LEAD_BLEP`), decimated by a Kaiser low-pass (flat to 20 kHz, 80 dB from 28 kHz, `src/decimator.h`): off the harmonics at C7, dry, no drift: lead-saw -38 -> -59 dB, square -38 -> -61, charang -27 -> -40, fifths (F6) -27 -> -42, synth-brass-1 -37 -> -55, pad-sweep -35 -> -54, polysynth -32 -> -49; a test (`leads`: "no aliasing at the top"). Cost about 340-500 ns a sample a voice (was about 150; charang 496). Heard 2026-12-03: "everything is a little better". [note, inferred] (high) The ramp aliases at high notes, and the test the design asked for was not written. The reset is band-limited by a two-sample polyBLEP at the sample rate, with no oversampling (lead.cc:1018-1034). `research/clock_fusion.md` ("Measured") records lead-saw's content off the harmonics at -49 dB at C4 and -40 dB at the worst (C6); `review/pads.md` ("Signal quality") measured -35 dB at C7 on the pads that use the same core and concluded "a 4-point polyBLEP would cure it". `research/synth_leads.md` section 7 requires a test "aliasing (components folded below the fundamental at -60 dB or lower at C7)"; `tools/test.py` `leads()` (lines 845-872) has tuning, fuzz, NaN and speed checks only. My own repeat of the formula at C7 gives the strongest folded components at -68 dB (1-5 kHz), -54 dB (5-10 kHz), -41 dB (10-16 kHz) against the fundamental, and the ninth harmonic 4.6 dB under an ideal ramp's.
- **[fixed 2026-12-03]** the late feedback made up in closed form (the cutoff's coefficient and the resonance's scale from the step's own phase, `PJ_LADDER_COMP`): at r 1.03 it sings at 1, 4, 10 kHz -12, -13, -14 c (was +9, +24, +68 c and at 10 kHz 70 dB weaker); a test. Heard 2026-12-03: "everything is a little better". [code, note] (high) The ladder's feedback is late and not compensated, so the resonance is mistuned and cannot sing where the comment says it does. The loop runs two explicit steps a sample with the feedback taken as the mean of the last two outputs (lead.cc:1576-1592). `review/pads.md` ("The circuits") derived: the resonance lands +28 c at 1 kHz, +99 c at 4 kHz, +180 c at 12 kHz, and needs r = 1.03, 1.12, 1.21 to oscillate. The code is unchanged. The knob reaches 1.05 (lead.h `resonance`), the knob ride clamps at 0.92 (lead.cc:2092), yet the comment at lead.cc:2054-2055 promises "the edge of self-oscillation (1.0; a little past it at the end: it sings)". Expected (interpolating those figures): no self-oscillation with the cutoff above roughly 2 kHz, and a resonant peak that lies sharp of the cutoff the player set.
- **[fixed 2026-12-03]** the wander's kick comes in over 5 ms and `g_`, `res_` ramp sample by sample to each block's setting: over 9 kHz on a held C3, dry, pad-warm -8.0 -> -45.0 dB, pad-bowed -9.4 -> -38.2, new-age -10.3 -> -12.2, each now where `PJ_FILTERWANDER=0` leaves it (-45.1, -39.0, -12.2); the total level unchanged. Not heard. [code, note] (medium) The filter's cutoff and resonance move in steps of 16 samples. `g_` and `res_` are set once a control block (lead.cc:991-992) and the output's make-up gain uses `res_` directly (lead.cc:1602). `review/pads.md` defect 3 measured steps "-15 to -20 dB re RMS at block boundaries" from the resonance wander's kicks, the main content above 9 kHz on dark notes; no slew has been added since. The wander is on by default (`PJ_FILTERWANDER` 1).
- **[fixed 2026-12-03]** the ladder now one step a fast sample at 4x, through the decimator; the amplifier's curve run at 2x between an interpolator and a decimator (`PJ_LEAD_OTAOS`; 30 samples late, the bleed and the halo's side delayed to match). On strings-1, warm and polysynth what is left off the grid is the pairs' intermodulation (the same at 16x). [code] (medium) The two "2x oversampled" ladder steps take the same input sample twice and the output is read after the second step with no low-pass (lead.cc:1576-1592). That helps the loop's stability, not the tanh stages' own aliasing. The OTA after it is `tanh(y/2)` on a signal of about +-2.3 V, at the sample rate (lead.cc:1607): a strong curve with no band limit. Expected: more folded content with an open filter than the ramp alone gives. `review/pads.md` judged oversampling "not needed"; not measured by me.
- **[fixed 2026-12-03]** the plain circuits (saw, square, calliope, chiff, charang, the strings, the brass, the pads but the choir) span C1..C8 (24..108): in tune at both ends (`-scale`; over C7 the autocorrelation tracker reads up to +6 c where a Fourier scan finds +0.5); pad-sweep's pair reads +9 c at D1 (slack 10). The fifths, the singers, the clocked voices, the glass and the drums keep theirs. Key levels beyond the fitted rows (36..84) take the edge value. [code] (medium) Keys outside C2..C7 (36..96, lead.cc:366) are moved by octaves into the compass (`Ensemble::fold`, ensemble.cc:303-317), though the converter and its autotune cover keys 0..120 (lead.cc:713-721). A lead used as a bass under C2 sounds an octave up.
- [code, note] (medium) What a file's controllers do: pitch bend is a fixed +-2 semitones (lead.cc:2026; no RPN bend range is read anywhere in `src/midifile.cc`); channel pressure adds level only (midifile.cc:7595); the mod wheel does nothing for a synth (midifile.cc:7579-7586 lists the instruments it reaches); CC 71-74 are not handled in the event loop (midifile.cc:7536-7594). A channel that sends CC 71 or 74 also loses the planned knob ride ("the file turns them itself", midifile.cc:6181-6183), so it gets neither.
- [code] (low) Velocity opens the filter as its square (lead.cc:2069-2070, "soft keys barely open it") and moves the level by +-20 % in live playing (lead.cc:2080); in `-play` a fitted row adds about 34 dB over the velocities (velgain_data.h:63). The two ways of playing answer velocity very differently.
- **[fixed 2026-12-03]** the board's first voice alone carries the hum (`Board::humOf`): pad-warm's eight-note chord, dry, 50 Hz -69.5 -> -78.5 dB re the whole, as one note's (-79.2); one note unchanged. [code] (low) The hum is added in every voice (lead.cc:1607) from one phase (lead.cc:140), so it adds coherently: `review/pads.md` defect 7 derives -90 dB becoming about -72 dB at eight voices. Unchanged. The mains are fixed at 50 Hz.
- [note] (low) The real-time model was to be checked against the circuit simulator's waveforms (synth_leads.md 6.5, 7: "harmonics 1-20 within 1 dB", "real-time model against the SPICE reference on stored waveforms"). No such test is in `tools/test.py`. The note also says the simulator was "not installed on this machine yet". The ladder is the explicit one of Huovilainen 2004, not the Newton solve of section 6.5.
- [run] `-inst lead-saw -note 96` printed "played 2095.2 Hz (+2 cents) clarity 1.00 ... pitch wobble 0.1 cents"; `-note 36` printed "+0 cents ... pitch wobble 0.4 cents". The tuning is sound.

#### lead-square (GM 81)
The same voice; a comparator on the ramp makes a pulse whose threshold a 0.6 Hz triangle sweeps (35..65 %).
- [code, run] (high) **[fixed 2026-12-03 (the window comparator, lead.cc `events`: both edges about the middle, the moving width's mean taken out); measured: `-inst lead-square -note 36` pitch wobble 0.7 c (was 3.8; lead-saw 0.4), `-note 48` 0.5 (was 2.4). synth-strings-1 and pad-polysynth read 4.1 and 7.0 c, their second oscillator and chorus]** Rule break: the pulse width modulation moves the pitch and leaves DC. The comparator's rising edge follows the threshold while the falling edge stays at the reset (lead.cc:1045-1061, width at lead.cc:779-781), so the middle of the pulse slides in time: a phase modulation of the fundamental. Expected from the figures: +-0.18 Hz alternately, +-4.8 c at C2, +-2.4 c at C3. Runs: `-inst lead-square -note 36` printed "pitch wobble 3.8 cents" where `-inst lead-saw -note 36` printed 0.4; `-inst lead-square -note 48 -secs 3` printed "pitch wobble 2.4 cents". The pulse's mean, (1 - 2 x width) x its level, is not removed before the ladder (lead.cc:1179): a 0.6 Hz sway of DC into the tanh stages. `src/clockosc.h` does the same job by the rule (both edges about the middle, the mean taken out, clockosc.h:408-410, 444); the analog pulse does not. The same code moves synth-strings-1 (width 30..70 %) and pad-polysynth (32..68 %).
- **[fixed 2026-12-03]** with the ramp (4x, four samples): -61 dB at C7. [code] (low) The pulse is band-limited like the ramp (two-sample polyBLEP at the sample rate): the aliasing finding of lead-saw holds, a little worse for a pulse's slower-falling harmonics. Not measured.

#### lead-calliope (GM 83)
The ramp rectified to a triangle and rounded by a tanh into a near-sine, with band-passed noise through a feedback comb at the note's period, and a slow pitch wobble.
- [note] (medium) A stand-in recorded as an open question: "Calliope and Chiff are named after pipes. Should they share the jet model instead ...? A listening comparison should decide." (synth_leads.md 9). The steam whistle is a rounded triangle and combed noise, not a pipe.
- **[fixed 2026-12-03]** the sine and the bow read the ramp delayed to the band-limited output's time (`vLate_`), at 4x. [code] (low) The "sine" is read from the raw ramp state `v_` (lead.cc:1183), not from the band-limited output, and its corners are not corrected; the ramp and the pulse come one sample later than it (lead.cc:1033-1034). Expected: small folded content at the top notes, and a one-sample offset between the layers of a mix (lead-chiff mixes all three).
- [code] (low) The comb's length follows the note without the vibrato or the wobble (lead.cc:776-777 against 753-759): the breath's pitch stands still while the tone's moves.
- [code] (low) Per-key level correction of -4.8 .. +7.0 dB fitted to SoundFonts (gmkeys_data.h:97): the largest among the leads.

#### lead-chiff (GM 84)
A mellow mix (sine, a little pulse and ramp) and, at each attack, a noise burst into a resonator at four times the note.
- [code] (low) The chiff is a filtered noise burst added after the ladder (lead.cc:1269-1279), the same on every note but for the velocity; see the open question under lead-calliope.
- [code] (low) Its fixed 30 % pulse puts a constant DC into the ladder (lead.cc:1179). The output's DC blocker takes it out at the end (tube.h:239), after the nonlinear stages.

#### lead-charang (GM 85)
Two ramps 7 cents apart through an asymmetric diode overdrive and a mid notch.
- **[partly fixed 2026-12-03]** at 6x (charang -27 -> -40 dB at C7; 8x gave -42 for 1.4 x the cost). [code] (medium) The overdrive has a gain of 8 into a tanh curve at the sample rate, with no oversampling or antialiasing (lead.cc:1247-1249), on two sources that already alias. The distortion guitar has both, and a test at -45 dB (tools/test.py:1816); the charang has neither. Expected: clear folded content from about C6 up. Not measured.
- [code] (low) The asymmetric curve makes DC before the ladder (lead.cc:1248); only the output's blocker removes it.

#### lead-fifths (GM 87)
A second core just under a fifth, pulled onto 3:2 by soft sync, the pair through a sine wavefolder.
- [code] (medium) **[answered by the circuit's oversampling (12.2): the folder runs at 8x on lead-fifths (4x, 2x more for a folder playing high); measured 2026-12-03 at F6, its top, the content off the pair's harmonics -42 dB (PJ_LEAD_OS=1: -27)]** The wavefolder is `sin(1.4 x)` on the sum of two ramps at the sample rate (lead.cc:1258), with an argument up to about 2.5 radians: new harmonics with no band limit. Expected: folded content at high notes. Its compass stops at F6 (lead.cc:372), the others' at C7.
- [note] (low) Open question left in the note: "Can 3:2 locking be made robust without audible waveform modulation?" (synth_leads.md 9). The lock itself is tested (3:2, tools/test.py `tuned`).

#### lead-bass+lead (GM 88) and lead-bass+lead-nolfo
Two staircase oscillators (a 32-step resistor ladder walked by a counter) 4 cents apart on clocks every voice shares, a saw and pulse at 8' and a loud folded triangle at 16', into the ladder at about 20 mV; the triangle's 62 steps each wander in length; a twin of the triangle for the right ear. Band-limited at four times the sample rate with a 64-tap low-pass (clockosc.h:108-116, 308-331).
- [note] (high) Not judged by ear, by TODO.md ("Bass + lead: not yet judged by ear"): "The spread of the 62 LFOs, the attack's strength, the stereo width", and whether to keep its octave under. The owner did approve the two voices as such ("organic, analog"; the still one "like I remember ..."; bass_lead.md, lines 174-175).
- [note] (medium) The wave knobs: "The even maps were computed, not yet heard. Not checked: H^x against the true power of the cascade; pitch dependence of the maps." (wave_morph.md 8). Two knobs pass the 1 dB loudness aim by 0.1 and 0.03 dB (same section). The knobs exist only on this patch (`setKnob`, lead.cc:1858); "The bass + lead's knobs on the synth basses: not built" (TODO.md).
- [code, note] (low) Next to the waveform rule: in the steady state the walking triangle's fundamental is not held, only the period's length and the mean (clockosc.h:413-420; the hold applies to the attack and to the twin, clockosc.h:641-664). wave_morph.md 11 gives the size: 2.7 c, "the same as with no attack", f/2 and f/3 at -97 and -91 dB. The owner has heard and kept this voice, so it is a remark, not a fault.
- [note] (low) "The pulse ... which way the comparator goes was not read from the drawing" and "The ... resonance law is not modelled" (bass_lead.md, section 6, items 2 and 5).
- [code] (low) "Shared clock" means only that a voice's clocks have no error of their own (clockosc.h:143); each voice still has its own counters. Every voice then beats at exactly the same rate, as the note says the original did.
- [inferred] (low) The 64-tap low-pass after the 4x oscillators is 0.5 dB down at 15 kHz, 2.6 dB at 18 kHz and 18 dB at 24 kHz (my repeat of clockosc.h:108-116). A little top is lost and what lies between 24 and 28 kHz folds back at -18 .. -44 dB into 20-24 kHz, above hearing.

#### lead-fusion, lead-fusion-hot (no GM program)
Three staircase oscillators, each on its own drifting clock, mixed hot into the ladder. The owner heard both and kept both.
- [code] (medium) **[fixed: both are in the `leads` group now; run 2026-12-03: tuned (61 notes, worst 1 c modulo the octave), fuzz, NaN recovery, 270 / 327 ns a sample]** Not in the test suite at all: `grep -c fusion tools/test.py` gives 0. The `leads` group's list (tools/test.py:853-858) has the bass + lead and the synth basses but neither fusion, so no tuning, fuzz, NaN or speed check runs on them.
- [note] (low) "Not built: the output patched back into the external input, its noise, its keyboard's low-note priority, its 1/3 and 2/3 tracking (ours is 1/2)" (clock_fusion.md). The clocks' wander, flicker and jitter figures are marked [E], estimates.
- [code] (low) Level, GM level and velocity rows are lead-saw's, copied ("as lead-saw", velgain_data.h:64-65, gmlevels_data.h:98-99).
- [run] `-inst lead-fusion -note 60` printed "played 130.8 Hz (-1201 cents) ... pitch wobble 264.6 cents, level wobble 25 %": the tracker follows the 16' oscillator and seems to jump between octaves. Not a fault by itself, but `-note` and `-scale` cannot vouch for this voice.

#### synth-strings-1 (GM 51), synth-strings-2 (GM 52)
Two detuned ramps (12 and 20 cents), a swept pulse on the first, slow envelopes, a chorus.
- **[fixed 2026-12-03, heard: better]** the three-line ensemble in place of the chorus on synth-strings-1/2 (`PJ_STRINGS_ENSEMBLE` 1; 0 the chorus; the two share one line, so not both), level-matched within 1 dB. [code, note] (medium) The string machine's ensemble was built and is not used. `LeadPatch::ensemble` (three delay lines, 120 degrees apart, lead.cc:1481-1503) is set by no patch; the strings use the two-tap chorus instead (`p.chorus = 1`), while the comment says "the bucket-brigade ensemble (chorus)" (lead.cc:257-258). `review/pads.md` ("Code and prose") noted the dead field; still so. `xring` is dead the same way (lead.cc:1190).
- [code] (medium) **[fixed 2026-12-03 with lead-square's: the window comparator is the voice's own (`Lead::events`), every patch with a pulse has it; checked]** synth-strings-1 has lead-square's one-edged pulse sweep (30..70 %): the pitch and DC finding there.
- [code, note] (low) The chorus is one mono line per voice, before the amplifier, its two taps as loud together as the dry sound (lead.cc:1504-1528). `review/pads.md` measured level swings of 11-20 dB on a held pad note from it and a 0.6 Hz line shared with the pulse sweep (both 0.6 Hz: lead.cc:779, 1510). Unchanged; whether it suits the strings is for the ear.

#### synth-brass-1 (GM 63), synth-brass-2 (GM 64)
Two ramps 6 cents apart (1), or a ramp and a 40 % pulse (2); the filter opens after the amplifier and overshoots.
- [code] (low) The "bwah" depends on velocity squared (lead.cc:2070): at a soft key the filter stays near its dark rest (cutoff -8 and -10 semitones), so the brass character is there only for hard keys. Expected, not measured.
- Nothing else found beyond lead-saw's list. Compass 36..89.

#### pad-new-age (GM 89)
A sine-and-ramp pad with a bell at each attack (the two cores' rounded triangles multiplied, a ratio 2.76 apart).
- **[fixed 2026-12-03]** the bell is added after the amplifier, its level the key's (`PJ_BELL_POST`, `PJ_BELL_LV` 0.67): its top 20 ms after the key, -28.9 dB (it swelled to -29.0 at 320 ms); a test. Heard 2026-12-03: "everything is a little better". [code, note] (medium) The bell has no strike: it is added before the amplifier, whose attack is 0.18 s (lead.cc:1280-1286 against 1607), so it swells in. `review/pads.md` ("Synthesist's notes") found this; unchanged.
- [code] (low) The bell is a product of two un-band-limited shapes at the sample rate (lead.cc:1284-1285); `review/pads.md` measured "bell products -40" dB at the top.
- [note] (low) `review/pads.md`: its level on a chord 5-7 dB under the other pads, and a held note swinging 12-20 dB with the chorus. The level tables were refitted since (gmlevels_data.h:107); not rechecked.

#### pad-warm (GM 90)
Two ramps 8 cents apart with a sine and an octave divider, a low cutoff, an "output transformer", the chorus.
- [code, note] (medium) The transformer is a gain that dips with a low-passed copy of the voltage (lead.cc:1377-1383), per voice and before the amplifier. `review/pads.md`: "a gain modulator on voltage, not flux ... no magnetising high-pass ... no hysteresis", and because it sits before the amplifier the harmonic profile is "the same within 0.1 dB at -dyn 0.1 and 1.0" and chords do not intermodulate. The header says such parts come "after the amplifier" (lead.h, the patch's comment on xfmr and echo). Unchanged.
- [note] (low) `review/pads.md`: the octave divider "duplicates the bass" in a mix (sub 0.3, still so at lead.cc:299) and the top octaves are dull (C6: second harmonic -20 dB).

#### pad-polysynth (GM 91)
A swept pulse, the ramp and an octave divider through a high-pass, the ladder and the chorus.
- [code] (medium) **[fixed 2026-12-03 with lead-square's (the window comparator, both edges about the middle, the moving mean out)]** The one-edged pulse sweep (32..68 %): lead-square's pitch and DC finding.
- **[fixed 2026-12-03]** pad-sweep -35 -> -54 dB at C7 (the lead-saw item). [note] (low) `review/pads.md` measured its aliasing as the worst of the pads with pad-sweep: -35 dB at C7, -47 dB at C6.

#### pad-bowed (GM 93)
The ramp and a sine, a burst of noise near each reset "where the bow lets go", four fixed band-passes as a wooden body.
- [code, note] (high) A sketch of a bowed string, not a model: there is no string and no friction. The bow is noise gated by the ramp's phase (lead.cc:1192-1198) and the body four fixed band-passes (lead.cc:951-958), while the same file has a real stick-slip bow for the pipes and the glass (lead.cc:1287-1310). `review/pads.md` called it the weakest pad ("still": level s.d. 0.09-0.23 dB) and proposed the pipes' friction on string modes (idea 3). Unchanged.
- [code] (low) The largest per-key correction of the family, -7.5 .. +6.0 dB (gmkeys_data.h:107); `review/pads.md` traced 8.4 dB of its unevenness to C4 sitting on the 280 Hz body band.

#### pad-metallic (GM 94)
Four metal pipes a key, three bending modes each, two struck by felt hammers and two bowed by stick-slip friction, joined at the top, coupled to the room; the ramp a quiet layer under them.
- **[fixed 2026-12-03]** the bow leaves the pipe as the envelope ends (its speed and weight from 5 % of the level to none): keys 86-96 at velocity 100, dry, 20 s after the release -92 dBFS (the board's 50 Hz alone), was -66 to -69 dBFS at 14.4 and 21.2 kHz; the notes and their first second of release within 0.2 dB at C3, C5, C7, velocities 30 and 100. Not heard. [note, code] (high) "pad-metallic whistles forever on high keys" (`review/pads.md` defect 1, measured: keys 86-91, 95, 96 leave a steady tone at 13.6-21.2 kHz, on key 96 only 40 dB under the note). The cause named there is still in the code: the bow's speed never reaches zero (`vb0 = 0.04 + 0.22 * lv`, lead.cc:1298) and the friction uses the last sample's velocity. Not rechecked by a run (it needs a recording).
- [note, code] (high) **[narrowed, measured 2026-12-03: twenty 5 ms C5s 0.2 s apart now peak at -13.3 dBFS against -15.7 for the held six-note chord (one stroke -31.4); the file ends at -91 dBFS (the ring-out). A struck pipe that rings on after the key is the design's ("a struck pipe rings out after the key"), so no damping at the release was added; twenty strikes on a ringing pipe building 18 dB over one is what a pipe does]** The pipes bypass the amplifier (lead.cc:1621) and every strike adds hammer energy: defect 2 measured twenty 5 ms notes peaking at -3 dBFS against -10 for a held six-note chord, and the pipes still at -44 dB when a file ends. Nothing damps the pipes at the key's release; each pipe's first mode has a T60 of 4 s whatever the note (lead.cc:879).
- [code, note] (medium) **[fixed by 2026-12-03 (read): each mode its own slot, 3 k + m, one over 0.45 fs silenced in place (lead.cc, the pipes' setup)]** Mode slots are renumbered when a mode passes 0.45 fs (`continue` before `++n`, lead.cc:878): under a bend near the top, one mode's state becomes another's (defect 6, reproduced there at -68 dB). Unchanged.
- [code, note] (medium) Each attack strikes two pipes chosen at random and bows the other two (lead.cc:826-845). `review/pads.md`: "a lottery: over six identical attacks the 1.2x partial ran from -1 to -72 dB". Deliberate by its comments, but the same key sounds a different chord each time.
- [code] (low) Its level trim is +10.8 dB (levels_data.h:143), far from the others' -3.4 .. +1.5: the pipes' own scale (`5.0`, `0.4 * y`, lead.cc:1373-1375) is set by hand.
- [code] (low) **[fixed 2026-12-03: the comments name the key's top ratio, -9/-12/-12 dB, two struck and two bowed]** Stale comments: lead.h and lead.cc:320-324 still say "3.5 x", "each bowed", "half as loud"; the code has a per-key top ratio, two pipes struck, and -9/-12/-12 dB (lead.cc:826-902).

#### pad-halo (GM 95)
A soft source and pitched breath through five formant resonators in cascade, each with a compressor steered by the others' delayed level, each key with its own formants and places; a chorus and a regenerating echo.
- [code] (high) Much of this voice is a stack of patches on its own behaviour, and the comments say so: a per-resonator compressor, a floor on the delayed level ("at an attack it is still silence, and every gain would leap to its limit"), a cap ("the five stages cannot pile up"), an averaging window that grows from the attack, then a leveller that takes "three quarters of a key's own excess" out (lead.cc:1397-1479). The levelling exists because "each key's formants meet its harmonics differently (the whole 1.3..3 x the source over the keys, ~7 dB)".
- [note, code] (medium) Each key has its own vowel, by a Halton sequence over the key number (lead.cc:800-818). `review/pads.md`: "centroid 371-1036 Hz and t90 0.04-2.2 s between neighbouring keys", and the swell the patch's comment promises ("~0.5 s to full", lead.cc:331-334) "is not there: level is flat from 50 ms". The comment is still in the code.
- [code] (low) The echo's "compander" is a static soft clip in the loop (lead.cc:1823); a real one pumps (`review/pads.md`). Its tail outlasts the 1.5 s for which `-play` keeps a released voice (midifile.cc:4867): defect 4 measured tails cut to nothing by a new note 1.7 s after a release. Unchanged; it holds for every pad.
- [code] (low) Two time constants are function-local statics computed from the first voice's sample rate (lead.cc:1421, 1476). Harmless while every instrument is 48 kHz.

#### pad-sweep (GM 96)
Two ramps 10 cents apart, a resonant ladder opened over seconds, a six-stage phaser.
- [note, code] (medium) The sweep is where the ladder's late feedback shows most: `review/pads.md` found "the effective Q falls from about 17 to 6 as the filter opens". And the opening "is over by 2 s", a 10 s note seeing "barely one phaser cycle" (0.12 Hz, lead.cc:359).
- [code] (low) The phaser runs per voice with its own phase (lead.cc:929-937), so a chord's notches do not move together; the review's idea 8 (one phaser) is not built.

#### fx-crystal (GM 99)
A glass "plate" as 64 tabulated modes of a 16 x 16 torus with varying mass, struck by two felt hammers at random places and bowed by stick-slip friction; two pickups; coupled to the room.
- [note, run, inferred] (high) **[passes, run 2026-12-03: "fx-crystal: the first mode on the note: worst 1 c (C3, C4, C5)"]** Open fault, pitch: "fx-crystal: its first mode is 38 cents off (C3, C4, C5) in the leads test" (TODO.md, "Faults found"; the check is tools/test.py:894-916). The mode table has a pair at 1.021675 x the first mode (glass_data.h:7), which is 37 cents: the test's peak is that pair, not the first mode, so either the bow or the pickups favour the pair, against what lead.cc:1660-1667 and 1705-1722 intend. My run `-inst fx-crystal -note 60` printed "played 276.0 Hz (+92 cents) clarity 0.91 ... pitch wobble 58.3 cents, level wobble 99 %" (the tracker is known to be fooled by the cluster 1, 1.022, 1.164; the 99 % level wobble shows how strongly the cluster beats).
- [code] (medium) The pitch of a strike depends on a random place: "A strike near its nodal lines lets the 1.164 mode lead, ~2.6 semitones up: the hammer's place is part of the sound" (lead.cc:1665-1666). Deliberate and written down, but with the fault above it means the note's pitch is not secured by anything. **[measured 2026-12-03: 16 strikes each of C4 and E4 (0.05-0.55 s): the 1.164 mode 7 to 41 dB under the first (median -24); the first mode leads in all 32, and the fault above passes. No change]**
- [code] (medium) Patches round the pickups: random pixel pairs redrawn up to 64 times until the first mode is at least a third of the largest difference, a sign flip so the middle does not cancel the note, and both sides scaled to their mean (lead.cc:513-567). The bow's place is the best of twelve random tries (lead.cc:1705-1722).
- [code] (low) The object is an invention (edges joined into a torus avoid a real plate's boundary); the decay is 6 s for the first mode on every key (lead.cc:1674); keys under C3 are folded up (compass 48..96, lead.cc:396). `research/fx_sounds.md` has one line on it, no measurements and no comparison.

#### fx-rain (GM 97)
Rain (drop sizes and rates from the meteorology) on tuned glass bowls with water: modal bowls, impact ticks, entrained bubbles.
- [code] (medium) **[looked at 2026-12-03: the row corrects the model's own touch, which rises faster at the top; the sound, dry, C4 held 3 s, velocity 8 to 127 in steps of 8: -55.3 -53.0 -49.8 -50.4 -46.9 -45.2 -42.6 -40.9 -36.2 -37.4 -33.5 -30.0 -29.5 -27.8 -25.3 -23.9 dB, rising 31 dB, its two dips (0.6, 1.2 dB) the rain's own draws: no fault]** Its velocity row is not monotone: +2.5 dB at the fifth and sixth steps falling to -3.0 dB at the top (velgain_data.h:44). The touch is the rain rate, and the table bends the model's loudness back to a SoundFont-like curve.
- [note] (low) "key-to-key level scatter (dB) 3.9" against the fonts' 0.19-0.54 (fx_sounds.md, the comparison table): each note's level varies by its own rain. Per-key correction -4.4 .. +5.5 dB (gmkeys_data.h:111).
- [code] (low) **[fixed 2026-12-03: the note giving way fades over 10 ms (a smoothstep, `src/steal.h`) in all six; 40 keys in a row, the burst above 12 kHz at a steal against an ordinary key's: atmosphere +69 -> +23 dB (ordinary +22), goblins +43 -> +1.3 (+1.1), echoes +90 -> +41 (+39), brightness +5 -> +1.5. Not heard]** At most 24 notes; the 25th erases the oldest released one, or else the oldest, at once (rain.cc:148-151), without a fade. The same in soundtrack, atmosphere, brightness, goblins (24) and echoes (32).
- Nothing else found by reading the header and the limits; the inner loop was not read line by line.

#### fx-soundtrack (GM 98)
An aeolian harp: wake oscillators along four strings a key locking to the strings' modes, a shutter for the key.
- [note] (medium) "The onset is slow (~0.8 s): fast passages on program 98 will sound late and soft." (fx_sounds.md, FX 2, Limitations).
- [note] (medium) "The capture band is narrow: a wind +-2 % off at the key leaves a note silent." The steady blower is what prevents it (same section; soundtrack.cc:200-201).
- [note, code] (low) "The key gain stands in for physics: the voicing (f^-0.55) is a gain, not gauges or a soundbox" (soundtrack.cc:130) and "The bridge coupling is chosen ... not derived".

#### fx-atmosphere (GM 100)
A plucked course of three steel strings held singing by electromagnets with saturating amplifiers.
- [note] (medium) "The held note is nearly a pure tone ... the pad is thinner than the sets' string samples." (fx_sounds.md, FX 4, Limitations).
- [note, code] (low) "The voicing is a gain: the top octave's lift and the bass's weaker magnets stand in for scaling and a soundboard, which are not modelled (the output is the bridge force)" (atmosphere.cc:118). "The plectrum's and magnets' constants are chosen." "Two plays of one key differ by up to ~3 dB."

#### fx-brightness (GM 101)
Two singing arcs a key (Mayr's arc model with a tank circuit), integrated at four times the sample rate.
- [note] (low) "The arc is idealised ... constants ... chosen by a sweep for the classic's spectrum, not from a built arc." "The release is a gain." "No vibrato." "The treble's softest notes bloom (~20 ms)." (fx_sounds.md, FX 5, Limitations). The tuning comes from a table made at start by running the circuit (brightness.h header): a calibration that everything depends on.
- Nothing else found; it is oversampled where it is nonlinear and is one of the two voices of the family with an aliasing check (tools/test.py:6359-6376; the other is fx-sci-fi).

#### fx-goblins (GM 102)
A keyboard of singing flames in pipes (a thermoacoustic loop), warming over seconds.
- [note] (medium) **[re-struck: fixed 2026-12-03: each pipe keeps its heat after its note (warmth x flame size) and cools at the warming's pace; a new key starts from what is left (`PJ_PYRO_KEEPWARM`); C3 again 0.6 s after a 4 s note: -28 dB in its first 0.2 s, was -39. The tuning by warmth open. Not heard]** "The tuning is cut for one warmth (40 %): a note glides up a few cents as it warms, up to ~8 c in the bass. A note re-struck on a warm pipe starts cold again." "The bass still speaks slowly (A0 ~1.5 s to within 12 dB)." (fx_sounds.md, FX 6, Limitations).
- [note] (low) "The flame is idealised ... chosen for the classic's sweep, not taken from a built pyrophone." "The pipe is one-dimensional and uniform." "Odd partials dominate, unlike the vox samples."

#### fx-echoes (GM 103)
A tuning-fork keyboard into a modelled tape echo (two heads, wow and flutter, spacing loss, saturation).
- [note] (medium) "It decays, where the classic patch holds as a pad (3 dB/s at C4)"; "Purer than the classic: no breath, no choir". In files written for a pad this voice dies away.
- [note] (low) "The tape is idealised: ... no hysteresis ...; no tape hiss or modulation noise"; "The fork is three modes and a box ... without back-reaction"; "Runaway (K2 near 1) settles at the tape's saturation ... and keeps the model awake until the knob comes down"; in the hall "key-to-key level scatter large (3.9 dB)" (fx_sounds.md, FX 7, Limitations).
- [run] (medium) **[fixed 2026-12-03: the coating's thickness loss added (10 um, `PJ_ECHO_COAT`): the octave 2.7 -> 5.4 dB darker from the first repeat to the seventh, the clang 6.7 -> 11 dB a pass, each pair of repeats 8.1 -> 8.5 dB down; the check passes. Not heard]** `fx_echoes` failed its "darker each pass": the octave of C5 at velocity 127 only 2.7 dB less in the seventh repeat than in the first (the check asks 3): the head read the tape through its spacing only (7 um at the default wear).
- [code] (low) The echo's time is the tape's speed (a knob); it does not follow the song's tempo, unlike the leads' echo (`src/leadecho.h`). No call from `src/midifile.cc` sets it.

#### fx-sci-fi (GM 104)
Two voices a key: a sine falling onto the note through a sine wavefolder whose drive decays, and a ringing band-pass struck by an impulse with its cutoff modulated at audio rate.
- [code, note] (medium) Not a model of anything physical, by its own header ("an energy weapon's shot, a shield's impact"): a designed digital patch among modelled instruments. `research/fx_sounds.md` has its row in the survey table and one line ("Built: ..."): no physics, no design, no measurements, no comparison, unlike the six beside it.
- [code] (low) A guard: the modulated filter "can pump the ring"; its state is rescaled when its energy passes 4 (scifi.cc:138-146).
- [code, inferred] (low) The folder's band limit is sound: the drive is held under 20000 / f - 3 (scifi.cc:116), and my check of the Bessel terms gives at most -61 dB above 24 kHz. The test reads aliasing at 0.3-0.6 s of a C7 (tools/test.py:5961-5966), when the fold has mostly collapsed, not at its hardest.
- Pitch bend +-2, pedal, 24 notes; the mod wheel and pressure do nothing.

#### fret-noise (GM 121)
A fingertip crossing the windings of one wound string: a small pluck per winding into 64 string modes and six body modes.
- [code] (medium) **[fixed 2026-12-03: the key chooses one of the three wound strings, to C3 the low E (70 N, its winding 0.25 mm), to C4 the A (110 Hz, 75 N, 0.22 mm), then the D (146.8 Hz, 78 N, 0.18 mm) [est: a light set's figures], each its own vibrator ringing on (`PJ_FRET_STRINGS`); the A's and D's squeaks higher (centroid 3.1-4.8 kHz against 2.2-3.0) and 3-6 dB louder. The place along the string still the same third. Not heard]** One string only: a wound low E, 82.4 Hz, 0.65 m (sfx.cc:203). The key sets the slide's speed (sfx.cc:374), not the string or the place; every squeak rings the same string and body. The finger travels 0.3 to 0.5 of the string on every slide (sfx.cc:447).
- [code, inferred] (low) Each winding's knock lands on a whole sample (sfx.cc:438-442) at up to 5800 knocks a second (1.45 m/s over 0.25 mm): about eight samples a knock, so the squeak's pitch is jittered by the rounding. Expected: roughness at high keys; not measured.
- [code] (low) One at a time (one `Sfx` object takes every key, instrument.h:209); a new key restarts the slide.

#### breath-noise (GM 122)
The choir's vocal tract with the folds held apart (a whisper); the key chooses the vowel.
- [code] (low) Borrowed whole from the singer (sfx.cc:222-224, 462): a whispered vowel, not a wind player's breath or a flute's air noise, which is what the GM name usually stands for. Keys 40..80 span the five vowels; above and below nothing changes. One at a time.

#### seashore (GM 123)
A breaking wave as bubbles ringing at Minnaert's frequency, their rate following a drawn wave envelope, and a hiss.
- [code, inferred] (high) A fault in the bubbles' chirp piles them up at 9.57 kHz and mirrors the smallest. After the first sample the rotation is rebuilt as `s2 = min(s * chirp, 0.95); c = sqrt(1 - s2 * s2)` (sfx.cc:508-510): the cosine is always positive, so no bubble can turn faster than asin(0.95), 9573 Hz, and one asked above 12 kHz comes out mirrored (20 kHz sounds near 4.8 kHz). My repeat of the recurrence: bubbles asked at 9, 10.5, 12 and 14 kHz all peak at 9.57 kHz. With the size law of sfx.cc:485-487 that is 17 % of the bubbles at key 60, 51 % at key 72 and 71 % at key 84. Expected: a band of colour at 9.6 kHz that grows with the key. Not confirmed by a recording. **[fixed 2026-12-03: confirmed by a recording (key 84: a bump +7.4 dB at 9.4-9.8 kHz over 7-8.5 kHz; key 60 +3.7),
  and mended: each bubble keeps its rotation's angle and the rotation is turned by the angle's growth (no cosine taken
  back from the sine); a bubble passing 0.45 fs is let go. The bump now +1.0 and -1.3 dB, the small bubbles where asked
  (12-18 kHz against 7-8.5: -14.6 -> -6.9 dB at key 84; key 60 as before). Its key table, fitted with the fault in,
  not refitted. Not heard]**
- [code] (medium) **[partly 2026-12-03: its row may reach -20 at the bottom (a gain row; KY_WIDE), refitted twice: -20 .. +10, mean -1.9 (was ~-2.6), shape rms 4.3 dB after the first round; the model's own key slope is wider still]** Its per-key level table hits the limits at both ends, -10.0 and +10.0 dB (gmkeys_data.h:137): the model's own change with the key (bubble size) is far from what the table wants.
- [code] (low) The wave is a drawn curve (a 0.4 s rise, an exponential wash, a bump at 3 s, sfx.cc:477), each bubble panned at random: nothing travels along a shore. One wave train at a time.

#### bird-tweet (GM 124)
A syrinx as a van der Pol oscillator driven by pressure and tension gestures, with one resonance for the beak.
- [code] (medium) **[fixed 2026-12-03: each key its own bird (its repertoire drawn from the key through `Rng`): three songs of two or three phrases, each phrase one syllable kind (the old falling sweep with its hook, a rising sweep, a whistle, a trill of 15-30 ms notes), sung in turn while held, never the same twice running, 0.6-1.6 s apart; velocity the phrases' length as before (`PJ_BIRD_SONGS`). Lengths [est], not from recordings. Not heard]** One song: three to eight falling sweeps with a small hook, repeated after 0.4 s while the key is held (sfx.cc:381-388, 527-543). The key sets the top frequency; nothing else varies it.
- [code] (low) A guard resets the oscillator when it is not finite or passes 10 (sfx.cc:551). It is integrated in eight substeps and read without a low-pass, so its third harmonic folds for sweeps above 8 kHz (keys from about A4 up reach it). Expected small; not measured.

#### telephone (GM 125)
A polarised ringer: armature, arm and ball as coupled oscillators, Hertz contacts against steel gongs of 16 modes each, the ball resting on a gong when let go. The most complete of the eight.
- [code] (low) The gongs' modes are a table, scaled whole to the key (sfx.cc:24-41, 83-103): two bowls stand for every pitch. The ring is 20 Hz while the key is held; a cadence is the player's to write. Velocity sets how fast the current comes up, not the loudness (sfx.cc:356-358).
- Nothing else found.

#### helicopter (GM 126)
Drawn pulses: a blade-slap shape and a "thickness" bump once a blade passage, a tail-rotor pulse, a turbine sine with noise on its level, a one-pole low-pass.
- [code] (medium) **[movement fixed 2026-12-03: it flies, circling 60 m round a point 100 m off, 30 m up, at 35 m/s (a 10.8 s turn, 45-163 m away): the level 1/r (re 80 m: the mean over 12 s within 0.9 dB of before, the swing 9 dB), the air's low-pass by the distance, Doppler on the rotors and the turbine (+-10 %), its bearing as the side signal (`PJ_HELI_FLY`). The pressure shapes still drawn. Not heard]** Drawn, not computed: the pressure shapes are formulas in time (sfx.cc:650-666), though the header lists it among "physical systems". Nothing moves: no fly-over, no Doppler, no change of slap with the load. Mono (no side signal is written).
- [code] (low) `pulseAmp_` keeps eight passages and only the newest is used (sfx.cc:653-658). The low-pass coefficient is a bare 0.45 a sample (sfx.cc:666).

#### applause (GM 127)
Up to 960 clappers, each a noise burst into its own two-pole resonance, some pulled into a common beat; shouts of "bravo" from the singer's tract.
- [code] (low) Each clapper's sound is the same resonance every time; only its level is random (sfx.cc:727). The key is the crowd's size, the velocity both level and tempo (sfx.cc:716). A hard key during applause is always a shout, never a new start (modalinst.cc:1379-1383).
- Nothing else found.

#### gunshot (GM 128)
A drawn N-wave, then a Friedlander blast and one ground reflection at fixed delays, through a one-pole low-pass.
- [code] (medium) **[geometry fixed 2026-12-03: each shot its own place (`PJ_GUN_PLACES`): 4-12 m off (log-uniform), the gun 1.3-1.7 m and the ear 1.5-1.9 m high, the reflection the path difference later (1-3 ms) at 0.4-0.7, the crack ahead by d (1/343 - 1/850) s (7-20 ms), the blast 1/d re 6 m (peaks within +-3.5 dB of before). The blast still Friedlander's drawn form; no mechanism. Not heard]** Drawn, not computed, and one geometry for every shot: the bullet's wave 4 ms before the blast, the reflection 2.5 ms after (sfx.cc:781-783). The key only stretches the blast (1.2-4.5 ms), the velocity scales it linearly. No gun's mechanism, no tail but the room's.
- [code] (low) The N-wave starts as a step of 0.4 with only "a little band limit" (a one-pole at 0.85, sfx.cc:781-784). It reuses the helicopter's filter state; `delayN_` is never used (sfx.h:146).

#### Across the family
- **[fixed 2026-12-03 for the analog core]** see lead-saw: the core at 4x with four-sample edges, the ladder in it, the amplifier at 2x. [code] (high) Band-limiting is uneven. Sound: the staircase oscillators (4x, a 64-tap low-pass), fx-brightness (4x, elliptic), fx-sci-fi's folder (bounded by construction). Weak: every voice on the analog core, where the ramp, the pulse, the flip-flops and the second core are two-sample polyBLEPs at the sample rate and the shapers after them (the diode drive, the wavefolder, the bell's product, the ladder's and the amplifier's tanh) have no band limit at all. Only fx-sci-fi and fx-brightness have an aliasing check; the leads' is missing though the design note asks for it.
- [code, run] (high) **[mostly fixed 2026-12-03 (checked): the sweep moves both edges about the middle (`Lead::events`, the window comparator) and its moving mean is taken out, for every patch; a fixed width's standing offset is kept into the ladder by choice (its saturation is voiced on it; `PJ_PULSE_DC=1` takes it out) and the output jack, a coupling capacitor, keeps it and the drives' DC from the mixer (`src/lead.cc` "The output jack")]** The waveform rule (period's length and zero DC kept; local changes for overtones only) is kept in `src/clockosc.h` and broken by the analog pulse in `src/lead.cc`: its sweep moves one edge only (a pitch wobble, measured by run on lead-square) and leaves the mean in. A fixed width other than 50 % leaves a constant DC into the ladder too (lead-chiff, synth-brass-2, pad-halo). The diode drive and the wavefolder add DC of their own. The only DC blocker is at the very end (tube.h:239).
- [code] (medium) No home-made random generator found: every source in lead.cc, clockosc.h, scifi, rain, soundtrack, atmosphere, brightness, goblins, echoes, sfx.cc, leadecho.h draws from `Rng`. (One signed multiplicative hash of a chord's notes, `sig = sig * 1000003 + ...`, ensemble.cc:667, is a signature, not a noise source; `review/pads.md` defect 5 flagged its signed overflow; unsigned since 2026-12-03, and the organ's two alike.)
- [code] (medium) Every voice carries a per-key level table fitted to four SoundFonts (gmkeys_data.h, up to +-7.5 dB here, +-10 for the seashore) and a per-velocity row (velgain_data.h) on top of its own level trim: three layers of correction between the model and the mix. The memory note "Ear over SoundFont metrics" applies; these tables are exactly SoundFont metrics.
- [code, note] (medium) **[mostly done 2026-12-03: the synth voice's two cores (`Lead`, `patch.detune`), the clocked oscillators (`clockosc.h`), the singers' own pitch (`src/singer.cc`: the pad's and the choir's), the brass section's seats (`HornPlayer::vary`) and the church organ's céleste and pipes' and ranks' life (`src/organ.cc`) take `detuneAll()`; at `PJ_DETUNE=1` the same. The string section's seats not (another session's files)]** Detuning: `Detuning.md` 9.2 step 2 ("the synth voice's two cores, the three clocked oscillators ...") is not built: neither lead.cc nor clockosc.h calls `detuneAll()`, so `PJ_DETUNE` does not reach them (the fusion has its own `PJ_FUSION_DETUNE`). And 9.3: "`PJ_DETUNE` itself ... Not heard yet."
- **[fixed 2026-12-03]** one board a patch (`boardFor`): a part's voices and every part on the same patch share it, different synthesizers no longer couple. [code] (medium) One board for the whole process (`board()`, a static, lead.cc:144-147): every synth part of a song is a voice on the same circuit board, coupled by the order in which the voices were made, and all circuit voices run as one job on one thread (midifile.cc:7634 comment). `LeadPlayer::setRide` saves and restores the board by copying it round its probe voices (lead.cc:1882, 1913).
- [code] (low) Polyphony and tails in `-play`: at most 32 voices a part (midifile.cc:5633) and a released voice is reused after 1.5 s (midifile.cc:4867), whatever the patch's release (pads: release x 2 to 3) or echo. `review/pads.md` also reports that the sustain pedal does not reserve voices and that chords are levelled to one note's loudness (ensemble code; not rechecked).
- [code] (low) Fixed one-pole coefficients that assume 48 kHz: 0.02 (the amplifier's lag, lead.cc:1598), 0.45/0.06 (breath), 0.5 (delay lines' filter), 0.6/0.05, 0.45, 0.85 in sfx.cc. Every instrument is registered at 48000, so harmless today.
- [note] Approved by ear and not listed as faults: the knob rides ("otherwise ok and interesting", then levelled), the fusion's two voices, the lead echo and its vibrato (12 then 15 cents), the bass + lead's two voices, the vowel knobs ("the vowels are great"), the reverb share of the bass + lead.

#### Not looked at
- The inner loops of rain.cc, soundtrack.cc, atmosphere.cc, brightness.cc, goblins.cc, echoes.cc: read by their headers, their limits in the note, and a search for guards, clamps and random sources, not line by line.
- `src/knobride.*`, `src/leadecho.h` beyond their headers (both approved by ear); `src/vibwheel.*` and `VibratoWheel.md` beyond a search for open items; `src/detune.h` beyond its use.
- `src/fmsynth.*`: no lead, pad or effect of this family includes it (only voice.cc, live.cc, keysout).
- `src/singer.*` (breath-noise, the shouts) and `src/modal.*` (fret-noise's string and body): other readers' ground.
- `src/live.cc`: how the live knobs map to these voices.
- `research/synth_compare.md` is about the comparison tool, not these instruments; read by its headings only.
- Nothing was rendered to a file, so every "expected" above is unheard and unmeasured unless a run or a note is cited. The findings taken from `review/pads.md` were checked against today's code by reading, not by measuring again.

## 13. The drum kit and the unpitched percussion

### 13.1 Measured

| Kit program | Keys that differ from the Standard kit by over 1.5 dB | Largest peak | Softest and loudest key at velocity 100, dBA |
|---|---|---|---|
| 0 (Standard) | (the reference) | 4.91 | -37 to -9 |
| 8 (Room) | 0 | 4.91 | -37 to -9 |
| 16 (Power) | 0 | 4.91 | -37 to -9 |
| 24 (Electronic) | 0 | 4.91 | -37 to -9 |
| 25 (Analog) | 0 | 4.91 | -37 to -9 |
| 32 (Jazz) | 0 | 4.91 | -37 to -9 |
| 40 (Brush) | 31 | 5.32 | -47 to -9 |
| 48 (Orchestra) | 0 | 4.91 | -37 to -9 |

- **Kit 0 (Standard):** from velocity 40 to 100 the level moves by under 6 dB on keys 28 (+3 dB), 44 (+6 dB), 54 (-2 dB), 73 (-4 dB), 74 (-2 dB); by over 22 dB on keys 61 (+26 dB), 63 (+26 dB), 70 (+24 dB). (The General MIDI curve gives 16 dB.)
- **Kit 40 (Brush):** from velocity 40 to 100 the level moves by under 6 dB on keys 28 (+3 dB), 38 (+4 dB), 39 (+4 dB), 40 (+2 dB), 46 (+1 dB), 53 (+1 dB), 54 (-2 dB), 73 (-5 dB), 74 (-0 dB); by over 22 dB on keys 61 (+24 dB), 63 (+25 dB). (The General MIDI curve gives 16 dB.)

**Reading the table.** The kit pieces were single strokes, keys 27 to 87, at velocities 40 and 100; `-play` scaled the velocities by 0.96 and chose a kick by its rule. Seven of the eight kit programs give the same level on every key within 1.5 dB: only the brush kit differs (31 keys). A kit could differ in colour and not in level; the reading below says the others are in fact the Standard kit. The tambourine (54) and the guiro (73, 74) are softer at velocity 100 than at 40: the tambourine's note is a request by the owner's rule, so this is meant there; the guiro was not checked. Keys 61, 63 and 70 (bongo, conga, maracas) move 24 to 26 dB where the curve gives 16. On the brush kit the snare (38, 40), the clap (39), the open hi-hat (46) and the ride bell (53) move 1 to 4 dB between velocity 40 and 100. Single strokes peak at 4.91 (5.32), so a kit alone turns a piece down by 14 dB.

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

**[2026-12-04, the velocity range per key]** Measured as `kits` does (single strokes, velocities 40 and 96 in place
of 40 and 100; the fonts give 13-14 dB there), Standard kit after the table: 70 (maracas) 13 dB, was 24: fixed by
the new curve; 54 (tambourine) 17, was -2: fixed (it still chooses its gesture by the request rule); 61 and 63
(low bongo, open high conga) 8, were 26; 60 (high bongo) 23, 62 (muted conga) 19, 64 (low conga) 11. The hand drums'
own strokes are not monotonic in velocity (61 and 63 loudest at 96, a slap at 127; deterministic, the same in every
run): the hand drummer's choice of stroke, physical, left (`src/handdrum.cc` is another session's). 44 (the pedal
hi-hat) 6 dB: its foot's chick is -26 dB at velocity 4 and -15 at 127, so no map reaches the fonts' 14 dB: the
model's (Hihat.md), left. 73, 74 (guiro) 12 and -1 dB: `PJ_GUIRO_SOFT` (the owner's, 2026-11-30), left. 28 (XG's
lighter brush swirl, the brushed snare): approved, left.

### 13.2 Read in the sources and the notes

Read 2026-12-02, in five slices (the map and the kicks; the snares and brushes; the hi-hat, cymbals and
toms; the hand drums and shakers; the small percussion), then joined. Evidence tags: [code] read in the
source, [note] stated in a note or document, [run] from a command run, [inferred] a conclusion, each
with (high|medium|low) for how sure it is real and matters. Commands run were read-only: the ready
binary five times (listed under "Not looked at"), `git log` on single files, and scripts that read
`src/drumcal_data.h` and repeat `src/drumkit.cc`'s own arithmetic on it. Nothing was rendered or heard.
`src/cymbal.cc` was not read (see "Not looked at"). "GS" and "XG" are used, as in the code, for the two
extended drum maps below key 35. Items the owner has approved by ear are named as such where a line
stands next to them.

#### The drum map: General MIDI keys 27 to 87 and the kits

What it is: `drumFor()` (`src/drumkit.cc:45-158`) names the instrument and its key for each drum key;
`kitOf` (`src/midifile.cc:1099-1102`) decides which of three drummers plays (Standard: sticks; Jazz: the
brushed snare; Brush: brushes); `drumVelocity`/`drumGainDb` (`src/drumkit.cc:406-492`, `:631-645`)
turn the file's velocity into the stroke that reaches the SoundFonts' level.

Which keys have their own sound [code, `src/drumkit.cc:117-157`]: every key 35 to 87 is mapped to a
built model; none is silent. 35/36 the piece's kick (two places on one drum); 37/38/40 the snare (stick
or brushed); 39 the hand clap (in the Brush kit the brush slap); 41/43/45/47/48/50 six toms; 42/44/46 one
hi-hat; 49, 57 two crashes; 51+53 one ride (bow and bell), 59 a second ride; 52 china; 55 splash; 54
tambourine; 56 cowbell; 58 vibraslap; 60/61 bongos; 62-64 congas; 65/66 timbales; 67/68 the agogo (the
GM 114 instrument, keys 90/83); 69 cabasa; 70 maracas; 71/72 pea whistle; 73/74 guiro; 75 claves; 76/77
wood blocks; 78/79 cuica; 80/81 triangle; 82 shaker; 83 jingle bell; 84 bell tree; 85 castanets (in
`perc-extras`); 86/87 surdo.

- **[partly fixed 2026-12-03: the Orchestra kit (48, not XG's) has its timpani on 41..53 at pitch, the concert bass drum (the 22"), the concert snare under sticks, castanets, its hi-hat and ride on 27..30; the Power kit (16) takes the studio kick and the snare's gate whatever the band; the Jazz kit is believed (next item); the Electronic (24) and Analog (25) kits: drum machines from the circuits, `electronic-kit` and `analog-kit` (src/drummachine.cc), on the keys their sets define, the Standard kit on the rest; Room is the Standard kit in the band's room; SFX not built]** [code] (high) Only three kits exist. The kit programs Room (9), Power (17), Electronic (25), Analog
  (26), Orchestra (49) and SFX (57) all play the Standard stick kit: `kitFor` knows only 33-40 and 41-48
  (`src/drumkit.h:29-31`), and the only other use of the kit program is `prs[9] == 48`, which only feeds
  the gate's rule (`src/midifile.cc:1778`). Expected: an Orchestra kit file's timpani (its keys 41-53) play
  as toms, hi-hats and cymbals although a timpani model exists (GM 48); an Electronic or Analog kit file's
  machine drums play as acoustic drums. `PopDrums.md` 8 item 3 and 11 record this as planned or left out
  ("Electronic and analog kits: the pop set for now, later their own sets"; "Not in this set: drum
  machines"); `research/drums.md` 4.4 planned an electronic kit from the analog circuits, not built.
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
- [code] (medium) Stand-ins remain in the map below 35 (a held roll as one brush tap, the open rim shot as the
  cross-stick, both "until one is built", `src/drumkit.cc:87`, `:108`, `:110`): listed in the next section.
- [code] (medium) The Brush kit's hi-hat is struck with a stick, not the brush: the brushed hi-hat is
  "15-25 dB under the stick as the model stands, so not the default" (`src/drumkit.cc:78-80`,
  `PJ_HAT_KITBRUSH` 0).
- **[partly fixed 2026-12-03: `PJ_KIT` names the live kit (standard, jazz, brush, orchestra, power, room, electronic, analog, or a program); still no kit tuning, chosen kick, gate or plans live]** [code] (medium) The live kit (`-live -inst drums`, `-pads drums`) is always the Brush kit
  (`src/drumkit.h:108`, `src/main.cc:864` passes no kit): sticks on the snare, toms and cymbals cannot be
  reached live. It also has no kit tuning (`src/kittune.h:3-4`: "Unset (live, -seq, -inst): each drum's
  own"), no chosen kick, no gate, and none of the players' plans (cowbell, tambourine, ride).
- **[fixed 2026-12-03, the channel: GS's "use for rhythm part", XG's part mode (2..5), an XG (127) or GM2 (120) rhythm bank in a file that says so (on GS both are melodic maps: of 69 bank-127 channels in ~/midifiles nearly all are melodic), and `PJ_DRUM_CH` make a drum channel, its notes and kit joined to channel 10; a channel 10 made melodic changes places with it. ~/midifiles: 127 files set another drum part, about 40 of them GS's channel 11 with the groove on it ("Born to be alive": 2018 drum notes were played on a bright piano). The per-key NRPNs are still not read]** [code] (low) Only channel 10 is a drum channel (`ch == 9` throughout `src/midifile.cc`); no option for
  another channel (`research/drums.md` goal 3 promised channel 16 as an option), no per-key drum
  controllers (no NRPN handling found by grep in `src/midifile.cc`, `src/live.cc`, `src/main.cc`).
- **[fixed 2026-12-03: `src/drumkit.h`'s header and MANUAL's "-play" paragraph; MANUAL: "The kits in a file"]** [note] (medium) Documents out of date: `MANUAL.md:3440-3441` says "the cymbals and hi-hats are not built
  yet ... five of the sixteen pads make no sound", and `MANUAL.md:3792-3794` says the snare is the brushed
  snare, toms, bongos and congas are the melodic tom and "cymbals and hi-hats are not built and stay
  silent". `src/drumkit.h:1-7` still says keys "35 .. 81" and "(The kit's own models ... are to be routed
  here.)". The code maps all of them.

#### The drum keys below 35 and 85: what is its own sound and what stands in
From `src/drumkit.cc:59-112`. "gs" is a file that says it is GS or General MIDI 2; otherwise the keys are read as XG's.
- Own sound: XG 15 to 24 and GS 26 to 34 (perc-extras, above); XG 30 and key 85 castanets; XG 32 sticks; XG 25, 26, 27 brush tap, swirl, slap (the brushed snare); XG 13, 14 and GM2 86, 87 the surdo; with the stick snare: XG 34 open rim shot, XG 29 and GS 25 the held roll.
- [code] (medium) Stand-ins: XG 28 "brush swirl, the lighter one" is the same key as XG 26 (`drumkit.cc:107`; 986 notes in 8 of the owner's files, `research/gm2_extras.md` section 2); XG 31 "low snare" is the ordinary snare stroke (`drumkit.cc:69`, `109`; 245 notes in 20 files); XG 33 "low bass drum" is the 20 inch jazz kick (`drumkit.cc:111`).
- [code] (medium) In a Jazz or Brush kit: XG 34 open rim shot is the cross-stick "until one is built" (`drumkit.cc:110`; 804 notes in 32 files, the most used of these keys), and XG 29 and GS 25 snare roll are one brush tap "until one is built" (`drumkit.cc:87`, `108`). The owner's files with these keys are jazz sequences (`research/gm2_extras.md` section 1), so these stand-ins are what they get.
- [code] (low) Silent: every key under 35 not named above (GS under 25; XG under 13), and keys over 87 other than the players' own.

#### jazz-kick, jazz-kick-16, jazz-kick-20, jazz-kick-22, studio-kick (GM drum keys 35, 36)

One model (`src/kick.cc`): two modal heads (`src/membrane.*`) coupled by the shell's air as a lumped
spring, a felt beater as a mass with a Hunt-Crossley contact, tension rising with amplitude, two
microphones in front of the resonant head computed from each mode's shape, plus the high-passed contact
force as the felt's thump. The five kinds are one table row each (`src/kick.cc:39-50`): size, tension,
damping factors, vent, felt stiffness, click, microphone distance.

- [note] (high) The proposals of `research/jazz_kick_sound.md` 12.2 are undecided (`TODO.md`: "Jazz kick:
  the proposals made, to be decided"). Checked against the code today: (a) the note's decay: zeta01 is
  still 0.018 (`src/kick.cc:46-48`), which the note calls "3-7x lossier than any lab drum" (T60 0.83 s
  against a target of 1.5-3 s for an open 18"); (b) the heads' out-of-phase partner at 3.5x the note
  against about 2.4x measured (the air spring is unchanged, `src/membrane.cc:178-190`; the 248 Hz figure
  itself not measured again); (d) keys 35 and 36 still land at 0.22 R and 0.12 R (`src/kick.cc:412`),
  where "a ringier stroke wants r = 0.4-0.6 R"; (e) the beater is buried only by CC 64 or `PJ_KICK_BURY`,
  never by dynamics (`src/kick.cc:398-414`; no caller asks for it: grep of `bury` in `src/midifile.cc`,
  `src/rideplan.cc`, `src/director.cc` finds nothing), although the note finds feathering is usually
  buried and bombs rebound. Item (h), the home-made generator, is mended (`Rng`, `src/kick.h:129`). Items
  (f) and (g), timing and listening, are since partly built elsewhere (`src/instruments.cc:254-257` plays
  the kick 6 ms ahead, the author's figure; `src/rideplan.cc:910-913` feathers with the bassist).
- [code] (high) The table's strike place is dead, so the studio kick is not struck "at the middle".
  `kKicks` gives `where` 0.06 for `studio-kick` and 0.12 for the others (`src/kick.cc:46-50`), read into
  `beaterR` with `PJ_KICK_WHERE` (`:155`), but every stroke passes its own place, 0.12 or 0.22 by the key
  whatever the kind (`:412`), and `strike()` replaces `beaterR` with it (`:234`). `research/kick.md` 6
  describes the studio kick as "hard felt at the middle"; as played it is at 0.12 R (key 36) or 0.22 R
  (key 35), and `PJ_KICK_WHERE` does nothing.
- [note] (medium) None of the kinds is fitted to a recording: `research/kick.md` 7 "The kinds by ear: none
  is tuned against a recording yet", and the decay figure is marked "[memory, to be fitted]" (4). `TODO.md`
  lists "the towelled kick, the kit's retuning" as to be heard. (The bop kit's tuning itself is the
  owner's own instruction and is not questioned here.)
- [code] (medium) Every damping device is a uniform factor on the heads' modal loss: the 22"'s felt strips
  (zeta x 1.6-1.7), the studio kick's pillow (x 5-8), the towel (x 2.5 on the batter, its square root on
  the resonant head's (0,1)) (`src/kick.cc:46-50`, `:167-175`). [inferred] A strip, a pillow or a towel
  touches the head at a place and would be expected to damp modes by their shape there and to load the
  head; here all modes of a family are damped alike. The buried beater, by contrast, is a real contact.
- [code] (medium) The studio kick's port is the air spring's leak corner raised from 4 to 40 Hz
  (`src/kick.cc:50`, `src/membrane.cc:184`): a first-order leak, not a hole with its own air mass, and
  "the microphone at the port" is the same far-field sum 0.25 m in front of the head (`micZ`), with no
  sound from the port itself. [inferred] The port's own resonance with the cavity is not in the model.
- [code] (medium) All five kinds share the 18"'s SoundFont calibration: one velocity map and one gain
  (`src/drumkit.cc:428-432`), their own levels only a trim set at three velocities
  (`src/levels_data.h:102-106`). [inferred] The calibration file's kick is whichever kind `chooseKick`
  picked for the measuring file (the tool sets no `PJ_KICK_KIND`: `tools/gmcompare.py:728-729`), so the
  stored curve may not be the 18"'s own; not checked by a run.
- [code] (medium) The room's pull on the heads is scaled by a fudge: `PJ_KICK_ROOM` 0.3, "as the room
  model is a reverberator, not a passive room at 70 Hz on two 18" heads. At full strength a studio returns
  the drum's own ring about as loud as the drum (loop gain near 1)" (`src/kick.cc:362-370`). The same 0.3
  serves all five sizes and every room.
- [code] (low) Fragility guard: a non-finite output resets the whole drum silently
  (`src/kick.cc:336`). The tension search for a tuned note looks only between 0.55 and 1.45 times the
  target and runs three passes with no check that it arrived (`src/kick.cc:94`, `:101-116`).
- [code] (low) Tests cover only `jazz-kick` and `jazz-kick-20` (`tools/test.py:3120-3165`); the 16", the
  22" and the studio kick have no check of note, decay or blow-up, and neither the kit tuning
  (`planKit`), the towel nor `chooseKick` is tested (no match for them in `tools/test.py`). The glide
  check is wide (30 to 200 cents at velocity 127).
- [code] (low) Small disagreements: the comments give feathered strokes as "0.2 .. 1 m/s"
  (`src/kick.h:113`) and "0.2 .. 1.1 m/s" (`src/kick.cc:393`), `research/kick.md` 3 gives 0.27-2 m/s for
  the same keys; the header describes only the 18" and 20" (`src/kick.h:1-3`). Since the calibration map
  rewrites the velocity first, none of these is what a file's velocity gives.
- [code] (low) Limits: a note-off does nothing (`src/kick.h:120`; "one key, one stroke"); the beater never
  bounces a second time by itself (`src/kick.cc:295-297`); no shell or hoop modes (the shell is only its
  air); mono drum with a side signal from the second microphone.

#### brush-snare (channel 10: keys 37, 38, 40 in a jazz group; 37-40 in a Brush kit; XG 25-29, 31, 34 outside the Standard kit)
A 14" snare as two modal membranes (to 4.5 kHz) on a spring of air, ten wires as modal strings with 80 penalty contacts on the lower head, two brushes
(hand, handle, fan, 24 groups of wire ends riding a grain profile), two microphones, and a drummer who sweeps unasked under every stroke.

- [inferred] (high that the arithmetic is right, medium that it matters) **Under `-play` nearly every brush tap is played as the softest stroke the model has, and the loudness comes from gain.**
  The instrument has one gain, set by its neediest key at velocity 127 (`src/drumkit.cc:443-455`). For the brushed snare that key is the Brush kit's swirl
  (key 40: fonts -2.6 dB, own -12.7 dB at 127, `src/drumcal_data.h:112`), so the gain is +10.1 dB. [run] `PJ_DRUMCALDBG=1 ./pajupilli -inst brush-snare -note 38`
  printed `drumcal: brush-snare +10.1 dB` (and `stick-snare +2.7 dB`). Every other key is then turned down by its velocity map. I replicated
  `DrumCalState::own/target` in a script on the table's rows: Brush kit key 38, file velocity 40 / 64 / 96 / 112 / 127 plays stroke velocity 1 / 3 / 4 / 4 / 33;
  Jazz kit key 38: 40 / 64 / 96 / 127 plays 2 / 36 / 46 / 62 (a step from 2 to 36 between file velocities 40 and 64); Jazz kit key 40: 96 / 112 / 127 plays 31 / 30 / 30
  (falling); the brushed cross-stick at 127 plays 54. With `strokeSpeed` (`src/snareinst.cc:121-124`) stroke velocity 33 is about 0.47 m/s, velocity 4 about 0.13 m/s,
  against 2.7 m/s at 127. Expected: the fast stroke's own behaviour (more head, the long wire rattle, the pitch glide of `stretch`) is never reached from a file; a file's accents
  differ from its soft taps mostly by nothing at all in the Brush kit (3 against 4). The owner has approved the slaps' level and the sweep by ear, so the loudness as heard is not in
  question; this line is about which part of the model is ever used.
- [code + note] (high) **The calibration's "own" levels of the brushed snare are measured through the drummer's unasked playing, so they have a floor and are not monotonic.**
  `src/drumcal_data.h:110` (key 38): -17.8, -25.1, -17.1, -16.5 dB at velocities 4, 8, 16, 32; `:112` (the swirl): -19.5 dB three times at 64, 80, 96;
  `:65` (Jazz key 40): -6.9 at 32 against -11.9 at 48. `research/jazz_drums.md` 5.6b names the trap ("our drummer's own taps play in such a file and hide it"), and
  `JazzDrumming.md:86` says of a tap "lower than about 40 is the calibration's floor". The code papers over it with a running maximum and a made-up 33.3 dB a decade below velocity 4
  (`src/drumkit.cc:411-420`). Consequence recorded in `research/gm_kits.md`: Brush kit key 38 at velocity 40 is +15.8 dB over the fonts, key 40 +7.6, the slap +7.5; Jazz kit 37 / 38 / 40 at 40: +6.2 / +7.0 / +6.4.
  Whether `gm_kits.md` and `drumcal_data.h` are from the same run was not checked.
- [note] (high) **Brushes or sticks is not the drummer's choice yet.** A file with a piano and an upright bass always gets the brushed snare (the owner's decision of 2026-11-16, `TODO.md`), a
  Brush program likewise; a jazz file's stick backbeats, rim shots and rolls are all brush taps. `research/brush_stick_director.md` 7: `planImplements` (`src/implplan.cc`) prints a plan, "No sound is moved by it";
  "Not built: the sound (the hand for a note, the swap, the sweep's growth by x, the ride's swoosh)". The owner answered "Yes, rarely" to the director's own swaps and
  "perhaps ... replace ride playing to ride swoosh at times"; neither is built. The same note, section 1: "levels across the two are not established" (stick against brush on this drum), and
  "The brush's level did not rise with velocity in the same test".
- [code] (high) **Stand-ins in `drumFor` that are still true outside the Standard kit.** A held snare roll (GS 25, XG 29) is one brush tap (`src/drumkit.cc:87`, `:108`, "until one is built");
  XG's open rim shot (34) is the cross-stick (`:110`); XG's low snare (31) and General MIDI's second snare (40, in a jazz group) are the same drum tapped elsewhere (`:109`, `:77`). The stick snare has the roll and the
  rim shot, but only the Standard kit reaches it (`:63-70`). A brush roll or trill is not built (`JazzDrumming.md:175`: "Not built: everything below", the brush breaks, sideways fills, handle on the rim).
- [note] (high) **The brush is not fitted to anything measured.** `research/jazz_drums.md` 1 and 5.6: "no published physical model or acoustic measurement was found"; 10: grain spacing, tip stiffness,
  number of active wires "None published, so fit to recordings"; 9.4: "a held swirl passage (still to be found)". The grain, contact and bite figures are chosen by level and by the owner's ear.
- [code] (medium) **Patches on the lying brush, set by the level wanted and not by a friction law.** While a brush rests its press on the head is cut by 6 dB (`PJ_SNARE_SWOOSH_HEAD_DB`,
  `src/snareinst.cc:66-76`), its contact is made twice as stiff and the grain 0.10 mm instead of 0.18 (`setRestGrain`), and a slow sweep's grain is scaled up to 4 times (`setGrip`, `:794`);
  `research/jazz_drums.md` 5.6b: "no friction curve was fitted: `Brush::setGrip` scales `rough` and `drag` while a brush rests, set by the levels wanted". On top: weights by figure and tempo
  (`kWayLoad` 4.0, 2.4, 2.6, 2.2; `PJ_SNARE_TURNLOAD`; `PJ_SNARE_ALONE` 2.2; `PJ_SNARE_BEAR` 1.6). So one brush has two sets of physical constants, by whether it is lying or striking.
  The owner heard the results ("all good, perhaps the slow grip can be 0.5 db less loud"); the line stands as a shortcut, not as a fault of sound.
- [code + inferred] (medium) **What is above the modes is a high-passed contact force, not a model.** The heads' modes stop at 4.5 kHz (`PJ_SNARE_TOP`); the wires feel the snare head to 2.5 kHz and have 8 modes each.
  By my calculation from `src/snare.cc:47-48, 99` (0.015 kg/m, 8 N, about 0.33 m) a wire's first mode is near 35 Hz and its eighth near 280 Hz. The wires' sound above 2.5 kHz and the wire ends' above 4.5 kHz
  are the contact forces through a one-pole high-pass, scaled as a force on a free film (`src/snare.cc:331-335`). `research/stick_snare.md` 3 measures "+67.7 dB ... the high band is theirs" for 2-8 kHz:
  so the band that makes a snare a snare is the spectrum of a penalty contact (6e4 N/m), with `wireDirect` and `tipDirect` as free gains. Not compared with a recorded snare (`research/stick_snare.md`: "nothing fitted to recordings").
- [code + note] (medium) **No shell, and the air is only a spring on the volume.** `DrumAir::couple` (`src/membrane.cc`) joins the two heads through the modes that change the cavity's volume; the (1,1) pair
  Rossing measured, the cavity's own modes (565 and 1225 Hz by `research/jazz_drums.md` 5.3) and the shell's ring ("Shell modes matter for rim shots and cross-sticks", same section) are absent. The snare head reaches the
  microphones as a fixed share, sign turned (`under` 0.45, `src/snare.cc:144`).
- [note + code] (medium) **No sympathetic buzz.** Each drum is its own instrument in its own copy of the room, so the kick, the toms and the bass do not move this drum's wires
  (`research/jazz_drums.md` 5.2 and 8.4 plan it; `research/stick_snare.md` "Not done": "no stick-on-snare buzz from the other drums (that needs the shared room)"). The strainer exists
  (`Snare::setWires`, `src/snare.h:72`) but nothing calls it: snares off cannot be played.
- [code] (medium) **The cross-stick is a table.** Eight fixed modes (three of the stick, five of the hoop) with fixed decay times and gains, all kicked at once (`src/snare.cc:175-192, 198-210`); the comment:
  "Their loudness: by ear, a first form". The head's damping is switched to 4 times for 0.12 s and back in one step (`:209`, `:249`). The comment at `src/snareinst.cc:150` says "the left hand is not circling",
  but the code only sets `sinceTap_`; if brushing has begun the left hand's sweep goes on under a cross-stick that the same hand would be holding (inferred from `:150-153` and `:276-296`).
- [code] (medium) **Controls not answered.** Pitch bend, mod wheel and aftertouch do nothing. `research/jazz_drums.md` 2.4-2.5 planned the swirl's pressure from channel or key pressure, a 30 s cap on a
  swirl with a lost note-off, and a one-beat stroke for a trigger-length key 40: `SnarePlayer` has none of them (`src/snareinst.cc:126-248`: velocity alone sets the weight; a key 40 never released sweeps until the song's pause).
  The swirl does not end with its key either: once begun it goes on until a general pause or two bars before the end (`:280-289`); that is the owner's "one whoosh that never stops", so deliberate, but it means the file's swirl length is not followed.
- [note] (medium) **Not yet judged by ear** (`TODO.md`, "Carried"; `JazzDrumming.md:86`): the plainer strokes and the 2-and-4 taps under the ride ("Not heard: the plainer strokes"); the round and the eight kept to
  choose later, reachable only with `PJ_SNARE_UNDER_RIDE=1` now; the eight's lopsided left end (the lull on 3 is 5 dB deeper than on 1 at 130, "Left as heard"); the ballad's sweep at 50 and below; whether the sweep over 150 should lift too;
  "To be heard: the snare's tuning ... the kit's retuning". The bop kit's notes are the owner's own; the 20", 22" and studio kits' snare notes (`src/drumkit.cc:564-570`) are the session's ("the drummer's").
- [inferred] (low) **The kit tuning sets each head by the bare membrane's formula** (`src/snare.cc:41-44`), while the model's (0,1) is lowered by the air's mass and paired through the cavity, so the note a tap gives is not the
  note asked for. Not checked by measurement. The calibration table was measured with one kit's tuning and is used for all five.
- [code] (low) **One right hand plays every file stroke.** Each tap or slap jumps hand 1 to its place and strikes (`src/snareinst.cc:203`, `:206`, `:243`); `Brush::strike` lays the fan out anew and resets every
  wire end (`src/brush.cc:73-91`), also when the brush is still on the head from the stroke before. Quick figures are not shared between the hands. Expected: a jump in the contact force when two strokes come closer than the first one's sweep.
- [code] (low) **The grain is a function of distance drawn, not of the place on the head**: a table of 8192 grains read by each wire end's own travel (`src/brush.cc:194-198`), repeating after 1.47 m (0.82 m with the lying brush's finer grain).
  The second read of it uses a hand-made index mix, `(j * 7 + 1234) % kTex` (`src/brush.cc:215`): not a generator (the table itself is from `Rng`), but the nearest thing to the rule's concern in these files.
- [code] (low) **Fragility.** A non-finite sample resets the drum and runs `settle()`, a quarter second of simulation, inside the audio call (`src/snare.cc:360`, `:214-226`). `float fm[32]` (`:271`) overflows if
  `PJ_SNARE_WIREMODES` is set over 32. `research/jazz_drums.md` 5.6b: the sweep is chaotic contact dynamics ("within seconds the waveforms differ by about -25 dB"), so renders cannot be compared sample by sample.
- [code] (low) **Leftovers and disagreements.** `SnarePlayer::setBeat`, `bpm_`, `beat_` have no caller or reader beyond themselves (`src/snareinst.h`, `src/snareinst.cc:57, 252-253`). `SnareSpec`'s defaults in `src/snare.h`
  (wire 1.6e-3 kg/m, loss 0.05, press 0.25 mm; `BrushSpec::bite` 0.5) are not what `snareSpec()` uses (0.015, 0.15, 0.06 mm; 0.15). `src/drumkit.cc:72-75` says the Jazz kit's 39 is a slap; the code plays the hand clap (`:75`).
  `MANUAL.md:3793-3794` still says the snare of every file is the brushed one and that cymbals "are not built and stay silent". The brushed snare has no section of its own in `MANUAL.md` (71 `PJ_SNARE_*` reads in `snareinst.cc`).
- [code] (medium) **No test group of its own.** `tools/test.py` has only a 10 s fuzz for `brush-snare` (line 3503, inside `brush_swirl`, which tests the cymbal's swirl). Tap, slap, swirl, the wires, the velocity range and the drummer's unasked playing are unchecked.

#### stick-snare (channel 10, Standard kit: 37, 38, 40; XG 29 and GS 25 the roll, XG 31, XG 34 the open rim shot)
The same `Snare` wrapped: two sticks as masses on a Hertz contact solved each sample against the head's give, the stick's three and the hoop's nine ring modes, a click above the modes, a buzz roll.

- **[fixed 2026-12-03: the gain per kit; the side stick, which set it, struck 6 dB harder (`PJ_SSNARE_XSTICK_DB`, measured +5.9..+6.8 dB) with its table row moved as much: key 38 at 127 plays 120, key 40 127; the side stick within 0.2 dB of before]** [inferred] (high arithmetic, medium that it matters) **A file's hardest stroke is played at stroke velocity 84.** The instrument's gain (+2.7 dB, [run] above) is set by the cross-stick (need 2.7 at 127); by my replication of the map,
  key 38 at file velocity 96 / 127 plays 63 / 84, key 40 plays 64 / 90. With `stickSpeed` (6 m/s x v^1.75, `src/sticksnare.cc:188-195`) that is about 1.8 and 2.9 m/s: the "accents 3 .. 6" m/s of the header
  (`src/sticksnare.h`) are reached only live. Expected: the top of the model's range (long rattle, glide) unused under `-play`.
- [note] (high) **Contact time 3.8-4 ms against the 0.5-1.5 ms of the research** (`research/stick_snare.md` 3: "Longer than the 0.5-1.5 ms of 1.2 [memory]: a real stick also pivots in the fingers and leaves sooner.
  Left as the model gives it, to judge by ear"). The stick is a point mass (9 g, `PJ_SSNARE_MASS` 0.6) with no pivot or grip. A contact three to eight times too long is expected to give the head less above a few hundred hertz;
  the click term (`src/sticksnare.cc:146-153`) and the wires carry the top instead. Still so in the code (`:48`); `MANUAL.md:3613` repeats 3.8-4 ms. No record that it was judged.
- [note] (high) **Recorded as not done** (`research/stick_snare.md` 3): "the stick's place doesn't drift with the phrase ... it scatters"; "no open double-stroke roll, only the buzz roll"; "nothing fitted to recordings of a stick
  snare"; no buzz from the other drums. Flams and drags are whatever the file writes.
- [code] (medium) **The roll's bounces are a table, not the stick's rebound.** Each hand stroke is followed by 3 to 5 scheduled strokes, 0.75 times sooner and 0.55 times weaker (`src/sticksnare.cc:241-262`); the stick itself is
  taken away after its first rebound (`:122`). A grip pressing the stick into the head is not modelled.
- [code] (medium) **The open rim shot is the hoop table kicked 10 times the stroke speed at random phases** (`PJ_SSNARE_HOOP`, `src/sticksnare.cc:66-83`), with a 30 g stroke at 0.86 of the radius. The random phases are a recorded fix for
  "a needle of a peak" (`research/stick_snare.md` 3). Peaks at velocity 127: rim shot 2.70, random playing 3.3 (same note). From a file it sounds only on XG's key 34; nothing chooses a rim shot for a loud backbeat.
- [code] (low) **The hands alternate on every note-on** (`src/sticksnare.cc:207`), so a backbeat falls on the right and the left side of the head in turn (theta -0.5 and 0.4). Keys 39, 41 to 44 of the instrument are not reachable from General MIDI
  (`src/drumkit.cc:63-70`).
- [code] (low) **Figures held twice.** The click uses 0.26 kg/m2, 0.5 m and 4500 Hz written in (`src/sticksnare.cc:149, 153`), not the drum's `PJ_SNARE_SIGMA`, microphone place and `PJ_SNARE_TOP`. `src/levels_data.h:155` says an accent
  "peaks near 1.2"; `research/stick_snare.md` and `MANUAL.md` say 1.5 (measured 1.46). The stick's ring is driven by `F * dt * 8.0` (`:132`), a bare factor.
- [code] (low) **Its room hears less of it than of the brushed snare.** `SnareModel` hands the room the drum's sideways parts (`takeDipole`, `src/snareinst.h`); `StickSnareModel` does not (`src/sticksnare.h`), and only the
  brushed one is trimmed for it (`src/snareinst.cc:20-26`). The same drum therefore radiates differently by the implement.
- [code] (low) **[fixed 2026-12-04: the pedal coming up ends a roll whose key 36 was let go (`PJ_SSNARE_ROLLPEDAL`, 0: as before)]** **A roll held by the sustain pedal does not stop at pedal up**: `noteOff` leaves `rolling_` when `hold_` is set, and `setHold(false)` does not clear it (`src/sticksnare.cc:234-236`, `src/sticksnare.h`). Pitch bend, mod wheel,
  aftertouch and the brightness knob do nothing here.
- [code] (low) **[found 2026-12-04, open]** Two strokes 4 or 10 ms apart (v100, the two hands, no striker fault) give a few-sample
  spike 2.5 ms after the second's force has ended: the snare wires' slap through their direct path (`wireDirect`, the
  high-passed wire force), the second difference 2.8 against a lone stroke's 0.27 (x10). The wires' penalty contact,
  not the sticks: left for the wires' model.
- [code] (low) **Test tolerances are wide**: velocity range 22 to 40 dB (measured 31.3), the roll's level spread under 20 dB (measured 6.9 to 8.4), the rim shot more than 3 dB over a stroke (measured 6.1), `tools/test.py:5448-5463`. NaN guard:
  `src/sticksnare.cc:156` resets the whole drum.

#### The gated snare (the stick snare's room under `-play`; `src/snaregate.cc`, `Room::setGate`)
Not a drum model: an expander on the late field of the stick snare's own room, keyed by its dry sound; by default the 1980s' gated reverb (late field +6 dB while open, -40 dB after a 0.12 s hold) where a rule finds a rock or synth-pop backbeat with synths.
The owner approved the heavy gated sound for the eighties ("nice 1980s sound"); what follows is about the rule and the records.

- [note] (high) **The rule's verdict is doubtful in about one file in five** (`research/gated_snare.md` 4: "about 8 of the 42" false positives by the titles, among them 1960s files and one where "the open room is the point";
  false negatives because "the director calls rock or pop jazz in many files ... jazz always wins"). Since then the synth share (13 % of the notes) was added as the mark of the era, and the note itself says
  "Synths cannot tell a decade: an 80s-styled arrangement of an older song passes". The scan was not repeated with the new rule as far as the note records.
- [code] (medium) **It is the late field of the band's own hall, cut**, not a gated room: the 3000 m3 "gated" room of the drum synth was left aside (`research/gated_snare.md` 2). With `body` 6 the snare is also louder while open ("It makes the snare louder").
  A stroke that does not open the gate (more than 20 dB under the loudest of the last 6 s) keeps its direct sound and loses 40 dB of its room.
- [note + code] (medium) **Documents disagree with the code.** `research/gated_snare.md` opens "Built, off by default ..., not yet judged by ear" and its sections 2-4 give range 8 dB, hold 60 ms, "Default 0 for both"; the code has
  `PJ_SNARE_GATE` 1 and range 40, body 6, hold 0.12 (`src/snaregate.cc:127`, `src/snaregate.h:41`). `MANUAL.md:3474-3476` gives the 8 dB / 0.06 s figures as the knobs' values, with a bracket above saying otherwise.
- [code] (medium) **Untested.** Nothing in `tools/test.py` mentions the gate, its rule or `planDrumGates`.
- [note] (low) The other eras' 8 dB expander is kept as an option (`PJ_SNARE_GATE_OTHER`, off): by the owner's wish, not a fault; never chosen by any rule.

#### hi-hat (GM drum keys 42, 44, 46)
Two modal bronze plates (14", a thin top and a heavier bottom) as bodies on felt, 16 contact points round the rims with loss and rub,
the air between them squeezed out through the gap, a foot moving the rod, a stick (Hertz contact) or a wire brush on the top plate,
two microphones summing every mode by its shape.
- **[fixed 2026-12-04: the foot lands the plates at its speed (`PJ_HH_SOFTFOOT`): velocity 40 now 17-19 dB under 127 (was 4-8 measured, its loudest 0.1 s), the sampled sets 24; under ~30 the lift's own parting (-52 to -57 dB re full scale) is the floor; the key 44 rows of `src/drumcal_data.h` were measured on the old foot and must be measured again (`research/cymbals_built.md` 6)]** [note][code] (high) The foot's chick cannot be played softly. The model's own level of key 44 is -21.6, -21.9, -21.0, -19.0 dB at
  velocities 4, 8, 16, 32 and -9.2 dB at 127 (`src/drumcal_data.h`, the key 44 rows): 12.4 dB from velocity 4 to 127, where the sampled
  sets fall 24 dB from 127 to 40 (-3.6 to -27.6). `research/gm_kits.md` records the result: Pedal Hi-Hat +7.1 dB at velocity 40 on the
  Standard kit, +7.3 on the Jazz kit, +5.6 on the Brush kit. The code gives the foot a least closing speed and force
  (`closeSpeed_ = 0.25 + 1.0 * v`, `closeForce_ = 20 + 60 * v`, `src/hihatinst.cc:108-109`). Expectation: the plan's quieter foot under
  a singer (`Hihat.md` 3.6, "a breath, not a clap") and the ride plan's lowering of the foot (`rideplan.cc:588-590`) change little below
  file velocity about 60.
- **[fixed 2026-12-03: the half-open hat and the pedal position (CC 4, the plan): `Hihat.md` 7; the foot splash still has no key or rule]** [code][note] (high) No half-open hat, no pedal position, no foot splash. The player knows three foot states (`enum Foot { kDown,
  kReady, kOpen }`, `src/hihatinst.h:69`) and only keys 42, 44, 46 (and 43, 47 for the brush); the open hat is always the full gap. The
  foot controller (CC4) is not read anywhere in `src/midifile.cc` (grep for `e.a == 4`: nothing), though `research/jazz_drums.md` 2.5
  planned it. `Hihat.md` 3.6: half open "needs `HiHatPlayer` to know a 'barely open' foot, which it doesn't yet"; `PopDrums.md:294`:
  "needs the pop settings and the half-open state held steady". The close-and-reopen splash of `research/jazz_drums.md` 4.1 (state 5)
  has no key or rule.
- **[fixed 2026-12-03: the gain per kit, set by the closed and open hats; the foot gives up 2.5 dB at the top: a file's 127 on the closed hat is struck 127 (Standard, Jazz, Brush; were 98, 96, 48), the open hat 71, 71, 72 (53, 48, 26: it is louder than the fonts' there)]** [inferred] (medium) Through the drum map the stick uses only the lower part of its range, because the hi-hat's one gain (+7.1 dB, run)
  is set by the foot's key on the Brush kit. File velocity 127 on the closed hat plays own velocity 98 (Standard), 96 (Jazz), 48 (Brush);
  on the open hat 53, 48 and 26. The accent stroke, the stick's shoulder on the edge at own velocity 100 or more
  (`src/hihatinst.cc:71`), is therefore never played from a file on any kit. On the Brush kit, file velocities up to 80 on the open hat
  all play own velocities 1 to 4 and stay 2 to 13 dB over the target; `research/gm_kits.md` shows it: Brush kit Open Hi-Hat +10.2 dB at
  velocity 40, +2.6 at 64.
- **[partly fixed 2026-12-03: a `hi_hat` group (half open against closed and open, the chatter, the open hat unchanged, fuzz-like random playing, real time, the plan); the chick's measures still unchecked]** [code] (medium) `tools/test.py` has no check of the hi-hat at all: the string `hi-hat` occurs once, in a comment (`tools/test.py:3445`).
  No fuzz, no real-time margin, no chick, no open-to-closed cut, none of the measures `research/jazz_drums.md` 9 lists for the chick
  (duration, centroid, noise share).
- [code] (medium) The plates are linear, and the open hat's level stops rising. `hiHatSpec()` (`src/hihat.cc:16-53`) sets no
  `bloomRate`, whose default is 0 (`src/plate.h:55`); `research/jazz_drums.md` 8.3 planned "each with a small nonlinear core". The
  model's own level of the open hat is -1.2, -0.2, -1.6, -0.3 dB at velocities 80, 96, 112, 127 (`src/drumcal_data.h`, key 46): flat
  from 80 up, with the shoulder stroke at 0.8 of the speed from 100 (`src/hihatinst.cc:71-72`).
- [code][note] (medium) The Brush kit's hi-hat is struck with a stick. A brush on the hat exists (keys 43, 47,
  `src/hihatinst.cc:85-86`) but is "15-25 dB under the stick as the model stands, so not the default" (`src/drumkit.cc:78-80`,
  `PJ_HAT_KITBRUSH` 0). The level the Brush kit's hat is calibrated to is not a measurement: "the Brush kit's toms, hi-hat and cymbals
  8 dB under the Standard kit's" (`src/drumcal_data.h:3-4`), because the sampled sets' Brush kits play their stick samples there
  (`research/gm_kits.md:3`).
- [code] (low) The air's hiss is white noise through a one-pole high-pass at 1500 Hz, scaled by the cube of the air's speed
  (`src/hihat.cc:315-331`); the speed and the gap are computed, the spectrum is drawn. `research/jazz_drums.md` 4.2 says of the chick's
  spectrum "not found in the literature. Measure it"; no measurement is recorded in the notes I read.
- [code] (low) A closed stroke (42) that finds the foot up closes the pair at a fixed 1.2 m/s, whatever the velocity, and the stick
  lands `min(gap / 1.2, 0.008) + 0.002` s after the note-on (`src/hihatinst.cc:95-99`): 2 to 10 ms late. After a foot chick the foot
  lifts again by itself 0.18 s later when no closed stroke came in the last 1.5 s (`:121`, `control()` `:125-135`), so the first closed
  stroke after foot-only playing is such a one. For comparison the hardest foot chick closes at 1.25 m/s (`:108`).
- [code] (low) The calibration of key 44 rests on single closings that differ by design (the rod's lean drawn per closing,
  `src/hihatinst.cc:46-56`): the own-level row falls three times as velocity rises (-21.6 then -21.9; -15.7 then -16.6; -12.0 then
  -13.1). The map takes the running maximum (`drumkit.cc:411`, "never falling as u rises").
- [code] (low) The open gap is 6 mm (`src/hihat.h:52`, `PJ_HAT_GAP`); `research/jazz_drums.md` 4.1 gives "commonly 10-30 mm" (marked
  [memory] there).
- [code] (low) A non-finite sample calls `reset()` inside `sample()` (`src/hihat.cc:337`), and `reset()` runs 0.2 s of the model to
  let the pair settle (`:161`): 9600 samples of two plates within one output sample. Expectation: a drop-out in live playing if it
  ever fires. Not seen to fire; not checked.
- [code] (low) The highs' shelf: the comment says "The highs 3 dB down", the default is -4.3 dB above 3 kHz
  (`src/hihatinst.cc:26-28`, `PJ_CYM_HIGHS`, shared with the cymbals). A tone correction after the model, not part of it.
- [code] (low) Limits: note-offs do nothing (`src/hihatinst.h:57`); every key other than 42, 43, 44, 46, 47 is silent
  (`HiHatPlayer::noteOn`, `src/hihatinst.cc:78-123` has no other branch), so `-inst hi-hat -scale` plays almost nothing; no hand on the
  plates; pitch bend, the mod wheel and the sustain pedal are not answered.
- [note] (low) In a pop or rock piece the hats are these 14" jazz hats: `PopDrums.md:95` "The stick kit's toms and cymbals are the jazz
  drummer's"; the pop settings are step 4 of its building order, not built.

#### ride-cymbal, ride-cymbal-2, crash-cymbal, crash-cymbal-2, splash-cymbal, china-cymbal (GM drum keys 51 and 53, 59, 49, 57, 55, 52)
One model for all six (`src/cymbal.h`): a free round bronze plate as its modes to 16 kHz (about 1500 to 1600 on the 22" ride), living
through the song, with a body on the stand, six tabulated bell modes, a stick (tip or shoulder, Hertz contact, three stick modes), a
wire brush (strokes at key + 24, a held swirl at key 84), a hand choke, two microphones. I could not read the implementation; what
follows is from the header, `src/plate.*`, the notes and the tests, and says "not checked" where the code would be needed.
- **[2026-12-04: the cause found and the attack built; the metric itself is energy balance, `research/cymbals_built.md` 6]** Within a linear plate whose modes at one pitch share a decay,
  ping over wash is set by the band's decay and the tempo, not by the contact, the place or bow against bell; the owner's 25 % longer
  highs cost ~1.5 dB at 4 kHz and ~2.5 at 8, and allowing for them the ride is within ~1 dB of FluidR3 there (now +9.5 / 5.2 / 6.3 /
  9.2 dB at 1 / 2 / 4 / 8 kHz, was +11.3 / 4.3 / 5.8 / 9.1; the fonts' mean ~6.0 / 4.9 / 9.3 / 13.8). What was wrong is the attack: of
  a stroke's first 60 ms at 4 kHz the rides put 10 % in the first 5 ms, the recorded and sampled ones 21-82 %. The drive point's own
  sound (the plate pushed down under the stick, a monopole from the strike point) was missing: now built (`PJ_CYM_CLICK`, rides), 56 %
  (ride 2: 9 -> 53 %), level, wash and decays unchanged; the stick's two low wood modes heard as a rod radiates (`PJ_CYM_WOODRAD`).
  Found on the way: the microphones' sums over 20 radii are under-sampled (converged, 5.7-9.2 dB lower at 0.5-4 kHz, 18.6 at 8-16 kHz),
  likely the "half an octave too bright"; left, the approved timbre. Open: the 8 kHz attack 18 % (fonts 18-41 %), the crashes' attack.
- [note] (high) Too little ping over the wash on the rides: +5 to 7 dB against 12 to 19 dB on the recording
  (`research/cymbals_built.md` 2 and 3). The second round did not move it: +6.1 / 4.9 / 6.8 / 10.8 dB at 1 / 2 / 4 / 8 kHz (section 4).
  The cause is open: "an early, faster decay (a two-slope decay), or a ping carried by something that dies within tens of ms. The
  nonlinearity, or the true profile's mode shapes, may give it; to be measured on the stems' rides". `tools/test.py` `cymbals()` does not
  measure it (it checks only that a wash builds, by more than 2 dB, `tools/test.py:3328`; the plan asked 6 to 12 dB,
  `research/cymbal_plan.md` step 2). **[2026-12-04]** That check filtered its band both ways, so the 50 ms before each stroke heard the
  stroke itself smeared back (bar 1 read -59..-60 dB flat; forward-filtered -82..-69): it measured the strokes' skirts more than the
  wash. Now filtered forward, limit unchanged (+12.8 dB, the old binary the same). A check of the attack added (4 kHz, 20 % or more
  of the first 60 ms in 5 ms: 56 %).
- **[2026-12-04: measured and planned, not built: too dear for what it would change on a ride]** How far the plate moves, rms over
  it (at the stick): ride velocity 40 0.04 h (0.06), 80 0.13 h (0.20), 127 with the shoulder 1.07 h (2.3); 16" crash 110 1.8 h (4.6),
  127 2.4 h (5.7). A jazz ride stroke glides its modes by well under 1 % [calc], inaudible against their 2-4 % splits; accents and
  crashes are strongly nonlinear, where the bloom acts. Cost [calc]: the full von Karman modal core ~3.4e6 multiply-adds a step at
  150 modes (tens of cores), sparse tables 2-4 cores, the grid form of `research/cymbal_plan.md` 4b ~1e5 operations a step, 0.3-0.6
  of a core, against the whole ride's 7 % now. Plan: the offline reference first (4a, `tools/cymbalnl.py`), then the grid core run
  only while w > 0.1 h, at most two at once, then the cascade fitted to it in place of the bloom (`research/cymbals_built.md` 6).
- [code][note] (high) The plate's nonlinearity is not built (`src/cymbal.h:28-30`, `research/cymbal_plan.md` step 4a, 4b; no
  `tools/cymbalnl.py` exists). The crashes, splash and china have a stand-in (`PlateSpec::bloomRate`, `src/plate.h:44-55`,
  `src/plate.cc:133-153`): above an energy threshold the modes under 2.5 kHz are drained and what is taken is given to the modes from
  2.5 to 12 kHz as random kicks falling as 1/f. `research/cymbals_built.md` 3: "The 3-8 kHz band flares at once, not 0.1-0.3 s later,
  and a hard ride stroke still does not wash up (the rides stay linear)."
- [code][note] (high) The plate is "a first form: the flat plate's shapes with the dome as a correction" (`src/plate.h:16-18`). The
  shape tool of `research/cymbal_plan.md` step 1 (bell, taper and bow computed ring by ring) is not built: there is no
  `tools/cymbal.py` and no `src/cymbal_data.h`. Recorded consequences (`research/cymbals_built.md` 3 and 4): the modes pile up just
  above the dome's pitch, so that on an edge stroke the crash's 400 to 800 Hz octave "held all but 0.7 dB of the energy" and the
  splash's 800 to 1600 Hz all but 0.1 dB; as a workaround the crashes, splash and china "keep a quarter of the real height"
  (`PJ_CYM_DOME`; not checked in the code); the ride has "almost no energy" at 250 Hz, where the reference rings 2.9 s.
- **[fixed 2026-12-03 for the stick: the crashes' gains per kit: a file's 127 is struck 127 on the Standard and Jazz kits (were 91, 94); the Brush kit's brushed stroke as before; the ride's top stays at 96, where its own level peaks (next item)]** [inferred] (medium) Through the drum map the hard strokes are not reached. The crashes' gains (+9.6 and +9.4 dB, run) are set by
  their brushed stroke on the Brush kit, whose own level stops rising near -10 dB from velocity 80 (-9.4, -10.9, -9.9, -10.2 at 80, 96,
  112, 127, `src/drumcal_data.h`, kit 2 key 49). A stick stroke of file velocity 127 on the 16" crash then plays own velocity 91
  (Standard) or 94 (Jazz), file velocity 96 plays 72. The burst begins "over about velocity 70" (`MANUAL.md:3497`) and its check is
  made at velocity 110 (`tools/test.py:3363-3371`): on the 16" crash that stroke cannot come from a file. On the ride (51) file
  velocity 127 plays own velocity 91 (Standard), 96 (Jazz), 98 (Brush), so the accent with the shoulder at 112 or more
  (`src/cymbal.h:209-210`), which `Hihat.md` 3.4 plans for a section's first beat, is not played from a file.
- [note][inferred] (medium) The ride's own level falls where the stroke changes from the tip to the shoulder: -4.5 dB at velocity 96,
  -7.1 at 112, -4.9 at 127 (ride 2: -4.0, -4.9, -3.4; `src/drumcal_data.h`, keys 51 and 59, the loudest 400 ms, K-weighted). The drum
  map hides it with a running maximum (`drumkit.cc:411`). Live on `-inst ride-cymbal` it is there. Whether it is wanted (the shoulder
  "a little further out") is not said in the notes.
- [inferred] (medium) The brushed ride leans on 1 and 3, the stick ride on 2 and 4. The brush stroke's lean follows the beat: "1 and 3
  leaned on, 2 and 4 light" (`MANUAL.md:3492-3494`; `research/cymbals_built.md` 4: 1 and 3 come out 3.0 dB louder and 2 and 4 2.0 dB
  softer at equal velocities, `PJ_CYM_BEAT`; the player's `lean()` and its beat counters are still in `src/cymbal.h:244, 267`).
  The drummer's plan, which the owner set ("slight accent on 2 and 4"), puts 2 and 4 1 dB over 1 and 3 in the velocities
  (`src/rideplan.cc:556`). On a Brush kit both act on the same strokes. Expectation: about 4 dB the other way round from the approved
  accent. Not rendered; whether the beat lean is still on by default was not checked (it is in the forbidden file).
- [code][note] (medium) A file cannot choke one cymbal. The choke is the channel pressure (`src/cymbal.h:227-229`), which `-play`
  sends to every instrument on the drum channel at once (`src/midifile.cc:7595-7597`); a note-off chokes only with `PJ_CYM_NOTEOFF=1`
  (default off, and the test of the choke uses that knob, `tools/test.py:3347-3350`); key aftertouch, planned for the choke in
  `research/jazz_drums.md` 2.5, carries the player's own foot and breath events instead (`src/midifile.cc:183`). `PopDrums.md:272`
  names the consequence for a stop: "a crash left ringing through it spoils it".
- [note][code] (medium) The ride's decays are set by a table of loss factors by pitch (`CymbalSpec::fixF`, `fixMul`,
  `src/cymbal.h:80-84`: "fitted to measured band decays"). The measurement is a sampled General MIDI ride, not a cymbal
  (`research/cymbals_built.md` 2 and 4), with the highs then held 25 % longer at the owner's wish (`tools/test.py:3313-3315`; that part
  is his choice). The targets from real recordings (`research/cymbal_plan.md` step 0) were not taken. The ride is also "brighter than
  the recorded ride by about half an octave in centroid" (`cymbals_built.md` 3); since then a shelf of -4.3 dB above 3 kHz is on by
  default (`PJ_CYM_HIGHS`, seen in `src/hihatinst.cc:26-28`, which says the cymbals have the same; not checked there).
- [code][note] (medium) The cymbals' reverberation is low against their direct sound. Their level trims are +11.2 (ride), +16.3
  (ride 2), +27.3, +24.3 (crashes), +31.8 (splash), +26.0 dB (china) (`src/levels_data.h:116-121`), and "the room gets each sound
  without its trim: a crash's reverberation stands 15 dB under the grand's, against its direct sound" (`src/ensemble.cc:141-146`). The
  knob that makes it up, `PJ_CYM_REVERB`, defaults to 0. On top come the drum map's gain (+9.6 dB on the 16" crash), the owner's +6 dB
  (`PJ_RIDE_DB`, `PJ_CRASH_DB`, his ear, kept) and a make-up of 2.8 or 3.1 dB for the drawn directivity (`ensemble.cc:109-116`): four
  level corrections stacked on one instrument.
- [code] (medium) The bell is drawn: six fixed modes (820 to 3440 Hz, T60 4.5 to 2 s, a mass of 0.15 kg, `src/cymbal.h:56-60`) on a
  plate that is "uniform" (`:14`), "heard as a small piston" (`cymbals_built.md` 1). Whether each of the six cymbals has its own bell
  table was not checked.
- [note] (medium) `china-cymbal`: "a crash plate with wide-split pairs (4 %), a flatter dome and more loss up high. No flange."
  (`research/cymbals_built.md` 3).
- [note] (low) Missing parts on record: "No rivets (no sizzle ride), no stick-shoulder accent sound beyond the heavier mass, no rocking
  heard" (`cymbals_built.md` 3). From the header there is also no soft mallet (a swell on a hung cymbal) and no pair clashed by hand,
  which an orchestra's kit means by its cymbal keys ([inferred]).
- [note] (low) The brush on the ride: its body (600 to 1200 Hz) "does not move with the lean on this plate"; the fan's follow-through
  is 1 to 1.5 mm, "not the 3-5 mm asked"; "the hi-hat's 6-8 landings over 11-26 ms are not reached on the ride"; the brush's pushes
  reach the plate through an adapter at +20 dB (`PJ_CYM_BRUSHDB`) (`cymbals_built.md` 3 and 4). Not checked in the code.
- [code] (low) Tests: the band decays are checked on the ride alone; `ride-cymbal-2`, `splash-cymbal` and `china-cymbal` only by a
  10 s fuzz (`tools/test.py:3373-3377`); the real-time bound is 2500 ns a sample against 1060 to 1280 measured
  (`tools/test.py:3380`, `cymbals_built.md` 4); the swirl may dip 14 dB under its median and drift 12 dB (`tools/test.py:3417`).
- [note] (low) `splash-cymbal`: nothing found beyond the shared items; its trim, +31.8 dB, is the largest of the six.
- [note] (low) `ride-cymbal-2`, `crash-cymbal-2`: nothing found beyond the shared items.
- Not weaknesses, for the record: the crashes' long tails (the owner's), the +6 dB (the owner's), the swoosh, the accent on 2 and 4.

#### tom-10, tom-12, tom-13, tom-14, tom-16, tom-16-low (GM drum keys 50, 48, 47, 45, 43, 41)
One model at six sizes (`src/tom.cc:26-29`): two ideal membranes as modes (about 250 and 120) joined by the shell's air as one spring,
the tension solved so that the pair's note is the drum's, tension rising with the motion (the glide), a stick on a Hertz contact, a
wire brush (keys from 60 up), two microphones over the batter, the contact's click added above the modes.
- [note][code] (medium) The toms' highs are far under sampled toms, and are mended only for a rock record. Measured: "1-3 kHz was
  12-22 dB under" a sampled set's toms, "3-8 kHz 12-18 dB" (`research/gated_snare.md:124-125`). Where the toms' rule holds (an amplified
  band's loud fills) the answer is microphones at 7 cm, the click times 3.7, a bell of +13 dB at 2600 Hz and a gain of 0.47
  (`src/tom.cc:151-155, 350`); those settings are the owner's choice by ear and stand. Everywhere else (jazz, brushes, soft, a tom
  groove) the toms are "unchanged". What carries the highs is not the heads: the modes stop at 600 to 4000 Hz
  (`topFor`, `src/tom.cc:33-37`) and above that the stick's force, high-passed, is added to the output (`src/tom.cc:327-337`).
- [note] (medium) The small toms hardly glide. At velocity 127: 10" +2 c, 12" +10 c, 13" +18 c, 14" +58 c, 16" +60 c, low 16" +147 c
  (`research/toms.md` 9.1). The same note's estimate for jazz toms is 50 to 90 cents at 2 mm and 1 to 2 semitones at 3 mm (section 1),
  and its plan's check was "ff stick > 20 c". `tools/test.py:3265-3270` checks the glide on `tom-14` only. The bop kit tunes the 12" up
  to F3 and the 14" to C3 (`src/drumkit.cc`, `kPlans`); expectation: less glide still, since the glide falls as the tension rises
  (`src/membrane.cc:92-94`). Not measured.
- [code][note] (medium) A studio kit's toms are these jazz toms tuned down, nothing else. `planKit` gives the studio kit the notes D3,
  A2, G2, E2, C2, A1 (`src/drumkit.cc`, `kPlans`, keys 50, 45, 43, 40, 36, 33): the 14" at 82.4 Hz against the 110 Hz it was built and
  checked at, the low 16" at 55 Hz against 73.4. Heads (a coated 10 mil over a clear 7 mil) and damping stay the same for every size
  and tuning (`src/tom.cc:128-142`). `PopDrums.md:292-293` asks "new sizes and damping" and "the low, damped voice"; `:96` "There is no
  dead (taped, single-headed) or tight (modern) way of the drums"; two-ply heads, tape or rings and concert toms are not built. The
  test checks each drum's note only at the default tuning (`tools/test.py:3258-3263`), so a tuned kit's notes are unchecked.
- [code] (medium) `tom-16` and `tom-16-low` are the same drum twice: 16" by 16", the same head seeds (`21 + inch`, `41 + inch`,
  `src/tom.cc:28, 145-146`), so the same unevenness of both heads; only the tension differs.
- [code] (medium) The room's pressure on the heads is turned down to 0.3 because "the room model is not passive at the low end"
  (`src/tom.cc:385-387`, `PJ_TOM_ROOM`): a guard against the drum and the room feeding each other.
- [note][code] (medium) Not done, by the note's own list (`research/toms.md` 9.1) and still so in the code: a rim shot; the placement
  held by phrases (every stroke lands at 0.33 R, give or take 0.04, `src/tom.cc:427`); sympathy with the kick and snare (each drum is
  "its own model in its own copy of the room", `research/gated_snare.md:9-10`, and "a tom struck by nothing is silent", `:18`);
  "fitting the damping and glide to recordings of real tom fills" ("estimates until fitted", section 6, where also no published
  measurement of a two-headed tom's modes was found). The held sweep on a tom (section 5.4 step 3) has no code: note-offs do nothing
  (`src/tom.h:128`), and there is no hand to stop a drum.
- [note] (low) The batter's (1,1) lies 1.89 to 2.05 times the note, the tuning guide's range is 1.6 to 1.9: "The model's air loading on
  the m = 0 modes is a little stronger than the guide implies; left as the membrane model has it" (`research/toms.md` 9.1). The code's
  "1.75 x the note" (`src/tom.cc:132-134`) is only where the solver starts.
- [note] (low) The stick stays on the head 6.5 to 8.7 ms; "Shorter than that needs a lighter stick or the hand's pull, by ear"
  (`research/toms.md` 9.1). Open.
- [code] (low) The heads meet only through the cavity's volume (the m = 0 modes, `src/membrane.cc:177-190`); the shell has no modes of
  its own, the air no length, and there is no hoop.
- [note][code] (low) Brushes: the level the Brush kit's toms are set to is the assumed 8 dB under the stick's
  (`src/drumcal_data.h:3-4`); below velocity 24 the brush is dragged instead (`src/tom.cc:428-432`) and the level is then flat (own
  -34.7, -32.8, -32.2 dB at velocities 4, 8, 16, kit 2 key 41); a brushed stroke's fan is a function of its speed and angle alone
  (`src/tom.cc:224`, through `Rng`).
- [code] (low) **[the 30 ms fixed 2026-12-04: a stick still pressed in then is lifted off at 0.5 m/s; two sticks (Status, "Found with the timpani")]** Guards: a non-finite sample resets the drum (`src/tom.cc:340`); the stick is taken away after 30 ms whatever happens
  (`:304`). **[found 2026-12-04, open: a brushed drag restruck 15-40 ms after a drag (velocity 15) moves the loaded fan
  to its new place in one sample (`brush_->jump`): the second difference x3-6.5 a lone drag's, peak x1.9; quiet
  (peak 0.03) but a step; the brush is shared with the approved brushed snare, so not touched here]**
  Test tolerances looser than the plan's: feathered and brushed glide under 8 c (plan 5 to 6), real time under 1500 ns
  (measured 330), fuzz on two of the six (`tools/test.py:3269, 3281-3285`).
- [note] (low) The toms' gate is off by default and "does almost nothing" (at most 2.2 dB on the low 16",
  `research/gated_snare.md:69`); the file's status line says "not yet judged by ear".

#### The ride and hi-hat player's plan (`planRide`, `src/rideplan.cc:368-628`)
Before the song the drummer rewrites the file's ride (51, 59, 53) and hi-hat (42, 44, 46) strokes: levels, some times, some skips.
- [note] (medium) Not built, by `Hihat.md:44-45`: "the other ways (bop, even, skip-led, quarters), the extra skips and triplets, the
  open hat on 4 before a section, the half-open hat in loud choruses, four on the hat". `planRide` has no code for any of them. The dB
  values in use are marked "starting points [E]" there, and the skip's level "by ear" is still an open question (section 5).
- [code] (medium) The plan needs a ride. With fewer than 16 ride strokes it returns the file's strokes (`src/rideplan.cc:391`), so a
  jazz piece that keeps its time on the closed hi-hat gets no accent, no following of the band and no foot ahead. Whether a file is
  "flat" is also read from the ride's velocities alone (`:388-397`).
- [code] (low) The levels are worked out on the Jazz kit's curve for every kit (`curveFor`: `d.kit == 1`, `src/rideplan.cc:107-112`),
  then played through the kit's own map. Expectation: on a Brush kit the 1 dB and 6 dB steps come out as other sizes. Not measured.
- [code] (low) The plan's draws come from `Rng rng(0x51de)` (`:454`): the same sequence of small deviations in every piece.
- [inferred] (medium) **[2026-12-04]** The plan's quieter feet (under a singer "a breath, not a clap", the lowered foot) now reach a
  soft chick (`PJ_HH_SOFTFOOT`): what was 4-8 dB from velocity 40 to 127 is 17-19. Until the drum table's key 44 rows are measured
  again the map still assumes the old, flat curve, so a file's soft feet come out softer than the fonts' (not measured through
  `-play`; not heard).
- [note] (low) Only a jazz reading gets it. A pop piece's hi-hat is the file's strokes: `PopDrums.md:97-98` "no straight hi-hat
  reading ... The hi-hat and ride plan is for swing".

#### conga (GM drum keys 62 mute high, 63 open high, 64 low)
Two rawhide heads as modal membranes (src/membrane.h), each over a 76 cm shell modelled as three quarter-wave pipe
modes driven by the head's swept volume, struck by a Hunt-Crossley hand solved implicitly; a microphone 0.4 m over
the head plus the foot as a point source.
- [inferred] (high) A stroke's level at one velocity varies by several dB at random, and the drum calibration was
  measured from single draws of it. Every stroke draws its place, the hand's openness, mass and lift, with a chance
  of 0.12 + 0.25 v of a "rebound stroke" (mass x 1.6 to 2.2, 0.15 to 0.3 of the radius further in) and a 25 % chance
  of fingertips left at the edge (src/handdrum.cc:458-459, 565-597). The stored own-level curve for key 63 runs -5.7, 6.1,
  0.8, 2.7 dB at velocities 80, 96, 112, 127, and for key 64 -28.1, -31.5 at 8, 16 (src/drumcal_data.h:41-42).
  drumkit.cc takes the running maximum of such a curve (src/drumkit.cc:411-418), so one loud draw at 96 sets the map
  for every velocity above it. research/gm_kits.md then shows key 63 at -1.5, +1.5, +1.5, +1.0 dB and key 62 at
  +0.6, +1.0, -3.6, +3.1 dB against the fonts (Standard kit).
- [inferred] (medium) The closed tone (62) has a level floor that does not follow velocity. The fingers' press is a
  fixed force, 5 N x 0.6 to 1.4, applied to the hand from the moment the stroke is thrown, whatever the velocity
  (src/handdrum.h:49; src/handdrum.cc:253, 259, 302, 572); on a 30 g hand starting 0.2 mm over the head that alone gives about
  0.26 m/s at contact (my arithmetic), more than the stroke speed of velocities under about 10. The table agrees:
  key 62 reads -25.4, -26.5, -22.0 dB at velocities 4, 8, 16 where the open tone reads -60.5, -50.5, -31.6
  (src/drumcal_data.h:40-41). Expected: soft closed tones come out nearly as loud as medium ones.
  **[looked at 2026-12-04, with the hands' fix: the same press makes the closed tone a double blow. At velocity 90
  the hand rebounds 13.5 mm (the press does not hold it on the head), and the press pulls it back down
  ~45 ms after the stroke for a second blow of 22 N, then lies there. Left open: holding the hand on the
  head (the press only after the blow, a leg-like damping) moves key 62's level, which the drum level table
  (src/drumcal_data.h) is being refit for in parallel; to be done with it]**
- [code] (high) The slap and the palm's bass tone exist only inside `-play`: they are chosen by the player from the
  song clock (an accent on beat two or four, a soft stroke on one or three), with chances 0.6 x and 0.4
  (src/handdrum.cc:491-510). No key reaches them; live (`-inst`, pads) they never occur. The heel-toe partner
  stroke likewise needs the song clock (src/handdrum.cc:467-476). Finger rolls, the glissando with the elbow or
  a pressed finger (pitch bend by pressure) and a third drum are not there; General MIDI's keys cover only the high
  drum's closed tone, not the low drum's.
- [code] (medium) Everything above the head's mode limit, 2200 Hz on the conga (`PJ_CONGA_TOP`, src/handdrum.cc:59),
  is one path: the contact force through a one-pole high-pass at that limit, scaled (src/handdrum.cc:213-215,
  380-384). The slap's crack is that same path times 8 (`PJ_HD_SLAPCLICK`, src/handdrum.cc:553-554), where the note
  says the crack is air squeezed out between cupped fingers and skin (research/hand_drums.md, "The edge slap").
  A filter stands where a model would be.
- [code] (medium) The slap and accent rules read the velocity after the drum calibration's remap
  (src/midifile.cc:7503 passes `drumVelocity(...)` to `noteOn`), so "velocity >= 105" and "12 over the recent mean"
  (src/handdrum.cc:504-505) are thresholds on calibrated stroke velocities, not on what the file wrote.
- [code] (low) Note-off is ignored (src/handdrum.h:146); pitch bend, the mod wheel and aftertouch are not read by
  the player (no such handler in handdrum.h). A not-finite sample resets the drum silently (src/handdrum.cc:385).
- [note] (medium) No published measurement of congas, bongos or timbales was found; every figure is calculated and
  "the sounds are to be judged by ear" (research/hand_drums.md 3.5). No owner's verdict on these three drums' sound
  is recorded in hand_drums.md. The room's pressure on the heads is listed as not done (same note, section 6); the
  code has none (not built: still true).
- [note] (low) The high conga's strongest peak is its (1,1) at 431 Hz, not the tuned (0,1) at 262 Hz
  (research/hand_drums.md 6, table), while the same note says the (0,1) was chosen for being the strongest low peak.
- [code] (low) The congas keep 262 and 196 Hz in every piece (src/handdrum.cc:58); the kit's tuning for the piece
  (src/drumkit.cc planKit) moves only the kick, the toms and the snare.

#### bongo (GM 60 high, 61 low)
The conga's model with thin rawhide heads of 8.9 and 10.8 cm radius and no pipe, no shell.
- [inferred] (high) The landing place alone moves a stroke's level by about 14 dB at one velocity. The place is
  0.85 of the radius plus or minus 0.1, drawn evenly (src/handdrum.cc:458-459), and every mode's shape falls to
  zero at the rim: between 0.75 and 0.95 of the radius the head's response there differs by roughly the ratio
  0.25 to 0.05, about 14 dB (my estimate from the mode shapes, not measured). The calibration table for key 60
  reads -28.0, -30.0, -10.0 dB at velocities 16, 32, 48 and for key 61 1.0, 8.3, 6.0 at 96, 112, 127
  (src/drumcal_data.h:38-39), and gm_kits.md shows key 61 at -2.2 dB at velocity 127 and key 60 at +2.5 at 64.
- [note] (medium) The tuned note is not the strongest partial: 523 Hz at -8 dB under 858 Hz on the high drum,
  392 Hz at -16 dB under 647 Hz on the low one (research/hand_drums.md 6, table). Expected: the drum is heard nearer
  the upper partial than the note it is tuned to. The test looks only within 15 % of the tuned note
  (tools/test.py:3568), so it cannot see this.
- [note] (medium) "The bongos' decay, very short (-54 dB at 0.1 s on the macho), to be judged by ear": still open
  (research/hand_drums.md 6, "Not done").
- [code] (medium) The 15 cm shell is left out altogether (`PJ_BONGO_PIPE` 0, src/handdrum.cc:83): with the pipe
  model its first mode pulled the note a third away, so the shell's air is only the head's general air load
  (research/hand_drums.md 6). The same for the timbale.
- [code] (low) The bongo carries the largest level trim of the three, +7.9 dB (src/levels_data.h:133).
- [run] (low) `pajupilli -inst bongo -scale` printed "C4 261.6 -2.9 -nan clarity -1.80 rms 0.0000" and
  "C#4 277.2 322.6 +263 clarity 0.94 rms 0.0000": the scale check measures after the stroke has died and is of no
  use on these drums (a not-a-number in its print); nothing can be concluded from it.
- Otherwise as the conga (random strokes, clock-only slap, no bass tone by design, note-off ignored).

#### timbale (GM 65 high, 66 low)
The same model with thin plastic heads, a stiff stick (K 3e8) and four tabulated steel-shell ring modes fed from
the rim.
- [code] (high) Only the stroke on the head exists. The rimshot, the stroke on the shell's side (the cascara) and
  hand damping are not built (research/hand_drums.md 6, "Not done"; src/handdrum.cc:420-433 has no such key).
- [code] (medium) The shell's ring is four fixed modes, 1870, 2630, 3480, 4920 Hz with decays 1.4 to 0.6 s
  (x 0.93 for the low drum), a comment and the note calling them guesses "to be tuned by ear"
  (src/handdrum.cc:129-133; research/hand_drums.md 3.4 and 6). Not computed from a shell.
- [code] (medium) The share of a stroke that goes into the shell uses the drum's fixed nominal place (0.75), not
  where this stroke landed (src/handdrum.cc:325-326, `s_.where`), so the shell is driven by the same fraction
  (0.15 x 0.375) whether the stick lands at the edge or further in.
- [code] (low) A `mute` branch for the timbale can never run: `mute` is set only for conga key 62
  (src/handdrum.cc:426, 598-600).
- [code] (low) The implicit contact exists because the explicit one blew up on this light head (1570 N in one
  sample, research/hand_drums.md 6); the test names it ("no blow-up (the implicit stick on the light timbale
  head)", tools/test.py:3552-3553).

#### darbuka (no GM key of its own; plays the conga keys 62-64, or the bongo keys 60-61, in a Middle Eastern piece)
One plastic head over a goblet: the bowl's air a spring and the neck's a mass (one Helmholtz mode), the conga's hand
with four strokes (dum, tek, ka, sakka). It is its own configuration of the hand-drum model, not the conga's shell.
- [note] (high) Never heard by the owner: "built ... not yet heard by the owner" (research/darbuka.md, status
  2026-11-30).
- [note] (high) Thinly founded: research/darbuka.md is 19 lines. "No neck measure and no published dum or tek
  frequency were found"; bowl 5 l, neck radius 5.5 cm and length 20 cm, head 0.36 kg/m^2 at 330 Hz are design
  values. Not done: the left hand's pitch bends, finger snaps, the cast body's ring, the larger dohola.
- [code] (medium) Stability is bought with a reduced physical value: the head's stretch stiffness is 0.3e6 N/m
  because "a light head this tight blows up at 0.9e6" at velocity 127 (src/handdrum.cc:99; research/darbuka.md,
  "Stability"); the timbale's plastic head has 0.9e6. Expected: less pitch fall after a hard dum than the film
  would give. A second guard moves the fingers' damping beside the blow because "two implicit forces on one spot of
  so light a head blow up" (src/handdrum.cc:687, 679).
- [inferred] (medium) It is played through the congas' (or bongos') calibration. The velocity map is per GM key
  (src/drumkit.cc:455-466, 644) and its rows were measured on the conga and bongo models (src/drumcal_data.h:38-42),
  random jumps included; "darbuka" has no row in src/levels_data.h and no drum gain of its own, and carries a
  hand-set output gain of 3.7 instead (`PJ_DARB_GAIN`, src/handdrum.cc:109).
- [code] (low) The file's muted conga (62) becomes a ka and its other keys follow the cycle the director read;
  the sakka (65) is reached only by the player's own choice, 25 % of accented teks (src/handdrum.cc:637), or
  from `-inst`. Outside `-play` with a cycle, keys 60 and 63 alternate tek and ka by hand only.
- [code] (low) The test checks two frequencies (dum 95 to 140 Hz, tek 500 to 900 Hz) and a fuzz run; nothing on the
  ka, the sakka or levels (tools/test.py:3592-3599).

#### surdo (GM2 86 mute, 87 open; XG 13, 14)
The tom's two-headed drum (src/tom.h) with a 22 inch by 55 cm spec at 62 Hz and a 0.15 kg felt mallet.
- [code] (medium) The mute is not a hand: it multiplies the loss of every batter mode by 12 (`PJ_SURDO_MUTE`,
  src/surdo.cc:61-67), where the hand drums have fingers with a place, a force and a damper. It switches at the
  next stroke only: an open stroke rings its 2.9 s whatever the note's length (note-off ignored, src/surdo.h:49),
  and a hand cannot stop a ringing drum between strokes.
- [code] (medium) The room's pressure is fed back to the heads at 0.3 of its value because "the room model is not
  passive at the low end" (src/surdo.cc:84-86). The note records a fuzz peak of 6.1 against 1.1 to 1.5 for its
  neighbours (research/clap_claves_surdo.md 6, table).
- [note] (medium) The pitch, 62 Hz, is a design value ("no published tuning found"); the leather mallet and the rim
  strokes are not built (research/clap_claves_surdo.md 6, "Not done"). One drum only: no second or third surdo, so
  a samba's two or three surdo voices cannot be told apart.
- [code] (medium) Not in the kit's calibration: src/drumcal_data.h has rows for keys 35 to 81 only, so keys 86 and
  87 keep the file's velocity and get no gain from it; its level against the kit rests on the trim of -0.2 dB alone
  (src/levels_data.h:170). The same holds for the shaker (82) and the jingle bell (83).
- [note] (low) Borrowed whole: "the two-headed drum of the toms ... used as it is" (research/clap_claves_surdo.md 4).

#### cuica (GM 78 mute, 79 open)
Six axisymmetric head modes seen at the centre with the stick's mass on them, rubbed by a cloth with stick-slip
friction solved each sample; the thumb scales all mode frequencies.
- [code] (high) Each key is one fixed gesture: open is a 0.34 s push-pull gliding the pitch by a ratio of 1.0 to
  1.33, mute a 0.13 s pull at 1.9 to 2.0 with 3 x damping (src/scrapers.cc:576-585). The note's length, pitch bend
  and aftertouch do nothing (note-off ignored, src/scrapers.h:143), so the thumb's melody, which is how the
  instrument is played, cannot be had; every open stroke makes the same rise.
- [code] (medium) The head's decays are a table (0.45 to 0.06 s, src/scrapers.cc:77) and the body is absent: the
  sound is the head's volume acceleration as a point source (src/scrapers.cc:458-459). The thumb is a single factor
  on all six modes (src/scrapers.cc:417, 429), not a press at a place.
- [note] (medium) The plan had 8 modes with the (1,n) family and a 330 Hz open tone; built are 6 (0,n) modes and a
  measured glide of 267 to 361 Hz (research/scrapers_friction.md 5 "Cuica" against its plan in section 4). The code
  says 18 cm across (src/scrapers.cc:71-74), the cited model is of a 15 cm drum. The off-centre stick is listed as
  not done; no recording was fitted ("none of these instruments is in the separated stems").
- [code] (low) The grip is tied to the cloth's speed (0.6 + 24 x speed) so the stick neither double-slips nor
  slides (src/scrapers.cc:580-583): a narrow working range held by a rule. The velocity range is 23 dB open, and
  the scrapers' test accepts 18 to 40 dB where the other groups ask 22 (tools/test.py:5328).
- [note] (low) No owner's verdict on the cuica is recorded; EthnicBeats.md 6 lists one piece's cuica "by listening"
  as future work.

#### maracas (GM 70)
Two shells of 60 one-dimensional particles each, thrown by the hand's stop against the far wall; each wall hit an
impulse into three tabulated two-pole resonances.
- [code] (high) The kind of stroke is switched by velocity: up to 50 from the chest, up to 99 a slap, up to 110 two
  slaps, above that a flick at 0.85 of the speed and tighter (src/shaker.cc:1041-1049, 871-875). The level therefore
  does not rise evenly: the stored curve reads -4.1, -5.2, 0.8 dB at velocities 96, 112, 127
  (src/drumcal_data.h:48), and gm_kits.md shows +2.0 dB at 127 (Standard) and -2.6, -2.3 at 96, 127 (Brush).
- [inferred] (medium) The switch points are applied to the velocity after the drum calibration's remap
  (src/midifile.cc:7503), so which of the four ways a written velocity gets depends on the calibration table, not
  only on the documented borders.
- [code] (medium) The bodies are tables: 3100, 5200, 950 Hz with fixed ring times, the second maraca x 1.09
  (src/shaker.cc:123-125), from a published synthesis toolkit's shaker constants (research/shakers.md 2). No
  recording was fitted ("none of these instruments is in the separated stems", shakers.md 7).
- [note] (medium) No owner's verdict is recorded for the maracas' sound or their four ways; the ways are described
  only in MANUAL.md. research/shakers.md 7 still lists "shaking rolls on long notes" as not done although the held
  key's loops are built (src/shaker.cc:839-845, 1184-1192): the note is stale.
- [code] (low) Trimmed by peak, not loudness: 5 to 6 dB under the common level, -2.9 dB (src/levels_data.h:107).

#### shaker (GM2 82)
One tube of 80 lighter particles; push and pull strokes in turn.
- [code] (medium) Every second stroke is the pull at 0.7 of the speed, by count, whatever the file's accents
  (src/shaker.cc:1032). A written accent that falls on a pull is weakened by about 3 dB, and the hand
  count does not restart after a rest.
- [code] (medium) Not in the kit's calibration (no row for key 82 in src/drumcal_data.h), and no note-off or held
  behaviour. It also stands in as the ganza for a Brazilian piece's triangle (owner liked that use: EthnicBeats.md 5).
- Otherwise as the maracas (tabulated resonances 4400, 7200, 1800 Hz, src/shaker.cc:134-136; no recording fitted;
  no verdict recorded for its own key).

#### caxixi (no GM key; `-play` keys 2 and 3 where it replaces a triangle)
The maracas' particle shell with 45 seeds and two walls: the gourd's three modes and the woven side's three with a
longer contact.
- [note] (high) "All numbers [design]: no recording was measured", and "No tests" (EthnicBeats.md 5.2;
  src/shaker.cc:141). The shakers' test does not include it (tools/test.py:5362-5363).
- [note] (high) Not confirmed by ear: "the caxixi over metal to be confirmed by ear", and no file of the owner's
  gets it by the rule (EthnicBeats.md 5.1, 6).
- [code] (medium) No row in src/levels_data.h and no drum calibration (its keys 2, 3 are not in the table); its
  level rests on `PJ_CAXIXI_GAIN` 1.0 (src/shaker.cc:153).

#### cabasa (GM 69)
Not a particle model: the scrape is a noise term scaled by the twist's speed with a chance spike, into three broad
resonances plus its own high-passed sound; 14 particles stand for the chains' swing; three low modes for the palm's
thump.
- [code] (medium) The bead chains over the ridges are a random process ("its mean and, now and then, a bead jumping
  a ridge harder"), amplitude speed x sqrt(clicks per sample) x a near-normal draw (src/shaker.cc:699-700, 724-727). The
  header says so; it is the one member of this file whose exciter is noise through filters.
- [code] (medium) Its high-pass is a fixed coefficient, 0.59, "4 kHz one-pole" (src/shaker.cc:737), right only at
  48 kHz; the tambourine's choke decay 0.9952 per sample is fixed the same way (src/shaker.cc:950).
- [code] (medium) The way of playing is switched by velocity: up to 45 turned on, up to 80 twisted, up to 105 shaken
  with a fixed 1.0, 0.8, 0.9, 0.7 accent by beat, above that struck on the palm (src/shaker.cc:1065-1080). Live the
  beat is counted from the notes played (`cabCount_`), not from any clock. The borders act on the calibrated
  velocity, as for the maracas.
- [note] (low) No owner's verdict recorded; resonances from the toolkit's figures (3 kHz) and design.

#### tambourine (GM 54)
Six pairs of jingle discs as bouncing masses on pins, each disc four ringing modes; a three-mode frame knock; a
head of five tabulated modes at 230 Hz x 1, 1.59, 2.14, 2.30, 2.65 with a slap cluster; played by planned gestures.
The owner approved the sound ("tambourine-new is great", 2026-11-28), the head's level ("tambourine sounds good")
and the plan ("new seems better"); the riqq variant is approved too. What follows is beside those verdicts.
- [code] (medium) A not-finite sample cannot be recovered from. The height shelf's low-pass state `hiLp_` takes the
  bad value before the check (src/shaker.cc:975-979) and `reset()` clears neither `hiLp_` nor the head's modes, the
  cabasa's thump, the pending gestures or the roll (src/shaker.cc:256-277 resets only the rattle, frame and metal
  modes). Expected: after one bad sample the tambourine would reset every sample and stay silent. I found no path
  that makes such a sample (the modes are linear), so this is a broken guard, not a known fault.
- [inferred] (medium) In `-play` the planned stroke uses the plan's velocity and ignores the calibrated one
  (src/shaker.cc:1109-1113), while the calibration table for key 54 was measured through the same player and is
  the most erratic of the family: -29.5, -32.1, -20.7, -29.1, -6.4 dB at velocities 4 to 48
  (src/drumcal_data.h:32). The striker ladder switches by velocity live (fingertips to 45, fingers to 75, fist to
  105, the heel above; src/shaker.cc:1126-1129). gm_kits.md shows -4.6, -3.4 dB at velocities 64, 96 (Standard)
  and -6.6, +3.3 at 64, 127 (Brush). The font comparison means little for this key by design (a note is a request),
  but the gain it yields is shared by every stroke.
- [note] (medium) Still open from the note: loud hits last about 100 ms to -30 dB against 130 to 200 ms recorded
  ("Not changed", research/tambourine.md 8.4); not built: the riq's thumb on one pair, per-section intent, moving a
  transcription's notes in time (8.5); two questions for the owner unanswered (9: filtering written notes by
  default, how bold the player may be in adding notes).
- [code] (low) The head is a table of five modes and a slap cluster, not a membrane, with a level factor of 10
  (`PJ_TAMB_HEAD`, src/shaker.cc:60; heard and kept). The gestures carry a level trim of -7.5 dB to match the old
  single stroke (`PJ_TAMB_GTRIM`, src/shaker.cc:409). Where it is held is a shelf filter above 4 kHz
  (src/shaker.cc:962-976).
- [code] (low) The test's "soft strokes darker than hard" takes the median of four random strokes with a 300 Hz
  margin, and the velocity window is 22 to 38 dB where the note measured 36.0 (tools/test.py:5402-5410, 5385;
  research/tambourine.md 8.4).

#### jingle-bell (GM2 83)
Ten bells, each one ball in a gap and three ringing modes, thrown by the tambourine's rattler code.
- [code] (medium) Three modes a bell (2500, 5300, 8300 Hz, src/shaker.cc:243-245) where the note's table and the
  code's own comment list five (2.5, 5.3, 6.5, 8.3, 9.8 kHz; research/shakers.md 6.2, src/shaker.cc:233-234).
- [code] (medium) One stroke a key: no continuous shaking for a held key (the maracas, the cabasa and the
  tambourine have one), no note-off. Not in the kit's calibration (key 83 has no row).
- [note] (low) The least varied of the five: two strokes correlate 0.44 (research/shakers.md 7, table), and the
  test's limit was set at 0.6 where the plan asked 0.5 (tools/test.py:5384; shakers.md 6.3). No verdict recorded.

#### triangle (drum keys 80 mute, 81 open)
A steel rod of 0.57 m and 10 mm as a free-free bar: two families of bending modes (in the plane, and across it 4 to 12 % higher) plus three longitudinal modes on the modal engine, struck by a steel beater (Hertz contact), the hand as an extra damping on every mode.
- [note] (high) The ring times are a design, not a measurement: "no recording of a real triangle with its full ring. The [SoundFont] sample is cut at about 1.7 s, so the long T60s are a design." The model's 3.4 s at 1.2 kHz stands against 2.6 s measured on the cut sample. `research/triangle_cowbell.md` section 6 and section 5; `src/metalperc.cc:96-99`.
- [code] (medium) The second family (across the plane) is not computed from the bent rod: it is the first family's roots times 1.04 to 1.12, each mode then moved by a random +-1.5 % drawn once (`src/metalperc.cc:78-81`). The note says so: "The kink coupling is folded into the second family's offset, not computed" (`research/triangle_cowbell.md` section 6). The non-linear coupling at the kinks (Legge, cited in section 1.2) is absent.
- [code] (medium) One beater stroke is given to the two families as two separate full contacts, each with the whole 20 g beater at the whole speed (`src/metalperc.cc:193-194`; the factor `fam == 0 ? 1.0 : 1.0` is a dead choice). The 25 degree slant is only in the excitation shapes (`metalperc.cc:144-150`). [inferred] The two polarisations therefore do not share one contact force, and the energy taken from the beater is counted twice.
- [code] (medium) No way to stop an open ring except a muted stroke: `noteOff` does nothing (`src/metalperc.cc:332`), key 80 or the hold pedal clasps, any other key lets go (`metalperc.cc:300-303`). A player's damping at a rest, the half-open hand and the roll in a corner are not there; an open stroke always rings its full 3 s or so.
- [note] (low) One size only (8 inch); the suspension string and the slow swinging are not modelled. `research/triangle_cowbell.md` section 6.
- [code] (low) Stereo is drawn: each mode goes to the side channel at half its radiation with a random sign (`src/metalperc.cc:103`), not from a radiation pattern.
- [code] (low) The test checks only a T60 between 1.5 and 6 s, the mute, the choke and a velocity range of 24 to 38 dB; no partial of the triangle is checked against the recorded ones (`tools/test.py:3185-3193`, `3224-3226`).
- [note] Nothing recorded as heard by the owner for the triangle itself; `Charrasca.md` section 7 says "The triangle itself is as it was".

#### cowbell (drum key 56; the player's keys 88 to 119 on the drum channel)
One modal set: 14 partials with levels and decays measured on a SoundFont's cowbell sample (472 Hz), four more high wall modes by design, struck by a stick's shaft or tip; a finger's damping; the held bell's turning as a crossover with a level law on the upper band. The four tones and the turning are approved by the owner and are not listed as faults.
- [code] (high) The bell's modes are a table copied from one recorded sample, not computed from a sheet-iron box: ratios, levels in dB and T60s at `src/metalperc.cc:40-43`. The note found no measured mode table for a cowbell in the literature (`research/triangle_cowbell.md` section 2.2).
- [code] (medium) A fitted correction sits on that table: the walls' modes are raised 12 dB ("what the stick's ~0.1 ms contact gives them less than the recording's harder or sharper stroke, fitted"), `src/metalperc.cc:125-127`.
- [code] (medium) The crown's "ping" rests on four invented modes at 8.9, 10.3, 11.8 and 13.6 times the note: "a design, no recording of a crown stroke" (`src/metalperc.cc:44-50`). The mute's decay times (0.1 s and 0.25 s) are also chosen values (`metalperc.cc:209`).
- [code] (medium) The turning is a filter where a radiation model would be: a second-order crossover at 1.1 kHz, the upper band scaled by -12 dB x (1 - cos angle), and 0.3 x sin(angle) of it sent to the side (`src/metalperc.cc:249-263`). It is the approved sound; it is listed because it is a shortcut by the brief's definition.
- [note] (medium) One bell of one size (472 Hz) for every style; the timbalero's two bells are not built. `research/triangle_cowbell.md` section 7 "Not done", section 6.
- [note] (medium) The player (`src/cowbellplan.cc`) assumes 4/4 from the song's start (`cowbellplan.cc:103-108`), reads no swing beyond triplets, has no sections, and takes "a Latin band" only from 16 or more notes on keys 60 to 66, 73 to 75 (`cowbellplan.cc:59, 64`): "a salsa transcription that uses kit sounds gets a mounted bell". `research/triangle_cowbell.md` section 7 "Not done". Checked in the code: still so.
- [code] (low) A stroke chosen by the player is calibrated as key 56 (`src/drumkit.cc:634`): one velocity curve for all 32 strokes, although the crown stroke peaks about 4 dB under the mouth stroke at the same velocity (`research/triangle_cowbell.md` 2.4, the table).
- [inferred] (low) "A larger excitation shape is also a lighter bell under the stick, which then takes less energy. Raising the crown's wall shapes made it 11 dB quieter" (`research/triangle_cowbell.md` 2.4): the stroke's level depends on the shapes in a way the builders had to work round by keeping the shapes near 1 (`src/metalperc.cc:159-161`).

#### agogo as drum keys 67 and 68
Not a model of this slice: the pitched `agogo` (GM 114, `src/modalinst.cc:398-409`, `1520-1528`) played at key 90 (high, 1480 Hz) and 83 (low, 988 Hz) (`src/drumkit.cc:132`).
- [code] (medium) Its partials and decays are again one SoundFont pair's, measured (`src/modalinst.cc:398-409`), and its amplitudes "fitted on the model's own stroke".
- [code] (low) The drum calibration leaves its gain at 0 because it is also a GM program (`src/drumkit.cc:448`); key 90 lies above the last key (84) of its per-key level table (`src/gmkeys_data.h:128`, 49 keys from 36). What the table does above its end was not checked.

#### charrasca (the file player's keys 120 to 123 on the drum channel; `-inst` keys 73 to 76)
A fork of three wires, each a mass on a spring climbing and dropping over notches 1.5 mm apart, driving 52 resonances whose pitch, decay and gain were measured on the owner's two recordings. The owner has heard it and said "I like tuned"; the sound and its use for the triangle are approved.
- [note] (high) "No tests for the charrasca, its cycle or its tuning"; "the charrasca has no tests of its own (the scrapers' tests do not reach it)". `Charrasca.md` State and section 7. Checked: `tools/test.py` has no line with "charrasca".
- [note] (medium) The start of each stroke is a fitted patch: "The blow's strength is fitted: the landing speed it implies is far beyond a bare wire's and stands in for the fork and the hand behind it" (`Charrasca.md` section 4). In the code the landing speed is `land` (18 to 24) x force x (0.12 + 0.3 sqrt(press)) (`src/scrapers.cc:61-66`, `251`).
- [note] (medium) Left misfits against the recordings: the band 2 to 2.8 kHz is 2.7 dB low and over 14 kHz 1.3 dB low; the down stroke's 90 % time is 55 ms against 45 recorded. `Charrasca.md` section 4.
- [code] (medium) The body is a table of the one recorded instrument (`src/charrasca_modes.inc`); the tube's geometry, its notches' spacing and depth and the three wires are marked [design] in the note. Another size is the same table scaled (`src/scrapers.cc:117-120`).
- [note] (medium) Not yet heard: "9/5 and the sixth in the minor keys that use them by default; a real minor piece; the minor seventh, the fourth, 17/12 and the ninth in the other major keys that use them". Open: a sad major piece. `Charrasca.md` section 7.
- [code] (low) It has no row in the drum calibration (`src/drumcal_data.h` holds keys 35 to 81 only) and none in `src/levels_data.h`: its level is `PJ_CHARRASCA_OUT` 0.0021 alone (`src/scrapers.cc:401`), "about 7 to 8 dB under the guiro of the same piece (estimated from the drums with and without it)" (`research/scrapers_friction.md` section 6).
- [code] (low) The tuning acts only under `-play`; `-inst charrasca` alone is always as recorded (`Charrasca.md` section 6).

#### guiro (drum keys 73 short, 74 long)
A 2 g stick tip on the hand's spring dragged over tapering notches (5 mm to 3 mm apart, 0.8 mm deep) with a stiff contact; the contact force drives six fixed resonances for the gourd, four notch rings and a click band. The +3 dB and the lift of soft scrapes are the owner's and are not listed.
- [code] (high) The loudness hardly follows velocity above about 48, and the measured curve is not monotonic. The stored own levels (dB, K-weighted loudest 400 ms) at velocities 48, 64, 80, 96, 112, 127: short -0.1, -1.5, -0.7, 0.5, 4.6, 2.9; long 2.6, 1.1, 0.7, 2.1, 15.5, 6.5 (`src/drumcal_data.h:51-52`). Below that it is steep: -44.2, -32.6, -16.1, -9.2 at 4, 8, 16, 32 (short).
- [inferred] (medium) The kit's calibration is ill-conditioned on that curve. It takes the running maximum of the own levels (`src/drumkit.cc:411-420`), so the single 15.5 dB at velocity 112 becomes the long guiro's top; the gain is then set by the short key (-3.6 - 4.6 = -8.2 dB, `drumkit.cc:446-451`), and file velocities 64 to 127 of the short stroke all land between stroke velocities of about 85 and 112. `research/gm_kits.md` shows the result: short guiro -6.6 dB at velocity 127, long guiro +2.9 at 40 (Standard kit). [inferred] A stroke's level also depends on where it falls in the model's own cycle of four (direction alternates, two strokes low on the notches then two high: `src/scrapers.cc:190-192`) and on whether the stick lands from the air (velocity over 50, `scrapers.cc:565`), so one measured stroke per velocity is not representative. Whether `gm_kits.md` was made again after the owner's +3 dB was not checked.
- [code] (medium) The gourd is drawn, not modelled: six fixed resonances (330, 1150, 1850, 2600, 3700, 5200 Hz with chosen Q and gain, `src/scrapers.cc:109`), notch rings from 900 to 2400 Hz with a random 6 % scatter (`scrapers.cc:128-136`), a click band at 6 kHz, Q 2 (`scrapers.cc:114`). The note's sources for these are [memory] and [calc]; "fitting to recordings" is under "Not done" (`research/scrapers_friction.md` section 7).
- [inferred] (medium) A step is fed to the body at each stroke's end. The force into the resonators is `F - (gOn_ ? gPress_ : 0)` (`src/scrapers.cc:345`): the hand's steady press is subtracted only while the stroke runs. When the stroke ends the subtraction stops at once while the contact force is still there (a joined stroke: the stick stays resting on the notches with its press; a separate one: the stick lifts over some samples). The press is up to about 4 N at velocity 127 (`scrapers.cc:566`). Expected: a thump in the 330 Hz cavity resonance at the end of every stroke, largest on hard strokes. Not confirmed by measurement.
- [code] (medium) The key's length is not followed: the long stroke is 0.15 m in 0.24 x (1.8 - 1.2 v) s and the short one 0.063 m in 0.099 x (1.8 - 1.2 v) s whatever the note's length; note-off does nothing (`src/scrapers.cc:559-563`, `scrapers.h:143`). A stroke is clipped to 0.18 m (`scrapers.cc:191`).
- [note] (low) Not done: "the guiro's notch shape per instrument (gourd against fibreglass); the guira (metal)". `research/scrapers_friction.md` section 7.
- [code] (low) Disagreements: the note's plan says notches 4 mm apart and 1 mm deep (section 5.2), the code has a taper of 5 to 3 mm and 0.8 mm; `kNotch = 0.004` is defined and never used (`src/scrapers.cc:19`); the test still divides by 0.004 (`tools/test.py:5269`) and passes because the stroke's middle lies where the spacing is 4 mm.
- [code] (low) The velocity test for the scrapers was widened to 18 to 40 dB (`tools/test.py:5331`) where the other percussion uses 24 to 38; the note gives the guiro 25 and 24 dB.

#### vibraslap (drum key 58)
The wire and box as one damped oscillator (22 Hz, 1.4 s), six loose pins as free masses bouncing between the box's walls (restitution 0.45), each impact an impulse into three box resonances and three pin resonances.
- [code] (medium) Everything but the bouncing is chosen, not measured: 22 Hz and 1.4 s (`src/scrapers.cc:467`), six pins (`src/scrapers.h:128`), box at 650, 1350, 2300 Hz and pins at 3800, 5100, 6900 Hz (`scrapers.cc:149, 154`). The note marks the model [design] and lists no measurement of a vibraslap (`research/scrapers_friction.md` section 3; section 7 "fitting to recordings" not done).
- [code] (low) Every impact drives all three pin resonances in common: the six pins do not ring each at its own pitch (`src/scrapers.cc:478-489`).
- [code] (low) Its level is held 6 dB under the common loudness because "its rattle is all peaks" (`src/levels_data.h:114`); "random playing peaks at 1.7" (`research/scrapers_friction.md` section 7).
- [note] (low) Use in the owner's files: 5 notes. Nothing recorded as heard.

#### pea-whistle (drum keys 71 short, 72 long)
A resonance at 3.2 kHz driven by a negative-damping term that saturates, the pea as a sine that modulates the frequency by 2.5 % and the drive by 25 % at a rate that wanders with the breath.
- [code] (high) It is an oscillator recipe, not the jet and cavity the note planned. The note: "a cavity resonance (3.2 kHz, Q 25) driven through a jet delay, the jet's deflection saturating (tanh): the flute's edge-tone loop in miniature" (`research/scrapers_friction.md` section 4). The code has no jet delay and no tanh: `drive = kappa w (b am - min(p^2 / A0^2, 4))` as a damping term, plus noise so that it starts (`src/scrapers.cc:509-515`). The pitch is the constant 3200 (`scrapers.cc:509`); it does not rise with the breath as a blown cavity's would.
- [code] (medium) The pea is drawn: `fm = 1 + 0.025 sin`, `am = 1 + 0.25 sin`, its rate a random walk toward 22 + 18 x breath (`src/scrapers.cc:500-502`). The second harmonic is added by hand as `0.3 p^2 / A0` (`scrapers.cc:520`).
- [code] (medium) Fixed lengths: 0.11 s and 0.45 s whatever the key's length (`src/scrapers.cc:593`); note-off does nothing. A long whistle held for a bar in a samba file sounds 0.45 s. The note's plan said 0.12 and 0.5 s (section 5.5).
- [code] (medium) A guard against blow-up sits in the loop: the pressure is zeroed when it is not finite or over 50 (`src/scrapers.cc:517`), over a second reset for the whole model (`scrapers.cc:533`).
- [note] (medium) GM's 71 and 72 are as likely the samba apito; "the samba apito's three tones" is under "Not done" (`research/scrapers_friction.md` sections 4 and 7). The instrument is a referee's whistle in every piece.
- [code] (low) By the calibration it is among the loudest things on the drum channel: the long whistle's target at velocity 127 is +7.7 dB against the piano (`src/drumcal_data.h:50`). That is the SoundFonts' average, followed as designed; listed only so that it is known.

#### hand-clap (drum key 39 in the Standard and Jazz kits)
Three people, each a pair of hands as a mass closing on a pocket of air: the pocket's pressure, the flow out through the rim and the gaps, a stiffening lossy contact, the jet's hiss and two resonances of the hands. Built on the owner's words of 2026-11-29, who chose among renders ("bass-0.05.wav was best, but there is much we will do later").
- [note] (high) The owner's last recorded word is that it is unfinished ("there is much we will do later"), and the note records no listening after the last changes (the hands' ring, `PJ_CLAP_PITCH` 1.3: "the ear decides"). `research/clap_claves_surdo.md` 7.2.
- [code] (medium) A clap cannot know it is the first of a pair, and the pair rule is a hard threshold: a clap within 0.4 s of the last is "closed", otherwise "angled" (`src/clap.cc:64-65`). [inferred] In a steady run faster than 0.4 s (eighths over 75 a minute, quarters over 150) every clap after the first is the closed one, with its larger pocket and lower pitch. Keys 38 and 40 exist to ask for either outright (`clap.cc:329`), but nothing sends them: `drumFor` only ever returns key 39 (`src/drumkit.cc:75`). The note: "for a file player that looks ahead"; none does.
- [code] (medium) "ClapModel::clap(speed, angle, tight) takes the feel from a player that knows the piece; none sets it yet" (`research/clap_claves_surdo.md` 7.2). Checked: tightness is from velocity alone, (velocity - 40) / 70 (`src/clap.cc:328-329`).
- [code] (medium) Several limits hold the air model in: the opening capped at 80 cm2, the pocket floored at 0.3 of its rest volume, the pressure clamped to -0.6 and +2 atmospheres, the flow clamped at the speed of sound, the hands kept from bouncing by `v *= 1 - dt 3000`, a constant 8 N holding them shut (`src/clap.cc:178-199`). Each clap is cut at 0.16 s with a 10 ms fade (`clap.cc:228-237`).
- [code] (medium) One clap at a time per person: a new clap rewrites each person's hands while the last may still sound (within its 0.16 s); only the pocket's ring is kept (`src/clap.cc:79-93`). A clap under 150 ms after another is weakened to as little as 0.35 of its speed (`clap.cc:68-69`), so fast runs are softer than their velocities say, and the kit's calibration (single strokes) does not see that.
- [inferred] (medium) The level scatters from clap to clap by design (every clap draws its angle, pocket and leak anew), and the own curve has a flat step: -19.5, -18.0, -13.6 dB at velocities 48, 64, 80 (`src/drumcal_data.h:17`). `research/gm_kits.md` shows -1.6 dB at velocity 64 and +1.4 at 127 against the fonts; a one-stroke measurement of a scattering source is the likely cause.
- [note] (medium) Sizes and counts the research doubted: three clappers where "the sources point to five, doubled"; pockets now 1.3 times above the measured hand shapes' 0.5 to 1.6 kHz (the owner asked for more highs, so this is his choice); whether the group should be centred on the note instead of starting on it is "an open point for the ear". `research/pop_drums.md` C.5 and the table near line 1027; `research/clap_claves_surdo.md` 7.2.
- [note] (medium) No machine clap: "a file that asks for the analog or electronic kit wants the machine clap. This set plays a real group" (`research/pop_drums.md` C.5 item 10). The Brush kit has no clap at all (its 39 is the brush slap, `src/drumkit.cc:75`).
- [code] (low) The seed is ignored (`src/clap.h:114`); the three people are always the same (seed 9001, `clap.h:53`).
- [code] (low) Disagreement: `MANUAL.md:3770-3773` still describes the earlier group ("four people at once spread over 20 ms, every stroke drawn afresh"), which is now only `PJ_CLAP_HANDS=0`.
- [code] (low) The test accepts a spectral centre anywhere from 1200 to 4500 Hz and a correlation under 0.7 (`tools/test.py:5508`).

#### claves (drum key 75)
Two free-free bars of four bending modes each (the held one at 2450 Hz, the striker 6 % lower) on the modal engine, struck wood on wood.
- [note] (medium) "the claves' cupped-hand resonance is a fixed radiation gain" (`research/clap_claves_surdo.md` 7.1 "Not done"). Checked: the held bar's first mode is radiated twice as strongly, and the striker 2.5 times, by constants (`src/woodperc.cc:86`). The decays are chosen per bar and mode (0.30, 0.09 / m; 0.12, 0.04 / m s; `woodperc.cc:84`).
- [code] (low) One pair at one pitch (`PJ_CLAVES_HZ` 2450); the recorded GM claves are at 2156 Hz and the measured pair at 2540 to 2570 Hz (`research/clap_claves_surdo.md` section 2). Both bars are struck as two separate contacts with 80 g behind each (`src/woodperc.cc:112-122`).
- [note] Nothing else found; no listening by the owner is recorded.

#### wood-blocks (drum keys 76 high, 77 low)
Two modal sets of seven partials each whose ratios, levels and decays were measured on a SoundFont's two samples (746 and 502 Hz), struck by a stick's tip at a slightly different place each time.
- [code] (high) The blocks are tables of recorded samples, not a lip over a cavity: `kBlockData` (`src/woodperc.cc:35-41`). The strike-place shapes that vary the partials are written by hand as cosines and sines with chosen offsets and weights (1.6, 1.4, 1.3; `woodperc.cc:132-140`), not computed from a plate.
- [inferred] (medium) They need more gain than the kit can give in the room. Their own level at velocity 127 is -5.7 dB (high) and -9.8 dB (low) against targets of -1.8 and +0.1 (`src/drumcal_data.h:54-55`), so the instrument's kit gain is 9.9 dB; only 6 dB of it reaches the room, the other 3.9 dB moves the direct sound alone (`src/drumkit.cc:491-492`). This fits `research/gm_kits.md`, where both blocks are 0.4 to 1.1 dB low at every velocity. With the gain set by the low block, the high block is never struck harder than about velocity 87.
- [code] (low) Disagreements: the comment says "77 (and below 76): the low block" but the code plays the low block for key 77 only (`src/woodperc.cc:186-187`); `tuned_` and the `detune` argument are never anything but 0 (`woodperc.cc:65`, `104`, `woodperc.h:53`), a dead knob; the note's model has five modes and T60 0.35 s, the code seven and 0.55 / 0.65 s.
- [note] (low) "no recording fitted beyond [one SoundFont's] samples" (`research/clap_claves_surdo.md` 7.1).

#### bell-tree (drum key 84, General MIDI 2)
Sixteen bells of three modes each (1, 1.62, 2.43 times), from 11 kHz down to 4 kHz evenly in log, each struck in turn by a light beater as it slides down.
- [code] (medium) All of it is a design: the pitches, the ratios, the levels (1, 0.6, 0.35), the decays (1.4 to 2.5 s) and a 1 % random detune (`src/belltree.cc:20-37`). The only reference was a 0.4 s sample (`research/clap_claves_surdo.md` section 5). The five highest bells lose their third mode to the 19.5 kHz cut (`belltree.cc:32`; by the figures, bells with a fundamental over 8.0 kHz).
- [code] (medium) One sweep at a time, downward only, of a length set by velocity alone (0.5 s soft to 0.25 s hard, `src/belltree.cc:93`); a new key while a sweep runs starts again at the top and the bells not yet reached are never struck (`belltree.cc:46-50`). Note-off does nothing. "the bell tree sweeps only downward" is in the note's "Not done".
- [code] (low) Disagreement: the note's model says fundamentals 3.2 to 9 kHz and "steel on brass"; the code has 4 to 11 kHz and "brass on brass" (`research/clap_claves_surdo.md` section 5; `src/belltree.cc:20, 54`). `MANUAL.md:3782` agrees with the code.
- [code] (low) No drum calibration row (key 84 is outside the table), the seed is ignored (`src/belltree.h:53`). Use in the owner's files: none.

#### perc-extras (keys 20 to 34 of `-inst`; the drum channel's GS/GM2 keys 26 to 34, XG's 15 to 24, 30, 32, and 85)
Thirteen small sounds in one instrument, up to eight sounding at once. Sticks, whip, finger snap, castanets and the metronome's click and bell are small banks of resonators under a half-sine force pulse; High Q, the clicks and the two scratches are plain synthesis.
- [code] (high) The "physical" ones are lighter than the rest of the kit's models: the force is a drawn half-sine whose length is set by a rule (`src/percextras.cc:92-95`), not a contact against the modes; there is no mass, so nothing can ride or bounce. Only the sticks' mode frequencies are computed (a beam's); the whip's, the snap's and the castanets' frequencies and decays are written in (`percextras.cc:116-152`). The note: "nothing is fitted to recordings; the snap, castanets and whip are by the physics and the ear's rough sense"; of the one castanets paper, "Only the title and DOI were seen; the numbers used here are not from it" (`research/gm2_extras.md` section 7 and section 8).
- [code] (medium) A per-sound gain table makes all thirteen "equal in LAFmax (within 0.1 dB at velocity 100)": factors from 0.1964 to 7.484 (`src/percextras.cc:44-47`). A metronome tick is thus as loud as a whip. On top, the whole instrument is trimmed "12 dB under the common level, by hand" (`src/levels_data.h:154`), and none of its keys has a drum calibration row.
- [code] (medium) Castanets (GM2 85, XG 30) are one click: one air resonance near 3 kHz and four shell modes (`src/percextras.cc:144-152`). No pair of two pitches, no roll.
- [code] (low) The eighth-oldest sound is erased outright when a ninth starts (`src/percextras.cc:196`), with no fade; the metronome bell rings 0.6 s, so a fast run could cut it.
- [code] (low) The square click is 1.5 cycles of a square wave (`src/percextras.cc:217`): the odd half cycle leaves a net DC in the click. It is a GS effect sound and short; listed against the "DC to zero" rule for completeness.
- [code] (low) Mono: no side signal; the seed is ignored (`src/percextras.h:78`). The note's section 4 says speed goes as velocity^1.25, the code and section 7 say 1.6.
- [code] (low) The test checks that each key is not silent, four stick modes and a range of 24 to 38 dB on two keys (`tools/test.py:3524-3542`).

#### Across the family

- [inferred] (high that the arithmetic is right, medium that it matters) **The SoundFont calibration
  takes the hard strokes away from many keys.** Each drum key is brought to four SoundFonts' average
  level at four velocities (`src/drumcal_data.h`, `tools/gmcompare.py kits --emit`). An instrument has one
  gain, the one its neediest key needs at velocity 127 over all three kits, and every other key reaches
  its level by a weaker stroke (`src/drumkit.cc:399-405`, `:443-466`; a per-key gain is refused because one
  voice rings all keys, `src/ensemble.cc:400-401`). [run] `PJ_DRUMCALDBG=1 pajupilli -inst brush-snare
  -note 38` and `... -inst hi-hat -note 42` printed the gains: brush-snare +10.1 dB (set by the held
  swirl), stick-snare +2.7 (by the cross-stick), hi-hat +7.1 (by the foot's key on the Brush kit),
  crash-cymbal +9.6 and crash-cymbal-2 +9.4 (by their brushed strokes), china +5.9, tom-16-low +4.2.
  Repeating the map's arithmetic on the table in scripts (three readers, the same results; not dumped
  from the binary) gives the stroke velocity played for a file's velocity 127: Brush kit snare tap 33
  (and 4 at file velocity 96), Brush kit open hi-hat 26, short guiro 47, mute high conga 51, Standard
  open hi-hat 53, Jazz kit cross-stick 54, ride bell 67, high timbale 74, high agogo 76, hi wood block
  83, Standard snare 84, ride and 16" crash 91, closed hi-hat 98. Expected: what a model does only when
  struck hard is not reached from a file: the hi-hat's shoulder accent (own velocity 100 up,
  `src/hihatinst.cc:71`), the ride's shoulder (112 up, `src/cymbal.h:209-210`), the crash's burst (tested
  at 110, `tools/test.py:3363-3371`), the snares' long rattle and glide. The loudness as heard is not in
  question; this is about which part of each model a file can reach.
- [run] (medium-high) **The calibration table is older than the drums it describes.** `git log -1 --
  src/drumcal_data.h` gives 2026-11-21 04:53 as its only commit, and `research/gm_kits.md` the same day;
  the working tree has no uncommitted change in `src`. Since then `src/kick.cc` has 3 commits,
  `snare.cc` 3, `snareinst.cc` 10, `tom.cc` 3, `handdrum.cc` 5, `shaker.cc` 6, `scrapers.cc` 4, `clap.cc` 4,
  `metalperc.cc` 3, `drumkit.cc` 8 (`git log --since=2026-11-21T23:59`), among them the five kicks, the kit
  tuning with the towel (2026-11-28), the cowbell's four tones and the tambourine's gestures. The table's
  "own" curves were measured on the drums of 2026-11-21, and with whatever kick and kit tuning the
  measuring file was given. Whether each key still lands on its target is not checked here (the
  measuring process will show it); nothing in `tools/test.py` checks it (no match for `drumcal`,
  `gm_kits` or `kits`). `TODO.md` carries "Measure the kick's and the brass's levels again".
- [inferred] (high) **The calibration assumes one level per velocity, and many of these players give
  none by design.** The table holds one measured stroke per velocity. The hand drums draw every stroke's
  place, openness and rebound at random; the maracas, cabasa, tambourine and guiro switch the kind of
  stroke by velocity or by a cycle; the hi-hat's foot and the cymbals place every stroke anew; the
  brushed snare's row was measured through the drummer's own unasked sweep. Rows that fall as velocity
  rises (`src/drumcal_data.h`, own levels at velocities 4, 8, 16, 32, 48, 64, 80, 96, 112, 127): long
  guiro 15.5 dB at 112 and 6.5 at 127; open high conga 6.1 at 96 and 0.8 at 112; ride 1 -4.5 at 96 and
  -7.1 at 112; low bongo 8.3 at 112 and 6.0 at 127; tambourine -20.7 at 16 and -29.1 at 32; Brush kit
  snare -17.8 at 4 and -25.1 at 8. The map hides it with a running maximum ("never falling as u
  rises", `src/drumkit.cc:410-420`), so one loud draw sets the map for every velocity above it, and the
  long guiro's need (-15.5 dB) meets the clamp at 15 dB (`:446`). The keys that still miss the fonts by 2
  to 7 dB in `research/gm_kits.md` are these: mute conga, bongos, maracas, tambourine, guiro, clap.
  Further, several players' own rules (the conga's slap at "velocity >= 105", the maracas' and cabasa's
  four ways) read the velocity after this remap (`src/midifile.cc:7503`), so their borders move with
  the table.
- [note] (medium) **Soft strokes have a floor on several keys.** After calibration `research/gm_kits.md`
  still shows at velocity 40: pedal hi-hat +7.1 dB (Standard), +7.3 (Jazz); Brush kit snare +15.8, open
  hi-hat +10.2, slap +7.5, second snare +7.6; Jazz kit cross-stick +6.2, snare +7.0, second snare +6.4. In
  the table the pedal hi-hat's own level spans 12.4 dB from velocity 4 to 127 (`src/drumcal_data.h:22`),
  the Brush kit's swirl 10.8 dB (`:112`), and the mute conga is nearly flat under velocity 16 (`:40`). **[2026-12-04: the
  pedal hi-hat's floor lowered in the model (`PJ_HH_SOFTFOOT`: velocity 40 17-19 dB under 127, -52 to -57 dB re full scale
  at its softest); its table rows not yet measured again, so `research/gm_kits.md`'s +7.1 / +7.3 stand until they are]**
- [code] (medium) **Levels are corrected in three or four layers, and the owner's ear has overruled the
  fonts each time it was asked.** (1) Level trims that bring each model to a common loudness
  (`src/levels_data.h`): splash +31.8 dB, crashes +27.3 and +24.3, china +26.0, hi-hat +20.0, rides +11.2
  and +16.3, brush-snare +12.0, guiro +9.4, against kicks -1.7 to -5.4 and pea-whistle -10.7; the models'
  own output scales lie up to 40 dB apart and are not one physical pressure scale. (2) The SoundFont
  gain and velocity map above (keys 35 to 81 only: keys 82 to 87, the keys under 35, the charrasca, the
  caxixi and the darbuka rest on trims or hand-set gains). (3) By-ear offsets on top: cymbals +6 dB
  (`PJ_RIDE_DB`, `PJ_CRASH_DB`, `src/ensemble.cc:107-109`: "cymbal is much too silent, perhaps +8 db", then
  6), toms +2 (`PJ_TOM_DB`), guiro +3 and its soft scrapes lifted (`src/drumkit.cc:484-489`, `:635-642`).
  (4) A make-up for the drawn directivity (below). The three offsets of (3) are the owner's and stand.
  [inferred] The other forty-odd keys keep the fonts' balance, and no note records them heard one by
  one against the band.
- [code] (medium) **The room hears each drum without its level trim** (`src/ensemble.cc:140-150`): "a
  crash's reverberation stands 15 dB under the grand's, against its direct sound"; the make-up
  (`PJ_CYM_REVERB`) is 0 by default.
- [code] (medium) **What lies above each head's modes is the contact force through a one-pole
  high-pass with a free gain**, on every membrane drum: the kick's felt thump (`src/kick.cc:327-331`,
  `click` 1 or 2), both snares' wires and tips (`src/snare.cc:331-335`), the stick's click
  (`src/sticksnare.cc:146-153`), the toms (`src/tom.cc:327-337`, times 3.7 for the close microphones),
  the hand drums and the slap's crack (`src/handdrum.cc:213-215`, `:380-384`, times 8). The modes stop at
  1.4 kHz (kick), 4.5 kHz (snare), 0.6 to 4 kHz (toms), 2.2 kHz (conga). Expected: the band in which
  attacks, wires and slaps are told apart is the spectrum of a contact law, set by ear or level, not a
  modelled radiator; nothing in the notes compares that band with a recorded drum.
- [code] (medium) **No shell on any drum.** Kick, snares, toms and surdo are two heads joined by the
  cavity's volume as one spring (`src/membrane.cc:177-190`); the shell has no modes, the air inside no
  length, and there is no hoop except as a table on the snare's rim strokes and the timbale's four
  fixed ring modes.
- [code] (high) **Where the sounds come from differs widely across the family.** Computed from a
  structure: the membranes, the plates, the contacts, the brush's wires, the clap's air, the scrapers'
  notches, the triangle's bar. Tables measured on SoundFont samples: the cowbell, the agogo, the wood
  blocks, the ride's decay fit. Designs with no measurement: the bell tree, the vibraslap, the guiro's
  body, the whistle, most of `perc-extras`, the caxixi, the darbuka's goblet, the timbale's shell ring,
  the triangle's decay times. Fitted to the owner's own recordings: the charrasca and (in part) the
  tambourine only. The method `research/drums.md` set out (separate the drums of chosen tracks, measure
  modes, decay, glide and noise, fit each model; "Status: requirements and research plan only") was not
  carried out for the kick (`research/kick.md` 7), the snares (`research/stick_snare.md` "Not done"), the
  brush (`research/jazz_drums.md` 10), the toms (`research/toms.md` 9.1) or the hand drums
  (`research/hand_drums.md` 3.5).
- [note] (high) **The pop set is a plan.** `PopDrums.md` opens "Nothing in it is built" (since then: the
  studio kick, the gated snare of the big way, the pop verdict and the studio room). Its section 2: "The
  stick kit's toms and cymbals are the jazz drummer's"; no dead or tight way; "The player has no pop
  manners"; the stick snare "is the brushed snare's drum with sticks; needs its own tuning, damping and a
  consistent rim-shot backbeat" (5). Every pop, rock and dance file is played on the jazz kit's drums
  with the studio kick. Rock and hip hop sets and drum machines are later sets (0 item 2, 11).
- [note + code] (medium) **Each drum is alone in its own copy of the room; the kit does not ring as one
  object.** The kick, toms and surdo are pressed by their own room's sound (scaled to 0.3 on each
  because the room model is "not passive at the low end": `src/kick.cc:362-370`, `src/tom.cc:385-387`,
  `src/surdo.cc:84-86`); nothing presses on the snares, cymbals, hi-hat or hand drums; no drum hears
  another, so the snare's wires do not buzz with the kick, the toms or the bass (`research/kick.md` 7,
  `research/stick_snare.md` "Not done"). Brushed and stick snare are two separate drums.
- [note + code] (medium) **How the drums send their highs is drawn, not measured**: strongest along the
  head's or plate's axis, 10 dB weaker in its plane (`PJ_DRUM_UPDOWN` -10, `src/ensemble.cc:102-116`,
  `:241-242`), with a make-up per drum found once in the hall (ride 2.8, crash 3.1, hi-hat 2.1 dB).
  `JazzDrumming.md:136-139`: "No measured drum directivity was found." Stereo width on the small
  percussion is a random sign per mode into the side channel.
- [code] (medium) **Key length and controllers.** Almost no key's length is followed: note-off is empty
  on the kick, toms, hi-hat, hand drums, surdo, triangle, cowbell, guiro, cuica, whistle, clap, claves,
  blocks, bell tree and extras; it matters only for the brush swirl, the stick roll, the cymbal swirl,
  the cabasa, the maracas' loops and the tambourine's roll. No drum answers pitch bend or the mod wheel.
  Channel pressure reaches every drum on the channel at once (`src/midifile.cc:7595-7597`), so a file
  cannot choke one cymbal; the hi-hat's foot controller is not read.
- [run] (medium, for whoever measures) **The pitched-note tool misreads this family.** `pajupilli -inst
  guiro -scale` printed "C#5 554.4 863.0 +766 clarity -1.87 rms 0.0000"; `-inst bongo -scale` printed "C4
  261.6 -2.9 -nan clarity -1.80 rms 0.0000". A bulk pass of tuning, starts or levels by that route will
  report silence, wrong pitches and a not-a-number for unpitched strokes; it measures after the stroke
  has died.
- [code] (low) **Fragility guards.** Each model resets itself silently on a non-finite sample
  (`src/kick.cc:336`, `src/snare.cc:360`, `src/sticksnare.cc:156`, `src/tom.cc:340`, `src/hihat.cc:337`,
  `src/handdrum.cc:385`, `src/scrapers.cc:517`, `:533`). The snare's and the hi-hat's resets run a quarter
  and a fifth of a second of simulation inside the audio call; the tambourine's reset leaves state
  uncleared (see there). Reduced or clamped values that buy stability: the darbuka's head stretch, the
  clap's air limits, the 0.3 room coupling, the stick taken off a tom after 30 ms.
- [code] (low) **Registry borrowings.** Every drum is entered as a plucked string with the piano's design
  record (`Kind::kString, &kPianoDesign`, `src/bassinst.cc:123-215`) so that one voice takes all its
  keys, and each model derives from `Tube`, the bore's class. Behaviour is then chosen by matching names
  (`src/ensemble.cc:113-115`, `:147`; `src/drumkit.cc:430-432`, `:489`). No effect on the sound was found;
  a new drum not named in those places gets none of it.
- [code] (low) **Tests.** No test for the drum map, the kits, `chooseKick`, `planKit`, the gates or the
  calibration. No test at all for `hi-hat` (one comment), `jazz-kick-16`, `jazz-kick-22`, `studio-kick`,
  `caxixi`, `charrasca`; `brush-snare`, `ride-cymbal-2`, `splash-cymbal` and `china-cymbal` have a fuzz
  run only. Many windows are wide (velocity range 18 to 40 dB on the scrapers, 22 to 40 on others).
  `TODO.md` carries "Tests that depend on random draws or on picked seeds".
- [code] (low) **Random generators (the rule).** No inline generator was found in any file of the family
  that may be opened: all draws go through `Rng`. Hand-made seed or index arithmetic that the rule's
  spirit touches: `strlen(name) * 7919u + 13u` as the shakers' seed, which gives cabasa, shaker and caxixi
  (six letters each) the same seed (`src/shaker.cc:992`); `(j * 7 + 1234) % kTex` as a second index into
  the brush's grain table (`src/brush.cc:215`); `4241u + 7919u * s` in the kick's reseed
  (`src/kick.h:123`); the ride plan's fixed `Rng rng(0x51de)`, the same small deviations in every piece
  (`src/rideplan.cc:454`); the clap, bell tree and extras ignore the seed they are given.
- [note] (low) **Papers behind the code.** `MANUAL.md:3440-3441`, `:3792-3794`, `:3770-3773` (the clap),
  `:3474-3476` (the gate's old figures); `src/drumkit.h:1-7`; the status lines of `research/drums.md`,
  `research/cymbal_plan.md`, `research/toms.md` ("nothing is built") and `research/gated_snare.md` ("off
  by default"); `research/shakers.md` 7 (rolls "not done", built since).

#### Not looked at

- `src/cymbal.cc` was not read, by the owner's rule. Everything about the cymbals' code rests on
  `src/cymbal.h`, `src/plate.*`, the notes and the tests; not checked there: the dome's quarter height,
  the brush adapter, the beat lean's default, the per-cymbal bell and loss tables, the choke, guards.
  For honesty: two of my own early searches for unrelated words (`kPop`, `beaterR`) were greps over
  `src/*.cc` and so passed through that file mechanically; no line of it was printed or seen, and the
  later searches excluded it. One reader's recursive grep was stopped by the permission system.
- Nothing was rendered or heard. Runs of the ready binary, five in all: `-inst nosuch` (the names);
  `PJ_DRUMCALDBG=1 ... -inst brush-snare -note 38` and `... -inst hi-hat -note 42` (the gains);
  `-inst guiro -scale`; `-inst bongo -scale`. The velocity maps quoted are scripts repeating
  `DrumCalState` on `src/drumcal_data.h`, not dumps from the binary.
- Which kick and which kit tuning the calibration file was measured with; whether the air-loaded heads
  land on the notes `planKit` asks for (snare heads by the bare membrane's formula); whether
  `research/gm_kits.md` and `src/drumcal_data.h` are from one run.
- How drum-channel controllers (CC 64 to the kick's bury, volume, expression) are routed in
  `src/midifile.cc`; `Room::setGate` in `src/room.cc`; `src/implplan.cc` beyond its knobs.
- `src/rideplan.{h,cc}` beyond `planRide` and the kick's lines (the swing course, grooves, the pocket,
  the bassist's and pianist's parts); `src/tambplan.cc` (searched only); `src/sonplan.cc` and the son
  lanes (approved); `src/iqa.cc` beyond the darbuka's strokes; how the charrasca's cycle is found
  (`src/midifile.cc:3815-3940`); the director's hands (`src/midifile.cc:4425` on).
- `src/modal.h` / `ModalSet` under the triangle, cowbell, claves, blocks and bell tree; `src/brush.cc`
  as used by the cymbals and toms; `src/plate.cc` beyond the bloom.
- `research/jazz_drums.md` section 3 in full, `research/pop_drums.md` and `research/stroke_placement.md`
  (searched and sampled, not read through); the riqq's rows; the agogo beyond its drum keys.

## 14. What was not looked at, and where the material is

- `src/cymbal.cc` was not opened (another session's file). The cymbals are in the survey only as
  measured and as the notes describe them.
- Nothing was heard. No piece of music was played: the players, the director, the band's interplay
  and the rooms were outside this survey.
- Two of every three keys were not played, and one velocity over the compass.
- The readers' own "Not looked at" lists stand at the end of each ".2" part.
- `-scale` output for all 205 instrument names was collected and not read.
- The real-time margins need a rerun on a quiet machine.

The survey's material (test pieces, measurement scripts, one JSON of figures per program, the
suite's log, the ten readings) is in
`/tmp/claude-1000/-home-jyrki-pajupilli/6a20e2f1-4ff6-46fe-b051-108c034ff18e/scratchpad/weak/`.
It is a temporary folder and will not outlive a restart of the machine. `measure.py` renders and
measures, `table.py` prints the tables of this document, `horn.py` reproduces the horn's blow-up,
`assemble.py` built this file.

Related: `GrandPiano.md` (voicing the grand's hammers, read 2026-12-02), `ResonanceBody.md`,
`Player.md`, `Detuning.md`, `Violin.md`, `Viola.md`.
