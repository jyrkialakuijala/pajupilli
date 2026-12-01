# Pop drums: how they developed, and the plan for a pop set

A plan, 2026-11-29. Nothing in it is built. The owner: "make a careful planning document about pop
drums first, write how pop drumming developed from 1970s to modern times -- let's do separate sets
for hip hop / rock etc. later -- let's use this set for pop".

- Section 1: what is decided and what is not.
- Section 2: what the drummer of a played file (`-play`) has today.
- Section 3: the history, decade by decade.
- Section 4: what stays the same through all of it.
- Sections 5 to 8: the set, its sound by era, its player, and which files get it.
- Sections 9 to 12: the order of building, what to measure, what is left out, the listening set.

The history is written from general knowledge of records and studio practice. It was not checked
against sources for this note; years are to the nearest one or two. Numbers given as targets
(decay times, pitches) are starting points for the ear, not measurements.

Machines are named by what they were, not by their makers.

Research behind it: `research/pop_drums.md` (tuning, damping, how the snare is processed and
replaced; what it changes here is in its section 7 and 8).

## 0. The owner's decisions (2026-11-29)

1. **Natural first.** The natural way is the default and is built first.
2. **Rock and hip hop keep today's stick kit** until their own sets come ("soon").
3. **Machine-made files are loosened** "to feel more natural".
4. **Crashes somewhat shorter** for pop are acceptable.
5. **A compressor is wanted**, and "the director will look into the activity to decide the
   compressor setting".
6. **The studio, not the concert:** "let's go more for the studio sound than 'concert' -- pop is
   often more about the recording, and concerts can be lipsynced playback". The pop set is the
   drums of a record: recorded in a drum room, mixed, and heard as a mix. It is not a kit standing
   in the hall with the band.
7. **The reference for now:** "dua lipa and sabrina carpenter could work as defining good pop
   drumming sets now". Their records set the target of the default way (section 6a).

8. **Shakers can be moved** (the owner, on the question of a lean against the beat): a shaker may be
   placed a few milliseconds ahead of the beat (urgency, dance pieces) or behind it (laid back, slow
   pieces), chosen per piece. Section 7's "no instrument is moved against another by rule" stays
   for the kit's drums; the shaker is the exception. How much: `research/pop_drums.md` S.2, S.5.

9. **"Not all pop is with a gated snare/gated toms."** Gating is one way among the four (the big
   way of the 1980s), never the default. The natural way has no gate and no expander on the snare
   or the toms: their tails are the drums' own and the drum room's. See section 6.

10. **"Pop reverb should be relatively conservative for all instruments."** Not the drums alone:
    the whole band of a pop piece is heard as a record, close and fairly dry. Built as a start: a
    piece the pop verdict (section 8a) calls pop plays in the small studio room (150 m3,
    reverberation time 0.5 s) instead of the hall (2500 m3, 1.8 s), unless a room is asked for
    with `-room`. `PJ_POP_ROOM=0`: the hall as before. The measurements of the two reference
    recordings agree (section 6b): their drums' tails are down 10 dB within 0.1 s.
    The owner, on hearing of it: "let's continue pop with the studio room, probably we want to
    adjust it later a bit but it is ok for now".
    Since 2026-12-01 rock and electronic music too, and a ballad in a larger room (`research/band_room.md`).

## 1. Short answer

- **One acoustic studio kit for pop**, beside the jazz kit and the brushes. It is the kit of a
  recording studio: a damped 22" bass drum, a firm snare, low short toms, a tight hi-hat, close
  microphones. Most of its drums exist in some form (section 2).
- **Pop's history is mostly a history of production**, not of the drums. The same five-piece kit
  was deadened with tape in 1975, put in a stone room and gated in 1983, left natural in 1994 and
  replaced by samples on a grid in 2005. So the set gets **four production ways** (dead, big,
  natural, tight), chosen per piece. One of them, the big gated snare, is built.
- **The player is the larger part.** A pop drummer keeps a backbeat that hardly varies, leads with
  the hi-hat and marks the song's sections. Today's drummer of a non-jazz file plays the file's
  notes with the jazz drummer's kit and manners.
- **Not in this set:** drum machines, sampled and electronic kits, the sustained sub-bass kick,
  rolled hi-hats, breakbeats; rock, metal and hip hop. Those are later sets. Much of pop since
  1982 was made on machines, so this set plays such files as a studio drummer would cover them.
- **One fault to fix first:** a piano with a fretless electric bass is taken for a jazz group and
  gets brushes (section 8).

## 2. What there is today

| Part | State | Where |
|---|---|---|
| Which drummer | three: the usual file (sticks), a jazz group (brushed snare), a Brush kit | `src/drumkit.h` `Kit`, `src/midifile.cc` `kitOf` |
| The jazz test | a piano (programs 1 to 4) and an upright bass (33, or the fretless 36) with notes | `src/midifile.cc` |
| Bass drums | 16", 18", 20", 22" jazz kicks and a studio kick (22" x 16", ported, a pillow, a hard beater, the microphone at the port), chosen per piece | `src/kick.cc`, `chooseKick` |
| Kit tuning | per setup; the studio kit: kick G1, toms low (12" near A2, 14" near E2), snare Bb3 over E4; the whole kit moved a semitone or two to suit the piece | `src/drumkit.cc` `planKit` |
| Snare with sticks | strokes, open rim shot, cross-stick, buzz roll | `src/sticksnare.*`, `research/stick_snare.md` |
| Snare gated | the gated reverb of the 1980s, by a rule (a backbeat, sticks, a rock or synth-pop band, synths at least 13 % of the notes); a mild expander as an option | `src/snaregate.*`, `research/gated_snare.md` |
| Toms | six jazz toms, two heads, tuned high and open; close microphones and presence for an amplified band's loud fills | `src/tom.*`, `research/toms.md` |
| Hi-hat | two plates, the foot, the air between; stick or brush | `src/hihat.*` |
| Cymbals | rides 22" and 20", crashes 16" and 18", splash 10", china 18"; long tails kept for jazz | `src/cymbal.*` |
| The ride and hi-hat read by the drummer | a plan for jazz (swing, accents on 2 and 4, variation) | `Hihat.md`, `src/rideplan.*` |
| Where the kit stands | a jazz set with a grand: 1.5 m behind the band's line; other kits close | `src/midifile.cc` (`PJ_DRUM_BACK`) |
| What the director knows of a piece | jazz, amped (rock, funk, blues), ballad, sparse, quantized | `src/director.h` |
| Hand claps, tambourine, cowbell, shakers | built | `src/drumkit.cc` map |

