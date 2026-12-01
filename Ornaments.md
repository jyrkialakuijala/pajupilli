# Ornaments: playing into what is free

A plan, not yet code. The owner, 2026-11-30: instruments such as the jazz swoosh "can have
liberty of filling in stuff spectrally and temporally free areas of the spectrogram".

Section 2 is what the code does today (read from the sources and `JazzDrumming.md`, `Pocket.md`).
Sections 3 to 7 are proposed. Nothing here was measured or listened to for this document.

## 1. The idea

Think of the band's sound as a picture: time across, pitch up, loudness as ink. Much of the
picture is empty. Some of it is empty in time (a rest, the gap after a phrase), some in pitch
(nobody above 5 kHz, nobody between the bass and the melody), some in both.

An ornament is a sound the file does not ask for, which a player may add. The rule proposed
here is one sentence:

> A player with liberty looks at the picture and plays its ornaments into the empty parts, in a
> colour that fits the hole, and leaves the inked parts alone.

Two things follow that today's rules do not have:

- **Where** an ornament goes depends on pitch as well as time. A high hiss is free to sound
  under a low, busy bass line; it is not free beside a ride cymbal's wash.
- **What colour** an ornament takes can follow the hole. A brush nearer the edge of the head, a
  swirl nearer the cymbal's bell, a tap instead of a sweep: the same gesture moved to the band
  that is empty.

## 2. What exists today

Each of these is the idea in one special case. All of them look at time only.

| Who | What it adds | Where it may | Code |
|---|---|---|---|
| The brushes' swirl (the swoosh) | slaps, flat sweeps | where the melody is under 0.4 (`PJ_SNARE_ROOM`) | `src/snareinst.cc` |
| The tapping right hand | light figures, two or three taps | none under an active melody; an answer in the gap after a phrase's end; a soft 2 and 4 under a singer | `src/snareinst.cc`, `PJ_SNARE_TAPS_LISTEN` |
| A brushed stroke | more of a sweep, more meat | the more room after it (half a beat: none; a beat: all) | `src/snareinst.cc` |
| The cymbal's swirl | a sustained high hiss | where the melody is under 0.5 (`PJ_SWIRL_ROOM`), when the melody rests or returns, a hand free | `planCymbalSwirls`, `src/drumkit.h` |
| The pianist's foot | a tap | best where the swoosh is on, which it blends into (`PJ_FOOT_SWOOSH`) | `src/rideplan.cc` |
| The pianist | a crush, a turn, an enclosure, a roll | out of parallel movement; a voicing repeated four times | `Pocket.md`, `PJ_PARALLEL_ORNAMENT`, `PJ_REPEAT_ORNAMENT` |
| A long note | grows, or sinks | grows over a busy band, sinks over a quiet one | `src/longnote.h` |
| The tambourine | a gesture, or nothing | the file's note is a request; the player chooses | `src/tambplan.h` |
| The swoosh, ending | stops | before the final note | `src/midifile.cc` |

**The one measure behind most of them** is `melodyActivity` (`src/drumkit.h`, kept in
`SongClock::melody`): by the beat, 0 to 1, from the onsets of piano, guitar and leads from
middle C up.

**What it cannot see:**

- **Pitch.** A melody at C6 and one at C4 count the same. A busy bass line counts as nothing.
- **Sound that is held.** Onsets are counted; a long organ chord or a ringing ride is not there.
- **The other ornaments.** Two players can choose the same gap.
- **The ornament itself.** A slap and a long hiss ask for the same room.

## 3. The picture

**Made from the notes, not from the audio.** The band already keeps a registry of what is
sounding, with each note's level and a spectrum for its family (`SoundingSet`, `src/band.h`:
it is what the winds and the fretless bass tune by). The same registry, read by frequency band,
is the picture. From the notes it can be drawn for the whole file before playing (the director
knows what comes), and live from what is sounding now.

**What it needs added:**

- The drums and percussion, which the registry does not hold: a spectrum and a decay for each
  (ride, hi-hat, snare, kick, toms, shakers).
- The room's tail: a loud chord inks the bars after it.

**Its grain:**

| Axis | Proposed | Why |
|---|---|---|
| Time | the beat's partials (eighths and triplets) | `Pocket.md` already asks for "a budget for all the triplets shown in a bar, so that no two players fill the same partial" |
| Pitch | about 24 bands, each as wide as the ear's own | masking works band by band |
| Ink | level in dB, spread to the bands above and to about 0.1 to 0.2 s after | a loud low sound hides quieter ones above it and just after it |

