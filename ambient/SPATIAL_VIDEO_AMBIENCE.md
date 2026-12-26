# spatial_video_ambience

How a program or an AI agent makes ambient music for a video with Pajupilli ambient. Two things are taken from the picture:

- **emotion**: how tense, bright, dense and restless it is, and how much is going on: `tension`, `brightness`, `electronic`, `grains`, `motion`, `solo`;
- **space**: where in the picture the light is: `side`, `height`, `spread`. The sounds come from there, in a room with reflections.

It is made for films that a program draws, as `video/picture_guidance.py` in alasin-slide-deck measures them: there the camera, the lights and the captions are known apart.
Other kinds of video are for (much) later.

The interface is a text file and one command. There is no server and no network.

## Who decides what

| | |
|---|---|
| **the agent** | understands the video: its emotions, its intensity, its story, the great moment, and where the narrator speaks. It writes them as cues |
| **a measurement** | where the light of the picture is, and how it moves: `side`, `height`, `spread`. An agent need not guess these; it can leave them out |
| **Pajupilli** | makes the music: the harmony and its tensions, the scales, who plays what and when, the build-up, the culmination and the landing, and how the sounds stand and move in the room |

So the agent says what the viewer should feel, not what should be played. It does not ask for chords, notes or instruments; only the soloist is chosen by hand.

**The narration is much more important than the ambience.** Whenever the two compete, the music gives way. See "Under the narration".

    video -> measurements -> guidance text -> check.mjs -> WAV -> (contrast) -> under the speech

The language of the text is in [GUIDANCE.md](GUIDANCE.md); read it first. This page is about using it for a video.

## In short

    # film.txt: one cue every 0.5 .. 2 s, the last one at the length of the video
    node /home/jyrki/pajupilli/ambient/check.mjs -guide=film.txt -wav=film.wav -seed=2 -soloist=1

This needs node, `build/engine.wasm` and `tones.bin`. If the wasm file is missing, `./build.sh` makes it (Emscripten). The command can be run from any folder.

## The command

| option | meaning | default |
|---|---|---|
| `-guide=FILE` | the guidance text | none: free play |
| `-wav=FILE` | the result: 48000 Hz, 2 channels, 16 bits. Without it the tests run instead | |
| `-seed=N` | the same seed, text and version give the same file, byte for byte | 1 |
| `-soloist=N` | 0 contrabass, 1 cello, 2 bass flute, 3 sweeping synthesizer, 4 basso profondo | 0 |
| `-secs=N` | only the first N s of the same piece, for a quick look | the last cue |
| `-skip=N` | leaves the first N s out of the file | 0 |
| `-set=NAME:X,...` | knobs, by the names in `NAMES` in `check.mjs` | |
| `-hold=NAME,...` | knobs that the synthesizer must not move | |

- `-set=steps:13.51 -hold=steps` keeps one scale throughout; otherwise it changes a few times.
- `-set` cannot replace the guidance: `bright`, `electric`, `grains` and `bloom` (how many play) follow the text.
- **An option or knob name with a spelling mistake is ignored without a word.** A mistake in the guidance text is not: it stops with exit code 1 and
  `Error: Line 2: there is no "tnsion"; ...` in stderr, and no file is written.
- stdout has a line for every 10 s: the scale, the tension and its wish, and the notes. It is for a look, not for parsing.
- The render is several times faster than real time: 202 s took 48 s on one core of a busy computer.

From Python:

```python
import subprocess
AMBIENT = "/home/jyrki/pajupilli/ambient/"

def spatial_video_ambience(cues, wav, seed=1, soloist=1):
    """cues: [(seconds, {"tension": 0..1, ..., "side": 0..1, "height": 0..1, "spread": 0..1})]; the last one is the end"""
    text = "".join(f"{t:.2f} " + ",".join(f"{k}={min(1, max(0, x)):.2f}" for k, x in v.items()) + "\n" for t, v in cues)
    open(wav + ".txt", "w").write(text)
    done = subprocess.run(["node", AMBIENT + "check.mjs", f"-guide={wav}.txt", f"-wav={wav}", f"-seed={seed}", f"-soloist={soloist}"],
                          capture_output=True, text=True)
    if done.returncode:
        raise ValueError(next((l for l in done.stderr.splitlines() if l.startswith("Error:")), done.stderr))
```

The name `spatial_video_ambience` is this page's name for the whole method. There is no installed program or module of that name.

## What the text must have

- 2 to 500 cues, in order of time; the last one is the end, from 0:30 to 180:00.
- `solo` in at least one cue.
- A cue between 10 % and 95 % of the length: one of them becomes the culmination.

500 cues are 250 s at one every 0.5 s. For a longer video, put them further apart where little happens.
The engine keeps each line at 2049 places over the whole piece, so nothing faster than the length / 2048 gets through (0.1 s for a 200 s video).

## Emotion: from the picture to the six names

The mapping that was made for a 202 s film of lights in the dark (`video/picture_guidance.py` in alasin-slide-deck):