What is missing for pop:

- The stick kit's toms and cymbals are the jazz drummer's.
- There is no dead (taped, single-headed) or tight (modern) way of the drums, only open and gated.
- The player has no pop manners: no steady backbeat by intent, no straight hi-hat reading, no
  section marks. The hi-hat and ride plan is for swing.
- Nothing guesses a piece's era beyond the synth share the gate uses.

## 3. How pop drumming developed

### 3.1 Before 1970, in a paragraph

The backbeat (snare on 2 and 4) came into pop from rhythm and blues in the 1950s. Through the
1960s the kit was recorded with few microphones in a live room, heads open and ringing, the drums
part of the room's sound. Studio drummers in a few cities played most of the hits. The straight
eighth note replaced the shuffle as the common feel around 1964.

### 3.2 The 1970s: the dead sound, the studio drummer, disco

**The sound.** Multitrack tape (16 tracks, then 24) gave each drum its own microphone and track,
and engineers wanted each drum alone on it. Everything that rang was stopped:

- The bass drum's front head taken off, a blanket or pillow inside, a microphone inside the shell.
- Toms with the lower head removed (concert toms), a microphone close over or inside each.
- Snare and toms taped: tissue, tape, a wallet or a cloth on the head. The snare tuned low and fat.
- Small, carpeted, absorbent drum booths. Any reverberation came from a plate afterwards.

The result is short, dry, thick and close: a thud for the kick, a low "thwack" for the snare,
toms that fall in pitch and stop.

**The playing.**

- The straight-eighths groove: eighths on a closed hi-hat, snare on 2 and 4, kick on 1 and 3 with
  pushes on the sixteenth before or after.
- Sixteenths on the hi-hat, one hand at slow tempos, two at fast.
- Ghost notes: very soft snare strokes between the backbeats (funk and soul drummers, taken up by
  the session players).
- The half-time shuffle: triplets on the hi-hat with ghosted middle notes, the backbeat on 3
  (Bernard Purdie; later Jeff Porcaro on "Rosanna", 1982).
- Fills are short and serve the song: a bar's end, often one or two toms and the snare.
- The players: Hal Blaine, Jim Gordon, Russ Kunkel, Jim Keltner, Roger Hawkins, Steve Gadd, Jeff
  Porcaro, Bernard Purdie. Feel was personal: some sat behind the beat, some on top of it.

**Disco (from about 1974).** Earl Young in Philadelphia set the pattern:

- The bass drum on all four beats (four on the floor).
- The hi-hat opened on every off-beat eighth and closed on the beat.
- The snare on 2 and 4, often with a hand clap.
- Sixteenths on the hi-hat in the busier songs. 110 to 130 beats a minute, held strictly.

