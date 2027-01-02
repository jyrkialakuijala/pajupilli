# Pajupilli baroque: a chamber orchestra in a web page

`index.html` is the whole of it: one file, 12 MB, that opens from the disk (`google-chrome /home/jyrki/pajupilli/baroque/index.html`) or from any
server. Choose a piece, press Play. Each player's instrument, level, mute and solo can be changed while it plays; a MIDI file of one's own can be
opened or dropped on the page.

## What plays

Pajupilli's own file player (`../src/midifile.cc`) with its Baroque director, ornaments, rooms and physical models, compiled to WebAssembly. The page
has no instruments of its own. The players: baroque flute, recorder (the size chosen from the part's compass), baroque oboe, oboe da caccia, classical
clarinet, bassoon, trumpet, horn, violin, viola, cello, violone, harpsichord (one 8' stop, or coupled: twice the work), a box organ (a gedackt 8')
and five singers (soprano, mezzo-soprano, countertenor, tenor, bass).

Every player is one part of the MIDI file made by itself. The page has up to one worker less than the processor has cores, each with an engine of its
own; each engine reads the whole piece, so the director's plan is the same in all, and plays only its own parts. The page mixes them, so levels, mute
and solo are heard at once, while a new instrument, room, pitch or tempo is played anew from where the music is.

The music is made faster than it is heard and begins when what is ready will last (`lead()` in `page.html`); if it runs out, it waits until it will.

## The singers

A sung part has its words in the piece (`words`: a syllable for each note, "-" after it when the word goes on, nothing where the last one is held). `music.js`
writes them into the MIDI file as lyrics, with the voice's name as a text event, and pajupilli's own singer (`../src/jazzsinger.cc`, with the speech
synthesizer `../src/puhuja`) sings them, in English or Latin, in its Baroque style (`PJ_SINGER_STYLE=baroque`) and at the written pitch
(`PJ_SINGER_SHIFT=0`). The page shows the words over the singers' notes. The singers get no learned ornaments, slurs or cadenza; the band makes room for them.
A chorus is one singer to a part. A singer costs about one processor second for a second of music, so a piece with more singers than the page has workers
(Hear my prayer: eight) is made slower than it is heard: the page waits before it begins, and may pause.

## The look

A room of about 1700. The header is the block-printed paper inside the lid of a Ruckers harpsichord, with the motto on the virginals in Vermeer's
"The Music Lesson" (music is the companion of joy, a medicine for sorrows); Play is a gilt soundboard rose. The score is a painting in a gilt frame on damask, with a curtain on a rod before it as Dutch
painters painted them; the notes come on from behind it, and the painting darkens while they play. The keyboard below has ebony naturals and bone
sharps, FF to f3, and its keys go down with the music. Each player has a candle that burns as loud as the player and goes out with Mute; the buttons
and faders are ivory stop knobs. The pieces are title pages printed in black and red, the chosen movement is sealed with wax, and Delft tiles
run along the foot. All of it but the two paintings is CSS and SVG in `page.html`.

## Unequal notes

`inequality()` in `players.js`: notes written equal are played in pairs, long and short, by everybody alike, singers and continuo too, on the tempo map the friends
share. Which notes depends on the metre (semiquavers in common time, quavers in 3/4 and alla breve, crotchets in 3/2, or its quavers where they are the running notes, as in the Rondeau from Abdelazer, whose own bars of three minims are "better" than bars counted in fours: the owner, 2027-01-01); how much, on the steps (none in leaps and repeated
notes) and the speed. The page's Manner sets the most: English about 60:40 where somebody sings (the owner, 2026-12-31: "more interesting"; 2027-01-01, in "Ye gentle spirits of the air" with its bass back in step: "better" than equal)
and 55:45 where nobody does ("B is better", in the Rondeau from Abdelazer; Purcell, but not his sonatas, which imitate the Italians), French about 60:40, Italian and
German none. Where the friends are off, French is the director's own, quavers only.

## The continuo

The scores hold only the bass line. `realise()` in `music.js` guesses a chord at each beat from the bass, the other parts and the key around it, and
sets it in three voices for the right hand, with small motions and no parallel fifths or octaves with the bass. It does not know the composers' figures.
It leaves out a tone that would lie a semitone from another part's long note. A part with `reads` is a bass for the keyboard player's eyes only: nobody plays it.

## Learned ornaments

`players.js` (with `players_data.js`; made in `learn/`) adds ornaments, slurs, weights and a cadenza to the notes before the continuo player reads
them. The page has a switch for it, on by default (the owner, 2026-12-30: "B is better in each case", the learned playing against the plain, in three pairs); while it is on, the director's own ornaments are off (`PJ_ORNAMENTS=0`).

Where the composer has written the ornaments out, the players leave them alone (`writtenOut()`): in slow music, where runs of sixteenths or shorter fill the
lines, only the cadence's trill is added (the Largo of BWV 1043: 171 ornaments before, 17 now; the Adagio of BWV 1046: 41, 4; Handel's HWV 369: as before; the owner, 2026-12-31: "very good").

