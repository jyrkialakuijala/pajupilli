# Where the drummer plays brushes and where sticks: the director decides (study, 2026-12-01)

Nothing here was built when written. (2026-12-05: built since, section 7: the plan, computed and printed, `src/implplan.{h,cc}`, `PJ_DRUM_HANDS`; no sound is moved by it.) The owner: "director could decide where brushes and where sticks", after pasted notes on how the swap is played.
[M] measured here, [pasted] the owner's pasted notes (not checked elsewhere), [memory], [plan]. No web search was made.

## 1. What exists

| What | Where | Says |
|---|---|---|
| The kit families | `src/drumkit.h:28` `kitFor` | programs 40-47 Brush, 32-39 Jazz, else Standard |
| The kit of a note | `src/midifile.cc:838` `kitOf(program)` | Brush by the program (or `PJ_KIT=brush`); else Jazz if the file has a piano and an upright bass (`jazzBand`, line 784; off if the pop verdict says so); else Standard. A Jazz program (32) alone counts for nothing |
| The snare | `src/drumkit.cc:62-77` | Standard: `stick-snare`. Jazz and Brush: `brush-snare`, always |
| Toms, cymbals | `src/drumkit.cc:124-150` | Brush kit only: key + 24 on the same instrument |
| The hi-hat | `src/drumkit.cc:80` | a stick, also in the Brush kit (`PJ_HAT_KITBRUSH` 1: the brush; 15-25 dB under the stick as the model stands) |
| Velocity | `drumVelocity(key, kit, v)`, `drumkit.cc:631` | a calibration map per kit and key, so a kit change also changes a note's level map |
| The text of a file | not read | "GenMidiBRUSH SET" in a name counts for nothing (`TODO.md`). [M] 25 of 158 files' text says "brush"; 2 of them have no Brush program first |
| The hands | `src/snareinst.cc` | file strokes are the right hand's; the left sweeps. `handKept` (ride or hat, `songclock.h:54`, `midifile.cc:3967`), `rideKept`, `rideBrushed`, `lifted_` (`PJ_SNARE_UNDER_RIDE` 0) |
| The right hand away | `kKeyRightHandAway`, `drumkit.h:78`, `midifile.cc:1171` | a swirl on a cymbal: the only place a hand is planned away |

**A mid-piece kit change today.** The kit is asked per note, so it takes effect at the next note. Parts are per instrument
(`partOf`, `midifile.cc:4348`), so a ringing cymbal goes on: a brushed ride is the same `ride-cymbal`. In a jazz group a change between Brush and
Standard or Jazz moves only cymbals and toms: the snare stays the brushed one. In another band it moves the snare to another instrument
(`stick-snare`), whose ringing is its own; the first rings out.

**A defect found on the way.** `rideBrushed` is set from the *last* drum program of the file (`midifile.cc:3971`), for the whole piece. A file
that starts Brush and goes to sticks has it false throughout (fine for the sticks, wrong for the start); one that ends Brush, like Easy does it
(Brush, sticks at bar 49, Brush at 121), has it true throughout, and its stick chorus sweeps under the ride. It must become per beat. Read in the source, not rendered.

**The stick snare is another drum only in the code.** `StickSnare` wraps the same `Snare` (heads, air, wires, microphones: `src/sticksnare.h`),
tuned by the same kit plan. [M] one stroke each, program 0 against 40 in an empty band: centroid 370-400 Hz with the stick, 850-970 with the
brush; the stick rises 23 dB from velocity 30 to 115. The brush's level did not rise with velocity in the same test: 350 ms of a brush stroke
with the sweep it starts, one render each and no check on normalisation, so **levels across the two are not established**. Tone differs as it should.
The stick's trim is -1.0 dB, the brush's +12 (`levels_data.h`).

## 2. What the director can know before it starts

| Wanted | State |
|---|---|
| Band size, parts, instruments, upright bass, horns | computed (`KickSetup`, `midifile.cc:1425`) |
| Tempo, meter, jazz, pop, ballad verdicts | computed |
| Melody's activity by the beat | computed (`melodyActivity`) |
| Phrases' level, bass per bar, runs, kinds (grounded, pocket, shout) | computed by eight bars (`GroovePhrase`, `planGrooves`, `midifile.cc:1792`) |
| Singer's phrases, bass solo, phrase ends | computed (`tapCues`, `midifile.cc:888`) |
| The ending, the last bars | computed (`brushEnd`) |
| The file's strokes, its held swirls, its kit programs | in the file; held swirls known (`snareStrokes`) |
| Ride and hat kept | computed by the beat |
| Who is the soloist (per stretch) | partial: the line above the band, not by stretch |
| **Where the choruses and sections are** | **missing.** "A chorus top every 32 bars" is assumed from the song's start (`Director.md` A); finding the form is a plan (`Director.md` C, I) with nothing in `src` |
| The soloist's dynamics against the head's | a stretch's mean velocity is easy; no plan uses it |