**The first machines.** Preset rhythm boxes appear on a few hits early in the decade ("Family
Affair", 1971). The click track becomes usual in the studio. In 1977 "Stayin' Alive" runs on a
two-bar tape loop of a drummer, the first well-known pop hit on a loop.

### 3.3 The 1980s: the machine, the grid, the big snare

**The machines.**

- 1980: the first programmable drum machine with sampled drums, and in the same year an analog
  programmable one whose long low kick, snappy snare and clap came into their own later.
- 1982 to 1984: cheaper sampled machines; electronic pads with six-sided heads and falling
  synthetic toms (from 1981).
- 1983: MIDI. Sequencers drive machines and synthesizers from one clock.

Much chart pop from 1982 on has no drummer: "Billie Jean" (1982) has both a machine and Ndugu
Chancler; many others only the machine. Drummers now played to a click, with or over a machine, or
triggered samples from their own drums.

**The sound.**

- The gated reverb: found by accident about 1979 (Hugh Padgham, with Peter Gabriel and Phil
  Collins; "Intruder", 1980; "In the Air Tonight", 1981). A loud room compressed hard, then cut
  off. By 1984 on most pop and rock snares.
- Live rooms of stone and wood in place of dead booths; then digital reverberation on everything.
- The snare is the loudest thing after the voice, bright, tuned higher, with a long artificial tail.
- The bass drum gets a click at 3 to 5 kHz to cut through synthesizers.
- Toms large and deep, or electronic, each fill a run down the kit.

**The playing.**

- Timing on a grid: exact sixteenths, no drift of tempo.
- The backbeat at one level, every time. Ghost notes disappear from pop.
- The hi-hat in machine accents: two or three fixed levels in a repeating pattern.
- Claps layered on the snare. Cowbell, tambourine and shaker as programmed parts.
- The power ballad: slow, the snare alone on 3 (half time) or on 2 and 4 with a huge tail, a tom
  fill into each chorus.
- Late in the decade: swung sixteenths on machines (new jack swing, Teddy Riley, 1987 on), and
  dance-pop with four on the floor from the production houses.

### 3.4 The 1990s: back to the kit, and the loop

Two streams run side by side.

**The natural kit.** Rock's turn to rawer records (1991) and acoustic sessions made the big 1980s
snare sound dated within a few years. Pop-rock records return to a real kit in a real room: both
heads on, less damping, a dry cracking snare with little added reverberation, moderate
compression. The drummer's small variations are heard again.

**The loop.** Hip hop's sampled breakbeats enter pop:

- A two- or four-bar sampled break under the song, often with a live or programmed kit on top.
- Swung sixteenths from rhythm and blues, with heavy kicks and a snare or clap on 2 and 4.
- Dance-pop keeps four on the floor.

**Late in the decade** the Swedish pop productions (Max Martin and others, 1997 on) set the next
standard: programmed, very tight, the kick and snare built from layered samples, each hit the
same, short stuttered fills and stops before the chorus. Hard-disk recording arrives (about 1997),
and with it the editing of a played performance onto the grid.

### 3.5 The 2000s: the workstation

- Recording on a computer becomes the rule. A played kit is cut to the grid stroke by stroke and
  its kick and snare are replaced or reinforced by samples. Played and programmed drums become
  hard to tell apart.
- Heavy compression on the kit and on the whole mix (the loudness years). Room microphones
  compressed hard and mixed under the close ones for size.
- Pop-rock: a big, bright, compressed kit, crashes ridden in the chorus.
- Rhythm and blues producers bring sparse, syncopated programmed patterns with odd sounds, and
  claps or snaps in place of the snare.
- Late in the decade dance music returns to the charts: four on the floor at 120 to 130, the
  whole mix ducking under each kick (side-chain compression), snare rolls that speed up into the
  chorus.

### 3.6 The 2010s: the low kick, the fast hat, the gap

- From southern hip hop: a sustained sub-bass kick that is also the bass line, hi-hats in rolled
  thirty-seconds and triplets, the clap or snare on 3 in a half-time feel. By 2015 this is in
  ordinary pop.
- Finger snaps and claps replace the snare in many verses.
- The 3 + 3 + 2 kick pattern of dancehall and reggaeton in mid-decade pop.
- Arrangement by subtraction: verses with no drums at all, a build, then a "drop". The drums are
  an event in the form, not a constant bed.
- A real kit is rare on chart pop, though common on stage, where drummers play hybrid kits
  (acoustic drums with pads and triggers) to the record's sounds.

### 3.7 The 2020s: everything at once

- Revivals with played-sounding drums: disco and the dry 1970s kit, 1980s machine pop at fast
  tempos, pop-punk with a loud live kit.
- Fast breakbeat styles and club patterns from several regional scenes in chart songs.
- Rhythms from West and South African pop (log-drum bass, shakers, off-beat patterns).
- Shorter songs: the drums enter within seconds and intros are a bar or two.

## 4. What stays the same

Whatever the decade, a pop drum part does these things, and the player of this set must:

1. **The backbeat.** Snare (or its stand-in) on 2 and 4, or on 3 in half time. It is the loudest,
   steadiest element. It varies far less from stroke to stroke than a jazz drummer's snare.
2. **The kick with the bass.** The bass drum's pattern and the bass line agree on the strong notes.
3. **The subdivision on the hi-hat.** Eighths or sixteenths, with a repeating accent shape. This is
   where the feel is: where the accents fall, how open the hats are, how far off the grid.
4. **Sections.** Verse: closed hi-hat, sometimes cross-stick, lower. Chorus: open or half-open
   hats, or the ride or a crash ridden, louder. Bridge: a change of pattern (half time, toms).
5. **Marks.** A fill in the last bar or half bar of a section; a crash with the kick on the first
   beat of the next. Every 4, 8 or 16 bars, almost never elsewhere.
6. **Evenness.** The same stroke sounds the same. Variation is small and deliberate.
7. **Nothing extra.** No comping, no answering the soloist. What changed over fifty years was how
   exact, how loud and how processed, far more than what is played.

## 4a. The layers of a pop rhythm track, and where each stands here

From an outline the owner pasted on 2026-11-29 (an assistant's summary, no sources). It is the
arranger's view of a whole track, wider than the drum set. Each layer against this project:

| Layer | In the outline | Here |
|---|---|---|
| **Bass drum** | four on the floor, or 1, the "and" of 2, 3 | built (the studio kick). Both patterns are in the collection: four on the floor in 14 % of backbeat files, the push on the "and" of 2 in 9 % of bars (`research/pop_drums.md` M.4) |
| **Bass line** | locked to the kick's attacks; octave jumps, eighths, off-beats between them | other players' business. For the drummer it means: what loosening the kick gets, the bass must share (M.6). Not built |
| **Snare** | 2 and 4 | built with sticks; the pop snare is the plan's step 3 |
| **Claps and snaps** | on the snare, "or slightly ahead of it by a few milliseconds"; snaps or rim strokes replace the snare in a sparse verse | the clap is built (three pairs of hands). A finger snap exists among the extra percussion (GS key 26, XG 19); General MIDI itself has no key for it. Ahead of the snare: the tutorials read say start together and move by ear, and the files put a late clap 1.5 times as often as an early one (C.3, C.4). Open: where the clap sits against the snare |
| **Closed hi-hat** | the subdivision: eighths or sixteenths | built; its pop settings and accent shape are steps 4 and 5 |
| **Open hi-hat** | on the "ands", most often before a snare or at the bar's end | built. The files agree: most often the "and" of 3 and of 4 (M.3) |
| **Shaker, tambourine** | texture; the tambourine with the backbeat or in eighths in a chorus | built. Their role and the shaker's lean: parts 2 of the research note and decision 8 |
| **Ghost notes** | very soft snare strokes on the "e" or "a" | played when the file has them (only 61 files of 1913 do); kept about 14 dB under the backbeat (M.5.3). The player adds none |
| **Other percussion** | congas, bongos, cowbell, wood blocks, found sounds | congas, bongos, timbales, agogo, guiro, claves, wood blocks, cowbell are built. Found sounds and vocal chops are not, and are not this set's |
| **Rhythmic chords** | piano, synth or muted guitar stabs on off-beats | other players. Not the drummer's |
| **Fills** | tom runs, snare flams, fast hi-hat triplets at the end of 4 or 8 bars | the files' own fills are played; the files put them in the fourth bar of four more often than chance (M.5.4). Fast hi-hat triplets belong to the later sets |
| **Risers, sweeps, reverse cymbals** | swells into a chorus's first beat | a reverse cymbal is built as an instrument. Nobody decides to play one into a chorus. Noise sweeps are not built |
| **Dropouts, stop-time** | everything silent for a beat or half a bar before a heavy downbeat | played if the file is written so. The drummer does not yet know such a gap is coming: a crash left ringing through it spoils it. **A gap for the plan:** find the silence before a section's downbeat and choke what rings |

What this adds to the plan:

1. **The silence before the downbeat** (the last row): a job for the listening drummer, beside
   marking fills and crashes (section 7, point 6).
2. **The clap against the snare** is an open point for the ear: together, or the clap a few
   milliseconds ahead.
3. Everything else in the outline is either built, already planned, or belongs to other players
   or to the later sets.

## 5. The set

A five-piece studio kit, one set for all pop eras. Sizes are the common ones; tunings are where to
start listening.

| Drum | What | Against what is built |
|---|---|---|
| Bass drum | 22" x 16", ported, a pillow, hard beater, G1 | built: `studio-kick` |
| Snare | 14" x 5.5" to 6.5", metal shell, medium-high, wires firm; a damping ring; the backbeat as a rim shot when loud | the stick snare is the brushed snare's drum with sticks; needs its own tuning, damping and a consistent rim-shot backbeat |
| Rack toms | 10" and 12", clear two-ply heads, damped, a clear fall in pitch | new sizes and damping on `src/tom.*`; the 12" exists |
| Floor tom | 16", low, short | exists as a jazz tom; needs the low, damped voice |
| Hi-hat | 14", medium-heavy: a tight "tick" closed, a controlled "slosh" half open | the model has the foot's pressure; needs the pop settings and the half-open state held steady |
| Crashes | 16" and 18", thin, quick to speak | built. Whether their tails are shortened for pop is the owner's call (question 4) |
| Ride | 20", a clear ping and bell | built (the 20" ride) |
| Extras | clap, tambourine, cowbell, shaker | built |

The recording (the owner: the studio sound, not the concert):

- **The drums have their own room.** A studio's drum room, small and controlled, whatever room the
  rest of the band plays in. The concert hall's long reverberation does not reach the pop set.
- **Three pairs of ears:** close microphones on every drum, a pair overhead, a pair in the drum
  room. Their mix is the kit's sound, and what the production ways turn (section 6).
- **The mix places the drums, not the stage.** Kick and snare in the middle, the hi-hat a little to
  one side, the toms across, the overheads wide. Close and present, level with the voice. Not
  behind the band's line as the jazz set is.
- **Reverberation is added, not found:** a short plate or room on the snare, little or none on
  the kick. A send, as the guitar's sends are.
- **The compressor** (decided): on the kit as one, set by the director from the piece's activity:
  - a sparse or soft passage: little compression, the strokes' own dynamics;
  - a full, loud chorus: more, so the kit stays forward and even under the band;
  - never so much that it pumps: that is a later set's effect.
  The room's ambience microphones are already compressed (`src/room.h`); the kit compressor is new.
- **Crashes somewhat shorter** than the jazz set's (decided): thinner plates or more loss, for
  this set only. The jazz crashes keep their long tails.

## 6. The four production ways

One kit, four ways to prepare and record it. Each is a set of settings on the same models.

| Way | Years it stands for | The drums | The recording |
|---|---|---|---|
| **Dead** | 1970 to 1980 | snare tuned low, damped hard; toms single-headed or taped, short; kick without ring | a small absorbent booth: close microphones almost alone, a short plate on the snare |
| **Big** | 1981 to 1990 | snare tuned higher, open; deep toms | a live room, the snare's reverberation gated (built), a click on the kick |
| **Natural** | 1991 to 1999 and acoustic pop of any year | both heads on, little damping, a dry crack | close and overhead microphones with some room, little added reverberation |
| **Tight** | 2000 on | each stroke alike, short, bright; kick with a hard click and a controlled low end | close microphones, the room compressed and tucked under, the whole kit compressed |

- **Default: natural.** It is the least marked and suits a file whose era cannot be told.
- **Gating belongs to the big way only** (the owner: "not all pop is with a gated snare/gated
  toms").
  - Natural and dead: no gate, no expander. A model's drum has no leakage to cut, so a gate
    there would only shorten the drum's own tail, and these two ways get their length from tuning
    and damping (`research/pop_drums.md` 2 and 3).
  - Tight: at most the mild expander, as an option to try by ear, not a part of the way.
  - Big: the gated reverberation that is built, where its rule holds.
  - Today's rule (`src/snaregate.*`) gates the snare in about 4 % of files (42 of 1157 scanned)
    and leaves the toms' gate off. When the pop set chooses the way, the gate should follow the
    way: a piece judged natural is not gated even if its synth share passes the gate's own test
    (a 1990s dance-pop file with many synths passes it today).
- The dead and tight ways need drums that can be damped more than today's: this is model work on
  the snare and toms (a ring or tape as added loss on the head's outer part; a tom without its
  lower head).
- Whether "tight" needs anything a model cannot honestly do is an open point. Records of that kind
  are sample-replaced: every hit identical. A model can be made very even, but identical hits are
  a sampled set's business, and that belongs to the later sets.

## 6a. The reference: today's pop records (the owner's choice)

Dua Lipa's and Sabrina Carpenter's records as the measure of a good pop drum set now. What they
have in common, written from memory of the records. Since then the owner has put two recordings
on this machine and they were measured: section 6b, which outranks this list where they differ.

- **A kit that sounds played**, even where it was programmed: disco and funk grooves of the late
  1970s and early 1980s, made with today's precision.
- **Dry and close.** Almost no room and little reverberation on the drums. The 1970s dead sound,
  cleaner and fuller.
- **The kick:** short, round and punchy, often on all four beats, tight with a played bass guitar.
- **The snare:** fat, fairly low, short, often with a hand clap on top. No long tail.
  (Accounts of "Don't Start Now" and "Espresso" read on 2026-11-29 do not mention a clap,
  `research/pop_drums.md` C.1; but both measured recordings have a backbeat that begins with two
  or three bursts some 15 ms apart, a clap's mark: section 6b.)
- **The hi-hat:** crisp and tight, in eighths or sixteenths, opened on off-beats in the disco way.
- **Fills:** short, on the toms or snare, at section ends. Tambourine, shaker and claps around
  the kit.
- **Even and forward:** compressed so every stroke is present, without audible pumping.

What this changes in the plan:

- The **default way** aims here: natural in feel (a played kit, both heads, a hand's unevenness),
  but drier, shorter and closer than "natural" as section 6 first put it, with the dead way's
  short tails. The big and the plain dead ways stay as the era's options.
- **The clap with the snare** matters: where a file doubles the backbeat with a clap, the two
  must sound as one stroke.
- **The disco hi-hat** (closed on the beat, open on the off-beat, cut by the foot) is a first
  test of the hi-hat's pop settings.
- The listening set needs a file of this kind. "Stayin' Alive" and "September" are the nearest in
  the collection; a MIDI file of one of these artists' songs would be better, if the owner has one.

## 6b. The two reference recordings, measured (2026-11-29)

The owner's recordings: `~/Music/pop/dua-lipa.wav` (about 103 beats a minute; by tempo and length
"Levitating") and `~/Music/pop/espresso.wav` (about 104; Sabrina Carpenter's "Espresso"). Both are
full mixes, so a drum is seen only where it stands out of the band: every bar was laid on the
others (79 and 69 bars) and the median taken, per frequency band. The scripts are in the
session's scratch folder, not in the tree. Times are from the bass drum's click.

| | "Levitating" | "Espresso" |
|---|---|---|
| Tempo | steady to the end, on a grid | the same |
| Bass drum | on all four beats | on beats 1 and 3 |
| Its click (1.5 to 7 kHz) | 12 dB over the band, soft, about 10 ms | 12 dB over the band, gone in 9 ms |
| Its punch (75 to 150 Hz) | peaks at 21 ms, 10 dB down at 53 ms | peaks at 17 ms, 10 dB down at 49 ms |
| Its sub (35 to 75 Hz) | peaks at 71 ms, 10 dB down at 127 ms | peaks at 59 ms, 10 dB down at 113 ms |
| Its level | low band 5 dB over the song's average level | the same |
| Before it | the bass plays on | the bass stops: the lows are 35 dB down before beats 1 and 3 |
| Backbeat | 2 and 4, with the bass drum under it | 2 and 4, alone |
| Its start | 18 ms **before** the beat | 18 ms **before** the beat |
| Its bursts | rising over 20 ms to the beat | two, 13 ms before the beat and on it |
| Its body (150 to 300 Hz) | on the beat, 10 dB down at 41 ms | peaks 25 ms after, strongest near 130 Hz, 10 dB down at 76 ms |
| Its highs | 10 dB down at 0.09 s, 15 dB at 0.19 s | 10 dB down (1.5 to 7 kHz) at 0.12 s |
| Evenness, stroke to stroke | body within 2.4 dB (standard deviation, the band included) | bass drum 0.7 dB, backbeat body 1.2 dB |
| Width | bass drum and backbeat in the middle | the same |
| Sixteenths | straight | the bass note before the backbeat 15 ms late (about 55 % swing) |
| Timekeeper | soft-edged highs on the off-beats in two bars of three; no sharp hi-hat | no clear hi-hat pattern; a steady hiss |

What could not be measured: the bass drum's pitch (the bass guitar lies on it; the energy sits at
55 to 75 Hz), and whether the bursts are hands or a sample.

What it means for the set:

1. **The clap group ends on the beat; it does not start there.** In both recordings the backbeat's
   first burst is 18 ms early and the heavy part lands on the beat. Our clap puts the first hands
   on the note and the rest after it (the open point of `research/pop_drums.md` M.11: where in
   the group the note falls). For pop the group should lead, its last and loudest hands on the
   note. Not built: the file player must then start a clap ahead of its note, as it does the
   double bass.
2. **A layered backbeat is the norm here:** bursts first, then a low, fat body of 40 to 80 ms.
3. **Short drums.** The bass drum's punch is over in 50 ms and its sub in about 120 ms; the
   snare's body in under 80 ms; the highs 10 dB down in 0.1 s. That is section 10's target for
   the dead way (30 dB in 0.15 to 0.25 s for the punch), not the twice as long one first set for
   the natural way: the default should aim at these lengths. It agrees with decision 10.
4. **Even strokes:** within about 1 dB. The loosening of machine-made files (decision 3) is for
   timing and for the timekeepers; the bass drum and the backbeat stay even.
5. **The bass leaves room.** In "Espresso" the bass is silent before the bass drum. This supports
   the clean silence before the downbeat (section 7, 6a) and the bass players' release.
6. **No hi-hat in front.** Neither recording keeps time with a sharp hi-hat; the time is in the
   bass drum, the backbeat and the guitars. A file's hi-hat in pop may be played softer than the
   stick kit plays it now. For the ear to decide.

## 6c. Compression in pop: three small stages (proposed, not built)

From the owner's pasted notes on modern pop compression (`research/pop_drums.md` M.19) and the
two recordings. Decision 5 asks for a compressor on the kit, set by the director from the
activity. The notes and the recordings say the same thing about a pop record as a whole: its
level hardly moves (2 dB between the quietest and the loudest passages of either recording,
peaks 11 dB over the average), and no single compressor is heard working. That takes stages.

| Stage | On | What it does | Starting values |
|---|---|---|---|
| 0. The plan | the singer's notes, and any part the director may articulate | loud notes turned down and soft ones up before any sound is made: we know the notes in advance | to within 3 dB of the phrase |
| 1. The kit | the drums as one (decision 5) | the stroke's start passes, the body is held, the soft strokes and tails come up: a compressed copy under the plain kit | attack 10 to 20 ms, release back within an eighth, 3 to 6 dB at the loudest, the copy 6 to 10 dB under |
| 2. The singer | each sung part | a slow leveller, then a fast catcher of peaks | slow: attack 10 ms, release 0.1 s then 1 s, 3 to 5 dB; fast: attack 0.3 ms, release 50 ms, on peaks only |
| 3. The band | the whole mix of a pop piece | binds the parts; the last 2 dB | ratio 2, a soft knee, attack 30 ms, release by the tempo, 1 to 2 dB |

- **The director sets each from the activity** (decision 5): a sparse or soft passage little, a
  full chorus more, and the amounts planned ahead from the file, so nothing is heard to move.
- **No ducking under the bass drum.** Neither recording has it; it stays a later set's effect.
- **What to measure:** the level over 3 s through a pop piece (the recordings: 2 dB), the peak
  over the average (11 dB), and that no stage reduces more than 6 dB.
- **Where we are (2026-11-29, "Billie Jean" in the studio room, no compressor):** the peak 21 dB
  over the average, the level over 3 s moving 3.5 dB. The peaks are the gap: 10 dB more than the
  recordings'. The strongest high strokes are 10 dB down at 0.1 s, as the recordings' are, and
  15 dB down at 0.25 s (in the hall 12 dB).
- **Order:** the kit first, with step 5 of section 9; the singer and the band after the pop set
  is heard.

## 7. The player

**Numbers for this section** are in `research/pop_drums.md` part 4 (M.6), from studies and from
1913 backbeat files of the collection. They change two things written below:
- The hi-hat's accent is larger than "a little": the off-beat eighth 3 dB under the beat; in
  sixteenths the "and" 1.5 dB and the "e" and "a" 5 dB under. The shape repeats exactly.
- The loosening in time is small and of two kinds: each stroke's own chance (2 to 3 ms) and a slow
  drift shared by the whole kit (3 ms). Listening studies find no gain from more, and a loss from
  20 ms up. Loudness shape does most of the work.
- Two small things to try from the owner's pasted notes on hi-hat timing (`research/pop_drums.md`
  M.9): the stroke after an accented one 1 to 2 % of the interval late, and the hat's looseness
  halved while the lead sings a busy line. The notes' leans by style (the hat ahead in pop-rock,
  behind in R&B-pop) are not supported by the measurements for this set, and are left to the rock
  and hip hop sets.
- **The loosening follows the activity** (from the owner's pasted notes on kick and bass,
  `research/pop_drums.md` M.10): tightest where the band is full, the full small values where it is
  sparse. The director's reading of the activity, decided for the compressor, serves both. The
  notes' bass placed 5 to 20 ms behind the kick is not taken: the bass on the grid was preferred in
  listening tests, and this project's bass already starts early because low notes speak late.
- From the pasted notes on the backbeat (`research/pop_drums.md` M.11): the clap's tightness is
  set by the same activity (full and loud: together; sparse or soft: loose), which is what the
  owner asked of the clap; the snare's plate gets a pre-delay of 20 to 40 ms; and where the note
  falls within the clap group (on its first hands, or on its middle so the first land just before
  the snare) is one knob for the ear.
- From the pasted notes on the timekeepers (`research/pop_drums.md` M.12): nothing new, but two
  checks for step 4 (the hi-hat): that an opened hi-hat is shut on the following backbeat even when
  the file writes no hat stroke there, and whether the stick's place varies from stroke to stroke.

What the pop drummer does with a file's drum notes. A file's notes are kept; these rules shape
how they are struck.

1. **The backbeat is found and held.** The gate's rule already finds a backbeat (in 70 % of
   16-quarter windows). On it: one stroke, the same each time, a rim shot above a set loudness.
   The file's velocity is followed between sections, hardly within one.
