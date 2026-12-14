# Jazz drumming: breaks, endings, and what the drummer does here

Notes for the drummer of a played jazz file (`-play`), collected 2026-11-26 from the author's
sources on brush playing and on how a jazz piece ends. What is built says so; the rest is the
plan. The code is in `src/midifile.cc` (the swirls, the ending) and `src/drumkit.h`.

## 1. What is built

- **The brushes' cymbal swirl ends before the final note.** A swirl planned into the ending is
  cut two bars before the piece's final note; one left under a second long is not played. The
  final note is the last chord: three or more pitched notes begun together in the last three
  seconds (a pickup into it and a late grace note after it are not it). Without such a chord it
  is the first note begun within a second of the very last.
- **The snare's own brush circles stop two bars before the final note.** The brushed snare's left
  hand circles of its own accord from the first brush stroke on and used to stop only when the
  song was over, so a woosh ran under and past the last chord. From two bars before the final
  note the brushes are off the head: no circling, and a swirl the file holds (key 40) is ended
  too. Strokes still sound. This holds for any band and any kit, not only with the jazz drummer.
- **The ending is marked.** With brushes (a jazz band's file) the drummer strikes the snare, the
  bass drum and a crash together on the final note, unless the file's own drums already strike
  there. `PJ_SWIRL_END=0` gives the earlier behaviour.

- **A proper ending for the file's own drums.** A triplet on the snare sets up the last beat,
  the beat before the final note is left open, and none of the file's drum strokes are played
  after the final note (with brushes each was a sweep under the last chord).

- **The drummer listens.** A cymbal swirl is no louder than 0.7 of the velocity the pitched parts
  play around it (`PJ_SWIRL_UNDER`), and the ending's strokes are set against the band's last
  notes (the bass drum a little over them, the crash under them).

- **The swirl's speed (2026-11-29, the owner).** A turn lasts 0.3 to 0.8 s whatever the tempo (sluggish past 1 s, jerky under 0.2), so the
  note value changes: a swung eighth (3 : 2) under 75 a minute, a quarter note to 160, a half note to 380, then a bar. A dense texture moves the
  first two borders down (to 64 and 150 at the most), a sparse one up (to 78 and 184), a two-feel to 60 and 150; decided by 8 bars, each kept unless 10 % past its border; a waltz has quarters to 205, then a bar; where the tempo moves in a phrase a turn is halved or doubled to stay within 0.25-1 s; outside jazz time by the tempo alone
  (`swirlTurn` in `src/rideplan.h`; `PJ_SNARE_TURN`, beats a turn: fixed). **A ballad turns in two beats (2026-12-02, the owner, of Over the Rainbow at 61
  turning a swung eighth, 0.5 s: "feel like the swoosh is going 4x per second, way way too much for a ballad").** Under ~85 a minute (dense 75, sparse 90) a turn is
  a half note, as the ballad's circle under the ride's figure; such a turn may last 3 s before it is halved. Over the Rainbow: the high band's swell 2.0 Hz -> 0.5 Hz. It was two beats, one under 71: at 110 (sixteengoing.mid) heard as perhaps twice too
  slow. The hand gathers speed into the beat and lets go behind it (`PJ_SNARE_SKEW` 1), the pull on the beat, the stronger on 2 and 4
  (`PJ_SNARE_TURN24` 0.35). A quicker turn is lighter on the head, as loud as before: within 1 dB at 2-6 kHz (`PJ_SNARE_TURNLOAD` 1; 0: 5 dB louder a doubling).

- **The swirl is a wheel (2026-11-30, the owner: "an independent wheel (rotator with real and cosine part)").** `src/snareinst.cc`: z = re + i im
  on the unit circle, z' = i w z, |z| held at 1; w' = (W - w) / 2 beats (`PJ_SNARE_INERTIA`): it keeps its own speed, and W is on its way to a
  new one two beats before it comes. The strokes that keep the time, as played (the ride 1, the foot 0.9, the bass 0.5, the bass drum 0.25: `SongClock::pulses`), push
  it, 0.22 of what it is off (`PJ_SNARE_PUSH`) over 40 ms, and its speed a little; between them, and alone, it coasts. The hand's angle is the arm's geometry on the
  wheel (the pull). So the swirl goes with the band, not the file's clock: in sixteengoing.mid the hand is within -2 +- 12 ms of the ride where the
  band is +- 36 ms about the clock; in goodbait.mid, whose band is 49 ms ahead of it, -1 +- 4 ms.

- **The swirl under the ride (2026-11-30, the owner: "too slow (not in the ideal range, or just confused)").** In sixteengoing.mid a turn was a quarter
  note (0.55 s, in the range), but its pulse weak: the snare alone in the 1.5-9 kHz envelope 0.14 at once a beat, 0.05-0.07 at the slower rates and
  between. Two causes: the right hand, which was on the ride, circled on the snare too, the other way round, half a turn behind; and the
  turns differed from one another (weight, place, the stronger 2 and 4). Where the right hand keeps the time (three strokes of it on the ride in the two bars
  around, or seven on the hi-hat; `SongClock::handKept`) it neither circles nor taps nor slaps (`PJ_SNARE_HAND`), and the left hand alone, over two beats in and out, is steadier
  (`PJ_SNARE_STEADY` 0.8), its 2 and 4 less marked, bears down more through the pull (`PJ_SNARE_BEAR` 1.6) and takes the missing hand's weight (`PJ_SNARE_ALONE` 2.2: as loud as before within 0.2 dB).
  Then 0.39 at once a beat, 0.02-0.04 slower. Nothing changed where no ride is kept (goodbait.mid). (Since 2026-12-01 the sweep mostly lifts under the ride: below.)
- **The swirl goes with the ride's figure (2026-11-30, the owner: "if there is a repeating ride pattern of r---r-r- then this pattern must match the
  swoosh pattern", "two ding, ding-a's match a swoosh", with notes by tempo).** `planRidePatterns` (`src/rideplan.h`) finds where the ride repeats it (two beats long; one
  and four are looked for too): three of five figures in a row exact, three bars or less of something else belonging to it. While it lasts and the right hand is on
  the ride, the wheel's turn and place are the figure's (the bar's quarter note 60 / x):

  | a minute | the swoosh | turning on | swelling on |
  |---|---|---|---|
  | under 85 | a wide circle a figure | | 2 and 4 |
  | 85-150 | a lazy figure of eight over two figures | 1 and 3 | 2 and 4 |
  | over 150 | short lateral strokes, there and back a figure | every beat | through the skip, a snap on 2 and 4 |

  4 % of hysteresis at a border; outside a figure the swirl as above. `PJ_SNARE_FIGURE` (0: off), `_WAY` (0-3, one of them), `_DEPTH` 0.6 (how much it swells), `_LOAD`, `_CREST`.
  This is how it sweeps where it sweeps under the ride; whether it does is the next bullet. How the table came to be, by ear (2026-12-01):
  - At 110 one swoosh a bar "is better"; half a bar "was just confusing" (that file had the short strokes of "over 150").
  - At 180 the short strokes "sound right".
  - At 130 there was first an oval (way 2: turning on 2 and 4, swelling on 1 and 3 through the skip; `PJ_SNARE_FIGURE_OVAL` 115 brings it back above 115): "something is off", "the ride
    hides the swoosh and perhaps gets it confused". [M] it was 7 dB or more under the ride all through the bar; the eight comes up to the ride (-1 and +1 dB) just before 2 and 4
    (`research/jazz_drums.md` 5.6b). So the eight goes to 150.
  - The eight is lopsided: the brush moves at 0.17 at its left end, 0.30 at its right; at 130 the lull on 3 is 5 dB deeper than on 1. Left as heard. Beside it an even oval, the round (a round a bar, its ends on
    1 and 3 and alike, swelling on 2 and 4; `PJ_SNARE_FIGURE_ROUND_LOAD` 2.6): "now I can hear the round and eight, both"; "I don't know which is better -- I need more time and experience,
    can we keep both in a meaningful way". Eight bars at a time the round where the melody is at least as busy as in the piece's middle phrase (the median of `melodyActivity`, within 0.45 to
    0.85), else the eight; the hand goes over in about two beats. `PJ_SNARE_FIGURE_ROUND` -1 so (the default), 0 the eight, 1 the round; `_ROUND_AT` a fixed busyness.