[M] a rough chorus finder (half-bar pitch classes against themselves at lags of 8-64 bars, first lag within 15 % of the best, 152 files of 48 bars or
more): 32 bars in 73, 16 in 17, 36 and 40 in 11 each, none in 8. So a period is there in most, but the rough finder would be wrong for a good part of
them (it gives 16 or 24 for tunes of 32), and the **start** of the form (after an intro) is not found.

## 3. Evidence: 158 bushgrafts files with drums

Read-only parsing, scripts in the scratchpad `bsd/` (`run3.py`). **The thresholds below were set while looking at the same files. They are not a held-out test.**

**The file's own changes.** 20 files, 26 program changes; 19 in 17 files are between Brush and another family with more than 50 strokes to
come. They are 13 songs (Blue Bossa, Good Bait and It Could Happen come in several versions). 16 go brush to stick, 3 stick to brush. Around them:

| | median ride strokes a bar | median snare strokes a bar | snare, 10-90 % |
|---|---|---|---|
| brush side | 0 | 8.2 | 0-12 |
| stick side | 5 | 1 | 0-2 |

So a brush section is where the snare itself keeps the time and the ride hardly plays; a stick section is ride and a few comping strokes. The band's
level does not say it: its mean velocity, four bars before against four after, goes up in some and down in others (Blackbird 78 to 70, Lullaby 46 to 70). A crash stands within two or three beats at
10 of the 26.

**The rule tried.** Bar by bar, over a window of four bars (one back to two ahead): stick if the ride has 2.5 strokes a bar or more; brush if the snare has 2.5 or more and
the ride under 2; else as before. Stretches under 8 bars joined to their neighbours.