2. **The hi-hat is read straight.** Where a file gives every hat stroke one velocity (most do),
   the player adds the accent shape: for eighths the beat a little over the off-beat; for
   sixteenths the beat, then the "and", the others light. Where the file has its own shape, it is
   kept. This is the pop counterpart of `Hihat.md`, and uses the same machinery.
3. **Openness by section.** The file's open and closed keys are obeyed. Between them the foot's
   pressure follows the section: tight in a verse, looser in a chorus.
4. **Ghost notes stay ghosts.** Soft snare strokes between backbeats are kept very soft and are
   not evened up with the backbeat.
5. **Timing follows the file's own kind.**
   - A quantized file with one velocity per drum was made for a machine. It is **loosened to feel
     natural** (decided): a studio drummer's take of it, not the machine's.
     - Velocities: the hi-hat's accent shape (point 2); the backbeat within a decibel or so of
       itself; the kick a little stronger on the bar's first beat; each stroke its own small chance.
     - Times: a few milliseconds of a hand's unevenness, more on the hi-hat than on the kick and
       snare, slowly wandering, not a new random number per stroke. The bar's first beat stays put.
     - A fill leans a little forward and lands on time.
     - How much is a matter for the ear; start small (2 to 5 ms, 1 to 2 dB).
   - A played file (uneven times and velocities) keeps its timing as it is.
   - No swing is added and no instrument is moved against another by rule. The exception, by the
     owner's word: the shaker (section 0, point 8).
