# One violin, a few, or a section: reading a solo bowed part

General MIDI gives a file four solo bowed programs (40 violin, 41 viola, 42 cello, 43 contrabass;
110 fiddle) and four ensemble programs (48-51: two string ensembles, synth strings). A file's
"violin" track is often not one violin: orchestral files put the whole first-violin section on
program 40, string quartets put four soloists there, and chordal pads are written on it because
it sounded fuller in a SoundFont. Until 2026-12-03 pajupilli played every such part with one
instrument, one voice, notes struck together on separate strings each with its own bow: a four-
note chord sustained on four strings, which no bow does, and two keys on one string losing the
lower (weaknesses.md 2.5). The director now reads each part once, before playing, and chooses
(src/director.cc `bowedVoices`, printed by -play, `PJ_SOLO_STRINGS=one|few|section|auto`):

- **one**: the instrument, its chords played as a player plays them (double stops, broken chords,
  notes moved or left out: `planBowedChords`);
- **few**: 2-4 players of that instrument, each its own build and habits, dividing the part
  (divisi, desks), each line at the one instrument's level;
- **section**: the part's own section (12 violins, 6 violas, 4 cellos, 3 double basses; the
  fiddle as violins), dividing as the string orchestra's sections do (src/stringsect.cc).

## What a bow and a left hand can do