| | |
|---|---|
| File changes with a border of the rule, in its direction | 14 of 19 within 2.5 bars (11 within 1.5); 10 of 13 songs |
| The five not found | Blackbird (two: 7 bars early, and the return missed), It Might as well be Spring (a Brush program in the ride's last chorus), ItCouldHappenGM (no snare strokes written before it), manteca (4 bars of intro) |
| Borders in the 17 changed files | 15, so 1 beyond the 14 |
| In 106 jazz groups without a change | 7 files with 19 borders; 6 of the 7 select a Brush program throughout |
| In 35 others without a change | 1 file, 2 borders |
| Brush program throughout, never changed (30 files) | stick-like for more than half the bars in 12 |
| "Brush" in the text only, Brush program absent (2 files) | 0 brush-like |

The rule's border falls a bar or two *before* the program change in 12 of the 14 (the ride begins during the setup figure, and the window looks ahead). **The rule reads mostly what the file's
drummer does.** It does not find where a swap *ought* to be in a file whose drummer plays the same all through. For those the only evidence here is
weak: brush to stick comes after the head in most (bars 32-41 in 9 files, after an intro of 1 to 9 bars), and back to brush for the last chorus in 2 (Blackbird at 66, Easy does it at 121). The sample for stick to brush is 3.

**Room for a swap.** At the 19 changes the longest silence of both hands (kick and foot left out) in the two bars before and half a bar after is 0.45 s (median); 0.8 s or more in 5 %.
With the pasted windows (0.8 s, right hand from the last bar's 1, left hand from the new 1), file notes fall in the right hand's window in 79 % of
brush-to-stick and stick-to-brush changes (3.3 notes on average), in the left hand's in 21 % (0.2 notes). At the rule's 21 borders in unchanged files: right 76 % (2.6),
left 81 % (2.9). **So a swap cannot be a silence; hands must trade notes**, as a sequencer's drummer does not stop to pick anything up.

## 4. The rule proposed [plan]

**Per stretch of eight bars or more, two states: brushes (snare keeps the time) or sticks (ride keeps it), per hand.** Decided before the piece:

1. **What the file plays wins.** The rule of section 3, on the file's own strokes, gives the stretches. A file's program change gives a border where the rule has one within 2.5 bars, and
   takes precedence over it there (the program is a statement, the strokes follow it); a program change the strokes contradict is kept for what the file says only of the cymbals and toms.
2. **Where the file's strokes say nothing** (the same all through), the director decides at a chorus or section border only: sticks for a shout, a loud solo or the last chorus; brushes for a ballad
   (under 85, as now), the head of a quiet piano trio, a singer, a bass solo. Wanted from `GroovePhrase` kinds, the singer and bass-solo cues, the ballad verdict. **Needs a found form (section 2): until that exists this half stays off.**
3. **Hysteresis.** Eight bars at the least; a level must hold for a phrase before it changes the hand; at most three changes in a piece (a ballad none).
4. **Hands.** Right: brush in a brush stretch, stick in a stick stretch. Left: brush in both unless the director says sticks (section 6, question 2).

**Standing decisions it must not undo:** piano and upright bass means the brushed snare; under the ride the left hand lifts (kept under 85 and over 150); a slow ballad's backbeat;
decorations out of the melody's way; 82 and 180 as they are; nothing the file writes is dropped.

**The swap, brush to stick** (B is the border, bar lines in four):

| Beats | Right | Left | File notes of that hand |
|---|---|---|---|
| B-8 .. B-4 | brush | sweeps, growing to 1.35 | right's strokes as written |
| B-4 .. B-4 + 0.8 s | in the air, taking the stick | sweeps on or taps the beat | the right's go to the left; where the left is on one, to whichever is free next (within 60 ms), else to the tucked grip (see below) |
| B-2 .. B | the setup: the file's own fill, or nothing | sweep grows | as written |
| B | stick: ride or crash as written | sweep under the first beat, then lifts (today's rule) | as written |
| B + 0.8 s | stick | (takes the stick if the director says so) | the left's go to the right |

**Stick to brush:** the ride rings from the last bar's 1 (`rideKept` ends), the foot keeps 2 and 4; the left brush is down and its sweep begins at beat 3;
the right brush enters on beat 2 of the new chorus. A stroke of the right hand within its 0.8 s goes to the left; within the left's window, to the right.

**When both hands have a note in a window** [M: common]: the swap moves by a beat up to a bar earlier (the file's last held silence wins) and, failing that, uses the **tucked grip**
([pasted]: stick and brush in one hand): no window at all, the implement changes at the border note. No file note is dropped, moved in time, or revoiced by more than its implement.

**Setup fill and crash:** none added in the first version. A file's crash within two beats of B only helps choose B. (The owner asked for simpler brushes.)

## 5. What the models need

| Need | Alternatives | Cost, risk |
|---|---|---|
| Sticks and brushes on one snare | (a) the stick's contact, ring and click (`StickSnare`, ~120 lines) moved onto the brushed snare's `Snare`, so one drum has both; (b) two instances, the same tuning, fading | (a) a drum's two heads and the wires run once (stick snare 1500 ns a sample, "mostly the wires" [M, stick_snare.md 3]); the brush costs on top only while down. (b) two drums, +7 % of a core each, ringing does not join, and a left brush and right stick in the same bar do not interact |
| The cymbals, toms | keys already exist on the same object | only the key choice by hand and time instead of by kit program: `drumFor` must take the hand's implement, not `Kit` alone |
| Hi-hat by brush | `PJ_HAT_KITBRUSH` is 15-25 dB under the stick [M, earlier] | a level study before it can be used |
| Velocity map | per kit and key | a note that changes implement must use that implement's map (`drumVelocity`), else a jump of unknown size at the border |
| Transitions without a click | the strokes are contact, so a new implement starts with a contact as any stroke; the left's lift and sweep fade exist (`under_`) | the swap adds nothing to fade |

I recommend (a). It changes the stick's level against the brush's, which was not measured reliably here (section 1), so calibrating one to the other comes first.

## 6. Stages, questions

| Stage | Build | Listen to | Measure |
|---|---|---|---|
| 1 | `rideBrushed` per beat; the kit of a note by the hand's plan (`kitOf` a time function); right-hand windows traded to the left | Easy does it from bar 45 and 117 (beats 180 and 468); Blue Bossa from bar 38 | notes dropped (0), each hand never in two places |
| 2 | The rule of section 3 as a plan, printed; the sweep grows and stops by it | Lullaby from bar 52; Good Bait from bar 30; a file with no border (Summer wind 2) unchanged | borders against the list above; the 12 stick-like Brush files unchanged unless the owner says |
| 3 | Sticks on the brushed snare (a), level first | the same, left stick on | snare level and tone at the border, strokes 30-115 |
| 4 | The director's own choices (4.2), after the form is found | a ballad with a singer; a shout chorus | nothing in pieces it should leave |

Knobs wanted: `PJ_DRUM_HANDS` (0: as now; 1: file's strokes; 2: with the director's), `PJ_DRUM_SWAP` (seconds a hand is away, 0.8), `PJ_DRUM_SWAPS` (most in a piece, 3).

**Risks.** The rule was fitted on 13 songs. Trading hands changes the timbre of file strokes near a border (a left stroke is placed elsewhere). `handKept` is smeared by a bar either way, so the window is not exact. Other sessions edit `midifile.cc`.

**Not established.** Whether files' drummers think in these sections at all where they do not change; levels of stick against brush on this drum; the
chorus's start; the soloist by stretch; whether any of it is heard as better than today (nothing rendered, nothing heard).

**For the owner.**

1. Should the director swap in pieces whose drummer plays the same all through, once the form is found? *Recommended: yes, at most once or twice, sticks on a loud solo chorus or shout, never in a ballad; off until stage 4 is heard.*
2. May the left hand take a stick? *Recommended: not at first; the left brush is what the brushed snare is. Stage 3 asks.*
3. When a file holds a Brush program but its drummer plays ride all through (12 of 30), is the program or the playing right? *Recommended: the program, for the ride and toms; the sweep rule by the playing.*
4. Should a file that says "brush" only in its text count (2 files)? *Recommended: no.*

**The owner's answers (2026-12-01).** 1: "Yes, rarely". 2: "no at first" (so stage 3 waits). 3: "perhaps it would be acceptable to replace ride playing to ride swoosh at times" (a Brush kit whose drummer rides all through: now and then
the ride's strokes become a swirl on the ride, the one exception to no file note dropped; where, how often and how long not decided; the swirl on a cymbal exists, `planCymbalSwirls`). 4: no.
**Fixed the same day:** the defect of section 1. `SongClock::rideBrushed` is by the beat (`brushedAt`). [M] Easy does it: brushed to beat 196, lifts there, sweeps again from 484; Summer wind 2 byte for byte as before.

## 7. Built: the plan, printed (2026-12-01)

`planImplements` (`src/implplan.{h,cc}`, called in `src/midifile.cc` where the brushed snare plays); `PJ_DRUM_HANDS` 1 prints one line a piece, 2 every bar, 0 nothing. **No sound is moved by it** [M: two pieces, 30 s, byte for byte].
The owner: "they may need to interact with differential equations defining the drama in the pieces since they will be style borders/transitions".

- **The drama** x: dx/dt = (D - x) / tau, 3 bars up and 1.5 down; D the pocket's drive u (`jazzClock.drive`) against its own median, else level and rise.
- **A border**: two memories of 4 bars, from the beginning and from the end (Director.md I.2, equations 1 and 2, built here for the drums' picture only); n is how far they disagree.
- **The hands** s, two wells, the wall lowered by a border: ds/dt = ((1 - 0.8 n)(s - s^3) + g (E - Em) + b Em + h x + kick) / tau. E from the strokes (section 3), the kick from a written change of kit.
- The director's own swaps (cause "the director's"): a sharp border (0.6), the drama going that way (0.15), not in the first 16 bars or the last eight, two at most, none in a ballad (under 85).

[M] The weights were first guesses, set before looking at the scores; the guards against early and late borders came after looking. Of the 19 written changes between brushes and sticks:

| | found within 2.5 bars, its direction | borders in the 17 files beyond them |
|---|---|---|
| with the written change as an input | 16 | 1 |
| the written change hidden | 15 | 1 |
| ... and no drama term (h = 0) | 15 | 1 |
| ... and no border term (wall 0) | 15 | 1 |
| ... and neither | 15 | 1 |
| the study's rule (section 3) | 14 | 1 |

The ablations were run before the guard for the last eight bars and the restriction to the brushed snare. Not found: Blackbird (two), It Might as well be Spring v2; hidden, manteca too. **The drama and border terms do no work on the written changes**: the strokes decide. They show in files
without a change (44 to 53 played borders there with the border term), which nobody has scored. In 35 swaps to sticks the drama rises across the border in 69 %, in 17 to brushes in 35 %: they agree, modestly. The sharpness of a border contains the ride and the snare, so it is not independent of
the evidence. The director's own swap came once in 140 files (Waltse For Dave, bar 110): rarer than "rarely".

**Not built:** the sound (the hand for a note, the swap, the sweep's growth by x, the ride's swoosh); the other direction of the interaction, a coming swap raising or letting down the drive (the pocket and the swirl's lag read u, so a swap would be heard in the whole band);
the form's letters and period.