- **The sweep under the ride: mostly not (2026-12-01, the owner's notes: the sweep and the ride's time trade places, the cymbal masking the sweep; they overlap in a ballad with a stick and a brush, under a
  brushed ride in a trio, in transition bars; then "lifts is better", of 110 and 130).** While the ride keeps the time (`SongClock::rideKept`, three strokes in the two bars around) the left hand:

  | where | the left hand |
  |---|---|
  | under 85 a minute (out again over 90), or a Brush kit (its ride brushed) | sweeps on |
  | the ride's figure over 150 a minute | sweeps on, the short strokes (liked at 180) |
  | elsewhere | lifts after the ride's first beat |
  | the bar before the ride | the sweep grows, to 1.35 of its weight |
  | the ride's last bar | the sweep comes back |

  Lifted, "the remaining brushes should be more rhythmic, simple, repetitive and less loud": a soft dry tap on 2 and 4 and nothing else (`PJ_SNARE_UNDER_VEL` 40; 0: none; lower than about 40 is the calibration's
  floor), left out where the file strikes within 0.15 beat; the file's own strokes short, not drawn on, and 6 dB softer (`PJ_SNARE_UNDER_DB`), off 2 and 4 another 4 (`_OFF_DB`). `PJ_SNARE_UNDER_RIDE` 0 all this, the default;
  1 the sweep goes on as before (and with it the round and the eight at 85 to 150). [M] the snare alone: at 130 it is over -50 dB 11 % of the time (27 with the strokes drawn on), the 95th percentile
  -43 dB (-33), the taps' peaks -38; at 110 8 % (24), -46 (-36). At 82 (Squeeze Me) and 180 (There will never be another you) nothing changes. The files hardly write it: 15 of bushgrafts hold a swirl two
  beats or more, 34 of their 189 beats of it under the ride; by their programs most have the Jazz kit, a stick on the ride. Not heard: the plainer strokes. Not built: the looped swoosh of electronic grooves.
