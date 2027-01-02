# pajupilli

A real-time General MIDI instrument built on physical models (pianos, organs, guitars,
basses, bowed and plucked strings, brass, woodwinds, tuned and untuned percussion, voices,
synthesizers, effects, and room acoustics), played live from a MIDI keyboard or rendered
from MIDI / MusicXML files (`-play`). See `README.md` for a quick start and `research/`
for the physics and measurements.

It began as a Boehm concert flute (B foot) waveguide model (see `REQUIREMENTS.md` for that
initial milestone); its woodwinds and brass still share that air-column core:

- The wind/brass bore is a 1-D acoustic waveguide: 96 pressure points at 48 kHz (7.5 mm
  apart), stored as 6 × 16 float32 so the loops compile to AVX-512. Flute geometry from a
  measured Pearl PF-661 (UNSW); it agrees with a transfer-matrix model of the same flute
  (`tools/tmm.py`) within 1.4 cents rms over the first three resonances of every fingering.
- 16 tone holes with pads that move in 10–16 ms, real fingerings C4–C7.
- An air jet driven by the sound in the embouchure hole, from the player's
  lungs, mouth, tongue and lips.
- About 1-2 % of one core per wind instrument (the ensemble in a hall: ~7 %).

## Build

    make            # AVX-512, fast-math (needs libasound2-dev); each source by itself, 12 at once (make J=4: 4), only what changed
    make scalar     # portable reference build

## Play

    ./pajupilli -live           # finds the 25-key MIDI controller, plays through PipeWire/ALSA
    ./pajupilli -live -v        # also prints the MIDI events
    ./pajupilli -selftest       # a short arpeggio without a keyboard
    ./pajupilli -live -inst piccolo   # or alto, bass (default: flute)

Options: `-dev hw:1` (another ALSA device), `-period 64 -periods 3` (buffer),
`-transpose 12` (keys to sounding pitch; default: the controller's lowest C plays the
instrument's lowest octave, notes outside its range fold in by octaves),
`-midi NAME` (another MIDI controller).

Latency, key to first sound: ≈ 10–15 ms (1.3 ms periods; PipeWire is asked
for the same quantum).

### Video (`-out_mp4 FILE.mp4`)

`-play FILE -out_mp4 OUT.mp4` writes `OUT.wav` and a 1080 x 1080 video of it (ffmpeg). A singer's
words run karaoke style (`OUT.ass`; `PJ_KARAOKE=0`: without). With piano, harpsichord, clavinet
or organ parts, their notes fall onto a keyboard (src/keysvideo.h): each key at the moment the
player played it, bars rounded with velocity as their tone's depth, the keys going down under them,
a faint trace where a string rings on under the sustain pedal, the pedal's depth as a line under
the keys. The hands by a score's staves (else by a part's two tracks, else by each hand's reach),
an organ's colours by its plan's divisions (Pedal in the left hand's). The range is the piece's, to
octave edges; with words the keyboard rises and the words sit under it. A score's title and
composer show for the first seconds. A light "PAJUPILLI" watermark sits in the middle of the notes' fall. A singer's voice falls with
the notes as a drawn line at its place in the piano's scale (a Lied's voice over its piano): the
pitch it sang, heard from its own sound every 6 ms near each note, so the vibrato is a wave and a
scoop or a glide is drawn as sung; the line as wide as the voice is loud, broken where no tone
sounds (a consonant, a breath), a small point at the strike line where it sings now. A band's bass and
drums (a jazz trio's: piano, bass, drums) sit under the keyboard, where there are no words and no
organ console (`PJ_NOTES_BAND=0`: not). An upright bass stands at the right the whole height of
the picture, seen from the hall (scroll, board, the varnished body with its bouts and f-holes,
bridge, tailpiece; the G string at the left), the keys and the kit beside it
(`PJ_NOTES_UPRIGHT=0`: lying as the electric's); an electric bass on a fingerboard strip under
the keys, the nut at the left and the lowest string at the bottom. Either way each note on the string and at the stop the bassist's hands
chose, the stopping hand's fingers moving from place to place, one pressing while its note
sounds, the plucking hand's fingers pulling through the strings (the thumb, both fingers stacked,
the tips in turn, as the bassist plucks), the string swinging as a blur from the stop to the
bridge and dying away; an upright without frets, an electric with its frets, inlays and
pickups. Under it the drum kit seen from above, the drummer at the bottom: a drum's head
pressed where struck, a ripple running out; a cymbal tilting and swinging back, its light
moving, ringing out over its own time; the hi-hat opening and closing with the foot; with
brushes the strokes as fans of wires and the left hand's brush circling on the snare, a turn
a bar. 60 frames a second, each at its exact time.
A church organ is shown as its console: three manuals (III Swell, or Janakkala's Brustwerk; II
Hauptwerk; I Positiv) and the pedalboard under them, each key going down on the manual its plan
plays it on, the notes falling in their division's colour; above the notes the stops of the
organ's disposition as drawknobs after the Gloria Concerto 355cc's (on two jambs of wooden
shelves, a division's half on each with its nameplate, the knobs on a hexagonal lattice: every
second shelf offset by half a pitch, evenly spaced; couplers and tremulants on the top
shelves), each knob's face a diffuse lamp, grey when off, pulled out and glowing warm yellow to
orange while its stop is drawn; the swell box's opening as ten lamps by the pedals
(`PJ_NOTES_CONSOLE=0`: one keyboard).
A tonewheel organ alone at the keys has its console too: the drawbars at the top (the upper manual's
nine, the pedals' two, the lower manual's nine), as far out as they are drawn and moving as they are
changed; the two manuals and the 25 pedals, each note falling onto the one it is played on; the swell
pedal, and the rotary speakers' switch (left slow, up stopped, right fast). With another keyboard
instrument in the piece they share one keyboard, and the console is drawn small between the speakers.
`PJ_NOTES=0`: the still picture; `PJ_NOTES_THEME` slate (default), ivory, parchment, sage, night,
walnut; `PJ_NOTES_FALL` 3.2 (s from the top to the keys); `PJ_NOTES_FPS` 60; `PJ_NOTES_TITLE` 7 (s;
0 none); `PJ_NOTES_GLOW=0`: no light at the strikes. `PJ_PLAY_UNTIL=40`: only the first 40 s.

### Checked tempos (`tempos.tsv`)

A sequenced file's tempo is often not the composer's. `tempos.tsv` (beside the program, else in the current folder)
lists files whose tempo was checked against the composer's metronome mark or a respected edition: the file's name and
size, the scale, the reference and the sources. `-play` scales such a file's whole tempo map (its rubato kept) and says
so: `(the tempo x1.368 by tempos.tsv: ...)`. `PJ_TEMPOS=0`: the file's own tempo; `PJ_TEMPO_SCALE=1.1`: any file 10 %
faster.

### An orchestra's winds

In an orchestral file (two or more wind, brass, timpani or harp parts with bowed strings, not jazz or pop) the flute,
the oboe and the clarinet play 2 dB louder, one player a line as written (the owner on Beethoven's First, II, 2026-12-13):
`PJ_ORCH_FLUTE_DB`, `PJ_ORCH_OBOE_DB`, `PJ_ORCH_CLARINET_DB` (dB, 2; 0 as before).

Where a file rides a brass part's level with its expression (CC 11), as a sequencer's orchestra does under flat
velocities, the player tongues each note at the dynamic the expression stands at, the note's body staying at the
fader's level: a p horn note no longer starts with an f note's attack turned down (7-12 dB over its own body, heard as
accents where the music has none). A sforzando the file draws as a fall of the expression keeps its attack at the
height it falls from. `PJ_EXPR_PLAYED`: the velocity x expression^this (0.7; 0: the fader alone, as before). The
flute's and the clarinets' attacks were not lower with it, their spikes the file's own sforzandi.

### Sforzandi (`src/sforzando.h`)

Shared as in an orchestra: the conductor reads them and decides their weight, character and balance; each player makes
the attack and its fall on their own instrument (the owner, 2026-12-13: "the immediate decay is missing", "the
system doesn't even understand which notes are sforzandos").

- **Read**: in a part whose level the file rides with its expression (CC 11), a leap up at a note's start (or a rise
  within a 32nd) that falls back within about a beat (0.8 s at most) is a sforzando of that note, not a line: the
  expression is held at the level it falls to, and the note gets the fall as its accent. A note of the part still
  sounding over the start keeps the file's swell.
- **Character** by the era the director reads: Classical a shock (the attack held 30 ms, let go with a time constant of
  80 ms), Romantic a lean (50 ms, 200 ms), Baroque between (40, 120).
- **Balance**: in a tutti sforzando (four parts or more within a 32nd) the flutes give x 0.85 of their bite.
- **Played by the breath or the bow** (a flute, a reed, a brass instrument, a bowed part, a bellows): the file's
  expression rides the breath or the bow (`PJ_BOW_RIDE`), so the sforzando is drawn again in it: from its peak, held for the conductor's hold, then falling to its level
  in dB with the conductor's time constant (a low note's times slower by (262 Hz / f)^0.25 within 0.8 .. 1.5); the key
  as written. (Flattened to the level it falls to with the lift put in the key, a wind's attack was blown at its piano:
  the oboe spoke 40-60 ms late and the flute's peak was a 20 ms blip, 3-5 dB under the file's ride; the string
  section's bow 2-4 dB under it, no bite.)
- **Played by the key** (any other part): the key struck the lift over the note's own velocity as far as the
  instrument's velocity goes, the rest a gain on the attack alone, the expression held at the level it falls to; the
  body at the note's own velocity, no bell or swell over it; let go at the conductor's times x the player's: a bow's
  bite x 0.8, brass's x 1.15, a low note slower as above.

`PJ_SFZ` (1; 0: the expression a fader, as before), `PJ_SFZ_MIN_DB` (3), `PJ_SFZ_TAU` (x the times, 1),
`PJ_SFZ_LIFT` (x the lift, 1), `PJ_SFZ_TUTTI_FLUTE` (0.85), `PJ_SFZ_BOW` (0.8), `PJ_SFZ_BRASS` (1.15); `PJ_SFZ_LOG`
lists each one found and how each keyed one is played.

A wind's support at piano (`PJ_LINE_SUPPORT`, 0.6): wherever the file rides a wind's level with its expression, below
the middle the breath follows only that share of the fall and a gain gives the rest, the level the same. With the
whole fall in the breath, the file's piano (CC 11 at 47, the breath's floor) was played starved: "a bit low on air";
with 0.6, the top octaves 1-2.5 dB fuller at the same loudness: "much better with support" (the owner, 2026-12-14,
Beethoven's First, II). 1: the whole fall in the breath, as before. The flute family (flute, piccolo, recorders,
ocarina, end-blown) takes less, `PJ_LINE_SUPPORT_FLUTE` (0.85): with 0.6 the flute alone went 1.2 dB louder at the same
ride (its gain does not give back all its breath's level), heard as "flute is getting a lot more volume". The reeds,
single and double (clarinets, saxophones, oboes, bassoons), take more, `PJ_LINE_SUPPORT_REED` (0.5; the owner's choice). A bowed part
gets support too, `PJ_BOW_SUPPORT` (0.85): below the middle the bow plays that share of the ride's fall.
The ride's rise is taken quickly, its fall through the body (`PJ_LINE_RISE`, 0.01 s, against `PJ_LINE_BODY`'s
0.05 s): a sforzando's air and bite come with the attack, not 40-60 ms after it.
A bowed sforzando under the ride bites (martelé) whatever its ridden velocity (`PJ_SFZ_BITE`, 1): the section's
sforzando keys had been landing eased in at 43-50. Heard with the reeds at 0.5: "both good", "perhaps reed is the
best" (the owner, 2026-12-15). A part whose note rings away (piano, harp, timpani) plays its sforzando as the stroke
alone, no gain over its attack (`PJ_SFZ_STROKE`, 1). `tools/sfzpitch.py` measures the pitch through a sforzando: within
3.5 cents of the plain line after 120 ms for the eight instruments measured (Sforzando.md).

### A score video (`tools/scorevideo.py`)

`tools/scorevideo.py FILE.mid OUT.mp4` renders the piece (`OUT.wav`) and makes a 1920 x 1080 video of it as a full
score: every part in notation, a system a screen, and a blue line that goes with what is heard. The line follows the
render, the director's rubato included: `PJ_TICKMAP=FILE` makes `-play` write each note-on's file tick and the second it
sounded. `--wav OUT.wav --ticks OUT.ticks` uses a render made before, `--seconds S` makes only the start (a test),
`--keep` keeps the MusicXML and the pages' pictures.

The score is the MIDI file read as a sequencer wrote it: onsets snapped to 16ths, 32nds and triplets, a note held to
the next unless the file leaves a clear rest, one voice a staff, concert pitch (the double bass an octave up). Parts
are named, ordered, clefed and bracketed by instrument (the track's name, else its program), the key from the file (a
lone C major, often a default, replaced by the notes' key when that fits clearly better), accidentals spelled by the
key, dynamics from the expression controller and the velocities at each entry. The drum channel is not drawn. It runs
on its own Python, `/home/jyrki/.venvs/score` (Verovio engraves, music21 writes the MusicXML), and needs ffmpeg.

### Scores (MusicXML) in `-play`

    ./pajupilli -play song.mxl -o song.wav      # .mxl (compressed), .musicxml or a MusicXML .xml

`-play` also reads a MusicXML score (`src/musicxml.*`; the owner, 2026-12-06: "a version of pajupilli that can
play musicxml (and sing as well)"). The score is performed as written into a MIDI file in memory, which then
goes through everything a MIDI file does (the director, the planners, the players). What is read:
- the notes in every voice and staff, ties joined, cue notes left out, a part's transposition;
- the form unrolled: repeats (their `times`, else as many as the verses written under them), first and second
  endings, da capo / dal segno, to coda, fine; a staff of one verse's own notes ("Voice (v.2)") sung on that
  pass by the part's singer, the main staff resting there; a part "for practice only" left out;
- the lyrics: each note's syllable of the verse of that pass, as a lyric event; the part with them is sung by
  the lead singer (below), in its own words; a lyric printed smaller than the score's lyric font is a note on the
  page, not sung, while such lyrics are under a quarter of all (Abide with me's "Edited, yet respectfully left
  the domain." under the tenor; the only such score of the 2246 on this machine; `PJ_MXL_SMALL_LYRICS=0`: sung);
- the tempo: the written tempi (`<sound tempo>`, metronome marks), rit. / rall. / accel. words where no
  tempo is written for them, a tempo; fermatas 1.75 times as long (`PJ_MXL_FERMATA`), the whole ensemble waiting;
  nothing written in an instrumental piece after the Baroque: a guess from the notes (`PJ_MXL_TEMPO_GUESS`), and in
  3/4 with no short notes and hardly a fermata at least a dance's 144 a minute (`PJ_MXL_MINUET`; Haydn op. 74/1's
  Menuetto was 100, a chorale's tempo);
- the dynamics: the marks as velocities (pp 36, p 49, mf 80, f 96, ...; fp an f attack then p; sf, sfz,
  fz a push on that note), hairpins and cresc. / dim. towards the next mark (a short one with none after it a
  swell of 12 that returns), accents; a part with no marks of its own (the singer's, as songs have them)
  follows the first part that has them;
- the articulation: staccato (half the length), staccatissimo, portato, tenuto, slurs (full length), the rest
  0.92 of it; a sung part keeps its lengths (the singer joins its own notes);
- ornaments: grace notes on the beat (a single one half its note, at most its written value; others about
  70 ms), trills, mordents, turns (about 70 ms notes), tremolos, arpeggiated chords (35 ms a note);
- the pedal marks as controller 64; a piano part with none pedalled by the pianist's plan (as `-pianist`, by the
  harmony; `PJ_MXL_PEDAL=0`: dry as written); a piano's chords as a pianist's hands play them: the louder top note
  ahead of the rest by 5 ms + 1 ms a velocity step (at most 25, `PJ_HANDS_LEAD`), the other notes scattered by 5 ms
  (`PJ_HANDS_SCATTER`; `PJ_HANDS=0`: together); a keyboard part named a harpsichord (cembalo, clavecin) on the harpsichord;
- who sings: the voice the part names (soprano, mezzo, alto, tenor, baritone, bass); a man's part written in the
  treble clef (a clef with an 8 below, a named man's voice, or a song cycle for a man: Winterreise, Die schöne
  Müllerin, Schwanengesang, Dichterliebe, ...) sung an octave lower, by a baritone when no voice is named
  (`PJ_MXL_VOICE=0`: the range alone; `PJ_SINGER_VOICE`, `PJ_SINGER_SHIFT` still choose);
- the era, from the composer's name (Baroque, Classical, else Romantic): the director's style unless
  `-style` gives one (`PJ_MXL_ERA=0`: read from the notes, which take a song's even accompaniment for a
  Baroque motor).
The log says what was read: `MusicXML: 105 measures, 137 played (2 passes at most), 365 s; Singstimme (sung,
ch 1) Pianoforte (program 0, ch 2); 318 syllables, ...`. All 1462 scores of the OpenScore Lieder corpus read.

### Controls (25-key MIDI controller, default program)

| Control | Does |
|---|---|
| Keys | Notes. Velocity sets the breath (soft: gentler, slower onset; hard: more pressure, a sharper attack) and finger speed (harder keys land the pads faster: louder key clicks). Overlapping keys **slur**. A new key soon after release is a soft "du"; from silence, velocity chooses a breath attack (soft), "tu", or an accented "t" (hard). |
| Joystick X | Roll the flute in / out: pitch bend through lip coverage |
| Joystick Y | Breath push |
| Sustain pedal | Keep blowing between keys (every key slurs unless hit hard) |
| CC 80 (a button or footswitch) | The bowed strings (violin, viola, cello, contrabass): pizzicato while on (64 and up), each key plucked at once; arco again at 0 |
| CC 82 (in a file) | The bowed strings: the string to play on (sul G ...): 1 .. 4 by number (I the highest), 107 G, 102 D, 109 A, 100 C, 99 the director's, 0 the player's own again |
| Pad 1 (hold, press harder) | Breath controller: pad pressure is the breath |
| Pad 2 (hold) | Flutter tongue; pressure = depth |
| Knob 1 (CC70) | Dynamics: breath and lip opening |
| Knob 2 (CC71) | Brightness: jet offset at the edge |
| Knob 3 (CC72) | Air: focused → airy (lip opening, breath noise, edge hiss) |
| Knob 4 (CC73) | Vibrato depth |
| Knob 5 (CC74) | Vibrato rate 4–7 Hz |
| Knob 6 (CC75) | Attack hardness |
| Knob 7 (CC76) | Release time |
| Knob 8 (CC77) | Volume |

With a synth lead (`-inst lead-saw`), the first three knobs work the filter instead:

| Knob | Synth lead |
|---|---|
| Knob 1 (CC70) | Formant spread: each key its own fixed filter offset, within ±12 semitones at full turn (the level is knob 8) |
| Knob 2 (CC71) | Cutoff: two octaves under the note to five over it (up to ~19 kHz); an octave over at rest |
| Knob 3 (CC72) | Resonance, which in a ladder is the Q: about 0.5 at 0, 5 at the middle, 19 at 0.85, self-oscillating from about 0.92. Live prints the Q as it turns |

The knobs start from their defaults until you turn them.

### Polyphony (`-poly N`, default 8)

    ./pajupilli -live            # a pool of 8 flutes
    ./pajupilli -live -poly 1    # one flute only

The keys are dealt to a pool of flutes, each its own model and player (with its own
breath wander). How many play is guessed from the playing: keys struck together (within
35 ms) are a chord, one flute each; a key pressed while another is held is a slur on that
flute, as with one flute; keys held together for more than 100 ms are separate lines and
each older note moves to a flute from the pool (it re-enters with a fresh attack). The
number of lines is the most seen lately and drops back after 2 s with fewer; it prints
`playing: 3 x flute` (in an ensemble `playing: bass, alto, 2 x flute`) as the instruments
in use change (an instrument counts for 2 s after its last key). A new line takes the free flute that played nearest in pitch and
most recently; silent flutes are not computed. The mix is scaled by 1 / sqrt(flutes
playing). Controls (breath, vibrato, knobs) go to every flute, but
each player has its own vibrato (rate ±8 %, depth ±15 %, its own phase, drifting with the
breath) and its own flutter tongue (23-31 Hz), so the flutes never pulse together. `./pajupilli -polydemo -o
poly.wav` plays a line, a held note under a melody, and chords.

Flutes sounding together tune to each other by **the pajupilli intonation** (an adaptive just
intonation of the project's own design, `PJ_JI=0` turns it off): every pair asks for its interval's nearest simple ratio (fifth +2 c, major third
-14 c, minor third +16 c, ...), simpler and closer intervals weighing more; a least-squares
solve gives each flute its offset (within ±30 c), weakly pulled to equal temperament, and
a note already sounding stays where it is so a new note fits the chord and progressions do
not drift. The highest note is tuned less: it is pulled to equal temperament, the more the
less clearly harmonic its sound (shimmer, vibrato, an inharmonic spectrum: the pads' bell,
pipes, glass; `PJ_TOPPULL`), and the notes under it find the chord's justness. Such sounds
are also corrected at most 11 c (the pads and effects always; others by how unclear: a clean
tone keeps the full ±35 c); a note at its limit is held there and the others fit it. Each flute gets
there with its lips, by ear. It prints `tune: C4 +1 E4 -12 G4 +3`.
In the demo the flutes reach their targets within 1-2 cents and the chords' measured
roughness (Sethares, from the partials) drops by 21 %.

### Ensemble (`-ensemble`) and the room (`-room`)

    ./pajupilli -live -ensemble                  # bass, alto, two flutes, piccolo
    ./pajupilli -live -ensemble alto,flute,flute # any list
    ./pajupilli -live -room church               # dry, studio, smallhall, hall (default), concert, church
    ./pajupilli -ensemble -polydemo -o choir.wav # with a five-voice chorale (stereo)

A flute choir instead of a pool of one instrument: the keys are at sounding pitch over the
whole ensemble (C3 to B7; keys beyond it fold in by octaves). Each instrument plays only its own
range: a note never goes to the piccolo or a flute an octave up; when no free instrument reaches
it, the nearest busy one that does moves to it (`move: E3 to bass (from C3)`; the old key stays
held under it, as in a slur). A note goes to the instrument it suits
(each has a comfortable range; the flutes lead when several would do), a chord is dealt as a
whole, low notes to low instruments, without voices crossing (the keys of a chord struck
within 35 ms may move to a better instrument as the chord arrives; it prints `deal: C3 bass,
G3 alto, E4 flute 1, C5 flute 2, G5 piccolo`), and a line keeps to its instrument. The
pajupilli intonation works across the ensemble.

The instruments play in a room, a reverberant space of its own: a shoebox of the room's
volume, the players on a line across the stage (high instruments on the left), the listener a
pair of microphones further in, aimed out to the sides (stereo). The early sound is the direct
sound and the reflections off the walls, floor and ceiling (to second order; hard side walls,
an absorbing audience floor), each picked up by the microphone facing it: a player on the left
comes back off the right wall in the right channel, 30-40 ms later in the hall, the stage
mirrored (about 11 dB between the channels); the reverberant field is a
16-line feedback delay network sized from the room, its decay from the RT60 and its level
from diffuse-field theory (in the hall at the listener about as loud as the direct sound).
Each player feeds it through diffusers along its own random direction and each listener takes
its own: after 50 ms the room is even left and right and uncorrelated, wherever the player
sits (`./pajupilli -roomimp hall` shows it). Every instrument hears the room's sound and the others' direct
sound in its bore: the pressure acts on the embouchure, the open holes and the foot, in series
with each opening's radiation load, so an instrument takes in only as much as it would
radiate. The silent flutes of the pool are computed too, and ring in sympathy. No energy is
made in the loop: a silent flute gives back 0.1-1 % of the room's sound (`./pajupilli -scatter`
measures it), and the walls and the air take the rest as heat at the room's RT60. `-room dry`
is the old behaviour (no room, silent flutes not computed).

### The flute family

| `-inst` | Sounds | Range (sounding) | Model rate |
|---|---|---|---|
| `flute` | as written, B foot | B3–C7 | 48 kHz |
| `flute-c` (or `-cfoot`) | as written, C foot | C4–C7 | 48 kHz |
| `piccolo` | an octave higher; its E7 and A#7 on its own fingerings (the flute's waver or fall 10 dB on the piccolo's bore, `PJ_PICC_E6`, `PJ_PICC_BB6`); the family's A6 on hole 12 closed (the old one 10 dB under its neighbours) | D5–B7 | 96 kHz |
| `alto` | a fourth lower (in G); its cork further out than the flute's scaled (x1.5, `PJ_ALTO_CORK`) and its own E6 fingering, so its third octave is in tune to written A6 | G3–E6 | 36 kHz |
| `bass` | an octave lower | C3–D5 | 24 kHz |

The flute has a B foot by default (the "H-Fuß"): one more key, the C hole at 592 mm, and
the tube on to 633 mm from the embouchure; it adds low B3 and changes the high resonances.
Players drop it for the weight; here it costs nothing. The controller's octave-down button reaches
the B. C7 is played without the gizmo (in the model the gizmo makes it 50 cents sharp), with the
fourth and sixth keys up (`xxxoooxoxxxooxoo`, 2026-12-03): in tune from v40 to v120 at a strong
breath (x1.45), as a flute's top C is blown; the older fingering played it 28 to 39 cents sharp.
B6 has the eleventh key down too (the piccolo keeps the old B6). `-cfoot` gives the C-foot flute.

Each is the concert flute resized: tube lengths by the pitch ratio, bores to the real
instruments' (piccolo ~10.5 mm, alto 26 mm, bass 35 mm), embouchure, lips and jet by about
the square root. Same Boehm fingerings; the piccolo has a D foot. The piccolo's bore is its own
(`PJ_PICC_CONE`, 0: the flute's x0.55): a cylindrical head 10.4 mm wide (`PJ_PICC_HEAD`) and a
body narrowing from the joint to 8.4 mm at the open end (`PJ_PICC_END`), as the modern piccolo's;
on it its written D6 and B6 take their own fingerings (`xooxxxxxxooxoooo`, `xxxxooxoxxoooxoo`).
Each runs at its own rate so
the bore keeps its 96 points, resampled to 48 kHz. Offline commands take `-inst` too, with
sounding MIDI notes (`./pajupilli -inst bass -note 48`).

Velocity is the breath: x e^(1.05 (dyn − 0.5)) on the concert flutes (`flute`, `flute-c`; since
2026-12-03; it was 0.6, still the piccolo's, the alto and bass flutes' (with 1.05 their slurs broke)
and the duct and end-blown flutes'), so velocity 16 to 127 about doubles the
pressure, the order of a flutist's pp to ff on one note (Fletcher 1975; the figure from memory,
not checked against the paper). In the first octave a
soft key is darker and softer by the jet itself (D4: 5.4 dB from velocity 16 to 127 by the model
alone, was 3.4; the soft note's centroid 0.77 of the loud one's, was 0.93) and a little flat
(−12 c at velocity 16, +2 at 127: the lips' cover makes up part of it); from the second octave up the
note holds its register only from about mezzo-forte's breath, so there velocity is still mostly
the velocity gain (`PJ_DYNP` sets the law for all of them).

### Other woodwinds

| `-inst` | What | Range (written) | Model rate |
|---|---|---|---|
| `soprano-recorder` | soprano (descant) recorder in C, Baroque fingering: duct, reverse-conical bore, the thumb pinched for the upper registers | C5–D7 | 72 kHz |
| `recorder` (`alto-recorder`) | alto (treble) recorder in F | F4–G6 | 48 kHz |
| `tenor-recorder` | tenor recorder in C | C4–D6 | 48 kHz |
| `bass-recorder` | bass recorder in F | F3–G5 | 36 kHz |
| `baroque-flute` | one-keyed Baroque flute (traverso) in D: boxwood, a cylindrical head, a contracting conical body, six small holes and a D# key; fork fingerings (F, G#, Bb, C) softer and veiled; softer and darker than the Boehm flute. `-reinstrument flute=baroque-flute` plays a file's flutes on it | D4–A6 | 48 kHz |
| `ocarina` | alto C, 12 holes: a vessel (Helmholtz), duct | A4–F6 | 48 kHz |
| `bottle` | blown bottles, one per note, jugs to vials (Helmholtz): a pan flute of glass, its jet, vibrato kinds, phrase ends and tonguing | C2–C8 | 96 kHz |
| `shakuhachi` | 1.8 (in D), end-blown: the lips cover the rim (meri / kari); otsu, kan and dai-kan by overblowing | D4–A6 | 48 kHz |
| `panflute` | chromatic nai with bass pipes (bass nai, toyo), one stopped pipe per note; the jet aims itself (a stopped pipe takes no steady flow); a hand, diaphragm and throat vibrato; airy phrase ends; the pipe put down rings on (~25 ms at G4, `PJ_PIPE_RINGON`); a glide (a soft overlapped key, or the director's slide) a third or more is a run, the jet sliding over the piece's scale's pipes between, ~30 ms each (`PJ_PAN_RUNS`) | C3–C7 | 96 kHz |
| `clarinet` | in Bb (sounds a tone lower), register key; the altissimo (written C#6–C7) on the third resonance, the player voicing it (the mouth's resonance tuned to the note, `PJ_REED_VOICING`); tongued again out of the altissimo after a rest, the tongue stays on the reed till the keys have landed, at least 20 ms (`PJ_CLAR_LEAPKEYS`, s; 0: the rest counted against it, as before), and without the old compass's general row for the interval (`PJ_CLAR_LEAPTONES=1`: with it): no key over written C6 was practised | E3–C7 | 48 kHz |
| `soprano-sax` | in Bb (a tone lower); D#6–F6 voiced (`PJ_REED_VOICING`) | Bb3–F6 (F#6: not found, folded) | 48 kHz |
| `alto-sax` | in Eb (a sixth lower); F6 and F#6 voiced: on their fingerings the bore's first resonance is the stronger, and the player tunes the mouth to the note (`PJ_REED_VOICING`, `PJ_REED_VOICEQ`, `PJ_REED_VOICEAT`; after one, the mouth lets go over 0.3 s, `PJ_REED_VOICEHOLD`; the breath's noise driven into that resonance no more than into a vowel's, `PJ_REED_VOICEHISS` (the soprano's whole); the ear listening within 90 c of the note, `PJ_REED_VOICEEAR` (not the clarinet's); a voiced note's breath no softer than 0.35 of the dynamics, `PJ_REED_VOICEFLOOR`, and the dynamics asked past its narrow breath given as level, 16 dB per unit, `PJ_REED_VOICEGAIN`, so the velocity and the key row move it as its neighbours) | Bb3–F#6 | 48 kHz |
| `tenor-sax` | in Bb (a ninth lower); written D#6 with the A4 and F4 holes closed under the palm keys (the plain one fell into its low register from a rest, `PJ_TENOR_DS6`); E6–F#6 the palm keys, voiced (`PJ_REED_VOICING`) | Bb3–F#6 | 36 kHz |
| `baritone-sax` | in Eb (an octave and a sixth lower); E6–F#6 the palm keys, voiced (`PJ_REED_VOICING`) | Bb3–F#6 | 24 kHz |
| `oboe` | octave keys; B5 with the Ab and Eb keys, C6 with the B4 hole closed and the Eb key (the plain ones started or stayed in the low register; the English horn's written C6 likewise, `PJ_OBOE_TOP`; its written C#6 on its 4th resonance, `ooxxoxxxxxxxxxxoo`: on C#5's fingering with the octave vent the first resonance spoke for 140-210 ms, `PJ_EHORN_CS6`); D6–F6 (the English horn's written D6–E6) on the third resonance, voiced (`PJ_REED_VOICING`) | Bb3–F6 (the English horn written Bb3–E6; its F6 not found, folded) | 48 kHz |
| `bassoon` | flick-key vents for the 2nd register; A3 on both vents and Bb3 on the upper one, as B3 to F4 (on the lower vent both sat 22-30 c flat on the lips' top, and Bb3's practised start spoke an octave low, `PJ_BASSOON_BB3`) | Bb1–B4 (F#4–G#4 by fingering, 2026-12-11; A4, A#4, B4 half-hole with the lower flick vent, 2026-12-12, a slur or tongued note into them with the tongue kept on the reed 20 ms less the gap, `PJ_BSN_LEAPTONGUE`; the instrument to E5: C5 up not built, folded) | 24 kHz |
| `duduk` | in A: a large soft double reed on a cylindrical bore | A3–C#5 | 48 kHz |
| `shawm` | treble in D: a wide cone flaring smoothly into its bell, a reed behind a pirouette | D4–D5 | 48 kHz |
| `shehnai` | in C: a narrow cone, a small reed between the lips, shaded holes for the komal notes | C4–G5 | 48 kHz |

**The recorders in `-play`** (`src/recorders.*`). A General MIDI recorder part (program 75) is played
on the recorder its notes ask for, by their sounding keys as the file writes them:

- **Several channels of recorder** (a consort): each channel on one instrument, the first of
  soprano, alto, tenor, bass whose compass holds the whole channel.
- **One channel**: phrase by phrase, each whole phrase on the first of soprano, alto, tenor, bass
  that holds all of it. A phrase ends where the director reads its end with nothing held over it,
  or at a silence of `PJ_RECORDER_BREATH` (0.4 s).
- A phrase wider than any one compass is parted at its best breath (the longest silence, else after
  the longest note), and its parts again; a chord too wide is shared note by note. A channel of a
  consort that no one instrument holds is played as a channel alone. Keys under F3 or over D7 go by
  octaves.

- Each recorder is practised so that every note is equally loud, A-weighted (`tools/recorderlevels.py keys`, each key its own
  gain in `src/gmkeys_data.h`; `check` measures): in a room, the mean over rooms and seats (one seat's own note to note
  differences, ~3 dB, stay). In the `dry` room the alto and tenor are uneven by that.

- A tongued start in the first register is a burst of breath at the tongue's opening (`Flute::pulseAt`: a skewed Gaussian
  in time, the same for every note, its peak 0.6 ms after the tongue opens and gone by about 15 ms), up to 3.9 (soprano),
  4.8 (alto), 5.7 (tenor) or 6.9 (bass) times the pressure, then the low steady pressure: the first register speaks 15-20 %
  sooner (the bass's C4 in 43 ms for 60, its F3 hardly: 247 for 272), no sharper, the octave no louder. `PJ_RECORDER_PULSE`:
  its strength (1; 0: none).

`-play` prints each channel's choice. `-reinstrument recorder=tenor-recorder` keeps one instrument;
`-reinstrument flute=recorder` chooses as above. `PJ_RECORDERS=0`: the alto for everything.

**Volume lines in `-play`** (`src/volumeline.*`; on; `PJ_LINES=0`: note by note, as before; the plan, the measurements and every
knob in `VolumeLines.md`). The winds, brass, bowed strings, choir, free reeds and the fiddle play their level as one
continuous line through notes, joins and rests: the director's wishes (the period, the phrase to its goal, the contour,
a long note's own course), the smoothest curve near them, a body that cannot jump, and the breath, the bow and the
loudness together so that the line is what sounds. `PJ_LINE_DB` (1) scales it; `PJ_LINE_FILE=f` (channel, second, level)
draws one by hand. The part that has the tune plays its line a quarter larger (`PJ_LINE_FORE` 1.25). With the lines,
`src/joins.h` plans the joins of the solo reeds, brass and bows too: slurred, brushed or tongued, a bow slurs or
changes (`PJ_LINE_JOINS`, 1); an accent is a bump that dies in the note (`PJ_LINE_ACCENT`, 3 dB); and the trumpet breathes by
the air it has (`PJ_TP_BREATH`, as `PJ_LINES`; `Breathing.md` 10; its intake `PJ_TP_AIR_DB`, -46), the horn, trombone and tuba
too on their own air (x1.0, x1.5, x2.1 the trumpet's; `PJ_BRASS_BREATHS`).

**What the file's velocities carry** (`Phrasing.md` 2.0; `src/velline.h` judgeVelocities). A held part's velocities are
read for what they are before they are believed: constant, terraced (a notation program's p, mf, f and its written
accents), a sequencer's beat pattern, a humanizer's jitter, a player's performance, or unrelated. Its line and accents
are then believed by their kind (`PJ_VELINFO`, 1; 0: all believed), the rest left to the volume lines: a jitter and a
beat pattern are not played as a fader step at each key. Where the file rides the part's level itself (CC 11, CC 7), its
keys keep their believed line and accents only (`PJ_VELRIDE`, 1; its line's share `PJ_VELRIDE_LINE`, 1). `PJ_VEL_LOG=1`
prints each part's reading.

**The conductor** (`Phrasing.md` 2.0a). In an orchestra (strings with winds, brass, harp or timpani, or a
string orchestra; five parts or more; not jazz or a band) the director shapes the phrases: every part's
phrase goes to the melody's climax, the director's hairpins lie under every volume line, and the
accompaniment follows the tune's line more closely; a quarter stays each player's own. Chamber groups,
jazz and bands keep each player's own shaping. `PJ_CONDUCTOR` (-1 auto, 0 never, 1 always),
`PJ_CONDUCTOR_SHARE` (0.75), `PJ_CONDUCTOR_OWN` (0.4), `PJ_LINE_CONDGOAL` (4), `PJ_LINE_CONDFOLLOW` (0.9).

**An accent is the attack's** (`Phrasing.md` 2.0). On an instrument that holds its tone (bows, winds, voices,
the free reeds, the sections), the part of a key's velocity that is an accent over its line begins the note
and is let go within ~0.15 s; the body keeps 12 % of it (an eighth or shorter, all). Not a fader step for the
whole note. `PJ_VELBODY` (0.12; -1: every key's velocity for its whole note, as before), `PJ_VELBODY_HOLD`
(0.04 s), `PJ_VELBODY_TAU` (0.1 s).

**A chord's top note leads** (`Phrasing.md` 2.1, `src/voicing.h`). On the pianos, electric pianos, celesta,
vibraphone, marimba, dulcimer and harp, a chord whose keys the file strikes alike is voiced as a pianist's hand
does: its top note +3 dB (unless a higher note of the part is held over it), the inner notes -2.5, the bass -0.5;
in a part that accompanies another's melody, +1 and -1.5. Every other instrument that can voice by its touch does
the same: the clavinet, the mallets, kalimba, steel drums, koto and every synthesizer (pads, leads, synth strings
and brass, effects) as one player; a section or a split part (the string sections, choirs, solo
brass, reeds and flutes playing chords) at two thirds of it, balanced by listening, a line that splits now and
then keeping its level with the added notes under it (`PJ_VOICING_SECTION`, 0.67). Lines in separate parts that
strike together (a chorale in four parts, a string quartet, a brass choir) are balanced the same way across the
parts, each note by its place among those sounding (`PJ_VOICING_ACROSS`, 1). Not the guitars, banjo and brass section
(they voice their own), the organs, accordion, harmonica, bagpipe (one wind for every key), the harpsichord, the
shawm and two effects whose velocity is hardly their level. The dB are each instrument's own as a file plays it
(`src/velresponse_data.h`, `src/decay_data.h`), on the held parts' bodies too. A file that voices its chords
itself (a played one) is left as it is. `PJ_VOICING` (1; 0: off; other values scale the dB).

**The held synthesizers ride the volume line** (`Phrasing.md` 3.1 item 3). The pads (not the metallic one), synth
strings, brass and voice, and the leads (not the bass-and-lead and fusion riffs) follow the director's line as a
keyboardist's expression pedal would: louder and brighter into a phrase's crest, its filter opening with it
(`PJ_LINE_SYNTHS`, 1; `PJ_LINE_SYNTHCUT`, 10 semitones a unit). The synth strings and brass, the saw lead and the
polysynth, warm and new-age pads also have their filter ridden over the sections, as the lead basses do
(`PJ_KNOBRIDE_PADS`, 1).
The leads' filter goes further, `PJ_LINE_LEADCUT` (22 semitones a unit, the loudness that adds given back; 10: as the
others), and closes `PJ_LINE_ENDCUT` (6) semitones over the last 60 % of a phrase's long last note. The vibrato grows and
calms with the line (`PJ_LINE_VIB`, 1; not the mod wheel's), and so do the charang's overdrive and the calliope's steam
and wave (`PJ_LINE_DRIVE`, 1). A file's own swell on CC 11 moves the filter with all of its fall, 0.45 semitones a dB to
-14, and 0.8 a dB up (`PJ_RIDE_CUT`, 1; 0: it stopped 8 dB under the usual).
The held synths but the leads also grow wider with the line and the knob ride: the two cores' detuning, and the chorus's
or the ensemble's share (`PJ_LINE_SYNTHWIDTH`, 1). A slow pad's or the synth strings' short note (under 0.8 s, wholly at
0.2 s) speaks at once and is not begun early (`PJ_PAD_STAB`, 1; 0: the patch's slow attack whatever the length).
The lead's echo goes from side to side repeat by repeat, two lines feeding each other (`PJ_LEAD_ECHO_SIDES`, 1; 0: one line swung by a clock).
In an electronic piece played as set, the synths' notes are plain: vibrato only at the melody's long phrase ends (`PJ_MACHINE_VIB`, 0; 1: a player's on every note) and where the file turns the wheel.
The synth strings' keys have no vibrato of their own under the ensemble: the player's wish deepens the ensemble's fast sweep (`PJ_ENS_VIB`, 1), and the pulse's width moves at 0.37 Hz, off the ensemble's 0.62 (`PJ_ENS_PWM_HZ`; 0.6 and `PJ_ENS_VIB=0`: as before).
Pads and synth strings give their low end (one pole at 180 Hz, the octave below to a third) to a bass sounding under them, and have it whole again when it rests for a bar (`PJ_PAD_UNDER`, 1; 0: always whole).
A file's swell drawn in steps of 1 is played as a ride too, if it goes both up and down (`PJ_RIDE_FINE`, 1; 0: only jumps of 2 and more count).
A lead's program that plays mostly chords of three keys or more has the pads' room, not the soloist's (`PJ_LEAD_CHORDS`, 1).
A synth's note bent into its pitch by the wheel arrives straight, its vibrato after it (`PJ_VIB_AFTER_BEND`, 1).
A key that two chords of a pad or the synth strings share stays down over the change (`PJ_PAD_TIE`, 1; 0: struck again).
A held lead's line breathes at a phrase's end once it has run `PJ_LEAD_BREATH` s (4; 0: never) without air: its last note
let go 0.22 s early, a quarter of it at most; not in a Baroque reading. A shuffle on a drum machine's kit, on the grid and
with no walking bass, is not read as jazz (`PJ_MACHINE_TIME`, 1).
Phrase ends can fall. Where the wheel bends down the last note of a synth-brass phrase, every key goes on down to a fifth, darker
and softer, as the horn section does (`PJ_SYNTHBRASS_FALL`, 7 semitones; 0: the wheel's bend alone); where it bends up, a doit. A synth
lead whose file never moves the wheel drops 3 to 5 semitones off some phrases' last notes as the key goes up (`PJ_LEAD_FALL`, 0.4, the
chance at each; 0: never): notes of 0.25 s and more, velocity 70 and up, not at the piece's end and not in a Baroque reading.
`PJ_FALL_LOG=1` prints each of the leads' phrase ends and falls.

**Reverse cymbal swells are timed** (`Phrasing.md` 3.1 item 10). Each swell peaks and is cut on what it leads into:
the note's written end where it falls on a beat, else the nearest bar line where the band strikes, the swell starting
from further back in the crash (or later) to arrive there. `PJ_REVCYM_PLAN` (1; 0: a fixed 2.2 s swell);
`PJ_REVCYM_LOG` prints each.

**The vibraphone's pedal is planned** (`Phrasing.md` 3.1 item 9). A vibraphone part with no sustain pedal of its own
is pedalled from its notes as a vibist would: down through each harmony, changed where the harmony changes, lifted
over the rests; half down where a run of passing tones would smear. `PJ_VIB_PEDAL` (1; 0: as written, each bar damped
when let go); `PJ_VIB_PEDAL_LOG` prints the plan.

**Rolls** (`Phrasing.md` 3.1 items 6-8, `src/roll.h`). The marimba and the xylophone roll a long note, as before;
the steel drums now roll a note longer than about a beat (0.95 s), the hammered dulcimer a note of a second or more
(a two-hammer tremolo). On a phrase's last note the roll slows out and stops before the note's end, the bar or string
left to ring; on the marimba a short phrase end is a single stroke. `PJ_BAR_ROLL_END`, `PJ_PAN_ROLL`,
`PJ_DULCIMER_ROLL` (1; 0: as before); `PJ_ROLL_LOG` prints every stroke.

**Bowings are planned** (`Phrasing.md` 3.1 item 4, `src/bowing.h`). A bowed part whose slurs the director plans
(the solo violin, viola, cello and contrabass) has each stroke's way marked as a player would: the down-bow on the
strong beats, the up-bow for a pickup and into a crescendo, the down-bow into a diminuendo, the strokes in turn, a
retake only where a rest gives the time. `PJ_BOWING` (1; 0: each new stroke the other way from the last, as before);
`PJ_BOWING_LOG` prints the plan. On a long held stroke the bow is shared out evenly over it, its turns where each
equal part is used rather than where the bow runs out (`PJ_BOW_SHARE`, 1).

**A dying note's line is struck against its last note's tail** (`Phrasing.md` 2.2, `src/tails.h`). On the pianos,
harp, celesta, vibraphone, guitars and their kin, a line note that would land far over what is left of the last
one (more than 9 dB) is eased by up to 1.5 dB, unless it starts a phrase, is its highest, leaps up or is
accented; one lost more than 8 dB under the tail of a note held 0.4 s or more is lifted to 6 dB under it (up to
4 dB), unless it ends the phrase or the file writes a falling line. Tails under -20 dB are a new start. Half in a
played file. `PJ_TAILS` (1; 0: off), `PJ_TAILS_LOG` prints each move.

**A phrase leans on its crest and gives the time back** (`Phrasing.md` 2.3). Where the director acts, each phrase
presses a little into its highest melody note (up to two quarters, -0.8 to -2.5 % by style), lingers on it (+2 to
+6 %) and pays the time back over the rest of the phrase, so it ends on its written time. Not under a drummer (a
piece whose drums strike every other beat or more in a quarter of its bars or more; in an orchestra's piece only the phrases
they do it in, a march; kettledrums, crashes, rolls and single strokes make no drummer), a
file's own tempo map, a fermata or the final ritardando. `PJ_RUBATO` (1; 0: off; other values scale it).

**A run leans over the bar line** (`Phrasing.md` 2.4). Where the director acts, a run of three or more equal short
notes has its bar accents halved and leans onward into the longer note it reaches, which takes the weight wherever
it falls; an upbeat after a rest is a springboard, not ghosted. Not in jazz. `PJ_ONWARD` (1; 0: off),
`PJ_ACCENT_LOG` prints each note's accent and length.

**A piano's legato overlaps** (`Phrasing.md` 2.5). Where the director acts, a piano, electric piano or celesta
note joined to the next is held 12 % of the step into it (8-40 ms), not let up the instant the next key goes down;
not a key struck again next, not at a phrase's end. `PJ_KEYLEGATO` (1; 0: off).

**A file that keeps its own time is read on its own beats** (`Phrasing.md` 2.5a, `src/beatgrid.h`). A file
off its grid (under 90 % of its notes on it) with flat velocities and one tempo that is not its beat (a score
played with its rubato in the ticks) has its beats found from its notes, its metre (3 or 4) and downbeat too;
its ticks are written again on them, every event at its own second (within a tick), and the director reads and
shapes it as a quantized file, its time left as played (no fermata stretch, rubato or final ritardando of the
director's). `-play` prints the beats found. `PJ_REGRID` (1; 0: off), `PJ_REGRID_FIT` (0.65: the share of the
starts on a beat or its half, third or quarter needed). Not with `-director off`.

**A slow pad enters early** (`Phrasing.md` 3.1, item 2; `padSpeakAhead`, src/instruments.cc). The slow strings, synth
strings 1, the warm, bowed, sweep and choir pads, the soundtrack and the goblins start a note after a rest early by
the time their sound takes to come within 10 dB of its full level (by velocity, at most 0.7 s, at most the rest less
30 ms; a chord's keys together), so it is heard on the beat. A chord changed with no rest is not moved. `PJ_PAD_AHEAD`
(1; 0: off), `PJ_PAD_AHEAD_MAX` (0.7 s).

**The flutes' joins in `-play`** (`src/joins.*`; the flutes, recorders, whistle, ocarina, shakuhachi). Two notes the
file joins are slurred, semi-slurred or tongued, and each is heard as itself:

- *Slurred*: the fingers (or lips) alone, the air going on, played as practised (`src/slurs.h`, `tools/slurs.py`):
  the breath, the fingers' speed, the lips' lead (a duct has no lips: its breath, fingers and tongue only). A slur nobody found
  a way to play gets the lightest brush.
- *Semi-slurred* ("lu", "ru", portato): the air goes on, the tongue brushes it; the level dips about 4-9 dB for ~20 ms.
  Live: an overlapping key struck 30 harder than the one before (a very hard one is tongued). `PJ_SEMISLUR=0`: the old "du".
- *Cut* (the tin whistle): a repeated note is not tongued but cut, as Irish players separate them: the air stays
  on 40 ms past a key's release, and the same note again within it is joined by a finger above it lifted for 20-35 ms
  (the G finger over the bottom hand's notes, else two above the last closed hole; a blip a third or a fourth up). The
  open C# keeps its tongue. `PJ_WHISTLE_CUTS=0`: tongued, as before 2026-12-03.
  `PJ_SEMI_FLOOR` (x the jet's own area), `PJ_SEMI_CLOSED`, `PJ_SEMI_RELEASE` (s).
- *Tongued*: the tongue closes 12-20 ms (`PJ_JOIN_TONGUE`), longer on low notes, at most about a sixth of a short one.

Which: Baroque: the good notes tongued, passing notes a step away brushed, quick ones slurred in their beat, leaps detached.
Classical: slurs over the weak beats, the half bar brushed, the bar tongued or brushed, wide leaps up brushed.
Romantic: long slurs, brushed at a leap or after 4 s. Jazz: the off-beat brushed, slurred onto the beat. Other music: the beats
brushed, steps and thirds between them slurred. Always: a sigh slurred, a phrase's first note, a repeated key and a key 20
harder than the one before tongued. Notes the file parts stay parted; a played part that overlaps some notes and parts others
has said its own joins and keeps them. The pan flute's and the bottles' joins are their own "l". `PJ_JOINS=0`: none planned.

**The double reeds' "du" and double tongue** (`src/reedplayer.cc`, `src/joins.cc`, `src/director.cc`; the oboe's and the
bassoon's, as the owner plays them, Baroque.md "Reed tonguing"). The air is one stream and the tongue only a valve: a
"du" in a line narrows the slit and damps the reed but never seals it, and the note it starts is not a start from
silence but the practised slur between the two notes (its breath, lips and fingers) with the touch on top. Low (F2 and
under) the touch is broad and soft (35 % of the slit left, 4 ms, released over 12 ms), tenor and high (G3 and over, the
oboe's whole compass) light and quick (30 %, 1.2 ms, 3 ms), blended between. `PJ_REED_DU` (1; 0: one touch for every
reed and the start practised from silence, as before 2026-12-14: in a fast Baroque run its push of the breath threw the
bassoon's vented A3 and Bb3 up to 65 c flat or into half partials), `PJ_REED_DU_FLOOR_LO`/`_HI`, `PJ_REED_DU_HOLD_LO`/`_HI`,
`PJ_REED_DU_REL_LO`/`_HI` (s), `PJ_REED_DU_EASE` (0: the breath eased through a low du), `PJ_REED_DU_LIP` (0: the lips
firmer through a high one). A "tu" in a line the same, its closure full (`PJ_REED_LINE_TU`, 1). A du with no slur
practised between its two notes starts as practised from silence (`PJ_REED_DU_STILL`, 0: s the tongue is first held on
the reed in a legato step; an experiment, not yet heard). With the du so played the bassoon's quick Baroque steps are said "du" as the oboe's
(`PJ_BSN_TURU`, 1; 0: slurred as an ornament's).
A run quicker than one tongue says, `PJ_REED_DOUBLE_RATE` notes a second (8.5: a reed player single-tongues semiquavers
at 120, 8 a second), is double-tongued (`PJ_REED_DOUBLE`, 1): in the Baroque its steps and thirds are said, not slurred,
"du-gu" (or "tu-ku" where the plan tongues), the director's pairs from the beat's grid as the flutes' "ta-ka" (the back
note off the beat). The "ku" is the back of the tongue on the soft palate, not on the reed: the airway behind the mouth
closes in 3 ms (`PJ_REED_KU_CLOSE`), leaks 0.5 mm² ("ku") or 1 mm² ("gu") through (`PJ_REED_KU_LEAK`, `PJ_REED_GU_LEAK`,
of the airway's 150), the mouth 1.3 x larger behind the reed while it does (`PJ_REED_KU_MOUTH`). Left so the ku is the
softer syllable (in a fast run -1.1 dB under the tu on the oboe, its colour 24 % brighter; -1.4 dB on the bassoon), and
the player evens it: held 3 x the tip's closure (`PJ_REED_KU_HOLD`), opened as quickly (`PJ_REED_KU_SLOW`, 1), the breath
pushed through it, the oboe's 0.08 (`PJ_REED_KU_PUSH`), the bassoon's 0.1 (`PJ_BSN_KU_PUSH`), the lips as they are
(`PJ_REED_KU_LIP`, `PJ_BSN_KU_LIP`, 0). So evened, the oboe's ku is -0.45 dB, 8 % brighter and +1 c against its tu, the
bassoon's -0.8 dB. By ear (2026-12-14) the oboe's fast du-gu is "better" and the bassoon's fast runs "slurred better"
("all of them are good and usable"): the bassoon double-tongues only with `PJ_BSN_DOUBLE=1` (0), its slow Baroque
steps tongued "du" ("better").
`PJ_REED_TONGUE_TRACE=1` prints each start's tongue.

A slur's longer, high note (0.5 s or more, 1.5 x the neighbour it is bound to, in the upper half of the
part's range in the last `PJ_VIB_SLUR_BACK` 4 bars): its vibrato begins an eighth of the way into it when it begins on the bar's first
beat, else three eighths, or five eighths when it lies more than `PJ_VIB_SLUR_NEAR` (3) semitones under the recent top.
`PJ_VIB_SLUR=0`: placed as any other note's. `PJ_VIB_PLACE_LOG=1` prints each.

`./pajupilli -inst NAME -cal` lists, note by note, how the player tunes and which notes do not
sound in their register (see Status). They play live, in `-poly` pools and in ensembles
(`-ensemble bassoon,clarinet,oboe,flute`).

What they share with the flute: the waveguide (now up to 512 cells, so a bassoon's 2.5 m fit
at 24 kHz; the bore's cells take the mean of their faces' areas, the interfaces the area there,
the stable scheme for cones and bells), the tone holes with pads or fingers (a finger slides off,
or half-holes, a hole), key clicks, the radiation and the room. New:

- **The reed** (`src/reed.*`): a damped mass-spring per unit area driven by the pressure across
  it, beating on the lay; Bernoulli flow through the slit (a double reed's duct
  loss, Vergez 2003, is in the code but 0 in every design, `PJ_REEDPSI`: Almeida et al. 2007 measured
  double reeds working as the clarinet's), the flow it sweeps as it moves; solved with the mouthpiece cell each sample. The lips
  set its rest opening, stiffness and damping; the tongue on the reed stops and damps it.
  The pitch wheel bends a reed with the lips, and the player's ear aims where the wheel takes the
  note (before 2026-12-03 it pulled the note back: 2-9 c): a full wheel a sax 100 c down and 40 up,
  the clarinet 60 / 25, the double reeds 50 / 25, the duduk 150 / 50 (`PJ_REEDBEND`, 0: as before).
  Such a fall written on a phrase's last note a saxophonist plays with the fingers, down through the notes to a fifth
  (`PJ_SAX_FALL_TO`, 7 semitones; 0: the lips' bend alone), the breath easing off, as the brass section does;
  a doit, the wheel up, goes up as the brass section's does (`PJ_DOIT_TO`), slow and then ever faster, the breath tapering.
  A note begun with the wheel away from it, a scoop or a plop, the fingers run into from up to two semitones.
  In a jazz piece a saxophonist scoops some tongued notes: started 40-80 c under and in within
  ~0.1 s, more often on accents, phrase starts and leaps up (`PJ_SAX_SCOOP`, `PJ_SCOOPLIP`).
- **Nonlinear tone-hole losses**: at playing levels the flow in a small open hole separates and
  sheds vortices (a resistance ~ rho |u| / 2 Cd^2 S^2 at each end of the chimney, linearised per
  control block). It is what makes a register vent work: it damps the low mode, whose flow
  through the vent is large, and spares the mode with a pressure node there.
- **The reed player** (`src/reedplayer.*`): breath by the note and the dynamics, the lips tune
  (calibrated per note, soft / mezzo-forte / loud), "tu", "du", breath attacks, slurs; vibrato
  from the breath (oboe, bassoon, shawm), the jaw (saxophones) or both (duduk), none on the
  clarinet but in a jazz piece (the director's reading: the jaw's, as the saxophones') or from the
  mod wheel; the player listens and tunes each held note with the lips. At the oboe's top
  (C6, C#6) the player rolls the lips out, taking less reed, as oboists do for the sharp
  third register: less lip on the blades, half the damping at C#6. Bitten harder instead,
  C#6 held its register only at the top of the bite, 19 c sharp; rolled out, it plays in tune.
  The bassoonist starts a note as a skilled player does: as the tongue leaves the reed, the
  air column is already ringing at the note (a few cycles of flow at its pitch into the
  mouthpiece, scaled with the breath; `ReedParams::prime`, `PJ_PRIME`). Over 144 random
  tongued notes: none silent (5 before), the rise to full level 20 ms (30), 14 ending over
  20 c off (27). Bb3–Eb4 (on the speaker vents, built flat) still settle slowly: they need
  their fingerings refitted. The English horn starts so too, the clarinet in its clarion, and
  the saxophones in their second register (`PJ_SAX_PRIME`, the soprano's `PJ_SAX_PRIME_SOP`, the
  baritone's `PJ_SAX_PRIME_BARI`, five times the others' for its bore of twice the length;
  the calibration learns the notes without it): tongued, those notes began in the first
  register, an octave low, for 20–75 ms (the soprano's Bb5 35 ms at every velocity). The column
  rings at the sounding pitch (`PJ_PRIME_SOUNDING`; before 2026-12-13 at the written one, a
  fifth over the English horn's note: its starts in a wrong state for 20 ms or more fell from
  64 to 18 of 294).
- **A duct** (recorder, ocarina): the windway and window fixed, the breath alone sets the pitch,
  so louder is sharper; the calibration learns each note's breath. An ocarina player knows how much: each note
  starts on the breath that is in tune at its loudness (`PJ_OCARINA_SURE`, 1; 0: found by ear, quick notes 20–30 c
  sharp). A tongued one begins up to a quarter short of it and rises into the note in ~0.1 s, less when notes follow
  quickly and towards the top, where a note speaks only on its full breath (`PJ_OCARINA_RISE`, 0.25); a note joined on
  a held breath has a push of ~0.03 s instead, the more the higher (`PJ_OCARINA_PUSH`, 0.2: without it the top notes drop
  out at the join). On a leap down the breath is let go in 20 ms (`PJ_OCARINA_LETGO`). **End-blown** (shakuhachi,
  pan flute): the flute's lips on the open top, the coverage bending the pitch. The shakuhachi's
  own notes, the open fingerings Ro Tsu Re Chi Ri (D4 F4 G4 A4 C5), their kan octave (the same
  fingerings overblown, D5..C6) and Ro's dai-kan (D6), are played with the lips at rest at the
  pitch the bore gives (its length set so Ro is in tune: otsu -12..-1 c, kan +6..+12 c with
  the jet a little shorter, as players blow the upper register, D6 +29 c), not lipped to equal
  temperament, and a listening player (a part in a piece, the others around it) tunes them from
  that pitch, not from the tempered one (pulled there by the lips, kan F5 wavered); the other notes are lipped (the kan's chromatic ones the otsu
  fingering a semitone up, lipped down: meri). The kan and dai-kan fingerings that are not the
  otsu ones overblown were found by playing every fingering in the waveguide.
  In `-play` the shakuhachi is held in the hands and aimed into the room. Each opening sounds
  from its own place as the instrument is held: the embouchure at the lips (the head shadows
  what goes back), each finger hole on the bamboo's front (the thumb hole behind) and the foot
  along the axis. The room gives each of them its own paths, direct and off the walls, and they
  move as the player moves. The foot rests 50° below the horizontal. It comes up (towards the
  hall) as the playing grows loud, on an accent and in the high register. It sinks over a phrase's
  last note and between phrases. Each phrase turns 4–16° to a side, mostly the other side from
  the last, with a slow sway inside it, and the face turns with it. The body moves in ~0.3 s for
  the lift and ~0.6 s for the turn. What changes is the mix between the microphones and the
  colour the room returns, not the level (`tools/test.py shakuhachi_aim`). `PJ_AIM` scales the
  motion (0: held still); `PJ_SHAKU_AIM=0` makes the instrument one point again, as before.
- **The calibration** also learns each note's loudest dynamics that still holds its register
  (a soft reed or a vessel breaks above it); the players stay below it.
  A flute's trial that sounds two of its states at once is not the note: YIN reads a pitch
  between them, so a trial whose spectral peak lies more than 15 cents from that pitch is
  discarded (`PJ_CAL_MIXC`, 0 off; `PJ_CAL_MIXALL=0` the Boehm flutes only). A reed's note that
  does not sound at the lips' plain damping, or that a wandering player breaks at all four of the
  usual dampings, is tried at x2.0 and x0.65 too (`PJ_CALSILENTDAMP`, `PJ_CALDAMPMORE`, 0 off).
  In a reed's top octave, a note that holds steady and within 10 cents nowhere in the player's
  usual lips (to x2.0) and breath (to x1.45) is tried on firmer lips (to x2.8) at breath x1.7 and
  x2.0, a player's pinched and supported top register (`PJ_CALREEDFIRM=0` off): it gave the
  bassoon its Eb4 (-42 -> -1 c) and F4; no other reed note moved. `PJ_CALRESTSTART=1` (off by
  default) also strikes each learned reed note after 0.01, 0.04 and 0.1 s of silence, as a piece
  does, and narrows its dynamics where it breaks there (the trials otherwise all start at a
  render's first sample). The clarinet's notes of the clarion and over are also slurred into
  from the note above at each trial, as a piece reaches them (`PJ_CAL_TOUCHED=0` off): its
  written C6 had settled on breath x1.15, which spoke from every attack but fell to its twelfth
  below when slurred into from above (11 of 765 -seq slurs); on x1.30, none.
- **The geometry** (`tools/design.py`, `tools/instruments.py` -> `src/designs.cc`): bores, hole
  and reed sizes typical of the real instruments; the hole positions (and, for the recorder and
  shakuhachi, diameters; for the ocarina only the diameters), the bore's length and the volume at
  the top of a cone are fitted by least squares so every fingering's resonance lands on its note,
  as an instrument maker would, with a transfer-matrix model that mirrors the waveguide (the same
  holes, pads, reed and window; `tools/design.py -grid NAME` compares the two: the clarinet
  within ~5 c). Cross fingerings and half-holes are found by search. The keywork is simplified:
  a keyed instrument has a hole per semitone of its first register and vents for the upper ones.
  A finger hole can also be shaded by tenths (a fingering's '1'..'9': that many tenths of it
  open), as a player slides a finger to tune; the shawm's and shehnai's fingerings that the
  reed would not hold were chosen so, by playing them (`tools/instruments.py` `fixed`), and the
  fit can weigh a fingering's second and third resonances too (`harmonic_fit`: the shawm, whose
  reed's compliance at a narrow top had pulled them 170–500 c flat of the octave and twelfth).
  A bore may be one smooth curve sampled finely instead of a few straight segments: the shawm's
  is a cone plus an exponential flare (22 mm length scale) in 100 points, 5 mm apart; a note
  whose played pitch stands apart from its passive resonance can aim off by itself (`offsets`:
  the shawm's D4, 17 c flat, as its second resonance sits sharper of the octave on this bell).

### Brass

| `-inst` | What | Range (written) | Model rate |
|---|---|---|---|
| `horn` | single horn in F (sounds a fifth lower), three valves | C3–C6 (partials 2–16) | 32 kHz |
| `trumpet` | B♭ trumpet (sounds a tone lower), three valves, the 3rd slide kicked out for 1+3, 1+2+3; above C6 a lead player's chart (C#6 1-2, D6 1, D#6 2 on the 10th partial) | F#3–D#6 (partials 2–10) | 48 kHz |
| `muted-trumpet` | the trumpet with a Harmon mute, stem out (GM 60) | F#3–D6 | 48 kHz |
| `trombone` | tenor trombone with F attachment: a moving slide | C2–F5 (at pitch) | 32 kHz |
| `tuba` | CC tuba, four valves | E1–F4 (at pitch) | 20 kHz |

The same air column and room, with these new parts (`research/horns.md` has the physics):

- **On the beat** (`-play`): a solo horn, trumpet, muted trumpet, trombone or tuba starts a note after a rest by
  its speaking time ahead, as the section's seats do (the key to its sound within 10 dB of its level, measured on
  the players: the horn 85-150 ms, the trumpet ~30, the trombone 30-45, the tuba 40-60, softer slower;
  `brassSpeakAhead`, `PJ_BRASS_SOLO_AHEAD`, 0: as written), at most the rest less 30 ms. A slur, or a note tongued
  straight out of the last, keeps its time.
- **The bore** (`src/brass.cc`, designed with `tools/brass.py`, a transfer-matrix model that
  mirrors the waveguide): throat, backbore, conical leadpipe, the cylindrical valve section, a
  long cone and a Bessel flare to a 305 mm bell, 342 cells at 32 kHz (the waveguide now holds
  up to 512). The flare and the cone are fitted for even partials: 2–16 within 10 cents of F1's
  series. The leadpipe and cone meet the cylinder smoothly, because a kink reflects and made every
  other partial 2–3 dB weaker. The cup is a volume in the first cell and the throat's mass is
  in the first interfaces. The waveguide matches `tools/brass.py` within 4 cents, except
  partials 3–6 (up to 13 c), which turn back in the flare.
- **The hand in the bell** (2026-12-03, research/horns.md 4.3): the bell's last 110 mm narrowed by the
  hand, its share of the area growing to 45 % at the mouth (`PJ_HORN_HAND`, 0: bells up as before;
  `PJ_HAND_SHARE`, `PJ_HAND_MM`), and the main slide pushed in 32 mm for it (`PJ_HAND_CUT_MM`), as a
  hornist tunes with the hand in. The resonances above ~450 Hz stand 0.6–1.7 dB higher, and they go on
  to 1 kHz where without the hand they stopped at 611 Hz (Dell et al. 2010); the sound a little darker.
  Partials 2–16 -9..+9 c of F1's series. `tools/brass.py` has it too (`with_hand`).
- **The valves** (`src/horn.*`): each loop is a bore of its own, linked to the two cells at the
  valve's port. Pressing a valve shuts the port while the links open over a ~7 ms stroke, so
  half-valves are real (a slower stroke left a hole in valve slurs). The loops are fitted so partials 4–12 drop by their semitones;
  combinations come out sharp, as on a real horn (1-2-3 by ~55 cents).
- **The lips**: an outward-striking valve (the mouth pressure opens them into the cup) at about
  0.85 of the note, plus a weaker inward-striking second mode 1.3× higher. A one-mass lip alone
  played 50–200 cents sharp of the bore and the upper register did not speak. The lips are heavier
  in the low register. Their Q is 7.5, rising with pitch above 300 Hz: a sharper lip splits each
  slot into two regimes some 50 cents apart, and a slur can leave the note in the sharp one, while
  the top notes need the sharper lip to speak. Bernoulli flow through the opening plus the lips'
  swept flow, solved with the cup each sample.
- **The horn player** (`src/hornplayer.*`): valves and partial from a fingering table, with the
  standard alternates (another partial, other valves; up high, partial 15 instead of a sharp
  valved 16). Breath rises as f^1.45 with the note. "ta" / "da" / breath attacks, each with a push
  of breath that settles over ~80 ms (less when already loud): without it a note took 120–250 ms to
  speak, with it 30–60 ms (A2 ~100 ms). A slur across partials overshoots the lips towards the new
  note by a share of the gap to the next partial (high up the partials lie a semitone apart, so a
  fixed overshoot landed on the neighbour), with a push of air, stronger going up; a valve-only
  slur just moves the valves. A key let go is caught for 40 ms: the next key in that time slurs
  from the old note instead of restarting it, so a keyboard legato need not overlap the keys. The ear trims a held note only
  slowly and slightly (errors over 5 cents, at most 0.8 % of the lips' tension), because a fast or
  wide one pushed notes over the jump in their slot and made them waver.
- **The calibration** for brass scans each note's lips across its slot and keeps the steady
  ranges between jumps. It picks the setting nearest in tune that stays 2 % clear of a jump. It
  checks the note arrived at by a slur from a fourth below and above, and chooses the fingering
  and breath that land in tune both ways. It retunes at each dynamic as far as the note holds,
  and the player's lips go on a straight line from mezzo-forte to the loudest; that leaves the
  trumpet, the trombone and the tuba 5 to 13 cents sharp between v80 and v110. `PJ_BRASS_LIPCURVE=1`
  (a trial) has them follow the retunings tenth by tenth of the dynamics instead. The muted trumpet
  follows them by default (since 2026-12-04, `PJ_LIPCURVE_MUTED`, 0: the line): on the line its
  F#3..F#4 sat 10 to 23 c sharp at v90..v110, on the curve within ±2 c from v30 to v110.
  `-note` prints each held note's pitch and level wobble; `make test` checks them.

The trumpet, trombone and tuba were added on the same machinery, each researched first
(`research/trumpet.md`, `trombone.md`, `tuba.md`, `mutes.md`):

(The valved brass's vibrato is the jaw's: the lips' resonance x e^(±0.036) at the director's usual
depth, about ±18 c, the breath's pulse half with it, `PJ_JAW_VIB`; the trombone's is the arm's, below.)

(For the trumpet, on by default since 2026-12-04, heard and approved, weaknesses.md:
- `PJ_JAW_DOWN` (0.4, both trumpets; 1: as before): the jaw's swing below the note ×0.4, the lips' mean kept. At the usual depth the
  soft D4 and F#4 vibrated in their slots' flat regime, centred about −37 c (the muted trumpet's G3 −59); with it the
  long notes of a soft phrase centre within 2 c. In a soft phrase (`-play`, velocity 42) the trumpet's F#4 still
  swings into that regime without it: −31 c on the mean, its swing +25..−90 c.)

(The trumpet's soft slurs, on by default since 2026-12-04: they used to land in their slot's flat regime, 34-40 c
under the note tongued (G3 → C4, G4 → F#4), and stay there.
- `PJ_SLUR_LAND` (1): the slurs as practised to land where the note sits tongued (the table `trumpet+land`; the other
  brass keep their plain rows). 0: the old table.
- `PJ_BRASS_RESEAT` (0.15, the trumpet's; `PJ_BRASS_RESEAT_OTHERS` 0): a slurred note heard settled 20 c or more flat,
  0.08-0.6 s into it, is lifted once by the lips (their tension's log by 0.15 over 40 ms), then left to the ear. Only
  upwards (`PJ_BRASS_RESEAT_UP` 1; 0: either way, which pushed a soft A3 that sits 14 c sharp into the flat regime) and
  only below dynamics 0.6 (`PJ_BRASS_RESEAT_DYN`: the loud Bb3 sits 19 c flat tongued too and fell back each time).
  0: none.
  Over the 2460 slurs of the grid (every note, dynamics 0.3/0.5/0.75, settled and quick) 74 landed 15 c or more off
  and 14 failed (ending 40-50 c flat); now 3 and 0, one over 30 c (G#5 → G5, whose G5 wavers).)

(The solo trombone's tongued notes start from a quiet bore, on by default since 2026-12-04: after a rest of up to a
second, while the tongue seals, the old note's wave in the bore is faded (4 ms, `PJ_BRASS_QUIET_TROMBONE`; 0: as
before; `PJ_BRASS_QUIET` set by hand: that for every brass). The arm moves in the rest, and the old note's wave, sounding
on in the moving tube, took the new note to another partial first. Over its 852 tongued intervals (`tools/slurs.py
-quick verify-tongued`) 58 → 38 crack; the notes tongued 60 ms after the last ("du") 100 → 39 of 852. Not the tuba's
(58 → 70 of its 531 failed) nor the trumpet's. The fade goes sample by sample (`PJ_BRASS_QUIET_SMOOTH` 1; 0: once a 16-sample
block, as before): in blocks the bore's wave fell 8 % in a step and buzzed under the tongue, the onsets' first 30 ms
14.8 dB over the held note above 4 kHz (5 unfaded, now 1). This holds for every brass whose ff form fades its bore.)

(For the trombone, on by default since 2026-12-04, heard and approved: `PJ_SLIDE_JAW1` (0.6; 0: as before), in 1st position, where the arm cannot
shorten the slide, the vibrato by the jaw at 0.6 of the valved brass's depth, about ±10–17 c; before, the breath's pulse
alone moved those notes ±1–2 c.)

(And for the tuba, on by default too: `PJ_JAW_TUBA` (0.5; 1: as before), its jaw vibrato at half depth, with `PJ_JAW_TUBA_LOW` (1; 0: off) less again below C2. At
the full depth it swings ±30 c and a held G1 goes silent within a second.)

(For the horn, on by default since 2026-12-04, heard and approved: `PJ_JAW_HORN_LOW` (1; 0: as before), its jaw vibrato fading below F#3 to a quarter at F#2,
where at the full depth F2 and F#2 went silent; `PJ_HORN_BREATHFIX` (1: the light "da" the other brass start
soft notes with; 2: the breath start kept, quicker; -1: the breath start as before), for the horn alone: as it is A2 spoke at no key from 30 to 34,
and short soft notes of A2, C3, F3 hardly at all; 1 speaks them all. For every solo brass: `PJ_BRASS_STARTFLOOR` (1; 0: as before), a note's start
kept in its calibrated dynamics as the held note is, so a breath turned down by a volume line cannot start it under its
softest; the horn's last F2 of a quiet phrase never spoke. `-seq` takes `breath X`, added to the dynamics.)

(The pitch wheel on the valved brass is the lips: the trumpets' bend down x e^(−0.12) on partials 2–5,
about 60–85 c, back in tune after (`PJ_ROLLDOWN`, 0.06 before 2026-12-03), e^(±0.06) otherwise (~25–50 c);
the horn's and the tuba's e^(+0.03) up and e^(−0.015) down, ~15 and ~7 c (`PJ_ROLLNARROW`), half that on a
note the calibration holds at one dynamics only: at 0.06, eleven of their low notes died under a full bend
down and stayed silent when the wheel came back. Every key of the four swept down, up and back: one fails,
the horn's F#2, whose ear already holds it 18 c down.)

- **Trumpet**: the Smith-Watkins trumpet that Bilbao & Chick measured (their published bore,
  digitised; its transfer matrices meet their measured resonances 1–7 within 1 %), the main
  tuning slide pulled 45 mm for warm breath, valve loops fitted on it. 1+3 and 1+2+3 are
  27 and 48 cents sharp: the ring finger kicks the 3rd slide out 31 / 57 mm for them, as
  players do. Lips: Adachi & Sato's trumpet mass and width (via Harrison et al.), the
  resonance at ~0.75 of the note; the inward mode's share 1.5× the horn's (with the horn's,
  each slot was sharp but for its bottom edge, where slurs failed).
- **Muted trumpet** (GM 60's usual sound, the "Miles Davis" Harmon, stem out): the mute's cork
  seals the bell 55 mm in, and its neck (36 → 44 mm), chamber (88 × 85 mm) and 17 mm exit are
  the bore's last cells. That gives a parasitic resonance near 160 Hz below the trumpet's own,
  the low notes pulled sharp and the high ones flat (the lips take it up), a chamber formant
  near 2 kHz and 16–25 dB less below 1 kHz.
- **Trombone**: the large-bore tenor trombone Bilbao & Chick measured (peaks 1–16 within ~1 %), with an F
  attachment (966 mm loop). **The slide moves**: its 134 cells (both legs and the crook) stretch
  together. Each cell's mass, volume and losses scale with the extension; the grid stays, and
  the Courant number only falls. Positions 1–7 add 172–1184 mm of tube (travel 86–592 mm),
  fitted so partials 3–8 drop by their semitones; the F side's positions are wider apart.
  The slide takes 30–90 ms between positions; a glide (a soft overlapping key) is a real
  glissando, the partials sliding together. The pitch wheel moves the arm (General MIDI's ±2
  semitones, a file's own range read; never shorter than 1st position, where only the lips bend up;
  `PJ_SLIDE_BEND=0`: the lips' roll as on the other brass), and the vibrato is the arm's, ±18 c at
  the director's usual depth (`PJ_SLIDE_VIB`), but in 1st position, where it stays the breath's. A legato on one partial gets the light "da" of
  the legato tongue while the slide travels. From A♭4 up the bore's partials are 8–35 c sharp,
  so the chart lowers those positions ("+75": mm of tube more), as players shade them.
- **Tuba**: no published tuba bore was found, so the shape (throat, cone to a 19.5 mm valve
  cylinder, two-part cone, Bessel bell to 470 mm; 5.05 m) is fitted to the resonances measured
  on a one brass maker BE994 (Mattéoli et al. 2022), transposed to C. Four non-compensating valves; the
  combinations and some single valves are 40–120 cents sharp on this bore, so the chart pulls
  the last pressed valve's slide for those notes ("+613" mm of tube for E1 on 2-3-4).
  Under D2 the player blows harder, up to x2.2 at E1 (`LipParams::lowHz`, `lowP`): the lowest notes
  speak at a soft key too, E1 to D♯2 within 20 cents.
- **Brassiness**: at ff the outgoing wave steepens towards a shock in the
  narrow bore. The wave leaving the cylinder is time-warped (each sample travels at c + βu,
  overtaken samples merge) and the difference from the linear wave radiates from the bell,
  shaped as measured spectra fall above 2–3 kHz. The trumpet's ff centroid rises from ~1 to
  ~1.7 kHz; pp–mf it adds nothing. The horn has it too since 2026-12-03 (1.7 m of equivalent
  cylinder, by the trumpet's own measure of its bore), read where its cylinder ends after the
  valves; its pressures are low and most of its notes stop at mezzo-forte (below), so it shows
  only on the notes that reach ff (C5 at velocity 127: the centroid ×1.08).
- **Dynamics**: louder, the player presses the lips together (the rest opening shrinks), so
  they still shut each cycle under the higher breath, and the breath spans more (×3 pp to ff
  around mezzo-forte): the trumpet's ff is 10–12 dB over its mf. Softer, every player brings
  the lips together gently ("keep air speed high, reduce aperture size", `PJ_HORNSOFTLIPS`: 2 on
  the horn since 2026-11, on the trombone and the tuba since 2026-12-03, 1 on the trumpet), and
  that is what lets the soft notes speak at all: the trombone's notes that hold down to dynamics
  0.15 went from 16 to 38 of 42, the tuba's from 6 to 28 of 38, the trumpet's down to 0.25 from 5
  to 10 of 31 (`-cal`, "softest dynamics"; with 2 the trumpet held 16 down to 0.15, but its soft
  notes came out brighter than its mezzo-forte). A soft key from rest on those three is the light "da" the calibration plays
  (a breath start on lips together spoke the trombone's G3 44 c flat and the tuba's C2 not at all;
  `PJ_BRASS_BREATHFIX` 0, 1, 2 as before for the horn). So a soft key is played softer by the
  player, and the velocity gain (`src/velgain_data.h`, refitted 2026-12-03 to keep each
  velocity's level) does less: velocity 16 to 127 by the model alone (dry, no gain) moves the
  trumpet's C4 12.0 dB (was 10.7), the trombone's C3 7.7 (2.5), the tuba's G2 6.9 (1.4). The loud
  side is as it was: past mezzo-forte many notes of the horn and the tuba fold into a flat and a
  sharp branch of their slot and stop there (the horn's bell, turned with the dynamics, still
  makes its ff).
- **The solo trumpet's ff** (on by default since 2026-12-04, heard and approved; `PJ_FF=0` off for all four, `PJ_FF_TRUMPET=0` and so on for one). Past mezzo-forte the trumpet's
  lips swing so wide that they meet: they touch each cycle, harder the louder (`PJ_LIPCONTACT_LOUD` 3 on
  the trumpet, its damping `PJ_LIPCONTACT_LOUDZ` 0.7, coming in as the square of the dynamics past 0.5,
  `PJ_LIPCONTACT_LOUDPOW` 2, and gone from `PJ_LIPCONTACT_LOUDHZ` 800 Hz down to 500 Hz, where a high
  note's small swing barely closes). Without it a loud trumpet went onto a flat branch of its slot (C5
  at ff −39 c, G3 −45). With it the key reaches the whole of the dynamics (`PJ_VELDYN` 0.5: velocity 127
  is ff), and the lips follow the calibration's retunings tenth by tenth (as `PJ_BRASS_LIPCURVE`). The
  calibration's walk searches its soft and loud slots on a fine grid (25 steps) and lets the lips reach
  ×1.35 (mezzo-forte's search keeps ×1.18). Measured, dry: from velocity 64 to 127 the trumpet now
  brightens (Bb4's centroid 972 → 1807 Hz, was 972 → 1354), the 4 kHz octave band at ff sits 5–10 dB under
  the loudest band (C4, F4, C5; FluidR3's section sample 4–9, before 13–17), and it rises 10–13 dB against
  the 1 kHz band from velocity 64 to 112 (before 0–4). Loud notes sit within 7 c from G3 up (before −12 to +5 at
  127), and velocity 100 in tune (before +5 to +9: the line from mezzo-forte). Notes that hold down to dynamics 0.25: 16 of 34 (10). The model's own loudness spans
  15 dB from velocity 8 to 127 (8 dB before), with its own velocity row (`trumpet+ff` in
  `src/velgain_data.h`) and its part level trimmed −5.2 dB to stay HEAD's (`PJ_FF_DB`). Not a section's
  seat (a seat learns its own calibration while a form is on).
  **The horn, trombone and tuba** have the same form, on by default too (`PJ_FF_HORN`, `PJ_FF_TROMBONE`, `PJ_FF_TUBA`;
  the muted trumpet has none), their contact 6, the trombone's
  damped 1.4, the tuba's 2 (`src/lipcontact.h`; the trombone's at 0.7 slowed a tongued Bb2 out of an Ab2 at
  velocity 110 to 200 ms, now 118, and its E2 at 127 now 8 dB louder). The calibration may also learn a note without the loud contact where that
  reaches further (`PJ_FF_PERNOTE`, `Calibration::contact`); and where the walk still stops short, again with
  the inward lip mode's share falling past mezzo-forte, e^(−1.5 (dyn − 0.5)) (`FFForm::lip2Dyn`,
  `PJ_LIP2_DYN_TUBA` and so on, `Calibration::lip2`: all four; only there, since on
  every note it dulled the loud notes that held without it). The tuba's middle notes had run onto a flat
  branch past 0.7 (Bb2 −33 c at 0.8 whatever the lips) and froze in level and colour above velocity 64;
  now Bb2 grows 12–14 dB more to velocity 127 (dry, centroid 191 → 286 Hz). Notes capped under ff:
  trombone 15 → 0, tuba 31 → 3 (G1, G#1, F2), horn 31 → 1 (F2), trumpet 0 (its 52 and 53 too); the horn's
  G2..B2 at velocity 127 5–6 dB louder, level with its D3 (Bb2 −15 c → in tune); loud notes
  within ±9 c in a piece. Each with its own velocity row, its own volume line map (`NAME+ff` in
  `src/linemap_data.h`) and its level trimmed to HEAD's: horn −1.1, trombone −5.7, tuba −5.7 dB. A rested
  note under a form starts from a quiet bore (`PJ_BRASS_QUIET` 4 ms: the trombone's Bb2 at velocity 110
  50 ms after an Ab2 settled in 158–170 ms, its level spread 3.5 dB; now 103 ms, 0.1 dB). Measured, dry: the trombone brightens strongly when loud (C4 at velocity 127, centroid
  660 → 1658 Hz); the horn comes out fuller rather than brassier (C5 at 127 625 → 661 Hz, +4 dB); the
  trombone's C2 and E2 are not reached (their lips never shut, weaknesses.md). Where a form has no soft search of its
  own (`FFForm::soft` off), its soft walk may still take a fine grid with the lips' usual reach
  (`FFForm::softSteps`, `PJ_CAL_SOFTSTEPS`, `PJ_CAL_SOFTSTEPS_HORN`; 0: the coarse 9 steps): the horn's
  15 (2026-12-05) lets F2 and F#2 settle ~4 dB softer at pianissimo (F2's range 7.0 → 11.2 dB) and F2 at
  velocity 64 sound at all. Its tongued rows touching F2, F#2, D5, D#5 were re-practised on it
  (`PJ_PRACTICE_KEYS=41,42,74,75 tools/slurs.py tongued horn`: only those keys' rows searched, the
  rest kept): F#2 → F2 over 12 rests dies 11 → 5 times, G2 → F#2 10 → 1. G2..B2 stay limited by the
  bore's valved low partials (weaknesses.md).
- GM 62 "Brass Section" is a section of these players, voiced: see the next section.

### Brass section

`-inst brass-section` (GM 62; `src/brasssect.h`, `src/brasssect.cc`; `research/brass_section.md`)
is a brass section of the physical players above, voiced as an arranger would voice it. Nothing
is sampled or chorused: each seat is its own trumpet, trombone, horn or tuba with its own player.

**The make-ups** (research 4, 11.1). `-play` reads the part once with the rest of the song
(research 4.3: its note lengths, how many keys at once, how wide, how low; the director's
style; which instruments play beside it; swing) and picks the section; `PJ_BRASS_MODE=pop |
bigband | orchestral` forces one. `-v` (or `PJ_BRASS_SHOW=1`) prints the plan and every voicing.

| Section | Seats, top to bottom | Chosen for |
|---|---|---|
| pop / soul / funk | trumpet ×3, trombone ×2 | the default: short notes, a band with drums and electric bass |
| big band | trumpet ×4, trombone ×4 (the 4th a bass trombone) | 4–5-key close chords, or swing with saxes, piano and upright bass |
| orchestral | trumpet ×2, horn ×4, trombone ×3, tuba | a classical style, long notes and wide chords, strings or timpani, no drums |

**The voicing rules** (`BrassVoicer`; `-brassvoice "SPEC"` prints them without sound):

- The keys are the harmony, and the top key is the lead: trumpet 1 plays it whenever it can.
- Written chords (two keys or more) are dealt, never re-harmonised: every key sounded, none
  moved by an octave. Spare players double the lead first, then the bottom, never a third under
  C4; at most about P/K players a key, so a chord's notes are shared out. The trumpets take the
  top keys, the horns the middle, the trombones and tuba the bottom; the tuba only plays the
  bottom key, and only from F3 down. The big band's trombones double a close chord of two to four
  keys an octave down, where that is no mud.
- A lone key is a unison of those at ease on it (pop: trumpets from C4 up, trombones to B♭4;
  orchestral: trumpets from D4, horns C3–D5, trombones to D4, tuba to D3). In a unison line
  (a run of single keys) at G4 and above, the low brass doubles it an octave down: the soul
  line, the fanfare. Not if the part writes its own octaves.
- A sparse part (single keys, a third or sixth) is harmonised only where the song says what the
  chord is (the other channels' notes over the onset, the bass weighted) and the part fits it
  (75 % of its notes chord tones or the tensions an arranger keeps: 9, 11 on minor, 13). Pop:
  only held notes (0.3 s or longer) bloom into three-part close harmony under the lead (on
  seventh chords the 3, 5 and 7, the root left to the bass), the lead doubled an octave down;
  the short notes stay in unison. Big band: 4-way close from a D5 lead up, drop-2 below it
  (a triad as a 6th chord, a major 7th chord as a 6th unless the lead is the 7th; a 9 in the
  lead replaces the root, a 13 the fifth), the trombones on the same an octave down, or on its
  inner parts, or doubling the lead; a passing note between voiced ones moves the whole
  voicing with it (planing). Orchestral parts are never harmonised.
- Practical limits on every voicing it makes: each seat in its range, its comfortable register
  weighed; no close interval under its low interval limit (a minor second under G3, a major
  second or a minor third under F3, a major third under E3, a fourth under B2, a fifth under
  B♭1); no minor second or ninth between any two voices; the least motion from the last
  voicing (a common tone held, a seat moving to the nearest note).

Worked examples (`-brassvoice`):

```
C major triad, written (pop):     keys C4 E4 G4     -> dealt: tp1 G4, tp2 G4, tp3 G4, tb1 E4, tb2 C4
... with the octave on top:       keys C4 E4 G4 C5  -> dealt: tp1 C5, tp2 C5, tp3 G4, tb1 E4, tb2 C4
... orchestral, open:             keys C3 G3 E4 C5  -> tp1 C5, tp2 C5, hn1 C5, hn3 E4, hn2 E4, hn4 E4,
                                                       tb1 G3, tb2 G3, tb3 G3, tuba C3
E5 held over C7 (pop):            3-part close, the lead 8vb: tp1 E5, tp2 E5, tp3 Bb4, tb1 G4, tb2 E4
E5 over C7 (big band):            4-way close, the trombones 8vb: tp1 E5, tp2 C5, tp3 Bb4, tp4 G4,
                                                       tb1 E4, tb2 C4, tb3 Bb3, tb4 G3
Bb4 over C7 (big band, lower):    drop-2, the lead 8vb: tp1-3 Bb4, tp4 E4, tb1 C4, tb2 Bb3, tb3 G3
ii-V-I under F5 F5 E5 (big band): Dm7 F5 D5 C5 A4 / F4 D4 C4 A3; G7 F5 D5 B4 G4 (tb G4 F4);
                                  Cmaj7 E5 C5 A4 G4 (tb G4 E4): each seat moves 1-2 semitones
Unison fanfare (pop):             G4 -> tp1-3 G4, tb1-2 G3;  C5 -> tp1-3 C5, tb1-2 C4
... orchestral:                   C5 -> tp1-2, hn1, hn3 C5; hn2, hn4, tb1-3 C4
```

**The playing** (research 6–8):

- Onsets: the lead on the key; on a stab the others 4 ± 6 ms after it, each seat's habit (±3 ms)
  and its section's moment (±4 ms) on top; a soft long entry 10 ± 15 ms. Played from a file the
  keys come 90 ms early (`PJ_BRASS_LEAD`) and each player starts its instrument's speaking time
  before the beat (the trumpet's ~30 ms, a trombone's 30–55, the horn's up to 85), so the section
  lands together: six C5 stabs land within 14 ms, sd 5 ms, the lead never behind. Releases: a
  stab's within ~5 ms, a long note's over ~25 ms.
- Pitch: each seat spread over ±4 c (`PJ_BRASS_CENTS`; the lips aim there, so the players beat
  as a section does: each harmonic's amplitude moves 5–6 dB at 0.5–2 Hz, as in the GM section
  sample, against 0.3–0.8 dB for one trumpet); a section player lips a forte note up to 2 % of
  its lips' tension (`PJ_BRASS_EAR`; a soloist 0.8 %). Held chords move towards just intervals
  by the pajupilli intonation at half strength (`PJ_BRASS_JI` 0.5: brass players lean to equal
  temperament). Each seat's lips follow its own calibration's retunings tenth by tenth of the dynamics,
  as a soloist's under a form (`PJ_LIPCURVE_SECTION` 1, since 2026-12-05; 0: the straight line from
  mezzo-forte): the seats' own spread in an F4 unison sd 5.6 → 2.7 c, so a held chord beats as the
  ±4 c intend rather than out of tune; the section's level −4.8 → −3.6 dB (`src/levels_data.h`). Heard:
  "brass section got a lot better".
- Each player and instrument its own (`HornPlayer::vary`, `Horn::vary`): the attack's push
  (±15 %) and its decay (±20 %); the cup's volume (±5 %), the lips' Q (±10 %), the brassiness
  (±12 %).
- Vibrato: none under 0.6 s; then the lead a little (half the director's depth, `PJ_BRASS_VIB`
  without one), the other trumpets less and later; horns, trombones and tuba none; none in a
  unison.
- Balance: the lead 1.5 dB on top (`PJ_BRASS_LEAD_DB`); every seat's velocity its own (±4); the
  harmony's added notes softer. In `-play` each seat takes the section's key row (`src/gmkeys_data.h`) at the
  note it plays (`PJ_BRASS_KEYROWS`, 0: none, as before 2026-12-03, when it was never asked): the row
  spans 26.6 dB, a low key's unison far under a high one's, so it is wide (−24.6 to +2 dB) and the
  section's level trim 16.2 dB higher in all (−2.2 → 14.0, `src/gmlevels_data.h`). A unison key is about 2 dB over one
  trumpet in `-play` (`PJ_BRASS_GAIN`), four keys C4 E4 G4 C5 4.1 dB over a lone C4 since the rows (8.6 before;
  FluidR3's section: +7 to +9; the lone low key stands nearer the chord now, as approved by ear). Velocity is
  brightness: a section player's breath spans 1.6× a soloist's over velocity (`PJ_BRASS_VELDYN`),
  so the 4 kHz octave rises 17 dB against the 1 kHz one from velocity 64 to 112.
- Falls and doits only from the file's pitch bend (General MIDI's ±2 semitones,
  `PJ_BRASS_BEND_RANGE`): each player follows a moment later (3–20 ms) at its own speed, gliding
  down its valves or slide a semitone at a time with the lips bending the rest; the players'
  half-way times lie ~50 ms apart, a smear, not one bend for all. No fall is invented.
  Down a step, the lips lead into the lower note (`PJ_BRASS_FALL=0`: raised at once, as before). Inside a
  phrase, played live or without the director, a fall goes as the wheel does. On a phrase's last note a fall of 1.5
  semitones or more goes on to a fifth down (`PJ_BRASS_FALL_TO`, 7 semitones; 0: as far as the wheel): one glide,
  every player by the same interval, on their way from where the wheel leaves the note until the key's release (at most
  0.6 s; the file read ahead), and softer as they go (`PJ_BRASS_FALL_FADE`, 3 dB, and the half-open valves);
  a smaller one, or with `PJ_BRASS_FALL_TO=0`, starts slower and then goes faster (`PJ_BRASS_FALL_EASE`, 0.1 s; 0: never).
  A doit, the wheel up on a phrase's last note, goes as far up as the director says: mostly a fifth to an octave, sometimes a
  semitone or two, rarely a third or a fourth; further in louder notes and at the piece's end; every player the same, the
  saxophones too (`PJ_DOIT_TO`: always so many semitones; 0: as far as the wheel). It is slow at first and then ever faster, until the key's release, where the tongue stops it. The lips catch on the
  partials as they go, and may end on the one just under.
- A big band's trumpets rip up into a high, loud, long chord after a rest, from a fifth below in 0.15 s, at the top on the
  beat: in `-play`, at about a third of such chords (`PJ_BRASS_RIP`, 0.3; 0: never; 1: at every one), and not twice within 8 s.
- Under a solo (another part's own line, one note at a time, not struck together with the brass or a saxophone section, and
  not a riff that repeats itself) a big
  band's brass plays backgrounds: blown softly, up to 7 dB lower (`PJ_BRASS_UNDER_DB`), no rip and no shake. It shouts between
  the solo's phrases and where the tune is its own (`PJ_BRASS_UNDER_SOLO=0`: as written everywhere).
- A rip: on a brass with valves a glide up of a fourth or more (a soft key under a held one, played live) steps from
  partial to partial in 0.15-0.26 s (`PJ_HORN_RIP`, 0: a plain glide). A file writes one as quick slurred notes.
- A short note (under 0.3 s) with a rest after it ends with the tongue, a stab; the others with the breath.
- In a big band the lead trumpet shakes a long, high, loud note (1.2 s, F5, velocity 90 or more): the lips tip up
  into the next partial, a minor third to a fourth, and back, at the vibrato's rate (`PJ_BRASS_SHAKE`, 0.35; 0: never).
  It is a small solo over the others: blown harder, so brighter, and `PJ_BRASS_SHAKE_DB` louder (5).
- A CC 11 ride inside a held note (an fp<, a swell) moves the players' breath as well as the
  fader: the brass darkens and brightens with it.
- Seating (in the room): pop, the trumpets left of centre and the trombones right; big band, two
  rows across, the leads in the middle; orchestral, horns left, trumpets centre, trombones and tuba
  right.

Cost (one thread): the pop section 0.66 µs a sample (3.2 % of a core), the orchestral one
1.2 µs (5.9 %). `make test` checks the voicer (no crossing, ranges, the lead on top, every key,
no mud, the motion over a ii-V-I), the dealing, the beating, the tuning, the stabs, the
brightness, the balance, the falls, fuzz and real time.

### Double bass (plucked)

`-inst double-bass` is a jazz double bass plucked by hand (GM 33), E1 to G4
(`research/double_bass.md`):

- **Strings:** four gut strings, each 64 modes in two directions, on one bridge: the strings not
  played ring along. A hard pluck stretches the string and lets it touch the fingerboard.
- **Fingers:** two calloused fingers take turns; a very hard key takes both.
- **Left hand:** it stops the string when the key goes up. A soft key under a held one is a slide
  or a hammer-on on the same string.
- **Bridge:** a mass on its legs, swaying on its waist.
- **Body:** top and back plates as 16 x 8 grids of masses in a bass's outline, with the bass bar,
  the sound post, the f-holes and a column of air cells. `tools/bassbody.py` designs it, with the
  air resonance at 66 Hz and the main wood resonance 1.69478 times higher.
- **Knobs:** dynamics scales the pull, brightness moves the plucking point, vibrato rocks the
  stopping finger.
- **Velocity and keys** (2026-12-05, `PJ_BASS_KEYFORCE`): the velocity, through the bass's velocity row alone,
  chooses the stroke as a bassist does: the thumb (to 45), the flat finger (to 72), the stacked pull, leaning
  outward from 100, and how far it pulls. The key's level row (`src/gmkeys_data.h`, E1 +7.1 .. F3 -7.1 dB) is how
  hard that same stroke pulls on that key (the level follows the pull as 20 log10 of it): E1 pulled harder, F3
  lighter, the same finger at the same velocity everywhere. What 12 mm (`PJ_BASS_KEYFORCE_MM`) cannot reach on the
  lowest keys is given up evenly over the dynamics. `PJ_BASS_KEYFORCE=0`: as before, the key's dB moved the
  velocity, so a file's 96 at F3 was played with the flat finger and its 80 with the thumb, while a file's 72 at E1
  was the stacked pull. `PJ_BASS_LOG=1` prints each pluck: the key, the velocity as it arrives, the finger, the
  pull (mm), its angle and the key's dB.

**Arabic and Middle Eastern music.** In `-play` the director decides, before the piece starts, whether it
is in a maqam, and tunes the whole band to it (a hijaz on A: Bb +20 c, C# -20 c). `-maqam auto|off|NAME`
(hijaz, hijazkar, nikriz, saba, bayati, rast, kurd, nahawand; `NAME:TONIC` with 0 = C .. 11 = B), or
`PJ_DIRECTOR_MAQAM`. The drums follow the iqa' (`PJ_DIRECTOR_IQA=0`: not), lines slide
(`PJ_ZAHFA=0`: not). Printed at the start. `research/maqam.md`.


`-inst cello` (GM 43) is the same construction at a cello's size (`research/cello.md`, its
last section): C2 to A5, harmonics to C7, pure-fifth open strings, its own vibrato, the endpin on
a stage floor. Every key is bowed at once, a short key a short stroke (a staccato), live as from a file, the violin,
the viola, the contrabass and the string sections alike. The pizzicato is asked for: GM 46 (pizzicato strings),
or the **pizzicato switch**, CC 80 (General Purpose 5, an on/off switch: a button or footswitch held, or a value
set, from 64 on), on any of these instruments' channels, live (`-live`), in a file (`-play`) and in `-seq` (`pizz 1`,
`pizz 0`). While it is on, each key is plucked at once with the fingertip, as the pizzicato section plucks (the
double bass with the jazz pull); a key keeps the way it began until it is let go, and a bowed section switched over
sounds at the pizzicato section's level (3 dB under its bowed one). (Until 2026-12-05 a live key let go within
100 ms was plucked, every key and release 100 ms late for it: `PJ_PIZZ_LIVE=1` brings that back, `PJ_PIZZ_MS` its
wait; `PJ_PIZZ_FILE=1` the same for files, as before 2026-12-03.)

**One string for a phrase** (sul G, sul D, sul A, sul C; `src/fingering.h`): in a file (`-play`), a singing phrase of
the violin, viola or cello may be kept on one lower string, its high notes far up that string, for the darker, fuller
colour and one voice; the shifts on it slide, the expressive ones audibly (Romantic 0.13 s), in the old bow, the bow
changing as the finger arrives. The director chooses by the era: never in Baroque music; in Classical music only the
most singing phrases, within the 12th semitone and not on the lowest string; in Romantic music any singing phrase, up
to the 19th semitone of the violin's string (the log says which: `one string: ...`). A score's words choose it
("sul G", "sul D string", "sulla corda di re", "G-Saite", "IV", "III corda", "sul una corda" ... until "ord.", "nat.",
"modo ordinario"), as does **CC 82** on the part's channel in a file: 0 the player's own string again, 1 .. 4 the string
by its number (I the highest), 107 G, 102 D, 109 A, 100 C, 104 E by its open note's name, 99 one string of the
director's choice. The player evens such a note's level by its bow, measured per string and position
(`tools/sullevels.py`). `PJ_SUL=0`: none of it; `PJ_SUL_SLIDE` the slides' length (x, 0: the player's quick shifts);
`PJ_SUL_EVEN` the evening's share (0.7); `PJ_HIGH_PLACE`, `PJ_HIGH_LOSS` the low strings' veil high up (the bow's place
and the string's losses there, 0: as before 2026-12-11).

**Staggered bow changes**: a string section's players change bow at their own places in the bow (two to a stand, the
second half a bow from the first), and none changes within 40 ms of another of its section or 150 ms of its stand
partner, drawing on a little longer instead (`PJ_BOW_STAGGER=0`: each anywhere, as before 2026-12-11;
`PJ_BOW_STAGGER_GAP`, `_STAND`, `_SLACK`). `PJ_BOW_SAVE=1` (off until heard): bow economy, a long note drawn in a few
slow bows (about 3 s each at mezzo-forte) nearer the bridge, half the bow changes.

**The string lost and caught again** (the cello's slip ear, `src/bassinst.cc`; 2026-12-12): a string pressed over the
window's top and slipping under 0.8 a period counts as crushed (`PJ_SLIP_EAR_OVER`, 0.6 before); a string lost
(not caught at the first judgement, four judgements in the lock band, or a whistle at full lean or one leaning made
worse) is set going again as the start's catch does it, the lean let go (`PJ_SLIP_EAR_RECATCH` 0.8, 0: off;
`_RECATCH_AFTER` 4); just after a bow change an early listen catches it again and keeps the lean
(`PJ_SLIP_EAR_RECATCH_TURN` 0.1 s, 0: off). A long E5 at velocity 120 whistled and then stayed crushed to its end
(harmonic share 0.68, now 0.99); G2 at velocity 80 whistled for its first second (0.24, now 1.00); over 1029 long
cello notes the lost windows halved (168 to 85) and the longest loss is 3 windows of 0.3 s, was 11.

**The double bass's low notes at ff** (2026-12-13): its bow travels at most 9.5 mm along the string in one of the
string's periods (`PJ_BASS_BOW_TRAVEL`, mm; 0: as before). F1 and G1, evened by the bow up to 0.55 and 0.63 m/s, past
the bass's own ff, lost Helmholtz motion at most bow changes, 0.3 s each; they are now 3 dB softer at ff, as weak as
the instrument makes them, and caught at their bow changes (6 s notes E1-E2 at velocity 120: windows lost 88 to 50
of 988).

**No catch on high notes** (2026-12-13): the start's catch (`PJ_BOW_CATCH`) is whole up to 3 x the lowest open
string and gone from 6 x (`PJ_BOW_CATCH_HIGH` 6, 0: as before): on the cello full to G3, none from G4. A high note's
short string speaks as the motion running does; the added weight locked it between once and twice a period. The
cello's D5 at velocity 100 in a rising line of 1.2 s notes slipped 1.23 times a period for its first 0.45 s (723 Hz,
harmonic share 0.62 over the note, now 0.95); over 56 such notes A3-E6 the lost windows went from 11 notes to none.

**The release** (2026-12-13): as the bow leaves a stopped note, the violin family's left hand keeps the pitch. Bowed,
the string sounds at the bow's pitch, above its own the more the hair grips and the louder; let go, it rings at its
own, and the low notes fell flat: the cello's E2 by 5, 9 and 15 c at velocity 40, 80 and 120, C#2-B2 6.7 c on
average (now 3.0), C3-B3 4.9 (2.7); the violin's and the viola's lowest octave 8.6 and 12.7 c (1.8 and
5.6); from E4 up a few cents either way, as before. Four knobs, all on: `PJ_RELEASE_HAND` (the hand's vibrato rings on
after the bow, as `PJ_STRING_VIB_AFTER` meant: it had stood still wherever the vibrato was when the key was let go, up
to 30 c off), `PJ_RELEASE_ROLL` (the finger rolls by ear as the ring falls: the bowed note's period and the string's
ringing partials against where the finger stands; ahead of the ear by what the key did last time; a cent or two not
chased; the double bass only with `PJ_STRING_EAR_BASS`), `PJ_RELEASE_VIBBIAS` (the vibrato after the bow widened on the
side the ring falls from, its mean moved by up to its width / pi) and `PJ_RELEASE_LHEASE` (the finger's press eases as
the bow lightens and leaves, up to `PJ_RELEASE_LHEASE_MAX` 0.5 of its flesh's loss: the ring's high partials die 10-25 %
slower). Open strings and harmonics are left alone. `tools/releasedrift.py` measures the fall per key and velocity.

**The release, wobble and intonation** (2026-12-13, on "sometimes there were intonation inaccuracies and wobbling"):
the player's ear under the bow (`PJ_BOW_PITCH_EAR`) misheard two ways. Its aim, the hand's pitch over the 0.25 s it
listens, was a plain mean while it hears a line through the string's periods, which weighs the window's middle most:
under a wide vibrato (the cello's E5, +-40 c) the two differed by up to 14 c and the finger was rolled 12 c flat at
the note's end, the ring keeping it; now weighed alike (`PJ_BOW_PITCH_EAR_MATCH`, 1; 0: as before), the E5's readings
within 2 c. And it trusted only 30 c: the cello's D2 at velocity 115 sounded 33-36 c sharp through the note and was
never heard; it now trusts `PJ_BOW_PITCH_EAR_REACH` (50 c; 0: 30, as before), the finger rolled at most 5 c less, a
step past 30 c no larger than 30 c allowed (a loud note's first window reads its attack): that D2 now +1..+8 c. After
the bow: with the roll on, the vibrato's widened half takes only what the roll cannot (`PJ_RELEASE_BIASREST`, 1; 0:
the old split, where the widening moved nothing and only made the low notes' ring vibrato lopsided, its upper half
twice the lower). `PJ_RELEASE_GUESS` (1) scales the roll's guess ahead of the ear on a key not let go yet in the
piece: 0.5 measured 0.7 c worse on the low octave for 1.5 c better on the D5 at v120, so it stays 1. `PJ_RELEASE_VIBNARROW` (0: off) narrows the vibrato after the bow with the ring's amplitude (to that
power): measured no better, left off. What remains is the body's: near A4 the cello's body mode at 442.6 Hz (Q ~68)
and near 169 Hz (Q ~29) ring on at their own pitch as the string dies or its finger damps it (A4's ring reads ~+9 c
radiated with the string itself at +1..+3 c; an F2's second partial -50..-80 c once the string is damped), and a ring
of ~0.15 s (the finger lifting) is shorter than one vibrato period, so where the vibrato is at the lift still moves
the short ring's centre by up to +-15 c on the high notes.

**Loud low notes and the stretch** (2026-12-14, on "loud low bowed notes sound sharp"): a string swinging wide is
stretched, its tension rises and every mode turns faster (`PJ_BASS_TMOD`); measured with the player's ear held
(`tools/bowsharp.py`), that stretch was most of the sharpness of loud low notes: the cello's D2 at velocity 120 bowed
+37 c over its key, +33 c of it the stretch (+3..+6 c the hair's grip), the viola's D3 +41 c, the violin's A3 +29 c.
The stretch had been worked out as if the swinging part were clamped at the finger and the bridge. Now
(`PJ_TMOD_SPREAD`, 1; 0: as before) it spreads over the whole string from the bridge to its peg: the stopped-off part
and the pegbox's `PJ_TMOD_PEG` (0.13 of the string's length) take their share, the graphited nut and the finger's pad
letting the string slide once the tension's ripple passes their friction; the bridge's notch holds it, so the
afterlength does not. And the bridge's top, which already gave along the strings to their pull, now lowers the
string's tension as it gives (`PJ_TMOD_BRIDGE`, 1; 0: as before). Together a fifth to a quarter less: v120 on the two
lowest strings (bowed pitch over the key, ear held; the stretch's own share in brackets) the cello's mean +15.9 ->
+12.9 c (14.3 -> 11.3), the viola's +21.9 -> +17.2 (19.0 -> 14.3), the violin's +12.9 -> +10.2 (9.4 -> 6.7); single
keys cello D2 +36.7 -> +30.6, C3 +10.9 -> +5.3, viola D3 +41.4 -> +34.3, violin A3 +29.4 -> +22.8; v80 a cent less,
v40 and the upper strings as before, the double bass (its bow's travel already capped) within a cent. What remains is the swing
itself: at v120 the player's bow (0.8 m/s, beta 0.06-0.09) swings the cello's C string ~10.7 mm at its middle, the
viola's ~5.7 mm, the violin's G ~3.4 mm, about 1.5-1.7 x what a real fortissimo's bow speed and place give
(Helmholtz's v / (8 beta f) at v / beta ~ 4 m/s); the stretch goes with its square. That is the bowing's, not the
string's, and was left as heard; the player's ear (`PJ_BOW_PITCH_EAR`) takes the stopped notes back from 0.3 s on.

**The cello's vibrato up the neck** (2026-12-14): the hand's vibrato was the same rock of the finger everywhere, so
its width in cents grew as the stopped string shortened, open / stopped length, to 3.5 x: E5 on the A string +-42 c,
D5 +-26..37 c. Cellists rock less far as the hand goes up (Hu, Kim, Kim, Mackay and Heller 2025, 94 excerpts: the
half-depth +-10 c at a third of the string stopped off, +-17.5 c at half, ~+-27 c at E5's two thirds; MacLeod 2008:
wider in the higher registers, not in proportion). Now that ratio ^ `PJ_CELLO_VIB_POS_EXP` (0.6; `PJ_CELLO_VIB_POS` 0:
as before): E5 ~+-27 c, D5 ~+-25 c from the same +-14 c in the first positions; the vibrato after the bow likewise.
The violin's and the viola's are left as they were.

**Where the ring is heard** (2026-12-14, after wobble's finding that the ring after the bow, ~0.15-0.3 s before the
finger damps it, is shorter than a turn or two of the vibrato, so where the swing stood at the lift moved the short
ring's heard centre). A short vibrato tone is heard at its loudness-weighted mean over time, its ending pulling it
(d'Alessandro and Castellengo 1994), and string players fit the vibrato to the note's time: its rate rises ~15 % into
a note's end, its cycles locked to the note's changes (Prame 1994; Desain, Honing, Aarts and Timmers 1999, the cellist
and the violinist alike). Two things a player does, on the violin, the viola and the cello (the double bass only with
its ear, `PJ_STRING_EAR_BASS`, as its roll): the hand swings on through the ring at its width while its middle eases
(~40 ms, `PJ_RELEASE_CENTRE_LAG`, no step) to where the whole ring, as loud as it is heard, sits on the note
(`PJ_RELEASE_CENTRE`, 1; 0: as before; at most 0.6 of the swing's width, a few cents); and a note whose length it
knows (-play) is let go at the place of the turn where its ring falls evenly about the note: the turn timed over the
note's last ~4 turns, at most 15 % quicker or 8 % slower, its own lifts' lateness learned (`PJ_RELEASE_VIBTIME`, 1; 0:
as before). Measured (`tools/ringcentre.py -model`: 16 lifts a register at lengths that move the lift round the turn;
the hand's pitch under the ring, loudness-weighted, against the note): the spread over the lifts 0.75-3.3 c (worst
9.5 c, the violin's high notes) -> 0.06-0.73 c (worst 2.5 c); the radiated ring against the bowed note (dry, sympathy
off) 7.0 -> 6.1 c over all lifts, the violin's high notes 11.5 -> 7.6 c; the rest is the bowed string's own draw, the
roll and the body. A double stop's second listen (`PJ_DS_PURE_STEADY`, 1; 0: as before) now counts each string's
periods as periods, a release one tuned period on from the last counted (an extra slip within half a period is not
one, a missed release counts two): the violin's open D under F#4 left the hair 89-95 times in 0.3 s for its 88
periods, read 2-8 % sharp and was never trusted, or, in a draw with fewer extra slips, misread by 10 c and moved the
finger the wrong way; now read within 2 c, the pair at v72-v88 within 0.1-1.5 c of pure (was 1.4-2.4). A solo violin's,
viola's or cello's double stops tune by whole-number ratios, not by equal temperament (`PJ_DS_INTONE`, 1; 0: as
before): thirds, fourths, fifths, sixths and octaves in full between the two strings, the pair moved as one to the
orchestra, or, alone, to the open strings (research/double_stops.md, section 7).

`-inst orchestra-hit` (GM 56) scores
each key for the orchestra's sections (`src/orchhit.cc`) and holds as long as the key: woodwinds, brass,
the string section of GM 49 (24 players in divisi), timpani, the gran cassa (`-inst concert-bass-drum`, a 34"
drum struck by hand), piano and harp, each section a little ahead by its own speaking time, a held hit a
sforzando (`PJ_HIT_BODY`, 0.75 of the key's velocity; `PJ_HIT_OLD=1`: the hit before 2026-12-04). A held
hit that stands by itself is decorated: `PJ_HIT_TURN` (0.15 s; 0: not) after it has landed, one player on top
slurs a turn, 0.11 s a note (`PJ_HIT_TURN_STEP`): the piccolo from A#3 up, below that the flute, the oboe, the
clarinet, and under A#1 a horn. A flute doubles the piccolo an octave under (`PJ_HIT_TURN_FLUTE=0`: not).
In a file, keys that make a chord are one orchestra's, not a tutti each (`PJ_HIT_CHORDS=0`: a tutti each, as
before; `src/hitvoicing.cc`, `src/hitchord.cc`): the chord is named from its keys (its root, an inversion's bass, up
to the 13th) and dealt to the players so that it is least rough to the ear, by their own spectra. From one chord to
the next each player holds, slurs or strikes again (a new root is struck, and in the winds a new third, seventh or
added note), in whole-number ratios over the root, the added notes softer; the timpani on the bass, the gran cassa,
the piano and the harp at every change. A chord of `PJ_HIT_SOLO` s (0.8; 0: never) or more has a quick solo over it,
the piccolo and a flute an octave under (`PJ_HIT_SOLO_STEP`, 0.056 s a note), the flute alone where the top key is
under A#3. `PJ_HIT_LOG=1` says who plays what. Keys that make no known chord, and keys played live, are a tutti
each. With
`-play`, the director (`Director.md`, `-director on|off|auto`) gives a quantized file one
reading for all parts.

`-inst viola` (GM 42) is the cello's construction with a viola's own parts (`research/viola.md`,
its last two sections): C3 to E6, harmonics to E7, on 37 cm strings (the C short and heavy,
nearly a cello string), a violin-type bridge (39 mm, one hill near 2 kHz), and a 41 cm body in
the violin family's outline (`tools/bassbody.py -viola`). Its two main resonances lie between its
open strings, not on them: the air at 226 Hz (2–4 semitones above the open G), the main wood
resonance at 365 Hz (F♯4), each about a semitone wide (Q 19 and 24). The lowest fifth has no body
under it, the viola's veiled colour. The back is twice as stiff as the top, so the main resonance
rocks the bridge as the bow drives it (with the back as soft as the top the notes D♯4–F♯4 lost
their fundamental to a mode at 685 Hz). Held under the chin: no floor. The body steps twice a
sample (a small body's grid rings to 16 kHz); about 19 % of a core (30 % on the grid). The strings and the bow take two steps a sample, the bow reaches higher overtones the harder it presses, the f-holes open from three cells of the air, and a bank of resonances stands for the body above the grid's reach (`Viola.md`, `src/bodybank.h`). A pizzicato, there and on the
cello, is the nail's: velocity sets only how far it pulls the string (`PJ_PIZZ_FLESH`: below this
velocity the fingertip's flesh instead).

`-inst violin` (GM 41) is the viola's construction at a violin's size: G3 to C7, harmonics to A7,
on 32.8 cm strings (gut-core G, D, A and a steel E, in pure fifths from A 440), a violin bridge
(33 mm, its hill near 2.8 kHz) and a 35.6 cm body. The body is fitted to the sound of 17 recorded
violins (`tools/bassbody.py -violin`). Each band's level is the median across them, read from the
harmonics of their notes. The simulation comes within 5 dB of it from 196 Hz to 1.4 kHz: A0 at
280 Hz (Q 29), then 370 and 534 Hz, f-holes 11 cm². The body's grid steps four times a sample;
about 6 % of a core as modes (34 % on the grid). Its notes start in tens of milliseconds, and its stopped notes are tuned to
ring with the open strings by octaves, fifths and fourths, as on the viola (`PJ_RING_TUNE`; the just thirds and sixths, 14 c off the scale, left out: `PJ_RING_FIVE` 1 as before). It has the viola's fixes at its own
size (`Violin.md`): the strings and the bow take two steps a sample, the bow reaches higher
overtones the harder it presses, a bank of resonances from 1.1 to 10 kHz stands for the body above
the grid's reach, the f-holes open from three cells of the air, and the sound post stands 14.5 mm
behind the treble foot. `PJ_VIOLIN_OLD=1` plays it as it was before them, for comparison.

**The body as modes** (`src/bodymodes.h`). The grid (plates, air cells, slugs, plugs, the post,
the losses, each instrument's own build) is linear and fixed once the instrument is made, so it
runs as its modes. At start-up its equations become matrices; the undamped modes come from a
symmetric eigenproblem; the losses, which are not proportional (the plates, the air slugs and the
plugs each lose at their own rate, the wood's and the air's friction act on their own stiffness),
couple modes near each other, and 2 x 2 similarity transforms remove those couplings (the
weaker ones to first order); the grid's substeps become one complex pole a sample per mode, and
the sides' and directions' low-passes partial fractions of them. The modes that add nothing above
-70 dB to any output, from either foot, are dropped: about 190 to 215 remain, run 16 at a time.
Each output, from each foot, is the grid's within -58 dB (each design, a section's seats too), the
resonances at the feet at the same frequencies and Q; a bowed or plucked note differs from the
grid's by -66 to -84 dB, a section's chords by -69 dB, and the bow starts the same. A body costs
about 0.14 us a sample instead of 1.8 (bass, cello), 6 (viola) or 8 us (violin). Finding the
modes takes 25 to 50 ms a body, once for each build (a section's seats share them across its
channels). `PJ_BODY_GRID=1` runs the grid itself (the definition; A/B); `PJ_BODY_TOL` (3e-3) is
the coupling left to first order, `PJ_BODY_PRUNE` (1e-7) a dropped mode's largest share.

**Where each resonance sends its sound** (bass, cello, viola; `src/bassbody.h`, `Room::setAxes`).
A body resonance that moves the whole top out and in, or pumps the air out of both f-holes
together, is heard alike all round. One that moves the two halves of the top against each other,
or draws the air in at one f-hole while it leaves the other, displaces no air on balance: it is
heard to the sides with opposite signs and not straight ahead. So the air inside is in two halves
side by side, each with its own f-hole and free to cross to the other (`PJ_AIR_SIDES=0`: one
column and one plug for both, as before), and besides the whole displaced volume the body gives
its three moments: across it, along it, and top against back. In a room every path to the
listener, direct or off a wall, leaves the instrument in its own direction and takes its own mix
of the four; the reverberant field takes their power. Each overtone of a note excites the
resonances differently, so each goes out in its own directions and reaches the two ears by a
different balance (Jyrki: string instruments mix up their overtone structure for the space they
radiate to, so nothing is heard as a comb filter between the ears). `PJ_DIPOLE` scales the
directional parts (0: none). Limits: the moments stand for the lobes only up to where the body is
as large as the wavelength; and the close parts of the sound (the top by the bridge, the f-hole,
the pickup), a large share on the viola, still go out alike all round.

`-inst strings` and `-inst slow-strings` (GM 49 and 50, String Ensemble 1 and 2;
`src/stringsect.cc`) are a string orchestra of 24 of these instruments: 12 violins, 6 violas,
3 cellos, 3 double basses, seated across the stage, violins left, basses right. A key is its
sounding note (E1 to G7; beyond, octaves in, `PJ_STRINGS_FOLD` 0: the edge note). Each section plays the held keys in its register and divides between
them as a section does; when the keys change, as few players move as will do, and a player
moving slurs in its bow. Nothing is chorused: the section's sound is 24 players, no two alike
(fixed for each seat: its stops a few cents off, its own vibrato rate, depth and delay, its own bow
speed and pressure and place in the bow, and its own instrument, built a little differently, as
recorded violins differ), each starting at its own moment (about 20 ms give or take 15 after the
key, the back desks a little later). Ensemble 1 starts together within 40 ms, firmly,
the bow nearer the bridge; ensemble 2 ("slow strings") comes in player by player over 300 ms
with soft strokes, the bow towards the fingerboard, and leaves over 350 ms. All 24 are computed
all the time in a room: about real time on a 16-core machine (`PJ_THREADS`).

`-inst pizzicato-strings` (GM 46) is the same orchestra plucking (since 2026-12-03; before, it
bowed). Every seat plucks each key at once, the double basses too, none held back: the violins,
violas and cellos with the fleshy pad of the index's tip (7 to 9 mm along the string) over the
end of the fingerboard, a fixed distance from the bridge; the double basses with the jazz pull
(the index's side backed by the middle). Velocity is how far the string is pulled, General MIDI's
curve as amplitude: 0.44 mm on a violin at velocity 40, 3 mm at 127 (viola 3.3, cello 5.4, double
bass 7.8 mm), never further than the finger can pull a short, stiff stopped string. A stopped note
rings under its finger, the higher the shorter (the fingertip takes a little at every reflection:
`PJ_PIZZ_STOPLOSS`); letting the key go lifts the finger and stops it (`PJ_PIZZ_LIFT`), an open
string rings on. Its key levels are its own, measured on its plucks (`src/gmkeys_data.h`); in
`-play` the keys come 17 ms early, the finger's pull (`PJ_PIZZ_LEAD`). `PJ_PIZZ_OLD=1`: the old,
bowed behaviour, for comparison. `-note`, `-scale` and `-seq` on the string ensembles and the
orchestra hit play the whole section in the room, in stereo (`-seq`: on, off, wait, pedal, pizz: the pizzicato
switch on the bowed sections, as CC 80).

**A solo bowed part: one, a few, or a section** (since 2026-12-03; `src/director.cc` `bowedVoices`,
`research/solo_or_section.md`). A file's violin (GM 41), viola, cello, contrabass or fiddle (GM 111)
track is read once before playing, and `-play` says what it will be and why, e.g.
`violin  1: one violin: its chords as double stops, broken as players break them (together 28.6 % of
the onsets, ...)`, followed by the chords' plan (`5 double stops, 1 chords broken two and two, ...`).
It reads the notes together and how often, chords of three or four and how long they are held, what
one hand can stop (adjacent strings, ascending, within the hand's reach in mm, not under the open
strings), voices moving on their own, unisons, the most notes at once, the track's name ("Solo
Violin", "Fiddle": one; "Violins", "Vln I", "Strings", "tutti", "div.": a section) and the setting
(a string band, jazz, a string quartet: soloists; winds, brass, timpani or harp around it: an
orchestra). Three outcomes:

- **one** instrument. Two notes are a double stop: both strings under one bow, one speed and one
  contact place for both (each note keeping its own evenness), the arm's tilt shifting the weight a
  little, the second string landing a few ms late, the hair between them giving under each string's
  friction (`PJ_BOW_HAIR`, 1; `PJ_BOW_HAIR_Q`, 5). Three or four are broken as violinists break them:
  the lower two, then the upper two held (70 ms at ff, 90 mf, 120 p); three loud and short crushed
  together; four soft and long rolled from the bottom. A chord no hand can stop has a note moved by
  an octave or left out, said in the part's compass line at the end. A note against a held one is
  played on its own string under the same bow when the hand stops both. A part with no notes
  together plays exactly as before.
- **a few** players (2-4: as many as its chords need), each its own instrument and habits, side by
  side, dividing the keys as desks divide (`2 violins, dividing the part`), each line at the one
  instrument's level: two lines moving on their own, unisons, chords one hand cannot stop.
- **a section** of the part's own instrument (12 violins, 6 violas, 4 cellos, 3 double basses; the
  fiddle as violins), dividing as the string orchestra's sections do: five or more notes at once,
  held chords of three or four (a pad).

`PJ_SOLO_STRINGS=one|few|section|auto` (auto) forces it for every such part; `PJ_DOUBLE_STOPS=0`
gives every key its own bow as before (also `-inst`, where double stops are on: `-seq 'on 62 90 on 66
90 wait 2'`). `PJ_SOLO_SECTION_GAIN` (1.41): the section's level. The double stop's draws:
`PJ_DS_BALANCE` (0.12), `PJ_DS_WANDER` (0.06), `PJ_DS_LAND` (4 ms), `PJ_DS_HOLD` (0.09 s, a live
four-note chord's lower pair), `PJ_DS_SHARE` (0: each string its own bow, the fingering kept); the
plan's: `PJ_CHORD_LOW_FF`, `PJ_CHORD_LOW`, `PJ_CHORD_LOW_P` (0.07, 0.09, 0.12 s), `PJ_CHORD_ROLL`
(0.05 s). With the director off (`-director off`) a part is one instrument, every key its own bow, as before.

`-inst contrabass` is the same bass under the bow (GM 44), E1 to G4, harmonics to C6:

- **Bow:** the hair grips the string by friction and lets it slip back once a period; the string
  also twists under it. The force follows the bow's speed and place, between the least that holds
  the note and the most the string bears.
- **Strokes:** a key is a stroke, down-bow and up-bow in turn; its velocity is the bow's speed. A
  soft key eases in, a hard one bites. A long note turns the bow when it runs out.
- **Legato:** overlapping keys are one stroke: the left hand moves, or the bow crosses to the next
  string. Releasing the new key with the old one still held goes back to it (a trill). Keys
  pressed together (within 60 ms) are a double stop.
- **Knobs and pads:** brightness is the bow's place (over the fingerboard to the bridge), air its
  pressure, the joystick forward a swell, the mute pad held a tremolo, vibrato the fingertip.
- **By ear:** the stopping finger trembles by a few cents, and the player evens weak and booming
  notes with the bow (`tools/bowlevels.py`).

### Choir (Choir Aahs)

`-inst choir` (GM 53, Choir Aahs; `src/choir.h`, `src/choir.cc`; `research/choir.md`) is a choir
of 24 singers, each a vocal tract as in puhuja (`src/singer.h`, the pad-choir's singer) on a glottis
at its own pitch. They stand in six parts across the stage, sopranos on the left, basses on the
right:

| part | range | at ease | tract | vowel rows |
|---|---|---|---|---|
| bass | G1–E4 (oktavists below D2) | E2–A3 | 17.8 cm | male |
| baritone | A2–A4 | A2–D4 | 17.3 cm | male |
| tenor | C3–C5 | D3–G4 | 16.8 cm | male |
| alto | F3–F5 | G3–C5 | 15.5 cm | female |
| mezzo-soprano | A3–A5 | B3–E5 | 15.0 cm | female |
| soprano | C4–C6 | E4–A5 | 14.5 cm | female |

- **Keys:** a key is its sounding note, G1 to C7. Below D2 only the oktavists reach (two basses in
  four, down to G1); the other basses double them an octave up, softer. Above C6 the sopranos sing
  an octave down.
- **Tuned by the spectra** (the pajupilli intonation, as the organ's; `PJ_CHOIR_JI=0` or `PJ_JI=0`
  turns it off): each sung note's spectrum is its voice's harmonics, falling ~6 dB an octave, with
  the band of the first two resonances (~300–1500 Hz) stronger. Every two notes' partials within
  36 c of each other pull their interval to where they meet, by the weaker one's level over the higher
  harmonic number squared (the ear tunes by the low, resolved partials). A chord struck together
  is placed together, its mean on equal temperament; a note already sounding (150 ms) moves at most
  3 c a change; at most ±25 c (`PJ_CHOIR_JI_LIM`). Each singer follows in ~80 ms. C major: the third
  10.6 c under its root, the fifth +1.8 c (`PJ_CHOIR_TUNEDBG=1` prints each chord's tuning).
- **A key alone** is sung in unison by the parts at ease on it: C3 by the basses and baritones, C4 by
  the baritones, tenors, altos and mezzos, A4 by the altos, mezzos and sopranos.
- **A chord** is spread over the parts by pitch, the basses on its lowest key and the sopranos on its
  highest. A key no part chose is taken by the nearest part, which divides (at most three keys a
  part).
- **A run:** in a fast legato run each slurred note is pulsed by the breath, the pressure dipping 25 % over
  25-60 ms and the pitch moving there in ~22 ms; slower than 0.4 s apart a slur stays a glide
  (`PJ_CHOIR_RUNPULSE`, the depth; 0: none).
- **The top:** the women tune the mouth's first resonance R1 to the note once the note nears it, aimed ~10 % above f0
  to E5, ~5 % at A5 and at f0 by C6, where a soprano's line is loudest (`PJ_CHOIR_R1ABOVE`, 0.1), found at the singer's
  own steady breath (`PJ_CHOIR_R1BREATH`, 1; 0: as before 2026-12-05); above G5 they open a rounded vowel toward [ɑ], as
  no [u] or [ɔ] reaches past ~770 Hz (`PJ_CHOIR_TOPOPEN`, 1; 0: none). The oohs' and the pad's C6 no longer fall 12 dB
  under G5.
- **Moving between chords:** as few singers move as will do, and a moving singer slurs. Near the top
  of a part's range only some of its singers reach, so the part thins out (one soprano sings C6).
- **Each singer is its own**, fixed for its seat: tract length (±4 %), vowel (R1 ±8 %, R2 ±6 %),
  pitch (sd 6 c), vibrato rate (5.3 ± 0.35 Hz), extent (±35 c ± 12; basses 0.7×, sopranos 1.2×) and
  delay (0.3 ± 0.1 s), level (sd 2.5 dB, one in six a strong voice at f) and breath.
- **Each note:** a fresh offset (sd 4 c), a start a little flat gliding in, and an entry ~25 ms after
  the key, give or take 20 (plus the singer's habit and the part's moment). The release is by
  breath, 1.5 times as scattered. In a long note each singer breathes on its own clock, every
  8–15 s.
- **Nothing is chorused.** Measured on a six-part chord: the singers' mean pitches 4–7 c apart within
  a part, 17–32 c of dispersion with the vibratos, and the onsets spread over 80 ms.
- **The vowel** is a dark choral [ɑ], from rows refitted on the singer's own line
  (`src/singer_vowels_data.h`, `tools/choirvowels.cc`): R1/R2 720/1185 Hz for the basses and
  840/1320 Hz for the sopranos.
- **Resonance tuning:** the women open the jaw to keep R1 just above f0 once f0 nears it (sopranos
  from ~A5: R1 905 Hz at A5, 1050 Hz at C6). The men nudge R1 onto 2 f0 when it is near.
- **The lungs** run from ~0.4 kPa (pp) to 3.5 kPa (ff), 1.4× an octave above a part's middle (to
  5 kPa). The glottal pulse closes faster as the voice grows: pp to ff is ~18 dB, and the 3 kHz
  region rises ~6 dB more than the whole.
- **Levels:** each singer's level is evened by its note, so a lone key's choir rises only gently
  from E2 to C6 (`PJ_CHOIR_EVEN`; the physics alone rose 35 dB).
  In a MIDI file each singer also takes its variant's key row (`src/gmkeys_data.h`) at the note it
  sings, as every other voice takes its key's level in a file (since 2026-12-03: before, the choir's
  keys went to its singers past the key gains, and the rows were never heard). Voice Oohs' row
  carries most: up 8.8 dB where the men drop out (C#4) and down 8.6 where the women's top opens (D#5).
- **Room:** it sings in the church unless `-room` says otherwise (in a MIDI file, the file's room).
- **Knobs** (live, or `-seq`'s `knob K X`), the same for every choir:
  - K2 is the vowel, from dark to bright: u, ʊ, ɔ, ɑ (at 0.6), e, i;
  - K3 is the openness: closed and breathy to the left, the jaw open and the tone clear to the
    right.

  Both glide in ~40 ms, and each singer keeps its own vowel on top.
- **Cost:** about 0.8 % of a core per singing singer; 24 singing take ~12–19 % of a core dry, ~25 %
  in the church. Silent singers are not computed. `PJ_CHOIR_N` sets the singers per part (4).
- **Variants:** another choir instrument (Voice Oohs) is a row of `kChoirVariants` (`src/choir.h`).
  It sets the vowel per part, the attack, the softness, which parts sing, a soft "d" onset and a
  hum. The parts, singers, dealing and room are shared.

### The lead singer (GM 86, Lead 6 (voice))

**Words** (`src/lyrics.*`; 2026-12-06). A part whose notes carry lyrics (a MusicXML score's, or a MIDI file's
lyric events, meta 5: "zo-" when the word goes on) is sung in its words instead of scat: each syllable's
consonants before the beat, its vowel on the note (a diphthong turning at 60 % of its last note), its closing
consonants at its end; a note without a syllable under a melisma goes on with the vowel; the stressed
syllable of each word carries the weight, a function word is light, the neutral vowel unweighted. The
language is read from the words (`PJ_SINGER_LANG`: de, en, it, la, fr): German and Italian by puhuja's readers
(2026-12-07: the Wiktionary lexicon and its letter rules, each sound with its articulation: ç and x at the
palate and the velum, ʏ, ɐ and the diphthongs' glides, the affricates, ɲ ʎ, the trilled r; a double consonant
split between its two syllables, prepared on the note before; stress where the reader puts it; the voice set as
the reader sets it: a clear l, German's ü), English by puhuja's own pronunciation, Latin by its spelling, French
by a few of its rules (silent finals, nasal vowels as their nearest vowels). `PJ_LYRICS_LEXICON=0`: German and
Italian by the earlier spelling rules (German's the classical singer's: r rolled, final b d g unvoiced, ich- and
ach-sound as h, the unstressed e neutral; stress on the stem's first syllable). `PJ_LYRICS_TRACE=1` prints each
word as dealt (`'` the stressed syllable, `[ ]` its vowel, `@` a place, `~` a borrowed tongue shape, `*` a trill,
`^` a glide, `%` a nasal vowel). French (2026-12-07) by its reader too: the mute e the reader drops in speech
is sung where the music gives it a note ("bel-le" bɛ-lə, the word's last consonants moved to it; the neutral vowel
rounded half way toward ø, `PJ_LYRICS_FR_E_ROUND` 0.5). A note the director's ornaments made of a written note sings on in its syllable as a melisma
(before 2026-12-07 it said the syllable again). A score's song is sung in the
director's style for its era (Romantic, Classical, Baroque; `PJ_SINGER_STYLE` still chooses).

**A straight start** (2026-12-06: "sometimes singing 2 or 2.5 beats without vibrato, then switching during the
note"): a long note may be sung plain for 2 or 2.5 beats (the felt pulse: a quarter longer than 0.85 s counts in
eighths), its vibrato then blooming in over 0.45 s, usually quickening into its rate. Only where 0.7 s (and three
quarters of a beat) of vibrato follow; 0.3 of such notes, 1.5 times as often at a phrase's end, at least 0.7 where the
planner placed the vibrato late. `PJ_SINGER_STRAIGHT` (0.3; 0 off), `PJ_SINGER_STRAIGHT_LONG` (0.45 of them 2.5
beats), `PJ_SINGER_STRAIGHT_GROW`, `PJ_SINGER_STRAIGHT_QUICKEN` (0.65), `PJ_SINGER_STRAIGHT_LOG=1`. The log line
shows the words, the weighted syllables in capitals and a melisma's notes as `~`.

`voice-lead` (`src/jazzsinger.h`, `src/jazzsinger.cc`) is a jazz singer on puhuja's voice who scats a
file's part in `-play`: each note a syllable, its consonant before the beat and its vowel on the
note's pitch, the syllables chosen by the style (plosives in fast swung lines, liquids in triplets
and rubato, mostly vowels in a ballad). It reads the whole part ahead (a speech synthesizer needs a
sound's length before it begins it), so played live there is no such singer: the choir's few lead
singers sing instead. One voice of nine, basso profondo to coloratura, is chosen by the part's range
(`PJ_SINGER_VOICE`, or `-reinstrument flute=voice-lead:soprano`, `:-12` for a transposition). Its
tuning is by ear against the other parts' notes (`PJ_SINGER_TUNE_LIM` 15 c; `PJ_SINGER_TUNING=tet12`:
equal temperament); its drama, hairpins and vibrato are the director's. It sings in a room up to
twice the band's when the piece is slow (`PJ_SINGER_ROOM` 2). `PJ_SINGER=0`: the choir's few
singers, as before. The check `lead_singer` in `tools/test.py` sings a short line.

The floating parts of a pop or rock record (strings and ensembles, choirs, brass, reeds, pipes, the synth
leads, pads and effects) play in a room up to 2.5 times the band's volume, each part its own: the director
reads how long its notes ring, how many of its onsets land with the drums and how busy it is, and a short,
punchy, arpeggio-like part tied to the rhythm section stays in the band's room, a floating one goes to the
full 2.5, the rest between (`PJ_PADLEAD_ROOM` 2.5; 1: the band's room for all). The bass, drums, keyboards and
guitars stay in the band's room. `-play` prints each part's reading. At the full share:

- Distance: its direct sound 3 dB lower against the room (`PJ_PADLEAD_WETDB` 3) and 3 m further back
  (`PJ_PADLEAD_FARTHER`), its level kept; the pads and strings 7 m from the microphones (`PJ_FLOAT_MICS` 7).
- Decay: made to outlast the part's own release (measured once per instrument, a G4 let go): twice that, at
  most 2.2 s, the room as large, its surfaces harder (`PJ_PADLEAD_OVER` 2; 0: the room's own decay).
- The synth leads (GM 81–87, and a bass and lead, GM 88, playing high: its median key C4 or above): a room
  twice as large again (`PJ_LEAD_ROOM` 2: 5 times the band's), their direct sound 3 dB lower against the room
  than the pads' (`PJ_LEAD_WETDB` 3), their decay at least 2.5 s (`PJ_LEAD_RT` 2.5). The bass and lead's fixed
  reverberant share in the band's room (`PJ_LEADBASS_REVERB`, 60 %) does not hold here: its loudness kept, its
  reverberation the room's own.
- The choirs and voices (GM 53–55, the choir pad 92) and a wind singing a line as a voice does (flute, oboe,
  clarinet, saxophones, trumpet, trombone, horn: one note at a time) are very reverberant: always floating, in
  the 2.5 times room, 9 m from the microphones (`PJ_CHOIR_MICS` 9; past the room's length, on the stage's depth:
  8.9 m), their decay at least 2.5 s (`PJ_CHOIR_RT`); `PJ_CHOIR_WET=0`: read as the other parts.
- Extra wetness, the reflections and reverberation x that in power against the direct sound, the direct as it
  was: `PJ_CHOIR_WETX`, `PJ_LEAD_WETX` (both 1: none; the distance does it).

Heard 2026-12-06 on Money for Nothing with the turning, hairpins and kept choir lines below: "now it sounds good
from the reverberation and phrasing viewpoint".

The floating choirs, strings and pads (not the leads, not a wind's line) sing in hairpins, not note by note
(`PJ_HAIRPIN` 1; 0: the keys as written): every key at the part's median velocity (by the part's share of the
larger room), so only the line moves the level: the volume line, `PJ_HAIRPIN_DEPTH` (1.5) times as deep, or the
file's own rides, its sudden fader steps eased into a swell of `PJ_HAIRPIN_FADER` (0.3) s.

A choir's line sung one key at a time keeps its singers (`PJ_CHOIR_KEEPLINE` 1; 0: each key dealt anew): the parts
that began it sing on while each key is at ease for them all, so a D5 between F5s is not taken by the mezzos as
well (twice the women, 3-6 dB louder); a key beyond their ease, or a chord, chooses anew.

The synth leads (GM 81–87, and a bass and lead playing high), the saxophones, the pan flute, the blown bottle,
the whistle and the ocarina turn into the room as a singer does (`PJ_LEAD_PROJECT` 1; 0: a still point): their
highs beamed (a voice's or a speaker's; a saxophone's bell narrower; an open pipe's broader), into the
reverberant field as into the microphones; and every woman of a choir (the altos, mezzos and sopranos), each
on her own, each phrase facing a new way 4–14° to one side, lifted
towards the room as they grow loud, at the crest and on accents, bowing out of a phrase's end and resting a
little low between phrases, drifting slowly within one; at rest facing the microphones, their level as before.

The lead keeps one voice: of the notes begun together (within 20 ms) the highest. The chord's other notes (a part
written in thirds, a Beatles harmony) go to harmony singers, one a line: the second highest of each chord to the first,
the third to the second, up to `PJ_SINGER_HARMONY` (3; 0: the top line only, as before 2026-12-04). Each sings its line
at the lead's transposition and the written interval under the lead's note as sung, in the voice that holds its line
best, on the lead's syllables and with the lead's play (level, colour) on the notes they begin together, tuned by ear
against the lead's notes and the band; it stands at the lead's microphone `PJ_SINGER_HARMONY_DB` (-3) dB under the lead,
each further line 1.5 dB less, and its vibrato may meet the lead's on a note they hold together. The log names them:
"(channel 1: harmony 1 sung by a mezzo, 85 notes)". Of 341 GM 86 parts in the owner's collection, 119 have chords on
over 30 % of their notes (mostly two- and three-part vocal harmony), which until then lost all but the top line.
The part's pitch wheel is sung (`PJ_SINGER_BEND`, 1; 0: not read, as before 2026-12-04): its value in the file's range
(RPN 0) or General MIDI's two semitones, laid on the lead's and the harmony singers' pitch line, its steps rounded as
the voice rounds every change of pitch. A note's velocity is the singer's effort, the breath's pressure:
`PJ_SINGER_VEL_DB` (20) dB of the voice from velocity 16 to 127, none at 90 (0: velocity not sung, as before
2026-12-05); a soft part comes out softer and darker, about 7 dB from 20 to 100 after the singer's level hold.
The words of a lyric track are not read: the singer scats.

### Voice Oohs

`-inst voice-oohs` (GM 54, Voice Oohs) is the same choir of 24 singers on "ooh", as a variant of
`choir` (`src/choir.cc`):

- **The women lead.** The men sing only keys below C4: a lone key or chord tone from C4 up goes to
  the altos, mezzos and sopranos.
- **The vowel** is a rounded choral [u] for the sopranos and mezzos, moving toward [ʊ] through the
  altos, tenors and baritones to the basses. The rows were refitted on the singer's own line
  (`src/singer_vowels_data.h`, `tools/choirvowels.cc`): R1/R2 ~300/800 Hz for men, ~360/900 for
  women; the old singer's /u/ was a fronted [ʉ] with F2 ~1370. The women's top opens toward [ɔ]
  from D5 to G5, as sopranos do when a rounded [u] cannot keep R1 up with f0.
- **Softer** than the aahs and a little slower: lower pressures, the lungs rising with τ ≈ 75 ms at
  mf, a soft onset (half level at ~75 ms against the aahs' ~65, within 2–3 dB of full in ~0.2 s),
  breathier (×1.3), less vibrato (×0.8). Firmer keys start with a soft "d", as one maker's "dooh" does.
- **Dark:** the band 1.5–5 kHz is ~28 dB under the lows on A4, against ~10 dB for the aahs. Before
  its level trim it is ~6 dB quieter than the aahs.
- **Hum:** `src/hum.h` closes the lips into a hum ("mmm", GM2 Humming). It is a nasal pole (270 Hz)
  and a zero gliding up to 1 kHz on a singer's output, ~15 multiply-adds a sample instead of a
  nasal line (`tools/humtest.cc`). It is off in Voice Oohs: on the new [u] even a little of it
  dulls the voice further.

### Concert grand

`-inst grand-piano` (GM 1), A0 to C8: a physical model of a concert grand, with no samples
(research/piano.md):

- **Strings:** 243 strings on 88 keys (one, two or three per key). Each string is held as its
  bending shapes up to 10 kHz in the bass and 20 kHz in the treble, in two directions of swing,
  with the stiff wire's sharp partials. It is tuned by a concert grand's published stretch table
  (`-tuning "grand-piano;grand-piano-stretch"`, the default: against A4 -22.8 cents at A0, +40.1 at
  C8; made continuous 2026-12-03, `grand-piano-stretch-1123` as copied before, its semitones
  G#3-A3 and B4-C5 97.5 and 97.3 cents); `octaves-by-register` and `partials` tune as a tuner does,
  octave by octave on its own partials.
- **Hammers:** a felt-covered mass thrown at the strings; the felt hardens as it is pressed,
  so a harder key is brighter as well as louder. The felt is soft at its surface (as fitted
  to recordings for gentle blows) and hardens steeply underneath, so a loud note blazes
  rather than swells. Key velocity is the hammer's speed.
  On the felt lies a loose nap: the softest keys never press through it and give a long,
  gentle push, the fundamental with little else (flute-like); between about velocity 20 and
  50 the nap is pressed flat within the blow and the tone opens quickly, then more gradually.
- **Bridge and soundboard:** every string stands on the bridge and exchanges motion with the
  soundboard each sample: a ribbed, tapered spruce plate computed by `tools/pianoboard.py`
  (256 resonances, 96 broad ones above them). The damped strings resting on the bridge load
  the board; a lifted damper takes its key's load away. A string's sideways swing is tuned
  a little apart from its up-and-down swing and holds the bridge less: a note falls quickly,
  then slowly, the two drifting against each other.
- **Dampers and pedal:** releasing a key lets its damper down (the top 17 keys, G#6 to C8, have none).
  The sustain pedal lifts all dampers: every string rings along with what is played.

  **The sympathy restored** (2026-12-04, `PJ_PIANO_SYMBACK`, 1). Since 2026-11-23 the bridge gives
  back to a string only 0.5 of its motion (`PJ_PIANO_BRIDGEIN`), 0.125 at C3 and under
  (`PJ_PIANO_BRIDGEBASS`): the struck notes' long sustain. Strings ringing along got the same
  cut, so the sympathy fell 5-15 dB. Now a string ringing only in sympathy takes the bridge's
  motion in full, as the board takes its own: a reciprocal exchange, as before that date. A
  struck string keeps the cut until its own sound is `PJ_PIANO_SYMBACKDB` (60) dB under its
  loudest. Measured against the blow, the pedalled sympathy is back at the reciprocal exchange's
  level or 0-6 dB over it. The struck notes' sustain and the dampers are unchanged. The grand
  and the bright piano only: the upright, the honky-tonk and the electric grand never had the cut.
  `PJ_PIANO_SYMBACK=0`: as before.

  **Shorter strings ringing less in sympathy** (2026-12-04). Each setting sets how much a
  string not played takes of the bridge's motion. A struck string is coupled in full until its
  sound has fallen 30 dB.

  - `PJ_PIANO_OPENSYM`: the power of the string's length against key `PJ_PIANO_OPENSYMREF`'s
    (39, middle C), for the 17 undamped strings (off; heard, then set aside: a string's length is
    already in its coupling).
  - `PJ_PIANO_SYMLEN`: the same for every string above the reference key (off; heard as "also good").
  - `PJ_PIANO_REARSYM`: the same for the segments behind the bridge (off).
  - `PJ_PIANO_OPENSYMDB`, `PJ_PIANO_SYMDB`: dB lower, for the undamped strings or for every string.
  - `PJ_PIANO_BOARD_ERB` (0.3 since 2026-12-17, by ear of 0 and 0.25-0.5: "30 is good"; 0: as before): each soundboard resonance's width at
    the bridge, the wood's loss factor x f (a constant Q), made 70 % the frequency's and 30 % the ear's
    critical band (ERB, Glasberg & Moore 1990) on a log scale: eta x ((ERB(f)/f) / (ERB(fa)/fa))^0.3, the same at
    fa (`PJ_PIANO_BOARD_ERB_HZ`, 1000), x1.34 at 100 Hz, x1.11 at 300, x0.96 at 4 kHz (0.5: x1.64, x1.20, x0.93).
  - `PJ_PIANO_SYMLOCAL=1` (off, not heard yet): the treble bridge's extra give (`PJ_PIANO_TOPBRIDGE`)
    counts as each key's own. A string only ringing along is coupled as if the extra give were not
    there. That takes 1–4 dB off the sympathy above 1.5 kHz; played notes are unchanged.

  Measured with the pedal down: all the sympathy together is 5–10 dB under the sound; the
  undamped strings' share alone is 18–25 dB under. (Remeasured 2026-12-04 at the bridge, a
  pedalled C3-E3-G3-C4 chord, 1–3 s after the blow: all the other strings together 6 dB under
  the chord's strings, 13 dB with `PJ_PIANO_SYMBACK=0`.) A key
  struck again before its sound is gone meets its own waves: repeated notes differ.
  The dampers land as forces: each head (12-20 g) gives its strings its momentum in an 8 ms
  felt push, and its grip comes on as it touches; a pedal release lands them all, a soft
  thump and "chuff" ~30 dB under a mezzo-forte chord (no click), the lift rail's knock under
  it through the rim. The release's speed follows CC 64 when it moves through values between
  (an on/off pedal: 0.15 m/s, each release its own). `PJ_PIANO_PEDALNOISE` (1; 0: off, the
  old piano byte for byte).
- **The strings stretch:** a loud blow lengthens a bass string by the square of its swing; its
  lengthwise modes (~16 x the fundamental) ring with the sums of its partials and push the
  bridge along the string (Bank's phantom partials): at ff in the bass 0.6-2.8 dB more 2-5 kHz
  at the attack, dying with the partials; nothing at mf (`PJ_PIANO_LONG`, 0.15, the test's figures at 0.7; 0: off).
- **Fitted to recordings:** string stiffness, tuning stretch, string loss, unison spread,
  felt hardness and the bridge's stiffness are fitted to notes found in two solo piano
  recordings (`tools/pianofit.py`, research/piano.md section 11): numbers only, no samples.
- **Sound:** a crossed pair of figure-of-eight microphones over the strings, turned 60° to either side,, one turned to
  the bass side (left), one to the treble side (right), hears each part of the board after
  its own distance and by its angle: each partial sits where the board moves with it. Its place:
  `PJ_PIANO_MICX` (0.5 m from the belly rail along the board), `_MICY` (0.70 m from the spine, the
  pair's middle), `_MICZ` (0.65 m up), `_MICSPACE` (0.17 m apart), `_MICANGLE` (60°), `_MICPATTERN`
  (1 figure-of-eight .. 0.5 cardioid .. 0 all round). `tools/micflat.py` searches them for the
  flattest pickup: what the pair hears of the board, all keys driven over 80 Hz-10 kHz, against what
  the board radiates into the room, its third-octave bands' spread made smallest while the pair stays
  as wide and stands over the board (the model matches the engine's own impulse within 0.5 dB a
  band). The default's spread is 3.6 dB (14 dB peak to peak: the bass 110-180 Hz 6-9 dB under,
  0.6-1.8 kHz 3-6 dB over); two placements reach 0.9 dB (3.4 peak to peak): spaced omnis 0.69 m
  apart, 0.41 m up at x 0.74, y 0.86, or the crossed pair 5 cm apart at 68°, 1.04 m up at x 0.92,
  y 1.10. Not heard yet, so not the default.
- **Knobs:** brightness (K2) and hardness voice the hammers' felt, softer or harder.
- **The top two and a half octaves** (from F#5, fully from C6): the second partial dies away ~35 %
  faster (1.31-1.47x measured at C6-G7), so the tone settles onto the fundamental. Its own loss is
  x1.6 (`PJ_PIANO_TOPH2`), the board's share unchanged. `PJ_PIANO_TOPHI` does the same for the
  partials above it (1: off).
- **The strings' seats** (2026-12-04, research/piano.md 14): a stiff wire is held nearly clamped at its
  agraffe (or capo bar) and on the bridge, and its thickness keeps it straight there; the seats give a
  little to that turning, lossily, so each partial loses EI / L x `PJ_PIANO_SEAT` (1.8e-3 rad / N m, both
  seats) x w x (f / f_c) / (1 + (f / f_c)^2), f_c `PJ_PIANO_SEATHZ` (2500 Hz). Thick wires and high
  partials the most: in the middle (C3-C6) partials 3-12 die ~5-19 % faster in their first 20 dB and
  more in the aftersound, the first two 0-4 %, the wound bass under 4 %. From `PJ_PIANO_SEATCAPO` (MIDI 73)
  up the capo bar's iron, the give x `PJ_PIANO_SEATCAPOX` (0.5: the bridge's seat alone). The upright,
  the honky-tonk (with `PJ_UP_GRANDWORK`) and the bright piano take it too. `PJ_PIANO_SEAT=0`: as before.
- **The middle hammers harder** (2026-12-04, GrandPiano.md 9): from G3 to A4 (in from A#2, out by F5) the felt
  x `PJ_PIANO_MIDHARDK`^s (2) and its loose nap thinner, x 2^(-s `PJ_PIANO_MIDHARDNAP`) (0.5), s = `PJ_PIANO_MIDHARD`:
  1 a bit harder (the default), 2 clearly harder, 0 as before. Each key B2-E5 is played by the stroke that keeps
  its level (`PJ_PIANO_MIDTRIM`, 1; rows for s 1 and 2, `tools/pianotrim.py --mid`). The concert grand only (and
  the bright piano with `PJ_BRIGHT_GRANDWORK=1`).
- **The middle's strike place and attack** (2026-12-04, GrandPiano.md 10; all off until heard): over D3-A4 (in from
  A2, out by F5) the hammers strike at 1/n of the string, `PJ_PIANO_MIDSTRIKE` n (7, 8, 9, 10, 12; 0: the common 1/8);
  with `-play`, chosen by the director: once for the piece by its key and mode (`PJ_PIANO_STRIKEMODE=1`: minor 1/10
  `PJ_PIANO_STRIKEMINOR`, major 1/8 `PJ_PIANO_STRIKEMAJOR` (7 the other candidate), unclear 1/8; printed), or note by
  note by the roughness of its partials against the notes sounding and coming (`PJ_PIANO_STRIKENOTE=1`: 1/7, 1/8, 1/10,
  1/12; `PJ_PIANO_STRIKEHYST` 0.02, `_STRIKESTEP`, `_STRIKESCORE`; not in a dissonant setting, nor in jazz, blues or
  rock). The attack (each 0, off, by default; the values tried): the nap graded from its surface down (`PJ_PIANO_NAPGRADE` 8,
  `_NAPCENTRE` 0.5 (the default) or 1, `_NAPLAYERS` 6), heavier middle hammers (`PJ_PIANO_MIDMH` 1.1, 1 the default;
  the felt with them x m^`_MIDMHFELT` (5)), a key's strings met unevenly (`PJ_PIANO_UNEVEN` 1, `_UNEVENGAP` 0.1 mm,
  `_UNEVENHARD` 0.08). On by default: the hammers round C4 heavier by `PJ_PIANO_MIDADD` kg (0.8e-3 at C4, 0.6e-3 at C3,
  0.03e-3 at E5, none at E2 and below nor at A5 and above; 0: as before). Each key keeps its level by rows
  (`PJ_PIANO_ATTACKTRIM`, `tools/pianotrim.py --attack`). The concert grand only.
- **Cost:** every string is computed while the piano sounds, the damped ones too (`PJ_PIANO_ALLSTRINGS`); a damped
  key's unisons as one and its weakest modes left out, 80 dB under (`PJ_PIANO_DOZE`): middle C alone about 30 % of a
  core where it was 42 %, pieces with the pedal 5-10 % less than before (the open strings, all computed). The
  stretching adds ~0.75 % of a core per loud bass key while it lasts; the dampers' landing only its 8 ms.

With `-play` the low notes are struck ahead so that they are heard with the rest: 26 ms (`PJ_PIANO_AHEAD_MS`; 0: as
written) x sqrt((1 + c²) / (r² + c²)) x 2^(-velocity / 64), r the frequency over E1's, c 0.6 (`PJ_PIANO_AHEAD_LOW`):
halved up an octave, less steep under E1, a half at velocity 64, a quarter at 127 (`PJ_PIANO_AHEAD_VEL`: the velocity
that halves it; 0: none); the grand, bright, upright and honky-tonk pianos. The releases stay as written, but a key
struck again is let go just before.

**The shortest notes.** A key or string let go at once does not stop the stroke: the release waits until it is played (`strokeHold`,
`PJ_STROKE_HOLD` 1; 0: as before): pianos 25 ms, the double bass 35, guitars and electric basses 20-25, harpsichord, clavi and
electric pianos 20, the vibraphone 30, the pizzicato section 60. In files and live. The jazz guitar's ghost stroke (a note of zero
length), the harp's étouffé and the bassist's dead notes are as they were.

The soft pedal (CC 67): a grand's una corda, half for fresher felt, full also off the third string; an upright's hammers nearer. With `-play` the pianist
uses it in quiet places (`PJ_UNACORDA=0`: not), taps or rocks a foot in a jazz solo, duo or trio (`PJ_FOOT=0`: not), and may breathe (`PJ_PIANO_BREATH=1`): `Pocket.md` 1.5-1.7. Decorative runs: `PJ_RUN_SLOW`, `PJ_RUN_MORE`.

The basses are played ahead likewise (`PJ_BASS_AHEAD` scales it, 0: none), each by its own equation of the key's
frequency over E1's, r, and the velocity v, in ms (`research/gm_compare/work/pianoahead`):

| Bass | ms ahead (0 at least) |
|---|---|
| double bass, plucked | 15 (the finger's pull, `PJ_BASS_PULL_MS`) + 27.5 r^-0.25 2^(-v/54); a slap: the pull and a quarter of the rest |
| double bass, bowed | 92 r^-0.11 2^(-v/39), at most 30 (`PJ_BASS_BOW_MAX`) |
| electric, fingers | 14.2 x 2^(-v/40) - 3.6 |
| electric, pick | 25.3 r^-0.17 2^(-v/48) - 3.2 |
| fretless | 16.7 x 2^(-v/77) - 4.5 |
| slap 1, 2 | 7.6 r^-0.66 2^(-v/116) - 5.6; 5.3 r^-0.39 2^(-v/200) - 4.6 |

In jazz the drummer, the bassist and the pianist then lean ahead or behind by agreement (`PJ_POCKET`; `Pocket.md`).

**The drummer and the bassist go with the band's loudness** (jazz). One level, by the beat: the powers of all notes sounding
added (33.3 dB a decade of velocity, their parts' volumes and the director's level lines in them), without the drums and the
bass, over the last bar, against the piece's usual. The ride and the hi-hat follow it by 0.4 dB a dB (`PJ_BAND_FOLLOW`), at
most 4 dB (`PJ_RIDE_FOLLOW`), the snare and the toms with them, the bass drum, the crashes and the bass half as far
(`PJ_BASS_FOLLOW` 0.5, the bass at most 2.5 dB); a played-in part goes less. The grooves, the swing's width and the pocket's
drive read the same level. Where the next phrase is plainly louder or softer they are there with its first beat, from two beats
before it (`PJ_BAND_AHEAD` 2, 0: a bar late), and the ride's last bar grows into the louder or eases off into the quieter. `PJ_BAND_DUMP=FILE` writes it: beat, dB over the usual, dB followed.

**The tune's form** (jazz). What the rhythm section does by the phrase (the grooves, the ride's growth into a top and its accents, the
pocket, the brushes' turns, the bassist's and the snare's additions) is counted from where the tune begins, not from the file's first bar, which
is most often a count-off or an intro. The chorus is 12, 16 or 32 bars, by which distance the bass's notes on 1 and 3 come back at (a
fifth clearer than at the others: a vamp comes back at every one and has none); its first bar is where they begin to, and where the melody's
phrases, the crashes and the players' entries fall on the tops. Bar 1 is kept unless another is plainly better. The phrases are of 8 bars; a blues' of
its 12. The ghosts the drummer adds on the snare are a small figure,
said twice and thickened toward the next eight bars (`PJ_GHOST_FIGURE` 0: places by lot). A swung eighth written in triplets goes
by the tempo's ratio as one written straight does, a full triplet stays (`PJ_SWING_WRITTEN` 0: as written); a hit off the beat with the drummer's crash,
bass drum or snare is struck as one (`PJ_SWING_HITS` 0: each at its own ratio). The drummer's float before a chorus top (`PJ_SWING_FLOAT`) needs a chorus found. The log says it: "the grooves by 12 bars from bar 5, the
chorus 12". `PJ_FORM` 0: eights from bar 1.

**What the band feels** (jazz). Bass, piano and drums share two values by the phrase, dark to bright (whether a major or a minor key fits the
phrase's notes better, a little by the tempo) and low to high energy (the tempo and the band's level), gliding from phrase to phrase. Dark and low is sorrow:
the ride's skips softer, a shallower swing, the band 3 ms further behind, no added ghosts, long bass notes, soft chords held on. Bright and low is
tenderness: light skips, few ghosts. Dark and high is menace: the players closer together, shorter bass notes and chords, the bass drum and the chords
1 dB up. Bright and high is joy: livelier skips, a little more swing, more ghosts. Music between them has little of each. `PJ_FEEL` 1 scales it (0:
none); `PJ_FEEL_BRIGHT` and `PJ_FEEL_ENERGY` (-1 .. 1) force one throughout. The log has a letter a phrase.

**The ride by the tempo** (jazz, a ride at one velocity in the file). Up to 140 a minute the skip is 6 dB under the beats; faster, the line flattens
(3 dB at 220, 2 at 280), its lean on 2 and 4 with it, and thins: over 200 more and more bars are quarters. `PJ_RIDE_TOUCH` 0: one touch for all tempos.
Where a jazz file has a ride and no hi-hat at all, the foot plays 2 and 4 under it (`PJ_HAT_FEET` 0: not). A ride played in keeps its own builds and
fades. A bar of 5, 7, 9, 11, 13 or 15 eighths is leaned on by its groups of two and three, found from the low drums, the bass and the
chords (`PJ_METRE` 0: counted in quarters). A swell written out as fast strokes on a crash (six or more, rising or soft) is rolled with two yarn mallets (`PJ_CYM_ROLLS` 0: the sticks). In the phrases the director mutes in a slow piece the drums and the plucked bass, where written all at one velocity, play softer too and the
bass drum and toms are half damped (`PJ_HUSH`, 1). A samba by a word in its name has its sixteenths squeezed as the singer's are, a bossa by half (`PJ_SAMBA`, 1; only what is written in
sixteenths and on the grid); congas and bongos written all at one velocity get the slap on 2 and the bar's accents (`PJ_HAND_ACCENTS`, 1).
A tom fill typed at one velocity grows by 5 dB into what follows, or falls by 4 where the band is softer there (`PJ_FILL_SHAPE`, 1; 0: as typed). A cowbell that keeps a
time-line (the 12/8 bell, the claves, the tresillo) plays it even and open, only the bar's first on the mouth (`PJ_COWBELL_TIMELINE` 0: ranked by the beats). A quarter the walking bassist leaves out is never at the drummer's accent or fill, the feathered bass drum is 6 dB softer there and
a snare ghost answers every other one (`PJ_BASS_HOLES` 0: neither hears the other). The drummer adds no ghosts
under a bass solo (`PJ_GHOST_HUSH` 0: does). The studio kick held to its length still falls to its note (`PJ_KICK_LEN_GLIDE` 0: stays sharp). A taiko's
accents fall near the middle of the skin, its soft strokes farther out (`PJ_TAIKO_PLACE`, 1). The riqq weaves each phrase a little otherwise (`PJ_RIQQ_VARY` 0: the cycle's row every
time). The surdo's mallet stays in one area of the head (`PJ_SURDO_AREA`, 0.15 rad either way). Bongos beside congas in an Arabic piece
play their low drum as a high voice (`PJ_BONGO_HIGH` 0: as a second dum).
Outside jazz a clap written with the snare gathers into it, its last hands on the stroke (`PJ_CLAP_GATHER`, 0.010 s; 0: after it). The limbs' own places against the ride shrink with the beat over 130 a minute and vanish at the end (`PJ_POCKET_LIMBS` 0: fixed). The hi-hat's accent stroke is told by the velocities written (`PJ_HIHAT_WRITTEN` 0: by the calibrated ones).

**The drummer and the bassist in straight time** (a pop, rock, funk or soul backbeat in 4/4 that was put on a grid; not a drum machine's kit,
Latin or Arabic music, or a part played in). The bass drum weighs 1 most, then 3, the strokes off the beat least; the backbeat varies a little; the
whole kit follows the phrase's level by up to 1.5 dB. The kit and the bass share a slow drift of about 3 ms, gone at each phrase's first beat, and
each stroke has 2 ms of its own chance. The bassist lets a note that would ring up to the snare go 30 to 60 ms before it, except in a quiet phrase,
a slow piece or a slur. `PJ_STRAIGHT` 1 scales it (0: as written), `PJ_BASS_AIR` 1 the bassist's part of it.

**A breath before the last chord** (a jazz band's ending). The pianist and the bassist let go 0.35 of a beat before the final note, the pedal too,
with the drummer who leaves that beat open; not where one of them plays a line into it. `PJ_END_BREATH` 0: as written.

**Bars of other lengths** (jazz and straight time). The rhythm section counts bars of the length most of the piece has; after an odd bar the count
goes on from the next 1. `PJ_BAR_MAP` 0: bars of the first signature from the start to the end.

**A jazz band's bass and piano.** The upright bass stands near the bass drum and plays in the band's room (`PJ_COMBO_SEATS`, `PJ_JAZZ_BASS_ROOM`
0: at the orchestra's contrabasses' place, in a small room); its sound goes into the room 4 dB less than the others' (`PJ_JAZZ_BASS_REVERB`, dB).

**The drummer sets up the brass** (a big band that shouts; not Latin). Before a loud figure of the horns that comes after two beats or more without
any horn or other lead, two or three snare strokes in the beat before it, on the swung triplet and growing; before one off the beat a single stroke on
the beat ahead of it. The bass drum lands under its first and last onsets, or the file's own bass drum or snare there is 2.5 dB up. One in four bars at
most, none where the file's drummer fills there already, none under a soloist. `PJ_SETUPS` 1: the share of the figures; 0: as written. The log
lists the bars.

**A doubled piano.** A file that writes one piano part twice, on the bright piano and the grand (or on two grands), did so
for a richer sound than a poorer piano had: with `-play` the grand alone plays it (`PJ_PLAY_PIANODOUBLE` 1; 0: as written).
Doubled: 80 % (`_SHARE`) of one channel's notes are the other's too (the same key within 45 ms, `_MS`; the velocities free), and
half of the dropped channel's. Each note takes the velocity that gives the level of the two together (their powers added on
General MIDI's curve, with the volumes and expressions then: two alike, 1.23 times the velocity); where over 5 % would pass 127,
the larger velocity and 0.05 of the smaller (`2`: always). The grand keeps the longer of the two lengths, the other's pedal
if it has none, its fader if that is higher, a place between the two; notes only the other had stay, on the grand. Of two
grand channels the first still plays the bright piano (`PJ_PLAY_TWOGRANDS`), but never a doubled one. Not with `-reinstrument`d pianos.

**The piano's other knobs.** The `PJ_PIANO_*` knobs not named above (2026-12-04: 192 in the sources, 59 named in the
text above), with their defaults; most are the voicing's and the build's, kept for studies, and every default is
the heard sound. Where several pianos share `src/piano.cc` a knob reaches each that reads it.

| Knob (default) | What it moves |
|---|---|
| **Strings and scale** | |
| `SCALE` (1) | the concert grand's string lengths (0: the earlier scale) |
| `TENSIONS` (1) | the tension table on the wound notes; 2 on every note, the mass following; 0 none |
| `WIREB` (0) | 1: each plain wire's stiffness from its gauge, not the measured table |
| `SW` (1), `WOUNDMH` (0) | the hammers' mass x, and kg added to the wound keys' (to key 20) |
| `BREAKBLEND` (0) | keys either side of E2/F2 graded across the wound-plain break; 0 none |
| `BREAKEVEN` (0 dB) | the wound keys up by it at key 20 and the plain down at 21, fading out by 12 and 30 |
| `STRIKE20`, `STRIKE21` (0) | the striking place of E2 and F2, back to the common one by keys 8 and 36 |
| `BASSLEN` (1) | the long strings louder by their length (1 as it, 0.5 its root, 0 none) |
| `MISTUNE` (1) | the unisons' spread, x the usual (`src/detune.h`); `UNIDET` (-1): >= 0 every unison that many cents apart, for studies |
| `LOSS` (0.05), `LOSS2` (2e-4), `LOSS2BASS` (3.5e-4), `LOSS3` (3e-8) | the strings' loss, its rise with frequency (the wound bass's), and with frequency squared |
| `GLIDE` (1), `GLIDEBASS` (3) | the pitch's rise at a loud blow (0 none); the wound bass's x, to E2, back to 1 by C4 |
| `ALLSTRINGS` (1) | every string answers the board, a key not yet played too (0: as before) |
| `REAROWN` (0.02), `REARBRIDGE` (1), `REARQ` (60) | the lengths behind the bridge: what their own key hands them, what the bridge gives them, their Q |
| `SIDE` (0.4), `SIDETUNE` (1 c), `TILT` (0.4) | the sideways swing: the bridge's share, its tuning apart, how far off vertical the blow sets it |
| `STRINGLOAD` (1), `ETA` (1) | the strings' load on the board; the board's own loss (x the wood's and the air's) |
| `TOPUP` (1.5), `TOPF0` (1), `TOPTREBLE` (20000 Hz) | the top keys' bridge points and the board there |
| `HIDECAY` (0.5), `BLOOM` (1) | the upper partials' sustain from the mid-bass up; the bass's partials coming out one after another (0 none) |
| `DOZE` (80 dB), `DOZEMERGE` (1) | the damped strings made cheaper: a seated damper's unisons computed as one, and their weakest modes left out while all that is left out stays that far under the strings' push (0: every mode, as before; research/piano.md 17) |
| `RIGIDQUIET` (1) | on a rigid support (the electric grand) only the strings played are computed (nothing reaches the others; the same sound) |
| **Hammers and felt** | |
| `NAPK` (1200), `NAPSLOPE` (2.5), `NAPSLOPEBASS` (0.8), `NAPTHIN` (1.2) | the nap's stiffness, its slope per octave above and below, its thinning upwards |
| `NAPMID` (0.3), `NAPPACK` (1), `NAPPACKP` (3), `NAPPACKF` (0.5) | the nap's depth around C5; its packing, soft and loud |
| `BRILL` (0.75), `BRILLFROM` (50) | more overtones from D3-G#3 at velocity ~35-60 (the owner's ear, 2026-11-24) |
| `COLOUR` (2), `COLOURTOP` (0.8), `COLOURHIGH` (2), `COLOURTOP2` (1), `COLOURWOUND` (2) | how the felt hardens under a hard blow: the bass, the treble, the top octave and a half, the top two octaves, the wound keys |
| `KHIGH` (0.3), `KTOP2` (0.5), `KWOUND` (0.6), `KV21`, `KV30`, `KV40`, `KV52`, `KVBASS` (1) | the felt's stiffness x, by register (the break's keys 21-52, the wound bass) |
| `PIVOT` (2), `PIVOTWOUND` (12), `TOP2LOW` (1.5), `TOP2MEET` (8), `TOPHARD` (1.04), `TOPHARDLOW` (1.04) | the felt's compression law's pivot force and the top keys' hardening |
| `TREBLEMH` (0.5), `TREBLECOL` (3), `TREBLEFROM` (66), `TREBLEPIV` (10), `TREBLETRIM` (1) | the light treble hammers (piano-treble-hammers, heard "ok") and their level rows |
| `PLAINMH` (0.98), `LOWFELT` (0.9506), `HIFELT` (1.01) | the plain keys' hammer mass and the felt's ends |
| `HAMW` (0.010 m), `HAMROUND` | the hammer's face width; a rounder face in the top two octaves |
| `TOPHARM` (0.75) | the top two octaves' partials nearer whole multiples |
| `TOPSPEED` (7 m/s) | the grand's top hammer speed (the owner, 2026-12-02) |
| `MASSPOWER` (1) | the blow 1/2 m v^2 on every key; over 1 the bass hammers more |
| `RELAX` (0.9), `RELAXT` (5e-4 s), `RELAXG` (1), `RELAXMIX` (1) | the hereditary felt's relaxation; the mix 1 on the grand (piano-felt-mix) |
| `HYST` (0.25 s/m) | the felt's push more pressing than releasing |
| `RESTRIKE` (0.6), `RESTRIKE_LEN` (0.1), `RESTRIKE_DIR` (1) | a hammer meeting a string that still swings |
| `VOWEL` (12 dB) | the blow's vowels (0 none) |
| **Dampers and pedals** | |
| `DAMPER` (1), `DAMPERCONTACT`, `PEDALUP` | the dampers' rate, the felt's cushion, the pedal's lift (the design's) |
| `DCONTACT` (1), `DFELTK` (300), `DFORCE` (2), `DGRIP` (0.5), `DLIN` (0.2), `DHOLD` (0) | the damper as a contact: on, its felt's stiffness, its weight x, its grip on the up-and-down swing, its easing |
| `HALFPEDAL` (1), `HALFLO` (38), `HALFHI` (76), `HALFTOP` (7000 Hz), `HALFLIN` (1) | the half pedal (piano-half-pedal): CC 64's travel and the modes it touches |
| `LASTPEDAL` (1.5), `SILENCE` (1.5 s) | the gentlest pedal releases: the last, and after that long a silence of the part |
| `SOSTENUTO` (1) | the middle pedal (CC 66) |
| **Noises and room** | |
| `ACTION` (3), `PEARL` (0.6), `TICK` (0.5), `TICKT60` (0.006 s), `KEYKNOCK` (0), `RIMSHARE` | the action's knock, the top keys' pearl and tick, the key's knock through the board, a case knock's share |
| `EQ1_DB`, `EQ2_DB` (1), `EQ1_HZ` (1000), `EQ2_HZ` (3000) | two gentle peaks after the microphones |
| `PARTS` (1), `PARTSRC` (0) | the board's regions at their places in the room; their delays as sources |
| `HALL` (-1), `HALLACT` (0.5), `HALLUP` (30 deg), `HALLB0`..`HALLB3` (-15, -13.5, -0.5, -3.5 dB) | the piano in the hall (-1 by the piece, 0 never, 1 always), the action there, its turning to the audience, its bands |
| `ARRAY` (0), `ARRAY_N` (32), `ARRAY_PAN` (0.6), `ARRAY_LIFT` (0.15 m), `ARRAY_DB` (-5) | the omnidirectional array instead of the crossed pair (`-piano_mics array`) |
| `CLOSE_DB` | `-piano_close`: the close microphones' level |
| `REVERB` (1 dB) | the grand's send into the room over the others' |
| **Diagnostics** | |
| `DUMPKEYS`, `FORCEDUMP`, `FORCEKEY`, `STRIKECHOOSEONLY`, `STRIKEMARGIN` (0.03), `STRIKETAU` (1.5 s) | the break's keys printed; the hammer's force written to a file; the striking place's choice alone (and its margin and memory) |

### Bright piano (semi-concert grand)

`-inst bright-piano` (GM 2, Bright Acoustic Piano; `src/brightgrand.cc`, research/bright_grand.md),
A0 to C8: the grand's strings, hammers and dampers built as a semi-concert grand, its maker's 229 cm
semi-concert grand, and miked close as a studio or pop grand is. The brightness comes from the
instrument, not from an EQ:

- **Scale:** a 229 cm case: wound strings 1.66 m at A0 to 1.16 m at E2, plain strings from
  1.44 m at F2 reaching the grand's own lengths at C5. The shorter bass and low tenor are stiffer
  (B 1.0e-4 at C1, 2.3e-4 at C3, against the grand's 7e-5 and 1.1e-4): their upper partials stand
  sharper and stronger, and the tuning stretches further (C1 about 15 c flat, the grand's 7).
- **Hammers:** Its maker presses its felt dense and needles only the shoulders, with no hardeners:
  the felt twice as stiff as the grand's at C4 and 2.5 times from C6 (`PJ_BRIGHTGRAND_HARD`, `_HARDTOP`),
  its loose outer nap half as thick (`PJ_BRIGHTGRAND_NAP`). A middling blow is already bright (above
  2 kHz C4 at velocity 64: −35 dB, the grand's −61); the softest notes stay round (under −50 dB).
- **Board:** the grand's board drawn in at the tail to the shorter case, 1.77 m² (`tools/brightboard.py`
  → `src/brightboard_data.h`), its own loss ×0.7 (`PJ_BRIGHTGRAND_ETA`: the aged spruce and hard rim the
  makers credit with a long sustain). Middle C falls 40 dB in 9.6 s (the grand 5.7), C5 in 3.6 s
  (4.7); the bass a little shorter than the concert grand's, as a smaller grand's is.
- **Sound:** the grand's crossed figure-of-eight pair 30 cm over the strings and 40 cm from the
  belly rail (`PJ_BRIGHTGRAND_MICZ`, `_MICX`), placed for evenness from key to key (as even as the
  grand: 0.8 / 1.1 / 2.7 dB rms off the neighbours, bass / middle / top); the room hears it
  without the grand's extra reverb send.
- **Against the grand,** on a solo piano file (the first 75 s of a jazz ballad): 7.8 dB more
  above 2 kHz, 3.7 dB more at 4-8 kHz, 1.3 dB above 8 kHz: presence, not hiss.
- **Against FluidR3's Bright Acoustic Piano** (TiMidity++): its velocity curve within 1.5 dB of
  FluidR3's after the velocity gain; FluidR3's is the same sample as its grand, 3 dB louder, its
  brightness fixed at about −15 dB above 2 kHz at every velocity; here the share grows with the
  blow (C4: −53 dB at velocity 40, −24 at 127), and the notes sustain longer.
- **Cost:** as the grand's (every string computed, the damped ones dozing): about 25 % of a core for a single note, 28 % with
  the pedal down (C4, 4 s, one thread, 2026-12-05 on a loaded machine, where the grand's read 27 % and 31 %).
- **The grand's later voicing** (`PJ_BRIGHT_GRANDWORK`, on by default since 2026-12-04, heard and approved; 0: as before): its hereditary felt and its treble
  hammers (half as heavy, the felt steeper), as the owner chose for the grand on 2026-12-02. The owner set the bright piano a
  shade brighter than the grand (2026-11-25: the share above max(1.5 kHz, 3.5 f0), G2-D6, at velocities 35/60/85/115,
  +1.2/+4.4/+3.3/+3.3 dB); against today's grand it stood darker, -1.9/-2.7/-2.7/-2.1, its treble (C5-D6) 9-10 dB under.
  With the grand's voicing -0.0/+4.3/+2.9/+2.8, at 60 the tenor/middle/treble +3.8/+5.9/+2.3. Each key is played by the
  stroke that keeps its level (`src/brighttrim_data.h`, `tools/pianotrim.py --bright`, `PJ_BRIGHT_GRANDTRIM`).

**The physics review (2026-12-18, GrandPiano.md 14; every pair heard B better).** The grand, the bright piano and the
upright: their boards' lowest resonances damped as computed, the keys' levels on the heard sound only (reciprocal
sympathy, `PJ_PIANO_LEVELOUT`), the glide sparing stiffness (`PJ_PIANO_GLIDESTIFF`), the damper's grip off the bridge
(`PJ_PIANO_GRIPOFF`), the blow 0.1 off the vertical (`PJ_PIANO_TILT`), the unisons 12 x wider (`PJ_PIANO_MISTUNE`), each
string met unevenly (`PJ_PIANO_UNEVEN`), no blow vowels (`PJ_PIANO_VOWEL` 0; the softest blows keep their few
overtones), the pedal's landing at 1.3 (`PJ_PIANO_PEDALUP`). Their levels kept by `PJ_PIANO_REVIEW_DB` (-1.9),
`PJ_UP_REVIEW_DB` (-3.9). `PJ_UP_REVIEW=0`, `PJ_BRIGHT_REVIEW=0`: those two as before. The harpsichord: its board as
computed, the jacks' grip and the glide (`PJ_HPSI_REVIEW`, `PJ_HPSI_REVIEW_DB` -3.4). The treble hammers given back the
gram `PJ_PIANO_MH_TRIM` took, from C5 to none at C6 (`PJ_PIANO_MH_BACK` 1; `PJ_PIANO_MH_BACKFROM`, `PJ_PIANO_MH_BACKTOP`).

**The bright piano as a Yamaha C7** (`PJ_BRIGHT_C7`, 1; 0: the Steinway's break): its bass bridge A0 .. G2 (23 wound
keys), the long bridge from G#2 (`PJ_BRIGHT_C7_GS2`, 1.40 m), its bridges' own sections and places on its board
(`tools/brightboard.py`, `BRIGHT_C7`); level `PJ_BRIGHT_C7_DB` (0: its middle as before, its bass +4.5 LU heavier). Mellower than the grand at velocities 20-35
(-2 dB above max(1.5 kHz, 3.5 f0)), brighter from 50 (+3..6 dB). `PJ_BRIGHT_LIFT_DB` (0): a fixed lift of the highs.

**The air on the board** (`PJ_PIANO_AIR`, 1; 0: none): the sound around a piano pushes its board, by reciprocity with
its radiation, and through the bridge its strings: a singer, a saxophone, a flute beside it rings in its strings with
the pedal down. The room's pressure at the piano, and the other parts' sound at `PJ_PIANO_AIR_R` (1.5 m), high-passed
at `PJ_PIANO_AIR_HZ` (120 Hz: the case's open underside). About 20-25 dB under the mix while a loud saxophone or a
flute plays over a pedalled piano. A resonance of the board takes no more from the air than its own losses let it give
back (`PJ_PIANO_AIR_PASSIVE`, 1; 0: as before 2026-12-26, when two pianos in one room could howl at each other at 74 Hz
until the guard silenced them).

**-out_mp4**: a harpsichord's keyboard is drawn as one, the naturals dark, the sharps light (`PJ_NOTES_HARPSICHORD=0`: as a
piano's), its two manuals one above the other, each key lit on the manual it was played on (`PJ_NOTES_TWOMANUALS=0`: one).

**The trombone moves** (2026-12-24; `PJ_TROMBONE_MOVE`, 1; 0: a point, as before). Its bell goes up to 0.10 m from its rest:
from side to side, wider over a long note, up when loud, down into a phrase's end, its axis turning with it; its highs are
beamed (from 520 Hz and 1440 Hz, the trumpet's by the bells' sizes), so the room hears where it points. `PJ_AIM=0` holds it still.

**-out_mp4, the squares** (2026-12-24). Each family of instruments has its own square: the woodwinds, the brass, the
percussion, the plucked strings (with the harp), the bowed strings, the voices. One family alone fills the picture, 1080 x 1080; two stand side
by side (2160 x 1080), three or four two by two (1440 x 1440), five or six in rows of three (2160 x 1440); beside a keyboard, a bass on its
board or a drum kit, themselves a square, they stand at its right. `PJ_NOTES_GROUP=woodwinds` (`brass`, `percussion`, `plucked`,
`strings`) draws that family's square alone, the sound the whole piece's, to be set beside others later. A string section, or a string
ensemble's part, shows one of its players for each kind of instrument ("Violins", "Violas", "Cellos", "Double basses"). `PJ_THREADS` holds the
drawing and ffmpeg's coding too.

**-out_mp4, what is held, hung, squeezed or sung** (2026-12-25; `src/heldtile.h`; `PJ_NOTES_HELD=0`: none). Each stands where it stands
in the room at that moment, turned as it is turned: its movement in the picture is the one in the sound. In the percussion's square: the
castanets, the pair of cymbals opening to the audience, the tambourine, triangle, cowbell, agogo, shakers, maracas, cabasa, jingle bells,
claves, guiro, slapstick, clapping hands, bongos, congas, timbales, darbuka, surdo, cuica, the hanging cymbal and the tam-tam, the
swinging church bells and the handbells (in place of the tubular bells' rack where they ring), the steel pan. A drum kit is drawn beside them only
where its own drums play, and its cymbals tilt on their stands as they swing in the room. In the woodwinds' square, the free reeds:
the accordion and the bandoneon, their bellows as wide as the player has them, the folds amber as they close and blue as they
open, the keys and buttons lit; the harmonica, the holes at the lips lit, amber blown and blue drawn, the hands opening round it. In
the plucked strings' square: the koto (its ji where the tuning puts them, the three plectra, the left hand pressing), the sitar (the string pulled
aside for a meend), the shamisen with its bachi, the hammered dulcimer, the kalimba and the mbira. The voices have a square of their own
(`PJ_NOTES_GROUP=voices`): each singer of the choir, the mouth as its vowel and jaw have it, lit as strongly as the lungs press.

The rest of the tiles (2026-12-25; `src/blowntile.cc`, `src/solotile.cc`, `src/scenetile.cc`, `src/handtile.cc`). In the woodwinds'
square: the bagpipe, its bag drawn in as the arm presses, the drones lit while they sound, the chanter's air down to its first open
hole; the pan flute, the ocarina, the blown bottles, more water in the higher ones. A solo singer (`voice-lead`) stands in the voices'
square, the women in a concert gown, the men in white tie and tails: the lungs in the chest filled by each phrase's breath and
emptied by the phrase, the folds in the throat apart for the breath and together for the tone, the mouth by the vowel sung, the arms
opening slowly with the voice's strength, the stance turned as the sound is; more than four soloists are drawn as a choir. In the
percussion's: the orchestra's bass drum and snare drum, the taiko, the woodblocks, the vibraslap, the bell tree, the finger snap, the
pea whistle, the charrasca, the music box with its pinned cylinder and comb. The sound effects have a square of their own
(`PJ_NOTES_GROUP=effects`): the seashore, the rain, the bird, the telephone, the helicopter, the applause, the shot. Beside the church
organ's console stand its front pipes, the Pedal's in the outer towers, each lit at its mouth while its key sounds
(`PJ_NOTES_HELD=0`: none). A drum kit or a bass with no keyboard's part and no voice has no keyboard drawn over it: it takes the page.

The tonewheel organ (`drawbar-organ`, `percussive-organ`, `rock-organ`; `src/leslietile.cc`): the console from the player's side, its
drawbars as far out as they are drawn, the keys of both manuals and the pedals lit, the swell pedal, the speed switch (left slow, middle
stopped, right fast); round it as many rotary speakers as play (`PJ_ROTARY_COUNT`, 4), where the listener has them: in front mostly the
upper manual, left and right the lower, behind the pedals. Each is cut open: the horn with its dummy bell above, the drum with its
scoop below, at the angles and the speeds heard, a light behind each the longer the faster, glowing as loudly as it plays. Where the falling
notes have the console, large, the one here is only its dim outline.

**-out_mp4, the mallets, the bells, the timpani and the harp** (2026-12-24; `src/strucktile.h`; `PJ_NOTES_STRUCK=0`: none). The
vibraphone, the marimba, the xylophone and the glockenspiel from above, the low bars at the left; a bar glows as it sounds, dark at
its two nodes, the vibraphone's opening and closing with its fan, its felt red while it lies on the bars. Two mallets, or four where
more than two bars are struck together; which one strikes is the picture's choice. The tubular bells on their rack with two
hammers. The timpani round the player, the head lit from where it was struck, each drum's gauge moving with its pedal. The harp: the
Cs red, the Fs blue, the fingers where they pluck, its seven pedals (D C B, E F G A), flat at the top. The celesta's keys fall on the
keyboard as a piano's.

**-out_mp4, the guitars, the electric basses and the banjo** (2026-12-24; `src/plucktile.h`; `PJ_NOTES_PLUCKED=0`: none).
Seen by the audience, the neck to the right and the lowest string at the top, so that a down stroke goes down; the capo over
the fret of the part's tuning. The left hand's fingers are on the strings and frets the player has them on (which finger: the
picture's guess, a finger a fret, one laid across several strings where there are not enough). The right hand: a pick, or the
bare hand, passing over the strings as the player strums, a trail and an arrow's head its way; or the thumb and the fingers
one by one, lit as they pluck (the banjo's rolls dealt to the thumb, the index and the middle by the picture). An electric bass
beside a keyboard stays on the board under the keys.
The nylon, flamenco, steel and slide guitars and the banjo move in the player's lap (`src/lapsway.h`), in the room and in the picture
alike: swaying a few centimetres, the top turning, the neck rising as they grow loud; their highs go out in a beam from the top.
`PJ_GUITAR_MOVE=0`: at one point, as before; `PJ_AIM` scales the movement.

**The harp leans** (2026-12-24; `src/harplean.h`; `PJ_HARP_MOVE`, 1; 0: a point, as before). It stands on its base's hind feet and
leans on the player's shoulder, tipping about the feet with the phrases, in the room and in the picture: more upright as a phrase
begins and ends, lowest somewhere in its middle; how far, where the lowest point lies and how much the player moves besides are each
player's own. The shoulder's point goes up to `PJ_HARP_REACH` (0.07 m) either way; `PJ_AIM=0` holds it still.

**The others that move** (2026-12-24; `src/movers.h`; `PJ_BODY_MOVE`, 1; 0: as before). How far to a side at the most, by how each is
held (estimates, not measured): the music box and the sitar 3 cm; the harmonica 4; the accordion, the bandoneon, the shamisen, the
bagpipe, the synth strings and brass 5; the kalimba, the tinkle bell, the woodblock 6; the agogo 8; the shehnai 9; the fret noise as a
nylon guitar. The bowed strings, which already turned (`PJ_STRINGS_MOVE`), change place too (`Room::moveSource`): the violin and the
viola 5 cm, a fiddle 6, the cello 2.5, the basses 2, each player of a section by themselves. The trumpets 7 cm, the horn 4, the tuba 3,
the players of the brass section each by themselves. The singers of a choir (the men turn now as the women did) and the other voices
4 cm, the saxophones 7, the pan flute, the bottle, the whistle and the ocarina 5, all with their turning. An applauding crowd 10 cm. The
bird hops to another perch, within a metre, when it has been silent 0.3 s; the gun kicks, and before the next shot the shooter has
stepped up to 30 cm and aims elsewhere; the helicopter's place in the room follows the circle it flew already. One instrument of
several voices moves as one body (`Ensemble::moveTogether`). `PJ_AIM` scales all of it (0: held still); `PJ_MOVE_LOG=1` lists how each
player stands in the room.

**The bells that move** (2026-12-24; `src/bellmoves.h`; `PJ_BELL_MOVE`, 1; 0: a point, the tinkle bell as one body, as before). Each
bell by itself, up to 12 places, half a metre either side of the middle. The church bells (`tubular-bells` below C4, `tinkle-bell` below
C5) swing `PJ_BELL_SWING` (50) degrees each way on their yokes at the pace of their size (a C4 bell, 1.5 m wide, over in 1.2 s), struck at
the ends of the swing, and swing down after the last stroke; their pitch rises and falls some 10-15 cents with it (Doppler). Struck
faster than they can swing they move the less. The handbells (`tinkle-bell` from C5 up) go out from the ringer's shoulder in an arc of
`PJ_HANDBELL_REACH` (0.4 m), struck on the way, and back ever slower. In an orchestral piece (two parts or more of an
orchestra's winds, brass, timpani or harp; not jazz or pop) `tubular-bells`' C3 to B3 are the tubes an octave up, in every other the church
bells (`PJ_BELLS_ORCH_OCT`, 1; 2: always the tubes; 0: always church bells). The tubes keep their own swing, the carillon bells hang still. The
sizes are estimates.

**The drums that move** (2026-12-24; `src/drummoves.h`; `PJ_DRUM_MOVE`, 1; 0: in place, as before). Hung or on a stand: each stroke
sets it swinging by how hard it is, and it comes to rest: the cymbals about their middle, which the stand holds: the crashes and the china 10 degrees at the most, dying in ~4 s, the splash
12 in 2.5, the rides 3, the hi-hat 1.5 in 0.6, the tam-tam 5 and 4 cm in 9, the bell tree 3 cm, the triangle turning up to 30 degrees on
its loop. In the hands: the player sways with the bar, wider and higher as the playing grows, and each stroke throws the hand and it
comes back: the clap 6 cm, the tambourine 7 and a throw of 6, the cowbell 5 (its turns are its player's already), the shaker, the
maracas, the caxixi, the jingle bell 6, the cabasa, the agogo, the vibraslap 5, the claves, the guiro, the charrasca,
the whistle 4; the slapstick 10, the sticks clicked together 8, the finger snap 6, the castanets 3 (these four each
an instrument of its own for it: `castanets`, `finger-snap`, `slapstick`, `stick-click`; the clicks, the metronome and the scratches stay).
On a strap, under the arm, in the lap or between the knees: the surdo and the cuica 5, the darbuka 4 (turning 10 degrees), the bongos 3,
the congas 2. A steel pan swings on its cords, 4 degrees and 3 cm (`PJ_BODY_MOVE`). The kick, the snares, the toms, the timbales and the
wood blocks stay. The sizes are estimates. Those in the hands and the lap are
heard through delays that glide (`PJ_DRUM_GLIDE`, 1; 0: whole samples, crossfaded).
The castanets turn more than they move: their highs go out from their faces, the edges `PJ_CAST_EDGE` (-10 dB) under them; each run of
strokes sets out facing the audience and turns to a side, a long one over to the other and back, each swing wider, and in a pause they
face the audience again. How far, by the piece: `PJ_CAST_TURN` (90 degrees) in a playful one (major, lively, struck lightly), down to a
quarter of it in a furious or a serious one (minor, struck hard, slow); `PJ_CAST_PLAY` (0 .. 1) sets the play by hand. An orchestra's pair of cymbals (the Orchestra kit's 57 and 59) comes together edge-on to the
audience for each clash, then each plate goes `PJ_CLASH_OPEN` (0.8 m) out and up, turning 90 degrees to face the audience: half the way
left every `PJ_CLASH_HALF` (0.5 s), ever slower for as long as it sounds. They are two cymbals, one in each hand, each its own plate and
simulation (`PJ_CLASH_PAIR=0`: one plate standing for both, held still).

**The concert cymbals' size** (2026-12-25; the owner's ear): the pair is chosen by the orchestra, counted as the different orchestral
instruments of the piece (strings, brass, woodwinds, timpani). Up to 4: 46 cm (18"), as before. From 5: 51 cm (20"), about 2.5 kg a
plate, and from 5 to 12 ever more of the plates' weight in the clash (its moving mass x 1 to 6, its stiffness x 1 to 0.5): a longer,
brighter wash. Over the strokes from soft to hard every size is as loud (within
1 dB), but the heavy clash has the wider range: up to 5 dB softer struck softly, up to 4 dB louder struck hardest. `PJ_CLASH_SIZE` names one for every piece: 0 the 46 cm pair, 1 to 2 the 51 cm.

**-out_mp4, the bowed strings** (2026-12-24; `src/stringtile.h`; `PJ_NOTES_STRINGS=0`: none). The violin, the fiddle, the
viola, the cello and the bowed double bass (`contrabass`) have tiles beside the winds': the instrument from the front, to
scale, still, as its sound stands still in the room. The bow is where the model's hair touches the string, as far from the
bridge, and turns where the player turns it; between strokes it is lifted and carried to the next one's place. A pale disc is
the finger stopping a string, rocking with the vibrato (twice the true way); each string swings as wide as its first modes do
(drawn wider than true). Of a section one player is drawn.

**-out_mp4, the brass** (2026-12-24; `src/brasstile.cc`). The trumpet, the trombone, the horn and the tuba have tiles as the
woodwinds do: the valves go down, or their rotors turn, by the fingering played and a pressed valve's loop is lit with the rest
of the tube; the trombone's slide stands where the model's does, glides and the arm's vibrato in it; the lips part with the
breath; the bells move as the room hears them (the tuba's, up, stands still). With several winds alone in the picture
the title has its own room over them.

**The bassoon's warm voice** (2026-12-24; `PJ_BASSOON_WARM`, 1; 0: as before, 0..1 between). Its overtones fall from the
500 Hz formant more as a recorded bassoon's do: two broad shelves (900 Hz and 2 kHz, up to -10 dB each), without the added
1150 Hz peak and air, the loudness made up. The French bassoon and the contrabassoon keep their own voicing.

**The bassoon moves** (2026-12-23; `PJ_BASSOON_MOVE`, 1; 0: a point, as before). Its player sits, the boot on the seat
strap: the bell goes up to 0.10 m (`PJ_BASSOON_REACH`) from its rest, whichever way, everything turning about the boot's
bottom, the reed and the head too: from side to side, wider over a long note, up and back when loud, accented or high,
forwards into a phrase's end (src/heldaim.h, kSeated). Every hole and the bell sound from their own places on the folded
instrument (`Tube::foldOn`), with the weights the instrument was calibrated with. The French bassoon too; not the
contrabassoon. `PJ_AIM` scales it, `PJ_HELD_AIM=0` holds it still with the others.

**The piccolo, the alto and the bass flute move** (2026-12-23; `PJ_FLUTE_MOVE`, 1; 0: a point, as before) as the concert
flute does: the body sways 2 degrees, growing to 5 over a long note, the flute and the face turning with it, the foot a
little below the lips (src/heldaim.h, kTransverse). Their models run at 96, 36 and 24 kHz: each opening's sound is taken
to 48 kHz by itself (`Tube::partsUp`), as the bassoon's. `PJ_AIM` scales it. The openings are trimmed to be as
loud as the point was (1.1, 1.0 and 1.9 dB), the piccolo's F#6 .. C#7 and F#7 .. A#7 by up to 3.3 dB more
(`PJ_PICC_AIMTRIM=0`: not).

**-out_mp4, the woodwinds** (2026-12-23; `src/windtile.h`; `PJ_NOTES_WINDS=0`: none). A flute, a recorder, a whistle, an
oboe, a clarinet, a saxophone, a bassoon and their kin (not a bagpipe, a pan flute, an ocarina, a bottle) are drawn as
their models play them: the instrument from its bore and holes as built, folded where the real one is; each pad and
finger hole by its hole's opening; the sounding air column a warm light along the bore, as long as the note, as strong as
the breath, its vibrato in it; the lungs emptied by the air the reed draws (a flute's by its breath's pressure); between them and the lips a throat with a valve, open on a straight tone, turning with each
pulse of the player's vibrato as far as it is deep. The model
has no breathing in: the lungs' filling in the rests is the picture's own. The instrument swings about the lips by the pose the room
hears (`PJ_AIM`, `PJ_LEAD_PROJECT`); one whose sound stays at a point stands still: the
soprano and the bass recorder, the contrabassoon, the duduk. A bassoon turns about its boot, the player with it. One woodwind
alone fills the picture, several are tiles of it (12 at most); beside a keyboard, a bass or drums they are a panel at the
right, the picture then 1920 x 1080. The themes are the keyboards' (`PJ_NOTES_THEME`).

**The harpsichord's hands and registration plan** (2026-12-18). Its notes are told to the melody's hand and the
accompaniment's (`PJ_HPSI_HANDS`, 1): by the file's tracks where it has two of fair size, else by the skyline. Its stops are
planned by the director's terraces and the piece's style (`PJ_HPSI_PLAN`, 1; off with `PJ_HPSI_STOPS`, `PJ_HPSI_COUPLE`, or
`harpsichord-8`), changed between phrases: an echo on the upper manual's nasal 8' (the buff in the quietest); the middle with
the hands apart, the melody on the upper's 8', the accompaniment on the lower's warm 8'; the tutti (`PJ_HPSI_TUTTI`, 0.72)
on the lower coupled, 8' 8' 4' (German), 8' 8' (French), 8' 4' (Italian), the German 16' at the climaxes (`PJ_HPSI_16AT`,
0.85) unless the bass runs. The style from the composer (and the title): French (Couperin, Rameau, ...), Italian or
intimate (Scarlatti, Frescobaldi, the virginalists, ...), else German (the Hass double's own). Under the plan the lower
manual's back 8' is quilled 2 dB lighter than the upper's solo 8' (`PJ_HPSI_ACC_DB`, -2): the accompaniment under the melody.

### Upright piano

`-inst upright-piano`, A0 to C8: the same strings, hammers and dampers on a 121 cm upright's
scale and board (121 cm upright class; research/piano_variants.md section 3):

- **Scale:** the bass shorter: wound strings 1.19 m at A0 to 0.98 m at B2, plain strings from
  C3 at 1.03 m reaching the grand's lengths at C5. The grand's wire on shorter strings is
  stiffer, so the tenor's partials run sharp sooner and the bass is stretched wider (C1 about
  21 c flat); the step from wound to plain at B2/C3 is heard as in a real upright.
- **Board:** a rectangle of 1.30 m² (the grand's 2 m²) standing upright, grain along the
  diagonal long bridge, the bass bridge low on the bass side (`tools/uprightboard.py`: the
  grand's board tool on this outline, radiating fully from 500 Hz as the grand's). Its bridge
  gives more than the grand's: the treble dies sooner (C6 about 42 dB/s against 27).
- **Sound:** a crossed pair of microphones behind the board (the back open), 60 cm off it, of
  the grand's pattern (between figure-of-eight and cardioid).
- **Not yet:** fitted to recordings (the wound strings' stiffness is an estimate); the wall
  behind the board; the soft pedal moving the hammer rail.
- **Cost:** about as the grand's with the pedal down (about 10 % more with the grand's later work).
- **The grand's later work** (GrandPiano.md 8; `PJ_UP_GRANDWORK=0` off): its strings' bloom, glide, restrike
  and length (`PJ_UP_BASSLEN`), the nap packing, the hereditary felt (`PJ_UP_RELAXMIX`), the owner's
  voicing on its own break, top hammer speed 6.8 m/s (`PJ_UP_TOPSPEED`), treble hammers half as heavy
  with steeper felt (`PJ_UP_TREBLEMH`, `PJ_UP_TREBLECOL`), level-matched by trim rows (`PJ_UP_TREBLETRIM`).


### Honky-tonk piano

`-inst honky-tonk` (GM 4; `src/pianoinst.cc`, `research/piano_variants.md` §3.3-3.4): the upright,
out of tune as its recipe says.
- **Every string of a key its own:** about 1 Hz off (`PJ_HONKY_HZ`): the outer strings of three
  either side, the middle one a little, both strings of a bichord, each ×0.6-1.4, capped at 20 c
  (`PJ_HONKY_CAP`). The cents recipe, `PJ_HONKY_CENTS`, is there instead if wanted.
- **The treble drifting flat:** each string above middle C a further uniform 0..−1 Hz, above C5
  0..−2 Hz (`PJ_HONKY_TREBLEFLAT` scales it).
- **A neglected piano's bad strings:** 15 % of them about 3 Hz flat (`PJ_HONKY_FLAT`,
  `_FLATHZ`; ×0.7-1.3, capped at 40 c).
- **Tacks (or a mandolin rail's rings):** metal between the hammer and the strings, each key its
  own. On each key one string, or two (40 %), meets the metal first: a short knock (a half sine
  of 0.3 ms, ~5 N per m/s of the hammer, ×0.5-1.5 per string, ×0.5-1.5 per key how well its tacks
  sit; capped at a hard blow; `PJ_HONKY_TACK`, `_TACKTIME`). The felt around the tacks is uneven
  (×0.75-1.25) and the face displaced, each string met up to 0.3 mm later (`PJ_HONKY_TACKGAP`). The
  attacks' 2-6 kHz differs from key to key by −2 to +9 dB, ~+3 on average; nothing more over 6 kHz.
- **Worn hammers:** the strings' grooves flatten and harden the felt: K ×8 (`PJ_HONKY_WORN`), the
  felt law's exponent 0.3 lower (`PJ_HONKY_HARD`; F = K x^p with x far under a metre, so a lower
  p is harder felt; much lower makes the contact unstable), the loose outer nap pressed flat
  (`PJ_HONKY_NAP` 0), each key ±30 % its own.
- **The grand's later work** (GrandPiano.md 8; `PJ_UP_GRANDWORK=0` off): as the upright's, but its treble
  felt not steepened (`PJ_HONKY_TREBLECOL` 0: worn), the action's knock and pearls added, the tacks'
  knock ×1.15 (`PJ_HONKY_TACKWORK`) so they stand out of the brighter blow as before.
- **The closed case:** the lid down and the front on, the sound comes out through the cabinet.
  Its air rings between the walls (~1.4 × 1.2 × 0.3 m inside): three round trips of 8.2, 7.0 and
  1.75 ms, each fed back ×0.65 through a 1.5 kHz low-pass (the wood and the felt taking the
  highs), mixed in at 1 (`PJ_HONKY_BOX`, `_BOXFB`, `_BOXLP`). Peaks and dips about 13 dB apart
  over 100 Hz-4 kHz, no overall tilt, a tail of ~0.1 s: boxy. The strings' highs still come
  through, lifted 6 dB from ~2 kHz (`PJ_HONKY_TREBLE`, `_TREBLEHZ`). No hiss above: the strings'
  modes stop at 9 kHz (`PJ_HONKY_TOP`), the top is shelved −6 dB from 6 kHz (`PJ_HONKY_AIR`) and
  rolled off at 12 dB/octave from 7 kHz (`PJ_HONKY_LP`).
- **Measured** (a C major chord at velocity 90), against the 200 Hz-1 kHz band, in the attack:
  2-4 kHz −18 dB, 4-6 kHz −28, 6-10 kHz −36, 10-16 kHz −51.

A held A4 beats at about 2-3 Hz, its level wobbling ~10 dB, at its pitch. The strings meet
at the bridge, so past ~4 c the unisons no longer lock: every note beats and the aftersound
goes.
### Electric grand (electric grand)

`-inst electric-grand` (GM 3), A0 to C8: the electric grand on the grand's machinery (`src/electricgrand.*`,
research/electricgrand.md), a different piano as data (`PianoDesign`):

- **Strings:** 154 on a short scale (single wound strings A0–F#2, two a key above), about 0.68 m
  through the bass and tenor: stiff, the partials sharp (B ~ 2e-3 at A0: the clank); unisons
  0.4–2 cents apart (a stiff bridge does not pull them together: they beat). Tuned as a small
  piano is, the bass octaves between 2 : 1 and 4 : 2.
- **No soundboard:** the bridge on a heavy plate over urethane strips (one maker's patent: a spring
  and a dashpot: `supportR` 4000 kg/s above a 150 Hz corner): the fundamentals ring long (50 s at
  A0), the treble about as on a grand. Read by a piezo per key: the strings' force on the bridge, the 88 in parallel on one bus
  (the top six through a 0.022 uF mixing capacitor, a few dB down).
- **The circuit** (from its 1978 overall circuit diagram): the input's 3.4 Hz high-pass; the
  tone controls, flat at the centre detent as on the panel, at the corners the diagram's parts
  give (bass a shelf at 100 Hz, middle a peak or dip at 340 Hz, treble a shelf at 8.7 kHz,
  +-10-12 dB; the network's wiring through the brilliance switch is not legible on the scan, so
  the gains are assumed): treble on K2; the brilliance switch (high, as default: flat; medium,
  low: -4, -9 dB above 1.5 kHz); the tremolo (K4 depth, K5 speed): a Wien-bridge oscillator
  (0.69–12.9 Hz) switching an LED on for about half of each cycle, the LED a light-dependent
  resistor shunting the signal, the other channel from the inverted sine: an auto-pan that flips
  rather than swings, as recorded (0.92 Hz, each channel dipping 8.5 dB, nearly square).
- **Fitted to recordings** (about 120 notes from six recordings of electric grands, `tools/pianofit.py`):
  the low bass far darker than a grand's (A0–D2 nearly all below 1 kHz: a softer bass hammer),
  the wound strings' upper partials dying twice as fast as a grand's (wire loss x 3); the tremolo
  above. Still estimates: string gauges, the treble hammers; the recordings' 2–4 kHz in the
  middle and upper registers sits about 5 dB over the model, which no hammer or strike point
  reaches (perhaps the recordings' EQ, perhaps a resonance of the pickup's mount).
- **Cost:** about 0.5 % of a core for a note; with the pedal down about 0.45 of the grand's work.

### Electric piano 1 (the tine electric piano)

`-inst electric-piano-1` (GM 5), A0 to C8 (`src/tinepiano.*`, research/tinepiano.md): the tine piano as its
parts, key by key, then its electronics.

- **Tines:** lengths from the factory's cutting sheet, the swaged tine's mode ratios with its
  spring (5.8 .. 9 and 17.6 .. 28 x f0; modes 2 and 3 gone in tens of ms), the fundamental's Q from
  Shear's measurements (T60 ~11 s at C4, ~4 s at C6), the factory's stretch tuning (-20 c at A0 to
  +30 c at C8), a weak sideways polarisation 0.02 .. 0.3 Hz apart (the slow swirl); the tonebar a
  lossy mode far under the note, moving the tine (Muenster & Pfeifle).
- **Hammers:** a Hunt-Crossley contact with the tip of its zone (Shore 30/50/70/90, the wrapped
  maple core at the top) against the tine's place and speed as they are: 5-7 ms in the middle (6.4
  measured); a key struck again meets the moving tine. Each key's action is calibrated so that a
  mezzo-forte leaves the tip at 3 m/s from C3 up (the even touch: C3 swings ~3 mm, C6 ~0.5 mm), the
  bass's swing levelling at ~3 mm.
- **Pickup:** the flux a bell of the tip's height over the pole's edge, its derivative on the full
  tip motion every sample: soft notes nearly sines, harder ones barking (the bass first: E2's 2nd
  harmonic -19 dB under the fundamental at velocity 30, +9 dB over it at 120), the fundamental
  folding back and blooming as a hard bass note decays. Gaps 1.6 / 0.8 mm, the offsets as the
  factory voiced them; every key's gap, offset, strike, tuning and Q a little its own.
- **Dampers:** felt from below, its loss by register; landing it presses the tine a little off its rest (its leaf
  spring's 0.03 N in the bass to a fifth of it at the top, `PJ_TINEPIANO_FELT_N`: ~0.1 mm at E1, a faint step through
  the pickup some 30 dB under a released bass note), lifting it lets the tine go before the hammer arrives. The
  sustain pedal half way (CC 64 from 38 to 76, as the grand's, `PJ_TINEPIANO_HALFPEDAL`; 0: a switch at 64) leaves the
  felts on the tines, lighter: a released note dies slower, its push smaller.
- **Electronics:** the harp (1.4 kOhm, 0.65 H, the cable) into its load; the Peterson Suitcase by
  default (preamp, the stereo vibrato's lamps and CdS cells, the power amplifier's sagging rails,
  the 4 x 12 in cabinet), or the Stage straight out (`PJ_TINEPIANO_SUITCASE=0`); a trace of hum; in the Suitcase the
  unregulated supply's ripple at twice the mains (`PJ_TINEPIANO_RIPPLE`: ~83 dB under a fortissimo chord when idle,
  more as the rails sag; a tenth of it in the preamp) and the vibrato's lamp driver ticking at each edge of its square
  wave (`PJ_TINEPIANO_TICK`: its peak ~79 dB under a fortissimo chord, by the intensity).
- **Controls:** the mod wheel turns the Suitcase's vibrato up to full (with the Leslies it is their speed, fast from
  64); channel pressure deepens it too. The pitch wheel bends the whole harp (General MIDI's 2 semitones, a file's
  range read), as a stage piano does; a tine piano itself has no bend.
- **Knobs:** `PJ_TINEPIANO_VIB` (0.5; 0: off), `PJ_TINEPIANO_VIB_HZ` (4.5), `PJ_TINEPIANO_GAP`,
  `PJ_TINEPIANO_VOICING` (x the offsets: smaller is more bell), `PJ_TINEPIANO_WEAR` (1; 0: as the tables, 3:
  road-worn), `PJ_TINEPIANO_HUM`, `PJ_MAINS_HZ` (50), `PJ_TINEPIANO_REGULATE` (1: each key's strike line set at
  construction so its tip grows evenly from velocity 30 to an accent, a technician's regulation; 0: as built). Live: K3
  the vibrato's speed, K4 its intensity. The soft end (since 2026-12-05, `PJ_TINEPIANO_SOFTEVEN` 1; 0: as before):
  the neoprene tip's contact as Hertz's crossed cylinders (alpha 1.5, `PJ_TINEPIANO_ALPHA`; its stiffness kept at
  0.3 mm, `PJ_TINEPIANO_C0`), each key's strike line also set so its soft blows, velocity 8 .. 70, stay near the
  hammer speed's line (`PJ_TINEPIANO_EVEN`), and the key's law steeper under velocity 64 ((v/64)^1.85,
  `PJ_TINEPIANO_SOFTEXP`, `PJ_TINEPIANO_KNEE`; the slowest blow 0.02 m/s, `PJ_TINEPIANO_FLOOR`) so that the soft end
  keeps the General MIDI curve: every key E1..E7 at velocity 16, its level off the keyboard's trend 3.7 -> 2.5 dB sd.
  The regulation's search (~1 s) is kept in ~/.cache/pajupilli (tinepiano-*.bin).
- **Level:** each output trimmed after its electronics to the Suitcase's loudness in -play (refitted 2026-12-16 on
  Recordame and Caravan2: the Leslies had played 3-6 dB under, the combo 1-5, the DI 3), and all 1.4 dB up: the
  owner's "6 dB louder" for Recordame's Rhodes (-31.5 -> -25.5 LUFS, level with the bass). A level change goes there
  (`kTrimDb`), not into `src/levels_data.h`, whose trim drives the Leslies' and the combo's knees.
- **Not yet:** the tine against the pole or the damper at ff, the Mark I/II damper snap-back, a near-tuned
  tonebar (the classic ladder's picture), the 88's top section through its 4.7 nF. Left out on purpose: sympathetic
  ringing through the rail (a tine moves as a sine at its f0, and no other tine lies within f0/Q of it: the pickup's
  harmonics are electrical), the pickups' crosstalk (a neighbour's coil reads the tine nearly linearly at about
  -50 dB, in phase with the key's own fundamental: +0.05 dB). No oversampling: the pickup's bell is smooth, its
  harmonics above 24 kHz at most -94 dB (C8 fortissimo), far less below C7. About 1.3 % of a core for a held note.

### Electric piano 2 (the FM synth's E.PIANO 1)

`-inst electric-piano-2` (GM 6), A0 to C8 (`src/fmsynth.*`, research/electric_pianos.md section 6):
the six-operator FM synth's factory voice E.PIANO 1 (ROM1A voice 11), its 128 bytes from the factory bank,
played by the reverse-engineered FM synth engine's arithmetic (MSFA, as in Dexed): six operators in
algorithm 5 (1 <- 2 at 14:1, the tine's clank; 3 <- 4 and 5 <- 6 at 1:1, the bark, 6 feeding
back), the integer envelopes stepping every 64 samples, the output-level, velocity, rate- and
level-scaling tables, the measured detune, free-running phases (key sync off). Velocity works as
on an FM synth: mostly the timbre (a soft key nearly a sine, a hard one barking), the level only a few dB.

Unlike an FM synth, each key is a piano's unison: three whole FM synth voices from C3 up, two from C2, one
below (that one exactly the FM synth's), 1/7 Hz apart, each with its own output levels (+-0.4 dB) and
envelope speeds (+-3 %). The generators are struck together, as a piano's unison is (`PJ_DX_INPHASE` 1, since
2026-12-05: each operator's free-running phase drawn once for all of a key's generators, which then drift apart, each
by its own share of the spread, `PJ_DX_SPREADVAR` 0.35): the same key struck again keeps its level within ~4 dB (was
~6), neighbours' steps rms 2.8 -> 1.8 dB; their sum fades into the unison's beat over the seconds. Knobs:
`PJ_DX_ONE`/`PJ_DX_TWO` (36, 48: the lowest key with two, three), `PJ_DX_SPREAD` (1: x 1/7 Hz), `PJ_DX_VARY` (1; 0:
the generators alike), `PJ_DX_POLY` (32 notes). The line out passes a 12 Hz 2nd-order high-pass (`PJ_FMPIANO_HP`,
Hz; 0: none): the detuned pairs' sideband at 1-3 Hz, a slow swing 15-27 dB under the note, gone.
The sustain pedal holds; pitch bend +-2 semitones (a file's range read). The mod wheel brings the voice's own LFO
(5.6 Hz, from its bytes, as the FM synth computes it) to the pitch, +-50 c at full (`PJ_FMPIANO_WHEEL_C`; 0: none);
with the Leslies it is their speed.

### clavi (one maker D6, E7, C)

`-inst clavi` (the D6, GM 8), `clavi-late`, `clavi-early`, F1 to E6: the 60 strings of a
clavi, its pickups, its electronics and the pedals it was played through
(research/clavi.md):

- **The tangent:** a key's rubber tip strikes its string against an anvil and holds it there.
  The string's end moves 1 mm in the time the key's speed takes (0.7–3 ms) and stays; each
  speaking mode is driven by that end's motion. The low partials come out the same at any
  velocity (a sawtooth); above about 1/(π·τ) a faster key is brighter: the clavi's dynamics
  are mostly its brightness.
- **The knock:** the tip landing on the anvil strikes the frame (five resonances, 180 Hz to
  1.15 kHz); the frame moves the sounding strings' ends, and the knock is heard through them,
  about 10 dB under a loud high note's start.
- **Two directions of swing:** below E4, on most keys, the string also swings sideways, tuned
  a little apart and coupled to the up-and-down swing at the rubber tip. The two trade their
  energy: the note beats, 0.5 to 2 times a second, up to about 15 dB deep (the pickups hear
  the sideways swing 25 dB down).
- **Pressing a held key** harder stretches its string: up to 10 cents up, from the breath
  (pad pressure, joystick up; in a MIDI file, channel pressure).
- **The release:** the tip lets the whole string go (1.19 × the speaking length: three
  semitones lower). The vibration and the released bend, a pluck at the anvil, ring on it while
  the yarn damps them (the highs in about 30 ms, the dropped fundamental in about 0.2 s): the
  release "thunk" with its short downward drop. A key struck again while that rings clamps the
  swinging string: what swings on the speaking length goes on under the new stroke (the old note
  decays as it would, not cut off), and only the part beyond the anvil dies in the yarn.
- **Strings:** lengths estimated (0.82 m at F1 to 0.18 m at E6; only E3's 0.678 m is
  published); stiffness as measured on recordings of a D6 from E2 to D#4 (about 5e-5, half the
  published figure there) and as published in the bass and at the top; held notes ring 20 s at
  100 Hz, 8 s at 1 kHz.
- **Pickups:** the bridge pickup 4 cm from the tailpiece (bright, the bass fundamentals weak)
  and the centre one 18.5 to 6.5 cm (warm, its comb notches every 3–5 partials), each reading
  its strings' velocity, with a little of the magnet's nonlinearity. The air knob (K3) is the
  selector: centre, both in phase (the default), bridge, both out of phase (thin).
- **Tone switches:** the D6's four elements in series from the tone node to ground, each
  shorted until pressed (`tools/clavtone.py`: all 15 settings as exact filters). Their
  combinations make notches a simple cascade of filters would not. The brightness knob (K2) walks
  them: Soft, Medium, Medium+Treble (the default), Treble (the 1.6 kHz twang),
  Medium+Treble+Brilliant, Treble+Brilliant, Brilliant. The settings keep their levels, as on
  the instrument (up to 20 dB apart).
- **Electronics:**
  - the D6: the 1:15 transformer, stage 1's roll-off from 5 kHz, the tone switches, stage 2's
    soft clip (a loud chord colours, a single note hardly);
  - the E7: the same network fed from its lower source (12 k against 51 k): the switches shape
    the sound less (drier), stage 2 driven less hard;
  - the C: no transformer and no tone switches: two germanium stages, an uneven clip, a
    roll-off near 14 kHz.
- **Pedals:** a wah on the joystick across (centred: out; heel 450 Hz to toe 1.6 kHz, Q 5; in a
  MIDI file, pitch bend), and an envelope filter on K4 above its usual (the Mu-Tron's "wow":
  the band-pass opens with the attack and closes as the note dies, 300 Hz to 2.5 kHz).
- **Knobs:** hardness: the touch (key speed). For tests: `PJ_CLAV_TONE` (bits 1 Soft, 2 Medium,
  4 Treble, 8 Brilliant), `PJ_CLAV_PICKUP` (0–3), `PJ_CLAV_MUTE` (the mute slider),
  `PJ_CLAV_WAH` (0–1), `PJ_CLAV_ENV` (0–1), `PJ_CLAV_PRESS` (cents), `PJ_CLAV_KNOCK`,
  `PJ_CLAV_SIDE` (the share of bass keys that beat).
- **Fitted so far** (four recordings, 21 notes, `tools/pianofit.py`): the stiffness from E2 to
  D#4; the recorded D#3 is nearest the model's default setting (both pickups, Medium+Treble:
  8.6 dB rms over its first 16 partials), though its comb's first gap lies two partials lower.
- **Not yet:** the scale's lengths and pickup distances (the comb), the decays (the recordings'
  notes are short or effected), the yarn, the knock's resonances and the E7's level at its tone
  node are estimates; the tension's own pitch glide on a hard strike.
- **Cost:** about 1 % of a core for a note, about 6 % for busy playing.

### Ethnic and percussive (modes)

The GM ethnic (105–112) and percussive (113–120) families, each researched first
(`research/sitar_shamisen.md`, `banjo_koto.md`, `kalimba_fiddle.md`, `steelpan_taiko.md`,
`bells_blocks.md`), on one modal engine (`src/modal.*`, `src/modalinst.*`): `-inst sitar`, `banjo`,
`shamisen`, `koto`, `kalimba`, `fiddle`, `tinkle-bell`, `agogo`, `steel-drums`, `woodblock`, `taiko`,
`reverse-cymbal` (the bagpipe and shehnai are woodwinds; the synth drum is a circuit, the melodic tom a
set of roto-toms on the toms' heads: see the drums).
One voice is one instrument, its player giving the keys to strings, tines, note areas or bells.
A harder stroke is brighter where the hand or stick allows: the kalimba's nail slides off its tine
quicker ((127/v)^0.5 x 0.15 ms, `PJ_KALIMBA_SLIPVEL` 0: one release), the agogo's wooden tip touches
~0.15 ms, shorter the harder (`PJ_AGOGO_K`, 3e8; 3e9 the old ~0.05 ms, the same colour at every
velocity). The plucked four likewise (2026-12-05): a pick's let-go ~ its edge over the hand's speed, the koto's
ivory tsume 0.125 ms at velocity 96 (~0.095 at 127, 0.3 at 40; `PJ_KOTO_SLIP`, 0: 0.3 ms always, darker), the
banjo's, sitar's and shamisen's picks 0.2 ms at 96 (`PJ_PICK_SLIPVEL` 0: one release).
The banjo's strings change their tension as they swing (`PJ_BANJO_TENSION`, EA x, 0: none): stretched by their own
swing and by the bridge riding on the head through the 12.5 degree break angle (Politzer's "ring"), a hard
stroke starting sharp and settling as it dies (G3 at velocity 127 ~8 c sharp at 0.1 s, ~1 c by 0.3 s), every
string frequency-modulated by the bridge, the bridge pulled at twice the strings' frequencies.
The hands read from the part (2026-12-05; `PJ_PLUCK_WAYS`, `PJ_PLUCK_LEFTHAND` 0: every key one stroke): the
sitar's mizrab alternates da and ra (a stroke within 0.35 s of a da the other way, 2.5 dB lighter); a key 8 or
more lighter than the last stroke, within 0.2 s and 1-4 semitones of it on its string, is the left hand's
(krintan: a pull-off down, a hammer up); a soft key (45 or less) under a held one within a fifth lets the
meend back (`PJ_SITAR_MEEND_DOWN`). The shamisen's bachi strikes down, a quick lighter stroke after it on its
string or the next is the sukui (scooped up, lighter, no skin); a key within a whole tone of a held one, no
harder, after 0.1 s, is a suri (the finger slides); the left hand's hajiki (pull-off) and uchi (hammer) as
the sitar's; the bachi meets the skin as hard as the stroke (`PJ_SHAMISEN_TATAKI`: none at pp, a quarter to a
half of the first 30 ms at mf-f; `PJ_SHAMISEN_SKIN` its force x). The koto's plan marks the left hand's
ato-oshi (a key 1-2 semitones over a held one, on its string, lighter or a phrase's last: pressed up after the
pluck, `PJ_KOTO_ATO_S` 0.15 s) and oshi-hanashi (down to it: the press let go, `PJ_KOTO_HANASHI_S` 0.12 s);
`PJ_KOTO_INFLECT` 0: every note plucked.
A file's mod wheel (CC 1) is a vibrato of the left hand on the sitar, banjo, shamisen and koto, up from the note
and back, up to `PJ_MODAL_WHEEL` 40 cents at the full wheel (0: not read), eased in over a note's first 0.4 s.
The sitar in a piece is tuned to it (`PJ_SITAR_SA`, 1; the log says how): its Sa on the piece's tonic
where the strings reach it (A#2 .. E3 round the usual C#3), from F to A the tonic its Pa and Sa a
fifth under (A#2 .. D3); the strings are the same, their tension moved with the pitch; the 13 tarafs
on the piece's scale (major; minor with the raised 7th too) from the 7th under the high Sa up. With
no key known (`-note`, `-seq`) it is the C# sitar with the raga's tarafs.
In a raga (named, or read from the scale) its Sa is the raga's, whatever key the notes alone would suggest. From F to A
that Sa is the open main string (the strings' own Sa the raga's Pa), or in a raga without Pa the pancham string, the
chikari tuned up to it.

A raga's sitar has a left hand (`PJ_SITAR_RAGA`, 1; 0: every note a plain stroke; `sitarStrokes` in
`src/sing_hindustani.h`): the singer's gestures (meend, kan, andolan, khatka, murki) as pulls of the string, only ever up
from the fret and at most a fourth. A meend begun within 0.8 s of the stroke (`PJ_SITAR_CARRY`) goes on with it, so one
stroke carries several notes; later, or into an accented note, the string is struck again on the old pitch and pulled into
the new. A swing under the note is played from a lower fret. A taan's quick notes stay plain strokes. A channel with its
own pitch wheel, or that is no single line, is played as written. The log says how many notes went on how many strokes.

The bagpipe (a woodwind, GM 110) has its drones too: a key below the chanter (G4-A5) down to A1 is a
drone, a cylindrical pipe sounded by a single beating cane reed from the same bag, its tuning slide
set to that key (`src/drone.h`: a quarter-wave waveguide, the reed as a pressure-controlled
reflection, so the odd harmonics: the 3rd -10 dB, the 5th -15, the even ones -60), sounding while the
key is held; a pair (A2, A3) sits ~6 dB under the chanter (`PJ_DRONE_GAIN`). The drones are the piper's,
from the one bag, whatever voice the tune is on. A file whose bagpipe part has no key under the chanter
gets its drones all the same (A3 and A2, struck in half a beat before the tune and held to its end;
`PJ_BAGPIPE_DRONES` 0: none added). The chanter is tuned just against the drones' A, as pipers set it: low and
high G 16:9 (-4 c from equal temperament), B 9:8 (+4), C# 5:4 (-14), D 4:3 (-2), E 3:2 (+2), F# 5:3
(-16); the chromatic notes between keep equal temperament (`PJ_BAGPIPE_JUST` 0: all equal). The
calibration learns each note there and also counts a wandering player who holds it more than
`PJ_CAL_DEAFC` (15) cents off as breaking, and the bag's ear aims at the same scale
(`PJ_BAGPIPE_DEAF` 1: no ear). The pipes stand at A 440 Hz; `PJ_BAGPIPE_PITCH` (`highland` or `band`: 475, or an A
of 420 .. 500 Hz) builds chanter, reed and drones at another, `PJ_BAGPIPE_A` (over 200, up to 880 Hz) plays the 440 Hz
pipes faster or slower to reach it; with both set the first one counts.

- **The engine**: each vibrator is its lowest modes, each a damped oscillator stepped exactly
  (its free motion over a sample a matrix of four numbers), in two directions a hair apart. Strings
  push a bridge (tension × slope); the body's modes at the bridge move, and their acceleration
  drives every string back: the strings not played ring along. A stopped note is the string made
  again at its shorter length (frequencies, mass, bridge force, obstacles); let go on a banjo or a
  shamisen, the lifting finger stops it (25 /s) and 0.12 s later it is open and free again, ringing
  in sympathy (the shamisen's first string at its sawari; `PJ_MODAL_LIFT`, 0: damped and stopped
  until plucked again, as before 2026-12-03). A bend or a pressed
  string retunes it adiabatically (energy / frequency kept), so a bend neither pumps energy in nor
  loses it.
- **Contact**: an obstacle under a string's end (a sitar's jawari, a shamisen's sawari) is a few
  linear contact patches solved with each step in closed form (van Walstijn, Bridges & Mehes 2016's
  tanpura scheme), stable at a bone bridge's ~1e8 N/m. The jawari's curve is the measured 0.6 m⁻¹:
  the buzz blooms ~0.3 s after the stroke (the centroid from ~1 to ~2.6 kHz) and fades over seconds.
- **Mallets** (sticks, bachi, clapper, rubber tips) are masses on a Hertz contact (F = K c^1.5),
  solved with the step by Newton (an explicit contact rang up on a light bell).
- **Sitar**: Ma (F#3) and jod as melody strings, under them the pancham (G#2) and the kharaj (C#2) for the low
  register (both also drones), and two chikari (in the gaps: one sweep
  after a loud stroke left to ring for 0.45 s; in a jhala, from the fourth of even strokes 0.26–0.8 s apart
  at velocity 75 and up on average, one or three between the strokes, `PJ_SITAR_JHALA` their loudness, 0 for none; in
  a raga's alap a light sweep marks a stroke left to ring for 1.2 s, and one more after 2.4 s, `PJ_SITAR_ALAP`), 13 tarafs ringing in sympathy; a soft key above a held one within a fifth is a meend
  (the string pulled along its fret), the joystick pulls it up to a fourth. **Banjo**: a Deering
  Eagle II as Woodhouse, Politzer & Mansour measured it, the light bridge on the Mylar head (the
  500–800 Hz formant; it is loud and dies fast). **Shamisen**: silk strings, the first buzzing on
  the sawari, the skin's measured modes (Kokubun), the bachi meeting the skin a moment after the
  string. **Koto**: 13 strings at 147 N tuned by their bridges (ji), notes between pressed behind
  the bridge (oshide); the kiri body's modes (Coaldrake). Live, the ji stand in hirajōshi on D.
  With `-play` the player reads its part first and sets the ji for the piece, so most notes fall
  on open strings; a part wider than 13 strings gets a pentatonic through its range with the
  scale's other notes pressed, and the ji move again only at breaths, where the music leaves the
  set (`src/kotoplan.cc`, `research/koto_expressive.md`). It tunes by ear, as the organ's
  `jyrki-spectral`: the ji placed string against string by the clearest beat (partials
  coinciding up to the 4th: octaves, fifths and fourths pure, as Ando measured players tune; the
  thirds come out Pythagorean, the high octaves a little stretched by the strings' stiffness); a
  string no such beat reaches set "by sense", a narrow 90 c semitone (hirajōshi's two), the whole
  centred on the band's pitch and nudged by it in play; a press set anew each pluck against all
  that sounds. The part is fingered as it is read: the thumb's tsume (4 cm from the fixed bridge,
  pushing the string away, flatter) for the line, the index (3 cm) and middle (2.2 cm, the
  brightest) pulling toward the player, steeper; a chord's top note the thumb's and its lowest the
  middle's, a fast run up the index alone through the strings, down the thumb, a repeated note
  thumb and index in turn, a broken chord middle-index-thumb; a bass note under the right hand the
  left hand's bare finger (10 cm in, soft and round) when no press needs it; each stroke resting on
  the next string, stopping it. A press is made before the pluck when the left hand has the time (the
  note starts at pitch), else it scoops in; the pressing finger damps each partial by how much it
  swings where the finger is. Knobs: `PJ_KOTO_PLAN=0` (hirajōshi throughout), `PJ_KOTO_JI=0`
  (equal temperament), `PJ_KOTO_JI_LIM` (12 c), `PJ_KOTO_LEAN` (1), `PJ_KOTO_PRESS_EARLY`
  (0.1 s), `PJ_KOTO_PRESS_DAMP` (4 /s), `PJ_KOTO_PRESS_AT` (0.12 m), `PJ_KOTO_TUNE_ORDER` (4:
  the highest partial tuned by; 5 lets thirds be tuned just), `PJ_KOTO_SEMI` (90 c),
  `PJ_KOTO_FINGERS=0` (one stroke for every note), `PJ_KOTO_REST` (0.6: the rest stroke takes
  from the next string as a re-pluck does, by each partial's swing where the tsume lands),
  `PJ_KOTO_LOW` (0.35: the body's modes under 100 Hz, x), `PJ_KOTO_JI_END=0` (the body fed at
  the fixed bridge by the pick, as before: the whole pull thumps it; by default at the ji), `PJ_KOTO_LOG` (the plan's moves, the
  tuner's steps and each pluck). **Kalimba**: tines with the measured 1 : 5.9 overtone, over a ~400 Hz box,
  pressed slowly and let go by the nail. **Fiddle**: bowed **waveguide** strings (two delay
  lines split at the bow, the stick-slip table where they meet, as STK's), whose bridge force
  drives the violin body's measured modes (A0, CBR, B1−, B1+, the bridge hill); a modal string
  under a bow needs modes that turn too far in one sample for the friction's solve.
- **Tinkle bell**: from C5 up a small English handbell (1 : 3 : 4.8 : 5.4 …, doublets); below C5 (down to C3) a tuned church bell, its partials relative to the strike note 0.5 (hum) : 1 (prime) : 1.2 (the minor-third tierce) : 1.5 : 2 (nominal) : 2.5 : 2.67 : 3 : 4, struck once by a soft felt hammer much lighter than the bell (no click: the strike blooms). **Agogo**: conical
  iron shells, nine partials as measured on a recorded pair of agogos (2.0, 2.25, 2.55, 3.73, 5.12 ...
  times the note, the same at every pitch; research/triangle_cowbell.md 3), the oval mouth splitting
  each pair. **Steel drums**: one
  note area per key on one pan (they ring in sympathy), modes at 1, 2, 4× coupled as Monteil,
  Thomas & Touzé measured: the octave takes the energy within ~20 ms (the pan's bloom). The
  tenor C4–F#6; under it E3–B3 on a lower pan (a double second's notes, as measured: larger,
  a softer stick); keys under E3 folded up by octaves.
  **Woodblock**: the lip and its cavity (1 : 1.15), decaying in tens of ms, struck by a stick in contact ~0.5 ms (a quieter click). **Taiko**: the
  nagado-daiko's measured modes, the lowest split by the two heads through the air, a hard hit
  stretching the head (measured: ~+20 c at velocity 100-127, settled in ~60 ms; `PJ_TAIKO_RECIPE=1` the
  two lowest modes' decays in the research note's order, 2.5 and 1.35 s, off); its stick, the bachi, a heavy oak one
  (`PJ_TAIKO_BACHI`, 0.32 kg; `PJ_TAIKO_K`, 2.7e7, its hardness on the hide), heard in the skin's upper modes
  (`PJ_TAIKO_SLAP`, 1.35) and in the wood itself (`PJ_TAIKO_STICK`, 25; twice as much is 6 dB more), the level
  `PJ_TAIKO_DB` (-5.5: as loud as without the stick; 0.17, 3e6, 0 and 0: no stick). Strokes on one key fall
  on one skin, moving or not (`PJ_TAIKO_SAME` 0: each on a drum of its own). **Reverse cymbal** (allowed
  to be non-physical): the kit's own 16 in crash (src/cymbal.h) struck with the shoulder on its edge at
  three stick speeds (velocities 40, 88, 127), rendered once (kept in ~/.cache/pajupilli) and played
  backwards in stereo, its swell faster for higher keys; velocity blends the strokes (a harder one swells
  brighter: the last second's centroid ~5.2 kHz at 40, ~8 kHz at 127), the level as before. A note-off lets
  the swell go over 80 ms (`PJ_REVCYM_REL`, s; 0 cut), and a new note lets the one sounding go so: two at
  once. `PJ_REVCYM_CRASH=0`: the old modal bank, mono, one stroke.
- Levels: their raw loudness spans 50 dB; each is set to the common loudness, the struck ones
  held down so the hardest hit peaks near full scale. `make test`: no blow-ups, NaN recovery,
  real time (the sitar ~0.6 µs per sample, the rest 0.04–0.35), and the pitched ones in tune
  (within ~7 c on three notes).

### Vibraphone

`-inst vibraphone` (GM 12), F3 to F6: a one mallet maker M55 on the modal engine (research/vibraphone.md).

- **Bars:** 37 aluminium bars, each its bending modes (tuned 1 : 4 : 10 in the low register by the
  arch underneath; only the fundamental tuned from G#5 up), a torsion and a lateral mode. Alone, a
  low bar rings about 25 s.
- **Resonators:** under each bar a closed tube tuned 5 cents below it (each cut its own, ±3 c;
  `PJ_VIB_TUBESPREAD`), its air a mode of its own,
  coupled to the bar's fundamental by a spring (the engine's linear coupling). Open, the tube takes
  most of the fundamental's energy and radiates it: louder, and a low note rings about 4.5 s
  instead of 23.
- **Fan:** discs on a shaft over the tubes' mouths open and close the coupling twice a turn: the
  tremolo is the tube coupling coming and going, not a volume knob (a low tube cannot empty
  quickly: at fast speeds the low notes pulse less). K4 switches the motor on and sets the depth
  (off: the discs left open), K5 its speed (0.7–5 Hz).
- **Mallets and damper:** yarn mallets (22 g) on a stiffening contact, as Mike Balter's Pro Vibe
  series (`PJ_VIB_MALLET`): 24 (red, soft), 23 (blue, the default), 22 (green), 21 (yellow, hard),
  25 (silver "jazz", very hard: firm from the first touch; `-inst vibraphone-25r`); all but the
  softest made hard enough for the "blium", a bright start that turns at once into the tone. Each
  mallet hardens gradually with the velocity (a soft stroke on the yarn alone, a hard one through
  to the core: 0.75x at the softest, 1.35x at 127, `PJ_VIB_VELHARD`); the stroke's speed ~
  velocity^1.2 keeps ~30 dB from 16 to 127 (the default; 24 dB with the #25) from F3 to D5; above,
  the softest strokes fall away (at 16: F#5 ~20 dB, B5-F6 ~35-40 dB under the middle, 2026-12-05,
  weaknesses.md 2.10), and at 127 the lowest keys stand ~10 dB over the rest. The bar hangs on cords
  at its fundamental's nodes, which damp its overtones (x0.2 of a free bar's ring, `PJ_VIB_SUPPORT`):
  the highs fall ~22 dB against the note in the first 0.3 s while the tube carries the fundamental
  on; and its dense high modes (~6-16 kHz, 0.1-0.2 s) add the hardest strokes' sparkle. A released
  key is damped by the felt bar in ~0.3 s unless the pedal is down.
- **Cost:** about 1 % of a core with every bar ringing.

### Classical guitar

`-inst nylon-guitar` (GM 25; `research/guitars.md`, `src/guitar.cc`): the first of the guitars, the
classical guitar with nylon strings. E2–B5; notes outside are moved in by octaves.
The pitch wheel pushes the highest fretted note picked, up only (a finger cannot pull a string
flat; the wheel's down half is not followed), as on the steel-string; open strings stay
(`PJ_NYLON_BEND` 0: the wheel not answered, as before 2026-12-03).

- **Strings:** six, each swinging in two directions (towards the top plate and along it), fretted
  by shortening. All six end on one bridge: the strings not played ring along with what is.
- **Body:** the air in the box breathing through the soundhole (near 100 Hz), the top's first
  resonance (near 200), the back's, and some twenty more up to 3 kHz, each a mass under the bridge.
  Towards the top the bridge gives readily (loud, soon over); along it, little (quiet, ringing on):
  a note's two-stage decay, set by how the string is plucked.
- **Pluck:** a finger takes the string, pulls it aside and lets it go, first off the flesh (wide,
  slow: round), then off the nail's edge (narrow, quick: bright). Picking is the guitar's own
  voice, and velocity is its colour as much as its loudness: soft, the flesh alone (dark, round,
  intimate); from the middle up a little nail and then more (crisp, woody); at the hardest the
  nail knocks on the string as it takes it (the clack: more upper middle, never metallic).
  A string swings itself off the soft pad within half its own period (`PJ_NYLON_FOLLOW`, 0.5; 0: 2.2 ms whatever the note,
  as before 2026-12-31): so a soft high note keeps its fundamental (E5 at velocity 20: 20 dB more of it) and a tremolo's
  notes come out alike. Off the nail's edge within a quarter of it (`PJ_NYLON_NAILFOLLOW`, 0.25; 0: not).
  Landing on a string that still sounds, the fingertip brakes its motion, the high partials the most (`PJ_NYLON_LAND`, 1; 0: an
  even 13 dB), and each slip off the finger is three leaky integrators in a row, without the spectral nulls of a half cosine
  (`PJ_NYLON_SMOOTH`, their time over the slip's, 0.14; 0: the half cosine): so no stray high tones, others at every stroke.
- **A tremolo** (the same note on one string again within 0.17 s, or 0.32 s round the thumb's bass) is played by the ring
  finger, the middle and the index in turn, each its own: the index round, on the flesh, further from the bridge and a few
  milliseconds late; the middle the strongest; the ring finger nail first, nearer the bridge, bright. Each finger's strength
  drifts slowly by itself. `PJ_GUITAR_TREMOLO` (x their differences, 1; 0: the ring and the middle alone, as before).
  Four notes after each bass, not three, are flamenco's tremolo: the index first, then ring, middle and index; the round
  before tells which it is, whatever the piece (`PJ_GUITAR_TREMOLO4`, 1; 0: the ring finger first there too).
- **A quick scale** (steps within 0.2 s of each other, on one string or the next) is the index and the middle in strict turn,
  on every string, with the same characters, a little milder; a slurred note is the left hand's and takes no finger's turn.
  Arpeggios keep the thumb, index, middle and ring on their strings. `PJ_GUITAR_SCALEHAND` (x their differences, 0.8; 0: the
  nearest free finger, mostly the ring and the middle, as before).
- **The guitarist:** chooses a string and a fret for every note (near the left hand, low on the
  neck, open where it can be, a chord's notes on different strings); notes that come together are
  one gesture, the thumb on the bass (a rest stroke) and the fingers after it a few milliseconds
  apart. Velocity is how deep the pull and how much nail; the brightness knob moves the hand along
  the string. A key let go damps its string; the sustain pedal lets everything ring.
- **Vibrato:** when nothing else is happening, the left hand warms a held note: the finger pushes
  the string up along its fret and lets it back, about five times a second, so the pitch rises
  some cents and returns. It comes in after 0.6 s of the note with nothing new played (0.45 s when
  the music has been busy; 0.9 s and slower when it has been slow). Mostly on the B and G strings
  from the fifth fret up, never on an open string; a note that comes alone after a pause is taken
  where vibrato is easy and always gets it. In a MIDI file the guitarist listens to the band as
  well: another part's note near his own (within an octave and a half or so) counts as something
  happening. `PJ_GUITAR_VIBRATO` (0: none).
- **Mending the tuning:** with nothing else to do he pulls notes up towards their pure places
  (a finger can only raise a note, and not on an open string). In a minor chord, known by its
  root and minor third sounding on the guitar or in what the band has just played: the minor
  third 13 cents, the minor seventh 17, the major seventh 11, the major thirteenth 18. In a major
  chord: the ninth 4.
  The thirds, fifths and sevenths of major and dominant chords stay as fretted. `PJ_GUITAR_PULL`.
- **The jazz guitarist's hands on the other guitars** (research/jazz_guitar.md 13.12): an up stroke as loud as a down stroke, darker
  (`PJ_GUITAR_UP`; 0: before), the pick stopping a string it touches (`PJ_GUITAR_PICKHOLD`), a key let go under fingers
  (`PJ_GUITAR_LETGO`), the clean and the steel guitar's unplayed strings covered beside a line (`PJ_EGTR_IDLE`, `PJ_STEEL_LINEIDLE`, 1/s); with `-play`, slurs, half
  steps slid by one finger, slides and chromatic glides in single lines (`PJ_GUITAR_JOINS`).
- **A string band.** When the banjo and the fiddle have a tenth of the notes or more (with the acoustic guitars a
  quarter, hardly any orchestra, brass or distortion guitar), the band plays in the small hall
  (`PJ_STRINGBAND_ROOM`: 1; 0 the hall; 2 the studio; `-room` wins). Without drums it is bluegrass, and the guitars
  keep the plain picking, as `PJ_GUITAR_HANDS=0` (`PJ_GUITAR_BLUEGRASS=0`: the hand there too).
- **How freely, the director says** (`src/freeplan.h`): a share of a piece's fours of bars is played freely (the guitars' left-hand
  joins, the banjo's leaning phrase ends), the rest picked as written, the first plainly; everyone has the same ones.
  `PJ_DIRECTOR_FREE`: the share, 0 all normal .. 1 all free (0.5 in bluegrass, 1 elsewhere; not the jazz guitar).
- **The banjo's time** (a string band, a part on the grid; `src/banjoplan.h`, research/banjo_koto.md 4b): thumb on the beat, fingers behind it,
  late upbeats in rolls, melodic lines laid back, clawhammer's loping pair, late pinches; endings 15, 20, 25-35 ms late where the director
  is free. `PJ_BANJO_TIME` scales it (0: as before, the rule below), `PJ_BANJO_END` the endings, `PJ_BANJO_DEBUG=1` prints the strokes.
- **The banjo's left hand** (a string band; src/banjoplan.h): hammer-ons, pull-offs and slides planned for the file's close notes on one string,
  `PJ_BANJO_SLUR` scales how often (0: none), `PJ_BANJO_HAMMER`, `PJ_BANJO_PULL` their force. Pull-offs leave 5-10 ms late, at a cadence 15-25.
- **The bassist's left hand** (double bass, fingered and picked electric; a blues or jazz, a part on the grid; src/bassplan.h): half steps slid in, the
  minor third into the major (blues), slurred steps, falls; a blues's notes short in a shuffle and 8 ms late. `PJ_BASS_ORN` (0: none), `PJ_BASS_SLURS`,
  `PJ_BLUES_SHORT` x, `PJ_BLUES_BACK` ms, `PJ_BASS_ORN_STYLE` 0/1/2 (tests).
- **The band on its stage** (bluegrass; src/bandlife.h): called in words (src/bandwords.h, puhuja's voice) where a solo is
  ending, in its last two bars and over before the next begins: the next one's name, "last time!" before the last solo, once perhaps "take it home!"; "pick it!", "go on!", "one more
  time!" at an eight inside a long one; "take it home!" before the last four bars (within 10 s of the end); unison "hey!"s, a whoop after the last note. A cue (a name, "last time", "one more time",
  "take it home") has no cheer within `PJ_BAND_SPACE` s of it. One foot or several on the beat, hands on
  2 and 4, or the hands of one whose part rests on the body of their instrument (in a stretch of their own a groove: 1 the fist, 2 the fingers or knuckles, 3 the palm,
  4-and the fingers rolled, at times for four bars another beat: palm-palm-palm-palm, fist-palm-palm-palm ...; four bars are enough; softly in a pause or under one foot, fingers or knuckles on 2 and 4, when the rest is short): one after another, each for 32 bars if there is room (at least 16), with
  pauses of eight bars between some; the hands last, to four bars (slow: two) before the end. Who leads: bar by bar, the loudest part of single notes.
  `PJ_BAND_LIFE` 1 (0: none; 2: alone), `PJ_BAND_STOMP`, `PJ_BAND_SHOUT`, `PJ_BAND_WORDS`, `PJ_BAND_CLAP` and `PJ_BAND_TAP` dB, `PJ_BAND_CALLS` x how often,
  `PJ_BAND_REST` x how many pauses, `PJ_BAND_SPACE` s between calls, `PJ_BAND_DEBUG=1` prints the plan; the voice: `PJ_CALL_PRESS` 1.5, `PJ_CALL_ADDUCT` 0.85, `PJ_CALL_OPEN` 0.05, `PJ_CALL_PITCH` st.
- **The banjo's phrases** (elsewhere, not in pop, a part on the grid): the first stroke 10 ms early (`PJ_BANJO_EARLY`), the last
  5 to 10 ms late (`PJ_BANJO_LATE` 5, more before a silence), their neighbours 0.3 as far. `PJ_BANJO_PHRASE` scales it
  (0: none).
- **The right hand** (`src/handplan.h`, with `-play`; research/jazz_guitar.md 13.13): the guitarist reads beforehand whether a part is strummed,
  plucked by the fingers or played with a pick (nylon always bare; muted and driven always the pick; steel and clean by the bar).
  Plucking, the thumb has its own force and the index, middle, ring and little finger their own strength, width, place and evenness,
  by 1-2 dB. Strumming, the pattern is formed from the file's strokes: ways by the pendulum, weights, speeds, strings
  left ringing on light ups and a few ghost strokes by its kind (folk, skank, four to the bar, bass and chord, waltz, sixteenths, ballad, all
  down). It prints what it found. `PJ_GUITAR_HANDS` (0: before; 2: steel and clean always bare; 3: always the pick), `PJ_GUITAR_PATTERN`,
  `PJ_GUITAR_FINGERS`, `PJ_GUITAR_THUMB`, `PJ_GUITAR_GHOST` (each x; 0: none), `PJ_GUITAR_UPSTRUM`, `PJ_GUITAR_UPNYLON` (dB),
  `PJ_GUITAR_HANDSDEBUG=1` (the bars).
- **Strumming:** three or more strings sounded within 60 ms one after another across the guitar
  (or five or six at once) put the right hand into strumming, and it stays there while such
  chords keep coming. The strings are then caught by a hand passing over them above the soundhole,
  not taken first, so what they still sounded rings into the new stroke. The hand crosses the
  strings at a nearly constant speed however loud the chord is meant (`PJ_GUITAR_STRUMSPEED`,
  1.4 m/s: 7.5 ms from string to string); velocity is how deep the nails reach. Down is the backs
  of the fingers, the bass strings fullest; up is the fingertip's pad, rounder and darker still.
  Flesh and nail together are broad and soft on the string: a strum is warm, thick and velvety,
  and never has the hard nail's sound or its knock however loud (a nail is curved: picking meets
  its stiff hollow side and edge, strumming its rounded back, which flexes). A down stroke hardly
  disturbs what the strings still sound; an up stroke's pad lies on them a moment and takes some
  of it. Chords that come all at once have no direction of their own: the hand swings down and up
  like a pendulum whether it touches the strings or not (a chord one swing after the last goes
  the other way, two swings after the same way again), and with the song's beat known a chord on
  a beat is most often down, on the bar's first beat nearly always; where the last bar's pattern
  was clear there is a small pull towards playing this bar the same way (`PJ_GUITAR_STRUMBAR`).
  It prints `down` or `up` for every strum it finds.
- **The same note again:** never plucked the same way twice. A note louder than the last is a
  rest stroke nearer the bridge, a softer one is taken nearer the fingerboard on more flesh, even
  ones alternate fingers and wander along the string (further when slow, hardly in a fast run),
  equally loud unless the velocities say otherwise.
- A first form from the literature's numbers: not yet fitted to recordings, no fret buzz (the
  left hand's slides and joins, and the harmonics over the top fret, are the guitars' shared
  player's, below). The ring was lengthened by ear (`PJ_GUITAR_RING`; `PJ_GUITAR_RING23` for the first
  and second overtones, `PJ_GUITAR_RING45` for the third and fourth, lengthened less). 0.9 % of a core.

#### The tuning and the capo (every guitar)

With `-play` the director chooses each guitar part's tuning and capo once for the piece (`src/gtrtune.h`,
`research/guitar_tuning_capo.md`): standard; half a step down; drop D; drop C# (drop D half a step down); DADGAD; open G,
D or E; and a capo at fret 0-7 on any of them. Never retuned in the middle of a piece. It prints one line a part, e.g.
`guitar 1: steel-guitar tuned: capo 1, the D shapes; 22 % of the notes on open strings, was 3 % [both: capo 1 | spectral:
DADGAD, capo 1 | heuristic: standard]`.
- **How it chooses:** the priors (the effort of each change; the instrument: the jazz archtop and the driven guitars hardly
  ever, nylon no open tunings; the style: jazz standard, rock drop D and half down, folk, pop and bluegrass a capo, blues and
  slide the open tunings; the key and its mode: a capo onto the C, D, E, G, A shapes, DADGAD and drop D on D; the mood: dark and
  slow lower, bright and quick a capo up; the complexity: chromatic or key-changing pieces standard), and the evidence: the
  whole piece's sounding pitch classes against the open strings and their low partials (clashes counted against), and the part
  on the strings (notes folded under the lowest string, the share on open strings, the slurs within a position, the reach and
  the shifts). A change must win clearly.
- **The strings as tuned:** each at its new tension (x the square of its pitch ratio), its inharmonicity the other way, its
  losses kept where they were in frequency; a slacker string swings wider under the same hand. A capo shortens every string
  (the fret numbers count from it) and its padded bar ends the open strings, a little lossier than the nut.
- A drop-D part's low D sounds in its octave (it was folded up). A part best in standard without a capo renders exactly as before.
- Knobs: `PJ_GTR_TUNING` (auto; standard, halfdown, dropd, dropcs, dadgad, openg, opend, opene: forced, also with `-inst`),
  `PJ_GTR_CAPO` (auto; 0-7), `PJ_GTR_RULE` (both; spectral, heuristic: one rule alone), `PJ_GTR_MARGIN` (0.4: how clearly a
  change must win), `PJ_GTR_CAPOLOSS` (1.1: the capo's bar x a fret's loss), `PJ_GTR_DEBUG` 1 (the best ten candidates, each
  term), `PJ_GTR_CHOOSEONLY` 1 (print the choice and stop: `tools/gtrtune_survey.py`). Guitar harmonics (GM 32) stay standard.

#### The electric basses' tuning (GM 34-38)

With `-play` the director chooses each electric bass part's tuning once for the piece, as the guitars' (`src/basstune.h`;
weaknesses.md 8, "Nothing below E1": a key under E1 used to leap an octave up mid-line). The finger, pick, fretless and both
slap basses. It prints one line a part, e.g. `bass 1: electric-bass tuned: drop D (D1 A1 D2 G2) (D1/D#1 rare, 2 times (0.4 %
of 557): the E string tuned down, drop D)`.
- **The tunings:** standard E1 A1 D2 G2; drop D (the E string slackened to D1); the five-string (a low B0 string under the
  four). Never retuned within a piece.
- **How it chooses:** notes under D1 (C#1, C1, B0): the five-string. Only D1 and D#1: the five-string in a pop part or on the
  active slap bass (GM 38), drop D in a rock part, otherwise drop D when they are rare (10 % of the part's notes or fewer) and
  the five-string when they are frequent. Nothing under E1: standard, and the piece renders exactly as before (byte-identical).
  Notes still under the chosen bass's lowest string (under B0) fold up by octaves, and the compass line says so.
- **The strings as tuned:** drop D is the same E string at 0.79 of its tension: its inharmonicity up, its internal damping
  down with its pitch, its losses above the fundamental kept where they were in frequency, and the same hand's stroke swings
  it 12 % wider. The five-string's B is its own string: a .130 at 34 in., 147 N, its stiffness, losses, steel under the
  pickups, a little more height over the frets and the pole pieces; the other four
  as on the four-string.
- **The stretch (on a retuned bass):** a swinging string is longer, its tension higher (its steel core's E A, ~40 % of the
  gauge), so a hard stroke starts sharp and glides down as the string quiets; as 1 / T^2, a slacker string glides more. Each
  player tuned his strings by ear with his own mezzo-forte stroke (the fundamental's swing he tunes by: finger 2.4 mm, pick 1.0,
  slap thumb 3.25 (`PJ_SLAP_TUNEMM`), fretless 2.3), so such a note sits at its pitch after its attack (within 6 c, measured 0.5-1.5 s after a
  v80 stroke), a hard one (v120) starts 28-38 c sharp, a soft one (v50) sits 5-11 c flat. On the standard-tuned basses it is off (as heard
  and approved).
- Knobs: `PJ_EBASS_TUNING` (auto; standard, dropd, five: forced, also with `-inst`, where `-note 23` then plays the low B),
  `PJ_EBASS_STRETCH` (-1: on a retuned bass only; 1 every electric bass; 0 none), `PJ_EBASS_STRETCHX` (x the cores' E A, 1),
  `PJ_EBASS_TUNEMM` (x each player's tuning swing, 1). `PJ_GTR_CHOOSEONLY` 1 prints the basses' choices too. Test group
  `bass_tunings`.

### Electric guitars (clean, muted, overdriven, distortion)

`-inst steel-guitar` (GM 26; `research/steel_guitar.md`, `research/steel_guitar_build.md`,
`src/guitar.cc` `steelGuitar()`): the steel-string acoustic, a dreadnought with phosphor-bronze
12-53 strings, flatpicked. The same strings-on-a-bridge model as the nylon guitar with:

- **The strings:** twice the nylon's tension and far less loss, 96 modes each to 10 kHz. Measured
  on open strings: the overtones' loss rises about linearly with frequency (3 to 8 dB/s per kHz),
  and at 3 kHz a note still takes 2 to 3.5 s to fall 60 dB.
- **The body:** the air and top resonances at 98, 183 and 204 Hz, two dipoles that radiate little,
  then plate resonances to 10 kHz with masses set to the measured mean bridge mobility. Nothing
  is measured above 3.6 kHz; the plates simply go on.
- **The pick:** the electric guitars' pick, 10 to 13 cm from the saddle, a strum over the
  soundhole, with its own click (a burst of noise as the string leaves the edge, a rattle over
  the wrap on the four wound strings; `PJ_STEEL_CLICK`).
- **The hands:** a strum takes 5.5 ms a string over six strings and 8.6 ms over three; the key's
  release stops the string, open or fretted; while strumming it is only eased off.

Not built yet: the 12-string. Knobs:
`PJ_STEEL_LOSS`, `PJ_STEEL_LOSSHIGH`, `PJ_STEEL_BODYMASS`, `PJ_STEEL_BODY` (1: an OM),
`PJ_STEEL_RADHIGH`, `PJ_STEEL_OUT`.

`-inst clean-guitar` (GM 28), `-inst muted-guitar` (GM 29), `-inst overdriven-guitar` (GM 30) and
`-inst distortion-guitar` (GM 31; `research/electric_guitars.md`, `research/distortion_guitar.md`,
`src/guitar.cc`, `src/guitaramp.cc`): a three-pickup solid-body played with a pick into a clean clean 2x12 combo;
the muted one is the same guitar with the picking hand's palm on the strings and a compressor in
front of the amp; the overdriven one a twin-humbucker solid-body's bridge humbucker through a compressor into a
British crunch stack at crunch; the distortion one the same twin-humbucker solid-body into a high-gain amp's
overdrive channel, gated, and a closed 4×12 of 60 W British speakers. The same six strings and guitarist as the
classical guitar, in steel, heard through pickups; the amp is a module of its own after the jack.
- **The strings:** 10–46 on 648 mm, tensions from the maker's chart, the plain G the most
  inharmonic; up to 96 modes (8 kHz on the low E). They ring 14 s on the low E, 5 s on the high
  one (not yet fitted to recordings: `PJ_EGTR_LOSS`, `PJ_EGTR_LOSSHIGH`). Each string's two
  directions of swing are a little askew (`PJ_EGTR_TILT`, 0.35 rad, each mode its own) and a
  little apart in pitch (`PJ_EGTR_SPLIT`): a pick throws the string mostly along the top, the
  pickup hears what lies towards it, and the two beat slowly: the note blooms and breathes.
- **The neck:** two resonances under the strings' ends (`PJ_EGTR_DEADHZ`, 212 Hz; `PJ_EGTR_NECK`):
  a dead spot, G#3 losing ~10 dB more in its first 0.4 s than its neighbours. The body is still
  and adds nothing of its own.
- **The pick:** a 0.8 mm edge pushing the string 0.1–3 mm aside (the velocity) over a millisecond
  and letting it slip off in 0.15 ms, ~10 cm from the saddle (a hard stroke nearer the bridge;
  the brightness knob moves it); it passes, so what the string was sounding goes on. Single notes
  are picked down and up in turn while they come within 0.3 s, down after a rest; an up stroke a
  little lighter, the other way across the string. Chords are one sweep (6 ms a string,
  `PJ_EGTR_STRUMSPEED`), down or up as the strumming hand swings.
- **The pickups:** measured positions on a three-pickup solid-body (the bridge pickup slanted, 38–49 mm from
  the saddle; middle ~100; neck ~158): each hears the string where it stands, so each has its
  comb (on the open low E the neck pickup is deaf to the 4th harmonic, the bridge one to the
  13th), over the field's width (`PJ_EGTR_WIDTH`, a 6 mm Gaussian), through the magnet's field
  (the on-axis field of its pole piece: a string swinging close grows an even harmonic), each
  string in proportion to the steel in its section (otherwise the thin plain strings would be
  loudest: `PJ_EGTR_STEELEXP`). The five-way selector (`PJ_EGTR_PICKUP` 1 bridge … 5 neck; 4,
  middle + neck, the in-between "quack", for GM 28; 2, bridge + middle, for GM 29): two pickups
  together are two sources in parallel. 0.15–0.25 V peaks per note, ~0.5 V for a hard strum. `PJ_EGTR_DI=1`: the pickups' EMF
  itself, without the amp.
- **The palm** (GM 29): the side of the picking hand lies across all six strings 8–16 mm from the
  saddle as each stroke is picked, a lossy patch 12 mm wide: each mode loses in proportion to how
  much it moves under the hand, up to 30 times what the fundamental loses (soft flesh takes only
  so much; `PJ_EGTR_PALMSAT`). Matched to FluidR3's recorded palm-muted guitar (the first
  version, from an estimate, was 3–5 times too muted): the fundamental to −30 dB in about 0.25 s
  (`PJ_EGTR_PALM`, 5/s on an open string's fundamental), the 2nd harmonic in 0.1–0.16 s, the 4th
  in 50–60 ms, the 8th in 12–25 ms. The harder the stroke the lighter the palm lies and the nearer
  the saddle (1.4 times at the softest, 0.35 at the hardest: at velocity 127 the fundamental rings
  0.5–0.75 s, at 40 about 0.25 s), and one stroke in six it rests lighter by itself; never twice the same;
  the pick nearer the bridge (~6 cm); the strings not played do not ring along; a released note
  let go more gently than on the clean guitar (`PJ_EGTR_MUTEDRELEASE`, 25/s), the palm already
  on it. Its level is set so its strokes are as loud as the clean guitar's over 100 ms (the usual
  one-second measure would push short notes up by 8 dB more).
- **The amp** (`src/guitaramp.h`): the pickup's coil (2.2 H, 6.5 kΩ, 110 pF; two in parallel: half
  of it) with the cable (`PJ_EGTR_CABLE`, 470 pF) and the pots and the amp's 1 MΩ, solved as
  one: the single coil's resonance at 4–6 kHz. For GM 29 a compressor pedal next (the Dyna Comp's
  kind: ratio 4 above 50 mV, 3 ms to clamp, 0.2 s to let go; `PJ_AMP_COMP`, `PJ_AMP_COMPAT`).
  Then a triode (nearly straight until its grid
  conducts at +1.4 V, cut-off softer at −2.8 V, a slight even curve), the American amp blackface tone
  stack, exact from its parts (Yeh and Smith's closed form, checked against a nodal solve to 0.01
  dB; `PJ_AMP_TREBLE` 0.6, `PJ_AMP_MID` 0.5, `PJ_AMP_BASS` 0.4), the volume (`PJ_AMP_VOLUME`,
  0.2), the second triode, a push-pull power stage whose supply sags under a loud passage
  (`PJ_AMP_CLIP`), and the 12" speakers in an open-back cabinet as a filter (resonance, a lift at
  2–4 kHz, breakup, nothing above ~7 kHz; `PJ_AMP_CAB`). Clean: a hard strum compresses about 1 %.
  The overdriven and high-gain amps (GM 30, 31) are these blocks driven harder, oversampled
  (below).
- **The twin-humbucker solid-body** (GM 30): 628 mm, 22 frets (the same strings 6 % slacker, 13 % more
  inharmonic); two humbuckers, each two coils 18 mm apart in series (twice a coil's signal, and
  the pair's own comb), the bridge one hot (8 H, 13.5 kΩ: its resonance near 2 kHz), 500 k pots;
  the three-way switch (`PJ_LP_PICKUP` 1 bridge, 2 both, 3 neck; GM 30: the bridge). A single
  note gives ~0.5 V, a hard power chord 1.3 V. Its overtones ring twice as long as the three-pickup solid-body's
  (`PJ_EGTR_LPRING`, 0.5 of the loss). The pick over the bridge pickup (~6 cm).
- **Feedback** (GM 30): loud and driven, a held note sings as long as it is held. The player
  stands where the amp's sound comes back in phase with the note: from 0.12 s every mode of the
  string below 2.5 kHz is given back what it loses (`PJ_EGTR_HOLDAT`, `PJ_EGTR_HOLDHZ`), so the
  note keeps its level instead of falling out of the amp's clipping after a second; at 1.2–2 s
  it blooms: a low note grows its octave or twelfth and turns into it, a middle one swells or
  goes to its octave, a high one swells (`PJ_EGTR_BLOOM`, 2). Single notes, dyads and power
  chords played at velocity 50 or more; let go or picked again, it stops at once. The hands keep
  the strings not played muted (else they would ring up). `PJ_EGTR_FEEDBACK=0`: none (the note
  then falls 20-30 dB in 2-4 s). An acoustic loop through the air (the speaker's sound shaking
  the body, 2 m away) was tried first: at most distances it squealed at the speaker's 2 kHz or
  fought the note, as it does for a player who has not found the spot.
- **The British stack** (GM 30; `crunchStack` in `src/guitaramp.cc`): a compressor pedal first (ratio 2.5
  above 0.2 V: a held note keeps driving the amp, 5 dB stronger 2 s on; `PJ_AMP_COMP=1`: none),
  then V1A (gain 50), the preamp gain with its 470 pF bright capacitor (`PJ_AMP_GAIN`, 0.08: the
  lower the gain, the more of the treble passes it), V1B biased cold (it clips its lower half
  first; the Miller roll-off from 7 kHz), the British stack tone stack after the clipping
  (`PJ_AMP_TREBLE` 0.7, `PJ_AMP_MID` 0.6, `PJ_AMP_BASS` 0.5), the master (`PJ_AMP_MASTER`, 0.6),
  the EL34s, a closed 4×12 of 25 W British speakers (the closed box's thump, forward upper mids, nothing
  above ~6 kHz). A stage driven past its grid's conduction draws grid current and its bias
  slides cold for ~20 ms (the bloom of a cranked amp). Crunch: soft picking comes through
  nearly clean, a hard stroke drives the cold stage well past its knee; from velocity 30 to 120
  the pickup's 17 dB come out as 6 dB, the rest goes into distortion. The stages run 4×
  oversampled (an 8th-order elliptic up and down, `tools/oversample.py`; `PJ_AMP_OS=1` to
  compare: at crunch the soft knees alias little). 2.4–3.7 % of a core.
- **The high-gain amp** (GM 31; `slo` in `src/guitaramp.cc`): a high-gain amp's overdrive
  channel, four triode stages in a row (the stages are a list of up to five, each with its
  coupling capacitor, Miller roll-off, a partly bypassed cathode as a low shelf, a divider into
  the next, a cathode follower after). V1A (gain 60, its bass 3 dB under the treble below
  ~170 Hz), the gain pot behind a 470 k with 2000 pF across it (the bass a further 5.6 dB down;
  `PJ_AMP_GAIN`, 0.1: about 4 of 10), V1B (40, its bass 4.5 dB under), V2A the cold clipper
  (biased near cut-off, gain 2.4, its plate rolled off from 1.6 kHz), V2B (75, its coupling
  capacitor small: 72 Hz, the bass kept out) into the DC-coupled cathode follower (it squashes
  V2B's cut-off swing: `PJ_AMP_FOLLOWER`), then the British stack after all of it
  (`PJ_AMP_TREBLE` 0.6, `PJ_AMP_MID` 0.5, `PJ_AMP_BASS` 0.6), the master low (`PJ_AMP_MASTER`,
  0.4), 6L6s with a softer knee than the EL34s, resonance (+4 dB at 100 Hz, `PJ_AMP_RESONANCE`)
  and presence (+3 dB from 3 kHz, `PJ_AMP_PRESENCE`). A humbucker's note is some 35 dB past the
  last stage's knee, a soft one 20: everything distorts fully; from velocity 40 to 127 the level
  grows 2 dB and the attack brightens (its first 30 ms' centroid +14 to +73 % on E2, A2, A3).
  Grid current charges the coupling capacitors five times slower than in the British stack (the
  high-gain amp's grid stoppers; `PJ_AMP_GRID`, 0.2): faster, every hard attack pushed the stages cold,
  thin pulses and a dark, blocked attack. A power chord comes out as loud as one note (+0.4 dB;
  FluidR3's samples add up, +3.8), a triad with more lines between the harmonics than a power
  chord. A held note stays within 1 dB for 2 s (without feedback −3.5 dB at 4 s).
- **Antialiasing:** the stages run 2× oversampled (a second elliptic table in
  `tools/oversample.py`) and each stage's curve is averaged over the sample (first-order
  antiderivative antialiasing, the curve's integral tabulated and in closed form beyond;
  `PJ_AMP_ADAA`, `PJ_AMP_OS` 1, 2 or 4): a held A5's energy off its harmonic grid is −79 dB (2×
  alone −48, neither −29). 3.3 % of a core with the guitar (4× would be 4.3 %).
- **Noise and the gate** (GM 31): the pickup and the first stage hiss (`PJ_AMP_HISS`, 8 µV rms)
  and the coils and the amp's heaters hum (`PJ_AMP_HUM`, 250 µV peak at the input, its odd
  harmonics to 1 kHz, buzzy; `PJ_AMP_HUMHZ`, 50): ungated, a rest sits 45 dB under a held note.
  The gate is the ISP Decimator's kind: it listens to the guitar before the amp (`PJ_AMP_GATE`,
  2 mV) and opens and closes the preamp's output, closing 6 dB lower after a hold
  (`PJ_AMP_GATEHOLD`, 15 ms) over `PJ_AMP_GATEREL` (80 ms to −80 dB). Its release adapts: a note
  that falls quickly 20 dB under its attack (a palm-muted chug, a released string;
  `PJ_AMP_GATEDROP`) closes it at once, four times as fast, and only a new attack opens it again;
  a string decaying by itself keeps it open (a 6 s note: one close, at its release).
  `PJ_AMP_GATEDEBUG=1` prints each open and close.
- **A mid-hump overdrive** in front, if wanted (`PJ_AMP_TS`, its level; `PJ_AMP_TSDRIVE`,
  `PJ_AMP_TSTONE`): the clean signal and, added to it, its part above 720 Hz amplified and clipped
  by two diodes. Off: with the gate it did not tighten the chugs further.
- **The 60 W British cabinet:** a closed 4×12 of 60 W British speakers, a dynamic microphone close: nine filters, started from
  British speaker's plot and fitted to FluidR3's distortion-guitar samples (their pooled harmonic
  envelope within 5.5 dB from 200 Hz to 8 kHz: the presence pair at 2.6 and 3.25 kHz, +5 dB over
  1 kHz; −9 dB at 5 kHz, −25 at 8, −39 at 10). The strong low mids at 350 Hz and the wide hollow at
  900 Hz are the recording's, not the bare speaker's (`PJ_AMP_CAB`, `PJ_AMP_BREAKUP`).
- **The guitarist on GM 31:** he picks over the bridge pickup (~4 cm). A root and its fifth low
  on the neck become a power chord with the octave on the next string (`PJ_EGTR_OCTAVE=0`: as
  written). Chugs: with no marks in a MIDI file, a low note (below A3) struck again on the same
  root within 0.4 s, when the last stroke was let go early (under 0.25 s, or 0.6 of the gap),
  gets the palm, at the saddle (3–8 mm), 0.9 of GM 29's weight, heavier as the run goes on; not on
  an accent (15 steps louder), not while bending, not on a full chord; the first stroke of a run
  rings open (`PJ_EGTR_CHUG`, its weight; 0: never). Sixteenths at 160 bpm: 46 dB between the
  strokes (the gate), the chug's centroid near 590 Hz (without the palm 1.7 kHz). A single fretted
  note from E3 up, held, often gets a rock player's vibrato, 12–30 cents up and back
  (`PJ_EGTR_WIDE`, 1; it was 40–100 on every one). Feedback as on GM 30.
- **The riff guitarist** (`src/riffplan.cc`, `research/riff_guitar.md`; with `-play`, on GM 30 and 31): a part
  that is a riff of fourths and fifths with single notes between, in the middle of the neck, short,
  85–150 a minute, not jazz, is played with bare fingers into a cocked wah (`cockedWah` in
  `src/guitaramp.cc`: a 1970 British 100 W head behind a fast compressor and a wah left standing, close and
  dry, 12 % to an 800 ms plate and 5 % to a tap on the sixteenth: `PJ_RIFF_PLATE` dB, `_PLATE_T60`, `_PLATE_PRE`,
  `PJ_RIFF_SLAP` dB, `_SLAPMS`, `PJ_RIFF_LIVE` (a short room, off); `PJ_RIFF_ROOM=0` the band's room) instead of the pick and the stack; the verdict is printed. The thumb on the low
  three strings, the upper ones snapped back on the frets; released notes stopped at once; double
  stops written through to the next let go early; dead hits with the snare and hi-hat in the gaps;
  quarter-tone pulls on the notes less settled in the chord (b3, 2, 7, the blue notes; hardly the root and fifth; not on releases); its own accents on a part of one velocity. Phrasing by context (tighter
  under a line, answering in its pauses, rising into a section, `PJ_RIFF_PHRASE`). `PJ_RIFF` 0
  never, 1 by the verdict (default), 2 always (also live, without the plan). `PJ_RIFF_GHOST`, `_PULL`,
  `_CUT` scale the added hits, pulls and gaps (0: none); `PJ_RIFF_FRETS=0` no slap on the frets;
  `PJ_RIFF_SNAP`, `_THUMB` (mm), `_DAMP`, `_DEAD` (1/s), `_CHUCK`; `PJ_WAH_HZ`, `_Q`, `_DB`, `_FLOOR`, `_TOP`, `_MIC`;
  `PJ_AMP_KLIPP=1` the head's fuzz, `PJ_AMP_HEAD=1` a 30 W combo instead, `PJ_RIFF_PAF=0` the hot pickup.
  Where no line is over it for two bars or more the riff is nearer, `PJ_RIFF_NEAR` dB (3; 0: not;
  `PJ_RIFF_NEAR_ALL=1`: throughout). Alone there (nothing else low for two bars) its
  low end is up too, `PJ_RIFF_LOW` dB (5) from 200 Hz down (`PJ_RIFF_LOWHZ`, 275, its half-way point; `PJ_RIFF_LOW_ALL=1`: wherever exposed). `PJ_LEAD_ECHO` (1; 0: none; 2: in jazz and Baroque pieces too) gives a synth lead's line an echo in the
  song's time, ducked while it plays (`PJ_LEAD_ECHO_DB`, `_FB`, `_DUCK`, `_BEATS`;
  `_VIB` (15) cents at the hardest velocity, `_VIBLO` (5) at the softest (`_VIB` 0: none) a vibrato of the repeats, on the chord's root and fifth sometimes none or a quarter later (`PJ_SETTLED` 1, `_NONE` 0.4, `_LATER` 0.35; `PJ_LEAD_SETTLED=1`: the lead's own vibrato too) on the song's eighths, `_VIBBEATS` 2 cycles a quarter; a wheel of fixed radius: on half of the notes (`_TIRES`) slower by `_TIRED` 0.1 after some ten turns, run down after the key-up, `_RUNDOWN` 0.6 s to 1/e, its speed wandering by `_WANDER` 0.05).
- **The left hand** as on the classical guitar (frets, vibrato, the mended thirds, and in a major chord the root and fifth pushed up round its sharp third: `PJ_GUITAR_MAJOR`); the fretting
  hand mutes a released note at once. A pitch bend (`-play`; `-seq`'s `bend X`) pushes the
  fretted strings of what was last picked, a chord's together (a bent power chord or dyad stays one chord; open strings
  cannot be pushed: `PJ_GUITAR_CHORDBEND=0`, the highest fretted string alone, as before 2026-12-05). On the three-pickup
  solid-body (clean and muted) a chord bent down is the tremolo bar: every string goes down, the open ones too, each by
  its own stiffness against its pull (low E 1.08, A 0.68, D 0.44, G 1.00, B 0.63, high E 0.35, from the strings' B and
  tension), the held strings by the wheel on average: the chord warps as a bar's does (`PJ_GUITAR_BAR=0`: no bar;
  `PJ_GUITAR_BARSPREAD=0`: every string alike). The twin-humbucker guitars have no bar: a chord bent down there is a
  pre-bent chord let down. While fingers push strings, the hand lies on the others (`PJ_GUITAR_BENDMUTE`, 40 /s; 0:
  free, as before 2026-12-05: the open strings rang on at the unbent pitch under a bend).
- **Each key's level** (`-play`, the SoundFonts' key table) is on the nylon, steel and clean guitars the stroke's depth
  on that key, its touch and colour the written velocity's (`PJ_GUITAR_KEYFORCE=0`: the velocity moved, as before
  2026-12-05; `PJ_GUITAR_KEYFORCE_MM` 5, the deepest pull).
- **Keys off the neck** (2026-12-05): a key above the top fret sounds at its pitch as a harmonic (natural, or touched
  twelve frets over a stopped note: `-inst nylon-guitar -note 88` is the high E's 5th-fret harmonic, 1318 Hz, where it
  played 660 Hz), folded down an octave only where no string is free for one (`PJ_GUITAR_HIGHHARM=0`: folded, as
  before; the jazz guitar likewise). In `-play` a guitar part with a third of its notes or more above the top fret is
  moved down by whole octaves as one, the least shift that leaves at most half as many outside the neck, so a line
  keeps its shape (`PJ_GUITAR_PARTSHIFT=0`: not; not with `-reinstrument`, which lays parts out itself). More than six
  notes at once: a doubled pitch class goes first, then the bass's fifth, then the inner voice crowded nearest its
  neighbour (`PJ_GUITAR_DROPFIFTH=0`: the second lowest, as before).
- Built since this list was first written: the archtop (GM 27, the jazz guitar), the hand plan's dead strokes (its
  ghosts, outside the riff too), lowered tunings and a capo chosen per piece (src/gtrtune.cc; standing alone, `-inst`,
  standard: notes under E2 fold up), slides over the frets (`PJ_GLISS_FRETS`). Not yet: pinch harmonics, the other
  high-gain presets (a Rectifier, a boosted British crunch stack, distortion pedals), fret buzz, string squeak, the
  tremolo bar, chorus and spring reverb, hum on the clean amps. A bass line written on a guitar program (GM 25-32: 32 notes or more,
  one at a time, half or more under E2, as louisiana's channel 6) is played in `-play` by the electric bass (GM 34; on
  the driven guitars GM 35, picked), as the owner decided (2026-11-16); `PJ_GUITAR_BASSLINE=0`: folded up into the
  guitar's range as before. A file's mod wheel (CC 1) is a vibrato of the fretting finger on held fretted strings, up
  to `PJ_GUITAR_WHEEL` 40 cents at the full wheel (the jazz guitar `PJ_JAZZ_WHEEL` 20), the deeper of it and the
  player's own; 0: not read. In `-play` a note the file's wheel bends (moved past a tenth of its throw while it
  sounds) is fretted, never left on an open string that no finger can push (`PJ_GUITAR_BENTFRET`, 0: as before).
  2.6 % of a core.

### Guitar harmonics

`-inst guitar-harmonics` (GM 32; `research/electric_guitars.md` 2.6, 9; `src/guitarinst.cc`
`HarmonicsPlayer`, `Guitar::touch`): the clean three-pickup solid-body and Twin of GM 28, every note played as
a harmonic, at the pitch written (E3 .. G#7; below an octave up, above an octave down).
- **The pickup:** the middle one alone. The neck pickup lies on the open strings' 4th-harmonic
  node (the 5th fret's harmonic would be nearly gone); the middle one has no node near harmonics
  2–5 of an open string.
- **The touch:** a fingertip (4 mm, ±0.7 mm off the node) lies on the string at 1/n of its
  sounding length from just before the pick until 30–60 ms after; each mode loses 300/s times its
  shape squared there (as `Bass::touch`), so every mode not a multiple of n dies, and n, 2n, 3n …
  ring on. It lifts gradually (its hold halved every 6 ms: a sudden lift sets free what the bridge
  forced the touched modes to). The string's fundamental ends 45–80 dB under the harmonic, every
  other non-multiple 40–60 dB.
- **Where:** a natural harmonic if there is one (the 12th fret, n = 2; the 7th, n = 3; the 5th,
  n = 4), a free string first; else a touched ("harp") harmonic, n = 2: the left hand stops the
  string 12 frets under the note, near where it already is, the right hand touches 12 frets
  higher; past the 21st fret's octave n = 3, then n = 4. Not n = 5 (the 4th fret's, 14 c flat).
  The harmonic is the string's n-th mode, as it is on a guitar: stiffness makes it 0–3 c sharp of n
  times the fundamental, n = 3 is a pure twelfth (+2 c), and near the neck's dead spot (212 Hz) the
  neck pulls the A string's octave and the low E's twelfth up 4–6 c more; left so.
- **The pick:** on the harmonic's antinode nearest the bridge (len/2n, 3.5–16 cm: never its node;
  there mode 2n has its node too), a rounder stroke than GM 28's (pushed over 2–3.5 ms) so that
  the harmonic is not drowned in its own 3rd partial; velocity is its depth (30 to 120: 14–15 dB).
  The player evens the harmonics out by ear (digging in on open strings and where the pickup is
  near the node, light high up the neck: fitted to all 53 notes, 1.5 dB rms). Notes together are
  one sweep from the low strings, 8 ms a string.
- **Ringing:** a harmonic rings past its key's release; a string needed again at another fret is
  damped 4 ms first (every note waits those 4 ms); after 1.5 s with no key down the hand lies
  lightly on the strings. Natural harmonics ring for seconds (the low E's octave 2 s to −40 dB);
  FluidR3's samples are cut at 0.2–1.5 s.
- **Against FluidR3:** its Guitar Harmonics sounds two octaves above the key (E3 plays E5):
  `PJ_GHARM_SHIFT=24` plays it so. Level even over the range in both (FluidR3 ±0.8 dB; here
  1.5 dB rms, ±4 at worst). Knobs: `PJ_GHARM_TOUCH` (300/s), `PJ_GHARM_LIFT` (×30–60 ms),
  `PJ_GHARM_RISE`, `PJ_GHARM_EVEN=0` (no evening out), `PJ_GHARM_DEBUG=1` (string, fret, n),
  `PJ_GHARM_PAD=1` (off: a trial, not heard) the other guitars' harmonic gesture (a soft pad off the node, a pick's
  edge drawn across: the same levels, less pure where the pad misses).
- Not yet: pinch and tapped harmonics, the tremolo bar's dives, chorus; the pitch wheel does
  nothing. 2.4 % of a core.

### Jazz guitar

`-inst jazz-guitar` (GM 27; `research/jazz_guitar.md` 9–12; `src/guitar.cc` `jazzGuitar()`,
`src/jazzguitar.cc` `JazzGuitarPlayer`, `src/guitaramp.cc` `jazz()`): a laminated archtop played by a
jazz guitarist into a clean jazz amp.
- **The guitar:** 628 mm, 20 frets, flatwounds 12–52 (95–103 N each, the G wound: its 10th
  partial +0.6 c). The wound strings lose above the fundamental as k² (the ribbon's turns
  rubbing): the open low E through the pickup has its harmonics 1–5 down 15 dB in 5.7, 3.4, 0.5,
  1.2, 1.0 s (Rau17's measured flatwound hollow body: 5.45, 4.49, 0.86, 0.87, 1.12). A laminated
  archtop body (the neck's modes at 85/175/332 Hz, the f-hole air at 125, the top at 240, the
  bridge rocking on its feet at 420, plates to 2.2 kHz); the floating bridge drains the swing
  towards the top twice as fast as the one along it. The neck humbucker 169 mm from the saddle
  (4.4 H; its comb's first notch at an open string's 3.7th harmonic), mounted in the top: it moves
  with the top and hears the body through every string's steel. The archtop's own sound is mixed
  20 dB under the amp (A-weighted, on a chord).
- **The tone control at "3":** the tone pot (45 kΩ, `PJ_JAZZ_TONE` in kΩ) in series with 22 nF
  across the pickup, a 600 pF cable: the amp's input as an exact third-order network (35 kΩ:
  −3 dB at 1.38 kHz, no peak; 0: the "woman tone", +3.8 dB at 467 Hz).
- **The amp ("jazz"):** a Polytone-like clean solid-state amp: no tube stage driven, an active EQ
  (+3 dB under 150 Hz, +2 at 500, −2 above 2.5 kHz) instead of the American amp stack's scoop, a closed
  1×15 (85 Hz, −3 dB at 2.5 kHz, 24 dB an octave above 3.5).
- **The touch speaks.** Every stroke is a heavy, round-edged pick held by a hand
  (`Guitar::pickContact`, now with the tip's width): 1.5 mm (17 kN/m), a 0.25 ms edge, 2.5 mm of
  contact. Velocity is how far (0.1–2.1 mm) and how fast (a 10 ms push soft, 2.5 ms hard) the hand
  carries the tip, and the string slips off the edge the faster the faster the hand goes (0.5 ms
  soft: rounded, few partials over 1.5 kHz; 0.2 ms hard). The hand moves with the phrase:
  0.19 m from the saddle on soft, even comping (round, "oo"), toward 0.10–0.13 m on accents and
  loud phrases (nasal, "ah"); harder strokes dig into the top. Against the body's resonances and
  the pickup's comb, that is the vowel; the flatwounds' k² losses make it change in time (G3 at
  v120: the 2–5 kHz share falls 26 dB from the first 50 ms to 200–400 ms, into the round tail).
  Measured on G3, D4, A4 at velocity 30/60/90/120: the centroid rises 236→275, 315→396, 469→628 Hz
  and the 2–5 kHz share −63→−31, −51→−23, −47→−20 dB, every step up; the 5–10 kHz share at 127
  stays 52–90 dB under the attack.
- **The speaking strip** (the "compressor kludge"; `guitaramp.h` `Preset::presDb …`, after the
  speaker, as an engineer's channel): a presence peak at 3.4 kHz (Q 0.8), +2 dB, and an upward
  expander on that band alone: it opens 0.8 dB for each dB the band stands above a firm mf attack
  (−64 dB of the output) and closes as much under it, within −4 … +8 dB, quick up (1 ms), back
  over 80 ms as the note's highs die. Then a 2:1 compressor (above −56 dB rms, 10 dB knee, 10 ms
  attack so the pick's first transient passes, 250 ms release) whose ear is the signal *before*
  the lift: it hears the body, not the presence it is helping. A soft phrase passes untouched (as
  dark as without the strip), a hard one gains presence while its level is held back. On one
  phrase (a line and a chord) from velocity 35 to 110: centroid ×1.24 against ×1.01 without, the
  2–5 kHz share +7.7 dB against −1.5, loudness +10.4 dB against +15.8. Knobs `PJ_JAZZ_PRESENCE` (dB),
  `PJ_JAZZ_PRESHZ`, `PJ_JAZZ_SPEAK` (dB/dB; 0: static), `PJ_JAZZ_PRESREF`, `PJ_JAZZ_PRESMAX`,
  `PJ_JAZZ_COMP` (ratio; 1: none), `PJ_JAZZ_COMPAT`, `PJ_JAZZ_STRIP=0` (none).
- **The guitarist:** chords voiced as a hand can hold them, never dropping the top note: the range
  folded (a chord over C6 down an octave as a whole), one string a note, the fretted notes within
  4 frets (5 from the 5th fret), no open strings in comping, known grips (shell, drop 2, drop 3)
  preferred, the hand near where it was; if none fits, reduced (doubled pitch classes, the fifth,
  the bass under a wide gap, inner notes sparing the 3rd and 7th). On the user's louisiana.mid
  channel 7: 492 chords, 4.9 % of the notes dropped, no top note, none unplayable, no open
  string, the hand moving 0.99 frets on average. A quick down rake (2 ms a string loud, 5 soft), up
  on quick off-beats; strings skipped inside a grip a dead click, the strings outside it muted by
  the fretting hand; a key let go chokes its string (a chord −40 dB 18–41 ms after its keys,
  FluidR3 30–60) with a soft "chk"; a note let go before it sounded is a ghost stroke;
  four-to-the-bar comping (Freddie Green) all down with the inner line ringing; a soft chord after a
  rest plucked with the fingers. Keys within 8 ms are one gesture (every note 8 ms late). Single
  lines: down on the beat, up off it, slurs (hammer-on, pull-off) onto the beat on one string about
  half the time, ghost notes, late shallow vibrato. Octaves (two notes 12 apart) on strings s and
  s+2 with the middle one muted, with Wes's thumb (`PJ_JAZZ_THUMB`: 0 never, 1 octaves and the
  soft notes among them, 2 every single line). `PJ_JAZZ_PLACE`, `PJ_JAZZ_MOVE`, `PJ_JAZZ_PICKMM`,
  `PJ_JAZZ_EDGE`, `PJ_JAZZ_TIPW`, `PJ_JAZZ_PICKUP` (1 bridge, 2 both, 3 neck), `PJ_JAZZ_DEBUG=1`, `PJ_GUITAR_TUNEDBG=1` (what each open string's tuning
  against the body asks, cents),
  `PJ_JAZZ_STATS=1`.
- **The line** (2026-11-29, `research/jazz_guitar.md` 13): an up stroke sounds within 1-2 dB of a down
  one (`PJ_JAZZ_UP`; it was 5-11 dB under, so a line's off-beats sank); a hammer-on or pull-off
  2-6 dB under a picked note (it was over), its blow calibrated through the amp.
- **The reading of the part** (`-play`, a jazz piece; `src/jazzplan.h` says it all): phrases and their
  restatements (said, said again inwardly, then firmer and otherwise), the phrase's fingering chosen
  as a whole, slurs off the off-beat into the beat, slides and scoops that arrive in time, swallowed notes,
  accents where the line turns, a breath between phrases, vibrato by the harmony, blue notes curled,
  falls, chords slid into; a part picked hard throughout is picked softer into more gain. A part on the grid
  also: laid back and caught up, restatements anticipated or in octaves, enclosures, trills.
  `PJ_JAZZ_PLAN` (0 none, 1 in jazz, 2 always), `PJ_JAZZ_SLUR`, `_SLIDE`, `_GHOST`, `_DYN`, `_BREATH`, `_VIB`,
  `_CURL`, `_CHORDSLIDE`, `_LAY`, `_ORN`, `_LIGHT`, `_TIME`, `_ROOTLESS`, `_FLESH` (each 0: none), `_LETGO` (a string let go: fingers lying on it; 0: a plain damper), `_GLISS`, `_HALFSTEP` (half steps slid by one finger), `_CROWN`, `PJ_JAZZ_PLANDEBUG=1`.
  The time (a part on the grid only; `Pocket.md` 1.9): comping behind the ride, four to the bar with it, a line laid back or pushed.
  A line's up stroke is rounder and a little louder than the down stroke, which has the bite (`PJ_JAZZ_UPDARK` 1; 0: as a chord's); an
  accent off the beat takes the down stroke. In a quick run the louder of every other note are down, else the beat is (`PJ_JAZZ_WAY`). Chords:
  An up stroke is brighter, a little louder; its softness is left to the velocity (`PJ_JAZZ_DOUBLE` 1: softened again) (`PJ_JAZZ_UPTONE` 0.7, `PJ_JAZZ_UPLIGHT` 0 a lighter hand; 0: a down stroke's tone), less so in a quick run.
- **`PJ_JAZZ_VOICE=1`:** a carved archtop with a floating mini-humbucker (25 in., clear of the top; estimated
  coil), the tone more open. Not the default.
- **Against FluidR3's Jazz Guitar** (louisiana ch7, 43 s): FluidR3 is much brighter (centroid 901
  Hz against 348; 0.8–2 kHz −4 dB against −17), its velocity a two-layer switch; here the colour
  moves continuously with the touch. Even with the tone full up the centroid is 419 Hz: the neck
  humbucker's comb and the closed 15" make the archtop dark.
- Not yet: the afterlength's bell (the tailpiece), feedback, reverb; the chord's length is not
  known at its key, so "long soft chords" are guessed from the rest before them. 2.7 % of a core
  on a five-note chord.

### Electric bass

`-inst electric-bass` (GM 34, Electric Bass (finger); `research/bass_section.md`, `src/ebass.cc`):
a two-pickup bass played fingerstyle, on the electric guitar's string and pickup model with four
strings.
- **The strings:** 34 in. (864 mm), 20 frets, standard EXL170 (45-65-80-100) roundwounds, 155-216
  N; stiffness from the measured G (B 3.5e-5) to ~2e-4 on the E. Each partial's loss from the
  string's internal damping (Fleischer's fitted values) and the neck's support: the open strings'
  fundamentals ring 17-27 s, the partials die about in proportion to their frequency
  (`PJ_EBASS_LOSS`, `PJ_EBASS_LOSSHIGH`); modes to 5 kHz (`PJ_EBASS_TOP`), ~120 on the open E. The
  neck's second and third bending modes (147 and 290 Hz; `PJ_EBASS_DEADHZ`, `PJ_EBASS_NECK`): D3
  on the G string rings about half as long as its neighbours.
- **The pickups:** two J single coils, 156 and 55 mm from the saddle, both full up (GM 34; the
  "both up" scoop: the open E's 7th-8th harmonics ~10 dB down against the neck pickup alone),
  `PJ_EBASS_PICKUP` 1 bridge, 2 both, 3 neck; each string heard in proportion to its steel; the
  coils (3.3 H, 7.4 kΩ, 90 pF; two in parallel), the pots (two volumes, one tone) and the cable
  (`PJ_EBASS_CABLE`, 700 pF) into the input: a resonance near 4.4 kHz.
- **The amp, the DI and the compressor**: since 2026-11-28 the bass stack and its sealed 8x10 as physical speakers
  (`src/bassspeaker.h`), miked, blended with the DI (80 % in jazz, 20 % otherwise: the bassist's, `bassDiShare`) and an
  optical compressor (the preset "finger-stack"; `research/bass_amps.md` 13). What follows describes the earlier preset,
  "fliptop-di", still in `src/guitaramp.cc` (`research/bass_amps.md` 10.1), as 1970s-90s records have a fingered bass: the pickups on a
  splitter into an active DI and an fliptop bass amp (0.9 MΩ between them).
  - The fliptop bass amp's 1966 channel from Piazza's drawing: two 6SL7 stages (~30x each, their cathodes
    unbypassed: a grid swing four times a 12AX7's), the volume, the **James (passive Baxandall)
    stack** exact from its parts (an admittance matrix solved at eight points of s, its fourth-order
    numerator and denominator read off and taken to z root by root; bass 1 MΩ with 220 k / 22 k and
    1 / 10 nF, treble 1 MΩ with 470 pF / 4.7 nF; flat at noon, 23 dB down; bass full +15 dB at
    40 Hz, treble full +18.9 dB at 5 kHz: the research's nodal solve to 0.2 dB), the phase splitter,
    two 6L6s on a sagging 5AR4 supply. Coupling corners of 3-16 Hz and the output's at 8 Hz: E1's
    fundamental loses 0.8 dB to them. Clean: what its curves add to a v100 open E is -43 dB; at v127
    no stage passes 0.4 of its knee (`PJ_AMP_PEAKS=1` prints them; `PJ_AMP_LINEAR` 1 straightens
    every curve, 2 the power stage's).
  - Its 1x15 miked with an broadcast dynamic microphone at ~15 cm: -4 dB at 40 Hz, +7 dB near 1.9 kHz, -23 dB at 5 kHz.
  - The DI with its top 2 dB down above 5 kHz, blended half and half with the mic
    (`PJ_BAMP_BLEND`), level-matched at 200 Hz and lined up as an engineer does it: the polarity
    and a second-order allpass on the DI that turn its phase to the mic's at the low end (the
    cabinet's high-pass turns the mic's by up to half a turn near 40 Hz: unaligned, the blend
    would lose 13 dB there; aligned it is nowhere under 30 Hz-2 kHz more than 0.7 dB below the
    louder of the two alone; `PJ_BAMP_ALIGN`, `PJ_BAMP_POLARITY`, `PJ_BAMP_MICDELAY` in samples).
  - An optical compressor after the blend: RMS over two 10 ms poles (it does not follow a 41 Hz wave: a held E1
    sine gains 0.013 % THD), 3:1, a 6 dB soft knee, attack 10 ms, half the gain reduction let go in
    60 ms and half over a second (the opto cell's tail after a long hold); about 3.5 dB of gain
    reduction on a mf line, 6 on a ff one (`PJ_BAMP_THRESHOLD` 0.023 V rms, `PJ_BAMP_RATIO`,
    `PJ_BAMP_MAKEUP` 4 dB; `PJ_BAMP_STUDIO=0` none). Its tone: `PJ_BAMP_TREBLE` 0.45,
    `PJ_BAMP_BASS` 0.6, `PJ_BAMP_VOLUME` 0.15.
  - `PJ_EBASS_DI=1`: the bare DI as before (the coils into 1 MΩ, nothing after).
  - Against FluidR3's Fingered Bass (E1 at v120, the first 100 ms in octave bands, dB under the
    strongest): ours -16 -5 0 -9 -12 -37 -50 -92 from 20-60 Hz up to 4-8 kHz, FluidR3's -4 -1 0
    -12 -28 -36 -55 -65. Above 1 kHz both are dark (here the cabinet and the strings' own losses,
    modes to 5 kHz); ours has the J's growl at 250 Hz-1 kHz (both pickups up, roundwounds) 10-16 dB
    stronger and the open E's fundamental 11 dB weaker against its 2nd-4th harmonics (the pickup
    hears the string's velocity); FluidR3's is a boomier, P-like or tone-rolled-off sample. Ours
    brightens with velocity (the first 100 ms's centroid 141 / 154 / 173 Hz at v40 / 80 / 120),
    FluidR3's does not move.
- **The bassist:** each note to a string and fret near the hand, low on the neck, open strings
  welcome; index and middle fingers in turn while notes come within 0.4 s (the middle a little
  deeper, a few mm further along), rest strokes ~10 cm from the saddle between the pickups (a hard
  one nearer the bridge; the brightness knob moves the hand), the calloused pad 10 mm wide slipping
  off in about a millisecond, a hard stroke snapping off the fingertip's firm edge (at v127 a
  0.6 ms slip and a 1.7 ms rise: +5 to +10 dB above 1 kHz in the attack; `PJ_EBASS_SNAP`, 0.4,
  0 as before); velocity the depth (0.4-5 mm). A line is one voice: a new note on
  another string stops the last even if its key is still down (MIDI's legato overlaps), unless they
  came together; a released note is stopped; the strings not played are kept muted. Pitch bend
  bends the last fretted note. The mod wheel (a file's CC 1) is a vibrato on a fretted note, on every electric bass
  but the fretless (its own): the fretting finger pushes the string across the board and lets it back, up from the note
  and back, never flat, 0 to +30 c at the full wheel (`PJ_EBASS_WHEELVIBC`), 4.2-5.2 Hz a note, coming in from
  0.24-0.38 s over 0.3 s, out over ~30 ms when the key is let go; the wheel's steps eased over 60 ms
  (`PJ_EBASS_WHEELVIB` 0: none, as before 2026-12-04). Notes below E1 or above D#4 are moved in by octaves (unless the
  director retunes the bass for the piece: drop D or a five-string, "The electric basses' tuning").
- Not yet: slap (37, 38; the pick is GM 35's, below), fret buzz, slides, hammer-ons, ghost notes
  as their own stroke; bass lines written on guitar programs (louisiana's channel 6) still go to the
  guitar. The bassist's velocity is narrower than a sample set's (E1 v40 to v120: 10 dB at the DI,
  6 after the optical compressor; FluidR3 16): `-play`'s velocity gain makes up the difference. 2.2 % of a core
  with the amp (the bare DI 1.5 %).

### Pick bass

`-inst pick-bass` (GM 35, Electric Bass (pick); `research/pick_bass.md`, `src/ebass.cc`,
`src/bassspec.cc`): the finger bass itself, its strings, neck, two pickups, frets, stack and 8x10, played with a pick. A band
has one electric bass: since 2026-12-28 GM 34, 35, 37 and 38 are one instrument in different hands (before, 35 was a split-coil
bass on its own channel, 38 an active bass, 37 and 38 went into a solid-state head and a 4x10). Under a pick or a thumb the
strings' modes are reckoned to 10 kHz (`PJ_SLAP_TOP`), under the fingers to 5 (`PJ_EBASS_TOP`): a finger hardly drives those.
- **The pick** (`Guitar::pickContact`, new): not a force but a place. The hand carries the pick's
  tip aside along a raised cosine; the tip is a spring (6 kN/m for a 1 mm pick, `PJ_PICK_MM`: ~t^2.6)
  against the string where it is now, pushing only; at the end of the push (or when a thin pick has
  bent 1.5 mm) the string slips off the edge in 0.1-0.3 ms. A slow push and a quick slip: the
  string leaves near its static shape (its fundamental as strong as a finger pulling as far, where
  `Guitar::pick`'s 1 ms force pulse gave 15 dB less) and leaves it sharply (+19 dB above 2 kHz over
  GM 34's finger). The slip is the brightness, the push the level: halving the slip adds 4 dB above
  2 kHz and moves 40-100 Hz by 0.1 dB. It passes: a string still ringing keeps what it had, and a
  pick meeting it mid-swing catches it early or late. Stable over 1000 random picks (2-20 kN/m,
  0.3-4 mm, 4-27 cm).
- **The bassist** (`PickBassPlayer`, on the finger bass's `BassLinePlayer`: the same string and fret
  choice, one voice, double stops, note-off damping, bends):
  - velocity the depth, 0.2 + 3.2 mm·(v/127)^1.8 (v40 0.6, v80 1.6, v120 3.1 mm; `PJ_PICK_VELEXP`),
    and the speed: a push of 12 ms at pp to 3 ms at ff (`PJ_PICK_PUSHPP`, `PJ_PICK_PUSHFF`), the
    slip with the hand's speed (0.3 ms at pp, under 0.1 at ff). At the DI E1 v40 to v120 is 16 dB
    and its attack 24 % brighter;
  - 10 cm from the saddle, over the coil's bridge end, ±6 mm a stroke (`PJ_PICK_PLACE`; the
    brightness knob moves it);
  - down strokes (along the body and a little into it), and up strokes between them while notes
    come within 0.3 s (along it and a little out: 45 % deeper, `PJ_PICK_UP`, and still 2.4 dB
    weaker); `PJ_PICK_DOWN=1` downstrokes only;
  - the palm (`PJ_PICK_MUTE` 0..1: up to depth 8 at 12 mm, lifted a little on accents): the open
    E's 4th harmonic gone in 0.11 s, its fundamental thudding on to -30 dB at 0.46 s. Carol Kaye's
    felt (`PJ_PICK_FELT=1`, depth 2 at 10 mm under all four strings): 20 dB/s;
  - `PJ_PICK_CHORDS=1`: strings ring into each other (drones, Lemmy's chords).
- Not yet: XG's muted pick bass on bank 28 (the files' bank select is not passed on).

`-inst slap-bass-1` (GM 37, Slap Bass 1) and `-inst slap-bass-2` (GM 38, Slap Bass 2;
`research/slap_bass_1.md`, `research/slap_bass_2.md`, `src/ebass.cc` `SlapBassPlayer`, `src/guitar.cc`
the frets and the thumb, `tools/slapfret.cc`): the finger bass slapped and popped, its frets struck. 37 thumb-led, 38
pop-forward: the same bass and amplifier, another way of playing.
- **The frets as obstacles** (`GuitarSpec::fretContact`, off for every other guitar): 20 crowns on a
  plane with 0.3 mm of relief (a parabola), each its own ±0.03 mm; the open string
  0.5 mm over the first fret and 2.4 mm over the 17th on the E (a little less towards the G); a fretted string runs from its fret's crown to the saddle (~0.2 mm over the
  next fret). Each sample the string's displacement towards the board at each crown over the
  sounding part (each mode's shape there through its askew axes); one that has passed a crown has
  its speed into it reflected, 0.6 of it given back (the modes' masses are equal,
  so the reflection keeps or takes energy, never gives it; stopping it dead instead drained a pop of
  70 % of its energy in 50 ms in 128 modes, and 1.0 came out three times too bright against
  FluidR3's recorded slaps), and what is deeper than 0.01 mm is moved back by the least stretch
  (along the shape over ω²). Two sweeps. The gate: while a stroke is on, or just after a contact,
  every crown every sample; otherwise only the crowns each mode's swing could reach together, found
  every 16 samples, the modes above the 32nd first bounded. The modes run to 10 kHz
  (`PJ_SLAP_TOP`), a stopped string's losing as the open one's at the same frequency.
  `PJ_EBASS_FRETS=0`: no frets. Measured: a thumb on the open E meets the 20th fret 2 ms in and is
  pinned there for most of its contact; a popped open G (3.6 mm at 22 cm, Issanchou's case) meets
  the frets 3.9 ms after its release, at 10 frets, dense until 43 ms (Issanchou: 0-90); a 1.2 mm
  pop touches nothing; with the frets the thumbed E1's 30-100 ms centroid is 316 Hz against 88
  without, 2-4 kHz +18 dB. 2000 random strokes stay finite; with the losses off the energy never
  rises at a contact.
- **The thumb** (`Guitar::thump`, new): a 20 g mass on a 3·10⁴ N/m flesh spring over 15 mm, 2 mm
  off the string at 0.265 m from the saddle (`PJ_SLAP_THUMBAT`; the brightness knob moves it, ±8 mm
  a stroke), at 1.3 rad into the body (`PJ_SLAP_THUMBANGLE`); from 2 ms after it touches the
  forearm pulls it back at 30 m/s² (a rebound stroke; a slow heavy note on the E/A/D a rest stroke
  that ends on the next string and damps it). Speed 0.4 + 2.9·(v/127)^1.4 m/s (`PJ_SLAP_THUMBV`;
  ±7 %), a little more on the thinner strings. Thumbed notes under 110 ms apart alternate down and
  up (double thumbing: the nail's side, 8 mm, 65 % of the speed, out of the body).
- **The pop** (`Guitar::pop`, new: `pluckPad` with a hook up to 30 ms): the finger hooks under the
  D or G string 18-23 cm from the saddle (6 mm wide; 38 3 mm and nearer the bridge), pulls it out
  of the body 0.5 + 6·(v/127)^1.6 mm (38: 0.6 + 6.5·(v/127)^1.6; up to 6.5-7 mm), over 12-25 ms
  (slower when soft), and lets it slip off in 0.15-0.35 ms; it slams into the frets. A double stop:
  the second finger 3-8 ms later. From a file every slap-bass key comes 90 ms early (`noteLead`,
  `PJ_SLAP_LEAD`): the hook begins early and the snap lands on the beat (measured -2 ms against
  the thumbs; live 12-13 ms late, as on a bass).
- **The slapper** (`SlapBassPlayer`, on `BassLinePlayer`'s fretting hand, one voice): each key is
  decided 30 ms before its stroke may begin, having seen its own release and the next key when the
  file sent them early:
  - a ghost: velocity under 40 (`PJ_SLAP_GHOST`), or under 55 and shorter than 90 ms (38: only the
    soft ones). The fretting hand lies on the string unpressed (a mute of 200/s where it would have
    fretted, `PJ_SLAP_GHOSTMUTE`) and the stroke falls all the same: a pitchless click off the frets;
  - a hammer-on or pull-off: 1-3 semitones on the string still held, under 0.2 s after, not
    accented: no stroke; the finger comes down (a 5 g knock) or leaves (a small sideways pluck);
  - a pop (only on the D and G strings; the string choice is pushed there): 37 where the line leaps
    9-16 semitones over its last thumbed note within 1 s, on an accented note an octave over the
    lowest of late, the notes of a double stop on D and G, and from E4 up; 38 everything from D2 up
    (the hand up the neck to keep it on D and G), except a note an octave or tenth under the pop
    that follows it;
  - the fretting hand's slap (2026-12-04, `PJ_SLAP_LEFT=0`: a plain ghost as before): a ghost straight after a thumb
    (within 0.2 s) in a line that pops (the next key seen to be a pop; or, half the time, a pop in the last 1.2 s): Mark
    King's thumb, hand, pop. The hand comes down flat across the four strings near where it is (a ~5 g fingertip a string
    at 1.5-3 m/s, 12 mm of flesh: `PJ_SLAP_LHSPEED` x, `PJ_SLAP_LHMASS`, `PJ_SLAP_LHWIDTH`), drives them onto the frets
    under it and stays on them (a mute of 200/s, `PJ_SLAP_LHMUTE`): a pitchless "chk" over in ~10 ms, at the DI on E2
    10 dB under a thumb at v100 and 9 dB over the ghost thumb it replaces;
  - otherwise the thumb.
  Counted on the user's files: louisiana.mid (37) 13 % popped, 12 % ghosts; Gaviota trio 2 (37,
  velocities flat at ~110) 6 % popped; grelots.mid on 38 66 % popped, every thumbed note under D2
  (on 37: 9 %). A released note is damped at 60/s (`PJ_SLAP_OFFDAMP`): -63 dB 0.12 s after a short
  note's release. `PJ_SLAP_COUNT=1` prints the counts, `PJ_SLAP_LOG=1` every stroke and every fret
  contact; `PJ_SLAP_FORCE=1/2` thumbs or pops everything (for measuring).
- In -play the velocity is a gain on the voice as well (a GM curve; the frets cap how loud a slap rings).
- **Against the references:** thumb against pop on the same note (D2 G2 C3), the share above 2 kHz
  at 30-100 ms +4 / +10 / +5 dB for the pop (FluidR3's two recordings: +4..+9), the two within
  4.4 dB after the FET compressor (K-weighted); 38 against 37 from E2 up: the first 100 ms 2.4-4.4 times as
  bright (the references 1.2-5.1), above 2 kHz at 0.3-0.8 s +4..+12 dB (refs +7..+15), more than
  in the first 30 ms (not an EQ), decaying as fast or faster, its E3 above 2 kHz +23 dB from v32 to
  v127 (Jnsgm2 +24). The thumb's first 10 ms are its loudest, but its crest factor is ~19-22 dB
  against the samples' 11-16.
- Not yet: rakes, slides, the
  thumb's measured mass and speed (assumed); fretted notes buzz on the next fret for 0.2-0.3 s
  after a hard stroke. ~2 % of a core for the strings and the frets (2.1× the finger bass), 3 %
  with the chain.

### Fretless bass

`-inst fretless-bass` (GM 36, Fretless Bass; `research/fretless_bass.md`, `src/fretless.cc`,
`src/fretlessspec.cc`, `src/band.h`, `tools/fretlessboard.cc`): the finger bass's two-pickup bass with its
frets pulled, played by a fretless player who tunes by ear to the band.
- **The board under the finger** (`GuitarSpec::board`, off for every other guitar): behind the
  stopping finger the string rises from the board to 2.5 mm over its end (27 cm from the saddle;
  `PJ_FRETLESS_ACTION` x): 7-20 mrad. Five points 3-36 mm behind the finger, towards the board only
  (each mode's shape there through its askew axes), each a one-sided spring and damper (the double
  bass's 3e4 N/m and 1.5 N s/m, `PJ_FRETLESS_BOARDK`, `_BOARDC`, its step limiter), awake for 1.5 s
  after a stroke or a contact and, within that, only where the modes' swings could reach. A hard
  stroke lays the string on the board next to the finger for part of every period: energy moves
  from the low partials into 0.3-1 kHz. A stopped A1 at v100: partials 10-18 peak 80-400 ms after
  the pluck (the fretted J's all at the attack), that band 4-8 dB over the fretted note's at
  0.15-0.35 s; the board touched in ~5 % of the samples, the last at 0.85 s. At v30 it never
  touches; open strings never (they end on the nut); action x0.6 grazes to 1.15 s, x1.4 to 0.7 s.
  48 and 96 kHz agree within 0.3 dB.
- **The stroke is round** (the fingertip's pad 18 mm, rolling off in 3-5 ms, no snap:
  `PJ_FRETLESS_PAD`, `_SLIP`, `_SNAP`, `_ANGLE` 0.65 rad into the board): the stroke gives the low
  partials and the board the upper ones a moment later. A bright, snapping stroke (the J player's)
  leaves the board nothing to add: measured, the mwah then only takes energy away.
- **The finger** (`Guitar::stop`, any guitar's; `fret()` is unchanged, bit for bit): the stopping
  place in fractional semitones, each control block; small moves turn the modes' frequencies (a
  rotation by a small angle), every 4 c everything is placed anew. A slow change of length keeps
  each mode's action (E / ω, amplitude constant: a lossless slide of 5 semitones keeps it to
  0.00 dB). The fingertip's loss: half the double bass's (`PJ_FRETLESS_FINGER`) instead of a fret's
  x1.15: above 1 kHz a stopped note dies ~3x as fast as fretted, the fundamental 4.8 dB/s against
  3.4 (FluidR3's recorded fretless -4 to -7).
- **The pickups and the chain:** the bridge pickup full, the neck at half (`PJ_FRETLESS_PICKUP`); the
  amp module's "fretless-di": the DI 70 % and the fliptop 30 % (`PJ_FRETLESS_BLEND`), both with the
  Acoustic 360's mid push (+3 dB at 800 Hz, `PJ_FRETLESS_MIDDB`), the optical compressor at 3:1.
  `PJ_FRETLESS_CHORUS` 0..1: a bucket-brigade chorus (7 ± 2 ms at 0.6 Hz, the lows under 150 Hz
  dry, stereo by the inverted sweep), off as on a Sound Canvas. `PJ_FRETLESS_FLATS=1` flatwounds.
- **The player** (`FretlessBassPlayer`): every stopped note is the stopping finger's place in cents:
  - the landing: a human error (sd 8 c, `PJ_FRETLESS_ERR`; the player's bias 0 ± 3 c) and, on
    slower notes at v80 and up, now and then a scoop from 15-35 c flat (`PJ_FRETLESS_SCOOP`: 0
    none, 2 every stopped note): the finger lands flat, crosses the note at ~55 ms, overshoots
    ~12 c and is within 2 c by 300 ms (the Recardo file's sequenced scoop); no scoops of its own
    once the file bends;
  - the correction, a second-order approach; a residue of ± (2 + 0.3 sd) c left (halved, and 2 c
    lower, under the vibrato);
  - the vibrato from 0.2-0.35 s on a held stopped note, in over 0.2 s: 4.6-5.4 Hz, ± 10 c, wider
    up the neck (`PJ_FRETLESS_VIB`); the mod wheel adds up to ± 25 c, the director's cue scales it;
  - slides: a new note while the last one's key is held over it for 40 ms or more, at most 4
    semitones away on the same string: no pluck, the finger glides 60 ms + 35 ms a semitone (a
    raised cosine; 1-2 semitones 60 % of the time, 3-4 30 %; `PJ_FRETLESS_SLIDES` 0 never, 2
    always; never in a jazz trio's file). The keys are acted on 60 ms after they come
    (`PJ_FRETLESS_LEAD`; `-play` moves them that much earlier) so the player sees the overlap;
  - the pitch wheel moves the finger (± 2 semitones); open strings only in quick lines (they cannot
    sing), never once the wheel is in use; notes above the board (D#4 up) as natural harmonics
    where one fits within 20 c, else an octave down (`PJ_FRETLESS_HARMONICS=1`: from C4 up wherever
    they fit). `PJ_FRETLESS_LOG` 1: each note's decisions and the board's contacts; 2: the finger.
    The wheel's effect on the player lasts 4 s after its last move (`PJ_FRETLESS_BENDMEM`, s; 0: for the rest of the
    piece, as until 2026-12-04, when one bend took the scoops and open strings away for good);
  - the squeak (2026-12-04, `Guitar::rub`; `PJ_FRETLESS_SQUEAK` x, 0 none as before; none with flatwounds): the sliding
    fingertip (a slide, a scoop, a landing's correction; not the vibrato, which rolls it) rides over the outer winding's
    ridges, its speed over their pitch (E 0.70 mm .. G 0.45 mm) knocks a second, each one sine period of 0.15 ms across
    the string at the pad's front edge (3 mm in front of the stop, where the low modes hardly move: the squeak lies in
    the upper partials), ±15 % apart and ±30 % in size. A two-semitone slide: 29-34 dB under the note, centred near
    2.4 kHz (research/steel_guitar.md 5.2: 25-40 dB [E]).
- **The keyboard** (`src/gmkeys_data.h`, 2026-12-04): the fretless's key row is its trend only, a quadratic, -2.2 dB at
  E1 rising to +1.9 at C4 (`PJ_FRETLESS_KEYROW=0`: the row fitted key by key, which followed each note's own scatter
  and put C4 and up 10 dB down). E1 .. D#4 at v96 in `-play`, K-weighted: a span of 7.4 dB, the largest step 4.7 dB
  (the open G), against 21.4 and 8.5 before.
- **Tuned by ear to the band** (`-play`): `src/band.h`'s registry of what the other channels sound
  (kept by the event loop between blocks: a note-on adds, a note-off takes away unless the
  channel's sustain pedal keeps it falling at its family's rate; a harp's or a bell's rings on;
  each family a spectrum template; `PJ_BAND_LOG=1` prints it). Each block the fretless solves its
  one note against it by the choir's spectral rule (its own partials, its string's stiffness
  included, against each note's template; pairs within 36 c pulling by the weaker level over the
  higher harmonic number squared), followed by its weight w as w / (w + 0.0005), within ± 15 c
  (`PJ_FRETLESS_JI_LIM`; `PJ_FRETLESS_JI=0` off). C2 under a piano's E3: +10 c, its 5th partial
  beating 0.69 Hz against the piano's 2nd since the grand's table was made continuous (its E3 4.6 c
  under tempered); under C3 E3 G3 0 c; G1 under B2 F3 +9 c. With `PJ_BAND_PIANOTUNE` (1, on by default since
  2026-12-04, heard and approved; 0: tempered) the band hears a piano where its table tunes it: C2 leans +6 c, beating 0.09 Hz;
  under C3 E3 G3 -4.9 c (the piano's C3 -5.4); G1 under B2 F3 +4.7 c. The winds that tune by ear
  hear the piano so too. A chord
  changing over a held note is followed at most 1 c/ms (no change under 25 ms), changes under 2 c
  let be; with nothing to hear, back to equal temperament in ~3 s. The fretless writes its tuning
  back (`Performer::tuning`); the winds (brass and reeds) tune by the same rule and hear it
  (MIDI files, below).
- **GM 36 in a file:** the fretless, except in a jazz trio's file (a piano and GM 33 or 36: the
  user's bushgrafts files, where GM 36 is the upright): there the double bass, as before.
  `-reinstrument double-bass=fretless-bass` forces it (then without slides).
- Not yet: the mwah high on the neck (from the 12th position the steeper angle keeps a v120 G3 off
  the board, where FluidR3's G3 blooms most), the slide's squeak, finger buzz on a light touch, the
  second polarisation's friction on the board, a velocity table for `-play`, the organ, choir and
  flutes tuning to the fretless. About 1.2x the finger bass's CPU with the chorus.

### Concert harp

`-inst harp` (GM 47, Orchestral Harp; `research/harp.md`, `src/harp.cc`, `src/harpinst.cc`,
`tools/harpboard.py`): a pedal harp of 47 strings, C1–G7; notes outside are moved in by octaves.

- **Strings:** the Elysian's lengths and gut gauges, Camac's wires and Galli's tensions: nylon at
  the top (F6–G7), gut in the middle (A2–E6), steel wound with silvered copper below (C1–G2), all
  tuned flat on their full length (the pedals up: C-flat major) but the three without discs (C1,
  D1, G7). Each string is its modes up to 8 kHz (the wires 6 kHz) in two directions: in the
  strings' plane, where it pulls on the board at 35°, and across it, which only the board's
  turning under the eyelet takes (10–15 dB less). Across, each partial lies 0.05–0.3 % above the
  other, so a string plucked between the two swings in an ellipse that collapses and swells. It
  loses to the air (Stokes) and in its material as it bends (gut and nylon: some ten partials
  live), to its ends (`PJ_HARP_NECKR`, 700 kg/s: fitted, with the board, to the one string
  measured, C-flat 3, 10 s), and to the board. A swinging string is tighter: a loud note starts a
  few cents sharp and settles, and the tension's swing pulls on the board along the string, at
  twice each partial and their sums (the "phantom partials" that fill in what a pluck in the
  middle leaves out). Gut is alive: each partial a few cents off, its loss ±25 %.
- **Pedals:** seven, one for each letter in every octave; the natural disc shortens a string by a
  semitone, the sharp disc by another, retuning its modes where they stand (a pedal moved under a
  sounding string bends it).
- **Board:** spruce, 1.42 m, 50 to 10 cm wide, 11.5 to 2.25 mm thick, the grain across, a string
  bar down its middle, on a grid of 1 cm, coupled with the 29 litres of air in the box breathing
  through its five back holes. Fitted to Le Carrou's measurements: T1 153.5 Hz and A0 172 Hz, the
  air two thirds of A0, 200 g on the board lowering them 6.3 and 4.0 Hz (measured 5 and 3.5);
  broad resonances above 2.4 kHz. Every string meets the board at its own point on the centre
  line: what one string gives the board every other feels, and those whose partials meet ring
  along (the halo). The sound: the board in 5 cm patches and the holes' air, each heard after its
  own distance by two microphones 2 m in front. The strings at T1 and A0 (D3–F3) are the loud,
  short ones; the lowest wires are heard by their overtones.
- **The pluck:** the finger pad (2 cm) takes the string in the middle (0.37–0.42 of its length
  from the board), draws it 0.5 mm × 18^(velocity/127) aside (a string shorter than 17.6 cm less),
  mostly in the strings' plane (the thumb 17° off it, the fingers 20–26°, each pluck its own),
  and lets it slip in 2–3.5 ms, carrying it 0.3–1.5 mm further: it leaves with both displacement
  and speed. A finger holds a gut or nylon string with 14 N at most (`PJ_HARP_FORCE`, neared softly; 0: no limit), so a
  short string is drawn less far and a loud treble note starts some 25 cents sharp, not 50 to 140. The discs' prongs
  do not graze a loud string (`PJ_HARP_DISC_GRAZE`, 0; 1: as before 2026-12-31, a badly regulated harp's buzz, which
  took 10–17 dB of a fortissimo's fundamental away); a moving pedal's buzz stays (`PJ_HARP_DISC_BUZZ`). The E4 and F4
  strings, whose fundamentals fall between two of the board's resonances and came out 10–14 dB weak, drive it 8 and 6 dB
  more with those (`PJ_HARP_EVEN`, 1; 0: not). A finger landing on a sounding string stops it first. The brightness control from
  1.6 plucks près de la table (0.06–0.12 of the length: brittle, guitar-like).
- **The harpist:** each pitch on the string that already gives it, else on the letter whose
  pedal moving disturbs least (not one whose strings ring or were just played): E sharp or F, B
  sharp or C, as the pedals stand; the pedals set to the song's key first (`PJ_HARP_PEDALS`, C to
  B as `b`, `n` or `#`: the harpist's own setting). A ringing string whose pedal must move is
  damped first. The feet (`PJ_HARP_FEET`, 0: every pedal at once, as often as asked): the left
  works D, C and B, the right E, F, G and A, one pedal at a time; a foot moves again 0.12 s after
  its last at the soonest (`PJ_HARP_FOOTMIN`), the note waiting for it at most 0.05 s
  (`PJ_HARP_FOOTLATE`), and a move within 0.25 s of the foot's last (`PJ_HARP_FOOT`) is avoided
  where another spelling serves. A chromatic line is spelled the way it goes (up the letter just
  played raised, down lowered), a pedal going back to the key's position is free, and only strings
  that were played and still sound keep a pedal still (`PJ_HARP_SPELL`): a chromatic scale in
  sixteenths at 120 bpm moves the pedals six times each way (twelve and nine before). The left hand takes the bass, the right the treble, four fingers each (the thumb on
  the highest note). Chords of three or more notes are rolled up from the bass, 18–30 ms from
  string to string (louder, quicker; `PJ_HARP_ROLL`), unless they come under 0.25 s apart; two
  notes together. Played from a file a rolled chord begins before the beat, half its span (`PJ_HARP_ROLLAHEAD` 0.5) and at
  most the harp's lead (`PJ_HARP_LEAD` 0.06 s; its keys come that early and everything else waits it out; 0: rolled from
  the beat, as before 2026-12-05). Single notes under 60 ms apart, each 1–4 semitones on, are a glissando from the
  third: the finger slides across without stopping, every string between two notes of the run
  sounds, and the strings it passes over are set, if their pedals are free, to pitches of the
  run (a diminished-seventh glissando sounds four pitches to the octave on every string). A lone
  note at velocity 20 or less, between E3 and A6, is an octave harmonic of the string below (the
  side of the hand at its middle, the thumb plucking; `PJ_HARP_HARMVEL`), if it is also at most half
  the part's recent touch (from the fifth note; a quiet piece stays plucked; `PJ_HARP_HARMREAD=0`: any).
- **Damping:** the strings ring on when keys are let go. The palms damp the strings below C5 at a
  rest (no key held for a beat; `PJ_HARP_REST`) and every string at the song's end; the left hand
  stops the bass strings it played that are not in the new harmony when the bass moves; a note let
  go within 0.1 s of its pluck, not in a quick passage, is étouffé where the keys round it are long
  (a line of short keys rings on; `PJ_HARP_STOPREAD=0`: every one). The sustain pedal: laissez
  vibrer, no damping. `PJ_HARP_VERBOSE=1` prints every pluck (and its pedal), every glissando.
- Measured (`tools/test.py`): in tune within 4 cents C1–G7 once a loud pluck has settled; decays
  C2 11 s, A2 9, C4 7, A4 4, C6 2.5, C7 and G7 0.9 s (research's 10–20, 10–15, 7–9, 5–6, 2–3,
  0.5–1); 33 dB from velocity 16 to 127 (FluidR3 30). Against FluidR3's Orchestral Harp (a sample
  set, each zone levelled): as even from E1 to B5 and as much quieter at the top (FluidR3 15–18 dB
  under its middle from B5 up; here 8–24 dB from A6 up), but the T1/A0 strings (D3–F3) up to 14 dB
  over the middle and C1–D1 10–18 dB under it (FluidR3: within 5 dB); brighter in the middle
  register (C4–G5: the second to fourth partials 8–37 dB under the fundamental, FluidR3's 21–64);
  longer in the bass and middle (A2 10 s, C4 8 s against 5 and 3.4: the research has 10–15 and
  7–9) and shorter at the top (C7 0.9 s against 3.4: the research has 0.5–1).
  Not yet: xylophonic sounds, nails, bisbigliando as a written tremolo, the box's standing air waves above 250 Hz, measured directivity. About 17 % of a core with
  every string ringing (the strings are always computed while the harp sounds: the halo).

      ./pajupilli -inst harp -seq "on 36 80 on 48 80 on 55 80 on 64 80 on 72 80 wait 2 on 72 15 wait 1.5"

### Church organ

The church organ (every stop of its disposition built; the first three ranks below, the rest after; `src/organ.cc`, `src/organpipe.h`, `src/organbox.h`,
`research/church_organ.md`), C2-C7, each key its own pipe: an air jet crossing the mouth (its travel a
quarter period, deflected by the flow there and by the field around the mouth, a tanh of the
deflection entering the pipe, its turbulence) driving the column's modes, whose flow deflects the jet
in turn: a self-sustained loop, float32 at 48 kHz.

- `-inst gedackt-8`: the Schwellwerk's Gedackt 8', stopped wood (odd modes: the twelfth ~-18 dB, the
  octave ~-55), voiced against a recorded Bourdon 8' (GrandOrgue's demo sample set, measured in the
  scratchpad only). More wind below C5 (`PJ_GEDACKT_AIR`: a wider bass mouth; the mouth radiates its
  flow's rate of change, ~6 dB an octave weaker for the same flow), narrower mouths above
  (`PJ_GEDACKT_TREBLE`): an even level. The jet's own flow radiates low-passed (4 poles at 2x the
  pitch: its asymmetry gives the even harmonics without a buzz). A breath (a hiss around 1-5 kHz) and
  each note's puff (the wind rushing through the opening pallet, the jet turbulent until the tone
  locks: ~25 dB over the breath, ~200 ms in the bass, ~40 at the top; `PJ_GEDACKT_PUFF`).
- `-inst rohrgedackt-8`: the Positiv's Rohrgedackt 8', a metal chimney flute. Since 2026-12-04 its
  chimney is a tube (`PJ_ROHR_TUBE`, 1; 0: the old drawn lift): a stopped body with an open tube
  `PJ_ROHR_TUBED` (0.25) x its diameter through the stopper, its length set so that one of the pipe's
  resonances falls on harmonic `PJ_ROHR_CHIMNEYK` (5). The pipe's resonances come from the two lines:
  inharmonic (the 3rd at ~2.8 x, the 5th exactly on 5), the even harmonics no longer at a stopped pipe's
  antiresonance, the chimney's top a source of its own (`PJ_ROHR_TOP`; its radiation loss by the body's
  scale, `PJ_ROHR_SCALE`, 0.8 x Töpfer's normal). Voiced for it: `PJ_ROHR_BFRAC` (0.12, the languid
  against the jet's swing), `PJ_ROHR_BRIGHT` (0.6 off the tilt), `PJ_ROHR_TUBEROLL` (6). At C2/C4: the
  octave -34/-32 dB, the twelfth -21/-24, the 5th -24/-30 (the Gedackt's -16/-22 and -34/-37).
- `-inst principal-8`: the Hauptwerk's Principal 8', open metal at normal scale, voiced against a
  recorded Montre 8' (GrandOrgue's demo set): the octave ~-9 dB (-14 at the top), the 3rd ~-20, the
  4th ~-20, harmonics to the 12th; speaking ~230 ms at 8' C, ~70 at middle C, ~20 at the top. An
  open pipe sounds from its **mouth and its top** (half a wavelength above: the odd harmonics
  breathing out of both ends in phase, the even ones in opposite phase, so a listener below the
  gallery, the top farther than the mouth, hears the octave). Its octave comes from the jet: the
  languid set against the jet's swing (`PJ_PRIN_BFRAC`), the jet in the pipe more than half of each
  period, its flow asymmetric; the voicer's octave (`PJ_PRIN_OCT`) on the even modes. Its bass,
  C2-F3, stands in the **façade** in front of the main case, the rest on the Hauptwerk's chest inside
  (C side left, C# right).
- `-inst organ`: a registration, `PJ_ORGAN_STOPS`, a comma-separated list of the stops built (default
  `principal8,gedackt8,subbass16`), every manual coupled to the keys; the Pedal's stops play the lowest
  key held below G3 (`PJ_ORGAN_SPLIT`, 55: the bass line), or every key when only pedal stops are drawn.
  The 37 stops of the research's selection (`src/organ.cc`'s `kStops`; research/church_organ.md §6),
  each regulated against the Principal 8′ as a voicer does on site (its output only), their pitches pure to the
  harmonic (a mutation tuned to its partial, not to equal temperament):
  - **Hauptwerk:** `principal16` (its bass in the façade too), `principal8`, `fluteharm8` (the Flûte
    harmonique: from G3 up double-length pipes overblowing to the octave, round and singing; its modes
    stretched off the harmonics by the hole, the 2nd under the 3rd, the 4th far down, `PJ_ORGAN_HARMFLUTE`), `octave4`, `quinte223` (2⅔′), `superoctave2`, `rohrflote8`, `mixtur5`
    (2′: 2′ 1⅓′ 1′ ⅔′ ½′ at C, breaking back an octave at each c), `cymbel3` (½′, breaking each octave);
  - **Schwellwerk** (in its two boxes): `gedackt8`, `bourdon16`, `flute4`, `nasard223`, `waldflote2`,
    `terz135` (1⅗′: with the Gedackt, the flute and the Nasard, the cornet), `gamba8` and `celeste8` (the
    strings: narrow pipes, their upper modes keeping their Q, the jet driving them nearly as hard as the
    fundamental, voiced against a recorded Gamba 8′; the bass octave bridged, its voicing towards the
    Principal's, as real string basses are; from C3 up a frein harmonique before the mouth: its loss
    lowers the narrow pipes' Q (~5 Hz more bandwidth on every mode), brakes the octave's precursor and
    lets them take a string's low cut-up, so the middle speaks promptly and surely, C3 ~140 ms and
    middle C ~110 to 90 % in the box (were ~225 and ~160, the octave leading, the fundamental
    stalled), its level and spectrum as before (`PJ_GAMBA_FREIN`, Hz; 0: none); the céleste from
    tenor C, ~6 c sharp: a slow beat; the Salicional a milder string, 0.6 of the way from the
    Principal's voicing, `PJ_ORGAN_SALICIONAL`);
  - **Positiv:** `rohrgedackt8`, `posoctave4`, `gedacktflote4`, `sesquialtera` (2⅔′ + 1⅗′);
  - **Pedal** (two towers at the case's sides, behind the case and the façade: its flues' breath and
    puff low-passed at ~800 Hz and 6 dB softer, `PJ_PEDAL_NOISELP`; the towers' direct sound softened
    above ~2.5 kHz, `PJ_PEDAL_LP`; its reeds on their open chest inside the case, their sound shelved
    5 dB down above ~300 Hz, `PJ_PEDREED_CASE_DB`, `PJ_PEDREED_CASE_HZ`; every reed's topmost resonator
modes fade out over the last six, else the last one rang the harmonic above it, a narrow spike
6-12 dB over its neighbours at ~17x the pitch: the Posaune from B1 up penetrating): `subbass16`, `octavbass8`, `choralbass4`, `pedmixtur4`
    (2⅔′ 2′ 1⅓′ 1′), `posaune16`, `untersatz32` (stopped, C 16.35 Hz), `principalbass16`, `violonbass16`
    (a string bass, a string from its own bottom up, `PJ_ORGAN_VIOLON`), `pedtrompete8`;
  - **the rest of the user's disposition** (beyond the research's 37; all 53 but the unwanted Vox
    humana): `salicional8`, `blockflote4` (Hauptwerk); `swprincipal8`, `swoctave4`, `pleinjeu4`
    (Schwellwerk); `posprincipal8`, `gemshorn8` (conical: weak even harmonics, `PJ_ORGAN_GEMSHORN`), `posoctave2`, `quinte113`, `sifflote1` (the last two
    breaking back in the top octave), `scharf4`, `dulcian16` (a short-resonator reed, buzzy, `PJ_ORGAN_DULCIAN`), `chamade8` (the Trompette
    en chamade, the loudest and brightest stop, horizontal on the Rückpositiv's front, its bells out over
    the rail aimed into the nave, `PJ_ORGAN_CHAMADE`) (Positiv); `gedacktbass8`, `contraposaune32`, `klarine4` (Pedal);
  - **the reeds** (`src/organreed.h`): `trompete16`, `trompete8` (Hauptwerk), `fagott16`, `trompette8`, `oboe8`,
    `clairon4` (Schwellwerk), `cromorne8` (Positiv), `posaune16` (Pedal). A brass tongue, tuned near
    the pitch, beating against the shallot as the wind closes it; the flow through its gap (Bernoulli's
    √ of the pressure across it, viscous near none) and the resonator's modes solved together each
    sample (2x oversampled); a cone's every harmonic (trumpets, oboe, bassoon), the Cromorne's
    half-length cylinder its odd ones, up to ~5 kHz (16 .. 80 modes, `PJ_ORGAN_REEDTOP`, 0: 16 as
    before, when the Posaune's low C had nothing above 523 Hz), their radiation growing as voiced up to the
    16th mode and falling above it as (16 / k)^`PJ_ORGAN_REEDFALL` (1); each reed's trim lowered by what
    that added, so its balance stays (the pedal's 16' and 32' ~11 dB); the resonator's top radiating through a band around ~1.3-1.5 kHz
    (the recorded Trompette's and Hautbois's harmonics there louder than the fundamental). Voiced against
    GrandOrgue's Trompette 8′ and Hautbois 8′. The treble (C5–C7 at 8′): the band rides on the 2nd
    harmonic once the pitch reaches half of it (a small resonator's top radiates higher), so the top
    keeps the middle's spectrum instead of thinning to a sine, and every pipe from middle C up is
    regulated to an even line (it rose ~27 dB to C7). The bass's wind nearer the tongue's closing,
    0.95 of it below 100 Hz (0.9 from 200 Hz; `PJ_REED_BASSP`, 0.05): at 0.9 a 16′ reed's heavy
    tongue grew from rest over 150–300 ms, a short pedal note over before the Posaune spoke; now it
    reaches −6 dB within ~40–100 ms, its narrower gap's lesser wind made up in its level (0.97 and
    more choked it on a long note). The Clairon breaks back at c‴ (key 84): its top
    octave a reprise at 8′, no reed above C7. A reed does not hear the room (its boot's pressure is
    hundreds of times the field at its top). Its pitch follows a retuning unevenly (a plateau, then
    steep; a 16′ reed's bistable at places): calibrated by secant steps and, where that fails, the best
    of a fine scan. ~50 ns a pipe-sample (under 2x a flue). At a key's release every reed's turbulence
    follows its foot's pressure down as p^`PJ_REED_RELNOISE` (4) and not back up, and its tongue is
    damped as the pallet closes by `PJ_REED_RELDAMP` (20) x its own damping (x (65.4 Hz / f)^
    `PJ_REED_RELDAMPEXP`, 0), its closing time x `PJ_REED_CLOSE` (1): without them the reeds' 4-12 kHz
    band swelled 8-16 dB for ~100 ms after key-up in the bass (`PJ_REED_RELEASE=0`: as before
    2026-12-04; the Posaune 16′ keeps its own `PJ_POSAUNE_REL*`, Organ.md). The Posaune 16′'s air, the
    turbulence through its tongue's gap (loudest as it speaks, and its release's hiss, mostly over 6 kHz), is
    `PJ_POSAUNE_NOISE_DB` (-6 since 2026-12-18, the owner: "posaune16 should have 6 db less puffing sound";
    Janakkala's Posaun 16′ too; 0: as before): the Passacaglia's opening theme 3.5 dB less over 6 kHz.
    Each Posaune pipe's wooden resonator is its own build (every box of a different tree, its density and
    grain, dried its own way, perhaps leaking at a joint; the owner, 2026-12-18: "the pipes shouldn't sound
    exactly the same"): drawn per pipe, its effective length +-0.3 % (its modes against the tongue: its colour
    and a cent's pull), its modes' stretch 0.002 x (1 +- 0.5), its wall losses' Q x e^(+-0.15), one pipe in four
    leaking (Q / (1 + leak / k), leak 0.1-0.4: the lowest modes the most), its level +-0.5 dB, the stop
    regulated back by 0.3 dB (`PJ_POSAUNE_WOOD`, 1, scales the spreads; 0: all alike; `PJ_POSAUNE_WOOD_TRACE`
    lists each pipe's draw). Both organs' Posaune 16′; they stand in the pedal towers behind the case, as built.

  E.g. the plenum: `PJ_ORGAN_STOPS=principal8,octave4,quinte223,superoctave2,mixtur5,cymbel3,subbass16,octavbass8,choralbass4,pedmixtur4`;
  the cornet: `gedackt8,flute4,nasard223,waldflote2,terz135`. A compound stop's ranks (the Mixturen, the
  Cymbel, the Scharfs, the pedal's Mixtur, each rank breaking back by the key's octave; not the Sesquialtera,
  a solo colour of fixed ranks: 3-5 small pipes at each key, each with the treble's puff) puff
  `PJ_ORGAN_MIXTURE_PUFF_DB` (-15 since 2026-12-17, by ear of 0, -8, -12: "-12 db is good, but could be -15 db"; 0: as before) under a single stop's: in the
  Toccata's pleno the Mixtur's puff stood at -18 dB of its tone in 2-6 kHz, the 2′'s at -23, the 8′'s at -37. The small ranks, 2⅔′ and smaller (all from tenor C over C5, where the treble's puff is x6.3), puff
  `PJ_ORGAN_SMALLRANK_PUFF_DB` (-12, since 2026-12-17, heard "good"; 0: as before) under it: in BWV 541's pleno the
  2′'s stood at -15 dB of its tone, over the 4′'s -22 and the 8′'s -33.
  `PJ_ORGAN_PUFF_EVEN` (1, since 2026-12-19; 0: as before) evens the manual flues' puff over the compass by each pipe's
  own pitch: +9 dB at C4, +4 at C5, -3 at C6, -6 at C7 (the stopped pipes' filling x `PJ_ORGAN_PUFF_EVEN_STOPPED`, 0.15);
  against the held tone (A-weighted) the Principal 8' went from -36 dB at C4 and -17 at C7 to -27 and -23.
  `PJ_ORGAN_PUFF_DB` (0) trims every flue's puff, for measuring.
  The families: stopped wood (the
  Gedackt's voicing), chimney (the Rohrgedackt's), open principal (the Principal's), open flute (a wide
  scale: the octave ~-20 dB, the upper harmonics falling fast). The smallest pipes (above 2.5 kHz) run
  2x or 4x oversampled and their jets are deflected by the flow / their mouth's width, so even the 1⅗′'s
  top (10.5 kHz) speaks; their breath and puff as the 1x pipes' in Hz (`PJ_ORGAN_OSNOISE`, 0: the
  per-sample filters, an octave or two higher, as before 2026-12-04) and their sound brought down by a
  proper low-pass, src/decimator.h, flat to 20 kHz and 80 dB down from 24 kHz, so nothing folds back
  above 20 kHz either (`PJ_ORGAN_DECIM`, 2; `PJ_ORGAN_DECIM_TW`, 4000: the transition's width in Hz;
  1: 80 dB down only from 28 kHz, what lay at 24-28 kHz folding into 20-24 kHz as little as 29 dB
  down; 0: a plain average of 2 or 4 samples, folding their harmonics above 24 kHz back only 6-30 dB
  down). The bass reeds' resonators run in double below 80 Hz (`PJ_ORGAN_REEDDBL_HZ`; 0: in float, as
  before 2026-12-04, when the float coefficients moved their lowest mode in steps of 3-10 % and the
  Contra Posaune 32' could not be tuned closer than +5..+12 c, the 16's basses +2..+5 c; now every
  reed pipe within 1 c). The jet's delay line is long enough for the
  slowest jet (`PJ_ORGAN_JETLINE`, 0: as before 2026-12-04, when a nearly empty foot's delay wrapped
  round the line on C2, C3, C4 and their like: the release's pitch swung and its tail rang sharp). Unison pipes of a key in neighbouring rows of a chest hear each other (and can
  pull each other's pitch). The pipes' calibration (~1.5 s for every stop on 4 threads,
  `PJ_ORGAN_THREADS`) is cached in ~/.cache/pajupilli by the binary and the `PJ_*` settings. A flue pipe
  costs ~30 ns a sample, a reed ~50: rendered by blocks of 16 samples, each enclosure (its pipes and
  their field) on its own thread (they meet only in the wind: its pressures read at a block's start,
  its flows averaged over the block), on 3 threads (`PJ_ORGAN_RENDER_THREADS`) the full organ (all 53
  stops) with eight keys held renders ~1.4x faster than real time on a busy machine, the 37 ~2x.
- `-inst gedackt-rohrgedackt`: both drawn, the manuals coupled: every key sounds both, from the boxes
  and from the rail; the swell box's air ~0.6 C warmer than the church's (`PJ_SWELL_WARM`), so its
  Gedackt stands ~2 c sharp and the two flutes beat slowly.

**The divided chest, the enclosures:** every division stands on a divided chest, the C side (C, D,
E, F#, G#, A#) on the left, the C# side on the right, the biggest pipes at the outer ends: chords
spread across the gallery (an even interval stays on one side, an odd one crosses: every triad spans
both). The Gedackt stands in **two swell boxes** high on the gallery (~2.6 x 2.4 x 1.6 m, ~5 m apart;
its bass octave offset along each box's back wall); the Rohrgedackt in the **Rückpositiv**'s open
case at the gallery rail (its halves C left, C# right; nearer: ~6 ms ahead of the boxes; 2.8 x 3.1 x 1.1
m, hung on the parapet, its ranks in rows ~7 cm apart from the front to the back, each row its own
depth for the case's modes and its paths, `PJ_ORGAN_RPCASE`; 0: the old 2.2 x 1.4 x 0.7 m box). Each
enclosure is a small room (four delay lines: the round trips across it, an oblique one; Jot damping):
each pipe's mouth drives its modes as their shapes are at the mouth, hears the field there (by
reciprocity, ~ 1 / its pitch: the jet moved by the acoustic velocity) and its chest neighbours (a whole
tone and two away), and is calibrated in tune where it stands (all within the designed +-0.5 c and
the box's warmth). Out through the opening: each pipe's direct sound (delayed by its distance to the
front) and the box's field, taken over the whole opening: only its share coherent towards the
listener (below c / (2 sqrt(area)), ~70 Hz, falling as 1 / f above) joins the pipes' direct sound; the
rest, the same power, radiates as a diffuse source of its own (in the church into the nave's late
field on its own input, elsewhere to the two microphones as two places on the opening), so no key is
dead where the box's few modes stood against a pipe (`PJ_ORGAN_BOXFIELD`; 0: read at one point, as
before 2026-12-04, the levels too). **The swell pedal** (the dynamics, `-dyn`, the knob; the breath
controller) opens both boxes' shutters: 0.5 (the default) ~3/4 open, 2/3 and up fully; closed, ~14 dB
quieter and dark (600 Hz .. 16 kHz), the box ringing longer (0.6 s against 0.3), its walls leaking
the bass. **To the two microphones in the nave:** below ~300 Hz they hear every enclosure alike (the
bass's wavelengths against the gallery's width, the church's field everywhere: 8' C within ~1 dB
left to right), above it a few dB more on the enclosure's side (the swell boxes ~6 dB, the
Hauptwerk and the Positiv ~3: `PJ_ORGAN_WIDTH`); spaced microphones' time difference optionally
(`PJ_ORGAN_ITD`, s: off by default, as it combs the mono sum). No velocity (a pallet opens the same however the key is struck), no sustain pedal. The
wind (its blower and sag) and the church's room are below. ~15 % of a core for the three ranks together in random playing.

**The wind** (`src/organwind.h`, research/church_organ.md §4a): a small network solved every sample.
A centrifugal blower (Q = Qmax √(1 − P/p0), shut off at 1.25 × the working pressure; Qmax 570 L/s,
~34 m³/min, `PJ_WIND_QMAX`) fills a plenum; a regulator per division (Hauptwerk, Schwellwerk, Positiv, Pedal)
feeds its chest through a valve that opens as the chest's pressure falls (stiff and well damped, a
modern organ: `PJ_WIND_STIFF`, `PJ_WIND_VALVE`, `PJ_WIND_DAMP`). Every sounding pipe draws its flow
(~3 L/s at 8' C, ~0.5 at middle C, a few hundredths for a mixture's smallest, ~ √ its foot's
pressure) and its jet runs on its chest's pressure, so a sagging wind makes the pipes flat and a
little softer by themselves (~0.5 c per 1 %, `PJ_WIND_PITCH`). One note: nothing moves; a hymn's
plenum: a few tenths of a percent; the full organ, all 53 stops, with a 10-note chord held (~290 L/s):
the blower falls behind, the chests sag ~8 % over a second or two
and every flue droops ~4 c (the user's "struggle"), recovering when the keys are let go. A relief valve spills above +1 %. **The tremulants** (draw
`tremsw`, `trempos` among the stops): a vent in the division's reservoir thrown open by a small
pneumatic motor (filled from the wind, it trips the vent at 0.85 of the working pressure and empties
through it): ~5.4 Hz and ~9 % peak to peak alone, slower and deeper under a big chord (5.3 Hz, 12 %
with the full swell), every pipe following in pitch and level by itself (`PJ_TREM_RATE` 5.5 Hz
unloaded, `PJ_TREM_VENTG`; the Positiv's a little quicker and lighter; `PJ_TREM_VENT=0`: the old
beater, ±8 L at 5.5 Hz, `PJ_TREM_DEPTH`). **The tremulant in `-play`** (2026-12-04): the plan draws
it by the repertoire's practice (`PJ_ORGAN_PLANTREM`, 1; 0 never): the gentle one (`tremdoux`, its
vent `PJ_TREM_DOUX` 0.6) on a slow cantus firmus's melody (to `PJ_ORGAN_TREMBPM` 90 bpm), Janakkala's
one tremolo for the whole organ (`tremall`, its motor asked `PJ_TREM_WHOLELOAD` 1.22 more), never with
the céleste or the plenum; `PJ_ORGAN_TREM=sw|pos|both` draws it with every registration of the plan.
Its rate by the beat (`PJ_TREM_SYNC`, 1; 0 its own): the subdivision (eighths, triplet eighths,
sixteenths, sextuplets) nearest its own rate within `PJ_TREM_SYNCTOL` (0.10), else its own; changed
only at a tempo change holding `PJ_TREM_SYNCHOLD` (8 s); `PJ_TREM_SYNCLOAD` (1.017) the motor's
rate asked over the rate wanted; the phase free. **The pallet boxes** (`PJ_WIND_BOX`): each chest behind
its conveyance's air, damped; 0.6 m³ of its own air (`PJ_WIND_BOXL`, litres; 0: ~19 Hz from
`PJ_WIND_BOXHZ`, `PJ_WIND_BOXZ`, as before), ~24 Hz. **The key channels** (`PJ_WIND_GROOVE`, 2 L
at middle C, the bass's wider; the pedal's x `PJ_WIND_GROOVEPED` 4; `PJ_WIND_PALLETG` 108 L/s a
pallet fully open): each key's channel on each chest fills from the box as its pallet opens, and
the pipes' feet with it (`PJ_WIND_FEET`, 0.3 L per L/s of a pipe's flow): the box dips ~0.3 % a
key within 3 ms and recovers in ~10 ms, a 4-note hymn chord ~1.1 %, a 6-note 1.6 %, a full chord
with couplers 3-4.5 % (was 0.26, 0.32 %); the held sag the same. `PJ_WIND_GROOVE=0
PJ_WIND_FEET=0 PJ_WIND_BOXL=0`: as before, to the bit.
The pipes read the wind sample by sample (`PJ_WIND_SMOOTH`); `PJ_WIND_FIX` holds it, `PJ_WIND_TRACE`
logs it. The pipes alone droop ~0.25 c a %, `PJ_WIND_PITCH` the rest. **Registrations by name** in `PJ_ORGAN_STOPS`, alone or with stops:
`foundations`, `plenum`, `plenum16`, `grandjeu`, `cornet`, `sesquialtera`, `strings`, `soft`,
`tutti` (all 53 but the Voix céleste, which beats against the chorus), `tutti37` (the research's
37). In a list of stops `sesquialtera` is the stop; alone, the registration. `PJ_VIOLON_FREIN` (92.5 Hz): the
violon's frein harmonique from this pitch up; 46.25: on its lowest 19 pipes too. `PJ_WIND=0`: steady wind.

**The crescendo roller** (`-inst organ-crescendo`, or `crescendo` in `PJ_ORGAN_STOPS`): every stop
built, drawn by one control (live: K1; `-dyn`; in `-play`, CC11): silence at 0, then ppp (the swell's
Gedackt and the Subbass, the boxes closed), pp (the Gamba, the swell's Flûte 4′, the Salicional), p
(the Positiv's flutes, the Gemshorn, the Gedacktbass), mp (the 8′ flutes, the Bourdon 16′, the swell's
Principal, the Octavbass), mf (the Principals 8′ and the Octaves 4′, the Principalbass, the
Violonbass), f (the Principal 16′, the 2′s and mutations, the Mixtur and the Plein jeu, the pedal's
chorus), ff (the Hauptwerk's Trompete 8′, the Oboe and the Cromorne, the Cymbel and the Scharf, the
Positiv's mutations, the pedal reeds 16′ and 8′, the Untersatz 32′), fff (the swell's reed battery,
Fagott 16′, Trompette 8′, Clairon 4′; the Trompete 16′, the Dulcian, the Klarine, the Contra Posaune
32′, the Trompette en chamade): each stop at its point of the roller, drawn or retired at once on the
keys held; the swell boxes opening from closed at ppp to open at mf; ~20 dB (K-weighted) from ppp to
fff, each step louder: from mf on +1.4, +1.9 and +1.6 dB (a held chord, averaged over three), the reeds
regulated against the Principal 8′ (the Trompete +2 dB, the chamade +5).
`PJ_ORGAN_SAY=1` prints the dynamic as it changes.

**One 88-key keyboard as the whole organ** (`-inst organ-88`): its keys in zones: A0-B2 the Pedal
(an octave up: C1 plays the 16′ C, 32.7 Hz), C3-E4 the left hand on the Schwellwerk (an expressive
colour, its box following the level), F4 up the right hand on the Hauptwerk (at ppp-p the Positiv, the
Hauptwerk too loud there; the top octave folded into the manuals' compass); K1 the level: silence,
then ppp .. fff, each division at its rung (`src/organplan.cc`'s ladders). `PJ_ORGAN_SPLITS=48,65`
moves the zones' borders, `PJ_ORGAN_PEDAL_UP` the pedal's transposition.

**Playing by manuals, a piece's registration plan** (`src/organplan.h`): from an organ part's notes by
track, made by rules (no tables per piece): the pedal is the lowest track staying in the pedal's
compass, mostly one voice, clearly under the rest; a trio (two one-voice upper tracks crossing in one
range; a rare double note, under 2 % of a track's time, still one voice: BWV 530's left hand holds two
once) gets the right hand on the Hauptwerk and the left on the Positiv, contrasting colours as strong,
one registration; otherwise
the hands play the Hauptwerk and each large part (the tempo's big changes: a passacaglia and its
fugue) builds from mp (or f) to fff in 8-bar phrases, a step at a time, nudged by its texture; where
the pedal rests for a phrase the hands go to the Positiv (the thinnest phrases to the swell), two
steps softer. For BWV 582 it finds the pedal, the manualiter variations 11-15 and the fugue's
episodes, and builds the Passacaglia from mp to fff at variation 17 and the fugue from f to fff; BWV
525 it plays as a trio. The model plays a key on a division (`OrganModel::openOn`), with couplers
(`sw-hw`, `pos-hw`, `hw-ped` ...) and octave couplers on a manual's own chest (`sw-super`,
`sw-sub`, `hw-sub`, `pos-super` ...: no pipe past C2 or C7; the grand choeur takes the swell's at ff
and fff, `PJ_ORGAN_OCTCOUPLERS`) in `setRegistration`; with no pedal track, the pedal takes the
bass line's key below G3: the lowest, but not a key held on from before when the bass lets go
(`PJ_ORGAN_BASSLINE`). A channel whose expression (CC 11) moves opens and closes the swell boxes
itself, over the plan's openings (`PJ_ORGAN_FILESWELL`). The calibration prints the pipes it left
more than 5 c off or mute (`PJ_CAL_WARN_C`). `organ-88` keeps a line crossing a split on its
division within 4 semitones (`PJ_ORGAN_SPLITHYST`).

**In `-play`** an organ part (General MIDI's church organ: `organ-plan`, every stop built) is played by
its plan: every channel on the organ joins one part, its lines each channel's tracks; the plan is
printed with each change's registration on every division. A manual's key beyond C2–C7 is played
octaves in (`PJ_ORGAN_FOLD` 0: silent); a pedal track with a key under C2 is raised an octave for the whole piece, the 16' stops then sounding the file's pitch (`PJ_ORGAN_PEDALUP` 0: as written, the keys under C2 silent); a fitting track is played as written. The planner first recognises the kind of
piece: a trio (the right hand on the Hauptwerk, the left on the Positiv, the left moving to the swell
at each section), a cantus firmus (the melody on the swell's cornet, the accompaniment on the
Positiv's flutes), a meditative piece (slow, long notes: the swell's Gamba and Voix céleste), a chordal
one (the romantic grand chœur: the fonds coupled, the swell opening, the reeds at the climaxes), a
contrapuntal one (the organo pleno: Principal 8′ 4′ 2′ and the Mixtur, the pedal's principals and
Posaune; a step more at each new section; a section whose pedal is busy, 2.5 notes a second or more in a third
of its phrases with the pedal (`PJ_ORGAN_PEDAL_BUSY`, 2.5; 0: as before), drawn without its slow speakers, the
open 16′ and 32′ flues (~215 ms to -3 dB at C2) and the 16′ and 32′ reeds, the Subbass 16′ their 16′: the owner,
2026-12-17, heard "good"), a long contrapuntal one (built up phrase by phrase); the
sections are the tempo's changes and the general pauses (each a little more than the last, a clearly
slower one less). Each division keeps its own stops (no couplers but the grand chœur's), so each line
has its own colour; but at ff and fff the manuals are coupled (Koppeln, `PJ_ORGAN_KOPPEL`, 1; 0: none, as before
2026-12-18; the owner: "using organ without the koppels is conservative in volume and expression"): a manual the
hands play takes the other two manuals' pipes on its keys too (Pos/HW and SW/HW on the Hauptwerk; HW/SW and Pos/SW
on the swell; HW/Pos and SW/Pos on the Positiv), so a chord sounds 3x the pipes. A coupled manual brings its
principal chorus only (Principal 8′, Octaves, its Mixtur or Scharf; at fff the swell's Trompette), not its solo
colours nor a second 8′ flute: coupled with its ff colours (Cromorne, Oboe, Regal, Krummhorn, a 16′) it sounded
nasal and thick ("aesthetically it isn't a great experience"); the choruses: "better with koppeln". The Hauptwerk
is coupled to the Pedal (HW/Ped) from f wherever the pedal plays, its 4′, 2′ and Mixtur keeping the bass line
crisp (not under a cantus firmus, a meditative piece or a trio). Only a manual no line plays is coupled in (one
with its own line would lose its colour). BWV 541 from bar 28 (ff): +2.8 LU on the large organ, +1.3 on Janakkala.

The plan counts its bars in the meter that holds most of the piece, after an upbeat written as its own shorter
bar (BWV 582's file opens with a 1/4 bar: its 8-bar phrases had been 8 quarters, its changes off the variations).
From the owner's BWV 582 guide (2026-12-18), as general rules: the Hauptwerk's mp and mf a principal chorus, 8′ +
4′ then 8′ + 4′ + 2′, no flute doubling the Principal 8′ (`PJ_ORGAN_CHORUS_LADDER`, 1); one phrase with the pedal
between two without it stays in their relief on the softer manual (Var. 12 between 11 and 13;
`PJ_ORGAN_RELIEF_BLOCK`, 1); a long first section ends at fff even with more to come (the Passacaglia's Var.
19-20 in the full organ before the fugue begins at f; `PJ_ORGAN_FIRST_TUTTI`, 1); a short last section, under 16
bars, is the closing cadence, held at the peak on the full pedal (`PJ_ORGAN_CADENCE_PEAK`, 1). Each 0: as before. The pedal is detached in the Baroque styles (a quarter of each note given to
silence, 60-180 ms, more before a strong beat), held in the romantic ones. But a pedal note always
sounds its big pipes' speech and 0.1 s more (~0.26 s at 16′ D; written shorter, all of it but 25 ms):
a cold 16′ Principal's fundamental reaches −10 dB only after ~140 ms and −6 dB after ~200 ms, so a
quick line detached by a quarter (0.14-0.18 s sounding) spoke or not by a few ms, a note struck
cold nearly without its fundamental and one struck while its pipe still rang (its key released
under 0.3 s before: ~+10 dB) with it: some notes penetrating, others missing. Organists detach the
pedal less in quick passages. Since 2026-12-17 (the owner: "the bass notes from pedal should not be
shortened when the next note is not the same note again") a pedal note is held to its written end, not
detached nor lifted for a phrase's breath, unless the same key follows at once: only then the release
above, for its pipe to speak again (`PJ_ORGAN_PEDAL_LEGATO`, 1; 0: the detached pedal above). The
manuals' strong beats (a longer detaching before them) are counted in the meter in force at the note,
from the bar where it began (a file opening with a 1/4 bar, the Passacaglia's, had made every beat strong).

**Tuning by the spectra** (on; `PJ_JI_SPECTRAL=0`: the interval table above alone): each
key's spectrum from its sounding pipes' modelled partials (each pipe's harmonics as its model sounds them
alone, read once at calibration and cached; a pedal reed's through its case: a Gedackt's odd ones, a
Nasard's at 3×, a Terz's at 5×, a mixture's ranks), every two keys' partials within 36 c of each other
(`PJ_JI_SPECTRAL_WINDOW`; a key's correction still at most ±30 c) pulling their interval to where they
meet, by the weaker partial's level (the beating's depth); no partials meeting, the table's pull, a
tenth as strong (`PJ_JI_SPECTRAL_W` scales the spectra's). A third whose partials don't meet (a
Gedackt's) stays near equal temperament: it doesn't beat.

**A little life in the tuning:** each pipe ±1/4.5 Hz off its stop (`PJ_ORGAN_DETUNE_HZ`), each stop ±1/4.5 Hz
off the others (`PJ_ORGAN_RANK_HZ`), uniform, fixed; the Rohrgedackt at 0 Hz and the Gedackt +0.15 Hz as a
pair (`PJ_ORGAN_ROHR_HZ`, `PJ_ORGAN_GEDACKT_HZ`; the swell box's warmth on top), each pipe's own offset on top: two pipes beat at most ~0.44 Hz whatever their
pitch, a slow swell of a few seconds (in the bass more in cents: ~7 c at 16′ C); pure intervals and an
exact calibration alone sound clinical.

**The pajupilli intonation** (`PJ_ORGAN_JI`, on; 0: equal temperament), the project's own system:
an adaptive just intonation (relatives: Hermode Tuning, Sethares's adaptive tuning) with its own rules,
and on the organ a deliberate imperfection on top (the ±1/4.5 Hz above, the wind's droop). The held keys'
offsets solved as the flutes' (src/ensemble.cc's rules: each pair pulled to its just interval, a new key a little to equal
temperament, a sounding one near where it is, the chord's offset healing to 0 c), every pipe of a key
gliding to its offset (+-30 c, a pedal key +-15, the highest key +-10: `PJ_JI_RANGE`,
`PJ_JI_RANGE_PEDAL`, `PJ_JI_RANGE_TOP`; no glide quicker than 25 ms, none faster than 1 c a millisecond:
`PJ_JI_GLIDEMS`, `PJ_JI_GLIDERATE`): a triad's third 386 c, its fifth 702 c.

**The pitch log** (`PJ_ORGAN_PITCHLOG=file`): every pipe's frequency as it plays (two band-passes at
its pitch, its zero crossings timed once it has spoken): its mean against its tuning, the spread, the
extremes, how long it sounded; for the per-pipe tuning in context (BWV 537: the flues within +-0.3 c
on average, +-4 c at the extremes; the Posaune 16′ within -6..+1).

**The pallets and the sliders:** a pallet opens over 24 ms and closes over 30, each key's on each
division drawn afresh at every press and release, ±6 ms (`PJ_ORGAN_PALLETVAR`: a finger's, a
tracker's, a spring's unevenness; all of a key's stops on its pallet together), the bass's bigger
pallets up to 4 ms slower, the pedal's 6; a
stop drawn or retired under held keys (a plan's change, the roller) moves as a slider, over 80 ms
(`PJ_ORGAN_SLIDER`); a key struck again before its pallet has closed re-articulates its pipe a little,
not with a fresh attack.

**Each pipe its own way into the church** (`PJ_ORGAN_PATHS`, on; src/organroom.h,
research/organ_room_coupling.md): every sounding pipe's mouth, an open pipe's top and a reed's
resonator top has its own direct path and image sources to second order (the nave's walls, the vault,
the floor, the gallery's floor, its case's back), traced around the cases (an open front, the
impost's diffraction, the Rückpositiv's shadow) to a 2 m spaced pair on a tall stand, 4 m high, 10 m into the nave (as an
organ is recorded; `PJ_ORGAN_LISTENER`, `PJ_ORGAN_LISTENER_X`, `PJ_ORGAN_LISTENER_Y`; their balance
against the church's late field `PJ_ORGAN_EARLY_DB`): its own time and level at each microphone, the rows behind
darker, the pedal's towers too (`PJ_ORGAN_PEDAL_OCCL`); each enclosure's field from its opening, the
swell's through its shutters; below 300 Hz both channels alike. The church adds only its late field
for the organ (the room's own early sound for it off). ~19 % more time on full organ.

- **Bent round the edges, not cut off:** a path past the gallery's front edge, another case's
  corner or top, or out of its own pedal tower through the side is diffracted. It is not dropped.
  The model is Kurze-Anderson's form of Maekawa's chart at the pipe's own fundamental:
  - N = 2 δ / λ, where δ is the detour over the edge;
  - in the shadow, 5 + 20 log10(x / tanh x) dB, with x = √(2πN);
  - on the open side within N = 0.2, the lit side's fading loss (one edge's per leg);
  - its harmonics darker with the loss; beyond 30 dB, blocked.

  A cut path made the pedal erratic: a Posaune 16' resonator or a Principalbass 16' top above
  the gallery's line of sight had a full direct path, one just below it none. So the long pipes
  came out loud and dry, the shorter ones buried in the reverberation (the early sound's level
  over a pedal scale spread 27 dB, now 9; the path gains glide from key to key, steps under
  2 dB). `PJ_ORGAN_TAPLOG=1` prints each pedal pipe's path gains.
- **The direct sound 4 dB over the physical balance** (`PJ_ORGAN_DIRECT_DB`, 4): clearer against
  the church, less muffled. Overall it is only ~0.2 dB louder, the reflections carrying most of
  the energy.

**Only in a church.** The paths and the nave are the organ's when the piece is in the church (an organ piece is,
unless `-room` says otherwise). In any other room (the concert hall with the timpani, the hall over a continuo, a
band's studio, a `-room` given) the organ stands in that room like the others, its sound to the shared room
(`PJ_ORGAN_OWNROOM=1`: its church everywhere, as before 2026-12-03).

**A dense piece is in the concert hall.** A piece with a church organ goes to the concert hall instead of the church
when any part of it is dense: the most notes begun in any 4 s (the church's reverberation time) is 36 a second or more
(`PJ_ORGAN_DENSE`, notes a second; 0: always the church). Quick, many-voiced choruses were messy under the church's
4 s (the owner, 2026-12-12). This moves the Christmas Oratorio's Parts II, III and V (46-62 a second). A piece for
the organ alone stays in the church however dense (the Passacaglia BWV 582, 52 a second): its music is the church's. Timpani named by
their track (not only GM program 48) also take a piece to the concert hall (`PJ_ROOM_NAMED_TIMP`).

**Its own nave** (`PJ_NAVE`, on with the paths; src/organnave.h): the late field behind the pipes'
early sound is the organ's own, a 50 × 18.3 × 21.5 m stone nave (19 673 m³, `PJ_NAVE_VOLUME`) ringing 7 s
at 63 Hz, 8 s at 125, 6.5 / 5.8 / 5.3 s at 250 Hz-1 kHz, then 4.2 / 3 / 1.6 s at 2 / 4 / 8 kHz and
0.5 s at 16 kHz, where the air alone stops it (large stone churches and cathedrals as measured: St
Paul's in London, the Papal Basilicas of Rome, Wells, Notre-Dame; the sources in the header; each
octave a knob, `PJ_NAVE_T60_63` .. `PJ_NAVE_T60_16K`, all scaled by `PJ_NAVE_T60`). 32 delay lines
mixed by a Hadamard matrix, each line's loss per pass fitted (a gain, six shelves and a peak) so
that every octave, measured as one measures a church (Schroeder, T30), meets its time: within 3 %
from 63 Hz to 4 kHz, 6 % at 8 kHz. Its level is diffuse-field theory (16π/A against the organ at
1 m), so its balance against the pipes' own paths is the physical one, through the same microphones
(`PJ_NAVE_GAIN`, dB, on top). It fades in under the images: nothing in the first 20 ms after the
direct sound (`PJ_NAVE_ONSET_MS`), a third by 20-30 ms, all of it from ~45 ms. The 2 m pair hears
it as a spaced pair in a diffuse field does (sinc(kd)): one below ~50 Hz, its own above ~100 Hz.
The pipes hear it back at the case (`PJ_NAVE_FB`), as they heard the room: weak, and stable with
the reeds and the full organ. The shared church then hears nothing of the organ: no second late
field. Against the old room the bass blooms (a piece +3 dB at 63 Hz, +2 dB at 125 Hz, as loud
overall, its top 2-4 dB quieter), and a chord's pedal rings on for ~8 s. Its cost: <1 % of a
piece's rendering (one more job beside the paths). `PJ_NAVE_LENS` (samples, off): warm air layered
under the vault as a slow lens, each line's length wandering by that much over
`PJ_NAVE_LENS_SECS` (4 s): the decay unchanged, the tail's fine structure moving above ~1 kHz.

**The church warming:** over the first 10 minutes (`PJ_ORGAN_WARMUP_SECS`) the air 1 °C warmer
(`PJ_ORGAN_WARMUP_C`) and 5 % more humid (`PJ_ORGAN_WARMUP_RH`): the flues ~3.3 c sharper, the reeds
~0.3 c flatter (`PJ_ORGAN_WARMUP_REED`, -0.1 of the flues' rise: their tongues set their pitch,
warming with the wind, softer and a little longer): the reeds slip ~3.6 c flat of the flues, as in a
service; the pitch log measures against it.

**The small pipes' chiff:** from C6 up (the 2′ and smaller ranks, the mutations' and mixtures' upper
ranks, the 4′ top) the chiff is a small pipe's: short (~11 ms at 2 kHz, ~5 at 8, from when the wind
reaches the foot), on its first overtone whatever the stop's steady octave (a flute's too), a stopped
pipe's twelfth as gentle as the Gedackt's, each pipe a little its own and each attack too (a quicker
pallet a little more); struck again before its pallet closed, hardly any. `PJ_SMALL_CHIFF_P` / `_F` /
`_S` (principals, flutes, stopped), `PJ_SMALL_CHIFFTIME`, `PJ_SMALL_CHIFFVAR`, `PJ_SMALL_CHIFFPRESS`.
These, and the 8′ and 4′ chiff (`PJ_PRIN_CHIFF`, `PJ_GEDACKT_CHIFF`), act only with `PJ_ORGAN_JETCHIFF=0`.

**The chiff made by the jet** (`PJ_ORGAN_JETCHIFF`, 1, since 2026-12-04; 0: the drawn chiff above, as
before to the bit). Nothing is boosted at the attack. Two things in the jet make it:
- **the edge tone**: the jet striking its lip sheds a field that deflects it at the flue, and the
  jet carries that back to the lip. Alone, that loop flips the jet at its own stage's frequency, which
  sweeps up with the jet's speed as the foot fills. It rings each mode of the column it passes. Open
  pipes' stage is at 3 v x the pitch (`PJ_PRIN_EDGERATIO`), so it passes the octave at two thirds of the
  speed; stopped pipes' is at 2 v (`PJ_GEDACKT_EDGERATIO`), its third passing the twelfth at half. Once
  the column's flow swings the jet hard, the jet is saturated and the loop fades by itself. Its loop gain
  at the voiced speed: `PJ_PRIN_EDGE`, `PJ_FLUTE_EDGE`, `PJ_GEDACKT_EDGE`, `PJ_GAMBA_EDGE` (0.9 each).
  From C6, fully from C7, it is multiplied by `PJ_SMALL_EDGE` (0.65, principals), `PJ_SMALL_EDGE_F`
  (0.85, flutes) or `PJ_SMALL_EDGE_S` (1, stopped). Each pipe has its own: x exp(+-`PJ_JET_EDGEVAR`,
  0.1). A treble mouth's field scales with its smaller flow (`PJ_JET_EDGEDRIVE`, 0.5).
- **the slow jet**: while the foot fills, the jet is deflected more by the same flow (~ v^-0.5,
  `PJ_JET_SLOWGAIN`) and grows over more of its wavelengths (exp(0.5 (1/v - 1)), `PJ_JET_SLOWGROW`).
  This acts on the edge tone too (`PJ_JET_EDGESLOW`, 1). At the voiced speed nothing changes.

Leads of the first overtone over its steady ratio, with speech times to 70 %: the Principal 8′, C2..C7,
+8 +4 +1 +3 +3 +5 +3 +3 +2 +0 +0 dB by half octaves (the drawn chiff: +1..+6), middle C 77 ms (was 92).
The Gedackt's twelfth +0..+7, middle C 69 ms (was 93). The small stops' leads: Waldflöte 2′ +11,
Superoctave 2′ +8, Gedacktflöte 4′ +4 dB. Different from the drawn chiff: the leads vary more from key
to key and press to press, and a pipe can start briefly on a mouth tone. It costs +8-12 % of the
organ's time: three ranks 4320 -> 4827 ns a sample, eight stops 21186 -> 22854 (the tube ~+1-3 % of that,
its top a source of its own).

**Air on the move** (`PJ_ORGAN_AIR`, on): now and then (every ~3 min, `PJ_ORGAN_AIR_EVERY`) a draft or
a warm plume reaches one part of the church (the main case and the Positiv, the swell boxes, the left
side, the right side, or only the nave's air), 0.3 .. 1.5 °C warmer or colder, coming on over 15 ..
45 s, staying 1 .. 4 min, dissipating over 2 .. 5 min: the pipes there drift against the rest (the
flues ~3 c a degree, the reeds a tenth the other way) and some of the nave's paths lengthen or
shorten a sample or so, its reverberation's colour shifted till the air settles; `PJ_ORGAN_SAY=1`
says when.

**The finger:** a softer finger opens a pallet up to 2.5× slower and closes it up to 2× (its puff and
chiff gentler, ~ the square root of the speed; `PJ_ORGAN_SOFTTOUCH` scales it). Played live: after a
long melody note (1 s or more, C4 up, within 7 s), a note rising above the previous onset's top is
softer, the more the leap, the more it stands above the recent high notes (their mean, their spread),
the quieter the playing (`PJ_ORGAN_LIVETOUCH`); a high note held long released softly. In `-play` also
from the score: a long high note (G4 .. C6, 0.5 .. 2 s), a phrase's last note (a rest of 250 ms after
it: on the Hauptwerk 0.6, elsewhere 0.35). That phrase's last note is also lifted early, the
organist's breath before the next phrase: a fifth of the note, 80 .. 250 ms (the romantic's legato
0.7 of it; `PJ_ORGAN_BREATH` scales it). The line's last note (the piece's end) is held to its
length, and so is a note before a new part (a section of the plan, at a tempo change or a general
pause, begins before the line's next note). The bass is played ahead, as organists anticipate their big pipes'
slow speech (~75 ms at middle C, ~ (262 / f)^0.6 longer below): the pedal's notes half the difference
early, a manual's bass a third of it, at most 60 ms (the pedal's C 60 ms, its G 30; the manuals' C 29;
nothing from middle C up; half of it into silence, nothing held or released within 1.5 s; never
ahead of the key's last release; `PJ_PLAY_BASS_LEAD` scales it); the
pedal's soft registrations (pp, p) have the Gedacktbass 8′ with the Subbass 16′, its prompt speech the
attack the 16′ catches up to. Trills (two keys a step apart alternating, 8 notes or
more) stay legato, unshortened; a perfectly quantized one is played alive, ~25 % slower at its start
quickening to ~25 % faster at its end (`PJ_ORGAN_TRILL`, 0.25). A deep note (G2 or under) left sounding alone
right after the other parts (ended within 1.5 s before it or while it sounds), alone 0.8 s or more (the end of an
intro, a verse, the piece; the Toccata's low D after its opening run; not a pedal solo's own notes) is held a little longer, 15 % of its lone stretch, 0.15 .. 0.6 s
(`PJ_ORGAN_LONE_HOLD`), and the next entry waits 0.3 s more (`PJ_ORGAN_LONE_PAUSE`): the owner's custom, 2026-12-17,
heard "good"; 0, 0: as before. A pedal point (Orgelpunkt), a deep note held two bars or more (or 3 s) while
the harmony moves over it, is never stopped before its time: held to its written end, without the pedal's detaching
or a phrase end's breath (`PJ_ORGAN_PEDAL_POINT`, 1; the owner, 2026-12-17; 0: as before, up to 0.29 s cut off).
The Toccata has 3 (the low D at its opening, the fugue's coda), BWV 541's fugue its last G, the Passacaglia its final
C; the Passacaglia's own theme notes are no pedal points and stay detached. `PJ_ORGAN_POINT_TRACE` lists them.

**A head start from the room** (off for now): a pipe about to speak given what the field at its mouth
already holds at its partials. Set into its modes at the key (`PJ_ORGAN_PRESET=1`) it sped a C4 with C3
sounding from ~56 to ~35 ms, but kinked the sound as the jet came in (clicks in trios and arpeggios);
the field driving its modes at the start instead (`PJ_ORGAN_SYMP=1`) slowed its speech (the field
holds the pipe's own sound too). To be reworked.

### Accordion and bandoneón (free reeds)

`-inst accordion` (GM 22) and `-inst bandoneon` (GM 24, the tango accordion): free reeds and a
bellows (`src/accordion.cc`, `src/freereed.h`, `research/free_reeds.md`). Each reed is the minimal
model of Millot & Baumann: a steel tongue's first mode, swinging through its slot (a 45 µm
clearance, a plate ~1-2.5 mm thick, the tip set ~4 % of its length out at rest); the jet through
the gap (Bernoulli, solved implicitly each sample) and the tongue's own sweeping; the air in the
feeding duct, whose inertia makes it speak; the reed's cell, filled through the key's pallet. The
gap opens on both sides of the plate, so there are two puffs a cycle and a nearly square tone. The tongues are
sized by pitch (13 x 2.1 mm at A4, 39 mm long at C1, 6 mm at the top). They start from ~50-100 Pa in
the middle (~200 at the extremes) and swing ~15-25 % of their length. The pitch sinks a little as
they are blown harder. Each reed is tuned in at 800 Pa (velocity ~71, the middle of what files play; `PJ_ACC_TUNEPA`, 600 before 2026-12-04) when the instrument is built (~0.4 s). The
reeds run at 96 kHz (their puffs are sharp), then a half-band filter takes them to 48 kHz.

- **Accordion:** the treble is a French-style musette, three 8' sets. The middle one sits in the
  cassotto (two poles at 1.4 kHz, `PJ_ACC_CASS`), and the outer two are tuned 3.5 beats a second
  flat and sharp at A4 (`PJ_ACC_BEAT`; 0: one set). The tuning is in beats, so the low notes are wider in
  cents, up to 25. Below C3 the bass plays 16' + 8', both in the cassotto.
- **Bandoneón:** two reeds an octave apart on each note (8' + 4', the 4' tuned a pure octave to its
  8' at ~1 kPa), no cassotto or musette, thicker plates, stiffer tongues (they still speak at
  fortissimo), and a harder arm (tango's marcato). Its reeds sound through the wooden reed blocks and
  the end-plate: one pole at 500 Hz (`PJ_BN_BLOCK`), a darker voice than the accordion's.
- **Push and pull:** each set has two reeds per plate, one per bellows direction, each tuned a little apart
  (within ~1 c). Every key draws on one bellows. Its pressure follows the arm, ~220 Pa at velocity 0
  to ~2.2 kPa at 127 (channel pressure adds to it). Once a file sends the breath controller (CC 2), CC 2
  alone is the arm, in place of the keys' velocity: 127 as a key's 127, 0 the bellows at rest and the reeds
  silent, and the volume lines leave that channel as the file rides it. A harder key pushes it up faster (8-45 ms) and opens
  the pallet faster (2-6 ms). The arm shapes the tune: a key at or above the top one held leads it, an inner
  or bass key joining only if louder, keys struck together take their loudest (`PJ_ACC_LASTKEY=1`: the newest
  key for all); in `-play` a key's level is its reeds' voicing, a gain (`PJ_ACC_VOICEKEYS=0`: a change of its
  velocity, the bellows with it). A chord takes more air and sags it a little (`PJ_ACC_SAG`). The bellows
  turn every 2.5-5 s of playing, between notes if they can, under held notes if they must. The
  pressure passes through zero and the pull reeds take over after a ~30 ms gap. The pull side
  sounds a little duller (into the bellows).
- **Pitch bend** works as on the instrument (EMS21): the bellows are pushed harder against a pallet
  half shut, so the duct's air grows heavier. The pitch goes down only: on the accordion's A4 ~-6, -13
  and -31 c at a quarter, half and full bend (the low reeds further, C3 -47), a little quieter; a reed
  from C6 up hardly bends (the 4' set's from C5), as research/free_reeds.md 2.3 measured
  (`PJ_ACC_BENDDUCT` 0.6, was 1.0: A4 -49 c; `PJ_ACC_BENDTOP=0`: every reed alike). A MIDI bend of 2
  semitones is not reached.
- The bass box sounds from the left and the treble from the right. 2.5 % of a core for a bass and a
  four-note musette chord (14 reeds).

    ./pajupilli -inst accordion -seq "on 48 80 on 64 80 on 67 80 wait 1.5 off 48 off 64 off 67 on 43 80 on 62 80 on 65 80 on 71 80 wait 1.5 off 43 off 62 off 65 off 71"

### Chromatic harmonica

`-inst harmonica` (GM 23; `src/harmonica.cc`, `research/harmonica.md`): a 16-hole C chromatic,
C3-D7 (MIDI 48-98, the top hole's slide draw D7). It has solo tuning, 64 free reeds (the
accordion's engine, `src/freereed.h`) in 0.35 cm³ chambers on 1.05 mm plates, and A = 440. Notes
outside the range are moved by octaves. Each reed is tuned in place when the instrument is built
(~0.15 s).

- **One player, one breath:**
  - The lungs' signed pressure feeds the vocal tract, a Helmholtz mode set by the throat's
    inertance and the mouth's 40 cm³.
  - The mouth feeds every hole the tongue leaves open, in parallel (tongue blocking).
  - The chambers sound into the cupped hands, a second Helmholtz cavity of 75 cm³ whose opening
    radiates.
  - So a chord takes more air and each of its reeds a little less pressure, and a bend moves every
    note of a chord.
- **Blow or draw, never both:** only the reeds of the breath's direction are ever driven, whatever
  the MIDI file asks (`PJ_HARP_CHECK=1` counts violations). Notes are placed as follows:
  - **A single line:** each note goes where it keeps the breath, then the slide, then the mouth's
    place. C and F exist both ways, and the lungs' fill nudges the choice: drawing when they run
    empty, blowing when full. Between notes the player breathes through the nose: a quick sniff in
    any gap when the lungs are nearly spent (or a sigh when nearly full), back towards half full in
    a rest (`PJ_HARP_NOSE`, 0: as before 2026-12-03).
  - **The hands open at a phrase's end** ("doo-wah"): its last note as the director marks it, or without one a
    note of 0.2-0.5 s and over (`PJ_HARP_HANDEND`, 0: at every release as before).
  - **A bend pushes the breath** (x1.3 at a full bend), but not past what the reeds stand: over 2.7 kPa the
    player holds back, softly, to 2.95 kPa at most (a loud bent B4 choked at 3.3; `PJ_HARP_PCAP`, 0: as before).
  - **A chord:** it takes the breath whose notes have the higher average velocity, plus a bonus of
    6 per note (a near-tie goes to the side with more notes) and the lungs' leaning. The slide
    position is the one most of those notes want, and the holes must fit four under the lips. The
    other notes do not sound.
- **Transitions:**
  - A breath turned round dies away, pauses and comes back. The chest's pause starts once the
    breath is under what the reeds speak on (250 Pa, `PJ_HARP_REVEND`) and lasts 30 ms in a slow
    line, ~15 ms at 0.2 s a note and ~2 ms at 60 ms a note; a quick line's breath also dies and rises
    faster. A slow line's gap is ~85 ms (the recordings' 60-120). Before 2026-12-04 the pause was
    never reached (`PJ_HARP_REVFIX=0`).
  - A hole change in one breath leaves no gap.
  - **The slide** travels (~30 ms in, ~15 out on its spring: `PJ_HARP_SLIDEMS`, `PJ_HARP_SLIDEOUTMS`),
    and both rows are partly open in the middle: the old note fades as the new one comes in, 1.7 dB
    down on the way in and 5.1 dB on the way out, in the recording's 43 ms windows (it showed 1.5-2
    and 5-6). A note the slide alone makes is not scooped into (`PJ_HARP_SLIDESCOOP=1`: as before
    2026-12-04, an 11 dB dip).
  - **Attacks:** a breath attack from silence takes 20-70 ms; a firm key or a quick line is tongued
    (the pressure built behind the tongue). Many slower notes are scooped into from 0.5-1.8
    semitones below; quick notes are not.
- **Pitch bend:** down, the player tunes the tract just above the bent pitch and listens, moving it
  until the lead note sits there (the pitch its reed plays, in the piece's tuning; `PJ_HARP_BENDAIM=0`:
  the key at equal temperament, as before 2026-12-04) (to -2 semitones, as the files ask, though a real valved reed
  manages about one). Up, a softer breath: +3 c.
- **The hands:**
  - cupped while playing (a 12 mm opening, a resonance near 1.1 kHz, as in the recordings), the cup
    opened wider for the top notes as players do, so its resonance stays above the note: from B5 up
    as the square of the pitch, 35 mm from about F#6 (`PJ_HARP_CUPREF`, 1000 Hz; 0: 12 mm for
    every note, as before 2026-12-04, when the top octave fell 20 dB: D7 -44 dB against A5's -23,
    now -30). Its key row was refitted on this (1.99 dB rms from the fonts' shape, was 2.8; no key
    asked more than +5.6 dB, the top was at the +10 limit);
  - opened after a phrase or a rest, and on some long notes, brighter and projected (+3.5 dB
    forward);
  - closed again at the next note.
  - The opening and the habit of fluttering them on long notes depend on how much the other parts
    of a MIDI file play in C3-D7 at the time: more drama over a sparse accompaniment.
  - **CC1:** the hand tremolo (6.5 Hz, wandering ~12 %), ~6.6 dB in level and ~200 Hz in centroid,
    as in the recording.
  - `PJ_HARP_HANDS=0` turns the automatic hand moves off.
- **The throat's vibrato** (`-play`): the director's vibrato as a pulse of the pressure at the throat,
  6.7 Hz x the cue's rate, coming in after its delay; on a bent note the tongue's tuning of the tract swings
  with it (`PJ_HARP_VIBP` 0.25, `PJ_HARP_VIBC` 22 c; `PJ_HARP_THROATVIB=0`: none).
- **The breath's noise:** the air's turbulence in the slots, following the mean flow, about 26-34 dB
  under a held note's tone (`PJ_HARP_NOISE` x1; 0: none).
- 2 % of a core for a four-note chord.

    ./pajupilli -inst harmonica -seq "on 67 70 wait 0.4 on 69 80 off 67 wait 0.4 on 71 85 off 69 wait 0.4 on 72 90 off 71 wait 1.2 off 72 wait 0.6"

### Reed organ (pressure harmonium)

`-inst reed-organ` (GM 21; `src/harmonium.cc`, `research/reed_organ.md`): a Kunstharmonium of the
Mustel / Schiedmayer kind, C2-C7, A = 440. The reeds are blown by the wind, not sucked.

- **The wind:** the feet tread two feeders in turn, each stroke's changeover a few % dip.
  - With Expression (the default) the reservoir is shut off, so the feet's pressure is the reeds'
    pressure and the dynamics. It runs from ~300 Pa at velocity 0 to ~2.2 kPa at 127, and channel
    pressure or CC2 adds to it. A harder chord gets a quicker push (15-60 ms). One wind for all the
    reeds, and the feet shape the tune: a key at or above the top one sounding leads the wind, softer
    or louder; an inner or bass key joining moves it only if louder; keys struck together take their
    loudest; as the keys that made the wind are let go the feet ease in 0.15 s
    (`PJ_HARMONIUM_LASTKEY=1`: the newest key's velocity for all, as before). In `-play` a key's
    level (src/gmkeys_data.h) is its reeds' voicing, a gain, not a change of the wind
    (`PJ_HARMONIUM_VOICEKEYS=0`: as before). A file's expression
    (CC 11) is the feet too, not a fader: 127 treads as the keys ask, less eases them, down to the
    softest pressure the reeds speak at by 0, so a swell is softer and darker together (a held chord
    at 30: 13 dB down, its spectrum's centre 708 -> 424 Hz; `PJ_HARMONIUM_CC11` 0: the fader).
    The mod wheel is the feet's tremolo: the strokes quicken (the dips from 1.7 to ~3 a second) and
    deepen (+-3 % -> +-11 % of the pressure; a held C4 1.9 -> ~4 dB top to bottom; `PJ_HARM_TREMOLO` x, 0 off).
  - A heavy chord takes more air than the feeders give, and the pressure sags a little.
  - `PJ_HARM_EXPR=0` gives the reservoir's steady ~800 Pa: the organ-like, even tone.
- **The reeds:** brass tongues (`src/freereed.h`, `sampleDown`). Each sits over its cell *downstream*:
  the chest's wind passes through the reed into the cell, and out through the key's pallet. The
  pallet's felt damps the cell's resonance (Q ~2, ~6 at the top).
  - They are voiced close and stiff, so the pitch moves only a few cents from soft to loud.
  - The bass and top tongues are softer, so every key speaks at the softest wind.
  - Each is tuned in its cell when the instrument is built (~0.9 s).
- **Stops** (`PJ_HARM_REG`), both halves of the keyboard (split at E4/F4). In `-play` a plan draws them
  when `PJ_HARM_REG` is not set (`PJ_HARM_PLAN`, 1): a slow part of held notes (at most 1.5 chords a second,
  half its notes 0.9 s or longer) the `celeste`, the rest the `default`; the log says which.
  - `default`: 1 Cor anglais / Flûte 8' (front, broad, dark) with 4 Basson / Hautbois 8' (back,
    narrow, under the closed forte lids), and the Percussion on;
  - `flute`: 1 alone;
  - `celeste`: 1 with the treble's Voix céleste, 1.5 beats a second at A4;
  - `grandjeu`: 1, 2 Bourdon / Clarinette 16', 3 Clairon / Fifre 4', and 4.
- **Percussion** (`PJ_HARM_PERC=0` turns it off): a hammer starts the row-1 tongues at ~20 % of
  their swing, harder for a harder key. C3 speaks in ~75 ms instead of ~125.
- **Sound:** the front rows go through the case's cloth (two poles at 2.5 kHz). The back rows go
  under the lids (two poles at 1.4 kHz, -6 dB). The bass is a little left and the treble right.
- **The sustain pedal** holds the keys down. There is no pitch bend (fixed reeds).
- 5.7 % of a core for Grand Jeu with an eight-note chord (32 reeds).

    ./pajupilli -inst reed-organ -seq "on 48 70 on 64 70 on 67 70 on 72 70 wait 2 off 48 off 64 off 67 off 72 wait 0.5"

### tonewheel organ and rotary speaker

`-inst tonewheel` and GM 17-19 (`drawbar-organ`, `percussive-organ`, `rock-organ`): a tonewheel organ
through its rotary speaker (`src/tonewheel.cc`, `src/rotary.cc`, `src/tonewheelplan.cc`;
`research/tonewheel_organ.md`, `research/rotary.md`, `research/tonewheel_character.md`).

- **The generator:** all 91 wheels turn all the time, geared to one shaft through the 12 gear
  pairs. A is exactly 440 and C is −0.58 c, as built. The wheels are phase-locked, so a chord sounds
  the same whenever it is begun. Each wheel is a table of one revolution of its own pickup's
  voltage: its teeth (2-192), a few harmonics (the bottom octave's "complex" wheels rich in odd
  ones), the tuned filters of wheels 49-91, and its flaws:
  - eccentricity and ovality, working through the gap: they carry the teeth nearer the pickup's
    pole piece and away once (and twice) a turn, and the coupling falls with the gap, never to
    nothing: the fundamental's as (1 + Δgap)^−2, steeper closing than opening; the overtones'
    finer fields fall off faster, (1 + Δgap)^−(2 + 1.6 (j − 1)), so the colour breathes with the
    level. Sidebands at the rotation rate, ~−30 dB;
  - **its own subharmonics:** the wheel's rotation rate (16.35-30.86 Hz by its gear) and that
    rate's harmonics up to 3 × its teeth (8-48 of them), its own levels (~1/k, ±3 dB) and phases,
    ~−40 dB under the tone together (`PJ_TONEWHEEL_SUBS`, dB); the tone's own harmonics left out,
    the wheel's filter (49-91) on them as on the rest. C3's wheel (8 teeth): lines at 16.35,
    32.7 ... 114.5 Hz, −38 to −59 dB; the filtered wheels keep little of them. Those next to the
    tone (the tone ± the rotation rate) also read as a slight pitch wobble of the wheel's own;
  - a sub-octave line under the 2- and 4-tooth wheels;
  - each tooth a little off in place and depth, and the wheel's own level.
  - **its machined teeth's overtones:** never a perfect sine, each wheel's tooth profile its own,
    up to the 7th harmonic: the 2nd and 3rd ~−30 dB, the 5th ~−34, the 4th, 6th and 7th lower,
    ±4 dB per wheel (`PJ_TONEWHEEL_WHEELHARM`, dB). The tuned filters of wheels 49-91 take most of
    them off the high wheels (C5: −46 to −72 dB). Being exact multiples of their wheel, they beat
    against the tempered wheels of the drawbars above: the 1⅗' wheel ~14 c sharp of the 5th, the
    2⅔' ~2 c narrow of the 3rd. Middle C on 008000800 beats at 10.4 Hz (±2.8 % of the 1⅗' band's
    level), C3 at 5.2 Hz: the full registrations' slightly dissonant brilliance. Measured on C3's
    unfiltered wheel: 2nd −34, 3rd −36, 4th −41, 5th −31, 6th −48, 7th −43 dB (were ≤ −68).
  - **the valve preamp:** a single-ended triode's 2nd-order curve (`PJ_TONEWHEEL_VALVE`): even
    harmonics and difference tones growing with the level (C4 + E4 on the 8': their 68 Hz
    difference tone −34 dB, −50 without). Its **microphonics:** the console's valves hear the
    rotary speakers (~2 m, 6 ms); the electrodes (a mass on a spring, resonant at ~3.3 kHz, Q 8) shaken by
    the swirling sound modulate the stage's gain (~0.5 %, `PJ_TONEWHEEL_MICROMOD`) and add a little
    of it (~40 dB under the signal, ~22 at the electrodes' 3.3 kHz resonance, `PJ_TONEWHEEL_MICRO`, −40): a faint loop through the turning
    speakers. At these settings the brightness changes little (+0.5 dB at 1-2 kHz on a 888
    chord); `PJ_TONEWHEEL_VALVE=3` gives +3.5 dB, at the cost of the key clicks on full
    registrations (the distortion's highs mask them);
  - **its shaft's, shared with exactly one other wheel:** the generator's 48 assemblies each carry
    two wheels four octaves apart (1-36 with 49-84, 42-48 with 85-91; 37-41 ride alone). A
    bent shaft swells both wheels' levels together once a turn. Its driven gear's runout and
    ovality sway its speed once and twice a turn (its angle up to ~1e-3 rad off: ~1 c of
    vibrato at the rotation rate, `PJ_TONEWHEEL_SHAFT`). Its torsional flutter on its coupling and
    its starting angle are shared too, while each wheel keeps its own eccentricity, teeth and
    filter. Measured: C2 and C6 (wheels 13 and 61, one shaft) swell together (correlation 0.93),
    their pitch wobbles 0.30 (each wheel's own overtones breathing too); C2 and C3 (two shafts of
    the C ratio) 0.12 and 0.19.

  The organ's serial number (`PJ_TONEWHEEL_SERIAL`) draws the flaws, and `PJ_TONEWHEEL_AGE` scales them
  (1: a used organ). The shaft's 20 Hz wobble and the motor's 120 Hz pulses ripple every wheel
  together. The organic rest, all running in absolute time, so chords stay phase-locked:
  - **Flutter:** each wheel sits on its own spring coupling, a torsional resonance of 3-8 Hz
    excited by the motor's pulses (all wheels alike) and its bearing (its own). Each wheel's speed
    wobbles ~0.4 c rms (`PJ_TONEWHEEL_FLUTTER`), each its own way, so a chord shimmers.
  - **Mains drift:** the synchronous motor and the scanner follow the grid's slow drift, ±0.5 c over
    tens of seconds (`PJ_TONEWHEEL_MAINS`).
  - **Breathing colour:** where the off-centre wheel runs closer, its harmonics swell more than its
    fundamental, so its colour breathes once a revolution, not only its level.
  - **Loading:** a wheel's voltage sags ~3 % for each contact it feeds beyond the first, so big
    chords and full drawbars compress a little.
  - **Hum and ripple:** the power supply's 60/120/180 Hz hum (`PJ_TONEWHEEL_HUM`) and its 120 Hz
    ripple on the preamp's gain. With the leakage, the idle floor is ~−53 dB under a note.
  - **Dirty contacts:** a held contact breaks for 0.1-2 ms now and then (`PJ_TONEWHEEL_DIRT`, 0.3:
    about one crackle in 10 s under a held full-drawbar chord). Each wheel's shaft partner leaks in at −45 dB, and the whole generator whispers behind
  everything at ~−70 dB per wheel. The organ's part is silent until its first key (`-play`, `-seq`): the leak,
  the hum and the Rotary's wind are heard from that key on, not over a piece's silent start (`PJ_ORGAN_PREKEY=1`:
  from the start, as before).
- **Keys:** upper and lower manuals (C2-C7, nine drawbars with the foldback) and pedals (C1-C3,
  16' + 8').
  - A key closes nine contacts one after another, each bouncing: the click, never the same twice
    and 10-17 dB over a full registration's tone above 5 kHz in its first 2 ms (velocity 100).
  - A hard key closes them within ~0.1 ms, a soft one over ~3 ms, below velocity 20 one by one
    (10-100 ms).
  - Velocity has no other effect.
- **Velocity is the key's speed:** a hard key slams its nine contacts (each closes within ~0.1 ms,
  its step onto the busbar ~0.04 ms, bouncing up to 3 times): a sharp click. A soft key lays them on
  (spread over ~3 ms, the step ~0.33 ms, hardly bouncing): a soft one (`PJ_TONEWHEEL_RAMP` scales the
  steps, 0.33; 1 before 2026-12-03). With all drawbars out the click runs from about the tone's own
  level above 5 kHz (velocity 30) to 11-17 dB over it (127), in its first 2 ms.
- **The wheels' output** rises from wheel 44 to 91 by 4.9 dB, a restorer's calibration of the filtered
  wheels (`PJ_TONEWHEEL_WHEELCURVE`, 1; 0: every wheel alike, as before 2026-12-03). The
  percussion is touch-sensitive as on the modern tonewheel organs: its ping from ~−5 dB under a soft key
  to full (`PJ_TONEWHEEL_PERCTOUCH`). In `-play` the velocities also ride the expression pedal where
  the file has none.
- **Percussion** (upper): the 2nd or 3rd harmonic, fast (−20 dB in ~0.17 s) or slow, normal or
  soft. It is single-trigger: legato does not strike it again, and a short gap re-arms it only
  part way. The 1' drawbar is silent while it is on. It joins after the vibrato and chorus, so it never
  wavers (`PJ_TONEWHEEL_PERCVIB=1`: through them, as before 2026-12-03).
- **Vibrato and chorus:** V1-V3 and C1-C3, a delay line read back and forth at 6.87 Hz, 0.72 ms at
  most (`PJ_TONEWHEEL_SCANMS`): V1 / V2 / V3 ±8 / 11 / 20 cents.
- **Preamp:** the expression pedal (CC11, ~35 dB, the bass held up as it closes) and the tube's
  soft knee, into the the rotary speaker's amp.
- **The rotary speaker:**
  - an asymmetric soft clip with supply sag (the drive per program: the rock organ hot), then the
    800 Hz crossover;
  - the horn on a 0.17 m arm: to each of two microphones its direct path and two wall images,
    each a delay line read at the moving distance (Doppler) with the mouth's three-band beam, plus
    the base's leakage;
  - the drum: fixed below 200 Hz, its scoop turning above;
  - a 40 ms cabinet tail.

  Each rotor's speed follows a slow PI control, a motor pulling a mass through a belt:
  - the acceleration is the speed error and its integral, limited to what the motor can give
    (horn 6 Hz a second, drum 1.2), with no windup against the limit;
  - gentler going down (friction and coasting) than up;
  - damped at 1.8 (`PJ_ROTARY_ZETA`): it eases in and barely passes its speed.

  The horn, lighter on its own motor, reacts faster: it reaches its fast speed in ~0.9 s and its
  slow one in ~1 s; the drum takes ~4 s up and
  coasts down for ~8 s (`PJ_ROTARY_DRUMCOAST`, 2: twice what it was before 2026-12-25; 1: ~4 s). The speeds are 0.8/6.7 Hz (horn) and the drum
  1.6 × slower, 0.5/4.2 Hz (`PJ_ROTARY_RATIO`; the published 122 measurements give ~1.17 ×,
  0.67/5.7 Hz: `PJ_ROTARY_RATIO=1.17`), each cabinet ±3 %. The two rotors turn opposite ways, the
  horn counter-clockwise seen from above, the drum clockwise, so their Doppler swings and beams
  sweep against each other (measured: the drum's left/right phase flips, +160° → −164°, the
  horn's unchanged; `PJ_ROTARY_SAMEWAY=1` turns both one way).

  **Four rotary speakers** by default (`PJ_ROTARY_COUNT`, 1-4), each its own:
  - its parts off nominal, each up to ±7 % (`PJ_ROTARY_SPREAD`): the motors' strength, the
    crossover, the horn's and the drum's radii, the cabinet's inner reverberation; its own
    flaws (eccentricities, belts, rattle) from its own serial;
  - its speeds, exactly (the ±3 % of a lone cabinet's pulleys would undo the choice): four
    factors whose every cross ratio stays furthest from the fractions up to N/11
    (`tools/rotary_ratios.py --four --q 11`): none within 1.2 % of a fraction over 1-5 (1.230
    is 1.6 % from 5/4, 1.307 2.0 % from 4/3, 1.418 1.2 % from 7/5), the closest misses
    0.6-0.9 % from 8/7, 10/7, 11/9, 13/10, 12/11; scaled to centre on the usual speeds (the
    cross ratios unchanged) (`PJ_ROTARY_SPEEDS`);
  - its drum's own time to run down (centre × 0.97, left × 1.18, right × 0.86, back × 1.06: the
    bearing's friction and the belt's drag) and, less apart, to run up (× 1.03, 0.96, 1.05, 0.98:
    the motor), so that the drums do not change speed side by side (`PJ_ROTARY_DRUMRUN` scales the
    differences, 0: alike);
  - its manuals, its place and its speed (`PJ_ROTARY_MIX`, shares of upper, lower, pedals):
    | rotary speaker | place | upper | lower | pedals | speed |
    |---|---|---|---|---|---|
    | centre | in front | 75 % | 12.5 % | 12.5 % | × 1.172 (the fastest) |
    | left | 2 m left, turned 25° | 12.5 % | 75 % | 12.5 % | × 1.081 |
    | right | 2 m right, turned −25° | 12.5 % | 75 % | 12.5 % | × 0.953 |
    | back | 5 m behind | 12.5 % | 12.5 % | 75 % | × 0.827 |

    (all with the published 122's horn/drum ratios, 1.20 on slow, 1.17 on fast).
    Each manual's shares are scaled so its whole power over the four is as before: the balance
    kept. Each rotary speaker has its own channel of the console's amplification (the expression's bass,
    the tone, the valve stage, its overload): each amplifier distorts its own mix. The back wall
    stands 1.5 m behind the rearmost cabinet. Measured (each cabinet's input): an upper note
    −19 dB in the centre, −34 in the others; a lower one −20 left and right, −36 in the others;
    a pedal −25 behind, −40 in the others. Each path from a cabinet to the listener (direct, the
    side walls, the back wall, its corners, the floor) is fed by the two rays leaving it toward
    it (60° apart, blended).

  Each is fed down (two: ~5 dB, four: ~8 dB), so that together they are as loud as one
  (measured: −20.1 to −20.2 LUFS for one, two or four). Four cost ~20 % of a core (one: 8 %).
  `tools/rotary_ratios.py` searches speed sets whose every cross ratio stays away from small
  whole-number ratios (up to N/17, the simpler the fraction the wider the berth; the closest miss
  decides). The mod wheel (CC1 ≥ 64) or the
  sustain pedal switches fast/slow, and CC82 (as the digital rotary speaker's default) switches stop / slow /
  fast (0-42 / 43-85 / 86-127). Measured at the microphones on a fast C6:
  - the Doppler: −39..+44 c;
  - the tremolo: 15-16 dB;
  - the reflections: a chord's partials each swinging 9-22 dB their own way (correlation 0.30).

  `PJ_ROTARY_*` knobs set the speeds, ramps and mic distance.

  **In a room** (the default; `PJ_ROTARY_MICS=close` for the close microphones), the cabinet
  radiates into it rather than being close-miked:
  - six rays leave it at 0°, ±60°, ±120° and 180°, each with its own Doppler (the horn's distance
    along it) and the horn's beam toward it, plus the dummy bell, the drum's scoop, the fixed bass
    and the cabinet's tail;
  - the room's microphones, a pair 2 m apart and 4 m away (`PJ_ROTARY_LISTENER`), hear each ray
    by its own path: the front ray directly and off the floor, the side rays off the side walls,
    the rear rays off the back wall and corners, each with its delay and 1/r;
  - the room's late field is fed the rays' mean: what the rotary speaker sprays all round, its level
    steady, its Doppler from every direction.

  Against close microphones in the hall, the tail is 3 dB fuller and the left-right correlation
  0.6 instead of the microphones' fixed pattern. The the tonewheel organ's own output is +14 dB (its trims
  lowered 10.9 dB; the rest makes up being heard from 4 m), so the room hears a loud rotary speaker as
  it is.

  **Inside the horn compartment** (the 122, 41 × 29 × 21 in, height first: 737 × 533 mm; the
  user's look at one):
  - **The walls:** louvres on all four sides. Of their sound ~25 % gets out, ~25 % is turned up and
    down by the slats (to the lid and the motor board), ~50 % goes back into the box.
  - **The posts:** the four corners are solid, thick wood, and the two long sides are narrowed in
    their middle: six openings a turn. A path's way out depends on where it meets the wall (out at
    a louvre, none at a post, its edges softened over 1 cm).
  - **The images:** the horn's sound comes back off each surface as from the horn mirrored in it:
    the side walls, front and back turning the other way (the Doppler opposite), the lid and the
    board the same way, later. Each image is its own delay line read, so the overtones meet their
    own oppositely shifted copies: a comb moving with the turn. Against the horn alone, the
    partials' levels change ~33 % faster.
  - **Off-centre:** the horn's axis is off the middle (3 cm back, 4 cm left: `PJ_ROTARY_OFFX`,
    `_OFFY`), so each side has its own delays and response.
  - **The slots as a grating:** 5 cm apart one over another (`PJ_ROTARY_SLOT`), they send the highs
    out as a vertical row of sources. The close microphones, one a little above the horn and one
    below, hear the row at slightly different times: a comb above 4 kHz, different left and right.
  - **The close microphones** are at the compartment's sides (±80°, 0.65 m), in front of the
    louvres, as players mike it.
  - Knobs: `PJ_ROTARY_INSIDE` (the reflections), `_POST`, `_MIDPOST` (the posts' reach).
  - **The horn's own response** on its axis, a fixed filter (the driver is driven: nothing in its
    bell plays back on the organ, so no wave is simulated there, only its effect): the flare's
    cutoff (~650 Hz, 12 dB an octave, a little hump at it), the mouth's reflection's ripple
    (+3 dB at 1 kHz, −2.5 at 1.45, +2 at 1.95, −1.5 at 2.6 kHz, fading as the mouth radiates
    better), the driver's top from ~7 kHz; each cabinet ±4 % in frequency. Through the slow rotary speaker
    a B5 +3 dB, an F6 −0.6 dB, a C5 unchanged (the drum's). `PJ_ROTARY_HORNEQ` scales the ripple
    (0: flat).

  **Each cabinet's own flaws** (seeded by the organ's serial; `PJ_ROTARY_AGE` scales them,
  `PJ_ROTARY_NOISE` the machinery's sounds):
  - **Uneven rotation:** an off-centre pulley and an unbalanced horn make each rotor run a few %
    faster on one side of its turn (horn ~3 %, drum ~1 %). Each belt adds its own wobble at a rate
    unrelated to the turn.
  - **Hunting:** the induction motors never hold their speed, the fast ~1 % and the weaker slow
    (chorale) motor ~3 %, wandering over half a second.
  - **The dummy bell:** the twin horn's sealed bell at the rotor's other end leaks ~−16 dB, a second
    source going the other way round, its Doppler opposite.
  - **The horn's wind:** air swished off the spinning horn, a 1.5-5 kHz hiss growing with the square
    of its speed and swirling with it (idle at fast: +9 dB over slow).
  - **A loose panel:** a 150-220 Hz resonance driven by the deep bass, which buzzes past its
    clearance (`PJ_ROTARY_RATTLEGAP`) under a loud bass: ~33 dB under the chord's own highs.
  - **The machinery:** the running motor's 120 Hz hum and its 28.75 Hz rumble, the amp's hum, and
    the speed relay's click when the switch moves (40 dB under its measured level, practically
    silent; `PJ_ROTARY_RELAY`, dB over that, brings it back).
  - **The crossover** a few % off 800 Hz (aged capacitors). **The microphones** never quite
    symmetric (±4°, ±3 cm).
- **Registrations:**
  - GM 17: upper 888000000, C3, rotary speaker slow.
  - GM 18: with the 3rd percussion, fast.
  - GM 19: 688600000 (Jon Lord's), C3, the rotary speaker resting on slow, the amp driven (drive 5; `PJ_TONEWHEEL_DRIVE`
    sets it), the lower 808000000.
  - Lower 838000000 and pedals 8/3 live (`-inst`); in `-play` the plan derives the lower manual and the pedals from the
    upper and the piece.
  - In `-play` each takes its program's level (`src/gmlevels_data.h`) on the fader, as every part does (until 2026-12-04
    a tonewheel part dropped it; `PJ_TONEWHEEL_GMLEVEL=0` as before).
  - The expression pedal, with no CC 11 in the file, rides the tune's velocities (the upper manual's; the others'
    only where no upper note came for 4 s; `PJ_TONEWHEEL_RIDEUPPER=0`: every note's). Channel pressure is not
    heard (an organ has no aftertouch; `PJ_TONEWHEEL_PRESSURE=1`: as the expression, as before).
  - The cabinets' early sound comes from the organ's own small room (the pair 4 m off, side walls 4 m away);
    `PJ_ROTARY_PIECEROOM=1` (a trial, off) takes the pair's distance and the side walls from the piece's room.
  - Overrides: `PJ_TONEWHEEL_UPPER`, `_LOWER`, `_PEDAL` (digits), `_PERC` (`off`, `3f`, `2s`,
    `3fs`), `_VIB` (`off`, `V1`..`C3`), `_ROTARY` (`slow`, `fast`, `off`: dry).
- **`-play` plans the part from the file** (`src/tonewheelplan.cc`), printed under the channel list:
  - **Pedals and manuals:**
    - a low, one-note-at-a-time track takes the pedals, the highest track the upper manual, the
      others the lower;
    - with three tracks (an organist's three staves), the lowest is the pedals and the other two
      the manuals;
    - every channel on one tonewheel organ program joins one organ and one rotary speaker, its channels as lines;
    - one track holding both hands is split moment by moment: the top note and a block chord
      moving with it go to the upper manual, held chords under a moving tune to the lower, and a
      low note a fifth or more under the rest to the pedals;
    - a tune keeps its manual while it moves by steps.
  - **The drawbars** from the piece's character:
    - quick and linear: the jazz 888 with the 3rd percussion;
    - slow: a ballad's 838/808 with C1 (clean: a slight movement that blurs neither the line nor
      the attack);
    - chordal: a fuller 888800000;
    - the program sets rock and percussive.
  - **A 4' melody:** a tune within a fourth above its accompaniment (in its range), or alone and low (mean under E3),
    gets the 4' leading an octave up with a little 16' and 8' under it: 302800000.
  - **Played very low, registered higher:** when the upper manual's notes lie low (mean under E3: an
    octave; under F#2: two), every drawbar moves to the one an octave above (16' → 8', 5⅓' →
    2⅔', 8' → 4', 4' → 2', 2⅔' → 1⅓', 2' → 1'; the top three have none). The jazz 888000000
    becomes 008880000 (or 000808080); the 8' alone becomes the 4' alone, 000800000. A low line
    stays clear instead of muddy. A little of the sub-octave stays (a third of the 16' an octave
    up: 308880000), as a low line may be low for its weight. A track that never sounds two notes together is a tune,
    whatever its register: all of it on the upper manual.
  - **The file's own balance:** an accompaniment written quieter than the tune (by velocity and
    its channels' expression, on General MIDI's square law) gets a lower manual that much softer,
    3 dB a step. At most ~6 dB (`PJ_TONEWHEEL_BALANCEGAP`): an accompaniment written much
    softer (say 11 dB) would be left a whisper under the tune, so past that it is set apart by
    colour instead: the hollow 8' (008060400's shape: the 8' with its odd harmonics, the
    clarinet) at 6 dB under, its vibrato off under the tune's C3, as a trio organist sets two lines
    apart. E.g. a quiet line in the tune's register under a 4' melody: 005030100 instead of
    102300000. The expression pedal follows only the tune's channels (CC11), the
    accompaniment's loudness being in its registration.
  - **General pauses re-register:** where every line rests half a beat and a quarter second or
    more, one more drawbar is pulled out (the 4', the 2', the 2⅔', the 1', the 1⅓', the 1⅗').
    At most four; with more pauses, the ones nearest 35, 55, 75 and 90 % of the piece, so the
    organ grows toward the end. The lower manual and pedals follow, the sliders gliding.
  - **Routing:** `tonewheel-upper-manual`, `tonewheel-lower-manual` and `tonewheel-pedal` are the same one
    tonewheel organ and rotary speaker, their notes kept on that division whatever the plan says, e.g.
    `-reinstrument grand-piano=tonewheel-upper-manual,double-bass=tonewheel-pedal`; played alone (`-inst`, live) too.
  - **The harmonic percussion** (3rd, fast) where the upper manual's line is mostly single notes,
    detached and moving (≥ 60 % single, < 45 % legato, ≥ 1.5 notes a second): the jazz line.
    - Not in legato, chordal, slow or rock playing.
    - One choice for the piece. A single 8-bar-or-longer stretch covering a quarter of the piece
      that clearly asks the other way switches it there and back: at most two changes, mostly none.
    - The percussive organ (GM 18) keeps it throughout.
    - The jazz setting is Jimmy Smith's: 3rd, fast, **soft** (the ping without the normal setting's
      drop of the whole manual). A ballad's tune of single, spaced notes (mostly detached, 0.4-2.5 a
      second, mean over G4) gets the 2nd, slow, soft: a bell under each note.
    - **The touch chooses the ping:** single-trigger, it strikes only after every upper key has
      been up (~35 ms to charge). Where it is on, a legato move into a bar's first note (4/4
      assumed) or a clearly louder note (+12) is detached: the note before let go 45 ms early, at
      most one every 1.5 s, never while another upper key is held. The other legato moves stay as
      written, without the ping (`PJ_TONEWHEEL_DETACH=0`: none).
    - **The jazz upper with the percussion is 888000008:** the 1' is silent while the percussion
      is on (its busbar taken for the ping) and comes in where the percussion is switched off.
    - **The lower manual as the percussion's stand-in:** an organist's trick: "if you are not
      playing left hand bass and need an extra octave of percussion-like sound, set your lower
      manual drawbars to 008880080". With the percussion on (3rd, fast) for the whole piece and
      the left hand comping (mostly chords) above the bass (the pedals carry it, or the lower's
      notes average above G3), the lower manual gets 008880080's shape at its planned level,
      e.g. 005550050 (`PJ_TONEWHEEL_LOWERPERC=0`: never). With the left hand's own bass it keeps
      its derived registration (jazz: ~748, the classic 838/848).
    - **The lower's vibrato off under a fast rotary speaker:** C3 on the lower manual under fast rotors
      smears the accompaniment. Through each planned fast phrase its vibrato tab is off (dry,
      tight comping under the upper's C3) and back on after.
  - **The vibrato tabs:** C3 on both manuals by default. Counterpoint (a moving pedal line, the
    lower manual a single line of its own, plain harmony under 0.3, not chordal) is played straight,
    both tabs off, the lines clear as on a pipe organ (BWV 525, 537, 541). A lower manual carrying the
    bass itself (no pedal line, its single notes under F3) has its tab off, the bass tight, as trio
    organists play the left hand's line. The plan prints `vibrato C3 upper only` / `(tabs off)`.
  - **Preset keys:** a re-registration at a pause shorter than 0.7 s (`PJ_TONEWHEEL_PRESETKEY`, s) is
    made by the B preset key, the upper manual's new registration at once; at longer pauses the
    drawbars are pulled and glide as before.
  - **The ending,** on a final chord (the notes sounding at the end, from the last of them begun; its
    length by the tempo map, a ritardando included) of 1.5 s or more (`PJ_TONEWHEEL_ENDING=0`: none):
    - the rotary speaker (when planned), on four in five such chords of 2 s or more
      (`PJ_TONEWHEEL_ENDROTARY`): fast at 12 % of it, slow again at 80 %, the rotors still winding
      down when it is let go; already fast, slow at 35 %;
    - the expression pedal (when the file has no CC11): a ballad's closing from 30 % of the chord to
      the end (to 0.6 of the pedal, ~−12 dB); otherwise the swell, the chord struck, eased back to
      0.85 and opened past where it was (1.2) by 75 %;
    - two more drawbars pulled out through it (the next of the pauses' order), the chord opening up:
      not a ballad, not on harmony thinned to one foundation;
    - the rock organ, on one ending in two (`PJ_TONEWHEEL_DIVE`): **the run switch off** half way
      through it. The generator coasts down on its inertia (`PJ_TONEWHEEL_COAST`, 4 s), its pitch
      sinking and its voltage falling with its speed, the scanner slowing with it: a held C4 falls
      ~750 c in 1.6 s. The dive is then the ending's gesture alone: no swell, no drawbars pulled against it.
  - **Glissandos:** the palm swept up the white keys from an octave and a bit under the note into it
    (0.16-0.26 s, each key held into the next, the last let go just before so the percussion strikes
    the note). Into the first note of a planned fast phrase (jazz, rock, full, percussive), and on
    the rock organ or a full chordal piece into the music resuming after a re-registering pause (the
    later ones first) or into the final chord. Only where the upper manual is free for the sweep, not
    on complex harmony (0.3 or more) nor in a ballad; at most two (`PJ_TONEWHEEL_GLISS`).
  - **The expression:** with no CC11 in the file it follows the velocities (slowly, as a foot).
  - **The rotary speaker:** the file's own if it sends CC82, or CC1 or CC64 on a channel it wrote for a
    tonewheel organ (a reinstrumented piano's sustain pedal is its damper, not the the rotary speaker's switch: ignored
    on the organ). Otherwise it is planned:
    - most pieces stay slow throughout;
    - about one in four (one in two on the rock organ) goes fast in its strongest phrase (the most,
      loudest notes a second between the band's rests), or in two;
    - the choice is drawn from a hash of the notes, so the same file gets the same plan every run.

    - **A nudge on a long note:** on a note held 1.6 s (and two beats) or more alone, with nothing
      beginning in its middle 60 %, the slow rotors are asked a little faster, 1.6-2.4 x the slow
      speed (drawn from the notes), from ~45 % of it to ~70 %. Through their slow PI control the
      horn swells and settles (0.8 → ~1.8 Hz and back) while the drum barely stirs. Only where
      the plan has the rotary speaker slow, at most one every 8 s.
    - **Trills with a rising touch:** a line alternating between two neighbouring notes (a
      semitone or a tone), six notes or more each within 0.2 s (or four within 0.1 s), is played
      from about half its velocity up to 1.3 × (at most 127): the contacts struck ever harder, the
      key clicks sharpening through it (`PJ_TONEWHEEL_TRILL`; BWV 537 and 525 have seven each).
    - **Harmonic complexity:** at every onset, over what sounds then: the pitch classes beyond a
      triad, a semitone or tritone among them, a second or third under C4 (0..1; Bach's chorales
      ~0.2, jazz standards 0.3-0.45). From 0.25 the 16' and 5 1/3' fade, from 0.4 the upper is a
      single foundation, 008300000 (or 000800000 when its tune is low): complex harmony on the
      888's sub-octave and fifth is mud (`PJ_TONEWHEEL_COMPLEX`).
    - **Clarity for the lower manual and pedals:** a pedal line (more for a busy, walking or
      contrapuntal one) and rich harmony ease the lower's 16' and 5 1/3' back and put the pedals on
      less 16', more 8' (`PJ_TONEWHEEL_CLARITY`). BWV 537 (`-reinstrument organ=tonewheel`): lower
      637000000 → 428000000, pedals 82 → 63.
    - **Trills thinned:** from a planned trill's start the manuals' drawbars other than the 8' and
      4' glide down by up to 80 % (888000000 → ~228000000), back after it (`PJ_TONEWHEEL_TRILLTHIN`):
      a trill on a thick registration is a blur.
    - **The lower manual crowding the pedals:** its held notes low (under C4) and close above the
      pedal note (within an octave and a half), where its 16' doubles its line into the pedals'
      register: its 16' and 5 1/3' eased back (up to 75 / 70 %), followed over ~0.8 s rising,
      ~3 s falling, slight and gradual (`PJ_TONEWHEEL_CROWD`). BWV 537 at 1:45-1:51: the lower's 16'
      ~4 → ~2.3.
    - **The upper manual low over the others:** its notes under G4 and close above the lower's or
      the pedals' (within an octave), where its 16' doubles its line onto theirs: its 16' and
      5 1/3' eased back (up to 75 / 70 %), its 4' up 1.5 steps, as gradually. BWV 537 at
      1:40-1:53: the upper's 16' and 5 1/3' 8 → ~4.5.
    - **The lower manual carrying the bass line:** the pedals resting over a second and its low
      notes moving (over ~1.5 a second): its 4', 2 2/3' and 2' drawn out (up to 3, 2, 2 steps) for
      the line's definition, over ~0.8 s, back over ~2 s (`PJ_TONEWHEEL_BASSLINE`). BWV 537
      4:17-4:30. `PJ_TONEWHEEL_MUDLOG=1` prints all these corrections every second.
    - **Muddiness corrected online:** while playing, close intervals held low on the manuals (a
      second under C4, a third under C3) and a pedal note with manual notes close above it under
      C3 ease the manuals' 16' and 5 1/3' back (up to 70 / 80 %), the pedal's 16' (up to 50 %), and
      give the 4' a little more; the sliders glide there in ~0.3 s and back in ~1.5 s when it
      clears (`PJ_TONEWHEEL_MUD`). A held C3-D3-E♭3 on 888: its sub-bass −5 → −13 dB of the sound.
    - **The fast switch on a long held chord:** where three notes or more are held unchanged for
      2.5 s or more (nothing begins or ends). Where the chord is struck there, an organist's way:
      "I switch to fast just before I hit the note and switch back to slow in the middle of the
      note". The switch goes to fast 0.1-0.3 s before the chord and back to slow at 40-60 % of it:
      the horn swells up to speed and settles, the drum half way. A chord whose notes began at
      different times gets the short flick inside it instead: fast for 0.35-0.75 s in its first
      half, back before the rotors get there. About two in three such chords
      (`PJ_TONEWHEEL_FLICK` 0.65), half as many in a slow part (under a moment a second over the
      10 s around it: "sometimes I leave it on slow over a slow part or a long note just to have
      that clear sound"). 10 s apart at least, only where the plan has the rotary speaker slow; such a
      chord is not nudged too. Measured on a struck 6 s chord: the horn 0.8 → 7.9 Hz and back to
      0.9 Hz before it ends. The plan's speed changes are applied
      by the clock, as the nudges are: a held chord has no events to carry them.
      `PJ_TONEWHEEL_FASTSHARE` sets the share of pieces with a fast phrase.

    Played live, the player rides it by the music's intensity instead.
  - The `PJ_TONEWHEEL_*` overrides apply over the plan.
- **Live, the controller's knobs (K1-K6):**
  - **K1-K4 draw the upper manual** along the tradition's own paths (not a linear map):
    - **K1, soft to hard:** 16 of the most used registrations in the order an organist pulls them as
      a tune grows, piecewise linear between them, in whole steps:
      008000000, 008400000, 808000000, 838000000, 868000000, 688600000, 888000000, 888000008,
      888400000, 888600000, 888800000, 888808000, 888880000, 888888000, 888888880, 888888888,
      continuously between them. Its last third also drives the 122 harder (to 2.5x).
    - **The lower manual follows the upper**, as organists derive the accompaniment's
      registration from the melody's: of the same family, softer and darker. Each drawbar keeps a
      share of the upper's, then a step less (`PJ_TONEWHEEL_LOWER_SOFTER`, 1 ≈ 3 dB). The shares are
      16' 0.85, 5⅓' 0.45, 8' 1, 4' 0.55, 2⅔' 0.45, and the top 0.3 down to 0.15. So the jazz
      888000000 gets ~637000000 below it, close to the classic 838, and full organ a mellow
      tapering 6.3.7.3.3.1.1.1.0. `-play`'s plans derive their lower manual the same way. Under
      a pedal bass (the plan's clarity) the 5⅓' eases further, toward another organist's
      favourite, 888000000 over 808000000 with pedals 80. A lower or pedal set by hand
      (`PJ_TONEWHEEL_LOWER`, `_PEDAL`) is kept through the plan's re-registrations.
    - **The pedals follow too** (their two drawbars): the 16' by the upper's loudness, the 8' by
      its brightness (the share of its 4' and above). Round registrations get the simple pedal,
      bright ones a brighter one: whisper 5.7/1.5, ballad 7/1.5, jazz 8/1.5, gospel 8/3.5, full
      8/6.8. `-play`'s plans derive theirs the same way.
    - **K2, hollow to full:** left thins the registration to the 8''s odd harmonics (8', 2⅔', 1⅗':
      the clarinet's hollow); right fills in the octaves and mutations (a chorus).
    - **K3, dark to bright:** left takes the top away; right adds the whistle (1', 1⅓', 2').
    - **K4, light to deep:** left removes the 16' and 5⅓'; right adds the 16''s growl.
    - The middles of K2-K4 change nothing, so K1 alone walks the classics.
    - **The drawbars are continuous**, between the steps too (3 dB a step, below the first fading to
      silence). Each is a slider pulled by a hand: a PI control of its speed toward its goal
      (`PJ_TONEWHEEL_DRAWBAR_KP` 8, `_KI` 20, top speed `_SPEED` 16 steps a second, stopped at its
      ends, no windup against them). It glides there in a few tenths of a second, a touch past
      sometimes, never in steps: the 16' pulled in from 8 fades 20 dB in ~0.4 s. A plan's
      registration changes glide too.
    - The registration is printed as it changes, with the station's name when it is one.
      `PJ_TONEWHEEL_KNOBS=k1,k2,k3,k4` sets them offline.
  - **K5 is the overdrive:** the rotary speaker's amplifier driven harder, from as registered (left)
    to 8 x (right): its valves' grit, the level kept near (the amp's output falls as its drive^0.3).
  - **K6 is the the rotary speaker's half-moon:** stop (brake) to the left, slow in the middle, fast to the
    right.
- 2.8 % of a core for a five-note chord with the rotary speaker.

    ./pajupilli -inst tonewheel -seq "on 48 100 on 60 100 on 64 100 on 67 100 wait 3 off 48 off 60 off 64 off 67 wait 1"

### Harpsichord

`-inst harpsichord` (GM 7; `research/harpsichord.md`, `src/harpsichord.cc`): a large North German
double of the Hass kind on the grand's string engine: 61 keys F1–F6 and four choirs of strings,
two at pitch (8'), one an octave up (4'), one an octave down (16'). Each string is plucked by a
plectrum on a jack: the jack rises at the key's speed, the plectrum bends under the string and
lets go at a fixed force, so how hard a key is struck hardly changes the sound, as on the
instrument. Each string has its cloth damper.

    ./pajupilli -live -inst harpsichord        # 8' + 8'
    ./pajupilli -live -inst harpsichord-8      # one 8'
    ./pajupilli -live -inst harpsichord-full   # 16' 8' 8' 4'
    PJ_HPSI_STOPS=16,8,4 ./pajupilli -live -inst harpsichord   # any registers

- **Registers:** a register on, its row of jacks plucks; off, its strings keep their dampers and
  only ring along through the bridge. The rows pluck one after another, not together.
- **The pedal** (CC 64) is a register pedal, as revival instruments had: down, it adds the 4' and
  the 16' from the next pluck on.
- **Tuning:** just intonation, fixed before playing as a harpsichord's is: every interval from
  the key's tonic a ratio of small numbers (1, 16/15, 9/8, 6/5, 5/4, 4/3, 45/32, 3/2, 8/5, 5/3,
  9/5, 15/8), every octave alike. In `-play` the tonic is the file's key signature or, without
  one, the key its notes fit best (printed at the start); alone it is C. `PJ_HPSI_TONIC=0..11`
  chooses it, `PJ_HPSI_TUNING=equal` gives equal temperament.
- **Tone:** the rows pluck at different places (the back 8' an eighth of the string from the nut
  in the bass to a third in the treble, the front 8' a little further on, the 16' nearer the nut);
  a string's two directions are tuned 0.8 % apart by the bridge pin: the slow beat in the sound.
- **Soundboards** (`tools/harpsichordboard.py`, since 2026-12-03): its own, not the grand's. A
  thin spruce board (2.6 mm in the treble to 5 mm in the bass, grain along the spine, nothing
  under the bridges) carries the 8' bridge (both 8' choirs) and the 4' bridge, with the 4'
  hitch-pin rail, a cut-off bar, two ribs and the rose before them; the 16' has its own strip of
  board by the bentside behind the 8' hitch-pin rail, as Hass built it. Each string stands on its
  bridge where its length puts it. The microphones: a crossed pair 0.8 m over the board towards
  the bentside (`PJ_HPSI_MICX` 0.45 m from the belly rail, `PJ_HPSI_MICY` 0.55 m from the spine,
  `PJ_HPSI_MICZ` 0.8, `PJ_HPSI_MICPAT`). `PJ_HPSI_GRANDBOARD=1`: the first stage's grand board
  and microphones, for comparison; `PJ_HPSI_BOARD` scales every string's share of its board.
- **Agogic accents** (`-play`, the director acting, any style; `PJ_HPSI_AGOGIC`, 1): a note that
  matters comes 12-40 ms late, the silence before it taking the time, as a harpsichordist stresses
  what the instrument cannot play louder: an appoggiatura on the downbeat or half bar (25-35 ms), the
  long note a run goes to (25), the phrase's crest (20), a long note on the downbeat (15). Only where
  the harpsichord strikes alone, never under a drummer; `PJ_AGOGIC_LOG=1` prints each.
- Not built: the lengths behind the bridges, the air in the case, the buff and lute stops and the
  pedal instrument of the plan. All four choirs under dense random playing: about 36 % of a core
  (the grand with its pedal down: 29 %); on its own boards some 5 % more instructions.

### Chromatic percussion

General MIDI 9–16 on one struck-bar engine (`src/bars.cc`; `research/chromatic_percussion.md`), with
the vibraphone above and the dulcimer on the piano's strings. Notes outside an instrument's compass
are folded in by octaves; in `-play` a glockenspiel or xylophone part written lower is first moved up
by whole octaves as one, so a line keeps its shape (`PJ_BARS_PARTSHIFT=0`: key by key). A mallet meets its bar where the bar is, so a repeated note may add to
the ring or take from it, and no two strokes land in quite the same place.

| `-inst` | GM | Compass (sounding) | What sounds |
|---|---|---|---|
| `celesta` | 9 | C3–F8 | steel plates on felt, a tuned box under each, felt hammers, dampers and pedal (below) |
| `glockenspiel` | 10 | G5–C8 | thick steel bars, bare, hard mallets: as Timoshenko beams 1 : 2.73 : 5.28 : 8.57 (G5) to 1 : 2.62 : 4.81 : 7.32 (C8) (`PJ_GLOCK_TIMO=0`: the thin bar's 1 : 2.76 : 5.40 : 8.93), all ringing on |
| `music-box` | 11 | C4–C8 | a comb's teeth (1 : 6.27 : 17.5), plucked by pins, heard through the box |
| `vibraphone` | 12 | F3–F6 | (above) |
| `marimba` | 13 | C2–C7 | rosewood bars tuned 1 : 4 : 10 where they are long enough (the 10 to C#4, the 4 to D#5; above, as the short bars come out, 2.6 and 6 at C7: `PJ_MARIMBA_UNTUNED` 0, all tuned), a tube under each, yarn mallets, a hard stroke through the yarn to the core (brighter; C2–C4, fading out by C5; `PJ_MARIMBA_VELHARD` 0: one mallet) |
| `xylophone` | 14 | F4–C8 | rosewood bars tuned 1 : 3 : 6, hard mallets, short notes |
| `tubular-bells` | 15 | C2–C8 | church bells below C4, brass tubes C4–G5, carillon bells above: three instruments, changing suddenly (below) |
| `dulcimer` | 16 | G2–A6 | courses of steel strings, light leather-faced hammers, no dampers, in its own box (`src/dulcimer.cc`) |

The celesta is fitted to a recording. The tubular bells are researched (research/tubular_bells.md)
and their tubes fitted to the recorded GM sets. The other five are first forms from general
acoustics, not yet checked against the literature or recordings. In a MIDI file the marimba and the
xylophone roll a long note (0.8 s or more, 0.45 on the xylophone): the hands in turn, 7 strokes a second
low to 12 high (the xylophone 12-16), a chord's notes shared by the hands, the level the director's
through it (`PJ_BAR_ROLL` 0: one stroke). The bars tune each stroke by ear as the tubular bells do
(below; `PJ_BARS_TUNE` 0: the tubular bells only), and so do the vibraphone, the steel drums, the
kalimba and the tinkle bells (each note's own partials as struck), and the timpani (the pedal set by ear at each
new key, the head's pitched family; `PJ_TIMP_TUNE_LIM` 15 c). The dulcimer (a large chromatic
concert dulcimer, 1.27 m along its front rail) sounds through its own box (`tools/dulcimerboard.py`):
a spruce top on two braced bridges, a back, and the air of its chambers breathing through two roses;
two microphones 70 cm over it (`PJ_DULCIMER_MICX`, `MICY`, `MICZ`, `MICPAT`;
`PJ_DULCIMER_GRANDBOARD=1`: the grand's board and microphones, as before). Only its 51 courses ring
(`PJ_DULCIMER_ALLKEYS=1`: all 88). Research: research/chromatic_percussion.md 7.

**Tubular bells** are three kinds of bell on one keyboard, the change from one to the next sudden:
the tubes being a portable carillon, and the low tubes a cheap, portable church bell.
- **C4–G5, the tubes:** ¾" brass (`PJ_BELLS_DIAMETER`, mm: 19.05; 31.8 or 38.1 for the bigger
  orchestral sets), a plug at the top, struck on its cap. Their modes come from a Timoshenko beam
  computed at start (shear and rotary inertia flatten the upper partials: 2 : 2.96 : 4.07 : 5.33
  at C5, as the recordings have them). No mode sounds at the note: the ear hears it an octave
  under the 4th. Each mode is a doublet; the stroke's direction (a careful horizontal blow, ±10°)
  shares it between the two and they beat slowly. The stroke drives a little of the
  longitudinal mode too (`PJ_BELLS_AXIAL`, 0.1). The strike note rings ~35 s to -60 dB (down
  30 dB at 17 s, as heard on a real set), its upper partials much less (`PJ_BELLS_LOSS`,
  `PJ_BELLS_LOSSCUBE`).
- **The hammer has two faces:** rolled rawhide, and wood with a click from the cap's rim. The
  player turns to the wood from velocity 100 up and back to the rawhide below 80, only when a gap
  of 0.4 s gives the time; with the wood the stroke is a little lighter (`PJ_BELLS_HARD_VEL`,
  `PJ_BELLS_SOFT_VEL`, `PJ_BELLS_TURN`, `PJ_BELLS_HARD_EASE`; `PJ_BELLS_FACE` 0 or 1 holds one).
- **Below C4, church bells:** cast bronze, true-harmonic (hum 0.5, prime, minor-third tierce,
  quint, nominal 2, superquint, octave nominal …), each partial a doublet, about 2 t at C4 and
  twice as heavy every four semitones down. The hum and prime ring a minute or more. A heavy
  padded hammer, or an iron one for the loud strokes. `PJ_BELLS_OLDSTYLE=1`: the hum sharp and
  the prime flat, as in old bells.
- **Above G5, carillon bells:** the same partials, small bells struck by iron clappers.
- **Tuning:** each stroke of a key not already ringing is tuned by ear (jyrki-spectral): its own
  partials against all that sounds, the bells' own ringing too, within `PJ_BELLS_TUNE_LIM`
  (15 c). The tierce and the tubes' 3rd partial count only lightly. The band hears the bells by
  their own inharmonic partials. `PJ_BELLS_TUNING=tet12`: equal temperament. `PJ_BELLS_LOG`
  prints each stroke's pull.
- **The damper:** a felt bar pressed on the tubes (two felt strips, 25–45 and 120–140 mm under
  the top), lifted by the sustain pedal (CC 64 down: all ring) and by a key held. Each mode is
  taken by how much it moves under the felt (the tube's own shapes), the felt's loss rising with
  frequency; of each doublet the direction pushing into the felt is taken fully, the one sliding
  along it by the felt's grip (`PJ_BELLS_FELT_MU`, 0.4): a damped tube dies in 0.3–0.4 s to
  -60 dB (`PJ_BELLS_DAMPER` 20, `PJ_BELLS_DAMPER_TIME` 0.04 s; `PJ_BELLS_FELT=0`: one law for
  every mode, as before 2026-12-04). As it meets a ringing tube the felt is heard faintly: the
  bar's push and its fibres rubbing (`PJ_BELLS_FELT_TOUCH`, 1; 0 silent). A key let go without
  the pedal gets the half pedal, the felt only touching (`PJ_BELLS_HALFPEDAL`, 0.2: 1.6–2 s); the
  next stroke clears the keys let go. A file with no pedal still rings: the director holds short
  notes on to ~3 s by the band's quiet and lets them go at a clashing harmony
  (`PJ_BELLS_RING`, 3 s; 0 as written), and a note let go at a clash is stopped with the full
  felt, not the half pedal (`PJ_BELLS_CLASHDAMP`, 1; 0 the half pedal).
- **The swing:** a struck tube rocks on its cord (a double pendulum, the cord's quick mode held
  by the guide boards: 0.57 Hz at C4, 0.72 Hz at G5; ~20 s to -60 dB) and twists on it (a
  bifilar hanger, ~1.4 Hz, ~4 s) when the blow misses the axis (`PJ_BELLS_TWIST`, mm, 0.5). The
  harder the blow the more it swings, a second blow adds to it, the felt stops it. The swing
  moves the tube a millimetre or two towards the listener (the sound's way and strength), the
  twist turns each doublet's two directions against the listener (the modes sound as dipoles):
  a slow, faint wavering of the partials (`PJ_BELLS_SWING`, 1; 0 still).

#### Celesta

`-inst celesta` (GM 9; `research/celesta.md`): a 5½-octave instrument, C3–F8 at
sounding pitch, every key its own plate, box, hammer and damper.

    ./pajupilli -live -inst celesta        # the sustain pedal lifts all dampers

- **Plates:** flat strips of spring steel resting on felt at the two points where their lowest
  mode does not move, tuned by their length for that mode alone. Their overtones are a free
  strip's, none of them harmonic (2.73, 5.35, 8.84, 13.3 times the fundamental), and the twisting
  modes, which lie close over the fundamental in the short top plates. The felt takes every mode
  that moves on it within tenths of a second and spares the first.
- **Boxes:** a wooden resonator under each plate, its air tuned to the plate. The air is what is
  heard, and by sounding it takes the fundamental's energy: the box sets how long a note rings
  (about 11 s at middle C, 1 s at C8).
- **Hammers:** felt on a small head, soft and heavy in the bass, hard and light at the top, each a
  millimetre or two off its plate's middle. **Dampers:** felt on the plate's far end.
- **The sound:** nearly a pure tone, with a metallic edge at the attack (the 5.35 partial, about
  33 dB under) and the knock of the action in the case's wood under it. Those three, and the ring
  times, are fitted to a recording.
- About 0.6 % of a core. `PJ_CEL_PLATE` (the metallic edge), `PJ_CEL_KNOCK`, `PJ_CEL_RING`,
  `PJ_CEL_HARD` (the felt), `PJ_CEL_A4`.

### Sound effects

GM 121–128 as physical systems too (`src/sfx.*`, on the modal instrument's frame):
`-inst fret-noise` (a fingertip sliding over a wound string's windings: a squeak at the slide's
speed, the string and a guitar body ringing with it; the key chooses the string, to C3 the low E
(windings 0.25 mm apart), to C4 the A (0.22), then the D (0.18), each ringing on its own, and the
slide's speed, higher keys faster; `PJ_FRET_STRINGS=0`: the low E always, as before 2026-12-03), `breath-noise` (the choir's
vocal tract whispering: the folds apart, the glottis's turbulence through the tract, the key
choosing the mouth's shape; the tract blown past the turbulence's saturation on every vowel, the
velocity the strength, 16 to 127 about 29 dB on every key; `PJ_BREATH_VEL=0`: the lungs' pressure by
the velocity as before 2026-12-04, which saturated on most vowels and moved nothing), `seashore` (bubbles: each rings at Minnaert's frequency 3.26 / R,
damped and chirping upward as van den Doel models liquid sounds, their sizes from a power law,
their rate following each wave's crash, wash and backwash), `bird-tweet` (the syrinx's labia as a
van der Pol valve driven by pressure and tension gestures after Gardner et al., the beak's
resonance following the note; each key its own bird, its repertoire drawn from the key: three songs
of two or three phrases, each phrase one kind of syllable, a falling or rising sweep, a whistle or a
trill's quick notes; held, it sings them in turn, never the same twice running, 0.6–1.6 s apart;
`PJ_BIRD_HOLD=0`: the throat springs to the song's low note between two syllables, as before 2026-12-22;
`PJ_BIRD_SONGS=0`: one phrase of falling sweeps again every 0.4 s, as before 2026-12-03), `telephone` (a polarised ringer: the 20 Hz ring
current, as long as the key is held, turns the armature against its spring, ~19 Hz; on it a long
arm, springy itself, whose steel ball bounces off one small steel gong into the other as it will,
now and then striking twice, through Hertz contacts solved with the step. The key's velocity is
how fast the current comes up (0.3 s soft, 15 ms hard), so how soon the arm swings fully, not how
loud: the first strokes reach only the nearer gong, unevenly, before the swing locks into 40
strokes a second (a key let go sooner than 0.25 s from the ring's start: the ring relay holds the
current to then, so a short key still rings, `PJ_PHONE_MINRING`, 0: as before 2026-12-04, when a
60 ms key rang nothing); let go, the arm coasts down through a few last uneven strokes, and at rest the
ball lies on the nearer gong's rim, damping its partials (its fundamental too) by how much each
swings there, while the other rings on. One key: two gongs, the key's (its fundamental two
octaves up) and one a minor third over it; two keys: those two; three or more: the ball goes round
all of them in pitch order, a gong a stroke. Keys changed while held: the gongs slide to the new
keys as they ring (in pitch, 0.4 s; a key more, a new gong at once at its key; a
key fewer, a gong rings out where it is); let go, they hold their pitch. Each gong 16 modes of 4 numbers, frequency, decay,
shape at the strike, radiation: a stamped bowl's (m, n) families as doublets, ringing 50 % longer
than steel's Q ~1000), `helicopter` (the blade-vortex slap once a blade passage, the thickness
noise, the tail rotor, the turbine; spinning up and down; it circles 60 m round a point 100 m off,
30 m up, at 35 m/s: nearer and farther, brighter and darker, the Doppler's pitch, left and right;
`PJ_HELI_FLY=0`: in one place, as before 2026-12-03), `applause` (an audience of up to 960
clappers in 40 rows, each with their own hands, the air between the palms a resonance as Peltola et
al. measured; each keeps their own rhythm and joins at their own moment, `PJ_APPLAUSE_JOIN` (0.35) s
the mean; in a long one, struck at least moderately (from velocity 57, wholly from 70), some seek
a beat from the 15th second on, their phases pulled toward their nearest fellow seekers' and the
hall's, a partial rhythm in the wash as Neda et al. found: `PJ_APPLAUSE_SYNC_LATE` (0.45), and
`PJ_APPLAUSE_SYNC` (0) for a beat from the start; the fast ones tire, `PJ_APPLAUSE_TIRE` (0.25); let go,
the whole hall fades out together over `PJ_APPLAUSE_TAIL` (2) s;
the key sets the crowd's size), `gunshot` (the bullet's N-wave, then the muzzle blast as Friedlander's
wave and its ground reflection; lower keys a larger calibre; each shot heard from its own place,
4–12 m off, the ears and the gun at their own heights: the crack's lead, the reflection's delay and
strength and the level by the distance drawn per shot, `PJ_GUN_PLACES=0`: one place, as before 2026-12-03).

### FX 1 (rain)

`-inst fx-rain` (GM 97), A0 to C8 (`src/rain.*`; research in `research/fx_sounds.md`): rain
falling on tuned glass bowls. The classic patch ("Ice Rain") is a pad under a glassy ping
re-struck from a short sample loop; here the rain itself strikes the glass.

- **The bowls:** each key sets out four thin glass bowls, on its note, the octave, the twelfth
  and two octaves (K4: one to five). Each rings in its bending modes n = 2..5 (1, 2.83, 5.42,
  8.77 × its pitch; the wall thinned, as a handbell's, to put n = 3 on 3.0, so it does not lie
  a semitone under the 3× bowl). Each mode is a doublet split a little by the glass's flaws,
  so it beats slowly. T60 is ~4 s at middle C, shorter up the keyboard. A smaller bowl catches
  fewer drops.
- **The rain:** drops arrive at random. Their sizes follow Marshall and Palmer
  (N(D) ~ exp(−4.1 R^−0.21 D)), weighted by their fall speed, the largest growing with the
  rate. Velocity is the rain rate, 0.3 to 90 mm/h: a drizzle of small drops to a downpour with
  large ones. The wind's gusts (±35 %, over seconds) move the rate for every key alike.
- **A drop on the glass** gives its momentum (D³v) to the modes, through a pulse lasting D/v
  (0.25–0.5 ms, so large drops are duller). Where it lands decides which modes ring: the angle
  splits each doublet, the height on the wall favours the low modes. The impact also ticks.
- **A drop into the water** pushes the bowl weakly. A 0.8–1.2 mm drop always traps a bubble
  (13–21 kHz); a drop over 2 mm often traps a larger one (1–10 kHz). Each bubble is a van den
  Doel bubble (Minnaert's pitch, damped, chirping up), as in `seashore`.

The large drops are the plinks; the many small ones keep the bowls ringing between them, a
soft bed of the chord. On the key, a single large drip strikes the note's bowl near its rim,
sized by the touch. On release the rain on those bowls stops and a hand damps them (≤ 1.5 s).
Knobs (live's K1–K4, `-seq`'s `knob K X`; their starting places `PJ_RAIN_DENSITY`,
`PJ_RAIN_WATER`, `PJ_RAIN_RING`, `PJ_RAIN_BOWLS`):

| Knob | Sets |
|---|---|
| K1 | the drops' density on the note's bowl, 25 to 800 a second (default 140) |
| K2 | the water: bubbles and ticks, 0 to 2× (default 1×) |
| K3 | the bowls' ring, × 0.25 to 4 (default 1) |
| K4 | bowls per key, 1 to 5 (default 4) |

The sustain pedal holds; pitch bend ±2 semitones.

Against FluidR3's Ice Rain (`tools/synthcompare.py profile`, with TimGM6mb and Jnsgm2 as the
references): the droplets here are on the key and random, where FluidR3's are a periodic ping
train (~14–24 Hz) that barely follows the key (20 c per key). The held level falls alike (~6 dB/s
at first). Here is noisier above 6 kHz (the bubbles), with a much sharper onset (a drop on
glass), 4 dB of key-to-key level scatter (each note its own rain, against their ~0.5 dB), and a
little darker when played harder (large drops strike longer).

### FX 2 (soundtrack)

`-inst fx-soundtrack` (GM 98), A0 to C8 (`src/soundtrack.*`; research in
`research/fx_sounds.md`): a keyed aeolian harp, strings sung by the wind. The classic patch is
a classic digital synth's "Soundtrack": a dark, chorused pad of the note and its fifth. Every GM set keeps
it as a string pad layered with a copy a fifth up.

- **The strings:** each key has a course of four nylon strings. Three are on the note, a few
  cents apart (they beat: the chorus), and one is on its fifth. Each string rings in up to six
  modes (T60 ~3.5 s at middle C, longer down the keyboard).
- **The wind:** a blower gives a steady wind, shared by every key (gusts ±0.3 %, over
  seconds). The key slides a shutter that lets the wind across its course: as far and as quickly
  as the touch, the whole travel in ~0.8 s at the hardest.
- **The wake:** vortices shed alternately off each string at the Strouhal frequency, which is
  tuned to the string's first mode. Each stretch of string has a wake oscillator (Facchinetti,
  de Langre and Biolley's van der Pol model: ε = 0.3, A = 12; its lift from the string's mass
  ratio, μ ≈ 750 for nylon in air), coupled both ways with the string. The wake locks onto the
  string's own mode (vortex-induced vibration), so the note is the string's pitch. The string
  blooms over ~1/(ζω), half a second or so, behind the shutter.
- **Dark to bright:** as the shutter slides it first uncovers the main stretch (the first
  mode). Then, one after another, it uncovers short side slots where the wind is 2 to 5 times
  faster, each across the antinode of the mode it locks. The tension's swing (∝ the swing²)
  also reaches the bridge along the string: the octave. A soft key sounds the fundamental and
  its fifth; a hard one adds the harmonics. The note opens over its first second and then
  settles a little. The slots hiss faintly.
- **Release:** the shutter closes, and its felt edge rests on the strings (T60 ≤ ~2.5 s at
  middle C).

Knobs (live's K1–K4, `-seq`'s `knob K X`; their starting places `PJ_AEOLIAN_GUSTS`,
`PJ_AEOLIAN_SWELL`, `PJ_AEOLIAN_FIFTH`, `PJ_AEOLIAN_RING`):

| Knob | Sets |
|---|---|
| K1 | the gusts, 0.04 to 2.4 % (default 0.3 %; a wake catches its lock only within ~±2 %) |
| K2 | the swell (the shutter's travel time), × 0.25 to 4 |
| K3 | the fifth's string, 0 to 2× (default 1×, ~6 dB under the note) |
| K4 | the strings' ring, × 0.25 to 4 |

The sustain pedal holds the keys. Pitch bend is ±2 semitones.

**Against FluidR3's Soundtrack** (`tools/synthcompare.py profile`, with TimGM6mb and Jnsgm2
as the references):

- **What is alike:** the partials up to the fifth harmonic at velocity 100, within ~5 dB. The
  fifth sits ~6 dB under the note (FluidR3's is 10 dB under; TimGM6mb and Jnsgm2 put it 4 dB
  under). The mean spectrum is within ±5 dB up to 6 kHz. The release is 0.85 s against 1.2 s.
- **Where it differs:**
  - It speaks later: an onset delay of ~0.8 s against 0.1–0.24 s, because the strings bloom.
  - It is purer and smoother (Plomp–Levelt).
  - Its partials move together.
  - Its velocity range is narrower on 2 s notes (it has not bloomed fully).
  - Key-to-key levels scatter by ~3 dB (each note's beating).
  - It brightens with the touch, where the samples do not.

### FX 4 (atmosphere)

`-inst fx-atmosphere` (GM 100), A0 to C8 (`src/atmosphere.*`; research in
`research/fx_sounds.md`): a keyed psaltery with magnetic resonators. The classic patch goes back
to the classic digital synth's "Nylon Atmosphere": a plucked string with a pad behind it. FluidR3, TimGM6mb and
Jnsgm2 all layer a nylon guitar over synth strings. Here one physical system is both layers: a
plucked string that feedback keeps singing, as an EBow or McPherson's Magnetic Resonator Piano
does.

- **The pluck:** each key plucks a course of three steel strings, a few cents apart, with a soft
  leather plectrum about a quarter of the way along: a round, nylon-like pluck. The plectrum
  presses the string aside (3–8 ms, shorter when harder) and slips off it (0.1–0.4 ms; the
  quicker, the brighter). It meets the three strings a few milliseconds apart. Each string rings
  in up to 28 slightly stiff modes. Their losses grow as ω², so the upper partials die within a
  second (T60 ~9 s for the fundamental at middle C).
- **The magnets:** over each string a pickup senses its velocity. An amplifier, tuned to the note
  by a band-pass (Q 6), drives an electromagnet a little further along. The amplifier saturates
  (tanh), and the magnet's current lags it (its inductance). In phase with the velocity, the pull
  is a negative damping: the fundamental grows, or decays, until the saturated drive just pays
  for its losses (a limit cycle). The amplifier's limit, set by the touch, holds it ~7–9 dB
  under the pluck's peak. The saturated, square-ish current also feeds the third partial. The
  magnet pulls but never pushes: its force goes as the flux squared, which adds a little octave.
- **The pad:** the pluck's upper partials fade and the held fundamental stays. The magnet sits
  over the middle string; the side strings feel it weaker. So the course sustains on the middle
  string, and the others beat with it slowly: a chorus that breathes by 1–2 dB.
- **The octave (K2):** a second amplifier channel, tuned to the second partial, holds the octave
  too. It needs its own channel: through one saturating amplifier the fundamental starves it.
- **Release:** the magnets let go (20 ms), and a felt damper rests on the course (T60 ~2.4 s at
  middle C).
- **Voicing:** the top octave is lifted (its few, short modes). The bass's magnets are set a
  little weaker, since its plucked string rings long by itself.

Knobs (live's K1–K4, `-seq`'s `knob K X`; their starting places `PJ_ATMO_SUSTAIN`,
`PJ_ATMO_HARMONIC`, `PJ_ATMO_PLUCK`, `PJ_ATMO_CHORUS`). K1 and K2 also act on held notes.

| Knob | Sets |
|---|---|
| K1 | the sustain: the amplifiers' limit, 0 to 1.2× the pluck's fundamental (default 0.6×). At 0 it is a plain psaltery; turned up, the note swells after the pluck |
| K2 | the octave held, 0 to a quarter of the note (default an eighth) |
| K3 | the plectrum's hardness: its slip ×3 to ×⅓ (darker to brighter) |
| K4 | the chorus: the course's spread, 0 to 2× (default ±0.5–1.5 c) |

The sustain pedal holds the keys and their magnets. Pitch bend is ±2 semitones.

**Against FluidR3's Atmosphere** (`tools/synthcompare.py profile`, with TimGM6mb and Jnsgm2 as
the references):

- **What is alike:**
  - It speaks at once: an onset delay of 15 ms against 8–23 ms.
  - The level 2 s into a held note is −14 dB re the peak, against −17, −11 and −10 dB.
  - The release is 0.78 s against 0.63–1.04 s.
  - The velocity curve is within ~2 dB.
  - The overall brightness is within the references' range.
- **Where it differs:**
  - Its attack is sharper (17 dB/ms against 6.5–11). Its pluck is duller than its body by
    1.2 ERB, where FluidR3's nylon is brighter.
  - It is purer: the held note is a few locked partials, the samples' pads a detuned cluster.
    Its noisiness is −61 dB against −36 to −50, and its partials are more jagged.
  - It is wider in stereo (coherence 0.29 against 1). This comes mostly from the room.
  - Key-to-key levels scatter by ~3 dB (each course beats in its own way).
  - It brightens a little with the touch, where the samples do not.
  - It has no vibrato (4 c of wobble from the beating, against 14–30 c of LFO).
  - FluidR3's patch decays to silence (~7 dB/s); this one holds while the key is held, as
    TimGM6mb's and Jnsgm2's do. K1 at 0 gives FluidR3's decay.

### FX 5 (brightness)

`-inst fx-brightness` (GM 101), A0 to C8 (`src/brightness.*`; research in
`research/fx_sounds.md`): a keyboard of singing arcs. The classic patch (one maker's "Brightness",
"an early sampler type of sound") is a bright, held tone whose octave is as strong as the note and
whose partials fall steadily, speaking at once. FluidR3 layers a chorused "Bright" sample over
synth strings; TimGM6mb and Jnsgm2 a "Solo Vox" over synth strings. Here the tone comes from
William Duddell's singing arc (1900), which Duddell played from a keyboard.

- **The arc:** a carbon arc fed from a DC supply through a ballast resistor (nearly a constant
  current), with a tuned circuit (a coil and a capacitor in series: the tank) across it. The
  arc's voltage falls as its current rises (a negative resistance), so it feeds the tank, which
  oscillates. The arc is Mayr's model: its conductance follows, with a thermal lag, what its own
  power would hold; its loss is a column (the share set by its length) plus the electrode falls.
- **The sound:** the arc is its own loudspeaker. Its power swings with the current, the hot
  column swells and shrinks, and the pressure goes as the rate of change of the power. Power is
  current times voltage, so its swing carries the note and, nearly as strongly, the octave. The
  arc's lag and the ballast round the swing into a limit cycle whose partials fall steadily: at
  the default touch the octave ~−1 dB, the third and fourth −10 to −14 dB, the tenth ~−30 dB.
- **Even over the keyboard:** every arc is the same circuit scaled to its note (the tank, the
  arc's time constant and its power go with the period), so the spectrum over f0 is the same
  from A0 to C8 (centroid 1.88–1.90 × f0 at C3, C4, C6).
- **Tuning:** the arc's own lag is a reactance in the loop: it sings at ~0.62 of its tank's
  frequency, depending on its length. Each tank is tuned so that its arc sings on the note, from
  a table made at start by running the circuit. Measured: within ±1.2 c from A0 to C8.
- **Two arcs a key:** a large one on the note and a small one (0.35 of its sound) a few cents off
  (K2), panned apart. They beat by a dB or so over seconds: the chorus of the sets' L/R samples.
- **The touch:** each arc burns silently while its key is up (a steady arc makes no sound). The
  key hands the arc's voltage to the tank through a slide-wire (~1 ms), so the tank rings at
  once, and a rheostat brings the current up (3–7 ms). Velocity is the current (the loudness)
  and the arc's length: a longer arc has a steeper characteristic and a fiercer, brighter limit
  cycle. Soft notes near the arc's threshold take ~20 ms to bloom in the treble.
- **Release:** the rheostat runs the current down (to −60 dB in 2 s by default), the arc keeping
  its shape, so the pitch and timbre hold as it fades.
- **The plasma flickers** (K3): the column's loss swings by a few per cent, low-passed at
  ~3 kHz: a faint hiss and roughness.
- **Integration:** at 4× the sample rate (the tank by the trapezoid, the arc's conductance
  relaxed exactly over a step), then the guitar amp's elliptic low-pass back down. What lies off
  the harmonics is 66–93 dB under the whole from C6 to C8: no aliasing.

Knobs (live's K1–K4, `-seq`'s `knob K X`; their starting places `PJ_ARC_LENGTH`,
`PJ_ARC_CHORUS`, `PJ_ARC_HISS`, `PJ_ARC_RELEASE`). K1 and K2 act on new notes.

| Knob | Sets |
|---|---|
| K1 | the arc's length (the brightness): the column's share ±0.15. At C4, velocity 100: the centroid 1.58 × f0 at 0, 1.88 at the default, 2.42 at 1 |
| K2 | the chorus: the small arc 0 to 12 c off the note (default ~4–6 c) |
| K3 | the flicker: 0 to 4 % RMS of the column's loss (default 1 %) |
| K4 | the release: 0.5 to 8 s to −60 dB (default 2 s) |

The sustain pedal holds the keys. Pitch bend is ±2 semitones. Eight notes cost ~1.3 µs a sample
(6 % of a core).

**Against FluidR3's Brightness** (`tools/synthcompare.py profile`, with TimGM6mb and Jnsgm2 as
the references):

- **What is alike:**
  - The brightness: the centroid at velocity 96 is 10 ERB (FluidR3 10, TimGM6mb 10, Jnsgm2
    11); the mean spectrum is within 2 dB of FluidR3's up to 6 kHz.
  - The partials: the fundamental's share 0.48 (FluidR3 0.52); odd against even −5.8 dB
    (−7 to −12).
  - It holds as FluidR3's does (−5.7 dB re the peak after 2 s, against −8.4; TimGM6mb and
    Jnsgm2 decay to −28).
  - The velocity curve (within 0.5 dB), the loudness range (16 dB against 16–17), the release
    (0.88 s for 30 dB, against 0.79–1.11 s) and the noisiness (−40 dB, as FluidR3).
- **Where it differs:**
  - It is smoother (Plomp-Levelt −4.3 against −1.8 to −2.8): its partials are exact
    harmonics, where the samples are detuned clusters with a 25–54 c LFO wobble (here 5 c).
  - Its onset is sharper (11 dB/ms against 5–8) and a little later (18 ms against 4–8, with
    the room): the tank is struck at once, and soft treble notes bloom.
  - It brightens a little with the touch (0.7 ERB from velocity 40 to 127; the samples do not).
  - Keys scatter by ~1.7 dB in level and ~1.2 ERB in brightness: the two arcs beat, each key in
    its own phase.
  - Above 6 kHz it is 4 dB darker than FluidR3.

### FX 6 (goblins)

`-inst fx-goblins` (GM 102), A0 to C8 (`src/goblins.*`; research in `research/fx_sounds.md`): a
pyrophone, a keyboard of singing flames. The classic patch ("Goblin" in GS and the three
SoundFonts, "Goblins" in XG) is a dark synth voice that swells in over most of a second and then
opens slowly: a low-pass driven by a modulation envelope with an ~9 s attack (from ~200 Hz in
FluidR3 and ~100–200 Hz in TimGM6mb and Jnsgm2, resonant there), with a 5–9 Hz warble in the upper
partials (TimGM6mb's and Jnsgm2's sitar layer has a six-semitone vibrato at 8.5 Hz, FluidR3's vox
layer a ±1-semitone growl at 33 Hz) and some wind. Here the tone comes from Frédéric Kastner's
pyrophone (1873): a glass pipe a key with a gas flame inside, which the player's keys controlled.

- **The pipe sings thermoacoustically:** each pipe is open at both ends, with its flame a little
  under a quarter of the way up. The flame's heat release follows the air's motion past it with a
  lag. When the lag is near a quarter period, the heat swells as the pressure does (Rayleigh's
  criterion), and the pipe sings.
- **The model:** the pipe's modes (its harmonics, damped by the walls and the radiation) are
  driven by the rate of the flame's heat release at its place. The flame sees the air's velocity
  there, a lag ago. The heat release follows Heckl's law for the Rijke tube, √|u0/3 + u|: it
  saturates where the flow past the flame reverses, so the oscillation settles into a limit cycle.
  The flame's response is a low-pass whose corner is set by the flame's length over the flow.
- **It swells in:** the gas lighting (a soft thump over 4 ms) and the flame's roar set the pipe
  ringing, and the oscillation grows out of them. At C4 it is within 12 dB of the held level by
  ~0.8 s, the bass by ~1.5 s.
- **It opens as the pipe warms** (K1, ~6 s by default), which drives three changes at once:
  - the draft grows, so the flame's lag shrinks to the quarter period (from 1.25 × it): the pitch
    rises a few cents into tune, most in the bass (A0 −4 c to +2 c);
  - the flame shortens in the faster flow, so its response opens from the note to 2.5–7 × it (by
    the flame's size), and the upper partials brighten: at C4 the centroid is 1.16 × f0 over
    0.5–1.5 s and 1.70 × f0 over 6–10 s, with the fifth partial up ~17 dB;
  - the walls stop quenching the flame's edges, so the gain grows and the limit cycle saturates
    further; the flow grows too, so the level swells ~6 dB from 1 s to 8 s.
- **It bubbles:** a buoyant flame puffs at a few Hz. Here that is a weakly self-excited oscillator
  kicked by the turbulence, 5–9 Hz over the keyboard (K2 its depth). It swings the heat and the
  flame's length, and with it the lag. The upper partials, whose phase through the lag moves
  most, warble the most: at C4 93–98 % of the level's modulation lies in 3–15 Hz, peaking at
  ~6.7 Hz.
- **The touch:** velocity is the gas valve, which sets the flame's size: its gain, its flow, its
  response's corner and its roar. A C-major chord goes from −28 dB at velocity 20 to −14 dB at
  127. Once warm, soft notes are darker: at 6–10 s the centroid is 1.44 × f0 at velocity 20,
  against 1.70 at 96.
- **Release:** the key closes the valve (K4), and the pipe falls silent once the flame's gain
  drops below its losses: 30 dB down in ~0.9 s at the default.
- **A pipe stays warm:** its warmth outlasts its note and cools at the warming's own pace (K1); a
  key struck again on it starts from what is left, no hotter than its new flame keeps it
  (`PJ_PYRO_KEEPWARM`, 0: every note from cold, as before 2026-12-03). C3 struck again 0.6 s after
  a 4 s note speaks at once (−28 dB in its first quarter second, against −39 from cold).
- **The lighting:** the gas lighting's thump (31 dB under the held note) seeds the growth, three times
  its first size since 2026-12-04 (`PJ_PYRO_THUMP`, 1: as before), so that the flame's roar no longer
  decides where it starts: a note reaches 12 dB under its held level the same each time (C3 at 96 in
  0.8 s, ±1 dB, where it ranged 0.9–1.4 s), the bass in 0.9 s (was 1.3).
- **Tuning:** the lag pulls a pipe flat by cot(phase)/2Q. Each pipe is cut to sing in tune at
  40 % of its warmth. Warm, the pipes are within ±2.5 c from A0 to C8.

Knobs (live's K1–K4, `-seq`'s `knob K X`; their starting places `PJ_PYRO_WARMTH`,
`PJ_PYRO_PUFF`, `PJ_PYRO_ROAR`, `PJ_PYRO_VALVE`):

| Knob | Sets |
|---|---|
| K1 | the pipe's warming, 2 to 16 s (the swell's length; ~6 s by default). At C4, 2–4 s: the centroid 1.71 × f0 at 0, 1.20 at 1 |
| K2 | the flame's puffing (the bubbling's depth): 0 to 0.6 of the heat's swing (0.3 by default) |
| K3 | the flame's roar (combustion noise low-passed at ~700 Hz, through the pipe) |
| K4 | the valve's closing at the release, 0.1 to 3 s (~0.55 s by default) |

The sustain pedal holds the keys. Pitch bend is ±2 semitones. Eight notes cost ~0.8 µs a sample
(4 % of a core).

**Against FluidR3's Goblin** (`tools/synthcompare.py profile`, with TimGM6mb and Jnsgm2 as the
references; 2 s notes). TiMidity++ does not render the patches' slow filter envelope, so the
references here are the unswept samples.

- **What is alike:**
  - The velocity curve (within 1 dB) and the loudness range (16–17 dB, as all three).
  - The attack: −20 to −1 dB in ~0.5 s against 0.73–0.79 s.
  - The release: 0.91–0.93 s for 30 dB, against 0.61–0.88 s.
  - The pitch wobble: 14–16 c peak to peak, against 21–40 c.
  - The fundamental's share: 0.87–0.94, as TimGM6mb's and Jnsgm2's 0.93–0.94; FluidR3's is 0.37.
- **Where it differs:**
  - It speaks later: the onset delay is ~0.9 s against 0.54–0.61 s, as the oscillation grows.
  - Its attack is duller than the held note (−1.7 to −4.5 ERB, against −0.1 to +1.1): it opens
    over seconds.
  - It swells where the samples sag: −2 to −2.5 dB re the peak after 2 s, against −7.5 to −9.2.
  - It is brighter at 2.5–6 kHz (+9–10 dB re FluidR3, level removed): the pipe's upper partials.
    The centroid is 11–13 ERB against 7.4–9.4.
  - Odd and even partials are about even (−1 dB), where the vox samples favour the even ones
    (−17 to −23 dB).
  - It is noisier and rougher: spectral flatness −25 dB against −34 to −49, Plomp-Levelt −1.2 to
    −1.8 against −2.7 to −3.9. This comes from the bubbling's sidebands and the roar.
  - Keys scatter by ~3.8 dB in level and ~1.8–2.5 ERB in brightness. Each flame puffs in its own
    phase, and the bass is still swelling at 2 s.
  - In the first 2 s soft notes come out brighter than loud ones (−1.3 ERB from velocity 40 to
    127, against none in the samples): the lighting and the roar weigh more while a soft pipe is
    still growing.

### FX 7 (echoes)

`-inst fx-echoes` (GM 103), A0 to C8 (`src/echoes.*`; research in `research/fx_sounds.md`): a
dulcitone (a keyboard of tuning forks) played into a tape echo. The classic patch (one maker's "Echo
Drops", one maker's "Echoes") turns out not to echo at all: in the three SoundFonts it is a choir
"aah" and a near-sine synth voice held as a pad, whose looped samples swell and dip every
0.5–1.2 s (the loop's period, which moves with the key), with a 5 s release and a stereo pair in
FluidR3. One maker's is described as sweeping chorus-like tones that burst into "drops" at the key-up.
Here the echoes are real, made by the machine that made echoes in the 1970s (the tape echo,
the tape echo).

- **The forks:** each key strikes a tuning fork with a felt hammer; the fork's stem stands on a
  resonance box tuned to it, and a microphone picks it up. Three bending modes (1, 6.267, 17.55 ×
  the note), the felt stiffening as it is squeezed (Hertz, δ^2.5): a harder blow is a shorter
  contact, which brings out the fork's metallic "clang" (−44, −19, −17 dB re the note at C4 at
  velocities 40, 100, 127) and its octave (a loud fork's stem). The note rings for ~20 s at C4
  (T60) and the damper stops it in ~0.2 s at the key-up.
- **The tape:** one machine for all the keys. A tape loop runs past a record head and two
  playback heads 6 and 12 cm downstream; the second head is fed back to the record head. A short
  note comes back every 0.335 s at the default speed (head 1 to the left, head 2 to the right,
  so the repeats alternate sides), each pair of repeats ~8 dB under the one before (6 within
  30 dB at C5).
  - **Each pass is darker:** the playback head reads the tape through its spacing, a Poisson
    kernel along the tape (Wallace's exp(−2π d f / v)), and the whole magnetised coating, its
    deeper part from further away (the thickness loss of a 10 µm coating, `PJ_ECHO_COAT` in µm; 0:
    none, as before 2026-12-03): the octave of C5 loses 1.8 dB a pass (0.9 without the coating) and
    the clang 11 dB (6.7). A slower or a worn tape is darker still.
  - **The tape saturates** softly (the AC bias's anhysteretic curve, a Langevin function): loud
    chords and piled-up repeats compress, and past unity loop gain (K2 near its top) the machine
    runs away into its own oscillation, held by the saturation.
  - **Wow and flutter:** the capstan, the pinch roller, the loop's splice and scrape flutter
    wobble the speed, so the repeats come back a few cents off and a held note beating against
    its own echo sweeps slowly, like a chorus. The motor has inertia: turning the rate glides
    the echoes already on the tape.
- **The touch:** velocity is the hammer's speed. A C-major triad goes from −43 dB at velocity 20
  to −21 dB at 127, brighter as it gets louder.
- **Tuning:** the forks are exact (within ±1.5 c from A0 to C8); the repeats wander by a few
  cents with the wow.

Knobs (live's K1–K4, `-seq`'s `knob K X`; their starting places `PJ_ECHO_RATE`,
`PJ_ECHO_INTENSITY`, `PJ_ECHO_VOLUME`, `PJ_ECHO_WEAR`):

| Knob | Sets |
|---|---|
| K1 | the tape's speed, 8 to 40 cm/s: the echo interval 0.75 to 0.15 s (0.335 s by default) |
| K2 | the intensity (the feedback, 1.2 × K2^1.5): at 0 only the two heads' repeats; 0.8 gives ~19 repeats within 30 dB; near 1 it runs away |
| K3 | the echo's volume (0 to 1.2 × the heads; 0.6 by default) |
| K4 | the tape's wear: the head spacing (3 to 11 µm) and the wow and flutter (0.2 to 3.4 × their default depth) |

The sustain pedal holds the dampers off. Pitch bend is ±2 semitones (the forks; what is on the
tape keeps its pitch). Eight notes cost ~0.35 µs a sample (1.7 % of a core).

**Against FluidR3's Echo Drops** (`tools/synthcompare.py profile`, with TimGM6mb and Jnsgm2 as
the references; 2 s notes, so the profile sees little of the echoes).

- **What is alike:** the velocity curve (within 1 dB) and the loudness range (15–16 dB against
  17), the brightness over the keyboard and at velocity 96, the pitch, the level after 2 s held
  (−9 to −10 dB re the peak against −6 to −10).
- **Where it differs:**
  - It is a near-sine where they are voices: the fundamental's share 0.99 against 0.76–0.94, no
    breath (spectral flatness −81 dB against −29 to −38), smoother (Plomp-Levelt −6.6 to −9
    against −2 to −3.6), dark above 2.5 kHz (−11 to −16 dB re FluidR3).
  - It decays (3 dB/s, a struck fork) where the samples hold (~0.4 dB/s).
  - It speaks at once (−20 to −1 dB in 80–130 ms against 0.2–0.5 s).
  - Its release is a train of repeats, 30 dB down after ~1.2–1.4 s, against FluidR3's 5 s fade.
  - In the hall a near-sine and its repeats cancel or add key by key: key-to-key level scatter
    3.9 dB (0.5 dry).
  - Its pitch wobble is smaller: 4–6 c (the wow) against 16–31 c.

### FX 8 (sci-fi)

`-inst fx-sci-fi` (GM 104), A0 to C8 (`src/scifi.*`): two voices on every key.

- **The discharge:** a sine falling onto the note from up to three octaves above (0.7 to 3 by
  the touch; 12 to 120 ms, slower in the bass), pushed into a sine wavefolder, sin(z sin φ + bias)
  (the bias, each note's own, gives even harmonics). The drive z decays, so the folded harmonics
  collapse inward onto the note until a plain sine dies away: an energy weapon's shot, a shield's
  impact. The folder's spectrum is FM's (J_m(z) at m × the sine), so it is band-limited by holding
  z under what the instantaneous frequency leaves below 20 kHz: no oversampling, no aliasing.
- **The ping:** a resonant state-variable band-pass at the note, at the edge of self-oscillation
  (it rings for seconds while held, 0.35 s at most once released), struck by a 1 ms Hann impulse
  (shorter above 450 Hz; scaled by its spectrum at the note, so every key rings alike). Its
  cutoff is swung at audio rate by a sine at a ratio of the note. A low ratio is a sonar's pure
  ping, a ratio of 1 a pitched telemetry beep, a little off an integer crystalline. The ratio
  drifts 6 % per three octaves away from middle C: the middle beeps, the ends glitter.

Velocity sets the fold's drive (1 up to K1's maximum), the drop, the ping's strength and its FM
index. The bass is mostly discharge, the treble mostly ping. Knobs (live's K1–K4, `-seq`'s
`knob K X`; their starting places `PJ_SCIFI_FOLD`, `PJ_SCIFI_RATIO`, `PJ_SCIFI_BALANCE`,
`PJ_SCIFI_RING`; `PJ_SCIFI_PING=0`: the strike as before 2026-12-20):

| Knob | Sets |
|---|---|
| K1 | the fold: the hardest key's drive, 1.5 to 30 (default 6.7) |
| K2 | the modulator's ratio, 0.05 to 4 (exponential; 0.68 is 1, the default) |
| K3 | the balance, discharge to ping (default: by the key) |
| K4 | the ping's ring when held, T60 0.25 to 64 s at middle C (default 2.3 s) |

The sustain pedal holds; pitch bend ±2 semitones.

### Synth leads (analog circuits)

`-inst lead-saw` is GM's sawtooth lead (82), built from a circuit rather than a stored waveform
(`research/synth_leads.md`; the reference simulations in `tools/circuit.py` need ngspice).

A synth part is silent until its first key (`-play`, `-seq`): its oscillators run from power-on
and leak through the closed amplifier with the mains hum, 83 to 101 dB down, heard from that key
on (`PJ_SYNTH_PREKEY=1`: from the start, as before).

The voices are unequal, as a polysynth's hand-trimmed ones are: each its own filter trim (1 semitone rms), envelope reach and times (within 12 %) and
resonance (`PJ_VOICE_SPREAD`, 1; 0: alike; the leads 0.4 of it, the basses and drums none), and each core drifts by itself, pink, about 1 cent rms
(`PJ_LEAD_DRIFT`, 1; not the basses), so the beating of two cores never repeats. A one-line lead, synth brass or synth voice sounds from one place
(`PJ_SYNTH_SEAT`, 1; 0: each voice its own seat). A released note keeps its bend when the file recentres the wheel (`PJ_TAIL_BEND`), and a
portamento begun mid-glide goes on from the pitch sounding (`PJ_PORTA_HOLD`). The synth strings add on one bus, at a fixed trim (`PJ_STRINGS_SUM`,
-4.8 dB; 0: evened by 1/sqrt(n)). From a file: CC 75 the filter envelope's decay (x 1/4 .. 4), CC 91 the part's room about General MIDI's 40, half its dB
(`PJ_CC91`, 1). `PJ_LADDER_TAP` (1; 0: the fourth): synth brass 1, the polysynth and, half, synth strings 2 from the ladder's second pole, 12 dB an octave.

How far a hard key opens the filter is each patch's own (`PJ_SYNTH_VELCUT`, 1; 0: 22 semitones for all): the brasses 20 and 16, fifths 14, charang 10, the
polysynth 8, the others 22; the loudness follows one curve on all of these but the saw, the square and the basses, whose span is narrower on purpose.

`-inst lead-sync` (`-reinstrument lead-saw=lead-sync`, or a track named "Sync Lead", "Hard Sync" and the like): the swept hard sync: the second core
restarted by the first at each period, its pitch thrown up to two octaves by the key (a soft key 0.3 of it) and falling back, and moved by the
file's volume line; the note itself stands. `PJ_CHORUS_STEREO` (2: two lines swept against each other by one triangle,
one to each side, heard in mono too; 1: as before 2026-12-31; 0: summed in the middle): the pads' and voices' chorus. With 2: `PJ_CHORUS_HZ` (0: the patch's 0.5 or 0.85), `PJ_CHORUS_WET` (0.6),
`PJ_CHORUS_MONO` (0.5: the wet's share in the middle). `PJ_CC93` (1; 0: not read): the file's chorus send (CC 93, its median over the channel's notes)
on the synth circuits but the basses and drums: the same two lines past the amplifier, the level kept.

`-inst fm-bass` (`-reinstrument synth-bass-2=fm-bass`): the FM synth's factory bass on the FM piano's engine, algorithm 16 (`src/fmsynth.cc`,
`research/bass_section.md` 8): velocity is its brightness, hardly its level; every stroke alike. No program plays it by itself yet.

The same core, with a sound circuit of its own between the core and the filter, makes the other
synths. The plain circuits (the leads but the voice, the fifths and the clocked ones; the strings,
the brass, the pads but the choir) play C1..C8 (24..108):

| Family | Instruments |
|---|---|
| Leads (GM 81–88) | `lead-square`, `lead-saw`, `lead-calliope`, `lead-chiff`, `lead-charang`, `voice-lead` (GM 86, the lead singer below; `lead-voice` by `-inst` only), `lead-fifths`, `lead-bass+lead` |
| Synth bass | `synth-bass-1`, `synth-bass-2`; `synth-bass-1-clean`, `synth-bass-2-clean` |
| Synth strings | `synth-strings-1`, `synth-strings-2` (the string machine's three-line ensemble, `PJ_STRINGS_ENSEMBLE` 0..1, 1; 0: the two-tap chorus as before) |
| Synth voice | `synth-voice` |
| Synth brass | `synth-brass-1`, `synth-brass-2` |
| Percussion | `synth-drum`; `melodic-tom-circuit` (GM 118 until 2026-12-04; now roto-toms, see the toms) |
| Pads (GM 89–96) | `pad-new-age`, `pad-warm`, `pad-polysynth`, `choir-pad` (its fallback `pad-choir`), `pad-bowed`, `pad-metallic`, `pad-halo`, `pad-sweep` |
| Effects | `fx-crystal` (GM 99) |

Each pad keeps the core, its vibrato and the ladder, and adds a part of its own:

| Pad | Its circuit |
|---|---|
| `pad-new-age` | a bell on each attack: the core's sine ring-modulated by a second core 2.76× above, dying in ~1.6 s; struck past the amplifier at the key's level (`PJ_BELL_LV` 0.67; `PJ_BELL_POST=0`: before it, swelling in with the attack) |
| `pad-warm` | two cores 8 c apart into a saturating output transformer: low notes compress and thicken |
| `pad-polysynth` | a swept pulse and the octave below through an RC high-pass before the ladder, and the chorus |
| `pad-choir` | not a circuit: three singers per key, each a vocal tract as in puhuja (a transmission line in puhuja's vowel shapes) on a glottis at the note's pitch. They sing aah, eeh, iih, ooh or uuh: K2 moves the vowel from uuh (left) through ooh, aah (middle) and eeh to iih (right), K3 is their breath |
| `pad-bowed` | a slip noise once a period (the bow letting go) and the formant bank at a wooden body's resonances; `PJ_BOWED_STRING=1` (a trial, off): a bowed string in their place, a waveguide with the bow's friction at 0.127 of its length, the weight from the velocity (`PJ_BOWED_PRESS`), the bow turning every 5–9 s |
| `pad-metallic` | four metal pipes hanging from their tops, joined there, tuned to 1×, 1.2× and 2.5× the note, and the highest one to the key's own ratio between 1 and 3 (mostly a prime over 16, sometimes over 12 or 10: 17/16, 19/16, 29/16, 37/16, 17/12 …). The upper three are quieter: −9, −12 and −12 dB under the note’s pipe. Each rings in its own bending modes (1, 2.76, 5.40×). On each attack two pipes, chosen at random, are struck by soft felt hammers at random places along them and ring free; the other two are bowed (stick-slip; they swell in over about a second), and each bow changes direction every 5–9 s. The pipes give sound to the room and take some back (no more than ~90 % of what they gave), so the room, other instruments and other pipes set them ringing. Two microphones at different heights give left and right; the ramp through the ladder is a quiet layer under them |
| `pad-halo` | soft source and pitched breath through a cascade of five formant resonators, each feeding the next and wandering slowly. Each key has its own formants, and over the keys each spreads evenly across its range in human speech (F1 250–850, F2 800–2300, F3 2000–3200, F4 3000–4200, F5 3800–5000 Hz; a hard key a little higher); their widths (Q) are each key's own, vary a little on every key press, and narrow with velocity (a hard key rings sharper); what each adds is heard from its own place, different on each key (F1 near the middle, the others anywhere left to right). A slow compressor on each resonator (it integrates over 1.5 s), governed by the main oscillator's level, lifts what it adds gently towards that level (1.5:1, within ±6 dB). Each compressor also hears the whole sound, late (each its own delay, 0.2–0.6 s), and turns down when the whole was louder than the source: a slow loop that never quite settles, so the formants take turns (each swinging 2–3 dB, the whole breathing about every 3 s). The room's sound reaches back into all of them, about 25 dB under the sound; it cannot ring by itself, since without the source the compressor turns the resonators down. Then the chorus and a regenerating bucket-brigade echo after the amplifier. Live, its vibrato starts low (K6 at 17/127; the others start at ~42/127) |
| `fx-crystal` | not a circuit: a glass plate of 16 × 16 points whose edges are joined into a torus, its mass varying along x. Two felt hammers strike it on each attack, each near its player's spot (where the note's mode is strong and leads the others, chosen once for the voice; `PJ_GLASS_HAMSPOT` 0: anywhere at random), and a bow keeps it singing (it swells in like a pad and changes direction every 5–9 s). Its 64 lowest modes come from `tools/glass.py`; they are inharmonic (1, 1.022, 1.164, 2.00, 2.34, 3.74 …), the first is on the note. Held keys ring, released ones are damped over ~1.5 s. It gives sound to the room and takes some back (at most ~90 % of what it gave), from the room, other instruments and other crystals. Left is the difference of two random pixels, right of two others (per voice; the note in the middle, the other modes apart), drawn where the 1.022 pair cancels (`PJ_GLASS_PICKPAIR`); the pair rings 0.35 of its time, so the bow holds the note, not the pair 37 c over it (`PJ_GLASS_PAIRT60`) |
| `pad-sweep` | two detuned ramps, a filter opening over seconds, and a six-stage JFET phaser swept at 0.12 Hz |

Lead-saw's circuit:

- **The core:** an expo transistor charges a capacitor through an op-amp integrator; a
  comparator with hysteresis resets it through a MOSFET. In real time it is exact between resets,
  each reset found between samples, with its dead time, and band-limited over four samples (the
  integrated cubic B-spline; `PJ_LEAD_BLEP` 2: the old two-sample polyBLEP, 4: always four).
- **Oversampled:** the core, the sound circuit and the ladder run at 4× (`PJ_LEAD_OS`, 1..16; 1:
  as before, the ladder's two steps a sample), the overdrive at 1.5× that and the wavefolder at 2×
  on patches that play above G4 (`PJ_LEAD_OSDRIVE`, `PJ_LEAD_OSFOLD`), brought back by a Kaiser
  low-pass (flat to 20 kHz, 80 dB down from 28 kHz, `src/decimator.h`). The amplifier's curve runs
  at 2× (`PJ_LEAD_OTAOS=0`: at the rate). The fusion, the singers and the glass stay at 1×.
- **Its parasitics:** emitter resistance (the top a little flat) and leakage (the bottom a little
  sharp, more so when warm).
- **Each voice its own:** parts and temperature, which drifts slowly. It tunes itself at power-on,
  per octave, as polyphonic analog synths do. The ensemble's pajupilli intonation trims each voice's
  control voltage.
- **Then:** a 4-pole transistor ladder (Huovilainen's nonlinear model), an OTA amplifier and RC
  envelopes. The ladder's late feedback is made up in closed form, so its resonance sings at the
  cutoff at every height (`PJ_LADDER_COMP=0`: as before, +68 c at 10 kHz). Tests:
  `PJ_LADDER_FC` (Hz) and `PJ_LADDER_R` hold the cutoff and resonance, `PJ_LADDER_IN` scales the
  ladder's input.
- **The voices of a synthesizer (one patch) share a board.** Each one's output runs past the others' timing nodes, the
  sounding voices pull the supply rail and lift the shared ground, and playing warms the board.
  Each voice has its own 1/f noise, ladder offsets (even harmonics), amplifier thump and bleed,
  and mains hum. `PJ_ANALOG` scales all of this (0: ideal, 1: as sized, more: exaggerated).
- **Controls:**
  - the knobs: dynamics (level and cutoff), brightness (cutoff), air (resonance), vibrato,
    hardness (attack) and release;
  - the joystick: ±2 semitones;
  - overlapping keys slur, a softer overlapped key glides, and a harder one retriggers the
    envelopes.

## MIDI files

    ./pajupilli -play song.mid               # play it (rendered on a thread, heard a second behind)
    ./pajupilli -play song.mid -o song.wav   # or write it
    ./pajupilli -play song.mid -room church  # in another room
    ./pajupilli -reinstrument grand-piano=organ -play song.mid   # the piano's part on the church organ
    ./pajupilli -reinstrument piano=tonewheel,*=organ -play song.mid
    ./pajupilli -pianist -play song.mid      # the piano's sustain pedal planned anew

**Controllers without steps** (`src/controlline.h`; the owner, 2026-12-25: no steps of volume, pitch or tone colour in any
synth). A file draws a swell, a bend or a filter sweep as points 10-100 ms apart. `-play` knows the whole file, so each
controller is a line from point to point, at each on its time, its corners rounded: the volume (CC 7), the expression (CC 11:
the fader, an organ's swell, the reed organ's feet, a brass section's breath, a wind's or a bow's ride), the bend and mod
wheels, key pressure, the breath controller (CC 2), a synthesizer's cutoff and resonance (CC 74, 71). A large change that no
note is held through is taken at once, there with the next attack. Key pressure is added to a volume line's breath, where the
line gives it. `PJ_CONTROL_LINES=0`: each point held until the next, as before; `PJ_FADER_TAU` (0.012 s) and `PJ_WHEEL_TAU`
(0.005 s) the rounding. Played live, nothing ahead is known: a control moves on to each new value over the time the last one
took to come, 4-8 ms late in a slow move, a lone large change within about 15 ms. An
instrument's own knobs (K1-K8) glide the same way; a switch, such as the tonewheel organ's Rotary, still switches at once.
Tests: `control_steps`, `singer_steps`, `whole_sides`.

**No clicks where something is switched in or let go** (the owner, 2026-12-26). A hand, a felt or a thumb that damps a ringing
piece comes in smoothly: a hand drum's resting fingers over `PJ_HD_LANDMS` (3 ms), the hand on the gran cassa over
`PJ_CASSA_LANDMS` (10 ms). What must happen at once with a new stroke (a hand lifted off a drum, a hammer taking part of
the old ring, a tine given to another key) leaves the old wave going on from where it was, the difference gone in 2 ms
(`src/wavejoin.h`; `PJ_KICK_JOINMS` for the bass drums), and the stroke untouched. Test: `no_clicks`.

- **`-pianist`** (`src/pianoplan.h`, `research/pedaling.md`): each channel played by a piano with
  dampers (grand, bright, upright, honky-tonk, electric grand) is pedalled by a plan made from its notes, the
  file's own CC 64 there set aside. Legato pedalling: up at the new harmony's onset, down
  40 ms + a quarter of the time to the next onset after it (MAESTRO's pianists), changed at the
  bass's and the harmony's changes and at revoiced chords, not at a melody's notes; up through a
  low stepwise run; sparing in counterpoint (Bach: the pedal down 0–4 % of the time); lifted at
  rests and at the end; dry over a walking bass, the pianist's own or the band's bassist's (`PJ_PIANIST_BAND` 0: only
  their own). It prints the texture it found, the changes and the time pressed
  (`PJ_PIANIST_LOG=1`: every decision). On ten performed files it finds 72 % of the pianists'
  own changes within 150 ms (Don't Explain: 80 %), 63 % of its changes theirs.
  The electric grand's short, lossy wound bass strings clear as quickly as its middle, so the pedal
  over a bass under C3 is up for 60 ms at least where the grand's is up 120 (`PJ_PIANIST_EGRAND=0`
  leaves it out, played dry as before).

`-transpose N` with `-play` moves every note but the drums N semitones (12: an octave up, -12 down)
as the file is read, so the organ's and the the tonewheel organ's plans are made for the transposed piece.

`-reinstrument FROM=TO[,FROM=TO]` plays a channel on another instrument: FROM is the instrument its
program picks (`grand-piano`, `electric-grand`), its family (`piano`) or `*` (every channel but the
drums); the first rule that matches wins; `organ` is the church organ by its plan (pedal, manuals,
registration, articulation). A channel remapped onto any tonewheel organ (`tonewheel`, `drawbar-organ`, ...) joins the
file's tonewheel organ, one instrument and one plan.
On a guitar, keys under E2 are pinched as octave and twelfth, keys over the top fret played as harmonics up to C8
(`PJ_BEYOND` 0: folded by octaves; `PJ_HARM_FLESH` 0: the finger and the pluck as points); the part is laid out on the six strings beforehand, what does not fit left out, inner notes
first (`PJ_FIT` 0: not); a glissando down the white keys is one finger gliding down the frets (`PJ_FIT_GLISS` 0: not). Bars and tines (vibraphone, marimba, xylophone, celesta, glockenspiel, music box, kalimba,
steel drums, dulcimer) strike the first octave under their compass as octave and twelfth (the twelfth 60 % of it).

**Notes outside a compass, the rule.** A note an instrument cannot play as written is played as its player would:
moved by octaves into the compass where a player would take it there (the guitars and basses, the winds under their
lowest note, the string sections, `PJ_STRINGS_FOLD`, the church organ's manuals, `PJ_ORGAN_FOLD`, the choirs, the lead
singer into its voice), struck as octave and twelfth where an instrument can (above), a whole part moved where its line
should keep its shape (a low pedal track, a glockenspiel, xylophone or music box part; a flute's or reed's part written
for another octave, a tenth of its notes or more outside, moved by whole octaves -1 .. +2 where that breaks the fewest of
its steps: `PJ_WIND_PARTSHIFT` piccolo, flute, shakuhachi, ocarina, `PJ_REED_PARTSHIFT` oboe, English horn, shehnai,
clarinet, saxophones, bassoon; 0: key by key), and left out only where nothing can sound
it (a pipe that is not there, a wind's top note not built). Whatever is done, `-play` says it once a part at the end
(`src/compass.h`): "(organ-plan 1: of 250 notes: 89 under its compass, C2, not played)"; nothing when every note was
played as written.

**The winds tune by ear to the band** (`src/windear.cc`, `src/band.h`; `research/fretless_bass.md`
7.6): every brass part (trumpet, muted trumpet, trombone, horn, tuba, the brass section) and every
blown reed (the saxes, oboe, English horn, bassoon, clarinet; duduk, shawm, shehnai; not the free
reeds, which are fixed, nor synth brass) tunes each held note to what the other channels sound, by
the fretless bass's spectral rule: its own partials (brass 1/√k to 2 kHz, the reeds 1/k, the
clarinet's even partials weak below 1.5 kHz) against each other note's template, within ±15 c
(`PJ_WIND_EAR_LIM`). Over a piano's or the strings' C3 G3, an E4 leans to the just third (-13.3 c):
the alto sax, oboe, clarinet and bassoon measured -12.7 to -13.6 c, the horn -13.2, the tuba -12.7;
the trumpet and trombone move by -12 c, to -7.5 (their own +5 c on these notes stays, as without the
band); a G4 over C3 E3 +1.7 c (the reeds); a C4 over C3 E3 G3 stays (±0.5 c). A chord changing
under a held note is followed by the lips in 0.1 s or more (at most 0.2 c/ms; changes under 3 c let
be); with nothing to hear, back to equal temperament in ~3 s. In a part playing chords the
section's own just intervals are solved together with the band's pull (each voice's pull is its
anchor in the pajupilli intonation); the brass section leans to equal temperament (half of it).
Each wind's tuning goes back into the registry, so the others hear it as played; a note of a part
tuning by ear is heard only by the notes after it (struck together: the lower by the higher), so two
winds never chase each other, and where the winds sound alone their mean heals to equal temperament
(1 s, `PJ_WIND_EAR_HEAL`): four winds through the comma pump (C Am Dm G C, common tones held) keep
the C chord within 3 c of equal temperament round after round. `PJ_WIND_EAR=0`: as before;
`PJ_WIND_EAR_LOG=1`: each note's pull, 2: every change of its tuning. `PJ_PIZZ_EAR=1`: the pizzicato
section tunes by ear too (0: it does not).

The drum kit, live (`src/drumkit.h`): the same drum keys from the keyboard.

    ./pajupilli -live -inst drums                    # the kit on the keys and the pads
    ./pajupilli -live -inst grand-piano -pads drums  # the piano on the keys, the kit on the pads

The controller's pads send General MIDI's drum keys on channel 10 as they come (bank A 36..43: bass
drum, side stick, snare, clap, snare 2, low tom, closed hi-hat, tom; bank B 44..51: pedal
hi-hat, tom, open hi-hat, tom, tom, crash, tom, ride); with `-pads drums` they play the kit
instead of the breath and the flutter. With `-inst drums` the keys are drum keys too, the
controller's lowest C (48) the bass drum (36; `-transpose N` moves them, the octave buttons reach the
rest). Velocity is the stroke. At the start it lists which key plays what, and which are
silent (a key with no drum built). Every one of the sixteen pads plays: the cymbals
(`src/cymbal.cc`) and the hi-hat are built. About 12 % of a core, busy.
The kit is the Brush kit unless `PJ_KIT` names another: `standard` (sticks), `jazz`, `brush`,
`orchestra` (timpani on 41..53), `power`, `room`, `electronic`, `analog`, or a kit program's
number as sent (0..127).

The kits in a file (`-play`, `src/drumkit.cc`). The drum channel's program is the kit:

- Brush (40..47): brushes. Jazz (32..39): the jazz drummer (the brushed snare, the jazz kick),
  as for a piano with an upright bass (`PJ_KIT_JAZZ=0`: by the band alone, as before).
  A big band that shouts (a brass section with a tenth or more of its notes written at velocity 100 or over; or four horns'
  parts or more, where three or more strike together so in a tenth of their chords), with no Brush or Jazz
  kit asked for, has sticks instead, and its drums 1.3 dB up (`PJ_SHOUT_DRUMS_DB`; over single horns' parts 0.3, `PJ_SHOUT_DRUMS_HORNS_DB`), and 2 dB
  more where the brass shouts (`PJ_SHOUT_DRUMS_LIFT`): from a little before the shout, and easing back after it.
- Orchestra (48; GS and General MIDI 2, not XG's 48): timpani on 41..53 (F2..F3, at their
  pitch), the concert bass drum (the gran cassa, below), the concert snare under sticks, castanets
  (39), the concert cymbals (57, 59: a pair clashed by hand, sized by the orchestra), its own
  hi-hat and ride on 27..30 and GS's sticks and clicks on 31..34. The concert bass drum, here and in
  an orchestra's file with another kit, is the gran cassa (`concert-bass-drum`, the orchestra hit's 34"
  drum, at the 22" kick's loudness; `PJ_ORCH_KICK_DB` more; `PJ_ORCH_KICK=0`: the 22" jazz kick, damped).
  A long note rings; one under 0.8 s is damped by the hand. Strokes less than 0.16 s apart are a roll: two
  softer mallets on opposite sides of the head (`PJ_CASSA_ROLL_FELT`, 0.35 of the single stroke's
  stiffness), each up to `PJ_CASSA_ROLL_LATE` (0.014 s) late, the hand off the drum until the last
  (`PJ_CASSA_ROLL=0`: every stroke damped, one mallet).
- Power (16): the studio kick, and the snare's 1980s gate whatever the band (the backbeat's own
  rules still hold).
- Electronic (24) and Analog (25): the drum machines (`electronic-kit`, `analog-kit`, below) on the
  keys their sets define, the Standard kit on the rest, as the sets fall back.
- SFX (56; GS and General MIDI files, not XG's): its keys are effects, moved as the file is read
  onto the effects built: 39..46 the clicks, scratches, sticks and metronome (`perc-extras`), 58
  applause, 70 helicopter, 82 seashore; the others (footsteps, rain, thunder, wind, cars, ...) are
  left out, not struck on another kit's drum. `PJ_SFX_KIT=0`: the Standard kit, as before.
- Room (8), Standard (0) and the rest: the Standard kit, the piece's own kick and tuning.
- A drum key's own level (GS and XG NRPN 1Ah with the key in the LSB, 127 full) scales its notes'
  velocities as the file is read (`PJ_DRUM_NRPN=0`: not read). The keys' pitch
  (NRPN 18h, 64 the kit's own, a step a semitone) tunes the kick, toms and congas of the drum machines' kits
  (`PJ_DM_KEYTUNE=0`: not read), not the acoustic kits. The pan, reverb and chorus NRPNs are not read.
- The 808's and 909's toms and the 808's congas fall to their pitch after the stroke (`PJ_DM_TOMFALL`, x the fall, 1; 0:
  none). The electronic kick and toms drift a little from stroke to stroke (`PJ_ED_DRIFT`, 0: none), their third
  harmonic set by `PJ_ED_SHAPE` (0.277; 1/3 as before 2026-12-23).
- Each drum's level is set per kit by its own strokes, so a file's hardest stroke is the model's
  hardest (a snare at 127 struck at 120 of 127, the closed hat and the crashes at 127; before, one
  gain for every kit set by the neediest key: 84, 99, 91). The hi-hat's foot gives up what it
  cannot reach (2.5 dB at the top); the stick snare's side stick is struck 6 dB harder
  (`PJ_SSNARE_XSTICK_DB`) and is as loud as before. The brushed snare is as approved.
  `PJ_DRUMCAL_KIT=0`: one gain a drum, as before; `PJ_DRUMCALDBG=1` prints the gains and maps.
- The table (`src/drumcal_data.h`, `tools/gmcompare.py kits --emit`) was measured again on
  2026-12-04: each drum as loud against the band as the SoundFonts' against theirs, its own strokes
  measured anew, and taken against the piano as it read when the band's levels were set (-21.0 dB;
  the piano has risen 7.4 dB since and the band was kept, so the drums stay with the band:
  `KIT_PIANO_AS_SET` in the tool). It moved what had drifted since 2026-11-21 (Standard kit, against
  the fonts): the ride and crashes from +6..+9 to 0..+1 dB, the hi-hat from -4.5 to -1.1, the
  tambourine from -10.5 to -1.0, the bongos, high congas, claves, triangles, maracas and cabasa
  from -2..-5 to within 2 dB, the agogo from -13..-15 to -7..-10 (it keeps its General MIDI
  program's level); the kicks and snares within 1.2 dB. Kept as they were, row for row, so they
  stay where the owner heard them: the brushed snare (and its slaps), the toms (`PJ_TOM_DB`) and
  the guiro (`PJ_GUIRO_DB`, `PJ_GUIRO_SOFT`). The stick snare's side stick gives up what it cannot
  reach (4.8 dB at the top, as the hi-hat's foot), so the snare's 127 is struck at 122 again.
  `PJ_DRUMCAL_TABLE=0`: the table of 2026-11-21 (`src/drumcal_old_data.h`); with
  `PJ_DM_SHIFT=-8.2` the sound as before, bit for bit.
- General MIDI 2's keys over 81 (82 shaker, 83 jingle bell, 84 bell tree, 86 and 87 surdo, and XG's 13
  and 14) have rows by the same measure since 2026-12-05 (`src/drumcal_gm2_data.h`, `tools/kitgm2.py`);
  before, they played at their stand-alone trims, the jingle bell 5-7 dB over the fonts' level for it.
  `PJ_DRUMCAL_GM2=0`: as before. The castanets (85) keep the GS clicks' instrument's level.

The drum channel: channel 10, and any channel the file makes a drum part (GS's "use for rhythm
part", XG's part mode, a bank select to XG's 127 or General MIDI 2's 120 rhythm bank in a file
that says it is XG or General MIDI 2; on a GS device those banks are melodic) or `PJ_DRUM_CH`
names (`PJ_DRUM_CH=11,16`): its notes and kit join channel 10, its controllers stay its own. A
channel 10 the file makes melodic changes places with the drum channel (or a free one). The keys
below 35 are XG's unless the file says GS or General MIDI 2, or plays only 31..34 before the
music begins (a count-in: GS's sticks and metronome); `PJ_DRUM_GS=1` or `0` decides.

The jazz bass drum (`-inst jazz-kick`, `jazz-kick-20`; `src/kick.cc`, `research/kick.md`): the
bebop kick, 18" × 14" (or 20"), both heads on, no port, tuned up to a note (70 Hz; the 20": 60
Hz), a felt beater. The two heads share the shell's air (the note is their in-phase pair), a
hard stroke stretches them (a bomb starts most of a semitone sharp; a feathered one not at
all), and the beater is thrown from where the head is now, so a stroke into a ringing drum adds
to it or takes from it by its phase; it springs off and stays off (one key, one stroke). Keys
35 (lower on the head, more ring) and 36; velocity is the beater's speed (feathered quarters at
20–70, about 30 dB from 16 to 127). The hold (CC 64; `PJ_KICK_BURY=1`: always) buries the
beater: a short, higher, dead thud. One beater (2026-12-04): a note while its felt is still in the
head is not a new throw from over the head (that took the felt's force away in one sample: a click,
on every stroke with the heel down). Still going in, the note is the same stroke (a doubled part);
resting with the heel down, the stroke is on time and the felt's press is let go over its first
2 ms (`PJ_KICK_HANDOVER`); on its way back, the beater is helped off at 0.5 m/s or more
(`PJ_KICK_LIFT`; 0: all as before) and the stroke comes when it is clear, 13-16 ms after the first.
With `-play` every bass drum is struck 6 ms ahead, as it is heard late (`PJ_KICK_AHEAD_MS`; 0: as written).

    ./pajupilli -inst jazz-kick -seq "on 36 44 wait 0.5 on 36 40 wait 0.5 on 36 105 wait 1"

Bass + Lead (GM 88, `lead-bass+lead`; `research/bass_lead.md`): two staircase oscillators on two clocks all voices share, saw and pulse at
8', saw and triangle at 16', nearly clean into the filter; the key's speed narrows the pulse and opens the filter.
Its triangle's 62 steps wander in length, differently to the left and the right (one clock, one bass; `PJ_OSC_TWIN=0`: one).
Knobs (live's, `-seq`'s `knob K X`, `PJ_LEAD_KNOBS=k1,k4,k5,k6,k7`; `research/wave_morph.md`) shape the triangle: K1 falling saw, triangle (middle),
rising saw; K4 triangle, sine, square; K5 the LFOs' depth; K6 noise; K7 an Ah, K8 an Eh, K3 an Oh (together: between
them). A hard key's LFOs reach further for 0.12 s (`PJ_OSC_ATTACK`, 1.5; 0: no). (There K1 is no filter spread, K3 no resonance, K4-K7 not vibrato, hardness, release, K8 no volume.) `PJ_LEAD_KNOBS` takes two more: k8,k3. In a room 60 % of its energy is reverb (`PJ_LEADBASS_REVERB`). `lead-bass+lead-nolfo` (`-inst`, or `-reinstrument lead-bass+lead=lead-bass+lead-nolfo`): the same, the triangle still.

The clock fusion (`-inst lead-fusion`, `-reinstrument lead-saw=lead-fusion`; `src/clockosc.h`, `research/clock_fusion.md`):
`lead-fusion-hot`: its mixer twice as hot;
three 32-step staircase oscillators, each on an analog clock of its own, mixed hot into the transistor ladder as a
three-oscillator monosynth's. `PJ_FUSION_DRIVE` (1), `PJ_FUSION_DETUNE` (1), `PJ_FUSION_GRID` (0: no divisors).
The synth basses are 7 % reverb (`PJ_SYNTHBASS_REVERB`); the director reads their parts as one line or as polyphonic (`PJ_BASS_MONO`). Keys from 20; their counters start with the key (`PJ_OSC_ATKEY=0`: free). A busy line (over 3.5 for the share of notes that move x the different note names in 8 notes, 1.2 changes a second) gets the clean voices `synth-bass-1-clean`, `synth-bass-2-clean`, the patches of before 2026-11-30 (`PJ_BASS_CLEAN` 1 / 0: always / never). The clean voices play from key 20 as the full ones (2026-12-04; their oscillators, filters and levels carry on as above: keys 20-27 within 0.6 dB of 28-31, tuned within 1 and 3 c); until then they stopped at 28, a lower key an octave up, and a part with over 2 % of its notes under 28 kept the full voice (`PJ_SYNTHBASS_CLEANLOW=0`: so again).
With `-play` a hand turns its knobs, and the lead-bass's and synth basses' (`src/knobride.h`): builds into growing sections, closings,
gentle leanings with the part; `PJ_KNOBRIDE` (1; 0: none).

(The default is the 1980s' gated reverb, the late field up 6 dB while open and -40 dB after a 120 ms hold, where the band has
synths; the 8 dB expander described next is the option for other eras: `PJ_SNARE_GATE_OTHER=1`, or 2 everywhere.)
The snare and toms gated (`-play`, `src/snaregate.cc`, `research/gated_snare.md`; the snare's on by the rule, the toms' off): `PJ_SNARE_GATE=1` (default; 0: never) gates
the stick snare by a rule (a tight rock, metal or synth-pop backbeat; never jazz, brushes, ghost notes or
rolls), 2 always. Its direct sound is left alone: the room's late field goes down by 8 dB
(`PJ_SNARE_GATE_RANGE`) after each stroke (`_HOLD` 0.06 s, `_RELEASE` 0.18 s, together under an eighth note;
`_THRESH`, `_LO`, `_HI` the key; `_BODY` 6 with `_RANGE` 40: a gated reverb, louder). `PJ_TOM_GATE=1` (2: always) gates the
toms' close sound by 25 dB (`PJ_TOM_GATE_RANGE`), the room carrying their decay; the change is small. The toms are `PJ_TOM_DB` (2) dB over the SoundFonts' level. `PJ_TOM_CLOSE` (1: an
amplified band's loud fills by the toms' rule; 0 never, 2 always with sticks): a rock record's toms, close microphones
(`_MICZ` 0.07 m), harder click (`_CLICK` 3.7), presence (`_EQ` 13 dB round `_EQHZ` 2600) and little of the room (`_ROOM` -9 dB, `_RANGE` 14), level-matched (`_GAIN` 0.47).
The verdicts are printed as "the snare's room" and "the toms".

The kick's length tied to the rhythm (`-play`, `src/kicklength.h`): the director gives the piece a magical
kick, as a modern record's: its body flat through a note value of the piece (a sixteenth, an eighth, a dotted eighth, a
quarter; a triplet eighth or a triplet quarter in a triplet groove), exactly at the tempo now, then dropping some 43 dB in
the last 12 ms. A hand no drummer has holds the heads' modes under 150 Hz without their loss from the stroke (the click
dies as it does), then comes down on both heads, the high modes first; the next stroke lifts it. The 808's kick the same
by its bridged-T's loss, the electronic kit's by its VCA envelope. Only in a groove (16 kicks or more, 0.4 a beat),
never on an open kick (the jazz kicks, the 20" of an acoustic band), the orchestra's, with brushes or in a ballad; the value is the grid's nearest 150 ms
(`PJ_KICK_LEN_MS`) within the kicks' shortest common distance. It sounds "commercial" (heard 2026-12-12: more
interesting, and more commercial): on by default, off for a played record: folk, bluegrass or a string band, punk, a
garage band (by the file's name and tracks' words, else the instruments: the folk tune's, banjo and fiddle over acoustic
guitars, overdriven or distorted guitars without synths fast or in a small band or with a combo organ; printed as the
reason). `PJ_KICK_LEN` (1; 0 never, 2 every such groove, jazz kicks and played records too),
`PJ_KICK_LEN_BEATS` (a value in quarter notes for every piece taken), `_HOLD` (1: the body's loss all taken away; 0: its
own decay, then the hand), `_HOLDHZ` (150), `_FADE` (12 ms), `_DEPTH` (43 dB). Printed as "the kick damped at ...".

The cymbals (`-inst ride-cymbal`, `ride-cymbal-2`, `crash-cymbal`, `crash-cymbal-2`,
`splash-cymbal`, `china-cymbal`; `src/cymbal.cc`, `research/cymbals_built.md`): a 22" thin jazz
ride, a 20" drier ride, 16" and 18" thin crashes, a 10" splash, an 18" china. Each is a free
bronze plate as its modes (to 16 kHz: ~1600 on the 22"), living through the whole song, so ride
strokes pile up into the wash and each stroke meets the plate where it is; the cup rings as its
own few modes when struck inside its rim; the cymbal rocks on its stand. A stick (the tip on the
bow, the shoulder on the edge) or a brush (the hand, grip, fan and wire ends of `src/brush.cc`)
strikes it; a hand on the edge chokes it. Keys are General MIDI's: 51 and 59 the bow (the place
drifting over the bow by phrases and wandering a little every stroke), 53 the bell, 49/57/55/52
a crash; the same key 24 higher is the stroke with a brush (`PJ_CYM_BRUSH=1`: all). On the ride
a brush stroke goes continuously from the slowed tip (light: a few wire ends, off at once,
bright) to the thrown fan (leaned on), by velocity and, in a song, a touch by the beat: 2 and 4
a little more leaned on, 1 and 3 a little lighter (the file's bar, as the drummer's plan's), about +0.4 dB with the
plan's +1 dB: the default "slight accent on 2 and 4" (`Hihat.md`; `PJ_CYM_BEAT` scales it, 0: none). The breath (channel pressure) grabs the edge (`PJ_CYM_NOTEOFF=1`: a note-off
does). The rides' highs ring ~25 % longer than the recorded ride they were fitted to (4 kHz
3.3 s, 8 kHz 2.1 s), and the crashes ring long (~5 s at 1 kHz): long cymbals for jazz. A hard
stroke on the crashes, splash and china (over about velocity 70) bursts: the plate's low modes,
pushed past their linear range, hand part of their energy up into 2.5–12 kHz, where it flares
and dies within a few tenths of a second, and the low modes then ring on at their own length
from a little lower (velocity 110 on the 16" crash: +5.6 dB in 3–8 kHz over the first 0.1 s,
the tail 2.7 dB lower). A simple form of the cascade (`research/cymbal_plan.md` step 4c; the
plate's nonlinear core in `PJ_CYM_NL`, below). `PJ_CYM_BLOOM=0`: linear, as before. About 5–9 % of a
core each, busy.

**The plate's nonlinearity** (2026-12-05; `PJ_CYM_NL=1`, default 0, built, not yet heard): von
Karman's stretching over every cymbal's modes under 1.5 kHz (`PJ_CYM_NLCORE`), the energy kept, run
while the core moves more than a tenth of the thickness (`PJ_CYM_NLGATE`), every 4 samples
(`PJ_CYM_NLEVERY`); the core's top hands on up into 1.5–12 kHz (`PJ_CYM_NLSINK` 3e8,
`PJ_CYM_NLSINKPOW` 4, `PJ_CYM_NLPASS` 0.3), in the bloom's place. A hard crash's flare is held as a
swell for ~0.3 s instead of flaring at once (velocity 110: 3–8 kHz -1.2 dB in the first 0.1 s, +3.0 at
0.2–0.5 s against the bloom), its tail as long, brighter at 1 s; a ride's wash builds ~1.5 dB more, its
ping unchanged. About 2 µs a sample more while it runs (`research/cymbals_built.md` 7).

The rides' stroke pings at once (2026-12-04): while the stick presses, the bronze under it is pushed
down as a whole, and that blow sounds by itself, from the strike point, at each microphone by its own
distance, through the microphones' own rule for the plate (`PJ_CYM_CLICK`, 1; 0 as before; the
crashes, splash and china not). Of a stroke's first 60 ms at 4 kHz, 56 % now lies in its first 5 ms
(10 % before; recorded and sampled rides 21-82 %); the wash, the decays and the level as before
(0-0.4 s -33.4 dB, was -33.6). The stick's own wood is heard as a slender rod sounds: its two low
modes (324, 892 Hz) 40 and 16 dB under the third, which alone radiates well (`PJ_CYM_WOODRAD`, 1; 0:
the three alike, as before). `PJ_CYM_MICR` (20) is the microphones' sum's radii; 80 and more converge,
and differ (`research/cymbals_built.md` 6): for study, not a sound choice.

    ./pajupilli -inst ride-cymbal -seq "on 51 80 wait 0.3 on 51 90 wait 0.2 on 51 60 wait 0.1 on 51 80 wait 2"

The hi-hat (`-inst hi-hat`, `src/hihat.cc`, `src/hihatinst.cc`; every kit's keys 42 closed, 44 the foot,
46 open; the Brush kit's brushed 43, 47 with `PJ_HAT_KITBRUSH=1`): two plates on a stand, the rims' 16 contact
points pressing, knocking and rubbing, the air squeezed out between them. **The foot is continuous**
(2026-12-03, `Hihat.md` 7): General MIDI has no half-open key, so the pedal is reached three ways.
- **The foot controller** (CC 4 on the drum channel, as e-drums send it: 0 up, open .. 127 down, closed; `-seq foot CC`):
  a 46 opens only as far as the foot lets it, and while the hat rings open the foot moving there moves the
  plates (127 closes them: the choke). Below an eighth of the travel (`PJ_HH_REST` 0.12) the plates touch,
  the upper resting on the lower with 2 N (`PJ_HH_LIGHT`) and pressed harder further down; above it they part.
  Half open (CC ~85-110, the rims 0.2-1 mm apart, the upper plate leaning on one side): the struck plate's
  rim knocks on the lower ~1400 times a second, and while the plates are held lightly together the rims
  feel their modes up to 14 kHz (`PJ_HAT_RIMTOP_LIGHT`; pressed or apart 10 kHz, `PJ_HAT_RIMTOP`, as before):
  each knock rings the highs, a sizzle as loud as the open hat at the hit, its 3-12 kHz held within 7 dB
  for 200 ms (the closed hat's 56 dB down), a noise where the closed and open hats ring in lines, to
  -40 dB in 2-2.5 s (closed 0.15 s, open 3.3 s). The closed hat, the chick and the open hat as before.
- **The foot's chick plays softly** (2026-12-04, `PJ_HH_SOFTFOOT`, 1; 0: every chick met at 0.25 m/s or
  more, 4-8 dB from velocity 40 to 127): the foot comes down at its travel speed and eases off over the
  rims' last 1.5 mm, landing the upper plate at 1.25 m/s at velocity 127 (as before), 0.30 at 40, 0.03
  at the least (`PJ_HH_LANDMIN`; velocity to the power `PJ_HH_LANDEXP` 1.3), its weight settling onto
  the plates over 6 ms. From a closed hat the foot lifts first as gently as lets the clutch's spring off
  and parts the plates by `PJ_HH_LIFTMM` (0.5 mm) in 12 ms. Velocity 40 now sounds 17-19 dB under 127
  (the sampled sets 24); under about velocity 30 the lift's own parting (-52 to -57 dB re full scale,
  the hard chick -34) is all there is.
- **The drummer's plan** (`-play`, `src/hatplan.h`; a file without its own CC 4): an open stroke closed
  again soon is opened only as far as the foot can go and come back in that time (`PJ_HH_HALF_LIFT`
  0.25 s for the whole lift: at 120 a sixteenth's bark 0.42 of the way, half open; an eighth's 0.92);
  a rock piece's loud bars (2 dB over its 30th-percentile bar) with the hat keeping time are held
  loosely, the foot resting (`PJ_HH_HALF_WASH` 0.6 of the way to resting, pop half that, not in jazz,
  with brushes or four on the floor); under a quiet band an open stroke at most `PJ_HH_HALF_QUIET` 0.5 of the way.
  The reading is printed as the file is read. `PJ_HH_HALF=0`: as written.
- **Live and -seq knobs:** K1 the closed hat's looseness (0 pressed .. 1 resting: washy), K2 how far a 46
  opens at most. `PJ_HAT_TRACE=1` prints the rims' contacts every 5 ms.

    ./pajupilli -inst hi-hat -seq "on 42 90 wait 0.5 foot 102 on 46 90 wait 1.5 on 42 60 wait 0.5 foot 0 on 46 90 wait 2"

The brush swirled on a cymbal (key 84 held on any cymbal; `research/jazz_drums.md` 5.7): the
fan lies on the plate (a quarter of its wire ends, `PJ_CYM_SWIRLFAN`) and is drawn round in long
loops along the lathing, a turn every two beats. The wire ends chatter on the bronze's grain and
ride the lathing's concentric ridges (`PJ_CYM_GROOVE`, `PJ_CYM_RIDGE`: drawn along a groove only
the grain, across them a buzz). The loops' middle wanders between the edge and the bell; the plate
is thicker towards the bell (`PJ_CYM_THICK`), stiffer under the ends, so they spring off sooner:
brighter and glassier there (the cup's own modes join in inside its rim), lower and washier at the
edge (centroid ~8.7 kHz near the bell, ~4.8 kHz at the edge). The brush's press damps the plate
while it lies there (`PJ_CYM_PRESS`, a loss per N): a light swirl takes ~4 dB off a ringing ride
in the first second, a heavy one ~13 dB. Velocity is how hard it is pressed (`PJ_CYM_SWIRLLOAD`,
N at 127); `PJ_CYM_SWIRLDB` its level against the brush strokes; `PJ_CYM_SWIRLAT` holds the loops
at one place (a share of the radius). A stroke while it is held takes the hand for a moment.
~1.6 µs a sample while swirling (~8 % of a core, the plate's own included).

In `-play`, with the brushed snare (a Brush kit, or a piano and an upright bass), the drummer now
and then takes the right hand to a cymbal and swirls there for two to eight bars while the left
hand goes on circling on the snare (`drumkit.h` `planCymbalSwirls`): in quiet, sparse passages and
ballads (low velocity, few notes a beat), ending on a phrase's or a section's end (where the band
changes, or into a crash), one in a short piece, one more each 40 bars, three at most, at least eight bars
apart. It swirls on the ride, or a crash if the file plays the ride then, never on a cymbal the
file strikes then (it lifts before a stroke on it). The choice is seeded from the file's notes:
the same file plays the same way every time. Each swirl is listed as the file is read. It prefers to go and come back as the melody
comes again, after a rare crash, or where the melody rests, and leaves an active melody alone (`JazzDrumming.md` 1).
`PJ_SWIRL=0`: none; `PJ_SWIRL_MAX`: at most this many.

On the snare, while the ride keeps the time, the left hand's sweep mostly lifts and it taps a plain 2 and 4
(`PJ_SNARE_UNDER_RIDE`, 1: the sweep goes on; not under 85 a minute, over a brushed ride, or with the ride's figure over
150); the file's own strokes are then short and softer. A slow ballad's backbeat, the figures of the sweep by tempo
and its knobs: `JazzDrumming.md`.

    ./pajupilli -inst ride-cymbal -seq "on 84 60 wait 6 off 84"

The shakers and jingles (`-inst maracas`, `shaker`, `cabasa`, `tambourine`, `jingle-bell`;
`src/shaker.cc`, `research/shakers.md`), for General MIDI's 70, 69, 54 and GM2's 82, 83: many
small hard things thrown by the hand, each collision a click ringing the body's few broad
resonances (PhISEM's resonances, but the things themselves simulated, cheaply). In a maraca 60
seeds fly on when the hand stops and hit the far wall together (the chick, at the key's time),
then rattle off each other and settle in ~0.1 s; two maracas take the strokes in turn. The
shaker's tube alternates push and pull. The tambourine's six pairs of jingles slam against their
slots and each other, each disc ringing its own four modes (most at 5.6-8 kHz, a second
cluster near 12.5 kHz, little at 3 kHz; measured against recordings, `research/tambourine.md`), over
the frame's knock; a harder meeting is a briefer contact and reaches the higher modes, so a soft
stroke is darker as well as quieter (`PJ_TAMB_LOW` 0.3, the 3.2 kHz mode; `PJ_TAMB_HIGH` 0.6, the
12.5 kHz one, 0 drops it; `PJ_TAMB_HARD` 0.7, the contact's growth with speed, 0 every mode alike;
`PJ_TAMB_HARDHZ` 9000; the sound before: `PJ_TAMB_LOW=1 PJ_TAMB_HIGH=0 PJ_TAMB_HARD=0`); the
jingle bell's balls ring their bells. Every stroke finds the jingles otherwise arranged: the
frame held at its own tilt and rocking on the blow (one side's pairs thrown harder), the kick
reaching the pairs over a few ms, each disc tilted on its pin (its bounce and free travel its
own), and every collision striking a disc's rim somewhere else (its modes mixed by their shapes
there). The cabasa is a scraper: the bead chains over the ribbed
cylinder, dense clicks at the ridge rate, as long as its key is held. Velocity chooses how it
is played: the softest turned on one way (the chains keep sliding, no reversal; to 45), then
twisted back and forth (each reversal throws the chains over; to 80), then shaken in the air
(the chains thrown, a short scrape, in a 1-2-3-4: 1 strongest, 3 a little under it, 2 under 3,
4 the weakest, from the song's beat or, live, by counting; to 105), and the hardest struck
against the other hand (the palm's thump on the handle and cylinder, every chain thrown, the
beads sliding); `PJ_CABASA_TURN`, `_TWIST`, `_SHAKE` move the borders. One object a song, so a
stroke meets what is still moving; no two strokes alike; velocity is the hand's speed, about
30 dB from 16 to 127. The maracas are played in their ways by velocity: the softest from the
chest (the seeds start to slide as the hand moves off, a small rising woosh, then the slap; in
a song the player gets these notes 0.12 s early, `PJ_MARACA_LEAD`, and the slap falls on the
note; live it is a soft slap), the plain slap, two slaps in one movement (out and back, the
second weaker, a sixteenth later; 100-110), and a flick (the wrist snapped: the seeds thrown in
a tight bunch, a firmer slap; 111 up); a key held past 3/4 of a beat (0.4 s live) turns the
maraca in loops, the seeds rolling round the wall, until it is let go (`PJ_MARACA_CHEST`,
`_SLAP`, `_DOUBLE` move the borders). The maracas and shaker sit 5-6 dB under the common level (a chick's peak
is ~30 dB over its loudness). Under 0.5 % of a core each.

The tambourine is played by gestures (`src/tambgesture.h`, `src/tambplan.h`,
`research/tambourine.md` 1.1-1.2): a key 54 is a hint that the tambourine does something about
then and about that hard, and the player chooses what. A gesture is what makes the jingles move
(a hit against the other hand's heel, the thigh or the knee, the frame stopped; a turn in the
air, down or up; a quick twist of the wrist, the pairs thrown round the ring; a stroke on the
head with the fingertips, fingers, fist or palm, at the rim (the nearest pairs, no head) or in
the centre (the head's pop: five membrane modes from 230 Hz, and a skin slap at 1–3 kHz from
the small strikers; `PJ_TAMB_HEAD`, default 10, its level; all the pairs); a shake roll; a thumb roll along the head; a choke),
where it is held (high: brighter, louder; low against the thigh: darker), its tilt (flat: the
discs lie on each other, short and dry; upright: they hang free and ring), its strength, the
lift (the small jingle as the motion begins, `PJ_TAMB_LEAD` 0.10 s before the stroke in a song)
and what follows (ring, or choked). Live: velocity chooses the hand and the place (fingertips at
the rim to 45, fingers to 75, the fist in the centre to 105, then the other hand's heel), a key
within 0.11 s of the last is a turn in the air (down, up in turn), a key held past 3/4 of a beat
(0.4 s live) a roll until released (a thumb roll to velocity 50, else shaken). In a song the
player plans before it starts, from the meter, the band and the director's verdicts, and prints
what it read: the file's velocities taken as intent where they vary, otherwise the band's
loudness and the meter; a transcription's stray notes kept, soft (the fingertips at the rim), and its notes that keep sounding with a shaker's (30 % or more)
left to the shaker; a run of fast notes a roll; a groove's beats and ands down strokes, the
in-between up strokes, weaker, and the backbeat with the snare a stopped hit against the hand on
one of 2 and 4 (the one with less of the tune around it; both where the band plays out); the
in-between ones left to the hats when they play sixteenths too, and in jazz; single notes on
the head by their strength, a twist into a crash, softer under it; without a drum kit (an
orchestra) the concert player's ways (the fingers, the fist and the knee in turn, fingertips on
the thigh); the song's last note choked; where a run begins after two bars' rest and the band
grows louder, a shake of a beat into it (`PJ_TAMB_LEADINS`, at most 2). In an Arabic or Middle Eastern
piece it is a riqq (`research/maqam.md`): heavier brass, a ringing skin, dum, tek, ka, shakes and
finger rolls by the iqa', ghosts woven between the written notes, held open, soft or by the jingles
(`PJ_RIQQ`, `PJ_RIQQ_FILL`). `PJ_TAMB_PLAN=0`: every
key the single stroke of before; `PJ_TAMB_VEXP` 1.0 (the hand's speed by velocity: the striker
carries the rest), `PJ_TAMB_GTRIM` -7.5 dB (the gestures' level to the single stroke's),
`PJ_TAMB_HEAD` 10 (the head's pop, x the stroke's force on its modes; 1 before 2026-11-28).

    ./pajupilli -inst maracas -seq "on 70 100 wait 0.23 on 70 55 wait 0.23 on 70 75 wait 0.23 on 70 55 wait 1"

The snare with sticks (`-inst stick-snare`; `src/sticksnare.cc`, `research/stick_snare.md`): the
brushed snare's drum (its two heads on their air, the wires on the snare head, its microphones)
played with a pair of sticks. A stick is a 9 g tip on a stiff contact, thrown from just over the
head where it is now and found against the head's give each sample, with the film's dent round the
tip that the head's modes leave out (`PJ_SSNARE_DENT`, tip radius `PJ_SSNARE_TIPR` 5 mm): 5.2 ms on
the head for a ghost note, 4.1 ms for an accent, 4.9 -> 3.8 near the edge (Wagner's measured 3-7.5 ms,
falling with the dynamics; 0: the old 3.8-4 ms at every velocity); the
wires answer, a short buzz under a ghost note, a longer rattle under an accent); the stick's own
three bending modes and the contact's click above the head's modes. Keys: 38 a stroke (between
the middle and a third out), 40 halfway out, 42 near the edge, 37 the cross-stick (the snare's
own), 39/41 the open rim shot (a heavier stroke near the rim, the shaft striking the hoop at once:
its nine ring modes and the stick's, each at its own phase; about 6 dB over a stroke and
brighter), 36 the buzz roll for as long as the key is held (the hands in turn, 6-9 strokes a
second each, each pressed in and bouncing 3-5 times, sooner and weaker: 65-90 impacts a second).
Velocity ~^1.75 gives about 31 dB from 16 to 127; it sits 2 dB under the common level (an accent
peaks near 1.5). A stroke whose hand's stick is still down on the head (or on its way) is the
other stick's when that one is free; with both down it waits until its stick is off; a stick still
pressed in after 30 ms is lifted off at 0.5 m/s, not taken away in one sample (`PJ_SSNARE_STICKS`;
0: thrown again at once, a click). A roll held on by the sustain pedal stops as the pedal comes up,
its key already let go (`PJ_SSNARE_ROLLPEDAL`; 0: it rolled on). About 7 % of a core (the drum's
wires the most of it).

    ./pajupilli -inst stick-snare -seq "on 38 30 wait 0.25 on 38 100 wait 0.25 on 39 110 wait 0.4 on 36 80 wait 1.2 off 36 wait 0.5"

The small sounds below the drum map's 35 (`-inst perc-extras`; `src/percextras.cc`,
`research/gm2_extras.md`), by GS/GM2's keys: 26 finger snap, 27 High Q, 28 slap (the whip's two
boards), 29/30 scratch push and pull, 31 sticks, 32 square click, 33/34 the metronome's click and
bell; and XG's own on free keys: 20 click noise, 21 castanets, 23/24 sequencer clicks. The
struck ones are physical: two hickory sticks' free-free bending modes (330, 910, 1780, 2950 Hz),
damped by the hands, under the click's own crack; the whip's air burst and boards; the finger's
blow on the palm and the cupped hand's air; the castanets' shells and the air between them. The
electronic ones and the turntable's scratch (the record read at a swept speed) are simple
synthesis. Velocity gives about 30 dB from 16 to 127; they sit 12 dB under the common level (small
sounds). The user's files with these keys are XG sequences, where 25-28 are brushes, 31 a
snare, 33 a bass drum and 34 an open rim shot (research/gm2_extras.md §1, §6).

    ./pajupilli -inst perc-extras -seq "on 31 70 wait 0.5 on 31 70 wait 0.5 on 33 60 wait 0.5 on 34 60 wait 1"

The drum machines (`src/drummachine.cc`; research/drums.md 4.4), each one instrument playing
General MIDI's drum keys itself, for the GS sets the acoustic kits cannot stand in for. The keys
they do not list are the Standard kit's, as on a GS module (`drumMachineKey()` says which).

- `-inst analog-kit`: the TR-808 (GS "TR-808" set, program 25; GM2 "Analog"), its voice circuits
  after the published analyses (Werner, Abel & Smith 2014: bass drum, cymbal, cowbell; the
  service notes). A 1-ms trigger pulse whose height is the accent (4-14 V) rings bridged-T
  networks (two-pole band-passes) through a diode-clipped pulse shaper; envelopes are
  diode-charged RC discharges; the metal is six Schmitt-trigger squares (205.3, 304.4, 369.6,
  522.7, 540, 800 Hz, 48 % duty) through band-passes at 3.44 and 7.1 kHz. The bass drum's network
  is pulled more than an octave up for its first ms (the click), given its retriggering pulse,
  and on its deep swings the transistor's leakage lowers the resistance: the pitch starts sharp
  and sighs down to 56 Hz (about +12 % at velocity 40, +20 % at 127). Each key is one circuit
  that a new trigger rings again. Keys: 35 bass drum with the decay up (49.5 Hz), 36 bass drum,
  37 rim shot, 38 snare (173 and 336 Hz networks, the snappy noise), 39 hand clap (three bursts
  ~10 ms apart, then the tail), 40 snare with the tone and snappy up, 41/43 low, 45/47 mid,
  48/50 high toms (82-222 Hz), 42 closed hat (shuts 46), 44 the same, shorter, 46 open hat, 49
  cymbal (three bands), 56 cowbell (540 + 800 Hz, the fast-then-slow envelope), 62/63/64 congas
  (410, 285, 190 Hz), 70 maracas, 75 claves (2.5 kHz).
- `-inst PJ909` (`tr-909` until 2026-12-26): the same circuits voiced toward a TR-909, a punchier kick among them; GS programs 26 and
  30. `PJ_KIT=PJ909` for the live kit; `PJ_909_KIT=0`: the analog kit in its place.
- `-inst electronic-kit`: the GS "Electronic" set (program 24), the mid-80s analog/digital
  machines: 36 kick (a triangle-core VCO shaped toward a sine, reset by the trigger, falling from
  about 3.5 times 52 Hz in ~30 ms; an attack pulse and noise click), 38 snare (VCOs at 180 and
  324 Hz bent down, noise through a VCF swept from 9 to 2.5 kHz), 40 gated snare (the same into a
  small room's reverb that a gate shuts 0.24 s after the stroke), 41/43/45/47/48/50 the hexagonal
  pads' synth toms (78-196 Hz, the VCO swept down from about 1.7 times over ~0.12 s, noise through
  a VCF), 52 reverse cymbal (a crash's bands swelling to a sudden end 1.5 s later).

Velocity is the accent: the trigger's height (the 808's bends and clipping follow it) and the
rest of General MIDI's curve as level: about 17 dB from 40 to 127. Each key at velocity 100 is
set to the Standard kit's level for that key: the SoundFonts' targets in `src/drumcal_data.h`
(measured as `tools/gmcompare.py kits` does, through `-play` against the piano's C3, C4, C5),
less 7.3 dB, where the Standard kit plays against today's piano (`kShiftDb`; the kit is held to
the piano as it was when the band's levels were set, so this stays; 8.2 with the table before,
`PJ_DRUMCAL_TABLE=0 PJ_DM_SHIFT=-8.2`; the 808's low conga stays at 8.2: one dB more would peak at
1.67). Peaks stay under 1.5 at 127. Note-offs change nothing. About 0.4 % of a core. Knobs:
`PJ_DM_OUT` (output x), `PJ_DM_SHIFT` (dB), `PJ_DM_BD_SIGH` (the 808 bass drum's sigh, 0.022).

    ./pajupilli -inst analog-kit -seq "on 36 120 wait 0.4 on 42 90 wait 0.2 on 38 100 wait 0.2 on 46 100 wait 0.2 on 42 90 wait 0.2 on 56 100 wait 1"
    ./pajupilli -inst electronic-kit -seq "on 36 110 wait 0.4 on 40 110 wait 0.4 on 48 100 wait 0.15 on 45 100 wait 0.15 on 41 110 wait 1.5"

The jazz toms (`-inst tom-10`, `tom-12`, `tom-13`, `tom-14`, `tom-16`, `tom-16-low`; `src/tom.cc`,
`research/toms.md`): one two-headed drum for each of General MIDI's six tom keys (50, 48, 47, 45,
43, 41), tuned high and open, both heads at the same lug pitch, on 196, 165, 147, 110, 92.5 and
73.4 Hz (the tension is solved for when the drum is made, so the note stays put as the heads'
other settings change). The air in the shell couples the heads (the note is their in-phase
pair, about half the batter's (1,1)); a hard stick stroke stretches them (the 14" starts about
half a semitone sharp at velocity 127, the low 16" more), a feathered or brushed one keeps its
pitch. A stick is thrown from where the head is now and its contact solved as the head gives
under it; it rebounds and is gone. Two sticks: a stroke while the last stick is still down on the
head (6.5-8.7 ms) or on its way is the other hand's, 0.9 rad round from the spot; with both down it
waits until the last is off; a stick still pressed in after 30 ms is lifted off at 0.5 m/s
(`PJ_TOM_STICKS`; 0: one stick, thrown again at once, its force gone in one sample: a click). The
melodic tom's drums too. Keys 24 up (65–74) play the brush: the pull-out stroke, the
hand turning up as the wires land, off the head in about 4 ms, the drum ringing on; below
velocity 24 (`PJ_TOM_DRAGVEL`) the brush is set down and drawn a few cm instead, a short hiss
with the drum's pitch in it. About 30 dB from velocity 16 to 127; brushes 6–13 dB under sticks.
About 1.6 % of a core per ringing drum.

    ./pajupilli -inst tom-14 -seq "on 45 60 wait 0.6 on 45 127 wait 1 on 69 90 wait 1 on 69 12 wait 1"

The melodic tom (`-inst melodic-tom`, General MIDI program 118; `src/tom.cc`): a set of
roto-toms, one tuned to each key C2–C6 (outside, moved in by octaves), on the jazz toms' heads and
sticks. Each is one coated head on a frame, no shell, no second head: the air rides on both faces,
and the back face sounds against the front a short way round the rim (a dipole: the low drums'
thump partly cancelled, little lost to the room, the note ringing about 1.5 s at C3 and 0.25 s at
C5; the head's loss 0.7 % of critical, `PJ_MTOM_ZETA`). The note is the head's (0,1), its tension
solved for when the set is made. The air's load lowers the (0,1) most: its (1,1) comes near the
octave (1.9–2.1 x), the (2,1) at 2.7–2.8 x, heard mostly between the two microphones. The size follows the key: 12 in. at C3, about f^-0.6, from 18 in. down
to 6 in. (from about A4 up the 6 in. drawn tighter). A hard stroke stretches a loose head: the low
drums start up to 3/4 of a semitone sharp at forte and fall. The low drums on the left, the high on
the right (as the timpani). The grip: a loose head holds the stick 4–8 ms, one or two of its
periods; where it swings back into the stick still in it, the stick takes the note back (a dead
stroke, 10–13 dB down at F3 and F♯4 with every drum held alike). Each drum's grip (6–24 g of the
stick behind the blow) is chosen when the set is made from its own forte stroke, the grip nearest
the usual 15 g that leaves the note at least 70 % of the best (`PJ_MTOM_GRIPKEEP`), with as few and
small changes from drum to drum as can be: lighter up to F3, firm (21 g) at F♯3, back to 15 g by
A♭3, lighter again from E4 (9 g for the small drums). The pitch wheel turns the frames, the ringing
heads with them (the roto-tom's glide; the file's bend range). Note-offs change nothing: the drums
ring. Its keyboard is the fonts' shape within 1.1 dB rms (measured dry, `tools/gmcompare.py keys`).
About 3 % of a core when busy; the set is made in 0.45 s. Until 2026-12-04 it was a circuit, one
sine falling 4 semitones with the stick's noise: `-inst melodic-tom-circuit`. (An open-shell
concert tom was tried first: its shell's air column weighs as much as the head, takes the note out
of the open end in 0.1–0.2 s from C4 up, and above A4 the (0,1) cannot pass the shell's quarter
wave: no drum to tune.) Knobs: `PJ_MTOM_TUNE`, `_BIG`, `_SMALL` (in.), `_SIGMA`, `_ZETA`, `_AIR`,
`_STRETCH`, `_STICKMASS`, `_STICKK`, `_MICZ`, `_CLICK`, `_BACK` (the back face, x), `_MODES`,
`_GRIPKEEP`, `_OUT`.

    ./pajupilli -inst melodic-tom -seq "on 48 100 wait 0.3 on 55 90 wait 0.3 on 60 90 wait 0.3 on 43 110 wait 1.5"

The timpani (`-inst timpani`, General MIDI program 48; `src/timpani.cc`, `research/timpani.md`):
five kettledrums (32, 29, 26, 23 and 20 in.) for one timpanist, C2–G♯2, A2–C♯3, D3–F♯3,
G3–B♭3 and B3–E4 (outside, the outer drums); while a key's drum still rings at another pitch,
the key goes to a quiet drum whose pedal reaches it (32 in. to A2, 29 from F2, 26 from B♭2, 23 from
D3, 20 from F3) and stays there while that drum keeps its tuning, so a tonic and a dominant in one
drum's keys ring together (`PJ_TIMP_SPREAD` 0: always the key's own drum). `PJ_TIMP_BEND` (on; 0: not)
makes the pitch wheel the pedal: the drum struck last glides with it while it rings, up to a fifth
either way (retuned every `PJ_TIMP_BENDSTEP` 20 ms, each a glide as long). Each head is a membrane heard as its modes, not
a grid: what makes the drum pitched is its partials at 1 : 1.50 : 1.98 : 2.44 : 2.90 on the
(m, 1) modes, which the air on the head and the kettle's air make out of the ideal membrane's
1 : 1.34 : 1.66 …; each mode is placed where it was measured (the (0,1) held near 65 Hz + 0.46
of the pitch by the kettle's air spring; the rest stretched by an air load falling with
frequency), with that air's mass, and decays at its own measured rate: the main tone 3–4 s on
the low drums and ~1 s at the top, the fifth and the octave longer (D2 to 10 s), the thump of
the axisymmetric modes 0.3 s. A 28 g felt mallet (F = K x^2.54, the felt's loss) is thrown at
the head where it is now, a quarter of the way in from the rim, a little further in when louder,
and bounces off; a hard stroke stretches the film (fff on D2 starts ~+55 c sharp). The head's
far field is heard towards the hall, each mode's own pattern (the (1,1) a dipole along the line
from the player through the centre), and the timpani play in the concert hall. A key on a drum
tuned elsewhere retunes it; a key held 0.14 s or more is damped by the hand 0.09–0.24 s after its
release (unless the drum is struck again first; `PJ_TIMP_NOTELEN=0`: 0.22 s, 0.15 s after), shorter ones ring on; a
roll's last note too (`PJ_TIMP_ROLLDAMP=0`: a roll rings on, as before 2026-12-22). Rolls: strokes under 140 ms apart on
one drum are a roll, the hands 12 cm apart round the ring (each its own mix of modes), evened
to ~±0.5 dB and a few ms late at random, each landing on the moving head and adding to its
swing or taking from it (the main tone moves ~3 dB stroke to stroke); the mod wheel (live: pad 1)
rolls a held key at the natural rate, 10 (f / 110 Hz)^0.4 strokes a second (8.5 on D2, 13 on
A3), faster as it gets louder, its depth the roll's level, following the expression, begun when the wheel comes up
under the key and ended when it goes down;
`PJ_TIMP_ROLL=1` rolls any key held over 0.6 s. About 1.3 % of a core per ringing drum. `-seq`
takes `wheel X` and `expr X` (the mod wheel and the expression, 0..1) for such tests. (`wheel` is the
flutter: -play's CC 1 on the timpani, the harmonica, the electric pianos, the fretless, the vibraphone and the rotary;
`modwheel X` is CC 1 as the others take it, the vibrato; `breath X` is added to a wind's dynamics, as a volume line
or CC 2 moves it.)

    ./pajupilli -inst timpani -room concert -seq "on 45 100 wait 1 on 52 100 wait 1.5 wheel 0.5 on 45 60 wait 3 off 45 wheel 0 wait 2"

In a Brazilian piece (a word of bossa, samba, jobim, ipanema, gilberto, brazil, brasil or choro in its name; not baiao, forro, xote or xaxado) a
triangle that keeps a pattern is played on the ganza (the shaker), or, where cymbals or other metal ring through the piece and it is not a ballad, on the caxixi
(`-inst caxixi`, even keys the gourd, odd the woven side). `PJ_BRAZIL_TRIANGLE` 3: so; 0: as written; 1: the ganza; 2: the caxixi (EthnicBeats.md 5).

The charrasca (`-inst charrasca`, a metal scraper; keys 73 down, 74 up, 75 down winding down, 76 long; `src/scrapers.cc`): in a Latin piece it
plays a patterned triangle's strokes in its place (`PJ_CHARRASCA=2`: along with it, `0`: not). Its ring is tuned
to the key the notes are in, in major its sixth, sevenths, fourth, tritone or ninth (`PJ_CHARRASCA_TUNE=0`: as recorded; `PJ_CHARRASCA_DEGREE=7`: to the fifth, semitones over
the tonic, fractions too; `PJ_CHARRASCA_SEMIS`: by hand). See `Charrasca.md`.

The darbuka (`-inst darbuka`; `src/handdrum.cc`, `research/darbuka.md`): a plastic head over a goblet's bowl and
neck. Keys 61, 64 the dum, 60, 63 the tek, 62 the ka, 65 the sakka (choked). In a Middle Eastern piece it
plays the congas, or the bongos where there are no congas (`PJ_DARBUKA=0`: as written).

A wind's part that is one line has one player, its overlaps slurred (`PJ_WIND_ONE=0`: not); in a maqam piece a
channel holding only the line's own quarter tone joins it (`PJ_MAQAM_JOIN=0`: not).

The hand drums (`-inst conga`, `bongo`, `timbale`; `src/handdrum.cc`, `research/hand_drums.md`):
each a pair, General MIDI's 62 (mute hi conga), 63 (open hi conga), 64 (low conga), 60, 61
(bongos), 65, 66 (timbales). One head over an open-bottomed shell: rawhide on the congas (C4 and
G3) and bongos (C5, G4), thin plastic on the timbales (E4, B3), each tuned on its (0,1) mode as
the air loads it. The conga's 76 cm barrel is a pipe closed by the head: its quarter waves (near
100, 310 and 520 Hz) are driven by the volume the head sweeps and press back on it, and its
open foot radiates (the "bass" under the open tone); the tension is solved so that the note
stays on pitch with the pipe pulling at it. The hand is a soft, heavy, lossy mallet (fingers
across the rim, flesh on bone), thrown from where the head is now and solved against the
head's give; the open tone bounces off, the closed tone (62) stays pressed 0.2 s and damps the
head where it lies (16 dB shorter at 0.1 s). No two strokes are played the same: the hand
lands a little elsewhere, more open (flat, wide, softer) or more closed (cupped fingers,
narrower, harder); on open tones the fingertips sometimes stay a moment at the edge (a touch
of damping), and now and then the hand drops further in, heavier, and is lifted at once, a
rebound off the head for a bigger, rounder sound (more often on accents); a closed tone presses
harder or longer. The player hears where the hand landed (further in is louder: ~29 dB a radius on a
bongo, 21-26 on a conga) and takes 75 % of that back with the stroke's speed (`PJ_HD_AIM`, 0.75; 0:
none), of a rebound stroke's deeper place half: one velocity's open tones now spread 0.9 dB (bongo)
and 2.3 dB (conga, its rebound strokes still the bigger ones) where they spread 2.0 and 3.4. The
timbales are struck with a stick near the edge, and their steel shells ring a little through the rim,
by where each stroke landed (`PJ_TIMBAL_RIMAT`). With `-play` the timbalero chooses two more strokes
(`PJ_TIMBAL_STROKES=0`: the head alone): the rimshot, the stick on the head by the rim and on the
rim at once (its own contact against the shell's ring modes: +5 dB over a head stroke, bright), on an
accent on a beat that stands out of what the part has just played (or comes after a rest), at a chance
of 0.6 on the high drum, 0.35 on the low; and in a Cuban piece (a word in its name, or all six kinds
of Latin percussion: the son's reading; `PJ_TIMBAL_CASCARA` 1 any piece, 0 none) the cascara, the
stick on the shell's wall while the part keeps time (4 to 14 strokes in four beats, none under 0.11 s
apart, three in four within 12 of their median velocity, for three beats): within 2 dB of a head
stroke, bright, its range from velocity 16 to 127 29 dB; a stroke 20 over the pattern goes to the
head, a fill's sixteenths or a rest of a beat and a half end it. The free hand damps a ringing head:
half a beat after a head stroke with nothing since, rimshots and accents first and at phrase ends more,
on a habit drawn per piece between 5 % and 30 % of the head strokes (`PJ_TIMBAL_DAMPMIN`, `PJ_TIMBAL_DAMPMAX`,
`PJ_TIMBAL_DAMPSHARE`; `PJ_TIMBAL_DAMP=0` none): ~0.1 kg of fingers and palm laid on the head and over the
hoop, a rimshot's ring gone in ~25 ms, lifted as the next stroke lands. A conga's rebound stroke is taken
back whole (`PJ_HD_REBOUNDW`, 1: +2 dB over the other open tones; 0.5: +4). `PJ_TIMBAL_LOG=1` prints each
stroke's choice and each damping; `PJ_HD_STROKE` 3 or 4 makes every timbale stroke a rimshot or a cascara. Two hands on each drum (two sticks on
the timbales; the darbuka's ka the left hand, its other strokes the right): a stroke whose hand is
still down (its blow, or its fingers left there) is the other's when that one is free, else it
waits until the hand is off, its fingers lifted over 4 ms; as a hand lands, the other's fingers
still on the head come off over 10 ms (`PJ_HD_LIFTMS`). `PJ_HD_HANDS=0`: one striker a drum,
thrown again at once (a closed tone's press and damping gone in one sample). About 30 dB from
velocity 16 to 127; 1.5 % of a core.

    ./pajupilli -inst conga -seq "on 62 70 wait 0.33 on 62 50 wait 0.17 on 63 95 wait 0.17 on 62 70 wait 0.33 on 64 100 wait 0.17 on 64 90 wait 1"

The triangle and the cowbell (`-inst triangle`, `cowbell`; `src/metalperc.cc`,
`research/triangle_cowbell.md`): General MIDI's 80 (mute triangle), 81 (open) and 56. The
triangle is a 10 mm steel rod, 0.57 m (an 8" triangle), its bending modes as the straight free
bar's (Rossing): one family in its plane, one across it that the corners stiffen (8-18 % higher,
as on a recorded triangle), and the rod's longitudinal modes; struck by a steel beater (a contact of
tens of us) on the bottom side, a little elsewhere each time. The low modes barely radiate: the
shimmer from 1 to 15 kHz, T60 about 3 s. A key 80 (or the hold) is the hand clasping it (T60
0.35 s), and it chokes a ringing triangle; 81 lets go. The cowbell: the partials and decays of a
recorded one (472 Hz with its rough neighbours, the walls at 2-3.7 kHz). Key 56 is the open
stroke of the stick's side on the mouth. Keys 40 + 4 x place + mute (a bell mounted on the kit) and
60 + 4 x place + mute (held in the hand, and turned as it is struck: the top toward the listener,
the mouth tipped up 60 degrees, its 2-4 kHz partials beaming away) give the four main tones, open or
muted, mouth or top: place 0, 1 the mouth with the side of the stick, 2, 3 the top with its tip
(drier, higher); mute 0 .. 3 the lower fingers pressing. With `-play` the cowbell player
(`src/cowbellplan.cc`) chooses each key 56's stroke from the meter, the clave, the kick, the snare's
backbeat and the file's own accents, and prints what it read (`PJ_COWBELL_PLAN=0`: every note the
open stroke, as before).

    ./pajupilli -inst cowbell -seq "on 60 100 wait 0.3 wait 0.3 on 70 80 wait 0.3 on 60 100 wait 0.3 wait 0.3 on 70 80 wait 0.3 on 60 100 wait 0.3 on 70 80 wait 0.3"

(The agogo's partials, `-inst agogo`, now as a recorded pair's too: 3.73 and 5.12 x
the strongest.) Velocity^1.65: about 30 dB from 16 to 127; 0.2 % of a core each.

    ./pajupilli -inst triangle -seq "on 80 70 wait 0.12 on 80 60 wait 0.12 on 81 95 wait 0.25 on 80 70 wait 0.12 on 81 90 wait 1.5"

The scraped, rubbed, rattled and blown ones (`-inst guiro`, `cuica`, `vibraslap`, `pea-whistle`;
`src/scrapers.cc`, `research/scrapers_friction.md`): General MIDI's 73/74 (short, long guiro),
78/79 (mute, open cuica), 58 (vibraslap), 71/72 (short, long whistle). The guiro's stick tip
(2 g, held by a damping hand) is dragged over 20 cm of notches, 5 mm apart at the wide bottom
to 3 mm at the narrow top: it climbs each and drops onto the next, a click train at the
stroke's speed over the spacing, into the gourd's cavity (330 Hz) and shell, and into each
notch's own ring (the wall under it: ~0.9 kHz at the bottom to ~2.4 kHz at the top, each a
little apart), so a stroke glides in pitch. Strokes alternate up and down, in pairs over the
lower notches, then the upper ones (low-low, high-high); soft ones (to 50, `PJ_GUIRO_JOIN`)
are joined (the stick stays on, the next goes on from where it is), harder ones separate: the
stick comes back down out of the air and lands with its own blow (0.1-0.6 m/s) before it
scrapes. A light press skims the ridge tops. A stroke is no faster on the average than 0.8 m/s (the
long one, `PJ_GUIRO_VCAP`) or 0.94 m/s (the short one, `PJ_GUIRO_VCAPSHORT`; 0: no cap), harder above
that (velocity ~105 up) only by a deeper press: faster, the long stroke's clicks met the gourd's air
(330 Hz) at velocity 112, 6-9 dB over its neighbours, and 127 came out 4 dB under 112; now each
stroke at 96, 112, 127 is as loud as or louder than the one before (16 strokes a point). The drum
calibration's guiro rows follow those measurements from velocity 32 up. The cuica's stick, tied to the head's centre, is rubbed by a damp cloth: stick-slip
against the head's modes there (goat skin, the stick's mass on it; the grip grows with the
cloth's speed, as a bow's force must), the thumb gliding the open note up about five semitones,
the mute an octave up and damped. The vibraslap's wire swings the box (22 Hz, dying in about a
second and a half) and its six loose pins rattle against the walls (trimmed 6 dB under the
common level: its rattle is all peaks). The pea whistle is a self-sustained cavity (3.2 kHz, Q 25)
the jet drives and its turbulence seeds, the pea trilling it at 25-40 Hz; the long call (72) is blown as long as
the key is held, at least 0.45 s, at most 6 s, the short one (71) a 0.11 s toot (`PJ_WHISTLE_HOLD=0`: 72 always 0.45 s, as
before 2026-12-05). 23-30 dB from
velocity 16 to 127; under 0.5 % of a core.

    ./pajupilli -inst guiro -seq "on 74 100 wait 0.32 on 73 90 wait 0.16 on 73 90 wait 0.16 on 74 100 wait 0.5"

The hand clap, claves, wood blocks, surdo and bell tree (`-inst hand-clap`, `claves`,
`wood-blocks`, `surdo`, `bell-tree`; `src/clap.cc`, `woodperc.cc`, `surdo.cc`, `belltree.cc`,
`research/clap_claves_surdo.md`): General MIDI's 39 (in the Jazz and Standard kits), 75, 76/77,
GM2's 86/87 (XG's 13/14) and 84.
- The clap: the air cupped between the palms rings as a Helmholtz resonator as the hands close
  (0.75 kHz cupped to 2.2 kHz flat; the soft tissue damps it within a few cycles), each clap the
  fingers' and then the palms' contact, with the escaping air's hiss and the palms' thud. Three
  people (`PJ_CLAP_PEOPLE`), each with their own pair of hands kept from clap to clap: a mass
  closing on the pocket of air, meeting at an angle, the flesh and bones ringing after; tight when
  struck hard (2.5 ms apart, `PJ_CLAP_TIGHT`), loose when soft (12 ms, `PJ_CLAP_LOOSE`); a clap
  within 0.4 s of the last (`PJ_CLAP_PAIR`) flatter and more closed, lower. `PJ_CLAP_HANDS=0`: the
  earlier group, four people drawn afresh each stroke over 20 ms.
- The claves: two rosewood bars, free-free: the held one at 2.45 kHz, the cupped hand under it
  helping its first mode out; the striker 6 % lower and short.
- The wood blocks: their partials as measured on recorded ones (746, 502 Hz). They are struck
  with a stick's tip on top over the cavity, within ±10 % of the block's width and length of the
  same place, each mode by its shape there: the main one alike every time, its neighbours a few
  dB different stroke to stroke. Their output 3.4 dB higher than first set (`PJ_BLOCKS_GAIN`
  0.266; 0.18 before): in the kit their gain at the SoundFonts' level was +9.3 dB, of which the room
  heard only the voice's +6; now the room hears them as the other drums.
- The surdo: a 22" × 55 cm samba drum, built as the toms are, at 62 Hz, struck with a felt
  mallet; the mute (86) is the other hand flat on the head.
- The bell tree: sixteen brass bells from 11 down to 4 kHz, the beater drawn down the stack, a
  harder key a quicker sweep.

26-32 dB from velocity 16 to 127; under 3 % of a core.

    ./pajupilli -inst wood-blocks -seq "on 76 90 wait 0.25 on 76 70 wait 0.25 on 77 90 wait 0.25 on 76 80 wait 0.5"

Each channel's General MIDI program plays on its instrument, or, where that is not built yet,
on the nearest one that is: the harpsichord and clavi fall back to the upright and the
electric grand, guitars to the koto and banjo, cello to the contrabass, string
sections to the synth strings, choirs to the pads. Channel 10's drums go to the percussion
built, every key 35..87 its own model (the piece's kick; the snare under sticks, or brushed for a Brush or Jazz
kit and a jazz group; the hi-hat; six toms; the cymbals; the hand drums and small percussion; the kits and
drum channels: "The kits in a file", above). Each channel
is a pool of its instrument as big as the most notes sounding at once, counting 1.5 s of tail
after each release (`PJ_PLAY_TAIL`; a pad's or a synth effect's 4 s, `PJ_PLAY_PADTAIL`, their releases and echoes being
long; at most 32 voices, `PJ_PLAY_VOICES`; a piano: one voice). The voices' sum is evened to one voice's level as more
join (1/sqrt(n)); `PJ_PAD_SUM=1` lets a pad's voices add as a polysynth's do (a trial, off). A
new note takes the voice released longest ago, so tails ring out; a wind's line keeps to its
player (the voice released last, if its note was within a minor third);
the sustain pedal, volume and expression are followed. A file rings out: rendered on past 3 s after the last event until half a second of the mix is under -90 dBFS, or under -70 dBFS and falling by less than 1 dB (a synthesizer's own floor), at most 20 s more (`PJ_PLAY_RINGOUT`, s; 0: 3 s as before; playing to the device keeps 3 s). Struck and plucked instruments (the
modal percussion, the drum synths) take a key's velocity as the stroke's speed, ~velocity^1.6
(^1.2 for hard bars and the taiko, ^1 for bells): about 30 dB from velocity 16 to 127, as a
General MIDI player's curve (`tools/velcurve.py`). The others' loudness comes mostly from the
breath (live: the dynamics knob and the pad), so a file's velocity also sets each note's level:
the median curve of TiMidity++ with FluidR3, 33 log10(v/127) dB, less what the instrument's
physics already gives, measured per instrument (`tools/velcurve.py -emit`,
`src/velgain_data.h`; 0 dB at velocity 90, at most +6 dB; `PJ_NOVELGAIN` turns it off). A
wind or a synth gets it as its voice's gain (a slur moves there in 60 ms); one voice that
sounds every key (the electric grand, the plucks) gets the stroke that sounds that loud instead. A
file played hot throughout (its median velocity over 96: a sequencer's default) is scaled
down together until the median is 96 (`PJ_PLAY_VELMEDIAN`). On the drums what stands over
the median keeps its height, up to 127 (`PJ_PLAY_VELMEDIAN_ACCENTS` 0: scaled alike). Playing starts once 10 s are rendered
(`PJ_PLAY_LEAD`, s), and should the rendering fall behind (a song heavier than real time), it
waits for 10 s again, never longer. While playing it prints the bar and the time heard every 5 s
(`bar 3, 0:05`, `bar 5, 0:10` ...; what the audio device still holds taken off), so a muddy or otherwise
bad moment can be named (`PJ_PLAY_TICK`, s; 0 for none); writing a file, its progress says the same of
the place rendered (`rendering 40 % (bar 5, 0:11)`). The bar is the score's: the song's clock (the
articulation's and the director's timing in it) mapped to the file's ticks by its events, counted through
its time signatures, an upbeat written as its own shorter first bar numbered 0. An organ's registration changes are printed as
they come, at their bar and time: the stops put in (`+`) and taken off (`-`), and the registration in force
where the playing starts, whole (`bar 12, 0:24  organ: + subbass16; - principalbass16, posaune16`). A singer's words are
printed a line at a time, 3 s before they are heard (`PJ_PLAY_WORDS`, s; 0: none; `src/singwords.h`): `Singing: Fremd bin ich
eingezogen,`. A line ends at a rest, a comma or a full stop, or when it is long; where only some of the singers
have it, it says whose it is (`Singing (soprano): ...`). A file is scaled to
its peak, a stream passes a soft knee over 0.9. Schubert's piano (8 min) renders at about
3× real time. The parts render side by side on up to 16 threads (`PJ_PLAY_THREADS`; the synth
circuits together, as they share a board) and mix in their usual order, so the result is the
same as on one thread, bit for bit: *Good Bait* (a trio with the brushed kit, 6 min) renders in
124 s instead of 278 s. The heaviest part (most often the piano's pool of voices) still sets
the pace.

## An orchestra tunes

`./pajupilli -tuneup -o tuning.wav`: a symphony orchestra tunes before it plays (`src/tuneup.h`, `src/tuneup.cc`), some 50
players, each a model of its own, in a concert hall: the oboe's A alone, the woodwinds; the oboe again, the brass; the oboe a third
time, held until every string player has the A: the concertmaster takes it and holds it for the others, the low strings and then all
of them tune the A string to it, and from the A their other strings, two neighbouring open strings under one
bow, one of them drawn into the pure fifth. Everybody begins a little off (the winds by about 9 cents, the A strings 8, the other
strings 12, by chance), listens, and turns towards the pitch, at times past it. The bow is light and over the
fingerboard's end; nobody shakes a note; the double basses tune by their natural harmonics.

`-tuneup form=together,secs=12,seed=3` (words by commas, any of them):

| Word | Usual | What |
|---|---|---|
| `form` | `ritual` | `together`: the oboe, then everybody at once, for a short scene. `widen`: for what widens: a flute's A alone, then the strings further and further out on both sides, in their fifths, octaves and harmonics; `narrow`: that process the other way round, until the A is alone (14 s, three seeds: of the spectrum 1.9 octaves are filled with the A alone, 3 to 4.4 at the wide end) |
| `secs` | 45 | 8 to 300; filled, not stretched: the players keep a person's pace. The hall rings 2.5 s more |
| `size` | 1 | the strings' number x this (8 7 5 5 4), up to 2.5 |
| `players` | all | `strings`, `woodwinds+brass` ... (the oboe always gives its A) |
| `detune` | 1 | the first errors x this; 0: in tune from the start |
| `stir` | 0.35 | how many winds try a soft note again under the strings, 0 to 1 |
| `seed` | 1 | another evening |
| `room` | `concert` | as `-room`'s |

`-pitch 442` moves the A. `-tuneup_plan FILE` writes who plays what and when as a table, for a picture to follow (alone it
renders nothing). In the program: `planTuneup`, `renderTuneup`. The first time after a build the winds learn their notes,
about two minutes on three cores; then 45 s take about 80 s on one core and 35 s on three.

Known limit: no bass clarinet (its model's A2 is 29 cents sharp).
`PJ_TUNEUP_THREADS` (3), `PJ_TUNEUP_TASTO` (1.3: how far towards the fingerboard; 0 the usual place), `PJ_TUNEUP_ONLY` (one player, by its number in
the plan), `PJ_TUNEUP_LOG`.

## Offline

    ./pajupilli -note 69 -o a4.wav   # one note, prints its pitch
    ./pajupilli -demo -o demo.wav    # a scale and a phrase
    ./pajupilli -cal                 # what the player learns at startup (cached in ~/.cache/pajupilli)
    ./pajupilli -imp 69              # passive resonances of a fingering (PJ_IMPHOLES: any fingering)
    PJ_TRYFINGER="69=xxxoooo:2" ./pajupilli -inst NAME -note 69   # a key played with any fingering (and resonance), calibrated
    #   (the sounding key; PJ_TRYDUMP=DIR / PJ_HELDDUMP=DIR write each calibration trial's sound)
    ./pajupilli -slur 71 72 -dyn 0.2 # slur into a note; pitch and level wobble
    ./pajupilli -ramp 60             # register map: the breath swept x0.25 .. x3 and back
    tools/velcurve.py drums          # velocity curves (A-weighted) of every GM drum key, against TiMidity++
    tools/velcurve.py programs       # ... of every GM program
    tools/velcurve.py -emit          # the -play velocity gains (src/velgain_data.h)
    tools/tmm.py -inst alto 69   # the transfer-matrix reference
    tools/fitgrid.py             # the waveguide against it, every instrument and fingering
    make test                    # ~30 s of checks

The player: lungs → trachea → glottis (throat valve) → mouth → tongue → lips → jet.
Vibrato comes from the lungs (chosen by ear); `PJ_VIBTHROAT=0..1` moves it to the throat;
a soft key gives an "h" breath attack, the glottis opening from a slit.

Blowing technique without a knob: `PJ_WANDER` (0 machine-steady, 1 natural, 2 unsteady:
slow drift of breath support, jet aim and lips, and attacks that vary), `PJ_AIR` (the
Air knob's start value), `PJ_EDGE` (edge hiss level).

Every model idea is an environment variable (`PJ_*`, see `src/flute.cc` and
`src/player.cc`), e.g. `PJ_BREATH=0.03 ./pajupilli -live`.

## Status

- Geometry and air as measured (PLAN step 2): air at 30 °C, humid, exhaled (c = 349.5 m/s);
  Dubos' negative series length on the closed holes; the grid placed on the embouchure; the
  open foot a lumped unflanged end.
- The jet (PLAN step 3) is dispersive (short disturbances convect faster) and limits its
  own growth instead of clipping, so the registers behave like a flute's: the fundamental
  from the threshold up to ~x2.5 of the normal breath, the octave only above that, back down
  at a lower breath; soft breath no longer jumps up an octave. The face and lips load the
  window more as the pitch rises (Dickens 2007).
- Calibration stays inside a player's ranges (Coltman's lip coverage ±1.5 mm, breath
  ×0.85–1.25, jet length +20 / −30 %) and logs the rest as the model's error: C4–C#6 within
  ±2 cents on every instrument with normal breath; the third octave within ~±10 cents except
  the flute's F#6 (+11) and G#6 (+15) (2026-12-05, `-cal`: C7 +1 on its new fingering, the alto's D#6 +1, the
  piccolo within 6 c, the bass within 7); a few third-octave notes need more breath (flagged).
- Known: the dynamic range is still small (C4 pp → ff: 3 dB) and the low register's odd
  harmonics are now weak (PLAN step 4); faint octave islands remain at ~x0.3 of the breath.
- Key clicks: a closing pad accelerates into its seat; in the last fraction of a
  millimetre the trapped air goes into the bore (a pop pitched by the tube),
  plus a small mechanical tick. The pad then sinks into its felt and springs back: a
  low thud (~400 Hz) into the tube, both ways; a held pad lifting off gives a small suction.
  Keys moving together start 0..3 ms apart. At rest the player holds G (left hand down).
  `PJ_PADPUMP` (0.25), `PJ_KEYCLICK` (1), `PJ_THUD` (1), `PJ_RELEASE` (1) and
  `PJ_KEYSPREAD` (3 ms) set them.
  The Boehm flutes' keys sound by their size (`PJ_KEYMASS`, 1; 0: before 2026-12-24): the piccolo's light ones nearly
  silent, the alto's and the bass's heavier, lower and longer ringing (in a soft run the ticks lie about 58, 23 and 25 dB
  under the notes; their modes and the thud's as 1 / size); the concert flute's as they were.
- Trills on the D and D# trill keys (1st and 2nd): hold one note of a pair and alternate
  the other over it fast, either way round (each key event within 0.12 s of the last one of
  the pair, `PJ_TRILLFAST`; the first alternation is still played with real fingerings, so
  slow passages and scales never use the trill keys). The fingers stay on the lower note
  and the upper one sounds through the key(s), printed as it happens:

  | Trill (written) | Keys | Printed |
  |---|---|---|
  | C5-D5 | D | `trill-c5-d5` |
  | C#5-D5 | D | `trill-cis5-d5` |
  | C#5-D#5 | D# | `trill-cis5-dis5` |
  | B5-C#6 | D | `trill-b5-cis6` |
  | C6-D6 | D# | `trill-c6-d6` |
  | C#6-D6 | D | `trill-cis6-d6` |
  | C#6-D#6 | both (not on the piccolo) | `trill-cis6-dis6` |
  | D6-Eb6 | both | `trill-d6-dis6` |
  | A6-Bb6 | both | `trill-a6-ais6` |

  In the D6-Eb6 and A6-Bb6 trills the upper note keeps the lower note's embouchure (with
  its own, the flute's Eb6 fell an octave). B6 uses the D trill key as a vent (with the eleventh key
  down, 0 cents; with the D# trill key +21); C7 is best with neither. On the flute the upper notes are within 10 cents; C#-D and C#-D# are sharp on their keys,
  so the player covers more for them (`PJ_TRILLCOVER` 0 turns that off).
  On a trill key the player listens and tunes with the lips, not the fingers: the coverage
  moves until the note is in tune (time constant 50 ms, `PJ_TRILLTUNE`; 0 = off), and the
  correction is kept for the next time. A note held on the key for 0.3 s prints
  `trill-c5-d5: held, lips +x c`. Held trill notes end within 3 cents (piccolo top: 7).
- Not yet: the look-ahead expressive mode, other trills, harmonics, multiphonics,
- Other woodwinds (`./pajupilli -inst NAME -cal` per note; `make test` checks the shares):

  | Instrument | Notes that sound in tune (calibrated, within ~10 c) | Off or silent |
  |---|---|---|
  | pan flute | all 49 (C3–C7, with the bass pipes), within 2 c | — |
  | ocarina | 21 / 21, within 2 c | — |
  | recorders (soprano, alto, tenor, bass) | all 27 each (two octaves and a tone) | 12 of 1056 notes of fast runs and leaps miss their register: a leap of a ninth up into it (alto G5–E6, tenor D5–B5, bass G4–E5), a slurred leap of an octave and more down at eight notes a second, once tenor C6–B5 |
  | shakuhachi | 29 / 32 (D4–A6) | F4 -25 c, D5 +12 c (2026-12-05); (D#4 -62 c and E5 +16 c before 2026-12-03; now E4's half-hole meri and the lowest hole shaded, within 5 c); D6 +29 c is its own pitch (lips at rest) |
  | clarinet | 44 / 45 (D3–A#6 sounding), none silent | A#5 +23 c (2026-12-13: learned slurred into from above, on breath x1.30, dynamics 0.50–0.65, +1 c alone); the altissimo (B5–A#6 sounding, 2026-12-13) on the player's vocal tract, within 3 c (G#6 +10 c after a note a fifth under it) |
  | saxophones | soprano 32 / 32, alto 32 / 32, tenor 33 / 33, baritone 29 / 33 before its lower joint was lengthened (the alto scaled x2) | soprano and alto all within 10 c; baritone E4 +17 (sounding pitches, 2026-12-05); the baritone's bottom on a lengthened lower joint (`PJ_BARI_JOINT`, 2026-12-13): C#2–F2 played +1..+6 c from v30 to v110 (C#2 +16, D2 +10 before; the bore itself stood +15 c there), none in its octave, their starts practised again on it, speaking in 50–116 ms (C#2 200–260 ms, D#2 soft over 600 ms before) but D#2 at v30/v40 (129 ms); the palm keys and the alto's F6, F#6 voiced (2026-12-13): the vocal tract tuned to the note, within 5 c (the alto's F6 soft -7 c); the soprano's F#6 not found |
  | oboe | 32 / 32 (Bb3–F6), within 10 c (2026-12-05; D6–F6 2026-12-13, within 1 c, D#6 at v20 -18 c) | Bb3 +10 c at the lips' limit (x0.50) |
  | bassoon | 32 / 32 (Bb1–F4), all within 7 c (2026-12-04) | E4 and F4 on the upper vent over E3 and F3; F4 and Eb4 on firmer lips and x2.0 breath (the calibration's last resort in a reed's top octave) and 4.5–6 dB louder than their neighbours; A3 and A#3 on new vents (2026-12-05: in tune at every velocity, dynamics 0.20-0.50 and 0.25-0.50; C4 calibrates 0.15-0.75 now); F#4 up fold down an octave (on firm lips F#4 held alone but broke in a piece) |
  | duduk | 17 / 17, within 6 c | — |
  | shawm | 12 / 13 (D4–D5) on the smooth bore (2026-12-03; 2026-12-05: D#4 -13 c, the rest within 9) | D4 at the lips' limit (x0.50), +9 c; C5 (cross fingering 1 _ 3 4) holds only at dynamics 0.50; holes 1 and 2 only 12 mm apart; the second register is open |
  | shehnai | 20 / 20 (C4–G5), 19 within 10 c (2026-12-03) | C4 +44 c; D#4 (shaded) speaks with a weak fundamental (its octave ~22 dB stronger) |

  | trumpet | 34 / 34 (E3–C#6) within 1 c after calibration; held notes steady | soft notes stop near mf (softer, they fall into a flat regime); low notes ~20 dB softer than high |
  | muted-trumpet | 33 / 33 (E3–C6) within 1 c | (as the trumpet) |
  | trombone | 42 / 42 within 2 c, wide dynamics on most | the shaded high notes (A♭4–E5) hold a narrower range |
  | tuba | 38 / 38, 3 over 10 c (G#1 +14, A1 −21, A#1 −17 c, 2026-12-05) | E1–E♭2 hold only near mf |
  | horn | 37 / 37 (C3–F5 within ~10 c on `-scale`; held notes steady within 2 c and a few % in level; notes speak in 30–60 ms; legato scale ~10 ms per change more than 6 dB down) | F#2 +23, G2 −17, A#2 −19, B2 −16 c (`-cal`, 2026-12-05; C#4 and D4 now within 10); many notes hold only a narrow dynamic range (loudest often 0.5); a slur down to G3 from C4 or D4 lands ~55 c flat; slurs crossing partials with valves in the low register (F3→G3, A3↔Bb3) dip for 20–65 ms |

  The designs' passive resonances are within a few cents of their notes (rms 0–10 c on the
  core fingerings; the saxophones and oboe 16–48 c, their octaves stretched: the mouthpiece's
  volume is not a lumped volume at high frequencies); the players' lips take up the rest.
  whistle tones.