| in the picture | in the music | guidance |
|---|---|---|
| lights move fast, or appear | granular orchestra | `grains` to 1, `brightness` high |
| lights move slowly | slow pads; the chords stay | `grains` 0, `motion` low |
| the camera moves | full pads; the chords change | `grains` 0, `motion` high, `solo` low |
| calm, and the start | the soloist alone | `solo` 1 |
| the great moment | everything together | `tension` 1, `solo` 0 on one cue |

How it measures, at times 0.1 s apart (`--fine`; 0.2 s without):

1. Two frames 1/12 s apart, without captions. That program draws them itself, with the camera held still, so that a zoom is not taken for moving
   lights. The second is scaled to the brightness of the first, so that a fade is not movement either.
2. The change of the light on small areas, divided by the light there: under 0.15 is slow, over 0.45 fast, and smooth between.
3. The camera apart: its zoom (logarithm of the ratio), shift (in picture widths) and turn, per second.
4. A leaky integrator in both directions, time constant 0.2 s (`--fine`) or 0.6 s, so that nothing comes late.
5. Each measurement goes through its logarithm to 0..1 between a least and a full value. Those limits belong to that film: find them again for
   another one, from the distribution of its measurements.
6. The four (fast, slow, camera, calm) are raised to the power 3 and divided by their sum, so that the strongest takes nearly all.

**Step 6 matters the most.** The first version mixed all four in the middle of the range, and the changes were hardly heard. Use the ends of the range.

Two things come from the story, not from the pixels: the slow course of the `tension`, and the time of the great moment. Give that moment a cue
of its own with `solo=0`, and stay clearly above 0 everywhere else, for the culmination is where `solo` is the lowest. Build up to it for about 9 s
and come down for about 8 s. In that film `solo` stayed at about 0.35 or more elsewhere, so that the culmination had room.

**Let the tension rise.** A course that goes up for 10 to 30 s before a great moment is worth more than a high value that stays: Pajupilli hears the rise and
climbs with it, with an arpeggio that begins on one note and ends in the sharpest intervals, from dark instruments to bright ones, and with higher pads and strings. On the culmination it adds
brilliance and shimmer by itself. Keep `solo` under about 0.8 during the rise, or there is nobody to climb. After it, let the tension fall.

## Space: from the picture to side, height and spread

Divide the picture into cells (32 x 18) and weigh each by its light: `w = change * light + 0.0005 * light`, so that what moves counts the most and
what stands still a little. Divide by the strongest cell, raise to the power 3, divide by the sum. Then, with x from 0 (left) to 1 (right) and
h from 0 (bottom) to 1 (top):

    side   = sum(w x)
    height = sum(w h)
    spread = sqrt(12 * (var(x) + var(h)) / 2)      at most 1: light evenly all over the picture is 1

Where there is hardly any light, let them go to 0.5, 0.5 and 1.

- The height is counted **upwards**; rows of pixels are counted downwards.
- Give all three, from the first cue on. One of them in any cue turns the placing on for the whole piece. With none, everything has its usual place.
- Grains and struck notes start somewhere in the light and stay there. Pads, strings and the piccolo follow it, at 2 m/s at most, so a jump of the
  light is heard as a jump only in the grains. The soloist, the contrabass and the drums stay on the stage.
- Left and right are clear in the sound. Height is subtle: distance and reflections, not a direction.

## Choosing a seed

The text gives the course; the seed gives the notes. Render a few and choose. The scales and where they change can be seen before rendering:

```js
// seeds.mjs: node seeds.mjs film.txt
import { readFileSync } from "node:fs";
import { engine } from "/home/jyrki/pajupilli/ambient/check.mjs";
import { readGuide, guideTables, giveGuide } from "/home/jyrki/pajupilli/ambient/guide.mjs";
const guide = readGuide(readFileSync(process.argv[2], "utf8")), tables = guideTables(guide);
console.log(`length ${guide.length} s, culmination at ${guide.peak} s`);
for (let seed = 1; seed <= 10; ++seed) {
  const { e } = engine(seed, 9);  // (9: what check.mjs -wav uses)
  giveGuide(e, tables);
  const plan = new Float32Array(e.memory.buffer, e.am_plan(), 829);
  console.log(`seed ${seed}:`, Array.from({ length: plan[801] }, (_, i) => `${(plan[802 + 2 * i] * guide.length).toFixed(1)} s ${plan[803 + 2 * i].toFixed(2)} steps`).join(", "), `| last chord ${plan[826].toFixed(1)} s`);
}
```

Then measure the rendered files: is the loudest second at the great moment, and do the parts of the video differ in level and in onsets per second?
For the ear, make pairs of 10-25 s with the difference at 2 s.

## After the render

Both are in `/home/jyrki/alasin-slide-deck/video`:

- **More contrast**: `python3 amplify.py IN.wav OUT.wav 8 film.txt` lets the level follow 1 - `solo` by 8 dB more, on top of the synthesizer's own 9 dB,
  and sets the highest peak to -1 dB. Give the text as the fourth argument; without it, it reads that film's own.