- **A slow sweep is louder for its speed (2026-12-01, the owner: at 82 "could be a bit louder, it doesn't seem to do its work"; "the slower woosh needs to be respectively louder, perhaps there is less
  friction or energy loss with the membrane").** The circle's weight 2.2 to 4.0 (`PJ_SNARE_FIGURE_SLOW`), by the round's seconds (1.46 at 82; 0.9 to 1.5 times): -56 to -52 dB at 1.5-9 kHz (the median of the snare
  alone), as at 110, the swells on 2 and 4 8 dB over 1 and 3 (6 before). Then the grain bites more the slower the sweep (`Brush::setGrip`; why not more weight: `research/jazz_drums.md` 5.6b):
  1.39 at 1.46 s (`PJ_SNARE_SLOW_GRIP`), in proportion to the seconds (`_EXP` 1; 4 at most), the ballad's sweep by its seconds alone, x 0.93. At 82 -50.1 dB, the ballad at 62 +1.4, at 50 +3.2, its slaps
  as they were. Heard at 1.5 and x 1: "all good, perhaps the slow grip can be 0.5 db less loud", hence these.
- **The ride's skip.** The owner's notes (a dotted eighth at 80, a triplet at 120, 60 : 40 at 160) are straighter at speed than our drummer's swing (0.71, 0.70, 0.66 of the
  beat): not changed, the ride being good by ear.