6. **Fills and crashes are marked, not invented.** A fill the file has is played with a slight
   rise into the next downbeat; a crash on a section's first beat is struck with the kick. The
   player adds no fills of its own in the first version.
6a. **The silence before a downbeat is kept clean.** Where every part stops for a beat or half a
   bar before a section's first beat, the cymbals are choked and the hi-hat closed for it (section 4a).
   The added reverberation (the snare's plate) is shut for it as well, or the stop is not silent.
   And a swell, a roll or an opened hi-hat leading into a section ends a little before its first
   beat, a sixteenth at most, so the downbeat lands in clear air (`research/pop_drums.md` M.15).
7. **Listening.** The kit's loudness follows the band's by section (as the jazz drummer's swirl
   does). Under a soft sung verse the hats and snare are lighter.
8. **Endings.** The file's own. A held last chord gets the crash left to ring.

What the player does not do: comp, answer soloists, vary the ride pattern, feather the bass drum.

## 8. Which files get the set

**The kit choice today:** brushes for a Brush kit or a piano with an upright bass; else sticks.

**What the verdicts of fourteen known pop files showed (2 seconds of each, 2026-11-29):**

- Brushes on four of them: "Billie Jean", "Believe", "Hello" (Lionel Richie) and "Hero" (Mariah
  Carey). Each has a piano and a bass on program 33 or 36 somewhere, and an electric bass as well.
  The director then calls them jazz, and the brushes' taps, swirls and jazz ending follow.
- "Africa" is called jazz for its swung off-beats and its ride.
- "How Deep Is Your Love" and "Every Breath You Take" get the open 20" jazz kick as "acoustic, not jazz".
- So the fault is wider than the fretless bass: **one piano and one upright-like program make a
  jazz group, whatever else plays.** Step 1 must fix the test itself.

**Proposed:**

1. `Kit::kPop` added. A piece gets it when it has sticks, is not jazz and not an orchestra, and
   has a backbeat (the gate's finder). Rock and hip hop files keep today's stick kit (decided)
   until their sets exist. This needs a test for each that does not exist yet:
   - Rock: overdriven or distorted guitars carrying the piece (the gate's measure: a tenth of the
     notes). The director's "amped" is too wide: it also takes a clavinet or a slapped bass, and
     calls "Baby One More Time" amped.
   - Hip hop: no reliable mark in a file was looked for yet. Until one is found, such files get
     the pop set.
2. **The jazz group test.** A piano and an upright (or fretless) bass make a jazz group only
   when nothing says pop: the upright carries the bass line (no electric or synth bass with more
   notes), synthesizers are few, and the drum channel is not a steady straight backbeat on a
   hi-hat (the director already counts swing, ride against hi-hat, and the backbeat). A file that
   selects a Jazz or Brush kit is believed as today.
3. The file's own kit program is heard: Standard and Room: the pop set (Room with more of the
   room microphones); Power: the big way; Electronic and analog kits: the pop set for now, later
   their own sets; Jazz and Brush as today.
4. **The way (era) is guessed from the band**, since a file does not say its year:
   - Four on the floor, open hats on the off-beats, strings or a clavinet or an electric piano, no
     synth share: **dead** (disco and 1970s pop).
   - The gate's rule holds (synths at least 13 % of the notes, a rock or synth-pop band): **big**.
   - Acoustic guitars or piano leading, few synths, a played (unquantized) drum part: **natural**.
   - Quantized, one velocity per drum, synth bass or pads, no gate: **tight**.
   - Otherwise natural.
   The verdict and its reason are printed, as the kick's and the gate's are. `PJ_POP_WAY` forces one.
5. The guess will be wrong often: an arrangement's instruments tell a style, not a year (the gate's
   scan found one in five doubtful). The ways are therefore kept mild enough that a wrong one is
   not a fault, and the scan is repeated over the same 1157 files before any way but natural
   becomes a default.

