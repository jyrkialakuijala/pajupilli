# The guidance language

A text that leads the ambient synthesizer through a piece: what it should be like, and when. It is made for music that follows something else,
such as a film, a talk or a walk. The synthesizer still chooses the notes, chords, scales and players by itself.

    # before sunrise: one voice over the water
    0 tension=0.10,brightness=0.10,electronic=0.05,grains=0.00,motion=0.05,solo=1.00
    # wind: the waves grow
    1:28 tension=0.70,brightness=0.55,electronic=0.40,grains=0.65,motion=0.75,solo=0.20
    # evening: the end, silent from here
    2:50 tension=0.05,brightness=0.10,electronic=0.05,grains=0.05,motion=0.05,solo=0.90

`guidance-example.txt` is a whole one.
How a program or an AI agent uses it for a video: [SPATIAL_VIDEO_AMBIENCE.md](SPATIAL_VIDEO_AMBIENCE.md).

## Lines

- **A cue**: a time, a space, and `name=value` pairs with commas between them.
- **The time** is from the start, in seconds (`20.7`) or minutes and seconds (`1:28`, `1:05.5`). Each is later than the one before.
- **A value** is from 0 to 1.
- **`#`** starts a line that names the next cue. The page shows the name when the cue comes; it does not change the sound.
- Empty lines are skipped.

There are 2 to 500 cues. The last one is the end of the piece, from 0:30 to 180:00. At least one cue says `solo`.
A mistake is refused, with the number of its line; nothing is guessed.

## Names

| name | 0 | 1 |
|---|---|---|
| `tension` | consonant, resting chords | rough, dissonant chords |
| `brightness` | soft and dark | bright: bows near the bridge, hard mallets, winds and brass blown hard |
| `electronic` | the orchestra | synthesizers |
| `grains` | pads, long notes | granular: short notes and particles, struck and plucked players |
| `motion` | slow chords, few new notes | chords change often, many new notes |
| `solo` | the whole ensemble, loudest | the soloist alone, quietest |
| `side` | the light is on the left | on the right |
| `height` | at the bottom | at the top |
| `spread` | in one point | all over the picture |

- `side`, `height` and `spread` say where the light of a picture is. If any cue has one of them, the grains, the struck notes, the pads, the
  strings and the piccolo sound from there, in one of pajupilli's own rooms (`src/room.h`): a hall with its reflections, 65 degrees to either
  side of its microphones and from the floor nearly to the ceiling. High up a sound is further away and has more of the room in it. A grain or
  a struck note starts somewhere in the light and stays there; the pads, the strings and the piccolo follow it at 2 m/s at most, so that their
  pitch does not bend. The soloist, the contrabass and the drums stay on the stage. A name that no cue has is then 0.5 (`spread`: 0.3).
  Without all three, everything has its usual place. There are no small waves on these three.
- `solo` is also the intensity: the lower it is, the more players there are and the louder they play, about 9 dB from one end to the other.
  Who the soloist is, is chosen on the page (or with `-soloist=`), not in the text.
- `tension` is a wish. In a chord progression each chord has its own tension, which the wish scales, so that a progression can still resolve.
- With `grains`, the harmony stays: the short notes are of the same chord.

## Between the cues

A value goes smoothly from cue to cue, without steps. To make a fast change, put two cues close to each other.

On this course there are small waves, so that it lives between the cues, too: each name has its own, from about 24 s down to 1.5 s long, as strong
in every octave of lengths (1/f, "pink"). On a cue there is none: there the value is what the text says. In the middle of the range they are
about 0.1 up and down, now and then 0.2; towards 0 and 1 they vanish, so that 0 and 1 stay just that. None is as high as the culmination.

A cue may leave names out: such a value goes on towards the next cue that gives it. Before the first cue that gives a name, its first value
holds; after the last, its last. A name that is in no cue is 0.3 throughout (but for `side`, `height` and `spread`, above).

## What the synthesizer adds

- **The culmination** is the cue with the lowest `solo`; if there are several, the one of them with the highest `tension`. Only cues between 10 %
  and 95 % of the length count. There comes the cymbal crash, prepared by the build-up before it, with one of the climax chords.
  If `electronic` is low there (under about 0.5) and `solo` is, too, a long timpani roll leads to it, and a concert bass drum is struck on it.
- **A rising `tension`** (by more than about 0.1 in 7 s) is heard as a climb. An arpeggio goes up in waves, from 3 notes a second to 10 before the culmination. Dark instruments
  begin it (marimba, pizzicato or harp), then a celesta or a music box joins, and in the last part a vibraphone, glockenspiel or xylophone an octave higher. Its notes are at first the root of the
  chord alone, in its octaves, then intervals near thirds, fourths and fifths, then sixths and small sevenths, and towards the top great sevenths,
  seconds and ninths, elevenths, the tritone and the small second. How far it gets follows the `tension` where the rise ends; before the culmination it goes all the way.
  The pads and the strings climb, too. It needs others than the soloist: with `solo` at 0.9 or more there is hardly any of it.
- **Brilliance**: on the culmination everything is brighter than `brightness` says, with more shimmer, more of the octaves over 4 kHz, and a quick glitter high up on the chord;
  it goes away in some 20 s. Other places where `tension` is high and `solo` low have some of it.
- **The landing**: the last chord begins 20 s before the end, or halfway from the culmination to the end if that is later. It fades to silence
  exactly at the last cue, whatever `solo` says there.
  A cue after the landing is still named on the page, but its `tension`, `motion` and `solo` are hardly heard: the chord is consonant and stays.
- **The tension near these two places** is the synthesizer's own: about 12 s on either side of the culmination, and the 30 s before the landing,
  where the chords prepare it.
- **The scale** changes a few times, on a cue if one is near.
- It fades in during the first 3 s.
- What the names do not cover (width, register, room and so on) it explores by itself, as in any composition. A knob that is held stays.

The same text gives a different piece each time: the course is the same, the notes are not.

## Use

- **On the page**: Composition, Guidance: paste the text and press "Play the guidance". It begins at 0:00, whatever was playing, and stops at the last cue. Record makes a file of it.
- **On the command line**: `node check.mjs -guide=guidance-example.txt -wav=out.wav -seed=1 -soloist=0`. The same seed gives the same piece.
  Soloists: 0 contrabass, 1 cello, 2 bass flute, 3 sweeping synthesizer, 4 basso profondo. The file is as long as the last cue says.
- **From a program**: `guide.mjs`: `readGuide(text)` gives the cues, the length and the culmination or throws an error for people to read;
  `giveGuide(exports, guideTables(guide))` hands them to the engine. `node check.mjs guide` tests all this.