- **A slow ballad's backbeat (2026-11-30, the owner's notes).** Under 85 a minute (out again over 90), in jazz and in four, the right hand free, the file's
  drummer not on the snare in the bar before nor in it (a swirl it holds two beats or more is the sweep): the left hand sweeps round in two beats, constant (no pull, no phrase shaping), the right, lifted between,
  slaps dry and flat on 2 and 4, 6 ms behind the beat at 85 a minute to 22 at 55 and under; where little happens in the melody a feather-light tap on the swung "and" of 2 and 4 (a fifth of a
  slap) and, half the times at the end of eight bars, a firmer one on the last "and". Under a busy melody, a singer or a bass solo the slaps alone, 4-6 dB softer. [M] a ballad at 62: the slap
  16 dB over the sweep (1.4 nearer since the slow sweep's grip, above), the ghosts 12 under it. (The hands the other way round than in the notes: our left sweeps.) `PJ_SNARE_BALLAD`, `_VEL` 84, `_GHOST` 0.2, `_LAY` 1. The owner (2026-11-30): "the slaps seem great now".
- **The drummer's own strokes on the file's scale (2026-11-30).** The taps and slaps the drummer adds skipped the drums' calibration (`drumVelocity`) that the file's strokes get: a tap was as fast as a file's stroke
  of velocity 100, a slap beyond any. Now as a file's slap of 72 (taps; the others 12 under) and 80-100 (`PJ_SNARE_OWNCAL`; `PJ_SNARE_TAP_VEL`): the taps 4-5 dB softer, the slaps more.
- **Weight and taps (2026-11-30).** The swirl's weight goes over two beats to what a key 40 or a stroke asks (it jumped 5 dB on each press and release of
  a file's key 40). The taps fall on the band's beat (`SongClock::bandLate`), no tap and slap together, and no taps at all under an active melody.
- **The swirl lags and catches up (2026-11-29, the owner's notes).** The hand lands behind the band's beat by 2 + 16 y ms (at most 4 % of a
  beat) and, the deeper y, trails more through the round and catches up more. y (0 tight .. 1 deep) goes by the song (`planSwirlLag` in
  `src/rideplan.h`): deeper in the first solos, a two-feel, under a sparse melody, through the last eight bars, in a break, and over the four bars before a
  section, where it is let go on its first beat; tighter in a shout, under a busy melody, where the band is loud; walking at most 0.55. `PJ_SNARE_LAG` scales it (1).
  The cymbal's swirl has its own time, not this.
  Known: the sound's loudest is 0.16 of a turn (90 ms at 110) after the hand's pull, by the place on the head, with any pull or none; `PJ_SNARE_CREST` (0; 0.16: the sound on the beat).

- **Where the swoosh is decorated, and where the brush changes drums (2026-11-29, the owner).** Decorations are kept for where not much
  happens in the melody (`melodyActivity`, by the beat: the onsets from middle C up): the swirl's slaps and flat sweeps
  (`PJ_SNARE_ROOM` 0.4), its taps (none under an active melody; the answers in the gaps as before), the cymbal's swirls (`PJ_SWIRL_ROOM` 0.5). The brush goes to the cymbal and back where the melody comes
  again, in the bar after a rare crash, or where the melody rests (`PJ_SWIRL_MOMENTS` 1; `planCymbalSwirls`), by the piece's own bars. No cymbal swirl where the ride or the hi-hat keeps the time (a stroke and a half a bar): no hand is free.

- **The swirl with two hands, the tapping hand listening.** When the file gives no snare strokes,
  the left brush circles and the right taps light figures (three two-bar phrases in four,
  `PJ_SNARE_TAPS`). The file player reads the song for it (`PJ_SNARE_TAPS_LISTEN=0`: off):
  - under a singer's phrase the taps are thinned to a soft 2 and 4;
  - after a phrase end of the lead (the singer; without one, a wind playing one note at a time)
    with two beats or more of silence, a short answer of two or three taps in the gap, from half a
    beat after the last note;
  - in a bass solo (two bars or more without the lead, the bass busy or high, the others no
    busier than it) only the lightest 2 and 4, in every other phrase.

- **The snare's swirl is higher, and the kit stands further back (2026-11-29).** The swirl's hiss
  (2–6 kHz) now leads its membrane (`research/jazz_drums.md` 5.6a). The drums of a jazz set with a grand
  (jazz, a piano and an upright bass, or the brushed snare) stand 1.5 m behind the band's line
  (`PJ_DRUM_BACK`, 0: as before), direct 27 % instead of 45 %, and the grand's room microphones hear them.
  Their loudness stays within 0.5 dB and their time is unchanged.

- **The drums send their highs up and down (2026-11-29, `PJ_DRUM_UPDOWN` -10 dB; 0: as before).** Snare, toms,
  cymbals, hi-hat: above ~400 Hz (a brushed snare 1 kHz) strongest along the head's axis both ways, 10 dB weaker in
  its plane, power kept; the bass drum, whose head stands, ahead and back; the lows all round. Loudness
  at the microphones made up per drum (ride 2.8, crash 3.1, hi-hat 2.1, brushed snare 1.0, snare 0.8 dB). The
  trumpet's forward beam was there already (`Tube::beamOn`). No measured drum directivity was found.
- **The cymbals 6 dB louder (2026-11-29, the owner: "much too silent, perhaps +8 db", then "perhaps 2 db too much").** The ride (`PJ_RIDE_DB` 6), the
  crashes, the splash and the china (`PJ_CRASH_DB` 6), direct sound and reverberation alike, in a room; the hi-hat
  as it was.
- **A swaying cymbal turns its reverberation (`Room::setSway`, `PJ_CYM_SWAYREV`).** The plate's rock swept only
  the direct sound and wall reflections; its highs now enter the reverberant field along directions that turn with it,
  and what goes towards the audience is half taken. With today's levels it is heard on the ride, hardly on the
  crashes: the level trims (crash +27 dB) lower a cymbal's reverberation by as much. `PJ_CYM_REVERB=1` (default 0)
  makes up the trim over the grand's: the crash's reverberation 16 dB up.

- **The pocket (2026-11-29, `planPocket` in `src/rideplan.h`, `PJ_POCKET`).** The director, the drummer and the bassist agree
  who is ahead and who behind: wide (the bass early, the drummer behind), driven (the reverse), a climax (both
  early), a ballad's syrup (both behind), interplay (a trio in which nobody keeps the time: each floats, one in turn holds the
  reference, all meet on beat 1 of every four bars). Their offsets follow coupled differential
  equations whose coupling keeps the tempo (one early, the other pulled behind), driven by the tempo
  to come, the grooves, the band's level and its rise, and the swing course. At most 8 ms for the bassist, 12 the drummer, 18 the
  pianist. A player who leans in the file keeps it and the other answers; a pianist who played the file in is left alone. Each
  drum has its own place: the foot on the beat or early, the comping snare behind, its accents on it, the
  feathered bass drum with the bass, the bombs ahead, the tom fills free. It moves times only; the notes added, muted, cut short or left out around it (the snare's ghosts
  on the middle partial, the bassist's dead notes, the comping chords) are in `Pocket.md` 1.3.
  In full: `Pocket.md`; the reasons: `Microtiming.md`.

- **The room by the tempo (2026-11-30, `PJ_JAZZ_ROOM` 1; 0: the hall as before).** The owner: "fast jazz should
  use small hall, ballads can still use the hall", and of "Cubano Chant" at 190 a minute: "better with small
  hall". The hall's 1.8 s runs fast notes together. A jazz piece under 80 a minute (`PJ_JAZZ_ROOM_SLOW`, the
  director's ballad) keeps the hall (2500 m3, 1.8 s); from 160 a minute (`PJ_JAZZ_ROOM_FAST`) up it plays in
  the small hall (600 m3, 0.95 s); between them in a room between the two (at 113 a minute about 1230 m3, 1.3 s).
  Only where no room was asked for with `-room`, and after the rules for timpani, an organ, Arabic music and
  pop. The kit stands behind the band's line in the small hall as in the hall.
- **The güiro up (2026-11-30, the owner of the same piece: "guiro doesn't seem loud enough").** 3 dB over the
  SoundFonts' level (`PJ_GUIRO_DB`), and its soft scrapes brought nearer its firm ones: a velocity under 96
  moves half the way to 96 (`PJ_GUIRO_SOFT` 0.5; 0: the fonts' curve). In that piece the long scrape, the
  pattern's accent, is written at velocity 45 against the short strokes' 86 and came out about 8 dB under
  them.

Not built: everything below, but for these taps (part of section 4's singer and bass solo rows).

## 2. Brush breaks

Brushes have no rebound, so a break lives on contrast and sideways motion, not on volume.

- **Wash against silence.** The groove is a continuous sideways sweep. Lifting a brush takes the
  friction bed away, and sparse taps, rim shots and bass drum accents stand out against it.
- **Sideways fills.** Fast single strokes are played by turning the forearm (a door knob) or
  wiping the tips back and forth, not by vertical wrist strokes.
- **Slaps and dig-ins.** The wire fan pressed flat is a choked slap; let rebound, a ringing
  tone. Alternating the two phrases like a horn.
- **Handle and rim.** The shaft on the rim, or the wires flopping onto the head after a rim
  hit, is the sharp punctuation of a loud break.

The players' vocabularies:

| Player | Way |
|---|---|
| Philly Joe Jones | rhythmic scrapes, sharp off-beat snare and bass drum, triplets, rim clicks |
| Papa Jo Jones | the left hand circling throughout, the right in light triplets over snare, hi-hat and ride, back into the sweep on beat 1 |
| Ed Thigpen | toms and snare as pitched voices, the hi-hat foot on 2 and 4 |
| Jeff Hamilton | the spread wires dragged under light pressure: a buzzing swell let go into a cymbal |

Trading fours:

- The feet keep the form: a quiet hi-hat on 2 and 4, or feathered quarters on the bass drum.
- Space is an accent: two beats with no sweep at all hold more tension than a flurry.
- The way out: the sweeping hand lands a little ahead of beat 1 (the "and" of 4), so the swish
  is already moving when the chorus starts.

## 3. Endings

An ending is agreed as it happens. The drummer signals it and matches how the last note dies.

| Ending | What happens | The drummer |
|---|---|---|
| The tag | the last four bars (iii-VI-ii-V) three times, then beat 1 | buoyant twice; the third time a setup fill in bar 3 or 4 |
| The Ellington ending | the rhythm section stops in the last bar, the piano plays a free flourish, then one chord | silent through the flourish; snare, bass drum and crash on the chord |
| The trash can | a long held last chord | a free swelling roll over cymbals, snare and toms, cut off with the leader |
| Vamp and fade | a two- or four-bar figure repeated | ride to hi-hat, sticks to brushes, down to nothing |

The last four bars:

1. Bars 1-2: steady time (an unbroken sweep with brushes).
2. Bar 3: opening up: a tom note, a snare accent on the "and" of 2 or 4, a cymbal swell.
3. Bar 4: no routine time. A setup figure on beats 1-3 (a triplet fill, two dotted quarters);
   beat 4 open, or a pickup on "4-and".

The last bar, by how the melody ends:

- **On beat 1:** snare, bass drum and a warm crash or the ride's bell with the bass's root. Let
  it ring if the band holds; choke it if the band cuts off.
- **On the "and" of 4 (the push):** caught with snare and crash, held over the last bar; perhaps
  a soft tap two beats later.
- **Slowing down (a ballad):** no steady time; a soft swell or sweep under each of the last
  notes.
- **Three beats of silence after beat 1:** a short comment on snare and toms, closed by one
  quiet stroke on beat 4.

With a singer: never cover the last consonant; stay under the voice; wait a moment for the
phrase to settle; place the last tap under the held note, not on top of it. In a vocal cadenza,
out of time.

With a horn: match the last note's envelope. A short cut-off: the cymbal choked. A held high
note: the cymbal left to ring.

The cymbal's decay: an unchoked crash ringing four seconds after a tight cut-off spoils it.

## 4. When the snare's brush swirl stops

The continuous swirl is a carpet of soft noise; lifting the brush pulls it away, and the ear
turns to whatever is left. The author (2026-11-26): `-play` "can take full control of this and
decide to stop it even if it is requested in the midi file".

| Moment | What the drummer does |
|---|---|
| A solo break (2 or 4 bars alone at a chorus's top) | the sweep lifted on beat 1; back with a tap or a fresh sweep when the band returns |
| A singer whispering, speaking, or out of tempo | sparse taps or silence on the snare, soft quarters on the hi-hat: the hiss masks consonants |
| Before a lift (to the ride, to sticks; A into the bridge; the head into the first solo) | the swirl stops a bar or half a bar before: the air makes the entrance land |
| Stops, hits, kicks, stop-time | the sweep stopped dead on the cut-off (a light tap, or the wires pressed into the head) |
| Between sections | no sweep in the bridge of an AABA tune (bass, hi-hat on 2 and 4, light taps): the return in the last A is warm again |
| A bass solo | a tiny slow circle at the head's edge, or only the lightest taps |

Leaving the swirl: not snatched up (a "zip"), but resolved into a soft tap on 2 or 4, or slowed
and lifted at a phrase's end.

Built of this: only the two bars without swirl before the final note (section 1). The rest is not
built yet.

## 5. Next steps, in order of use

(The ride and the hi-hat in the groove, their accents, swing and variation: `Hihat.md`.)

1. A setup figure in the bar before the final note (so the hit is not a surprise).
2. The final crash choked when the band's last note is short, left to ring when it is held.
3. The push: detecting a final chord on the "and" of 4 and catching it there.
4. The drummer under the singer's last phrase: softer, and the last tap after the last consonant.
5. A slowing ending: the sweep given up, swells under the last notes.
6. Breaks: lifting the sweep for a soloist's pickup, and the way back in on the "and" of 4.
7. Section 4: the swirl dropped for breaks, soft singing, bass solos, stops and the bridge.

- **The swoosh 2 dB softer, two hits a turn, the trio's bass (2026-12-11, the owner).** "the jazz swoosh is 2 db too loud":
  `PJ_SNARE_SWOOSH_DB` (-2.5) scales all a lying, drawn brush gives (its press on the head and the wire ends' hiss,
  `Brush::setRestSound`, `heard()`); the strokes as they were. The head answers back, so -2.5 of gain is -2.0 heard (the swirl
  alone at 80 / 120 / 170 a minute: -1.9 / -2.1 / -2.0). Not by a lighter hand: that fell 2.0 dB at 120 but 3.0 at 170, its
  grain changing. "the brushes should hit on two places of the circular jazz swoosh roughly 180 degrees of in phase": a
  second pull `PJ_SNARE_PULL2AT` (0.5) of a turn after the first, as strong (`PJ_SNARE_PULL2` 1; 0: one, as before), both
  x0.7 as wide (`PJ_SNARE_PULL2WIDE`) and x1.75 as strong (`PJ_SNARE_PULL2GAIN`): the swirl's swell once a turn -18 dB, twice
  a turn -4 dB against the one pull's once (it was -9), the level +0.1 dB. "make the double bass in jazz trio (piano, drums,
  upright bass) -- 3 db louder": `PJ_TRIO_BASS_DB` (3) on a jazz file whose parts are pianos, the upright and the drums alone
  (`gJazzTrio`, from the whole file; Autumn Leaves +3.00 dB, goodbait with its guitar unchanged). Listening:
  `listen/1211/swoosh/goodbait-hits{1,2}-{drums,full}.wav` (0:38 on, 32 s; both -2 dB). Heard 2026-12-12: "this sounds better" (hits2): two hits stay the default.
- 2026-12-12, the brushes by the owner's notes (four pasted guides and the owner's own words), all defaults, each with its knob
  to go back:
  - **Circles** (`PJ_SNARE_CIRCLES` 1; src/rideplan.cc swirlTurn, src/snareinst.cc): "you typically play two or four slaps per
    full circle, rather than just one"; the left hand "roughly one full rotation every two beats". A ballad's circle a bar
    (up to 5 s), its two pulls on 2 and 4; medium and up a circle in two beats, a strong pull on 2 and 4 and a light one on 1
    and 3 (`PJ_SNARE_PULL13` 0.4); a waltz's a bar at every tempo, one pull on 2; a beat or less (cut where a slow tempo asks)
    two alike, as heard on goodbait ("this sounds better"). goodbait's swirl now `hhhh…` (was `qqqq…`). The swirl alone, its
    swell at half the beat rate (2 and 4): -7 dB at 80, 120 and 170 a minute; at the beat rate -17 / -10 / -12.
  - **On its own weight** (`PJ_SNARE_LIE` 1, `_LIE_N` 0.25 N): "swooshing brush is not pushed towards the membrane but is there
    more or less on its own weight, perhaps a bit of the weight of the hand". The circling hands lie with 0.25 N (x0.85..1.15 by
    the dynamics, a little by the turn), never pressed into the pull: the beat in the circle is the speed alone (its swell on 2
    and 4 1-3 dB less than with the press). What the press did for the loudness is the sound's gain, as load^0.84
    (`_LIE_EXP`): the swirl alone at 80 / 120 / 170 within 0.4 dB. (The pressed loads were 0.08-0.2 N, peaks 0.28.)
  - **The 20-degree lie** (`PJ_SNARE_LIE_DEG` 20, `Brush::setLie`): "the angle between the brush and the drum membrane can be
    20 degrees" (a pasted guide: 10-15). The far ends hang lowest, by the fan's 4 cm along the wires at the angle, 0.14 of it
    left by the wires' bend (2 mm, as the random spread before), each a little off the line. +1.0 / +1.25 / +1.6 dB at 80 /
    120 / 170 (more ends together on the head), `PJ_SNARE_LIE_DB` -1.3 taking it back. The snare's brushes only; the cymbals'
    and toms' as before.
  - **Flicks** (`PJ_SNARE_FLICK` 1, `Brush::flick`): "when you hit the drum with a brush, you want the brush to naturally
    rebound from the membrane about 2 cm up"; "it doesn't need to be hit hard but can be a bit of a whipping motion but still
    gentle"; "don't try to mute the sound by pressing into the drum but keep brushes without much pressure on the tip". Every
    stroke not drawn on (taps, slaps, the flat ones, the ballad's) follows through 0.4 of its old press (`_FLICK_FOLLOW`), does
    not stay, and rises at sqrt(2 g 0.02 m) = 0.63 m/s (`PJ_SNARE_REBOUND`); the drawn sweeps' press 0.4 too. Strokes alone
    peak within 0.5 dB of before (`_FLICK_GAIN` 1).
  - **Snares off in a trio** (`PJ_SNARE_BRUSH_WIRES` -1; `jazzTrioFile()`, src/band.cc): "some drummers remove snare wires
    from the snare drum when they play with brushes -- 'this improves articulation'". The strainer (`Snare::setWires`, unused
    before) off for the brushed snare when the file is pianos, the upright and the drums alone; on with more players. 0: always
    off; 1: always on.
  - Not done from the guides: the right hand playing the ride's figure on the snare (taps on the beats, sweeps on the and of 2
    and 4); the waltz's broad sweep on 1 (the first guide: the accent on 2, kept); linear strokes for straight eighths and bossa;
    the right hand's whispers in a ballad.
  Listening: `listen/1212/brushes/{goodbait,romantic,miyako}-{before,after}.wav` (before: all five knobs back).
  Heard: "after got better in swooshing". Then: "let's go to 15 degrees from the long guide then, build the right hand playing
  the ride pattern on the snare, straight strokes instead of circles for straight eighths and bossa, and the right hand's soft
  whispers in ballads".
- 2026-12-12, later. "upright bass can be 0.5 db lower in volume": `PJ_JAZZ_BASS_DB` (-0.5) on the double bass in a jazz band's
  file (the trio's +3 with it: +2.5); goodbait's bass -0.50 dB. "ride symbal could be 1 db lower": `PJ_JAZZ_RIDE_DB` (-1) in
  src/drumkit.cc drumLevelDb (the drums' gains are not the parts' gmGain), in a jazz piece or band; goodbait's ride -1.00 dB.
  Then the four asked from the guides:
  - **15 degrees** (`PJ_SNARE_LIE_DEG` 15): the swirl alone +2.1 / +2.6 / +2.9 dB at 80 / 120 / 170, `PJ_SNARE_LIE_DB` -3.2
    taking it back: -0.6 / 0.0 / +0.5 dB against the circled swirl of 2026-12-11.
  - **The ride's pattern on the snare** (`PJ_SNARE_RIDEON` 1, src/midifile.cc after planGrooves): with the brushed snare (Brush
    or Jazz kit), from 90 a minute, in the 8 bars no louder than the piece's middle phrase, the ride's strokes (51, 59) become
    right-hand taps (38) at x0.55 of their velocity (`_RIDEON_VEL`), the skip x0.8 of that, drawn on as each tap is; the left
    hand's sweep goes on under them. goodbait `ssss--s----sssss---s` (285 strokes); Blue Bossa, Desafinado too (their straight
    eighths: the guide's "short taps (eighth notes)").
  - **Lines for straight time** (`PJ_SNARE_STRAIGHT` 1; SongClock::straight: straight eighths, a Latin groove in straight
    eighths (not the loose Latin reading alone: it took goodbait), or the director's count under 30 % of the off-beats swung,
    `Direction::swingShare`; Carnival 8 %, Inasent 17 %; these files' Blue Bossa and Desafinado are played swung, 90 / 78 %): the left hand there
    and back in a line (the wipe, its bow 0.08), a stroke a quarter note (a turn two beats), a pull in each.
  - **A ballad's whispers** (`PJ_SNARE_WHISPER` 1, `_DB` -8): between the slaps the right hand draws a short stroke inward from
    the right of the head on each triplet (each eighth in straight time), over 0.7 of it, lifted for the rest, on the brush's
    weight. Printed: "(the brushes: a ballad's hands from ... s ...)". Inasent from 8.3 s.
  Listening: `listen/1212/brushes2/{goodbait,carnival,inasent}-{before,after}.wav` (before: these off, 20 degrees).
  Verdict (2026-12-12): "I like the after for all brushes2 pairs": all kept as defaults.

- 2026-12-13: "make jazz upright 0.5 db less loud": `PJ_JAZZ_BASS_DB` -1 (from -0.5).