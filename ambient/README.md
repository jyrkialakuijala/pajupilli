# Pajupilli ambient

A generative ambient synthesizer in one page: pads with spectral tuning, pajupilli's flute and bowed contrabass, in equal steps that need
not divide the octave (8.19, 13.51). It plays chord progressions (2-5-1 and others) in those scales, grows from the contrabass alone to
everything and back, cuts grains from its own notes tuned to the chord, gets bored, and moves on, never back.

At the electronic side the pads are pajupilli's own pad synthesizers (`src/lead.cc`), live, beside the partials tuned to the scale. The
grains there are Gabor functions and pieces of the instruments; every grain's window is a Gaussian that rises 5 times faster than it
falls.

The orchestra's instruments make crescendos and decrescendos (about 11 dB from softest to loudest, brighter as they grow): sometimes
all together, otherwise each on its own.

"Follow the instruments" moves the number of steps, within one of the chosen number, to where the chord is the least rough with the
overtones of the instruments that are playing it (measured from their tones). The root stays, sounding notes slide to their new places.

"Virtual pitch" draws the notes onto the harmonics of the chord's root (its 16th .. 32nd in an octave); "Overtone virtual pitch" leaves the
notes in the scale and draws their overtones onto the harmonics of that root, deep down.

A composition has a length and a time for its culmination. Its intensity is a fractal line: an arc, on it smaller arcs with their own
culminations, on them smaller ones, down to some ten seconds; the generations multiply, and only the culmination is the summit of them all.
Five slower lines of the same kind lead the tension, the brightness, the electronics, the grains and the motion, each with its summit (or
hollow) at another time. The other knobs travel in waves of 1/f size along five directions at right angles; of 16 drafts the one is played
that comes back near itself the least. The scale and the chords change at joints, one of them the culmination. It begins and ends with the
soloist alone (the contrabass, the cello, the bass flute, a synthesizer whose filter sweeps, or a basso profondo on the chosen vowels).

Among the orchestral grains the timpani play rolls (in a composition their tops are on the coming spikes of the intensity) and there are
rhythms of prime numbers in two layers: p against q even strokes (3, 5, 7, 11, 13, 17), or both walking on one pulse in steps of 2, 3, 5 or 7
chosen by a chaotic map. The longest roll leads to the culmination, and the concert cymbals clash on it; when it is orchestral and its energy is high (`grand()`),
the roll is up to 7 s long and louder, and the concert bass drum is struck where it ends; softer when the bloom that goes by
itself is full. The piccolo is seldom with the pads (one flute phrase in fifty, low and faint): among the grains it has short wild
phrases, a second or so each: runs, leaps, trills, tongued notes.

A composition is in a key: every section begins at the same tonic, whatever its scale. Before the culmination there is a build (`Plan::build`):
the contrabass on a pedal on the 5 or stepping up to it, then silent and back on the culmination; a pulse of 2, 3, 5, 7, 11, 13 strokes in the
same time; more, shorter and higher grains; the strings climbing; the cymbals backwards. The culmination's chord is one of four turns
(`kClimbs`): the Neapolitan sixth, the deceptive cadence, the borrowed flat sixth, the diminished seventh; the piccolo runs up it. Another of
them ends the piece (`kLandings`): a dissonance, its release into a chord that expects the home, a dissonance between, and without a dip in the level, 20 s before
the end the landing: all hold the last chord, which fades as one (a piece too short for that becomes longer). There the notes go onto pure harmonics of the tonic, whatever the scale, and nobody has vibrato.

The strings are also a section of four parts (`section()`, `voiceParts()`), on the recorded notes of the strings. The parts are chosen together.
The scales have no fifths or octaves, so the rule against parallels is about the intervals that melt in the scale at hand: the valleys of the
roughness (`melts()`). `strings-straight` are their notes without vibrato, for the last chord.

A cello joins the contrabass; piccolo, alto and bass flute take some of the flute's phrases (the bass flute in front of the pads); one of the
struck and plucked players stands out for a while at a time, the harp most often.

Three axes: orchestral to electronic, pads to granular (one plane), clean to brighter. Chords besides the usual ones: Big Hops, its
keys at thirds of the octave rounded to the scale, and Virtual pitch, whose next root is a fundamental the ear would infer from what sounds.

A text can lead it instead: lines of a time and values such as `1:28 tension=0.70,solo=0.20`. [GUIDANCE.md](GUIDANCE.md) describes the language.
[SPATIAL_VIDEO_AMBIENCE.md](SPATIAL_VIDEO_AMBIENCE.md) tells how a program or an AI agent makes music for a video with it, from the picture's emotion and space.

Stop fades out and puts a new engine in the place of the old one (`fresh()`): nothing is left of what was playing. Record takes only what plays. Its file is `pajupilli-ambient-2026-12-26T043321.zip` (from claude.ai, a .wav inside; from a disk the .wav itself), with the local time of saving.
The latest: `ls -t ~/Downloads/pajupilli-ambient-2* | head -1`.

A rising tension of a composition climbs (`courses()`, `climber()`): an arpeggio in waves, whose intervals over the root go from none to the sharpest (`sharpness()`), played by dark instruments first and joined by brighter ones (`kStage`), and higher pads and
strings. The culmination and, less, the smaller summits have a glow over what the knobs say: brighter playing, shimmer, a shelf from 4 kHz on, a glitter high up.
A knob that is held (Brightness, Shimmer) has none of it.

- `engine.cc`: the sound, the harmony, the boredom. `registry.cc`: what the two instruments ask of the rest of pajupilli.
- `flutenotes_data.h`: the flute's fingerings and calibration, taken from `src/calibrate.cc`: make it again when the flute changes.
- `tones.py`, `tones_pack.py`, `tones.bin`: the orchestra. `tones.py render DIR [NAME ...]` lets pajupilli play single notes, clean and bright
  (`-bright`: the full string style, hard mallets, winds and brass blown hard), and the singers' six vowels, dry; `tones.py pack DIR ...` cuts,
  levels, tunes and loops them into `tones.bin`, which `tones.js` carries beside the page. A singer's vibrato is taken out and given back by the engine.
- `page.html`: the page, with the presets (`SOUNDS`: the timbre only; `JOURNEYS`: how it moves). `./build.sh` (Emscripten) makes `index.html` and `tones.js` (not in git: it is `tones.bin` as a script; without it the page plays without the orchestra): the two together run from a disk or a server.
- `node check.mjs [load|tune|sound|wish|progress|bloom|grains|vibrato|bridge|plane|orchestra|swells|follow|electronic|virtual|compose|guide|plans|solo|stop|drums|climax|rise|glow|piccolo|landing|section|voices|company|roots|travel]`: the checks; `-wav=FILE -secs=N -set=steps:13.51,calm:0.6 -hold=steps` renders a file.
- `guide.mjs`: reads the guidance language, for the page and the checks; `guidance-example.txt`: an example. `node check.mjs -guide=FILE -wav=FILE` renders it.
- `node keys.mjs`: the contrabass's level by key.