## 8a. The pop verdict: an algorithm for the director

The owner (2026-11-29): "we need to have an algorithm for the director that activates the 'pop'
mode -- pads, active drumming, shakers what else?" Candidates were counted on the collection: 5306
files with enough notes, labelled by their artist folders (477 pop, 284 rock, 20 jazz, 146
classical, 58 country and folk, 860 oldies). An artist is not a genre (a pop singer has rock
songs), so the labels are rough; the differences below are large enough to survive that.

**What tells pop from rock** (% of files; the drum cues among files with drums):

| Cue | Pop | Rock | Jazz | Country, folk | Oldies |
|---|---|---|---|---|---|
| A string ensemble or synth strings (2 % of the notes or more) | 60 | 14 | 25 | 36 | 17 |
| Any synth: pad, lead or synth bass (5 %) | 44 | 33 | 5 | 17 | 27 |
| Pads (2 %) | 24 | 9 | 0 | 12 | 4 |
| A synth bass | 21 | 4 | 0 | 2 | 3 |
| Choir or voice programs (2 %) | 32 | 15 | 10 | 12 | 19 |
| An electric piano (2 %) | 20 | 5 | 10 | 16 | 9 |
| Claps (1 % of the drum strokes) | 24 | 5 | 10 | 12 | 14 |
| Shaker, cabasa or maracas (1 %) | 32 | 12 | 25 | 15 | 19 |
| Tambourine (1 %) | 30 | 13 | 0 | 29 | 29 |
| Any of clap, tambourine, shaker | 59 | 25 | 35 | 40 | 47 |
| Busy drums (4 strokes a beat or more) | 59 | 40 | 40 | 33 | 36 |
| Sixteenths on the hi-hat | 24 | 13 | 20 | 0 | 4 |
| Four on the floor in half the bars | 19 | 11 | 10 | 12 | 7 |
| Parts, the median | 8 | 6 | 6 | 6 | 6 |
| **Against:** distorted guitars (10 % of the notes) | 16 | 57 | 5 | 7 | 14 |
| **Against:** an acoustic bass | 7 | 8 | 75 | 29 | 18 |
| **Against:** a jazz or brush kit selected | 1 | 1 | 45 | 8 | 4 |
| **Against:** the ride over the hi-hat | 23 | 40 | 80 | 33 | 33 |

