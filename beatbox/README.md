# Pajupilli beatbox

A beat toy in one web page: three drum kits (PJ808, PJ909 and Electronic: pajupilli's
`analog-kit`, `PJ909` and `electronic-kit`), six basses and nine synths, all pajupilli's own models built to
WebAssembly, with sixteen styles, feel knobs (laid back, energy, human) and variations that go
out and come back towards the pattern in a cycle of 4 to 32 bars.

## Dependencies: only from here to pajupilli

The beatbox uses pajupilli; pajupilli does not know the beatbox. Keep it so:

- Files here may include and compile pajupilli's `../src`.
- Nothing outside this directory (`src/`, `tools/`, the Makefile, the tests) may include, build, call or need anything in it. Pajupilli
  builds and passes its tests with this directory deleted.
- What the beatbox needs otherwise than pajupilli has it is made here (`registry.cc`, `portability.h`), not by a change in `../src` for
  the beatbox's sake.
- So a change in `../src` can break the beatbox without pajupilli's tests noticing: after one, build and check it here.

## Files

- `engine.cc`: the sequencer, the feel and the variations. `registry.cc`: what the instruments ask of the rest of pajupilli.
- `page.html`: the page. `./build.sh` (Emscripten; `JOBS=n`) makes `build/engine.wasm` and packs both into `index.html`, one file that
  runs from a disk or a server.
- `scenes.h`: how a music's engineers mix, as data: who is in front, who gives way, when it is back, how much, how hard.
- `compressors.h`: the chain behind the Punch and Glue knobs. `loudness.mjs`: BS.1770, for the scripts.
- `node check.mjs`: every sound; `node feel.mjs [knobs|variations]`: the feel, measured; `node vary.mjs`: the variations, bar by bar.
- `node chain.mjs [older engine.wasm]`: the compressors' safety and cost; `node groove.mjs [bars] [style ...]`: what they do, style by style.
- `node scenes.mjs [older engine.wasm]`: the scenes' checks, and what each does.
- `manybands.h`: the layers giving way in 32, 128 or 256 bands, by FFTs of five lengths at once. `soloist.h`: the line made up over the beat.
- `node solo.mjs [FOLDER [STYLE [SECONDS]]]`: the soloist's loudness, scale and silence; what each of its sounds plays.
- `node stack.mjs [older engine.wasm]`: a beat's own stack: every stage left out, every arrow, the ends of all numbers.
- `node browser.mjs FOLDER`: the page tried in Chrome without a window, pictures into FOLDER.
- `node layer.mjs OLD.wasm NEW.wasm NAME STYLE PUNCH GLUE FOLDER`: a listening pair of two builds, the difference at 2 s.
- On claude.ai a WAV is saved inside a zip: its downloads take no `.wav`.

## Punch and Glue

Both are 0 until turned up. Punch works on the drums: each drum by itself, then their bus, a crushed copy without its lows
under it, a soft clip. Glue layers the rest under them in five bands: the bass gives way to the drums, the synth to both, only
where they clash; the room swells up between the strokes; the whole mix is held together lightly. How the layers move is the
Scene's: automatic goes by the pattern and the tempo (hip-hop, house, or fast: drum and bass); trance, dub and French touch
are there to choose. The releases that follow the strokes are timed to the next kick or
backbeat, swing included. `COMPRESSION.md` has the numbers they are set to.

## Audio engineering: the stack as a flow chart

The page's second view shows the compressors as a flow chart with live meters: solid lines carry sound, dashed arrows push a part down.
A box or an arrow, picked, shows its knobs; a box can be switched off, an arrow taken away, and a new one pulled out of a source's round
dot. The first change makes the stack the beat's own ("My own"), kept in its code; choosing a scene leaves it. The numbers are `StackAt`
in `scenes.h`; the page reads a scene's from the engine (`bb_scene`) and has only their limits (`LIMITS`).

"Give way in" says in how many bands the bass and the synth step aside: five by filters, or 32, 128 or 256 by FFTs. 128 is set as Zimtohrli
hears (long windows low down, short ones high up). More bands leave the rest of a layer alone, but all sound comes 21, 43 or 85 ms later.
Breathing, Carve, Crush, Density and Bloom work on a whole stack at once (`shape` in `scenes.h`); at 0 it is as it was. A number changed by
hand takes what they did into the stack and puts them back to 0: the same sound.

## The soloist

Off until a sound is chosen. It plays phrases of 8 beats: new ones, ones from 8, 16 or 32 beats ago, or a form A A B A whose B is A backwards,
upside down, moved, or new. Boredom, a leaky integrator of how alike the last phrases were, says which. Intervals follow Zipf's law; on strong
steps and long notes it takes the nearest note of the synth's or the bass's harmony.

## The variations' way home

At the end of a cycle ("Towards home in", 16 bars) the beat goes back towards the pattern by "Return" (50 %): all the way, it begins
again from the pattern; less, that share of the ideas is dropped, and the rest stay under the next cycle's new ones.
A beat code from before this knob goes all the way, as it did.
