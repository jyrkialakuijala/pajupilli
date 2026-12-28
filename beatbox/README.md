# Pajupilli beatbox

A beat toy in one web page: three drum kits (PJ808, PJ909 and Electronic: pajupilli's
`analog-kit`, `PJ909` and `electronic-kit`), four basses (the electric one played with the fingers, a pick or the thumb) and nine synths, all pajupilli's own models built to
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
- `onebass.h`: the electric bass, one instrument for the fingers, the pick and the thumb. Synth under and Layer (off at first) put a synth bass
  under it, on the same notes: the synth has the fundamental, dark and even, and swells in behind the string's attack; the strings keep what is
  over it. A slapped dead note has none. Cutoff and Reso are then the synth's. `node morph.mjs bass` checks both.
- `morph.h`: a beat turning into the next one; `node morph.mjs [turns | sound | bass]` checks it, `node morph.mjs FOLDER FROM TO BARS SOLO` writes one.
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

## The morph

A beat turns into the next one in 16, 32 or 64 bars while it plays (`morph.h`). It stays for an eighth of that; then each part has its time: hats,
percussion, synth, bass, backbeat, kick. In that time its notes go over a beat of the bar at a time, the weak beats first, and halfway its sound,
the old one ringing out under the new. Tempo and knobs glide. The last four bars are a riser, which the soloist plans for beforehand; key and scale change
where it lands. The page then takes the next beat as its own, and sends another one if it is to go on.

## The soloist

Off until a sound is chosen: a synth lead, the distortion guitar (`../src/guitarinst.h`) or the rock organ through its four rotary speakers
(`../src/tonewheel.h`). It looks 32 bars ahead, works out the next 8 note by note, and solves both again at every step, as the beat, the chords
and the knobs may have changed: a receding horizon.

- One difference equation, a step for every phrase of 4 bars, carries how it plays: y[n+1] = (1 - leak) y[n] + C y[n] + g arc[n+1] + push[n+1] +
  away(y, y the last time this material was played). y is late, loud, bright, touch, grit, bend, climax, ending, tension, vibrato. Boredom and the weights
  of the rules are leaky integrators beside it: a rule badly kept weighs more in the next phrase.
- The arch: each phrase has a centre, a long note on a beat near its middle. The line climbs to it, mostly by steps of the scale, and comes down to
  rest, in one long line with a breath or two (a flute often none); loudness, tension and vibrato build up and let go with it. Upside down, the centre is the lowest.
- The plan: new phrases, ones from 4 to 32 bars ago (as they were, backwards, upside down or moved), a form A A B A (16 bars) with B a dual of A or new,
  pauses, and risers after which it begins elsewhere. The pushes and the plan are searched for so that what returns is played anew (Reinterpret), the
  intensity follows the 32 bars' arc and boredom stays in bounds.
- The notes: small changes that lower the 3-norm of five errors: lengths and intervals against Zipf's law (the k-th most common in 1 / k^s: Usual
  note, Lengths, Intervals), roughness against the tension wanted, likeness to the plan's model, the line's shape. A phrase may break one rule.
- The hands (`solohands.h`): Plomp and Levelt's roughness over all pairs of partials picks double stops and power chords, and pulls the notes up to
  50 cents off the keyboard: at rest to where the spectra match, tense to where they grate. The guitar's volume knob, picking place, slurs and bends,
  and the rotary speakers' speed, follow the reading.
- The guitarist shakes and pulls the strings as a matter of course: into a note, into it and back, struck pulled and let down, or a slow curl; each
  phrase has its own vibrato (depth, rate, when it sets in) and its favourite pull. Linger adds long notes that start on a beat.
- The guitarist's show (Wild), 16 bars: long power chords, some dissonant, each resolved by the next; a fugue in sixteenths (a subject, its answer a
  fifth higher, perhaps upside down, a sequence, a stretto) up the neck; four long bends of 2 to 4 semitones, sung by a wah pedal's three formants (wah,
  uuh, wah-wah); then tapping, two notes to a sixteenth, squeals, and a last bend. A fugue or the bends may also come alone, and climbs: two
  strings a third, fourth or sixth apart, in picked sixteenths, 1 to 4 times, each a bit further on, into a long steady one. About once in 64 bars the hand
  slides along the neck.
- Every 32 bars the guitarist chooses less, neutral or more distortion: a British combo that just breaks up, behind a compressor pedal; a crunch stack;
  the high-gain head. The fireworks are always on the last. With an amplifier chosen on the page, it is that one's gain that is turned down.
- The organist has two manuals: locked hands on the upper, chords on the darker lower one, and in the wild phrases forearms and palms along the
  keys, sometimes under one high held note. A compressor of its own (6 : 1 from one key's level on) keeps a forearm from drowning the beat.

`soloist_test.cc` checks the composing alone, `solo.mjs` its sound.
- The flutists (pajupilli's flute and alto flute, `../src/flute.h`, their notes calibrated beforehand by `flutenotes.cc`) play trills, mordents, turns,
  graces and slides on the real fingerings. A tune is fairly plain at first; when it comes back it has more ornaments, and other ones than before on
  the same notes. The mouth (`mouth.h`): a rolled r (flutter tongue; a rarity, in one reading
  of a tune about every 64 bars), an s that turns the tone into wind, and phrases with a beatboxer's b, ts and k.

The soloist comes last: through its amplifier and a reverb of its own (a single line; chords send less, the organ has its own room), into the mix
after the compressors, before the limiter. Only a kick may shadow it, by so many dB as the scene has it (`kSoloUnder` in `scenes.h`).

Valve amplifiers (`amps.h`, on the Audio engineering page): the drums' middle, the bass, the synth and the soloist may each go through one of six of
pajupilli's (`../src/guitaramp.h`), before their compressors. Drive is the same measure of dirt for all, Blend how much goes through, and the
loudness stays. The guitar is plugged into the one chosen instead of its own. `amps_test.cc` measures them.

## The variations' way home

At the end of a cycle ("Towards home in", 16 bars) the beat goes back towards the pattern by "Return" (50 %): all the way, it begins
again from the pattern; less, that share of the ideas is dropped, and the rest stay under the next cycle's new ones.
A beat code from before this knob goes all the way, as it did.