- The owner's three: **pads** tell well but only a quarter of pop files have them; **shakers** tell
  well; **active drumming** tells a little (59 against 40) and is not enough alone.
- The best single cue is one not named: **a string ensemble**. Then the synth bass, claps, voice
  pads and an electric piano.
- The strongest cue against is **distorted guitars**.

**What did not tell pop from the rest**, though it is often proposed (the owner's pasted notes
among others):

- Quantized drums: 56 % of pop, 54 % of rock, 63 % of oldies. A property of MIDI files, not of pop.
- Tempo: medians 110 (pop), 115 (rock), 120 (oldies).
- Repetition of four-bar blocks (the likeness of bar N and bar N + 4): 0.72 pop, 0.76 rock.
- A singable one-note lead line: 66 % pop, 56 % rock, 55 % jazz.
- A steady backbeat: 50 % pop, 45 % rock, 60 % oldies. It tells pop and rock from jazz and
  classical (5 % and 27 %), which is its use below.
- Harmonic simplicity (how unevenly the twelve notes are used): the same for pop, rock and
  oldies; it only sets jazz and classical apart.

**The proposed rule.**

1. *Must hold:* a drum part played with sticks; a steady beat by the director's own finder (the
   backbeat, four on the floor, or claps on 2 and 4); not the director's jazz, not an orchestra,
   not Arabic (those verdicts come first).
2. *A score:*

| Points | For |
|---|---|
| +2 | synths (pad, lead, synth bass) 5 % of the notes |
| +1 each | pads; a synth bass; a string ensemble; an electric piano; choir or voice pads |
| +1 or +2 | one, or two and more, of claps, tambourine, shaker |
| +1 each | four on the floor; sixteenth hats; busy drums; an electronic kit selected; eight or more parts |
| -3 | distorted guitars 10 % of the notes (-1 for 3 to 10 %) |
| -3 | an upright bass carrying the bass line |
| -2 each | swung; the ride leading over the hi-hat |
| -4 | a jazz or brush kit selected |
| -1 | horns carrying a quarter of the notes |

3. *The verdict:* 3 or more: pop, and the pop set. Printed with its reasons, as the other verdicts
   are. Under 3 with a steady beat and sticks: today's stick kit (rock, and what is unclear).