**Two strings, one bow.** The bow's hair is flat; tilted between two adjacent strings it bows
both at one speed, one contact distance and nearly one force, the weight shared by the arm's
level (Galamian 1962, ch. 2, "double stops": the arm's level chooses the plane, the weight is
shifted between the two strings by small changes of that level; Flesch 1924/1939 vol. 1,
"double stopping"). Only adjacent strings can be bowed together. Both notes go into one bridge
and one body. The hair is compliant: each string's stick-slip pushes the hair, which the other
string feels as its own bowing speed changing (Pitteroff & Woodhouse 1998, part II on the bow
hair's compliance; Schelleng 1973 on the bow's force and speed limits, which now bound the pair
together: the slower string's limits narrow the shared choice).

**Three and four strings.** The bridge's arch lets three strings be bowed together only under
strong pressure near the frog, briefly (a "crushed" triple stop, loud and short). Four never sound
together: they are broken. The modern standard (Galamian; Flesch) is 2+2: the lower two on the
beat or just before it, then the upper two held for the note's value; at soft dynamics and slow
tempo a chord is rolled (arpeggiated) from the bottom, each pair overlapping, the top held.
Baroque practice rolled more and broke later (Leopold Mozart 1756, ch. 8). The lower notes are
let go as the bow leaves their strings: they ring on in the body a moment (open strings longer).

**The hand.** Each note of a chord must be on its own string, the strings consecutive, the notes
ascending across the strings. The fingers stopping them must be in one hand's frame: roughly a
fourth to a fifth between the first and fourth finger in the low positions on the violin
(Galamian; the violin's string length 328 mm), less in high positions where the semitones are
shorter in mm, so the stretch is measured in millimetres, not semitones (src/stops.cc: 110 mm
violin and fiddle, 120 mm viola, 135 mm cello, 130 mm double bass; the cello and the bass reach
far less in semitones, their strings being long). Open strings need no finger and are welcome
(they ring). Fifths are stopped by one finger across two strings (a "flattened" finger), which
the span rule allows as zero stretch. A note below the instrument's lowest string, two notes on
one string, or a stretch past the hand are not playable: an orchestrator writes them only for a
section, marked divisi (Adler 2002, ch. 3 "double, triple and quadruple stops"; Piston 1955,
"Strings").

## What a section part looks like

Orchestration texts agree on what tells divisi from double stops (Adler 2002 ch. 3-4; Piston
1955; Rimsky-Korsakov 1913 ch. 2, Del Mar 1981 on divisi practice):

- **Independent lines.** Two voices moving in different rhythms (one held while the other moves,
  or entering apart) are two desks; a soloist's second voice is occasional (a drone, a note held
  under a turn), not a line through the part.
- **Unisons.** Two notes of one pitch at once, or a note struck again while held, is two players.
- **Unstoppable chords.** Chords the hand cannot stop (below the open strings, two notes on one
  string, too wide) are divisi.
- **Many notes at once.** Five or more is beyond any one instrument.
- **Held chords.** Long sustained three- and four-note chords (a pad) are a section's sound: a
  soloist can only break them.
- **The name.** "Violins", "Vln. I", "Strings", "tutti", "div." say a section; "Solo violin",
  "Fiddle" say one; a numbered part ("Violin I", "2nd violins") is an orchestral desk.
- **The setting.** A fiddle in a string band, jazz violin, a string quartet (two to five bowed
  parts and nothing else) are soloists; an orchestral file (winds, brass, timpani, harp around
  it) leans to a section.

## The rules, in order (src/director.cc `bowedVoices`)

Measured from the part (onsets within 30 ms one chord; a note held from before counts as another
voice when they overlap for more than 0.12 s and half the shorter note, bassVoices' measure):

1. No notes together: **one** (the part plays exactly as before, bit for bit).
2. Five or more at once: **section**.
3. Chords of three or four in 15 % of the onsets or more, held 0.8 s or longer (median): a pad:
   **section**, or **few** when the part is a soloist's by name, style or setting.
4. Unisons in 2 % of the notes or more: **few**.
5. Lines (another voice held under a new note) in 5 % of the onsets or more, and fewer than 80 %
   of them stoppable: **few**.
6. Lines in 15 % of the onsets or more (30 % for a part named solo, or a fiddle): **few**.
7. Under 75 % of the chords stoppable: **section** if the part leans to a section and has chords
   of three in 10 % of the onsets, else **few**.
8. A section's name, or an orchestral setting with a numbered part or three bowed parts, and
   notes together in 5 % of the onsets: **section** (orchestral, chords of three) or **few**.
9. Otherwise **one**, its chords played as double stops.

A few is the number of voices sounding together in 95 % of the chords, 2 to 4.

## Playing the one instrument's chords (`planBowedChords`; BowPlayer)

- Two notes stoppable together: a double stop, the strings chosen by the hand (lowest position,
  least stretch, open strings welcome). The bow is shared: one speed (the mean of the two notes'
  dynamics, each string keeping its by-ear evenness), one distance (the geometric mean), the arm's
  tilt wandering (0.5 s, 6 %) and a fixed weighting per stop (12 %, the upper or lower by key) to
  shift the balance; the second string lands up to 12 ms late (4 ms typical), as the bow settles
  into the plane. The hair between them is a spring and a mass per contact (its stiffness from
  the hair ribbon's area and length, Q 5): each string feels the others' friction.
- Three or four: broken 2+2 (the lower pair 70 ms at ff, 90 ms mf, 120 ms p, ±15 %, at most 40 %
  of the chord), the top two joining under the bow, the lower let go 12 ms after; three loud and
  short (v ≥ 96, ≤ 0.5 s) crushed: all three, the lowest let go after the moment; four soft and
  long (v < 64, ≥ 0.6 s) rolled from the bottom, 50 ms a note.
- A chord not stoppable: a note moved by an octave (the lowest first), else an inner note left
  out (a doubled pitch class first); counted in the part's compass line at the end.
- A note against a held one (another voice): joined under the bow when stoppable together.

Each player in **few** and **section** plays one key: their double stops are off.

## Numbers (2026-12-03, PJ_ARCO_VIB=0 PJ_ARCO_TREMOR=0)

Double stops against the same notes alone (two harmonics' level, the pitch):

| | level in the stop | pitch |
|---|---|---|
| violin D4+F#4 | +4.5, -0.2 dB | +5.0, +4.2 c |
| violin A4+C5 | -0.1, +0.5 dB | +3.8, +0.5 c |
| viola C4+E4 | -0.7, +1.2 dB | -2.9, +7.0 c (E4 +7.0 alone) |
| cello C3+E3 | 0.0, -0.1 dB | +1.2, +4.1 c |
| cello G2+E3 | +0.3, -1.6 dB | +4.7, -0.2 c |

The four-note G major chord (G3 D4 B4 G5) leaves B4 and G5; G3 and D4 fall 45 dB under. A double
stop costs 1.06 times one note (781-813 ns a sample, 4 % of a core). A stopped note in unison
with an open string not in the chord (G4+E5: E5 on the A string, the E string free) is pulled
down by the open string's sympathetic coupling: -9 dB with the tremor and vibrato off, -4 dB with
them on; a known trait of the model (src/bassinst.cc: the tremor exists so a note never sits on an
open string's overtone), here met in a fingering a player has no other choice for.

## Winds and choir: the plan (not built)

The same decision belongs to every "solo" program a file may use for a section.

- **Winds** (flute, oboe, clarinet, bassoon, horn, trumpet, trombone, saxophones): one player
  plays one note. Notes together are always more players (a2, a3: "1.2." on one staff). The
  director reads: chords → as many players as the 95 % chord size (2-3, an orchestra's desk; 4 for
  horns); unisons → a2 (two players on one line, their tuning and timing apart: a few cents, 10-20
  ms); a part named "Flutes", "Horns 1-2", "a2" → that many. Today the winds already split chords
  among identical copies (Ensemble's voices); the work is to give each its own build and habits
  (vary, as the string seats), seat them, and print the decision. Multiphonics are not a reading
  of chords (they are asked for by name).
- **Choir** (GM 52-54 and the lead singer): a "voice" part with chords is a choir section
  (SATB); one line with a name "Solo", "Soprano solo", or a lyric track is one singer; unisons
  or a line named "Sopranos" are a section of 4-8 singers, each its own voice (formants a few
  percent apart, vibrato rate 5-6.5 Hz each, onsets within 30 ms). The lead singer's own decision
  (one voice) stays; a backing-vocals track with chords becomes 2-4 singers, one a line.
  **Built 2026-12-04 for the lead singer's own part** (`src/midifile.cc`, `JazzSinger::follow`): the lead keeps the
  top of the notes begun together, each lower line a harmony singer of its own voice, on the lead's syllables and play,
  tuned by ear against the lead, 3 dB under it (`PJ_SINGER_HARMONY` 3, `PJ_SINGER_HARMONY_DB` -3). Not yet: lines
  that do not begin together (a held note under a moving one), a track named "Backing vocals", the winds.
- Both reuse `bowedVoices`' reading (the part's onsets, lines, unisons, name, setting), with the
  stoppability rule replaced by the instrument's own: none for a wind or a voice (any chord is
  several players).

## Sources

- Galamian, I. (1962). *Principles of Violin Playing and Teaching*. Prentice-Hall. (Ch. 2: the
  bow's levels, double stops and chords; the left hand's frame.)
- Flesch, C. (1924/1930). *The Art of Violin Playing*, vol. 1 (technique: double stopping, chord
  breaking) and vol. 2. Carl Fischer.
- Mozart, L. (1756). *Versuch einer gründlichen Violinschule*, ch. 8 (chords and their breaking).
- Adler, S. (2002). *The Study of Orchestration*, 3rd ed. Norton. (Ch. 3-4: double, triple and
  quadruple stops per instrument; divisi.)
- Piston, W. (1955). *Orchestration*. Norton. (The strings: chords, divisi.)
- Rimsky-Korsakov, N. (1913). *Principles of Orchestration*, ch. 2.
- Del Mar, N. (1981). *Anatomy of the Orchestra*. Faber. (Divisi practice, desks.)
- Schelleng, J. C. (1973). The bowed string and the player. *J. Acoust. Soc. Am.* 53(1), 26-41.
- Pitteroff, R., & Woodhouse, J. (1998). Mechanics of the contact area between a violin bow and a
  string, parts I-III. *Acustica / Acta Acustica* 84, 543-562, 744-757, 929-946.