## Files

- `page.html`: the page. `music.js`: songs, MIDI in and out, the continuo. `mixer.js`: the audio thread. `worker.js`: one worker.
- `engine.cc`, `engine.h`, `stream.py`: the player as a function of the page's. `stream.py` changes five places of a copy of `../src/midifile.cc`,
  and stops the build when one of them is no longer there exactly once.
- `calibrations.cc`, `calibrations.py`, `cal/`: the winds' calibrations, made by the native program (minutes of work) and packed into the page.
  When a wind's model changes in `../src`, run `python3 calibrations.py NAME` again.
- `scores/pieces.json`, made by `pieces.py` from the Mutopia Project's MIDI files. Tempos are set there: most of the files have their
  typesetting program's default.
- `scores/purcell.json`, made by `purcell.py` from the list in `purcell_works.py` (87 pieces, 255 movements, 369 sung parts).
- `straighten.py`, used by `purcell.py`: puts the parts of the PDMX scores back in step. In that dataset a second voice in a bar is written after the first instead of beside it, and a
  whole bar's rest is always four crotchets long, so in 78 of Purcell's movements parts ran beside each other (the strings of Dido's lament ten crotchets early; mended, "better": the owner, 2027-01-01). Each part's clock is
  followed through the bars its notes say they stand in. How much the parts clash, which knows nothing of bars, decides whether the file or the mended score is kept, and moves a
  part by whole crotchets where it lies beside the others for twelve bars or more. `purcell_works.py` gives what was found by hand: the bars of three marches (`order`), and slips in the
  Te Deum, Benedictus, Benedicite and "With drooping wings" (`moves`), placed where both the harmony and the shared rhythm of the parts say so. `python3 straighten.py` tests it. A canon
  also fits itself some bars later: that is Purcell's, and left. Not mended: short stretches in some anthems, and the organ of "Man that is born of a woman", which is left out.
- `singer_sources.py`: makes the one source of the speech synthesizer that Emscripten's compiler does not take as it is.
- `players.js`, `befriend()`: the band as close friends (the owner, 2026-12-31): one tempo map that breathes before each beginning they make together, flows
  through the phrase and rests at its end; one who has the word and others who make room; ornaments given together in thirds and sixths and answered
  from part to part; a thing said again is an echo or said with more joy. Its characters come and go bar by bar: a *storm* (Vivaldi), a *dance*, *swing* in some
  phrases over a walking bass, and the *hearth* of Handel and Bach. The page has a switch for it.
  In a dance each part has accents of its own: the bass comes down on the first beat, the inner parts lift the light ones, the melody leans on the bar's highest
  note with a little air before it; at a phrase's end all come down together (the owner, 2026-12-31: "better").
  A suspension (`suspensions()` in `music.js`, `suspend()` in `players.js`) is one gesture: the held note grows into the clash, the other leans against it, the
  resolution is soft; the continuo player leaves the resolution's tone out until it comes (104 of 231 were given away before).
- `painting/`: the two oil paintings of the page. `scene.cc` is a still life (violin, lute, recorder, books, candle) as distance fields, traced;
  `curtain.svg` is a drawing; `paint.sh` has `~/oil-painting` paint them, stroke by stroke, through
  `oil.py`, which tells the painter what is near and what matters instead of letting it look for a face. `still.webp` and `curtain.webp` are packed into the page.
- `build.sh` (needs `~/emsdk`; `JOBS=n`; `LINK=-O1` for a quick link), `pack.py`. `midifile.cc` is compiled without inlining: with it `playMidiFile()` was so large that Chrome took 1.1 GB to
  compile it, in each worker at once (7 GB for the page, which could crash; now 1 GB).

Dependencies go only from here to `../src`; nothing there needs this directory.

## Tests

    node music_test.cjs [-step]            # the pieces, MIDI out and in, the continuo's chords, the parts in step; a second
    node players_test.cjs [-all]           # the learned ornaments
    node marching.cjs [-windows]           # do the parts talk, or step together? by movement and by eight bars, from the velocities
    node check.mjs [instrument ...]        # each instrument sounds, is finite, and is faster than it is heard
    node browser.mjs FOLDER [playing|friends|large|sung|own]    # the page in Chrome, with pictures in FOLDER

`check.mjs` measures processor time, which doubles when the machine is loaded: look at `uptime` before believing a FAIL for speed.

## Simplifications

- Each worker hears only its own parts: the winds do not adjust their intonation to players in another worker, and the parts' sums are not
  passed through the program's own master limiter but the page's.
- One player to a part, also in the concertos.
- There is no lute, theorbo or viola da gamba, and the violone is a modern double bass on softer strings. The
  violins, violas and cellos are on gut, and all the bowed strings are played with a Baroque bow: narrower, shorter and lighter, held a little up the
  stick, so that each stroke begins more softly and loud notes are pressed less (the owner chose the stronger of two holds, 2026-12-31). How much the
  hold does is an estimate, tuned by ear, not measured from players.
- The strings phrase with the bow (`bows()` in `players.js`): in each phrase all share one line of energy, thrown in at the beginning, gathering into a climax they agree on,
  let go to a short fading end; on it each note has a stroke (a technique and its expression: martele thrown, detache lance ringing, marcato pressing, grand detache growing,
  brushed and lifted, flautando whispered, detache fading, tenuto still), a movement of the bow's speed, weight and
  nearness to the bridge (`kBowStrokes` in `../src/bassinst.cc`; the controllers 85 and 83 in the music). In quick movements the gestures are smaller and most notes are held, so
  that the few stand out (the owner, 2027-01-01: the Largo of BWV 1043 "is great", its finale "ok").
- Portato: where two or more string parts repeat notes together in a slow movement, the notes of half a bar go under one bow, which goes on and only leans in on each
  (Brandenburg 1, Adagio). Bariolage: quick figures that rock across an open string are slurred in fours, the two strings ringing into each other (the storm of
  Vivaldi's Summer). `portato: 0` and `bariolage: 0` in `players.js` turn them off (the owner, 2027-01-01: "B are good in both").
- Hooked bowing: a dotted rhythm's long and short note go in one bow with a small stop between, and the next pair in the other, but for a phrase's first beat, its climax and storms.
  Slurred staccato: three or more even notes going by step into a strong beat in one bow, each pricked, the arrival in the other. `hooked: 0` and `pricked: 0` turn them off
  (the owner, 2027-01-02: "both B are good").
- Measured tremolo: a note said again and again, four times or more and quicker than 0.2 s (Summer's storm), in short strokes that stay on the string, the arm leaning on each beat's first,
  a long run growing where the phrase gathers and falling away where it lets go. `tremolo: 0` turns it off (the owner, 2027-01-02: "B is better").
- A chorus is single voices. The singers' words are guessed to be English or Latin from their spelling.
- Notes outside an instrument's compass are shown on its card.

## Music

The notes of the other masters are from the Mutopia Project (mutopiaproject.org), typeset by the people named with their licences on the page: public domain, CC BY 3.0
(BWV 16, BWV 1046) and CC BY-SA 3.0 (Handel, Marcello, Boismortier). `pieces.py` takes the notes only and gives instruments and tempos.

Purcell's are from the PDMX dataset (doi.org/10.5281/zenodo.15571083: MuseScore users' scores marked public domain or CC0), the sonatas from
github.com/Zipheir/purcell-12-sonatas and purcell-10-sonatas (CC0), and some from the Mutopia Project; each piece names its typesetter and licence.
`purcell.py` takes Purcell's notes and words only, and leaves editors' written-out keyboard parts out where it can. The words of nine songs were lost in the
dataset and are given back from the old texts, but for the catch "The glass was just timed", which is sung on "la". Tempos follow recordings' lengths (MusicBrainz) where they were found.