- **Under the narration**: the next chapter.

The music fades in over 3 s. The last chord begins 20 s before the end and fades to silence at the last cue, so what the video does in those
20 s is hardly followed. To follow it to the end, let the last cue be up to 20 s after the end of the video, cut the file there and fade it out.

## Under the narration

Every word must be understood without effort; the music may be missed.

**When the guidance is written.** Keep `solo` high (few players, quiet) while the narrator says something important, and put the energy
where nobody speaks. Few onsets disturb less than many: under speech prefer pads to `grains` near 1, and a low `brightness`, which leaves
the consonants free.

**The culmination needs a gap in the narration.** The cymbals, and in an orchestral culmination the bass drum, are struck exactly on its cue
(`readGuide(text).peak`). They should never fall on a word.

- If the narration can still change: let the narrator end the sentence before it, be silent from about 1 s before the stroke to 3-4 s after it, and only
  then go on. The words before the gap can lead to it: shorter sentences, rising excitement, the last word left in the air. Or the narrator takes part in the
  excitement, with a short exclamation after the stroke, not on it.
- If the narration is finished: move the culmination's cue into the pause nearest to the great moment. If there is no pause of about 2 s near it, make
  the moment smaller: `electronic` above 0.5 there leaves the bass drum out, and the mix turns the rest down.
- A text has one culmination. Other high places are made with cues of low `solo`, above the lowest; they want pauses, too, but shorter ones.
- The landing, 20 s before the end, is a good place for the last sentence to be over.

These lengths are a starting point, not measured.

**When it is mixed.** `add_music.sh` sets the music 21 dB (loudness units, EBU R 128) below the speech, the same all the time. It is made for that film's files.
A compressor that listens to the speech does more: the music goes down while somebody speaks and comes back in the pauses, so that it can be louder there:

```bash
# speech.wav: 48000 Hz, 2 channels (sox narration.wav -r 48000 -c 2 speech.wav). GAIN in dB: loudness of the speech - 15 - loudness of the music,
# each from: ffmpeg -hide_banner -nostats -i FILE -af ebur128 -f null -      (the last "I:" line)
ffmpeg -i speech.wav -i music.wav -filter_complex "
  [1]volume=${GAIN}dB,equalizer=f=1800:t=o:w=2.5:g=-6[quiet];
  [0]asplit[speech][key];
  [quiet][key]sidechaincompress=threshold=0.02:ratio=2:attack=30:release=600:knee=6:detection=rms[under];
  [speech][under]amix=inputs=2:normalize=0:duration=longest[mix]" -map "[mix]" mix.wav
```

Measured on 30 s of the example's film, against the same music at the same gain without equalizer and compressor: the music is 9 dB lower while
somebody speaks and 1.5 dB lower in the pauses. From 1000 to 4000 Hz the speech is then 20 dB above the music, as much as with a constant
21 dB below (19 dB), though in the pauses the music is about 4 dB louder. Nobody has listened to this setting yet: if the music pumps, use a longer `release`; if a
word is hard to understand, a lower `GAIN` comes first. Whisper on the speech alone and on the mix tells whether words are lost.

**Later: music that leaves room by itself.** The engine does not know yet when somebody speaks. It could take one more line in the guidance, such as `speech` from 0 to 1,
and while it is high choose notes, players and overtones outside the band where words are understood (about 1000 to 4000 Hz), and place strokes between
phrases. This is an idea, not a feature: `speech` is refused today.

## A whole example

The music of the film above, `picture-music-placed.wav`:

    cd /home/jyrki/alasin-slide-deck/video
    python3 picture_guidance.py --fine
    node /home/jyrki/pajupilli/ambient/check.mjs -guide=../music/guidance-picture-fine.txt -wav=raw.wav -seed=2 -soloist=1
    python3 amplify.py raw.wav ../music/picture-music-placed.wav 8 ../music/guidance-picture-fine.txt

`picture_guidance.py` draws the frames of that film with its own renderer. For another film of that kind, take its `measure`, `where` and `mapping` as the pattern.

## Inside a program

In JavaScript, without files between:

```js
import { writeFileSync } from "node:fs";
import { engine } from "/home/jyrki/pajupilli/ambient/check.mjs";
import { readGuide, guideTables, giveGuide } from "/home/jyrki/pajupilli/ambient/guide.mjs";
const guide = readGuide("0 tension=0.1,solo=1,side=0.2,height=0.5,spread=0.3\n20 tension=0.9,solo=0,side=0.8\n40 solo=0.9");  // (throws an Error with the line)
const m = engine(2, 9);
m.e.am_soloist(1);
giveGuide(m.e, guideTables(guide));
m.e.am_play(1);
const [left, right] = m.render(guide.length);  // Float32Array, 48000 Hz, -1 .. 1
```

Keep the order: soloist, guidance, play. `giveGuide` fills nine lines of 2049 values and the times of the cues; a program that does this by hand has to
fill all nine (-1 in the last three: no places). The rest of the engine's functions are the lines that begin with `API` in `engine.cc`.