**Tried on the labelled files** (with a crude beat test of my own in place of the director's):

| Threshold | Pop | Rock | Jazz | Classical | Country, folk | Oldies |
|---|---|---|---|---|---|---|
| 2 | 56 % | 15 % | 10 % | 0 | 32 % | 27 % |
| 3 | 49 % | 11 % | 5 % | 0 | 17 % | 16 % |
| 4 | 42 % | 7 % | 5 % | 0 | 5 % | 8 % |

- A quarter of the pop files failed only my crude beat test ("Stayin' Alive" among them, in which
  the gate's finder sees a backbeat in every window). With the director's finder the pop share
  should be well above half; that is to be measured when it is built.
- Called pop at 3: "Billie Jean" (8), "Believe" (10), "Dancing Queen" (8), "September" (8),
  "Hello" (5), "Hero" (3), "Baby One More Time" (3). Not: "Smells Like Teen Spirit" (0), "Caravan"
  (-8), "Every Breath You Take" (0), "Losing My Religion" (2).
- "Money for Nothing" scores 3 with its distorted guitar: the synths outweigh it. A rock piece
  with keyboards is this rule's doubtful case.
- "Losing My Religion" at 2 shows the gap: **acoustic pop** has none of the marks. It needs its own
  way in: acoustic guitars or a piano leading, an electric bass, a steady beat, no distortion.
- Arabic pop scores high (synths, strings, claps: 36 % at 3), so the maqam verdict must come first.

**Built as a starting point (2026-11-29;** the owner: "I don't care if it fails, we just need a
starting point"): `src/popmode.h`, `src/popmode.cc`, called by the file player where the jazz group
is tested (`src/midifile.cc`), printed as "(the director: pop (score 8: synths +2, ...))".
`PJ_POP_MODE` 0 never, 1 by the rule, 2 always; `PJ_POP_SCORE` 3.

- The score is the table above. The steady beat is a crude stand-in: a hundred drum strokes with
  a bass drum and a snare or claps, two dozen of each. The director's own verdicts (jazz, Arabic,
  an orchestra) are not consulted yet.
- What the mode does so far: in a pop piece a piano and an upright or fretless bass are not a
  jazz group, so the drummer keeps the sticks; the band plays in the studio room (decision 10,
  `PJ_POP_ROOM`); and `popPiece()` is there for the players. Nothing else reads it yet.
- First run on known files:

| File | Verdict | Before | Now |
|---|---|---|---|
| Billie Jean | pop, 8 | brushes, called jazz | sticks, not jazz |
| Believe | pop, 10 | brushes, called jazz | sticks, not jazz |
| Hero | pop, 3 | brushes, called jazz | sticks, not jazz |
| Hello (Lionel Richie) | pop, 5 | brushes, called jazz | sticks, but the director still calls it jazz (a ballad with a ride and some swing) |
| Stayin' Alive | pop, 8 | sticks | the same |
| September | pop, 9 | sticks | the same |
| Baby One More Time | pop, 3 | sticks | the same |
| Rosanna | not pop, 1 (swung) | sticks | the same |
| Ironic | not pop, 1 | sticks | the same |
| Losing My Religion, Africa | no verdict: the crude beat test fails | | the same |
| El Cumbanchero (a jazz file) | not pop, 1 | jazz | the same |

- The demo beats are drums alone, so only their drum cues count: the disco, machine and dance
  beats reach 3 or 4, the plain eighths 0.
- Known faults of this start: no verdict where the file's drums use unusual keys; pop and the
  director's jazz can both hold ("Hello"); acoustic pop is not found.

**Open:** country, folk and the oldies. A sixth of them come out pop. For a 1960s beat group the
pop set in its natural way is probably right, and the rock set would be wrong; to be judged by ear
when both exist.

## 9. Order of building

Each step ends with a before-and-after render of the same three or four pop files for the owner's
ear, and the kit tests.

1. **The choice.** `Kit::kPop`, the jazz group test, the rock test, the verdict printed. No change
   of sound yet except brushes becoming sticks where the test changes. Scan the file collection:
   how many files change kit, and which.
2. **The recording.** The drum room, the three microphone pairs and their mix, the kit placed by
   the mix (the natural way). The compressor, set by the director.
3. **The snare.** Its own tuning and damping ring; the rim-shot backbeat; evenness.
4. **The hi-hat.** The tight closed sound, the held half-open, the straight accent shapes.
5. **The player:** the backbeat, the loosening of machine-made files, section loudness (section
   7, points 1, 5 and 7).
6. **The toms and the crashes.** 10", 12", 16", damped, the fall in pitch; the shorter crashes.
7. **The ways.** Dead (needs the damping of step 3 and 6 taken further, a single-headed tom), big
   (join the built gate to the way), tight (the kit compressor).
8. **The era guess,** scanned over the collection, then switched on.

Steps 1 to 5 give a usable pop drummer in the natural way. Steps 6 to 8 are the eras.

## 10. What to measure

- **Kit choice:** over the 1157-file scan, how many files move from brushes to sticks, from the
  standard kit to the pop set, and a reading of twenty of each by title.
- **Evenness:** the spread of the backbeat's loudness and spectrum over a song, against the jazz
  set's on the same notes.
- **Decay:** the time for kick, snare and each tom to fall 30 dB, per way. Starting targets: dead
  0.15 to 0.25 s for the kick and under 0.3 s for the snare; natural about twice that; big by the
  gate's hold.
- **Levels:** each drum against the SoundFonts' as now (`tools/gmcompare.py kits`), per way.
- **Unchanged:** a jazz file and a Brush kit file must come out the same samples as before.
- **Cost:** the real-time margin with the pop set in a full band.

The ear decides between ways and settings; the measures only catch faults.

## 11. Not in this set

- Drum machines, analog or sampled, and the electronic pads.
- The sustained sub-bass kick, rolled hi-hats, snaps as a kit voice.
- Breakbeat loops and their sound.
- Side-chain ducking of the band under the kick.
- Rock (larger, louder, more room), metal, hip hop, electronic dance music: later sets.
- The player inventing fills or patterns the file does not have.

## 12. The listening set (proposed)

The same files rendered before and after every step. Chosen from the fourteen verdicts above for
what each one tests; all are in `~/midifiles/MIDI Collection`.

| File | What it tests | Today |
|---|---|---|
| `Billie Jean - Michael Jackson.mid` | a machine-made part: the backbeat on 99 % of the snare's strokes, velocity 110 with no spread. The loosening, and the jazz group test | brushes, called jazz |
| `MIDI_FILES/GROUPS1/BEE_GEES/stayin'_alive.mid` | the 1970s: a steady kick, 1036 hi-hat strokes, the backbeat in every window. Later the dead way | sticks, studio kick |
| `MIDI_FILES/GROUPS4/MARIAH_CAREY/HERO.MID` | a slow sung ballad (59 a minute): the kit under a voice, the compressor at low activity | brushes, the jazz ending |
| `REM - Losing My Religion.mid` | the natural way's home: an acoustic band, 3240 hi-hat strokes, half the snare strokes drags | sticks |
| `Baby One More Time.mid` | the boundary: late-1990s tight pop that the director calls "rock, funk or blues". Must come out as pop | sticks, studio kick |

A spare: `Believe (Cher).mid` (dance-pop, synths 42 % of the notes, brushes today).