**A cell is free** by degrees, 0 to 1: how far the ink in it lies under the level the ornament
would have there. Free means the ornament would be heard without covering anything.

## 4. Each ornament has a footprint

The part of the picture an ornament would ink: how long, which bands, how loud. To be measured
from renders, one ornament at a time; the bands below are placeholders until then.

| Ornament | In time | In pitch | Can it move its colour? |
|---|---|---|---|
| The swoosh's swell | a third of a beat to a beat | broad, high | yes: where on the head, how hard |
| A flat sweep | half a beat | broad, lower than the swell | a little |
| A brush tap ("tsut") | very short | high, narrow | yes: towards the edge is brighter |
| A slap | very short | broad, with the head's tone | no |
| The cymbal's swirl | bars | 2 to 16 kHz (`tools/test.py`) | yes: bell brighter, edge washier |
| The pianist's crush or turn | short | its own notes and their overtones | by octave |
| A bass ghost note | short | low | no |
| The tambourine's gesture | short to long | high | by the gesture chosen |
| A long note's swell | long | the note's own | no new ink: only more of it |

An ornament fits where its whole footprint is free, not only its start.

## 5. The liberty, and its limits

1. **The file's notes are always played.** Liberty is for what the file leaves to the player.
   The swoosh is the clearest case: no file writes the circling hand at all.
2. **Fill what is free in both ways.** A gap in time is not enough if the ornament's band is
   inked by something held; an empty band is not enough if the bar is crowded.
3. **Choose the colour by the hole.** With the ride's wash sounding, the swoosh goes darker or
   stays plain; with the piano low and thick, a bright tap; with nothing above the bass, the
   cymbal's swirl.
4. **One ornament to a hole.** The director deals the free areas, so two players do not answer
   the same gap. Who gets it: the one whose hand is free and whose role is nearest.
5. **Leave most holes empty.** Silence is part of the picture. A share, by style: little in a
   ballad, more in a fast piece, none in a final ritardando.
6. **The melody and the singer own their band.** Around a singer the bands that carry the
   consonants stay clear, whatever the map says about a single cell.
7. **Just over the threshold.** An ornament under what the band would mask is wasted work; one
   far over it is no longer an ornament. A few dB over, chosen and refined: success lives in
   subtlety.
8. **Convention before room.** A Baroque trill, an Arabic slide's shake, a pop fill at a
   section's end are placed by the style's rules. The map can thin them, never invent them.
9. **The rules that exist stay.** The swoosh stops before the final note; no cymbal swirl where
   no hand is free; the swirl goes with the ride's figure.

## 6. For the swoosh first

The swoosh is the right first player: it is the player's own from start to end, it sounds for
bars at a time, it is broad in pitch, and it already has the controls to move.

| Today | With the picture |
|---|---|
| Decorations where `melodyActivity` < 0.4 | where the decoration's own footprint is free |
| The swell's size by the strokes' weight | also by how much room there is in its band now |
| The brush's place on the head by the figure | also leaning to the band that is empty |
| Taps answer a phrase's end after two beats of silence | answer where the tap's band is free, even while a low part goes on |
| The cymbal's swirl by the melody's rests | by the top of the picture being empty for bars |
| A ringing ride and the swoosh both on | the swoosh darker or lighter while the ride's wash is in its band |

## 7. Steps

1. **Measure the footprints.** Render each ornament alone; its level by band and time.
2. **Draw the picture for a file** from the registry and the drum spectra; print it, as the
   director prints its other readings.
3. **Check it against the sound.** The same file rendered and analysed: does the picture drawn
   from the notes show the same empty areas as the audio's spectrogram? Fix the spectra until
   it does.
4. **The swoosh's decorations read it**, behind a knob, in place of the melody measure. Listen
   to both on the brush pieces.
5. **The colour follows the hole** (the place on the head, the swirl's place on the cymbal).
6. **The dealing:** one ornament to a hole, among the swoosh, the taps, the cymbal's swirl and
   the pianist's foot first.
7. **The other players:** the tambourine, the pianist's crushes, the bass's ghost notes.

## 8. Open, for the ear

- How full is right? The share of holes filled, by style and tempo.
- Does an ornament that avoids everything sound timid? Sometimes a player answers on top of
  the band on purpose.
- How far ahead does a player know the picture? A file player knows the whole piece; a live
  player only what is sounding, and guesses the next bar from the last.
- Whether the swoosh moving its colour is heard as fitting in, or as restless.
