# Phrasing in every instrument

The owner, 2026-12-04: "There may need to be more focus on phrasing -- in all instruments." With it
three notes (below, kept as given): the four mechanics of a flowing phrase; the violin and the
piano as the two ends of the physics; and one note for each General MIDI program.

Section 1 is what pajupilli does today against the four mechanics; section 2 the work, in order;
section 3 each program's note against what its player does (the audit); section 4 the owner's
notes as given.

## 1. The four mechanics, today

The director (`src/director.cc`, Director.md) reads a file with no performance of its own
(quantized, flat velocities, few tempo events) and gives every part its intentions: struck and
plucked parts through their key velocity, winds and bows through a level curve. A file with its
own performance keeps it; then only the vibrato, the phrase ends and the volume lines
(VolumeLines.md) are planned, and the winds read their own lines (`PJ_WIND_SELF`).

| Mechanic | What exists | What is missing |
|---|---|---|
| 1. The focal point | each phrase's arc to its climax (Hairpins.md 2.2); the line's goal weighed by height, length, strong beat, dissonance (`src/volumeline.cc`); a struck dissonance leaned on and its resolution eased, softer and lifted (`PJ_DIRECTOR_HARMONY`); the sigh (appoggiatura) slurred into its resolution; the vibrato widest at the climax | the climax is the melody's highest note in the director's arc (the lines weigh more) |
| 2. Across the bar line | syncopations accented; the horns' and voices' eighths: off-beats accented, downbeats ghosted (jazz, `planLineWeight`); dance meters | every note takes an accent from its metric weight: beat 1 always the fullest, also inside a run, where it boxes the line by the bar; nothing leans a run of short notes onward into the longer note it goes to (anacrusis to thesis) |
| 3. Agogic and rubato | the tempo map rewritten once for all: fermatas, the breath before the piece's climax (+8 % for half a beat), the final ritardando; notes inégales, trills | no rubato inside a phrase: nothing moves forward into a crest, lingers on it and pays the time back after; no agogic weight on a phrase's chief note |
| 4. The space between notes | the phrase-end taper and breath; joins (slurred, semi-slurred, tongued); fused phrases and breaths at syntax (Phrases.md); a long note's swell; the bowed and blown notes' continuous level | on a decaying instrument (piano, plucked, mallets) the next note of a line is struck as hard as written whatever is left of the last: no match of the new attack to the old tail; (a chord's notes alike: voiced since 2.1, `src/voicing.h`) |

## 2. The work

Six pieces, in the order they are built (2.0 first). Each has its own `PJ_` knob (off restores what is played
today), a test in `tools/test.py`, and a listening pair naming the instrument, the change and the
seconds. Where the director stays out (a file with its own performance), a piece that only refines
what the file already does (voicing, the tail) still acts, gently; one that would overwrite the
file's own timing (rubato) does not.

### 2.0 The velocity of a continuous instrument

The owner, 2026-12-04: "a traditional main failure mode for MIDI instruments was to use key
velocity for violins, saxophones, flutes, choirs, oboes, accordions and others as the phrasing
method, while these instruments are continuously phrased and more human voice like -- one of the
main questions is how, or if at all, or minimally, to integrate the velocity numbers."

**What a velocity does in the players today** (a held note at velocity 40 and 100, K-weighted:
the first 150 ms, and the body at 0.8-1.6 s; scratchpad `velbody.py`):

| | the attack | the body | |
|---|---|---|---|
| Violin, viola, cello, fiddle, string section | +8..+14 dB | +7..+12 dB | the whole note a fader step |
| Choir, voice oohs | +12..+16 | +11..+14 | |
| Accordion, bandoneon, reed organ, harmonica | +7..+12 | +9..+10 | |
| Horn, trombone, clarinet, trumpet | +4..+7 | +3..+6 | |
| Flute, oboe, saxophones, shakuhachi, recorder | +1..+3 | +0.3..+2 | (their own breath curve, flatter) |
| Synth lead, pads, synth strings | +2.5 | +2..+3 | |

The attack stands no higher over the body at 100 than at 40 (-4..+4 dB both ways): in the players
**velocity is a fader for the whole note**, not an attack. That is the classic failure, inside each
player. What stands between it and the music:

1. A quantized, flat file (the director acts): the velocities are flat; the level is the
   director's line; the key velocity carries only the accent (x(1 + 0.12 accent) when lined).
2. A performed file with no level rides (the winds' and strings' own reading, `src/velline.h`):
   the velocities are split into a line (into the level, gliding through bound notes) and accents
   (the key at the part's median plus the accent). Good, but the accent still goes through the
   player's velocity, so it raises the **whole** note (a string's 20-step accent: ~4 dB for the
   note's whole length) besides the 3 dB bump that dies in 150 ms (`PJ_LINE_ACCENT`).
3. A performed file **with its own rides** (CC 11, CC 7 moving: the orchestral files): the ride is
   the line (`rideLined`), but every key velocity goes to the player raw, so each note is a fader
   step on top of the ride: 11-14 dB from 40 to 100 on the strings and choir. The failure, whole.
4. `-seq`, `-inst` and live input: raw.

**The rule proposed:**

- On an instrument that holds its tone (`holdsTone`: bows, winds, voices, free reeds, held synths)
  the velocity is **how the note is begun**: the tongue's hardness, the bow's bite, the consonant,
  the bellows' push; and a bump that dies back to the line within 100-200 ms. It is not the level
  of the note's body.
- The body follows the line, in this order: the file's breath (CC 2) or its rides (CC 11, CC 7,
  CC 1 where it is a dynamics ride), else the line read from the velocities themselves (velline:
  their smoothed contour over a phrase, never one note), else the director's plan.
- What velocity leaves in the body: a small part, ~10-15 % of the dB the player's curve would give
  (a string's 40 -> 100: 1-2 dB, not 12), so a strongly asked note still sits a little higher.
- Read against the part's own local level (its running median over a phrase), not as absolute
  numbers: a file made for a sampler where velocity picks the attack layer has its own centre.
- A short note (under ~0.25 s: a staccato, a run's note) is mostly its attack: there the
  velocity may move the level more, blended by the note's length to the full curve at ~0.1 s.
- Unchanged: the struck and plucked instruments (velocity is the blow), the organs (no velocity),
  the slap and fretless basses and the brass section (their own reasons, `velocityAsGain`).

**What the velocities carry, judged first** (the owner, 2026-12-04: "it could also relate to what
kind of information there is on the midi file -- perhaps all notes are constant velocity, or in a
velocity that does not make so much sense to the chosen phrasing"). Before any velocity is
believed, each part's are read for what they are (`judgeVelocities`, `src/velline.h`; logged with
`PJ_VEL_LOG=1`), and believed by that: the line by one share, the accents by another, the rest
left to the director's plan (the volume lines).

| Kind | How it is told | Line | Accents |
|---|---|---|---|
| constant | under 0.8 dB of spread | 0 | 0 |
| terraced (a notation program's p, mf, f) | 75 % of the notes repeat the last value, or 50 % with a slow, joined line | 1 | 1 (a note over its terrace: a written sf or >) |
| metric (a sequencer's beat accents) | the place in the bar explains 55 % of it, little slow | 0.3 | 0.25 |
| jitter (a humanizer) | under 4 dB, no note near the last beyond chance, following nothing | 0 | 0 |
| performed | the notes join into a line beyond chance, or they follow the music (the line's height, the long notes, tapered phrase ends) | 0.6 .. 1 | 0.5 .. 1 |
| unrelated (velocities made for something else) | varied, neither joined nor following | 0.5 | 0.3 |

Chance: over n notes a correlation of noise stays within ~2.5/sqrt(n). On 200 draws of a ±12
humanizer over a 16-bar tune, 96 % read as jitter, 2 % performed, 2 % unrelated.

On the files at hand: the string quartet, the Rachmaninov concerto's orchestra and most Bach
cantata parts **constant** (their phrasing is then the director's alone); the Lucarelli symphony's
and the Bach trio sonata's **terraced**; the jazz and blues piano files, the concerto's piano and
`walking.mid` **performed**; one blues part **metric**. Over all 55 files in the owner's folder (275 parts of 8 notes or more):
139 constant, 102 terraced, 31 performed, 2 jitter, 1 metric: most files carry either nothing or
a notation program's markings, and the phrasing there is the director's.

Built (2026-12-04), each with a knob:

- `PJ_VELINFO` (1): the velocities' line and accents believed by their kind, in the winds' and the
  held parts' own reading of a played file. 0: all believed as before.
- `PJ_VELRIDE` (1): a held part whose level the file rides itself (CC 11, CC 7 moving) plays its
  keys at the part's middle velocity, plus its line as believed (`PJ_VELRIDE_LINE`, 1: a terraced
  part's p and f kept whole: they change only at sections) and its accents as believed, not each
  note a fader step over the ride. 0: every key as written.
- A file the director reads whole (velocities flat: three values at most) has its held parts'
  values judged as well: a sequencer's three-value beat pattern is not played as a fader step at
  every key (it made the director act and went to the players raw).
- Heard as numbers (a 16-bar tune, 47 notes; each note's level against its neighbours', against
  the file's velocity against its neighbours'): a ±12 humanizer on the clarinet 0.77 dB of sound a
  velocity-dB before, -0.10 after (r 0.18 -> -0.02); on the violin 0.28 -> -0.37 (r 0.11 -> -0.13,
  within chance); a beat pattern on the cello 0.69 -> 0.23 (r 0.61 -> 0.30), as designed (0.3).
- **The attack and the body** (built 2026-12-04; `Direction::bodyVel`, PJ_VELBODY 0.12, PJ_VELBODY_HOLD
  0.04 s, PJ_VELBODY_TAU 0.1 s; -1: every key as a fader step, as before). A held part's accent (the
  velocity over its line, as believed) is the attack's: the note begins at the key's velocity, held
  40 ms, then let go to its body's within ~0.1 s, where the body keeps 12 % of the accent (an eighth or
  shorter keeps all of it, a quarter or longer 12 %). Each player lets go the way its instrument does:
  the voice's velocity gain (every one-voice-a-note instrument: src/ensemble.cc); the bow's speed and
  contact point (BowPlayer, the bite and the stroke's start still the key's); the wind players' air
  (WindPlayer::armBody: flutes, reeds, brass); the singers' lungs past their onset (SingerPlayer); the
  accordion's arm (AccordionPlayer); the harmonica's breath per held key; the string section's and the
  choir's seats (their per-key accent dealt with the key, Ensemble::drive), the brass section's seats
  (a voiced note: the top key's accent).
  Measured (a line at 64, four written accents at 100, 1.5 s notes, dry; accented notes over the
  others, dB; before -> after):

  | | attack (first 0.15 s) | body (0.45-1.3 s) |
  |---|---|---|
  | violin | +4.0 -> +3.3 | +5.7 -> +0.3 |
  | cello | +4.6 -> +4.9 | +8.1 -> +2.0 |
  | string section | +3.3 -> +3.1 | +5.3 -> +1.5 |
  | flute | +3.3 -> +2.9 | +3.7 -> -0.2 |
  | oboe | +7.0 -> +6.4 | +5.6 -> +0.1 |
  | clarinet | +7.3 -> +7.2 | +5.0 -> +1.0 |
  | trumpet | +3.9 -> +3.8 | +7.0 -> +1.3 |
  | choir | +5.5 -> +6.9 | +8.1 -> +0.2 |
  | accordion | +6.6 -> +6.4 | +3.0 -> +0.8 |
  | harmonica | +5.1 -> +3.2 | +4.4 -> -0.3 |
  | brass section | +4.3 -> +2.9 | +6.3 -> +5.0 |

  Open: the brass section only partly (its voicing gives an accented chord other seats, and the
  measure cannot tell); the harmonica's attack loses some of its accent (its breath rises over 20-70 ms,
  the body comes 40 ms after); a written accent's own colour (a harder tongue, a bow's bite) is
  the players' as before, not yet more for an accent than for a loud note.
- The judge, on this demo: a part at one level with a few written accents was read as noise (each
  accent breaks two repeats: "same" 0.65); a part with at most four values, the commonest over 55 %,
  off any beat pattern, is now terraced (its accents believed).

### 2.0a Who shapes the phrase: the player or the conductor

The owner, 2026-12-04: "some amount of phrasing can come from the musicians' independent decision
making, but in orchestral music the director needs to be in control."

Before this, every part shaped its phrase alone: a wind reading its own line climbed to *its own*
highest note (director.cc `lineArc`), and each volume line chose its own goal in each of its phrases
(src/volumeline.cc). The accompaniment already leaned 65 % on the foreground's line, but the
director's arc (the Classical and Romantic hairpins to each phrase's climax, the piece's climax the
highest) never reached a part on a volume line: the line replaced the level, and only a Baroque
piece's terraces were passed on as its base.

Built (`Direction::conducted`, PJ_CONDUCTOR -1 auto, 0 never, 1 always; the share PJ_CONDUCTOR_SHARE
0.75):

- **When.** An orchestra: strings with winds, brass, harp or timpani (three such programs at least),
  or a string orchestra (three string programs; or a string ensemble's and four held parts); five
  parts at least; not jazz, not a band with a drum kit keeping time (hi-hat or ride). A string
  quartet, a wind quintet, a jazz group or a band keep their players' own shaping: chamber players
  lead each other, a soloist leads themselves. A band reading made from a part that changes program
  for a while (bwv0248a's continuo on the rock organ, its choir lines on saxophones) does not
  outweigh four orchestral programs.
- **The goal is the conductor's.** In each phrase the conductor's goal is the goal of the line in the
  foreground for most of it (the tune that moves, not a held descant above it: the director's
  "melody", the highest part, was a flute's long notes in the demo, its climax at each phrase's
  start), chosen as a part's own goal is: high, long, strong beat, dissonance, past the middle. A
  volume line's goal is drawn to the note sounding at that moment, or the nearest (PJ_LINE_CONDGOAL 4,
  against the note's own merits up to ~3); the director's arc under the lines peaks there too (within
  the phrase's middle); a wind's own arc (no volume line) moves its high point to the director's
  climax by the share.
- **The arc under every line.** The director's hairpins (× the share) are the volume lines' base;
  each part's own phrase shaping is kept at 1 − 0.6 × share (PJ_CONDUCTOR_OWN 0.4: 55 % at the full
  share) so the sum is not twice the swell.
- **The accompaniment follows.** The others take 65 % → 84 % of the tune's line
  (PJ_LINE_CONDFOLLOW 0.9 at the full share). The tune stays the larger (PJ_LINE_FORE).
- **What stays the players'.** The quarter that is not the conductor's: each line's own gestures
  (the contour, a leaned dissonance, a long note's own course), its breaths, its articulation, its
  vibrato's placement. A played file's own dynamics (velocities judged performed, CC 11 rides) stay
  as before: they already are someone's conducting.

Measured (the volume lines, PJ_LINE_DUMP; phrases where three parts or more move):

| piece | peaks apart, share of the phrase | lines together (mean r) | a phrase's swing |
|---|---|---|---|
| bwv0248a (Christmas Oratorio, director acting) | 2.3 % → 0.5 % | 0.80 → 0.95 | 2.3 → 3.9 dB |
| Rachmaninov 2/1 (its own performance, the winds' reading) | 1.7 % → 0.8 % | 0.85 → 0.90 | 2.5 → 2.8 dB |

The demo (listen/conductor-demo.mid: a tune on violins climbing to its high E on beat 8 of each
4-bar phrase, second violins peaking early, violas, cellos late, a flute's held descant above):
each part's line peaks, by phrase, at beats 7.1-12.5 each on their own and at 7.4-8.4 with the
conductor.

bwv0248a also stops being read as a band (it was "pop" for its volume lines, its drum channel's
timpani and a rock-organ program); its swing grows mostly from that and the arc now under it.
Open: r 0.95 may be too uniform (one fader, not an orchestra); a desk's own small lag behind the
conductor's beat (Microtiming.md) is not modelled for the levels.

### 2.1 Voicing (the vertical)

The piano's phrasing is vertical: the melody above a quiet accompaniment, the bass driving the
harmonic rhythm. Until now a chord's notes were struck alike unless the file said otherwise.

**Built** (`src/voicing.h`, `src/voicing.cc`, applied in `src/midifile.cc` right after the director's
reading, before its own velocity changes, which multiply on top; `PJ_VOICING`, 1):

- For the grand, bright, upright, electric grand, honky-tonk, both electric pianos, celesta,
  vibraphone, marimba, dulcimer and harp. Not the guitars: their strumming hand voices its own
  strokes (`src/guitarinst.cc`), a later step.
- A chord is the part's notes struck within 30 ms of its first. Its top note leads unless a note
  of the part from before sounds above it, its key held, or the pedal holding it while it is
  within 15 dB of its start (then the tune is that note, and the chord's top is an inner voice).
  In a part of chords (a tenth of its onsets or more) its single notes are voiced too: the tune's
  as a top, one under a held higher note (a left hand's arpeggio under the melody) as an inner
  voice; else the melody would be 3 dB louder only where a chord falls with it. Its lowest is the bass in a chord of three or more notes (an octave above
  it too, in a chord of four or more); the rest are inner.
- dB: the melody's part (the highest, as the director picks it) top +3, inner -2.5, bass -0.5;
  an accompanying part top +1, inner -1.5, bass 0 (a comping shell's top is not a tune).
- The dB are the instrument's own: its level at velocities 40, 64, 100, 127 from
  `src/decay_data.h`, interpolated in log velocity; where those are not a rising curve of 6 dB
  or more (the FM piano's velocity is mostly its tone), General MIDI's 40 dB a decade (33.3 since
  2026-12-05, below).
- A part whose chords the file voices already is left alone: its tops louder than the rest by
  2 velocity units or more on average. A jitter's chords average zero, and are voiced over it.
  The four played piano files in the collection (Chopin's nocturne and waltz, the Schubert
  track, Autumn Leaves) are all read as voiced; the audio transcriptions (Debussy, the ballads)
  are not, and get voiced.

**Measured** (a grand's C3 G3 E4 B4 at 70, dry, each note's fundamental): top B4 +2.9 dB, inner
E4 -1.0, bass C3 +0.4. The fundamental moves less than the whole note: E4 alone at 70 against
61 (the inner's velocity) is -2.4 dB in its loudest 50 ms, at 84 (the top's) +2.9.
Test: `tools/test.py voicing`.

**Every instrument** (2026-12-05, after the owner heard the pianos: "absolutely great -- we need to do that for
all the 128x GM instruments (and more)"). `voicingKind` (`src/voicing.cc`) sorts them:

- One player's hands, mallets or keys, the pianos' amounts: the above, and the clavinet (its late and early
  stops too), glockenspiel, xylophone, tubular bells, kalimba, steel drums, koto, synth strings 1 and 2, synth
  voice, synth brass 1 and 2, the choir pad, and every pad, lead and effect (`pad-`, `lead-`, `fx-`).
- Several players', a section or a part split among players (a divisi line, "flute 2"): the string,
  slow, tremolo and pizzicato sections, choir, voice oohs, the solo brass and reeds, the flutes and
  recorders, pan flute, whistle, ocarina, shakuhachi, shawm, duduk: `PJ_VOICING_SECTION` of the amounts (0.67:
  top +2, inner -1.7, bass -0.3), balanced by listening rather than by one hand's weight. Where such a line splits
  only now and then (a tenth of its onsets chords or less), the line keeps its level and the added notes go under it
  (top 0, inner -3.7): a second player joining does not lift the first.
- The solo bowed strings (violin, viola, cello, contrabass, fiddle, the jazz upright): across the parts only
  (below); their double stops are one bow's.
- Not voiced: the guitars and the banjo (their hand plans voice their own strokes), the brass section (its
  arranger seats the lead 1.5 dB over the others, `PJ_BRASS_LEAD_DB`), the organs, the tonewheel,
  accordion, bandoneon, harmonica, reed organ and bagpipe (one wind or one bellows for every key), the
  harpsichord and the music box (no touch), the basses, drums and percussion, the sound effects.
- **The dB on each instrument's curve as a file plays it**: `src/velresponse_data.h`, by `tools/velresponse.py`
  (three keys, velocities 40, 64, 127 each between two 100s, `-play`, dry, the director's reading and the volume
  lines set aside, PJ_DIRECTOR=0 PJ_LINES=0). Most follow General MIDI's curve closely (-13 dB at 40, -6.5 at 64,
  +3.4 at 127: `src/velgain_data.h` puts them there); the choir steeper (-13.3/-8.0/+7.1), the double bass
  shallower (-7.3/-3.7/+4.0). Three are not a rising curve of 6 dB or more and are not voiced: the shawm (flat),
  fx-crystal (127 under 100), fx-goblins (5.6 dB). Measured alone (`-seq`), without the file's velocity gains, a
  flute or a pad hardly follows the velocity (1.6 dB from 40 to 100), and a file all at one velocity is read whole
  by the director (127 as 100): neither is how a voiced note is heard. Without a row, General MIDI's curve, now
  33.3 dB a decade (`tools/velcurve.py`'s, was 40: only the FM electric piano used it).
- **Held parts**: the director gives a lined part's keys their velocities anew (Phrasing.md 2.0, `keyVel`,
  `bodyVel`); the voicing's dB are kept per note and applied again to both, so the body keeps the balance, not
  only the attack.
- **Across the parts**: a chorale written in four parts, a quartet, a brass or wind choir. The parts that are
  lines (a tenth of their onsets chords or less), voiceable, where three or more strike together (within 30 ms)
  for 60 % or more of each one's onsets (homophony: a fugue's subject in an inner voice is not pushed down); three
  such lines at least. Each note by its rank among the lines sounding as it starts (struck with it, or held over
  it): the top +1 (the melody's part +3), inner -2, bass -0.5 (the melody's part, where it is not on top, 0), times
  0.67; with fewer than three sounding, nothing. A file whose tops are already louder by 2 or more is left alone.
  `PJ_VOICING_ACROSS` (1).

**Measured** (a 16-chord chorale at velocity 72, dry, each voice's fundamental, PJ_VOICING 0 against 1): in one
part, the warm pad top +2.8, inner -1.7 / -1.5, bass -0.4; the string section top +1.1, inner -1.0 / -2.1 (its
seats scatter a dB or two); in four parts across: warm pads S +1.9, A -0.9, T -1.0, B -0.2; the choir +1.4 / -0.6
/ -0.5 / -0.1; a string quartet +2.2 / -1.3 / -0.3 / -0.5; trumpets, horn, trombone +1.1 / -0.9 / -1.2 / -0.3.
Five audio transcriptions in the collection (a choral adagio, BWV 147, Tchaikovsky's string serenade, the Eroica's
funeral march, Schubert's string trio): 148 to 2074 chords voiced, mostly their string parts; the Haydn quartet
not across (its parts seldom strike together). Test: `tools/test.py voicing_all`.

**Open:** a guitar's chords (its top string), how the melody's lead grows at the phrase's climax,
an Alberti or stride accompaniment's own pattern (its bass note leading the bar, its repeated
chords lighter than the first), a time lead for the top (Goebl 2001: the melody's ~30 ms lead is
mostly its faster hammer, which the piano model plays already).

### 2.2 The tail and the start (the horizontal, on a dying note)

A pianist makes a phrase grow across notes by striking each a little above what is left of the
last. `tools/decaytable.py` measured what is left (`src/decay_data.h`: dB against the note's
loudest 50 ms, at 0.25, 0.5, 1, 2, 4 s, by key, at velocity 90). Middle C at 0.5 s and 1 s: the grand
-3 and -6 dB, the steel and jazz guitars -3 and -4, the celesta -3 and -5, the upright -7 and -14,
the harp -8 and -12, the kalimba -9 and -17, the nylon guitar -12 and -18, the pizzicato strings
-18 and -35, the marimba -31 and -68, the banjo -48, the xylophone -86 at 0.5 s; the tubular bell
only -2 at 1 s. (The vibraphone's and the electric piano 2's rows wave: the motor's tremolo, the
FM's beating; read them smoothed.) The velocity is worth very differently too: the grand 17.6 dB
from 40 to 100, the upright 21, the guitars and harp 11-13, the mallets ~10, the clavinet 6.6, the
electric piano 2 1.5 (its FM changes colour, not loudness).

- Within a phrase of one line, the next note's start is weighed against the last's tail at that
  moment (the table, read at the gap). Where the written velocity would land the new note more than
  ~6 dB above that tail without a reason (the phrase's climax, an accent, a new phrase, a leap up
  of a fourth or more), the new note is eased toward tail + 3..6 dB; where it would land below the
  tail (a soft note after a loud long one, the line dropping out of the sound), it is lifted to
  just above it, unless it is the phrase's taper.
- It only matters where the tail is still there: long notes and slow lines on the pianos, the harp,
  the vibraphone, the celesta, the kalimba, the steel and jazz guitars. Where the note is gone in half a second (banjo,
  muted guitar, xylophone, marimba, steel drums), nothing is matched: the line is phrased by its accents.
- In a quantized file (the director reads it) and in one with its own performance alike, at half
  the strength in the latter (its velocities already carry a player's intent).


**Built** (`src/tails.h`, `src/tails.cc`, after the voicing in `src/midifile.cc`; `PJ_TAILS`, 1). What
the reading of real files changed from the plan above:

- The line is each onset's top note, not one under a higher note still sounding (key or pedal,
  as the voicing's); a guitar's only where it plays single notes. Line notes under 0.1 s apart are
  a chord spread or a grace, not a step (a played file's rolled chords were read as falling lines).
- Eased: where the new note would land more than 9 dB over the tail, by 0.4 of the excess, at most
  **1.5 dB** (at 2.5 a chorale at 72 a minute had 12 of 15 chords eased alike, its phrase starts left
  standing out: a level change, not a line). Not a phrase's first note, its highest, a leap up of a
  fourth or more, a written accent.
- Lifted: only where it would land **more than 8 dB under** the tail of a note 0.4 s old or more, to
  6 dB under it, at most 4 dB. "Just above the tail" lifted a played jazz line's soft notes after
  its accents (0.1-0.2 s apart, 2-7 dB under: meant, and heard: a new attack at another pitch is
  not masked a few dB under a tail): 126 of Autumn Leaves' notes by 2.4 dB at half strength.
- Gone: a tail under **-20 dB** is not matched (at -30 a rising treble run had each note eased: the
  grand's top octave is -16 dB after 0.25 s).
- The reference is always the written (voiced) velocities: no drift down a line through its eases.
- A played file (off the grid) at half strength; a notation file's written dynamics do not make it
  played (the director's "stays out" was the first test, and halved those).
- Rows smoothed (the vibraphone's motor, the FM piano's beating), then never rising. Instruments:
  the pianos, electric piano 1, celesta, vibraphone, harp, kalimba, dulcimer, music box, koto, the
  nylon, steel, jazz and clean guitars.

Read on real files (the eased and lifted of their line notes): the chorale 7 of 15 eased
-1.5 dB; the cantabile demo 6 of 16, -0.9 on average; Chopin's nocturne 27 of 770, -0.6 (half);
Autumn Leaves 7 of 1338 and one lifted; the Debussy transcription 26 of 441. Test: `tools/test.py
tails` (`PJ_TAILS_LOG` prints each move).

### 2.3 Rubato that pays back (the time)

The director's tempo map has a breath before the piece's climax, fermatas and the final
ritardando; nothing inside a phrase. Each phrase gets its own small arc: a little forward into
its crest (-2..-3 % in the notes before it), a linger on the crest (+4..+8 % over its note, an
agogic weight), the time given back over the notes after (the phrase ends within a few ms of its
written length, the beat after it on time). Deeper in a Romantic reading, light in a Baroque one
(the harpsichord's agogics are its only dynamics: a micro-delay before the chief note), none under
a drummer's groove (the groove is the time there: Microtiming.md) and none where the file brings
its own tempo map.

**Built** (`src/director.cc`, the time section, after the final ritardando's length; `PJ_RUBATO`, 1):
per phrase with a crest (the melody's highest note), the quarters before it (up to two) quicker by
0.8 / 1.5 / 2.5 % (Baroque, Classical, Romantic), the crest's note (half a quarter to a quarter)
slower by 2 / 4 / 6 %, the rest of the phrase quicker by what that took (at most 4 %; less linger
where the rest is short). The phrase ends on its written time. Not under a drummer, not where the
file has its own tempo map (more than one tempo event), not in a phrase with a fermata or the
final ritardando. The piece's climax breath (+8 % over the half quarter before it) stays on top of
its phrase's rubato, unpaid: a breath, not a rubato. Only where the director acts (a quantized,
flat file). The cantabile demo at 66 a minute: the crest's bar 8 ms late at its end, every bar
line after it on time, the piece as long to the sample. Test: `tools/test.py rubato`.
Open: the harpsichord's micro-delay before a chief note; a rubato for a played file (it has its
own); a phrase without a melodic crest (a sequence) leaning on its harmonic goal instead.

### 2.4 Across the bar line

Today every note takes an accent from its metric weight (`weight()`: beat 1 the fullest),
also inside a run of eighths, where it boxes the line by the bar. Instead:

- Inside a run of equal short notes the metric accent is halved; the run's notes lean onward,
  each a hair above the last, into the longer note it reaches (anacrusis to thesis), and that
  note takes the weight, wherever in the bar it falls.
- An upbeat (a short note before a longer one on a strong beat, after a rest) is not ghosted; it
  is the springboard.
- Syncopations keep their accent; the jazz lines keep `planLineWeight`.

**Built** (`src/director.cc`, before the notes' cues; `PJ_ONWARD`, 1): a run is three or more equal
notes an eighth or shorter on a part's line (its onsets' top notes: a chord of the other hand under
a run's note does not break it), each starting where the last ends, in one phrase. Its notes'
metric accents are halved and they lean onward (-0.06 to +0.06 of accent over the run, its average
unchanged). The longer note it reaches (twice its value or more, at once) takes 0.15 at least,
wherever in the bar it falls. An upbeat (a short note after a rest into a longer one on a beat at
least 0.25 heavier) is 0.05 over zero at least, not ghosted. Syncopations keep theirs; nothing
changes in jazz. In the violin demo: a run's halves -0.14 / +0.16, the bar line inside a run +0.105 ->
+0.061, the half note it reaches +0.045 -> +0.150, the upbeat -0.030 -> +0.050. (On a piano an
accent of 0.1 is +2.2 % velocity; a held line's key keeps 0.12 of its accent cue.) `PJ_ACCENT_LOG`
prints each note's accent. Test: `tools/test.py onward`.

### 2.5 The space between notes

Exists for winds and bows (breaths at syntax, joins, the phrase-end taper; Phrases.md). For the
dying instruments the space is the release: the key's release time with the next note (a legato
line overlaps a little, 10-30 ms on the piano; a detached one releases early), and the damper's
fall at a phrase's end. To be checked by instrument in section 3.

**Built for the pianos** (`src/director.cc`, the notes' articulation; `PJ_KEYLEGATO`, 1): where the
director acts, a piano's, electric piano's or celesta's note joined to the next (a quantized file's
key let up the instant the next goes down) is held a moment into it: 12 % of the step, 8 to 40 ms
(Repp 1997, JASA 102: pianists' legato overlaps grow with the time between the notes). Every voice
that moves on at once; not a key struck again next (it must come up first), not at a phrase's end
(the director's breath there). The chorale: 50 of 54 moving voices held x1.024 of their half notes
(40 ms), the repeated keys not. Test: `tools/test.py key_legato`. Open: the release's own speed
(a legato finger lets the key up slower: the damper lands softer), a detached line released early
by the director's reading of staccato, the damper's fall at a phrase's end for the harp's and the
guitars' hands.

### 2.5a A file that keeps its own time, off its grid

`~/midi/quartet.mid` (Haydn, op. 20 no. 4; `listen/haydn-op20-4-quartet.mid`): four bowed parts, every
velocity 100, one tempo (120 a minute) that is not its beat: its notes lie where a player put them
(the chords' beat about 0.65 s, 81 to 107 a minute; single notes 30-100 ms before or after it), 33 %
on the file's grid. The director read that as a played file ("stays out: the file has its own
performance") and planned only its vibrato; the strings, not winds, had no reading of their own, and
the volume lines had nothing from the flat velocities: almost no phrasing. Half of it was right: the
time is played, the dynamics are not.

**Built** (`src/beatgrid.h`, `regridSong` in `src/midifile.cc`; `PJ_REGRID`, 1): where a file is off its
grid (under 90 %), its velocities flat, few tempo events and at most one time signature, its beats are
found from its note starts: a dynamic programme over 10 ms frames (Ellis 2007, the beat's length a state
of its own so that it drifts as a player's does), each beat rewarded by what begins with it, its length
against the last beat's (60 ln^2) and the piece's (3 ln^2, from the starts' autocorrelation under a
prior round 0.6 s), the starts between two beats by how simply they divide it (a half, thirds and
quarters cheap, sixths, eighths, twelfths dearer, none the most). The metre (3 or 4) and its downbeat:
where the long, the many and the low notes begin. Accepted when two thirds of the starts lie on a beat
or its half, third or quarter within 6 % of a beat (`PJ_REGRID_FIT`, 0.65). Every event's tick is
written again on the beats (a start on a simple division snapped to it, else at its place between its
beats) and the tempo map drawn through them, so every event keeps its second (within a tick: 0.7 ms on
the quartet; over 2 ms anywhere, the file is left as written). The director then reads it as a
quantized file (bars, strong and weak beats, phrases, its climax, accents, swells, the hairpins), the
time staying the file's own (`DirInput::ownTime`: no fermata stretches, climax breath, rubato or final
ritardando). Not with `-director off`.

The quartet: 157 beats at 92 a minute, 4 to a bar from 2.23 s; 71 % of its starts on a beat or a
division, 86 % on the new grid; the director: Classical, 14 phrases, climax bar 35, 14 dissonances
leaned on, 5 runs onward. Its level curve against before: +-1.5 dB (sd), -2 to +4.6 dB at places.
Of the other files in `~/midi` and the tree, only test material the comparison tools play with the
director off is caught. Open: whether the beat found is the notation's (here likely its eighth:
the movement is in 2/4), the downbeat checked only by ear.

### 2.5b A busy texture lightens its held notes

The owner (2026-12-06): "If a lot of things are happening in a song spectrally, like in the active parts of
~/midi/bwv0248f.mid, it would be nice to lighten the sustained parts of the notes instead of keeping them heavy
and thick throughout". **Built** (`src/busylight.h`, the hook in `src/midifile.cc` before the players' own cues;
`PJ_BUSY_LIGHTEN`, 1).

- **The busy line**, the director's, planned from the score (not heard): onsets a second across the parts (a drum
  stroke half, a triangle of +-1 s) ramped 6 .. 24 (`PJ_BUSY_LIGHTEN_RATE`, `_RATE1`), the voices moving (parts
  with an onset within +-0.75 s) ramped 3 .. 9 (`_VOICES`, `_VOICES1`), their geometric mean (both needed: a run
  of one part, or many parts holding a chord, is not busy), smoothed both ways over 1 s (`_SMOOTH`).
  bwv0248f: the opening chorus 0.95-1 (20-45 onsets a second, 8-14 voices), its choir-and-continuo bars
  (55-65 s) 0.3-0.6, the recitatives 0-0.1; Haydn's op. 20 no. 4 (`quartet.mid`) 0 nearly throughout (11 of
  414 notes, -0.1 dB); a solo suite nothing.
- **Each held note's crowd**: the other parts' notes sounding with it, each by its share of the note's time and
  how near in pitch (1 at the unison, 0 an octave away): 0.4 of the lightening whatever it is, the rest from 0.5 ..
  2.5 voices near it (a register of its own keeps more).
- **The boundary with the long notes** (`src/longnote.h`, approved: over a busy band a long note expands, over a
  quiet one it sinks a little; the held last note; the vibrato's place): by the note's length. Up to 0.8 s
  (`_LONG0`) the note is the texture's and lightens fully; from 1.6 s (`_LONG1`) it is a long note, exposed or
  held, and keeps the approved shaping untouched; between, crossed smoothly. The long-note shaping itself
  begins at 0.6 s and reaches its size about 1.5 s, so the two meet where both are small. The melody's notes
  lighten half, a phrase's climax 0.3: the tune stays present over its texture.
- **What lightens**: the body only, through the existing attack/body split (Direction::bodyVel,
  `Performer::bodyNext`, PJ_VELBODY_HOLD 40 ms, then ~0.1 s): each family by its own means -- the bow's speed
  and the section's gain, the breath's pressure, the reed's and the lips' drive, the choir's lungs. At most
  2.5 dB (`_DB`) on the instrument's own velocity curve (voicedVelocity). A note slurred into (kCueJoin 1, 2, or a
  bow's same planned stroke) has no attack of its own: lightened whole, its key too, so a slur's first note
  speaks and the rest go on light, no bump at each note. A tongued or rebowed note keeps its attack.
- **Not**: the organs (no touch: their plans articulate them), the synthesizers, the lead singer, the plucked and
  struck. A note only (not built): an organ plan could detach more in a busy texture, a pianist's pedal could
  clear sooner; both are articulation, not a body to lighten.

Measured on bwv0248f's first 95 s (stems, -only, against `PJ_BUSY_LIGHTEN=0`; notes of 0.45 s and more, alone):
asked 1.7-2.3 dB; the body (0.25-0.6 s in) oboe -1.5 .. -2.4 dB, violins I -1.1 .. -2.0, continuo cello -1.1 ..
-1.8, trumpet II -0.5, choir soprano (with its alto-sax doubling) -0.4 .. -1.0; the onset (50-150 ms) within
0.2-0.9 dB of before (the first 20 ms is the last note's lighter tail). The violins' 8-16 kHz -4.9 dB, the oboe's
-2.0 .. -2.4 against -1.4 below 250 Hz: fewer upper partials, not only less level. The whole mix, before its
peak normalisation: -0.3 .. -1.1 dB, 8-16 kHz ~ -1.8 .. -2.3 dB, under 250 Hz ~0. The normalisation then raises
the whole excerpt 1.3 dB (its peak, the attacks, the same): heard, the attacks stand a little clearer over lighter
bodies. Open: the trumpet's and the choir's bodies answer their body velocity weakly (their own drive laws).

### 2.5c Bell shapes: the reeds' and the choir's lightening as a course

The owner on the lightened chorus (2026-12-06): "clarinets (not 100 % sure which instrument it is) could be more
bell like, the same for choir". In bwv0248f's first 95 s no part plays a clarinet (programs 71, 65, 57, 70 come in
the vocal tracks only later): the "clarinets" are the two oboes on 68 (D5-F#5 mostly; lightened, the oboe's 8-16 kHz
fall ~1 dB more than its low end, 2.5b: rounder, nearer a clarinet's), the choir all four parts on 52. Read as
the note's shape over time: a clear start, then the body falling away and ringing off, instead of a flat plateau
a little lower. **Built** (`src/busylight.h` bellDb, `src/bodycourse.h`; `PJ_BELL_SHAPE`, 1):

- **Where**: the notes the busy texture lightens (2.5b: the same busy line, crowd, length boundary, melody half), of
  the double reeds and the clarinet (General MIDI 68-71) and the choir (52-54).
- **One gesture a slur group**: an attacked note and the notes slurred on from it (the rule of 2.5b) share one
  course over the group's time, its depth the group's lightening (its notes' by their lengths). A slurred note's
  key goes on where the course is (no bump); the group's first key speaks at its own velocity, its gain there at
  once (10 ms) out of the last one's fall.
- **The bell (1)**: in dB 1 - e^(-u/0.6) (front-loaded, the decay a rate), to 1.7 x the lightening at the end, x
  sqrt(group / 0.37 s) within 0.8 .. 1.5, at most 6 dB (`PJ_BELL_DEPTH`, `_CURVE`, `_MAX`); the choir's first
  onset firmer by the lightening, its time x 0.6 from 1.25 dB on (`PJ_BELL_ONSET`, 0.4; the choir's quarters rose
  ~200 ms, a swell of their own).
- **The swell (2)**, messa di voce: 1.8 x the lightening .. 0.3 x at 40 % .. 1.8 x; its first key half way down.
- **Means**: the body's velocity along the course, each by its own curve and means: the reeds' air (their bite,
  `src/windplayer.h`) and velocity gain, the singers' lungs (`src/choir.cc`), led by their lag (`PJ_BELL_LEAD`
  0.04 s, `PJ_BELL_LEAD_CHOIR` 0.08 s). 0: the step of 2.5b, bit for bit.

Measured dry (`-room dry -only`, against `PJ_BUSY_LIGHTEN=0`): oboe I's quarters -0.3 dB 60-90 ms in, falling to
-3.0 at the end (the step: -0.5 .. -1.8), its longer notes -0.8 .. -4.3, its eighths (mostly inside slurs) -1.8 ..
-2.7; the tenors' quarters +0.9 at ~180 ms, -2.0 at the end (the step -0.1 .. -1.1). The swell: the oboe's longer
notes -2.9 .. -1.1 .. -2.5, the tenors' quarters -3.0 .. -0.4 .. -2.9. The strings (48, the violins and viola
playing the same figures) are not given it: a bow's stroke has its own course (the bow's speed through the stroke,
src/bassinst.cc), and a Baroque "bell" stroke there is a bowing to plan, not this; a candidate once heard here.

Heard (2026-12-06): "I like both oboes decay and oboes swell", then on the choir "choir-decay and choir-swell were
both nice, but choir-decay could get a more active beginning, at least sometimes". So **`PJ_BELL_SHAPE` 3, the
default: chosen** by the director per slur group (bellChoose), the reeds and the choir alike: the swell where there is
time to rise and fall (the group 1.5 beats within 0.5 .. 0.6 s and longer, x 0.75 at a climax: the swell measured
whole from ~0.5 s), the bell on shorter groups, slurred fast runs (notes under 0.25 s on average), a note struck again,
a sigh (two slurred, falling), a phrase's last note under a second. bwv0248f's first 95 s: the oboes 207 bells, 27
swells; the choir 165 and 24. **The choir's impulse**: on a bell group's first note its lungs get a short push (a
raised cosine 20 .. 140 ms after the key, its peak ~80 ms: the diaphragm's, the appoggio's), `PJ_BELL_IMPULSE` 0.04
of the pressure at the baseline, planned per start: x 1 + 0.4 each for a phrase's first note, a new entry, and x 1 +
0.2 for a downbeat, a leap up, an accent, a repeated figure's half, x the meter's (2.5d), up to `PJ_BELL_IMPULSE_MAX`
2.2: over the whole piece 1.9 % (10th) 3.6 (median) 5.5 (90th) 8.0 % (most). Radiated: the choir's level grows 1.1-1.2
dB a dB of pressure (A3, A4, dry, -dyn 0.5 .. 0.6): 4 % is ~0.4 dB, 8 % ~0.8 dB at its peak (the lungs' own lag smooths
it some); inside a render the singers' scatter (+-0.4 dB a frame) hides it in averages.

### 2.5d The meter's and the roles' hierarchy: no marching band

The owner on the whole chorus with the bells (2026-12-06): "it doesn't sound good, the beat becomes too steady 1-2-3-4
beat like a highschool marching band, not high level artistry, there should likely be variation between different
instruments doing 'decay' emphasis and others doing just pianissimo with less accentuation, and there should be some
'lightness' in interpretation instead of 'steadiness'". With a Baroque guide (good and bad notes; beat 1 the fullest
bell, 2 a light rebound, 3 ~75 %, 4 the lightest or a springboard; passing off-beats 30 %, upbeats 50-60 %; rising
lines linked; cadences tapered; a Seufzer's dissonance struck, its resolution soft). **Built** in the busy
lightening's planning (`src/busylight.h` meterWeight, planRoles, meterShape; `PJ_METER` 1, 0 every note alike), so it
acts wherever 2.5b/2.5c act (the reeds' and the choir's courses, the strings' and the brass's bodies and keys):

- **The place** (relative stress, not levels): a bar's 1 1.0; in four 0.45, 0.75, 0.5; in three 0.4, 0.5; an off-beat
  0.3, finer 0.2, the upbeat into a bar 0.5. A bar of one beat (3/8 as here: 1.125 s, eighths 0.375 s) is the beat:
  bars go in fours, 1.0, 0.45, 0.75, 0.5 (the owner's 1-2-3-4 is these bars), their eighths under them.
- **The roles** (0.5 s steps, +-1 s, smoothed): the part carrying the line now: the busiest (its onsets: a chord one),
  a new entry for 2 s, the melody's share, the highest a little; a part doubling another at its onsets and pitch
  classes yields (a wind before a string). bwv0248f 0-95 s: trumpet I mostly, violins I and trumpet II at 40-60 s, the
  sopranos and the altos at their entries; the oboes, violas, continuo accompanying (their shares under 0.2).
- **The carrier**: its attack +-1 dB by its place (2.4 dB x (w - 0.55)), its body fuller on a strong place, the bell
  there longer and gentler (depth x 1.4 - 0.75 w, the curve 0.3 + 0.5 w), quick on a light one; a rising line's bells
  x 0.7, an upbeat's x 0.4 (it leans on). **The accompaniment**: a third of the accent, lighter bodies (x 1.45 - 0.2 w
  of the lightening), its course smooth (depth x 0.3, the curve 0.9): pianissimo, little accent, not striking with the
  carrier. Over the piece: attacks moved 0.50 dB on average carrying (2870 notes), 0.34 between (2285), 0.24
  accompanying (4256).
- **Off-beat phrase beginnings** (the owner's, approved: a clear attack, a light body, a short ring, leaning to the next
  downbeat; the full bell only tied over a strong beat or marked), after 0.2 s of the part's silence, off the 1 and
  the half-bar: a **pickup** within a beat of the strong beat (+0.2 dB x role, x 1.5 light, no ring, the bell landing
  on the arrival): 696; an **answer** after a rest on the beat (crisp +0.5 dB x role, x 1.3 light, a quick bell): 399;
  a **syncope** held over the strong beat (+0.4, fuller x 0.8, the swell where the hidden beat falls): 10; a
  **rhetorical** start (a leap of a fifth and more over a rest under 0.8 s, the director's accent over 0.5: +0.9, an
  immediate taper): 177. An accompanying part's off-beat start nearly disappears (its key -1 dB). In 0-95 s (stems,
  dry, against 2.5c's chosen): 20 pickups attack -0.6 dB, body 0, decay 0.0 -> -0.1 (no ring); 30 answers (mostly
  accompanying) attack -1.1, body -1.5, decay -0.7 -> -0.9; 4 rhetorical attack -0.9, body -1.7; no syncope.

Measured on the first 95 s (stems dry; attacks 0-60 ms by place, the in-note decay 60-120 ms against the last 30 %):
the oboes' bar-1 attacks +0.5 dB, bar-2 -0.4, their decays -2.8 -> -2.3 dB on average (accompanying, lighter), bar 1
-4.3 -> -3.5 (a longer ring); the choir's bar 3 -0.9, bar 4's decay -2.3 -> -3.0; the strings' bar 1 -0.5, bar 4 -0.8
(their roles mostly accompanying); the trumpets' bar 1 +0.5, off-beats -0.3. The places' spread of attacks per part
grows (oboes 5.7 -> 6.1 dB, strings 1.0 -> 1.1, trumpets 4.6 -> 5.1, choir 2.7 -> 3.0); the whole mix's onset rise
bar 1 +0.68 -> +0.77 dB, bars 2-3 +0.37/+0.27 -> +0.20/+0.19. Small numbers by design: the file's own velocities carry
most of the meter; this takes the bells off where they do not belong. Open: the strings get it through their key and
body velocities only (the bow's speed), not a planned bow weight per beat in src/bowing.h; to hear first.

### 2.5e The string section steps back under a carrier in a tutti

The owner on the chorus (2026-12-07): "the strings are usually much less prominent, like 4 db less at least in the
first minute" (violins I, II and viola against the mix, 0-60 s: -5.7 dB; the work above moved them by 0-0.6 dB).
**Built** (`src/midifile.cc`, after the bells; `PJ_STRINGS_BACK` 4 dB, 0 off): the string section (General MIDI 48-51)
accompanying (planRoles: all of it under a role of 0.3, none from 0.8) in a busy texture (the busy line 0.1 .. 0.5)
under a carrier that is not a bowed string (the part carrying most in that 0.5 s and its neighbours: the trumpets,
the choir, the winds) plays under, by its velocity on its keys and bodies (the bows' speed and weight, the section's
drive). As heard against the band the section moves ~0.55 dB a dB of its velocity's curve: `PJ_STRINGS_BACK_VEL` 1.8.
bwv0248f: 2976 notes, 3.5 dB asked on average; against the mix 0-10 s -4.8 -> -9.8, 10-20 -5.1 -> -10.3, 20-30 -5.3 ->
-8.6, 30-40 -5.6 -> -9.6, 40-50 -6.9 -> -8.1 and 50-60 -6.5 -> -7.6 (the violins I carrying there: they come back), 60-70
-9.2 -> -12.3, 70-80 -10.4 -> -15.9, 80-90 -7.7 -> -13.0; 0-60 -5.7 -> -8.8. The continuo (a cello, 42) unchanged
(0.00 dB). Haydn's op. 20 no. 4 (`quartet.mid`, solo strings, not busy): nothing. Beethoven's first symphony, first
movement (`symphony_1_1`, 62 % of its notes the section's): 4748 notes stepped back where the winds carry, a
Classical balance, not heard yet.

### 2.5f The natural trumpet's and the oboe's air in a Baroque tutti

The owner on the chorus with the strings back (2026-12-07): "now it is much better, but probably some longer trumpet
notes could be shortened", and "oboes also, sometimes could have long notes played as 75 % of their specified length
to create breathing room for the ears". **Built** in the director's articulation (`src/director.cc`, the notes'
length cue, which the winds' own reading applies when the director stays out; `DirInput::release`), Baroque only:

- **Trumpets** (`PJ_TP_RELEASE`, 1; the trumpet by name, not the horn, trombones or tuba, which in Bach double the
  choir or hold): a note a dotted eighth or longer in a tutti (three or more other parts within a beat) sounds 0.88
  of itself when it fills its bar from the downbeat (or is held on over it), 0.8 when shorter on the downbeat, 0.68
  on a weaker place; x0.9 before a rest, x0.92 before the same key, x0.95 in a fanfare's leap; the gap at most
  0.35 s, the note at least 0.12 s. Kept: a suspension, its resolution, a sigh, a cadence's note (a phrase's last a
  bar or longer), the phrase's crest, a syncope over the bar, a slur into the next (a step, begun under it).
- **Oboes, English horn, bassoon** (`PJ_OB_RELEASE`, 1): a quarter or longer let go at 0.75 (0.85 filling its bar)
  where the oboe accompanies (planRoles, under 0.5) and one reason asks for air: its rest next, another part's new
  entry as it ends, a weak beat, the same key next, a new phrase after its cadence; where it carries two reasons are
  needed, 0.85 (0.9). The same notes kept; the gap at most 0.4 s.

The releases are the players' own (the lips' and the breath's tail, the bell course's decay already ending there).
bwv0248f, the whole piece (the director's length cue, sounding / written): trumpet quarters on the downbeat
0.89 -> 0.78 (39 of 49), on a weaker place 0.93 -> 0.85 (4 of 21; most there are syncopes over the bar, kept),
longer notes from the downbeat 0.99 -> 0.96 (4 of 18), dotted quarters 2 of 11; 49 notes in all. In 0-95 s 18:
the long ones at 41.6 s (2.24 -> 1.89 s), 46.1 s (1.12 -> 0.98) and 49.5 s (3.00 -> 2.65), their freed span 3.5-7.3
dB under before (dry), the quarters from 0.60 to 0.57 s (they were let go at 0.8 already). Oboes: quarters on the
downbeat 0.95 -> 0.88 (46 of 158), weaker 0.90 -> 0.86 (71 of 260), longer 4 of 21; 121 in all, at 0.75-0.9; in
0-95 s 9 (5.6, 6.8, 27.0, 54.0 (both), 73.1 (two), 83.3 s), sounding 0.56 s of 0.75, the freed span 2-13 dB under.
A jazz file (benblues, georgia) and Beethoven's first symphony: unchanged (not Baroque).

**A Baroque solo** (the owner, 2026-12-07: "baroque solo: shorten the long notes by 75 % or at most one beat if they
are followed with another note (for trumpets and oboe here)"; `PJ_SOLO_RELEASE`, 1): where the trumpet or the double
reed plays solo, its long note (a quarter or longer, written, and 0.35 s or longer as played) followed by another of
its notes with no rest sounds max(0.75 x written, written - a beat): a quarter, a dotted quarter or a half at 0.75, a
note of five quarters or more held to its last beat less (x0.8 at five). Kept: a slur into the next (a step, begun
under it), a syncope tied over the bar (begun off the downbeat), a suspension. Solo (`PJ_SOLO_PARTS`, 6): three or
fewer other parts moving within four quarters, or six or fewer with this part carrying (planRoles 0.5 or more);
elsewhere the tutti rules above (the opening chorus's 9-13 parts). The note's instrument is its own now (a channel
turning from choir to bassoon: its choir notes no longer taken for a reed's), and each bar its own meter's.
bwv0248f has no trumpet solo (the trumpets play in the choruses only; 1 note at the very start, before the others
come in, read as solo). The oboes d'amore: the soprano's aria with strings (390-545 s) and the tenor's with two oboes
(788-1145 s), 1163-1175 s the bassoon: 28 long notes given air (15 quarters 0.88 -> 0.75, 3 dotted quarters, 6 halves
0.99 -> 0.75, 3 longer 0.99 -> 0.78), kept 41 syncopes over the bar and 2 suspensions (no slurs), 30 more followed by
a rest. The 41 syncopes are most of the long notes there: the owner's plain rule would give them air too.

### 2.6 Each program's own

Section 3: what each program's note asks that its player does not do yet; 3.1 ranks them. After 2.1-2.5,
those are taken in that order.

## 3. Each program (the audit)

What each program's player does about its note (4.3), 2026-12-04, read from the sources (MANUAL.md, the instruments' code, the director). DONE: met by a named mechanism; PARTIAL; MISSING; FILE-SIDE: a request about how the music is written, with a player-side adaptation where one is plausible. Counted roughly: 45 done, 59 partial, 12 missing, 8 file-side only.

| GM# | program | pajupilli instrument (-inst name) | status | what exists (mechanism, file) | what is missing / player-side change |
|---|---|---|---|---|---|
| 1 | Acoustic Grand | grand-piano | MISSING (pedal PARTIAL) | Director sets velocity per note (arcs, climax accent, harmony lean, src/director.cc); pianist pedal plan src/pianoplan.h (opt-in -pianist, rhythm dry PJ_PIANIST_RHYTHM); half pedal. | No attack matched to the previous note's decayed tail (section 1, mech. 4). Chord voicing (top over inner): built, 2.1. With the decay table (src/decay_data.h, 2.2), cap or lift the next line note's velocity just above the tail. |
| 2 | Bright | bright-piano | MISSING | Same director velocities as the grand; felt hardens with velocity (src/brightgrand.cc, PJ_BRIGHTGRAND_HARDTOP), so high loud accents turn harsh. | No register-aware restraint: cap the climax accent above ~C5 on this program (e.g. -6..-10 velocity), plus the grand's missing tail matching (voicing: built, 2.1). |
| 3 | Electric Grand | electric-grand | PARTIAL / FILE-SIDE | Short-scale strings, no board (src/electricgrand.*); director velocities; key release damps. | Excluded from the pianist pedal plan (planPianists uses grandPiano(), src/pianoinst.cc:39): add it with quicker clearing (earlier lifts at harmony changes); tighter rhythm is file-side. |
| 4 | Honky-Tonk | honky-tonk | PARTIAL | Detuned upright, tacks, worn hammers (src/pianoinst.cc); pianist plan plays rhythmic texture dry (src/pianoplan.cc:170, opt-in). | No style articulation: shorten non-legato notes (crisp, ~70-85 %), accent syncopations more, no cantabile swell/linger when this program plays. |
| 5 | Electric Piano 1 | electric-piano-1 | PARTIAL | Pickup bark grows with velocity (src/tinepiano.*); director's climax accent and harmony lean on velocity; Suitcase vibrato by CC1. | No cap keeping ordinary notes under the bark threshold: compress non-climax velocities into the bell range, let only the climax/dissonance notes reach the bark. |
| 6 | Electric Piano 2 | electric-piano-2 | FILE-SIDE / PARTIAL | FM E.PIANO 1 (src/fmsynth.cc), velocity mostly timbre; sustain pedal holds. | Sparse voicing is the arranger's. Player-side: inner chord notes softer (voicing: built, 2.1, on General MIDI's curve: its velocity is its tone), clip pedal/hold over a resolution so old FM partials stop before it. |
| 7 | Harpsichord | harpsichord | PARTIAL | Baroque only: PJ_HPSI_TOUCH (src/director.cc:1085) lengths by metre, dissonance held, resolution released, over-legato broken chords; PJ_HPSI_ROLL chord rolls (director.cc:914). | No agogic micro-delay before important notes (downbeat after a run, dissonance, climax: 15-40 ms late). Touch/rolls not applied outside Baroque style. |
| 8 | Clavinet | clavi | PARTIAL / FILE-SIDE | Yarn damps on release with the anvil thunk (MANUAL clavi, src/clavi.cc); mute slider PJ_CLAV_MUTE; director counts clavi as rock band (director.cc:150). | No funk articulation plan: shorten off-beat/short notes and add ghost dead-strokes as the riff guitarist does (src/riffplan.cc); otherwise lengths as written. |
| 9 | Celesta | celesta | FILE-SIDE | Plates with dampers and pedal (MANUAL Celesta); key release damps; metal counted in percussion density (midifile.cc:4318). | Spacing is the arranger's. Player-side: let a phrase's last note ring (hold its damper up) into a rest, as the tubular bells' ring-by-context does (midifile.cc PJ_BELLS_RING). |
| 10 | Glockenspiel | glockenspiel | FILE-SIDE | Bare bars all ringing on (src/bars.cc); part moved up by whole octaves (midifile.cc:1654). | Sparseness is the arranger's. Player-side possible: hand-damp (shorter ring) in dense passages, longer at sparse ones, by note density. |
| 11 | Music Box | music-box | MISSING | Comb teeth plucked by pins (src/bars.cc:555); velocity/timing as written. | No spring mechanics: add a slow tempo sag over a phrase (spring unwinding, a few %), slight per-tooth timing scatter, and a ritardando into the end. |
| 12 | Vibraphone | vibraphone | PARTIAL | Motor speed planned on the song's eighths by exposure (midifile.cc:6917); half pedal from CC64 (src/modalinst.cc:1336); released key damped unless pedal. | No vibist pedal plan: hold the pedal over a harmony and lift/half-damp at chord changes and passing tones (reuse pianoplan or the bells' clash test). |
| 13 | Marimba | marimba | PARTIAL | Rolls on notes >= 0.8 s, hands alternating, level following the director (src/barsinst.cc:138-170, PJ_BAR_ROLL). | Roll rate is constant and a phrase's last long note still rolls: end phrases on a single stroke (or a roll slowing out); roll only long peaks. |
| 14 | Xylophone | xylophone | FILE-SIDE / DONE | Short dry bars, rolls on notes >= 0.45 s (barsinst.cc); compass move up (midifile.cc:1654). | Bursts are the arranger's. Possible: lean short runs onward into their target (mech. 2, not built for any instrument). |
| 15 | Tubular Bells | tubular-bells | DONE | Ring by context: short notes held up to 3 s by band quiet, cut at a clashing harmonic change (midifile.cc:4924, PJ_BELLS_RING); next stroke clears released bells (barsinst.cc:127). | Spacing between strikes is file-side; nothing obvious missing. |
| 16 | Dulcimer | dulcimer | MISSING | Piano strings, leather hammers, no dampers, own box (src/dulcimer.cc); excluded from the pedal plan. | No tremolo/roll on long notes: add a two-hammer roll as the marimba's (barsinst.cc), its rate slowing at cadences. |
| 17 | Drawbar Organ | drawbar-organ | DONE | src/tonewheelplan.cc: expression pedal follows velocities/director without CC11, ending swell; rotary fast in the strongest phrase, nudges on long notes, ending ramps; contact-bounce key click (MANUAL tonewheel). | Nothing essential; the swell could follow the volume line's goal rather than velocities only. |
| 18 | Percussive Organ | percussive-organ | DONE | Percussion single-trigger, kept throughout on GM 18; legato moves into bar starts/accents detached 45 ms so it re-strikes (PJ_TONEWHEEL_DETACH, MANUAL tonewheel plan). | Could detach at phrase starts too, not only bar 1 and accents. |
| 19 | Rock Organ | rock-organ | PARTIAL | Expression precedes the hot amp clip, so a swell drives harder; rotary fast in the strongest phrase (1 in 2); run-switch dive ending (tonewheelplan.cc). | No planned drive push at the climax and pull back on its resolution: shape the expression from the director's arc/harmony lean rather than velocities alone. |
| 20 | Church Organ | organ-plan | DONE | src/organplan.h: manual changes per phrase, terraced build; phrase-end breath lift, soft finger, bass ahead, legato trills (MANUAL church organ 'The finger'); director's gap/length articulation. | Legatissimo vs portato per style could be more explicit; essentially met. |
| 21 | Reed Organ | reed-organ | PARTIAL | Feet = pressure from velocity, CC11/CC2 as feet (src/harmonium.cc); feet ease 0.15 s on release; director harmony lean on velocity. | Not on volume lines (Kind::kString, not holdsTone, midifile.cc:99): give it a continuous feet line swelling into dissonances and a slight pressure sag (air starving) at phrase ends. |
| 22 | Accordion | accordion | PARTIAL | Volume lines drive the arm/bellows (midifile.cc lineMeans); bellows reverse every 2.5-5 s between notes (src/accordion.cc:370). | Reversal by travel time, not by phrase: plan turns at phrase boundaries with a taper before each; crescendo into high notes via the line's goal weighting. |
| 23 | Harmonica | harmonica | PARTIAL | Hands open at phrase ends, flutter on long notes over sparse band, CC1 hand tremolo, throat vibrato from the director, scoops, bends from the wheel (src/harmonica.cc). | No planned draw bend or hand vibrato placed at the phrase's crest: add a scoop/bend-in and hand flutter on the climax's long note. |
| 24 | Bandoneon | bandoneon | PARTIAL | Harder arm and quicker push for marcato (src/accordion.cc:392); volume lines on the bellows. | No tango Luftpause (abrupt cut before a downbeat; the swing Luftpause midifile.cc:2662 is jazz-only); add marcato accents with short silences before strong beats in tango. |
| 25 | Nylon Guitar | nylon-guitar | PARTIAL | Nail and depth from velocity; place moves bridge-ward/fingerboard-ward only on repeated same notes (src/guitarinst.cc:700-720); brightness knob moves the hand. | Pluck place not tied to the phrase: move toward the bridge at the director's climax/dissonance, over the soundhole on resolutions. |
| 26 | Steel Guitar | steel-guitar | PARTIAL | Pick click, release stops string, idle strings covered beside a line (PJ_STEEL_LINEIDLE), slides/joins (PJ_GUITAR_JOINS). | No string squeak/slide noise on guitars (MANUAL: not yet); no damping of open bass strings ringing along at harmony changes. |
| 27 | Jazz Guitar | jazz-guitar | DONE | Round heavy pick, hand moves with the phrase (MANUAL jazz guitar), slurs (hammer-on/pull-off) onto beats, Wes thumb, left-hand joins approved. | Nothing essential. |
| 28 | Clean Guitar | clean-guitar | DONE | Fretting hand mutes a released note at once; pick stops touched strings (PJ_GUITAR_PICKHOLD); idle strings covered (PJ_EGTR_IDLE). | Crisp lengths depend on the file's offs; funk dead strokes outside the riff player are not built. |
| 29 | Muted Guitar | muted-guitar | PARTIAL | Palm across the strings; harder strokes lighter palm nearer the saddle; 1 in 6 lighter at random (MANUAL electric guitars, PJ_EGTR_PALM). | Palm by velocity only: lift it progressively as the phrase builds to its climax, heavier after the resolution. |
| 30 | Overdriven Guitar | overdriven-guitar | PARTIAL | Compressor + British stack; feedback bloom on held notes (PJ_EGTR_BLOOM); riff guitarist plan (src/riffplan.cc); wheel bends. | No volume-knob riding (swell-ins, backing off for verses); bloom on bends exists only as held-note feedback. |
| 31 | Distortion Guitar | distortion-guitar | PARTIAL | Unplayed strings muted under feedback, wide vibrato on held notes (PJ_EGTR_WIDE), released notes muted at once, chugs palm-muted (PJ_EGTR_CHUG). | Pinch harmonics not built (MANUAL 'Not yet'); could add them on accented long notes in rock styles. |
| 32 | Guitar Harmonics | guitar-harmonics | FILE-SIDE | Touch-and-lift harmonics (PJ_GHARM_TOUCH, MANUAL Guitar harmonics). | Space is the arranger's; player-side could only lift its level a little where low parts sound in its partials' range. |
| 33 | Acoustic Bass | double-bass | DONE | Finger's pull modelled (15 ms pull + noteAhead, src/instruments.cc:310) so the bloom lands on the beat; jazz pocket lean (Pocket.md); slides/scoops/half steps (src/bassplan.cc bassHand, PJ_BASS_ORN); slaps chosen (planBassSlaps). | "Behind the beat" is met by the pocket lean, not by playing late: the owner's play-ahead rule stands (memory double-bass-plays-ahead). |
| 34 | Electric Bass (finger) | electric-bass | PARTIAL | Index/middle alternate within 0.4 s, a released note stopped, other strings muted (MANUAL 1935-1940); blues lines shortened (src/bassplan.cc:480 PJ_BLUES_SHORT); left-hand slurs/slides (bassHand). | Ghost notes not their own stroke (MANUAL 1941 "Not yet"): a soft short key could be fretting hand resting on the string (as SlapBassPlayer kGhost, src/ebass.cc:545); note lengths planned for the pocket outside blues. |
| 35 | Electric Bass (pick) | pick-bass | PARTIAL | Down strokes, up strokes between when notes come within 0.3 s (PJ_PICK_DOWN), place +-6 mm; palm mute exists as PJ_PICK_MUTE (src/ebass.cc:397). | Palm mute defaults to 0 and is never chosen: let the player mute by rule (tight eighth-note rock lines, lifted on accents); downstrokes-only chosen by style (punk/rock eighths). |
| 36 | Fretless Bass | fretless-bass | DONE | FretlessBassPlayer: slides on held-over keys, scoops 15-35 c, vibrato from 0.2-0.35 s, 4.6-5.4 Hz, director cue scales it (MANUAL 2127-2147, src/fretless.cc). | Vibrato comes on every held stopped note; tie it more to phrase-end long notes (director cue) and less on inner held notes. |
| 37 | Slap Bass 1 | slap-bass-1 | PARTIAL | SlapBassPlayer: thumb by default, pops on leaps of 9-16 st, accented octaves, from E4; ghosts, left-hand slap, release damping 60/s (src/ebass.cc:511-546, MANUAL 2041-2062). | Pops chosen by leap and height, not by metric place: a syncopated upbeat (off the beat, after a thumbed root) could favour the pop. |
| 38 | Slap Bass 2 | slap-bass-2 | DONE | Double thumbing (down/up thumb under 110 ms), hammer-ons/pull-offs as no stroke, pops from D2 up, 90 ms noteLead so snaps land on the beat (MANUAL 2030-2050, src/instruments.cc:243). | Nothing essential; rakes not built (MANUAL 2091). |
| 39 | Synth Bass 1 | synth-bass-1 | PARTIAL | Knob ride opens the cutoff into growing sections, closes into thinning ones and the last bars, leans every 4 bars (src/knobride.h, src/midifile.cc:6772). | Moves are section-scale; no per-phrase arc: open toward each phrase's peak note, close on its resolution (from the director's phrase arcs). |
| 40 | Synth Bass 2 | synth-bass-2 | PARTIAL | Slur on overlapping keys with a fixed 25 ms glide (src/lead.cc:270), softer overlapped key glides (MANUAL 3921). | Glide time and amp decay fixed: scale glide (and decay) by the tempo/note spacing so overlaps bend smoothly at slow tempi and stay tight at fast. |
| 41 | Violin | violin | PARTIAL | Bow nearer the bridge and flat hair when loud, tilted far at pp, by velocity and line level (src/bassinst.cc:1495-1510, PJ_BOW_REACH); bow speed from volume lines (bowSwell, :816); turn 15 ms (PJ_ARCO_TURN). | Bow changes happen when the hair runs out (:1601), not planned: the bow budget (VolumeLines.md 3.5 [plan]) placing turns at the line's lowest point, up-bow into growth, with a softened turn. |
| 42 | Viola | viola | PARTIAL | Dark lowest fifth from the body (no resonance under it, MANUAL 677-689); own vibrato 6.1 Hz vs violin 6.5, 12 c (Vibrato.md 124-126). | Depth is the violin's 12 c: a little wider in the middle register; bow reach (loud nearer bridge, pp tilted) is violin/fiddle only (bassinst.cc:1503): enable for the viola. |
| 43 | Cello | cello | PARTIAL | Joins planned for bows (planJoinsFor, src/midifile.cc:109); legato crossings in one stroke; vibrato 6.0 Hz 10 c, wider up the neck. | No bow weight by register: heavier/slower bow on C and G, lighter in thumb position (above ~A4); bow reach not enabled for the cello (bassinst.cc:1503). |
| 44 | Contrabass | contrabass | DONE | Bowed bass played ahead 92 r^-0.11 2^(-v/39) ms, at most 30 (src/instruments.cc:324, PJ_BASS_BOW_MAX). | Soft strokes swell longer than the 30 ms cap allows; own vibrato 0 (Vibrato.md 507), not part of this note. |
| 45 | Tremolo Strings | tremolo-strings | DONE | Each seat's bow shakes ~13 strokes/s on its own clock (src/stringsect.cc:316, bassinst.cc:1426); levels by volume lines (lineMeans strings). | A hard key still bites (martele, bassinst.cc:1517); under tremolo map velocity to swell rather than bite. |
| 46 | Pizzicato Strings | pizzicato-strings | PARTIAL | Velocity is the pull; keys 17 ms early (PJ_PIZZ_LEAD); director velocity arcs and phrase-end taper for plucked parts. | No match of a new pluck to the last one's tail (mechanic 4); no agogic timing inside the phrase. |
| 47 | Harp | harp | PARTIAL | Chords of 3+ rolled from the bass 18-30 ms per string (PJ_HARP_ROLL); left hand stops bass strings not in the new harmony; palms damp at rests (MANUAL 2231-2244). | Roll is even: the top (melody) note's weight built (2.1, voicing); a hair more time for it still missing. |
| 48 | Timpani | timpani | PARTIAL | One 28 g felt mallet; a key held 0.22 s damped by hand 0.15 s after release, shorter ones ring (MANUAL 4390-4395, src/timpani.cc:258). | No mallet choice (hard/staccato vs soft by phrase character; research/timpani.md 4 lists kinds); damping read from key length only: damp at the part's rests too. |
| 49 | String Ensemble 1 | strings | DONE | Seats start ~20+-15 ms after the key, back desks later; soft keys ease in over ~130 ms; levels from volume lines; few players move at a change (MANUAL 739-752). | Ensemble 1 starts firmly by design (bow nearer bridge, within 40 ms); a director swell into long held chords would follow the note further. |
| 50 | String Ensemble 2 | slow-strings | PARTIAL | Players come in over 300 ms, soft strokes, leave over 350 ms (MANUAL 747-750). | No early start: noteLead is 0 from a file (src/instruments.cc:229); begin each chord ~100-200 ms ahead so the swell peaks on the beat. |
| 51 | Synth Strings 1 | synth-strings-1 | DONE (2026-12-05: on the lines and the knob ride) | Three-line ensemble chorus only (MANUAL 3871, PJ_STRINGS_ENSEMBLE). Not on volume lines (holdsTone, src/midifile.cc:99) and not in the knob ride list (:6772). | Put synth strings on the volume lines (level) and the knob ride (cutoff), riding both continuously like a section breathing. |
| 52 | Synth Strings 2 | synth-strings-2 | FILE-SIDE / PARTIAL | Slow attack/release in the patch; nothing in timing. | Space between chord changes is the file's; player side: start chords slightly ahead and shorten a held chord's release into the next change. |
| 53 | Choir Aahs | choir | DONE | Staggered breathing in long notes, each singer out 0.45-0.85 s every 8-15 s (Breathing.md 56); choir on volume lines (lineMeans lungs); director phrase-end taper. | Breath capacity not a budget for phrases (Breathing.md 3-4 [plan]); fine as is for sections. |
| 54 | Voice Oohs | voice-oohs | DONE | Softer slower onset (half level ~75 ms), breathier, less vibrato, soft "d" on firm keys (MANUAL 914-917); voice division as the choir; volume lines. | Nothing essential. |
| 55 | Synth Voice | synth-voice | PARTIAL | Overlapping keys slur (lead.cc legato); LFO vibrato after 0.35 s over 0.6 s (Vibrato.md 30, 193); analog drift. | Not on volume lines (VolumeLines.md 281); no director vibrato cue for non lead- patches; subtle pitch scoop on long tones missing. |
| 56 | Orchestra Hit | orchestra-hit | FILE-SIDE | Each key scored for the orchestra's sections with run-ups, keys 120 ms early (src/orchhit.cc, PJ_HIT_LEAD). | Chaining is the file's; player side: a hit repeated within a beat or two could be softened or thinned (fewer sections) after the first. |
| 57 | Trumpet | trumpet | DONE / FILE-SIDE | Joins planned (tongued/slurred, src/joins.cc), heard breaths and air budget (Breathing.md 10, PJ_TP_BREATH), speaking time ahead (brassSpeakAhead), lines with +5 dB/oct slope. | Where the high register goes is the file's; climax planning exists in lines. |
| 58 | Trombone | trombone | DONE | Slide moves 30-90 ms, legato tongue "da" while it travels, soft overlap a real glissando, arm vibrato (MANUAL 459-470); lines for swells. | Breath swells in the middle register from generic lines only. |
| 59 | Tuba | tuba | PARTIAL | Speaking ahead 40-60 ms; joins tongue a wide leap (src/joins.cc:31,40); lines. | No lift before a big upward leap: shorten the note before a leap up of a sixth or more by ~40-80 ms (a breath-like lift). |
| 60 | Muted Trumpet | muted-trumpet | PARTIAL | Harmon mute model, joins and lines as the trumpet; falls/doits only from the file's pitch bend (MANUAL 629-632). | No scoops of its own: small lip scoops (20-50 c, 40-80 ms) into long notes after rests in jazz, chosen sparingly by the director. |
| 61 | French Horn | horn | DONE | Practised starts 85-150 ms ahead for its long bore (brassSpeakAhead, src/instruments.cc:254); lines with swells; quiet legato. | Nothing essential. |
| 62 | Brass Section | brass-section | DONE | Keys 90 ms early, each seat by its speaking time, stabs land within 14 ms; releases within ~5 ms (stab) / ~25 ms (long) (MANUAL 602-607); section lines. | Nothing essential. |
| 63 | Synth Brass 1 | synth-brass-1 | DONE | Filter envelope reach ~velocity^2 (src/lead.h:538 PJ_FLTENV), patch bwah fltEnv 1.6 (src/lead.cc:301). | Nothing essential. |
| 64 | Synth Brass 2 | synth-brass-2 | DONE (2026-12-05: on the lines and the knob ride) | Slower patch (ampA 25 ms, fltA 0.11 s, src/lead.cc:304). | No swells: not on volume lines nor the knob ride; give it lines (level) and a slow cutoff ride on long chords. |
| 65 | Soprano Sax | soprano-sax | DONE | the player listens and tunes each held note with the lips against the band (src/reedplayer.cc, MANUAL.md:288-292); slurs across the breaks played as practised (src/slurs.h); jaw vibrato | nothing essential; the breath's own fill (Breathing.md 4.3, "reeds with their own air") would make the air across a long phrase physical |
| 66 | Alto Sax | alto-sax | DONE | jaw vibrato with the director's delay and placement (kCueVibDelay; long notes: half way when exposed, slurred high notes from 1/8-5/8, src/midifile.cc:3736); volume line legato; slurred joins (src/joins.h) | by style (Vibrato.md 8): wide, slow and late in a ballad is only a "try" |
| 67 | Tenor Sax | tenor-sax | PARTIAL | jazz scoops 40-80 c on accents, phrase starts, leaps up (PJ_SAX_SCOOP, src/reedplayer.cc:142-150); wheel bends (PJ_REEDBEND); flutter tongue exists but only live (pad 2, src/live.cc:204; src/reedplayer.cc:460) | no subtone anywhere (grep: none): soft low notes in a ballad breathier, lip further off the tip; no planned growl at peaks (flutterTongue never driven in -play); no fall-off at phrase ends |
| 68 | Baritone Sax | baritone-sax | PARTIAL / FILE-SIDE | tongued joins, accents as a bump (PJ_LINE_ACCENT), phrase-end breath gap (src/director.cc:634-641) | riff gaps are the file's; player-side: in funk/jazz riffs a harder tongue (kCueTongue) and a shortened last note before a rest, as the riff-release rule does for guitars |
| 69 | Oboe | oboe | PARTIAL | tapered phrase ends and breath gaps (director); half breath vibrato (Vibrato.md:375); rolled-out lips at the top | back-pressure missing: Breathing.md:526 "stale air let out in long rests: not done"; the winds have no air fill (Breathing.md 2): add an oboist's exhale-then-inhale before a phrase after a long one, audible as a longer gap |
| 70 | English Horn | english-horn | DONE | volume line through the notes, long notes shaped (src/longnote.h), legato joins, breath vibrato half the others' | rubato inside the phrase (general, Phrasing.md 2.3) |
| 71 | Bassoon | bassoon | PARTIAL | joins by style (tongued, brushed, slurred: src/joins.cc), primed starts (PJ_PRIME), volume line | no register rule: low notes (under ~F3) shorter and drier when detached, tenor register (from ~D4) slurred and with vibrato; a joins/length rule by the part's register |
| 72 | Clarinet | clarinet | DONE | slurs over the break practised note to note (src/slurs.h, tools/slurs.py); a 20 dB-a-unit volume line with colour (VolumeLines.md 4.4: clarinet changes colour); jazz jaw vibrato only | no planned niente start/end (grep: none) for pianissimo entries; small |
| 73 | Piccolo | piccolo | FILE-SIDE / DONE | phrase-end taper; the volume line evens the keys (lineSlope 2.9 dB/oct, src/midifile.cc:117) so high notes are not louder by themselves | sparing use is the file's; player-side: cap the high register's line peak a little for the piccolo (a lower FORE) |
| 74 | Flute | flute | PARTIAL | breaths at phrase ends and after 5 s / 9 s in a running line (src/director.cc:634-641); soft low notes darker and breathier by the jet (MANUAL.md:166-176) | the breath interval is the same for every wind; the flute spends air fastest: per-instrument air capacity (Breathing.md 3) so the flute breathes more often than the oboe |
| 75 | Recorder | recorder | PARTIAL | du/tu/ru: tongued, semi-slurred ("lu, ru") and slurred joins (MANUAL.md:239-259, src/player.cc:517); the breath tunes by ear, small dynamic range (src/player.cc:778-796) | flattement (finger vibrato, a hole shaded, flat only) not built (weaknesses.md:4146, Vibrato.md:384); dynamics by articulation length not planned |
| 76 | Pan Flute | panflute | DONE | the jet's own chiff, ta-ga / da-da-ga tonguing (kCueTongue), airy phrase ends, pipe ring-on, runs (MANUAL.md:190); breaths at syntax (Phrases.md) | motif-level air spaces come only from the file and the general 5 s breath; fine |
| 77 | Blown Bottle | bottle | DONE | the pan flute's player on glass: its jet, vibrato kinds, phrase ends, ta-ga tonguing (MANUAL.md:188) | backlog (memory panflute-plan): palm-slap / cork pops as rhythmic accents |
| 78 | Shakuhachi | shakuhachi | PARTIAL | meri by the lips for chromatic notes, wheel bends by coverage, head vibrato (src/player.cc:543-550, 831-836), aim in the room | no planned meri/kari ornaments: a slow meri-komi into a long note, a kari lift at its end, muraiki breath bursts on accents; only file bends move pitch |
| 79 | Whistle | whistle | PARTIAL | cuts on repeated notes, a finger lifted 20-35 ms (PJ_WHISTLE_CUTS, MANUAL.md:247-250) | rolls (cut-note-tap on a long note) and taps/strikes as grace notes not planned; finger vibrato missing (Vibrato.md:388, weaknesses.md:4157) |
| 80 | Ocarina | ocarina | DONE | tongued joins (src/joins.cc), breath vibrato which moves a vessel's pitch well (Vibrato.md:389) | nothing |
| 81 | Lead 1 (square) | lead-square | DONE / FILE-SIDE | LFO after 0.35 s over 0.6 s (Vibrato.md:30) plus the director's placement; PWM; lengths and arpeggios are the file's | nothing player-side |
| 82 | Lead 2 (sawtooth) | lead-saw | PARTIAL | per-note filter envelope; pitch wheel from the file; knob ride exists but only for lead-fusion, bass+lead, synth basses (src/midifile.cc:6770-6773, src/knobride.h) | add lead-saw to the knob ride (cutoff into a section's growth); a sustained note's filter opening with the volume line (VolumeLines.md:213, 281: leads not on the line); no planned bends |
| 83 | Lead 3 (calliope) | lead-calliope | MISSING | steam wobble 4 c, pitched breath (src/lead.cc:220); generic director articulation only | bouncy detachment: shorten notes on the beat's off-parts (non-legato, ~60 %) in a light/dance piece; occasional grace note from below on accents |
| 84 | Lead 4 (chiff) | lead-chiff | PARTIAL / FILE-SIDE | the chiff burst on each strike, 0.3+0.7 x vel (src/lead.cc:904-906, 1430-1442); overlapped keys slur without a burst | fast repetition is the file's; player-side: scale the chiff by the time since the last burst, so a fast run does not mask it into a wash |
| 85 | Lead 5 (charang) | lead-charang | MISSING | detuned cores, drive and notch (src/lead.cc:229); bends only from the file's wheel | the distortion guitar's player habits on it: planned bends into long notes, 12-30 c vibrato on some held notes (memory synth-knobs-and-sends), short stops at rests |
| 86 | Lead 6 (voice) | voice-lead | DONE | jazz singer: breaths at phrase ends, rests over 0.35 s and in long lines (src/jazzsinger.cc:691); breath-in heard (1809); intervals practised as ways, bound notes by liquids and glides (447-454, 1062) | a deliberate portamento choice on wide slurred leaps is not separate from the practised way |
| 87 | Lead 7 (fifths) | lead-fifths | FILE-SIDE | slurs on overlapped keys, LFO | nothing player-side needed |
| 88 | Lead 8 (bass + lead) | lead-bass+lead | PARTIAL / FILE-SIDE | knob ride: cutoff, emphasis, detune, drive into growing sections, level kept (src/knobride.h, src/midifile.cc:6770) | muddy low runs: player-side a key-tracked darker drive in the bottom octave on fast notes |
| 89 | Pad 1 (new age) | pad-new-age | FILE-SIDE / PARTIAL | the bell on each attack, slow pad envelope (MANUAL.md pad table) | harmonic rhythm is the file's; pads are not on the volume line (VolumeLines.md:3, 281): a gentle line, and a release overlapping into the next chord |
| 90 | Pad 2 (warm) | pad-warm | MISSING | two cores into a transformer; slow attack | changes begun early for the slow attack: noteAhead (src/instruments.cc:310) covers basses, pianos, kick only: add the pads by their measured rise time |
| 91 | Pad 3 (polysynth) | pad-polysynth | DONE (2026-12-05: on the lines and the knob ride) | swept pulse, chorus (MANUAL.md pad table) | the knob ride's section builds (src/knobride.h) not applied to pads: open its filter over 8-16-bar builds; rhythmic pulsing is the file's |
| 92 | Pad 4 (choir) | choir-pad | PARTIAL / FILE-SIDE | the choir's singers (src/choir.cc:49): staggered breathing in long notes (Breathing.md 2) | SATB spacing is the file's; breath pauses at section ends: the director's phrase-end breath for this choir |
| 93 | Pad 5 (bowed) | pad-bowed | PARTIAL (2026-12-05: on the lines; the swell into a dissonance open) | slip noise, wooden formants (MANUAL.md pad table) | no line: swell into a dissonant chord and ease on its resolution (PJ_DIRECTOR_HARMONY for sustained pads); bow pressure wander (Vibrato.md:404 "try") |
| 94 | Pad 6 (metallic) | pad-metallic | FILE-SIDE | four struck or bowed pipes per key | low harmonic density is voicing: the file's |
| 95 | Pad 7 (halo) | pad-halo | FILE-SIDE / DONE | wandering formants, chorus, own vibrato | nothing |
| 96 | Pad 8 (sweep) | pad-sweep | MISSING | two ramps, a filter opening over seconds, a phaser at 0.12 Hz | arrivals timed so the sweep peaks on the downbeat: start the key early by the filter's rise (noteAhead), or sync the opening to the bar |
| 97 | FX 1 (rain) | fx-rain | PARTIAL / FILE-SIDE | rain on tuned glass bowls, drops by Marshall-Palmer, K1 density, hand damps on release (src/rain.cc; MANUAL "FX 1") | sparseness is the file's; no delay at all: the tempo-synced, wide, ducked LeadEcho (src/leadecho.h, midifile.cc:6840) is for lead-* only; give fx-rain a wide ping-pong send |
| 98 | FX 2 (soundtrack) | fx-soundtrack | FILE-SIDE / PARTIAL | aeolian harp blooming ~0.5-0.8 s behind its shutter, gusts, felt release (src/soundtrack.cc) | slow changes are the file's; the 0.8 s onset makes a written change land late: start its notes early by the bloom, as brassSpeakAhead (midifile.cc:4650) does for brass |
| 99 | FX 3 (crystal) | fx-crystal | DONE / FILE-SIDE | bowed glass plate swells in and sings while held, released ~1.5 s, hammers on attack (MANUAL:3889) | the motifs' delicacy and height are the file's; nothing missing player-side |
| 100 | FX 4 (atmosphere) | fx-atmosphere | PARTIAL | magnet-sustained psaltery: each note swells after its pluck (K1), course chorus breathing 1-2 dB (src/atmosphere.cc) | drones are the file's; no phrase-scale swell: pads and FX get no volume line (VolumeLines.md 6.4-5, holdsTone midifile.cc:98); a slow director line on K1 or level |
| 101 | FX 5 (brightness) | fx-brightness | DONE / FILE-SIDE | singing arc speaks at once (11 dB/ms), velocity = current and arc length, brighter harder (src/brightness.cc) | the soft underpinning is the arranger's; nothing player-side needed |
| 102 | FX 6 (goblins) | fx-goblins | PARTIAL / FILE-SIDE | pyrophone swelling in ~0.9 s, warming glide into tune, 5-9 Hz flame warble, stays warm (src/goblins.cc) | glides only from the file's pitch wheel; non-metric pauses are the file's; could add a planned slow scoop or fall on long notes; slow onset not anticipated |
| 103 | FX 7 (echoes) | fx-echoes | PARTIAL | real tape echo: two heads, feedback, darkening repeats, wow (src/echoes.cc, K1 0.335 s) | the echo interval ignores the song's tempo and is not ducked under playing; set tape speed from the tempo (echoBeats in leadecho.h) and duck as LeadEcho so echoes answer in gaps |
| 104 | FX 8 (sci-fi) | fx-sci-fi | DONE | each note a sine falling from up to 3 octaves into a wavefolder whose drive collapses: a sweep and FM gesture per note (src/scifi.cc) | meter-free placement is the file's |
| 105 | Sitar | sitar | PARTIAL | 13 tarafs ring in sympathy, chikari after loud strokes, jawari buzz (modalinst.cc); meend from a soft key above a held one (modalinst.cc:1545), maqam slides up 500 c (zahfa.cc:20) | no planned meend: long or ornamented notes are never pulled into by the player outside maqam pieces (Vibrato.md:424 asks for it); plan pulls from the note below on long notes |
| 106 | Banjo | banjo | DONE / FILE-SIDE | loud fast-dying Mylar head; finger lifts damp at note-off (modalinst.cc:1851); roll timing, hammer/pull/slides, phrase-end lean (src/banjoplan.h) | rolls themselves are the file's notes; a roll generator for held notes (Strumming.md 9.10) would be extra, not needed for the request |
| 107 | Shamisen | shamisen | PARTIAL | bachi knock on the skin after the string (modalinst.cc:1599), sawari buzz, silk strings | no upward pluck (sukui) nor left-hand pluck (hajiki), no slides (not in zahfa.cc slideMeans); plan sukui on quick repeated/upbeat notes, slides on steps up |
| 108 | Koto | koto | PARTIAL | ji set per piece, oshide presses for notes between ji, scooping in when late (modalinst.cc:1174, 1250; src/kotoplan.cc), finger choice | no expressive press after the pluck (ato-oshi) into a resolution, nor hiki-iro or a repeated press on a long phrase-end note (Vibrato.md:427) |
| 109 | Kalimba | kalimba | FILE-SIDE | tines, nail slip by velocity, same tine re-plucked (modalinst.cc:1817) | cyclic polyrhythm is the file's; optional: the box-hole wah on ringing notes (Vibrato.md:428) |
| 110 | Bagpipe | bagpipe | PARTIAL | constant bag, drones, just chanter; a repeated or re-tongued note split by a 30 ms high-G or E grace (reedplayer.cc:189) | only that one gracenote; no doublings, throws, strikes, taorluaths or birls on strong or long notes, no pointing of dotted rhythms; plan them from the line like Ornaments.md |
| 111 | Fiddle | fiddle | PARTIAL | the violin's bowed model with a fiddler's setup (bassinst.cc:93); double stops from file chords (planBowedChords, midifile.cc:5995); slides only in maqam pieces (zahfa.cc:19) | shuffle bow patterns, the chop, slides from below, cuts and rolls all only proposed (Violin.md:303); vibrato 20 c on every note (Vibrato.md:430) |
| 112 | Shanai | shehnai | PARTIAL | shaded komal holes, breath and jaw; maqam slides for winds (zahfa.cc) in Arabic pieces only | no circular breathing (generic breath plan inserts breaths); no meend or nasal grace ornaments outside maqam pieces; let long phrases run without breaths, add raga-style slides |
| 113 | Tinkle Bell | tinkle-bell | DONE / FILE-SIDE | handbells and church bells, same bell re-struck (modalinst.cc:1656); director's metric accents for struck parts | subdivision placement is the file's; nothing more needed |
| 114 | Agogo | agogo | DONE / FILE-SIDE | measured agogo partials, wooden tip contact shorter the harder (PJ_AGOGO_K); key chooses bell | the high-low timeline is the file's |
| 115 | Steel Drums | steel-drums | MISSING | pan note areas in sympathy, octave bloom, rubber sticks; note-off damps 3 /s (modalinst.cc:1858) | no rolls: long notes are one strike (Vibrato.md:438, 516); plan a roll on notes over ~a beat, its stroke rate easing into the phrase end |
| 116 | Woodblock | woodblock | DONE / FILE-SIDE | lip and cavity modes per key (pitch-varied), 0.5 ms stick click (modalinst.cc:1704) | syncopated placement is the file's |
| 117 | Taiko | taiko | PARTIAL | nagado-daiko modes, bachi 3-6 ms, head stretch glide on hard hits (modalinst.cc:1714) | no ka (rim/shell click) stroke; heads ring through rests (no hand damping); map ka to a key range or short soft notes, damp at long rests |
| 118 | Melodic Tom | melodic-tom | DONE / FILE-SIDE | roto-toms per key, two sticks, grips chosen against dead strokes for clear rebound (src/tom.cc; MANUAL:4349) | fills high to low are the file's |
| 119 | Synth Drum | synth-drum | DONE | analog drum: sine swept down an octave, chiff (src/lead.cc:312) | fills are the file's |
| 120 | Reverse Cymbal | reverse-cymbal | PARTIAL | backwards crash from 2.2 s before its hit at C4 (faster higher), cut at note-off (modalinst.cc:1807, 1839) | the peak lands a fixed 2.2 s after note-on, not on the target; read the note's end or next downbeat and start the swell so it peaks and cuts there |
| 121 | Fret Noise | fret-noise | PARTIAL / FILE-SIDE | fingertip over windings, string by key, speed by key (src/sfx.cc) | placement is the file's; the guitars themselves make no squeak at chord shifts (Guitar::rub exists, guitar.cc:621, used only by fretless.cc:491); add soft shift squeaks to guitars |
| 122 | Breath Noise | breath-noise | FILE-SIDE / DONE | whispering vocal tract (src/sfx.cc); winds and singers already plan their own breaths before phrases (Breathing.md) | the program's placement is the file's |
| 123 | Seashore | seashore | DONE | bubbles whose rate follows each wave's crash, wash and backwash: asymmetric swells (src/sfx.cc:600) | nothing |
| 124 | Bird Tweet | bird-tweet | DONE | syrinx model, songs drawn per key, never twice running, 0.6-1.6 s apart (src/sfx.cc) | nothing |
| 125 | Telephone | telephone | FILE-SIDE | polarised ringer rings while held, uneven start and coast-down (src/sfx.cc) | ring-silence cadence is the file's; optional: a long held key rings 2 s on, 4 s off |
| 126 | Helicopter | helicopter | DONE | circles at 35 m/s: nearer and farther, Doppler, left-right (PJ_HELI_FLY, src/sfx.cc) | nothing |
| 127 | Applause | applause | PARTIAL | up to 960 clappers, rhythm emerging; join within a beat or two (sfx.cc:458), stop over 0 to 1.5 s at release (sfx.cc:500) | the swell is near instant and the taper short; stagger entries over 1-2 s to a plateau and taper over several s with stragglers |
| 128 | Gunshot | gunshot | DONE / FILE-SIDE | N-wave, Friedlander blast, ground reflection, distance per shot (src/sfx.cc) | spacing is the file's |

### 3.1 Ranked: the most valuable player-side changes

1. Pianos (GM 1-4): strike the next note of a line just above the last note's decayed tail, from a per-key decay table; voice chords with the top note over the inner notes. **Built 2026-12-04** (2.1 `src/voicing.h`, 2.2 `src/tails.h`; with 2.3 rubato, 2.4 onward runs, 2.5 the pianos' finger legato).
2. Slow-attack parts start early by their own build time: slow strings (50), warm pad (90), sweep pad (96), soundtrack (98), goblins (102). noteAhead (src/instruments.cc:310) covers only basses, pianos and the kick; brassSpeakAhead (src/midifile.cc:4650) is the model. **Built 2026-12-04** (`padSpeakAhead`, src/instruments.cc; applied with the brass's in src/midifile.cc): an entry after a rest starts early by the time the sound takes, as a file plays it (-play, a C-E-G chord), to come within 10 dB of its loudest, at velocities 50 / 80 / 100: slow strings 0.18 / 0.14 / 0.10 s, synth strings 1 0.20, warm pad 0.12 / 0.18 / 0.21, bowed pad 0.15, sweep pad 0.44 / 0.23 / 0.22, choir pad 0.66 / 0.64 / 0.42, soundtrack 0.56 / 0.59 / 0.66, goblins 0.91 / 0.78 / 0.73; at most 0.7 s and the rest less 30 ms; a chord's keys within 30 ms together; a chord changed with no rest not moved. Measured alone through -seq they differ (the slow strings 0.36 s): the file's way is what is played. The slow strings' and the choir pad's chords then within 10 dB on the beat (0.00 s, from +0.14 and +0.64). Test: `tools/test.py pad_ahead`. Not done: the synth strings 2 (0.03-0.05 s), the halo, new-age, polysynth, metallic pads and the atmosphere: not slow.
3. Synth strings and pads on the volume lines and knob ride: GM 51, 52, 64, 82, 91, 93, 96 (holdsTone src/midifile.cc:99; knob ride src/midifile.cc:6770). **Built 2026-12-05.** The synth strings were on the lines already (their family is "strings"); now every held synthesizer is (`synthHolds`, src/midifile.cc; `PJ_LINE_SYNTHS`, 1): the pads but the metallic one (struck pipes), the synth brass and voice, the leads but the bass-and-lead and fusion riffs (they keep a steady level and ride their knobs). The line reaches them as a keyboardist's expression pedal: their dynamics knob (~7.4 dB a unit) and a gain, 20 dB a unit together less the filter's share, and the filter opening with it (`PJ_LINE_SYNTHCUT`, 10 semitones a unit, while a file plays: a swell, not a fader's). On a Romantic chorale against the same off the line: the warm pad 8.3 dB from its least to its crest, its centroid x0.95 -> x1.09; the synth brass 1 8.0 dB, the saw lead 7.4. The knob ride (src/knobride.h) takes the synth strings, both synth brass, the saw lead and the polysynth, warm and new-age pads too (`PJ_KNOBRIDE_PADS`, 1): its cutoff and detune into a section's growth, its resonance a third, no drive. Test: `tools/test.py synth_lines`. Also: a slow pad's chord now takes its early start from its loudest key (a voiced chord's softer inner keys build slower).
4. Violin (41): plan bow changes at the line's low points, up-bow into a growth (VolumeLines.md 3.5); today the bow turns only when it runs out (src/bassinst.cc:1601). **Built 2026-12-05, the strokes' ways** (`src/bowing.h`, `planBowing`; planned at the end of the director for every bowed part whose joins it plans (the solo bowed strings: violin, viola, cello, contrabass; not yet the string sections, GM 49/50, whose slurs the director does not plan), into the cue `kCueBow`; `PJ_BOWING`, 1): a stroke is a note and the notes slurred to it; each leans down-bow by its place in the bar (the downbeat +0.5, the half bar +0.1, a beat -0.15, off it -0.4/-0.5), up-bow into a growth (its level at its end over its start: up to -1), down-bow for a diminuendo (up to +0.6) or a phrase's tapering last stroke (+0.3); strokes go in turn, a retake (the bow lifted and set again) costing 0.3 where a gap of 0.15 s gives time, 2.5 where none does (`PJ_BOWING_RETAKE`, `_HOOK`, `_GAP`, `_GROW`); the best path by Viterbi. The player (src/bassinst.cc, the new stroke) takes the planned way, a retake set on at the frog or the tip anew; without a cue, in turn as before. On listen/onward.mid (seven bars of slurs and strokes, a pickup): the pickup up-bow, 4 of 5 downbeats down (the fifth follows two strokes with no gap: a hooked stroke costs more), both crescendo strokes up, no hooked strokes; before, the pickup went down-bow after the rest and every downbeat of the first phrase up. `PJ_BOWING_LOG` prints each stroke. Test: `tools/test.py bowing`. **The turns inside a held stroke** (same day, `PJ_BOW_SHARE`, 1): the director passes each stroke's length (`kCueBowLeft`, x the note's own written length; the player takes it x its sounding length, so the holds and the final rit. are in it), and the player shares the bow out over it: the bow the stroke will take (used so far, and the rest at its speed of the last 0.1 s) in as few equal parts as its bow allows, each turn where its part is used. Before, it turned where the hair ran out, which depended on the player's draw (85-100 % of the bow) and left a stub at the note's end. On a line of long notes at 60 bpm (2-8 s) the violin's parts per note were 1.98/1.40/0.55, 1.75/1.84/1.85/2.34/0.15, 1.54/0.39 s and so on, the worst part 0.07 of its note's longest. Now they are 1.96/1.99/1.99, 1.55/1.66/1.53/1.48/1.72, 0.97/0.97, the worst 0.59: a crescendo's later parts, drawn faster, are shorter. The number of turns is the same. Test: `tools/test.py bowing`. Open: the string sections, and a turn's place at the line's low point when a note's parts could fall either side of it.
5. Viola and cello (42, 43): bow reach on (violin/fiddle only, src/bassinst.cc:1503); cello heavy low, light in thumb position; viola vibrato a little wider.
6. Steel drums (115): rolls on notes longer than about a beat, the roll easing into phrase ends (missing). **Built 2026-12-05** (`src/roll.h` MalletRoll, `ModalPlayer` steel pan; `PJ_PAN_ROLL`, 1): a note the director says sounds 0.95 s or more (kCueOwnLen) is rolled while held, the two sticks in turn (13 strokes a second at C4 to 18 at F#6, 10 on the lower pan), each x0.75 of the first stroke with the line's level now, +-6 % in strength, +-8 % in time; keys struck together rolled together. A phrase's last note's roll slows out (item 8's rule). Quarter notes at 80 bpm (0.75 s) not rolled. Test: `tools/test.py rolls`.
7. Dulcimer (16): a two-hammer tremolo on long notes, slowing at cadences, as the marimba's roll in src/barsinst.cc. **Built 2026-12-05** (`src/roll.h`, `PianoPlayer` for the dulcimer; `PJ_DULCIMER_ROLL`, 1; its draws `Stream::kDulcimerRoll` by the player's seed): a note of 1 s or more sustained by the two hammers in turn, 9 strokes a second at G2 to 12 at A6, x0.8 of the first's hammer speed at the line's level now; a phrase's last note's tremolo slowing out (a cadence). Test: `tools/test.py rolls`.
8. Marimba (13): end phrases on a single stroke or slow the roll out; today a phrase's last long note still rolls at a fixed rate. **Built 2026-12-05** (`src/barsinst.cc` BarsPlayer, the xylophone too; `PJ_BAR_ROLL_END`, 1): a phrase's last note (kCuePhraseEnd) under 1.2 s (0.8 on the xylophone) is a single stroke left to ring; a longer one is rolled, the roll slowing from 40 % of the note on to 0.55 of its rate at the end (an eased curve), its last stroke by 85 % of the note, the bar left to ring alone. On listen/rollends.mid the 4-beat phrase end's strokes go from 0.09 s apart to about 0.14 s apart, the last at 2.5 s of 3.0. `PJ_ROLL_LOG` prints every stroke. Test: `tools/test.py rolls`.
9. Vibraphone (12): a pedal plan from the notes, lifts at chord changes and half-damping on passing tones (reuse src/pianoplan or the bells' clash test, src/midifile.cc:4924). **Built 2026-12-05** (`planVibes` in src/midifile.cc; `PJ_VIB_PEDAL`, 1): where a vibraphone part has no sustain pedal of its own (before, every bar let go was damped at once: dry), the pianist's plan (src/pianoplan.h, never read as Baroque: a 20th-century instrument) gives the pedal's times: down through a harmony, a legato change where it changes (a new bass, a new chord), lifts over rests and at the end. Each span the pedal is down is pressed fully where its notes are the harmony's, and half (CC 64 at 64: the damper bar touching, a let-go bar ringing ~1 s) where a quarter or more of its notes are passing tones (under 0.3 s, not among the span's long notes' pitch classes). On listen/vibpedal.mid (8 bars: chords under a melody of long notes, then under runs) a change at every bar, the melody bars full, the run bars half; the chord let go rings on under the melody, +7 dB. `PJ_VIB_PEDAL_LOG` prints the plan. Test: `tools/test.py vib_pedal`.
10. Reverse cymbal (120): time the start so the swell peaks and cuts on the target downbeat or note end; today it always peaks 2.2 s after note-on (src/modalinst.cc:1807). **Built 2026-12-05** (src/midifile.cc, the reverse cymbal's plan; `ModalPlayer::setRevPlan`; `PJ_REVCYM_PLAN`, 1): each note's target is its own end where that falls on a beat 0.8-5 s after it (as written, always taken), else the bar line or half bar in that span nearest the old 2.2 s peak, drawn to where the band strikes together (two other parts' onsets within 30 ms, or a crash). The swell begins further back in the crash, or waits where its 3 s is too short, so that it peaks and is cut on the target; a key let go earlier no longer cuts it. On listen/revcym-solo.mid the swells peak at 1.99, 7.99 and 12.00 s for targets 2, 8 and 12, gone within 5 ms; as built they peaked at 1.96 (cut by the key's release before its peak), 6.19 and 11.91. `PJ_REVCYM_LOG` prints each. Test: `tools/test.py revcym_plan`.
11. Electric grand (3): add it to the pianist pedal plan with quicker clearing (excluded by grandPiano(), src/pianoinst.cc:39). **Built 2026-12-05** (`planPianists`, src/midifile.cc; `PJ_PIANIST_EGRAND`, 1): with -pianist an electric grand's part is pedalled by the pianist's plan as the grand's (before it was left out and played dry). The quicker clearing measured, not assumed: dry, after an ordinary lift (not the piece's last, which the grand lets down softly over 1.5 s), the electric grand's dampers take its wound bass E1-C2 down 13-20 dB in 120 ms, as its middle (G3-C4 11-16 dB): the short, lossy wound strings hold no more energy than the middle. So its bass under C3 is cleared in the middle's 60 ms (`PJ_PIANIST_EGRANDCLEAR`, 0.06; `planPedal`'s new `bassClear`, the grand's 0.12 as before) and its changes can come closer to the chord. On listen/egrand-pedal.mid (8 bars at 72, broken chords under a melody, no pedal in the file): 7 legato changes, one at each chord or new bass, down 96 % of the time, the shortest time up 78 ms where the grand's rule holds 120. Test: `tools/test.py pianist`.
12. Harpsichord (7): agogic micro-delays (15-40 ms) before important notes outside Baroque-only rules (src/director.cc:914, :1085). **Built 2026-12-05** (src/director.cc, before the notes' cues; `PJ_HPSI_AGOGIC`, 1; the director acting, in any style, the roll and touch staying Baroque's): a harpsichord's note that matters comes a little late, the time taken from the silence before it (Couperin's suspension; the note before keeps its written end): an appoggiatura on the downbeat or half bar (a second, seventh or tritone against what sounds under it, falling a step onto something less sharp: 25-35 ms by its sharpness; found within the part too, both hands on one channel, where the harmony's dissonances look only across parts), the long note a run goes to (25), the phrase's crest (20, the rubato lingering on it besides), a long note on the strong beat after shorter ones (15 on the downbeat, 12 on the half bar). At most 40 ms and a quarter of the time from the note before; a chord moved whole; only where no other instrument strikes with it; not under a drummer, not in a trill. On listen/hpsi-agogic.mid (8 bars at 76, read as Classical): 7 of its 42 onsets moved, 23 ms on average; heard +11, +30, +24, +30 ms at beats 10, 12, 18, 28 (planned 12, 31, 25, 31). `PJ_AGOGIC_LOG` prints each. Test: `tools/test.py hpsi_agogic`.
12b. Pop and rock's floating parts (not in the survey; the owner, 2026-12-06: "the choir and strings should sing with hairpins instead of 'midi notes' with sudden velocity changes"). **Built 2026-12-06, heard "sounds good"**: the floating choirs, strings and pads (a part in the larger room, src/midifile.cc) take every key at the part's median velocity by its share of that room, their volume line 1.5 times as deep, the file's sudden fader steps eased over 0.3 s (`PJ_HAIRPIN`, `PJ_HAIRPIN_DEPTH`, `PJ_HAIRPIN_FADER`); a choir's one-key-at-a-time line keeps the parts that began it while each key is at ease for them (`PJ_CHOIR_KEEPLINE`: a D5 between F5s no longer taken by the mezzos too, 3-6 dB louder); the leads, saxophones, pipes and the choir's women turn into the room by their phrases (`PJ_LEAD_PROJECT`). MANUAL.md, the floating rooms.
13. Nylon guitar (25): plucking point toward the bridge at the climax or dissonance, over the soundhole on the resolution (now only on repeated notes, src/guitarinst.cc:700-720).
14. Saxophones (65-68): a planned growl at peaks using the existing flutter tongue (src/reedplayer.cc:460, live-only now); tenor subtone on soft low ballad notes.
15. Breath per instrument: the flute breathes more often, the oboe exhales stale air before breathing (one 5 s or 9 s rule for all, src/director.cc:634-641; Breathing.md:526).
16. Bagpipe (110): planned doublings, strikes, throws and taorluaths on strong or long notes (only one 30 ms grace note now, src/reedplayer.cc:189).
17. Fiddle (111): shuffle bowings, chop, slides from below, cuts and rolls; vibrato not on every note (proposed in Violin.md:303).
18. Accordion (22): turn the bellows at phrase boundaries with a taper before each turn (now by travel time, src/accordion.cc:370); reed organ (21) gets a feet line that sags slightly at phrase ends (excluded by holdsTone).
19. Tuba (59): a 40-80 ms lift before an upward leap of a sixth or more.
20. Muted trumpet (60): director-chosen small scoops (20-50 c) into long notes after rests in jazz.
21. Finger and pick bass (34, 35): ghost notes as their own fretting-hand stroke (as the slap player's kGhost, src/ebass.cc:545); palm mute chosen for tight rock eighths (PJ_PICK_MUTE defaults to 0, src/ebass.cc:397).
22. Echoes and rain (103, 97): tempo-synced, ducked delay (LeadEcho, src/leadecho.h), today only on lead-* programs (src/midifile.cc:6840).
23. Taiko (117): a ka (rim) stroke; heads damped at long rests.
24. Muted guitar (29): lift the palm as the phrase builds to its climax (now only by velocity); bright piano (2): cap climax accents above about C5.
25. Koto, shamisen, sitar (108, 107, 105): koto presses after the pluck (ato-oshi) into resolutions, shamisen upward plucks (sukui) and slides, sitar meend pulls into long notes outside maqam pieces.

## 4. The owner's notes, 2026-12-04

### 4.1 The four mechanics

Musical phrasing flows when it mirrors human speech and physical motion, having a clear center of
gravity rather than treating every note as an isolated event.

1. Identify the Focal Point (Gravity). Every phrase has a destination, usually a harmonically tense
   note (a dissonant suspension, a leading tone, a non-chord tone) or a melodic peak, followed by a
   release. Lean toward the tension: increase energy, breath support, or bow/key speed heading into
   the focal point. Taper the resolution: let the energy relax as the tension resolves into a
   consonant chord tone. If the resolution is louder or heavier than the tension, the phrase stalls
   instead of landing.
2. Think Across the Barline. Barlines are visual grid markers, not brick walls. Beginners often
   accent Beat 1 automatically, which chops music into repetitive, mechanical boxes. Carry energy
   over: treat weak beats (beat 4 in 4/4, or the upbeat) as a springboard into the next measure
   rather than the end of the current one. Group by rhythm, not notation: short notes naturally
   want to move toward longer notes (anacrusis to thesis).
3. Use Micro-Timing (Agogic Accent and Rubato). Agogic weight: lingering a fraction longer on an
   important expressive note gives it prominence without hitting it harder. Borrow and pay back:
   stretch time slightly at the crest of a phrase (a ball at the top of its arc), then move forward
   afterward so the overall tempo does not drag.
4. Shape the Space Between Notes. Match the decay of one note to the attack of the next: on
   instruments with decay (piano, plucked strings) or breath/bow changes, enter the next note at the
   level where the previous one has died away to, rather than restarting from zero. Breathe at the
   syntax, not the punctuation: breaths or lifts where a speaker would pause for emphasis, not
   always dead at the end of every four bars.

A diagnostic: sing the phrase. The voice speeds up slightly toward the emotional peak, softens on
unstressed syllables, and tapers at the end of a thought.

### 4.2 The violin and the piano

| Dimension | Violin | Piano |
|---|---|---|
| Sound envelope | continuous sustain; can crescendo on a single note | immediate decay after the attack; cannot swell a single note |
| Primary tool for flow | bow speed, bow pressure, contact point, vibrato | dynamic matching of note decays, voicing, pedalling |
| Main technical hurdle | hiding bow changes and left-hand shifts | overcoming the percussive hammer attack |
| Phrasing architecture | linear, horizontal (one line) | multi-layered, vertical (melody against accompaniment) |

- Shaping a note: the violin swells within a long note (messa di voce); the pianist makes the
  illusion of a swell across a phrase by striking each note slightly louder than the dying tail of
  the last.
- Connection: the violin's legato is physical (many notes in one bow; hide the seams of bow changes
  and shifts); the piano's is finger legato (overlap so the damper does not drop) and subtle pedal.
- Voicing: the violin's phrasing is horizontal (bow speed, sounding point, vibrato width); the
  pianist gives the melody weight above a quiet accompaniment and shapes the bass to drive the
  harmonic rhythm.
- Breathing: the violinist lifts the bow or releases its pressure, and slides (portamento); the
  pianist, unable to slide, leans on micro-timing (rubato) and dynamic grading between notes.

### 4.3 Each program

Piano. 1 Acoustic Grand: match the attack velocity of each new note to the decay envelope of the
preceding note so the line does not sound percussive. 2 Bright: restraint on high-register focal
points; its louder upper partials make aggressive accents harsh. 3 Electric Grand: shorter, thinner
sustain: slightly tighter rhythmic phrasing and careful pedal clearing. 4 Honky-Tonk: detuned,
rhythmic syncopation and crisp articulation, not a Romantic cantabile. 5 Electric Piano 1: shape
dynamics by the tine's bark: gently for the warm bell, hard attacks only at harmonic climaxes. 6
Electric Piano 2: rapid glassy decay: keep accompanying voicings sparse so the FM partials do not
clutter the resolution. 7 Harpsichord: velocity does not change loudness: phrase by agogic timing
(micro-delays before important notes) and articulation length. 8 Clavinet: like funk rhythm guitar:
crisp releases (staccato damping) define the groove.

Chromatic percussion. 9 Celesta: generous space between phrases for the bell overtones to bloom and
decay. 10 Glockenspiel: sparse placement; dense phrasing becomes a metallic wash. 11 Music Box:
timing, rubato, duration; the rigidity and slight deceleration of a winding spring. 12 Vibraphone:
the motor's speed with the phrase's tempo; pedal damping so passing tones do not clash with held
chord tones. 13 Marimba: rolls for long melodic peaks, out of the roll into single strokes at phrase
ends. 14 Xylophone: dry, sharp, forward-moving bursts; no long slow phrasing. 15 Tubular Bells: room
after each strike for the chime to settle before a new tonal centre. 16 Dulcimer: strumming and
tremolo to sustain long notes, the strike speed tapering at cadences.

Organ. 17 Drawbar: velocity does not change loudness: the swell pedal, the Leslie's speed changes,
crisp key click. 18 Percussive Organ: the percussion's decay as punctuation, single-note lines
re-triggered cleanly so it resets. 19 Rock Organ: into overdrive at climaxes, the swell back on
resolutions. 20 Church Organ: articulation (legatissimo to portato), manual changes and timing; the
pipes' loudness is fixed. 21 Reed Organ: the bellows: swell chords into dissonance, the reeds
starving a little for air at phrase ends. 22 Accordion: every phrase by bellows direction and
pressure: crescendo into high notes, taper before reversing. 23 Harmonica: draw bends and
hand-cupping vibrato at the crest. 24 Bandoneon: sharp bellows accents (marcato) against abrupt
silence (Luftpause).

Guitar. 25 Nylon: the plucking point: toward the bridge at climaxes, over the soundhole on
resolutions. 26 Steel: bright overtones and slide noise; open bass strings damped at harmony
changes. 27 Jazz: warm rounded attacks, horn-like lines joined by hammer-ons and pull-offs. 28 Clean:
crisp pick transients with left-hand muting so stabs and arpeggios do not ring into rests. 29 Muted:
the palm's pressure, lifted open as the phrase builds to its climax. 30 Overdriven: pick intensity
and the volume knob; compression and bite blooming on sustained bends. 31 Distortion: unused strings
muted; pinch harmonics, wide vibrato on long notes, clean stops. 32 Harmonics: clear space around
them so lower fundamentals do not mask them.

Bass. 33 Acoustic Bass: the weight and pull of the pizzicato, the wood blooming slightly behind the
beat to anchor the forward motion. 34 Finger: index and middle even, note length (ghost notes,
muting) drives the pocket. 35 Pick: down/up consistency, muting near the bridge for tight lines. 36
Fretless: slides into pitch centres; vocal vibrato on sustained phrase endings, not drifting. 37 Slap
1: thumb slaps on roots, pops on syncopated upbeats, tight micro-rests. 38 Slap 2: double-thumbing
and hammer-on cascades locked so the clicks serve the groove. 39 Synth Bass 1: the low-pass sweep:
open into phrase peaks, closed on resolutions. 40 Synth Bass 2: envelope decay and glide with the
tempo so overlapping notes bend smoothly.

Strings. 41 Violin: hide bow changes in cantabile; faster bow and nearer the bridge at peaks. 42
Viola: the dark C and G strings; slightly wider, slower vibrato in the middle register. 43 Cello:
wide arcs across strings; heavy low bow, light in thumb position. 44 Contrabass: the slow speak of
thick strings: the stroke a fraction early so the pitch lands on the beat. 45 Tremolo Strings: swells,
not accents; rapid unmeasured strokes. 46 Pizzicato Strings: tapering and subtle timing. 47 Harp:
arpeggiated chords rolled into the top melody note; low strings damped at harmony changes. 48
Timpani: mallet hardness by the phrase's character; heads damped at rests.

Ensemble. 49 String Ensemble 1: gradual attack swells and staggered arcs; no sudden percussive
starts. 50 String Ensemble 2: its slower attack: chords begun slightly ahead so the swell peaks on
time. 51 Synth Strings 1: ride filter and volume continuously, like a section breathing. 52 Synth
Strings 2: slow attack and release: space between chord changes. 53 Choir Aahs: breath capacity;
tapering at the end of 4-8-bar spans. 54 Voice Oohs: softer rounder attacks, gentle swells, smooth
inner voices. 55 Synth Voice: legato overlap, subtle pitch and vibrato on long tones. 56 Orchestra
Hit: a single exclamation with space around it; never chained.

Brass. 57 Trumpet: crisp tonguing; the high register for true climaxes. 58 Trombone: clean slide
transitions; warm breath swells in the middle register. 59 Tuba: anchored rhythmic lines; a tiny
breath lift before big upward leaps. 60 Muted Trumpet: tight, speech-like inflections, small
scoops. 61 French Horn: its delayed bloom; swelling into singing peaks. 62 Brass Section: unified
attacks, releases tapered together. 63 Synth Brass 1: filter envelope depth with velocity. 64 Synth
Brass 2: slower sweeps, broad sustain, swells rather than staccato fanfares.

Reed. 65 Soprano Sax: pitch centred, smooth air across the breaks. 66 Alto: legato air, vibrato
blooming after the attack settles. 67 Tenor: breathy subtone low; growls and bends at peaks. 68
Baritone: punchy tonguing, crisp air gaps between riffs. 69 Oboe: back-pressure (exhaling stale air
before breathing); focused intensity, delicate tapered endings. 70 English Horn: unhurried
cantabile, warm swells. 71 Bassoon: dry staccato low, singing legato in the tenor register. 72
Clarinet: smooth across the break; pianissimo whispers to ringing climaxes.

Pipe. 73 Piccolo: high melodies sparingly; taper loud ones. 74 Flute: frequent natural breath
points; breathy low warmth against brilliant highs. 75 Recorder: blowing harder raises the pitch:
dynamics by articulation (du, tu, ru) and finger vibrato (flattement). 76 Pan Flute: the chiff of
each attack; brief air spaces between short motifs. 77 Blown Bottle: simple, hollow, rhythmic. 78
Shakuhachi: meri/kari bends, breath noise, timbral shifts within a note. 79 Whistle: cuts, rolls,
grace notes rather than volume. 80 Ocarina: clean tonguing, gentle breath vibrato.

Synth lead. 81 Square: crisp lengths, arpeggiation, delayed vibrato. 82 Sawtooth: filter sweeps and
pitch-wheel bends on sustained notes. 83 Calliope: bouncy detachment, grace notes. 84 Chiff: no
repetition so fast it masks the chiff. 85 Charang: like a distorted guitar: bends, fifths, muting.
86 Voice: breath spans, portamento over wide intervals. 87 Fifths: clear, uncluttered motion. 88
Bass + Lead: low drive with upper clarity; no muddy runs in the bottom octave.

Synth pad. 89 New Age: slow harmonic rhythm, overlapping legato. 90 Warm: open voicings, changes
begun slightly early for the slow attack. 91 Polysynth: swells with rhythmic pulsing; the filter
opening over 8-16-bar builds. 92 Choir: SATB spacing, breath pauses between sections. 93 Bowed: swell
into dissonances, release tails dissolving. 94 Metallic: low harmonic density. 95 Halo: high
sustained canopy, no rapid motion. 96 Sweep: harmonic arrivals timed so the sweep peaks on the
downbeat.

Synth effects. 97 Rain: sparse cascades, wide delays. 98 Soundtrack: slow chord changes. 99
Crystal: delicate high motifs, generous sustain. 100 Atmosphere: long overlapping drones, subtle
swells. 101 Brightness: sparkling attacks over soft underpinnings. 102 Goblins: eerie glides,
non-metrical pauses. 103 Echoes: gaps between fragments so the echoes answer. 104 Sci-Fi: pitch
sweeps and FM gestures rather than meter.

Ethnic. 105 Sitar: meend over curved frets; sympathetic strings shimmering. 106 Banjo: rolls, dry
decay, no forced sustain. 107 Shamisen: hard bachi strikes on the skin, delicate upward plucks and
slides. 108 Koto: oshide (pressing) after the pluck to bend into resolutions. 109 Kalimba: intimate,
cyclic, polyrhythmic. 110 Bagpipe: continuous: phrasing by grace notes, doublings, cuts. 111 Fiddle:
rhythmic bowing (shuffles, double stops, slides), crisp attacks. 112 Shanai: circular breathing
intensity, microtonal slides, nasal ornaments.

Percussive. 113 Tinkle Bell: light accents on subdivisions. 114 Agogo: the high-low dialogue,
syncopated timelines. 115 Steel Drums: rolls for long notes, the roll's speed tapering into phrase
ends. 116 Woodblock: dry, pitch-varied clicks on syncopations. 117 Taiko: space around every strike;
don against ka, tense silence. 118 Melodic Tom: fills from high to low drums; stick rebound for
clarity. 119 Synth Drum: the falling pitch envelope for forward-falling fills. 120 Reverse Cymbal:
started so its swell peaks and cuts on the target downbeat.

Sound effects. 121 Fret Noise: soft slides between chord shifts. 122 Breath Noise: just before the
downbeat of a wind or vocal phrase. 123 Seashore: slow asymmetric swells. 124 Bird Tweet: irregular
bursts with pauses. 125 Telephone: cadence of ring and silence. 126 Helicopter: approach, pass,
recession. 127 Applause: swell to a plateau after a cadence, taper slowly. 128 Gunshot: an impact
with a long tail; never crowded.
